/*
 * Copyright (c) 2021-2025 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <gtest/gtest.h>

#include "display_manager.h"
#include "display_manager_proxy.h"
#include "mock_display_manager_adapter.h"
#include "scene_board_judgement.h"
#include "screen_manager.cpp"
#include "screen_manager.h"
#include "screen_manager_utils.h"
#include "singleton_mocker.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {
using Mocker = SingletonMocker<ScreenManagerAdapter, MockScreenManagerAdapter>;
class DmMockScreenListener : public ScreenManager::IScreenListener {
public:
    void OnConnect(ScreenId) override {}
    void OnDisconnect(ScreenId) override {}
    void OnChange(ScreenId) override {}
};

class TestScreenGroupListener : public ScreenManager::IScreenGroupListener {
public:
    void OnChange(const std::vector<ScreenId>&, ScreenGroupChangeEvent) override {};
};

class RecordDisplayListenerMock : public ScreenManager::IRecordDisplayListener {
public:
    void OnChange(const std::vector<DisplayId>& displayIds) override {}
};

class TestIVirtualScreenGroupListener : public ScreenManager::IVirtualScreenGroupListener {
public:
    void OnMirrorChange(const ChangeInfo& info) override {};
};
class ScreenManagerTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    virtual void SetUp() override;
    virtual void TearDown() override;

    const std::string defaultName_ = "virtualScreen01";
    const float defaultDensity_ = 2.0;
    const int32_t defaultFlags_ = 0;
    const ScreenId testVirtualScreenId_ = 2;
    const uint32_t testVirtualScreenWidth_ = 1920;
    const uint32_t testVirtualScreenHeight_ = 1080;
    static sptr<Display> defaultDisplay_;
    static uint32_t defaultWidth_;
    static uint32_t defaultHeight_;
};
sptr<Display> ScreenManagerTest::defaultDisplay_ = nullptr;
uint32_t ScreenManagerTest::defaultWidth_ = 480;
uint32_t ScreenManagerTest::defaultHeight_ = 320;

void ScreenManagerTest::SetUpTestCase()
{
    defaultDisplay_ = DisplayManager::GetInstance().GetDefaultDisplay();
    defaultWidth_ = defaultDisplay_->GetWidth();
    defaultHeight_ = defaultDisplay_->GetHeight();
}

void ScreenManagerTest::TearDownTestCase()
{
}

void ScreenManagerTest::SetUp()
{
}

void ScreenManagerTest::TearDown()
{
}

namespace {
std::string g_logMsg;
void MyLogCallback(const LogType type, const LogLevel level, const unsigned int domain, const char* tag,
    const char* msg)
{
    g_logMsg = msg;
}

/**
 * @tc.name: CreateAndDestroy01
 * @tc.desc: CreateVirtualScreen with invalid option and return invalid screen id
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, CreateAndDestroy01, TestSize.Level1)
{
    VirtualScreenOption wrongOption = {defaultName_, defaultWidth_, defaultHeight_,
                                       defaultDensity_, nullptr, defaultFlags_};
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), CreateVirtualScreen(_, _, _)).Times(1).WillOnce(Return(SCREEN_ID_INVALID));
    EXPECT_CALL(m->Mock(), DestroyVirtualScreen(_, _)).Times(1).WillOnce(Return(DMError::DM_ERROR_INVALID_PARAM));
    ScreenId id = ScreenManager::GetInstance().CreateVirtualScreen(wrongOption);
    DMError ret = ScreenManager::GetInstance().DestroyVirtualScreen(id);
    ASSERT_EQ(SCREEN_ID_INVALID, id);
    ASSERT_EQ(DMError::DM_ERROR_INVALID_PARAM, ret);
}

/**
 * @tc.name: CreateAndDestroy02
 * @tc.desc: CreateVirtualScreen with valid option and return valid screen id
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, CreateAndDestroy02, TestSize.Level1)
{
    ScreenManagerUtils utils;
    ASSERT_TRUE(utils.CreateSurface());
    VirtualScreenOption defaultOption = {defaultName_, defaultWidth_, defaultHeight_,
                                         defaultDensity_, utils.psurface_, defaultFlags_};
    ScreenId validId = 0;
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), CreateVirtualScreen(_, _, _)).Times(1).WillOnce(Return(validId));
    EXPECT_CALL(m->Mock(), DestroyVirtualScreen(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    ScreenId id = ScreenManager::GetInstance().CreateVirtualScreen(defaultOption);
    DMError ret = ScreenManager::GetInstance().DestroyVirtualScreen(id);
    ASSERT_EQ(validId, id);
    ASSERT_EQ(DMError::DM_OK, ret);
}

/**
 * @tc.name: MakeExpand_001
 * @tc.desc: Create a virtual screen as expansion of default screen, return default screen id
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, MakeExpand_001, TestSize.Level1)
{
    ScreenManagerUtils utils;
    ASSERT_TRUE(utils.CreateSurface());
    VirtualScreenOption defaultOption = {defaultName_, defaultWidth_, defaultHeight_,
                                         defaultDensity_, utils.psurface_, defaultFlags_};
    ScreenId validId = 0; // default srceenId(0)
    ScreenId virtualScreenId = 1; // VirtualScreen is the second screen(1)
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), CreateVirtualScreen(_, _, _)).Times(1).WillOnce(Return(virtualScreenId));
    EXPECT_CALL(m->Mock(), DestroyVirtualScreen(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    EXPECT_CALL(m->Mock(), MakeExpand(_, _, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    ScreenId vScreenId = ScreenManager::GetInstance().CreateVirtualScreen(defaultOption);
    std::vector<ExpandOption> options = {{validId, 0, 0}, {vScreenId, defaultWidth_, 0}};
    ScreenId expansionId;
    ScreenManager::GetInstance().MakeExpand(options, expansionId);
    ASSERT_EQ(expansionId, validId);
    DMError ret = ScreenManager::GetInstance().DestroyVirtualScreen(vScreenId);
    ASSERT_EQ(vScreenId, virtualScreenId);
    ASSERT_EQ(DMError::DM_OK, ret);
}

/**
 * @tc.name: MakeExpand_002
 * @tc.desc: Makepand with empty ExpandOption, return SCREEN_ID_INVALID
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, MakeExpand_002, TestSize.Level1)
{
    std::vector<ExpandOption> options = {};
    ScreenId expansionId = SCREEN_ID_INVALID;
    DMError error = ScreenManager::GetInstance().MakeExpand(options, expansionId);
    ASSERT_EQ(error, DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: SetSurface01
 * @tc.desc: SetVirtualScreenSurface with valid option and return success
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, SetSurface01, TestSize.Level1)
{
    ScreenManagerUtils utils;
    ASSERT_TRUE(utils.CreateSurface());
    VirtualScreenOption defaultOption = {defaultName_, defaultWidth_, defaultHeight_,
                                         defaultDensity_, nullptr, defaultFlags_};
    ScreenId validId = 0;
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), CreateVirtualScreen(_, _, _)).Times(1).WillOnce(Return(validId));
    EXPECT_CALL(m->Mock(), SetVirtualScreenSurface(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    EXPECT_CALL(m->Mock(), DestroyVirtualScreen(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    ScreenId id = ScreenManager::GetInstance().CreateVirtualScreen(defaultOption);
    DMError surfaceRes = ScreenManager::GetInstance().SetVirtualScreenSurface(id, utils.psurface_);
    DMError destroyRes = ScreenManager::GetInstance().DestroyVirtualScreen(id);
    ASSERT_EQ(validId, id);
    ASSERT_EQ(DMError::DM_OK, surfaceRes);
    ASSERT_EQ(DMError::DM_OK, destroyRes);
}

/**
 * @tc.name: SetSurface02
 * @tc.desc: SetVirtualScreenSurface with invalid option and return failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, SetSurface02, TestSize.Level1)
{
    ScreenManagerUtils utils;
    ASSERT_TRUE(utils.CreateSurface());
    VirtualScreenOption defaultOption = {defaultName_, defaultWidth_, defaultHeight_,
                                         defaultDensity_, nullptr, defaultFlags_};
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), CreateVirtualScreen(_, _, _)).Times(1).WillOnce(Return(SCREEN_ID_INVALID));
    EXPECT_CALL(m->Mock(), SetVirtualScreenSurface(_, _)).Times(1).WillOnce(Return(DMError::DM_ERROR_INVALID_PARAM));
    EXPECT_CALL(m->Mock(), DestroyVirtualScreen(_, _)).Times(1).WillOnce(Return(DMError::DM_ERROR_INVALID_PARAM));
    ScreenId id = ScreenManager::GetInstance().CreateVirtualScreen(defaultOption);
    DMError surfaceRes = ScreenManager::GetInstance().SetVirtualScreenSurface(id, utils.psurface_);
    DMError destroyRes = ScreenManager::GetInstance().DestroyVirtualScreen(id);
    ASSERT_EQ(SCREEN_ID_INVALID, id);
    ASSERT_EQ(DMError::DM_ERROR_INVALID_PARAM, surfaceRes);
    ASSERT_EQ(DMError::DM_ERROR_INVALID_PARAM, destroyRes);
}

/**
 * @tc.name: OnScreenConnect01
 * @tc.desc: OnScreenConnect
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, OnScreenConnect01, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    sptr<ScreenManager::IScreenListener> listener = new DmMockScreenListener();
    ScreenManager::GetInstance().RegisterScreenListener(listener);
    auto screenManagerListener = ScreenManager::GetInstance().pImpl_->screenManagerListener_;
    ASSERT_NE(screenManagerListener, nullptr);
    screenManagerListener->OnScreenConnect(nullptr);
    sptr<ScreenInfo> screenInfo = new ScreenInfo();
    screenInfo->SetScreenId(SCREEN_ID_INVALID);
    screenManagerListener->OnScreenConnect(screenInfo);
    screenInfo->SetScreenId(0);
    screenManagerListener->OnScreenConnect(screenInfo);
    ASSERT_NE(screenManagerListener->pImpl_, nullptr);
    screenManagerListener->pImpl_ = nullptr;
    screenManagerListener->OnScreenConnect(screenInfo);
    ScreenManager::GetInstance().pImpl_->screenManagerListener_ = nullptr;
}

/**
 * @tc.name: OnScreenDisconnect01
 * @tc.desc: OnScreenDisconnect
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, OnScreenDisconnect01, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    sptr<ScreenManager::IScreenListener> listener = new DmMockScreenListener();
    ScreenManager::GetInstance().RegisterScreenListener(listener);
    auto screenManagerListener = ScreenManager::GetInstance().pImpl_->screenManagerListener_;
    ASSERT_NE(screenManagerListener, nullptr);
    screenManagerListener->OnScreenDisconnect(SCREEN_ID_INVALID);
    ASSERT_NE(screenManagerListener->pImpl_, nullptr);
    screenManagerListener->OnScreenDisconnect(0);
    screenManagerListener->pImpl_ = nullptr;
    screenManagerListener->OnScreenDisconnect(0);
    ScreenManager::GetInstance().pImpl_->screenManagerListener_ = nullptr;
}

/**
 * @tc.name: OnScreenChange01
 * @tc.desc: OnScreenChange
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, OnScreenChange01, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    sptr<ScreenManager::IScreenListener> listener = new DmMockScreenListener();
    ScreenManager::GetInstance().RegisterScreenListener(listener);
    auto screenManagerListener = ScreenManager::GetInstance().pImpl_->screenManagerListener_;
    ASSERT_NE(screenManagerListener, nullptr);
    screenManagerListener->OnScreenChange(nullptr, ScreenChangeEvent::UPDATE_ORIENTATION);
    ASSERT_NE(screenManagerListener->pImpl_, nullptr);
    sptr<ScreenInfo> screenInfo = new ScreenInfo();
    screenManagerListener->OnScreenChange(screenInfo, ScreenChangeEvent::UPDATE_ORIENTATION);
    screenManagerListener->pImpl_ = nullptr;
    screenManagerListener->OnScreenChange(screenInfo, ScreenChangeEvent::UPDATE_ORIENTATION);
    ScreenManager::GetInstance().pImpl_->screenManagerListener_ = nullptr;
}

/**
 * @tc.name: OnScreenGroupChange01
 * @tc.desc: OnScreenGroupChange
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, OnScreenGroupChange01, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    sptr<ScreenManager::IScreenListener> listener = new DmMockScreenListener();
    ScreenManager::GetInstance().RegisterScreenListener(listener);
    auto screenManagerListener = ScreenManager::GetInstance().pImpl_->screenManagerListener_;
    ASSERT_NE(screenManagerListener, nullptr);
    std::string trigger;
    std::vector<sptr<ScreenInfo>> screenInfos;
    ScreenGroupChangeEvent groupEvent = ScreenGroupChangeEvent::CHANGE_GROUP;
    screenManagerListener->OnScreenGroupChange(trigger, screenInfos, groupEvent);
    ASSERT_NE(screenManagerListener->pImpl_, nullptr);
    sptr<ScreenInfo> screenInfo = new ScreenInfo();
    screenInfo->SetScreenId(1);
    sptr<ScreenInfo> screenInfo2 = new ScreenInfo();
    screenInfos.emplace_back(screenInfo);
    screenInfos.emplace_back(screenInfo2);
    screenManagerListener->OnScreenGroupChange(trigger, screenInfos, groupEvent);
    screenManagerListener->pImpl_ = nullptr;
    screenManagerListener->OnScreenGroupChange(trigger, screenInfos, groupEvent);
    ScreenManager::GetInstance().pImpl_->screenManagerListener_ = nullptr;
}

/**
 * @tc.name: RemoveVirtualScreenFromGroup
 * @tc.desc: for interface coverage & check func RemoveVirtualScreenFromGroup
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, RemoveVirtualScreenFromGroup, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    std::vector<ScreenId> testScreens(33, 1);
    auto result = ScreenManager::GetInstance().RemoveVirtualScreenFromGroup(testScreens);
    ASSERT_EQ(DMError::DM_ERROR_INVALID_PARAM, result);

    testScreens.clear();
    result = ScreenManager::GetInstance().RemoveVirtualScreenFromGroup(testScreens);
    ASSERT_EQ(DMError::DM_ERROR_INVALID_PARAM, result);

    testScreens.emplace_back(static_cast<ScreenId>(1));
    EXPECT_CALL(m->Mock(), RemoveVirtualScreenFromGroup(_)).Times(1);
    result = ScreenManager::GetInstance().RemoveVirtualScreenFromGroup(testScreens);
    ASSERT_EQ(DMError::DM_OK, result);
}

/**
 * @tc.name: SetScreenRotationLocked
 * @tc.desc: for interface coverage & check SetScreenRotationLocked
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, SetScreenRotationLocked, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();

    EXPECT_CALL(m->Mock(), SetScreenRotationLocked(_)).Times(1);
    auto result = ScreenManager::GetInstance().SetScreenRotationLocked(true);
    ASSERT_EQ(DMError::DM_OK, result);
}

/**
 * @tc.name: IsScreenRotationLocked
 * @tc.desc: for interface coverage & check IsScreenRotationLocked
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, IsScreenRotationLocked, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();

    EXPECT_CALL(m->Mock(), IsScreenRotationLocked(_)).Times(1).WillOnce(Return(DMError::DM_OK));
    bool result;
    DMError ret;
    ret = ScreenManager::GetInstance().IsScreenRotationLocked(result);
    ASSERT_EQ(DMError::DM_OK, ret);
    EXPECT_CALL(m->Mock(), IsScreenRotationLocked(_)).Times(1).WillOnce(Return(DMError::DM_ERROR_NULLPTR));
    ret = ScreenManager::GetInstance().IsScreenRotationLocked(result);
    ASSERT_TRUE(DMError::DM_OK != ret);
}

/**
 * @tc.name: RegisterScreenGroupListener
 * @tc.desc: for interface coverage and
 *           check RegisterScreenGroupListener & UnregisterScreenGroupListener
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, RegisterScreenGroupListener, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    auto& screenManager = ScreenManager::GetInstance();
    auto result = screenManager.RegisterScreenGroupListener(nullptr);
    ASSERT_TRUE(DMError::DM_OK != result);

    sptr<ScreenManager::IScreenGroupListener> listener = new (std::nothrow)TestScreenGroupListener();
    if (screenManager.pImpl_->screenManagerListener_ == nullptr) {
        EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    }
    result = screenManager.RegisterScreenGroupListener(listener);
    ASSERT_EQ(DMError::DM_OK, result);

    result = screenManager.UnregisterScreenGroupListener(nullptr);
    ASSERT_TRUE(DMError::DM_OK != result);

    auto sizeScreen = screenManager.pImpl_->screenListeners_.size();
    auto sizeScreenGroup = screenManager.pImpl_->screenGroupListeners_.size();
    auto sizeVirtualScreen = screenManager.pImpl_->virtualScreenGroupListeners_.size();
    if (sizeScreenGroup > 1) {
        result = screenManager.UnregisterScreenGroupListener(listener);
        ASSERT_EQ(DMError::DM_OK, result);
    } else if (sizeScreenGroup == 1) {
        if (sizeScreen == 0 && sizeVirtualScreen == 0) {
            EXPECT_CALL(m->Mock(), UnregisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
        }
        result = screenManager.UnregisterScreenGroupListener(listener);
        ASSERT_EQ(DMError::DM_OK, result);
    }
}

/**
 * @tc.name: RegisterVirtualScreenGroupListener
 * @tc.desc: for interface coverage and
 *           check RegisterVirtualScreenGroupListener & UnregisterVirtualScreenGroupListener
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, RegisterVirtualScreenGroupListener, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    auto& screenManager = ScreenManager::GetInstance();
    auto result = screenManager.RegisterVirtualScreenGroupListener(nullptr);
    ASSERT_EQ(DMError::DM_ERROR_NULLPTR, result);

    sptr<ScreenManager::IVirtualScreenGroupListener> listener = new (std::nothrow)TestIVirtualScreenGroupListener();
    if (screenManager.pImpl_->screenManagerListener_ == nullptr) {
        EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    }
    result = screenManager.RegisterVirtualScreenGroupListener(listener);
    ASSERT_EQ(DMError::DM_OK, result);

    result = screenManager.UnregisterVirtualScreenGroupListener(nullptr);
    ASSERT_EQ(DMError::DM_ERROR_NULLPTR, result);

    auto sizeScreen = screenManager.pImpl_->screenListeners_.size();
    auto sizeScreenGroup = screenManager.pImpl_->screenGroupListeners_.size();
    auto sizeVirtualScreen = screenManager.pImpl_->virtualScreenGroupListeners_.size();

    if (sizeVirtualScreen > 1) {
        result = screenManager.UnregisterVirtualScreenGroupListener(listener);
        ASSERT_EQ(DMError::DM_OK, result);
    } else if (sizeVirtualScreen == 1) {
        if (sizeScreen == 0 && sizeScreenGroup == 0) {
            EXPECT_CALL(m->Mock(), UnregisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
        }
        result = screenManager.UnregisterVirtualScreenGroupListener(listener);
        ASSERT_EQ(DMError::DM_OK, result);
    }
}

/**
 * @tc.name: StopExpand_001
 * @tc.desc: StopExpand_001 id
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, StopExpand_001, TestSize.Level1)
{
    std::vector<ScreenId> screenIds;
    ASSERT_EQ(DMError::DM_OK, ScreenManager::GetInstance().StopExpand(screenIds));
    std::vector<ScreenId> expandScreenIds {0, 1, 2, 3, 4, 5};
    DMError err = SingletonContainer::Get<ScreenManagerAdapter>().StopExpand(expandScreenIds);
    ASSERT_EQ(DMError::DM_OK, err);
}

/**
 * @tc.name: StopMirror
 * @tc.desc: StopMirror id
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, StopMirror, TestSize.Level1)
{
    ScreenManagerUtils utils;
    ASSERT_TRUE(utils.CreateSurface());
    std::vector<ScreenId> screenIds;
    ASSERT_EQ(DMError::DM_OK, ScreenManager::GetInstance().StopMirror(screenIds));
    std::vector<ScreenId> mirrorScreenIds1 {0, 1, 2, 3, 4, 5};
    DMError err = SingletonContainer::Get<ScreenManagerAdapter>().StopMirror(mirrorScreenIds1);
    ASSERT_EQ(DMError::DM_OK, err);
    std::vector<ScreenId> mirrorScreenIds2 {};
    err = SingletonContainer::Get<ScreenManagerAdapter>().StopMirror(mirrorScreenIds2);
    ASSERT_EQ(DMError::DM_OK, err);
}

/**
 * @tc.name: RegisterVirtualScreenGroupListener02
 * @tc.desc: RegisterVirtualScreenGroupListener02 fun
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, RegisterVirtualScreenGroupListener02, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    auto& screenManager = ScreenManager::GetInstance();
    auto result = screenManager.RegisterVirtualScreenGroupListener(nullptr);
    ASSERT_EQ(DMError::DM_ERROR_NULLPTR, result);
    sptr<ScreenManager::IVirtualScreenGroupListener> listener = new (std::nothrow)TestIVirtualScreenGroupListener();
    if (screenManager.pImpl_->screenManagerListener_ == nullptr) {
        EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    }
    result = ScreenManager::GetInstance().RegisterVirtualScreenGroupListener(listener);
    ASSERT_EQ(DMError::DM_OK, result);
}

/**
 * @tc.name: ResizeVirtualScreen
 * @tc.desc: ResizeVirtualScreen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, ResizeVirtualScreen, TestSize.Level1)
{
    DMError err = ScreenManager::GetInstance().ResizeVirtualScreen(0, 70, 100);
    ASSERT_EQ(err, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: SetVirtualScreenCursorMode
 * @tc.desc: SetVirtualScreenCursorMode with non-virtual screen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, SetVirtualScreenCursorMode, TestSize.Level1)
{
    DMError err = ScreenManager::GetInstance().SetVirtualScreenCursorMode(0,
        RSVirtualScreenCursorMode::HIDE);
    if (!SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_EQ(err, DMError::DM_ERROR_DEVICE_NOT_SUPPORT);
    } else {
        EXPECT_EQ(err, DMError::DM_ERROR_NULLPTR);
    }
}

/**
 * @tc.name: UnregisterScreenListener
 * @tc.desc: UnregisterScreenListener fun
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, UnregisterScreenListener, TestSize.Level1)
{
    auto ret = ScreenManager::GetInstance().UnregisterScreenListener(nullptr);
    ASSERT_EQ(DMError::DM_ERROR_NULLPTR, ret);
}

/**
 * @tc.name: RegisterScreenListener
 * @tc.desc: RegisterScreenListener fun
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, RegisterScreenListener, TestSize.Level1)
{
    auto ret = ScreenManager::GetInstance().RegisterScreenListener(nullptr);
    ASSERT_EQ(DMError::DM_ERROR_NULLPTR, ret);
}

/**
 * @tc.name: UnregisterVirtualScreenGroupListener
 * @tc.desc: UnregisterVirtualScreenGroupListener fun
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, UnregisterVirtualScreenGroupListener, TestSize.Level1)
{
    auto ret = ScreenManager::GetInstance().UnregisterVirtualScreenGroupListener(nullptr);
    ASSERT_EQ(DMError::DM_ERROR_NULLPTR, ret);
}

/**
 * @tc.name: MakeUniqueScreen_001
 * @tc.desc: MakeUniqueScreen_001 fun
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, MakeUniqueScreen_001, TestSize.Level1)
{
    std::vector<ScreenId> screenIds;
    DMError error = ScreenManager::GetInstance().MakeUniqueScreen(screenIds);
    ASSERT_EQ(error, DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: MakeUniqueScreen_002
 * @tc.desc: MakeUniqueScreen_002 fun
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, MakeUniqueScreen_002, TestSize.Level1)
{
    std::vector<ScreenId> screenIds;
    for (uint32_t i = 0; i < 33; ++i){ // MAX_SCREEN_SIZE + 1
        screenIds.emplace_back(i);
    }
    DMError error = ScreenManager::GetInstance().MakeUniqueScreen(screenIds);
    ASSERT_EQ(error, DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: MakeUniqueScreen_003
 * @tc.desc: MakeUniqueScreen_003 fun
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, MakeUniqueScreen_003, TestSize.Level1)
{
    std::vector<ScreenId> screenIds;
    for (uint32_t i = 0; i < 32; ++i){ // MAX_SCREEN_SIZE
        screenIds.emplace_back(i);
    }
    DMError error = ScreenManager::GetInstance().MakeUniqueScreen(screenIds);
    ASSERT_NE(error, DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: MakeMirror_001
 * @tc.desc: MakeMirror_001 fun
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, MakeMirror_001, TestSize.Level1)
{
    std::vector<ScreenId> mirrorScreenId;
    for (uint32_t i = 0; i < 33; ++i){ // MAX_SCREEN_SIZE + 1
        mirrorScreenId.emplace_back(i);
    }
    ScreenId ScreenGroupId;
    DMError error = ScreenManager::GetInstance().MakeMirror(1, mirrorScreenId, ScreenGroupId);
    ASSERT_EQ(error, DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: MakeMirror_002
 * @tc.desc: MakeMirror_002 fun
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, MakeMirror_002, TestSize.Level1)
{
    std::vector<ScreenId> mirrorScreenId;
    mirrorScreenId.emplace_back(1000);
    ScreenId screenGroupId = SCREEN_ID_INVALID;
    DMError ret1 = ScreenManager::GetInstance().MakeMirror(1, mirrorScreenId, screenGroupId, Rotation::ROTATION_0);
    ASSERT_NE(ret1, DMError::DM_ERROR_INVALID_PARAM);
    for (uint32_t i = 0; i < 33; ++i) {
        mirrorScreenId.emplace_back(i);
    }
    DMError ret2 = ScreenManager::GetInstance().MakeMirror(1, mirrorScreenId, screenGroupId, Rotation::ROTATION_0);
    ASSERT_EQ(ret2, DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: QueryMultiScreenCapture
 * @tc.desc: QueryMultiScreenCapture func
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, QueryMultiScreenCapture, TestSize.Level1)
{
    std::vector<ScreenId> displayIdList = {};
    DMRect rect;
    auto& screenManager = ScreenManager::GetInstance();
    auto ret = screenManager.QueryMultiScreenCapture(displayIdList, rect);
    EXPECT_EQ(ret, DMError::DM_ERROR_INVALID_PARAM);
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    displayIdList = {0};
    screenManager.QueryMultiScreenCapture(displayIdList, rect);
    EXPECT_TRUE(g_logMsg.find("display id list") != std::string::npos);
    g_logMsg.clear();
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: StopExpand
 * @tc.desc: StopExpand fun
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, StopExpand, TestSize.Level1)
{
    std::vector<ScreenId> expandScreenIds;
    for (uint32_t i = 0; i < 33; ++i){ // MAX_SCREEN_SIZE + 1
        expandScreenIds.emplace_back(i);
    }
    DMError error = ScreenManager::GetInstance().StopExpand(expandScreenIds);
    ASSERT_EQ(error, DMError::DM_OK);
}

/**
 * @tc.name: GetScreenInfoSrting
 * @tc.desc: GetScreenInfoSrting fun
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, GetScreenInfoSrting, TestSize.Level1)
{
    sptr<ScreenInfo> screenInfo = nullptr;
    auto result =ScreenManager::GetInstance().pImpl_->GetScreenInfoSrting(screenInfo);
    EXPECT_EQ(result, "");
}

/**
 * @tc.name: SetScreenSkipProtectedWindow
 * @tc.desc: SetScreenSkipProtectedWindow fun
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, SetScreenSkipProtectedWindow, TestSize.Level1)
{
    const std::vector<ScreenId> screenIds;
    bool isEnable = true;
    auto result = ScreenManager::GetInstance().SetScreenSkipProtectedWindow(screenIds, isEnable);
    EXPECT_EQ(result, DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: MakeMirrorForRecord01
 * @tc.desc: Test MakeMirrorForRecord function when mirrorScreenId size exceeds MAX_SCREEN_SIZE.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, MakeMirrorForRecord01, TestSize.Level1)
{
    std::vector<ScreenId> mainScreenIds = {1};
    std::vector<ScreenId> mirrorScreenIds(MAX_SCREEN_SIZE + 1);
    ScreenId screenGroupId;

    DMError result = ScreenManager::GetInstance().MakeMirrorForRecord(mainScreenIds, mirrorScreenIds, screenGroupId);

    EXPECT_EQ(result, DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: MakeMirrorForRecord02
 * @tc.desc: Test MakeMirrorForRecord function when mirrorScreenId size
 * does not exceed MAX_SCREEN_SIZE and screenGroupId is valid.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, MakeMirrorForRecord02, TestSize.Level1)
{
    std::vector<ScreenId> mainScreenIds = {1};
    std::vector<ScreenId> mirrorScreenIds(MAX_SCREEN_SIZE - 1);
    ScreenId screenGroupId = 2;

    DMError result = ScreenManager::GetInstance().MakeMirrorForRecord(mainScreenIds, mirrorScreenIds, screenGroupId);

    EXPECT_NE(result, DMError::DM_OK);
}

/**
 * @tc.name: MakeMirrorForRecord03
 * @tc.desc: Test MakeMirrorForRecord function when mirrorScreenId size
 * does not exceed MAX_SCREEN_SIZE but screenGroupId is invalid.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, MakeMirrorForRecord03, TestSize.Level1)
{
    std::vector<ScreenId> mainScreenIds = {1};
    std::vector<ScreenId> mirrorScreenIds(MAX_SCREEN_SIZE - 1);
    ScreenId screenGroupId = SCREEN_ID_INVALID;

    DMError result = ScreenManager::GetInstance().MakeMirrorForRecord(mainScreenIds, mirrorScreenIds, screenGroupId);

    EXPECT_NE(result, DMError::DM_OK);
}

/**
 * @tc.name: MakeMirrorForRecord04
 * @tc.desc: Test MakeMirrorForRecord with rotation when mirrorScreenId size exceeds MAX_SCREEN_SIZE.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, MakeMirrorForRecord04, TestSize.Level1)
{
    std::vector<ScreenId> mainScreenIds = {1};
    std::vector<ScreenId> mirrorScreenIds(MAX_SCREEN_SIZE + 1);
    ScreenId screenGroupId;

    DMError result = ScreenManager::GetInstance().MakeMirrorForRecord(mainScreenIds, mirrorScreenIds, screenGroupId,
        Rotation::ROTATION_90);

    EXPECT_EQ(result, DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: MakeMirrorForRecord05
 * @tc.desc: Test MakeMirrorForRecord with rotation when mirrorScreenId size
 * does not exceed MAX_SCREEN_SIZE and screenGroupId is valid.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, MakeMirrorForRecord05, TestSize.Level1)
{
    std::vector<ScreenId> mainScreenIds = {1};
    std::vector<ScreenId> mirrorScreenIds(MAX_SCREEN_SIZE - 1);
    ScreenId screenGroupId = 2;

    DMError result = ScreenManager::GetInstance().MakeMirrorForRecord(mainScreenIds, mirrorScreenIds, screenGroupId,
        Rotation::ROTATION_90);

    EXPECT_NE(result, DMError::DM_OK);
}

/**
 * @tc.name: MakeMirrorForRecord06
 * @tc.desc: Test MakeMirrorForRecord with invalid rotation.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, MakeMirrorForRecord06, TestSize.Level1)
{
    std::vector<ScreenId> mainScreenIds = {1};
    std::vector<ScreenId> mirrorScreenIds(1);
    ScreenId screenGroupId;

    Rotation invalidRotation = static_cast<Rotation>(static_cast<uint32_t>(Rotation::ROTATION_270) + 1);
    DMError result = ScreenManager::GetInstance().MakeMirrorForRecord(mainScreenIds, mirrorScreenIds, screenGroupId,
        invalidRotation);

    EXPECT_EQ(result, DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: SetScreenPrivacyWindowTagSwitch
 * @tc.desc: SetScreenPrivacyWindowTagSwitch test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, SetScreenPrivacyWindowTagSwitch, TestSize.Level1)
{
    ScreenId mainScreenId = 1;
    std::vector<std::string> privacyWindowTag{"test1", "test2"};
    DMError res = ScreenManager::GetInstance().SetScreenPrivacyWindowTagSwitch(mainScreenId, privacyWindowTag, true);
    EXPECT_NE(res, DMError::DM_OK);
}

/**
 * @tc.name: CreateVirtualScreenWithScreenId_DefaultValue_ReturnValidId
 * @tc.desc: CreateVirtualScreen with screenId_ = -1 (default) returns valid screen id
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, CreateVirtualScreenWithScreenId_DefaultValue_ReturnValidId, TestSize.Level1)
{
    ScreenManagerUtils utils;
    ASSERT_TRUE(utils.CreateSurface());
    VirtualScreenOption defaultOption = {defaultName_, defaultWidth_, defaultHeight_,
                                         defaultDensity_, utils.psurface_, defaultFlags_};
    defaultOption.screenId_ = -1;
    ScreenId validId = 0;
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), CreateVirtualScreen(_, _, _)).Times(1).WillOnce(Return(validId));
    EXPECT_CALL(m->Mock(), DestroyVirtualScreen(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    ScreenId id = ScreenManager::GetInstance().CreateVirtualScreen(defaultOption);
    DMError ret = ScreenManager::GetInstance().DestroyVirtualScreen(id);
    ASSERT_EQ(validId, id);
    ASSERT_EQ(DMError::DM_OK, ret);
}

/**
 * @tc.name: CreateVirtualScreenWithScreenId_MinBoundary_ReturnValidId
 * @tc.desc: CreateVirtualScreen with screenId_ = 300 (min boundary) returns valid screen id
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, CreateVirtualScreenWithScreenId_MinBoundary_ReturnValidId, TestSize.Level1)
{
    ScreenManagerUtils utils;
    ASSERT_TRUE(utils.CreateSurface());
    VirtualScreenOption defaultOption = {defaultName_, defaultWidth_, defaultHeight_,
                                          defaultDensity_, utils.psurface_, defaultFlags_};
    defaultOption.screenId_ = 500;
    ScreenId validId = 500;
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), CreateVirtualScreen(_, _, _)).Times(1).WillOnce(Return(validId));
    EXPECT_CALL(m->Mock(), DestroyVirtualScreen(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    ScreenId id = ScreenManager::GetInstance().CreateVirtualScreen(defaultOption);
    DMError ret = ScreenManager::GetInstance().DestroyVirtualScreen(id);
    ASSERT_EQ(validId, id);
    ASSERT_EQ(DMError::DM_OK, ret);
}

/**
 * @tc.name: CreateVirtualScreenWithScreenId_MaxBoundary_ReturnValidId
 * @tc.desc: CreateVirtualScreen with screenId_ = 900 (max boundary) returns valid screen id
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, CreateVirtualScreenWithScreenId_MaxBoundary_ReturnValidId, TestSize.Level1)
{
    ScreenManagerUtils utils;
    ASSERT_TRUE(utils.CreateSurface());
    VirtualScreenOption defaultOption = {defaultName_, defaultWidth_, defaultHeight_,
                                          defaultDensity_, utils.psurface_, defaultFlags_};
    defaultOption.screenId_ = MAX_VIRTUAL_SCREEN_ID;
    ScreenId validId = MAX_VIRTUAL_SCREEN_ID;
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), CreateVirtualScreen(_, _, _)).Times(1).WillOnce(Return(validId));
    EXPECT_CALL(m->Mock(), DestroyVirtualScreen(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    ScreenId id = ScreenManager::GetInstance().CreateVirtualScreen(defaultOption);
    DMError ret = ScreenManager::GetInstance().DestroyVirtualScreen(id);
    ASSERT_EQ(validId, id);
    ASSERT_EQ(DMError::DM_OK, ret);
}

/**
 * @tc.name: CreateVirtualScreenWithScreenId_MiddleValue_ReturnValidId
 * @tc.desc: CreateVirtualScreen with screenId_ = 500 (middle value) returns valid screen id
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, CreateVirtualScreenWithScreenId_MiddleValue_ReturnValidId, TestSize.Level1)
{
    ScreenManagerUtils utils;
    ASSERT_TRUE(utils.CreateSurface());
    VirtualScreenOption defaultOption = {defaultName_, defaultWidth_, defaultHeight_,
                                         defaultDensity_, utils.psurface_, defaultFlags_};
    defaultOption.screenId_ = 500;
    ScreenId validId = 500;
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), CreateVirtualScreen(_, _, _)).Times(1).WillOnce(Return(validId));
    EXPECT_CALL(m->Mock(), DestroyVirtualScreen(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    ScreenId id = ScreenManager::GetInstance().CreateVirtualScreen(defaultOption);
    DMError ret = ScreenManager::GetInstance().DestroyVirtualScreen(id);
    ASSERT_EQ(validId, id);
    ASSERT_EQ(DMError::DM_OK, ret);
}

/**
 * @tc.name: CreateVirtualScreenWithScreenId_BelowMinBoundary_ReturnsInvalidId
 * @tc.desc: CreateVirtualScreen with screenId_ = 299 (below min boundary) returns invalid screen id
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, CreateVirtualScreenWithScreenId_BelowMinBoundary_ReturnsInvalidId, TestSize.Level1)
{
    ScreenManagerUtils utils;
    ASSERT_TRUE(utils.CreateSurface());
    VirtualScreenOption defaultOption = {defaultName_, defaultWidth_, defaultHeight_,
                                         defaultDensity_, utils.psurface_, defaultFlags_};
    defaultOption.screenId_ = 299;
    ScreenId id = ScreenManager::GetInstance().CreateVirtualScreen(defaultOption);
    ASSERT_EQ(SCREEN_ID_INVALID, id);
}

/**
 * @tc.name: CreateVirtualScreenWithScreenId_AboveMaxBoundary_ReturnsInvalidId
 * @tc.desc: CreateVirtualScreen with screenId_ = 901 (above max boundary) returns invalid screen id
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, CreateVirtualScreenWithScreenId_AboveMaxBoundary_ReturnsInvalidId, TestSize.Level1)
{
    ScreenManagerUtils utils;
    ASSERT_TRUE(utils.CreateSurface());
    VirtualScreenOption defaultOption = {defaultName_, defaultWidth_, defaultHeight_,
                                         defaultDensity_, utils.psurface_, defaultFlags_};
    defaultOption.screenId_ = 901;
    ScreenId id = ScreenManager::GetInstance().CreateVirtualScreen(defaultOption);
    ASSERT_EQ(SCREEN_ID_INVALID, id);
}

/**
 * @tc.name: CreateVirtualScreenWithScreenId_ZeroValue_ReturnsInvalidId
 * @tc.desc: CreateVirtualScreen with screenId_ = 0 returns invalid screen id
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, CreateVirtualScreenWithScreenId_ZeroValue_ReturnsInvalidId, TestSize.Level1)
{
    ScreenManagerUtils utils;
    ASSERT_TRUE(utils.CreateSurface());
    VirtualScreenOption defaultOption = {defaultName_, defaultWidth_, defaultHeight_,
                                         defaultDensity_, utils.psurface_, defaultFlags_};
    defaultOption.screenId_ = 0;
    ScreenId id = ScreenManager::GetInstance().CreateVirtualScreen(defaultOption);
    ASSERT_EQ(SCREEN_ID_INVALID, id);
}

/**
 * @tc.name: CreateVirtualScreenWithScreenId_LargeValue_ReturnsInvalidId
 * @tc.desc: CreateVirtualScreen with screenId_ = 1000 returns invalid screen id
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, CreateVirtualScreenWithScreenId_LargeValue_ReturnsInvalidId, TestSize.Level1)
{
    ScreenManagerUtils utils;
    ASSERT_TRUE(utils.CreateSurface());
    VirtualScreenOption defaultOption = {defaultName_, defaultWidth_, defaultHeight_,
                                         defaultDensity_, utils.psurface_, defaultFlags_};
    defaultOption.screenId_ = 1000;
    ScreenId id = ScreenManager::GetInstance().CreateVirtualScreen(defaultOption);
    ASSERT_EQ(SCREEN_ID_INVALID, id);
}

/**
 * @tc.name: CreateVirtualScreenWithErrorCode_OutOfRange_ReturnsInvalidParam
 * @tc.desc: CreateVirtualScreen with screenId_ out of range sets errorCode to DM_ERROR_INVALID_PARAM
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, CreateVirtualScreenWithErrorCode_OutOfRange_ReturnsInvalidParam, TestSize.Level1)
{
    VirtualScreenOption defaultOption = {defaultName_, defaultWidth_, defaultHeight_,
                                         defaultDensity_, nullptr, defaultFlags_};
    defaultOption.screenId_ = 299;
    DMError errCode = DMError::DM_OK;
    ScreenId id = ScreenManager::GetInstance().CreateVirtualScreen(defaultOption, &errCode);
    ASSERT_EQ(SCREEN_ID_INVALID, id);
    ASSERT_EQ(DMError::DM_ERROR_INVALID_PARAM, errCode);
}

/**
 * @tc.name: CreateVirtualScreenWithErrorCode_Success_PassesErrorCode
 * @tc.desc: CreateVirtualScreen passes the errorCode written by adapter to caller on success
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, CreateVirtualScreenWithErrorCode_Success_PassesErrorCode, TestSize.Level1)
{
    VirtualScreenOption defaultOption = {defaultName_, defaultWidth_, defaultHeight_,
                                         defaultDensity_, nullptr, defaultFlags_};
    ScreenId validId = 0;
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), CreateVirtualScreen(_, _, _)).Times(1)
        .WillOnce(DoAll(SetArgPointee<2>(DMError::DM_OK), Return(validId)));
    DMError errCode = DMError::DM_ERROR_NULLPTR;
    ScreenId id = ScreenManager::GetInstance().CreateVirtualScreen(defaultOption, &errCode);
    ASSERT_EQ(validId, id);
    ASSERT_EQ(DMError::DM_OK, errCode);
}

/**
 * @tc.name: CreateVirtualScreenWithErrorCode_NotSystemApp_PassesErrorCode
 * @tc.desc: CreateVirtualScreen passes the errorCode written by adapter when not system app
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, CreateVirtualScreenWithErrorCode_NotSystemApp_PassesErrorCode, TestSize.Level1)
{
    VirtualScreenOption defaultOption = {defaultName_, defaultWidth_, defaultHeight_,
                                         defaultDensity_, nullptr, defaultFlags_};
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), CreateVirtualScreen(_, _, _)).Times(1)
        .WillOnce(DoAll(SetArgPointee<2>(DMError::DM_ERROR_NOT_SYSTEM_APP),
            Return(ERROR_ID_NOT_SYSTEM_APP)));
    DMError errCode = DMError::DM_OK;
    ScreenId id = ScreenManager::GetInstance().CreateVirtualScreen(defaultOption, &errCode);
    ASSERT_EQ(ERROR_ID_NOT_SYSTEM_APP, id);
    ASSERT_EQ(DMError::DM_ERROR_NOT_SYSTEM_APP, errCode);
}

/**
 * @tc.name: CreateVirtualScreenWithErrorCode_Failed_ReturnsDefaultErrorCode
 * @tc.desc: CreateVirtualScreen sets default errorCode when adapter does not write it
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, CreateVirtualScreenWithErrorCode_Failed_ReturnsDefaultErrorCode, TestSize.Level1)
{
    VirtualScreenOption defaultOption = {defaultName_, defaultWidth_, defaultHeight_,
                                         defaultDensity_, nullptr, defaultFlags_};
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), CreateVirtualScreen(_, _, _)).Times(1).WillOnce(Return(SCREEN_ID_INVALID));
    DMError errCode = DMError::DM_OK;
    ScreenId id = ScreenManager::GetInstance().CreateVirtualScreen(defaultOption, &errCode);
    ASSERT_EQ(SCREEN_ID_INVALID, id);
    ASSERT_EQ(DMError::DM_ERROR_NULLPTR, errCode);
}

/**
 * @tc.name: AddVirtualScreenSurface01
 * @tc.desc: AddVirtualScreenSurface with valid surface and return success
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, AddVirtualScreenSurface01, TestSize.Level1)
{
    ScreenManagerUtils utils;
    ASSERT_TRUE(utils.CreateSurface());
    VirtualScreenOption defaultOption = {defaultName_, defaultWidth_, defaultHeight_,
                                         defaultDensity_, nullptr, defaultFlags_};
    ScreenId validId = 0;
    DMRect surfaceRegion = {0, 0, 100, 100};
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), CreateVirtualScreen(_, _, _)).Times(1).WillOnce(Return(validId));
    EXPECT_CALL(m->Mock(), AddVirtualScreenSurface(_, _, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    EXPECT_CALL(m->Mock(), DestroyVirtualScreen(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    ScreenId id = ScreenManager::GetInstance().CreateVirtualScreen(defaultOption);
    DMError addRes = ScreenManager::GetInstance().AddVirtualScreenSurface(id, utils.psurface_, surfaceRegion);
    DMError destroyRes = ScreenManager::GetInstance().DestroyVirtualScreen(id);
    ASSERT_EQ(validId, id);
    ASSERT_EQ(DMError::DM_OK, addRes);
    ASSERT_EQ(DMError::DM_OK, destroyRes);
}

/**
 * @tc.name: AddVirtualScreenSurface03
 * @tc.desc: AddVirtualScreenSurface with invalid screenId and return failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, AddVirtualScreenSurface03, TestSize.Level1)
{
    ScreenManagerUtils utils;
    ASSERT_TRUE(utils.CreateSurface());
    VirtualScreenOption defaultOption = {defaultName_, defaultWidth_, defaultHeight_,
                                         defaultDensity_, nullptr, defaultFlags_};
    DMRect surfaceRegion = {0, 0, 100, 100};
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), CreateVirtualScreen(_, _, _)).Times(1).WillOnce(Return(SCREEN_ID_INVALID));
    EXPECT_CALL(m->Mock(), AddVirtualScreenSurface(_, _, _)).Times(1)
        .WillOnce(Return(DMError::DM_ERROR_INVALID_PARAM));
    EXPECT_CALL(m->Mock(), DestroyVirtualScreen(_, _)).Times(1)
        .WillOnce(Return(DMError::DM_ERROR_INVALID_PARAM));
    ScreenId id = ScreenManager::GetInstance().CreateVirtualScreen(defaultOption);
    DMError addRes = ScreenManager::GetInstance().AddVirtualScreenSurface(id, utils.psurface_, surfaceRegion);
    DMError destroyRes = ScreenManager::GetInstance().DestroyVirtualScreen(id);
    ASSERT_EQ(SCREEN_ID_INVALID, id);
    ASSERT_EQ(DMError::DM_ERROR_INVALID_PARAM, addRes);
    ASSERT_EQ(DMError::DM_ERROR_INVALID_PARAM, destroyRes);
}

/**
 * @tc.name: RemoveVirtualScreenSurface01
 * @tc.desc: RemoveVirtualScreenSurface with valid surface and return success
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, RemoveVirtualScreenSurface01, TestSize.Level1)
{
    ScreenManagerUtils utils;
    ASSERT_TRUE(utils.CreateSurface());
    VirtualScreenOption defaultOption = {defaultName_, defaultWidth_, defaultHeight_,
                                         defaultDensity_, nullptr, defaultFlags_};
    ScreenId validId = 0;
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), CreateVirtualScreen(_, _, _)).Times(1).WillOnce(Return(validId));
    EXPECT_CALL(m->Mock(), RemoveVirtualScreenSurface(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    EXPECT_CALL(m->Mock(), DestroyVirtualScreen(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    ScreenId id = ScreenManager::GetInstance().CreateVirtualScreen(defaultOption);
    DMError removeRes = ScreenManager::GetInstance().RemoveVirtualScreenSurface(id, utils.psurface_);
    DMError destroyRes = ScreenManager::GetInstance().DestroyVirtualScreen(id);
    ASSERT_EQ(validId, id);
    ASSERT_EQ(DMError::DM_OK, removeRes);
    ASSERT_EQ(DMError::DM_OK, destroyRes);
}

/**
 * @tc.name: RemoveVirtualScreenSurface03
 * @tc.desc: RemoveVirtualScreenSurface with invalid screenId and return failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, RemoveVirtualScreenSurface03, TestSize.Level1)
{
    ScreenManagerUtils utils;
    ASSERT_TRUE(utils.CreateSurface());
    VirtualScreenOption defaultOption = {defaultName_, defaultWidth_, defaultHeight_,
                                         defaultDensity_, nullptr, defaultFlags_};
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), CreateVirtualScreen(_, _, _)).Times(1).WillOnce(Return(SCREEN_ID_INVALID));
    EXPECT_CALL(m->Mock(), RemoveVirtualScreenSurface(_, _)).Times(1)
        .WillOnce(Return(DMError::DM_ERROR_INVALID_PARAM));
    EXPECT_CALL(m->Mock(), DestroyVirtualScreen(_, _)).Times(1)
        .WillOnce(Return(DMError::DM_ERROR_INVALID_PARAM));
    ScreenId id = ScreenManager::GetInstance().CreateVirtualScreen(defaultOption);
    DMError removeRes = ScreenManager::GetInstance().RemoveVirtualScreenSurface(id, utils.psurface_);
    DMError destroyRes = ScreenManager::GetInstance().DestroyVirtualScreen(id);
    ASSERT_EQ(SCREEN_ID_INVALID, id);
    ASSERT_EQ(DMError::DM_ERROR_INVALID_PARAM, removeRes);
    ASSERT_EQ(DMError::DM_ERROR_INVALID_PARAM, destroyRes);
}

/**
 * @tc.name: SetVirtualScreenBlackList01
 * @tc.desc: SetVirtualScreenBlackList with window id list
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, SetVirtualScreenBlackList01, TestSize.Level1)
{
    std::vector<uint64_t> windowIdList = { 1, 2, 3 };
    ScreenManager::GetInstance().SetVirtualScreenBlackList(testVirtualScreenId_, windowIdList);
}

/**
 * @tc.name: SetVirtualScreenBlackList02
 * @tc.desc: SetVirtualScreenBlackList delegate to adapter
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, SetVirtualScreenBlackList02, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), SetVirtualScreenBlackList(testVirtualScreenId_, _)).Times(1);
    std::vector<uint64_t> windowIdList = { 1, 2, 3 };
    ScreenManager::GetInstance().SetVirtualScreenBlackList(testVirtualScreenId_, windowIdList);
}

/**
 * @tc.name: SetVirtualScreenBlackList03
 * @tc.desc: SetVirtualScreenBlackList with empty window id list and invalid screen id
 * @tc.type: FUNC
 */
HWTEST_F(ScreenManagerTest, SetVirtualScreenBlackList03, TestSize.Level1)
{
    std::vector<uint64_t> emptyWindowIdList;
    ScreenManager::GetInstance().SetVirtualScreenBlackList(SCREEN_ID_INVALID, emptyWindowIdList);
    ScreenManager::GetInstance().SetVirtualScreenBlackList(testVirtualScreenId_, emptyWindowIdList);
}
} // namespace
} // namespace Rosen
} // namespace OHOS
