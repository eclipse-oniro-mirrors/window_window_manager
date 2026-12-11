/*
 * Copyright (c) 2022-2025 Huawei Device Co., Ltd.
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

#define private public
#define protected public
#include "display_manager.cpp"
#include "display_manager.h"
#undef private
#undef protected
#include "display_manager_proxy.h"
#include "dm_common.h"
#include "mock_display_manager_adapter.h"
#include "fold_screen_state_internel.h"
#include "scene_board_judgement.h"
#include "singleton_mocker.h"
#include "window_scene.h"
#include "screen_session_manager.h"
#include "zidl/screen_session_manager_proxy.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {
using Mocker = SingletonMocker<DisplayManagerAdapter, MockDisplayManagerAdapter>;
class DmMockTentModeListener : public DisplayManager::ITentModeChangeListener {
public:
    void OnTentModeChanged(TentMode tentMode) override
    {
        count++;
        lastTentMode = tentMode;
    }
    int32_t count = 0;
    TentMode lastTentMode = TentMode::UNKNOWN;
};
class DmMockSecondaryDisplayListener : public DisplayManager::ISecondaryDisplayAvailableListener {
public:
    void OnSecondaryDisplayAvailable(bool isAvailable) override
    {
        count++;
        lastIsAvailable = isAvailable;
    }
    int32_t count = 0;
    bool lastIsAvailable = false;
};
class DmMockScreenshotListener : public DisplayManager::IScreenshotListener {
public:
    void OnScreenshot(const ScreenshotInfo info) override {}
};
class DmMockPrivateWindowListener : public DisplayManager::IPrivateWindowListener {
public:
    void OnPrivateWindow([[maybe_unused]]bool) override {}
};
class DmMockFoldAngleListener : public DisplayManager::IFoldAngleListener {
public:
    void OnFoldAngleChanged([[maybe_unused]]std::vector<float>) override {}
};
class DmMockCaptureStatusListener : public DisplayManager::ICaptureStatusListener {
public:
    void  OnCaptureStatusChanged([[maybe_unused]]bool) override {}
};
class DmMockDisplayListener : public DisplayManager::IDisplayListener {
public:
    void OnCreate(DisplayId) override {}
    void OnDestroy(DisplayId) override {}
    void OnChange(DisplayId) override {}
};

class DmCountingDisplayListener : public DisplayManager::IDisplayListener {
public:
    void OnCreate(DisplayId) override
    {
        createCount++;
    }
    void OnDestroy(DisplayId) override
    {
        destroyCount++;
    }
    void OnChange(DisplayId) override
    {
        changeCount++;
    }
    int32_t createCount = 0;
    int32_t destroyCount = 0;
    int32_t changeCount = 0;
};

class DmMockDisplayAttributeListener : public DisplayManager::IDisplayAttributeListener {
    void OnAttributeChange(DisplayId displayId, const std::vector<std::string>& attributes) override {}
};
class DmMockDisplayPowerEventListener : public IDisplayPowerEventListener {
public:
    void OnDisplayPowerEvent(DisplayPowerEvent, EventStatus) override {}
    void OnSpecifiedDisplayPowerEvent(DisplayId, DisplayPowerEvent, EventStatus) override {
        return;
    }
};

class DisplayManagerTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;
};

void DisplayManagerTest::SetUpTestCase()
{
}

void DisplayManagerTest::TearDownTestCase()
{
}

void DisplayManagerTest::SetUp()
{
}

void DisplayManagerTest::TearDown()
{
}

namespace {
static constexpr DisplayId DEFAULT_DISPLAY = 1ULL;
static const int32_t EXECUTION_TIMES = 1;
static const int32_t PIXELMAP_SIZE = 2;
static const int32_t SDR_PIXELMAP = 0;
static const int32_t HDR_PIXELMAP = 1;

std::string g_errLog;
void MyLogCallback(const LogType type, const LogLevel level, const unsigned int domain, const char* tag,
    const char* msg)
{
    g_errLog = msg;
}

/**
 * @tc.name: GetPrimaryDisplayId
 * @tc.desc: success
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetPrimaryDisplayId, TestSize.Level1)
{
    auto ret = DisplayManager::GetInstance().GetPrimaryDisplayId();
    auto display = DisplayManager::GetInstance().GetPrimaryDisplaySync();
    if (!display) {
        GTEST_SKIP();
    } else {
        EXPECT_EQ(ret, display->GetDisplayInfo()->GetDisplayId());
    }
}

/**
 * @tc.name: Freeze01
 * @tc.desc: success
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, Freeze01, TestSize.Level1)
{
    std::vector<DisplayId> displayIds;
    displayIds.push_back(0);
    bool ret = DisplayManager::GetInstance().Freeze(displayIds);
    if (!SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_TRUE(ret);
    } else {
        ASSERT_FALSE(ret);
    }
}

/**
 * @tc.name: Freeze02
 * @tc.desc: test Freeze displayIds exceed the maximum
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, Freeze02, TestSize.Level1)
{
    std::vector<DisplayId> displayIds;
    for (uint32_t i = 0; i < 33; i++) { // MAX_DISPLAY_SIZE + 1
        displayIds.push_back(i);
    }
    bool ret = DisplayManager::GetInstance().Freeze(displayIds);
    if (!SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_FALSE(ret);
    }
}

/**
 * @tc.name: Freeze03
 * @tc.desc: test Freeze displayIds empty
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, Freeze03, TestSize.Level1)
{
    std::vector<DisplayId> displayIds;
    bool ret = DisplayManager::GetInstance().Freeze(displayIds);
    if (!SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_FALSE(ret);
    }
}

/**
 * @tc.name: Unfreeze01
 * @tc.desc: success
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, Unfreeze01, TestSize.Level1)
{
    std::vector<DisplayId> displayIds;
    displayIds.push_back(0);
    bool ret = DisplayManager::GetInstance().Unfreeze(displayIds);
    if (!SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_TRUE(ret);
    } else {
        ASSERT_FALSE(ret);
    }
}

/**
 * @tc.name: Unfreeze02
 * @tc.desc: test Freeze displayIds exceed the maximum
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, Unfreeze02, TestSize.Level1)
{
    std::vector<DisplayId> displayIds;
    for (uint32_t i = 0; i < 33; i++) { // MAX_DISPLAY_SIZE + 1
        displayIds.push_back(i);
    }

    bool ret = DisplayManager::GetInstance().Unfreeze(displayIds);
    ASSERT_FALSE(ret);
}

/**
 * @tc.name: Unfreeze03
 * @tc.desc: test Freeze displayIds empty
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, Unfreeze03, TestSize.Level1)
{
    std::vector<DisplayId> displayIds;
    bool ret = DisplayManager::GetInstance().Unfreeze(displayIds);
    ASSERT_FALSE(ret);
}

/**
 * @tc.name: RegisterScreenshotListener01
 * @tc.desc: test RegisterScreenshotListener with null listener
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterScreenshotListener01, TestSize.Level1)
{
    DMError ret = DisplayManager::GetInstance().RegisterScreenshotListener(nullptr);
    ASSERT_FALSE(DMError::DM_OK == ret);
}

/**
 * @tc.name: RegisterScreenshotListener02
 * @tc.desc: test RegisterScreenshotListener with null listener
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterScreenshotListener02, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_ERROR_NULLPTR));
    sptr<DisplayManager::IScreenshotListener> listener = new DmMockScreenshotListener();
    DMError ret = DisplayManager::GetInstance().RegisterScreenshotListener(listener);
    ASSERT_FALSE(DMError::DM_OK == ret);
}

/**
 * @tc.name: UnregisterScreenshotListener01
 * @tc.desc: test UnregisterScreenshotListener with null listener
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterScreenshotListener01, TestSize.Level1)
{
    DMError ret = DisplayManager::GetInstance().UnregisterScreenshotListener(nullptr);
    ASSERT_FALSE(DMError::DM_OK == ret);
}

/**
 * @tc.name: UnregisterScreenshotListener02
 * @tc.desc: test UnregisterScreenshotListener with null listener
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterScreenshotListener02, TestSize.Level1)
{
    sptr<DisplayManager::IScreenshotListener> listener = new DmMockScreenshotListener();
    DMError ret = DisplayManager::GetInstance().UnregisterScreenshotListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: OnDisplayCreate01
 * @tc.desc: OnDisplayCreate
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, OnDisplayCreate01, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    sptr<DisplayManager::IDisplayListener> listener = new DmMockDisplayListener();
    DisplayManager::GetInstance().RegisterDisplayListener(listener);
    auto displayManagerListener = DisplayManager::GetInstance().pImpl_->displayManagerListener_;
    ASSERT_NE(displayManagerListener, nullptr);
    displayManagerListener->OnDisplayCreate(nullptr);
    sptr<DisplayInfo> displayInfo = new DisplayInfo();
    displayInfo->SetDisplayId(DISPLAY_ID_INVALID);
    displayManagerListener->OnDisplayCreate(displayInfo);
    displayInfo->SetDisplayId(0);
    displayManagerListener->OnDisplayCreate(displayInfo);
    ASSERT_NE(displayManagerListener->pImpl_, nullptr);
    displayManagerListener->pImpl_ = nullptr;
    displayManagerListener->OnDisplayCreate(displayInfo);
    DisplayManager::GetInstance().pImpl_->displayManagerListener_ = nullptr;
}

/**
 * @tc.name: CheckRectValid
 * @tc.desc: CheckRectValid all
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, CheckRectValid, TestSize.Level1)
{
    int32_t oriHeight = 500;
    int32_t oriWidth = 500;
    Media::Rect rect = {.left = 1, .top = 1, .width = 1, .height = 1};
    bool ret = DisplayManager::GetInstance().pImpl_->CheckRectValid(rect, oriHeight, oriWidth);
    ASSERT_TRUE(ret);
    rect.left = -1;
    ret = DisplayManager::GetInstance().pImpl_->CheckRectValid(rect, oriHeight, oriWidth);
    ASSERT_FALSE(ret);
    rect.left = 1;
    rect.top = -1;
    ret = DisplayManager::GetInstance().pImpl_->CheckRectValid(rect, oriHeight, oriWidth);
    ASSERT_FALSE(ret);
    rect.top = 1;
    rect.width = -1;
    ret = DisplayManager::GetInstance().pImpl_->CheckRectValid(rect, oriHeight, oriWidth);
    ASSERT_FALSE(ret);
    rect.width = 1;
    rect.height = -1;
    ret = DisplayManager::GetInstance().pImpl_->CheckRectValid(rect, oriHeight, oriWidth);
    ASSERT_FALSE(ret);
    rect.width = 500;
    rect.height = 1;
    ret = DisplayManager::GetInstance().pImpl_->CheckRectValid(rect, oriHeight, oriWidth);
    ASSERT_FALSE(ret);
    rect.width = 1;
    rect.height = 500;
    ret = DisplayManager::GetInstance().pImpl_->CheckRectValid(rect, oriHeight, oriWidth);
    ASSERT_FALSE(ret);
}

/**
 * @tc.name: CheckSizeValid
 * @tc.desc: CheckSizeValid all
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, CheckSizeValid, TestSize.Level1)
{
    int32_t oriHeight = 500;
    int32_t oriWidth = 500;
    Media::Size size = {.width = 1, .height = 1};
    bool ret = DisplayManager::GetInstance().pImpl_->CheckSizeValid(size, oriHeight, oriWidth);
    ASSERT_TRUE(ret);
    size.width = -1;
    ret = DisplayManager::GetInstance().pImpl_->CheckSizeValid(size, oriHeight, oriWidth);
    ASSERT_FALSE(ret);
    size.width = 1;
    size.height = -1;
    ret = DisplayManager::GetInstance().pImpl_->CheckSizeValid(size, oriHeight, oriWidth);
    ASSERT_FALSE(ret);
    size.width = DisplayManager::MAX_RESOLUTION_SIZE_SCREENSHOT + 1;
    size.height = 1;
    ret = DisplayManager::GetInstance().pImpl_->CheckSizeValid(size, oriHeight, oriWidth);
    ASSERT_FALSE(ret);
    size.width = DisplayManager::MAX_RESOLUTION_SIZE_SCREENSHOT;
    size.height = DisplayManager::MAX_RESOLUTION_SIZE_SCREENSHOT + 1;
    ret = DisplayManager::GetInstance().pImpl_->CheckSizeValid(size, oriHeight, oriWidth);
    ASSERT_FALSE(ret);
}

/**
 * @tc.name: ImplGetDefaultDisplay01
 * @tc.desc: Impl GetDefaultDisplay nullptr
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ImplGetDefaultDisplay01, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    int32_t defaultUserId = CONCURRENT_USER_ID_DEFAULT;
    EXPECT_CALL(m->Mock(), GetDefaultDisplayInfo(defaultUserId)).Times(1).WillOnce(Return(nullptr));
    sptr<Display> display = DisplayManager::GetInstance().pImpl_->GetDefaultDisplay();
    ASSERT_EQ(display, nullptr);
}

/**
 * @tc.name: GetDisplayByScreen
 * @tc.desc: for interface coverage & check GetDisplayByScreen
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetDisplayByScreen, TestSize.Level1)
{
    auto& displayManager = DisplayManager::GetInstance();
    sptr<Display> display = displayManager.GetDisplayByScreen(SCREEN_ID_INVALID);
    ASSERT_EQ(display, nullptr);

    sptr<DisplayInfo> displayInfo = new DisplayInfo();
    displayInfo->SetDisplayId(DISPLAY_ID_INVALID);
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), GetDisplayInfoByScreenId(_)).Times(1).WillOnce(Return(displayInfo));
    display = displayManager.GetDisplayByScreen(1);
    ASSERT_EQ(display, nullptr);
}

/**
 * @tc.name: ImplGetDefaultDisplaySync
 * @tc.desc: Impl GetDefaultDisplaySync nullptr
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ImplGetDefaultDisplaySync, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    int32_t defaultUserId = CONCURRENT_USER_ID_DEFAULT;
    EXPECT_CALL(m->Mock(), GetDefaultDisplayInfo(defaultUserId)).Times(6).WillRepeatedly(Return(nullptr));
    sptr<Display> display = DisplayManager::GetInstance().GetDefaultDisplaySync();
    ASSERT_EQ(display, nullptr);
}

/**
 * @tc.name: GetScreenBrightness
 * @tc.desc: GetScreenBrightness fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenBrightness, TestSize.Level1)
{
    uint64_t screenId = 2;
    auto ret = DisplayManager::GetInstance().GetScreenBrightness(screenId);
    ASSERT_FALSE(ret == 1);
}

/**
 * @tc.name: GetDisplayById
 * @tc.desc: GetDisplayById fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetDisplayById, TestSize.Level1)
{
    DisplayId displayId = -1;
    g_dmIsDestroyed = true;
    auto ret = DisplayManager::GetInstance().GetDisplayById(displayId);
    ASSERT_EQ(ret, nullptr);
}

/**
 * @tc.name: GetDisplayByIdWithGetActualInfo
 * @tc.desc: GetDisplayById with isGetActualInfo parameter
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetDisplayByIdWithGetActualInfo, TestSize.Level1)
{
    DisplayId displayId = -1;
    g_dmIsDestroyed = true;
    auto ret = DisplayManager::GetInstance().GetDisplayById(displayId, true);
    ASSERT_EQ(ret, nullptr);
}

/**
 * @tc.name: GetVisibleAreaDisplayInfoById
 * @tc.desc: GetVisibleAreaDisplayInfoById fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetVisibleAreaDisplayInfoById, TestSize.Level1)
{
    DisplayId displayId = -1;
    g_dmIsDestroyed = true;
    auto ret = DisplayManager::GetInstance().GetVisibleAreaDisplayInfoById(displayId);
    ASSERT_EQ(ret, nullptr);
}

/**
 * @tc.name: RegisterPrivateWindowListener
 * @tc.desc: RegisterPrivateWindowListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterPrivateWindowListener01, TestSize.Level1)
{
    sptr<DisplayManager::IPrivateWindowListener> listener;
    auto ret = DisplayManager::GetInstance().RegisterPrivateWindowListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: RegisterPrivateWindowListener
 * @tc.desc: RegisterPrivateWindowListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterPrivateWindowListener02, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_ERROR_IPC_FAILED));
    sptr<DisplayManager::IPrivateWindowListener> listener = new DmMockPrivateWindowListener();
    auto ret = DisplayManager::GetInstance().RegisterPrivateWindowListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
}

/**
 * @tc.name: UnregisterPrivateWindowListener
 * @tc.desc: UnregisterPrivateWindowListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterPrivateWindowListener, TestSize.Level1)
{
    sptr<DisplayManager::IPrivateWindowListener> listener = nullptr;
    auto ret = DisplayManager::GetInstance().UnregisterPrivateWindowListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: ImplUnregisterPrivateWindowListener
 * @tc.desc: ImplUnregisterPrivateWindowListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ImplUnregisterPrivateWindowListener, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);
    sptr<DisplayManager::IPrivateWindowListener> listener;
    auto ret = impl.UnregisterPrivateWindowListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: RegisterPrivateWindowListChangeListener
 * @tc.desc: RegisterPrivateWindowListChangeListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterPrivateWindowListChangeListener, TestSize.Level1)
{
    sptr<DisplayManager::IPrivateWindowListChangeListener> listener;
    auto ret = DisplayManager::GetInstance().RegisterPrivateWindowListChangeListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IPrivateWindowListChangeListener();
    ret = DisplayManager::GetInstance().RegisterPrivateWindowListChangeListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->RegisterPrivateWindowListChangeListener(listener));
    listener.clear();
}

/**
 * @tc.name: UnregisterPrivateWindowListChangeListener
 * @tc.desc: UnregisterPrivateWindowListChangeListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterPrivateWindowListChangeListener, TestSize.Level1)
{
    sptr<DisplayManager::IPrivateWindowListChangeListener> listener = nullptr;
    auto ret = DisplayManager::GetInstance().UnregisterPrivateWindowListChangeListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IPrivateWindowListChangeListener();
    ret = DisplayManager::GetInstance().UnregisterPrivateWindowListChangeListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->UnregisterPrivateWindowListChangeListener(listener));
    listener.clear();
}

/**
 * @tc.name: ImplRegisterPrivateWindowListChangeListener
 * @tc.desc: ImplRegisterPrivateWindowListChangeListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ImplRegisterPrivateWindowListChangeListener01, TestSize.Level1)
{
    std::recursive_mutex mutex;
    sptr<DisplayManager::Impl> impl_;
    sptr<DisplayManager::IPrivateWindowListChangeListener> listener;
    DisplayManager::GetInstance().pImpl_->privateWindowListChangeListenerAgent_ = nullptr;
    sptr<DisplayManager::Impl::DisplayManagerPrivateWindowListAgent> privateWindowListChangeListenerAgent =
        new DisplayManager::Impl::DisplayManagerPrivateWindowListAgent(impl_);
    auto ret = DisplayManager::GetInstance().pImpl_->RegisterPrivateWindowListChangeListener(listener);
    ASSERT_EQ(ret, SingletonContainer::Get<DisplayManagerAdapter>().RegisterDisplayManagerAgent(
            privateWindowListChangeListenerAgent,
            DisplayManagerAgentType::PRIVATE_WINDOW_LIST_LISTENER));
    listener = nullptr;
    privateWindowListChangeListenerAgent.clear();
}

/**
 * @tc.name: ImplRegisterPrivateWindowListChangeListener
 * @tc.desc: ImplRegisterPrivateWindowListChangeListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ImplRegisterPrivateWindowListChangeListener02, TestSize.Level1)
{
    std::recursive_mutex mutex;
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_ERROR_IPC_FAILED));
    sptr<DisplayManager::Impl> impl_;
    sptr<DisplayManager::IPrivateWindowListChangeListener> listener;
    DisplayManager::GetInstance().pImpl_->privateWindowListChangeListenerAgent_ = nullptr;
    sptr<DisplayManager::Impl::DisplayManagerPrivateWindowListAgent> privateWindowListChangeListenerAgent =
        new DisplayManager::Impl::DisplayManagerPrivateWindowListAgent(impl_);
    auto ret = DisplayManager::GetInstance().pImpl_->RegisterPrivateWindowListChangeListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    listener = nullptr;
    privateWindowListChangeListenerAgent.clear();
}

/**
 * @tc.name: ImplUnregisterPrivateWindowListChangeListener
 * @tc.desc: ImplUnregisterPrivateWindowListChangeListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ImplUnregisterPrivateWindowListChangeListener, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);
    sptr<DisplayManager::IPrivateWindowListChangeListener> listener;
    auto ret = impl.UnregisterPrivateWindowListChangeListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: ImplUnregisterFoldStatusListener
 * @tc.desc: ImplUnregisterFoldStatusListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ImplUnregisterFoldStatusListener, TestSize.Level1)
{
    sptr<DisplayManager::IFoldStatusListener> listener;
    auto ret = DisplayManager::GetInstance().pImpl_->UnregisterFoldStatusListener(listener);
    ASSERT_NE(ret, DMError::DM_OK);
    listener.clear();
}

/**
 * @tc.name: RegisterFoldStatusListener
 * @tc.desc: RegisterFoldStatusListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterFoldStatusListener, TestSize.Level1)
{
    sptr<DisplayManager::IFoldStatusListener> listener;
    auto ret = DisplayManager::GetInstance().RegisterFoldStatusListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IFoldStatusListener();
    ret = DisplayManager::GetInstance().RegisterFoldStatusListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->RegisterFoldStatusListener(listener));
    listener.clear();
}

/**
 * @tc.name: ImplRegisterFoldStatusListener
 * @tc.desc: ImplRegisterFoldStatusListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ImplRegisterFoldStatusListener, TestSize.Level1)
{
    sptr<DisplayManager::IFoldStatusListener> listener;
    sptr<DisplayManager::Impl> impl_;
    DisplayManager::GetInstance().pImpl_->foldStatusListenerAgent_ = nullptr;
    sptr<DisplayManager::Impl::DisplayManagerFoldStatusAgent> foldStatusListenerAgent =
        new DisplayManager::Impl::DisplayManagerFoldStatusAgent(impl_);
    auto ret = DisplayManager::GetInstance().pImpl_->RegisterFoldStatusListener(listener);
    ASSERT_EQ(ret, SingletonContainer::Get<DisplayManagerAdapter>().RegisterDisplayManagerAgent(
            foldStatusListenerAgent,
            DisplayManagerAgentType::FOLD_STATUS_CHANGED_LISTENER));
    listener = nullptr;
    foldStatusListenerAgent.clear();
}

/**
 * @tc.name: UnregisterFoldStatusListener
 * @tc.desc: UnregisterFoldStatusListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterFoldStatusListener, TestSize.Level1)
{
    sptr<DisplayManager::IFoldStatusListener> listener;
    auto ret = DisplayManager::GetInstance().UnregisterFoldStatusListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IFoldStatusListener();
    ret = DisplayManager::GetInstance().UnregisterFoldStatusListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->UnregisterFoldStatusListener(listener));
    listener.clear();
}

/**
 * @tc.name: RegisterDisplayModeListener
 * @tc.desc: RegisterDisplayModeListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterDisplayModeListener, TestSize.Level1)
{
    sptr<DisplayManager::IDisplayModeListener> listener;
    auto ret = DisplayManager::GetInstance().RegisterDisplayModeListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IDisplayModeListener();
    ret = DisplayManager::GetInstance().RegisterDisplayModeListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->RegisterDisplayModeListener(listener));
    listener.clear();
}

/**
 * @tc.name: ImplRegisterDisplayModeListener
 * @tc.desc: ImplRegisterDisplayModeListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ImplRegisterDisplayModeListener, TestSize.Level1)
{
    sptr<DisplayManager::IDisplayModeListener> listener;
    DisplayManager::GetInstance().pImpl_->displayModeListenerAgent_ = nullptr;
    sptr<DisplayManager::Impl> impl_;
    sptr<DisplayManager::Impl::DisplayManagerDisplayModeAgent> displayModeListenerAgent =
        new DisplayManager::Impl::DisplayManagerDisplayModeAgent(impl_);
    auto ret = DisplayManager::GetInstance().pImpl_->RegisterDisplayModeListener(listener);
    ASSERT_EQ(ret, SingletonContainer::Get<DisplayManagerAdapter>().RegisterDisplayManagerAgent(
            displayModeListenerAgent,
            DisplayManagerAgentType::DISPLAY_MODE_CHANGED_LISTENER));
    listener.clear();
    displayModeListenerAgent.clear();
}

/**
 * @tc.name: UnregisterDisplayModeListener
 * @tc.desc: UnregisterDisplayModeListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterDisplayModeListener, TestSize.Level1)
{
    sptr<DisplayManager::IDisplayModeListener> listener;
    auto ret = DisplayManager::GetInstance().UnregisterDisplayModeListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IDisplayModeListener();
    ret = DisplayManager::GetInstance().UnregisterDisplayModeListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->UnregisterDisplayModeListener(listener));
    listener.clear();
}

/**
 * @tc.name: ImplUnregisterDisplayModeListener
 * @tc.desc: ImplUnregisterDisplayModeListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ImplUnregisterDisplayModeListener, TestSize.Level1)
{
    sptr<DisplayManager::IDisplayModeListener> listener;
    auto ret = DisplayManager::GetInstance().pImpl_->UnregisterDisplayModeListener(listener);
    ASSERT_EQ(ret, DMError::DM_OK);
    listener.clear();
}

/**
 * @tc.name: OnDisplayCreate02
 * @tc.desc: OnDisplayCreate
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, OnDisplayCreate02, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    sptr<DisplayManager::IDisplayListener> listener = new DmMockDisplayListener();
    DisplayManager::GetInstance().RegisterDisplayListener(listener);
    auto displayManagerListener = DisplayManager::GetInstance().pImpl_->displayManagerListener_;
    ASSERT_NE(displayManagerListener, nullptr);

    sptr<DisplayInfo> displayInfo = nullptr;
    displayManagerListener->OnDisplayCreate(displayInfo);
    ASSERT_NE(displayManagerListener->pImpl_, nullptr);
}

/**
 * @tc.name: RegisterDisplayListener
 * @tc.desc: RegisterDisplayListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterDisplayListener, TestSize.Level1)
{
    sptr<DisplayManager::IDisplayListener> listener = new DmMockDisplayListener();
    bool hasPrivate = true;
    DisplayManager::GetInstance().pImpl_->NotifyPrivateWindowStateChanged(hasPrivate);
    auto ret = DisplayManager::GetInstance().RegisterDisplayListener(listener);
    ASSERT_EQ(ret, DMError::DM_OK);
}

/**
 * @tc.name: UnregisterDisplayListener
 * @tc.desc: UnregisterDisplayListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterDisplayListener, TestSize.Level1)
{
    sptr<DisplayManager::IDisplayListener> listener = new DmMockDisplayListener();
    sptr<DisplayManager::Impl> impl_;
    auto ret = DisplayManager::GetInstance().UnregisterDisplayListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: HasPrivateWindow
 * @tc.desc: HasPrivateWindow fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, HasPrivateWindow, TestSize.Level1)
{
    sptr<DisplayManager::IDisplayListener> listener = new DmMockDisplayListener();
    bool hasPrivateWindow = false;
    auto ret = DisplayManager::GetInstance().HasPrivateWindow(0, hasPrivateWindow);
    ASSERT_EQ(ret, DMError::DM_OK);
}

/**
 * @tc.name: HasPrivateWindow02
 * @tc.desc: HasPrivateWindow fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, HasPrivateWindow02, TestSize.Level1)
{
    sptr<DisplayManager::IDisplayListener> listener = new DmMockDisplayListener();
    sptr<DisplayManager::Impl> impl_;
    bool hasPrivateWindow = false;
    auto ret = DisplayManager::GetInstance().pImpl_->HasPrivateWindow(0, hasPrivateWindow);
    ASSERT_EQ(ret, DMError::DM_OK);
}

/**
 * @tc.name: IsFoldable
 * @tc.desc: IsFoldable all
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, IsFoldable, TestSize.Level1)
{
    bool ret = DisplayManager::GetInstance().IsFoldable();
    ASSERT_FALSE(ret);
}

/**
 * @tc.name: IsFoldable
 * @tc.desc: IsFoldable fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, IsFoldable01, TestSize.Level1)
{
    sptr<DisplayManager::IDisplayListener> listener = new DmMockDisplayListener();
    FoldDisplayMode mode = FoldDisplayMode{0};
    DisplayManager::GetInstance().SetFoldDisplayMode(mode);
    DisplayManager::GetInstance().SetFoldStatusLocked(false);
    sptr<DisplayManager::Impl> impl_;
    auto ret = DisplayManager::GetInstance().pImpl_->IsFoldable();
    ASSERT_FALSE(ret);
}

/**
 * @tc.name: AddSurfaceNodeToDisplay
 * @tc.desc: AddSurfaceNodeToDisplay fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, AddSurfaceNodeToDisplay, TestSize.Level1)
{
    sptr<DisplayManager::IDisplayListener> listener = new DmMockDisplayListener();
    std::shared_ptr<class RSSurfaceNode> surfaceNode;
    auto ret = DisplayManager::GetInstance().AddSurfaceNodeToDisplay(0, surfaceNode);
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(ret, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: RemoveSurfaceNodeFromDisplay
 * @tc.desc: RemoveSurfaceNodeFromDisplay fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RemoveSurfaceNodeFromDisplay, TestSize.Level1)
{
    sptr<DisplayManager::IDisplayListener> listener = new DmMockDisplayListener();
    std::shared_ptr<class RSSurfaceNode> surfaceNode;
    DisplayManager::GetInstance().OnRemoteDied();
    auto ret = DisplayManager::GetInstance().RemoveSurfaceNodeFromDisplay(0, surfaceNode);
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(ret, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: RegisterFoldAngleListener01
 * @tc.desc: RegisterFoldAngleListener01 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterFoldAngleListener01, TestSize.Level1)
{
    sptr<DisplayManager::IFoldAngleListener> listener = nullptr;
    auto ret = DisplayManager::GetInstance().RegisterFoldAngleListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IFoldAngleListener();
    ret = DisplayManager::GetInstance().RegisterFoldAngleListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->RegisterFoldAngleListener(listener));
    listener.clear();
}

/**
 * @tc.name: RegisterFoldAngleListener02
 * @tc.desc: RegisterFoldAngleListener01 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterFoldAngleListener02, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_ERROR_IPC_FAILED));
    DisplayManager::GetInstance().pImpl_->foldAngleListenerAgent_ = nullptr;
    sptr<DisplayManager::IFoldAngleListener> listener = new DmMockFoldAngleListener();
    auto ret = DisplayManager::GetInstance().RegisterFoldAngleListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    listener.clear();
}

/**
 * @tc.name: UnregisterFoldAngleListener01
 * @tc.desc: UnregisterFoldAngleListener01 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterFoldAngleListener01, TestSize.Level1)
{
    sptr<DisplayManager::IFoldAngleListener> listener;
    auto ret = DisplayManager::GetInstance().UnregisterFoldAngleListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IFoldAngleListener();
    ret = DisplayManager::GetInstance().UnregisterFoldAngleListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->UnregisterFoldAngleListener(listener));
    listener.clear();
}

/**
 * @tc.name: UnregisterFoldAngleListener02
 * @tc.desc: UnregisterFoldAngleListener02 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterFoldAngleListener02, TestSize.Level1)
{
    ASSERT_FALSE(DisplayManager::GetInstance().pImpl_->foldAngleListeners_.empty());
    sptr<DisplayManager::IFoldAngleListener> listener = new DisplayManager::IFoldAngleListener();
    DisplayManager::GetInstance().RegisterFoldAngleListener(listener);
    auto ret = DisplayManager::GetInstance().UnregisterFoldAngleListener(listener);
    ASSERT_EQ(ret, DMError::DM_OK);
    listener.clear();
}

/**
 * @tc.name: UnregisterFoldAngleListener03
 * @tc.desc: UnregisterFoldAngleListener03 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterFoldAngleListener03, TestSize.Level1)
{
    ASSERT_FALSE(DisplayManager::GetInstance().pImpl_->foldAngleListeners_.empty());
    DisplayManager::GetInstance().pImpl_->foldAngleListeners_.clear();
    sptr<DisplayManager::IFoldAngleListener> listener = new DisplayManager::IFoldAngleListener();
    DisplayManager::GetInstance().RegisterFoldAngleListener(listener);
    auto ret = DisplayManager::GetInstance().UnregisterFoldAngleListener(listener);
    ASSERT_EQ(ret, DMError::DM_OK);
    listener.clear();
}

/**
 * @tc.name: RegisterCaptureStatusListener01
 * @tc.desc: RegisterCaptureStatusListener01 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterCaptureStatusListener01, TestSize.Level1)
{
    sptr<DisplayManager::ICaptureStatusListener> listener = nullptr;
    auto ret = DisplayManager::GetInstance().RegisterCaptureStatusListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::ICaptureStatusListener();
    ret = DisplayManager::GetInstance().RegisterCaptureStatusListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->RegisterCaptureStatusListener(listener));
    listener.clear();
}

/**
 * @tc.name: RegisterCaptureStatusListener02
 * @tc.desc: RegisterCaptureStatusListener02 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterCaptureStatusListener02, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_ERROR_IPC_FAILED));
    DisplayManager::GetInstance().pImpl_->captureStatusListenerAgent_ = nullptr;
    sptr<DisplayManager::ICaptureStatusListener> listener = new DisplayManager::ICaptureStatusListener();
    auto ret = DisplayManager::GetInstance().RegisterCaptureStatusListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    listener.clear();
}

/**
 * @tc.name: UnregisterCaptureStatusListener01
 * @tc.desc: UnregisterCaptureStatusListener01 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterCaptureStatusListener01, TestSize.Level1)
{
    sptr<DisplayManager::ICaptureStatusListener> listener;
    auto ret = DisplayManager::GetInstance().UnregisterCaptureStatusListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::ICaptureStatusListener();
    ret = DisplayManager::GetInstance().UnregisterCaptureStatusListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->UnregisterCaptureStatusListener(listener));
    listener.clear();
}

/**
 * @tc.name: UnregisterCaptureStatusListener02
 * @tc.desc: UnregisterCaptureStatusListener02 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterCaptureStatusListener02, TestSize.Level1)
{
    ASSERT_FALSE(DisplayManager::GetInstance().pImpl_->captureStatusListeners_.empty());
    sptr<DisplayManager::ICaptureStatusListener> listener = new DisplayManager::ICaptureStatusListener();
    DisplayManager::GetInstance().RegisterCaptureStatusListener(listener);
    auto ret = DisplayManager::GetInstance().UnregisterCaptureStatusListener(listener);
    ASSERT_EQ(ret, DMError::DM_OK);
    listener.clear();
}

/**
 * @tc.name: UnregisterCaptureStatusListener03
 * @tc.desc: UnregisterCaptureStatusListener03 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterCaptureStatusListener03, TestSize.Level1)
{
    ASSERT_FALSE(DisplayManager::GetInstance().pImpl_->captureStatusListeners_.empty());
    DisplayManager::GetInstance().pImpl_->captureStatusListeners_.clear();
    sptr<DisplayManager::ICaptureStatusListener> listener = new DisplayManager::ICaptureStatusListener();
    DisplayManager::GetInstance().RegisterCaptureStatusListener(listener);
    auto ret = DisplayManager::GetInstance().UnregisterCaptureStatusListener(listener);
    ASSERT_EQ(ret, DMError::DM_OK);
    listener.clear();
}

/**
 * @tc.name: RegisterDisplayUpdateListener01
 * @tc.desc: RegisterDisplayUpdateListener01 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterDisplayUpdateListener01, TestSize.Level1)
{
    sptr<DisplayManager::IDisplayUpdateListener> listener = nullptr;
    auto ret = DisplayManager::GetInstance().RegisterDisplayUpdateListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IDisplayUpdateListener();
    ret = DisplayManager::GetInstance().RegisterDisplayUpdateListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->RegisterDisplayUpdateListener(listener));
    listener.clear();
}

/**
 * @tc.name: IsCaptured01
 * @tc.desc: IsCaptured01 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, IsCaptured01, TestSize.Level1)
{
    auto ret = DisplayManager::GetInstance().IsCaptured();
    ASSERT_FALSE(ret);
}

/**
 * @tc.name: IsCapturedByBundleNameList01
 * @tc.desc: IsCapturedByBundleNameList01 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, IsCapturedByBundleNameList01, TestSize.Level1)
{
    std::vector<std::string> bundleNameList;
    auto ret = DisplayManager::GetInstance().IsCapturedByBundleNameList(bundleNameList);
    ASSERT_FALSE(ret);
}

/**
 * @tc.name: isinsideof
 * @tc.desc: isinside0f fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, isinsideof, TestSize.Level1)
{
    DMRect rect = {2, 2, 2, 2};
    DMRect rect1 = {2, 2, 2, 2};
    ASSERT_EQ(rect.IsInsideOf(rect1), true);
}

/**
 * @tc.name: GetAllDisplayPhysicalResolution
 * @tc.desc: GetAllDisplayPhysicalResolution test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetAllDisplayPhysicalResolution, TestSize.Level1)
{
    std::vector<DisplayPhysicalResolution> allSize = DisplayManager::GetInstance().GetAllDisplayPhysicalResolution();
    ASSERT_TRUE(!allSize.empty());
}

/**
 * @tc.name: ClearDisplayStateCallback
 * @tc.desc: ClearDisplayStateCallback test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ClearDisplayStateCallback, TestSize.Level1)
{
    DisplayManager::GetInstance().pImpl_->ClearDisplayStateCallback();
    ASSERT_TRUE(DisplayManager::GetInstance().pImpl_->displayStateAgent_ == nullptr);
}

/**
 * @tc.name: ClearFoldStatusCallback
 * @tc.desc: ClearFoldStatusCallback test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ClearFoldStatusCallback, TestSize.Level1)
{
    DisplayManager::GetInstance().pImpl_->ClearFoldStatusCallback();
    ASSERT_TRUE(DisplayManager::GetInstance().pImpl_->foldStatusListenerAgent_ == nullptr);
}

/**
 * @tc.name: ClearFoldAngleCallback
 * @tc.desc: ClearFoldAngleCallback test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ClearFoldAngleCallback, TestSize.Level1)
{
    DisplayManager::GetInstance().pImpl_->ClearFoldAngleCallback();
    ASSERT_TRUE(DisplayManager::GetInstance().pImpl_->foldAngleListenerAgent_ == nullptr);
}

/**
 * @tc.name: ClearCaptureStatusCallback
 * @tc.desc: ClearCaptureStatusCallback test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ClearCaptureStatusCallback, TestSize.Level1)
{
    DisplayManager::GetInstance().pImpl_->ClearCaptureStatusCallback();
    ASSERT_TRUE(DisplayManager::GetInstance().pImpl_->captureStatusListenerAgent_ == nullptr);
}

/**
 * @tc.name: ClearDisplayModeCallback
 * @tc.desc: ClearDisplayModeCallback test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ClearDisplayModeCallback01, TestSize.Level1)
{
    DisplayManager::GetInstance().pImpl_->ClearDisplayModeCallback();
    ASSERT_TRUE(DisplayManager::GetInstance().pImpl_->displayModeListenerAgent_ == nullptr);
}

/**
 * @tc.name: ClearDisplayModeCallback
 * @tc.desc: ClearDisplayModeCallback test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ClearDisplayModeCallback02, TestSize.Level1)
{
    sptr<DisplayManager::IDisplayModeListener> listener = new DisplayManager::IDisplayModeListener();
    DisplayManager::GetInstance().RegisterDisplayModeListener(listener);
    DisplayManager::GetInstance().pImpl_->ClearDisplayModeCallback();
    ASSERT_TRUE(DisplayManager::GetInstance().pImpl_->displayModeListenerAgent_ == nullptr);
}

/**
 * @tc.name: GetDisplayByScreenId
 * @tc.desc: GetDisplayByScreenId test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetDisplayByScreenId, TestSize.Level1)
{
    ScreenId screenId = -1;
    auto ret = DisplayManager::GetInstance().pImpl_->GetDisplayByScreenId(screenId);
    ASSERT_TRUE(ret == nullptr);
}

/**
 * @tc.name: UnregisterDisplayUpdateListener
 * @tc.desc: UnregisterDisplayUpdateListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterDisplayUpdateListener, TestSize.Level1)
{
    sptr<DisplayManager::IDisplayUpdateListener> listener;
    auto ret = DisplayManager::GetInstance().UnregisterDisplayUpdateListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IDisplayUpdateListener();
    ret = DisplayManager::GetInstance().UnregisterDisplayUpdateListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->UnregisterDisplayUpdateListener(listener));
    listener.clear();
}

/**
 * @tc.name: RegisterAvailableAreaListener
 * @tc.desc: RegisterAvailableAreaListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterAvailableAreaListener, TestSize.Level1)
{
    sptr<DisplayManager::IAvailableAreaListener> listener;
    auto ret = DisplayManager::GetInstance().RegisterAvailableAreaListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IAvailableAreaListener();
    ret = DisplayManager::GetInstance().RegisterAvailableAreaListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->RegisterAvailableAreaListener(listener));
    listener.clear();
}

/**
 * @tc.name: UnregisterAvailableAreaListener
 * @tc.desc: UnregisterAvailableAreaListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterAvailableAreaListener, TestSize.Level1)
{
    sptr<DisplayManager::IAvailableAreaListener> listener;
    auto ret = DisplayManager::GetInstance().UnregisterAvailableAreaListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IAvailableAreaListener();
    ret = DisplayManager::GetInstance().UnregisterAvailableAreaListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->UnregisterAvailableAreaListener(listener));
    listener.clear();
}

/**
 * @tc.name: GetDisplayInfoSrting
 * @tc.desc: GetDisplayInfoSrting fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetDisplayInfoSrting, TestSize.Level1)
{
    sptr<DisplayInfo> displayInfo = nullptr;
    auto ret =DisplayManager::GetInstance().pImpl_->GetDisplayInfoSrting(displayInfo);
    ASSERT_EQ(displayInfo, nullptr);
}

/**
 * @tc.name: OnRemoteDied
 * @tc.desc: OnRemoteDied fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, OnRemoteDied, TestSize.Level1)
{
    g_dmIsDestroyed = true;
    DisplayManager::GetInstance().OnRemoteDied();
    ASSERT_EQ(g_dmIsDestroyed, true);
}

/**
 * @tc.name: SetDisplayScale
 * @tc.desc: SetDisplayScale test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, SetDisplayScale, TestSize.Level1)
{
    DisplayManager& displayManager = DisplayManager::GetInstance();
    ASSERT_NE(displayManager.pImpl_, nullptr);
    const float scaleX = 1.0f;
    const float scaleY = 1.0f;
    const float pivotX = 0.5f;
    const float pivotY = 0.5f;
    sptr<Display> display = displayManager.GetDefaultDisplay();
    ASSERT_NE(display, nullptr);
    ScreenId screenId = display->GetScreenId();
    displayManager.SetDisplayScale(screenId, scaleX, scaleY, pivotX, pivotY);
}

/**
 * @tc.name: Clear
 * @tc.desc: Clear test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, Clear01, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    EXPECT_CALL(m->Mock(), UnregisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    DisplayManager::GetInstance().pImpl_->displayManagerListener_ = nullptr;
    sptr<DisplayManager::IDisplayListener> listener = new DmMockDisplayListener();
    DisplayManager::GetInstance().RegisterDisplayListener(listener);
    auto displayManagerListener = DisplayManager::GetInstance().pImpl_->displayManagerListener_;
    ASSERT_NE(displayManagerListener, nullptr);
    DisplayManager::GetInstance().pImpl_->Clear();
    ASSERT_EQ(DisplayManager::GetInstance().pImpl_->displayManagerListener_, nullptr);
}

/**
 * @tc.name: Clear
 * @tc.desc: Clear test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, Clear02, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    EXPECT_CALL(m->Mock(), UnregisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    DisplayManager::GetInstance().pImpl_->powerEventListenerAgent_ = nullptr;
    sptr<IDisplayPowerEventListener> listener = new DmMockDisplayPowerEventListener();
    DisplayManager::GetInstance().RegisterDisplayPowerEventListener(listener);
    auto powerEventListenerAgent = DisplayManager::GetInstance().pImpl_->powerEventListenerAgent_;
    ASSERT_NE(powerEventListenerAgent, nullptr);
    DisplayManager::GetInstance().pImpl_->Clear();
    ASSERT_EQ(DisplayManager::GetInstance().pImpl_->powerEventListenerAgent_, nullptr);
}

/**
 * @tc.name: NotifyCaptureStatusChanged
 * @tc.desc: NotifyCaptureStatusChanged fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, NotifyCaptureStatusChanged, TestSize.Level1)
{
    DisplayManager::GetInstance().pImpl_->displayModeListenerAgent_ = nullptr;
    sptr<DisplayManager::Impl> impl_;
    sptr<DisplayManager::Impl::DisplayManagerDisplayModeAgent> displayModeListenerAgent =
        new DisplayManager::Impl::DisplayManagerDisplayModeAgent(impl_);
    bool isCapture = true;
    DisplayManager::GetInstance().pImpl_->NotifyCaptureStatusChanged(isCapture);
    ASSERT_EQ(DisplayManager::GetInstance().pImpl_->powerEventListenerAgent_, nullptr);
}

/**
 * @tc.name: NotifyCaptureStatusChanged01
 * @tc.desc: NotifyCaptureStatusChanged01 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, NotifyCaptureStatusChanged01, TestSize.Level1)
{
    DisplayManager::GetInstance().pImpl_->displayModeListenerAgent_ = nullptr;
    sptr<DisplayManager::Impl> impl_;
    sptr<DisplayManager::Impl::DisplayManagerDisplayModeAgent> displayModeListenerAgent =
        new DisplayManager::Impl::DisplayManagerDisplayModeAgent(impl_);
    bool isCapture = true;
    DisplayManager::GetInstance().pImpl_->NotifyCaptureStatusChanged(isCapture);
    ASSERT_EQ(DisplayManager::GetInstance().pImpl_->powerEventListenerAgent_, nullptr);
}

/**
 * @tc.name: RegisterFoldAngleListener03
 * @tc.desc: RegisterFoldAngleListener03 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterFoldAngleListener03, TestSize.Level1)
{
    sptr<DisplayManager::IFoldAngleListener> listener = nullptr;
    auto ret = DisplayManager::GetInstance().RegisterFoldAngleListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IFoldAngleListener();
    ret = DisplayManager::GetInstance().RegisterFoldAngleListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->RegisterFoldAngleListener(listener));
    listener.clear();
}

/**
 * @tc.name: RegisterFoldAngleListener04
 * @tc.desc: RegisterFoldAngleListener04 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterFoldAngleListener04, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_ERROR_IPC_FAILED));
    DisplayManager::GetInstance().pImpl_->foldAngleListenerAgent_ = nullptr;
    sptr<DisplayManager::IFoldAngleListener> listener = new DmMockFoldAngleListener();
    auto ret = DisplayManager::GetInstance().RegisterFoldAngleListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    listener.clear();
}

/**
 * @tc.name: UnregisterFoldAngleListener04
 * @tc.desc: UnregisterFoldAngleListener04 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterFoldAngleListener04, TestSize.Level1)
{
    sptr<DisplayManager::IFoldAngleListener> listener;
    auto ret = DisplayManager::GetInstance().UnregisterFoldAngleListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IFoldAngleListener();
    ret = DisplayManager::GetInstance().UnregisterFoldAngleListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->UnregisterFoldAngleListener(listener));
    listener.clear();
}

/**
 * @tc.name: UnregisterFoldAngleListener05
 * @tc.desc: UnregisterFoldAngleListener05 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterFoldAngleListener05, TestSize.Level1)
{
    ASSERT_FALSE(DisplayManager::GetInstance().pImpl_->foldAngleListeners_.empty());
    sptr<DisplayManager::IFoldAngleListener> listener = new DisplayManager::IFoldAngleListener();
    DisplayManager::GetInstance().RegisterFoldAngleListener(listener);
    auto ret = DisplayManager::GetInstance().UnregisterFoldAngleListener(listener);
    ASSERT_EQ(ret, DMError::DM_OK);
    listener.clear();
}

/**
 * @tc.name: UnregisterFoldAngleListener06
 * @tc.desc: UnregisterFoldAngleListener06 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterFoldAngleListener06, TestSize.Level1)
{
    ASSERT_FALSE(DisplayManager::GetInstance().pImpl_->foldAngleListeners_.empty());
    DisplayManager::GetInstance().pImpl_->foldAngleListeners_.clear();
    sptr<DisplayManager::IFoldAngleListener> listener = new DisplayManager::IFoldAngleListener();
    DisplayManager::GetInstance().RegisterFoldAngleListener(listener);
    auto ret = DisplayManager::GetInstance().UnregisterFoldAngleListener(listener);
    ASSERT_EQ(ret, DMError::DM_OK);
    listener.clear();
}

/**
 * @tc.name: RegisterCaptureStatusListener03
 * @tc.desc: RegisterCaptureStatusListener03 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterCaptureStatusListener03, TestSize.Level1)
{
    sptr<DisplayManager::ICaptureStatusListener> listener = nullptr;
    auto ret = DisplayManager::GetInstance().RegisterCaptureStatusListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::ICaptureStatusListener();
    ret = DisplayManager::GetInstance().RegisterCaptureStatusListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->RegisterCaptureStatusListener(listener));
    listener.clear();
}

/**
 * @tc.name: RegisterCaptureStatusListener04
 * @tc.desc: RegisterCaptureStatusListener04 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterCaptureStatusListener04, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_ERROR_IPC_FAILED));
    DisplayManager::GetInstance().pImpl_->captureStatusListenerAgent_ = nullptr;
    sptr<DisplayManager::ICaptureStatusListener> listener = new DisplayManager::ICaptureStatusListener();
    auto ret = DisplayManager::GetInstance().RegisterCaptureStatusListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    listener.clear();
}

/**
 * @tc.name: UnregisterCaptureStatusListener04
 * @tc.desc: UnregisterCaptureStatusListener04 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterCaptureStatusListener04, TestSize.Level1)
{
    sptr<DisplayManager::ICaptureStatusListener> listener;
    auto ret = DisplayManager::GetInstance().UnregisterCaptureStatusListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::ICaptureStatusListener();
    ret = DisplayManager::GetInstance().UnregisterCaptureStatusListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->UnregisterCaptureStatusListener(listener));
    listener.clear();
}

/**
 * @tc.name: UnregisterCaptureStatusListener05
 * @tc.desc: UnregisterCaptureStatusListener05 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterCaptureStatusListener05, TestSize.Level1)
{
    ASSERT_FALSE(DisplayManager::GetInstance().pImpl_->captureStatusListeners_.empty());
    sptr<DisplayManager::ICaptureStatusListener> listener = new DisplayManager::ICaptureStatusListener();
    DisplayManager::GetInstance().RegisterCaptureStatusListener(listener);
    auto ret = DisplayManager::GetInstance().UnregisterCaptureStatusListener(listener);
    ASSERT_EQ(ret, DMError::DM_OK);
    listener.clear();
}

/**
 * @tc.name: UnregisterCaptureStatusListener06
 * @tc.desc: UnregisterCaptureStatusListener06 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterCaptureStatusListener06, TestSize.Level1)
{
    ASSERT_FALSE(DisplayManager::GetInstance().pImpl_->captureStatusListeners_.empty());
    DisplayManager::GetInstance().pImpl_->captureStatusListeners_.clear();
    sptr<DisplayManager::ICaptureStatusListener> listener = new DisplayManager::ICaptureStatusListener();
    DisplayManager::GetInstance().RegisterCaptureStatusListener(listener);
    auto ret = DisplayManager::GetInstance().UnregisterCaptureStatusListener(listener);
    ASSERT_EQ(ret, DMError::DM_OK);
    listener.clear();
}

/**
 * @tc.name: RegisterDisplayUpdateListener02
 * @tc.desc: RegisterDisplayUpdateListener02 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterDisplayUpdateListener02, TestSize.Level1)
{
    sptr<DisplayManager::IDisplayUpdateListener> listener = nullptr;
    auto ret = DisplayManager::GetInstance().RegisterDisplayUpdateListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IDisplayUpdateListener();
    ret = DisplayManager::GetInstance().RegisterDisplayUpdateListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->RegisterDisplayUpdateListener(listener));
    listener.clear();
}

/**
 * @tc.name: IsCaptured02
 * @tc.desc: IsCaptured02 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, IsCaptured02, TestSize.Level1)
{
    auto ret = DisplayManager::GetInstance().IsCaptured();
    ASSERT_FALSE(ret);
}

/**
 * @tc.name: isinsideof01
 * @tc.desc: isinsideof01 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, isinsideof01, TestSize.Level1)
{
    DMRect rect = {2, 2, 2, 2};
    DMRect rect1 = {2, 2, 2, 2};
    ASSERT_EQ(rect.IsInsideOf(rect1), true);
}

/**
 * @tc.name: GetAllDisplayPhysicalResolution01
 * @tc.desc: GetAllDisplayPhysicalResolution01 test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetAllDisplayPhysicalResolution01, TestSize.Level1)
{
    std::vector<DisplayPhysicalResolution> allSize = DisplayManager::GetInstance().GetAllDisplayPhysicalResolution();
    ASSERT_TRUE(!allSize.empty());
}

/**
 * @tc.name: ClearDisplayStateCallback01
 * @tc.desc: ClearDisplayStateCallback01 test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ClearDisplayStateCallback01, TestSize.Level1)
{
    DisplayManager::GetInstance().pImpl_->ClearDisplayStateCallback();
    ASSERT_TRUE(DisplayManager::GetInstance().pImpl_->displayStateAgent_ == nullptr);
}

/**
 * @tc.name: ClearFoldStatusCallback01
 * @tc.desc: ClearFoldStatusCallback01 test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ClearFoldStatusCallback01, TestSize.Level1)
{
    DisplayManager::GetInstance().pImpl_->ClearFoldStatusCallback();
    ASSERT_TRUE(DisplayManager::GetInstance().pImpl_->foldStatusListenerAgent_ == nullptr);
}

/**
 * @tc.name: ClearFoldAngleCallback01
 * @tc.desc: ClearFoldAngleCallback01 test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ClearFoldAngleCallback01, TestSize.Level1)
{
    DisplayManager::GetInstance().pImpl_->ClearFoldAngleCallback();
    ASSERT_TRUE(DisplayManager::GetInstance().pImpl_->foldAngleListenerAgent_ == nullptr);
}

/**
 * @tc.name: ClearCaptureStatusCallback01
 * @tc.desc: ClearCaptureStatusCallback01 test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ClearCaptureStatusCallback01, TestSize.Level1)
{
    DisplayManager::GetInstance().pImpl_->ClearCaptureStatusCallback();
    ASSERT_TRUE(DisplayManager::GetInstance().pImpl_->captureStatusListenerAgent_ == nullptr);
}

/**
 * @tc.name: ClearDisplayModeCallback03
 * @tc.desc: ClearDisplayModeCallback03 test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ClearDisplayModeCallback03, TestSize.Level1)
{
    DisplayManager::GetInstance().pImpl_->ClearDisplayModeCallback();
    ASSERT_TRUE(DisplayManager::GetInstance().pImpl_->displayModeListenerAgent_ == nullptr);
}

/**
 * @tc.name: ClearDisplayModeCallback04
 * @tc.desc: ClearDisplayModeCallback04 test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ClearDisplayModeCallback04, TestSize.Level1)
{
    sptr<DisplayManager::IDisplayModeListener> listener = new DisplayManager::IDisplayModeListener();
    DisplayManager::GetInstance().RegisterDisplayModeListener(listener);
    DisplayManager::GetInstance().pImpl_->ClearDisplayModeCallback();
    ASSERT_TRUE(DisplayManager::GetInstance().pImpl_->displayModeListenerAgent_ == nullptr);
}

/**
 * @tc.name: GetDisplayByScreenId01
 * @tc.desc: GetDisplayByScreenId01 test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetDisplayByScreenId01, TestSize.Level1)
{
    ScreenId screenId = -1;
    auto ret = DisplayManager::GetInstance().pImpl_->GetDisplayByScreenId(screenId);
    ASSERT_TRUE(ret == nullptr);
}

/**
 * @tc.name: UnregisterDisplayUpdateListener01
 * @tc.desc: UnregisterDisplayUpdateListener01 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterDisplayUpdateListener01, TestSize.Level1)
{
    sptr<DisplayManager::IDisplayUpdateListener> listener;
    auto ret = DisplayManager::GetInstance().UnregisterDisplayUpdateListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IDisplayUpdateListener();
    ret = DisplayManager::GetInstance().UnregisterDisplayUpdateListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->UnregisterDisplayUpdateListener(listener));
    listener.clear();
}

/**
 * @tc.name: RegisterAvailableAreaListener01
 * @tc.desc: RegisterAvailableAreaListener01 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterAvailableAreaListener01, TestSize.Level1)
{
    sptr<DisplayManager::IAvailableAreaListener> listener;
    auto ret = DisplayManager::GetInstance().RegisterAvailableAreaListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IAvailableAreaListener();
    ret = DisplayManager::GetInstance().RegisterAvailableAreaListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->RegisterAvailableAreaListener(listener));
    listener.clear();
}

/**
 * @tc.name: UnregisterAvailableAreaListener01
 * @tc.desc: UnregisterAvailableAreaListener01 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterAvailableAreaListener01, TestSize.Level1)
{
    sptr<DisplayManager::IAvailableAreaListener> listener;
    auto ret = DisplayManager::GetInstance().UnregisterAvailableAreaListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IAvailableAreaListener();
    ret = DisplayManager::GetInstance().UnregisterAvailableAreaListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->UnregisterAvailableAreaListener(listener));
    listener.clear();
}

/**
 * @tc.name: GetDisplayInfoSrting01
 * @tc.desc: GetDisplayInfoSrting01 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetDisplayInfoSrting01, TestSize.Level1)
{
    sptr<DisplayInfo> displayInfo = nullptr;
    auto ret =DisplayManager::GetInstance().pImpl_->GetDisplayInfoSrting(displayInfo);
    ASSERT_EQ(displayInfo, nullptr);
}

/**
 * @tc.name: OnRemoteDied01
 * @tc.desc: OnRemoteDied01 fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, OnRemoteDied01, TestSize.Level1)
{
    g_dmIsDestroyed = true;
    DisplayManager::GetInstance().OnRemoteDied();
    ASSERT_EQ(g_dmIsDestroyed, true);
}

/**
 * @tc.name: SetDisplayScale01
 * @tc.desc: SetDisplayScale01 test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, SetDisplayScale01, TestSize.Level1)
{
    DisplayManager& displayManager = DisplayManager::GetInstance();
    ASSERT_NE(displayManager.pImpl_, nullptr);
    const float scaleX = 1.0f;
    const float scaleY = 1.0f;
    const float pivotX = 0.5f;
    const float pivotY = 0.5f;
    sptr<Display> display = displayManager.GetDefaultDisplay();
    ASSERT_NE(display, nullptr);
    ScreenId screenId = display->GetScreenId();
    displayManager.SetDisplayScale(screenId, scaleX, scaleY, pivotX, pivotY);
}

/**
 * @tc.name: Clear03
 * @tc.desc: Clear03 test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, Clear03, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    EXPECT_CALL(m->Mock(), UnregisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    DisplayManager::GetInstance().pImpl_->displayManagerListener_ = nullptr;
    sptr<DisplayManager::IDisplayListener> listener = new DmMockDisplayListener();
    DisplayManager::GetInstance().RegisterDisplayListener(listener);
    auto displayManagerListener = DisplayManager::GetInstance().pImpl_->displayManagerListener_;
    ASSERT_NE(displayManagerListener, nullptr);
    DisplayManager::GetInstance().pImpl_->Clear();
    ASSERT_EQ(DisplayManager::GetInstance().pImpl_->displayManagerListener_, nullptr);
}

/**
 * @tc.name: Clear04
 * @tc.desc: Clear04 test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, Clear04, TestSize.Level1)
{
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    EXPECT_CALL(m->Mock(), UnregisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    DisplayManager::GetInstance().pImpl_->powerEventListenerAgent_ = nullptr;
    sptr<IDisplayPowerEventListener> listener = new DmMockDisplayPowerEventListener();
    DisplayManager::GetInstance().RegisterDisplayPowerEventListener(listener);
    auto powerEventListenerAgent = DisplayManager::GetInstance().pImpl_->powerEventListenerAgent_;
    ASSERT_NE(powerEventListenerAgent, nullptr);
    DisplayManager::GetInstance().pImpl_->Clear();
    ASSERT_EQ(DisplayManager::GetInstance().pImpl_->powerEventListenerAgent_, nullptr);
}

/**
 * @tc.name: GetScreenCapture
 * @tc.desc: GetScreenCapture test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenCapture, TestSize.Level1)
{
    CaptureOption captureOption;
    sptr<Display> display = DisplayManager::GetInstance().GetDefaultDisplay();
    ASSERT_NE(display, nullptr);
    captureOption.displayId_ = display->GetId();
    DmErrorCode errCode;
    std::shared_ptr<Media::PixelMap> pixelMap = DisplayManager::GetInstance().GetScreenCapture(captureOption,
        &errCode);
}

/**
 * @tc.name: GetPrimaryDisplaySync
 * @tc.desc: GetPrimaryDisplaySync test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetPrimaryDisplaySync, TestSize.Level1)
{
    sptr<Display> display = DisplayManager::GetInstance().GetPrimaryDisplaySync();
    ASSERT_NE(display, nullptr);
}

/**
 * @tc.name: RegisterScreenMagneticStateListener
 * @tc.desc: RegisterScreenMagneticStateListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterScreenMagneticStateListener, TestSize.Level1)
{
    sptr<DisplayManager::IScreenMagneticStateListener> listener;
    auto ret = DisplayManager::GetInstance().RegisterScreenMagneticStateListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IScreenMagneticStateListener();
    ret = DisplayManager::GetInstance().RegisterScreenMagneticStateListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->RegisterScreenMagneticStateListener(listener));
    listener.clear();
}

/**
 * @tc.name: RegisterBrightnessInfoListener
 * @tc.desc: RegisterBrightnessInfoListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterBrightnessInfoListener, TestSize.Level1)
{
    sptr<DisplayManager::IBrightnessInfoListener> listener;
    auto ret = DisplayManager::GetInstance().RegisterBrightnessInfoListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IBrightnessInfoListener();
    ret = DisplayManager::GetInstance().RegisterBrightnessInfoListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->RegisterBrightnessInfoListener(listener));
    listener.clear();
}

/**
 * @tc.name: ImplRegisterScreenMagneticStateListener
 * @tc.desc: ImplRegisterScreenMagneticStateListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ImplRegisterScreenMagneticStateListener, TestSize.Level1)
{
    sptr<DisplayManager::IScreenMagneticStateListener> listener;
    DisplayManager::GetInstance().pImpl_->screenMagneticStateListenerAgent_ = nullptr;
    sptr<DisplayManager::Impl> impl_;
    sptr<DisplayManager::Impl::DisplayManagerScreenMagneticStateAgent> screenMagneticStateListenerAgent =
        new DisplayManager::Impl::DisplayManagerScreenMagneticStateAgent(impl_);
    auto ret = DisplayManager::GetInstance().pImpl_->RegisterScreenMagneticStateListener(listener);
    ASSERT_EQ(ret, SingletonContainer::Get<DisplayManagerAdapter>().RegisterDisplayManagerAgent(
            screenMagneticStateListenerAgent,
            DisplayManagerAgentType::SCREEN_MAGNETIC_STATE_CHANGED_LISTENER));
    listener.clear();
    screenMagneticStateListenerAgent.clear();
}

/**
 * @tc.name: UnregisterScreenMagneticStateListener
 * @tc.desc: UnregisterScreenMagneticStateListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterScreenMagneticStateListener, TestSize.Level1)
{
    sptr<DisplayManager::IScreenMagneticStateListener> listener;
    auto ret = DisplayManager::GetInstance().UnregisterScreenMagneticStateListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IScreenMagneticStateListener();
    ret = DisplayManager::GetInstance().UnregisterScreenMagneticStateListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->UnregisterScreenMagneticStateListener(listener));
    listener.clear();
}

/**
 * @tc.name: UnregisterBrightnessInfoListener
 * @tc.desc: UnregisterBrightnessInfoListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterBrightnessInfoListener, TestSize.Level1)
{
    sptr<DisplayManager::IBrightnessInfoListener> listener;
    auto ret = DisplayManager::GetInstance().UnregisterBrightnessInfoListener(listener);
    EXPECT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DisplayManager::IBrightnessInfoListener();
    ret = DisplayManager::GetInstance().UnregisterBrightnessInfoListener(listener);
    EXPECT_EQ(ret, DisplayManager::GetInstance().pImpl_->UnregisterBrightnessInfoListener(listener));
    listener.clear();

    DisplayManager::GetInstance().pImpl_->brightnessInfoListeners_.clear();
    sptr<DisplayManager::IBrightnessInfoListener> listener1 = new DisplayManager::IBrightnessInfoListener();
    DisplayManager::GetInstance().RegisterBrightnessInfoListener(listener1);
    sptr<DisplayManager::IBrightnessInfoListener> listener2 = new DisplayManager::IBrightnessInfoListener();
    DisplayManager::GetInstance().RegisterBrightnessInfoListener(listener2);

    ret = DisplayManager::GetInstance().pImpl_->UnregisterBrightnessInfoListener(listener1);
    EXPECT_NE(DisplayManager::GetInstance().pImpl_->brightnessInfoListenerAgent_, nullptr);
    EXPECT_EQ(ret, DMError::DM_OK);
    ret = DisplayManager::GetInstance().pImpl_->UnregisterBrightnessInfoListener(listener1);
    EXPECT_EQ(DisplayManager::GetInstance().pImpl_->brightnessInfoListenerAgent_, nullptr);
    EXPECT_EQ(ret, DMError::DM_OK);
}

/**
 * @tc.name: ImplUnregisterScreenMagneticStateListener
 * @tc.desc: ImplUnregisterScreenMagneticStateListener fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ImplUnregisterScreenMagneticStateListener, TestSize.Level1)
{
    sptr<DisplayManager::IScreenMagneticStateListener> listener;
    auto ret = DisplayManager::GetInstance().pImpl_->UnregisterScreenMagneticStateListener(listener);
    ASSERT_EQ(ret, DMError::DM_OK);
    listener.clear();
}

/**
 * @tc.name: GetCutoutInfoWithRotation
 * @tc.desc: GetCutoutInfoWithRotation with right rotation
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetCutoutInfoWithRotation, Function | SmallTest | Level2)
{
    Rotation rotation = Rotation::ROTATION_0;
    sptr<CutoutInfo> info = DisplayManager::GetInstance().GetCutoutInfoWithRotation(rotation);
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(nullptr, info);
    }
}

/**
 * @tc.name: GetVisibleAreaDisplayInfoById_ShouldReturnNull_WhenDisplayInfoIsNull
 * @tc.desc: Test GetVisibleAreaDisplayInfoById function when the returned DisplayInfo is
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetVisibleAreaDisplayInfoById_ShouldReturnNull_WhenDisplayInfoIsNull, TestSize.Level1)
{
    DisplayId displayId = 123;
    g_dmIsDestroyed = true;

    auto result = DisplayManagerAdapter::GetInstance().GetVisibleAreaDisplayInfoById(displayId);

    EXPECT_EQ(result, nullptr);
}

/**
 * @tc.name: ConvertRelativeCoordinateToGlobalNullDisplay
 * @tc.desc: Test convert relative coordinate to global coordinate failed
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ConvertRelativeCoordinateToGlobalNullDisplay, TestSize.Level1)
{
    RelativePosition relativePosition = {-1, {1, 2}};
    Position globalPosition;
    DMError errorCode = DisplayManager::GetInstance().ConvertRelativeCoordinateToGlobal(relativePosition,
        globalPosition);
    EXPECT_EQ(errorCode, DMError::DM_ERROR_ILLEGAL_PARAM);
}

/**
 * @tc.name: ConvertRelativeCoordinateToGlobalSuccess
 * @tc.desc: Test convert relative coordinate to global coordinate success
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ConvertRelativeCoordinateToGlobalSuccess, TestSize.Level1)
{
    RelativePosition relativePosition = {0, {10, 20}};
    Position globalPosition;
    DMError errorCode = DisplayManager::GetInstance().ConvertRelativeCoordinateToGlobal(relativePosition,
        globalPosition);
    EXPECT_EQ(errorCode, DMError::DM_OK);
    EXPECT_EQ(globalPosition.x, 10);
    EXPECT_EQ(globalPosition.y, 20);
}

/**
 * @tc.name: ConvertRelativeCoordinateToGlobalOverflow
 * @tc.desc: Test convert relative coordinate to global coordinate while add overflow.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ConvertRelativeCoordinateToGlobalOverflow, TestSize.Level1)
{
    DisplayId displayId = 100;
    RelativePosition relativePosition = {displayId, {100, 200}};
    Position globalPosition;
    sptr<DisplayInfo> displayInfo = new DisplayInfo();
    displayInfo->SetX(2147483647);
    displayInfo->SetY(2147483647);
    displayInfo->SetDisplaySourceMode(DisplaySourceMode::MAIN);
    sptr<Display> display1 = new Display("displayMock", displayInfo);
    DisplayManager::GetInstance().pImpl_->displayMap_.insert(std::make_pair(displayId, display1));
    uint64_t tag = DisplayManager::GetInstance().pImpl_->GetCurrentTimeTagNs();
    DisplayManager::GetInstance().pImpl_->globalDisplayTagMap_[displayId] = tag;
    DisplayManager::GetInstance().pImpl_->currentDisplayTagMap_[displayId] = tag;

    DMError errorCode = DisplayManager::GetInstance().pImpl_->ConvertRelativeCoordinateToGlobal(relativePosition,
        globalPosition);
    EXPECT_EQ(errorCode, DMError::DM_ERROR_ILLEGAL_PARAM);
    DisplayManager::GetInstance().pImpl_->displayMap_.erase(displayId);

    displayId = 101;
    relativePosition = {displayId, {100, 200}};
    displayInfo->SetX(0);
    displayInfo->SetY(2147483647);
    displayInfo->SetDisplaySourceMode(DisplaySourceMode::MAIN);
    sptr<Display> display2 = new Display("displayMock", displayInfo);
    DisplayManager::GetInstance().pImpl_->displayMap_.insert(std::make_pair(displayId, display2));
    tag = DisplayManager::GetInstance().pImpl_->GetCurrentTimeTagNs();
    DisplayManager::GetInstance().pImpl_->globalDisplayTagMap_[displayId] = tag;
    DisplayManager::GetInstance().pImpl_->currentDisplayTagMap_[displayId] = tag;

    errorCode = DisplayManager::GetInstance().pImpl_->ConvertRelativeCoordinateToGlobal(relativePosition,
        globalPosition);
    EXPECT_EQ(errorCode, DMError::DM_ERROR_ILLEGAL_PARAM);
    DisplayManager::GetInstance().pImpl_->displayMap_.erase(displayId);

    displayId = 102;
    relativePosition = {displayId, {-100, -200}};
    displayInfo->SetX(-2147483648);
    displayInfo->SetY(-2147483648);
    displayInfo->SetDisplaySourceMode(DisplaySourceMode::MAIN);
    sptr<Display> display3 = new Display("displayMock", displayInfo);
    DisplayManager::GetInstance().pImpl_->displayMap_.insert(std::make_pair(displayId, display3));
    tag = DisplayManager::GetInstance().pImpl_->GetCurrentTimeTagNs();
    DisplayManager::GetInstance().pImpl_->globalDisplayTagMap_[displayId] = tag;
    DisplayManager::GetInstance().pImpl_->currentDisplayTagMap_[displayId] = tag;

    errorCode = DisplayManager::GetInstance().pImpl_->ConvertRelativeCoordinateToGlobal(relativePosition,
        globalPosition);
    EXPECT_EQ(errorCode, DMError::DM_ERROR_ILLEGAL_PARAM);
    DisplayManager::GetInstance().pImpl_->displayMap_.erase(displayId);

    displayId = 103;
    relativePosition = {displayId, {-100, -200}};
    displayInfo->SetX(0);
    displayInfo->SetY(-2147483648);
    displayInfo->SetDisplaySourceMode(DisplaySourceMode::MAIN);
    sptr<Display> display4 = new Display("displayMock", displayInfo);
    DisplayManager::GetInstance().pImpl_->displayMap_.insert(std::make_pair(displayId, display4));
    tag = DisplayManager::GetInstance().pImpl_->GetCurrentTimeTagNs();
    DisplayManager::GetInstance().pImpl_->globalDisplayTagMap_[displayId] = tag;
    DisplayManager::GetInstance().pImpl_->currentDisplayTagMap_[displayId] = tag;

    errorCode = DisplayManager::GetInstance().pImpl_->ConvertRelativeCoordinateToGlobal(relativePosition,
        globalPosition);
    EXPECT_EQ(errorCode, DMError::DM_ERROR_ILLEGAL_PARAM);
    DisplayManager::GetInstance().pImpl_->displayMap_.erase(displayId);
}

/**
 * @tc.name: ConvertRelativeCoordinateToGlobalNotMainMod
 * @tc.desc: Test convert relative coordinate to global coordinate while not main source mode.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ConvertRelativeCoordinateToGlobalNotMainMod, TestSize.Level1)
{
    DisplayId displayId = 200;
    RelativePosition relativePosition = {displayId, {100, 200}};
    Position globalPosition;
    sptr<DisplayInfo> displayInfo = new DisplayInfo();
    displayInfo->SetX(0);
    displayInfo->SetY(0);
    displayInfo->SetDisplaySourceMode(DisplaySourceMode::NONE);
    sptr<Display> display1 = new Display("displayMock", displayInfo);

    DisplayManager::GetInstance().pImpl_->displayMap_.insert(std::make_pair(displayId, display1));
    uint64_t tag = DisplayManager::GetInstance().pImpl_->GetCurrentTimeTagNs();
    DisplayManager::GetInstance().pImpl_->globalDisplayTagMap_[displayId] = tag;
    DisplayManager::GetInstance().pImpl_->currentDisplayTagMap_[displayId] = tag;

    std::cout << "start convert" << std::endl;
    DMError errorCode = DisplayManager::GetInstance().pImpl_->ConvertRelativeCoordinateToGlobal(relativePosition,
        globalPosition);
    EXPECT_EQ(errorCode, DMError::DM_ERROR_ILLEGAL_PARAM);
    DisplayManager::GetInstance().pImpl_->displayMap_.erase(displayId);
}

/**
 * @tc.name: ConvertGlobalCoordinateToRelativeOutDisplay
 * @tc.desc: Test convert global coordinate to relative coordinate failed
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ConvertGlobalCoordinateToRelativeOutDisplay, TestSize.Level1)
{
    RelativePosition relativePosition;
    Position globalPosition = {10000, 20000};
    DMError errorCode = DisplayManager::GetInstance().ConvertGlobalCoordinateToRelative(globalPosition,
        relativePosition);
    EXPECT_EQ(errorCode, DMError::DM_OK);
    EXPECT_EQ(relativePosition.displayId, 0);
    EXPECT_EQ(relativePosition.position.x, 10000);
    EXPECT_EQ(relativePosition.position.y, 20000);
}

/**
 * @tc.name: ConvertGlobalCoordinateToRelativeIndisplay
 * @tc.desc: Test convert global coordinate to relative coordinate success
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ConvertGlobalCoordinateToRelativeIndisplay, TestSize.Level1)
{
    RelativePosition relativePosition;
    Position globalPosition = {10, 20};
    DMError errorCode = DisplayManager::GetInstance().ConvertGlobalCoordinateToRelative(globalPosition,
        relativePosition);
    EXPECT_EQ(errorCode, DMError::DM_OK);
    EXPECT_EQ(relativePosition.displayId, 0);
    EXPECT_EQ(relativePosition.position.x, 10);
    EXPECT_EQ(relativePosition.position.y, 20);
}

/**
 * @tc.name: ConvertGlobalCoordinateToRelativeNullDisplay
 * @tc.desc: Test convert global coordinate to relative coordinate while display is null.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ConvertGlobalCoordinateToRelativeNullDisplay, TestSize.Level1)
{
    RelativePosition relativePosition;
    Position globalPosition = {10000, 20000};
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    int32_t defaultUserId = CONCURRENT_USER_ID_DEFAULT;
    EXPECT_CALL(m->Mock(), GetAllDisplayIds(defaultUserId)).Times(1).WillOnce(Return(std::vector<DisplayId>{-1}));
    DMError errorCode = DisplayManager::GetInstance().ConvertGlobalCoordinateToRelative(globalPosition,
        relativePosition);
    EXPECT_EQ(errorCode, DMError::DM_OK);
    EXPECT_EQ(relativePosition.displayId, 0);
    EXPECT_EQ(relativePosition.position.x, 10000);
    EXPECT_EQ(relativePosition.position.y, 20000);
}

/**
 * @tc.name: ConvertGlobalCoordinateToRelativeNotMainMode
 * @tc.desc: Test convert global coordinate to relative coordinate while not main source mode.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ConvertGlobalCoordinateToRelativeNotMainMode, TestSize.Level1)
{
    DisplayId displayId = 300;
    RelativePosition relativePosition;
    Position globalPosition = {100, 200};
    sptr<DisplayInfo> displayInfo = new DisplayInfo();
    displayInfo->SetDisplaySourceMode(DisplaySourceMode::NONE);
    sptr<Display> display1 = new Display("displayMock", displayInfo);

    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    int32_t defaultUserId = CONCURRENT_USER_ID_DEFAULT;
    EXPECT_CALL(m->Mock(),
        GetAllDisplayIds(defaultUserId)).Times(1).WillOnce(Return(std::vector<DisplayId>{displayId}));
    DisplayManager::GetInstance().pImpl_->displayMap_.insert(std::make_pair(displayId, display1));
    uint64_t tag = DisplayManager::GetInstance().pImpl_->GetCurrentTimeTagNs();
    DisplayManager::GetInstance().pImpl_->globalDisplayTagMap_[displayId] = tag;
    DisplayManager::GetInstance().pImpl_->currentDisplayTagMap_[displayId] = tag;

    DMError errorCode = DisplayManager::GetInstance().pImpl_->ConvertGlobalCoordinateToRelative(globalPosition,
        relativePosition);
    EXPECT_EQ(errorCode, DMError::DM_OK);
    EXPECT_EQ(relativePosition.displayId, 0);
    EXPECT_EQ(relativePosition.position.x, 100);
    EXPECT_EQ(relativePosition.position.y, 200);
    DisplayManager::GetInstance().pImpl_->displayMap_.erase(displayId);
}

/**
 * @tc.name: ConvertGlobalCoordinateToRelativeWithDisplayIdInvalidDisplay
 * @tc.desc: Test convert global coordinate to relative coordinate with ID failed
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ConvertGlobalCoordinateToRelativeWithDisplayIdInvalidDisplay, TestSize.Level1)
{
    RelativePosition relativePosition;
    Position globalPosition = {10, 20};
    DisplayId displayId = -1;
    DMError errorCode = DisplayManager::GetInstance().ConvertGlobalCoordinateToRelativeWithDisplayId(globalPosition,
        displayId, relativePosition);
    EXPECT_EQ(errorCode, DMError::DM_OK);
    EXPECT_EQ(relativePosition.displayId, 0);
    EXPECT_EQ(relativePosition.position.x, 10);
    EXPECT_EQ(relativePosition.position.y, 20);
}

/**
 * @tc.name: ConvertGlobalCoordinateToRelativeWithDisplayIdOutRange.
 * @tc.desc: Test convert global coordinate to relative coordinate with ID out range.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ConvertGlobalCoordinateToRelativeWithDisplayIdOutRange, TestSize.Level1)
{
    RelativePosition relativePosition;
    Position globalPosition = {-10000, -20000};
    DisplayId displayId = 0;
    DMError errorCode = DisplayManager::GetInstance().ConvertGlobalCoordinateToRelativeWithDisplayId(globalPosition,
        displayId, relativePosition);
    EXPECT_EQ(errorCode, DMError::DM_OK);
    EXPECT_EQ(relativePosition.displayId, 0);
    EXPECT_EQ(relativePosition.position.x, -10000);
    EXPECT_EQ(relativePosition.position.y, -20000);
}

/**
 * @tc.name: ConvertGlobalCoordinateToRelativeWithDisplayIdInRange
 * @tc.desc: Test convert global coordinate to relative coordinate with ID success
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ConvertGlobalCoordinateToRelativeWithDisplayIdInRange, TestSize.Level1)
{
    RelativePosition relativePosition;
    Position globalPosition = {10, 20};
    DisplayId displayId = 0;
    DMError errorCode = DisplayManager::GetInstance().ConvertGlobalCoordinateToRelativeWithDisplayId(globalPosition,
        displayId, relativePosition);
    EXPECT_EQ(errorCode, DMError::DM_OK);
    EXPECT_EQ(relativePosition.displayId, 0);
    EXPECT_EQ(relativePosition.position.x, 10);
    EXPECT_EQ(relativePosition.position.y, 20);
}

/**
 * @tc.name: ConvertGlobalCoordinateToRelativeWithDisplayIdOverflow
 * @tc.desc: Test convert global coordinate to relative coordinate with ID while add overflow.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ConvertGlobalCoordinateToRelativeWithDisplayIdOverflow, TestSize.Level1)
{
    DisplayId displayId = 400;
    RelativePosition relativePosition;
    Position globalPosition = {-100, -200};
    sptr<DisplayInfo> displayInfo = new DisplayInfo();
    displayInfo->SetX(2147483647);
    displayInfo->SetY(2147483647);
    displayInfo->SetDisplaySourceMode(DisplaySourceMode::MAIN);
    sptr<Display> display1 = new Display("displayMock", displayInfo);

    DisplayManager::GetInstance().pImpl_->displayMap_.insert(std::make_pair(displayId, display1));
    uint64_t tag = DisplayManager::GetInstance().pImpl_->GetCurrentTimeTagNs();
    DisplayManager::GetInstance().pImpl_->globalDisplayTagMap_[displayId] = tag;
    DisplayManager::GetInstance().pImpl_->currentDisplayTagMap_[displayId] = tag;
 
    DMError errorCode = DisplayManager::GetInstance().pImpl_->ConvertGlobalCoordinateToRelativeWithDisplayId(
        globalPosition, displayId, relativePosition);
    EXPECT_EQ(errorCode, DMError::DM_ERROR_ILLEGAL_PARAM);
    DisplayManager::GetInstance().pImpl_->displayMap_.erase(displayId);

    displayId = 401;
    displayInfo->SetX(0);
    displayInfo->SetY(2147483647);
    displayInfo->SetDisplaySourceMode(DisplaySourceMode::MAIN);
    sptr<Display> display2 = new Display("displayMock", displayInfo);

    DisplayManager::GetInstance().pImpl_->displayMap_.insert(std::make_pair(displayId, display2));
    tag = DisplayManager::GetInstance().pImpl_->GetCurrentTimeTagNs();
    DisplayManager::GetInstance().pImpl_->globalDisplayTagMap_[displayId] = tag;
    DisplayManager::GetInstance().pImpl_->currentDisplayTagMap_[displayId] = tag;

    errorCode = DisplayManager::GetInstance().pImpl_->ConvertGlobalCoordinateToRelativeWithDisplayId(globalPosition,
        displayId, relativePosition);
    EXPECT_EQ(errorCode, DMError::DM_ERROR_ILLEGAL_PARAM);
    DisplayManager::GetInstance().pImpl_->displayMap_.erase(displayId);
}

/**
 * @tc.name: ConvertGlobalCoordinateToRelativeWithDisplayIdNotMainMode
 * @tc.desc: Test convert global coordinate to relative coordinate with ID while not main source mode.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ConvertGlobalCoordinateToRelativeWithDisplayIdNotMainMode, TestSize.Level1)
{
    DisplayId displayId = 500;
    RelativePosition relativePosition;
    Position globalPosition = {-100, -200};
    sptr<DisplayInfo> displayInfo = new DisplayInfo();
    displayInfo->SetX(0);
    displayInfo->SetY(0);
    displayInfo->SetDisplaySourceMode(DisplaySourceMode::NONE);
    sptr<Display> display1 = new Display("displayMock", displayInfo);

    DisplayManager::GetInstance().pImpl_->displayMap_.insert(std::make_pair(displayId, display1));
    uint64_t tag = DisplayManager::GetInstance().pImpl_->GetCurrentTimeTagNs();
    DisplayManager::GetInstance().pImpl_->globalDisplayTagMap_[displayId] = tag;
    DisplayManager::GetInstance().pImpl_->currentDisplayTagMap_[displayId] = tag;

    DMError errorCode =
        DisplayManager::GetInstance().pImpl_->ConvertGlobalCoordinateToRelativeWithDisplayId(globalPosition,
            displayId, relativePosition);
    EXPECT_EQ(errorCode, DMError::DM_ERROR_ILLEGAL_PARAM);
    DisplayManager::GetInstance().pImpl_->displayMap_.erase(displayId);
}

/**
 * @tc.name: GetSnapshotByPicker_LockFailed_Test
 * @tc.desc: Test GetSnapshotByPicker when try_lock fails
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetSnapshotByPicker_LockFailed_Test, TestSize.Level1)
{
    DisplayManager displayManager;
    Media::Rect rect;
    DmErrorCode errorCode;

    std::unique_lock<std::mutex> lock(snapBypickerMutex, std::defer_lock);

    auto result = displayManager.GetSnapshotByPicker(rect, &errorCode);
    EXPECT_EQ(result, nullptr);
}

/**
 * @tc.name: GetSnapshotByPicker_GetSnapshotFailed_Test
 * @tc.desc: Test GetSnapshotByPicker when GetSnapshotByPicker returns nullptr
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetSnapshotByPicker_GetSnapshotFailed_Test, TestSize.Level1)
{
    DisplayManager displayManager;
    Media::Rect rect;
    DmErrorCode errorCode;

    std::shared_ptr<Media::PixelMap> screenShot =
        SingletonContainer::Get<DisplayManagerAdapter>().GetSnapshotByPicker(rect, &errorCode);

    auto result = displayManager.GetSnapshotByPicker(rect, &errorCode);
    EXPECT_EQ(result, nullptr);
}

/**
 * @tc.name: GetSnapshotByPicker_InvalidSize_Test
 * @tc.desc: Test GetSnapshotByPicker when rect has invalid size
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetSnapshotByPicker_InvalidSize_Test, TestSize.Level1)
{
    DisplayManager displayManager;
    Media::Rect rect;
    rect.width = 0;
    rect.height = 0;
    DmErrorCode errorCode;

    auto result = displayManager.GetSnapshotByPicker(rect, &errorCode);
    EXPECT_EQ(result, nullptr);
}

/**
 * @tc.name: GetSnapshotByPicker_CreatePixelMapFailed_Test
 * @tc.desc: Test GetSnapshotByPicker when Media::PixelMap::Create returns nullptr
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetSnapshotByPicker_CreatePixelMapFailed_Test, TestSize.Level1)
{
    DisplayManager displayManager;
    Media::Rect rect;
    DmErrorCode errorCode;
    auto pixelMap = nullptr;

    auto result = displayManager.GetSnapshotByPicker(rect, &errorCode);
    EXPECT_EQ(result, pixelMap);
}

/**
 * @tc.name: GetScreenshotreturnsnullptr
 * @tc.desc: GetScreenshot returns nullptr fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenshotreturnsnullptr, TestSize.Level1)
{
    DisplayManager displayManager;
    SnapShotConfig config;
    DmErrorCode errorCode;
    bool isUseDma = false;

    auto result = displayManager.GetScreenshotwithConfig(config, &errorCode, isUseDma);
    EXPECT_EQ(result, nullptr);
}

/**
 * @tc.name: GetScreenHDRshot_ShouldReturnNullptrVector_WhenSnapshotFails
 * @tc.desc: Test that GetScreenHDRshot returns a vector with two nullptrs when the snapshot fails.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenHDRshot_ShouldReturnNullptrVector_WhenSnapshotFails, TestSize.Level1)
{
    DisplayManager displayManager;
    DisplayId validDisplayId = DEFAULT_DISPLAY;
    DmErrorCode errorCode;
    bool isUseDma = false;
    bool isCaptureFullOfScreen = false;
 
    // Mock the behavior of DisplayManagerAdapter to return a vector with size != PIXMAP_VECTOR_SIZE
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), GetDisplayHDRSnapshot(_, _, _, _, _)).Times(EXECUTION_TIMES).WillOnce(
        Return(std::vector<std::shared_ptr<Media::PixelMap>> { nullptr }));
 
    std::vector<std::shared_ptr<Media::PixelMap>> result = displayManager.GetScreenHDRshot(
        validDisplayId, errorCode, isUseDma, isCaptureFullOfScreen);
 
    EXPECT_EQ(result.size(), PIXELMAP_SIZE);
    EXPECT_EQ(result[SDR_PIXELMAP], nullptr);
    EXPECT_EQ(result[HDR_PIXELMAP], nullptr);
}
 
/**
 * @tc.name: GetScreenHDRshot_ShouldReturnSnapshotVector_WhenSnapshotSizeIsTwo
 * @tc.desc: Test that GetScreenHDRshot returns a vector with two nullptrs when snapshotSize is two.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenHDRshot_ShouldReturnSnapshotVector_WhenSnapshotSizeIsTwo, TestSize.Level1)
{
    DisplayManager displayManager;
    DisplayManagerAdapter displayManagerAdapter;
    DisplayId validDisplayId = DEFAULT_DISPLAY;
    DmErrorCode errorCode;
    bool isUseDma = false;
    bool isCaptureFullOfScreen = false;
 
    // Mock the GetDisplayHDRSnapshot function to return a vector with size equal to 2
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), GetDisplayHDRSnapshot(_, _, _, _, _)).Times(EXECUTION_TIMES).WillOnce(
        Return(std::vector<std::shared_ptr<Media::PixelMap>> { nullptr, nullptr }));
 
    std::vector<std::shared_ptr<Media::PixelMap>> result =
        displayManager.GetScreenHDRshot(validDisplayId, errorCode, isUseDma, isCaptureFullOfScreen);
 
    EXPECT_EQ(result.size(), PIXELMAP_SIZE);
    EXPECT_EQ(result[SDR_PIXELMAP], nullptr);
    EXPECT_EQ(result[HDR_PIXELMAP], nullptr);
}
 
/**
 * @tc.name: GetScreenHDRshot_GetDisplayHDRSnapshot_DISPLAY_ID_INVALID
 * @tc.desc: Test that GetScreenHDRshot returns a vector when snapshotSize is two.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenHDRshot_GetDisplayHDRSnapshot_DISPLAY_ID_INVALID, TestSize.Level1)
{
    DisplayManager displayManager;
    DisplayManagerAdapter displayManagerAdapter;
    DisplayId validDisplayId = DISPLAY_ID_INVALID;
    DmErrorCode errorCode;
    bool isUseDma = false;
    bool isCaptureFullOfScreen = false;
 
    std::vector<std::shared_ptr<Media::PixelMap>> result =
        displayManager.GetScreenHDRshot(validDisplayId, errorCode, isUseDma, isCaptureFullOfScreen);
 
    EXPECT_EQ(result.size(), PIXELMAP_SIZE);
    EXPECT_EQ(result[SDR_PIXELMAP], nullptr);
    EXPECT_EQ(result[HDR_PIXELMAP], nullptr);
}
 
/**
 * @tc.name: GetScreenHDRshot_GetDisplayHDRSnapshot001
 * @tc.desc: Test that GetScreenHDRshot returns a vector when snapshotSize is two.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenHDRshot_GetDisplayHDRSnapshot001, TestSize.Level1)
{
    DisplayManager displayManager;
    DisplayManagerAdapter displayManagerAdapter;
    DisplayId validDisplayId = DEFAULT_DISPLAY;
    DmErrorCode errorCode;
    bool isUseDma = false;
    bool isCaptureFullOfScreen = false;
 
    std::vector<std::shared_ptr<Media::PixelMap>> result =
        displayManager.GetScreenHDRshot(validDisplayId, errorCode, isUseDma, isCaptureFullOfScreen);
 
    EXPECT_EQ(result.size(), PIXELMAP_SIZE);
    EXPECT_EQ(result[SDR_PIXELMAP], nullptr);
    EXPECT_EQ(result[HDR_PIXELMAP], nullptr);
}
 
/**
 * @tc.name: GetScreenHdrshot_GetDisplayHDRSnapshot002
 * @tc.desc: Test that GetScreenHDRshot returns a vector when snapshotSize is two.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenHdrshot_GetDisplayHDRSnapshot002, TestSize.Level1)
{
    DisplayManager displayManager;
    DisplayManagerAdapter displayManagerAdapter;
    DisplayId validDisplayId = DEFAULT_DISPLAY;
    DmErrorCode errorCode;
    bool isUseDma = false;
    bool isCaptureFullOfScreen = false;
 
    sptr<IScreenSessionManager> screenSessionManagerServiceProxyTmp =
        SingletonContainer::Get<DisplayManagerAdapter>().screenSessionManagerServiceProxy_;
    SingletonContainer::Get<DisplayManagerAdapter>().screenSessionManagerServiceProxy_ = nullptr;
    std::vector<std::shared_ptr<Media::PixelMap>> result =
        displayManager.GetScreenHDRshot(validDisplayId, errorCode, isUseDma, isCaptureFullOfScreen);
    SingletonContainer::Get<DisplayManagerAdapter>().screenSessionManagerServiceProxy_ =
        screenSessionManagerServiceProxyTmp;
    EXPECT_EQ(result.size(), PIXELMAP_SIZE);
    EXPECT_EQ(result[SDR_PIXELMAP], nullptr);
    EXPECT_EQ(result[HDR_PIXELMAP], nullptr);
}

/**
 * @tc.name: InvalidimageRect
 * @tc.desc: Invalid imageRect fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, InvalidimageRect, TestSize.Level1)
{
    DisplayManager displayManager;
    SnapShotConfig config;
    config.imageRect_.left = -1;
    DmErrorCode errorCode;
    bool isUseDma = false;

    auto result = displayManager.GetScreenshotwithConfig(config, &errorCode, isUseDma);
    EXPECT_EQ(result, nullptr);
}

/**
 * @tc.name: InvalidimageSize
 * @tc.desc: Invalid imageSize fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, InvalidimageSize, TestSize.Level1)
{
    DisplayManager displayManager;
    SnapShotConfig config;
    config.imageSize_.width = 0;
    DmErrorCode errorCode;
    bool isUseDma = false;

    auto result = displayManager.GetScreenshotwithConfig(config, &errorCode, isUseDma);
    EXPECT_EQ(result, nullptr);
}

/**
 * @tc.name: Media::PixelMap::Create returns nullptr
 * @tc.desc: Media::PixelMap::Create returns nullptr fun
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, PixelMapCreateReturnsNullptr, TestSize.Level1)
{
    DisplayManager displayManager;
    SnapShotConfig config;
    DmErrorCode errorCode;
    bool isUseDma = false;

    auto result = displayManager.GetScreenshotwithConfig(config, &errorCode, isUseDma);
    EXPECT_EQ(result, nullptr);
}

/**
 * @tc.name: GetCallingAbilityDisplayId_shouldReturnInvalid_WhenListIsEmpty
 * @tc.desc: GetCallingAbilityDisplayId function when displayIdList_ is empty.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetCallingAbilityDisplayId_shouldReturnInvalid_WhenListIsEmpty, TestSize.Level1)
{
    DisplayManager displayManager;
    displayManager.displayIdList_.clear();
    EXPECT_EQ(displayManager.GetCallingAbilityDisplayId(), DISPLAY_ID_INVALID);
}

/**
 * @tc.name: GetCallingAbilityDisplayId_shouldReturnInvalid_WhenListContainsOneId
 * @tc.desc: Test GetCallingAbilityDisplayId function when displayIdList_ contains one id.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetCallingAbilityDisplayId_shouldReturnInvalid_WhenListContainsOneId, TestSize.Level1)
{
    DisplayManager displayManager;
    displayManager.displayIdList_.clear();
    ASSERT_TRUE(SingletonContainer::Get<DisplayManagerAdapter>().InitDMSProxy());
    sptr<IRemoteObject> obj;
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(SingletonContainer::Get<DisplayManagerAdapter>().screenSessionManagerServiceProxy_, nullptr);
        obj = SingletonContainer::Get<DisplayManagerAdapter>().screenSessionManagerServiceProxy_->AsObject();
    } else {
        ASSERT_NE(SingletonContainer::Get<DisplayManagerAdapter>().displayManagerServiceProxy_, nullptr);
        obj = SingletonContainer::Get<DisplayManagerAdapter>().displayManagerServiceProxy_->AsObject();
    }
    sptr<IRemoteObject> weakPtr = obj;
    DisplayId displayId = DISPLAY_ID_INVALID;
    displayManager.displayIdList_.emplace_back(weakPtr, displayId);
    EXPECT_EQ(displayManager.GetCallingAbilityDisplayId(), DISPLAY_ID_INVALID);
}

/**
 * @tc.name: GetCallingAbilityDisplayId_shouldReturnInvalid_WhenListContainsMultipleDifferentIds
 * @tc.desc: Test GetCallingAbilityDisplayId function when displayIdList_ multiple different ids.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetCallingAbilityDisplayId_shouldReturnInvalid_WhenListContainsMultipleDifferentIds,
    TestSize.Level1)
{
    DisplayManager displayManager;
    displayManager.displayIdList_.clear();

    ASSERT_TRUE(SingletonContainer::Get<DisplayManagerAdapter>().InitDMSProxy());
    sptr<IRemoteObject> obj;
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(SingletonContainer::Get<DisplayManagerAdapter>().screenSessionManagerServiceProxy_, nullptr);
        obj = SingletonContainer::Get<DisplayManagerAdapter>().screenSessionManagerServiceProxy_->AsObject();
    } else {
        ASSERT_NE(SingletonContainer::Get<DisplayManagerAdapter>().displayManagerServiceProxy_, nullptr);
        obj = SingletonContainer::Get<DisplayManagerAdapter>().displayManagerServiceProxy_->AsObject();
    }
    sptr<IRemoteObject> weakPtr = obj;
    DisplayId displayId = DISPLAY_ID_INVALID;
    displayManager.displayIdList_.emplace_back(weakPtr, displayId);

    ASSERT_TRUE(SingletonContainer::Get<DisplayManagerAdapter>().InitDMSProxy());
    sptr<IRemoteObject> obj_01;
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(SingletonContainer::Get<DisplayManagerAdapter>().screenSessionManagerServiceProxy_, nullptr);
        obj_01 = SingletonContainer::Get<DisplayManagerAdapter>().screenSessionManagerServiceProxy_->AsObject();
    } else {
        ASSERT_NE(SingletonContainer::Get<DisplayManagerAdapter>().displayManagerServiceProxy_, nullptr);
        obj_01 = SingletonContainer::Get<DisplayManagerAdapter>().displayManagerServiceProxy_->AsObject();
    }
    sptr<IRemoteObject> weakPtr_01 = obj_01;
    DisplayId displayId_01 = 2;
    displayManager.displayIdList_.emplace_back(weakPtr_01, displayId_01);

    EXPECT_EQ(displayManager.GetCallingAbilityDisplayId(), DISPLAY_ID_INVALID);
}

/**
 * @tc.name: ForceSetAndRestoreFoldStatus
 * @tc.desc: ForceSetAndRestoreFoldStatus
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ForceSetAndRestoreFoldStatus, TestSize.Level1)
{
    if (!DisplayManager::GetInstance().IsFoldable()) {
        GTEST_SKIP();
    }
    DisplayManager displayManager;
    DMError ret = displayManager.ForceSetFoldStatusAndLock(FoldStatus::FOLDED);
    EXPECT_EQ(ret, DMError::DM_OK);
}

/**
 * @tc.name: ShouldReturnUNKNOWN
 * @tc.desc: GetFoldDisplayMode returns UNKNOWN
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ShouldReturnUNKNOWN, TestSize.Level1)
{
    DisplayManager displayManager;
    DisplayManagerAdapter displayManagerAdapter;
    SingletonContainer::Get<DisplayManagerAdapter>().InitDMSProxy();
    displayManagerAdapter.SetFoldDisplayMode(FoldDisplayMode::GLOBAL_FULL);

    auto result = displayManager.GetFoldDisplayModeForExternal();

    EXPECT_EQ(result, OHOS::Rosen::FoldDisplayMode::UNKNOWN);
}

/**
 * @tc.name: RegisterAvailableAreaListener001
 * @tc.desc: RegisterAvailableAreaListener001 with nullptr listener
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterAvailableAreaListener001, TestSize.Level1)
{
    DisplayManager dm;
    auto result = dm.RegisterAvailableAreaListener(nullptr, 1);
    EXPECT_EQ(result, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: RegisterAvailableAreaListener002
 * @tc.desc: RegisterAvailableAreaListener002 with non-null listener
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterAvailableAreaListener002, TestSize.Level1)
{
    DisplayManager dm;
    sptr<DisplayManager::IAvailableAreaListener> listener;
    listener = new DisplayManager::IAvailableAreaListener();
    auto result = dm.RegisterAvailableAreaListener(listener, 1);
    EXPECT_EQ(result, DMError::DM_OK);
}

/**
 * @tc.name: ShouldRegisterListenerWhenAgentIsNull
 * @tc.desc: ShouldRegisterListenerWhenAgentIsNull
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ShouldRegisterListenerWhenAgentIsNull, TestSize.Level1)
{
    DisplayManager dm;
    sptr<DisplayManager::IAvailableAreaListener> listener;
    listener = new DisplayManager::IAvailableAreaListener();
    DisplayId displayId = 1;

    DMError result = dm.RegisterAvailableAreaListener(listener, displayId);

    EXPECT_EQ(result, DMError::DM_OK);
}

/**
 * @tc.name: UnregisterAvailableAreaListener001
 * @tc.desc: UnregisterAvailableAreaListener001
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterAvailableAreaListener001, TestSize.Level1)
{
    DisplayManager dm;
    auto result = dm.UnregisterAvailableAreaListener(nullptr, 1);
    EXPECT_EQ(result, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: UnregisterAvailableAreaListener002
 * @tc.desc: UnregisterAvailableAreaListener002
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterAvailableAreaListener002, TestSize.Level1)
{
    DisplayManager dm;
    sptr<DisplayManager::IAvailableAreaListener> listener;
    listener = new DisplayManager::IAvailableAreaListener();
    DisplayId displayId = 1;

    EXPECT_EQ(dm.UnregisterAvailableAreaListener(listener, displayId), DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: UnregisterAvailableAreaListener003
 * @tc.desc: UnregisterAvailableAreaListener003
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterAvailableAreaListener003, TestSize.Level1)
{
    DisplayManager dm;
    sptr<DisplayManager::IAvailableAreaListener> listener;
    listener = new DisplayManager::IAvailableAreaListener();
    auto result = dm.UnregisterAvailableAreaListener(nullptr, 1);
    EXPECT_EQ(result, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: UnregisterAvailableAreaListener004
 * @tc.desc: UnregisterAvailableAreaListener004
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterAvailableAreaListener004, TestSize.Level1)
{
    DisplayManager displayManager;
    sptr<DisplayManager::IAvailableAreaListener> listener;
    listener = new DisplayManager::IAvailableAreaListener();
    DisplayId displayId = 100;

    DMError result = displayManager.UnregisterAvailableAreaListener(listener, displayId);

    EXPECT_EQ(result, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: UnregisterAvailableAreaListener005
 * @tc.desc: UnregisterAvailableAreaListener005
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterAvailableAreaListener005, TestSize.Level1)
{
    DisplayManager displayManager;
    sptr<DisplayManager::IAvailableAreaListener> listener;
    listener = new DisplayManager::IAvailableAreaListener();
    DisplayId displayId = 1;

    std::set<sptr<DisplayManager::IAvailableAreaListener>> mySet;
    mySet.insert(listener);
    displayManager.pImpl_->availableAreaListenersMap_.insert({displayId, mySet});
    DMError result = displayManager.UnregisterAvailableAreaListener(listener, displayId);

    EXPECT_EQ(result, DMError::DM_OK);
}

/**
 * @tc.name: UnregisterAvailableAreaListener006
 * @tc.desc: UnregisterAvailableAreaListener006
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterAvailableAreaListener006, TestSize.Level1)
{
    DisplayManager displayManager;
    sptr<DisplayManager::IAvailableAreaListener> listener;
    listener = new DisplayManager::IAvailableAreaListener();
    DisplayId displayId = 1;

    std::set<sptr<DisplayManager::IAvailableAreaListener>> mySet;
    displayManager.pImpl_->availableAreaListenersMap_.insert({displayId, mySet});
    DMError result = displayManager.UnregisterAvailableAreaListener(listener, displayId);

    EXPECT_EQ(result, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: GetScreenshotWithOption_ShouldReturnNull_WhenDisplayIdInvalid
 * @tc.desc: Test GetScreenshotWithOption function when display is idInvalid
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenshotWithOption_ShouldReturnNull_WhenDisplayIdInvalid, TestSize.Level1)
{
    CaptureOption captureOption;
    captureOption.displayId_ = DISPLAY_ID_INVALID;
    DmErrorCode errorCode;

    std::shared_ptr<Media::PixelMap> result =
        DisplayManager::GetInstance().GetScreenshotWithOption(captureOption, &errorCode);
    EXPECT_EQ(result, nullptr);
}

/**
 * @tc.name: GetScreenshotWithOption_ShouldReturnNull_WhenGetSnapshotFailed
 * @tc.desc: Test GetScreenshotWithOption function when GetDisplaySnapshotWithOption returns nullptr.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenshotWithOption_ShouldReturnNull_WhenGetSnapshotFailed, TestSize.Level1)
{
    CaptureOption captureOption;
    captureOption.displayId_ = 1;
    DmErrorCode errorCode;

    std::shared_ptr<Media::PixelMap> result =
        DisplayManager::GetInstance().GetScreenshotWithOption(captureOption, &errorCode);
    EXPECT_EQ(result, nullptr);
}

/**
 * @tc.name: ShouldReturnNullptrWhenScreenshotCaptureFailes
 * @tc.desc: Test screenshot capture failure
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ShouldReturnNullptrWhenScreenshotCaptureFailes, TestSize.Level1)
{
    CaptureOption captureOption;
    Media::Rect rect;
    Media::Size size;
    int rotation = 0;
    DmErrorCode errorCode;

    auto result =
        DisplayManager::GetInstance().GetScreenshotWithOption(captureOption, rect, size, rotation, &errorCode);
    EXPECT_EQ(result, nullptr);
}

/**
 * @tc.name: GetScreenshotWithOption_GetScreenshotWithOption_001
 * @tc.desc: Test GetScreenshotWithOption
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenshotWithOption_GetScreenshotWithOption_001, TestSize.Level1)
{
    CaptureOption captureOption;
    Media::Rect rect = { 0, 0, 100, 100 };
    Media::Size size = { 200, 200 };
    int rotation = 0;
    captureOption.displayId_ = 0;
    captureOption.isCaptureFullOfScreen_ = false;
    captureOption.isNeedNotify_ = false;
    DmErrorCode errorCode;
    auto checkResult = DisplayManager::GetInstance().CheckUseGpuScreenshotWithOption(rect, size);
    EXPECT_EQ(checkResult, false);
    auto result =
        DisplayManager::GetInstance().GetScreenshotWithOption(captureOption, rect, size, rotation, &errorCode);
    EXPECT_EQ(result->GetWidth(), size.width);
    EXPECT_EQ(result->GetHeight(), size.height);
}

/**
 * @tc.name: GetScreenshotWithOption_GetScreenshotWithOption_002
 * @tc.desc: Test screenshot capture success
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenshotWithOption_GetScreenshotWithOption_002, TestSize.Level1)
{
    CaptureOption captureOption;
    Media::Rect rect = { 0, 0, 0, 0 };
    Media::Size size = { 50, 50 };
    int rotation = 0;
    captureOption.displayId_ = 0;
    captureOption.isCaptureFullOfScreen_ = false;
    captureOption.isNeedNotify_ = false;
    DmErrorCode errorCode;
    auto checkResult = DisplayManager::GetInstance().CheckUseGpuScreenshotWithOption(rect, size);
    EXPECT_EQ(checkResult, false);
    auto result =
        DisplayManager::GetInstance().GetScreenshotWithOption(captureOption, rect, size, rotation, &errorCode);
    EXPECT_EQ(result->GetWidth(), size.width);
    EXPECT_EQ(result->GetHeight(), size.height);
}

/**
 * @tc.name: GetScreenshotWithOption_GetScreenshotWithOption_003
 * @tc.desc: Test screenshot capture success
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenshotWithOption_GetScreenshotWithOption_003, TestSize.Level1)
{
    CaptureOption captureOption;
    Media::Rect rect = { 10, 10, 400, 400 };
    Media::Size size = { 200, 200 };
    int rotation = 0;
    captureOption.displayId_ = 0;
    captureOption.isCaptureFullOfScreen_ = false;
    captureOption.isNeedNotify_ = false;
    DmErrorCode errorCode;
    auto checkResult = DisplayManager::GetInstance().CheckUseGpuScreenshotWithOption(rect, size);
    EXPECT_EQ(checkResult, true);
    auto result =
        DisplayManager::GetInstance().GetScreenshotWithOption(captureOption, rect, size, rotation, &errorCode);
    EXPECT_EQ(result->GetWidth(), size.width);
    EXPECT_EQ(result->GetHeight(), size.height);
}

/**
 * @tc.name: GetScreenshotWithOption_GetScreenshotWithOption_004
 * @tc.desc: Test screenshot capture failure
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenshotWithOption_GetScreenshotWithOption_004, TestSize.Level1)
{
    CaptureOption captureOption;
    Media::Rect rect = { 10, 10, 0, 400 };
    Media::Size size = { 200, 200 };
    int rotation = 0;
    captureOption.displayId_ = 0;
    captureOption.isCaptureFullOfScreen_ = false;
    captureOption.isNeedNotify_ = false;
    DmErrorCode errorCode;
    auto checkResult = DisplayManager::GetInstance().CheckUseGpuScreenshotWithOption(rect, size);
    EXPECT_EQ(checkResult, false);
    auto result =
        DisplayManager::GetInstance().GetScreenshotWithOption(captureOption, rect, size, rotation, &errorCode);
    EXPECT_EQ(result, nullptr);
}

/**
 * @tc.name: GetScreenshotWithOption_GetScreenshotWithOption_005
 * @tc.desc: Test screenshot capture failure
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenshotWithOption_GetScreenshotWithOption_005, TestSize.Level1)
{
    CaptureOption captureOption;
    Media::Rect rect = { 10, 10, 400, 0 };
    Media::Size size = { 200, 200 };
    int rotation = 0;
    captureOption.displayId_ = 0;
    captureOption.isCaptureFullOfScreen_ = false;
    captureOption.isNeedNotify_ = false;
    DmErrorCode errorCode;
    auto checkResult = DisplayManager::GetInstance().CheckUseGpuScreenshotWithOption(rect, size);
    EXPECT_EQ(checkResult, false);
    auto result =
        DisplayManager::GetInstance().GetScreenshotWithOption(captureOption, rect, size, rotation, &errorCode);
    EXPECT_EQ(result, nullptr);
}

/**
 * @tc.name: GetScreenshotWithOption_GetScreenshotWithOption_006
 * @tc.desc: Test screenshot capture failure
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenshotWithOption_GetScreenshotWithOption_006, TestSize.Level1)
{
    CaptureOption captureOption;
    Media::Rect rect = { -1, 0, 400, 400 };
    Media::Size size = { 200, 200 };
    int rotation = 0;
    captureOption.displayId_ = 0;
    captureOption.isCaptureFullOfScreen_ = false;
    captureOption.isNeedNotify_ = false;
    DmErrorCode errorCode;

    auto result =
        DisplayManager::GetInstance().GetScreenshotWithOption(captureOption, rect, size, rotation, &errorCode);
    EXPECT_EQ(result, nullptr);
    rect = { 0, -1, 400, 400 };
    result = DisplayManager::GetInstance().GetScreenshotWithOption(captureOption, rect, size, rotation, &errorCode);
    EXPECT_EQ(result, nullptr);
    rect = { -1, -1, 400, 400 };
    result = DisplayManager::GetInstance().GetScreenshotWithOption(captureOption, rect, size, rotation, &errorCode);
    EXPECT_EQ(result, nullptr);
}

/**
 * @tc.name: GetScreenshotWithOption_GetScreenshotWithOption_007
 * @tc.desc: Test screenshot capture failure
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenshotWithOption_GetScreenshotWithOption_007, TestSize.Level1)
{
    CaptureOption captureOption;
    Media::Rect rect = { 0, 0, 400, 400 };
    Media::Size size = { 50000, 0 };
    int rotation = 0;
    captureOption.displayId_ = 0;
    captureOption.isCaptureFullOfScreen_ = false;
    captureOption.isNeedNotify_ = false;
    DmErrorCode errorCode;
    auto result =
        DisplayManager::GetInstance().GetScreenshotWithOption(captureOption, rect, size, rotation, &errorCode);
    EXPECT_EQ(result, nullptr);
    size = { 0, 50000 };
    result = DisplayManager::GetInstance().GetScreenshotWithOption(captureOption, rect, size, rotation, &errorCode);
    EXPECT_EQ(result, nullptr);
    size = { 50000, 50000 };
    result = DisplayManager::GetInstance().GetScreenshotWithOption(captureOption, rect, size, rotation, &errorCode);
    EXPECT_EQ(result, nullptr);
}

/**
 * @tc.name: GetScreenshotWithOption_GetScreenshotWithOption_008
 * @tc.desc: Test screenshot capture failure
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenshotWithOption_GetScreenshotWithOption_008, TestSize.Level1)
{
    CaptureOption captureOption;
    Media::Rect rect = { 10, 10, 400, 400 };
    Media::Size size = { 800, 800 };
    int rotation = 0;
    captureOption.displayId_ = 0;
    captureOption.isCaptureFullOfScreen_ = false;
    captureOption.isNeedNotify_ = false;
    DmErrorCode errorCode;

    auto result =
        DisplayManager::GetInstance().GetScreenshotWithOption(captureOption, rect, size, rotation, &errorCode);
    EXPECT_EQ(result->GetWidth(), size.width);
    EXPECT_EQ(result->GetHeight(), size.height);
}

/**
 * @tc.name: GetScreenshotWithOption_CheckUseGpuScreenshotWithOption_001
 * @tc.desc: Test CheckUseGpuScreenshotWithOption true
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenshotWithOption_CheckUseGpuScreenshotWithOption_001, TestSize.Level1)
{
    CaptureOption captureOption;
    Media::Rect rect = { 0, 10, 400, 400 };
    Media::Size size = { 400, 400 };
    auto result = DisplayManager::GetInstance().CheckUseGpuScreenshotWithOption(rect, size);
    EXPECT_EQ(result, true);
    rect = { 10, 0, 400, 400 };
    result = DisplayManager::GetInstance().CheckUseGpuScreenshotWithOption(rect, size);
    EXPECT_EQ(result, true);
    rect = { 0, 0, 400, 400 };
    result = DisplayManager::GetInstance().CheckUseGpuScreenshotWithOption(rect, size);
    EXPECT_EQ(result, true);
    rect = { 0, 0, 0, 400 };
    result = DisplayManager::GetInstance().CheckUseGpuScreenshotWithOption(rect, size);
    EXPECT_EQ(result, false);
    rect = { 0, 0, 400, 0 };
    result = DisplayManager::GetInstance().CheckUseGpuScreenshotWithOption(rect, size);
    EXPECT_EQ(result, false);
    rect = { 0, 0, 400, 400 };
    size = { 0, 400 };
    result = DisplayManager::GetInstance().CheckUseGpuScreenshotWithOption(rect, size);
    EXPECT_EQ(result, false);
    size = { 400, 0 };
    result = DisplayManager::GetInstance().CheckUseGpuScreenshotWithOption(rect, size);
    EXPECT_EQ(result, false);
    size = { 0, 0 };
    result = DisplayManager::GetInstance().CheckUseGpuScreenshotWithOption(rect, size);
    EXPECT_EQ(result, false);
}

/**
 * @tc.name: GetScreenshotWithOptionUseGpu_GetScreenshotWithOptionUseGpu_001
 * @tc.desc: Test GetScreenshotWithOptionUseGpu
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenshotWithOptionUseGpu_GetScreenshotWithOptionUseGpu_001, TestSize.Level1)
{
    CaptureOption captureOption;
    Media::Rect rect = { 10, 10, 400, 400 };
    Media::Size size = { 200, 200 };
    int rotation = 0;
    captureOption.displayId_ = 0;
    captureOption.isCaptureFullOfScreen_ = false;
    captureOption.isNeedNotify_ = false;
    DmErrorCode errorCode;

    auto result =
        DisplayManager::GetInstance().GetScreenshotWithOptionUseGpu(captureOption, rect, size, rotation, &errorCode);
    EXPECT_EQ(result->GetWidth(), size.width);
    EXPECT_EQ(result->GetHeight(), size.height);
}

/**
 * @tc.name: GetScreenshotWithOptionUseGpu_GetScreenshotWithOptionUseGpu_002
 * @tc.desc: Test GetScreenshotWithOptionUseGpu
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenshotWithOptionUseGpu_GetScreenshotWithOptionUseGpu_002, TestSize.Level1)
{
    CaptureOption captureOption;
    Media::Rect rect = { 10, 10, 400, 400 };
    Media::Size size = { 800, 800 };
    int rotation = 0;
    captureOption.displayId_ = 0;
    captureOption.isCaptureFullOfScreen_ = false;
    captureOption.isNeedNotify_ = false;
    DmErrorCode errorCode;

    auto result =
        DisplayManager::GetInstance().GetScreenshotWithOptionUseGpu(captureOption, rect, size, rotation, &errorCode);
    EXPECT_EQ(result, nullptr);
    rect = { -1, 10, 800, 800 };
    result =
        DisplayManager::GetInstance().GetScreenshotWithOptionUseGpu(captureOption, rect, size, rotation, &errorCode);
    EXPECT_EQ(result->GetWidth(), size.width);
    EXPECT_EQ(result->GetHeight(), size.height);
    rect = { 10, -1, 800, 800 };
    result =
        DisplayManager::GetInstance().GetScreenshotWithOptionUseGpu(captureOption, rect, size, rotation, &errorCode);
    EXPECT_EQ(result->GetWidth(), size.width);
    EXPECT_EQ(result->GetHeight(), size.height);
    rect = { -1, -1, 800, 800 };
    result =
        DisplayManager::GetInstance().GetScreenshotWithOptionUseGpu(captureOption, rect, size, rotation, &errorCode);
    EXPECT_EQ(result->GetWidth(), size.width);
    EXPECT_EQ(result->GetHeight(), size.height);
}

/**
 * @tc.name: GetScreenHDRshotWithOption_ShouldReturnNull_WhenDisplayIdInvalid
 * @tc.desc: Test GetScreenHDRshotWithOption function when display is idInvalid
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenHDRshotWithOption_ShouldReturnNull_WhenDisplayIdInvalid, TestSize.Level1)
{
    CaptureOption captureOption;
    captureOption.displayId_ = DISPLAY_ID_INVALID;
    DmErrorCode errorCode;
 
    std::vector<std::shared_ptr<Media::PixelMap>> pixRVec= { nullptr, nullptr };
    std::vector<std::shared_ptr<Media::PixelMap>> result =
        DisplayManager::GetInstance().GetScreenHDRshotWithOption(captureOption, errorCode);
    EXPECT_EQ(result, pixRVec);
}
 
/**
 * @tc.name: GetScreenHDRshotWithOption_ShouldReturnNull_WhenGetSnapshotFailed
 * @tc.desc: Test GetScreenHDRshotWithOption function when GetDisplaySnapshotWithOption returns { nullptr, nullptr }.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenHDRshotWithOption_ShouldReturnNull_WhenGetSnapshotFailed, TestSize.Level1)
{
    CaptureOption captureOption;
    captureOption.displayId_ = DEFAULT_DISPLAY;
    DmErrorCode errorCode;
 
    std::vector<std::shared_ptr<Media::PixelMap>> pixRVec= { nullptr, nullptr };
    std::vector<std::shared_ptr<Media::PixelMap>> result =
        DisplayManager::GetInstance().GetScreenHDRshotWithOption(captureOption, errorCode);
    EXPECT_EQ(result, pixRVec);
}
 
/**
 * @tc.name: GetScreenHDRshotWithOption_WhenDisplayIdIsValidButSnapshotFails
 * @tc.desc: Test that the function returns a vector with two nullptrs when displayId is valid but snapshot fails.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenHDRshotWithOption_WhenDisplayIdIsValidButSnapshotFails, TestSize.Level1)
{
    if (!SceneBoardJudgement::IsSceneBoardEnabled()) {
        return;
    }
    CaptureOption captureOption;
    captureOption.displayId_ = DEFAULT_DISPLAY;
    DmErrorCode errorCode;
 
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
 
    EXPECT_CALL(m->Mock(), GetDisplayHDRSnapshotWithOption(_, _)).Times(1).WillOnce(
        Return(std::vector<std::shared_ptr<Media::PixelMap>> { nullptr, nullptr }));
 
    std::vector<std::shared_ptr<Media::PixelMap>> result =
        DisplayManager::GetInstance().GetScreenHDRshotWithOption(captureOption, errorCode);
 
    EXPECT_EQ(result.size(), PIXELMAP_SIZE);
    EXPECT_EQ(result[SDR_PIXELMAP], nullptr);
    EXPECT_EQ(result[HDR_PIXELMAP], nullptr);
}

/**
 * @tc.name: GetScreenHDRshotWithOption_GetScreenHDRshotWithOption_one
 * @tc.desc: Test that the function returns a vector with two nullptrs when displayId is valid but snapshot fails.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetScreenHDRshotWithOption_GetScreenHDRshotWithOption_one, TestSize.Level1)
{
    CaptureOption captureOption;
    captureOption.displayId_ = DEFAULT_DISPLAY;
    DmErrorCode errorCode;
 
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
 
    EXPECT_CALL(m->Mock(), GetDisplayHDRSnapshotWithOption(_, _)).Times(1).WillOnce(
        Return(std::vector<std::shared_ptr<Media::PixelMap>> { nullptr }));
 
    std::vector<std::shared_ptr<Media::PixelMap>> result =
        DisplayManager::GetInstance().GetScreenHDRshotWithOption(captureOption, errorCode);
 
    EXPECT_EQ(result.size(), PIXELMAP_SIZE);
    EXPECT_EQ(result[SDR_PIXELMAP], nullptr);
    EXPECT_EQ(result[HDR_PIXELMAP], nullptr);
}

/**
 * @tc.name: GetPrimaryDisplaySystemDpi
 * @tc.desc: Test GetPrimaryDisplaySystemDpi
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetPrimaryDisplaySystemDpi, TestSize.Level1)
{
    float dpi = SingletonContainer::Get<DisplayManager>().GetPrimaryDisplaySystemDpi();
    SingletonContainer::Get<DisplayManagerAdapter>().InitDMSProxy();
    sptr<DisplayInfo> displayInfo = SingletonContainer::Get<DisplayManagerAdapter>().GetPrimaryDisplayInfo();
    ASSERT_NE(displayInfo, nullptr);
    float primaryDisplaySystemDpi = displayInfo->GetDefaultVirtualPixelRatio();
    EXPECT_EQ(dpi, primaryDisplaySystemDpi);
}

/**
 * @tc.name: SetVirtualScreenAsDefault
 * @tc.desc: Test SetVirtualScreenAsDefault
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, SetVirtualScreenAsDefault, TestSize.Level1)
{
#define SCREENLESS_ENABLE
    uint64_t screenId = 0;
    bool res = SingletonContainer::Get<DisplayManager>().SetVirtualScreenAsDefault(screenId);
    EXPECT_FALSE(res);
#undef SCREENLESS_ENABLE
}

/**
 * @tc.name: GetBrightnessInfo
 * @tc.desc: Test GetBrightnessInfo
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetBrightnessInfo, TestSize.Level1)
{
    uint64_t screenId = 0;
    ScreenBrightnessInfo brightnessInfo;
    DMError res = SingletonContainer::Get<DisplayManager>().GetBrightnessInfo(screenId, brightnessInfo);
    EXPECT_EQ(res, DMError::DM_OK);
}

/**
 * @tc.name: GetSupportsInput
 * @tc.desc: Test GetSupportsInput
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetSupportsInput, TestSize.Level1)
{
    uint64_t screenId = 0;
    bool supportInput;
    DMError res = SingletonContainer::Get<DisplayManager>().GetSupportsInput(screenId, supportInput);
    EXPECT_EQ(res, DMError::DM_OK);
}

/**
 * @tc.name: SetSupportsInput
 * @tc.desc: Test SetSupportsInput
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, SetSupportsInput, TestSize.Level1)
{
    uint64_t screenId = 0;
    bool supportInput = false;
    DMError res = SingletonContainer::Get<DisplayManager>().SetSupportsInput(screenId, supportInput);
    EXPECT_EQ(res, DMError::DM_OK);
    res = SingletonContainer::Get<DisplayManager>().GetSupportsInput(screenId, supportInput);
    EXPECT_EQ(supportInput, false);
}

/**
 * @tc.name: RSIOPluginRenderParamUpdate
 * @tc.desc: Test RSIOPluginRenderParamUpdate
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RSIOPluginRenderParamUpdate, TestSize.Level1)
{
    uint64_t displayId = 0;
    std::vector<uint8_t> params = { 0x01, 0x02, 0x03 };
    DMError res = SingletonContainer::Get<DisplayManager>().RSIOPluginRenderParamUpdate(displayId, params);
    EXPECT_EQ(res, DMError::DM_ERROR_DEVICE_NOT_SUPPORT);
}

/**
 * @tc.name: SetSkipColorSpaceConversion
 * @tc.desc: Test SetSkipColorSpaceConversion
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, SetSkipColorSpaceConversion, TestSize.Level1)
{
    uint64_t displayId = 0;
    bool isSkipColorSpaceConversion = true;
    DMError res = SingletonContainer::Get<DisplayManager>().SetSkipColorSpaceConversion(displayId,
        isSkipColorSpaceConversion);
    EXPECT_EQ(res, DMError::DM_OK);
}

/**
 * @tc.name: GetBundleName
 * @tc.desc: Test SetBundleName
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetBundleName, TestSize.Level1)
{
    uint64_t screenId = 0;
    std::string bundleName = "";
    DMError res = SingletonContainer::Get<DisplayManager>().GetBundleName(screenId, bundleName);
    EXPECT_EQ(res, DMError::DM_OK);
}

/**
 * @tc.name: NotifyAvailableAreaChanged
 * @tc.desc: Test NotifyAvailableAreaChanged
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, NotifyAvailableAreaChanged, TestSize.Level1)
{
    DMRect rect = {2, 2, 2, 2};
    DisplayId displayId = 1234;
    std::set<sptr<DisplayManager::IAvailableAreaListener>> availableAreaSet;
    auto displayManagerImpl = DisplayManager::GetInstance().pImpl_;
    ASSERT_NE(displayManagerImpl, nullptr);
    displayManagerImpl->NotifyAvailableAreaChanged(rect, displayId);
    displayManagerImpl->availableAreaListenersMap_.insert({displayId, availableAreaSet});
    displayManagerImpl->NotifyAvailableAreaChanged(rect, displayId);
}

/**
 * @tc.name: NotifyBrightnessInfoChanged
 * @tc.desc: Test NotifyBrightnessInfoChanged
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, NotifyBrightnessInfoChanged, TestSize.Level1)
{
    DisplayId displayId = 1234;
    ScreenBrightnessInfo info;
    auto displayManagerImpl = DisplayManager::GetInstance().pImpl_;
    ASSERT_NE(displayManagerImpl, nullptr);
    displayManagerImpl->NotifyBrightnessInfoChanged(displayId, info);
}

/**
 * @tc.name: NotifyScreenshot
 * @tc.desc: Test NotifyScreenshot
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, NotifyScreenshot, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    auto displayManagerImpl = DisplayManager::GetInstance().pImpl_;
    ASSERT_NE(displayManagerImpl, nullptr);
    sptr<ScreenshotInfo> info = nullptr;
    displayManagerImpl->NotifyScreenshot(info);
    EXPECT_TRUE(g_errLog.find("info is null") != std::string::npos);
    g_errLog.clear();
    info = sptr<ScreenshotInfo>::MakeSptr();
    displayManagerImpl->NotifyScreenshot(info);
    g_errLog.clear();
}

/**
 * @tc.name: UpdateDisplayIdFromAms_Null_AbilityToken
 * @tc.desc: Test UpdateDisplayIdFromAms with null abilityToken
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UpdateDisplayIdFromAms_Null_AbilityToken, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    DisplayId displayId = 0;
    wptr<IRemoteObject> abilityToken = nullptr;
    SingletonContainer::Get<DisplayManager>().UpdateDisplayIdFromAms(displayId, abilityToken);
    EXPECT_TRUE(g_errLog.find("abilityToken is nullptr") != std::string::npos);
    g_errLog.clear();
 
    sptr<IRemoteObject> obj;
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(SingletonContainer::Get<DisplayManagerAdapter>().screenSessionManagerServiceProxy_, nullptr);
        obj = SingletonContainer::Get<DisplayManagerAdapter>().screenSessionManagerServiceProxy_->AsObject();
    } else {
        ASSERT_NE(SingletonContainer::Get<DisplayManagerAdapter>().displayManagerServiceProxy_, nullptr);
        obj = SingletonContainer::Get<DisplayManagerAdapter>().displayManagerServiceProxy_->AsObject();
    }
    abilityToken = obj;
    displayId = -1;
    SingletonContainer::Get<DisplayManager>().UpdateDisplayIdFromAms(displayId, abilityToken);
    EXPECT_TRUE(g_errLog.find("display id invalid") != std::string::npos);
    g_errLog.clear();
}
 
/**
 * @tc.name: UpdateDisplayIdFromAms_displayIdList_empty
 * @tc.desc: Test UpdateDisplayIdFromAms with empty displayIdList
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UpdateDisplayIdFromAms_displayIdList_empty, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    DisplayManager displayManager;
    displayManager.displayIdList_.clear();
    DisplayId displayId = 123;
    sptr<IRemoteObject> obj;
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(SingletonContainer::Get<DisplayManagerAdapter>().screenSessionManagerServiceProxy_, nullptr);
        obj = SingletonContainer::Get<DisplayManagerAdapter>().screenSessionManagerServiceProxy_->AsObject();
    } else {
        ASSERT_NE(SingletonContainer::Get<DisplayManagerAdapter>().displayManagerServiceProxy_, nullptr);
        obj = SingletonContainer::Get<DisplayManagerAdapter>().displayManagerServiceProxy_->AsObject();
    }
    wptr<IRemoteObject> abilityToken = obj;
    displayManager.UpdateDisplayIdFromAms(displayId, abilityToken);
    EXPECT_TRUE(g_errLog.find("displayIdList_ is empty") != std::string::npos);
    EXPECT_EQ(displayManager.GetCallingAbilityDisplayId(), displayId);
    g_errLog.clear();
}
 
/**
 * @tc.name: UpdateDisplayIdFromAms_Success
 * @tc.desc: Test UpdateDisplayIdFromAms success
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UpdateDisplayIdFromAms_Success, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    DisplayManager displayManager;
    displayManager.displayIdList_.clear();
    sptr<IRemoteObject> obj;
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(SingletonContainer::Get<DisplayManagerAdapter>().screenSessionManagerServiceProxy_, nullptr);
        obj = SingletonContainer::Get<DisplayManagerAdapter>().screenSessionManagerServiceProxy_->AsObject();
    } else {
        ASSERT_NE(SingletonContainer::Get<DisplayManagerAdapter>().displayManagerServiceProxy_, nullptr);
        obj = SingletonContainer::Get<DisplayManagerAdapter>().displayManagerServiceProxy_->AsObject();
    }
    wptr<IRemoteObject> abilityToken = obj;
    displayManager.displayIdList_.emplace_back(abilityToken, 111);
    displayManager.displayIdList_.emplace_back(abilityToken, 222);
    displayManager.displayIdList_.emplace_back(abilityToken, 333);
    DisplayId displayId2 = 123;
    displayManager.UpdateDisplayIdFromAms(displayId2, abilityToken);
    EXPECT_EQ(displayManager.GetCallingAbilityDisplayId(), displayId2);
    g_errLog.clear();
}

/**
 * @tc.name: OnDisplayAttributeChange
 * @tc.desc: OnDisplayAttributeChange test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, OnDisplayAttributeChange, Function | SmallTest | Level1)
{
    sptr<DisplayManager::IDisplayAttributeListener> listener = new DmMockDisplayAttributeListener();
    std::vector<std::string> attributes = {"rotation"};
    DisplayManager::GetInstance().RegisterDisplayAttributeListener(attributes, listener);
    auto displayAttributeAgent = DisplayManager::GetInstance().pImpl_->displayManagerAttributeAgent_;
    ASSERT_NE(displayAttributeAgent, nullptr);
    displayAttributeAgent->OnDisplayAttributeChange(nullptr, attributes);

    sptr<DisplayInfo> displayInfo = new DisplayInfo();
    displayInfo->SetDisplayId(DISPLAY_ID_INVALID);
    displayAttributeAgent->OnDisplayAttributeChange(displayInfo, attributes);

    attributes = {};
    displayAttributeAgent->OnDisplayAttributeChange(displayInfo, attributes);

    displayInfo->SetDisplayId(0);
    attributes = {"rotation"};
    displayAttributeAgent->OnDisplayAttributeChange(displayInfo, attributes);

    ASSERT_NE(displayAttributeAgent->pImpl_, nullptr);
    displayAttributeAgent->pImpl_ = nullptr;
    displayAttributeAgent->OnDisplayAttributeChange(displayInfo, attributes);
    DisplayManager::GetInstance().pImpl_->displayManagerListener_ = nullptr;
}

/**
 * @tc.name: RegisterDisplayAttributeListener
 * @tc.desc: RegisterDisplayAttributeListener test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterDisplayAttributeListener, TestSize.Level1)
{
    sptr<DisplayManager::IDisplayAttributeListener> listener;
    std::vector<std::string> attributes = {"rotation"};
    auto ret = DisplayManager::GetInstance().RegisterDisplayAttributeListener(attributes, listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DmMockDisplayAttributeListener();
    ret = DisplayManager::GetInstance().RegisterDisplayAttributeListener(attributes, listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->RegisterDisplayAttributeListener(attributes, listener));
    listener.clear();
}

/**
 * @tc.name: ImplRegisterDisplayAttributeListener
 * @tc.desc: ImplRegisterDisplayAttributeListener test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ImplRegisterDisplayAttributeListener01, TestSize.Level1)
{
    std::recursive_mutex mutex;
    sptr<DisplayManager::Impl> impl_;
    sptr<DisplayManager::IDisplayAttributeListener> listener;
    DisplayManager::GetInstance().pImpl_->displayManagerAttributeAgent_  = nullptr;
    sptr<DisplayManager::Impl::DisplayManagerAttributeAgent> displayManagerAttributeAgent =
        new DisplayManager::Impl::DisplayManagerAttributeAgent(impl_);
    std::vector<std::string> attributes{};
    auto ret = DisplayManager::GetInstance().pImpl_->RegisterDisplayAttributeListener(attributes, listener);
    attributes = {"rotation"};
    ret = DisplayManager::GetInstance().pImpl_->RegisterDisplayAttributeListener(attributes, listener);
    ASSERT_EQ(ret, SingletonContainer::Get<DisplayManagerAdapter>().RegisterDisplayAttributeAgent(
            attributes, displayManagerAttributeAgent));
    listener = nullptr;
    displayManagerAttributeAgent.clear();
}

/**
 * @tc.name: UnRegisterDisplayAttributeListener01
 * @tc.desc: UnRegisterDisplayAttributeListener test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnRegisterDisplayAttributeListener01, TestSize.Level1)
{
    sptr<DisplayManager::IDisplayAttributeListener> listener;
    auto ret = DisplayManager::GetInstance().UnRegisterDisplayAttributeListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    listener = new DmMockDisplayAttributeListener();
    ret = DisplayManager::GetInstance().UnRegisterDisplayAttributeListener(listener);
    ASSERT_EQ(ret, DisplayManager::GetInstance().pImpl_->UnRegisterDisplayAttributeListener(listener));
    listener.clear();
}

/**
 * @tc.name: UnRegisterDisplayAttributeListener02
 * @tc.desc: UnRegisterDisplayAttributeListener test
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnRegisterDisplayAttributeListener02, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);
    sptr<DisplayManager::IDisplayAttributeListener> listener;
    auto ret = impl.UnRegisterDisplayAttributeListener(listener);
    ASSERT_EQ(ret, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: IsOnboardDisplay
 * @tc.desc: IsOnboardDisplay
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, IsOnboardDisplay, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);

    DisplayId displayId = DISPLAY_ID_INVALID;
    bool isOnboardDisplay = false;
    DisplayManager::GetInstance().IsOnboardDisplay(displayId, isOnboardDisplay);
    EXPECT_TRUE(g_errLog.find("fail") != std::string::npos);

    g_errLog.clear();
    displayId = 10;
    isOnboardDisplay = false;
    DisplayManager::GetInstance().IsOnboardDisplay(displayId, isOnboardDisplay);
    EXPECT_TRUE(g_errLog.find("fail") == std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetCurrentTimeTagNs
 * @tc.desc: GetCurrentTimeTagNs returns valid timestamp
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetCurrentTimeTagNs, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);
    uint64_t timestamp1 = impl.GetCurrentTimeTagNs();
    uint64_t timestamp2 = impl.GetCurrentTimeTagNs();
    EXPECT_GT(timestamp1, 0ULL);
    EXPECT_GT(timestamp2, 0ULL);
    EXPECT_GE(timestamp2, timestamp1);
}

/**
 * @tc.name: CheckNeedUpdateDisplayByTag01
 * @tc.desc: CheckNeedUpdateDisplayByTag with new display (not in global map)
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, CheckNeedUpdateDisplayByTag01, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);
    DisplayId displayId = 100;
    bool needUpdate = impl.CheckNeedUpdateDisplayByTag(displayId);
    EXPECT_TRUE(needUpdate);
    auto iter = impl.globalDisplayTagMap_.find(displayId);
    EXPECT_NE(iter, impl.globalDisplayTagMap_.end());
}

/**
 * @tc.name: CheckNeedUpdateDisplayByTag02
 * @tc.desc: CheckNeedUpdateDisplayByTag with display in global map but not in current map
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, CheckNeedUpdateDisplayByTag02, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);
    DisplayId displayId = 101;
    uint64_t globalTag = 123456789ULL;
    impl.globalDisplayTagMap_[displayId] = globalTag;
    bool needUpdate = impl.CheckNeedUpdateDisplayByTag(displayId);
    EXPECT_TRUE(needUpdate);
}

/**
 * @tc.name: CheckNeedUpdateDisplayByTag03
 * @tc.desc: CheckNeedUpdateDisplayByTag with same tags in both maps
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, CheckNeedUpdateDisplayByTag03, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);
    DisplayId displayId = 102;
    uint64_t tag = 987654321ULL;
    impl.globalDisplayTagMap_[displayId] = tag;
    impl.currentDisplayTagMap_[displayId] = tag;
    bool needUpdate = impl.CheckNeedUpdateDisplayByTag(displayId);
    EXPECT_FALSE(needUpdate);
}

/**
 * @tc.name: CheckNeedUpdateDisplayByTag04
 * @tc.desc: CheckNeedUpdateDisplayByTag with different tags in global and current maps
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, CheckNeedUpdateDisplayByTag04, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);
    DisplayId displayId = 103;
    uint64_t globalTag = 111111111ULL;
    uint64_t currentTag = 222222222ULL;
    impl.globalDisplayTagMap_[displayId] = globalTag;
    impl.currentDisplayTagMap_[displayId] = currentTag;
    bool needUpdate = impl.CheckNeedUpdateDisplayByTag(displayId);
    EXPECT_TRUE(needUpdate);
}

/**
 * @tc.name: NotifyDisplayCreateTagUpdate
 * @tc.desc: NotifyDisplayCreate updates global display tag
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, NotifyDisplayCreateTagUpdate, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);
    sptr<DisplayInfo> displayInfo = new DisplayInfo();
    displayInfo->SetDisplayId(200);
    
    uint64_t timestampBefore = impl.GetCurrentTimeTagNs();
    impl.NotifyDisplayCreate(displayInfo);
    uint64_t timestampAfter = impl.GetCurrentTimeTagNs();
    
    auto iter = impl.globalDisplayTagMap_.find(200);
    ASSERT_NE(iter, impl.globalDisplayTagMap_.end());
    EXPECT_GE(iter->second, timestampBefore);
    EXPECT_LE(iter->second, timestampAfter);
}

/**
 * @tc.name: NotifyDisplayChangeTagUpdate
 * @tc.desc: NotifyDisplayChange updates global display tag
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, NotifyDisplayChangeTagUpdate, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);
    sptr<DisplayInfo> displayInfo = new DisplayInfo();
    displayInfo->SetDisplayId(201);
    
    impl.globalDisplayTagMap_[201] = 1000000ULL;
    impl.NotifyDisplayChange(displayInfo);
    
    auto iter = impl.globalDisplayTagMap_.find(201);
    ASSERT_NE(iter, impl.globalDisplayTagMap_.end());
    EXPECT_GT(iter->second, 1000000ULL);
}

/**
 * @tc.name: NotifyDisplayDestroyCleanup
 * @tc.desc: NotifyDisplayDestroy cleans up tag maps
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, NotifyDisplayDestroyCleanup, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);
    DisplayId displayId = 300;
    
    impl.globalDisplayTagMap_[displayId] = 1000000ULL;
    impl.currentDisplayTagMap_[displayId] = 1000000ULL;
    impl.displayMap_[displayId] = nullptr;
    
    EXPECT_EQ(impl.globalDisplayTagMap_.count(displayId), 1U);
    EXPECT_EQ(impl.currentDisplayTagMap_.count(displayId), 1U);
    EXPECT_EQ(impl.displayMap_.count(displayId), 1U);
    
    impl.NotifyDisplayDestroy(displayId);
    
    EXPECT_EQ(impl.globalDisplayTagMap_.count(displayId), 0U);
    EXPECT_EQ(impl.currentDisplayTagMap_.count(displayId), 0U);
    EXPECT_EQ(impl.displayMap_.count(displayId), 0U);
}

/**
 * @tc.name: NotifyDisplayDestroyNonExistent
 * @tc.desc: NotifyDisplayDestroy with non-existent displayId
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, NotifyDisplayDestroyNonExistent, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);
    DisplayId displayId = 999;
    
    size_t globalSizeBefore = impl.globalDisplayTagMap_.size();
    size_t currentSizeBefore = impl.currentDisplayTagMap_.size();
    size_t displayMapSizeBefore = impl.displayMap_.size();
    
    impl.NotifyDisplayDestroy(displayId);
    
    EXPECT_EQ(impl.globalDisplayTagMap_.size(), globalSizeBefore);
    EXPECT_EQ(impl.currentDisplayTagMap_.size(), currentSizeBefore);
    EXPECT_EQ(impl.displayMap_.size(), displayMapSizeBefore);
}

/**
 * @tc.name: NotifyDisplayChangeNullPtr
 * @tc.desc: NotifyDisplayChange with null DisplayInfo
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, NotifyDisplayChangeNullPtr, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);
    sptr<DisplayInfo> displayInfo = nullptr;
    
    impl.globalDisplayTagMap_[202] = 1000000ULL;
    impl.NotifyDisplayChange(displayInfo);
    
    auto iter = impl.globalDisplayTagMap_.find(202);
    ASSERT_NE(iter, impl.globalDisplayTagMap_.end());
    EXPECT_EQ(iter->second, 1000000ULL);
}

/**
 * @tc.name: NotifyDisplayCreateNullPtr
 * @tc.desc: NotifyDisplayCreate with null DisplayInfo
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, NotifyDisplayCreateNullPtr, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);
    sptr<DisplayInfo> displayInfo = nullptr;
    
    size_t mapSizeBefore = impl.globalDisplayTagMap_.size();
    impl.NotifyDisplayCreate(displayInfo);
    size_t mapSizeAfter = impl.globalDisplayTagMap_.size();
    
    EXPECT_EQ(mapSizeBefore, mapSizeAfter);
}

/**
 * @tc.name: FoldDisplayModeTrans_FullMode
 * @tc.desc: Test FoldDisplayModeTrans with FULL mode returns FULL
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, FoldDisplayModeTrans_FullMode, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);

    FoldDisplayMode result = impl.FoldDisplayModeTrans(FoldDisplayMode::FULL);
    EXPECT_EQ(result, FoldDisplayMode::FULL);
}

/**
 * @tc.name: FoldDisplayModeTrans_LFullMode
 * @tc.desc: Test FoldDisplayModeTrans with L_FULL mode returns FULL
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, FoldDisplayModeTrans_LFullMode, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);

    FoldDisplayMode result = impl.FoldDisplayModeTrans(FoldDisplayMode::L_FULL);
    EXPECT_EQ(result, FoldDisplayMode::FULL);
}

/**
 * @tc.name: FoldDisplayModeTrans_NMainMode
 * @tc.desc: Test FoldDisplayModeTrans with N_MAIN mode returns MAIN
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, FoldDisplayModeTrans_NMainMode, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);

    FoldDisplayMode result = impl.FoldDisplayModeTrans(FoldDisplayMode::N_MAIN);
    EXPECT_EQ(result, FoldDisplayMode::MAIN);
}

/**
 * @tc.name: FoldDisplayModeTrans_VMainMode
 * @tc.desc: Test FoldDisplayModeTrans with V_MAIN mode returns MAIN
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, FoldDisplayModeTrans_VMainMode, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);

    FoldDisplayMode result = impl.FoldDisplayModeTrans(FoldDisplayMode::V_MAIN);
    EXPECT_EQ(result, FoldDisplayMode::MAIN);
}

/**
 * @tc.name: FoldDisplayModeTrans_MainMode
 * @tc.desc: Test FoldDisplayModeTrans with MAIN mode returns MAIN
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, FoldDisplayModeTrans_MainMode, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);

    FoldDisplayMode result = impl.FoldDisplayModeTrans(FoldDisplayMode::MAIN);
    EXPECT_EQ(result, FoldDisplayMode::MAIN);
}

/**
 * @tc.name: FoldDisplayModeTrans_GlobalFullMode
 * @tc.desc: Test FoldDisplayModeTrans with GLOBAL_FULL mode returns GLOBAL_FULL
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, FoldDisplayModeTrans_GlobalFullMode, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);

    FoldDisplayMode result = impl.FoldDisplayModeTrans(FoldDisplayMode::GLOBAL_FULL);
    EXPECT_EQ(result, FoldDisplayMode::GLOBAL_FULL);
}

/**
 * @tc.name: FoldDisplayModeTrans_CoordinationMode
 * @tc.desc: Test FoldDisplayModeTrans with COORDINATION mode returns COORDINATION
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, FoldDisplayModeTrans_CoordinationMode, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);

    FoldDisplayMode result = impl.FoldDisplayModeTrans(FoldDisplayMode::COORDINATION);
    EXPECT_EQ(result, FoldDisplayMode::COORDINATION);
}

/**
 * @tc.name: FoldDisplayModeTrans_UnknownMode
 * @tc.desc: Test FoldDisplayModeTrans with UNKNOWN mode returns UNKNOWN
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, FoldDisplayModeTrans_UnknownMode, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);

    FoldDisplayMode result = impl.FoldDisplayModeTrans(FoldDisplayMode::UNKNOWN);
    EXPECT_EQ(result, FoldDisplayMode::UNKNOWN);
}

/**
 * @tc.name: GetAllDisplaysFilterSpnOuterScreen
 * @tc.desc: Test GetAllDisplays filters SPN outer screen when device is SPN multi-display
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetAllDisplaysFilterSpnOuterScreen, TestSize.Level1)
{
    if (!FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
        GTEST_SKIP() << "not spn device, skipping test.";
    }
    auto displays = DisplayManager::GetInstance().GetAllDisplays();
    for (auto display : displays) {
        ASSERT_NE(display, nullptr);
        EXPECT_NE(display->GetScreenId(), 5);
    }
}
 
/**
 * @tc.name: NotifySpecifiedDisplayPowerEvent_EmptyListeners
 * @tc.desc: Test NotifySpecifiedDisplayPowerEvent with no listeners - should not crash
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, NotifySpecifiedDisplayPowerEvent_EmptyListeners, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);
    ASSERT_NO_FATAL_FAILURE(impl.NotifySpecifiedDisplayPowerEvent(DEFAULT_DISPLAY,
        DisplayPowerEvent::WAKE_UP, EventStatus::BEGIN));
}
 
/**
 * @tc.name: NotifySpecifiedDisplayPowerEvent_SingleListener
 * @tc.desc: Test NotifySpecifiedDisplayPowerEvent with listener notified
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, NotifySpecifiedDisplayPowerEvent_SingleListener, TestSize.Level1)
{
    std::recursive_mutex mutex;
    DisplayManager::Impl impl(mutex);
 
    sptr<IDisplayPowerEventListener> listener = new DmMockDisplayPowerEventListener();
    impl.powerEventListeners_.insert(listener);
    impl.NotifySpecifiedDisplayPowerEvent(DEFAULT_DISPLAY, DisplayPowerEvent::WAKE_UP, EventStatus::BEGIN);
 
    ASSERT_EQ(impl.powerEventListeners_.size(), 1);
    impl.powerEventListeners_.clear();
}

/**
 * @tc.name: on_specified_display_power_event_001
 * @tc.desc: Test on specified display power event_001
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, on_specified_display_power_event_001, TestSize.Level1)
{
    bool isNotified = true;
    sptr<IDisplayPowerEventListener> testListener = new DmMockDisplayPowerEventListener();
    testListener->OnSpecifiedDisplayPowerEvent(0, DisplayPowerEvent::WAKE_UP, EventStatus::BEGIN);
    ASSERT_EQ(isNotified, true);
}

/**
 * @tc.name: GetDisplayByIdSkipCache001
 * @tc.desc: skipCache bypasses a fresh cached entry; the two-arg form still hits it
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetDisplayByIdSkipCache001, TestSize.Level1)
{
    DisplayId displayId = 500;
    sptr<DisplayInfo> displayInfo = new DisplayInfo();
    sptr<Display> display = new Display("displayMock", displayInfo);
    DisplayManager::GetInstance().pImpl_->displayMap_.insert(std::make_pair(displayId, display));
    uint64_t tag = DisplayManager::GetInstance().pImpl_->GetCurrentTimeTagNs();
    DisplayManager::GetInstance().pImpl_->globalDisplayTagMap_[displayId] = tag;
    DisplayManager::GetInstance().pImpl_->currentDisplayTagMap_[displayId] = tag;

    // control: the two-arg form returns the fresh cached entry without the display service
    EXPECT_EQ(DisplayManager::GetInstance().GetDisplayById(displayId, false), display);
    // skipCache bypasses the fresh entry and degrades to nullptr without the display service
    EXPECT_EQ(DisplayManager::GetInstance().GetDisplayById(displayId, false, true), nullptr);

    DisplayManager::GetInstance().pImpl_->displayMap_.erase(displayId);
    DisplayManager::GetInstance().pImpl_->globalDisplayTagMap_.erase(displayId);
    DisplayManager::GetInstance().pImpl_->currentDisplayTagMap_.erase(displayId);
}

/**
 * @tc.name: RegisterTentModeListener01
 * @tc.desc: register tent mode listener: null listener rejected, first register creates agent via adapter,
 *           second register reuses the existing agent without adapter call
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterTentModeListener01, TestSize.Level1)
{
    auto& pImpl = DisplayManager::GetInstance().pImpl_;
    pImpl->tentModeListeners_.clear();
    pImpl->tentModeListenerAgent_ = nullptr;

    sptr<DisplayManager::ITentModeChangeListener> listener = nullptr;
    ASSERT_EQ(DisplayManager::GetInstance().RegisterTentModeListener(listener), DMError::DM_ERROR_NULLPTR);

    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    listener = new DmMockTentModeListener();
    ASSERT_EQ(DisplayManager::GetInstance().RegisterTentModeListener(listener), DMError::DM_OK);
    ASSERT_NE(pImpl->tentModeListenerAgent_, nullptr);
    EXPECT_EQ(pImpl->tentModeListeners_.size(), 1);
    // agent already exists: adapter is not called again, Times(1) still holds
    sptr<DisplayManager::ITentModeChangeListener> listener2 = new DmMockTentModeListener();
    ASSERT_EQ(DisplayManager::GetInstance().RegisterTentModeListener(listener2), DMError::DM_OK);
    EXPECT_EQ(pImpl->tentModeListeners_.size(), 2);

    pImpl->tentModeListeners_.clear();
    pImpl->tentModeListenerAgent_ = nullptr;
}

/**
 * @tc.name: RegisterTentModeListener02
 * @tc.desc: register tent mode listener: adapter failure resets agent and skips listener insertion
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterTentModeListener02, TestSize.Level1)
{
    auto& pImpl = DisplayManager::GetInstance().pImpl_;
    pImpl->tentModeListeners_.clear();
    pImpl->tentModeListenerAgent_ = nullptr;

    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1)
        .WillOnce(Return(DMError::DM_ERROR_IPC_FAILED));
    sptr<DisplayManager::ITentModeChangeListener> listener = new DmMockTentModeListener();
    ASSERT_EQ(DisplayManager::GetInstance().RegisterTentModeListener(listener), DMError::DM_ERROR_IPC_FAILED);
    EXPECT_EQ(pImpl->tentModeListenerAgent_, nullptr);
    EXPECT_EQ(pImpl->tentModeListeners_.size(), 0);
}

/**
 * @tc.name: UnregisterTentModeListener01
 * @tc.desc: unregister tent mode listener: unknown listener rejected, keep-agent path when listeners remain,
 *           last listener releases the agent through the adapter
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterTentModeListener01, TestSize.Level1)
{
    auto& pImpl = DisplayManager::GetInstance().pImpl_;
    pImpl->tentModeListeners_.clear();
    pImpl->tentModeListenerAgent_ = nullptr;

    ASSERT_EQ(DisplayManager::GetInstance().UnregisterTentModeListener(nullptr), DMError::DM_ERROR_NULLPTR);

    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    EXPECT_CALL(m->Mock(), UnregisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    sptr<DisplayManager::ITentModeChangeListener> listener1 = new DmMockTentModeListener();
    sptr<DisplayManager::ITentModeChangeListener> listener2 = new DmMockTentModeListener();
    ASSERT_EQ(DisplayManager::GetInstance().RegisterTentModeListener(listener1), DMError::DM_OK);
    ASSERT_EQ(DisplayManager::GetInstance().RegisterTentModeListener(listener2), DMError::DM_OK);

    sptr<DisplayManager::ITentModeChangeListener> stranger = new DmMockTentModeListener();
    ASSERT_EQ(DisplayManager::GetInstance().UnregisterTentModeListener(stranger), DMError::DM_ERROR_NULLPTR);
    EXPECT_EQ(pImpl->tentModeListeners_.size(), 2);

    ASSERT_EQ(DisplayManager::GetInstance().UnregisterTentModeListener(listener1), DMError::DM_OK);
    EXPECT_EQ(pImpl->tentModeListeners_.size(), 1);
    ASSERT_NE(pImpl->tentModeListenerAgent_, nullptr); // listener left: agent not released yet

    ASSERT_EQ(DisplayManager::GetInstance().UnregisterTentModeListener(listener2), DMError::DM_OK);
    EXPECT_EQ(pImpl->tentModeListeners_.size(), 0);
    EXPECT_EQ(pImpl->tentModeListenerAgent_, nullptr); // last listener: agent released

    ASSERT_EQ(DisplayManager::GetInstance().UnregisterTentModeListener(listener2), DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: GetTentModeStatusAndNotify01
 * @tc.desc: get tent mode status passthrough and tent mode notify distribution via the agent
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetTentModeStatusAndNotify01, TestSize.Level1)
{
    auto& pImpl = DisplayManager::GetInstance().pImpl_;
    pImpl->tentModeListeners_.clear();
    pImpl->tentModeListenerAgent_ = nullptr;

    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), GetTentModeStatus()).Times(1).WillOnce(Return(TentMode::TENT_MODE));
    ASSERT_EQ(DisplayManager::GetInstance().GetTentModeStatus(), TentMode::TENT_MODE);

    sptr<DmMockTentModeListener> listener1 = new DmMockTentModeListener();
    sptr<DmMockTentModeListener> listener2 = new DmMockTentModeListener();
    pImpl->tentModeListeners_.insert(listener1);
    pImpl->tentModeListeners_.insert(listener2);
    sptr<DisplayManager::Impl::DisplayManagerTentModeAgent> agent =
        new DisplayManager::Impl::DisplayManagerTentModeAgent(pImpl);
    agent->NotifyTentModeChanged(TentMode::TENT_MODE);
    EXPECT_EQ(listener1->count, 1);
    EXPECT_EQ(listener1->lastTentMode, TentMode::TENT_MODE);
    EXPECT_EQ(listener2->count, 1);

    pImpl->NotifyTentModeChanged(TentMode::HOVER);
    EXPECT_EQ(listener1->count, 2);
    EXPECT_EQ(listener1->lastTentMode, TentMode::HOVER);
    EXPECT_EQ(listener2->count, 2);

    pImpl->tentModeListeners_.clear();
}

/**
 * @tc.name: ClearTentModeCallback01
 * @tc.desc: clear tent mode callback: agent released via adapter on success and on failure,
 *           second call is a no-op
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, ClearTentModeCallback01, TestSize.Level1)
{
    auto& pImpl = DisplayManager::GetInstance().pImpl_;
    pImpl->tentModeListeners_.clear();
    pImpl->tentModeListenerAgent_ = nullptr;

    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), UnregisterDisplayManagerAgent(_, _)).Times(2)
        .WillOnce(Return(DMError::DM_OK))
        .WillOnce(Return(DMError::DM_ERROR_IPC_FAILED));
    pImpl->tentModeListenerAgent_ = new DisplayManager::Impl::DisplayManagerTentModeAgent(pImpl);
    pImpl->ClearTentModeCallback();
    EXPECT_EQ(pImpl->tentModeListenerAgent_, nullptr);
    // unregister fails: warn only, agent is still released
    pImpl->tentModeListenerAgent_ = new DisplayManager::Impl::DisplayManagerTentModeAgent(pImpl);
    pImpl->ClearTentModeCallback();
    EXPECT_EQ(pImpl->tentModeListenerAgent_, nullptr);
    pImpl->ClearTentModeCallback(); // agent is null: no adapter call, Times(2) still holds
}

/**
 * @tc.name: SecondaryDisplayController01
 * @tc.desc: controller methods with destroyed flag set
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, SecondaryDisplayController01, TestSize.Level1)
{
    g_dmIsDestroyed = true;
    auto controller = DisplayManager::GetInstance().CreateSecondaryDisplayController();
    ASSERT_EQ(controller, nullptr);

    g_dmIsDestroyed = false;
    controller = DisplayManager::GetInstance().CreateSecondaryDisplayController();
    ASSERT_NE(controller, nullptr);

    auto controller2 = DisplayManager::GetInstance().CreateSecondaryDisplayController();
    ASSERT_EQ(controller.GetRefPtr(), controller2.GetRefPtr());

    g_dmIsDestroyed = true;
    ASSERT_EQ(controller->IsSecondaryDisplayAvailable(), false);
    ASSERT_EQ(controller->StartSecondaryDisplay(), DMError::DM_ERROR_NULLPTR);
    ASSERT_EQ(controller->StopSecondaryDisplay(), DMError::DM_ERROR_NULLPTR);
    ASSERT_EQ(controller->RegisterSecondaryDisplayAvailableListener(nullptr), DMError::DM_ERROR_NULLPTR);
    ASSERT_EQ(controller->UnregisterSecondaryDisplayAvailableListener(nullptr), DMError::DM_ERROR_NULLPTR);
    g_dmIsDestroyed = false;
    DisplayManager::GetInstance().secondaryDisplayController_ = nullptr;
}

/**
 * @tc.name: SecondaryDisplayBaseAdapter01
 * @tc.desc: adapter secondary display: proxy null and non-null branches
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, SecondaryDisplayBaseAdapter01, TestSize.Level1)
{
    auto& adapter = SingletonContainer::Get<DisplayManagerAdapter>();
    auto origProxy = adapter.screenSessionManagerServiceProxy_;
    auto origValid = adapter.isProxyValid_;

    adapter.isProxyValid_ = true;
    adapter.screenSessionManagerServiceProxy_ = nullptr;
    EXPECT_EQ(adapter.StartSecondaryDisplay(), DMError::DM_ERROR_DEVICE_NOT_SUPPORT);
    EXPECT_EQ(adapter.StopSecondaryDisplay(), DMError::DM_ERROR_DEVICE_NOT_SUPPORT);
    EXPECT_EQ(adapter.GetSecondaryDisplayAvailable(100), false);

    sptr<IRemoteObject> nullRemote = nullptr;
    adapter.screenSessionManagerServiceProxy_ = new ScreenSessionManagerProxy(nullRemote);
    EXPECT_NE(adapter.StartSecondaryDisplay(), DMError::DM_ERROR_DEVICE_NOT_SUPPORT);
    EXPECT_NE(adapter.StopSecondaryDisplay(), DMError::DM_ERROR_DEVICE_NOT_SUPPORT);
    adapter.GetSecondaryDisplayAvailable(100);

    adapter.screenSessionManagerServiceProxy_ = origProxy;
    adapter.isProxyValid_ = origValid;
}

/**
 * @tc.name: SecondaryDisplayController02
 * @tc.desc: IsSecondaryDisplayAvailable with adapter mock
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, SecondaryDisplayController02, TestSize.Level1)
{
    auto controller = DisplayManager::GetInstance().CreateSecondaryDisplayController();
    ASSERT_NE(controller, nullptr);

    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), GetSecondaryDisplayAvailable(_)).Times(1).WillOnce(Return(true));
    ASSERT_EQ(controller->IsSecondaryDisplayAvailable(), true);
    EXPECT_CALL(m->Mock(), GetSecondaryDisplayAvailable(_)).Times(1).WillOnce(Return(false));
    ASSERT_EQ(controller->IsSecondaryDisplayAvailable(), false);

    DisplayManager::GetInstance().secondaryDisplayController_ = nullptr;
}

/**
 * @tc.name: SecondaryDisplayController03
 * @tc.desc: Start/Stop with adapter mock
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, SecondaryDisplayController03, TestSize.Level1)
{
    auto controller = DisplayManager::GetInstance().CreateSecondaryDisplayController();
    ASSERT_NE(controller, nullptr);

    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), StartSecondaryDisplay()).Times(1).WillOnce(Return(DMError::DM_OK));
    ASSERT_EQ(controller->StartSecondaryDisplay(), DMError::DM_OK);
    EXPECT_CALL(m->Mock(), StartSecondaryDisplay()).Times(1).WillOnce(Return(DMError::DM_ERROR_DEVICE_NOT_SUPPORT));
    ASSERT_EQ(controller->StartSecondaryDisplay(), DMError::DM_ERROR_DEVICE_NOT_SUPPORT);
    EXPECT_CALL(m->Mock(), StopSecondaryDisplay()).Times(1).WillOnce(Return(DMError::DM_OK));
    ASSERT_EQ(controller->StopSecondaryDisplay(), DMError::DM_OK);
    EXPECT_CALL(m->Mock(), StopSecondaryDisplay()).Times(1).WillOnce(Return(DMError::DM_ERROR_IPC_FAILED));
    ASSERT_EQ(controller->StopSecondaryDisplay(), DMError::DM_ERROR_IPC_FAILED);

    DisplayManager::GetInstance().secondaryDisplayController_ = nullptr;
}

/**
 * @tc.name: SecondaryDisplayListener01
 * @tc.desc: Register/Unregister listener full branch matrix
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, SecondaryDisplayListener01, TestSize.Level1)
{
    auto controller = DisplayManager::GetInstance().CreateSecondaryDisplayController();
    ASSERT_NE(controller, nullptr);
    controller->secondaryDisplayAvailableListeners_.clear();
    controller->secondaryDisplayAvailableListenerAgent_ = nullptr;

    ASSERT_EQ(controller->RegisterSecondaryDisplayAvailableListener(nullptr),
        DMError::DM_ERROR_NULLPTR);

    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    sptr<DisplayManager::ISecondaryDisplayAvailableListener> listener = new DmMockSecondaryDisplayListener();
    ASSERT_EQ(controller->RegisterSecondaryDisplayAvailableListener(listener), DMError::DM_OK);
    ASSERT_NE(controller->secondaryDisplayAvailableListenerAgent_, nullptr);
    EXPECT_EQ(controller->secondaryDisplayAvailableListeners_.size(), 1);

    sptr<DisplayManager::ISecondaryDisplayAvailableListener> listener2 = new DmMockSecondaryDisplayListener();
    ASSERT_EQ(controller->RegisterSecondaryDisplayAvailableListener(listener2), DMError::DM_OK);
    EXPECT_EQ(controller->secondaryDisplayAvailableListeners_.size(), 2);

    sptr<DisplayManager::ISecondaryDisplayAvailableListener> listener3 = new DmMockSecondaryDisplayListener();
    ASSERT_EQ(controller->UnregisterSecondaryDisplayAvailableListener(listener3), DMError::DM_ERROR_NULLPTR);
    ASSERT_EQ(controller->UnregisterSecondaryDisplayAvailableListener(nullptr), DMError::DM_ERROR_NULLPTR);

    ASSERT_EQ(controller->UnregisterSecondaryDisplayAvailableListener(listener), DMError::DM_OK);
    EXPECT_EQ(controller->secondaryDisplayAvailableListeners_.size(), 1);
    ASSERT_NE(controller->secondaryDisplayAvailableListenerAgent_, nullptr);

    EXPECT_CALL(m->Mock(), UnregisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    ASSERT_EQ(controller->UnregisterSecondaryDisplayAvailableListener(listener2), DMError::DM_OK);
    EXPECT_EQ(controller->secondaryDisplayAvailableListeners_.size(), 0);
    ASSERT_EQ(controller->secondaryDisplayAvailableListenerAgent_, nullptr);

    controller->secondaryDisplayAvailableListeners_.clear();
    DisplayManager::GetInstance().secondaryDisplayController_ = nullptr;
}

/**
 * @tc.name: SecondaryDisplayListener02
 * @tc.desc: Register with adapter failure
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, SecondaryDisplayListener02, TestSize.Level1)
{
    auto controller = DisplayManager::GetInstance().CreateSecondaryDisplayController();
    ASSERT_NE(controller, nullptr);
    controller->secondaryDisplayAvailableListeners_.clear();
    controller->secondaryDisplayAvailableListenerAgent_ = nullptr;

    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1)
        .WillOnce(Return(DMError::DM_ERROR_IPC_FAILED));
    sptr<DisplayManager::ISecondaryDisplayAvailableListener> listener = new DmMockSecondaryDisplayListener();
    ASSERT_EQ(controller->RegisterSecondaryDisplayAvailableListener(listener),
        DMError::DM_ERROR_IPC_FAILED);
    EXPECT_EQ(controller->secondaryDisplayAvailableListeners_.size(), 0);
    EXPECT_EQ(controller->secondaryDisplayAvailableListenerAgent_, nullptr);

    controller->secondaryDisplayAvailableListeners_.clear();
    DisplayManager::GetInstance().secondaryDisplayController_ = nullptr;
}

/**
 * @tc.name: SecondaryDisplayNotify01
 * @tc.desc: Controller Notify + Agent forward (promote alive/null) all branches
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, SecondaryDisplayNotify01, TestSize.Level1)
{
    auto controller = DisplayManager::GetInstance().CreateSecondaryDisplayController();
    ASSERT_NE(controller, nullptr);
    controller->secondaryDisplayAvailableListeners_.clear();
    sptr<DmMockSecondaryDisplayListener> listener1 = new DmMockSecondaryDisplayListener();
    sptr<DmMockSecondaryDisplayListener> listener2 = new DmMockSecondaryDisplayListener();
    controller->secondaryDisplayAvailableListeners_.insert(listener1);
    controller->secondaryDisplayAvailableListeners_.insert(listener2);

    controller->NotifySecondaryDisplayAvailable(true);
    EXPECT_EQ(listener1->count, 1);
    EXPECT_EQ(listener1->lastIsAvailable, true);
    EXPECT_EQ(listener2->count, 1);
    EXPECT_EQ(listener2->lastIsAvailable, true);

    controller->NotifySecondaryDisplayAvailable(false);
    EXPECT_EQ(listener1->count, 2);
    EXPECT_EQ(listener1->lastIsAvailable, false);
    EXPECT_EQ(listener2->count, 2);
    EXPECT_EQ(listener2->lastIsAvailable, false);

    controller->secondaryDisplayAvailableListeners_.clear();
    controller->NotifySecondaryDisplayAvailable(true);
    controller->NotifySecondaryDisplayAvailable(false);
    EXPECT_EQ(controller->secondaryDisplayAvailableListeners_.size(), 0);

    auto agent = new DisplayManager::SecondaryDisplayController::DisplayManagerSecondaryDisplayAgent(
        controller);
    ASSERT_NE(agent, nullptr);
    controller->secondaryDisplayAvailableListeners_.insert(listener1);
    agent->NotifySecondaryDisplayAvailable(true);
    EXPECT_EQ(listener1->count, 3);

    DisplayManager::GetInstance().secondaryDisplayController_ = nullptr;
    controller = nullptr;
    agent->NotifySecondaryDisplayAvailable(false);
    ASSERT_TRUE(true);
}

/**
 * @tc.name: RegisterDisplayListenerWithOptions01
 * @tc.desc: register display listener with event options: null listener rejected, first register creates
 *           agent via adapter and records options, second register reuses the existing agent
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterDisplayListenerWithOptions01, TestSize.Level1)
{
    auto& pImpl = DisplayManager::GetInstance().pImpl_;
    pImpl->displayManagerListener_ = nullptr;

    DisplayListenerOptions options;
    options.modes = { DisplaySourceMode::MAIN, DisplaySourceMode::SECONDARY };
    ASSERT_EQ(DisplayManager::GetInstance().RegisterDisplayListener(nullptr, options), DMError::DM_ERROR_NULLPTR);

    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    sptr<DmCountingDisplayListener> listener1 = new DmCountingDisplayListener();
    ASSERT_EQ(DisplayManager::GetInstance().RegisterDisplayListener(listener1, options), DMError::DM_OK);
    ASSERT_NE(pImpl->displayManagerListener_, nullptr);
    ASSERT_EQ(pImpl->displayListenerOptionsMap_.count(listener1), 1);
    EXPECT_EQ(pImpl->displayListenerOptionsMap_[listener1].modes, options.modes);

    // agent already exists: adapter is not called again, Times(1) still holds
    sptr<DmCountingDisplayListener> listener2 = new DmCountingDisplayListener();
    DisplayListenerOptions emptyOptions;
    ASSERT_EQ(DisplayManager::GetInstance().RegisterDisplayListener(listener2, emptyOptions), DMError::DM_OK);
    ASSERT_EQ(pImpl->displayListenerOptionsMap_.count(listener2), 1);
    EXPECT_TRUE(pImpl->displayListenerOptionsMap_[listener2].modes.empty());

    pImpl->displayListeners_.erase(listener1);
    pImpl->displayListeners_.erase(listener2);
    pImpl->displayListenerOptionsMap_.erase(listener1);
    pImpl->displayListenerOptionsMap_.erase(listener2);
    pImpl->displayManagerListener_ = nullptr;
}

/**
 * @tc.name: RegisterDisplayListenerWithOptions02
 * @tc.desc: register display listener with event options: adapter failure resets the agent and skips
 *           listener insertion
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, RegisterDisplayListenerWithOptions02, TestSize.Level1)
{
    auto& pImpl = DisplayManager::GetInstance().pImpl_;
    pImpl->displayManagerListener_ = nullptr;

    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1)
        .WillOnce(Return(DMError::DM_ERROR_IPC_FAILED));
    DisplayListenerOptions options;
    options.modes = { DisplaySourceMode::MAIN };
    sptr<DmCountingDisplayListener> listener = new DmCountingDisplayListener();
    ASSERT_EQ(DisplayManager::GetInstance().RegisterDisplayListener(listener, options),
        DMError::DM_ERROR_IPC_FAILED);
    EXPECT_EQ(pImpl->displayManagerListener_, nullptr); // agent reset on failure
    EXPECT_EQ(pImpl->displayListeners_.count(listener), 0); // listener not inserted
    EXPECT_EQ(pImpl->displayListenerOptionsMap_.count(listener), 0); // options not recorded
}

/**
 * @tc.name: UnregisterDisplayListenerRemovesListenerOptions01
 * @tc.desc: unregister display listener removes both the listener and its registered event options
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, UnregisterDisplayListenerRemovesListenerOptions01, TestSize.Level1)
{
    auto& pImpl = DisplayManager::GetInstance().pImpl_;
    pImpl->displayManagerListener_ = nullptr;

    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    DisplayListenerOptions options;
    options.modes = { DisplaySourceMode::SECONDARY };
    sptr<DmCountingDisplayListener> listener = new DmCountingDisplayListener();
    ASSERT_EQ(DisplayManager::GetInstance().RegisterDisplayListener(listener, options), DMError::DM_OK);
    ASSERT_EQ(pImpl->displayListenerOptionsMap_.count(listener), 1);

    ASSERT_EQ(DisplayManager::GetInstance().UnregisterDisplayListener(listener), DMError::DM_OK);
    EXPECT_EQ(pImpl->displayListenerOptionsMap_.count(listener), 0); // options removed together
    EXPECT_EQ(pImpl->displayListeners_.count(listener), 0);

    pImpl->displayManagerListener_ = nullptr;
}

/**
 * @tc.name: OnDisplayCreateFilterBySourceMode01
 * @tc.desc: OnDisplayCreate notifies listener without options, notifies listener whose modes contain
 *           the current source mode, skips listener whose modes do not, and records the source mode
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, OnDisplayCreateFilterBySourceMode01, TestSize.Level1)
{
    auto& pImpl = DisplayManager::GetInstance().pImpl_;
    pImpl->displayManagerListener_ = nullptr;

    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    sptr<DmCountingDisplayListener> noFilterListener = new DmCountingDisplayListener();
    DisplayListenerOptions mainOnly;
    mainOnly.modes = { DisplaySourceMode::MAIN };
    sptr<DmCountingDisplayListener> mainListener = new DmCountingDisplayListener();
    DisplayManager::GetInstance().RegisterDisplayListener(noFilterListener); // no options: notify all
    DisplayManager::GetInstance().RegisterDisplayListener(mainListener, mainOnly);
    auto displayManagerListener = pImpl->displayManagerListener_;
    ASSERT_NE(displayManagerListener, nullptr);

    sptr<DisplayInfo> displayInfo = new DisplayInfo();
    displayInfo->SetDisplayId(600);
    displayInfo->SetDisplaySourceMode(DisplaySourceMode::MAIN);
    displayManagerListener->OnDisplayCreate(displayInfo);
    EXPECT_EQ(noFilterListener->createCount, 1); // no options registered: always notified
    EXPECT_EQ(mainListener->createCount, 1); // MAIN is in registered modes: notified
    EXPECT_EQ(pImpl->displaySourceModeMap_[600], DisplaySourceMode::MAIN); // last known mode recorded

    sptr<DisplayInfo> secondaryInfo = new DisplayInfo();
    secondaryInfo->SetDisplayId(601);
    secondaryInfo->SetDisplaySourceMode(DisplaySourceMode::SECONDARY);
    displayManagerListener->OnDisplayCreate(secondaryInfo);
    EXPECT_EQ(noFilterListener->createCount, 2);
    EXPECT_EQ(mainListener->createCount, 1); // SECONDARY not in {MAIN}: skipped
    EXPECT_EQ(pImpl->displaySourceModeMap_[601], DisplaySourceMode::SECONDARY);

    pImpl->displayListeners_.erase(noFilterListener);
    pImpl->displayListeners_.erase(mainListener);
    pImpl->displayListenerOptionsMap_.erase(mainListener);
    pImpl->displaySourceModeMap_.erase(600);
    pImpl->displaySourceModeMap_.erase(601);
    pImpl->displayManagerListener_ = nullptr;
}

/**
 * @tc.name: OnDisplayChangeFilterBySourceMode01
 * @tc.desc: OnDisplayChange notifies listener without options, notifies listener whose modes contain
 *           the current source mode, skips listener whose modes do not, and updates the source mode
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, OnDisplayChangeFilterBySourceMode01, TestSize.Level1)
{
    auto& pImpl = DisplayManager::GetInstance().pImpl_;
    pImpl->displayManagerListener_ = nullptr;

    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    sptr<DmCountingDisplayListener> noFilterListener = new DmCountingDisplayListener();
    DisplayListenerOptions mainOnly;
    mainOnly.modes = { DisplaySourceMode::MAIN };
    sptr<DmCountingDisplayListener> mainListener = new DmCountingDisplayListener();
    DisplayManager::GetInstance().RegisterDisplayListener(noFilterListener); // no options: notify all
    DisplayManager::GetInstance().RegisterDisplayListener(mainListener, mainOnly);
    auto displayManagerListener = pImpl->displayManagerListener_;
    ASSERT_NE(displayManagerListener, nullptr);

    sptr<DisplayInfo> mainInfo = new DisplayInfo();
    mainInfo->SetDisplayId(700);
    mainInfo->SetDisplaySourceMode(DisplaySourceMode::MAIN);
    displayManagerListener->OnDisplayChange(mainInfo, DisplayChangeEvent::SOURCE_MODE_CHANGED);
    EXPECT_EQ(noFilterListener->changeCount, 1);
    EXPECT_EQ(mainListener->changeCount, 1); // MAIN is in registered modes: notified
    EXPECT_EQ(pImpl->displaySourceModeMap_[700], DisplaySourceMode::MAIN); // mode updated

    sptr<DisplayInfo> mirrorInfo = new DisplayInfo();
    mirrorInfo->SetDisplayId(701);
    mirrorInfo->SetDisplaySourceMode(DisplaySourceMode::MIRROR);
    displayManagerListener->OnDisplayChange(mirrorInfo, DisplayChangeEvent::SOURCE_MODE_CHANGED);
    EXPECT_EQ(noFilterListener->changeCount, 2);
    EXPECT_EQ(mainListener->changeCount, 1); // MIRROR not in {MAIN}: skipped
    EXPECT_EQ(pImpl->displaySourceModeMap_[701], DisplaySourceMode::MIRROR);

    pImpl->displayListeners_.erase(noFilterListener);
    pImpl->displayListeners_.erase(mainListener);
    pImpl->displayListenerOptionsMap_.erase(mainListener);
    pImpl->displaySourceModeMap_.erase(700);
    pImpl->displaySourceModeMap_.erase(701);
    pImpl->displayManagerListener_ = nullptr;
}

/**
 * @tc.name: OnDisplayDestroyFilterBySourceMode01
 * @tc.desc: OnDisplayDestroy filters by last known source mode: no options notified, mode in modes
 *           notified, mode not in modes skipped, unknown mode skipped, recorded mode erased
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, OnDisplayDestroyFilterBySourceMode01, TestSize.Level1)
{
    auto& pImpl = DisplayManager::GetInstance().pImpl_;
    pImpl->displayManagerListener_ = nullptr;

    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    EXPECT_CALL(m->Mock(), RegisterDisplayManagerAgent(_, _)).Times(1).WillOnce(Return(DMError::DM_OK));
    sptr<DmCountingDisplayListener> noFilterListener = new DmCountingDisplayListener();
    DisplayListenerOptions secondaryOnly;
    secondaryOnly.modes = { DisplaySourceMode::SECONDARY };
    DisplayListenerOptions mainOnly;
    mainOnly.modes = { DisplaySourceMode::MAIN };
    sptr<DmCountingDisplayListener> secondaryListener = new DmCountingDisplayListener();
    sptr<DmCountingDisplayListener> mainListener = new DmCountingDisplayListener();
    DisplayManager::GetInstance().RegisterDisplayListener(noFilterListener); // no options: notify all
    DisplayManager::GetInstance().RegisterDisplayListener(secondaryListener, secondaryOnly);
    DisplayManager::GetInstance().RegisterDisplayListener(mainListener, mainOnly);
    auto displayManagerListener = pImpl->displayManagerListener_;
    ASSERT_NE(displayManagerListener, nullptr);

    // seed the last known source mode of display 800 as SECONDARY
    pImpl->displaySourceModeMap_[800] = DisplaySourceMode::SECONDARY;
    displayManagerListener->OnDisplayDestroy(800);
    EXPECT_EQ(noFilterListener->destroyCount, 1); // no options registered: always notified
    EXPECT_EQ(secondaryListener->destroyCount, 1); // last known mode in modes: notified
    EXPECT_EQ(mainListener->destroyCount, 0); // last known mode not in modes: skipped
    EXPECT_EQ(pImpl->displaySourceModeMap_.count(800), 0); // recorded mode erased

    // display 801 has no recorded source mode
    displayManagerListener->OnDisplayDestroy(801);
    EXPECT_EQ(noFilterListener->destroyCount, 2);
    EXPECT_EQ(secondaryListener->destroyCount, 1); // source mode unknown: skipped
    EXPECT_EQ(mainListener->destroyCount, 0); // source mode unknown: skipped

    pImpl->displayListeners_.erase(noFilterListener);
    pImpl->displayListeners_.erase(secondaryListener);
    pImpl->displayListeners_.erase(mainListener);
    pImpl->displayListenerOptionsMap_.erase(secondaryListener);
    pImpl->displayListenerOptionsMap_.erase(mainListener);
    pImpl->displaySourceModeMap_.erase(801);
    pImpl->displayManagerListener_ = nullptr;
}

/**
 * @tc.name: GetAllDisplaysWithListenerOptions01
 * @tc.desc: GetAllDisplays with event options: empty modes return all displays without filter,
 *           non-empty modes keep matching display, filter out unmatched one and skip the display
 *           whose display info is unavailable
 * @tc.type: FUNC
 */
HWTEST_F(DisplayManagerTest, GetAllDisplaysWithListenerOptions01, TestSize.Level1)
{
    auto& pImpl = DisplayManager::GetInstance().pImpl_;
    const DisplayId mainId = 900;
    const DisplayId secondaryId = 901;
    const DisplayId nullInfoId = 902;

    sptr<DisplayInfo> mainInfo = new DisplayInfo();
    mainInfo->SetDisplayId(mainId);
    mainInfo->SetDisplaySourceMode(DisplaySourceMode::MAIN);
    sptr<Display> mainDisplay = new Display("displayMock", mainInfo);
    sptr<DisplayInfo> secondaryInfo = new DisplayInfo();
    secondaryInfo->SetDisplayId(secondaryId);
    secondaryInfo->SetDisplaySourceMode(DisplaySourceMode::SECONDARY);
    sptr<Display> secondaryDisplay = new Display("displayMock", secondaryInfo);
    sptr<Display> nullInfoDisplay = new Display("displayMock", nullptr);

    pImpl->displayMap_.insert(std::make_pair(mainId, mainDisplay));
    pImpl->displayMap_.insert(std::make_pair(secondaryId, secondaryDisplay));
    pImpl->displayMap_.insert(std::make_pair(nullInfoId, nullInfoDisplay));
    for (auto displayId : { mainId, secondaryId, nullInfoId }) {
        uint64_t tag = pImpl->GetCurrentTimeTagNs();
        pImpl->globalDisplayTagMap_[displayId] = tag;
        pImpl->currentDisplayTagMap_[displayId] = tag;
    }

    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();
    std::vector<DisplayId> displayIds = { mainId, secondaryId, nullInfoId };
    EXPECT_CALL(m->Mock(), GetAllDisplayIds(_)).Times(2).WillRepeatedly(Return(displayIds));

    // empty modes: no filter, all displays returned
    DisplayListenerOptions noFilter;
    auto allDisplays = DisplayManager::GetInstance().GetAllDisplays(noFilter);
    EXPECT_EQ(allDisplays.size(), 3u);

    // filter by SECONDARY: matching display kept, unmatched filtered, display without info skipped
    DisplayListenerOptions secondaryOnly;
    secondaryOnly.modes = { DisplaySourceMode::SECONDARY };
    auto filteredDisplays = DisplayManager::GetInstance().GetAllDisplays(secondaryOnly);
    ASSERT_EQ(filteredDisplays.size(), 1u);
    EXPECT_EQ(filteredDisplays[0]->GetId(), secondaryId);

    pImpl->displayMap_.erase(mainId);
    pImpl->displayMap_.erase(secondaryId);
    pImpl->displayMap_.erase(nullInfoId);
    pImpl->globalDisplayTagMap_.erase(mainId);
    pImpl->globalDisplayTagMap_.erase(secondaryId);
    pImpl->globalDisplayTagMap_.erase(nullInfoId);
    pImpl->currentDisplayTagMap_.erase(mainId);
    pImpl->currentDisplayTagMap_.erase(secondaryId);
    pImpl->currentDisplayTagMap_.erase(nullInfoId);
}
}
} // namespace Rosen
} // namespace OHOS
