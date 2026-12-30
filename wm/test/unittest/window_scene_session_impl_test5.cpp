/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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
#include <unistd.h>
#include <parameters.h>
#include "application_context.h"
#include "ability_context_impl.h"
#include "common_test_utils.h"
#include "display_info.h"
#include "mock_session.h"
#include "mock_uicontent.h"
#include "mock_window.h"
#include "mock_window_adapter.h"
#include "pointer_event.h"
#include "scene_board_judgement.h"
#include "singleton_mocker.h"
#include "wm_common_inner.h"
#include "window_scene_session_impl.h"
#include "window_session_impl.h"
using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {
namespace {
using WindowAdapterMocker = SingletonMocker<WindowAdapter, MockWindowAdapter>;
}
class WindowSceneSessionImplTest5 : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;
};

void WindowSceneSessionImplTest5::SetUpTestCase() {}

void WindowSceneSessionImplTest5::TearDownTestCase() {}

void WindowSceneSessionImplTest5::SetUp() {}

void WindowSceneSessionImplTest5::TearDown() {}

namespace {
/**
 * @tc.name: IgnoreClickEvent
 * @tc.desc: IgnoreClickEvent
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, IgnoreClickEvent, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    option->SetWindowName("IgnoreClickEvent");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    ASSERT_NE(nullptr, window);

    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    ASSERT_NE(pointerEvent, nullptr);
    pointerEvent->SetPointerAction(1);
    window->IgnoreClickEvent(pointerEvent);

    pointerEvent->SetPointerAction(4);
    window->IgnoreClickEvent(pointerEvent);

    window->isOverTouchSlop_ = true;
    MMI::PointerEvent::PointerItem pointerItem;
    pointerEvent->pointers_.clear();
    pointerEvent->pointers_.push_back(pointerItem);
    window->IgnoreClickEvent(pointerEvent);

    window->isOverTouchSlop_ = false;
    ASSERT_EQ(pointerEvent->GetPointerAction(), MMI::PointerEvent::POINTER_ACTION_CANCEL);
    window->IgnoreClickEvent(pointerEvent);
}

/**
 * @tc.name: HandleUpForCompatibleMode
 * @tc.desc: HandleUpForCompatibleMode
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, HandleUpForCompatibleMode, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    option->SetWindowName("HandleUpForCompatibleMode");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    ASSERT_NE(nullptr, window);

    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    ASSERT_NE(pointerEvent, nullptr);
    MMI::PointerEvent::PointerItem pointerItem;
    window->HandleUpForCompatibleMode(pointerEvent, pointerItem);

    window->isDown_ = true;
    window->eventMapTriggerByDisplay_.clear();
    window->eventMapTriggerByDisplay_.insert(std::pair<int32_t, std::vector<bool>>(-2, { true }));
    window->HandleUpForCompatibleMode(pointerEvent, pointerItem);
}

/**
 * @tc.name: HandleMoveForCompatibleMode
 * @tc.desc: HandleMoveForCompatibleMode
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, HandleMoveForCompatibleMode, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    option->SetWindowName("HandleMoveForCompatibleMode");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    ASSERT_NE(nullptr, window);

    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    ASSERT_NE(pointerEvent, nullptr);
    MMI::PointerEvent::PointerItem pointerItem;
    window->HandleMoveForCompatibleMode(pointerEvent, pointerItem);

    window->isDown_ = true;
    window->eventMapTriggerByDisplay_.clear();
    window->eventMapTriggerByDisplay_.insert(std::pair<int32_t, std::vector<bool>>(-2, { true }));
    window->HandleMoveForCompatibleMode(pointerEvent, pointerItem);
}

/**
 * @tc.name: HandleDownForCompatibleMode
 * @tc.desc: HandleDownForCompatibleMode
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, HandleDownForCompatibleMode, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    option->SetWindowName("HandleDownForCompatibleMode");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    ASSERT_NE(nullptr, window);

    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    ASSERT_NE(pointerEvent, nullptr);
    MMI::PointerEvent::PointerItem pointerItem;
    window->HandleDownForCompatibleMode(pointerEvent, pointerItem);

    pointerEvent->pointers_.clear();
    window->HandleDownForCompatibleMode(pointerEvent, pointerItem);

    pointerEvent->pointers_.push_back(pointerItem);
    sptr<DisplayInfo> displayInfo = nullptr;
    auto ret = window->GetVirtualPixelRatio(displayInfo);
    ASSERT_EQ(ret, 1.0f);
}

/**
 * @tc.name: TestCheckAcrossDisplayPresentation
 * @tc.desc: Verify CheckAcrossDisplayPresentation validates states correctly based on window type
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, TestCheckAcrossDisplayPresentation, TestSize.Level1)
{
    auto option = sptr<WindowOption>::MakeSptr();
    auto window = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    // Case 1: Main window, any state should return true (including UNSPECIFIED)
    window->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    EXPECT_TRUE(window->CheckAcrossDisplayPresentation(AcrossDisplayPresentation::UNSPECIFIED));
    EXPECT_TRUE(window->CheckAcrossDisplayPresentation(AcrossDisplayPresentation::FOLLOW_ACROSS_DISPLAY_SETTING));
    EXPECT_TRUE(window->CheckAcrossDisplayPresentation(AcrossDisplayPresentation::ENTER_ACROSS_DISPLAY_MODE));
    EXPECT_TRUE(window->CheckAcrossDisplayPresentation(AcrossDisplayPresentation::EXIT_ACROSS_DISPLAY_MODE));

    // Case 2: Sub window, only UNSPECIFIED and FOLLOW_ACROSS_DISPLAY_SETTING should return true
    window->property_->SetWindowType(WindowType::APP_SUB_WINDOW_BASE);
    EXPECT_TRUE(window->CheckAcrossDisplayPresentation(AcrossDisplayPresentation::UNSPECIFIED));
    EXPECT_TRUE(window->CheckAcrossDisplayPresentation(AcrossDisplayPresentation::FOLLOW_ACROSS_DISPLAY_SETTING));
    EXPECT_FALSE(window->CheckAcrossDisplayPresentation(AcrossDisplayPresentation::ENTER_ACROSS_DISPLAY_MODE));
    EXPECT_FALSE(window->CheckAcrossDisplayPresentation(AcrossDisplayPresentation::EXIT_ACROSS_DISPLAY_MODE));
}

/**
 * @tc.name: TestApplyMaximizePresentation
 * @tc.desc: Verify ApplyMaximizePresentation sets immersive mode and hover flags correctly for all presentations
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, TestApplyMaximizePresentation, TestSize.Level1)
{
    auto option = sptr<WindowOption>::MakeSptr();
    auto window = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    // Case 1: ENTER_IMMERSIVE
    window->ApplyMaximizePresentation(MaximizePresentation::ENTER_IMMERSIVE);
    EXPECT_TRUE(window->enableImmersiveMode_);
    EXPECT_TRUE(window->titleHoverShowEnabled_);
    EXPECT_TRUE(window->dockHoverShowEnabled_);

    // Case 2: EXIT_IMMERSIVE
    window->ApplyMaximizePresentation(MaximizePresentation::EXIT_IMMERSIVE);
    EXPECT_FALSE(window->enableImmersiveMode_);
    EXPECT_TRUE(window->titleHoverShowEnabled_);
    EXPECT_TRUE(window->dockHoverShowEnabled_);

    // Case 3: ENTER_IMMERSIVE_DISABLE_TITLE_AND_DOCK_HOVER
    window->ApplyMaximizePresentation(MaximizePresentation::ENTER_IMMERSIVE_DISABLE_TITLE_AND_DOCK_HOVER);
    EXPECT_TRUE(window->enableImmersiveMode_);
    EXPECT_FALSE(window->titleHoverShowEnabled_);
    EXPECT_FALSE(window->dockHoverShowEnabled_);

    // Case 4: FOLLOW_APP_IMMERSIVE_SETTING
    window->enableImmersiveMode_ = false;
    window->ApplyMaximizePresentation(MaximizePresentation::FOLLOW_APP_IMMERSIVE_SETTING);
    EXPECT_FALSE(window->enableImmersiveMode_);
    EXPECT_TRUE(window->titleHoverShowEnabled_);
    EXPECT_TRUE(window->dockHoverShowEnabled_);

    // Case 5: Invalid enum value (default branch)
    auto invalidPresentation = static_cast<MaximizePresentation>(999);
    window->ApplyMaximizePresentation(invalidPresentation);
    EXPECT_TRUE(window->titleHoverShowEnabled_);
    EXPECT_TRUE(window->dockHoverShowEnabled_);
}

/**
 * @tc.name: Maximize
 * @tc.desc: Maximize
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, Maximize, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    option->SetWindowName("Maximize");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    ASSERT_NE(nullptr, window);

    window->hostSession_ = nullptr;
    MaximizePresentation presentation = MaximizePresentation::ENTER_IMMERSIVE;
    auto ret = window->Maximize(presentation);
    ASSERT_EQ(ret, WMError::WM_ERROR_INVALID_WINDOW);
}

/**
 * @tc.name: Maximize01
 * @tc.desc: Maximize
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, Maximize01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    option->SetWindowName("Maximize");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    ASSERT_NE(nullptr, window);

    MaximizePresentation presentation = MaximizePresentation::ENTER_IMMERSIVE;
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->property_->persistentId_ = ROTATE_ANIMATION_DURATION;
    window->state_ = WindowState::STATE_CREATED;

    window->property_->SetWindowType(WindowType::APP_SUB_WINDOW_BASE);
    auto ret = window->Maximize(presentation);
    ASSERT_EQ(ret, WMError::WM_ERROR_INVALID_CALLING);

    // acrossDisplayPresentation is invalid and windowType is invalid
    ret = window->MaximizeWithOptions(presentation,
        AcrossDisplayPresentation::ENTER_ACROSS_DISPLAY_MODE,
        { SnapshotAnimationConfig::UNSET, SnapshotAnimationConfig::UNSET });
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_CALLING);

    // acrossDisplayPresentation is valid but windowType is invalid
    ret = window->MaximizeWithOptions(presentation,
        AcrossDisplayPresentation::UNSPECIFIED, { SnapshotAnimationConfig::UNSET, SnapshotAnimationConfig::UNSET });
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_CALLING);

    window->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    window->property_->SetWindowModeSupportType(0);
    ret = window->Maximize(presentation);
    ASSERT_EQ(ret, WMError::WM_ERROR_INVALID_WINDOW);

    window->property_->SetWindowModeSupportType(1);
    SystemSessionConfig systemSessionConfig;
    systemSessionConfig.windowUIType_ = WindowUIType::INVALID_WINDOW;
    ret = window->Maximize(presentation);
    ASSERT_EQ(ret, WMError::WM_OK);
}

/**
 * @tc.name: Maximize02
 * @tc.desc: Maximize
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, Maximize02, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    option->SetWindowName("Maximize");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    ASSERT_NE(nullptr, window);

    MaximizePresentation presentation = MaximizePresentation::ENTER_IMMERSIVE;
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->property_->persistentId_ = ROTATE_ANIMATION_DURATION;
    window->state_ = WindowState::STATE_CREATED;
    window->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    window->property_->SetWindowModeSupportType(1);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    window->windowSystemConfig_.supportMultiWindowScreenSet_.insert(window->property_->GetDisplayId());

    presentation = MaximizePresentation::ENTER_IMMERSIVE;
    auto ret = window->Maximize(presentation);
    ASSERT_EQ(ret, WMError::WM_OK);

    ASSERT_EQ(window->enableImmersiveMode_, true);

    presentation = MaximizePresentation::EXIT_IMMERSIVE;
    window->Maximize(presentation);
    ASSERT_EQ(window->enableImmersiveMode_, false);

    presentation = MaximizePresentation::ENTER_IMMERSIVE_DISABLE_TITLE_AND_DOCK_HOVER;
    window->Maximize(presentation);
    ASSERT_EQ(window->enableImmersiveMode_, true);

    presentation = MaximizePresentation::FOLLOW_APP_IMMERSIVE_SETTING;
    window->Maximize(presentation);
}

/**
 * @tc.name: Maximize03
 * @tc.desc: Maximize with isAnchorEnabled_ = true
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, Maximize03, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    option->SetWindowName("Maximize");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    ASSERT_NE(nullptr, window);

    MaximizePresentation presentation = MaximizePresentation::ENTER_IMMERSIVE;
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->property_->persistentId_ = ROTATE_ANIMATION_DURATION;
    window->state_ = WindowState::STATE_CREATED;
    window->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    window->property_->SetWindowModeSupportType(1);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;

    WindowAnchorInfo anchorInfo = { true, WindowAnchor::TOP_START, 0, 0 };
    anchorInfo.isFromAttachOrDetach_ = true;
    window->property_->SetWindowAnchorInfo(anchorInfo);
    auto ret = window->Maximize(presentation);
    ASSERT_EQ(ret, WMError::WM_OK);
}

/**
 * @tc.name: MoveWindowToGlobal
 * @tc.desc: MoveWindowToGlobal
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, MoveWindowToGlobal, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    option->SetWindowName("MoveWindowToGlobal");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    ASSERT_NE(nullptr, window);

    window->hostSession_ = nullptr;
    MoveConfiguration presentation;
    auto ret = window->MoveWindowToGlobal(1, 1, presentation);
    ASSERT_EQ(ret, WMError::WM_ERROR_INVALID_WINDOW);
}

/**
 * @tc.name: MoveWindowToGlobal01
 * @tc.desc: MoveWindowToGlobal
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, MoveWindowToGlobal01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    option->SetWindowName("Maximize");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    ASSERT_NE(nullptr, window);

    MoveConfiguration presentation;
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->property_->persistentId_ = ROTATE_ANIMATION_DURATION;
    window->state_ = WindowState::STATE_CREATED;

    window->property_->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    auto ret = window->MoveWindowToGlobal(1, 1, presentation);
    ASSERT_EQ(ret, WMError::WM_ERROR_INVALID_OP_IN_CUR_STATUS);

    window->property_->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_PIP);
    ret = window->MoveWindowToGlobal(1, 1, presentation);
    ASSERT_EQ(ret, WMError::WM_ERROR_INVALID_OPERATION);

    window->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    window->MoveWindowToGlobal(1, 1, presentation);

    window->state_ = WindowState::STATE_SHOWN;
    ret = window->MoveWindowToGlobal(1, 1, presentation);
    ASSERT_EQ(ret, WMError::WM_OK);
}

/**
 * @tc.name: TestDefaultDisplayId
 * @tc.desc: test function: SetDefaultDisplayIdIfNee
 * @tc.desc: test function: SetIsFollowParentWindowDisplayId
 * @tc.desc: test function: IsFollowParentWindowDisplayId
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, TestDefaultDisplayId, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetDisplayId(DISPLAY_ID_INVALID);
    window->SetDefaultDisplayIdIfNeed();
    auto ret = window->property_->IsFollowParentWindowDisplayId();
    EXPECT_EQ(true, ret);

    window->property_->SetIsFollowParentWindowDisplayId(false);
    ret = window->property_->IsFollowParentWindowDisplayId();
    EXPECT_EQ(false, ret);
}

/**
 * @tc.name: SetCustomDensity01
 * @tc.desc: SetCustomDensity
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetCustomDensity01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    float density = 0.4f;
    bool applyToSubWindow = false;
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, window->SetCustomDensity(density, applyToSubWindow));

    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    ASSERT_NE(nullptr, session);
    window->hostSession_ = session;
    window->property_->SetWindowName("SetCustomDensity01");
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->state_ = WindowState::STATE_CREATED;
    EXPECT_EQ(WMError::WM_ERROR_INVALID_PARAM, window->SetCustomDensity(density, applyToSubWindow));

    density = 1.5f;
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_CALLING, window->SetCustomDensity(density, applyToSubWindow));

    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    EXPECT_EQ(WMError::WM_OK, window->SetCustomDensity(density, applyToSubWindow));
    EXPECT_EQ(density, window->customDensity_);
    applyToSubWindow = true;
    EXPECT_EQ(WMError::WM_OK, window->SetCustomDensity(density, applyToSubWindow));

    sptr<WindowSceneSessionImpl> window1;
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(window->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(1, window)));
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair("winTest",
        std::pair<uint64_t, sptr<WindowSessionImpl>>(2, window1)));
    EXPECT_EQ(WMError::WM_OK, window->SetCustomDensity(density, applyToSubWindow));
    EXPECT_EQ(WMError::WM_OK, window->SetCustomDensity(1.6f, false));
    WindowSceneSessionImpl::windowSessionMap_.erase(window->GetWindowName());
    WindowSceneSessionImpl::windowSessionMap_.erase("winTest");
}

/**
 * @tc.name: IsDefaultDensityEnabled01
 * @tc.desc: IsDefaultDensityEnabled
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, IsDefaultDensityEnabled01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = {"CreateTestBundle", "CreateTestModule", "CreateTestAbility"};
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->SetDefaultDensityEnabled(true);
    EXPECT_EQ(true, window->GetDefaultDensityEnabled());
    window->SetDefaultDensityEnabled(false);
    EXPECT_EQ(false, window->GetDefaultDensityEnabled());
}

/**
 * @tc.name: IsDefaultDensityEnabled02
 * @tc.desc: IsDefaultDensityEnabled
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, IsDefaultDensityEnabled02, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = {"CreateTestBundle", "CreateTestModule", "CreateTestAbility"};
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    EXPECT_EQ(false, window->GetDefaultDensityEnabled());
    window->isEnableDefaultDensityWhenCreate_ = true;
    EXPECT_EQ(window->IsDefaultDensityEnabled(), true);
}

/**
 * @tc.name: GetCustomDensity01
 * @tc.desc: GetCustomDensity
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, GetCustomDensity01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = {"CreateTestBundle", "CreateTestModule", "CreateTestAbility"};
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->property_->SetWindowName("SetCustomDensity01");
    window->state_ = WindowState::STATE_CREATED;
    float density = 1.5f;
    window->SetCustomDensity(density, false);
    EXPECT_EQ(density, window->GetCustomDensity());
}

/**
 * @tc.name: GetMainWindowCustomDensity02
 * @tc.desc: GetMainWindowCustomDensity
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, GetMainWindowCustomDensity01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = {"CreateTestBundle", "CreateTestModule", "CreateTestAbility"};
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->property_->SetWindowName("SetCustomDensity01");
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->state_ = WindowState::STATE_CREATED;
    float density = 1.5f;
    window->SetCustomDensity(density, false);
    EXPECT_EQ(density, window->GetMainWindowCustomDensity());
}

/**
 * @tc.name: GetWindowDensityInfo01
 * @tc.desc: GetWindowDensityInfo
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, GetWindowDensityInfo01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    WindowDensityInfo densityInfo;
    ASSERT_EQ(WMError::WM_ERROR_INVALID_WINDOW, window->GetWindowDensityInfo(densityInfo));

    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    ASSERT_NE(nullptr, session);
    window->hostSession_ = session;
    window->property_->SetWindowName("GetWindowDensityInfo01");
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->state_ = WindowState::STATE_CREATED;
    ASSERT_EQ(WMError::WM_ERROR_NULLPTR, window->GetWindowDensityInfo(densityInfo));
}

/**
 * @tc.name: IsMainWindowFullScreenAcrossDisplays01
 * @tc.desc: IsMainWindowFullScreenAcrossDisplays
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, IsMainWindowFullScreenAcrossDisplays01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    bool isAcrossDisplays = false;
    window->hostSession_ = nullptr;
    auto ret = window->IsMainWindowFullScreenAcrossDisplays(isAcrossDisplays);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, ret);

    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    ASSERT_NE(nullptr, session);
    window->hostSession_ = session;
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->state_ = WindowState::STATE_CREATED;
    ret = window->IsMainWindowFullScreenAcrossDisplays(isAcrossDisplays);
    EXPECT_EQ(WMError::WM_OK, ret);
}

/**
 * @tc.name: RecoverSessionProperty
 * @tc.desc: RecoverSessionProperty
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, RecoverSessionProperty, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    ASSERT_NE(nullptr, session);
    window->hostSession_ = session;
    window->RecoverSessionProperty();
}

/**
 * @tc.name: UpdateColorMode
 * @tc.desc: UpdateColorMode
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, UpdateColorMode, TestSize.Level1)
{
    std::shared_ptr<AppExecFwk::Configuration> configuration;
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->hostSession_ = nullptr;
    auto ret = window->UpdateColorMode(configuration);
    EXPECT_EQ(WMError::WM_ERROR_NULLPTR, ret);

    AbilityRuntime::ApplicationContext::applicationContext_ = std::make_shared<AbilityRuntime::ApplicationContext>();
    ret = window->UpdateColorMode(configuration);
    EXPECT_EQ(WMError::WM_ERROR_NULLPTR, ret);

    AbilityRuntime::ApplicationContext::applicationContext_->contextImpl_ =
        std::make_shared<AbilityRuntime::ContextImpl>();
    ret = window->UpdateColorMode(configuration);
    configuration = std::make_shared<AppExecFwk::Configuration>();
    configuration->AddItem(AAFwk::GlobalConfigurationKey::SYSTEM_COLORMODE, "dark");
    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    ASSERT_NE(nullptr, session);
    window->hostSession_ = session;
    ret = window->UpdateColorMode(configuration);
    EXPECT_EQ(WMError::WM_OK, ret);

    ret = window->UpdateColorMode(configuration);
    EXPECT_EQ(WMError::WM_OK, ret);
}

/**
 * @tc.name: SwitchFreeMultiWindow01
 * @tc.desc: SwitchFreeMultiWindow
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SwitchFreeMultiWindow01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    ASSERT_NE(nullptr, window);
    auto ref = window->SwitchFreeMultiWindow(false, {});
    ASSERT_EQ(WSError::WS_ERROR_INVALID_WINDOW, ref);

    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = {"CreateTestBundle", "CreateTestModule", "CreateTestAbility"};
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->property_->SetWindowName("SwitchFreeMultiWindow01");
    window->windowSystemConfig_.freeMultiWindowEnable_ = false;
    ref = window->SwitchFreeMultiWindow(false, {});
    ASSERT_EQ(WSError::WS_ERROR_REPEAT_OPERATION, ref);
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    ref = window->SwitchFreeMultiWindow(true, {});
    ASSERT_EQ(WSError::WS_ERROR_REPEAT_OPERATION, ref);

    window->windowSystemConfig_.freeMultiWindowEnable_ = false;
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(window->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(window->GetWindowId(), window)));
    EXPECT_EQ(WSError::WS_OK, window->SwitchFreeMultiWindow(true, {}));
    EXPECT_EQ(true, window->windowSystemConfig_.freeMultiWindowEnable_);
    EXPECT_EQ(WSError::WS_OK, window->SwitchFreeMultiWindow(false, {}));
    EXPECT_EQ(false, window->windowSystemConfig_.freeMultiWindowEnable_);
    WindowSceneSessionImpl::windowSessionMap_.erase(window->GetWindowName());
}

/**
 * @tc.name: SwitchFreeMultiWindow02
 * @tc.desc: SwitchFreeMultiWindow
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SwitchFreeMultiWindow02, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);

    sptr<WindowSceneSessionImpl> mainWindow = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    mainWindow->property_->SetPersistentId(1);
    mainWindow->hostSession_ = session;
    mainWindow->property_->SetWindowName("SwitchFreeMultiWindow02_mainWindow");
    mainWindow->windowSystemConfig_.freeMultiWindowEnable_ = false;
    mainWindow->windowSystemConfig_.freeMultiWindowSupport_ = true;
    mainWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    mainWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(mainWindow->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(mainWindow->GetWindowId(), mainWindow)));

    sptr<WindowSceneSessionImpl> floatWindow = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    floatWindow->property_->SetPersistentId(2);
    floatWindow->hostSession_ = session;
    floatWindow->property_->SetWindowName("SwitchFreeMultiWindow02_floatWindow");
    floatWindow->windowSystemConfig_.freeMultiWindowEnable_ = false;
    floatWindow->windowSystemConfig_.freeMultiWindowSupport_ = true;
    floatWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    floatWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_FLOAT);
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(floatWindow->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(floatWindow->GetWindowId(), floatWindow)));

    sptr<WindowSceneSessionImpl> subWindow = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    subWindow->property_->SetPersistentId(3);
    subWindow->hostSession_ = session;
    subWindow->property_->SetWindowName("SwitchFreeMultiWindow03_subWindow");
    subWindow->windowSystemConfig_.freeMultiWindowEnable_ = false;
    subWindow->windowSystemConfig_.freeMultiWindowSupport_ = true;
    subWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(subWindow->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(subWindow->GetWindowId(), subWindow)));

    EXPECT_EQ(false, mainWindow->IsPcOrPadFreeMultiWindowMode());
    EXPECT_EQ(false, floatWindow->IsPcOrPadFreeMultiWindowMode());
    EXPECT_EQ(false, subWindow->IsPcOrPadFreeMultiWindowMode());
    EXPECT_EQ(WSError::WS_OK, mainWindow->SwitchFreeMultiWindow(true, {}));
    EXPECT_EQ(true, mainWindow->IsPcOrPadFreeMultiWindowMode());
    floatWindow->windowSystemConfig_.freeMultiWindowEnable_ = false;
    EXPECT_EQ(WSError::WS_ERROR_INVALID_WINDOW, floatWindow->SwitchFreeMultiWindow(true, {}));
    EXPECT_EQ(false, floatWindow->IsPcOrPadFreeMultiWindowMode());
    subWindow->property_->SetIsUIExtFirstSubWindow(true);
    EXPECT_EQ(WSError::WS_OK, subWindow->SwitchFreeMultiWindow(true, {}));
    EXPECT_EQ(true, subWindow->IsPcOrPadFreeMultiWindowMode());
    subWindow->property_->SetIsUIExtFirstSubWindow(false);

    EXPECT_EQ(WMError::WM_OK, mainWindow->Destroy(true));
    EXPECT_EQ(WMError::WM_OK, floatWindow->Destroy(true));
    EXPECT_EQ(WMError::WM_OK, subWindow->Destroy(true));
}

/**
 * @tc.name: SwitchFreeMultiWindow03
 * @tc.desc: SwitchFreeMultiWindow
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SwitchFreeMultiWindow03, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
 
    sptr<WindowSceneSessionImpl> mainWindow = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    mainWindow->property_->SetPersistentId(1);
    mainWindow->hostSession_ = session;
    mainWindow->property_->SetWindowName("SwitchFreeMultiWindow03_mainWindow");
    mainWindow->windowSystemConfig_.freeMultiWindowEnable_ = true;
    mainWindow->windowSystemConfig_.freeMultiWindowSupport_ = true;
    mainWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    mainWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(mainWindow->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(mainWindow->GetWindowId(), mainWindow)));
    mainWindow->haveSetSupportedWindowModes_ = true;
    mainWindow->property_->SetWindowModeSupportType(WindowModeSupport::WINDOW_MODE_SUPPORT_FLOATING);
    EXPECT_EQ(mainWindow->property_->GetWindowModeSupportType(), WindowModeSupport::WINDOW_MODE_SUPPORT_FLOATING);
    EXPECT_EQ(mainWindow->SwitchFreeMultiWindow(false, {}), WSError::WS_OK);
    EXPECT_EQ(WindowHelper::IsWindowModeSupported(mainWindow->property_->GetWindowModeSupportType(),
        WindowMode::WINDOW_MODE_FULLSCREEN), false);
    EXPECT_EQ(mainWindow->windowSystemConfig_.freeMultiWindowEnable_, false);
    WindowSceneSessionImpl::windowSessionMap_.erase(mainWindow->property_->GetWindowName());
}

/**
 * @tc.name: SwitchFreeMultiWindow04
 * @tc.desc: SwitchFreeMultiWindow
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SwitchFreeMultiWindow04, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
 
    sptr<WindowSceneSessionImpl> mainWindow = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    mainWindow->property_->SetPersistentId(1);
    mainWindow->hostSession_ = session;
    mainWindow->property_->SetWindowName("SwitchFreeMultiWindow04_mainWindow");
    mainWindow->windowSystemConfig_.freeMultiWindowSupport_ = true;
    mainWindow->windowSystemConfig_.freeMultiWindowEnable_ = true;
    mainWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    mainWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(mainWindow->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(mainWindow->GetWindowId(), mainWindow)));
    mainWindow->haveSetSupportedWindowModes_ = true;
    mainWindow->property_->SetWindowModeSupportType(WindowModeSupport::WINDOW_MODE_SUPPORT_FULLSCREEN);
    EXPECT_EQ(mainWindow->property_->GetWindowModeSupportType(), WindowModeSupport::WINDOW_MODE_SUPPORT_FULLSCREEN);
    EXPECT_EQ(mainWindow->SwitchFreeMultiWindow(false, {}), WSError::WS_OK);
    EXPECT_EQ(mainWindow->windowSystemConfig_.freeMultiWindowEnable_, false);

    std::vector<AppExecFwk::SupportWindowMode> userModes = { AppExecFwk::SupportWindowMode::FULLSCREEN };
    mainWindow->property_->SetSupportedWindowModes(userModes);
    EXPECT_EQ(mainWindow->SwitchFreeMultiWindow(true, {}), WSError::WS_OK);
    EXPECT_EQ(mainWindow->property_->GetWindowModeSupportType(), WindowModeSupport::WINDOW_MODE_SUPPORT_FULLSCREEN);
    WindowSceneSessionImpl::windowSessionMap_.erase(mainWindow->property_->GetWindowName());
}

/**
 * @tc.name: ShowKeyboard01
 * @tc.desc: SwitchFreeMultiWindow
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, ShowKeyboard01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);

    sptr<WindowSceneSessionImpl> keyboardWindow = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    keyboardWindow->property_->SetPersistentId(1000);
    keyboardWindow->hostSession_ = session;
    keyboardWindow->property_->SetWindowName("ShowKeyboard01");
    keyboardWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_INPUT_METHOD_FLOAT);
    keyboardWindow->state_ = WindowState::STATE_DESTROYED;

    KeyboardEffectOption effectOption;
    effectOption.viewMode_ = KeyboardViewMode::DARK_IMMERSIVE_MODE;
    effectOption.flowLightMode_ = KeyboardFlowLightMode::BACKGROUND_FLOW_LIGHT;
    effectOption.gradientMode_ = KeyboardGradientMode::LINEAR_GRADIENT;
    // normal value
    ASSERT_EQ(keyboardWindow->ShowKeyboard(1000, 0, effectOption), WMError::WM_ERROR_INVALID_WINDOW);

    effectOption.viewMode_ = KeyboardViewMode::VIEW_MODE_END;
    effectOption.flowLightMode_ = KeyboardFlowLightMode::END;
    effectOption.gradientMode_ = KeyboardGradientMode::END;
    // exception value
    ASSERT_EQ(keyboardWindow->ShowKeyboard(1000, 0, effectOption), WMError::WM_ERROR_INVALID_WINDOW);
    auto lastOption = keyboardWindow->property_->GetKeyboardEffectOption();
    ASSERT_EQ(lastOption.viewMode_, KeyboardViewMode::NON_IMMERSIVE_MODE);
}

/**
 * @tc.name: ShowKeyboard02
 * @tc.desc: SwitchFreeMultiWindow
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, ShowKeyboard02, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);

    sptr<WindowSceneSessionImpl> keyboardWindow = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    keyboardWindow->property_->SetPersistentId(1000);
    keyboardWindow->hostSession_ = session;
    keyboardWindow->property_->SetWindowName("ShowKeyboard02");
    keyboardWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_INPUT_METHOD_STATUS_BAR);
    keyboardWindow->property_->SetCallingSessionId(500);

    keyboardWindow->state_ = WindowState::STATE_DESTROYED;

    KeyboardEffectOption effectOption;
    effectOption.viewMode_ = KeyboardViewMode::DARK_IMMERSIVE_MODE;
    effectOption.flowLightMode_ = KeyboardFlowLightMode::BACKGROUND_FLOW_LIGHT;
    effectOption.gradientMode_ = KeyboardGradientMode::LINEAR_GRADIENT;
    keyboardWindow->ShowKeyboard(1000, 0, effectOption);
    ASSERT_EQ(keyboardWindow->property_->GetCallingSessionId(), 500);
}

/**
 * @tc.name: ChangeKeyboardEffectOption01
 * @tc.desc: SwitchFreeMultiWindow
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, ChangeKeyboardEffectOption01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);

    sptr<WindowSceneSessionImpl> keyboardWindow = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    keyboardWindow->property_->SetPersistentId(1000);
    keyboardWindow->hostSession_ = session;
    keyboardWindow->property_->SetWindowName("ChangeKeyboardEffectOption01");
    keyboardWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_INPUT_METHOD_FLOAT);

    KeyboardEffectOption effectOption;
    effectOption.viewMode_ = KeyboardViewMode::NON_IMMERSIVE_MODE;
    keyboardWindow->property_->SetKeyboardEffectOption(effectOption);
    auto result = WMError::WM_OK;
    // exception mode value
    effectOption.viewMode_ = KeyboardViewMode::VIEW_MODE_END;
    result = keyboardWindow->ChangeKeyboardEffectOption(effectOption);
    ASSERT_EQ(result, WMError::WM_ERROR_INVALID_PARAM);

    effectOption.viewMode_ = KeyboardViewMode::NON_IMMERSIVE_MODE;
    effectOption.flowLightMode_ = KeyboardFlowLightMode::END;
    result = keyboardWindow->ChangeKeyboardEffectOption(effectOption);
    ASSERT_EQ(result, WMError::WM_ERROR_INVALID_PARAM);

    // same mode
    effectOption.viewMode_ = KeyboardViewMode::NON_IMMERSIVE_MODE;
    effectOption.flowLightMode_ = KeyboardFlowLightMode::NONE;
    result = keyboardWindow->ChangeKeyboardEffectOption(effectOption);
    ASSERT_EQ(result, WMError::WM_DO_NOTHING);

    // invalid window state
    keyboardWindow->state_ = WindowState::STATE_DESTROYED;
    effectOption.viewMode_ = KeyboardViewMode::LIGHT_IMMERSIVE_MODE;
    result = keyboardWindow->ChangeKeyboardEffectOption(effectOption);
    ASSERT_EQ(result, WMError::WM_ERROR_INVALID_WINDOW);

    // window state not shown
    keyboardWindow->state_ = WindowState::STATE_HIDDEN;
    effectOption.viewMode_ = KeyboardViewMode::LIGHT_IMMERSIVE_MODE;
    result = keyboardWindow->ChangeKeyboardEffectOption(effectOption);
    ASSERT_EQ(result, WMError::WM_ERROR_INVALID_WINDOW);

    keyboardWindow->state_ = WindowState::STATE_SHOWN;
    effectOption.viewMode_ = KeyboardViewMode::DARK_IMMERSIVE_MODE;
    result = keyboardWindow->ChangeKeyboardEffectOption(effectOption);
    ASSERT_EQ(result, WMError::WM_OK);
    auto lastOption = keyboardWindow->property_->GetKeyboardEffectOption();
    ASSERT_EQ(lastOption.viewMode_, KeyboardViewMode::DARK_IMMERSIVE_MODE);
}

/**
 * @tc.name: ChangeKeyboardEffectOption02
 * @tc.desc: SwitchFreeMultiWindow
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, ChangeKeyboardEffectOption02, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);

    sptr<WindowSceneSessionImpl> keyboardWindow = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    keyboardWindow->property_->SetPersistentId(1000);
    keyboardWindow->hostSession_ = session;
    keyboardWindow->property_->SetWindowName("ChangeKeyboardEffectOption02");
    keyboardWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_INPUT_METHOD_FLOAT);

    KeyboardEffectOption effectOption;
    effectOption.viewMode_ = KeyboardViewMode::NON_IMMERSIVE_MODE;
    keyboardWindow->property_->SetKeyboardEffectOption(effectOption);
    auto result = WMError::WM_OK;
    // exception mode value
    effectOption.viewMode_ = KeyboardViewMode::VIEW_MODE_END;
    result = keyboardWindow->ChangeKeyboardEffectOption(effectOption);
    ASSERT_EQ(result, WMError::WM_ERROR_INVALID_PARAM);

    effectOption.viewMode_ = KeyboardViewMode::NON_IMMERSIVE_MODE;
    effectOption.flowLightMode_ = KeyboardFlowLightMode::END;
    result = keyboardWindow->ChangeKeyboardEffectOption(effectOption);
    ASSERT_EQ(result, WMError::WM_ERROR_INVALID_PARAM);

    effectOption.viewMode_ = KeyboardViewMode::NON_IMMERSIVE_MODE;
    effectOption.flowLightMode_ = KeyboardFlowLightMode::NONE;
    effectOption.gradientMode_ = KeyboardGradientMode::END;
    result = keyboardWindow->ChangeKeyboardEffectOption(effectOption);
    ASSERT_EQ(result, WMError::WM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: StartMoveWindowWithCoordinate_01
 * @tc.desc: StartMoveWindowWithCoordinate
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, StartMoveWindowWithCoordinate_01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    window->windowSystemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    ASSERT_EQ(window->StartMoveWindowWithCoordinate(100, 50), WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT);

    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    window->windowSystemConfig_.supportMultiWindowScreenSet_.insert(window->property_->GetDisplayId());
    ASSERT_NE(window->StartMoveWindowWithCoordinate(100, 50), WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT);

    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    ASSERT_NE(window->StartMoveWindowWithCoordinate(100, 50), WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT);

    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->windowSystemConfig_.freeMultiWindowEnable_ = false;
    window->windowSystemConfig_.freeMultiWindowSupport_ = false;
    window->windowSystemConfig_.supportMultiWindowScreenSet_.clear();
    window->property_->SetIsPcAppInPad(true);
    ASSERT_NE(window->StartMoveWindowWithCoordinate(100, 50), WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT);

    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->property_->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    window->property_->SetIsPcAppInPad(true);
    ASSERT_NE(window->StartMoveWindowWithCoordinate(100, 50), WmErrorCode::WM_OK);
}

/**
 * @tc.name: StartMoveWindowWithCoordinate_02
 * @tc.desc: StartMoveWindowWithCoordinate
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, StartMoveWindowWithCoordinate_02, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    Rect windowRect = { 200, 200, 1000, 1000 };
    window->property_->SetWindowRect(windowRect);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    window->windowSystemConfig_.supportMultiWindowScreenSet_.insert(window->property_->GetDisplayId());
    window->property_->SetPersistentId(0);
    ASSERT_EQ(window->StartMoveWindowWithCoordinate(-1, 50), WmErrorCode::WM_ERROR_STATE_ABNORMALLY);

    window->property_->SetPersistentId(1);
    ASSERT_EQ(window->StartMoveWindowWithCoordinate(-1, 50), WmErrorCode::WM_ERROR_INVALID_PARAM);
    ASSERT_EQ(window->StartMoveWindowWithCoordinate(100, -1), WmErrorCode::WM_ERROR_INVALID_PARAM);
    ASSERT_EQ(window->StartMoveWindowWithCoordinate(1500, 50), WmErrorCode::WM_ERROR_INVALID_PARAM);
    ASSERT_EQ(window->StartMoveWindowWithCoordinate(100, 1500), WmErrorCode::WM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: StartMoveWindowWithCoordinate_03
 * @tc.desc: StartMoveWindowWithCoordinate
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, StartMoveWindowWithCoordinate_03, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);
    Rect windowRect = { 200, 200, 1000, 1000 };
    window->property_->SetWindowRect(windowRect);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    window->windowSystemConfig_.supportMultiWindowScreenSet_.insert(window->property_->GetDisplayId());
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    EXPECT_CALL(*session, StartMoveWindow()).Times(1).WillOnce(Return(WSError::WS_ERROR_REPEAT_OPERATION));
    ASSERT_EQ(window->StartMoveWindowWithCoordinate(100, 50), WmErrorCode::WM_ERROR_REPEAT_OPERATION);

    EXPECT_CALL(*session, StartMoveWindow()).Times(1).WillOnce(Return(WSError::WS_ERROR_NULLPTR));
    ASSERT_EQ(window->StartMoveWindowWithCoordinate(100, 50), WmErrorCode::WM_ERROR_STATE_ABNORMALLY);

    EXPECT_CALL(*session, StartMoveWindow()).Times(1).WillOnce(Return(WSError::WS_OK));
    ASSERT_EQ(window->StartMoveWindowWithCoordinate(100, 50), WmErrorCode::WM_OK);
}

/**
 * @tc.name: UpdateSystemBarProperty
 * @tc.desc: UpdateSystemBarProperty
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, UpdateSystemBarProperty, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateSystemBarProperty");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    SystemBarProperty prop = SystemBarProperty();
    window->UpdateSystemBarProperty(WindowType::WINDOW_TYPE_STATUS_BAR, prop);
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetPersistentId(1);
    window->property_ = property;
    window->state_ = WindowState::STATE_SHOWN;
    EXPECT_EQ(WMError::WM_OK, window->UpdateSystemBarProperty(WindowType::WINDOW_TYPE_STATUS_BAR, prop));
}

/**
 * @tc.name: MobileAppInPadLayoutFullScreenChange
 * @tc.desc: MobileAppInPadLayoutFullScreenChange test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, MobileAppInPadLayoutFullScreenChange, TestSize.Level0)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("MobileAppInPadLayoutFullScreenChange");
    option->SetWindowMode(WindowMode::WINDOW_MODE_PIP);
    option->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    SessionInfo sessionInfo = {"CreateTestBundle", "CreateTestModule", "CreateTestAbility"};
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);

    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->hostSession_ = session;
    window->property_->SetPersistentId(1);
    window->state_ = WindowState::STATE_CREATED;
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    window->windowSystemConfig_.supportMultiWindowScreenSet_.insert(window->property_->GetDisplayId());

    window->property_->SetMobileAppInPadLayoutFullScreen(true);
    window->property_->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    bool statusBarEnable = true;
    bool navigationEnable = true;
    window->enableImmersiveMode_ = true;
    window->MobileAppInPadLayoutFullScreenChange(statusBarEnable, navigationEnable);
    EXPECT_EQ(false, window->enableImmersiveMode_);
    statusBarEnable = false;
    navigationEnable = false;
    window->enableImmersiveMode_ = false;
    window->MobileAppInPadLayoutFullScreenChange(statusBarEnable, navigationEnable);
    EXPECT_EQ(true, window->enableImmersiveMode_);
    statusBarEnable = false;
    navigationEnable = true;
    window->MobileAppInPadLayoutFullScreenChange(statusBarEnable, navigationEnable);
    statusBarEnable = true;
    navigationEnable = false;
    window->MobileAppInPadLayoutFullScreenChange(statusBarEnable, navigationEnable);
    statusBarEnable = false;
    navigationEnable = false;
    window->enableImmersiveMode_ = true;
    window->MobileAppInPadLayoutFullScreenChange(statusBarEnable, navigationEnable);
    EXPECT_EQ(true, window->enableImmersiveMode_);
    window->enableImmersiveMode_ = false;
    statusBarEnable = true;
    navigationEnable = true;
    window->MobileAppInPadLayoutFullScreenChange(statusBarEnable, navigationEnable);
    EXPECT_EQ(false, window->enableImmersiveMode_);
}

/**
 * @tc.name: NotifyAfterDidForeground
 * @tc.desc: NotifyAfterDidForeground
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, NotifyAfterDidForeground, TestSize.Level1)
{
    sptr<MockWindowLifeCycleListener> mockListener = sptr<MockWindowLifeCycleListener>::MakeSptr();
    sptr<IWindowLifeCycle> listener = static_cast<sptr<IWindowLifeCycle>>(mockListener);

    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("Test");
    option->SetDisplayId(0);

    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);

    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);
    window->hostSession_ = session;
    ASSERT_EQ(WMError::WM_OK, window->RegisterLifeCycleListener(listener));

    ON_CALL(*mockListener, AfterDidForeground());
    ASSERT_EQ(WMError::WM_OK, window->Show(static_cast<uint32_t>(WindowStateChangeReason::ABILITY_CALL), false));
    EXPECT_EQ(WMError::WM_OK, window->Destroy(true));
}

/**
 * @tc.name: NotifyAfterDidBackground
 * @tc.desc: NotifyAfterDidBackground
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, NotifyAfterDidBackground, TestSize.Level1)
{
    sptr<MockWindowLifeCycleListener> mockListener = sptr<MockWindowLifeCycleListener>::MakeSptr();
    sptr<IWindowLifeCycle> listener = static_cast<sptr<IWindowLifeCycle>>(mockListener);

    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("Test");
    option->SetDisplayId(0);

    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);

    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);
    window->hostSession_ = session;
    ASSERT_EQ(WMError::WM_OK, window->RegisterLifeCycleListener(listener));

    ON_CALL(*mockListener, AfterDidBackground());
    ASSERT_EQ(WMError::WM_OK, window->Hide(static_cast<uint32_t>(WindowStateChangeReason::ABILITY_CALL), false, false));
    EXPECT_EQ(WMError::WM_OK, window->Destroy(true));
}

/**
 * @tc.name: Resume
 * @tc.desc: Resume
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, Resume, TestSize.Level1)
{
    sptr<MockWindowStageLifeCycleListener> mockListener = sptr<MockWindowStageLifeCycleListener>::MakeSptr();
    sptr<IWindowStageLifeCycle> listener = static_cast<sptr<IWindowStageLifeCycle>>(mockListener);

    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("Test");
    option->SetDisplayId(0);

    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);

    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);
    window->hostSession_ = session;
    EXPECT_EQ(WMError::WM_OK, window->RegisterWindowStageLifeCycleListener(listener));
    window->isDidForeground_ = false;
    window->isColdStart_ = true;
    window->state_ = WindowState::STATE_SHOWN;
    EXPECT_CALL(*mockListener, AfterLifecycleResumed()).Times(1);
    window->Resume();
    EXPECT_EQ(window->isDidForeground_, true);
    EXPECT_EQ(window->isColdStart_, false);

    EXPECT_CALL(*mockListener, AfterLifecyclePaused()).Times(1);
    window->Pause();
    EXPECT_EQ(window->isDidForeground_, true);
    EXPECT_EQ(WMError::WM_OK, window->Destroy(true));
}

/**
 * @tc.name: NotifyDialogStateChange
 * @tc.desc: NotifyDialogStateChange
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, NotifyDialogStateChange, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("NotifyDialogStateChange");
    sptr<WindowSceneSessionImpl> windowSceneSessionImpl = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    windowSceneSessionImpl->property_->SetPersistentId(1);
    windowSceneSessionImpl->hostSession_ = session;
    windowSceneSessionImpl->state_ = WindowState::STATE_SHOWN;
    auto ret = windowSceneSessionImpl->NotifyDialogStateChange(true);
    EXPECT_EQ(WSError::WS_OK, ret);
    windowSceneSessionImpl->state_ = WindowState::STATE_HIDDEN;
    windowSceneSessionImpl->requestState_ = WindowState::STATE_SHOWN;
    ret = windowSceneSessionImpl->NotifyDialogStateChange(true);
    EXPECT_EQ(WSError::WS_OK, ret);
}

/**
 * @tc.name: NotifyFreeMultiWindowModeResume
 * @tc.desc: NotifyFreeMultiWindowModeResume
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, NotifyFreeMultiWindowModeResume, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("NotifyFreeMultiWindowModeResume");
    option->SetWindowType(WindowType::APP_SUB_WINDOW_BASE);
    sptr<WindowSceneSessionImpl> multiWindow = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    multiWindow->hostSession_ = session;
    multiWindow->property_->SetPersistentId(1);
    multiWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    EXPECT_EQ(true, multiWindow->IsPcOrFreeMultiWindowCapabilityEnabled());
    multiWindow->Resume();
    EXPECT_EQ(false, multiWindow->isColdStart_);
    multiWindow->NotifyFreeMultiWindowModeResume();
    EXPECT_EQ(true, multiWindow->isDidForeground_);
    EXPECT_EQ(WMError::WM_OK, multiWindow->Destroy(true));
}

/**
 * @tc.name: GetParentWindow01
 * @tc.desc: GetParentWindow
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, GetParentWindow01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetParentWindow01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    sptr<Window> parentWindow = nullptr;
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->property_->SetPcAppInpadCompatibleMode(true);
    std::string errMsg;
    auto res = window->GetParentWindow(parentWindow, errMsg);
    EXPECT_EQ(res, WMError::WM_OK);
    window->property_->SetPcAppInpadCompatibleMode(false);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    res = window->GetParentWindow(parentWindow, errMsg);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_WINDOW);

    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->property_->SetPersistentId(1);
    window->property_->SetParentPersistentId(2);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    res = window->GetParentWindow(parentWindow, errMsg);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_CALLING);

    window->property_->SetWindowType(WindowType::APP_SUB_WINDOW_BASE);
    window->property_->SetIsUIExtFirstSubWindow(true);
    res = window->GetParentWindow(parentWindow, errMsg);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_CALLING);

    window->property_->SetIsUIExtFirstSubWindow(false);
    res = window->GetParentWindow(parentWindow, errMsg);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_PARENT);
    EXPECT_EQ(WMError::WM_OK, window->Destroy(true));
}

/**
 * @tc.name: GetParentWindow02
 * @tc.desc: GetParentWindow
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, GetParentWindow02, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetParentWindow01_parentWindow");
    sptr<WindowSceneSessionImpl> mainWindow = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    mainWindow->hostSession_ = session;
    mainWindow->property_->SetPersistentId(1);
    mainWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    mainWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(mainWindow->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(mainWindow->GetWindowId(), mainWindow)));

    sptr<WindowOption> subWindowOption = sptr<WindowOption>::MakeSptr();
    subWindowOption->SetWindowName("GetParentWindow01_subWindow");
    sptr<WindowSceneSessionImpl> subWindow = sptr<WindowSceneSessionImpl>::MakeSptr(subWindowOption);
    subWindow->property_->SetPersistentId(2);
    subWindow->property_->SetParentPersistentId(1);
    subWindow->hostSession_ = session;
    subWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    subWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(subWindow->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(subWindow->GetWindowId(), subWindow)));

    sptr<Window> parentWindow = nullptr;
    std::string errMsg;
    auto res = subWindow->GetParentWindow(parentWindow, errMsg);
    EXPECT_EQ(res, WMError::WM_OK);
    ASSERT_NE(parentWindow, nullptr);
    EXPECT_EQ(parentWindow->GetWindowName(), mainWindow->GetWindowName());
    EXPECT_EQ(WMError::WM_OK, subWindow->Destroy(true));
    EXPECT_EQ(WMError::WM_OK, mainWindow->Destroy(true));
}

/**
 * @tc.name: SetParentWindow01
 * @tc.desc: SetParentWindow
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetParentWindow01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetParentWindow01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    int32_t newParentWindowId = 2;
    std::string errMsg;
    auto res = window->SetParentWindow(newParentWindowId, errMsg);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_WINDOW);

    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->property_->SetPersistentId(1);
    window->property_->SetParentPersistentId(2);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    window->windowSystemConfig_.freeMultiWindowEnable_ = false;
    window->windowSystemConfig_.freeMultiWindowSupport_ = false;
    res = window->SetParentWindow(newParentWindowId, errMsg);
    EXPECT_EQ(res, WMError::WM_ERROR_DEVICE_NOT_SUPPORT);

    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    res = window->SetParentWindow(newParentWindowId, errMsg);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_CALLING);

    window->property_->SetWindowType(WindowType::APP_SUB_WINDOW_BASE);
    newParentWindowId = 1;
    res = window->SetParentWindow(newParentWindowId, errMsg);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_PARENT);
    newParentWindowId = 2;
    res = window->SetParentWindow(newParentWindowId, errMsg);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_PARENT);
    newParentWindowId = 3;
    res = window->SetParentWindow(newParentWindowId, errMsg);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_PARENT);
    EXPECT_EQ(WMError::WM_OK, window->Destroy(true));
}

/**
 * @tc.name: SetParentWindow02
 * @tc.desc: SetParentWindow
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetParentWindow02, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetParentWindow02_parentWindow");
    sptr<WindowSceneSessionImpl> mainWindow = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    mainWindow->property_->SetPersistentId(1);
    mainWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    mainWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(mainWindow->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(mainWindow->GetWindowId(), mainWindow)));

    sptr<WindowOption> subWindowOption = sptr<WindowOption>::MakeSptr();
    subWindowOption->SetWindowName("SetParentWindow02_subWindow");
    sptr<WindowSceneSessionImpl> subWindow = sptr<WindowSceneSessionImpl>::MakeSptr(subWindowOption);
    subWindow->property_->SetPersistentId(2);
    subWindow->property_->SetParentPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    subWindow->hostSession_ = session;
    subWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    subWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(subWindow->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(subWindow->GetWindowId(), subWindow)));

    sptr<WindowOption> newParentWindowOption = sptr<WindowOption>::MakeSptr();
    newParentWindowOption->SetWindowName("SetParentWindow02_newParentWindow");
    sptr<WindowSceneSessionImpl> newParentWindow = sptr<WindowSceneSessionImpl>::MakeSptr(newParentWindowOption);
    newParentWindow->property_->SetPersistentId(3);
    newParentWindow->property_->SetParentPersistentId(1);
    newParentWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    newParentWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_DIALOG);
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(newParentWindow->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(newParentWindow->GetWindowId(), newParentWindow)));

    int32_t newParentWindowId = 3;
    std::string errMsg;
    auto res = subWindow->SetParentWindow(newParentWindowId, errMsg);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_PARENT);
    newParentWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_FLOAT);
    WindowAdapterMocker mocker;
    EXPECT_CALL(mocker.Mock(), SetParentWindow(_, _)).WillOnce(Return(WMError::WM_OK));
    res = subWindow->SetParentWindow(newParentWindowId, errMsg);
    EXPECT_EQ(res, WMError::WM_OK);
    sptr<Window> parentWindow = nullptr;
    EXPECT_EQ(subWindow->GetParentWindow(parentWindow, errMsg), WMError::WM_OK);
    ASSERT_NE(parentWindow, nullptr);
    EXPECT_EQ(parentWindow->GetWindowName(), newParentWindow->GetWindowName());
    EXPECT_EQ(WMError::WM_OK, subWindow->Destroy(true));
}

/**
 * @tc.name: SetParentWindow03
 * @tc.desc: SetParentWindow
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetParentWindow03, TestSize.Level1)
{
    WindowSceneSessionImpl::windowSessionMap_.clear();
    sptr<WindowOption> parentOption1 = sptr<WindowOption>::MakeSptr();
    parentOption1->SetWindowName("SetParentWindow03_parentWindow1");
    parentOption1->SetWindowType(WindowType::WINDOW_TYPE_DIALOG);
    sptr<WindowSceneSessionImpl> parentWindow1 = sptr<WindowSceneSessionImpl>::MakeSptr(parentOption1);
    parentWindow1->property_->SetPersistentId(1);

    sptr<WindowOption> subWindowOption = sptr<WindowOption>::MakeSptr();
    subWindowOption->SetWindowName("SetParentWindow03_subWindow");
    sptr<WindowSceneSessionImpl> subWindow = sptr<WindowSceneSessionImpl>::MakeSptr(subWindowOption);
    subWindow->property_->SetPersistentId(2);
    subWindow->property_->SetParentPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    subWindow->hostSession_ = session;
    int32_t newParentWindowId = 3;
    subWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    subWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    std::string errMsg;

    EXPECT_EQ(subWindow->SetParentWindow(newParentWindowId, errMsg), WMError::WM_ERROR_INVALID_PARENT);
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(parentWindow1->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(parentWindow1->GetWindowId(), parentWindow1)));
    EXPECT_EQ(subWindow->SetParentWindow(newParentWindowId, errMsg), WMError::WM_ERROR_INVALID_PARENT);
    parentWindow1->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    EXPECT_EQ(subWindow->SetParentWindow(newParentWindowId, errMsg), WMError::WM_ERROR_INVALID_PARENT);

    sptr<WindowOption> parentOption2 = sptr<WindowOption>::MakeSptr();
    parentOption2->SetWindowName("SetParentWindow03_parentWindow2");
    parentOption2->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<WindowSceneSessionImpl> parentWindow2 = sptr<WindowSceneSessionImpl>::MakeSptr(parentOption2);
    parentWindow2->property_->SetPersistentId(3);
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(parentWindow2->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(parentWindow2->GetWindowId(), parentWindow2)));
    WindowAdapterMocker mocker;
    WMError mockerResult = WMError::WM_ERROR_INVALID_WINDOW;
    EXPECT_CALL(mocker.Mock(), SetParentWindow(_, _)).WillOnce(Return(mockerResult));
    EXPECT_EQ(subWindow->SetParentWindow(newParentWindowId, errMsg), mockerResult);
    subWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    subWindow->property_->SetPcAppInpadCompatibleMode(true);
    subWindow->windowSystemConfig_.freeMultiWindowEnable_ = true;
    subWindow->windowSystemConfig_.freeMultiWindowSupport_ = true;
    EXPECT_EQ(subWindow->SetParentWindow(newParentWindowId, errMsg), WMError::WM_OK);
    EXPECT_EQ(WMError::WM_OK, subWindow->Destroy(true));
}

/**
 * @tc.name: SetParentWindow04
 * @tc.desc: SetParentWindow
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetParentWindow04, TestSize.Level1)
{
    WindowSceneSessionImpl::subWindowSessionMap_.clear();
    WindowSceneSessionImpl::windowSessionMap_.clear();
    sptr<WindowOption> parentOption1 = sptr<WindowOption>::MakeSptr();
    parentOption1->SetWindowName("SetParentWindow04_parentWindow1");
    parentOption1->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<WindowSceneSessionImpl> parentWindow1 = sptr<WindowSceneSessionImpl>::MakeSptr(parentOption1);
    parentWindow1->property_->SetPersistentId(1);
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(parentWindow1->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(parentWindow1->GetWindowId(), parentWindow1)));

    sptr<WindowOption> subWindowOption = sptr<WindowOption>::MakeSptr();
    subWindowOption->SetWindowName("SetParentWindow04_subWindow");
    sptr<WindowSceneSessionImpl> subWindow = sptr<WindowSceneSessionImpl>::MakeSptr(subWindowOption);
    subWindow->property_->SetPersistentId(2);
    subWindow->property_->SetParentPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    subWindow->hostSession_ = session;
    subWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    subWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    WindowSceneSessionImpl::subWindowSessionMap_.insert(std::pair<int32_t,
        std::vector<sptr<WindowSessionImpl>>>(1, { subWindow }));

    sptr<WindowOption> parentOption2 = sptr<WindowOption>::MakeSptr();
    parentOption2->SetWindowName("SetParentWindow04_parentWindow2");
    parentOption2->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<WindowSceneSessionImpl> parentWindow2 = sptr<WindowSceneSessionImpl>::MakeSptr(parentOption2);
    parentWindow2->property_->SetPersistentId(3);
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(parentWindow2->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(parentWindow2->GetWindowId(), parentWindow2)));

    std::vector<sptr<WindowSessionImpl>> subWindows;
    parentWindow1->GetSubWindows(1, subWindows);
    EXPECT_EQ(subWindows.size(), 1);
    WindowAdapterMocker mocker;
    EXPECT_CALL(mocker.Mock(), SetParentWindow(_, _)).WillOnce(Return(WMError::WM_OK));
    int32_t newParentWindowId = 3;
    std::string errMsg;
    EXPECT_EQ(subWindow->SetParentWindow(newParentWindowId, errMsg), WMError::WM_OK);
    parentWindow1->GetSubWindows(1, subWindows);
    EXPECT_EQ(subWindows.size(), 0);
    subWindows.clear();
    parentWindow1->GetSubWindows(3, subWindows);
    EXPECT_EQ(subWindows.size(), 1);
    EXPECT_EQ(WMError::WM_OK, subWindow->Destroy(true));
}

/**
 * @tc.name: BindWindowCrossProcess01
 * @tc.desc: BindWindowCrossProcess param check
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, BindWindowCrossProcess01, TestSize.Level1)
{
    WindowSceneSessionImpl::subWindowSessionMap_.clear();
    WindowSceneSessionImpl::windowSessionMap_.clear();
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("BindWindowCrossProcess01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    int32_t newParentWindowId = 2;
    std::string errMsg;
    // session invalid
    auto res = window->BindWindowCrossProcess(newParentWindowId, errMsg);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_WINDOW);

    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->property_->SetPersistentId(1);
    window->property_->SetParentPersistentId(2);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    // device not support
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    window->windowSystemConfig_.freeMultiWindowEnable_ = false;
    window->windowSystemConfig_.freeMultiWindowSupport_ = false;
    res = window->BindWindowCrossProcess(newParentWindowId, errMsg);
    EXPECT_EQ(res, WMError::WM_ERROR_DEVICE_NOT_SUPPORT);

    // invalid calling window type
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    res = window->BindWindowCrossProcess(newParentWindowId, errMsg);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_CALLING);

    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    // independent sub window can not bind cross process
    window->property_->SetZLevelAboveParentLoosened(true);
    res = window->BindWindowCrossProcess(newParentWindowId, errMsg);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_CALLING);
    window->property_->SetZLevelAboveParentLoosened(false);
    // the remaining local checks (id equality, same process parent, ui extension first sub
    // window, pc app in pad compatible mode) are covered by BindWindowCrossProcess04
    EXPECT_EQ(WMError::WM_OK, window->Destroy(true));
}

/**
 * @tc.name: BindWindowCrossProcess04
 * @tc.desc: BindWindowCrossProcess id, process and extension checks
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, BindWindowCrossProcess04, TestSize.Level1)
{
    WindowSceneSessionImpl::subWindowSessionMap_.clear();
    WindowSceneSessionImpl::windowSessionMap_.clear();
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("BindWindowCrossProcess04");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->property_->SetPersistentId(1);
    window->property_->SetParentPersistentId(2);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    std::string errMsg;
    // new parent id is the same as sub window id
    int32_t newParentWindowId = 1;
    WMError res = window->BindWindowCrossProcess(newParentWindowId, errMsg);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_PARENT);
    // new parent id is the same as old parent id
    newParentWindowId = 2;
    res = window->BindWindowCrossProcess(newParentWindowId, errMsg);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_PARENT);
    // new parent window is in current process
    sptr<WindowOption> localOption = sptr<WindowOption>::MakeSptr();
    localOption->SetWindowName("BindWindowCrossProcess04_local");
    sptr<WindowSceneSessionImpl> localWindow = sptr<WindowSceneSessionImpl>::MakeSptr(localOption);
    localWindow->property_->SetPersistentId(3);
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(localWindow->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(localWindow->GetWindowId(), localWindow)));
    newParentWindowId = 3;
    res = window->BindWindowCrossProcess(newParentWindowId, errMsg);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_PARENT);
    // ui extension first sub window
    window->property_->SetIsUIExtFirstSubWindow(true);
    newParentWindowId = 4;
    res = window->BindWindowCrossProcess(newParentWindowId, errMsg);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_CALLING);
    window->property_->SetIsUIExtFirstSubWindow(false);
    // the old parent window is not validated locally anymore: the local window map never
    // contains a cross process old parent, the orphan state and the old parent type are
    // validated by the server only; the rebind flow is covered by BindWindowCrossProcess05
    // pc app in pad compatible mode
    window->property_->SetPcAppInpadCompatibleMode(true);
    newParentWindowId = 100;
    res = window->BindWindowCrossProcess(newParentWindowId, errMsg);
    EXPECT_EQ(res, WMError::WM_OK);
    EXPECT_EQ(WMError::WM_OK, window->Destroy(true));
}

/**
 * @tc.name: BindWindowCrossProcess02
 * @tc.desc: BindWindowCrossProcess success
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, BindWindowCrossProcess02, TestSize.Level1)
{
    WindowSceneSessionImpl::subWindowSessionMap_.clear();
    WindowSceneSessionImpl::windowSessionMap_.clear();
    sptr<WindowOption> parentOption = sptr<WindowOption>::MakeSptr();
    parentOption->SetWindowName("BindWindowCrossProcess02_parent");
    parentOption->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<WindowSceneSessionImpl> parentWindow = sptr<WindowSceneSessionImpl>::MakeSptr(parentOption);
    parentWindow->property_->SetPersistentId(1);
    parentWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(parentWindow->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(parentWindow->GetWindowId(), parentWindow)));

    sptr<WindowOption> subWindowOption = sptr<WindowOption>::MakeSptr();
    subWindowOption->SetWindowName("BindWindowCrossProcess02_sub");
    sptr<WindowSceneSessionImpl> subWindow = sptr<WindowSceneSessionImpl>::MakeSptr(subWindowOption);
    subWindow->property_->SetPersistentId(2);
    subWindow->property_->SetParentPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    subWindow->hostSession_ = session;
    subWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    subWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    // a modal sub window can bind cross process
    subWindow->property_->SetWindowFlags(static_cast<uint32_t>(WindowFlag::WINDOW_FLAG_IS_MODAL));
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(subWindow->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(subWindow->GetWindowId(), subWindow)));
    WindowSceneSessionImpl::subWindowSessionMap_.insert(std::pair<int32_t,
        std::vector<sptr<WindowSessionImpl>>>(1, { subWindow }));

    // new parent window id 100 is not in current process
    int32_t newParentWindowId = 100;
    std::string errMsg;
    WindowAdapterMocker mocker;
    EXPECT_CALL(mocker.Mock(), BindWindowCrossProcess(_, _, _, _, _))
        .WillOnce(DoAll(SetArgReferee<2>(1), SetArgReferee<3>(true), SetArgReferee<4>(false),
            Return(WMError::WM_OK)));
    EXPECT_EQ(subWindow->BindWindowCrossProcess(newParentWindowId, errMsg), WMError::WM_OK);
    EXPECT_EQ(subWindow->property_->GetParentPersistentId(), newParentWindowId);
    EXPECT_EQ(subWindow->property_->GetIsCrossProcessWindow(), true);
    EXPECT_EQ(subWindow->property_->GetIsBoundCrossProcessWindow(), true);
    EXPECT_EQ(subWindow->property_->GetSubWindowLevel(), 1u);
    EXPECT_EQ(subWindow->property_->GetIsPcAppInPad(), true);
    // local sub window map cleanup and the rebind flow (remote new parent) are covered
    // by BindWindowCrossProcess05
    EXPECT_EQ(WMError::WM_OK, subWindow->Destroy(true));
}

/**
 * @tc.name: BindWindowCrossProcess05
 * @tc.desc: BindWindowCrossProcess rebind to another cross process parent
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, BindWindowCrossProcess05, TestSize.Level1)
{
    WindowSceneSessionImpl::subWindowSessionMap_.clear();
    WindowSceneSessionImpl::windowSessionMap_.clear();
    sptr<WindowOption> parentOption = sptr<WindowOption>::MakeSptr();
    parentOption->SetWindowName("BindWindowCrossProcess05_parent");
    parentOption->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<WindowSceneSessionImpl> parentWindow = sptr<WindowSceneSessionImpl>::MakeSptr(parentOption);
    parentWindow->property_->SetPersistentId(1);
    parentWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;

    sptr<WindowOption> subWindowOption = sptr<WindowOption>::MakeSptr();
    subWindowOption->SetWindowName("BindWindowCrossProcess05_sub");
    sptr<WindowSceneSessionImpl> subWindow = sptr<WindowSceneSessionImpl>::MakeSptr(subWindowOption);
    subWindow->property_->SetPersistentId(2);
    subWindow->property_->SetParentPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    subWindow->hostSession_ = session;
    subWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    subWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    WindowSceneSessionImpl::subWindowSessionMap_.insert(std::pair<int32_t,
        std::vector<sptr<WindowSessionImpl>>>(1, { subWindow }));

    // rebind to another cross process parent: the old cross process parent never exists in
    // the local window map, so the rebind must not be rejected by any local old parent check,
    // and the local sub window map of the old parent is cleaned after the rebind
    int32_t secondParentWindowId = 200;
    std::string errMsg;
    WindowAdapterMocker mocker;
    EXPECT_CALL(mocker.Mock(), BindWindowCrossProcess(_, _, _, _, _))
        .WillOnce(DoAll(SetArgReferee<2>(1), SetArgReferee<3>(false), SetArgReferee<4>(false),
            Return(WMError::WM_OK)));
    EXPECT_EQ(subWindow->BindWindowCrossProcess(secondParentWindowId, errMsg), WMError::WM_OK);
    EXPECT_EQ(subWindow->property_->GetParentPersistentId(), secondParentWindowId);
    EXPECT_EQ(subWindow->property_->GetIsCrossProcessWindow(), true);
    EXPECT_EQ(subWindow->property_->GetIsBoundCrossProcessWindow(), true);
    std::vector<sptr<WindowSessionImpl>> subWindows;
    parentWindow->GetSubWindows(1, subWindows);
    EXPECT_EQ(subWindows.size(), 0);
    EXPECT_EQ(WMError::WM_OK, subWindow->Destroy(true));
}

/**
 * @tc.name: BindWindowCrossProcess03
 * @tc.desc: BindWindowCrossProcess failed with adapter error
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, BindWindowCrossProcess03, TestSize.Level1)
{
    WindowSceneSessionImpl::subWindowSessionMap_.clear();
    WindowSceneSessionImpl::windowSessionMap_.clear();
    sptr<WindowOption> parentOption = sptr<WindowOption>::MakeSptr();
    parentOption->SetWindowName("BindWindowCrossProcess03_parent");
    parentOption->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<WindowSceneSessionImpl> parentWindow = sptr<WindowSceneSessionImpl>::MakeSptr(parentOption);
    parentWindow->property_->SetPersistentId(1);
    parentWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(parentWindow->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(parentWindow->GetWindowId(), parentWindow)));

    sptr<WindowOption> subWindowOption = sptr<WindowOption>::MakeSptr();
    subWindowOption->SetWindowName("BindWindowCrossProcess03_sub");
    sptr<WindowSceneSessionImpl> subWindow = sptr<WindowSceneSessionImpl>::MakeSptr(subWindowOption);
    subWindow->property_->SetPersistentId(2);
    subWindow->property_->SetParentPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    subWindow->hostSession_ = session;
    subWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    subWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(subWindow->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(subWindow->GetWindowId(), subWindow)));
    WindowSceneSessionImpl::subWindowSessionMap_.insert(std::pair<int32_t,
        std::vector<sptr<WindowSessionImpl>>>(1, { subWindow }));

    int32_t newParentWindowId = 100;
    std::string errMsg;
    WindowAdapterMocker mocker;
    WMError mockerResult = WMError::WM_ERROR_INVALID_PARENT;
    EXPECT_CALL(mocker.Mock(), BindWindowCrossProcess(_, _, _, _, _)).WillOnce(Return(mockerResult));
    EXPECT_EQ(subWindow->BindWindowCrossProcess(newParentWindowId, errMsg), mockerResult);
    // local state is not changed when failed
    EXPECT_EQ(subWindow->property_->GetParentPersistentId(), 1);
    EXPECT_EQ(subWindow->property_->GetIsCrossProcessWindow(), false);
    EXPECT_EQ(subWindow->property_->GetIsBoundCrossProcessWindow(), false);
    std::vector<sptr<WindowSessionImpl>> subWindows;
    parentWindow->GetSubWindows(1, subWindows);
    EXPECT_EQ(subWindows.size(), 1);
    EXPECT_EQ(WMError::WM_OK, subWindow->Destroy(true));
}

/**
 * @tc.name: BindWindowCrossProcess06
 * @tc.desc: BindWindowCrossProcess recursively refreshes local sub window levels
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, BindWindowCrossProcess06, TestSize.Level1)
{
    WindowSceneSessionImpl::subWindowSessionMap_.clear();
    WindowSceneSessionImpl::windowSessionMap_.clear();
    sptr<WindowOption> subWindowOption = sptr<WindowOption>::MakeSptr();
    subWindowOption->SetWindowName("BindWindowCrossProcess06_sub");
    subWindowOption->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sptr<WindowSceneSessionImpl> subWindow = sptr<WindowSceneSessionImpl>::MakeSptr(subWindowOption);
    subWindow->property_->SetPersistentId(2);
    subWindow->property_->SetParentPersistentId(1);
    subWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    subWindow->hostSession_ = session;
    subWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(subWindow->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(subWindow->GetWindowId(), subWindow)));

    // a local child sub window owned by the bound sub window, its level must follow
    sptr<WindowOption> childOption = sptr<WindowOption>::MakeSptr();
    childOption->SetWindowName("BindWindowCrossProcess06_child");
    childOption->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sptr<WindowSceneSessionImpl> childWindow = sptr<WindowSceneSessionImpl>::MakeSptr(childOption);
    childWindow->property_->SetPersistentId(3);
    childWindow->property_->SetParentPersistentId(2);
    childWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    childWindow->hostSession_ = sptr<SessionMocker>::MakeSptr(sessionInfo);
    childWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(childWindow->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(childWindow->GetWindowId(), childWindow)));
    WindowSceneSessionImpl::subWindowSessionMap_.insert(std::pair<int32_t,
        std::vector<sptr<WindowSessionImpl>>>(2, { childWindow }));
    EXPECT_EQ(subWindow->property_->GetSubWindowLevel(), 0u);
    EXPECT_EQ(childWindow->property_->GetSubWindowLevel(), 0u);

    // new parent window id 100 is not in current process, the server returns level 1
    int32_t newParentWindowId = 100;
    std::string errMsg;
    WindowAdapterMocker mocker;
    EXPECT_CALL(mocker.Mock(), BindWindowCrossProcess(_, _, _, _, _))
        .WillOnce(DoAll(SetArgReferee<2>(1), SetArgReferee<3>(false), SetArgReferee<4>(false),
            Return(WMError::WM_OK)));
    EXPECT_EQ(subWindow->BindWindowCrossProcess(newParentWindowId, errMsg), WMError::WM_OK);
    // the bound sub window and its local children levels are recursively refreshed,
    // mirroring the server side SceneSession::UpdateSubWindowLevel walk
    EXPECT_EQ(subWindow->property_->GetSubWindowLevel(), 1u);
    EXPECT_EQ(childWindow->property_->GetSubWindowLevel(), 2u);
    EXPECT_EQ(WMError::WM_OK, childWindow->Destroy(true));
    EXPECT_EQ(WMError::WM_OK, subWindow->Destroy(true));
}

namespace {
constexpr uint32_t WAIT_EVENT_DONE_IN_US = 200000;
sptr<WindowSceneSessionImpl> CreateBoundCrossProcessSubWindow(const std::string& name, int32_t subWindowId,
    int32_t parentWindowId)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName(name);
    option->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sptr<WindowSceneSessionImpl> subWindow = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    subWindow->property_->SetPersistentId(subWindowId);
    subWindow->property_->SetParentPersistentId(parentWindowId);
    subWindow->property_->SetIsCrossProcessWindow(true);
    subWindow->property_->SetIsBoundCrossProcessWindow(true);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    subWindow->hostSession_ = session;
    subWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    return subWindow;
}
} // namespace

/**
 * @tc.name: NotifyParentLifecycleEventDest
 * @tc.desc: parent DESTROYED drives the bound cross process sub window local destroy flow
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, NotifyParentLifecycleEventDest, TestSize.Level1)
{
    WindowSceneSessionImpl::windowSessionMap_.clear();
    auto subWindow = CreateBoundCrossProcessSubWindow("NotifyParentLifecycleEventDest", 2, 1);
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(subWindow->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(subWindow->GetWindowId(), subWindow)));
    // the bound parent lifecycle handling is dispatched to the window main thread
    auto runner = AppExecFwk::EventRunner::Create("NotifyParentLifecycleEventDest");
    ASSERT_NE(nullptr, runner);
    subWindow->handler_ = std::make_shared<AppExecFwk::EventHandler>(runner);

    // a bound cross process sub window reacts to parent DESTROYED only once: a later event
    // after its own destroy flow is rejected by the state guard
    subWindow->state_ = WindowState::STATE_SHOWN;
    EXPECT_EQ(WSError::WS_OK, subWindow->NotifyParentLifecycleEvent(ParentLifeCycleEvent::DESTROYED));
    usleep(WAIT_EVENT_DONE_IN_US);
    EXPECT_EQ(subWindow->state_, WindowState::STATE_DESTROYED);
    EXPECT_EQ(WSError::WS_OK, subWindow->NotifyParentLifecycleEvent(ParentLifeCycleEvent::DESTROYED));
    usleep(WAIT_EVENT_DONE_IN_US);
    EXPECT_EQ(subWindow->state_, WindowState::STATE_DESTROYED);

    // a sub window created by createSubWindowAndBindParent is not driven to destroy
    auto listenerWindow = CreateBoundCrossProcessSubWindow("NotifyParentLifecycleEventDestOld", 3, 1);
    listenerWindow->property_->SetIsBoundCrossProcessWindow(false);
    listenerWindow->state_ = WindowState::STATE_SHOWN;
    EXPECT_EQ(WSError::WS_OK, listenerWindow->NotifyParentLifecycleEvent(ParentLifeCycleEvent::DESTROYED));
    EXPECT_EQ(listenerWindow->state_, WindowState::STATE_SHOWN);
    WindowSceneSessionImpl::windowSessionMap_.clear();
}

/**
 * @tc.name: NotifyParentLifecycleEventFgBg
 * @tc.desc: parent FOREGROUND/BACKGROUND re-route follows the sub window own state machine
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, NotifyParentLifecycleEventFgBg, TestSize.Level1)
{
    WindowSceneSessionImpl::windowSessionMap_.clear();
    auto subWindow = CreateBoundCrossProcessSubWindow("NotifyParentLifecycleEventFgBg", 2, 1);
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(subWindow->GetWindowName(),
        std::pair<uint64_t, sptr<WindowSessionImpl>>(subWindow->GetWindowId(), subWindow)));
    auto runner = AppExecFwk::EventRunner::Create("NotifyParentLifecycleEventFgBg");
    ASSERT_NE(nullptr, runner);
    subWindow->handler_ = std::make_shared<AppExecFwk::EventHandler>(runner);

    // a bound cross process sub window follows the parent visibility only when its own
    // state allows the transition, the same gates as a normal sub window
    subWindow->state_ = WindowState::STATE_SHOWN;
    EXPECT_EQ(WSError::WS_OK, subWindow->NotifyParentLifecycleEvent(ParentLifeCycleEvent::BACKGROUND));
    usleep(WAIT_EVENT_DONE_IN_US);
    EXPECT_EQ(subWindow->state_, WindowState::STATE_HIDDEN);
    subWindow->requestState_ = WindowState::STATE_SHOWN;
    EXPECT_EQ(WSError::WS_OK, subWindow->NotifyParentLifecycleEvent(ParentLifeCycleEvent::FOREGROUND));
    usleep(WAIT_EVENT_DONE_IN_US);
    EXPECT_EQ(subWindow->state_, WindowState::STATE_SHOWN);
    // request state is not SHOWN: the sub window keeps its own visibility
    EXPECT_EQ(WSError::WS_OK, subWindow->NotifyParentLifecycleEvent(ParentLifeCycleEvent::BACKGROUND));
    usleep(WAIT_EVENT_DONE_IN_US);
    EXPECT_EQ(subWindow->state_, WindowState::STATE_HIDDEN);
    subWindow->requestState_ = WindowState::STATE_HIDDEN;
    EXPECT_EQ(WSError::WS_OK, subWindow->NotifyParentLifecycleEvent(ParentLifeCycleEvent::FOREGROUND));
    usleep(WAIT_EVENT_DONE_IN_US);
    EXPECT_EQ(subWindow->state_, WindowState::STATE_HIDDEN);
    // a loosened independent sub window keeps its own visibility
    subWindow->state_ = WindowState::STATE_SHOWN;
    subWindow->property_->SetZLevelAboveParentLoosened(true);
    EXPECT_EQ(WSError::WS_OK, subWindow->NotifyParentLifecycleEvent(ParentLifeCycleEvent::BACKGROUND));
    usleep(WAIT_EVENT_DONE_IN_US);
    EXPECT_EQ(subWindow->state_, WindowState::STATE_SHOWN);
    subWindow->property_->SetZLevelAboveParentLoosened(false);
    // other parent lifecycle events do not drive the sub window state
    EXPECT_EQ(WSError::WS_OK, subWindow->NotifyParentLifecycleEvent(ParentLifeCycleEvent::ACTIVE));
    usleep(WAIT_EVENT_DONE_IN_US);
    EXPECT_EQ(subWindow->state_, WindowState::STATE_SHOWN);
    WindowSceneSessionImpl::windowSessionMap_.clear();
}

/**
 * @tc.name: NotifyParentLifecycleEventFgBgOld
 * @tc.desc: parent visibility does not drive a createSubWindowAndBindParent sub window
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, NotifyParentLifecycleEventFgBgOld, TestSize.Level1)
{
    WindowSceneSessionImpl::windowSessionMap_.clear();
    // a sub window created by createSubWindowAndBindParent keeps its own visibility
    auto listenerWindow = CreateBoundCrossProcessSubWindow("NotifyParentLifecycleEventFgBgOld", 3, 1);
    listenerWindow->property_->SetIsBoundCrossProcessWindow(false);
    listenerWindow->state_ = WindowState::STATE_SHOWN;
    listenerWindow->requestState_ = WindowState::STATE_SHOWN;
    EXPECT_EQ(WSError::WS_OK, listenerWindow->NotifyParentLifecycleEvent(ParentLifeCycleEvent::BACKGROUND));
    EXPECT_EQ(listenerWindow->state_, WindowState::STATE_SHOWN);
    WindowSceneSessionImpl::windowSessionMap_.clear();
}

/**
 * @tc.name: SetParentWindowInner
 * @tc.desc: SetParentWindowInner
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetParentWindowInner, TestSize.Level1)
{
    sptr<WindowOption> subWindowOption = sptr<WindowOption>::MakeSptr();
    subWindowOption->SetWindowName("SetParentWindowInner_subWindow");
    sptr<WindowSceneSessionImpl> subWindow = sptr<WindowSceneSessionImpl>::MakeSptr(subWindowOption);
    subWindow->property_->SetPersistentId(2);
    subWindow->property_->SetParentPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> subSession = sptr<SessionMocker>::MakeSptr(sessionInfo);
    subWindow->hostSession_ = subSession;
    subWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    subWindow->state_ = WindowState::STATE_SHOWN;

    sptr<WindowOption> parentOption = sptr<WindowOption>::MakeSptr();
    parentOption->SetWindowName("SetParentWindowInner_parentWindow");
    parentOption->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<WindowSceneSessionImpl> parentWindow = sptr<WindowSceneSessionImpl>::MakeSptr(parentOption);
    parentWindow->property_->SetPersistentId(3);
    sptr<SessionMocker> parentSession = sptr<SessionMocker>::MakeSptr(sessionInfo);
    parentWindow->hostSession_ = parentSession;
    parentWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    parentWindow->state_ = WindowState::STATE_HIDDEN;

    WindowAdapterMocker mocker;
    EXPECT_CALL(mocker.Mock(), SetParentWindow(_, _)).WillRepeatedly(Return(WMError::WM_OK));
    WindowSceneSessionImpl::subWindowSessionMap_.clear();
    EXPECT_EQ(WMError::WM_OK, subWindow->SetParentWindowInner(1, parentWindow));
    EXPECT_EQ(subWindow->state_, WindowState::STATE_HIDDEN);
    EXPECT_EQ(WMError::WM_OK, subWindow->Destroy(true));
    EXPECT_EQ(WMError::WM_OK, parentWindow->Destroy(true));
}

/**
 * @tc.name: SetParentWindowInner02
 * @tc.desc: re-parent a non-loosened sub window hidden with requestState shown to a shown parent,
 *           the sub window should be shown
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetParentWindowInner02, TestSize.Level1)
{
    sptr<WindowOption> subWindowOption = sptr<WindowOption>::MakeSptr();
    subWindowOption->SetWindowName("SetParentWindowInner02_subWindow");
    sptr<WindowSceneSessionImpl> subWindow = sptr<WindowSceneSessionImpl>::MakeSptr(subWindowOption);
    subWindow->property_->SetPersistentId(2);
    subWindow->property_->SetParentPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> subSession = sptr<SessionMocker>::MakeSptr(sessionInfo);
    subWindow->hostSession_ = subSession;
    subWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    subWindow->state_ = WindowState::STATE_HIDDEN;
    subWindow->requestState_ = WindowState::STATE_SHOWN;

    sptr<WindowOption> parentOption = sptr<WindowOption>::MakeSptr();
    parentOption->SetWindowName("SetParentWindowInner02_parentWindow");
    parentOption->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<WindowSceneSessionImpl> parentWindow = sptr<WindowSceneSessionImpl>::MakeSptr(parentOption);
    parentWindow->property_->SetPersistentId(3);
    sptr<SessionMocker> parentSession = sptr<SessionMocker>::MakeSptr(sessionInfo);
    parentWindow->hostSession_ = parentSession;
    parentWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    parentWindow->state_ = WindowState::STATE_SHOWN;

    WindowAdapterMocker mocker;
    EXPECT_CALL(mocker.Mock(), SetParentWindow(_, _)).WillRepeatedly(Return(WMError::WM_OK));
    WindowSceneSessionImpl::subWindowSessionMap_.clear();
    EXPECT_EQ(WMError::WM_OK, subWindow->SetParentWindowInner(1, parentWindow));
    EXPECT_EQ(subWindow->state_, WindowState::STATE_SHOWN);
    EXPECT_EQ(WMError::WM_OK, subWindow->Destroy(true));
    EXPECT_EQ(WMError::WM_OK, parentWindow->Destroy(true));
}

/**
 * @tc.name: SetSubWindowModal01
 * @tc.desc: SetSubWindowModal
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetSubWindowModal01, TestSize.Level1)
{
    sptr<WindowOption> subOption = sptr<WindowOption>::MakeSptr();
    subOption->SetWindowName("SetSubWindowModal01");
    subOption->SetWindowType(WindowType::APP_SUB_WINDOW_BASE);
    sptr<WindowSceneSessionImpl> subWindow = sptr<WindowSceneSessionImpl>::MakeSptr(subOption);
    subWindow->property_->SetPersistentId(2);
    subWindow->property_->SetParentPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    subWindow->hostSession_ = session;
    EXPECT_CALL(*(session), UpdateSessionPropertyByAction(_, _))
        .WillOnce(Return(WMError::WM_ERROR_NULLPTR));
    subWindow->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    ModalityType modalityType = ModalityType::APPLICATION_MODALITY;
    auto ret = subWindow->SetSubWindowModal(true, modalityType);
    ASSERT_EQ(ret, WMError::WM_ERROR_NULLPTR);
    EXPECT_EQ(WMError::WM_OK, subWindow->Destroy(true));
}

/**
 * @tc.name: SetWindowModal01
 * @tc.desc: SetWindowModal
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetWindowModal01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetWindowModal01");
    option->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    EXPECT_CALL(*(session), UpdateSessionPropertyByAction(_, _))
        .WillOnce(Return(WMError::WM_ERROR_NULLPTR));
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    auto ret = window->SetWindowModal(true);
    ASSERT_EQ(ret, WMError::WM_ERROR_NULLPTR);
    EXPECT_EQ(WMError::WM_OK, window->Destroy(true));
}

/**
 * @tc.name: IsFullScreenEnable
 * @tc.desc: IsFullScreenEnable
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, IsFullScreenEnable, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetDisplayId(0);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowModeSupportType(0);
    ASSERT_EQ(window->IsFullScreenEnable(), false);
    window->property_->SetWindowModeSupportType(1);
    ASSERT_EQ(window->IsFullScreenEnable(), true);
    window->property_->SetDragEnabled(true);
    WindowLimits windowLimits = {5000, 5000, 500, 500, 0.0f, 0.0f};
    window->property_->SetWindowLimits(windowLimits);
    ASSERT_EQ(window->IsFullScreenEnable(), true);
    WindowLimits windowLimits1 = {800, 800, 500, 500, 0.0f, 0.0f};
    window->property_->SetWindowLimits(windowLimits1);
    ASSERT_EQ(window->IsFullScreenEnable(), false);
    window->property_->SetDragEnabled(false);
    ASSERT_EQ(window->IsFullScreenEnable(), true);
}

/**
 * @tc.name: IsFullScreenSizeWindow
 * @tc.desc: IsFullScreenSizeWindow
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, IsFullScreenSizeWindow, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetDisplayId(0);
    uint32_t width = 0;
    uint32_t height = 0;
    ASSERT_EQ(window->IsFullScreenSizeWindow(width, height), false);
    auto display = SingletonContainer::Get<DisplayManager>().GetDisplayById(0);
    ASSERT_NE(display, nullptr);
    auto displayInfo = display->GetDisplayInfo();
    ASSERT_NE(displayInfo, nullptr);
    width = static_cast<uint32_t>(displayInfo->GetWidth());
    height = static_cast<uint32_t>(displayInfo->GetHeight());
    ASSERT_EQ(window->IsFullScreenSizeWindow(width, height), true);
}

/**
 * @tc.name: SetWindowAnchorInfo
 * @tc.desc: SetWindowAnchorInfo
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetWindowAnchorInfo01, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetWindowAnchorInfo01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    auto property = window->GetProperty();

    // Test main window type
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    WindowAnchorInfo windowAnchorInfo = { true, WindowAnchor::BOTTOM_END, 0, 0 };
    WMError ret = window->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_WINDOW);

    // Initialize session for sub window tests
    SessionInfo sessionInfo;
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    property->persistentId_ = 100;
    window->state_ = WindowState::STATE_CREATED;

    // Test sub window with fullscreen mode
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    property->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    ret = window->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_CALLING);

    // Test sub window with floating mode and invalid level
    property->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    property->subWindowLevel_ = 100;
    ret = window->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_CALLING);
}

/**
 * @tc.name: SetWindowAnchorInfo02
 * @tc.desc: Test SetWindowAnchorInfo with attach mode
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetWindowAnchorInfo02, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetWindowAnchorInfo02");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    auto property = window->GetProperty();

    SessionInfo sessionInfo;
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    property->persistentId_ = 100;
    window->state_ = WindowState::STATE_CREATED;
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);

    // Setup PC configuration
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;

    WindowAnchorInfo windowAnchorInfo = { true, WindowAnchor::BOTTOM_END, 0, 0 };
    property->subWindowLevel_ = 1;
    windowAnchorInfo.isFromAttachOrDetach_ = true;
    windowAnchorInfo.isAnchoredByAttach_ = true;
    property->SetWindowAnchorInfo(windowAnchorInfo);
    WMError ret = window->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_OP_IN_CUR_STATUS);

    // Test with follow parent layout enabled and fullscreen
    property->SetFollowParentLayout(true);
    property->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    ret = window->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_OP_IN_CUR_STATUS);

    // Test with follow parent layout disabled and fullscreen
    property->SetFollowParentLayout(false);
    property->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    ret = window->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_OP_IN_CUR_STATUS);

    // Test with follow parent layout enabled and floating
    property->SetFollowParentLayout(true);
    property->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    ret = window->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_OP_IN_CUR_STATUS);
}

/**
 * @tc.name: SetWindowAnchorInfo03
 * @tc.desc: Test SetWindowAnchorInfo with non-attach mode and device support
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetWindowAnchorInfo03, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetWindowAnchorInfo03");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    auto property = window->GetProperty();

    SessionInfo sessionInfo;
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    property->persistentId_ = 100;
    window->state_ = WindowState::STATE_CREATED;
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);

    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;

    // Test non-attach mode with invalid subwindow level
    WindowAnchorInfo windowAnchorInfo = { true, WindowAnchor::BOTTOM_END, 0, 0 };
    windowAnchorInfo.isFromAttachOrDetach_ = false;

    property->subWindowLevel_ = 100;
    property->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    WMError ret = window->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_CALLING);

    // Test non-attach mode with fullscreen
    property->subWindowLevel_ = 1;
    property->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    ret = window->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_CALLING);

    // Test non-attach mode with floating
    property->subWindowLevel_ = 1;
    property->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);

    // Test device not support
    window->windowSystemConfig_.supportFollowRelativePositionToParent_ = false;
    ret = window->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WMError::WM_ERROR_DEVICE_NOT_SUPPORT);

    // Test with windowAnchorInfo (private member)
    windowAnchorInfo.isFromAttachOrDetach_ = false;
    ret = window->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WMError::WM_ERROR_DEVICE_NOT_SUPPORT);

    // Test success case with device support
    window->windowSystemConfig_.supportFollowRelativePositionToParent_ = true;
    session->systemConfig_.supportFollowRelativePositionToParent_ = true;
    ret = window->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WMError::WM_OK);
}

/**
 * @tc.name: SetWindowAnchorInfoWithCoordinate
 * @tc.desc: SetWindowAnchorInfo with isFromAttachOrDetach_ = true, basic validation
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetWindowAnchorInfoWithCoordinate01, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetWindowAnchorInfoWithCoordinate01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    auto property = window->GetProperty();
    SessionInfo sessionInfo;
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    property->persistentId_ = 100;
    window->state_ = WindowState::STATE_CREATED;

    WindowAnchorInfo windowAnchorInfo;
    windowAnchorInfo.isFromAttachOrDetach_ = true;

    property->compatibleModeProperty_ = sptr<CompatibleModeProperty>::MakeSptr();

    property->compatibleModeProperty_->isAdaptToCompatibleDevice_ = true;
    EXPECT_TRUE(property->compatibleModeProperty_->isAdaptToCompatibleDevice_);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    WMError ret = window->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WMError::WM_OK);

    window->windowSystemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    ret = window->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WMError::WM_OK);

    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    window->windowSystemConfig_.freeMultiWindowSupport_ = false;
    ret = window->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WMError::WM_OK);

    property->compatibleModeProperty_->isAdaptToCompatibleDevice_ = false;
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    window->windowSystemConfig_.freeMultiWindowSupport_ = false;
    ret = window->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WMError::WM_OK);

    window->windowSystemConfig_.freeMultiWindowSupport_ = true;

    windowAnchorInfo.isFromAttachOrDetach_ = false;
    property->windowAnchorInfo_.isAnchoredByAttach_ = false;
    ret = window->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_CALLING);
}

/**
 * @tc.name: SetFollowParentWindowLayoutEnabled
 * @tc.desc: SetFollowParentWindowLayoutEnabled
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetFollowParentWindowLayoutEnabled01, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetFollowParentWindowLayoutEnabled01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    auto property = window->GetProperty();
    window->windowSystemConfig_.supportFollowParentWindowLayout_ = true;

    property->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    WMError ret = window->SetFollowParentWindowLayoutEnabled(true);
    ASSERT_EQ(ret, WMError::WM_ERROR_INVALID_WINDOW);

    SessionInfo sessionInfo;
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    property->persistentId_ = 100;
    window->state_ = WindowState::STATE_CREATED;
    ret = window->SetFollowParentWindowLayoutEnabled(true);
    ASSERT_EQ(ret, WMError::WM_ERROR_INVALID_OPERATION);

    property->subWindowLevel_ = 100;
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    ret = window->SetFollowParentWindowLayoutEnabled(true);
    ASSERT_EQ(ret, WMError::WM_ERROR_INVALID_OPERATION);

    property->SetWindowType(WindowType::WINDOW_TYPE_DIALOG);
    ret = window->SetFollowParentWindowLayoutEnabled(true);
    ASSERT_EQ(ret, WMError::WM_ERROR_INVALID_OPERATION);

    property->subWindowLevel_ = 1;
    window->windowSystemConfig_.supportFollowParentWindowLayout_ = false;
    ret = window->SetFollowParentWindowLayoutEnabled(true);
    ASSERT_EQ(ret, WMError::WM_ERROR_DEVICE_NOT_SUPPORT);

    window->windowSystemConfig_.supportFollowParentWindowLayout_ = true;
    ret = window->SetFollowParentWindowLayoutEnabled(true);
    ASSERT_EQ(ret, WMError::WM_OK);
}

/**
 * @tc.name: GetTargetOrientationConfigInfo
 * @tc.desc: GetTargetOrientationConfigInfo
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, GetTargetOrientationConfigInfo, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetDisplayId(0);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    Orientation targetOrientation = Orientation::USER_ROTATION_PORTRAIT;

    std::map<Rosen::WindowType, Rosen::SystemBarProperty> targetProperties;
    Rosen::SystemBarProperty targetStatusBarProperty;
    targetProperties[Rosen::WindowType::WINDOW_TYPE_STATUS_BAR] = targetStatusBarProperty;
    auto targetConfig = std::make_shared<Ace::ViewportConfig>();
    std::map<AvoidAreaType, AvoidArea> targetAvoidAreas;
    Rosen::ViewportConfigAndAvoidArea targetViewportConfigAndAvoidArea = { targetConfig, targetAvoidAreas };

    std::map<Rosen::WindowType, Rosen::SystemBarProperty> currentProperties;
    Rosen::SystemBarProperty currentStatusBarProperty;
    currentProperties[Rosen::WindowType::WINDOW_TYPE_STATUS_BAR] = currentStatusBarProperty;
    auto currentConfig = std::make_shared<Ace::ViewportConfig>();
    std::map<AvoidAreaType, AvoidArea> currentAvoidAreas;
    Rosen::ViewportConfigAndAvoidArea currentViewportConfigAndAvoidArea = { currentConfig, currentAvoidAreas };

    window->getTargetInfoCallback_ = sptr<FutureCallback>::MakeSptr();

    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = {"CreateTestBundle", "CreateTestModule", "CreateTestAbility"};
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->property_->SetWindowName("GetTargetOrientationConfigInfo");
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->state_ = WindowState::STATE_CREATED;
    EXPECT_EQ(WMError::WM_OK,
    window->GetTargetOrientationConfigInfo(targetOrientation, targetProperties,
        currentProperties, targetViewportConfigAndAvoidArea, currentViewportConfigAndAvoidArea));
    targetOrientation = Orientation::INVALID;
    EXPECT_EQ(WMError::WM_OK,
    window->GetTargetOrientationConfigInfo(targetOrientation, targetProperties,
        currentProperties, targetViewportConfigAndAvoidArea, currentViewportConfigAndAvoidArea));
}

/**
 * @tc.name: IsTransitionAnimationSupported
 * @tc.desc: IsTransitionAnimationSupported
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, IsTransitionAnimationSupported, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("IsTransitionAnimationSupported");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    auto property = window->GetProperty();
    SessionInfo sessionInfo;
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    property->persistentId_ = 100;

    window->state_ = WindowState::STATE_DESTROYED;
    WMError ret = window->IsTransitionAnimationSupported();
    ASSERT_EQ(ret, WMError::WM_ERROR_INVALID_WINDOW);

    window->state_ = WindowState::STATE_SHOWN;
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    ret = window->IsTransitionAnimationSupported();
    ASSERT_EQ(ret, WMError::WM_ERROR_DEVICE_NOT_SUPPORT);

    property->SetIsPcAppInPad(true);
    ret = window->IsTransitionAnimationSupported();
    ASSERT_EQ(ret, WMError::WM_OK);

    property->SetIsPcAppInPad(false);
    ret = window->IsTransitionAnimationSupported();
    ASSERT_EQ(ret, WMError::WM_ERROR_DEVICE_NOT_SUPPORT);

    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    ret = window->IsTransitionAnimationSupported();
    ASSERT_EQ(ret, WMError::WM_OK);

    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->windowSystemConfig_.freeMultiWindowEnable_ = false;
    window->windowSystemConfig_.freeMultiWindowSupport_ = false;
    ret = window->IsTransitionAnimationSupported();
    ASSERT_EQ(ret, WMError::WM_ERROR_DEVICE_NOT_SUPPORT);

    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    ret = window->IsTransitionAnimationSupported();
    ASSERT_EQ(ret, WMError::WM_OK);

    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    ret = window->IsTransitionAnimationSupported();
    ASSERT_EQ(ret, WMError::WM_ERROR_INVALID_CALLING);
}

/**
 * @tc.name: SetWindowTransitionAnimation
 * @tc.desc: SetWindowTransitionAnimation
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetWindowTransitionAnimation01, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetWindowTransitionAnimation01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    auto property = window->GetProperty();

    WindowTransitionType type = WindowTransitionType::DESTROY;
    TransitionAnimation animation;

    property->SetWindowState(WindowState::STATE_DESTROYED);
    WMError ret = window->SetWindowTransitionAnimation(type, animation);
    ASSERT_EQ(ret, WMError::WM_ERROR_INVALID_WINDOW);

    SessionInfo sessionInfo;
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    property->persistentId_ = 100;

    property->SetWindowState(WindowState::STATE_SHOWN);
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    ret = window->SetWindowTransitionAnimation(type, animation);
    ASSERT_EQ(ret, WMError::WM_ERROR_DEVICE_NOT_SUPPORT);

    property->SetIsPcAppInPad(true);
    ret = window->SetWindowTransitionAnimation(type, animation);
    ASSERT_EQ(ret, WMError::WM_OK);
    property->SetIsPcAppInPad(false);
    ret = window->SetWindowTransitionAnimation(type, animation);
    ASSERT_EQ(ret, WMError::WM_ERROR_DEVICE_NOT_SUPPORT);

    property->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    ret = window->SetWindowTransitionAnimation(type, animation);
    ASSERT_EQ(ret, WMError::WM_OK);

    property->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->windowSystemConfig_.freeMultiWindowEnable_ = false;
    window->windowSystemConfig_.freeMultiWindowSupport_ = false;
    ret = window->SetWindowTransitionAnimation(type, animation);
    ASSERT_EQ(ret, WMError::WM_ERROR_DEVICE_NOT_SUPPORT);

    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    ret = window->SetWindowTransitionAnimation(type, animation);
    ASSERT_EQ(ret, WMError::WM_OK);


    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    ret = window->SetWindowTransitionAnimation(type, animation);
    ASSERT_EQ(ret, WMError::WM_ERROR_INVALID_CALLING);
}

/**
 * @tc.name: GetWindowTransitionAnimation
 * @tc.desc: GetWindowTransitionAnimation
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, GetWindowTransitionAnimation01, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetWindowTransitionAnimation01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    auto property = window->GetProperty();

    WindowTransitionType type = WindowTransitionType::DESTROY;
    property->SetWindowState(WindowState::STATE_DESTROYED);
    std::shared_ptr<TransitionAnimation> ret = window->GetWindowTransitionAnimation(type);
    ASSERT_EQ(ret, nullptr);

    SessionInfo sessionInfo;
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    property->persistentId_ = 100;

    property->SetWindowState(WindowState::STATE_SHOWN);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    ret = window->GetWindowTransitionAnimation(type);
    ASSERT_EQ(ret, nullptr);

    property->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    TransitionAnimation animation;
    property->SetTransitionAnimationConfig(type, animation);
    property->SetIsPcAppInPad(true);
    ret = window->GetWindowTransitionAnimation(type);
    ASSERT_NE(ret, nullptr);
    property->SetIsPcAppInPad(false);
    ret = window->GetWindowTransitionAnimation(type);
    ASSERT_EQ(ret, nullptr);

    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    ret = window->GetWindowTransitionAnimation(type);
    ASSERT_NE(ret, nullptr);

    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    ret = window->GetWindowTransitionAnimation(type);
    ASSERT_NE(ret, nullptr);

    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    ret = window->GetWindowTransitionAnimation(type);
    ASSERT_EQ(ret, nullptr);
}

/**
 * @tc.name: FillTargetOrientationConfig
 * @tc.desc: FillTargetOrientationConfig
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, FillTargetOrientationConfig, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    OrientationInfo info;
    info.rotation = 90;
    info.rect = {0, 0, 50, 50};
    std::map<AvoidAreaType, AvoidArea> avoidAreas;
    info.avoidAreas = avoidAreas;

    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = {"CreateTestBundle", "CreateTestModule", "CreateTestAbility"};
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->property_->SetWindowName("FillTargetOrientationConfig");
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->property_->SetDisplayId(3);
    window->state_ = WindowState::STATE_CREATED;
    sptr<DisplayInfo> displayInfo = sptr<DisplayInfo>::MakeSptr();
    Ace::ViewportConfig config = window->FillTargetOrientationConfig(info, displayInfo, 3);
    EXPECT_EQ(3, config.DisplayId());
}

/**
 * @tc.name: NotifyTargetRotationInfo
 * @tc.desc: NotifyTargetRotationInfo
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, NotifyTargetRotationInfo, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    OrientationInfo info;
    info.rotation = 90;
    info.rect = {0, 0, 50, 50};
    std::map<AvoidAreaType, AvoidArea> avoidAreas;
    info.avoidAreas = avoidAreas;

    OrientationInfo currentInfo;
    currentInfo.rotation = 90;
    currentInfo.rect = {0, 0, 50, 50};
    std::map<AvoidAreaType, AvoidArea> currentAvoidAreas;
    currentInfo.avoidAreas = currentAvoidAreas;

    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = {"CreateTestBundle", "CreateTestModule", "CreateTestAbility"};
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->property_->SetWindowName("NotifyTargetRotationInfo");
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->state_ = WindowState::STATE_CREATED;
    EXPECT_EQ(WSError::WS_DO_NOTHING, window->NotifyTargetRotationInfo(info, currentInfo));
}

/**
 * @tc.name: StopMoveWindow
 * @tc.desc: StopMoveWindow
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, StopMoveWindow, Function | SmallTest | TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    ASSERT_EQ(WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT, window->StopMoveWindow());

    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    window->windowSystemConfig_.supportMultiWindowScreenSet_.insert(window->property_->GetDisplayId());
    window->state_ = WindowState::STATE_DESTROYED;
    ASSERT_EQ(WmErrorCode::WM_ERROR_STATE_ABNORMALLY, window->StopMoveWindow());

    window->state_ = WindowState::STATE_CREATED;
    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = {"CreateTestBundle", "CreateTestModule", "CreateTestAbility"};
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    EXPECT_CALL(*session, SyncSessionEvent(_)).Times(1).WillOnce(Return(WSError::WS_ERROR_NULLPTR));
    ASSERT_EQ(WmErrorCode::WM_ERROR_STATE_ABNORMALLY, window->StopMoveWindow());

    EXPECT_CALL(*session, SyncSessionEvent(_)).Times(1).WillOnce(Return(WSError::WS_OK));
    ASSERT_EQ(WmErrorCode::WM_OK, window->StopMoveWindow());
}

/**
 * @tc.name: IsDecorEnable1
 * @tc.desc: IsDecorEnable1
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, IsDecorEnable1, Function | SmallTest | Level2)
{
    sptr<WindowOption> subWindowOption = sptr<WindowOption>::MakeSptr();
    subWindowOption->SetWindowName("IsDecorEnable1");
    subWindowOption->SetWindowType(WindowType::APP_SUB_WINDOW_BASE);
    subWindowOption->SetSubWindowMaximizeSupported(true);

    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(subWindowOption);
    window->property_->SetDecorEnable(true);
    window->windowSystemConfig_.isSystemDecorEnable_ = true;
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    auto ret = window->IsDecorEnable();
    EXPECT_EQ(false, ret);
}

/**
 * @tc.name: GetAppForceLandscapeConfig01
 * @tc.desc: GetAppForceLandscapeConfig
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, GetAppForceLandscapeConfig01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    SessionInfo sessionInfo = {"CreateTestBundle", "CreateTestModule", "CreateTestAbility"};
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    window->property_->SetPersistentId(1);
    window->state_ = WindowState::STATE_CREATED;
    AppForceLandscapeConfig config = {};
    auto res = window->GetAppForceLandscapeConfig(config);
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_EQ(res, WMError::WM_OK);
    }
}

/**
 * @tc.name: GetAppForceLandscapeConfig02
 * @tc.desc: GetAppForceLandscapeConfig
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, GetAppForceLandscapeConfig02, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);
    window->hostSession_ = nullptr;

    AppForceLandscapeConfig config = {};
    auto res = window->GetAppForceLandscapeConfig(config);
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_EQ(res, WMError::WM_ERROR_INVALID_WINDOW);
    }
}

/**
 * @tc.name: NotifyAppForceLandscapeConfigUpdated01
 * @tc.desc: NotifyAppForceLandscapeConfigUpdated
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, NotifyAppForceLandscapeConfigUpdated01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);
    window->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    SessionInfo sessionInfo = {"CreateTestBundle", "CreateTestModule", "CreateTestAbility"};
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    WSError res = window->NotifyAppForceLandscapeConfigUpdated();
    EXPECT_EQ(res, WSError::WS_DO_NOTHING);
}

/**
 * @tc.name: NotifyAppForceLandscapeConfigUpdated02
 * @tc.desc: NotifyAppForceLandscapeConfigUpdated
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, NotifyAppForceLandscapeConfigUpdated02, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_FLOAT);
    SessionInfo sessionInfo = {"CreateTestBundle", "CreateTestModule", "CreateTestAbility"};
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    WSError res = window->NotifyAppForceLandscapeConfigUpdated();
    EXPECT_EQ(res, WSError::WS_DO_NOTHING);
}

/**
 * @tc.name: SetFrameRectForPartialZoomIn01
 * @tc.desc: Test SetFrameRectForPartialZoomIn when window type is invalid
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetFrameRectForPartialZoomIn01, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetFrameRectForPartialZoomIn01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    Rect frameRect = { 10, 10, 10, 10 }; // 10 is valid frame rect param
    // window type is WINDOW_TYPE_APP_MAIN_WINDOW
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, window->SetFrameRectForPartialZoomIn(frameRect));
}

/**
 * @tc.name: SetFrameRectForPartialZoomIn02
 * @tc.desc: Test SetFrameRectForPartialZoomIn when window session is invalid
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetFrameRectForPartialZoomIn02, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetFrameRectForPartialZoomIn02");
    option->SetWindowType(WindowType::WINDOW_TYPE_MAGNIFICATION);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    Rect frameRect = { 10, 10, 10, 10 }; // 10 is valid frame rect param
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, window->SetFrameRectForPartialZoomIn(frameRect));

    SessionInfo sessionInfo;
    sessionInfo.bundleName_ = "SetFrameRectForPartialZoomIn02";
    sessionInfo.abilityName_ = "SetFrameRectForPartialZoomIn02";
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->property_->persistentId_ = 100; // 100 is persistent id
    window->state_ = WindowState::STATE_CREATED;
    EXPECT_EQ(WMError::WM_OK, window->SetFrameRectForPartialZoomIn(frameRect));
}

/**
 * @tc.name: UpdateEnableDragWhenSwitchMultiWindow
 * @tc.desc: UpdateEnableDragWhenSwitchMultiWindow
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, UpdateEnableDragWhenSwitchMultiWindow, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateEnableDragWhenSwitchMultiWindow");
    option->SetWindowType(WindowType::WINDOW_TYPE_MAGNIFICATION);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->hasSetEnableDrag_.store(true);
    window->UpdateEnableDragWhenSwitchMultiWindow(false);
    EXPECT_EQ(true, window->property_->dragEnabled_);

    window->hasSetEnableDrag_.store(false);
    window->UpdateEnableDragWhenSwitchMultiWindow(false);
    EXPECT_EQ(false, window->property_->dragEnabled_);

    window->property_->type_ = WindowType::WINDOW_TYPE_APP_MAIN_WINDOW;
    sptr<CompatibleModeProperty> property = sptr<CompatibleModeProperty>::MakeSptr();
    property->disableDragResize_ = true;
    window->property_->compatibleModeProperty_ = property;
    window->UpdateEnableDragWhenSwitchMultiWindow(true);
    EXPECT_EQ(false, window->property_->dragEnabled_);

    property->disableDragResize_ = false;
    window->UpdateEnableDragWhenSwitchMultiWindow(true);
    EXPECT_EQ(true, window->property_->dragEnabled_);
}

/**
 * @tc.name: GetConfigurationFromAbilityInfo
 * @tc.desc: GetConfigurationFromAbilityInfo
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, GetConfigurationFromAbilityInfo, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetConfigurationFromAbilityInfo");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    std::shared_ptr<AbilityRuntime::AbilityContextImpl> context =
        std::make_shared<AbilityRuntime::AbilityContextImpl>();
    std::shared_ptr<AppExecFwk::AbilityInfo> info = std::make_shared<AppExecFwk::AbilityInfo>();
    context->SetAbilityInfo(info);
    window->context_ = context;
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    compatibleModeProperty->SetIsSupportRotateFullScreen(true);
    window->property_->SetCompatibleModeProperty(compatibleModeProperty);
    window->GetConfigurationFromAbilityInfo();
    auto supportType = window->property_->GetWindowModeSupportType();
    auto expceted = WindowModeSupport::WINDOW_MODE_SUPPORT_ALL;
    EXPECT_EQ(supportType & expceted, expceted);
}

/**
 * @tc.name: GetConfigurationFromAbilityInfo02
 * @tc.desc: GetConfigurationFromAbilityInfo02
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, GetConfigurationFromAbilityInfo02, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetConfigurationFromAbilityInfo02");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    std::shared_ptr<AbilityRuntime::AbilityContextImpl> context =
        std::make_shared<AbilityRuntime::AbilityContextImpl>();
    std::shared_ptr<AppExecFwk::AbilityInfo> info = std::make_shared<AppExecFwk::AbilityInfo>();
    context->SetAbilityInfo(info);
    window->context_ = context;
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    compatibleModeProperty->SetIsAdaptToDragScale(true);
    window->property_->SetCompatibleModeProperty(compatibleModeProperty);

    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->enableImmersiveMode_ = false;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->property_->SetCollaboratorType(static_cast<int32_t>(CollaboratorType::RESERVE_TYPE));
    window->GetConfigurationFromAbilityInfo();
    EXPECT_EQ(window->enableImmersiveMode_, false);

    window->windowSystemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    window->GetConfigurationFromAbilityInfo();
    EXPECT_EQ(window->enableImmersiveMode_, false);
}

/**
 * @tc.name: GetConfigurationFromAbilityInfo03
 * @tc.desc: Test GetConfigurationFromAbilityInfo with !windowSystemConfig_.IsPcWindow() condition
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, GetConfigurationFromAbilityInfo03, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetConfigurationFromAbilityInfo03");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    std::shared_ptr<AbilityRuntime::AbilityContextImpl> context =
        std::make_shared<AbilityRuntime::AbilityContextImpl>();
    std::shared_ptr<AppExecFwk::AbilityInfo> info = std::make_shared<AppExecFwk::AbilityInfo>();
    context->SetAbilityInfo(info);
    window->context_ = context;
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    compatibleModeProperty->SetIsAdaptToDragScale(true);
    window->property_->SetCompatibleModeProperty(compatibleModeProperty);
 
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->property_->SetCollaboratorType(static_cast<int32_t>(CollaboratorType::RESERVE_TYPE));
    window->GetConfigurationFromAbilityInfo();
    EXPECT_EQ(window->enableImmersiveMode_, false);
}
 
/**
 * @tc.name: GetConfigurationFromAbilityInfo04
 * @tc.desc: Test GetConfigurationFromAbilityInfo with IsAncoSupportFreeWindow condition on PAD
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, GetConfigurationFromAbilityInfo04, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetConfigurationFromAbilityInfo04");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    std::shared_ptr<AbilityRuntime::AbilityContextImpl> context =
        std::make_shared<AbilityRuntime::AbilityContextImpl>();
    std::shared_ptr<AppExecFwk::AbilityInfo> info = std::make_shared<AppExecFwk::AbilityInfo>();
    context->SetAbilityInfo(info);
    window->context_ = context;
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    compatibleModeProperty->SetIsAdaptToDragScale(true);
    window->property_->SetCompatibleModeProperty(compatibleModeProperty);
 
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->property_->SetCollaboratorType(static_cast<int32_t>(CollaboratorType::RESERVE_TYPE));
    
    window->GetConfigurationFromAbilityInfo();
    bool isAncoSupportFreeWindow = window->IsAncoSupportFreeWindow();
    EXPECT_FALSE(isAncoSupportFreeWindow);
}
 
/**
 * @tc.name: GetConfigurationFromAbilityInfo05
 * @tc.desc: Test GetConfigurationFromAbilityInfo with IsAncoSupportFreeWindow condition on PC window
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, GetConfigurationFromAbilityInfo05, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetConfigurationFromAbilityInfo05");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    std::shared_ptr<AbilityRuntime::AbilityContextImpl> context =
        std::make_shared<AbilityRuntime::AbilityContextImpl>();
    std::shared_ptr<AppExecFwk::AbilityInfo> info = std::make_shared<AppExecFwk::AbilityInfo>();
    context->SetAbilityInfo(info);
    window->context_ = context;
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    compatibleModeProperty->SetIsAdaptToDragScale(true);
    window->property_->SetCompatibleModeProperty(compatibleModeProperty);
 
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->property_->SetCollaboratorType(static_cast<int32_t>(CollaboratorType::RESERVE_TYPE));
 
    window->GetConfigurationFromAbilityInfo();
    bool isAncoSupportFreeWindow = window->IsAncoSupportFreeWindow();
    EXPECT_FALSE(isAncoSupportFreeWindow);
}
 
/**
 * @tc.name: GetConfigurationFromAbilityInfo06
 * @tc.desc: Test GetConfigurationFromAbilityInfo with IsAncoSupportFreeWindow condition on PHONE window
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, GetConfigurationFromAbilityInfo06, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetConfigurationFromAbilityInfo06");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    std::shared_ptr<AbilityRuntime::AbilityContextImpl> context =
        std::make_shared<AbilityRuntime::AbilityContextImpl>();
    std::shared_ptr<AppExecFwk::AbilityInfo> info = std::make_shared<AppExecFwk::AbilityInfo>();
    context->SetAbilityInfo(info);
    window->context_ = context;
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    compatibleModeProperty->SetIsAdaptToDragScale(true);
    window->property_->SetCompatibleModeProperty(compatibleModeProperty);
 
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->property_->SetCollaboratorType(static_cast<int32_t>(CollaboratorType::RESERVE_TYPE));
 
    window->GetConfigurationFromAbilityInfo();
    bool isAncoSupportFreeWindow = window->IsAncoSupportFreeWindow();
    EXPECT_FALSE(isAncoSupportFreeWindow);
}

/**
 * @tc.name: UpdateDecorEnable
 * @tc.desc: UpdateDecorEnable test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, UpdateDecorEnable, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "WindowSceneSessionImpl: UpdateDecorEnable start";
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateDecorEnable");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    WindowMode mode = WindowMode::WINDOW_MODE_FULLSCREEN;
    window->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    window->property_->windowMode_ = WindowMode::WINDOW_MODE_FULLSCREEN;
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->windowSystemConfig_.isSystemDecorEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->property_->SetCollaboratorType(static_cast<int32_t>(CollaboratorType::RESERVE_TYPE));
    window->UpdateDecorEnable(true, mode);
    ASSERT_TRUE(window->IsDecorEnable());

    window->UpdateDecorEnable(true, mode);
    window->property_->windowMode_ = WindowMode::WINDOW_MODE_FLOATING;
    ASSERT_TRUE(window->IsDecorEnable());
}

/**
 * @tc.name: UpdateDecorEnable02
 * @tc.desc: UpdateDecorEnable - isFreeMultiWindowMode true branch
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, UpdateDecorEnable02, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "WindowSceneSessionImpl: UpdateDecorEnable02 start";
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateDecorEnable02");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    WindowMode mode = WindowMode::WINDOW_MODE_FULLSCREEN;
    window->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    window->property_->windowMode_ = WindowMode::WINDOW_MODE_FULLSCREEN;
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->property_->SetCollaboratorType(static_cast<int32_t>(CollaboratorType::DEFAULT_TYPE));

    // Set isCompatibleFullScreen conditions
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    ASSERT_NE(compatibleModeProperty, nullptr);
    compatibleModeProperty->SetIsSupportRotateFullScreen(true);
    window->property_->SetCompatibleModeProperty(compatibleModeProperty);
    window->windowSystemConfig_.supportMultiWindowScreenSet_.insert(0);

    // isFreeMultiWindowMode = true: IsPadWindow() && freeMultiWindowEnable_ && freeMultiWindowSupport_
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.isSystemDecorEnable_ = false;

    // isFreeMultiWindowMode true -> decorVisible = false, IsDecorEnable = false
    window->UpdateDecorEnable(true, mode);
    ASSERT_FALSE(window->IsDecorEnable());
}

/**
 * @tc.name: UpdateDecorEnable03
 * @tc.desc: UpdateDecorEnable - isFreeMultiWindowMode false, statusBar enable true branch
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, UpdateDecorEnable03, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "WindowSceneSessionImpl: UpdateDecorEnable03 start";
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateDecorEnable03");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    WindowMode mode = WindowMode::WINDOW_MODE_FULLSCREEN;
    window->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    window->property_->windowMode_ = WindowMode::WINDOW_MODE_FULLSCREEN;
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->windowSystemConfig_.isSystemDecorEnable_ = true;
    window->property_->SetCollaboratorType(static_cast<int32_t>(CollaboratorType::DEFAULT_TYPE));

    // Set isCompatibleFullScreen conditions
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    ASSERT_NE(compatibleModeProperty, nullptr);
    compatibleModeProperty->SetIsSupportRotateFullScreen(true);
    window->property_->SetCompatibleModeProperty(compatibleModeProperty);
    window->windowSystemConfig_.supportMultiWindowScreenSet_.insert(0);

    // isFreeMultiWindowMode = false: IsPadWindow() true, but freeMultiWindowEnable_ false
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    window->windowSystemConfig_.freeMultiWindowEnable_ = false;

    // statusBar enable_ defaults to true -> decorVisible = true, IsDecorEnable = true
    window->UpdateDecorEnable(true, mode);
    ASSERT_TRUE(window->IsDecorEnable());
}

/**
 * @tc.name: UpdateDecorEnable04
 * @tc.desc: UpdateDecorEnable - isFreeMultiWindowMode false, statusBar false, IsAdaptToImmersive true
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, UpdateDecorEnable04, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "WindowSceneSessionImpl: UpdateDecorEnable04 start";
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateDecorEnable04");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    WindowMode mode = WindowMode::WINDOW_MODE_FULLSCREEN;
    window->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    window->property_->windowMode_ = WindowMode::WINDOW_MODE_FULLSCREEN;
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->windowSystemConfig_.isSystemDecorEnable_ = true;
    window->property_->SetCollaboratorType(static_cast<int32_t>(CollaboratorType::DEFAULT_TYPE));

    // Set isCompatibleFullScreen conditions
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    ASSERT_NE(compatibleModeProperty, nullptr);
    compatibleModeProperty->SetIsSupportRotateFullScreen(true);
    compatibleModeProperty->SetIsAdaptToImmersive(true);
    window->property_->SetCompatibleModeProperty(compatibleModeProperty);
    window->windowSystemConfig_.supportMultiWindowScreenSet_.insert(0);

    // isFreeMultiWindowMode = false
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    window->windowSystemConfig_.freeMultiWindowEnable_ = false;

    // statusBar enable_ = false, IsAdaptToImmersive = true -> decorVisible = true, IsDecorEnable = true
    SystemBarProperty statusBarProperty(false, 0, 0);
    window->property_->SetSystemBarProperty(WindowType::WINDOW_TYPE_STATUS_BAR, statusBarProperty);
    window->UpdateDecorEnable(true, mode);
    ASSERT_TRUE(window->IsDecorEnable());
}

/**
 * @tc.name: UpdateDecorEnable05
 * @tc.desc: UpdateDecorEnable - isFreeMultiWindowMode false, both statusBar and IsAdaptToImmersive false
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, UpdateDecorEnable05, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "WindowSceneSessionImpl: UpdateDecorEnable05 start";
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateDecorEnable05");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    WindowMode mode = WindowMode::WINDOW_MODE_FULLSCREEN;
    window->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    window->property_->windowMode_ = WindowMode::WINDOW_MODE_FULLSCREEN;
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->windowSystemConfig_.isSystemDecorEnable_ = false;
    window->property_->SetCollaboratorType(static_cast<int32_t>(CollaboratorType::DEFAULT_TYPE));

    // Set isCompatibleFullScreen conditions
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    ASSERT_NE(compatibleModeProperty, nullptr);
    compatibleModeProperty->SetIsSupportRotateFullScreen(true);
    window->property_->SetCompatibleModeProperty(compatibleModeProperty);
    window->windowSystemConfig_.supportMultiWindowScreenSet_.insert(0);

    // isFreeMultiWindowMode = false
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    window->windowSystemConfig_.freeMultiWindowEnable_ = false;

    // statusBar enable_ = false, IsAdaptToImmersive = false -> decorVisible = false, IsDecorEnable = false
    SystemBarProperty statusBarProperty(false, 0, 0);
    window->property_->SetSystemBarProperty(WindowType::WINDOW_TYPE_STATUS_BAR, statusBarProperty);
    window->UpdateDecorEnable(true, mode);
    ASSERT_FALSE(window->IsDecorEnable());
}

/**
 * @tc.name: UpdateDecorEnable06
 * @tc.desc: UpdateDecorEnable - isFreeMultiWindowMode true with PHONE_WINDOW
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, UpdateDecorEnable06, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "WindowSceneSessionImpl: UpdateDecorEnable06 start";
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateDecorEnable06");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    WindowMode mode = WindowMode::WINDOW_MODE_FULLSCREEN;
    window->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    window->property_->windowMode_ = WindowMode::WINDOW_MODE_FULLSCREEN;
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    window->windowSystemConfig_.isSystemDecorEnable_ = false;
    window->property_->SetCollaboratorType(static_cast<int32_t>(CollaboratorType::DEFAULT_TYPE));

    // Set isCompatibleFullScreen conditions
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    ASSERT_NE(compatibleModeProperty, nullptr);
    compatibleModeProperty->SetIsSupportRotateFullScreen(true);
    window->property_->SetCompatibleModeProperty(compatibleModeProperty);
    window->windowSystemConfig_.supportMultiWindowScreenSet_.insert(0);

    // isFreeMultiWindowMode = true: IsPhoneWindow() && freeMultiWindowEnable_ && freeMultiWindowSupport_
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;

    // isFreeMultiWindowMode true -> decorVisible = false, IsDecorEnable = false
    window->UpdateDecorEnable(true, mode);
    ASSERT_FALSE(window->IsDecorEnable());
}

/**
 * @tc.name: UpdateDecorEnableToAce01
 * @tc.desc: UpdateDecorEnableToAce - isFreeMultiWindowMode true
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, UpdateDecorEnableToAce01, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "WindowSceneSessionImpl: UpdateDecorEnableToAce01 start";
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateDecorEnableToAce01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->uiContent_ = std::make_unique<Ace::UIContentMocker>();

    window->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    window->property_->windowMode_ = WindowMode::WINDOW_MODE_FULLSCREEN;
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->windowSystemConfig_.isSystemDecorEnable_ = false;
    window->property_->SetCollaboratorType(static_cast<int32_t>(CollaboratorType::DEFAULT_TYPE));

    // Set isCompatibleFullScreen conditions
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    ASSERT_NE(compatibleModeProperty, nullptr);
    compatibleModeProperty->SetIsSupportRotateFullScreen(true);
    window->property_->SetCompatibleModeProperty(compatibleModeProperty);
    window->windowSystemConfig_.supportMultiWindowScreenSet_.insert(0);

    // isFreeMultiWindowMode = true
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;

    // isFreeMultiWindowMode true -> decorVisible = false, IsDecorEnable = false
    window->UpdateDecorEnableToAce(true);
    ASSERT_FALSE(window->IsDecorEnable());
}

/**
 * @tc.name: UpdateDecorEnableToAce02
 * @tc.desc: UpdateDecorEnableToAce - isFreeMultiWindowMode false, statusBar enable true
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, UpdateDecorEnableToAce02, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "WindowSceneSessionImpl: UpdateDecorEnableToAce02 start";
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateDecorEnableToAce02");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->uiContent_ = std::make_unique<Ace::UIContentMocker>();

    window->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    window->property_->windowMode_ = WindowMode::WINDOW_MODE_FULLSCREEN;
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->windowSystemConfig_.isSystemDecorEnable_ = true;
    window->property_->SetCollaboratorType(static_cast<int32_t>(CollaboratorType::DEFAULT_TYPE));

    // Set isCompatibleFullScreen conditions
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    ASSERT_NE(compatibleModeProperty, nullptr);
    compatibleModeProperty->SetIsSupportRotateFullScreen(true);
    window->property_->SetCompatibleModeProperty(compatibleModeProperty);
    window->windowSystemConfig_.supportMultiWindowScreenSet_.insert(0);

    // isFreeMultiWindowMode = false
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    window->windowSystemConfig_.freeMultiWindowEnable_ = false;

    // statusBar enable_ defaults to true -> decorVisible = true, IsDecorEnable = true
    window->UpdateDecorEnableToAce(true);
    ASSERT_TRUE(window->IsDecorEnable());
}

/**
 * @tc.name: UpdateDecorEnableToAce03
 * @tc.desc: UpdateDecorEnableToAce - isFreeMultiWindowMode false, statusBar false, IsAdaptToImmersive true
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, UpdateDecorEnableToAce03, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "WindowSceneSessionImpl: UpdateDecorEnableToAce03 start";
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateDecorEnableToAce03");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->uiContent_ = std::make_unique<Ace::UIContentMocker>();

    window->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    window->property_->windowMode_ = WindowMode::WINDOW_MODE_FULLSCREEN;
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->windowSystemConfig_.isSystemDecorEnable_ = true;
    window->property_->SetCollaboratorType(static_cast<int32_t>(CollaboratorType::DEFAULT_TYPE));

    // Set isCompatibleFullScreen conditions
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    ASSERT_NE(compatibleModeProperty, nullptr);
    compatibleModeProperty->SetIsSupportRotateFullScreen(true);
    compatibleModeProperty->SetIsAdaptToImmersive(true);
    window->property_->SetCompatibleModeProperty(compatibleModeProperty);
    window->windowSystemConfig_.supportMultiWindowScreenSet_.insert(0);

    // isFreeMultiWindowMode = false
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    window->windowSystemConfig_.freeMultiWindowEnable_ = false;

    // statusBar enable_ = false, IsAdaptToImmersive = true -> decorVisible = true, IsDecorEnable = true
    SystemBarProperty statusBarProperty(false, 0, 0);
    window->property_->SetSystemBarProperty(WindowType::WINDOW_TYPE_STATUS_BAR, statusBarProperty);
    window->UpdateDecorEnableToAce(true);
    ASSERT_TRUE(window->IsDecorEnable());
}

/**
 * @tc.name: UpdateDecorEnableToAce04
 * @tc.desc: UpdateDecorEnableToAce - isFreeMultiWindowMode false, both false
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, UpdateDecorEnableToAce04, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "WindowSceneSessionImpl: UpdateDecorEnableToAce04 start";
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateDecorEnableToAce04");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->uiContent_ = std::make_unique<Ace::UIContentMocker>();

    window->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    window->property_->windowMode_ = WindowMode::WINDOW_MODE_FULLSCREEN;
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->windowSystemConfig_.isSystemDecorEnable_ = false;
    window->property_->SetCollaboratorType(static_cast<int32_t>(CollaboratorType::DEFAULT_TYPE));

    // Set isCompatibleFullScreen conditions
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    ASSERT_NE(compatibleModeProperty, nullptr);
    compatibleModeProperty->SetIsSupportRotateFullScreen(true);
    window->property_->SetCompatibleModeProperty(compatibleModeProperty);
    window->windowSystemConfig_.supportMultiWindowScreenSet_.insert(0);

    // isFreeMultiWindowMode = false
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    window->windowSystemConfig_.freeMultiWindowEnable_ = false;

    // statusBar enable_ = false, IsAdaptToImmersive = false -> decorVisible = false, IsDecorEnable = false
    SystemBarProperty statusBarProperty(false, 0, 0);
    window->property_->SetSystemBarProperty(WindowType::WINDOW_TYPE_STATUS_BAR, statusBarProperty);
    window->UpdateDecorEnableToAce(true);
    ASSERT_FALSE(window->IsDecorEnable());
}

/**
 * @tc.name: UpdateDecorEnableToAce05
 * @tc.desc: UpdateDecorEnableToAce - isFreeMultiWindowMode true with PHONE_WINDOW
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, UpdateDecorEnableToAce05, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "WindowSceneSessionImpl: UpdateDecorEnableToAce05 start";
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateDecorEnableToAce05");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->uiContent_ = std::make_unique<Ace::UIContentMocker>();

    window->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    window->property_->windowMode_ = WindowMode::WINDOW_MODE_FULLSCREEN;
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    window->windowSystemConfig_.isSystemDecorEnable_ = false;
    window->property_->SetCollaboratorType(static_cast<int32_t>(CollaboratorType::DEFAULT_TYPE));

    // Set isCompatibleFullScreen conditions
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    ASSERT_NE(compatibleModeProperty, nullptr);
    compatibleModeProperty->SetIsSupportRotateFullScreen(true);
    window->property_->SetCompatibleModeProperty(compatibleModeProperty);
    window->windowSystemConfig_.supportMultiWindowScreenSet_.insert(0);

    // isFreeMultiWindowMode = true: IsPhoneWindow() && freeMultiWindowEnable_ && freeMultiWindowSupport_
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;

    // isFreeMultiWindowMode true -> decorVisible = false, IsDecorEnable = false
    window->UpdateDecorEnableToAce(true);
    ASSERT_FALSE(window->IsDecorEnable());
}

/**
 * @tc.name: TestMoveWindowToGlobalDisplay
 * @tc.desc: Test MoveWindowToGlobalDisplay under multiple conditions
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, TestMoveWindowToGlobalDisplay, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    SessionInfo sessionInfo;
    sptr<SessionMocker> mockHostSession = sptr<SessionMocker>::MakeSptr(sessionInfo);
    auto property = window->GetProperty();

    property->SetPersistentId(123);
    property->SetGlobalDisplayRect({ 100, 100, 300, 300 });
    property->SetRequestRect({ 0, 0, 300, 300 });

    // Case 1: session is null
    window->hostSession_ = nullptr;
    auto ret = window->MoveWindowToGlobalDisplay(100, 100);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_WINDOW);

    // Case 2: windowMode is not floating
    window->hostSession_ = mockHostSession;
    property->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    ret = window->MoveWindowToGlobalDisplay(100, 100);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_OP_IN_CUR_STATUS);

    // Case 3: Same position
    property->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    ret = window->MoveWindowToGlobalDisplay(100, 100);
    EXPECT_EQ(ret, WMError::WM_OK);

    // Case 4: Illegal position
    property->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    ret = window->MoveWindowToGlobalDisplay(INT32_MAX, INT32_MAX);
    EXPECT_EQ(ret, WMError::WM_ERROR_ILLEGAL_PARAM);

    EXPECT_CALL(*mockHostSession, UpdateGlobalDisplayRectFromClient(_, _)).Times(2).WillOnce(Return(WSError::WS_OK));

    // Case 5: Move to new position
    window->state_ = WindowState::STATE_SHOWN;
    ret = window->MoveWindowToGlobalDisplay(200, 300);
    EXPECT_EQ(ret, WMError::WM_OK);

    // Case 6: Window is not shown
    window->state_ = WindowState::STATE_HIDDEN;
    ret = window->MoveWindowToGlobalDisplay(200, 300);
    EXPECT_EQ(ret, WMError::WM_OK);
}

/**
 * @tc.name: GetDragAreaByDownEvent01
 * @tc.desc: GetDragAreaByDownEvent01
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, GetDragAreaByDownEvent01, TestSize.Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetDragAreaByDownEvent01");
    sptr<WindowSceneSessionImpl> windowSceneSessionImpl = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    ASSERT_NE(nullptr, pointerEvent);
    MMI::PointerEvent::PointerItem pointerItem;

    windowSceneSessionImpl->SetUniqueVirtualPixelRatio(true, 0.0f);
    AreaType dragType = windowSceneSessionImpl->GetDragAreaByDownEvent(pointerEvent, pointerItem);
    EXPECT_EQ(dragType, AreaType::UNDEFINED);
}

/**
 * @tc.name: GetDragAreaByDownEvent02
 * @tc.desc: GetDragAreaByDownEvent02
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, GetDragAreaByDownEvent02, TestSize.Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetDragAreaByDownEvent02");
    sptr<WindowSceneSessionImpl> windowSceneSessionImpl = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    ASSERT_NE(nullptr, pointerEvent);
    pointerEvent->SetSourceType(1);
    MMI::PointerEvent::PointerItem pointerItem;

    windowSceneSessionImpl->SetUniqueVirtualPixelRatio(true, 1.0f);
    Rect rect = {1, 1, 1, 1};
    windowSceneSessionImpl->property_->SetWindowRect(rect);
    pointerItem.SetWindowX(1);
    pointerItem.SetWindowY(1);
    windowSceneSessionImpl->property_->SetWindowMode(Rosen::WindowMode::WINDOW_MODE_FLOATING);
    windowSceneSessionImpl->property_->SetDragEnabled(true);
    windowSceneSessionImpl->SetDragActivated(DRAG_ACTIVATE_ALL_MASK);
    AreaType dragType = windowSceneSessionImpl->GetDragAreaByDownEvent(pointerEvent, pointerItem);
    EXPECT_EQ(dragType, AreaType::LEFT_TOP);
    windowSceneSessionImpl->property_->SetDragEnabled(false);
    windowSceneSessionImpl->SetDragActivated(0);
    dragType = windowSceneSessionImpl->GetDragAreaByDownEvent(pointerEvent, pointerItem);
    EXPECT_EQ(dragType, AreaType::UNDEFINED);
}

/**
 * @tc.name: GetDragAreaByDownEvent03
 * @tc.desc: GetDragAreaByDownEvent03
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, GetDragAreaByDownEvent03, TestSize.Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetDragAreaByDownEvent03");
    sptr<WindowSceneSessionImpl> windowSceneSessionImpl = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    ASSERT_NE(nullptr, pointerEvent);
    pointerEvent->SetSourceType(1);
    MMI::PointerEvent::PointerItem pointerItem;

    windowSceneSessionImpl->SetUniqueVirtualPixelRatio(true, 1.0f);
    Rect rect = {1, 1, 1, 1};
    windowSceneSessionImpl->property_->SetWindowRect(rect);
    pointerItem.SetWindowX(1);
    pointerItem.SetWindowY(1);
    windowSceneSessionImpl->property_->SetWindowMode(Rosen::WindowMode::WINDOW_MODE_FULLSCREEN);
    windowSceneSessionImpl->property_->SetWindowType(WindowType::WINDOW_TYPE_DIALOG);
    windowSceneSessionImpl->property_->SetDragEnabled(true);
    AreaType dragType = windowSceneSessionImpl->GetDragAreaByDownEvent(pointerEvent, pointerItem);
    EXPECT_EQ(dragType, AreaType::LEFT_TOP);
}

/**
 * @tc.name: GetDragAreaByDownEvent04
 * @tc.desc: GetDragAreaByDownEvent04
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, GetDragAreaByDownEvent04, TestSize.Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetDragAreaByDownEvent04");
    sptr<WindowSceneSessionImpl> windowSceneSessionImpl = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    ASSERT_NE(nullptr, pointerEvent);
    pointerEvent->SetSourceType(1);
    MMI::PointerEvent::PointerItem pointerItem;
    windowSceneSessionImpl->SetUniqueVirtualPixelRatio(true, 1.0f);
    windowSceneSessionImpl->property_->SetWindowMode(Rosen::WindowMode::WINDOW_MODE_FULLSCREEN);
    windowSceneSessionImpl->property_->SetWindowType(WindowType::WINDOW_TYPE_DIALOG);
    windowSceneSessionImpl->property_->SetDragEnabled(false);
    AreaType dragType = windowSceneSessionImpl->GetDragAreaByDownEvent(pointerEvent, pointerItem);
    EXPECT_EQ(dragType, AreaType::UNDEFINED);
}

/**
 * @tc.name: GetDragAreaByDownEvent05
 * @tc.desc: Test corner finger touch drag hot zone
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, GetDragAreaByDownEvent05, TestSize.Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetDragAreaByDownEvent05");
    sptr<WindowSceneSessionImpl> windowSceneSessionImpl = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    ASSERT_NE(nullptr, pointerEvent);
    pointerEvent->SetSourceType(2);
    MMI::PointerEvent::PointerItem pointerItem;

    windowSceneSessionImpl->SetUniqueVirtualPixelRatio(true, 1.0f);
    Rect rect = {100, 100, 1000, 1000};
    windowSceneSessionImpl->property_->SetWindowRect(rect);
    
    pointerItem.SetWindowX(5);
    pointerItem.SetWindowY(30);
    windowSceneSessionImpl->property_->SetWindowMode(Rosen::WindowMode::WINDOW_MODE_FLOATING);
    AreaType dragType = windowSceneSessionImpl->GetDragAreaByDownEvent(pointerEvent, pointerItem);
    EXPECT_EQ(dragType, AreaType::LEFT_TOP);

    pointerItem.SetWindowX(995);
    pointerItem.SetWindowY(30);
    dragType = windowSceneSessionImpl->GetDragAreaByDownEvent(pointerEvent, pointerItem);
    EXPECT_EQ(dragType, AreaType::RIGHT_TOP);

    pointerItem.SetWindowX(995);
    pointerItem.SetWindowY(970);
    dragType = windowSceneSessionImpl->GetDragAreaByDownEvent(pointerEvent, pointerItem);
    EXPECT_EQ(dragType, AreaType::RIGHT_BOTTOM);

    pointerItem.SetWindowX(5);
    pointerItem.SetWindowY(970);
    dragType = windowSceneSessionImpl->GetDragAreaByDownEvent(pointerEvent, pointerItem);
    EXPECT_EQ(dragType, AreaType::LEFT_BOTTOM);

    pointerEvent->SetSourceType(1);
    dragType = windowSceneSessionImpl->GetDragAreaByDownEvent(pointerEvent, pointerItem);
    EXPECT_EQ(dragType, AreaType::LEFT);
}

/**
 * @tc.name: UpdateImmersiveBySwitchMode
 * @tc.desc: Test UpdateImmersiveBySwitchMode
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, UpdateImmersiveBySwitchMode, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    SessionInfo sessionInfo;
    sptr<SessionMocker> mockHostSession = sptr<SessionMocker>::MakeSptr(sessionInfo);
    auto property = window->GetProperty();

    property->SetPersistentId(123);

    window->hostSession_ = nullptr;
    window->enableImmersiveMode_ = true;
    window->UpdateImmersiveBySwitchMode(true);
    EXPECT_EQ(window->enableImmersiveMode_, false);

    window->enableImmersiveMode_ = false;
    window->hostSession_ = nullptr;
    window->UpdateImmersiveBySwitchMode(true);
    EXPECT_EQ(window->enableImmersiveMode_, false);

    window->enableImmersiveMode_ = false;
    window->hostSession_ = mockHostSession;
    window->UpdateImmersiveBySwitchMode(true);
    EXPECT_EQ(window->enableImmersiveMode_, false);

    window->cacheEnableImmersiveMode_ = false;
    window->UpdateImmersiveBySwitchMode(false);
    EXPECT_EQ(window->enableImmersiveMode_, false);

    window->cacheEnableImmersiveMode_ = true;
    window->hostSession_ = nullptr;
    window->UpdateImmersiveBySwitchMode(false);
    EXPECT_EQ(window->enableImmersiveMode_, true);

    window->cacheEnableImmersiveMode_ = true;
    window->hostSession_ = mockHostSession;
    window->UpdateImmersiveBySwitchMode(false);
    EXPECT_EQ(window->enableImmersiveMode_, true);
}

/**
 * @tc.name: UpdateImmersiveBySwitchMode2
 * @tc.desc: Test UpdateImmersiveBySwitchMode2
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, UpdateImmersiveBySwitchMode2, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    SessionInfo sessionInfo;
    sptr<SessionMocker> mockHostSession = sptr<SessionMocker>::MakeSptr(sessionInfo);
    auto property = window->GetProperty();

    property->SetPersistentId(123);

    window->cacheEnableImmersiveMode_ = false;
    window->maximizeLayoutFullScreen_ = true;
    window->isIgnoreSafeArea_ = true;
    window->hostSession_ = mockHostSession;
    window->UpdateImmersiveBySwitchMode(false);
    EXPECT_EQ(window->isIgnoreSafeArea_, false);

    window->cacheEnableImmersiveMode_ = true;
    window->maximizeLayoutFullScreen_ = true;
    window->isIgnoreSafeArea_ = true;
    window->hostSession_ = mockHostSession;
    window->UpdateImmersiveBySwitchMode(false);
    EXPECT_EQ(window->isIgnoreSafeArea_, true);

    window->cacheEnableImmersiveMode_ = true;
    window->maximizeLayoutFullScreen_ = false;
    window->isIgnoreSafeArea_ = false;
    window->hostSession_ = mockHostSession;
    window->UpdateImmersiveBySwitchMode(false);
    EXPECT_EQ(window->isIgnoreSafeArea_, true);
}

/**
 * @tc.name: TestSetContentAspectRatio
 * @tc.desc: Test SetContentAspectRatio under multiple conditions
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, TestSetContentAspectRatio, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    auto property = window->GetProperty();
    property->SetPersistentId(123);
    SessionInfo sessionInfo;
    sptr<SessionMocker> mockHostSession = sptr<SessionMocker>::MakeSptr(sessionInfo);

    // Case 1: Not main window
    float ratio = 1.5f;
    bool isPersistent = true;
    bool needUpdateRect = true;
    property->SetWindowType(WindowType::APP_SUB_WINDOW_BASE);
    auto ret = window->SetContentAspectRatio(ratio, isPersistent, needUpdateRect);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_CALLING);
    property->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);

    // Case 2: Invalid session
    window->hostSession_ = nullptr;
    ret = window->SetContentAspectRatio(ratio, isPersistent, needUpdateRect);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_WINDOW);
    window->hostSession_ = mockHostSession;

    // Case 3: Invalid ratio => WM_ERROR_ILLEGAL_PARAM
    ratio = MathHelper::INF;
    ret = window->SetContentAspectRatio(ratio, isPersistent, needUpdateRect);
    EXPECT_EQ(ret, WMError::WM_ERROR_ILLEGAL_PARAM);
    ratio = MathHelper::NAG_INF;
    ret = window->SetContentAspectRatio(ratio, isPersistent, needUpdateRect);
    EXPECT_EQ(ret, WMError::WM_ERROR_ILLEGAL_PARAM);
    ratio = std::numeric_limits<float>::quiet_NaN();
    ret = window->SetContentAspectRatio(ratio, isPersistent, needUpdateRect);
    EXPECT_EQ(ret, WMError::WM_ERROR_ILLEGAL_PARAM);
    ratio = 0.0f;
    ret = window->SetContentAspectRatio(ratio, isPersistent, needUpdateRect);
    EXPECT_EQ(ret, WMError::WM_ERROR_ILLEGAL_PARAM);

    // Case 4: host returns failure => WM_ERROR_ILLEGAL_PARAM
    ratio = 1.5f;
    EXPECT_CALL(*mockHostSession, SetContentAspectRatio(_, _, _))
        .Times(1).WillOnce(Return(WSError::WS_ERROR_IPC_FAILED));
    ret = window->SetContentAspectRatio(ratio, isPersistent, needUpdateRect);
    EXPECT_EQ(ret, WMError::WM_ERROR_ILLEGAL_PARAM);

    // Case 5: host returns success => WM_OK
    EXPECT_CALL(*mockHostSession, SetContentAspectRatio(_, _, _))
        .Times(1).WillOnce(Return(WSError::WS_OK));
    ret = window->SetContentAspectRatio(ratio, isPersistent, needUpdateRect);
    EXPECT_EQ(ret, WMError::WM_OK);

    // Case 6: is compatibility mode => WM_OK
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    compatibleModeProperty->SetIsAdaptToProportionalScale(true);
    property->SetCompatibleModeProperty(compatibleModeProperty);
    ret = window->SetContentAspectRatio(ratio, isPersistent, needUpdateRect);
    EXPECT_EQ(ret, WMError::WM_OK);
}

/**
 * @tc.name: CalculateNewLimitsByLimits
 * @tc.desc: test function: CalculateNewLimitsByLimits
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, CalculateNewLimitsByLimits, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> testImpl = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    WindowLimits customizedLimits = {200, 200, 10, 10, 0.0f, 0.0f, 1.0f, PixelUnit::VP};
    WindowLimits expectLimits;
    WindowLimits newLimits;
    WindowLimits newLimitsVP = WindowLimits::DEFAULT_VP_LIMITS();
    auto display = SingletonContainer::Get<DisplayManager>().GetDisplayById(0);
    ASSERT_NE(nullptr, display);
    auto displayInfo = display->GetDisplayInfo();
    ASSERT_NE(nullptr, displayInfo);
    float vpr = testImpl->GetVirtualPixelRatio(displayInfo);
    float displayPixelRatio = 0.0f;
    testImpl->property_->SetDisplayId(0);
    testImpl->property_->SetConfigWindowLimitsVP(customizedLimits);

    // set system limits
    testImpl->windowSystemConfig_.maxFloatingWindowSize_ = 6240;
    testImpl->windowSystemConfig_.miniWidthOfMainWindow_ = 1;
    testImpl->windowSystemConfig_.miniHeightOfMainWindow_ = 1;
    testImpl->windowSystemConfig_.miniWidthOfSubWindow_ = 1;
    testImpl->windowSystemConfig_.miniHeightOfSubWindow_ = 1;
    testImpl->windowSystemConfig_.miniWidthOfDialogWindow_ = 1;
    testImpl->windowSystemConfig_.miniHeightOfDialogWindow_ = 1;

    // user set flag is false, window type is mian window
    testImpl->userLimitsSet_ = false;
    customizedLimits = {200, 200, 10, 10, 0.0f, 0.0f, 1.0f};
    expectLimits ={200, 200, 10, 10, 0.0f, 0.0f, 1.0f};
    testImpl->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    testImpl->CalculateNewLimitsByLimits(newLimits, newLimitsVP, customizedLimits, vpr, displayPixelRatio);
    EXPECT_EQ(customizedLimits.maxWidth_, expectLimits.maxWidth_);
    EXPECT_EQ(customizedLimits.maxHeight_, expectLimits.maxHeight_);
    EXPECT_EQ(customizedLimits.minWidth_, expectLimits.minWidth_);
    EXPECT_EQ(customizedLimits.minHeight_, expectLimits.minHeight_);

    // user set flag is false, window type is sys window
    testImpl->property_->SetWindowType(WindowType::WINDOW_TYPE_GLOBAL_SEARCH);
    customizedLimits = {200, 200, 10, 10, 0.0f, 0.0f, 1.0f};
    expectLimits ={200, 200, 10, 10, 0.0f, 0.0f, 1.0f};
    testImpl->CalculateNewLimitsByLimits(newLimits, newLimitsVP, customizedLimits, vpr, displayPixelRatio);
    testImpl->CalculateNewLimitsByLimits(newLimits, newLimitsVP, customizedLimits, vpr, displayPixelRatio);
    EXPECT_EQ(customizedLimits.maxWidth_, expectLimits.maxWidth_);
    EXPECT_EQ(customizedLimits.maxHeight_, expectLimits.maxHeight_);
    EXPECT_EQ(customizedLimits.minWidth_, expectLimits.minWidth_);
    EXPECT_EQ(customizedLimits.minHeight_, expectLimits.minHeight_);

    // user set flag is true
    testImpl->userLimitsSet_ = true;
    customizedLimits = {200, 200, 10, 10, 0.0f, 0.0f, 1.0f};
    WindowLimits userLimits = {900, 900, 100, 100, 0.0f, 0.0f, 1.0f};
    testImpl->property_->SetUserWindowLimits(userLimits);
    testImpl->CalculateNewLimitsByLimits(newLimits, newLimitsVP, customizedLimits, vpr, displayPixelRatio);
    EXPECT_EQ(customizedLimits.maxWidth_, userLimits.maxWidth_);
    EXPECT_EQ(customizedLimits.maxHeight_, userLimits.maxHeight_);
    EXPECT_EQ(customizedLimits.minWidth_, userLimits.minWidth_);
    EXPECT_EQ(customizedLimits.minHeight_, userLimits.minHeight_);
}

/**
 * @tc.name: CalculateNewLimitsByLimitsDpi001
 * @tc.desc: dpi force scale enabled, virtualPixelRatio is overridden to windowStartDensity
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, CalculateNewLimitsByLimitsDpi001, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> testImpl = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    WindowLimits customizedLimits = {200, 200, 10, 10, 0.0f, 0.0f, 1.0f, PixelUnit::VP};
    WindowLimits newLimits;
    WindowLimits newLimitsVP = WindowLimits::DEFAULT_VP_LIMITS();
    auto display = SingletonContainer::Get<DisplayManager>().GetDisplayById(0);
    ASSERT_NE(nullptr, display);
    auto displayInfo = display->GetDisplayInfo();
    ASSERT_NE(nullptr, displayInfo);
    float vpr = testImpl->GetVirtualPixelRatio(displayInfo);
    float displayPixelRatio = 0.0f;
    testImpl->property_->SetDisplayId(0);
    testImpl->property_->SetConfigWindowLimitsVP(customizedLimits);
    testImpl->isDpiForceScale_ = true;
    testImpl->windowStartDensity_ = 4.0f;
    testImpl->userLimitsSet_ = false;
 
    testImpl->CalculateNewLimitsByLimits(newLimits, newLimitsVP, customizedLimits, vpr, displayPixelRatio);
    // The effective virtualPixelRatio is overridden to windowStartDensity (4.0).
    EXPECT_FLOAT_EQ(vpr, 4.0f);
}
 
/**
 * @tc.name: CalculateNewLimitsByLimitsDpi002
 * @tc.desc: dpi force scale disabled, virtualPixelRatio keeps the display density
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, CalculateNewLimitsByLimitsDpi002, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    sptr<WindowSceneSessionImpl> testImpl = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    WindowLimits customizedLimits = {200, 200, 10, 10, 0.0f, 0.0f, 1.0f, PixelUnit::VP};
    WindowLimits newLimits;
    WindowLimits newLimitsVP = WindowLimits::DEFAULT_VP_LIMITS();
    auto display = SingletonContainer::Get<DisplayManager>().GetDisplayById(0);
    ASSERT_NE(nullptr, display);
    auto displayInfo = display->GetDisplayInfo();
    ASSERT_NE(nullptr, displayInfo);
    float vpr = testImpl->GetVirtualPixelRatio(displayInfo);
    float displayPixelRatio = 0.0f;
    testImpl->property_->SetDisplayId(0);
    testImpl->property_->SetConfigWindowLimitsVP(customizedLimits);
    testImpl->isDpiForceScale_ = false;
    testImpl->windowStartDensity_ = 4.0f;
    testImpl->userLimitsSet_ = false;
 
    testImpl->CalculateNewLimitsByLimits(newLimits, newLimitsVP, customizedLimits, vpr, displayPixelRatio);
    // The effective virtualPixelRatio keeps the display density (not windowStartDensity).
    EXPECT_FLOAT_EQ(vpr, displayInfo->GetVirtualPixelRatio());
}

/**
 * @tc.name: SetDefaultDensityEnabled_forCompatMode
 * @tc.desc: SetDefaultDensityEnabled
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetDefaultDensityEnabled_forCompatMode, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetDefaultDensityEnabled_forCompatMode");
    option->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->defaultDensityEnabledStageConfig_.store(false);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->property_->SetPersistentId(1);
    window->hostSession_ = session;
    window->state_ = WindowState::STATE_SHOWN;
    EXPECT_EQ(WMError::WM_OK, window->SetDefaultDensityEnabled(true));
    EXPECT_TRUE(window->IsStageDefaultDensityEnabled());
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    compatibleModeProperty->SetIsAdaptToSimulationScale(true);
    window->property_->SetCompatibleModeProperty(compatibleModeProperty);
    EXPECT_EQ(window->IsAdaptToSimulationScale(), true);
    window->defaultDensityEnabledStageConfig_.store(false);
    EXPECT_EQ(WMError::WM_OK, window->SetDefaultDensityEnabled(true));
    EXPECT_FALSE(window->IsStageDefaultDensityEnabled());
}

/**
 * @tc.name: NotifySubWindowAfterParentWindowSizeChange
 * @tc.desc: NotifySubWindowAfterParentWindowSizeChange
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, NotifySubWindowAfterParentWindowSizeChange, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("NotifySubWindowAfterParentWindowSizeChange");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    Rect rect = {1, 2, 3, 4};
    WSError result = window->NotifySubWindowAfterParentWindowSizeChange(rect);
    EXPECT_EQ(result, WSError::WS_OK);
}

/**
 * @tc.name: NotifySubWindowAfterParentWindowStatusChange
 * @tc.desc: NotifySubWindowAfterParentWindowStatusChange
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, NotifySubWindowAfterParentWindowStatusChange, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("NotifySubWindowAfterParentWindowSizeChange");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    WindowMode mode = WindowMode::WINDOW_MODE_FULLSCREEN;
    MaximizeMode maximizeMode = MaximizeMode::MODE_AVOID_SYSTEM_BAR;
    WSError result = window->NotifySubWindowAfterParentWindowStatusChange(mode, maximizeMode, true);
    EXPECT_EQ(result, WSError::WS_OK);
}

/**
 * @tc.name: ShouldSkipSupportWindowModeCheck01
 * @tc.desc: ShouldSkipSupportWindowModeCheck01
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, ShouldSkipSupportWindowModeCheck01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("ShouldSkipSupportWindowModeCheck");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    uint32_t windowModeSupportType = WindowModeSupport::WINDOW_MODE_SUPPORT_SPLIT_PRIMARY;
    bool result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_FLOATING);
    EXPECT_EQ(result, true);
}

/**
 * @tc.name: ShouldSkipSupportWindowModeCheck02
 * @tc.desc: ShouldSkipSupportWindowModeCheck02
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, ShouldSkipSupportWindowModeCheck02, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("ShouldSkipSupportWindowModeCheck");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    window->windowSystemConfig_.freeMultiWindowEnable_ = false;
    window->windowSystemConfig_.freeMultiWindowSupport_ = false;
    uint32_t windowModeSupportType = WindowModeSupport::WINDOW_MODE_SUPPORT_SPLIT_PRIMARY;
    bool result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_FLOATING);
    EXPECT_EQ(result, true);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_PRIMARY);
    EXPECT_EQ(result, true);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_SECONDARY);
    EXPECT_EQ(result, true);

    windowModeSupportType = WindowModeSupport::WINDOW_MODE_SUPPORT_SPLIT_SECONDARY;
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_FLOATING);
    EXPECT_EQ(result, true);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_PRIMARY);
    EXPECT_EQ(result, true);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_SECONDARY);
    EXPECT_EQ(result, true);

    windowModeSupportType = WindowModeSupport::WINDOW_MODE_SUPPORT_FLOATING;
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_FLOATING);
    EXPECT_EQ(result, true);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_PRIMARY);
    EXPECT_EQ(result, true);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_SECONDARY);
    EXPECT_EQ(result, true);
}

/**
 * @tc.name: ShouldSkipSupportWindowModeCheck03
 * @tc.desc: ShouldSkipSupportWindowModeCheck03
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, ShouldSkipSupportWindowModeCheck03, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("ShouldSkipSupportWindowModeCheck");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->windowSystemConfig_.freeMultiWindowEnable_ = false;
    window->windowSystemConfig_.freeMultiWindowSupport_ = false;
    uint32_t windowModeSupportType = WindowModeSupport::WINDOW_MODE_SUPPORT_SPLIT_PRIMARY;
    bool result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_FLOATING);
    EXPECT_EQ(result, true);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_PRIMARY);
    EXPECT_EQ(result, true);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_SECONDARY);
    EXPECT_EQ(result, true);

    windowModeSupportType = WindowModeSupport::WINDOW_MODE_SUPPORT_SPLIT_SECONDARY;
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_FLOATING);
    EXPECT_EQ(result, true);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_PRIMARY);
    EXPECT_EQ(result, true);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_SECONDARY);
    EXPECT_EQ(result, true);

    windowModeSupportType = WindowModeSupport::WINDOW_MODE_SUPPORT_FLOATING;
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_FLOATING);
    EXPECT_EQ(result, true);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_PRIMARY);
    EXPECT_EQ(result, true);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_SECONDARY);
    EXPECT_EQ(result, true);
}

/**
 * @tc.name: ShouldSkipSupportWindowModeCheck04
 * @tc.desc: ShouldSkipSupportWindowModeCheck04
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, ShouldSkipSupportWindowModeCheck04, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("ShouldSkipSupportWindowModeCheck");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    sptr<CompatibleModeProperty> property = sptr<CompatibleModeProperty>::MakeSptr();
    property->isAdaptToDragScale_ = false;
    window->property_->compatibleModeProperty_ = property;
    uint32_t windowModeSupportType = WindowModeSupport::WINDOW_MODE_SUPPORT_FULLSCREEN;
    bool result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_FLOATING);
    EXPECT_EQ(result, false);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_PRIMARY);
    EXPECT_EQ(result, false);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_SECONDARY);
    EXPECT_EQ(result, false);

    windowModeSupportType = WindowModeSupport::WINDOW_MODE_SUPPORT_FLOATING;
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_FULLSCREEN);
    EXPECT_EQ(result, false);

    property->isAdaptToDragScale_ = true;
    window->property_->compatibleModeProperty_ = property;
    windowModeSupportType = WindowModeSupport::WINDOW_MODE_SUPPORT_FULLSCREEN;
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_FLOATING);
    EXPECT_EQ(result, true);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_PRIMARY);
    EXPECT_EQ(result, false);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_SECONDARY);
    EXPECT_EQ(result, false);

    windowModeSupportType = WindowModeSupport::WINDOW_MODE_SUPPORT_FLOATING;
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_FULLSCREEN);
    EXPECT_EQ(result, true);
}

/**
 * @tc.name: ShouldSkipSupportWindowModeCheck05
 * @tc.desc: ShouldSkipSupportWindowModeCheck05
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, ShouldSkipSupportWindowModeCheck05, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("ShouldSkipSupportWindowModeCheck");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    sptr<CompatibleModeProperty> property = sptr<CompatibleModeProperty>::MakeSptr();
    property->isAdaptToDragScale_ = false;
    window->property_->compatibleModeProperty_ = property;
    uint32_t windowModeSupportType = WindowModeSupport::WINDOW_MODE_SUPPORT_FULLSCREEN;

    window->windowSystemConfig_.freeMultiWindowEnable_ = false;
    window->windowSystemConfig_.freeMultiWindowSupport_ = false;
    bool result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_FULLSCREEN);
    EXPECT_EQ(result, true);

    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_FULLSCREEN);
    EXPECT_EQ(result, false);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_FLOATING);
    EXPECT_EQ(result, false);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_PRIMARY);
    EXPECT_EQ(result, false);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_SECONDARY);
    EXPECT_EQ(result, false);
}

/**
 * @tc.name: ShouldSkipSupportWindowModeCheck06
 * @tc.desc: ShouldSkipSupportWindowModeCheck06
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, ShouldSkipSupportWindowModeCheck06, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("ShouldSkipSupportWindowModeCheck");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    sptr<CompatibleModeProperty> property = sptr<CompatibleModeProperty>::MakeSptr();
    property->isAdaptToDragScale_ = false;
    window->property_->compatibleModeProperty_ = property;
    uint32_t windowModeSupportType = WindowModeSupport::WINDOW_MODE_SUPPORT_FULLSCREEN;

    window->windowSystemConfig_.freeMultiWindowEnable_ = false;
    window->windowSystemConfig_.freeMultiWindowSupport_ = false;
    bool result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_FULLSCREEN);
    EXPECT_EQ(result, false);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_FLOATING);
    EXPECT_EQ(result, false);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_PRIMARY);
    EXPECT_EQ(result, false);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_SECONDARY);
    EXPECT_EQ(result, false);

    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_FULLSCREEN);
    EXPECT_EQ(result, false);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_FLOATING);
    EXPECT_EQ(result, false);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_PRIMARY);
    EXPECT_EQ(result, false);
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT_SECONDARY);
    EXPECT_EQ(result, false);
}

/**
 * @tc.name: ShouldSkipSupportWindowModeCheck07
 * @tc.desc: Verify WINDOW_MODE_SPLIT and WINDOW_MODE_SUPPORT_SPLIT are handled correctly
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, ShouldSkipSupportWindowModeCheck07, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("ShouldSkipSupportWindowModeCheck07");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;

    // WINDOW_MODE_SUPPORT_SPLIT with FLOATING mode: should skip (has split support but no fullscreen)
    uint32_t windowModeSupportType = WindowModeSupport::WINDOW_MODE_SUPPORT_SPLIT;
    bool result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_FLOATING);
    EXPECT_EQ(result, true);

    // WINDOW_MODE_SUPPORT_SPLIT with SPLIT mode itself
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT);
    EXPECT_EQ(result, false);
}

/**
 * @tc.name: ShouldSkipSupportWindowModeCheck08
 * @tc.desc: Verify WINDOW_MODE_SPLIT mode on phone/pad without free multi window
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, ShouldSkipSupportWindowModeCheck08, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("ShouldSkipSupportWindowModeCheck08");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    window->windowSystemConfig_.freeMultiWindowEnable_ = false;
    window->windowSystemConfig_.freeMultiWindowSupport_ = false;

    uint32_t windowModeSupportType = WindowModeSupport::WINDOW_MODE_SUPPORT_SPLIT_PRIMARY;
    // WINDOW_MODE_SPLIT is a split mode — should skip on phone without free multi window
    bool result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT);
    EXPECT_EQ(result, true);

    // FLOATING mode with split support on phone — should also skip
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_FLOATING);
    EXPECT_EQ(result, true);
}

/**
 * @tc.name: ShouldSkipSupportWindowModeCheck09
 * @tc.desc: Verify WINDOW_MODE_SUPPORT_SPLIT combined with other support types
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, ShouldSkipSupportWindowModeCheck09, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("ShouldSkipSupportWindowModeCheck09");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;

    // SPLIT + FULLSCREEN both supported — FLOATING should NOT skip (has fullscreen)
    uint32_t windowModeSupportType =
        WindowModeSupport::WINDOW_MODE_SUPPORT_SPLIT | WindowModeSupport::WINDOW_MODE_SUPPORT_FULLSCREEN;
    bool result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_FLOATING);
    EXPECT_EQ(result, false);

    // SPLIT mode with SPLIT + FULLSCREEN support
    result = window->ShouldSkipSupportWindowModeCheck(windowModeSupportType, WindowMode::WINDOW_MODE_SPLIT);
    EXPECT_EQ(result, false);
}

/**
 * @tc.name: SetForceSplitConfigEnable01
 * @tc.desc: Test SetForceSplitConfigEnable when window type is not main window
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetForceSplitConfigEnable01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetForceSplitConfigEnable01");
    option->SetWindowType(WindowType::WINDOW_TYPE_FLOAT);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    ASSERT_NE(window, nullptr);
    
    // Should return early when window type is not main window
    window->SetForceSplitConfigEnable(true);
    // No crash means the function returned early as expected
}

/**
 * @tc.name: SetForceSplitConfigEnable02
 * @tc.desc: Test SetForceSplitConfigEnable when uiContent is null
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetForceSplitConfigEnable02, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetForceSplitConfigEnable02");
    option->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    ASSERT_NE(window, nullptr);
    
    // uiContent should be null by default
    window->SetForceSplitConfigEnable(true);
    // No crash means the function handled null uiContent correctly
}

/**
 * @tc.name: SetForceSplitEnable01
 * @tc.desc: Test SetForceSplitEnable when window type is not main window
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetForceSplitEnable01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetForceSplitEnable01");
    option->SetWindowType(WindowType::WINDOW_TYPE_FLOAT);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    ASSERT_NE(window, nullptr);

    auto ret = window->SetForceSplitEnable(true, false, SelectMode::WIDE_MODE);
    ASSERT_EQ(ret, WSError::WS_DO_NOTHING);
}

/**
 * @tc.name: SetForceSplitEnable02
 * @tc.desc: Test SetForceSplitEnable with main window and valid property
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SetForceSplitEnable02, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetForceSplitEnable02");
    option->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    ASSERT_NE(window, nullptr);

    auto ret = window->SetForceSplitEnable(true, true, SelectMode::SQUARE_MODE);
    ASSERT_EQ(ret, WSError::WS_OK);
    ASSERT_EQ(window->GetProperty()->GetForceSplitEnable(), true);
    ASSERT_EQ(window->GetProperty()->GetSelectMode(), SelectMode::SQUARE_MODE);

    ret = window->SetForceSplitEnable(false, false, SelectMode::WIDE_MODE);
    ASSERT_EQ(ret, WSError::WS_OK);
    ASSERT_EQ(window->GetProperty()->GetForceSplitEnable(), false);
    ASSERT_EQ(window->GetProperty()->GetSelectMode(), SelectMode::WIDE_MODE);
}

/**
 * @tc.name: SendCombinedCompatibleConfigToArkUI
 * @tc.desc: Test SendCombinedCompatibleConfigToArkUI
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, SendCombinedCompatibleConfigToArkUI, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SendCombinedCompatibleConfigToArkUI");
    option->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    ASSERT_NE(window, nullptr);
    WindowType winType = window->GetType();
    EXPECT_TRUE(WindowHelper::IsMainWindow(winType));
    std::shared_ptr<Ace::UIContent> uiContent = window->GetUIContentSharedPtr();
    EXPECT_EQ(uiContent, nullptr);

    EXPECT_FALSE(WindowSceneSessionImpl::hasSentCombinedCompatibleConfig_);
    
    // Test with empty config (should return early)
    WindowSceneSessionImpl::hasSentCombinedCompatibleConfig_ = false;
    window->property_->SetCombinedCompatibleConfig({});
    window->SendCombinedCompatibleConfigToArkUI();
    EXPECT_FALSE(WindowSceneSessionImpl::hasSentCombinedCompatibleConfig_);
    
    // Test with config had been sent (should return early)
    WindowSceneSessionImpl::hasSentCombinedCompatibleConfig_ = true;
    window->property_->SetCombinedCompatibleConfig({"logicalDeviceConfig", "arkUIAndWebConfig"});
    window->SendCombinedCompatibleConfigToArkUI();
    EXPECT_TRUE(WindowSceneSessionImpl::hasSentCombinedCompatibleConfig_);
    
    // Test with logicalDeviceConfig is ""
    WindowSceneSessionImpl::hasSentCombinedCompatibleConfig_ = false;
    window->property_->SetCombinedCompatibleConfig({"", "arkUIAndWebConfig"});
    window->SendCombinedCompatibleConfigToArkUI();
    EXPECT_TRUE(WindowSceneSessionImpl::hasSentCombinedCompatibleConfig_);
    
    // Test with logicalDeviceConfig is "{}"
    WindowSceneSessionImpl::hasSentCombinedCompatibleConfig_ = false;
    window->property_->SetCombinedCompatibleConfig({"{}", "arkUIAndWebConfig"});
    window->SendCombinedCompatibleConfigToArkUI();
    EXPECT_TRUE(WindowSceneSessionImpl::hasSentCombinedCompatibleConfig_);

    // Test with logicalDeviceConfig is normal config
    WindowSceneSessionImpl::hasSentCombinedCompatibleConfig_ = false;
    window->property_->SetCombinedCompatibleConfig({"{aaa: bbb}", "arkUIAndWebConfig"});
    window->SendCombinedCompatibleConfigToArkUI();
    EXPECT_TRUE(WindowSceneSessionImpl::hasSentCombinedCompatibleConfig_);
}

/**
 * @tc.name: CheckWindowCanInHoverState
 * @tc.desc: Test CheckWindowCanInHoverState
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, CheckWindowCanInHoverState, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CheckWindowCanInHoverState");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    ASSERT_NE(window, nullptr);
    ASSERT_NE(window->property_, nullptr);

    window->property_->SetDisplayId(DISPLAY_ID_INVALID);
    Rect windowRect = { 0, 0, 100, 100 };
    bool result = window->CheckWindowCanInHoverState(windowRect);
    EXPECT_EQ(result, false);

    window->property_->SetDisplayId(0);
    result = window->CheckWindowCanInHoverState(windowRect);
    EXPECT_EQ(result, false);

    window->property_->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    result = window->CheckWindowCanInHoverState(windowRect);
    EXPECT_EQ(result, false);

    Transform transform;
    transform.scaleX_ = 2.0f;
    transform.scaleY_ = 2.0f;
    window->property_->SetTransform(transform);
    result = window->CheckWindowCanInHoverState(windowRect);
    EXPECT_EQ(result, false);

    result = window->CheckCreaseRegionCanInHoverState(windowRect);
    EXPECT_EQ(result, false);
}

/**
 * @tc.name: UpdateScreenSupportMultiWindow01
 * @tc.desc: Test UpdateScreenSupportMultiWindow with invalid window
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, UpdateScreenSupportMultiWindow01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    ASSERT_NE(nullptr, window);
 
    std::set<ScreenId> screenSet = {0, 1};
    auto result = window->UpdateScreenSupportMultiWindow(screenSet);
    EXPECT_EQ(result, WSError::WS_ERROR_INVALID_WINDOW);
}
 
/**
 * @tc.name: UpdateScreenSupportMultiWindow02
 * @tc.desc: Test UpdateScreenSupportMultiWindow with valid window updates config
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplTest5, UpdateScreenSupportMultiWindow02, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    ASSERT_NE(nullptr, window);
 
    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = {"TestBundle", "TestModule", "TestAbility"};
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->property_->SetWindowName("UpdateScreenSupportMultiWindow02");
 
    std::set<ScreenId> screenSet = {0, 1, 2};
    auto result = window->UpdateScreenSupportMultiWindow(screenSet);
    EXPECT_EQ(result, WSError::WS_OK);
    EXPECT_EQ(window->windowSystemConfig_.supportMultiWindowScreenSet_.size(), 3u);
    EXPECT_EQ(window->windowSystemConfig_.supportMultiWindowScreenSet_.count(0), 1u);
    EXPECT_EQ(window->windowSystemConfig_.supportMultiWindowScreenSet_.count(1), 1u);
    EXPECT_EQ(window->windowSystemConfig_.supportMultiWindowScreenSet_.count(2), 1u);
}
}
} // namespace Rosen
} // namespace OHOS