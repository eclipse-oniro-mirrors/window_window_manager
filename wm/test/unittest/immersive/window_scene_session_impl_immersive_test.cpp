/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <gtest/gtest.h>
#include <parameters.h>

#include "ability_context_impl.h"
#include "display_info.h"
#include "mock_session.h"
#include "mock_uicontent.h"
#include "mock_window_adapter.h"
#include "mock_window_scene_session_impl.h"
#include "scene_board_judgement.h"
#include "singleton_mocker.h"
#include "session/host/include/scene_session.h"
#include "window_impl.h"
#include "window_scene_session_impl.h"
#include "window_session_impl.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {
using Mocker = SingletonMocker<WindowAdapter, MockWindowAdapter>;

class MockAvoidAreaInsetsChangedListener : public IAvoidAreaInsetsChangedListener {
public:
    MOCK_METHOD0(OnAvoidAreaInsetsChanged, void());
};

class WindowSceneSessionImplImmersiveTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    std::shared_ptr<AbilityRuntime::AbilityContext> abilityContext_;
    std::unique_ptr<Mocker> m = std::make_unique<Mocker>();

private:
    static constexpr uint32_t WAIT_SYNC_IN_NS = 200000;
    static constexpr uint32_t WAIT_SERVERAL_FRAMES = 36000;
};

void WindowSceneSessionImplImmersiveTest::SetUpTestCase() {}

void WindowSceneSessionImplImmersiveTest::TearDownTestCase() {}

void WindowSceneSessionImplImmersiveTest::SetUp()
{
    abilityContext_ = std::make_shared<AbilityRuntime::AbilityContextImpl>();
}

void WindowSceneSessionImplImmersiveTest::TearDown()
{
    usleep(WAIT_SYNC_IN_NS);
    abilityContext_ = nullptr;
}

namespace {

/**
 * @tc.name: GetAvoidAreaByType
 * @tc.desc: GetAvoidAreaByType
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, GetAvoidAreaByType, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetAvoidAreaByType");
    sptr<WindowSceneSessionImpl> windowSceneSessionImpl = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    windowSceneSessionImpl->property_->SetPersistentId(1);
    windowSceneSessionImpl->hostSession_ = session;
    AvoidArea avoidArea;
    auto ret = windowSceneSessionImpl->GetAvoidAreaByType(AvoidAreaType::TYPE_CUTOUT, avoidArea);
    EXPECT_EQ(WMError::WM_OK, ret);
    windowSceneSessionImpl->hostSession_ = nullptr;
    ret = windowSceneSessionImpl->GetAvoidAreaByType(AvoidAreaType::TYPE_CUTOUT, avoidArea);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, ret);
}

/**
 * @tc.name: SetOwnSystemBarProperty
 * @tc.desc: SetOwnSystemBarProperty
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, SetOwnSystemBarProperty, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetOwnSystemBarProperty");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    EXPECT_EQ(window->ownSystemBarPropertyMap_.size(), 0);
    PartialSystemBarProperty prop;
    window->SetOwnSystemBarProperty(WindowType::WINDOW_TYPE_STATUS_BAR, prop, SystemBarPropertyOwner::APPLICATION);
    EXPECT_EQ(window->ownSystemBarPropertyMap_.size(), 1);
    EXPECT_EQ(window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].size(), 1);
    window->SetOwnSystemBarProperty(
        WindowType::WINDOW_TYPE_NAVIGATION_INDICATOR, prop, SystemBarPropertyOwner::APPLICATION);
    EXPECT_EQ(window->ownSystemBarPropertyMap_.size(), 2);
    window->SetOwnSystemBarProperty(WindowType::WINDOW_TYPE_STATUS_BAR, prop, SystemBarPropertyOwner::ARKUI_NAVIGATION);
    EXPECT_EQ(window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].size(), 2);
    EXPECT_EQ(window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].front().first,
              SystemBarPropertyOwner::ARKUI_NAVIGATION);
    window->SetOwnSystemBarProperty(WindowType::WINDOW_TYPE_STATUS_BAR, prop, SystemBarPropertyOwner::APPLICATION);
    EXPECT_EQ(window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].size(), 2);
    EXPECT_EQ(window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].front().first,
              SystemBarPropertyOwner::APPLICATION);
    window->SetOwnSystemBarProperty(WindowType::WINDOW_TYPE_STATUS_BAR, prop, SystemBarPropertyOwner::ABILITY_RUNTIME);
    EXPECT_EQ(window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].size(), 3);
    EXPECT_EQ(window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].front().first,
              SystemBarPropertyOwner::ABILITY_RUNTIME);
    window->SetOwnSystemBarProperty(WindowType::WINDOW_TYPE_STATUS_BAR, prop, SystemBarPropertyOwner::APPLICATION);
    EXPECT_EQ(window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].size(), 3);
    EXPECT_EQ(window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].front().first,
              SystemBarPropertyOwner::ABILITY_RUNTIME);
    PartialSystemBarProperty prop2;
    prop2.flag_.enableFlag = true;
    window->SetOwnSystemBarProperty(WindowType::WINDOW_TYPE_STATUS_BAR, prop2, SystemBarPropertyOwner::APPLICATION);
    EXPECT_EQ(window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].size(), 4);
    EXPECT_EQ(window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].front().first,
              SystemBarPropertyOwner::ABILITY_RUNTIME);
}

/**
 * @tc.name: RemoveOwnSystemBarProperty
 * @tc.desc: RemoveOwnSystemBarProperty
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, RemoveOwnSystemBarProperty, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("RemoveOwnSystemBarProperty");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    EXPECT_EQ(window->ownSystemBarPropertyMap_.size(), 0);
    PartialSystemBarProperty prop;
    prop.flag_.enableFlag = true;
    window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR] = std::list<OwnSystemBarPropertyPair>();
    window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].push_front(
        OwnSystemBarPropertyPair(SystemBarPropertyOwner::APPLICATION, prop));
    window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].push_front(
        OwnSystemBarPropertyPair(SystemBarPropertyOwner::ARKUI_NAVIGATION, prop));
    window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].push_front(
        OwnSystemBarPropertyPair(SystemBarPropertyOwner::ATOMIC_SERVICE, prop));
    EXPECT_EQ(window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].size(), 3);
    window->RemoveOwnSystemBarProperty(
        WindowType::WINDOW_TYPE_STATUS_BAR, prop.flag_, SystemBarPropertyOwner::ATOMIC_SERVICE);
    EXPECT_EQ(window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].size(), 2);
    EXPECT_EQ(window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].front().first,
              SystemBarPropertyOwner::ARKUI_NAVIGATION);
    window->RemoveOwnSystemBarProperty(
        WindowType::WINDOW_TYPE_STATUS_BAR, prop.flag_, SystemBarPropertyOwner::ABILITY_RUNTIME);
    EXPECT_EQ(window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].size(), 2);
    EXPECT_EQ(window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].front().first,
              SystemBarPropertyOwner::ARKUI_NAVIGATION);
    SystemBarPropertyFlag invalidMask;
    window->RemoveOwnSystemBarProperty(
        WindowType::WINDOW_TYPE_STATUS_BAR, invalidMask, SystemBarPropertyOwner::ARKUI_NAVIGATION);
    EXPECT_EQ(window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].size(), 2);
    EXPECT_EQ(window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].front().first,
              SystemBarPropertyOwner::ARKUI_NAVIGATION);
    window->RemoveOwnSystemBarProperty(
        WindowType::WINDOW_TYPE_STATUS_BAR, prop.flag_, SystemBarPropertyOwner::ARKUI_NAVIGATION);
    window->RemoveOwnSystemBarProperty(
        WindowType::WINDOW_TYPE_STATUS_BAR, prop.flag_, SystemBarPropertyOwner::APPLICATION);
    EXPECT_EQ(window->ownSystemBarPropertyMap_.size(), 0);
}

/**
 * @tc.name: GetCurrentActiveSystemBarProperty
 * @tc.desc: GetCurrentActiveSystemBarProperty
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, GetCurrentActiveSystemBarProperty, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetCurrentActiveSystemBarProperty");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    // prepare several own properties with different owners and flags
    PartialSystemBarProperty propApp;
    propApp.flag_.backgroundColorFlag = true;
    propApp.backgroundColor_ = 0x111111;

    PartialSystemBarProperty propArk;
    propArk.flag_.contentColorFlag = true;
    propArk.contentColor_ = 0x222222;

    PartialSystemBarProperty propAbility;
    propAbility.flag_.backgroundColorFlag = true;
    propAbility.flag_.enableFlag = true;
    propAbility.backgroundColor_ = 0x333333;
    propAbility.enable_ = false;

    // insert into list: push_front so the last pushed becomes front
    window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR] = std::list<OwnSystemBarPropertyPair>();
    window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].push_front(
        OwnSystemBarPropertyPair(SystemBarPropertyOwner::APPLICATION, propApp));
    window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].push_front(
        OwnSystemBarPropertyPair(SystemBarPropertyOwner::ARKUI_NAVIGATION, propArk));
    window->ownSystemBarPropertyMap_[WindowType::WINDOW_TYPE_STATUS_BAR].push_front(
        OwnSystemBarPropertyPair(SystemBarPropertyOwner::ABILITY_RUNTIME, propAbility));

    SystemBarProperty cur = window->GetCurrentActiveSystemBarProperty(WindowType::WINDOW_TYPE_STATUS_BAR);
    // ABILITY_RUNTIME should take precedence for background color and enable
    EXPECT_EQ(cur.backgroundColor_, propAbility.backgroundColor_);
    EXPECT_EQ(cur.contentColor_, propArk.contentColor_);
    EXPECT_EQ(cur.enable_, propAbility.enable_);
    uint32_t flags = static_cast<uint32_t>(cur.settingFlag_);
    EXPECT_TRUE((flags & static_cast<uint32_t>(SystemBarSettingFlag::COLOR_SETTING)) != 0);
    EXPECT_TRUE((flags & static_cast<uint32_t>(SystemBarSettingFlag::ENABLE_SETTING)) != 0);
}

/**
 * @tc.name: SetStatusBarColorForNavigation
 * @tc.desc: SetStatusBarColorForNavigation
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, SetStatusBarColorForNavigation, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetStatusBarColorForNavigation");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, window->SetStatusBarColorForNavigation(std::nullopt));
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->property_->SetPersistentId(1);
    window->hostSession_ = session;

    // set a color
    uint32_t color = 0xAABBCC;
    window->SetStatusBarColorForNavigation(color);
    auto it = window->ownSystemBarPropertyMap_.find(WindowType::WINDOW_TYPE_STATUS_BAR);
    EXPECT_FALSE(it == window->ownSystemBarPropertyMap_.end());
    bool found = false;
    for (const auto& pair : it->second) {
        if (pair.first == SystemBarPropertyOwner::ARKUI_NAVIGATION && pair.second.flag_.contentColorFlag) {
            EXPECT_EQ(pair.second.contentColor_, color);
            found = true;
            break;
        }
    }
    EXPECT_TRUE(found);

    // clear
    window->SetStatusBarColorForNavigation(std::nullopt);
    it = window->ownSystemBarPropertyMap_.find(WindowType::WINDOW_TYPE_STATUS_BAR);
    if (it != window->ownSystemBarPropertyMap_.end()) {
        bool still = std::any_of(it->second.begin(), it->second.end(), [](const OwnSystemBarPropertyPair& p) {
            return p.first == SystemBarPropertyOwner::ARKUI_NAVIGATION;
        });
        EXPECT_FALSE(still);
    }
}

/**
 * @tc.name: SetSystemBarPropertyForPage
 * @tc.desc: SetSystemBarPropertyForPage
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, SetSystemBarPropertyForPage, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetSystemBarPropertyForPage");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW,
        window->SetSystemBarPropertyForPage(WindowType::WINDOW_TYPE_STATUS_BAR, std::nullopt));
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->property_->SetPersistentId(1);
    window->hostSession_ = session;

    SystemBarProperty prop;
    prop.enable_ = false;
    prop.enableAnimation_ = true;
    window->SetSystemBarPropertyForPage(WindowType::WINDOW_TYPE_STATUS_BAR, prop);
    auto it = window->ownSystemBarPropertyMap_.find(WindowType::WINDOW_TYPE_STATUS_BAR);
    EXPECT_FALSE(it == window->ownSystemBarPropertyMap_.end());
    bool found = false;
    for (const auto& pair : it->second) {
        if (pair.first == SystemBarPropertyOwner::ARKUI_NAVIGATION && pair.second.flag_.enableFlag &&
            pair.second.flag_.enableAnimationFlag) {
            EXPECT_EQ(pair.second.enable_, prop.enable_);
            EXPECT_EQ(pair.second.enableAnimation_, prop.enableAnimation_);
            found = true;
            break;
        }
    }
    EXPECT_TRUE(found);

    // clear
    window->SetSystemBarPropertyForPage(WindowType::WINDOW_TYPE_STATUS_BAR, std::nullopt);
    it = window->ownSystemBarPropertyMap_.find(WindowType::WINDOW_TYPE_STATUS_BAR);
    if (it != window->ownSystemBarPropertyMap_.end()) {
        bool still = std::any_of(it->second.begin(), it->second.end(), [](const OwnSystemBarPropertyPair& p) {
            return p.first == SystemBarPropertyOwner::ARKUI_NAVIGATION;
        });
        EXPECT_FALSE(still);
    }
}

/**
 * @tc.name: SetStatusBarColorForPage
 * @tc.desc: SetStatusBarColorForPage
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, SetStatusBarColorForPage, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetStatusBarColorForPage");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    uint32_t color = 0x334455;
    window->SetStatusBarColorForPage(color);
    auto it = window->ownSystemBarPropertyMap_.find(WindowType::WINDOW_TYPE_STATUS_BAR);
    EXPECT_FALSE(it == window->ownSystemBarPropertyMap_.end());
    bool found = false;
    for (const auto& pair : it->second) {
        if (pair.first == SystemBarPropertyOwner::ATOMIC_SERVICE && pair.second.flag_.contentColorFlag) {
            EXPECT_EQ(pair.second.contentColor_, color);
            found = true;
            break;
        }
    }
    EXPECT_TRUE(found);

    // clear
    window->SetStatusBarColorForPage(std::nullopt);
    it = window->ownSystemBarPropertyMap_.find(WindowType::WINDOW_TYPE_STATUS_BAR);
    if (it != window->ownSystemBarPropertyMap_.end()) {
        bool still = std::any_of(it->second.begin(), it->second.end(), [](const OwnSystemBarPropertyPair& p) {
            return p.first == SystemBarPropertyOwner::ATOMIC_SERVICE;
        });
        EXPECT_FALSE(still);
    }
}

/**
 * @tc.name: UpdateSystemBarPropertyForPage
 * @tc.desc: UpdateSystemBarPropertyForPage
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, UpdateSystemBarPropertyForPage, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateSystemBarPropertyForPage_Direct");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    SystemBarProperty property;
    property.enable_ = true;
    property.backgroundColor_ = 0x445566;
    property.contentColor_ = 0x778899;
    property.enableAnimation_ = false;

    SystemBarPropertyFlag flag;
    flag.backgroundColorFlag = true;
    flag.contentColorFlag = true;
    flag.enableFlag = true;
    flag.enableAnimationFlag = false;

    window->UpdateSystemBarPropertyForPage(WindowType::WINDOW_TYPE_STATUS_BAR, property, flag);
    auto it = window->ownSystemBarPropertyMap_.find(WindowType::WINDOW_TYPE_STATUS_BAR);
    EXPECT_FALSE(it == window->ownSystemBarPropertyMap_.end());
    bool found = false;
    for (const auto& pair : it->second) {
        if (pair.first == SystemBarPropertyOwner::APPLICATION) {
            EXPECT_TRUE(pair.second.flag_.backgroundColorFlag);
            EXPECT_TRUE(pair.second.flag_.contentColorFlag);
            EXPECT_TRUE(pair.second.flag_.enableFlag);
            EXPECT_FALSE(pair.second.flag_.enableAnimationFlag);
            EXPECT_EQ(pair.second.backgroundColor_, property.backgroundColor_);
            EXPECT_EQ(pair.second.contentColor_, property.contentColor_);
            EXPECT_EQ(pair.second.enable_, property.enable_);
            EXPECT_EQ(pair.second.enableAnimation_, property.enableAnimation_);
            found = true;
            break;
        }
    }
    EXPECT_TRUE(found);
}

/**
 * @tc.name: UpdateSystemBarProperties
 * @tc.desc: UpdateSystemBarProperties
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, UpdateSystemBarProperties, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateSystemBarProperties");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_ = sptr<WindowSessionProperty>::MakeSptr();
    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    window->hostSession_ = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->state_ = WindowState::STATE_SHOWN;
    std::unordered_map<WindowType, SystemBarProperty> systemBarProperties;
    systemBarProperties[WindowType::WINDOW_TYPE_STATUS_BAR] = SystemBarProperty();
    std::unordered_map<WindowType, SystemBarPropertyFlag> systemBarPropertyFlags;
    systemBarPropertyFlags[WindowType::WINDOW_TYPE_STATUS_BAR] = SystemBarPropertyFlag();
    EXPECT_EQ(WMError::WM_OK, window->UpdateSystemBarProperties(systemBarProperties, systemBarPropertyFlags));
    systemBarPropertyFlags[WindowType::WINDOW_TYPE_STATUS_BAR].enableAnimationFlag = true;
    EXPECT_EQ(WMError::WM_OK, window->UpdateSystemBarProperties(systemBarProperties, systemBarPropertyFlags));
    systemBarPropertyFlags[WindowType::WINDOW_TYPE_STATUS_BAR] = SystemBarPropertyFlag();
    systemBarPropertyFlags[WindowType::WINDOW_TYPE_STATUS_BAR].backgroundColorFlag = true;
    EXPECT_EQ(WMError::WM_OK, window->UpdateSystemBarProperties(systemBarProperties, systemBarPropertyFlags));
    systemBarPropertyFlags[WindowType::WINDOW_TYPE_STATUS_BAR] = SystemBarPropertyFlag();
    systemBarPropertyFlags[WindowType::WINDOW_TYPE_STATUS_BAR].contentColorFlag = true;
    EXPECT_EQ(WMError::WM_OK, window->UpdateSystemBarProperties(systemBarProperties, systemBarPropertyFlags));
    systemBarPropertyFlags[WindowType::WINDOW_TYPE_STATUS_BAR] = SystemBarPropertyFlag();
    systemBarPropertyFlags[WindowType::WINDOW_TYPE_STATUS_BAR].enableAnimationFlag = true;
    EXPECT_EQ(WMError::WM_OK, window->UpdateSystemBarProperties(systemBarProperties, systemBarPropertyFlags));
    window->state_ = WindowState::STATE_DESTROYED;
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW,
        window->UpdateSystemBarProperties(systemBarProperties, systemBarPropertyFlags));
}

/*
 * @tc.name: SetFloatNavigationAvoidAreaEnabled
 * @tc.desc: SetFloatNavigationAvoidAreaEnabled
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, SetFloatNavigationAvoidAreaEnabled, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSessionImpl> window = sptr<WindowSessionImpl>::MakeSptr(option);
    window->property_ = sptr<WindowSessionProperty>::MakeSptr();
    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    window->hostSession_ = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->state_ = WindowState::STATE_DESTROYED;
    bool enable = false;
    EXPECT_EQ(window->SetFloatNavigationAvoidAreaEnabled(true), WMError::WM_ERROR_INVALID_WINDOW);
    EXPECT_EQ(window->GetFloatNavigationAvoidAreaEnabled(enable), WMError::WM_ERROR_INVALID_WINDOW);
    window->state_ = WindowState::STATE_SHOWN;
    EXPECT_EQ(window->SetFloatNavigationAvoidAreaEnabled(true), WMError::WM_OK);
    EXPECT_EQ(window->GetFloatNavigationAvoidAreaEnabled(enable), WMError::WM_OK);
}

/*
 * @tc.name: GetAvoidAreaByType1
 * @tc.desc: GetAvoidAreaByType1
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, GetAvoidAreaByType1, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_ = sptr<WindowSessionProperty>::MakeSptr();
    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    window->hostSession_ = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->state_ = WindowState::STATE_SHOWN;
    window->floatNavigationAvoidAreaEnabled_ = false;
    AvoidArea avoidArea;
    EXPECT_EQ(window->GetAvoidAreaByType(AvoidAreaType::TYPE_FLOAT_NAVIGATION, avoidArea), WMError::WM_DO_NOTHING);
    window->floatNavigationAvoidAreaEnabled_ = true;
    EXPECT_EQ(window->GetAvoidAreaByType(AvoidAreaType::TYPE_SYSTEM, avoidArea), WMError::WM_OK);
    window->floatNavigationAvoidAreaEnabled_ = false;
    EXPECT_EQ(window->GetAvoidAreaByType(AvoidAreaType::TYPE_SYSTEM, avoidArea), WMError::WM_OK);
}

/*
 * @tc.name: GetAvoidAreaByTypeIgnoringVisibility
 * @tc.desc: GetAvoidAreaByTypeIgnoringVisibility
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, GetAvoidAreaByTypeIgnoringVisibility, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_ = sptr<WindowSessionProperty>::MakeSptr();
    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    window->hostSession_ = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->state_ = WindowState::STATE_SHOWN;
    window->floatNavigationAvoidAreaEnabled_ = false;
    AvoidArea avoidArea;
    EXPECT_EQ(window->GetAvoidAreaByTypeIgnoringVisibility(
        AvoidAreaType::TYPE_FLOAT_NAVIGATION, avoidArea), WMError::WM_DO_NOTHING);
    window->floatNavigationAvoidAreaEnabled_ = true;
    EXPECT_EQ(window->GetAvoidAreaByTypeIgnoringVisibility(AvoidAreaType::TYPE_SYSTEM, avoidArea), WMError::WM_OK);
    window->floatNavigationAvoidAreaEnabled_ = false;
    EXPECT_EQ(window->GetAvoidAreaByTypeIgnoringVisibility(AvoidAreaType::TYPE_SYSTEM, avoidArea), WMError::WM_OK);
}

/*
 * @tc.name: UpdateAvoidArea_1
 * @tc.desc: UpdateAvoidArea_1
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, UpdateAvoidArea_1, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSessionImpl> window = sptr<WindowSessionImpl>::MakeSptr(option);
    window->property_ = sptr<WindowSessionProperty>::MakeSptr();
    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    window->hostSession_ = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->state_ = WindowState::STATE_SHOWN;
    window->floatNavigationAvoidAreaEnabled_ = false;
    AvoidArea avoidArea;
    EXPECT_EQ(window->UpdateAvoidArea(new AvoidArea(avoidArea), AvoidAreaType::TYPE_SYSTEM), WSError::WS_OK);
    EXPECT_EQ(window->UpdateAvoidArea(new AvoidArea(avoidArea), AvoidAreaType::TYPE_FLOAT_NAVIGATION), WSError::WS_OK);
    window->floatNavigationAvoidAreaEnabled_ = true;
    EXPECT_EQ(window->UpdateAvoidArea(new AvoidArea(avoidArea), AvoidAreaType::TYPE_FLOAT_NAVIGATION), WSError::WS_OK);
}

/*
 * @tc.name: GetWindowStateSnapshot
 * @tc.desc: GetWindowStateSnapshot
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, GetWindowStateSnapshot, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetWindowStateSnapshot");
    option->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<WindowImpl> window = sptr<WindowImpl>::MakeSptr(option);

    window->property_ = sptr<WindowProperty>::MakeSptr();
    window->property_->SetWindowId(1);

    // Test when WindowAdapter returns error
    EXPECT_CALL(m->Mock(), GetWindowStateSnapshot(_, _))
        .WillOnce(Return(WMError::WM_ERROR_IPC_FAILED));
    std::string winStateSnapshotJsonStr;
    auto errCode = window->GetWindowStateSnapshot(winStateSnapshotJsonStr);
    EXPECT_EQ(errCode, WMError::WM_ERROR_SYSTEM_ABNORMALLY);

    // Test when WindowAdapter returns success
    EXPECT_CALL(m->Mock(), GetWindowStateSnapshot(_, _))
        .WillOnce(Return(WMError::WM_OK));
    errCode = window->GetWindowStateSnapshot(winStateSnapshotJsonStr);
    EXPECT_EQ(errCode, WMError::WM_OK);
}

/**
 * @tc.name: ShouldSkipAvoidAreaUpdate
 * @tc.desc: Test ShouldSkipAvoidAreaUpdate for system window api version and avoidAreaOption.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, ShouldSkipAvoidAreaUpdate, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("ShouldSkipAvoidAreaUpdate");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);

    EXPECT_FALSE(window->ShouldSkipAvoidAreaUpdate(AvoidAreaType::TYPE_CUTOUT));

    window->floatNavigationAvoidAreaEnabled_ = false;
    EXPECT_TRUE(window->ShouldSkipAvoidAreaUpdate(AvoidAreaType::TYPE_FLOAT_NAVIGATION));
    window->floatNavigationAvoidAreaEnabled_ = true;
    EXPECT_FALSE(window->ShouldSkipAvoidAreaUpdate(AvoidAreaType::TYPE_FLOAT_NAVIGATION));

    window->property_->SetWindowType(WindowType::WINDOW_TYPE_FLOAT);
    EXPECT_TRUE(window->ShouldSkipAvoidAreaUpdate(AvoidAreaType::TYPE_CUTOUT, 15));
    EXPECT_TRUE(window->ShouldSkipAvoidAreaUpdate(AvoidAreaType::TYPE_CUTOUT, 18));
    window->property_->SetAvoidAreaOption(1);
    EXPECT_FALSE(window->ShouldSkipAvoidAreaUpdate(AvoidAreaType::TYPE_CUTOUT, 18));
    EXPECT_TRUE(window->ShouldSkipAvoidAreaUpdate(AvoidAreaType::TYPE_CUTOUT, 15));
}

/**
 * @tc.name: GetAvoidAreaInsets
 * @tc.desc: Test GetAvoidAreaInsets with cache, fallback and failure.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, GetAvoidAreaInsets, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetAvoidAreaInsets");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);

    AvoidAreaInsets insets;
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, window->GetAvoidAreaInsets(insets));

    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    EXPECT_CALL(*session, GetAllAvoidAreas(testing::_))
        .WillOnce(testing::Return(WSError::WS_ERROR_IPC_FAILED));
    insets = AvoidAreaInsets{};
    EXPECT_EQ(WMError::WM_ERROR_SYSTEM_ABNORMALLY, window->GetAvoidAreaInsets(insets));

    AvoidArea area;
    area.leftRect_ = Rect{ 0, 0, 30, 0 };
    area.topRect_ = Rect{ 0, 0, 0, 40 };
    std::map<AvoidAreaType, AvoidArea> allAvoidAreas = { { AvoidAreaType::TYPE_SYSTEM, area } };
    EXPECT_CALL(*session, GetAllAvoidAreas(testing::_))
        .WillOnce(testing::DoAll(testing::SetArgReferee<0>(allAvoidAreas), testing::Return(WSError::WS_OK)));

    insets = AvoidAreaInsets{};
    EXPECT_EQ(WMError::WM_OK, window->GetAvoidAreaInsets(insets));
    EXPECT_EQ(insets.left_, 30u);
    EXPECT_EQ(insets.top_, 40u);

    EXPECT_CALL(*session, GetAllAvoidAreas(testing::_)).Times(0);
    insets = AvoidAreaInsets{};
    EXPECT_EQ(WMError::WM_OK, window->GetAvoidAreaInsets(insets));
    EXPECT_EQ(insets.left_, 30u);
}

/**
 * @tc.name: RegisterAvoidAreaInsetsChangeListener
 * @tc.desc: Test register listener triggers IPC only on first registration.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, RegisterAvoidAreaInsetsChangeListener, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("RegisterInsetsListener");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);

    EXPECT_EQ(WMError::WM_ERROR_NULLPTR, window->RegisterAvoidAreaInsetsChangeListener(nullptr));

    sptr<IAvoidAreaInsetsChangedListener> listener1 = sptr<MockAvoidAreaInsetsChangedListener>::MakeSptr();
    sptr<IAvoidAreaInsetsChangedListener> listener2 = sptr<MockAvoidAreaInsetsChangedListener>::MakeSptr();

    EXPECT_CALL(m->Mock(), UpdateSessionAvoidAreaListener(1, true, AvoidAreaListenerType::AVOID_AREA_INSETS_CHANGE))
        .Times(1);
    EXPECT_EQ(WMError::WM_OK, window->RegisterAvoidAreaInsetsChangeListener(listener1));
    EXPECT_EQ(WMError::WM_OK, window->RegisterAvoidAreaInsetsChangeListener(listener2));
}

/**
 * @tc.name: UnregisterAvoidAreaInsetsChangeListener
 * @tc.desc: Test unregister listener triggers IPC only on last removal.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, UnregisterAvoidAreaInsetsChangeListener, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UnregisterInsetsListener");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);

    EXPECT_EQ(WMError::WM_ERROR_NULLPTR, window->UnregisterAvoidAreaInsetsChangeListener(nullptr));

    sptr<IAvoidAreaInsetsChangedListener> listener1 = sptr<MockAvoidAreaInsetsChangedListener>::MakeSptr();
    sptr<IAvoidAreaInsetsChangedListener> listener2 = sptr<MockAvoidAreaInsetsChangedListener>::MakeSptr();

    EXPECT_CALL(m->Mock(), UpdateSessionAvoidAreaListener(1, true, AvoidAreaListenerType::AVOID_AREA_INSETS_CHANGE))
        .Times(1);
    window->RegisterAvoidAreaInsetsChangeListener(listener1);
    window->RegisterAvoidAreaInsetsChangeListener(listener2);

    EXPECT_CALL(m->Mock(), UpdateSessionAvoidAreaListener(1, false, AvoidAreaListenerType::AVOID_AREA_INSETS_CHANGE))
        .Times(0);
    window->UnregisterAvoidAreaInsetsChangeListener(listener1);

    EXPECT_CALL(m->Mock(), UpdateSessionAvoidAreaListener(1, false, AvoidAreaListenerType::AVOID_AREA_INSETS_CHANGE))
        .Times(1);
    window->UnregisterAvoidAreaInsetsChangeListener(listener2);
}

/**
 * @tc.name: RecoverSessionListenerForInsets
 * @tc.desc: Test RecoverSessionListener restores insets listener to server.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, RecoverSessionListenerForInsets, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("RecoverInsetsListener");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);

    sptr<IAvoidAreaInsetsChangedListener> listener = sptr<MockAvoidAreaInsetsChangedListener>::MakeSptr();
    EXPECT_CALL(m->Mock(), UpdateSessionAvoidAreaListener(1, true, AvoidAreaListenerType::AVOID_AREA_INSETS_CHANGE))
        .Times(1);
    window->RegisterAvoidAreaInsetsChangeListener(listener);

    EXPECT_CALL(m->Mock(), UpdateSessionAvoidAreaListener(1, true, AvoidAreaListenerType::AVOID_AREA_INSETS_CHANGE))
        .Times(1);
    window->RecoverSessionListener();
}

/**
 * @tc.name: NotifyAvoidAreaInsetsChange
 * @tc.desc: Test NotifyAvoidAreaInsetsChange triggers registered listener.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, NotifyAvoidAreaInsetsChange, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("NotifyInsetsChange");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);

    auto listener = sptr<MockAvoidAreaInsetsChangedListener>::MakeSptr();
    EXPECT_CALL(*listener, OnAvoidAreaInsetsChanged()).Times(2);
    window->RegisterAvoidAreaInsetsChangeListener(listener);
    window->NotifyAvoidAreaInsetsChange();
}

/**
 * @tc.name: UpdateLastAvoidAreaIfChangedSkipped
 * @tc.desc: Test UpdateLastAvoidAreaIfChanged returns false when ShouldSkipAvoidAreaUpdate is true.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, UpdateLastAvoidAreaIfChangedSkipped, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateLastAvoidAreaIfChangedSkipped");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);

    window->floatNavigationAvoidAreaEnabled_ = false;
    AvoidArea area;
    area.leftRect_ = Rect{ 0, 0, 10, 20 };
    EXPECT_FALSE(window->UpdateLastAvoidAreaIfChanged(AvoidAreaType::TYPE_FLOAT_NAVIGATION, area));
}

/**
 * @tc.name: GetRawAvoidAreaMapCopy
 * @tc.desc: Test GetRawAvoidAreaMapCopy returns cached data.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, GetRawAvoidAreaMapCopy, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetRawAvoidAreaMapCopy");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);

    auto map = window->GetRawAvoidAreaMapCopy();
    EXPECT_TRUE(map.empty());

    AvoidArea area;
    area.leftRect_ = Rect{ 0, 0, 10, 20 };
    window->UpdateRawAvoidAreaMap(AvoidAreaType::TYPE_SYSTEM, area);
    map = window->GetRawAvoidAreaMapCopy();
    EXPECT_FALSE(map.empty());
    EXPECT_EQ(map.size(), 1u);
}

/**
 * @tc.name: GetAvoidAreaInsetsEmptyRect
 * @tc.desc: Test GetAvoidAreaInsets skips uninitialized rects in avoid area.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, GetAvoidAreaInsetsEmptyRect, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetAvoidAreaInsetsEmptyRect");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);

    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    AvoidArea area;
    area.leftRect_ = Rect{ 0, 0, 30, 0 };
    area.topRect_ = Rect{ 0, 0, 0, 40 };
    area.rightRect_ = Rect{ 0, 0, 0, 0 };
    area.bottomRect_ = Rect{ 0, 0, 0, 0 };
    std::map<AvoidAreaType, AvoidArea> allAvoidAreas = { { AvoidAreaType::TYPE_SYSTEM, area } };
    EXPECT_CALL(*session, GetAllAvoidAreas(testing::_))
        .WillOnce(testing::DoAll(testing::SetArgReferee<0>(allAvoidAreas), testing::Return(WSError::WS_OK)));

    AvoidAreaInsets insets;
    EXPECT_EQ(WMError::WM_OK, window->GetAvoidAreaInsets(insets));
    EXPECT_EQ(insets.left_, 30u);
    EXPECT_EQ(insets.top_, 40u);
    EXPECT_EQ(insets.right_, 0u);
    EXPECT_EQ(insets.bottom_, 0u);
}

/**
 * @tc.name: UpdateAvoidAreaTriggersInsetsChange
 * @tc.desc: Test UpdateAvoidArea triggers NotifyAvoidAreaInsetsChange via UpdateRawAvoidAreaMap.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, UpdateAvoidAreaTriggersInsetsChange, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateAvoidAreaTriggersInsetsChange");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);

    auto listener = sptr<MockAvoidAreaInsetsChangedListener>::MakeSptr();
    EXPECT_CALL(m->Mock(), UpdateSessionAvoidAreaListener(1, true, AvoidAreaListenerType::AVOID_AREA_INSETS_CHANGE))
        .Times(1);
    window->RegisterAvoidAreaInsetsChangeListener(listener);

    sptr<AvoidArea> avoidArea = new AvoidArea();
    avoidArea->leftRect_ = Rect{ 0, 0, 10, 20 };
    EXPECT_CALL(*listener, OnAvoidAreaInsetsChanged()).Times(1);
    window->UpdateAvoidArea(avoidArea, AvoidAreaType::TYPE_SYSTEM);
}

/**
 * @tc.name: UpdateViewportConfigTriggersInsetsChange
 * @tc.desc: Test UpdateViewportConfig with avoid area changes triggers NotifyAvoidAreaInsetsChange once.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplImmersiveTest, UpdateViewportConfigTriggersInsetsChange, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateViewportConfigTriggersInsetsChange");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);

    auto listener = sptr<MockAvoidAreaInsetsChangedListener>::MakeSptr();
    EXPECT_CALL(m->Mock(), UpdateSessionAvoidAreaListener(1, true, AvoidAreaListenerType::AVOID_AREA_INSETS_CHANGE))
        .Times(1);
    window->RegisterAvoidAreaInsetsChangeListener(listener);

    std::map<AvoidAreaType, AvoidArea> avoidAreas;
    AvoidArea area1;
    area1.leftRect_ = Rect{ 0, 0, 10, 20 };
    avoidAreas[AvoidAreaType::TYPE_SYSTEM] = area1;
    AvoidArea area2;
    area2.topRect_ = Rect{ 0, 0, 0, 30 };
    avoidAreas[AvoidAreaType::TYPE_CUTOUT] = area2;

    EXPECT_CALL(*listener, OnAvoidAreaInsetsChanged()).Times(1);
    window->UpdateViewportConfig({ 0, 0, 100, 100 }, WindowSizeChangeReason::UNDEFINED, nullptr, nullptr, avoidAreas);
}
} // namespace
} // namespace Rosen
} // namespace OHOS
