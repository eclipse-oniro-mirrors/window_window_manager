/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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
#include <atomic>
#include <chrono>
#include <thread>
#include <pointer_event.h>
#include "proxy/include/window_info.h"

#include "common/include/session_permission.h"
#include "display_manager.h"
#include "input_event.h"
#include "key_event.h"

#include "mock/mock_session_stage.h"
#include "mock/mock_scene_session.h"
#include "mock_vsync_station.h"
#include "pointer_event.h"

#include "screen_manager.h"
#include "session/host/include/sub_session.h"
#include "session/host/include/main_session.h"
#include "session/host/include/scene_session.h"
#include "session/host/include/system_session.h"
#include "session/screen/include/screen_session.h"
#include "screen_session_manager_client/include/screen_session_manager_client.h"
#include "wm_common.h"
#include "window_helper.h"
#include "ui/rs_surface_node.h"
#include "transaction/rs_transaction.h"

using namespace testing;
using namespace testing::ext;
namespace OHOS {
namespace Rosen {
namespace {
    std::string g_errLog;
    void MyLogCallback(const LogType type, const LogLevel level, const unsigned int domain, const char *tag,
        const char *msg)
    {
        g_errLog = msg;
    }
}
class GetKeyboardGravitySceneSession : public SceneSession {
public:
    GetKeyboardGravitySceneSession(const SessionInfo& info, const sptr<SpecificSessionCallback>& specificCallback)
        : SceneSession(info, specificCallback)
    {
    }

    SessionGravity GetKeyboardGravity() const override
    {
        return SessionGravity::SESSION_GRAVITY_FLOAT;
    }
};

class SceneSessionTest5 : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;
private:
    RSSurfaceNode::SharedPtr CreateRSSurfaceNode();
};

void SceneSessionTest5::SetUpTestCase() {}

void SceneSessionTest5::TearDownTestCase() {}

void SceneSessionTest5::SetUp() {}

void SceneSessionTest5::TearDown() {}

RSSurfaceNode::SharedPtr SceneSessionTest5::CreateRSSurfaceNode()
{
    struct RSSurfaceNodeConfig rsSurfaceNodeConfig;
    rsSurfaceNodeConfig.SurfaceNodeName = "WindowSessionTestSurfaceNode";
    auto surfaceNode = RSSurfaceNode::Create(rsSurfaceNodeConfig);
    return surfaceNode;
}

namespace {

/**
 * @tc.name: GetSystemAvoidArea
 * @tc.desc: GetSystemAvoidArea function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, GetSystemAvoidArea, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetSystemAvoidArea";
    info.bundleName_ = "GetSystemAvoidArea";

    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    WSRect rect;
    AvoidArea avoidArea;
    session->property_->SetWindowFlags(0);
    session->property_->SetWindowMode(WindowMode::WINDOW_MODE_UNDEFINED);
    session->GetSystemAvoidArea(rect, avoidArea);
    ASSERT_NE(session->GetSessionProperty(), nullptr);
    EXPECT_EQ(WindowMode::WINDOW_MODE_UNDEFINED, session->GetSessionProperty()->GetWindowMode());

    session->property_->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    info.windowType_ = static_cast<uint32_t>(WindowType::APP_MAIN_WINDOW_END);
    session->GetSystemAvoidArea(rect, avoidArea);

    info.windowType_ = static_cast<uint32_t>(WindowType::APP_MAIN_WINDOW_BASE);
    SystemSessionConfig systemConfig;
    systemConfig.windowUIType_ = WindowUIType::PC_WINDOW;
    session->SetSystemConfig(systemConfig);
    sptr<SceneSession::SpecificSessionCallback> specificCallback =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    session->specificCallback_ = specificCallback;
    session->specificCallback_->onGetSceneSessionVectorByTypeAndDisplayId_ = nullptr;
    session->GetSystemAvoidArea(rect, avoidArea);

    systemConfig.windowUIType_ = WindowUIType::PHONE_WINDOW;
    GetSceneSessionVectorByTypeAndDisplayIdCallback func = [&session](WindowType type, uint64_t displayId) {
        std::vector<sptr<SceneSession>> vSession;
        vSession.push_back(session);
        return vSession;
    };
    session->property_->SetDisplayId(2024);
    sptr<ScreenSession> screenSession = sptr<ScreenSession>::MakeSptr();
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.insert(std::make_pair(2024, screenSession));
    session->specificCallback_->onGetSceneSessionVectorByTypeAndDisplayId_ = func;
    session->GetSystemAvoidArea(rect, avoidArea);
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
}

/**
 * @tc.name: HookAvoidAreaInCompatibleMode
 * @tc.desc: HookAvoidAreaInCompatibleMode function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HookAvoidAreaInCompatibleMode, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HookAvoidAreaInCompatibleMode";
    info.bundleName_ = "HookAvoidAreaInCompatibleMode";

    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    WSRect rect = { 800, 100, 1000, 1000 };
    AvoidArea avoidArea;
    avoidArea.topRect_ = { -1, -1, -1, -1 };
    avoidArea.bottomRect_ = { -1, -1, -1, -1 };
    Rect invalidRect = { -1, -1, -1, -1 };
    // hook Func only support compatibleMode
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    compatibleModeProperty->SetIsAdaptToImmersive(false);
    session->property_->SetCompatibleModeProperty(compatibleModeProperty);
    session->property_->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    session->HookAvoidAreaInCompatibleMode(rect, AvoidAreaType::TYPE_SYSTEM, avoidArea);
    EXPECT_TRUE(avoidArea.topRect_ == invalidRect);

    // test top system avoidArea in floating
    session->property_->GetCompatibleModeProperty()->SetIsAdaptToImmersive(true);
    session->property_->SetCompatibleModeProperty(compatibleModeProperty);
    session->HookAvoidAreaInCompatibleMode(rect, AvoidAreaType::TYPE_SYSTEM, avoidArea);
    auto vpr = 1.9f;
    Rect targetRect = { 0, 0, rect.width_, 40 * vpr };
    EXPECT_TRUE(avoidArea.topRect_ == targetRect);

    // test buttom aiBar avoidArea in floating
    session->HookAvoidAreaInCompatibleMode(rect, AvoidAreaType::TYPE_NAVIGATION_INDICATOR, avoidArea);
    targetRect = { 0, rect.height_ - 28 * vpr, rect.width_, 28 * vpr };
    EXPECT_TRUE(avoidArea.bottomRect_ == targetRect);

    // test top system avoidArea in full screen
    session->property_->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    session->HookAvoidAreaInCompatibleMode(rect, AvoidAreaType::TYPE_SYSTEM, avoidArea);
    targetRect = { 0, 0, rect.width_, 40 * vpr };
    EXPECT_TRUE(avoidArea.topRect_ == targetRect);

    // test buttom aiBar avoidArea in full screen
    session->HookAvoidAreaInCompatibleMode(rect, AvoidAreaType::TYPE_NAVIGATION_INDICATOR, avoidArea);
    targetRect = { 0, rect.height_ - 28 * vpr, rect.width_, 28 * vpr };
    EXPECT_TRUE(avoidArea.bottomRect_ == targetRect);
}

/**
 * @tc.name: GetSystemAvoidArea01
 * @tc.desc: GetSystemAvoidArea01 function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, GetSystemAvoidArea01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetSystemAvoidArea01";
    info.bundleName_ = "GetSystemAvoidArea01";

    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    WSRect rect;
    AvoidArea avoidArea;
    session->property_->SetWindowFlags(0);

    info.windowType_ = static_cast<uint32_t>(WindowType::APP_MAIN_WINDOW_BASE);
    SystemSessionConfig systemConfig;

    session->SetSystemConfig(systemConfig);
    sptr<SceneSession::SpecificSessionCallback> specificCallback =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    session->specificCallback_ = specificCallback;

    systemConfig.windowUIType_ = WindowUIType::PHONE_WINDOW;
    GetSceneSessionVectorByTypeAndDisplayIdCallback func = [&session](WindowType type, uint64_t displayId) {
        std::vector<sptr<SceneSession>> vSession;
        vSession.push_back(session);
        return vSession;
    };
    session->property_->SetDisplayId(2024);
    sptr<ScreenSession> screenSession = sptr<ScreenSession>::MakeSptr();
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.insert(std::make_pair(2024, screenSession));
    session->specificCallback_->onGetSceneSessionVectorByTypeAndDisplayId_ = func;
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();

    session->property_->SetDisplayId(1024);
    session->Session::SetFloatingScale(0.0f);

    session->Session::SetFloatingScale(0.5f);
    EXPECT_EQ(0.5f, session->Session::GetFloatingScale());
    session->property_->SetWindowMode(WindowMode::WINDOW_MODE_SPLIT_PRIMARY);
    session->GetSystemAvoidArea(rect, avoidArea);
    session->property_->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    session->GetSystemAvoidArea(rect, avoidArea);
    rect.height_ = 3;
    rect.width_ = 4;
    session->GetSystemAvoidArea(rect, avoidArea);

    session->isVisible_ = true;
    session->property_->SetWindowMode(WindowMode::WINDOW_MODE_UNDEFINED);
    session->GetSystemAvoidArea(rect, avoidArea);
}

/**
 * @tc.name: NotifyOutsideDownEvent
 * @tc.desc: NotifyOutsideDownEvent function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, NotifyOutsideDownEvent, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "NotifyOutsideDownEvent";
    info.bundleName_ = "NotifyOutsideDownEvent";
    info.windowInputType_ = static_cast<uint32_t>(MMI::WindowInputType::NORMAL);

    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    pointerEvent->SetPointerAction(2);
    pointerEvent->RemoveAllPointerItems();
    session->NotifyOutsideDownEvent(pointerEvent);
    pointerEvent->SetPointerAction(8);
    MMI::PointerEvent::PointerItem pointerItem;
    pointerItem.SetPointerId(2024);
    pointerEvent->AddPointerItem(pointerItem);
    pointerEvent->SetPointerId(2024);
    session->NotifyOutsideDownEvent(pointerEvent);
    sptr<SceneSession::SpecificSessionCallback> specificCallback =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    session->specificCallback_ = specificCallback;
    session->specificCallback_->onOutsideDownEvent_ = nullptr;
    session->NotifyOutsideDownEvent(pointerEvent);
    OnOutsideDownEvent func = [](int32_t x, int32_t y) { return; };
    session->specificCallback_->onOutsideDownEvent_ = func;
    session->NotifyOutsideDownEvent(pointerEvent);
    auto res = pointerEvent->GetPointerItem(2024, pointerItem);
    EXPECT_EQ(true, res);

    pointerEvent->SetPointerAction(5);
    session->NotifyOutsideDownEvent(pointerEvent);
    pointerEvent->RemoveAllPointerItems();

    info.windowInputType_ = static_cast<uint32_t>(MMI::WindowInputType::TRANSMIT_ALL);
    sptr<SceneSession> session1 = sptr<SceneSession>::MakeSptr(info, nullptr);
    session1->NotifyOutsideDownEvent(pointerEvent);

    info.bundleName_ = "NormalApp";
    info.windowInputType_ = static_cast<uint32_t>(MMI::WindowInputType::NORMAL);
    sptr<SceneSession> session2 = sptr<SceneSession>::MakeSptr(info, nullptr);
    session2->specificCallback_ = sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    session2->specificCallback_->onSessionTouchOutside_ = [](int32_t id, DisplayId displayId) {};
    pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_DOWN);
    session2->NotifyOutsideDownEvent(pointerEvent);

    session2->specificCallback_->onSessionTouchOutside_ = nullptr;
    session2->NotifyOutsideDownEvent(pointerEvent);

    session2->specificCallback_->onSessionTouchOutside_ = [](int32_t id, DisplayId displayId) {};
    session2->sessionInfo_.bundleName_ = "SCBGestureBack";
    session2->NotifyOutsideDownEvent(pointerEvent);

    session2->specificCallback_->onSessionTouchOutside_ = nullptr;
    session2->NotifyOutsideDownEvent(pointerEvent);
}

/**
 * @tc.name: TransferPointerEventInnerTest
 * @tc.desc: TransferPointerEventInner function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, TransferPointerEventInner, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "TransferPointerEventInner";
    info.bundleName_ = "TransferPointerEventInner";

    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();

    info.isSystem_ = false;
    pointerEvent->SetPointerAction(9);

    sptr<SceneSession::SpecificSessionCallback> specificCallback =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    session->specificCallback_ = specificCallback;
    session->specificCallback_->onSessionTouchOutside_ = nullptr;
    EXPECT_EQ(WSError::WS_ERROR_INVALID_SESSION, session->TransferPointerEventInner(pointerEvent, false));

    NotifySessionTouchOutsideCallback func = [](int32_t persistentId, DisplayId displayId) { return; };
    session->specificCallback_->onSessionTouchOutside_ = func;
    EXPECT_EQ(WSError::WS_ERROR_INVALID_SESSION, session->TransferPointerEventInner(pointerEvent, false));
    pointerEvent->SetPointerAction(2);
    EXPECT_EQ(WSError::WS_ERROR_INVALID_SESSION, session->TransferPointerEventInner(pointerEvent, false));
}

/**
 * @tc.name: TransferPointerEventInnerTest001
 * @tc.desc: TransferPointerEventInner function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, TransferPointerEventInnerTest001, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "TransferPointerEventInnerTest001";
    info.bundleName_ = "TransferPointerEventInnerTest001";
    info.windowType_ = static_cast<uint32_t>(WindowType::APP_MAIN_WINDOW_BASE);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    session->property_->SetWindowMode(WindowMode::WINDOW_MODE_SPLIT_PRIMARY);
    session->property_->SetMaximizeMode(MaximizeMode::MODE_RECOVER);
    session->ClearDialogVector();
    session->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(session));
    SystemSessionConfig systemConfig;
    systemConfig.isSystemDecorEnable_ = false;
    systemConfig.decorWindowModeSupportType_ = 2;
    session->SetSystemConfig(systemConfig);
    EXPECT_EQ(WSError::WS_ERROR_INVALID_SESSION, session->TransferPointerEventInner(pointerEvent, false));

    session->BindDialogToParentSession(session);
    session->SetSessionState(SessionState::STATE_ACTIVE);
    pointerEvent->SetPointerAction(5);
    session->property_->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    session->property_->SetDragEnabled(false);
    systemConfig.isSystemDecorEnable_ = true;

    session->moveDragController_->isStartDrag_ = false;
    EXPECT_EQ(WSError::WS_ERROR_NULLPTR, session->TransferPointerEventInner(pointerEvent, false));

    pointerEvent->SetPointerAction(2);
    EXPECT_EQ(WSError::WS_OK, session->TransferPointerEventInner(pointerEvent, false));

    session->property_->SetWindowType(WindowType::APP_SUB_WINDOW_BASE);
    session->property_->SetDecorEnable(false);
    EXPECT_EQ(WSError::WS_OK, session->TransferPointerEventInner(pointerEvent, false));

    pointerEvent->SetPointerAction(5);
    session->property_->SetDragEnabled(true);
    systemConfig.windowUIType_ = WindowUIType::PHONE_WINDOW;
    systemConfig.freeMultiWindowSupport_ = false;
    session->moveDragController_->isStartDrag_ = true;
    EXPECT_EQ(WSError::WS_ERROR_NULLPTR, session->TransferPointerEventInner(pointerEvent, false));

    systemConfig.windowUIType_ = WindowUIType::PC_WINDOW;
    EXPECT_EQ(WSError::WS_ERROR_NULLPTR, session->TransferPointerEventInner(pointerEvent, false));
    session->ClearDialogVector();
}

/**
 * @tc.name: SetSurfaceBounds01
 * @tc.desc: SetSurfaceBounds function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetSurfaceBounds01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetSurfaceBounds01";
    info.bundleName_ = "SetSurfaceBounds01";
    info.windowType_ = static_cast<uint32_t>(WindowType::WINDOW_TYPE_FLOAT);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    session->surfaceNode_ = nullptr;
    WSRect preRect = { 20, 20, 800, 800 };
    WSRect rect = { 30, 30, 900, 900 };
    session->SetGetRsCmdBlockingCountFunc([] {
        return 1;
    });
    session->SetSessionRect(preRect);
    session->SetSurfaceBounds(rect, false);
    session->SetGetRsCmdBlockingCountFunc([] {
        return 0;
    });
    session->SetSurfaceNode(surfaceNode);
    session->SetSurfaceBounds(rect, false, false);
    EXPECT_EQ(preRect, session->GetSessionRect());
}

/**
 * @tc.name: OnLayoutFullScreenChange
 * @tc.desc: OnLayoutFullScreenChange function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, OnLayoutFullScreenChange, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "OnLayoutFullScreenChange";
    info.bundleName_ = "OnLayoutFullScreenChange";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    NotifyLayoutFullScreenChangeFunc func = [](bool isLayoutFullScreen) {};
    session->onLayoutFullScreenChangeFunc_ = func;
    EXPECT_EQ(WSError::WS_OK, session->OnLayoutFullScreenChange(true));
}

/**
 * @tc.name: RegisterLayoutFullScreenChangeCallback
 * @tc.desc: test RegisterLayoutFullScreenChangeCallback
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, RegisterLayoutFullScreenChangeCallback, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "RegisterLayoutFullScreenChangeCallback";
    info.bundleName_ = "RegisterLayoutFullScreenChangeCallback";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->onLayoutFullScreenChangeFunc_ = nullptr;
    NotifyLayoutFullScreenChangeFunc func = [](bool isLayoutFullScreen) {};

    sceneSession->RegisterLayoutFullScreenChangeCallback(std::move(func));
    ASSERT_NE(sceneSession->onLayoutFullScreenChangeFunc_, nullptr);
}

/**
 * @tc.name: OnDefaultDensityEnabled
 * @tc.desc: OnDefaultDensityEnabled function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, OnDefaultDensityEnabled, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "OnDefaultDensityEnabled";
    info.bundleName_ = "OnDefaultDensityEnabled";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    EXPECT_EQ(WSError::WS_OK, session->OnDefaultDensityEnabled(true));

    session->onDefaultDensityEnabledFunc_ = nullptr;
    EXPECT_EQ(WSError::WS_OK, session->OnDefaultDensityEnabled(true));

    NotifyDefaultDensityEnabledFunc func = [](bool isLDefaultDensityEnabled) {};
    session->onDefaultDensityEnabledFunc_ = func;
    EXPECT_EQ(WSError::WS_OK, session->OnDefaultDensityEnabled(true));
}

/**
 * @tc.name: UpdateSessionPropertyByAction
 * @tc.desc: UpdateSessionPropertyByAction function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateSessionPropertyByAction, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateSessionPropertyByAction";
    info.bundleName_ = "UpdateSessionPropertyByAction";
    info.windowType_ = static_cast<uint32_t>(WindowType::APP_MAIN_WINDOW_BASE);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    EXPECT_EQ(WMError::WM_ERROR_NULLPTR,
              session->UpdateSessionPropertyByAction(nullptr, WSPropertyChangeAction::ACTION_UPDATE_PRIVACY_MODE));
    EXPECT_EQ(WMError::WM_ERROR_INVALID_PERMISSION,
              session->UpdateSessionPropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_PRIVACY_MODE));
}

/**
 * @tc.name: SetSessionRectChangeCallback
 * @tc.desc: SetSessionRectChangeCallback function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetSessionRectChangeCallback, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetSessionRectChangeCallback";
    info.bundleName_ = "SetSessionRectChangeCallback";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    WSRect rec = { 1, 1, 1, 1 };
    NotifySessionRectChangeFunc func = [](const WSRect& rect, SizeChangeReason reason, DisplayId displayId) {
        return;
    };
    session->SetSessionRectChangeCallback(nullptr);
    info.windowType_ = static_cast<uint32_t>(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    session->SetSessionRectChangeCallback(func);
    info.windowType_ = static_cast<uint32_t>(WindowType::APP_MAIN_WINDOW_BASE);
    session->SetSessionRectChangeCallback(func);
    rec.width_ = 0;
    session->SetSessionRectChangeCallback(func);
    rec.height_ = 0;
    session->SetSessionRectChangeCallback(func);
    EXPECT_EQ(WindowType::APP_MAIN_WINDOW_BASE, session->GetWindowType());
}

/**
 * @tc.name: SetSessionRectChangeCallback02
 * @tc.desc: SetSessionRectChangeCallback02 function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetSessionRectChangeCallback02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetSessionRectChangeCallback02";
    info.bundleName_ = "SetSessionRectChangeCallback02";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    WSRect rec = { 1, 1, 1, 1 };
    NotifySessionRectChangeFunc func = [](const WSRect& rect, SizeChangeReason reason, DisplayId displayId) {
        return;
    };
    session->SetSessionRectChangeCallback(nullptr);

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    EXPECT_NE(property, nullptr);
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    session->SetSessionProperty(property);
    session->SetSessionRectChangeCallback(func);

    property->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    session->SetSessionProperty(property);
    session->SetSessionRequestRect(rec);
    session->SetSessionRectChangeCallback(func);

    rec.width_ = 0;
    session->SetSessionRequestRect(rec);
    session->SetSessionRectChangeCallback(func);

    rec.height_ = 0;
    session->SetSessionRequestRect(rec);
    session->SetSessionRectChangeCallback(func);
    EXPECT_EQ(WindowType::APP_MAIN_WINDOW_BASE, session->GetWindowType());
}

/**
 * @tc.name: SetSessionRectChangeCallback03
 * @tc.desc: SetSessionRectChangeCallback
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetSessionRectChangeCallback03, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetSessionRectChangeCallback03";
    info.bundleName_ = "SetSessionRectChangeCallback03";
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    session->SetSessionProperty(property);
    WSRect rec = { 1, 1, 1, 1 };
    NotifySessionRectChangeFunc func = [](const WSRect& rect, const SizeChangeReason reason, DisplayId displayId) {
        return;
    };
    session->SetSessionRequestRect(rec);
    session->SetSessionRectChangeCallback(nullptr);

    rec.width_ = 0;
    session->SetSessionRequestRect(rec);
    session->SetSessionRectChangeCallback(nullptr);

    rec.height_ = 0;
    rec.width_ = 1;
    session->SetSessionRequestRect(rec);
    session->SetSessionRectChangeCallback(nullptr);

    rec.height_ = 0;
    rec.width_ = 0;
    session->SetSessionRequestRect(rec);
    session->SetSessionRectChangeCallback(nullptr);
    EXPECT_EQ(WindowType::APP_MAIN_WINDOW_BASE, session->GetWindowType());
}

/**
 * @tc.name: SetSessionRectChangeCallback04
 * @tc.desc: SetSessionRectChangeCallback with only fullscreen support for non-main window
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetSessionRectChangeCallback04, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetSessionRectChangeCallback04";
    info.bundleName_ = "SetSessionRectChangeCallback04";
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowType(WindowType::WINDOW_TYPE_FLOAT);
    property->SetWindowModeSupportType(WindowModeSupport::WINDOW_MODE_SUPPORT_FULLSCREEN);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    session->SetSessionProperty(property);
    WSRect rec = { 1, 1, 1, 1 };
    NotifySessionRectChangeFunc func = [](const WSRect& rect, SizeChangeReason reason, DisplayId displayId) {
        return;
    };
    session->SetSessionRequestRect(rec);
    session->SetSessionRectChangeCallback(func);
    EXPECT_EQ(WindowType::WINDOW_TYPE_FLOAT, session->GetWindowType());
    EXPECT_EQ(WindowModeSupport::WINDOW_MODE_SUPPORT_FULLSCREEN, property->GetWindowModeSupportType());
}

/**
 * @tc.name: SetSessionRectChangeCallback05
 * @tc.desc: SetSessionRectChangeCallback with virtual display id
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetSessionRectChangeCallback05, TestSize.Level1)
{
    constexpr DisplayId VIRTUAL_DISPLAY_ID = 999;
    SessionInfo info;
    info.abilityName_ = "SetSessionRectChangeCallback05";
    info.bundleName_ = "SetSessionRectChangeCallback05";
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowType(WindowType::WINDOW_TYPE_FLOAT);
    property->SetWindowModeSupportType(WindowModeSupport::WINDOW_MODE_SUPPORT_ALL);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    session->SetSessionProperty(property);
    session->SetClientDisplayId(VIRTUAL_DISPLAY_ID);
    WSRect rec = { 0, 0, 1, 1 };
    NotifySessionRectChangeFunc func = [](const WSRect& rect, SizeChangeReason reason, DisplayId displayId) {
        return;
    };
    session->SetSessionRequestRect(rec);
    session->SetSessionRectChangeCallback(func);
    EXPECT_EQ(WindowType::WINDOW_TYPE_FLOAT, session->GetWindowType());
    EXPECT_EQ(VIRTUAL_DISPLAY_ID, session->GetClientDisplayId());
}

/**
 * @tc.name: SetSessionRectChangeCallback06
 * @tc.desc: SetSessionRectChangeCallback with rect width and height zero
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetSessionRectChangeCallback06, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetSessionRectChangeCallback06";
    info.bundleName_ = "SetSessionRectChangeCallback06";
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowType(WindowType::WINDOW_TYPE_FLOAT);
    property->SetWindowModeSupportType(WindowModeSupport::WINDOW_MODE_SUPPORT_ALL);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    session->SetSessionProperty(property);
    WSRect rec = { 1, 1, 0, 0 };
    NotifySessionRectChangeFunc func = [](const WSRect& rect, SizeChangeReason reason, DisplayId displayId) {
        EXPECT_EQ(SizeChangeReason::MOVE, reason);
    };
    session->SetSessionRequestRect(rec);
    session->SetSessionRectChangeCallback(func);
    EXPECT_EQ(WindowType::WINDOW_TYPE_FLOAT, session->GetWindowType());
}

/**
 * @tc.name: SetSessionRectChangeCallback07
 * @tc.desc: SetSessionRectChangeCallback with only floating support in fullscreen mode
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetSessionRectChangeCallback07, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetSessionRectChangeCallback07";
    info.bundleName_ = "SetSessionRectChangeCallback07";
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowType(WindowType::WINDOW_TYPE_FLOAT);
    property->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    property->SetWindowModeSupportType(WindowModeSupport::WINDOW_MODE_SUPPORT_FLOATING);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    session->SetSessionProperty(property);
    WSRect rec = { 1, 1, 1, 1 };
    NotifySessionRectChangeFunc func = [](const WSRect& rect, SizeChangeReason reason, DisplayId displayId) {
        return;
    };
    session->SetSessionRequestRect(rec);
    session->SetSessionRectChangeCallback(func);
    EXPECT_EQ(WindowType::WINDOW_TYPE_FLOAT, session->GetWindowType());
    EXPECT_EQ(WindowModeSupport::WINDOW_MODE_SUPPORT_FLOATING, property->GetWindowModeSupportType());
}

/**
 * @tc.name: SetSessionRectChangeCallback08
 * @tc.desc: SetSessionRectChangeCallback with split mode and no fullscreen support
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetSessionRectChangeCallback08, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetSessionRectChangeCallback08";
    info.bundleName_ = "SetSessionRectChangeCallback08";
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowType(WindowType::WINDOW_TYPE_FLOAT);
    property->SetWindowMode(WindowMode::WINDOW_MODE_SPLIT_PRIMARY);
    property->SetWindowModeSupportType(WindowModeSupport::WINDOW_MODE_SUPPORT_SPLIT_PRIMARY);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    session->SetSessionProperty(property);
    WSRect rec = { 1, 1, 1, 1 };
    NotifySessionRectChangeFunc func = [](const WSRect& rect, SizeChangeReason reason, DisplayId displayId) {
        return;
    };
    session->SetSessionRequestRect(rec);
    session->SetSessionRectChangeCallback(func);
    EXPECT_EQ(WindowType::WINDOW_TYPE_FLOAT, session->GetWindowType());
}

/**
 * @tc.name: SetSessionRectChangeCallback09
 * @tc.desc: SetSessionRectChangeCallback with sessionRect not empty
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetSessionRectChangeCallback09, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetSessionRectChangeCallback09";
    info.bundleName_ = "SetSessionRectChangeCallback09";
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowType(WindowType::WINDOW_TYPE_FLOAT);
    property->SetWindowModeSupportType(WindowModeSupport::WINDOW_MODE_SUPPORT_ALL);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    session->SetSessionProperty(property);
    WSRect rec = { 100, 100, 200, 200 };
    NotifySessionRectChangeFunc func = [](const WSRect& rect, SizeChangeReason reason, DisplayId displayId) {
        EXPECT_EQ(100, rect.posX_);
        EXPECT_EQ(100, rect.posY_);
    };
    session->SetSessionRect(rec);
    session->SetSessionRectChangeCallback(func);
    EXPECT_EQ(WindowType::WINDOW_TYPE_FLOAT, session->GetWindowType());
}

/**
 * @tc.name: SetSessionRectChangeCallback10
 * @tc.desc: SetSessionRectChangeCallback with only support fullscreen, should not call callback
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetSessionRectChangeCallback10, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetSessionRectChangeCallback10";
    info.bundleName_ = "SetSessionRectChangeCallback10";
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    property->SetWindowModeSupportType(WindowModeSupport::WINDOW_MODE_SUPPORT_FULLSCREEN);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    session->SetSessionProperty(property);
    WSRect rec = { 100, 100, 200, 200 };
    session->SetSessionRect(rec);
    bool callbackCalled = false;
    NotifySessionRectChangeFunc func = [&callbackCalled](const WSRect& rect, SizeChangeReason reason,
        DisplayId displayId) { callbackCalled = true; };
    session->SetSessionRectChangeCallback(func);
    EXPECT_EQ(WindowType::WINDOW_TYPE_APP_SUB_WINDOW, session->GetWindowType());
    EXPECT_EQ(WindowModeSupport::WINDOW_MODE_SUPPORT_FULLSCREEN, property->GetWindowModeSupportType());
    EXPECT_FALSE(callbackCalled);
}

/**
 * @tc.name: GetSystemAvoidArea02
 * @tc.desc: GetSystemAvoidArea02 function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, GetSystemAvoidArea02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetSystemAvoidArea02";
    info.bundleName_ = "GetSystemAvoidArea02";

    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    ASSERT_NE(session->GetSessionProperty(), nullptr);
    session->GetSessionProperty()->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    info.windowType_ = static_cast<uint32_t>(WindowType::APP_MAIN_WINDOW_BASE);

    SystemSessionConfig systemConfig;
    systemConfig.windowUIType_ = WindowUIType::PHONE_WINDOW;
    session->SetSystemConfig(systemConfig);
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
    session->GetSessionProperty()->SetDisplayId(1664);
    session->Session::SetFloatingScale(0.02f);
    WSRect rect;
    AvoidArea avoidArea;
    session->GetSystemAvoidArea(rect, avoidArea);
    EXPECT_EQ(0.02f, session->Session::GetFloatingScale());

    session->Session::SetFloatingScale(0.5f);
    session->property_->SetWindowMode(WindowMode::WINDOW_MODE_UNDEFINED);
    session->GetSystemAvoidArea(rect, avoidArea);
    session->GetSessionProperty()->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    rect.height_ = 2;
    rect.width_ = 1;
    session->GetSystemAvoidArea(rect, avoidArea);
    rect.height_ = 1;
    session->GetSystemAvoidArea(rect, avoidArea);
}

/**
 * @tc.name: OnMoveDragCallback
 * @tc.desc: OnMoveDragCallback function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, OnMoveDragCallback, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "OnMoveDragCallback";
    info.bundleName_ = "OnMoveDragCallback";
    info.isSystem_ = false;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto mockVsyncStation = std::make_shared<MockVsyncStation>();
    session->SetVsyncStation(mockVsyncStation);
    EXPECT_NE(nullptr, session->vsyncStation_);
    session->moveDragController_ = nullptr;
    SizeChangeReason reason = { SizeChangeReason::DRAG };
    session->OnMoveDragCallback(reason);
    session->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(session));
    session->OnMoveDragCallback(reason);

    reason = SizeChangeReason::DRAG_END;
    session->OnMoveDragCallback(reason);

    reason = SizeChangeReason::DRAG_MOVE;
    session->OnMoveDragCallback(reason);

    reason = SizeChangeReason::DRAG_START;
    session->OnMoveDragCallback(reason);
    EXPECT_EQ(WSError::WS_OK, session->UpdateSizeChangeReason(reason));

    session->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(session));
    EXPECT_NE(session->moveDragController_, nullptr);
}

/**
 * @tc.name: OnMoveDragCallback02
 * @tc.desc: OnMoveDragCallback for DragResizeWhenEndFilter
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, OnMoveDragCallback02, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "DragResizeWhenEnd";
    info.bundleName_ = "DragResizeWhenEnd";
    info.windowType_ = static_cast<uint32_t>(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    info.isSystem_ = false;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(nullptr, session);
    session->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(session));
    EXPECT_NE(nullptr, session->moveDragController_);
    SizeChangeReason reason = { SizeChangeReason::DRAG };
    session->OnMoveDragCallback(reason);
    session->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    session->dragResizeTypeDuringDrag_ = DragResizeType::RESIZE_WHEN_DRAG_END;
    session->moveDragController_->isStartDrag_ = true;
    EXPECT_EQ(session->DragResizeWhenEndFilter(reason), true);
    session->OnMoveDragCallback(reason);
}

/**
 * @tc.name: OnMoveDragCallback03
 * @tc.desc: OnMoveDragCallback for DragResizeInCompatibleMode
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, OnMoveDragCallback03, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "DragResizeInCompatibleMode";
    info.bundleName_ = "DragResizeInCompatibleMode";
    info.isSystem_ = false;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(nullptr, session);
    session->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(session));
    EXPECT_NE(nullptr, session->moveDragController_);
    SizeChangeReason reason = { SizeChangeReason::DRAG };
    WSRect windowRect = { 1, 10, 3, 4 };
    WSRect systemBarRect = { 1, 2, 10, 11 };
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    EXPECT_NE(compatibleModeProperty, nullptr);
    session->isVisible_ = true;
    sptr<SceneSession::SpecificSessionCallback> specificCallback =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    specificCallback->onGetSceneSessionVectorByTypeAndDisplayId_ = nullptr;
    session->specificCallback_ = specificCallback;
    GetSceneSessionVectorByTypeAndDisplayIdCallback func =
        [session](WindowType type, uint64_t displayId)->std::vector<sptr<SceneSession>>
    {
        std::vector<sptr<SceneSession>> vSession;
        vSession.push_back(session);
        return vSession;
    };
    specificCallback->onGetSceneSessionVectorByTypeAndDisplayId_ = func;
    compatibleModeProperty->SetIsAdaptToDragScale(true);
    session->property_->SetCompatibleModeProperty(compatibleModeProperty);
    session->moveDragController_->UpdateTargetRect(reason, windowRect);
    session->GetLayoutController()->SetSessionRect(systemBarRect);
    session->OnMoveDragCallback(reason);
    WSRect newRect = session->moveDragController_->GetTargetRect(
        MoveDragController::TargetRectCoordinate::RELATED_TO_START_DISPLAY);
    ASSERT_EQ(4, newRect.height_);
    ASSERT_EQ(10, newRect.posY_);

    compatibleModeProperty->SetIsAdaptToDragScale(false);
    session->property_->SetCompatibleModeProperty(compatibleModeProperty);
    session->moveDragController_->UpdateTargetRect(reason, windowRect);
    session->GetLayoutController()->SetSessionRect(systemBarRect);
    session->OnMoveDragCallback(reason);
    newRect = session->moveDragController_->GetTargetRect(
        MoveDragController::TargetRectCoordinate::RELATED_TO_START_DISPLAY);
    ASSERT_NE(4, newRect.height_);
    ASSERT_NE(10, newRect.posY_);
}

/**
 * @tc.name: DragResizeWhenEndFilter
 * @tc.desc: DragResizeWhenEndFilter function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, DragResizeWhenEndFilter, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "DragResizeWhenEnd";
    info.bundleName_ = "DragResizeWhenEnd";
    info.windowType_ = static_cast<uint32_t>(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(nullptr, session);
    auto oriProperty = session->GetSessionProperty();
    EXPECT_NE(nullptr, oriProperty);
    auto moveDragController = sptr<MoveDragController>::MakeSptr(wptr(session));
    EXPECT_NE(nullptr, moveDragController);
    SizeChangeReason reason = { SizeChangeReason::DRAG };
    // null
    session->moveDragController_ = nullptr;
    EXPECT_EQ(session->DragResizeWhenEndFilter(reason), true);
    session->moveDragController_ = moveDragController;
    session->property_ = nullptr;
    EXPECT_EQ(session->DragResizeWhenEndFilter(reason), true);
    session->property_ = oriProperty;
    // invalid
    EXPECT_EQ(session->DragResizeWhenEndFilter(SizeChangeReason::DRAG_START), false);
    session->moveDragController_->isStartDrag_ = false;
    EXPECT_EQ(session->DragResizeWhenEndFilter(reason), false);
    session->moveDragController_->isStartDrag_ = true;
    EXPECT_EQ(session->DragResizeWhenEndFilter(reason), false);
    session->systemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    session->systemConfig_.freeMultiWindowSupport_ = true;
    session->systemConfig_.freeMultiWindowEnable_ = false;
    session->dragResizeTypeDuringDrag_ = DragResizeType::RESIZE_WHEN_DRAG_END;
    EXPECT_EQ(session->DragResizeWhenEndFilter(reason), false);
    session->systemConfig_.freeMultiWindowEnable_ = true;
    EXPECT_EQ(session->DragResizeWhenEndFilter(reason), true);
    session->systemConfig_.freeMultiWindowEnable_ = false;
    session->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    EXPECT_EQ(session->DragResizeWhenEndFilter(reason), true);
    EXPECT_EQ(session->DragResizeWhenEndFilter(SizeChangeReason::DRAG_END), true);
    session->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    EXPECT_EQ(session->DragResizeWhenEndFilter(reason), false);
}

/**
 * @tc.name: HandleSessionDragEvent
 * @tc.desc: HandleSessionDragEvent function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleSessionDragEvent, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HandleSessionDragEvent";
    info.bundleName_ = "HandleSessionDragEvent";
    info.windowType_ = static_cast<uint32_t>(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
 
    session->appDragResizeType_ = DragResizeType::RESIZE_TYPE_UNDEFINED;
    session->moveDragController_ = nullptr;
    session->HandleSessionDragEvent(SessionEvent::EVENT_END_MOVE);
    EXPECT_EQ(session->GetDragResizeTypeDuringDrag(), DragResizeType::RESIZE_TYPE_UNDEFINED);
 
    auto oriProperty = session->GetSessionProperty();
    session->property_ = oriProperty;
    auto moveDragController = sptr<MoveDragController>::MakeSptr(wptr(session));
    session->moveDragController_ = moveDragController;
    SessionEvent event = { SessionEvent::EVENT_DRAG };
 
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    ASSERT_NE(compatibleModeProperty, nullptr);
 
    session->moveDragController_->isStartDrag_ = false;
    compatibleModeProperty->SetIsAdaptToDragScale(false);
    session->property_->SetCompatibleModeProperty(compatibleModeProperty);
    session->HandleSessionDragEvent(event);
 
    compatibleModeProperty->SetIsAdaptToDragScale(true);
    session->property_->SetCompatibleModeProperty(compatibleModeProperty);
    session->HandleSessionDragEvent(event);
 
    event = { SessionEvent::EVENT_DRAG_START };
    session->moveDragController_->isStartDrag_ = true;
 
    compatibleModeProperty->SetIsAdaptToDragScale(false);
    session->property_->SetCompatibleModeProperty(compatibleModeProperty);
    session->HandleSessionDragEvent(event);
    EXPECT_EQ(session->GetDragResizeTypeDuringDrag(), session->GetAppDragResizeType());
 
    compatibleModeProperty->SetIsAdaptToDragScale(true);
    session->property_->SetCompatibleModeProperty(compatibleModeProperty);
    session->HandleSessionDragEvent(event);

    session->HandleSessionDragEvent(SessionEvent::EVENT_END_MOVE);
    EXPECT_EQ(session->GetDragResizeTypeDuringDrag(), DragResizeType::RESIZE_TYPE_UNDEFINED);

    session->HandleSessionDragEvent(SessionEvent::EVENT_MAXIMIZE);
    EXPECT_EQ(session->GetDragResizeTypeDuringDrag(), DragResizeType::RESIZE_TYPE_UNDEFINED);
}

/**
 * @tc.name: IsNeedNotifyDragEventOnNextVsync
 * @tc.desc: IsNeedNotifyDragEventOnNextVsync function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, IsNeedNotifyDragEventOnNextVsync, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "IsNeedNotifyDragEventOnNextVsync";
    info.bundleName_ = "IsNeedNotifyDragEventOnNextVsync";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    session->needNotifyDragEventOnNextVsync_ = false;
    EXPECT_EQ(session->IsNeedNotifyDragEventOnNextVsync(), false);
    session->needNotifyDragEventOnNextVsync_ = true;
    EXPECT_EQ(session->IsNeedNotifyDragEventOnNextVsync(), true);
}
 
/**
 * @tc.name: NotifiedDragEventOnNextVsync
 * @tc.desc: NotifiedDragEventOnNextVsync function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, NotifiedDragEventOnNextVsync, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "NotifiedDragEventOnNextVsync";
    info.bundleName_ = "NotifiedDragEventOnNextVsync";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    session->NotifiedDragEventOnNextVsync();
    EXPECT_EQ(session->IsNeedNotifyDragEventOnNextVsync(), false);
}

/**
 * @tc.name: UpdateKeyFrameCloneNode
 * @tc.desc: UpdateKeyFrameCloneNode function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateKeyFrameCloneNode, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "keyframe";
    info.bundleName_ = "keyframe";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    auto sessionStage = sptr<SessionStageMocker>::MakeSptr();
    EXPECT_NE(nullptr, sessionStage);
    auto rsKeyFrameNode = RSWindowKeyFrameNode::Create();
    EXPECT_NE(nullptr, rsKeyFrameNode);
    std::shared_ptr<RSWindowKeyFrameNode> rsKeyFrameNodeNull = nullptr;
    auto rsTransaction = std::make_shared<RSTransaction>();
    EXPECT_NE(nullptr, rsTransaction);
    std::shared_ptr<RSTransaction> rsTransactionNull = nullptr;

    session->keyFrameCloneNode_ = rsKeyFrameNode;
    EXPECT_EQ(session->UpdateKeyFrameCloneNode(rsKeyFrameNode, rsTransaction), WSError::WS_ERROR_NULLPTR);
    session->keyFrameCloneNode_ = nullptr;
    EXPECT_EQ(session->UpdateKeyFrameCloneNode(rsKeyFrameNodeNull, rsTransaction), WSError::WS_ERROR_NULLPTR);
    EXPECT_EQ(session->UpdateKeyFrameCloneNode(rsKeyFrameNode, rsTransaction), WSError::WS_ERROR_NULLPTR);
    session->sessionStage_ = sessionStage;
    EXPECT_EQ(session->UpdateKeyFrameCloneNode(rsKeyFrameNode, rsTransactionNull), WSError::WS_OK);
    EXPECT_NE(session->keyFrameCloneNode_, nullptr);
    EXPECT_EQ(session->UpdateKeyFrameCloneNode(rsKeyFrameNode, rsTransaction), WSError::WS_ERROR_REPEAT_OPERATION);
}

/**
 * @tc.name: UpdateKeyFrameState
 * @tc.desc: UpdateKeyFrameState function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateKeyFrameState, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "keyframe";
    info.bundleName_ = "keyframe";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    auto moveDragController = sptr<MoveDragController>::MakeSptr(wptr(session));
    EXPECT_NE(nullptr, moveDragController);
    auto sessionStage = sptr<SessionStageMocker>::MakeSptr();
    EXPECT_NE(nullptr, sessionStage);
    auto rsKeyFrameNode = RSWindowKeyFrameNode::Create();
    EXPECT_NE(nullptr, rsKeyFrameNode);
    auto rsTransaction = std::make_shared<RSTransaction>();
    EXPECT_NE(nullptr, rsTransaction);

    session->moveDragController_ = nullptr;
    session->sessionStage_ = nullptr;
    SizeChangeReason reason = { SizeChangeReason::DRAG_START };
    WSRect rect;
    KeyFramePolicy keyFramePolicy;
    keyFramePolicy.dragResizeType_ = DragResizeType::RESIZE_KEY_FRAME;
    session->UpdateKeyFrameState(reason, rect);
    EXPECT_EQ(session->keyFramePolicy_.running_, false);
    session->moveDragController_ = moveDragController;
    session->UpdateKeyFrameState(reason, rect);
    EXPECT_EQ(session->keyFramePolicy_.running_, false);
    session->sessionStage_ = sessionStage;
    session->UpdateKeyFrameState(reason, rect);
    EXPECT_EQ(session->keyFramePolicy_.running_, false);
    session->moveDragController_->isStartDrag_ = true;
    session->UpdateKeyFrameState(reason, rect);
    session->SetDragKeyFramePolicy(keyFramePolicy);
    session->UpdateKeyFrameState(reason, rect);
    EXPECT_EQ(session->keyFramePolicy_.running_, true);
    session->SetAppDragResizeType(DragResizeType::RESIZE_WHEN_DRAG_END);
    session->UpdateKeyFrameState(reason, rect);
    EXPECT_EQ(session->keyFramePolicy_.running_, false);
    session->SetAppDragResizeType(DragResizeType::RESIZE_TYPE_UNDEFINED);
    session->UpdateKeyFrameState(reason, rect);
    EXPECT_EQ(session->keyFramePolicy_.running_, true);
    session->keyFrameCloneNode_ = rsKeyFrameNode;
    reason = SizeChangeReason::DRAG;
    session->UpdateKeyFrameState(reason, rect);
    EXPECT_EQ(session->lastKeyFrameDragRect_, rect);
    reason = SizeChangeReason::DRAG_END;
    session->UpdateKeyFrameState(reason, rect);
    EXPECT_EQ(session->keyFramePolicy_.running_, false);
}

/**
 * @tc.name: RequestKeyFrameNextVsync
 * @tc.desc: RequestKeyFrameNextVsync function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, RequestKeyFrameNextVsync, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "keyframe";
    info.bundleName_ = "keyframe";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    session->handler_ = nullptr;
    uint64_t requestStamp = 0;
    uint64_t count = 0;
    uint32_t triggerCount = 0;

    auto mockVsyncStation = std::make_shared<MockVsyncStation>();
    EXPECT_CALL(*mockVsyncStation, RequestVsync(_))
        .WillRepeatedly(Invoke([&](const std::shared_ptr<VsyncCallback>& cb) {
            ASSERT_NE(cb, nullptr);
            // Trigger the vsync callback only once to avoid recursive re-entry in tests.
            if (++triggerCount <= 1) {
                cb->onCallback(0, 0);
            }
        }));
    session->SetVsyncStation(mockVsyncStation);

    session->RequestKeyFrameNextVsync(requestStamp, count);
    session->keyFramePolicy_.running_ = true;
    session->RequestKeyFrameNextVsync(requestStamp, count);
    session->keyFrameVsyncRequestStamp_ = requestStamp;
    session->RequestKeyFrameNextVsync(requestStamp, count);
}

/**
 * @tc.name: OnKeyFrameNextVsync
 * @tc.desc: OnKeyFrameNextVsync function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, OnKeyFrameNextVsync, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "keyframe";
    info.bundleName_ = "keyframe";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    uint64_t count = 0;
    session->lastKeyFrameDragStamp_ = 0;
    session->keyFrameDragPauseNoticed_ = true;
    session->keyFrameAnimating_ = true;
    session->OnKeyFrameNextVsync(count);
    EXPECT_EQ(session->keyFrameDragPauseNoticed_, true);
    session->keyFrameDragPauseNoticed_ = false;
    session->OnKeyFrameNextVsync(count);
    EXPECT_EQ(session->keyFrameDragPauseNoticed_, false);
    session->keyFrameAnimating_ = false;
    session->OnKeyFrameNextVsync(count);
    EXPECT_EQ(session->keyFrameDragPauseNoticed_, true);
    session->lastKeyFrameDragStamp_ = 0;
    session->keyFrameDragPauseNoticed_ = false;
    session->keyFrameAnimating_ = false;
    session->OnKeyFrameNextVsync(count);
    EXPECT_EQ(session->keyFrameDragPauseNoticed_, true);
    session->keyFrameDragPauseNoticed_ = false;
    session->keyFrameAnimating_ = false;
    uint64_t nowTimeStamp =
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch())
            .count();
    session->lastKeyFrameDragStamp_ = nowTimeStamp;
    session->OnKeyFrameNextVsync(count);
    EXPECT_EQ(session->keyFrameDragPauseNoticed_, false);
}

/**
 * @tc.name: KeyFrameNotifyFilter
 * @tc.desc: KeyFrameNotifyFilter function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, KeyFrameNotifyFilter, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "keyframe";
    info.bundleName_ = "keyframe";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);

    SizeChangeReason reason = { SizeChangeReason::DRAG };
    WSRect rect = { 0, 0, 10, 10 };
    WSRect rectNew = { 100, 100, 100, 100 };
    session->lastKeyFrameRect_ = rect;
    session->lastKeyFrameStamp_ = 0;
    // no running
    EXPECT_EQ(session->KeyFrameNotifyFilter(rectNew, reason), false);
    session->keyFramePolicy_.running_ = true;
    // other reason
    EXPECT_EQ(session->KeyFrameNotifyFilter(rectNew, SizeChangeReason::DRAG_END), false);
    session->keyFrameAnimating_ = true;
    EXPECT_EQ(session->KeyFrameNotifyFilter(rectNew, reason), true);
    session->keyFrameAnimating_ = false;
    session->keyFrameCloneNode_ = nullptr;
    EXPECT_EQ(session->KeyFrameNotifyFilter(rectNew, reason), true);
    session->keyFrameCloneNode_ = RSWindowKeyFrameNode::Create();
    // for same rect
    session->keyFrameAnimating_ = false;
    session->lastKeyFrameRect_ = rect;
    session->lastKeyFrameStamp_ = 0;
    EXPECT_EQ(session->KeyFrameNotifyFilter(rect, reason), true);
    session->keyFrameAnimating_ = false;
    session->lastKeyFrameRect_ = rect;
    session->lastKeyFrameStamp_ = 0;
    EXPECT_EQ(session->KeyFrameNotifyFilter(rectNew, reason), false);
    // not meet time condition
    session->keyFrameAnimating_ = false;
    session->lastKeyFrameRect_ = rect;
    EXPECT_EQ(session->KeyFrameNotifyFilter(rectNew, reason), true);
    // for distance condition
    WSRect moveToRect = {
        0, 0, static_cast<int>(session->keyFramePolicy_.distance_), static_cast<int>(session->keyFramePolicy_.distance_)
    };
    session->keyFrameAnimating_ = false;
    EXPECT_EQ(session->KeyFrameNotifyFilter(moveToRect, reason), false);
    session->keyFramePolicy_.distance_ = 0;
    session->lastKeyFrameRect_ = rect;
    session->keyFrameAnimating_ = false;
    EXPECT_EQ(session->KeyFrameNotifyFilter(moveToRect, reason), true);
}

/**
 * @tc.name: KeyFrameRectAlmostSame
 * @tc.desc: KeyFrameRectAlmostSame function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, KeyFrameRectAlmostSame, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "keyframe";
    info.bundleName_ = "keyframe";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    WSRect rect = { 10, 10, 10, 10 };
    const int32_t DIFF_TEST = 13;
    EXPECT_EQ(session->KeyFrameRectAlmostSame(rect, { DIFF_TEST + 1, 10, 10, 10 }), false);
    EXPECT_EQ(session->KeyFrameRectAlmostSame(rect, { 10, DIFF_TEST + 1, 10, 10 }), false);
    EXPECT_EQ(session->KeyFrameRectAlmostSame(rect, { 10, 10, DIFF_TEST + 1, 10 }), false);
    EXPECT_EQ(session->KeyFrameRectAlmostSame(rect, { 10, 10, 10, DIFF_TEST + 1 }), false);
    EXPECT_EQ(session->KeyFrameRectAlmostSame(rect, { DIFF_TEST, DIFF_TEST, DIFF_TEST, DIFF_TEST }), true);
}

/**
 * @tc.name: KeyFrameAnimateEnd
 * @tc.desc: KeyFrameAnimateEnd function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, KeyFrameAnimateEnd, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "keyframe";
    info.bundleName_ = "keyframe";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    EXPECT_EQ(session->KeyFrameAnimateEnd(), WSError::WS_OK);
}

/**
 * @tc.name: UpdateKeyFrameCloneNode_NullptrCheck
 * @tc.desc: UpdateKeyFrameCloneNode returns WS_ERROR_NULLPTR when rsKeyFrameNode is nullptr
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateKeyFrameCloneNode_NullptrCheck, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "keyframe";
    info.bundleName_ = "keyframe";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    std::shared_ptr<RSWindowKeyFrameNode> rsKeyFrameNodeNull = nullptr;
    auto rsTransaction = std::make_shared<RSTransaction>();
    // rsKeyFrameNode is nullptr
    EXPECT_EQ(session->UpdateKeyFrameCloneNode(rsKeyFrameNodeNull, rsTransaction), WSError::WS_ERROR_NULLPTR);
}

/**
 * @tc.name: UpdateKeyFrameCloneNode_AlreadyExist
 * @tc.desc: UpdateKeyFrameCloneNode returns WS_ERROR_REPEAT_OPERATION when keyFrameCloneNode_ already exists
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateKeyFrameCloneNode_AlreadyExist, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "keyframe";
    info.bundleName_ = "keyframe";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    auto sessionStage = sptr<SessionStageMocker>::MakeSptr();
    session->sessionStage_ = sessionStage;
    auto rsKeyFrameNode = RSWindowKeyFrameNode::Create();
    auto rsTransaction = std::make_shared<RSTransaction>();
    // First call succeeds
    EXPECT_EQ(session->UpdateKeyFrameCloneNode(rsKeyFrameNode, rsTransaction), WSError::WS_OK);
    EXPECT_NE(session->keyFrameCloneNode_, nullptr);
    // Second call returns REPEAT_OPERATION
    EXPECT_EQ(session->UpdateKeyFrameCloneNode(rsKeyFrameNode, rsTransaction), WSError::WS_ERROR_REPEAT_OPERATION);
}

/**
 * @tc.name: UpdateKeyFrameState_DragEndNullCloneNode
 * @tc.desc: UpdateKeyFrameState DRAG_END stops keyframe even keyFrameCloneNode_ is nullptr
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateKeyFrameState_DragEndNullCloneNode, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "keyframe";
    info.bundleName_ = "keyframe";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    auto moveDragController = sptr<MoveDragController>::MakeSptr(wptr(session));
    auto sessionStage = sptr<SessionStageMocker>::MakeSptr();
    session->moveDragController_ = moveDragController;
    session->sessionStage_ = sessionStage;
    // keyFrameCloneNode_ is nullptr, DRAG_END still stop keyframe
    session->keyFrameCloneNode_ = nullptr;
    session->keyFramePolicy_.running_ = true;
    WSRect rect = { 0, 0, 100, 100 };
    session->UpdateKeyFrameState(SizeChangeReason::DRAG_END, rect);
    EXPECT_EQ(session->keyFramePolicy_.running_, false);
    EXPECT_EQ(session->keyFramePolicy_.stopping_, true);
}

/**
 * @tc.name: RequestKeyFrameNextVsync_MaxCount
 * @tc.desc: RequestKeyFrameNextVsync stops when count reaches UINT64_MAX
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, RequestKeyFrameNextVsync_MaxCount, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "keyframe";
    info.bundleName_ = "keyframe";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    session->keyFramePolicy_.running_ = true;
    session->keyFrameVsyncRequestStamp_ = 0;
    // count == UINT64_MAX should stop without scheduling vsync
    session->RequestKeyFrameNextVsync(0, UINT64_MAX);
    // running_ remains true, just log and return
    EXPECT_EQ(session->keyFramePolicy_.running_, true);
}

/**
 * @tc.name: RequestKeyFrameNextVsync_StampMismatch
 * @tc.desc: RequestKeyFrameNextVsync stops when requestStamp != keyFrameVsyncRequestStamp_
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, RequestKeyFrameNextVsync_StampMismatch, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "keyframe";
    info.bundleName_ = "keyframe";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    session->keyFramePolicy_.running_ = true;
    session->keyFrameVsyncRequestStamp_ = 12345;
    // stamp mismatch, should stop (not schedule vsync)
    session->RequestKeyFrameNextVsync(99999, 0);
    // running_ should remain true (not modified by stop path)
    EXPECT_EQ(session->keyFramePolicy_.running_, true);
}

/**
 * @tc.name: OnKeyFrameNextVsync_NeedNotify
 * @tc.desc: OnKeyFrameNextVsync with needNotify=true when drag rect differs from last rect
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, OnKeyFrameNextVsync_NeedNotify, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "keyframe";
    info.bundleName_ = "keyframe";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    auto sessionStage = sptr<SessionStageMocker>::MakeSptr();
    session->sessionStage_ = sessionStage;
    // Set conditions: dragPauseNoticed=false, animating=false, duration>=100, layoutController!=null
    session->lastKeyFrameDragStamp_ = 0;
    session->keyFrameDragPauseNoticed_ = false;
    session->keyFrameAnimating_ = false;
    // lastKeyFrameRect_ and lastKeyFrameDragRect_ differ (>3px threshold) => isToNotice=true => needNotify=true
    session->lastKeyFrameRect_ = { 0, 0, 100, 100 };
    session->lastKeyFrameDragRect_ = { 0, 0, 200, 200 };
    session->OnKeyFrameNextVsync(0);
    EXPECT_EQ(session->keyFrameDragPauseNoticed_, true);
    EXPECT_EQ(session->lastKeyFrameRect_.width_, 200);
    EXPECT_EQ(session->lastKeyFrameRect_.height_, 200);
}

/**
 * @tc.name: KeyFrameAnimateEnd_ResetsAnimating
 * @tc.desc: KeyFrameAnimateEnd sets keyFrameAnimating_ to false
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, KeyFrameAnimateEnd_ResetsAnimating, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "keyframe";
    info.bundleName_ = "keyframe";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    session->keyFrameAnimating_ = true;
    EXPECT_EQ(session->KeyFrameAnimateEnd(), WSError::WS_OK);
    EXPECT_EQ(session->keyFrameAnimating_, false);
}

/**
 * @tc.name: InitKeyFrameState_ResetsAllState
 * @tc.desc: InitKeyFrameState resets all keyframe state and sets running to true
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, InitKeyFrameState_ResetsAllState, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "keyframe";
    info.bundleName_ = "keyframe";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    auto sessionStage = sptr<SessionStageMocker>::MakeSptr();
    session->sessionStage_ = sessionStage;
    // Set some non-default state
    session->keyFrameCloneNode_ = RSWindowKeyFrameNode::Create();
    session->keyFrameAnimating_ = true;
    session->keyFrameDragPauseNoticed_ = true;
    WSRect rect = { 10, 20, 100, 200 };
    session->InitKeyFrameState(rect);
    // Verify state is reset
    EXPECT_EQ(session->keyFrameCloneNode_, nullptr);
    EXPECT_EQ(session->keyFramePolicy_.running_, true);
    EXPECT_EQ(session->keyFramePolicy_.stopping_, false);
    EXPECT_EQ(session->keyFrameAnimating_, false);
    EXPECT_EQ(session->keyFrameDragPauseNoticed_, false);
}

/**
 * @tc.name: UpdateKeyFrameState_NotRunning
 * @tc.desc: UpdateKeyFrameState returns early when running_ is false
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateKeyFrameState_NotRunning, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "keyframe";
    info.bundleName_ = "keyframe";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    auto moveDragController = sptr<MoveDragController>::MakeSptr(wptr(session));
    auto sessionStage = sptr<SessionStageMocker>::MakeSptr();
    session->moveDragController_ = moveDragController;
    session->sessionStage_ = sessionStage;
    session->keyFramePolicy_.running_ = false;
    WSRect rect = { 0, 0, 100, 100 };
    // DRAG with running_=false should return early, not access cloneNode
    session->UpdateKeyFrameState(SizeChangeReason::DRAG, rect);
    EXPECT_EQ(session->keyFramePolicy_.running_, false);
    EXPECT_EQ(session->lastKeyFrameDragRect_, WSRect());
}

/**
 * @tc.name: UpdateKeyFrameDragState_PauseNoticed
 * @tc.desc: UpdateKeyFrameDragState updates lastKeyFrameStamp_ when keyFrameDragPauseNoticed_ is true
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateKeyFrameDragState_PauseNoticed, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "keyframe";
    info.bundleName_ = "keyframe";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    auto moveDragController = sptr<MoveDragController>::MakeSptr(wptr(session));
    auto sessionStage = sptr<SessionStageMocker>::MakeSptr();
    session->moveDragController_ = moveDragController;
    session->sessionStage_ = sessionStage;
    auto rsKeyFrameNode = RSWindowKeyFrameNode::Create();
    session->keyFrameCloneNode_ = rsKeyFrameNode;
    session->keyFramePolicy_.running_ = true;
    session->keyFrameDragPauseNoticed_ = true;
    session->lastKeyFrameStamp_ = 0;
    WSRect rect = { 0, 0, 100, 100 };
    session->UpdateKeyFrameState(SizeChangeReason::DRAG, rect);
    // lastKeyFrameStamp_ should be updated when keyFrameDragPauseNoticed_ is true
    EXPECT_NE(session->lastKeyFrameStamp_, 0);
    EXPECT_EQ(session->keyFrameDragPauseNoticed_, false);
}

/**
 * @tc.name: No
 * @tc.desc: SetDragKeyFramePolicy function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetDragKeyFramePolicy, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "keyframe";
    info.bundleName_ = "keyframe";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    session->sessionStage_ = sptr<SessionStageMocker>::MakeSptr();
    auto moveDragController = sptr<MoveDragController>::MakeSptr(wptr(session));
    KeyFramePolicy keyFramePolicy;
    session->keyFramePolicy_.stopping_ = true;
    // running
    session->keyFramePolicy_.running_ = true;
    session->keyFramePolicy_.dragResizeType_ = DragResizeType::RESIZE_TYPE_UNDEFINED;
    session->moveDragController_ = nullptr;
    session->SetAppDragResizeType(DragResizeType::RESIZE_WHEN_DRAG_END);
    session->SetDragKeyFramePolicy(keyFramePolicy);
    EXPECT_EQ(session->GetKeyFramePolicy().stopping_, true);
    EXPECT_EQ(session->GetKeyFramePolicy().dragResizeType_, keyFramePolicy.dragResizeType_);
    EXPECT_EQ(session->GetKeyFramePolicy().interval_, keyFramePolicy.interval_);
    EXPECT_EQ(session->GetKeyFramePolicy().distance_, keyFramePolicy.distance_);
    EXPECT_EQ(session->GetKeyFramePolicy().animationDuration_, keyFramePolicy.animationDuration_);
    EXPECT_EQ(session->GetKeyFramePolicy().animationDelay_, keyFramePolicy.animationDelay_);
    // enable during resize
    session->keyFramePolicy_.running_ = false;
    session->SetDragKeyFramePolicy(keyFramePolicy);
    EXPECT_EQ(session->GetKeyFramePolicy().stopping_, true);
    keyFramePolicy.dragResizeType_ = DragResizeType::RESIZE_KEY_FRAME;
    session->SetDragKeyFramePolicy(keyFramePolicy);
    EXPECT_EQ(session->GetKeyFramePolicy().stopping_, true);
    session->moveDragController_ = moveDragController;
    session->moveDragController_->isStartDrag_ = false;
    session->SetDragKeyFramePolicy(keyFramePolicy);
    EXPECT_EQ(session->GetKeyFramePolicy().stopping_, true);
    session->moveDragController_->isStartDrag_ = true;
    session->SetDragKeyFramePolicy(keyFramePolicy);
    EXPECT_EQ(session->GetKeyFramePolicy().stopping_, true);
    session->SetAppDragResizeType(DragResizeType::RESIZE_TYPE_UNDEFINED);
    session->SetDragKeyFramePolicy(keyFramePolicy);
    EXPECT_EQ(session->GetKeyFramePolicy().stopping_, false);
}

/**
 * @tc.name: NotifyServerToUpdateRect_KeyFrame
 * @tc.desc: NotifyServerToUpdateRect_KeyFrame test
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, NotifyServerToUpdateRect_KeyFrame, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "keyframe";
    info.bundleName_ = "keyframe";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    session->foregroundInteractiveStatus_.store(true);
    SessionUIParam uiParam;
    session->keyFramePolicy_.running_ = true;
    EXPECT_EQ(session->NotifyServerToUpdateRect(uiParam, SizeChangeReason::UNDEFINED), false);
}

/**
 * @tc.name: UpdateWinRectForSystemBar
 * @tc.desc: UpdateWinRectForSystemBar function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateWinRectForSystemBar, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateWinRectForSystemBar";
    info.bundleName_ = "UpdateWinRectForSystemBar";
    info.isSystem_ = false;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    sptr<SceneSession::SpecificSessionCallback> specificCallback =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    specificCallback->onGetSceneSessionVectorByTypeAndDisplayId_ = nullptr;
    session->specificCallback_ = specificCallback;
    WSRect rect = { 1, 10, 3, 4 };
    session->UpdateWinRectForSystemBar(rect);
    GetSceneSessionVectorByTypeAndDisplayIdCallback func =
        [session](WindowType type, uint64_t displayId) -> std::vector<sptr<SceneSession>> {
        std::vector<sptr<SceneSession>> vSession;
        vSession.push_back(session);
        return vSession;
    };
    specificCallback->onGetSceneSessionVectorByTypeAndDisplayId_ = func;
    session->UpdateWinRectForSystemBar(rect);

    session->isVisible_ = true;
    session->GetLayoutController()->SetSessionRect(rect);
    session->UpdateWinRectForSystemBar(rect);

    WSRect rect1 = { 1, 2, 10, 4 };
    session->GetLayoutController()->SetSessionRect(rect1);
    session->UpdateWinRectForSystemBar(rect);
    EXPECT_EQ(4, session->GetSessionRect().height_);

    WSRect rect2 = { 1, 2, 10, 8 };
    session->GetLayoutController()->SetSessionRect(rect2);
    session->UpdateWinRectForSystemBar(rect);
}

/**
 * @tc.name: UpdateNativeVisibility
 * @tc.desc: UpdateNativeVisibility function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateNativeVisibility, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateNativeVisibility";
    info.bundleName_ = "UpdateNativeVisibility";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    sptr<SceneSession::SpecificSessionCallback> specificCallback =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    NotifyWindowInfoUpdateCallback dateFunc = [](int32_t persistentId, WindowUpdateType type) { return; };
    UpdateAvoidAreaCallback areaFunc = [](const int32_t persistentId) { return; };
    specificCallback->onWindowInfoUpdate_ = dateFunc;
    specificCallback->onUpdateAvoidArea_ = areaFunc;
    session->specificCallback_ = specificCallback;
    session->UpdateNativeVisibility(true);
    session->UpdateNativeVisibility(false);
}

/**
 * @tc.name: SetPrivacyMode
 * @tc.desc: SetPrivacyMode function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetPrivacyMode, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetPrivacyMode";
    info.bundleName_ = "SetPrivacyMode";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    session->surfaceNode_ = surfaceNode;
    ASSERT_NE(session->GetSessionProperty(), nullptr);
    session->GetSessionProperty()->SetPrivacyMode(true);
    EXPECT_EQ(true, session->GetSessionProperty()->GetPrivacyMode());
    session->leashWinSurfaceNode_ = nullptr;
    session->SetPrivacyMode(false);
    session->leashWinSurfaceNode_ = surfaceNode;
    session->SetPrivacyMode(true);

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    EXPECT_NE(property, nullptr);
    property->SetPrivacyMode(true);
    session->SetSessionProperty(property);
    session->SetPrivacyMode(true);
}

/**
 * @tc.name: SetSnapshotSkip
 * @tc.desc: SetSnapshotSkip function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetSnapshotSkip, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetSnapshotSkip";
    info.bundleName_ = "SetSnapshotSkip";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    session->surfaceNode_ = surfaceNode;
    ASSERT_NE(session->GetSessionProperty(), nullptr);
    session->GetSessionProperty()->SetSnapshotSkip(true);
    EXPECT_EQ(true, session->GetSessionProperty()->GetSnapshotSkip());
    session->leashWinSurfaceNode_ = nullptr;
    session->SetSnapshotSkip(false);
    session->leashWinSurfaceNode_ = surfaceNode;
    session->SetSnapshotSkip(false);
    session->SetSnapshotSkip(true);
    session->surfaceNode_ = nullptr;
    EXPECT_NE(nullptr, session->GetLeashWinSurfaceNode());
    session->SetSnapshotSkip(true);
}

/**
 * @tc.name: SetWatermarkEnabled
 * @tc.desc: SetWatermarkEnabled function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetWatermarkEnabled, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetWatermarkEnabled";
    info.bundleName_ = "SetWatermarkEnabled";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);

    std::string watermarkName = "watermarkNameTest";
    session->SetWatermarkEnabled(watermarkName, true);

    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    session->SetSurfaceNode(surfaceNode);
    session->SetWatermarkEnabled(watermarkName, true);
}

/**
 * @tc.name: UIExtSurfaceNodeIdCache
 * @tc.desc: UIExtSurfaceNodeIdCache
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UIExtSurfaceNodeIdCache, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UIExtSurfaceNodeIdCache";
    info.bundleName_ = "UIExtSurfaceNodeIdCache";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);

    session->AddUIExtSurfaceNodeId(1, 2);
    EXPECT_EQ(session->GetUIExtPersistentIdBySurfaceNodeId(1), 2);

    session->RemoveUIExtSurfaceNodeId(2);
    EXPECT_EQ(session->GetUIExtPersistentIdBySurfaceNodeId(1), 0);
}

/**
 * @tc.name: SetSystemSceneOcclusionAlpha
 * @tc.desc: SetSystemSceneOcclusionAlpha function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetSystemSceneOcclusionAlpha, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetSystemSceneOcclusionAlpha";
    info.bundleName_ = "SetSystemSceneOcclusionAlpha";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    session->SetSystemSceneOcclusionAlpha(-0.325);
    session->SetSystemSceneOcclusionAlpha(3.14125);

    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    session->surfaceNode_ = surfaceNode;
    session->leashWinSurfaceNode_ = nullptr;
    session->SetSystemSceneOcclusionAlpha(0.14125);
    session->leashWinSurfaceNode_ = surfaceNode;
    session->SetSystemSceneOcclusionAlpha(0.14125);
    EXPECT_NE(nullptr, session->GetLeashWinSurfaceNode());
}

/**
 * @tc.name: ResetOcclusionAlpha
 * @tc.desc: ResetOcclusionAlpha function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, ResetOcclusionAlpha, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "ResetOcclusionAlpha";
    info.bundleName_ = "ResetOcclusionAlpha";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);

    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    session->surfaceNode_ = surfaceNode;
    session->leashWinSurfaceNode_ = nullptr;
    session->ResetOcclusionAlpha();
    EXPECT_EQ(nullptr, session->GetLeashWinSurfaceNode());
    session->leashWinSurfaceNode_ = surfaceNode;
    session->ResetOcclusionAlpha();
    EXPECT_NE(nullptr, session->GetLeashWinSurfaceNode());
}

/**
 * @tc.name: SetSystemSceneForceUIFirst
 * @tc.desc: SetSystemSceneForceUIFirst function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetSystemSceneForceUIFirst, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetSystemSceneForceUIFirst";
    info.bundleName_ = "SetSystemSceneForceUIFirst";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    session->SetSystemSceneForceUIFirst(true);

    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    session->surfaceNode_ = surfaceNode;
    session->leashWinSurfaceNode_ = nullptr;
    session->SetSystemSceneForceUIFirst(true);
    session->leashWinSurfaceNode_ = surfaceNode;
    session->SetSystemSceneForceUIFirst(true);
    EXPECT_NE(nullptr, session->GetLeashWinSurfaceNode());
}

/**
 * @tc.name: UpdateWindowAnimationFlag
 * @tc.desc: UpdateWindowAnimationFlag function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateWindowAnimationFlag, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateWindowAnimationFlag";
    info.bundleName_ = "UpdateWindowAnimationFlag";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);

    EXPECT_EQ(WSError::WS_OK, session->UpdateWindowAnimationFlag(true));

    session->onWindowAnimationFlagChange_ = nullptr;
    EXPECT_EQ(WSError::WS_OK, session->UpdateWindowAnimationFlag(true));

    NotifyWindowAnimationFlagChangeFunc func = [](const bool flag) { return; };
    session->onWindowAnimationFlagChange_ = func;
    EXPECT_EQ(WSError::WS_OK, session->UpdateWindowAnimationFlag(true));
}

/**
 * @tc.name: SetForegroundInteractiveStatus
 * @tc.desc: SetForegroundInteractiveStatus function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetForegroundInteractiveStatus, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetForegroundInteractiveStatus";
    info.bundleName_ = "SetForegroundInteractiveStatus";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    session->SetSessionState(SessionState::STATE_FOREGROUND);
    EXPECT_NE(session, nullptr);
    session->toastSession_.clear();
    session->toastSession_.push_back(session);
    session->SetForegroundInteractiveStatus(false);
    session->toastSession_.clear();
    session->SetSessionState(SessionState::STATE_ACTIVE);
    session->toastSession_.push_back(session);
    session->SetForegroundInteractiveStatus(false);
    session->toastSession_.clear();
    session->SetSessionState(SessionState::STATE_CONNECT);
    session->toastSession_.push_back(session);
    session->SetForegroundInteractiveStatus(false);
    session->toastSession_.clear();
    session->SetSessionState(SessionState::STATE_ACTIVE);
    session->toastSession_.push_back(nullptr);
    session->SetForegroundInteractiveStatus(false);
    session->toastSession_.clear();
}

/**
 * @tc.name: HandleUpdatePropertyByAction
 * @tc.desc: HandleUpdatePropertyByAction function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleUpdatePropertyByAction, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HandleUpdatePropertyByAction";
    info.bundleName_ = "HandleUpdatePropertyByAction";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(nullptr, session);
    WSPropertyChangeAction action = WSPropertyChangeAction::ACTION_UPDATE_RECT;
    auto res = session->HandleUpdatePropertyByAction(nullptr, action);
    EXPECT_EQ(WMError::WM_ERROR_NULLPTR, res);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    res = session->HandleUpdatePropertyByAction(property, action);
    EXPECT_EQ(WMError::WM_DO_NOTHING, res);
    action = WSPropertyChangeAction::ACTION_UPDATE_FLAGS;
    res = session->HandleUpdatePropertyByAction(property, action);
    EXPECT_EQ(WMError::WM_OK, res);
    auto prop = session->GetSessionProperty();
    EXPECT_EQ(prop->GetSystemBarProperty(), property->GetSystemBarProperty());
}

/**
 * @tc.name: SetSystemWindowEnableDrag
 * @tc.desc: SetSystemWindowEnableDrag function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetSystemWindowEnableDrag, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetSystemWindowEnableDrag";
    info.bundleName_ = "SetSystemWindowEnableDrag";
    info.windowType_ = static_cast<uint32_t>(WindowType::WINDOW_TYPE_DESKTOP);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto ret = session->SetWindowEnableDragBySystem(true);
    EXPECT_EQ(WMError::WM_OK, ret);
}

/**
 * @tc.name: SetWindowEnableDragBySystem
 * @tc.desc: SetWindowEnableDragBySystem function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetWindowEnableDragBySystem, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetWindowEnableDrag";
    info.bundleName_ = "SetWindowEnableDrag";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto ret = session->SetWindowEnableDragBySystem(true);
    EXPECT_EQ(WMError::WM_OK, ret);
}

/**
 * @tc.name: HandleActionUpdateSetBrightness01
 * @tc.desc: HandleActionUpdateSetBrightness function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleActionUpdateSetBrightness01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HandleActionUpdateSetBrightness";
    info.bundleName_ = "HandleActionUpdateSetBrightness";
    info.windowType_ = static_cast<uint32_t>(WindowType::ABOVE_APP_SYSTEM_WINDOW_BASE);
    info.isSystem_ = true;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(nullptr, session);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    WSPropertyChangeAction action = WSPropertyChangeAction::ACTION_UPDATE_RECT;
    auto res = session->HandleActionUpdateSetBrightness(property, action);
    EXPECT_EQ(WMError::WM_OK, res);

    info.windowType_ = static_cast<uint32_t>(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<SceneSession> session1 = sptr<SceneSession>::MakeSptr(info, nullptr);
    res = session1->HandleActionUpdateSetBrightness(property, action);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_SESSION, res);

    info.isSystem_ = false;
    sptr<SceneSession> session2 = sptr<SceneSession>::MakeSptr(info, nullptr);
    session2->SetSessionState(SessionState::STATE_CONNECT);
    res = session2->HandleActionUpdateSetBrightness(property, action);
    EXPECT_EQ(WMError::WM_OK, res);

    sptr<SceneSession> session3 = sptr<SceneSession>::MakeSptr(info, nullptr);
    session3->SetSessionState(SessionState::STATE_CONNECT);
    float brightness = 1.0;
    property->SetBrightness(brightness);
    EXPECT_EQ(brightness, property->GetBrightness());
    EXPECT_EQ(WSError::WS_OK, session3->SetBrightness(brightness));
    res = session3->HandleActionUpdateSetBrightness(property, action);
    EXPECT_EQ(WMError::WM_OK, res);
    EXPECT_EQ(brightness, session3->GetBrightness());

    sptr<SceneSession> session4 = sptr<SceneSession>::MakeSptr(info, nullptr);
    session4->SetSessionState(SessionState::STATE_CONNECT);
    brightness = 0.8;
    property->SetBrightness(brightness);
    EXPECT_EQ(brightness, property->GetBrightness());
    res = session4->HandleActionUpdateSetBrightness(property, action);
    EXPECT_EQ(WMError::WM_OK, res);
    EXPECT_EQ(brightness, session4->GetBrightness());
    brightness = 1.0;
    EXPECT_EQ(WSError::WS_OK, session4->SetBrightness(brightness));
    EXPECT_EQ(brightness, session4->GetBrightness());
}

/**
 * @tc.name: HandleActionUpdateSetBrightness02
 * @tc.desc: WINDOW_TYPE_WALLET_SWIPE_CARD
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleActionUpdateSetBrightness02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HandleActionUpdateSetBrightness";
    info.bundleName_ = "HandleActionUpdateSetBrightness";
    info.windowType_ = static_cast<uint32_t>(WindowType::WINDOW_TYPE_WALLET_SWIPE_CARD);
    info.isSystem_ = false;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    session->SetSessionState(SessionState::STATE_CONNECT);
    WSPropertyChangeAction action = WSPropertyChangeAction::ACTION_UPDATE_SET_BRIGHTNESS;
    auto res = session->HandleActionUpdateSetBrightness(property, action);
    EXPECT_EQ(WMError::WM_OK, res);
}

/**
 * @tc.name: HandleActionUpdateMaximizeState
 * @tc.desc: HandleActionUpdateMaximizeState function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleActionUpdateMaximizeState, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HandleActionUpdateMaximizeState";
    info.bundleName_ = "HandleActionUpdateMaximizeState";
    info.windowType_ = static_cast<uint32_t>(WindowType::ABOVE_APP_SYSTEM_WINDOW_BASE);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    WSPropertyChangeAction action = WSPropertyChangeAction::ACTION_UPDATE_RECT;

    auto res = session->HandleActionUpdateMaximizeState(property, action);
    EXPECT_EQ(WMError::WM_OK, res);
    res = session->HandleActionUpdateMode(property, action);
    EXPECT_EQ(WMError::WM_OK, res);
    res = session->HandleActionUpdateAnimationFlag(property, action);
    EXPECT_EQ(WMError::WM_OK, res);
}

/**
 * @tc.name: SetUniqueDensityDpi
 * @tc.desc: SetUniqueDensityDpi function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetUniqueDensityDpi, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetUniqueDensityDpi";
    info.bundleName_ = "SetUniqueDensityDpi";
    info.windowType_ = static_cast<uint32_t>(WindowType::ABOVE_APP_SYSTEM_WINDOW_BASE);
    info.isSystem_ = true;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    session->sessionStage_ = nullptr;
    EXPECT_EQ(WMError::WM_ERROR_INVALID_SESSION, session->SetUniqueDensityDpi(true, 520));
    session->sessionInfo_.isSystem_ = false;
    session->state_ = SessionState::STATE_DISCONNECT;
    EXPECT_EQ(WMError::WM_ERROR_INVALID_SESSION, session->SetUniqueDensityDpi(true, 520));
    session->state_ = SessionState::STATE_CONNECT;
    EXPECT_EQ(WMError::WM_ERROR_NULLPTR, session->SetUniqueDensityDpi(true, 520));
    EXPECT_EQ(WMError::WM_ERROR_INVALID_PARAM, session->SetUniqueDensityDpi(true, 79));
    EXPECT_EQ(WMError::WM_ERROR_NULLPTR, session->SetUniqueDensityDpi(false, 79));

    session->sessionStage_ = sptr<SessionStageMocker>::MakeSptr();
    EXPECT_NE(nullptr, session->sessionStage_);
}

/**
 * @tc.name: UpdateAnimationSpeed
 * @tc.desc: UpdateAnimationSpeed function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateAnimationSpeed, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateAnimationSpeed";
    info.bundleName_ = "UpdateAnimationSpeed";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    session->sessionStage_ = nullptr;
    EXPECT_EQ(WMError::WM_ERROR_INVALID_SESSION, session->UpdateAnimationSpeed(2.0f));
    session->sessionInfo_.isSystem_ = false;
    session->state_ = SessionState::STATE_DISCONNECT;
    EXPECT_EQ(WMError::WM_ERROR_INVALID_SESSION, session->UpdateAnimationSpeed(2.0f));
    session->state_ = SessionState::STATE_CONNECT;
    EXPECT_EQ(WMError::WM_ERROR_NULLPTR, session->UpdateAnimationSpeed(2.0f));

    session->sessionStage_ = sptr<SessionStageMocker>::MakeSptr();
    EXPECT_NE(nullptr, session->sessionStage_);
    EXPECT_EQ(WMError::WM_OK, session->UpdateAnimationSpeed(2.0f));
}

/**
 * @tc.name: HandleActionUpdateWindowModeSupportType
 * @tc.desc: HandleActionUpdateWindowModeSupportType function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleActionUpdateWindowModeSupportType, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HandleActionUpdateWindowModeSupportType";
    info.bundleName_ = "HandleActionUpdateWindowModeSupportType";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
}

/**
 * @tc.name: UpdateUIParam
 * @tc.desc: UpdateUIParam function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateUIParam, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateUIParam";
    info.bundleName_ = "UpdateUIParam";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    session->isFocused_ = true;
    session->isVisible_ = false;
    uint32_t res = session->UpdateUIParam();
    ASSERT_EQ(0, res);
    ASSERT_EQ(false, session->postProcessFocusState_.enabled_);

    session->isFocused_ = true;
    session->isVisible_ = true;
    uint32_t res1 = session->UpdateUIParam();
    ASSERT_EQ(1, res1);
    ASSERT_EQ(true, session->postProcessFocusState_.enabled_);
}

/**
 * @tc.name: UpdateUIParamWithPcScenePanel01
 * @tc.desc: Test UpdateUIParam with PC scene panel and PC window in free multi window mode
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateUIParamWithPcScenePanel01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateUIParamWithPcScenePanel01";
    info.bundleName_ = "UpdateUIParamWithPcScenePanel01";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);

    session->SetPcScenePanel(true);
    session->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    session->systemConfig_.supportMultiWindowScreenSet_.insert(0);
    
    SessionUIParam uiParam;
    uiParam.interactive_ = true;
    uiParam.zOrder_ = 100;
    session->dirtyFlags_ = 0;
    
    uint32_t res = session->UpdateUIParam(uiParam);
    EXPECT_EQ(0, res & static_cast<uint32_t>(SessionUIDirtyFlag::Z_ORDER));
}

/**
 * @tc.name: UpdateUIParamWithPcScenePanel02
 * @tc.desc: Test UpdateUIParam with non-PC scene panel
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateUIParamWithPcScenePanel02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateUIParamWithPcScenePanel02";
    info.bundleName_ = "UpdateUIParamWithPcScenePanel02";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);

    session->SetPcScenePanel(false);
    session->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    session->systemConfig_.supportMultiWindowScreenSet_.insert(0);
    
    SessionUIParam uiParam;
    uiParam.interactive_ = true;
    uiParam.zOrder_ = 100;
    session->dirtyFlags_ = 0;
    
    uint32_t res = session->UpdateUIParam(uiParam);
    EXPECT_NE(0, res & static_cast<uint32_t>(SessionUIDirtyFlag::Z_ORDER));
}

/**
 * @tc.name: UpdateUIParamWithPcScenePanel03
 * @tc.desc: Test UpdateUIParam with PC scene panel but non-PC window
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateUIParamWithPcScenePanel03, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateUIParamWithPcScenePanel03";
    info.bundleName_ = "UpdateUIParamWithPcScenePanel03";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);

    session->SetPcScenePanel(true);
    session->systemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    session->systemConfig_.supportMultiWindowScreenSet_.insert(0);
    
    SessionUIParam uiParam;
    uiParam.interactive_ = true;
    uiParam.zOrder_ = 100;
    session->dirtyFlags_ = 0;
    
    uint32_t res = session->UpdateUIParam(uiParam);
    EXPECT_NE(0, res & static_cast<uint32_t>(SessionUIDirtyFlag::Z_ORDER));
}

/**
 * @tc.name: UpdateUIParamWithPcScenePanel04
 * @tc.desc: Test UpdateUIParam with PC scene panel and PC window but not in free multi window
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateUIParamWithPcScenePanel04, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateUIParamWithPcScenePanel04";
    info.bundleName_ = "UpdateUIParamWithPcScenePanel04";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);

    session->SetPcScenePanel(true);
    session->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    session->systemConfig_.supportMultiWindowScreenSet_.clear();
    
    SessionUIParam uiParam;
    uiParam.interactive_ = true;
    uiParam.zOrder_ = 100;
    session->dirtyFlags_ = 0;
    
    uint32_t res = session->UpdateUIParam(uiParam);
    EXPECT_NE(0, res & static_cast<uint32_t>(SessionUIDirtyFlag::Z_ORDER));
}

/**
 * @tc.name: UpdateVisibilityInner
 * @tc.desc: UpdateVisibilityInner function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateVisibilityInner, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateVisibilityInner";
    info.bundleName_ = "UpdateVisibilityInner";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    session->isVisible_ = true;
    ASSERT_EQ(false, session->UpdateVisibilityInner(true));
}

/**
 * @tc.name: UpdateInteractiveInner
 * @tc.desc: UpdateInteractiveInner function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateInteractiveInner, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateInteractiveInner";
    info.bundleName_ = "UpdateInteractiveInner";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    session->foregroundInteractiveStatus_.store(true);
    ASSERT_EQ(false, session->UpdateInteractiveInner(true));
    ASSERT_EQ(true, session->UpdateInteractiveInner(false));
}

/**
 * @tc.name: IsAnco
 * @tc.desc: IsAnco function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, IsAnco, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "IsAnco";
    info.bundleName_ = "IsAnco";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    bool res = session->IsAnco();
    EXPECT_EQ(res, false);

    session->collaboratorType_ = CollaboratorType::RESERVE_TYPE;
    res = session->IsAnco();
    EXPECT_EQ(res, true);
}

/**
 * @tc.name: ProcessUpdatePropertyByAction
 * @tc.desc: ProcessUpdatePropertyByAction function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, ProcessUpdatePropertyByAction, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "ProcessUpdatePropertyByAction";
    info.bundleName_ = "ProcessUpdatePropertyByAction";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    EXPECT_NE(property, nullptr);

    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_KEEP_SCREEN_ON);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_FOCUSABLE);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_TOUCHABLE);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_SET_BRIGHTNESS);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_ORIENTATION);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_PRIVACY_MODE);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_SYSTEM_PRIVACY_MODE);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_SNAPSHOT_SKIP);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_MAXIMIZE_STATE);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_OTHER_PROPS);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_STATUS_PROPS);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_NAVIGATION_INDICATOR_PROPS);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_FLAGS);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_MODE);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_ANIMATION_FLAG);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_TOUCH_HOT_AREA);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_DECOR_ENABLE);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_WINDOW_LIMITS);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_DRAGENABLED);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_RAISEENABLED);
    session->ProcessUpdatePropertyByAction(property,
                                           WSPropertyChangeAction::ACTION_UPDATE_HIDE_NON_SYSTEM_FLOATING_WINDOWS);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_TEXTFIELD_AVOID_INFO);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_WINDOW_MASK);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_TOPMOST);
    session->ProcessUpdatePropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_MODE_SUPPORT_INFO);
}

/**
 * @tc.name: HandleActionUpdateTurnScreenOn
 * @tc.desc: HandleActionUpdateTurnScreenOn function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleActionUpdateTurnScreenOn, TestSize.Level0)
{
    SessionInfo info;
    info.abilityName_ = "HandleActionUpdateTurnScreenOn";
    info.bundleName_ = "HandleActionUpdateTurnScreenOn";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    EXPECT_NE(property, nullptr);

    auto res = session->HandleActionUpdateTurnScreenOn(property, WSPropertyChangeAction::ACTION_UPDATE_TURN_SCREEN_ON);
    EXPECT_EQ(res, WMError::WM_OK);

    property->SetTurnScreenOn(true);
    res = session->HandleActionUpdateTurnScreenOn(property, WSPropertyChangeAction::ACTION_UPDATE_TURN_SCREEN_ON);
    EXPECT_EQ(res, WMError::WM_OK);
}

/**
 * @tc.name: HandleActionUpdatePrivacyMode1
 * @tc.desc: HandleActionUpdatePrivacyMode1
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleActionUpdatePrivacyMode1, TestSize.Level0)
{
    SessionInfo info;
    info.abilityName_ = "HandleActionUpdatePrivacyMode1";
    info.bundleName_ = "HandleActionUpdatePrivacyMode1";
    info.windowType_ = static_cast<uint32_t>(WindowType::APP_MAIN_WINDOW_BASE);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    EXPECT_NE(session->property_, nullptr);
    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    session->SetSurfaceNode(surfaceNode);
    session->property_->SetPrivacyMode(false);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetPrivacyMode(true);
    auto res = session->HandleActionUpdatePrivacyMode(property, WSPropertyChangeAction::ACTION_UPDATE_PRIVACY_MODE);
    EXPECT_EQ(WMError::WM_OK, res);
    EXPECT_EQ(true, session->property_->GetPrivacyMode());
}

/**
 * @tc.name: HandleActionUpdatePrivacyMode2
 * @tc.desc: HandleActionUpdatePrivacyMode2
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleActionUpdatePrivacyMode2, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HandleActionUpdatePrivacyMode2";
    info.bundleName_ = "HandleActionUpdatePrivacyMode2";
    info.windowType_ = static_cast<uint32_t>(WindowType::APP_MAIN_WINDOW_BASE);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    EXPECT_NE(session->property_, nullptr);
    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    session->SetSurfaceNode(surfaceNode);
    session->property_->SetPrivacyMode(true);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetPrivacyMode(false);
    auto res = session->HandleActionUpdatePrivacyMode(property, WSPropertyChangeAction::ACTION_UPDATE_PRIVACY_MODE);
    EXPECT_EQ(WMError::WM_OK, res);
    EXPECT_EQ(false, session->property_->GetPrivacyMode());
}

/**
 * @tc.name: UpdateClientRect01
 * @tc.desc: UpdateClientRect
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateClientRect01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateClientRect01";
    info.bundleName_ = "UpdateClientRect01";
    info.windowType_ = static_cast<uint32_t>(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);

    WSRect rect = { 0, 0, 0, 0 };
    EXPECT_EQ(session->UpdateClientRect(rect), WSError::WS_OK);

    session->SetClientRect(rect);
    rect.posX_ = 100;
    rect.posY_ = 100;
    rect.width_ = 800;
    rect.height_ = 800;
    EXPECT_EQ(session->UpdateClientRect(rect), WSError::WS_OK);

    session->SetClientRect(rect);
    EXPECT_EQ(session->UpdateClientRect(rect), WSError::WS_OK);
}

/**
 * @tc.name: ResetSizeChangeReasonIfDirty
 * @tc.desc: ResetSizeChangeReasonIfDirty
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, ResetSizeChangeReasonIfDirty, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "ResetSizeChangeReasonIfDirty";
    info.bundleName_ = "ResetSizeChangeReasonIfDirty";
    info.windowType_ = static_cast<uint32_t>(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);

    session->UpdateSizeChangeReason(SizeChangeReason::DRAG);
    session->ResetDirtyFlags();
    session->ResetSizeChangeReasonIfDirty();
    EXPECT_EQ(session->GetSizeChangeReason(), SizeChangeReason::DRAG);

    session->dirtyFlags_ |= static_cast<uint32_t>(SessionUIDirtyFlag::RECT);
    session->ResetSizeChangeReasonIfDirty();
    EXPECT_EQ(session->GetSizeChangeReason(), SizeChangeReason::DRAG);

    session->UpdateSizeChangeReason(SizeChangeReason::MOVE);
    session->ResetSizeChangeReasonIfDirty();
    EXPECT_EQ(session->GetSizeChangeReason(), SizeChangeReason::UNDEFINED);
}

/**
 * @tc.name: HandleMoveDragSurfaceNode
 * @tc.desc: HandleMoveDragSurfaceNode Test
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleMoveDragSurfaceNode, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HandleMoveDragSurfaceNode";
    info.bundleName_ = "HandleMoveDragSurfaceNode";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    EXPECT_NE(property, nullptr);

    session->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(session));
    EXPECT_NE(session->moveDragController_, nullptr);

    session->HandleMoveDragSurfaceNode(SizeChangeReason::DRAG_START);
    session->HandleMoveDragSurfaceNode(SizeChangeReason::DRAG);
    session->HandleMoveDragSurfaceNode(SizeChangeReason::DRAG_MOVE);
    session->HandleMoveDragSurfaceNode(SizeChangeReason::DRAG_END);
}

/**
 * @tc.name: HandleMoveDragSurfaceNodeRemoveCloneNode
 * @tc.desc: HandleMoveDragSurfaceNodeRemoveCloneNode Test
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleMoveDragSurfaceNodeRemoveCloneNode, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HandleMoveDragSurfaceNodeRemoveCloneNode";
    info.bundleName_ = "HandleMoveDragSurfaceNodeRemoveCloneNode";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    sceneSession->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(sceneSession));
    EXPECT_NE(sceneSession->moveDragController_, nullptr);
    sceneSession->moveDragController_->startDisplayId_ = 0;
    sceneSession->GetSessionProperty()->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    // create surfacenode
    struct RSSurfaceNodeConfig rsSurfaceNodeConfig;
    rsSurfaceNodeConfig.SurfaceNodeName = info.abilityName_;
    RSSurfaceNodeType rsSurfaceNodeType = RSSurfaceNodeType::DEFAULT;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(rsSurfaceNodeConfig, rsSurfaceNodeType);
    sceneSession->SetSurfaceNode(surfaceNode);
    // set displayId to moveDrag map
    sceneSession->moveDragController_->overlappedDisplayIds_.insert(0);
    sceneSession->moveDragController_->overlappedDisplayIds_.insert(1001);
    // register FindScenePanelRsNodeByZOrderFunc to get drag mounted node
    sceneSession->SetFindScenePanelRsNodeByZOrderFunc([this](uint64_t screenId, uint32_t targetZOrder) {
        return CreateRSSurfaceNode();
    });
    
    // Constructing origin screen rect information
    auto originScreenId = 0;
    ScreenProperty originScreenProperty;
    originScreenProperty.SetStartX(0);
    originScreenProperty.SetStartY(0);
    originScreenProperty.SetBounds({{0, 0, 1000, 1000}, 10.0f, 10.0f});
    originScreenProperty.SetScreenType(ScreenType::REAL);
    sptr<ScreenSession> originScreenSession =
        sptr<ScreenSession>::MakeSptr(originScreenId, originScreenProperty, originScreenId);
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.emplace(0, originScreenSession);

    // set original position Z
    sceneSession->moveDragController_->originalPositionZ_ = 100;
    // set same screen
    sceneSession->moveDragController_->endDisplayId_ = 0;
    // test func
    sceneSession->HandleMoveDragSurfaceNode(SizeChangeReason::DRAG_END);
    EXPECT_EQ(surfaceNode->GetStagingProperties().GetPositionZ(), 100);

    // set original position Z
    sceneSession->moveDragController_->originalPositionZ_ = 200;
    // set different screen
    sceneSession->moveDragController_->endDisplayId_ = 1001;
    // test func
    sceneSession->HandleMoveDragSurfaceNode(SizeChangeReason::DRAG_END);
    EXPECT_EQ(surfaceNode->GetStagingProperties().GetPositionZ(), 200);
}

// RAII guard that inserts mock cross-display screens into the process-global
// screenSessionMap_ on construction and removes them on destruction, so the
// global state is restored even when an ASSERT fails mid-test.
class CrossDisplayDragScreensGuard {
public:
    CrossDisplayDragScreensGuard(ScreenId originScreenId, ScreenId destScreenId)
        : originScreenId_(originScreenId), destScreenId_(destScreenId)
    {
        ScreenProperty originScreenProperty;
        originScreenProperty.SetStartX(0);
        originScreenProperty.SetStartY(0);
        originScreenProperty.SetBounds({{0, 0, 1000, 1000}, 10.0f, 10.0f});
        originScreenProperty.SetScreenType(ScreenType::REAL);
        sptr<ScreenSession> originScreenSession =
            sptr<ScreenSession>::MakeSptr(originScreenId_, originScreenProperty, originScreenId_);
        originScreenSession->SetScreenCombination(ScreenCombination::SCREEN_MAIN);
        ScreenSessionManagerClient::GetInstance().screenSessionMap_[originScreenId_] = originScreenSession;

        ScreenProperty destScreenProperty;
        destScreenProperty.SetStartX(1000);
        destScreenProperty.SetStartY(0);
        destScreenProperty.SetBounds({{1000, 0, 1000, 1000}, 10.0f, 10.0f});
        destScreenProperty.SetScreenType(ScreenType::REAL);
        sptr<ScreenSession> destScreenSession =
            sptr<ScreenSession>::MakeSptr(destScreenId_, destScreenProperty, destScreenId_);
        destScreenSession->SetScreenCombination(ScreenCombination::SCREEN_EXTEND);
        ScreenSessionManagerClient::GetInstance().screenSessionMap_[destScreenId_] = destScreenSession;
    }
    ~CrossDisplayDragScreensGuard()
    {
        ScreenSessionManagerClient::GetInstance().screenSessionMap_.erase(originScreenId_);
        ScreenSessionManagerClient::GetInstance().screenSessionMap_.erase(destScreenId_);
    }
private:
    ScreenId originScreenId_ = DISPLAY_ID_INVALID;
    ScreenId destScreenId_ = DISPLAY_ID_INVALID;
};

void AssertDragMovePositionZ(sptr<SceneSession>& session, std::shared_ptr<RSSurfaceNode>& surfaceNode,
    ScreenId destScreenId, float expectedZ)
{
    // GetWindowDragMoveMountedNode posts its find task to the main event runner; start it so the
    // task can run instead of timing out (which would skip the PositionZ update).
    auto mainRunner = AppExecFwk::EventRunner::GetMainEventRunner();
    ASSERT_NE(mainRunner, nullptr);
    std::thread runnerThread([mainRunner] { mainRunner->Run(); });
    auto runnerReady = std::make_shared<std::atomic<bool>>(false);
    auto readyHandler = std::make_shared<AppExecFwk::EventHandler>(mainRunner);
    EXPECT_NE(readyHandler, nullptr);
    if (readyHandler) {
        readyHandler->PostTask([runnerReady] { runnerReady->store(true); },
            "WaitRunnerReadyPositionZ", 0, AppExecFwk::EventQueue::Priority::IMMEDIATE);
    }
    int32_t waitCount = 0;
    const int32_t maxWaitCount = 3000;
    while (!runnerReady->load() && waitCount < maxWaitCount) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        waitCount++;
    }
    EXPECT_TRUE(runnerReady->load());

    // target rect overlaps dest screen so CollectNewOverlappedDisplayIds returns destScreenId
    session->moveDragController_->globalScreenRectMap_.clear();
    session->moveDragController_->globalScreenRectMap_.emplace(destScreenId, WSRect{1000, 0, 1000, 1000});
    // reset so CollectNewOverlappedDisplayIds treats destScreenId as new
    session->moveDragController_->overlappedDisplayIds_.clear();
    session->moveDragController_->moveDragProperty_.targetRect_ = {1000, 0, 100, 100};
    session->moveDragController_->startDisplayOffsetX_ = 0;
    session->moveDragController_->startDisplayOffsetY_ = 0;
    session->HandleMoveDragSurfaceNode(SizeChangeReason::DRAG_MOVE);

    mainRunner->Stop();
    runnerThread.join();
    EXPECT_FLOAT_EQ(surfaceNode->GetStagingProperties().GetPositionZ(), expectedZ);
}

/**
 * @tc.name: HandleMoveDragSurfaceNodeFloatSubWindowPositionZ
 * @tc.desc: Verify PositionZ uses MOVE_DRAG_POSITION_Z_FLOAT_WINDOW for float window's sub window
 *          during cross-display drag.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleMoveDragSurfaceNodeFloatSubWindowPositionZ, TestSize.Level1)
{
    // use non-conflicting test screen ids; the guard restores the global map on scope exit
    ScreenId originScreenId = 9000;
    ScreenId destScreenId = 9001;
    CrossDisplayDragScreensGuard screensGuard(originScreenId, destScreenId);

    // sub window whose parent is a float window
    SessionInfo floatParentInfo;
    floatParentInfo.abilityName_ = "FloatParent";
    floatParentInfo.bundleName_ = "FloatParentBundle";
    sptr<SceneSession> floatParentSession = sptr<SceneSession>::MakeSptr(floatParentInfo, nullptr);
    ASSERT_NE(floatParentSession, nullptr);
    floatParentSession->property_ = sptr<WindowSessionProperty>::MakeSptr();
    floatParentSession->property_->SetWindowType(WindowType::WINDOW_TYPE_FLOAT);

    SessionInfo subInfo;
    subInfo.abilityName_ = "FloatSubWindow";
    subInfo.bundleName_ = "FloatSubWindowBundle";
    sptr<SceneSession> subSession = sptr<SceneSession>::MakeSptr(subInfo, nullptr);
    ASSERT_NE(subSession, nullptr);
    subSession->property_ = sptr<WindowSessionProperty>::MakeSptr();
    subSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    subSession->SetParentSession(floatParentSession);
    subSession->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(subSession));
    ASSERT_NE(subSession->moveDragController_, nullptr);
    subSession->moveDragController_->startDisplayId_ = originScreenId;

    struct RSSurfaceNodeConfig subNodeConfig;
    subNodeConfig.SurfaceNodeName = subInfo.abilityName_;
    std::shared_ptr<RSSurfaceNode> subSurfaceNode =
        RSSurfaceNode::Create(subNodeConfig, RSSurfaceNodeType::DEFAULT);
    subSession->SetSurfaceNode(subSurfaceNode);
    subSession->SetFindScenePanelRsNodeByZOrderFunc([this](uint64_t screenId, uint32_t targetZOrder) {
        return CreateRSSurfaceNode();
    });

    // float window's sub window should use MOVE_DRAG_POSITION_Z_FLOAT_WINDOW (925.5)
    AssertDragMovePositionZ(subSession, subSurfaceNode, destScreenId, 925.5f);
}

/**
 * @tc.name: HandleMoveDragSurfaceNodeMainWindowPositionZ
 * @tc.desc: Verify PositionZ uses MOVE_DRAG_POSITION_Z for normal main window during cross-display drag.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleMoveDragSurfaceNodeMainWindowPositionZ, TestSize.Level1)
{
    // use non-conflicting test screen ids; the guard restores the global map on scope exit
    ScreenId originScreenId = 9000;
    ScreenId destScreenId = 9001;
    CrossDisplayDragScreensGuard screensGuard(originScreenId, destScreenId);

    // normal main window
    SessionInfo mainInfo;
    mainInfo.abilityName_ = "MainWindow";
    mainInfo.bundleName_ = "MainWindowBundle";
    sptr<SceneSession> mainSession = sptr<SceneSession>::MakeSptr(mainInfo, nullptr);
    ASSERT_NE(mainSession, nullptr);
    mainSession->GetSessionProperty()->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    mainSession->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(mainSession));
    ASSERT_NE(mainSession->moveDragController_, nullptr);
    mainSession->moveDragController_->startDisplayId_ = originScreenId;

    struct RSSurfaceNodeConfig mainNodeConfig;
    mainNodeConfig.SurfaceNodeName = mainInfo.abilityName_;
    std::shared_ptr<RSSurfaceNode> mainSurfaceNode =
        RSSurfaceNode::Create(mainNodeConfig, RSSurfaceNodeType::DEFAULT);
    mainSession->SetSurfaceNode(mainSurfaceNode);
    mainSession->SetFindScenePanelRsNodeByZOrderFunc([this](uint64_t screenId, uint32_t targetZOrder) {
        return CreateRSSurfaceNode();
    });

    // normal main window should use MOVE_DRAG_POSITION_Z (100.5)
    AssertDragMovePositionZ(mainSession, mainSurfaceNode, destScreenId, 100.5f);
}

/**
 * @tc.name: GetWindowDragMoveMountedNodeSync
 * @tc.desc: GetWindowDragMoveMountedNode posted to running main event runner
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, GetWindowDragMoveMountedNodeSync, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetWindowDragMoveMountedNodeSync";
    info.bundleName_ = "GetWindowDragMoveMountedNodeSync";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->SetFindScenePanelRsNodeByZOrderFunc([this](uint64_t screenId, uint32_t targetZOrder) {
        return CreateRSSurfaceNode();
    });
    auto mainRunner = AppExecFwk::EventRunner::GetMainEventRunner();
    ASSERT_NE(mainRunner, nullptr);
    std::thread runnerThread([mainRunner] { mainRunner->Run(); });
    auto isRunnerReady = std::make_shared<std::atomic<bool>>(false);
    auto eventHandler = std::make_shared<AppExecFwk::EventHandler>(mainRunner);
    ASSERT_NE(eventHandler, nullptr);
    bool postResult = eventHandler->PostTask([isRunnerReady] { isRunnerReady->store(true); },
        "WaitRunnerRunningSyncTest", 0, AppExecFwk::EventQueue::Priority::IMMEDIATE);
    ASSERT_TRUE(postResult);
    int32_t waitCount = 0;
    const int32_t maxWaitCount = 3000;
    while (!isRunnerReady->load() && waitCount < maxWaitCount) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        waitCount++;
    }
    ASSERT_TRUE(isRunnerReady->load());
    auto rsNode = sceneSession->GetWindowDragMoveMountedNode(0, 0);
    EXPECT_NE(rsNode, nullptr);
    mainRunner->Stop();
    runnerThread.join();
}

/**
 * @tc.name: GetWindowDragMoveMountedNodeTimeout
 * @tc.desc: GetWindowDragMoveMountedNode returns null when main thread is busy until timeout
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, GetWindowDragMoveMountedNodeTimeout, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetWindowDragMoveMountedNodeTimeout";
    info.bundleName_ = "GetWindowDragMoveMountedNodeTimeout";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->SetFindScenePanelRsNodeByZOrderFunc([this](uint64_t screenId, uint32_t targetZOrder) {
        return CreateRSSurfaceNode();
    });
    auto mainRunner = AppExecFwk::EventRunner::GetMainEventRunner();
    ASSERT_NE(mainRunner, nullptr);
    std::thread runnerThread([mainRunner] { mainRunner->Run(); });
    auto isRunnerReady = std::make_shared<std::atomic<bool>>(false);
    auto eventHandler = std::make_shared<AppExecFwk::EventHandler>(mainRunner);
    ASSERT_NE(eventHandler, nullptr);
    bool postResult = eventHandler->PostTask([isRunnerReady] { isRunnerReady->store(true); },
        "WaitRunnerRunningTimeoutTest", 0, AppExecFwk::EventQueue::Priority::IMMEDIATE);
    ASSERT_TRUE(postResult);
    int32_t waitCount = 0;
    const int32_t maxWaitCount = 3000;
    while (!isRunnerReady->load() && waitCount < maxWaitCount) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        waitCount++;
    }
    ASSERT_TRUE(isRunnerReady->load());
    postResult = eventHandler->PostTask(
        [] { std::this_thread::sleep_for(std::chrono::milliseconds(1500)); },
        "OccupyMainThreadTimeoutTest", 0, AppExecFwk::EventQueue::Priority::IMMEDIATE);
    ASSERT_TRUE(postResult);
    auto startTime = std::chrono::steady_clock::now();
    auto rsNode = sceneSession->GetWindowDragMoveMountedNode(0, 0);
    auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - startTime).count();
    EXPECT_EQ(rsNode, nullptr);
    EXPECT_GE(elapsedMs, 900);
    EXPECT_LE(elapsedMs, 5000);
    mainRunner->Stop();
    runnerThread.join();
}

/**
 * @tc.name: HandleMoveDragSurfaceBounds
 * @tc.desc: HandleMoveDragSurfaceBounds Test
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleMoveDragSurfaceBounds, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HandleMoveDragSurfaceBounds";
    info.bundleName_ = "HandleMoveDragSurfaceBounds";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    session->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(session));
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    WSRect preRect = { 0, 0, 50, 50 };
    WSRect rect = { 0, 0, 100, 100 };
    WSRect globalRect = { 0, 0, 100, 100 };

    auto mockVsyncStation = std::make_shared<MockVsyncStation>();
    EXPECT_CALL(*mockVsyncStation, RequestVsync(_))
        .WillRepeatedly(Invoke([](const std::shared_ptr<VsyncCallback>& callback) {
            ASSERT_NE(callback, nullptr);
            callback->onCallback(1, 1);
        }));
    session->SetVsyncStation(mockVsyncStation);
    ASSERT_NE(nullptr, session->vsyncStation_);

    session->SetSessionRect(preRect);
    EXPECT_EQ(preRect, session->GetSessionRect());
    session->keyFramePolicy_.running_ = true;
    session->keyFrameCloneNode_ = RSWindowKeyFrameNode::Create();
    session->HandleMoveDragSurfaceBounds(rect, globalRect, SizeChangeReason::DRAG_MOVE);
    EXPECT_EQ(preRect, session->GetSessionRect());
    session->HandleMoveDragSurfaceBounds(rect, globalRect, SizeChangeReason::DRAG);
    EXPECT_EQ(rect, session->GetSessionRect());

    session->keyFramePolicy_.running_ = false;
    session->HandleMoveDragSurfaceBounds(rect, globalRect, SizeChangeReason::DRAG_END);
    session->HandleMoveDragSurfaceBounds(rect, globalRect, SizeChangeReason::DRAG);
    EXPECT_EQ(rect, session->GetSessionRect());
}

/**
 * @tc.name: HandleMoveDragSurfaceBounds02
 * @tc.desc: HandleMoveDragSurfaceBounds for interrupted
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleMoveDragSurfaceBounds02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HandleMoveDragSurfaceBounds02";
    info.bundleName_ = "HandleMoveDragSurfaceBounds02";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    session->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(session));
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    WSRect preRect = { 0, 0, 50, 50 };
    WSRect rect = { 0, 0, 100, 100 };
    WSRect globalRect = { 0, 0, 100, 100 };

    auto mockVsyncStation = std::make_shared<MockVsyncStation>();
    EXPECT_CALL(*mockVsyncStation, RequestVsync(_))
        .WillRepeatedly(Invoke([](const std::shared_ptr<VsyncCallback>& callback) {
            ASSERT_NE(callback, nullptr);
            callback->onCallback(1, 1);
        }));
    session->SetVsyncStation(mockVsyncStation);
    ASSERT_NE(nullptr, session->vsyncStation_);

    session->SetSessionRect(preRect);
    EXPECT_EQ(preRect, session->GetSessionRect());
    session->keyFramePolicy_.running_ = false;
    session->moveDragController_->SetStartDragFlag(false);
    session->HandleMoveDragSurfaceBounds(rect, globalRect, SizeChangeReason::DRAG_END);
    session->HandleMoveDragSurfaceBounds(rect, globalRect, SizeChangeReason::DRAG);
    EXPECT_EQ(rect, session->GetSessionRect());
    EXPECT_EQ(false, session->moveDragController_->GetStartDragFlag());

    session->moveDragController_->SetStartDragFlag(true);
    session->HandleMoveDragSurfaceBounds(rect, globalRect, SizeChangeReason::DRAG);
    EXPECT_EQ(rect, session->GetSessionRect());
    session->HandleMoveDragSurfaceBounds(rect, globalRect, SizeChangeReason::DRAG_END);
    EXPECT_EQ(true, session->moveDragController_->GetStartDragFlag());
}

/**
 * @tc.name: HandleMoveDragSurfaceBounds03
 * @tc.desc: HandleMoveDragSurfaceBounds for fold pc
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleMoveDragSurfaceBounds03, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HandleMoveDragSurfaceBounds03";
    info.bundleName_ = "HandleMoveDragSurfaceBounds03";
    sptr<MainSession> session = sptr<MainSession>::MakeSptr(info, nullptr);
    session->SetScreenId(0);
    session->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(session));
    session->moveDragController_->moveDragProperty_.pointerType_ = MMI::PointerEvent::SOURCE_TYPE_TOUCHSCREEN;
    session->moveDragController_->SetStartDragFlag(true);
    ASSERT_NE(session->pcFoldScreenController_, nullptr);
    auto oldDisplayId = PcFoldScreenManager::GetInstance().displayId_;
    auto oldScreenFoldStatus = PcFoldScreenManager::GetInstance().screenFoldStatus_;
    PcFoldScreenManager::GetInstance().displayId_ = session->GetScreenId();
    PcFoldScreenManager::GetInstance().screenFoldStatus_ = SuperFoldStatus::HALF_FOLDED;
    WSRect rect = { 0, 0, 100, 100 };
    WSRect globalRect = { 0, 0, 100, 100 };
    session->HandleMoveDragSurfaceBounds(rect, globalRect, SizeChangeReason::DRAG_END);
    EXPECT_EQ(session->moveDragController_->GetStartDragFlag(), true);
    session->HandleMoveDragSurfaceBounds(rect, globalRect, SizeChangeReason::DRAG_MOVE);
    EXPECT_EQ(session->moveDragController_->GetStartDragFlag(), true);
    PcFoldScreenManager::GetInstance().displayId_ = oldDisplayId;
    PcFoldScreenManager::GetInstance().screenFoldStatus_ = oldScreenFoldStatus;
}

/**
 * @tc.name: NotifyDragStartWithoutWaitingForVsync
 * @tc.desc: Send drag start once with the target rect in both resize modes.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, NotifyDragStartWithoutWaitingForVsync, TestSize.Level1)
{
    const WSRect initialRect = {0, 0, 100, 100};
    const WSRect adjustedRect = {0, 0, 120, 120};
    const struct {
        bool keyFrameRunning;
        WSRect targetRect;
    } cases[] = {
        {false, initialRect},
        {false, adjustedRect},
        {true, adjustedRect},
    };
    for (const auto& testCase : cases) {
        SCOPED_TRACE(testCase.targetRect.ToString());
        SCOPED_TRACE(testCase.keyFrameRunning);
        auto session = sptr<SceneSession>::MakeSptr(SessionInfo{}, nullptr);
        session->handler_ = nullptr;
        session->SetSessionState(SessionState::STATE_CONNECT);
        session->SetSessionRect(initialRect);
        session->keyFramePolicy_.running_ = testCase.keyFrameRunning;
        session->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(session));
        auto stage = sptr<SessionStageMocker>::MakeSptr();
        session->sessionStage_ = stage;
        auto vsyncStation = std::make_shared<MockVsyncStation>();
        session->SetVsyncStation(vsyncStation);
        EXPECT_CALL(*vsyncStation, RequestVsync(_)).Times(0);
        EXPECT_CALL(*stage, UpdateRect(testCase.targetRect, SizeChangeReason::DRAG_START, _, _))
            .WillOnce(Return(WSError::WS_OK));

        session->moveDragController_->UpdateTargetRect(SizeChangeReason::DRAG_START, testCase.targetRect);
        session->OnMoveDragCallback(SizeChangeReason::DRAG_START);
        EXPECT_EQ(session->GetSessionRect(), testCase.targetRect);
        EXPECT_TRUE(session->IsDirtyDragWindow());
        EXPECT_FALSE(session->notifyDragRectOnVsync_);
    }
}

/**
 * @tc.name: SetNotifyVisibleChangeFunc
 * @tc.desc: SetNotifyVisibleChangeFunc Test
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetNotifyVisibleChangeFunc, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "test";
    info.bundleName_ = "test";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);

    session->SetNotifyVisibleChangeFunc([](int32_t persistentId) {});
    EXPECT_NE(session->notifyVisibleChangeFunc_, nullptr);
}

/**
 * @tc.name: NotifyServerToUpdateRect01
 * @tc.desc: NotifyServerToUpdateRect01 Test
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, NotifyServerToUpdateRect01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "NotifyServerToUpdateRect01";
    info.bundleName_ = "NotifyServerToUpdateRect01";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);

    session->foregroundInteractiveStatus_.store(true);
    EXPECT_EQ(session->GetForegroundInteractiveStatus(), true);

    SessionUIParam uiParam;
    EXPECT_EQ(session->NotifyServerToUpdateRect(uiParam, SizeChangeReason::UNDEFINED), false);

    uiParam.rect_ = { 100, 100, 200, 200 };
    session->SetNeedSyncSessionRect(false);
    EXPECT_EQ(session->NotifyServerToUpdateRect(uiParam, SizeChangeReason::UNDEFINED), false); // not sync
    EXPECT_NE(session->GetSessionRect(), uiParam.rect_);

    uiParam.needSync_ = false;
    EXPECT_EQ(session->NotifyServerToUpdateRect(uiParam, SizeChangeReason::UNDEFINED), false); // not sync
    EXPECT_NE(session->GetSessionRect(), uiParam.rect_);

    uiParam.needSync_ = true;
    session->SetNeedSyncSessionRect(true); // sync first
    EXPECT_EQ(session->NotifyServerToUpdateRect(uiParam, SizeChangeReason::UNDEFINED), true);
    EXPECT_EQ(session->GetSessionRect(), uiParam.rect_);

    session->SetClientRect(session->GetSessionRect());
    EXPECT_EQ(session->NotifyServerToUpdateRect(uiParam, SizeChangeReason::UNDEFINED), false); // skip same rect
}

/**
 * @tc.name: MoveUnderInteriaAndNotifyRectChange
 * @tc.desc: test func: MoveUnderInteriaAndNotifyRectChange
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, MoveUnderInteriaAndNotifyRectChange, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "MoveUnderInteriaAndNotifyRectChange";
    info.bundleName_ = "MoveUnderInteriaAndNotifyRectChange";
    info.screenId_ = 0;
    sptr<MainSession> mainSession = sptr<MainSession>::MakeSptr(info, nullptr);
    ASSERT_NE(mainSession->pcFoldScreenController_, nullptr);
    auto controller = mainSession->pcFoldScreenController_;
    WSRect rect = { 0, 0, 100, 100 };
    EXPECT_FALSE(mainSession->MoveUnderInteriaAndNotifyRectChange(rect, SizeChangeReason::DRAG_END));
    PcFoldScreenManager::GetInstance().UpdateFoldScreenStatus(
        0, SuperFoldStatus::HALF_FOLDED, { 0, 0, 2472, 1648 }, { 0, 1648, 2472, 1648 }, { 0, 1624, 2472, 1648 });
    PcFoldScreenManager::GetInstance().vpr_ = 1.7f;

    WSRect rect0 = { 100, 100, 400, 400 };
    WSRect rect1 = { 100, 500, 400, 400 };

    // throw
    controller->RecordStartMoveRect(rect0, false);
    controller->RecordMoveRects(rect0);
    usleep(10000);
    rect = rect1;
    controller->RecordMoveRects(rect);
    EXPECT_TRUE(mainSession->MoveUnderInteriaAndNotifyRectChange(rect, SizeChangeReason::DRAG_END));

    // throw full screen
    usleep(100000);
    controller->RecordStartMoveRect(rect0, true);
    controller->RecordMoveRects(rect0);
    usleep(10000);
    rect = rect1;
    controller->RecordMoveRects(rect);
    EXPECT_TRUE(mainSession->MoveUnderInteriaAndNotifyRectChange(rect, SizeChangeReason::DRAG_END));
}

/**
 * @tc.name: WindowScaleTransfer01
 * @tc.desc: WindowScaleTransfer01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, WindowScaleTransfer01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "WindowScaleTransfer01";
    info.bundleName_ = "WindowScaleTransfer01";
    info.screenId_ = 0;
    sptr<MainSession> mainSession = sptr<MainSession>::MakeSptr(info, nullptr);
    WSRect rect = { 100, 100, 400, 400 };
    WSRect resultRect = { 100, 100, 200, 200 };
    float scaleX = 0.5f;
    float scaleY = 0.5f;
    mainSession->GetLayoutController()->SetSessionRect(rect);
    mainSession->SetScale(scaleX, scaleY, 0.5f, 0.5f);
    mainSession->WindowScaleTransfer(mainSession->GetLayoutController()->winRect_, scaleX, scaleY);
    EXPECT_EQ(mainSession->GetSessionRect(), resultRect);
}

/**
 * @tc.name: WindowScaleTransfer02
 * @tc.desc: WindowScaleTransfer02
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, WindowScaleTransfer02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "WindowScaleTransfer02";
    info.bundleName_ = "WindowScaleTransfer02";
    info.screenId_ = 0;
    sptr<MainSession> mainSession = sptr<MainSession>::MakeSptr(info, nullptr);
    WSRect rect = { 200, 200, 200, 200 };
    WSRect resultRect = { 200, 200, 400, 400 };
    float scaleX = 2.0f;
    float scaleY = 2.0f;
    mainSession->GetLayoutController()->SetSessionRect(rect);
    mainSession->SetScale(scaleX, scaleY, 0.5f, 0.5f);
    mainSession->WindowScaleTransfer(mainSession->GetLayoutController()->winRect_, scaleX, scaleY);
    EXPECT_EQ(mainSession->GetSessionRect(), resultRect);
}

/**
 * @tc.name: IsCompatibilityModeScale01
 * @tc.desc: IsCompatibilityModeScale01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, IsCompatibilityModeScale01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "IsCompatibilityModeScale01";
    info.bundleName_ = "IsCompatibilityModeScale01";
    info.screenId_ = 0;
    sptr<MainSession> mainSession = sptr<MainSession>::MakeSptr(info, nullptr);
    auto property = mainSession->GetSessionProperty();
    float scaleX = 2.0f;
    float scaleY = 2.0f;
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    compatibleModeProperty->SetIsAdaptToProportionalScale(true);
    mainSession->property_->SetCompatibleModeProperty(compatibleModeProperty);
    bool res = mainSession->IsCompatibilityModeScale(scaleX, scaleY);
    EXPECT_EQ(res, true);
    compatibleModeProperty->SetIsAdaptToProportionalScale(false);
    mainSession->property_->SetCompatibleModeProperty(compatibleModeProperty);
    res = mainSession->IsCompatibilityModeScale(scaleX, scaleY);
    EXPECT_EQ(res, false);
}

/**
 * @tc.name: IsCompatibilityModeScale02
 * @tc.desc: IsCompatibilityModeScale02
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, IsCompatibilityModeScale02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "IsCompatibilityModeScale02";
    info.bundleName_ = "IsCompatibilityModeScale02";
    info.screenId_ = 0;
    sptr<MainSession> mainSession = sptr<MainSession>::MakeSptr(info, nullptr);
    auto property = mainSession->GetSessionProperty();
    float scaleX = 1.0f;
    float scaleY = 1.0f;
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    compatibleModeProperty->SetIsAdaptToProportionalScale(true);
    mainSession->property_->SetCompatibleModeProperty(compatibleModeProperty);
    bool res = mainSession->IsCompatibilityModeScale(scaleX, scaleY);
    EXPECT_EQ(res, false);
    compatibleModeProperty->SetIsAdaptToProportionalScale(false);
    mainSession->property_->SetCompatibleModeProperty(compatibleModeProperty);
    res = mainSession->IsCompatibilityModeScale(scaleX, scaleY);
    EXPECT_EQ(res, false);
}

/**
 * @tc.name: HookStartMoveRect
 * @tc.desc: HookStartMoveRect
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HookStartMoveRect, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HookStartMoveRect";
    info.bundleName_ = "HookStartMoveRect";
    info.screenId_ = 0;
    sptr<MainSession> mainSession = sptr<MainSession>::MakeSptr(info, nullptr);
    WSRect preRect = { 100, 100, 400, 400 };
    WSRect resultRect = { 100, 100, 200, 200 };
    float scaleX = 0.5f;
    float scaleY = 0.5f;
    mainSession->SetScale(scaleX, scaleY, 0.5f, 0.5f);
    mainSession->SetSessionRect(preRect);
    EXPECT_EQ(preRect, mainSession->GetSessionRect());
    auto property = mainSession->GetSessionProperty();
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    compatibleModeProperty->SetIsAdaptToProportionalScale(false);
    mainSession->property_->SetCompatibleModeProperty(compatibleModeProperty);
    WSRect currRect;
    mainSession->HookStartMoveRect(currRect, mainSession->GetSessionRect());
    EXPECT_EQ(preRect, currRect);
    compatibleModeProperty->SetIsAdaptToProportionalScale(true);
    mainSession->property_->SetCompatibleModeProperty(compatibleModeProperty);
    mainSession->HookStartMoveRect(currRect, mainSession->GetSessionRect());
    EXPECT_EQ(resultRect, currRect);
}

/**
 * @tc.name: CompatibilityModeWindowScaleTransfer
 * @tc.desc: CompatibilityModeWindowScaleTransfer
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, CompatibilityModeWindowScaleTransfer, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "CompatibilityModeWindowScaleTransfer";
    info.bundleName_ = "CompatibilityModeWindowScaleTransfer";
    info.screenId_ = 0;
    sptr<MainSession> mainSession = sptr<MainSession>::MakeSptr(info, nullptr);
    WSRect preRect = { 100, 100, 400, 400 };
    WSRect noChangeRect = { 100, 100, 400, 400 };
    WSRect resultRect = { 100, 100, 200, 200 };
    float scaleX = 0.5f;
    float scaleY = 0.5f;
    bool isScale = true;
    mainSession->SetScale(scaleX, scaleY, 0.5f, 0.5f);
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    compatibleModeProperty->SetIsAdaptToProportionalScale(false);
    mainSession->property_->SetCompatibleModeProperty(compatibleModeProperty);
    mainSession->CompatibilityModeWindowScaleTransfer(preRect, isScale);
    EXPECT_EQ(noChangeRect, preRect);
    compatibleModeProperty->SetIsAdaptToProportionalScale(true);
    mainSession->property_->SetCompatibleModeProperty(compatibleModeProperty);
    mainSession->CompatibilityModeWindowScaleTransfer(preRect, isScale);
    EXPECT_EQ(resultRect, preRect);
    isScale = false;
    mainSession->CompatibilityModeWindowScaleTransfer(preRect, isScale);
    EXPECT_EQ(noChangeRect, preRect);
}

/**
 * @tc.name: ThrowSlipDirectly
 * @tc.desc: ThrowSlipDirectly
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, ThrowSlipDirectly, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "ThrowSlipDirectly";
    info.bundleName_ = "ThrowSlipDirectly";
    info.screenId_ = 0;
    sptr<MainSession> mainSession = sptr<MainSession>::MakeSptr(info, nullptr);
    WSRect rect = { 100, 100, 400, 400 };
    mainSession->GetLayoutController()->SetSessionRect(rect);
    mainSession->ThrowSlipDirectly(ThrowSlipMode::THREE_FINGERS_SWIPE, WSRectF{ 0.0f, 0.0f, 0.0f, 0.0f });
    EXPECT_EQ(mainSession->GetSessionRect(), rect);
}

/**
 * @tc.name: NotifyCompatibleFloatAfterThrowSlip
 * @tc.desc: NotifyCompatibleFloatAfterThrowSlip
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, NotifyCompatibleFloatAfterThrowSlip, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "NotifyCompatibleFloatAfterThrowSlip";
    info.bundleName_ = "NotifyCompatibleFloatAfterThrowSlip";
    info.screenId_ = 0;
    sptr<MainSession> mainSession = sptr<MainSession>::MakeSptr(info, nullptr);
    ASSERT_NE(mainSession, nullptr);
    WSRect rect = { 100, 100, 400, 400 };
    mainSession->GetLayoutController()->SetSessionRect(rect);
    mainSession->SetSessionState(SessionState::STATE_FOREGROUND);
    mainSession->isVisible_ = true;
    int32_t callbackEventId = -1;
    SessionEventParam callbackParam = { 0, 0, 0, 0 };
    mainSession->onSessionEvent_ = [&callbackEventId, &callbackParam](int32_t eventId, SessionEventParam param) {
        callbackEventId = eventId;
        callbackParam = param;
    };
    mainSession->NotifyCompatibleFloatAfterThrowSlip(rect);
    usleep(10000);
    EXPECT_EQ(callbackEventId, static_cast<int32_t>(SessionEvent::EVENT_COMPATIBLE_FLOAT_AFTER_THROW_SLIP));
    EXPECT_EQ(callbackParam.pointerX_, rect.posX_);
    EXPECT_EQ(callbackParam.pointerY_, rect.posY_);
    EXPECT_EQ(callbackParam.sessionWidth_, rect.width_);
    EXPECT_EQ(callbackParam.sessionHeight_, rect.height_);
}

/**
 * @tc.name: NotifyCompatibleFloatAfterThrowSlipBackground
 * @tc.desc: NotifyCompatibleFloatAfterThrowSlip when session is in background
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, NotifyCompatibleFloatAfterThrowSlipBackground, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "NotifyCompatibleFloatAfterThrowSlipBackground";
    info.bundleName_ = "NotifyCompatibleFloatAfterThrowSlipBackground";
    info.screenId_ = 0;
    sptr<MainSession> mainSession = sptr<MainSession>::MakeSptr(info, nullptr);
    ASSERT_NE(mainSession, nullptr);
    WSRect rect = { 100, 100, 400, 400 };
    mainSession->GetLayoutController()->SetSessionRect(rect);
    mainSession->SetSessionState(SessionState::STATE_BACKGROUND);
    bool callbackCalled = false;
    mainSession->onSessionEvent_ = [&callbackCalled](int32_t eventId, SessionEventParam param) {
        callbackCalled = true;
    };
    mainSession->NotifyCompatibleFloatAfterThrowSlip(rect);
    EXPECT_FALSE(callbackCalled);
}

/**
 * @tc.name: NotifyCompatibleFloatAfterThrowSlipNullCallback
 * @tc.desc: NotifyCompatibleFloatAfterThrowSlip when onSessionEvent_ is null
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, NotifyCompatibleFloatAfterThrowSlipNullCallback, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "NotifyCompatibleFloatAfterThrowSlipNullCallback";
    info.bundleName_ = "NotifyCompatibleFloatAfterThrowSlipNullCallback";
    info.screenId_ = 0;
    sptr<MainSession> mainSession = sptr<MainSession>::MakeSptr(info, nullptr);
    ASSERT_NE(mainSession, nullptr);
    WSRect rect = { 100, 100, 400, 400 };
    mainSession->GetLayoutController()->SetSessionRect(rect);
    mainSession->SetSessionState(SessionState::STATE_FOREGROUND);
    bool callbackShouldNotBeCalled = false;
    mainSession->onSessionEvent_ = [&callbackShouldNotBeCalled](int32_t eventId, SessionEventParam param) {
        callbackShouldNotBeCalled = true;
    };
    mainSession->onSessionEvent_ = nullptr;
    mainSession->NotifyCompatibleFloatAfterThrowSlip(rect);
    EXPECT_FALSE(callbackShouldNotBeCalled);
}

/**
 * @tc.name: HandleFullScreenWindowInThrowSlip
 * @tc.desc: test HandleFullScreenWindowInThrowSlip
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleFullScreenWindowInThrowSlip, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HandleFullScreenWindowInThrowSlip";
    info.bundleName_ = "HandleFullScreenWindowInThrowSlip";
    info.screenId_ = 0;
    sptr<MainSession> mainSession = sptr<MainSession>::MakeSptr(info, nullptr);
    ASSERT_NE(mainSession, nullptr);
    mainSession->SetSessionState(SessionState::STATE_FOREGROUND);
    mainSession->isVisible_ = true;
    mainSession->throwSlipToFullScreenAnimCount_.fetch_add(1);
    WSRect rect = { 100, 100, 400, 400 };
    int32_t callbackEventId = -1;
    SessionEventParam callbackParam = { 0, 0, 0, 0 };
    mainSession->onSessionEvent_ = [&callbackEventId, &callbackParam](int32_t eventId, SessionEventParam param) {
        callbackEventId = eventId;
        callbackParam = param;
    };
    std::function<void()> finishCallback = nullptr;
    mainSession->HandleFullScreenWindowInThrowSlip(finishCallback, rect);
    ASSERT_NE(finishCallback, nullptr);
    finishCallback();
    usleep(10000);
    EXPECT_EQ(callbackEventId, static_cast<int32_t>(SessionEvent::EVENT_MAXIMIZE_WITHOUT_ANIMATION));
}

/**
 * @tc.name: HandleFullScreenWindowInThrowSlipSessionNull
 * @tc.desc: test HandleFullScreenWindowInThrowSlip when session is null
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleFullScreenWindowInThrowSlipSessionNull, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HandleFullScreenWindowInThrowSlipSessionNull";
    info.bundleName_ = "HandleFullScreenWindowInThrowSlipSessionNull";
    info.screenId_ = 0;
    sptr<MainSession> mainSession = sptr<MainSession>::MakeSptr(info, nullptr);
    ASSERT_NE(mainSession, nullptr);
    mainSession->SetSessionState(SessionState::STATE_FOREGROUND);
    mainSession->isVisible_ = true;
    WSRect rect = { 100, 100, 400, 400 };
    std::function<void()> finishCallback = nullptr;
    mainSession->HandleFullScreenWindowInThrowSlip(finishCallback, rect);
    ASSERT_NE(finishCallback, nullptr);
}

/**
 * @tc.name: HandleFloatingWindowInThrowSlip
 * @tc.desc: test HandleFloatingWindowInThrowSlip
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleFloatingWindowInThrowSlip, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HandleFloatingWindowInThrowSlip";
    info.bundleName_ = "HandleFloatingWindowInThrowSlip";
    info.screenId_ = 0;
    sptr<MainSession> mainSession = sptr<MainSession>::MakeSptr(info, nullptr);
    ASSERT_NE(mainSession, nullptr);
    mainSession->SetSessionState(SessionState::STATE_FOREGROUND);
    mainSession->isVisible_ = true;
    mainSession->GetSessionProperty()->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    ASSERT_NE(compatibleModeProperty, nullptr);
    compatibleModeProperty->SetIsAdaptToDragScale(true);
    mainSession->GetSessionProperty()->SetCompatibleModeProperty(compatibleModeProperty);
    WSRect rect = { 100, 100, 400, 400 };
    int32_t callbackEventId = -1;
    SessionEventParam callbackParam = { 0, 0, 0, 0 };
    mainSession->onSessionEvent_ = [&callbackEventId, &callbackParam](int32_t eventId, SessionEventParam param) {
        callbackEventId = eventId;
        callbackParam = param;
    };
    std::function<void()> finishCallback = nullptr;
    mainSession->HandleFloatingWindowInThrowSlip(finishCallback, rect);
    ASSERT_NE(finishCallback, nullptr);
    finishCallback();
    usleep(10000);
    EXPECT_EQ(callbackEventId, static_cast<int32_t>(SessionEvent::EVENT_COMPATIBLE_FLOAT_AFTER_THROW_SLIP));
    EXPECT_EQ(callbackParam.pointerX_, rect.posX_);
    EXPECT_EQ(callbackParam.pointerY_, rect.posY_);
    EXPECT_EQ(callbackParam.sessionWidth_, rect.width_);
    EXPECT_EQ(callbackParam.sessionHeight_, rect.height_);
}

/**
 * @tc.name: HandleFloatingWindowInThrowSlipNotFloatingMode
 * @tc.desc: test HandleFloatingWindowInThrowSlip when window mode is not floating
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleFloatingWindowInThrowSlipNotFloatingMode, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HandleFloatingWindowInThrowSlipNotFloatingMode";
    info.bundleName_ = "HandleFloatingWindowInThrowSlipNotFloatingMode";
    info.screenId_ = 0;
    sptr<MainSession> mainSession = sptr<MainSession>::MakeSptr(info, nullptr);
    ASSERT_NE(mainSession, nullptr);
    mainSession->SetSessionState(SessionState::STATE_FOREGROUND);
    mainSession->isVisible_ = true;
    mainSession->GetSessionProperty()->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    ASSERT_NE(compatibleModeProperty, nullptr);
    compatibleModeProperty->SetIsAdaptToDragScale(true);
    mainSession->GetSessionProperty()->SetCompatibleModeProperty(compatibleModeProperty);
    WSRect rect = { 100, 100, 400, 400 };
    int32_t callbackEventId = -1;
    mainSession->onSessionEvent_ = [&callbackEventId](int32_t eventId, SessionEventParam param) {
        callbackEventId = eventId;
    };
    std::function<void()> finishCallback = nullptr;
    mainSession->HandleFloatingWindowInThrowSlip(finishCallback, rect);
    ASSERT_NE(finishCallback, nullptr);
    finishCallback();
    usleep(10000);
    EXPECT_EQ(callbackEventId, -1);
}

/**
 * @tc.name: HandleFloatingWindowInThrowSlipNotAdaptToDragScale
 * @tc.desc: test HandleFloatingWindowInThrowSlip when not adapt to drag scale
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleFloatingWindowInThrowSlipNotAdaptToDragScale, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HandleFloatingWindowInThrowSlipNotAdaptToDragScale";
    info.bundleName_ = "HandleFloatingWindowInThrowSlipNotAdaptToDragScale";
    info.screenId_ = 0;
    sptr<MainSession> mainSession = sptr<MainSession>::MakeSptr(info, nullptr);
    ASSERT_NE(mainSession, nullptr);
    mainSession->SetSessionState(SessionState::STATE_FOREGROUND);
    mainSession->isVisible_ = true;
    mainSession->GetSessionProperty()->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    ASSERT_NE(compatibleModeProperty, nullptr);
    compatibleModeProperty->SetIsAdaptToDragScale(false);
    mainSession->GetSessionProperty()->SetCompatibleModeProperty(compatibleModeProperty);
    WSRect rect = { 100, 100, 400, 400 };
    int32_t callbackEventId = -1;
    mainSession->onSessionEvent_ = [&callbackEventId](int32_t eventId, SessionEventParam param) {
        callbackEventId = eventId;
    };
    std::function<void()> finishCallback = nullptr;
    mainSession->HandleFloatingWindowInThrowSlip(finishCallback, rect);
    ASSERT_NE(finishCallback, nullptr);
    finishCallback();
    usleep(10000);
    EXPECT_EQ(callbackEventId, -1);
}

/**
 * @tc.name: HandleFloatingWindowInThrowSlipNullSession
 * @tc.desc: test HandleFloatingWindowInThrowSlip when session is null (weak pointer expired)
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleFloatingWindowInThrowSlipNullSession, TestSize.Level1)
{
    WSRect rect = { 100, 100, 400, 400 };
    SessionInfo info;
    info.abilityName_ = "HandleFloatingWindowInThrowSlipNullSession";
    info.bundleName_ = "HandleFloatingWindowInThrowSlipNullSession";
    info.screenId_ = 0;
    sptr<MainSession> mainSession = sptr<MainSession>::MakeSptr(info, nullptr);
    ASSERT_NE(mainSession, nullptr);
    mainSession->SetSessionState(SessionState::STATE_FOREGROUND);
    mainSession->isVisible_ = true;
    mainSession->GetSessionProperty()->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    mainSession->onSessionEvent_ = [](int32_t eventId, SessionEventParam param) {
    };
    std::function<void()> finishCallback = nullptr;
    mainSession->HandleFloatingWindowInThrowSlip(finishCallback, rect);
    ASSERT_NE(finishCallback, nullptr);
    usleep(10000);
}

/**
 * @tc.name: MarkSystemSceneUIFirst
 * @tc.desc: MarkSystemSceneUIFirst function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, MarkSystemSceneUIFirst, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "MarkSystemSceneUIFirst";
    info.bundleName_ = "MarkSystemSceneUIFirst";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    session->MarkSystemSceneUIFirst(true, true);

    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    session->surfaceNode_ = surfaceNode;
    session->leashWinSurfaceNode_ = nullptr;
    session->MarkSystemSceneUIFirst(true, true);
    session->leashWinSurfaceNode_ = surfaceNode;
    session->MarkSystemSceneUIFirst(true, true);
    EXPECT_NE(nullptr, session->GetLeashWinSurfaceNode());
}

/**
 * @tc.name: IsMissionHighlighted
 * @tc.desc: IsMissionHighlighted
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, IsMissionHighlighted, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "IsMissionHighlighted";
    info.bundleName_ = "IsMissionHighlighted";
    sptr<MainSession> mainSession = sptr<MainSession>::MakeSptr(info, nullptr);
    mainSession->isFocused_ = true;
    EXPECT_TRUE(mainSession->IsMissionHighlighted());
    mainSession->isFocused_ = false;

    SessionInfo subInfo;
    subInfo.abilityName_ = "IsMissionHighlightedSub";
    subInfo.bundleName_ = "IsMissionHighlightedSub";
    sptr<SceneSession> subSession = sptr<SceneSession>::MakeSptr(subInfo, nullptr);
    mainSession->subSession_.push_back(subSession);
    subSession->isFocused_ = true;
    EXPECT_TRUE(mainSession->IsMissionHighlighted());
    subSession->isFocused_ = false;
    EXPECT_FALSE(mainSession->IsMissionHighlighted());
}

/**
 * @tc.name: SetSessionDisplayIdChangeCallback
 * @tc.desc: SetSessionDisplayIdChangeCallback
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetSessionDisplayIdChangeCallback, TestSize.Level1)
{
    const SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->SetSessionDisplayIdChangeCallback([](uint64_t displayId) { return; });
    ASSERT_NE(sceneSession->sessionDisplayIdChangeFunc_, nullptr);
}

/**
 * @tc.name: NotifySessionDisplayIdChange
 * @tc.desc: NotifySessionDisplayIdChange
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, NotifySessionDisplayIdChange, TestSize.Level1)
{
    const SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    uint64_t checkDisplayId = 345;
    uint64_t moveDisplayId = 456;
    sceneSession->sessionDisplayIdChangeFunc_ = [&checkDisplayId](uint64_t displayId) { checkDisplayId = displayId; };
    sceneSession->NotifySessionDisplayIdChange(moveDisplayId);
    ASSERT_EQ(moveDisplayId, checkDisplayId);
}

/**
 * @tc.name: CheckAndMoveDisplayIdRecursively
 * @tc.desc: CheckAndMoveDisplayIdRecursively
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, CheckAndMoveDisplayIdRecursively, TestSize.Level1)
{
    const SessionInfo info;
    sptr<SceneSessionMocker> sceneSession = sptr<SceneSessionMocker>::MakeSptr(info, nullptr);
    uint64_t displayId = 234;
    sptr<SceneSessionMocker> subSession = sptr<SceneSessionMocker>::MakeSptr(info, nullptr);
    sceneSession->subSession_.push_back(subSession);
    EXPECT_CALL(*sceneSession, CheckAndMoveDisplayIdRecursively(displayId))
        .WillRepeatedly([weakThis = wptr(sceneSession)](uint64_t displayId) {
            auto session = weakThis.promote();
            if (session) {
                return weakThis->SceneSession::CheckAndMoveDisplayIdRecursively(displayId);
            } else {
                GTEST_LOG_(INFO) << "SceneSessionMocker:NULL";
                return;
            }
        });
    sceneSession->property_->SetDisplayId(displayId);
    sceneSession->shouldFollowParentWhenShow_ = true;
    EXPECT_CALL(*sceneSession, SetScreenId(displayId)).Times(0);
    sceneSession->CheckAndMoveDisplayIdRecursively(displayId);
    sceneSession->property_->SetDisplayId(123);
    sceneSession->shouldFollowParentWhenShow_ = false;
    EXPECT_CALL(*sceneSession, SetScreenId(displayId)).Times(0);
    sceneSession->CheckAndMoveDisplayIdRecursively(displayId);
    sceneSession->property_->SetDisplayId(123);
    sceneSession->shouldFollowParentWhenShow_ = true;
    EXPECT_CALL(*sceneSession, SetScreenId(displayId)).Times(1);
    EXPECT_CALL(*subSession, CheckAndMoveDisplayIdRecursively(displayId)).Times(1);
    sceneSession->CheckAndMoveDisplayIdRecursively(displayId);
    ASSERT_EQ(sceneSession->property_->GetDisplayId(), displayId);
}

/**
 * @tc.name: SetShouldFollowParentWhenShow
 * @tc.desc: SetShouldFollowParentWhenShow
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetShouldFollowParentWhenShow, TestSize.Level1)
{
    const SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->SetShouldFollowParentWhenShow(false);
    ASSERT_EQ(sceneSession->shouldFollowParentWhenShow_, false);
}

HWTEST_F(SceneSessionTest5, CheckSubSessionShouldFollowParent, TestSize.Level1)
{
    const SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<SceneSession> subSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->subSession_.push_back(subSession);
    subSession->state_ = SessionState::STATE_ACTIVE;
    uint64_t displayIdBase = 123;
    uint64_t displayIdDiff = 345;
    subSession->property_->SetDisplayId(displayIdBase);
    sceneSession->CheckSubSessionShouldFollowParent(displayIdBase);
    sceneSession->CheckSubSessionShouldFollowParent(displayIdBase);
    EXPECT_EQ(subSession->shouldFollowParentWhenShow_, true);
    sceneSession->CheckSubSessionShouldFollowParent(displayIdDiff);
    EXPECT_EQ(subSession->shouldFollowParentWhenShow_, false);
}

/**
 * @tc.name: ActivateKeyboardAvoidArea01
 * @tc.desc: test ActivateKeyboardAvoidArea
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, ActivateKeyboardAvoidArea01, TestSize.Level1)
{
    SessionInfo info;
    info.bundleName_ = "ActivateKeyboardAvoidArea01";
    info.abilityName_ = "ActivateKeyboardAvoidArea01";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_EQ(true, sceneSession->IsKeyboardAvoidAreaActive());
    sceneSession->ActivateKeyboardAvoidArea(false, true);
    ASSERT_EQ(false, sceneSession->IsKeyboardAvoidAreaActive());
    sceneSession->ActivateKeyboardAvoidArea(false, false);
    ASSERT_EQ(false, sceneSession->IsKeyboardAvoidAreaActive());
    sceneSession->ActivateKeyboardAvoidArea(true, true);
    ASSERT_EQ(true, sceneSession->IsKeyboardAvoidAreaActive());
    sceneSession->ActivateKeyboardAvoidArea(true, false);
    ASSERT_EQ(true, sceneSession->IsKeyboardAvoidAreaActive());
}

/**
 * @tc.name: IsSameMainSession
 * @tc.desc: test IsSameMainSession
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, IsSameMainSession, TestSize.Level1)
{
    SessionInfo info1;
    info1.abilityName_ = "abilityName_test1";
    info1.bundleName_ = "bundleName_test1";
    SessionInfo info2;
    info2.abilityName_ = "abilityName_test2";
    info2.bundleName_ = "bundleName_test2";
    sptr<SceneSession> preSceneSession = sptr<SceneSession>::MakeSptr(info1, nullptr);
    sptr<SceneSession> currSceneSession = sptr<SceneSession>::MakeSptr(info2, nullptr);
    preSceneSession->persistentId_ = 1;
    currSceneSession->persistentId_ = 1;
    ASSERT_EQ(true, currSceneSession->IsSameMainSession(preSceneSession));
    currSceneSession->persistentId_ = 2;
    ASSERT_EQ(false, currSceneSession->IsSameMainSession(preSceneSession));

    sptr<SceneSession> subSession1 = sptr<SceneSession>::MakeSptr(info1, nullptr);
    sptr<SceneSession> subSession2 = sptr<SceneSession>::MakeSptr(info2, nullptr);
    subSession1->SetParentSession(preSceneSession);
    subSession2->SetParentSession(currSceneSession);
    currSceneSession->persistentId_ = 1;
    subSession1->property_->SetWindowType(WindowType::APP_SUB_WINDOW_BASE);
    subSession2->property_->SetWindowType(WindowType::APP_SUB_WINDOW_BASE);
    ASSERT_EQ(true, subSession1->IsSameMainSession(subSession1));
    currSceneSession->persistentId_ = 2;
    ASSERT_EQ(false, subSession1->IsSameMainSession(subSession2));
}

/**
 * @tc.name: HandleActionUpdateExclusivelyHighlighted
 * @tc.desc: test HandleActionUpdateExclusivelyHighlighted
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, HandleActionUpdateExclusivelyHighlighted, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HandleActionUpdateExclusivelyHighlighted";
    info.bundleName_ = "HandleActionUpdateExclusivelyHighlighted";
    info.isSystem_ = true;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(nullptr, session);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetExclusivelyHighlighted(true);
    WSPropertyChangeAction action = WSPropertyChangeAction::ACTION_UPDATE_EXCLUSIVE_HIGHLIGHTED;
    auto res = session->HandleActionUpdateExclusivelyHighlighted(property, action);
    EXPECT_EQ(WMError::WM_OK, res);
}

/**
 * @tc.name: SetHighlightChangeNotifyFunc
 * @tc.desc: SetHighlightChangeNotifyFunc Test
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetHighlightChangeNotifyFunc, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "test";
    info.bundleName_ = "test";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    session->SetHighlightChangeNotifyFunc([](int32_t persistentId) {});
    EXPECT_NE(session->highlightChangeFunc_, nullptr);
}

/**
 * @tc.name: StartMovingWithCoordinate_01
 * @tc.desc: StartMovingWithCoordinate
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, StartMovingWithCoordinate_01, TestSize.Level1)
{
    const SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->moveDragController_ = nullptr;
    WSError result = sceneSession->StartMovingWithCoordinate(100, 50, 300, 500, 0);
    EXPECT_EQ(result, WSError::WS_ERROR_NULLPTR);
}

/**
 * @tc.name: StartMovingWithCoordinate_02
 * @tc.desc: StartMovingWithCoordinate
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, StartMovingWithCoordinate_02, TestSize.Level1)
{
    const SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(sceneSession));
    sceneSession->moveDragController_->isStartMove_ = true;
    WSError result = sceneSession->StartMovingWithCoordinate(100, 50, 300, 500, 0);
    EXPECT_EQ(result, WSError::WS_ERROR_REPEAT_OPERATION);
}

/**
 * @tc.name: StartMovingWithCoordinate_03
 * @tc.desc: StartMovingWithCoordinate
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, StartMovingWithCoordinate_03, TestSize.Level1)
{
    const SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(sceneSession));
    sceneSession->moveDragController_->isStartMove_ = false;
    WSError result = sceneSession->StartMovingWithCoordinate(100, 50, 300, 500, 0);
    EXPECT_EQ(result, WSError::WS_OK);
}

/**
 * @tc.name: StartMovingWithCoordinate_04
 * @tc.desc: StartMovingWithCoordinate
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, StartMovingWithCoordinate_04, TestSize.Level1)
{
    const SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(sceneSession));
    sceneSession->moveDragController_->isStartMove_ = false;
    WSError result = sceneSession->StartMovingWithCoordinate(100, 50, 300, 500, 999);
    EXPECT_EQ(result, WSError::WS_OK);
}

/**
 * @tc.name: SetColorSpace
 * @tc.desc: SetColorSpace function01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetColorSpace, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetColorSpace";
    info.bundleName_ = "SetColorSpace";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);

    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    session->SetColorSpace(ColorSpace::COLOR_SPACE_WIDE_GAMUT);
    EXPECT_EQ(nullptr, session->GetSurfaceNode());
    session->surfaceNode_ = surfaceNode;
    session->SetColorSpace(ColorSpace::COLOR_SPACE_WIDE_GAMUT);
    EXPECT_NE(nullptr, session->GetSurfaceNode());
}

/**
 * @tc.name: UpdateCrossAxisOfLayout
 * @tc.desc: UpdateCrossAxisOfLayout
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateCrossAxisOfLayout, TestSize.Level1)
{
    const SessionInfo info;
    sptr<SceneSessionMocker> sceneSession = sptr<SceneSessionMocker>::MakeSptr(info, nullptr);
    WSRect rect;
    EXPECT_CALL(*sceneSession, UpdateCrossAxis()).Times(1);
    sceneSession->SceneSession::UpdateCrossAxisOfLayout(rect);
}

/**
 * @tc.name: UpdateCrossAxis
 * @tc.desc: UpdateCrossAxis
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateCrossAxis, TestSize.Level1)
{
    const SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto sessionStageMocker = sptr<SessionStageMocker>::MakeSptr();
    sceneSession->sessionStage_ = sessionStageMocker;
    // always have ovelap with axis
    sceneSession->isCrossAxisOfLayout_ = true;
    // not fold screen
    PcFoldScreenManager::GetInstance().displayId_ = SCREEN_ID_INVALID;
    EXPECT_CALL(*sessionStageMocker, NotifyWindowCrossAxisChange(_)).Times(0);
    sceneSession->UpdateCrossAxis();
    // fold screen, but fold status unknown
    PcFoldScreenManager::GetInstance().displayId_ = 0;
    sceneSession->GetSessionProperty()->displayId_ = 0;
    PcFoldScreenManager::GetInstance().screenFoldStatus_ = SuperFoldStatus::UNKNOWN;
    sceneSession->crossAxisState_ = 100;
    EXPECT_CALL(*sessionStageMocker, NotifyWindowCrossAxisChange(CrossAxisState::STATE_INVALID)).Times(1);
    sceneSession->UpdateCrossAxis();
    // state: half folded
    sceneSession->crossAxisState_ = 100;
    PcFoldScreenManager::GetInstance().screenFoldStatus_ = SuperFoldStatus::HALF_FOLDED;
    EXPECT_CALL(*sessionStageMocker, NotifyWindowCrossAxisChange(CrossAxisState::STATE_CROSS)).Times(1);
    sceneSession->UpdateCrossAxis();
    // state: other
    sceneSession->crossAxisState_ = 100;
    PcFoldScreenManager::GetInstance().screenFoldStatus_ = SuperFoldStatus::EXPANDED;
    EXPECT_CALL(*sessionStageMocker, NotifyWindowCrossAxisChange(CrossAxisState::STATE_NO_CROSS)).Times(1);
    sceneSession->UpdateCrossAxis();
    // sessionStage is nullptr
    sceneSession->crossAxisState_ = 100;
    sceneSession->sessionStage_ = nullptr;
    EXPECT_CALL(*sessionStageMocker, NotifyWindowCrossAxisChange(_)).Times(0);
    sceneSession->UpdateCrossAxis();
}

/**
 * @tc.name: UpdateCrossAxis02
 * @tc.desc: UpdateCrossAxis when session display differs from fold screen display
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateCrossAxis02, TestSize.Level1)
{
    const SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto sessionStageMocker = sptr<SessionStageMocker>::MakeSptr();
    sceneSession->sessionStage_ = sessionStageMocker;
    sceneSession->isCrossAxisOfLayout_ = true;
    // fold screen valid, but session on a different display
    PcFoldScreenManager::GetInstance().displayId_ = 0;
    sceneSession->GetSessionProperty()->displayId_ = 1;
    sceneSession->crossAxisState_ = 100;
    EXPECT_CALL(*sessionStageMocker, NotifyWindowCrossAxisChange(CrossAxisState::STATE_NO_CROSS)).Times(1);
    sceneSession->UpdateCrossAxis();
    // state unchanged, no notification
    EXPECT_CALL(*sessionStageMocker, NotifyWindowCrossAxisChange(_)).Times(0);
    sceneSession->UpdateCrossAxis();
}

/**
 * @tc.name: GetCrossAxisState
 * @tc.desc: GetCrossAxisState
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, GetCrossAxisState, TestSize.Level1)
{
    const SessionInfo info;
    sptr<SceneSessionMocker> sceneSession = sptr<SceneSessionMocker>::MakeSptr(info, nullptr);
    sceneSession->crossAxisState_ = 1;
    CrossAxisState state = CrossAxisState::STATE_INVALID;
    sceneSession->GetCrossAxisState(state);
    EXPECT_EQ(state, CrossAxisState::STATE_CROSS);
}

/**
 * @tc.name: GetWaterfallMode
 * @tc.desc: GetWaterfallMode
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, GetWaterfallMode, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetWaterfallMode";
    info.bundleName_ = "GetWaterfallMode";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(session, nullptr);
    bool isWaterfallMode = true;
    session->GetWaterfallMode(isWaterfallMode);
    EXPECT_EQ(isWaterfallMode, false);
}

/**
 * @tc.name: UpdateDensity
 * @tc.desc: UpdateDensity Test
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateDensity, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "updateDensity";
    info.bundleName_ = "updateDensity";
    info.windowType_ = static_cast<uint32_t>(WindowType::APP_MAIN_WINDOW_END);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(nullptr, session);
    SystemSessionConfig systemConfig;
    systemConfig.windowUIType_ = WindowUIType::PC_WINDOW;
    session->SetSystemConfig(systemConfig);
    session->property_->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    session->property_->SetLastLimitsVpr(1.9f);
    session->property_->SetDisplayId(0);

    WSRect rect = { 10, 10, 800, 600 };
    session->GetLayoutController()->SetSessionRect(rect);
    DMRect availableArea = { 0, 0, 1000, 800 };
    ScreenProperty screenProperty;
    screenProperty.SetAvailableArea(availableArea);
    ScreenSessionConfig config = {
        .screenId = 0,
        .rsId = 0,
        .name = "updateDensity",
        .property = screenProperty,
    };
    sptr<ScreenSession> screenSession = sptr<ScreenSession>::MakeSptr();
    ASSERT_NE(nullptr, screenSession);

    session->UpdateDensity();
    WSRect resultRect = { 10, 10, 800, 600 };
    EXPECT_EQ(session->GetSessionRect(), resultRect);
}

/**
 * @tc.name: SetSessionGetTargetOrientationConfigInfoCallback
 * @tc.desc: SetSessionGetTargetOrientationConfigInfoCallback
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetSessionGetTargetOrientationConfigInfoCallback, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "SetSessionGetTargetOrientationConfigInfoCallback";
    info.bundleName_ = "SetSessionGetTargetOrientationConfigInfoCallback";

    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);

    sceneSession->SetSessionGetTargetOrientationConfigInfoCallback([](uint32_t targetOrientation) { return; });
    EXPECT_NE(sceneSession->sessionGetTargetOrientationConfigInfoFunc_, nullptr);
}

/**
 * @tc.name: GetTargetOrientationConfigInfo
 * @tc.desc: GetTargetOrientationConfigInfo
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, GetTargetOrientationConfigInfo, Function | SmallTest | Level2)
{
    SessionInfo info;
    info.abilityName_ = "GetTargetOrientationConfigInfo";
    info.bundleName_ = "GetTargetOrientationConfigInfo";

    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);

    Orientation orientation = Orientation::USER_ROTATION_PORTRAIT;
    std::map<Rosen::WindowType, Rosen::SystemBarProperty> targetProperties;
    std::map<Rosen::WindowType, Rosen::SystemBarProperty> currentProperties;
    NotifySessionGetTargetOrientationConfigInfoFunc func = [](uint32_t targetOrientation) {};
    sceneSession->sessionGetTargetOrientationConfigInfoFunc_ = func;
    sceneSession->GetTargetOrientationConfigInfo(orientation, targetProperties, currentProperties);
    EXPECT_NE(sceneSession->sessionGetTargetOrientationConfigInfoFunc_, nullptr);
}

/**
 * @tc.name: NotifyRotationProperty
 * @tc.desc: NotifyRotationProperty
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, NotifyRotationProperty, Function | SmallTest | Level2)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    SessionInfo info;
    info.abilityName_ = "NotifyRotationProperty";
    info.bundleName_ = "NotifyRotationProperty";

    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    sceneSession->sessionStage_ = sptr<SessionStageMocker>::MakeSptr();
    EXPECT_NE(sceneSession->sessionStage_, nullptr);
    sceneSession->GetSessionProperty()->SetDisplayId(1001);
    ScreenSessionConfig config;
    sptr<ScreenSession> screenSession = sptr<ScreenSession>::MakeSptr(config,
        ScreenSessionReason::CREATE_SESSION_FOR_CLIENT);
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.emplace(1001, screenSession);

    WSError result = sceneSession->NotifyRotationProperty(0, 0, 0);
    EXPECT_EQ(result, WSError::WS_ERROR_INVALID_PARAM);
    WSError result1 = sceneSession->NotifyRotationProperty(0, 0, 1);
    EXPECT_EQ(result1, WSError::WS_ERROR_INVALID_PARAM);
    WSError result2 = sceneSession->NotifyRotationProperty(0, 1, 1);
    EXPECT_EQ(result2, WSError::WS_OK);
    WSError result3 = sceneSession->NotifyRotationProperty(90, 1, 1);
    EXPECT_EQ(result3, WSError::WS_OK);

    sceneSession->sessionStage_ = nullptr;
    WSError result4 = sceneSession->NotifyRotationProperty(90, 1, 1);
    EXPECT_EQ(result4, WSError::WS_ERROR_NULLPTR);
    sceneSession->sessionStage_ = sptr<SessionStageMocker>::MakeSptr();

    sceneSession->GetSessionProperty()->SetDisplayId(1024);
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.emplace(1024, nullptr);
    WSError result5 = sceneSession->NotifyRotationProperty(90, 1, 1);
    EXPECT_EQ(result5, WSError::WS_ERROR_INVALID_DISPLAY);
    EXPECT_TRUE(g_errLog.find("failed to convert Rotation to Orientation") != std::string::npos);
}

/**
 * @tc.name: HandleActionUpdateViewKeepScreenOn
 * @tc.desc: HandleActionUpdateViewKeepScreenOn
 * @tc.type: FUNC
 */
 HWTEST_F(SceneSessionTest5, HandleActionUpdateViewKeepScreenOn, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HandleActionUpdateViewKeepScreenOn";
    info.bundleName_ = "HandleActionUpdateViewKeepScreenOn";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    property->SetViewKeepScreenOn(true);
    WMError result = sceneSession->HandleActionUpdateViewKeepScreenOn(
        property, WSPropertyChangeAction::ACTION_UPDATE_KEEP_SCREEN_ON);
    EXPECT_EQ(result, WMError::WM_OK);
}

/**
 * @tc.name: SetSkipSelfWhenShowOnVirtualScreen
 * @tc.desc: SetSkipSelfWhenShowOnVirtualScreen
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetSkipSelfWhenShowOnVirtualScreen, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetSkipSelfWhenShowOnVirtualScreen";
    info.bundleName_ = "SetSkipSelfWhenShowOnVirtualScreen";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->SetSkipSelfWhenShowOnVirtualScreen(true);
    EXPECT_EQ(sceneSession->GetSessionProperty()->GetSkipSelfWhenShowOnVirtualScreen(), true);

    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    ASSERT_NE(surfaceNode, nullptr);
    sceneSession->surfaceNode_ = surfaceNode;

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    property->SetWindowType(WindowType::WINDOW_TYPE_PIP);
    sceneSession->SetSessionProperty(property);

    uint64_t persistentId = 0;
    bool isSkip = false;
    sptr<SceneSession::SpecificSessionCallback> specificCallBack =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    specificCallBack->onSetSkipSelfWhenShowOnVirtualScreen_ =
        [&persistentId, &isSkip](uint64_t id, bool skip) {
            persistentId = id;
            isSkip = skip;
        };
    sceneSession->specificCallback_ = specificCallBack;

    sceneSession->SetSkipSelfWhenShowOnVirtualScreen(true);
    EXPECT_EQ(persistentId, surfaceNode->GetId());
    EXPECT_EQ(isSkip, true);

    property->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    sceneSession->SetSessionProperty(property);
    sceneSession->SetSkipSelfWhenShowOnVirtualScreen(false);
    EXPECT_EQ(persistentId, sceneSession->GetMissionId());
    EXPECT_EQ(isSkip, false);
}

/**
 * @tc.name: SetSkipEventOnCastPlus
 * @tc.desc: SetSkipEventOnCastPlus
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, SetSkipEventOnCastPlus, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetSkipEventOnCastPlus";
    info.bundleName_ = "SetSkipEventOnCastPlus";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    int32_t persistentId = 0;
    bool isSkip = false;
    sptr<SceneSession::SpecificSessionCallback> specificCallBack =
         sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    specificCallBack->onSetSkipEventOnCastPlus_ =
        [&persistentId, &isSkip](int32_t id, bool skip) {
            persistentId = id;
            isSkip = skip;
        };
    sceneSession->specificCallback_ = specificCallBack;
    sceneSession->SetSkipEventOnCastPlus(true);
    EXPECT_EQ(persistentId, sceneSession->GetMissionId());
    EXPECT_EQ(isSkip, true);
}

/**
 * @tc.name: AddRemoveSessionBlackListCallbackNull
 * @tc.desc: AddRemoveSessionBlackList callback null
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, AddRemoveSessionBlackListCallbackNull, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "AddRemoveSessionBlackListCallbackNull";
    info.bundleName_ = "AddRemoveSessionBlackListCallbackNull";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    std::unordered_set<std::string> privacyWindowTags = { "tagA" };
    EXPECT_EQ(sceneSession->AddSessionBlackList(privacyWindowTags), WMError::WM_ERROR_NULLPTR);
    EXPECT_EQ(sceneSession->RemoveSessionBlackList(privacyWindowTags), WMError::WM_ERROR_NULLPTR);
}

/**
 * @tc.name: AddRemoveSessionBlackListCallbackSuccess
 * @tc.desc: AddRemoveSessionBlackList callback success
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, AddRemoveSessionBlackListCallbackSuccess, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "AddRemoveSessionBlackListCallbackSuccess";
    info.bundleName_ = "AddRemoveSessionBlackListCallbackSuccess";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    bool addCalled = false;
    bool removeCalled = false;
    sptr<SceneSession::SpecificSessionCallback> specificCallBack =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    specificCallBack->onAddSessionBlackList_ = [&addCalled, sceneSession](int32_t persistentId,
        const std::unordered_set<std::string>& privacyWindowTags) {
            addCalled = true;
            EXPECT_EQ(persistentId, sceneSession->GetPersistentId());
            EXPECT_EQ(privacyWindowTags.size(), 2);
            return WMError::WM_OK;
        };
    specificCallBack->onRemoveSessionBlackList_ = [&removeCalled, sceneSession](int32_t persistentId,
        const std::unordered_set<std::string>& privacyWindowTags) {
            removeCalled = true;
            EXPECT_EQ(persistentId, sceneSession->GetPersistentId());
            EXPECT_EQ(privacyWindowTags.size(), 2);
            return WMError::WM_OK;
        };
    sceneSession->specificCallback_ = specificCallBack;

    std::unordered_set<std::string> privacyWindowTags = { "tagA", "tagB" };
    EXPECT_EQ(sceneSession->AddSessionBlackList(privacyWindowTags), WMError::WM_OK);
    EXPECT_EQ(sceneSession->RemoveSessionBlackList(privacyWindowTags), WMError::WM_OK);
    EXPECT_TRUE(addCalled);
    EXPECT_TRUE(removeCalled);
}

/**
 * @tc.name: AddRemoveSessionBlackListCallbackFail
 * @tc.desc: AddRemoveSessionBlackList callback fail
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, AddRemoveSessionBlackListCallbackFail, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "AddRemoveSessionBlackListCallbackFail";
    info.bundleName_ = "AddRemoveSessionBlackListCallbackFail";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    sptr<SceneSession::SpecificSessionCallback> specificCallBack =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    specificCallBack->onAddSessionBlackList_ = [](int32_t,
        const std::unordered_set<std::string>&) {
            return WMError::WM_ERROR_INVALID_PERMISSION;
        };
    specificCallBack->onRemoveSessionBlackList_ = [](int32_t,
        const std::unordered_set<std::string>&) {
            return WMError::WM_ERROR_INVALID_PERMISSION;
        };
    sceneSession->specificCallback_ = specificCallBack;

    std::unordered_set<std::string> privacyWindowTags = { "tagA" };
    EXPECT_EQ(sceneSession->AddSessionBlackList(privacyWindowTags), WMError::WM_ERROR_INVALID_PERMISSION);
    EXPECT_EQ(sceneSession->RemoveSessionBlackList(privacyWindowTags),
        WMError::WM_ERROR_INVALID_PERMISSION);
}

/**
 * @tc.name: AddRemoveSessionBlackListEmptyInput
 * @tc.desc: AddRemoveSessionBlackList empty input
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, AddRemoveSessionBlackListEmptyInput, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "AddRemoveSessionBlackListEmptyInput";
    info.bundleName_ = "AddRemoveSessionBlackListEmptyInput";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    bool addCalled = false;
    bool removeCalled = false;
    sptr<SceneSession::SpecificSessionCallback> specificCallBack =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    specificCallBack->onAddSessionBlackList_ = [&addCalled](int32_t,
        const std::unordered_set<std::string>& privacyWindowTags) {
            addCalled = true;
            EXPECT_TRUE(privacyWindowTags.empty());
            return WMError::WM_OK;
        };
    specificCallBack->onRemoveSessionBlackList_ = [&removeCalled](int32_t,
        const std::unordered_set<std::string>& privacyWindowTags) {
            removeCalled = true;
            EXPECT_TRUE(privacyWindowTags.empty());
            return WMError::WM_OK;
        };
    sceneSession->specificCallback_ = specificCallBack;

    std::unordered_set<std::string> privacyWindowTags;
    EXPECT_EQ(sceneSession->AddSessionBlackList(privacyWindowTags), WMError::WM_OK);
    EXPECT_EQ(sceneSession->RemoveSessionBlackList(privacyWindowTags), WMError::WM_OK);
    EXPECT_TRUE(addCalled);
    EXPECT_TRUE(removeCalled);
}

/**
 * @tc.name: UpdateCrossAxisOfLayout_CompatibilityMode01
 * @tc.desc: UpdateCrossAxisOfLayout Test - compatibility mode sub window inherits parent's cross axis state
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateCrossAxisOfLayout_CompatibilityMode01, TestSize.Level1)
{
    // Create parent session with cross axis state true
    SessionInfo parentInfo;
    parentInfo.abilityName_ = "ParentSession";
    parentInfo.bundleName_ = "ParentBundle";
    sptr<SceneSession> parentSession = sptr<SceneSession>::MakeSptr(parentInfo, nullptr);
    ASSERT_NE(parentSession, nullptr);
    parentSession->property_ = sptr<WindowSessionProperty>::MakeSptr();
    parentSession->SetCallingPid(1234);
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    compatibleModeProperty->SetIsAdaptToDragScale(true);
    parentSession->property_->SetCompatibleModeProperty(compatibleModeProperty);
    // Set parent cross axis state to true
    parentSession->isCrossAxisOfLayout_ = true;

    // Create child session (sub window) in compatibility mode
    SessionInfo childInfo;
    childInfo.abilityName_ = "ChildSession";
    childInfo.bundleName_ = "ChildBundle";
    sptr<SceneSessionMocker> childSession = sptr<SceneSessionMocker>::MakeSptr(childInfo, nullptr);
    childSession->SetCallingPid(1234); // Same pid as parent
    ASSERT_NE(childSession, nullptr);
    childSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    childSession->SetParentSession(parentSession);

    // UpdateCrossAxisOfLayout should inherit parent's cross axis state
    WSRect rect{ 100, 100, 200, 200 };
    EXPECT_CALL(*childSession, UpdateCrossAxis()).Times(1);
    childSession->SceneSession::UpdateCrossAxisOfLayout(rect);
    // Child should inherit parent's cross axis state
    EXPECT_EQ(childSession->IsCrossAxisOfLayout(), true);
}

/**
 * @tc.name: UpdateCrossAxisOfLayout_CompatibilityMode02
 * @tc.desc: UpdateCrossAxisOfLayout Test - compatibility mode sub window with parent cross axis false
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateCrossAxisOfLayout_CompatibilityMode02, TestSize.Level1)
{
    // Create parent session with cross axis state false
    SessionInfo parentInfo;
    parentInfo.abilityName_ = "ParentSession";
    parentInfo.bundleName_ = "ParentBundle";
    sptr<SceneSession> parentSession = sptr<SceneSession>::MakeSptr(parentInfo, nullptr);
    ASSERT_NE(parentSession, nullptr);
    parentSession->property_ = sptr<WindowSessionProperty>::MakeSptr();
    parentSession->SetCallingPid(1234);
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    compatibleModeProperty->SetIsAdaptToDragScale(true);
    parentSession->property_->SetCompatibleModeProperty(compatibleModeProperty);
    // Set parent cross axis state to false
    parentSession->isCrossAxisOfLayout_ = false;

    // Create child session (sub window) in compatibility mode
    SessionInfo childInfo;
    childInfo.abilityName_ = "ChildSession";
    childInfo.bundleName_ = "ChildBundle";
    sptr<SceneSessionMocker> childSession = sptr<SceneSessionMocker>::MakeSptr(childInfo, nullptr);
    childSession->SetCallingPid(1234);
    ASSERT_NE(childSession, nullptr);
    childSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    childSession->SetParentSession(parentSession);

    // UpdateCrossAxisOfLayout should inherit parent's cross axis state
    WSRect rect{ 100, 100, 200, 200 };
    EXPECT_CALL(*childSession, UpdateCrossAxis()).Times(1);
    childSession->SceneSession::UpdateCrossAxisOfLayout(rect);
    // Child should inherit parent's cross axis state (false)
    EXPECT_EQ(childSession->IsCrossAxisOfLayout(), false);
}

/**
 * @tc.name: UpdateCrossAxisOfLayout_CompatibilityMode03
 * @tc.desc: UpdateCrossAxisOfLayout Test - non-compatibility mode uses rect overlap check
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateCrossAxisOfLayout_CompatibilityMode03, TestSize.Level1)
{
    // Setup fold screen status with fold crease
    PcFoldScreenManager::GetInstance().UpdateFoldScreenStatus(
        0, SuperFoldStatus::HALF_FOLDED, { 0, 0, 2472, 1648 }, { 0, 1648, 2472, 1648 }, { 0, 1624, 2472, 1648 });

    // Create main window session (not a sub window)
    SessionInfo info;
    info.abilityName_ = "UpdateCrossAxisOfLayout_CompatibilityMode03";
    info.bundleName_ = "UpdateCrossAxisOfLayout_CompatibilityMode03";
    sptr<SceneSessionMocker> sceneSession = sptr<SceneSessionMocker>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    // Rect that overlaps with fold crease (posY_ 1624-3272)
    WSRect overlapRect{ 100, 1700, 200, 200 };
    EXPECT_CALL(*sceneSession, UpdateCrossAxis()).Times(1);
    sceneSession->SceneSession::UpdateCrossAxisOfLayout(overlapRect);
    // Should detect cross axis because rect overlaps with fold crease
    EXPECT_EQ(sceneSession->IsCrossAxisOfLayout(), true);

    // Rect that does not overlap with fold crease
    WSRect nonOverlapRect{ 100, 100, 200, 200 };
    EXPECT_CALL(*sceneSession, UpdateCrossAxis()).Times(1);
    sceneSession->SceneSession::UpdateCrossAxisOfLayout(nonOverlapRect);
    // Should not detect cross axis
    EXPECT_EQ(sceneSession->IsCrossAxisOfLayout(), false);
}

/**
 * @tc.name: UpdateCrossAxisOfLayout_CompatibilityMode04
 * @tc.desc: UpdateCrossAxisOfLayout Test - sub window without parent uses rect overlap check
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateCrossAxisOfLayout_CompatibilityMode04, TestSize.Level1)
{
    // Setup fold screen status
    PcFoldScreenManager::GetInstance().UpdateFoldScreenStatus(
        0, SuperFoldStatus::HALF_FOLDED, { 0, 0, 2472, 1648 }, { 0, 1648, 2472, 1648 }, { 0, 1624, 2472, 1648 });

    // Create sub window without parent session
    SessionInfo info;
    info.abilityName_ = "UpdateCrossAxisOfLayout_CompatibilityMode04";
    info.bundleName_ = "UpdateCrossAxisOfLayout_CompatibilityMode04";
    sptr<SceneSessionMocker> sceneSession = sptr<SceneSessionMocker>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    // No parent session set

    // Rect that overlaps with fold crease
    WSRect overlapRect{ 100, 1700, 200, 200 };
    EXPECT_CALL(*sceneSession, UpdateCrossAxis()).Times(1);
    sceneSession->SceneSession::UpdateCrossAxisOfLayout(overlapRect);
    // Should use rect overlap check since no parent
    EXPECT_EQ(sceneSession->IsCrossAxisOfLayout(), true);
}

/**
 * @tc.name: IsCrossAxisOfLayout_Polymorphism
 * @tc.desc: IsCrossAxisOfLayout Test - verify polymorphism through base class pointer
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, IsCrossAxisOfLayout_Polymorphism, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "IsCrossAxisOfLayout_Polymorphism";
    info.bundleName_ = "IsCrossAxisOfLayout_Polymorphism";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    // Test through base class pointer
    sptr<Session> baseSession = sceneSession;
    ASSERT_NE(baseSession, nullptr);

    // Default value is false
    EXPECT_EQ(baseSession->IsCrossAxisOfLayout(), false);

    // Set cross axis state through derived class
    sceneSession->isCrossAxisOfLayout_ = true;

    // Should return true through base class pointer (polymorphism)
    EXPECT_EQ(baseSession->IsCrossAxisOfLayout(), true);
}

/**
 * @tc.name: UpdateUIParam_ZOrder_WhenNotPcScenePanel
 * @tc.desc: Verify ZOrder is updated when isPcScenePanel_ is false
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateUIParam_ZOrder_WhenNotPcScenePanel, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateUIParam_ZOrder_WhenNotPcScenePanel";
    info.bundleName_ = "UpdateUIParam_ZOrder_WhenNotPcScenePanel";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    session->Session::SetSessionState(SessionState::STATE_FOREGROUND);

    session->isPcScenePanel_ = false;
    session->systemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    session->zOrder_ = 0;
    session->dirtyFlags_ = 0;

    SessionUIParam uiParam;
    uiParam.interactive_ = true;
    uiParam.zOrder_ = 10;

    uint32_t result = session->UpdateUIParam(uiParam);

    EXPECT_TRUE(result & static_cast<uint32_t>(SessionUIDirtyFlag::Z_ORDER));
    EXPECT_EQ(session->zOrder_, 10u);
}

/**
 * @tc.name: UpdateUIParam_ZOrder_WhenPcScenePanelAndNotPcWindow
 * @tc.desc: Verify ZOrder is updated when isPcScenePanel_ is true and IsPcWindow() returns false
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateUIParam_ZOrder_WhenPcScenePanelAndNotPcWindow, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateUIParam_ZOrder_WhenPcScenePanelAndNotPcWindow";
    info.bundleName_ = "UpdateUIParam_ZOrder_WhenPcScenePanelAndNotPcWindow";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    session->Session::SetSessionState(SessionState::STATE_FOREGROUND);

    session->isPcScenePanel_ = true;
    session->systemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    session->zOrder_ = 0;
    session->dirtyFlags_ = 0;

    SessionUIParam uiParam;
    uiParam.interactive_ = true;
    uiParam.zOrder_ = 10;

    uint32_t result = session->UpdateUIParam(uiParam);

    EXPECT_TRUE(result & static_cast<uint32_t>(SessionUIDirtyFlag::Z_ORDER));
    EXPECT_EQ(session->zOrder_, 10u);
}

/**
 * @tc.name: UpdateUIParam_NoZOrder_WhenPcScenePanelAndPcWindow
 * @tc.desc: Verify ZOrder is not updated when isPcScenePanel_ is true and IsPcWindow() returns true
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateUIParam_NoZOrder_WhenPcScenePanelAndPcWindow, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateUIParam_NoZOrder_WhenPcScenePanelAndPcWindow";
    info.bundleName_ = "UpdateUIParam_NoZOrder_WhenPcScenePanelAndPcWindow";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    session->Session::SetSessionState(SessionState::STATE_FOREGROUND);

    session->isPcScenePanel_ = true;
    session->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    session->zOrder_ = 0;
    session->dirtyFlags_ = 0;

    SessionUIParam uiParam;
    uiParam.interactive_ = true;
    uiParam.zOrder_ = 10;

    uint32_t result = session->UpdateUIParam(uiParam);

    EXPECT_FALSE(result & static_cast<uint32_t>(SessionUIDirtyFlag::Z_ORDER));
    EXPECT_EQ(session->zOrder_, 0u);
}

/**
 * @tc.name: UpdateUIParam_ZOrder_WhenNotPcScenePanelAndPcWindow
 * @tc.desc: Verify ZOrder is updated when isPcScenePanel_ is false and IsPcWindow() returns true
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, UpdateUIParam_ZOrder_WhenNotPcScenePanelAndPcWindow, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateUIParam_ZOrder_WhenNotPcScenePanelAndPcWindow";
    info.bundleName_ = "UpdateUIParam_ZOrder_WhenNotPcScenePanelAndPcWindow";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    session->Session::SetSessionState(SessionState::STATE_FOREGROUND);

    session->isPcScenePanel_ = false;
    session->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    session->zOrder_ = 0;
    session->dirtyFlags_ = 0;

    SessionUIParam uiParam;
    uiParam.interactive_ = true;
    uiParam.zOrder_ = 10;

    uint32_t result = session->UpdateUIParam(uiParam);

    EXPECT_TRUE(result & static_cast<uint32_t>(SessionUIDirtyFlag::Z_ORDER));
    EXPECT_EQ(session->zOrder_, 10u);
}

/**
 * @tc.name: TransferPointerEventInner_SubWindowDrag
 * @tc.desc: Test TransferPointerEventInner with sub window drag to cover RaiseToAppTopForPointDown branch
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, TransferPointerEventInner_SubWindowDrag, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "TransferPointerEventInner_SubWindowDrag";
    info.bundleName_ = "TransferPointerEventInner_SubWindowDrag";
    info.windowType_ = static_cast<uint32_t>(WindowType::APP_SUB_WINDOW_BASE);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);

    session->property_->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    session->property_->SetDragEnabled(true);
    session->property_->SetWindowType(WindowType::APP_SUB_WINDOW_BASE);
    session->SetSessionState(SessionState::STATE_ACTIVE);
    session->dragActivatedBitmap_ = DRAG_ACTIVATE_ALL_MASK;
    WindowLimits limits = {100, 1000, 50, 800, FLT_MAX, 0.0f};
    session->property_->SetWindowLimits(limits);
    WSRect rect = {0, 0, 800, 600};
    session->SetSessionRect(rect);
    SystemSessionConfig systemConfig;
    systemConfig.windowUIType_ = WindowUIType::PC_WINDOW;
    session->SetSystemConfig(systemConfig);

    session->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(session));
    session->moveDragController_->limits_ = limits;
    session->moveDragController_->moveDragProperty_.originalRect_ = rect;
    session->moveDragController_->decoration_ = {0, 0, 0, 0};
    bool raiseToTopCalled = false;
    session->SetRaiseToAppTopForPointDownFunc([&raiseToTopCalled]() { raiseToTopCalled = true; });

    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_DOWN);
    pointerEvent->SetPointerId(0);
    pointerEvent->SetSourceType(MMI::PointerEvent::SOURCE_TYPE_MOUSE);
    pointerEvent->SetButtonId(MMI::PointerEvent::MOUSE_BUTTON_LEFT);
    pointerEvent->SetTargetDisplayId(0);
    MMI::PointerEvent::PointerItem pointerItem;
    pointerItem.SetPointerId(0);
    pointerItem.SetDisplayX(100);
    pointerItem.SetDisplayY(100);
    pointerItem.SetWindowX(-5);
    pointerItem.SetWindowY(-5);
    pointerItem.SetOriginPointerId(0);
    pointerEvent->AddPointerItem(pointerItem);

    WSError result = session->TransferPointerEventInner(pointerEvent, false);
    EXPECT_TRUE(WindowHelper::IsSubWindow(session->GetWindowType()));
    if (result == WSError::WS_OK) {
        EXPECT_TRUE(raiseToTopCalled);
    }
}

/**
 * @tc.name: TransferPointerEventInner_SubWindowDragMove
 * @tc.desc: Test TransferPointerEventInner with sub window drag move event (isPointDown == false)
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, TransferPointerEventInner_SubWindowDragMove, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "TransferPointerEventInner_SubWindowDragMove";
    info.bundleName_ = "TransferPointerEventInner_SubWindowDragMove";
    info.windowType_ = static_cast<uint32_t>(WindowType::APP_SUB_WINDOW_BASE);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);

    session->property_->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    session->property_->SetDragEnabled(true);
    session->property_->SetWindowType(WindowType::APP_SUB_WINDOW_BASE);
    session->SetSessionState(SessionState::STATE_ACTIVE);
    session->dragActivatedBitmap_ = DRAG_ACTIVATE_ALL_MASK;
    WindowLimits limits = {100, 1000, 50, 800, FLT_MAX, 0.0f};
    session->property_->SetWindowLimits(limits);
    WSRect rect = {0, 0, 800, 600};
    session->SetSessionRect(rect);
    SystemSessionConfig systemConfig;
    systemConfig.windowUIType_ = WindowUIType::PC_WINDOW;
    session->SetSystemConfig(systemConfig);

    session->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(session));
    session->moveDragController_->limits_ = limits;
    session->moveDragController_->moveDragProperty_.originalRect_ = rect;
    session->moveDragController_->decoration_ = {0, 0, 0, 0};
    int raiseToTopCount = 0;
    session->SetRaiseToAppTopForPointDownFunc([&raiseToTopCount]() { raiseToTopCount++; });

    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_DOWN);
    pointerEvent->SetPointerId(0);
    pointerEvent->SetSourceType(MMI::PointerEvent::SOURCE_TYPE_MOUSE);
    pointerEvent->SetButtonId(MMI::PointerEvent::MOUSE_BUTTON_LEFT);
    pointerEvent->SetTargetDisplayId(0);
    MMI::PointerEvent::PointerItem pointerItem;
    pointerItem.SetPointerId(0);
    pointerItem.SetDisplayX(100);
    pointerItem.SetDisplayY(100);
    pointerItem.SetWindowX(-5);
    pointerItem.SetWindowY(-5);
    pointerItem.SetOriginPointerId(0);
    pointerEvent->AddPointerItem(pointerItem);

    // Step 1: POINTER_ACTION_DOWN starts the drag, sub window should raise (isPointDown == true)
    WSError downResult = session->TransferPointerEventInner(pointerEvent, false);
    EXPECT_EQ(WSError::WS_OK, downResult);
    EXPECT_EQ(1, raiseToTopCount);

    // Step 2: POINTER_ACTION_MOVE during ongoing drag (isPointDown == false),
    // sub window should not raise again
    pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_MOVE);
    WSError moveResult = session->TransferPointerEventInner(pointerEvent, false);
    EXPECT_EQ(WSError::WS_OK, moveResult);
    EXPECT_EQ(1, raiseToTopCount);
}

/**
 * @tc.name: TransferPointerEventInner_MainWindowDrag
 * @tc.desc: Test TransferPointerEventInner with main window drag (isSubWindow == false)
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, TransferPointerEventInner_MainWindowDrag, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "TransferPointerEventInner_MainWindowDrag";
    info.bundleName_ = "TransferPointerEventInner_MainWindowDrag";
    info.windowType_ = static_cast<uint32_t>(WindowType::APP_MAIN_WINDOW_BASE);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);

    session->property_->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    session->property_->SetDragEnabled(true);
    session->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    session->SetSessionState(SessionState::STATE_ACTIVE);
    session->dragActivatedBitmap_ = DRAG_ACTIVATE_ALL_MASK;
    WindowLimits limits = {100, 1000, 50, 800, FLT_MAX, 0.0f};
    session->property_->SetWindowLimits(limits);
    WSRect rect = {0, 0, 800, 600};
    session->SetSessionRect(rect);
    SystemSessionConfig systemConfig;
    systemConfig.windowUIType_ = WindowUIType::PC_WINDOW;
    session->SetSystemConfig(systemConfig);

    session->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(session));
    session->moveDragController_->limits_ = limits;
    session->moveDragController_->moveDragProperty_.originalRect_ = rect;
    session->moveDragController_->decoration_ = {0, 0, 0, 0};
    bool raiseToTopCalled = false;
    session->SetRaiseToAppTopForPointDownFunc([&raiseToTopCalled]() { raiseToTopCalled = true; });

    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_DOWN);
    pointerEvent->SetPointerId(0);
    pointerEvent->SetSourceType(MMI::PointerEvent::SOURCE_TYPE_MOUSE);
    pointerEvent->SetButtonId(MMI::PointerEvent::MOUSE_BUTTON_LEFT);
    pointerEvent->SetTargetDisplayId(0);
    MMI::PointerEvent::PointerItem pointerItem;
    pointerItem.SetPointerId(0);
    pointerItem.SetDisplayX(100);
    pointerItem.SetDisplayY(100);
    pointerItem.SetWindowX(-5);
    pointerItem.SetWindowY(-5);
    pointerItem.SetOriginPointerId(0);
    pointerEvent->AddPointerItem(pointerItem);

    WSError result = session->TransferPointerEventInner(pointerEvent, false);
    EXPECT_TRUE(WindowHelper::IsMainWindow(session->GetWindowType()));
    if (result == WSError::WS_OK) {
        EXPECT_FALSE(raiseToTopCalled);
    }
}

/**
 * @tc.name: OnSessionEventInterruptDragOnMaximize01
 * @tc.desc: EVENT_MAXIMIZE should interrupt ongoing move
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, OnSessionEventInterruptDragOnMaximize01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "OnSessionEventInterruptDragOnMaximize01";
    info.bundleName_ = "OnSessionEventInterruptDragOnMaximize01";
    info.windowType_ = static_cast<uint32_t>(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    auto moveDragController = sptr<MoveDragController>::MakeSptr(wptr(session));
    session->moveDragController_ = moveDragController;
 
    session->moveDragController_->hasPointDown_ = true;
    session->moveDragController_->SetStartMoveFlag(true);
    ASSERT_TRUE(session->moveDragController_->GetStartMoveFlag());
 
    auto ret = session->OnSessionEvent(SessionEvent::EVENT_MAXIMIZE);
    EXPECT_EQ(ret, WSError::WS_OK);
    EXPECT_FALSE(session->moveDragController_->GetStartMoveFlag());
}
 
/**
 * @tc.name: OnSessionEventInterruptDragOnMaximize02
 * @tc.desc: EVENT_MAXIMIZE should interrupt ongoing drag
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, OnSessionEventInterruptDragOnMaximize02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "OnSessionEventInterruptDragOnMaximize02";
    info.bundleName_ = "OnSessionEventInterruptDragOnMaximize02";
    info.windowType_ = static_cast<uint32_t>(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    auto moveDragController = sptr<MoveDragController>::MakeSptr(wptr(session));
    session->moveDragController_ = moveDragController;
 
    session->moveDragController_->SetStartDragFlag(true);
    ASSERT_TRUE(session->moveDragController_->GetStartDragFlag());
 
    auto ret = session->OnSessionEvent(SessionEvent::EVENT_MAXIMIZE);
    EXPECT_EQ(ret, WSError::WS_OK);
    EXPECT_FALSE(session->moveDragController_->GetStartDragFlag());
}
 
/**
 * @tc.name: OnSessionEventInterruptDragOnMaximize03
 * @tc.desc: EVENT_MAXIMIZE_FULLSCREEN should interrupt ongoing move
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, OnSessionEventInterruptDragOnMaximize03, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "OnSessionEventInterruptDragOnMaximize03";
    info.bundleName_ = "OnSessionEventInterruptDragOnMaximize03";
    info.windowType_ = static_cast<uint32_t>(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    auto moveDragController = sptr<MoveDragController>::MakeSptr(wptr(session));
    session->moveDragController_ = moveDragController;
 
    session->moveDragController_->hasPointDown_ = true;
    session->moveDragController_->SetStartMoveFlag(true);
    ASSERT_TRUE(session->moveDragController_->GetStartMoveFlag());
 
    auto ret = session->OnSessionEvent(SessionEvent::EVENT_MAXIMIZE_FULLSCREEN);
    EXPECT_EQ(ret, WSError::WS_OK);
    EXPECT_FALSE(session->moveDragController_->GetStartMoveFlag());
}
 
/**
 * @tc.name: OnSessionEventInterruptDragOnMaximize04
 * @tc.desc: EVENT_MAXIMIZE should not interrupt when no drag/move is active
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, OnSessionEventInterruptDragOnMaximize04, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "OnSessionEventInterruptDragOnMaximize04";
    info.bundleName_ = "OnSessionEventInterruptDragOnMaximize04";
    info.windowType_ = static_cast<uint32_t>(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    auto moveDragController = sptr<MoveDragController>::MakeSptr(wptr(session));
    session->moveDragController_ = moveDragController;
 
    ASSERT_FALSE(session->moveDragController_->GetStartMoveFlag());
    ASSERT_FALSE(session->moveDragController_->GetStartDragFlag());
 
    auto ret = session->OnSessionEvent(SessionEvent::EVENT_MAXIMIZE);
    EXPECT_EQ(ret, WSError::WS_OK);
}
 
/**
 * @tc.name: OnSessionEventInterruptDragOnMaximize05
 * @tc.desc: Other events should not interrupt drag
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest5, OnSessionEventInterruptDragOnMaximize05, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "OnSessionEventInterruptDragOnMaximize05";
    info.bundleName_ = "OnSessionEventInterruptDragOnMaximize05";
    info.windowType_ = static_cast<uint32_t>(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    auto moveDragController = sptr<MoveDragController>::MakeSptr(wptr(session));
    session->moveDragController_ = moveDragController;
 
    session->moveDragController_->hasPointDown_ = true;
    session->moveDragController_->SetStartMoveFlag(true);
    ASSERT_TRUE(session->moveDragController_->GetStartMoveFlag());
 
    session->OnSessionEvent(SessionEvent::EVENT_RECOVER);
    EXPECT_TRUE(session->moveDragController_->GetStartMoveFlag());
}
} // namespace
} // namespace Rosen
} // namespace OHOS
