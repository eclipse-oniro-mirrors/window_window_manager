/*
 * Copyright (c) 2023 Huawei Device Co., Ltd.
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

#include "window_helper.h"
#include "display_manager.h"
#include "pointer_event.h"

#include <gtest/gtest.h>
#include "key_event.h"
#include "session/host/include/scene_session.h"
#include "session/host/include/sub_session.h"
#include "session/host/include/system_session.h"
#include "session/host/include/main_session.h"
#include "wm_common.h"
#include "mock/mock_session_stage.h"
#include "mock/mock_accesstoken_kit.h"
#include "input_event.h"
#include <pointer_event.h>
#include <ui/rs_surface_node.h>

using namespace testing;
using namespace testing::ext;
namespace OHOS {
namespace Rosen {
namespace {
std::string logMsg;
void SceneSessionLogCallback(const LogType type,
                             const LogLevel level,
                             const unsigned int domain,
                             const char* tag,
                             const char* msg)
{
    logMsg = msg;
}
} // namespace
constexpr int WAIT_ASYNC_US = 1000000;
constexpr DisplayId VIRTUAL_DISPLAY_ID = 999;
class SceneSessionTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

private:
    sptr<SceneSession> session_;
};

void SceneSessionTest::SetUpTestCase() {}

void SceneSessionTest::TearDownTestCase() {}

void SceneSessionTest::SetUp()
{
    SessionInfo info;
    session_ = sptr<SceneSession>::MakeSptr(info, nullptr);
}

void SceneSessionTest::TearDown() {}

namespace {

/**
 * @tc.name: SetGlobalMaximizeMode01
 * @tc.desc: SetGlobalMaximizeMode
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetGlobalMaximizeMode01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetGlobalMaximizeMode01";
    info.bundleName_ = "SetGlobalMaximizeMode01";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    sceneSession->isActive_ = true;
    auto result = sceneSession->SetGlobalMaximizeMode(MaximizeMode::MODE_AVOID_SYSTEM_BAR);
    ASSERT_EQ(result, WSError::WS_OK);
}

/**
 * @tc.name: GetGlobalMaximizeMode01
 * @tc.desc: GetGlobalMaximizeMode
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, GetGlobalMaximizeMode01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetGlobalMaximizeMode01";
    info.bundleName_ = "GetGlobalMaximizeMode01";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    sceneSession->isActive_ = true;
    MaximizeMode mode;
    auto result = sceneSession->GetGlobalMaximizeMode(mode);
    ASSERT_EQ(result, WSError::WS_OK);
}

/**
 * @tc.name: GlobalMaximizeMode01
 * @tc.desc: GlobalMaximizeMode MODE_AVOID_SYSTEM_BAR
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, GlobalMaximizeMode01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "GlobalMaximizeMode01";
    info.bundleName_ = "GlobalMaximizeMode01";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    sceneSession->isActive_ = true;
    auto result = sceneSession->SetGlobalMaximizeMode(MaximizeMode::MODE_AVOID_SYSTEM_BAR);
    ASSERT_EQ(result, WSError::WS_OK);

    MaximizeMode mode;
    result = sceneSession->GetGlobalMaximizeMode(mode);
    ASSERT_EQ(result, WSError::WS_OK);
    ASSERT_EQ(mode, MaximizeMode::MODE_AVOID_SYSTEM_BAR);
}

/**
 * @tc.name: GlobalMaximizeMode02
 * @tc.desc: GlobalMaximizeMode MODE_FULL_FILL
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, GlobalMaximizeMode02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "GlobalMaximizeMode02";
    info.bundleName_ = "GlobalMaximizeMode02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    sceneSession->isActive_ = true;
    auto result = sceneSession->SetGlobalMaximizeMode(MaximizeMode::MODE_FULL_FILL);
    ASSERT_EQ(result, WSError::WS_OK);
    MaximizeMode mode;
    result = sceneSession->GetGlobalMaximizeMode(mode);
    ASSERT_EQ(result, WSError::WS_OK);
    ASSERT_EQ(mode, MaximizeMode::MODE_FULL_FILL);
}

/**
 * @tc.name: SetAndGetPipTemplateInfo
 * @tc.desc: SetAndGetPipTemplateInfo Test
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetAndGetPipTemplateInfo, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "Background01";
    info.bundleName_ = "Background01";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    sceneSession->isActive_ = true;
    PiPTemplateInfo pipTemplateInfo;
    pipTemplateInfo.pipTemplateType = static_cast<uint32_t>(PiPTemplateType::VIDEO_CALL);
    sceneSession->SetPiPTemplateInfo(pipTemplateInfo);
    ASSERT_EQ(sceneSession->GetPiPTemplateInfo().pipTemplateType, static_cast<uint32_t>(PiPTemplateType::VIDEO_CALL));

    pipTemplateInfo.pipTemplateType = static_cast<uint32_t>(PiPTemplateType::VIDEO_MEETING);
    sceneSession->SetPiPTemplateInfo(pipTemplateInfo);
    ASSERT_EQ(sceneSession->GetPiPTemplateInfo().pipTemplateType,
              static_cast<uint32_t>(PiPTemplateType::VIDEO_MEETING));
}

/**
 * @tc.name: UpdateWindowSceneAfterCustomAnimation01
 * @tc.desc: UpdateWindowSceneAfterCustomAnimation
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, UpdateWindowSceneAfterCustomAnimation01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "Background01";
    info.bundleName_ = "Background01";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    sceneSession->isActive_ = true;
    auto result = sceneSession->UpdateWindowSceneAfterCustomAnimation(false);
    ASSERT_EQ(result, WSError::WS_OK);
    result = sceneSession->UpdateWindowSceneAfterCustomAnimation(true);
    ASSERT_EQ(result, WSError::WS_OK);
}

/**
 * @tc.name: SetZOrder01
 * @tc.desc: SetZOrder
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetZOrder01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetZOrder01";
    info.bundleName_ = "SetZOrder01";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    uint32_t zOrder = 2;
    sceneSession->SetZOrder(zOrder);
    usleep(WAIT_ASYNC_US);
    ASSERT_EQ(zOrder, sceneSession->zOrder_);
}

/**
 * @tc.name: GetTouchHotAreas01
 * @tc.desc: GetTouchHotAreas
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, GetTouchHotAreas01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "Background01";
    info.bundleName_ = "GetTouchHotAreas01";
    sptr<Rosen::ISession> session_;
    sptr<SceneSession::SpecificSessionCallback> specificCallback_ =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    EXPECT_NE(specificCallback_, nullptr);
    sptr<SceneSession> sceneSession;
    sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    Rect windowRect = { 1, 1, 1, 1 };
    std::vector<Rect> rects;
    uint32_t hotAreasNum = 10;
    uint32_t hotAreaWidth = windowRect.width_ / hotAreasNum;
    uint32_t hotAreaHeight = windowRect.height_ / hotAreasNum;
    for (uint32_t i = 0; i < hotAreasNum; ++i) {
        rects.emplace_back(Rect{ hotAreaWidth * i, hotAreaHeight * i, hotAreaWidth, hotAreaHeight });
    }
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    ASSERT_NE(nullptr, property);
    property->SetTouchHotAreas(rects);
    ASSERT_NE(rects, sceneSession->GetTouchHotAreas());
}

/**
 * @tc.name: SetTurnScreenOn01
 * @tc.desc: SetTurnScreenOn
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetTurnScreenOn01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetTurnScreenOn01";
    info.bundleName_ = "SetTurnScreenOn01";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    ASSERT_EQ(WSError::WS_OK, sceneSession->SetTurnScreenOn(true));
    ASSERT_EQ(true, sceneSession->IsTurnScreenOn());
}

/**
 * @tc.name: SetTurnScreenOn02
 * @tc.desc: SetTurnScreenOn
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetTurnScreenOn02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetTurnScreenOn02";
    info.bundleName_ = "SetTurnScreenOn02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    ASSERT_EQ(WSError::WS_OK, sceneSession->SetTurnScreenOn(false));
    ASSERT_EQ(false, sceneSession->IsTurnScreenOn());
}

/**
 * @tc.name: UpdateWindowAnimationFlag01
 * @tc.desc: UpdateWindowAnimationFlag true
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, UpdateWindowAnimationFlag01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateWindowAnimationFlag01";
    info.bundleName_ = "UpdateWindowAnimationFlag01";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    ASSERT_EQ(WSError::WS_OK, sceneSession->UpdateWindowAnimationFlag(true));
}

/**
 * @tc.name: UpdateWindowAnimationFlag02
 * @tc.desc: UpdateWindowAnimationFlag false
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, UpdateWindowAnimationFlag02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateWindowAnimationFlag02";
    info.bundleName_ = "UpdateWindowAnimationFlag02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    ASSERT_EQ(WSError::WS_OK, sceneSession->UpdateWindowAnimationFlag(false));
}

/**
 * @tc.name: SetKeepScreenOn01
 * @tc.desc: SetKeepScreenOn true
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetKeepScreenOn01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetKeepScreenOn01";
    info.bundleName_ = "SetKeepScreenOn01";
    info.windowType_ = 1;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    EXPECT_EQ(sceneSession->SetKeepScreenOn(true), WSError::WS_OK);
    EXPECT_EQ(sceneSession->IsKeepScreenOn(), true);
    EXPECT_EQ(sceneSession->SetKeepScreenOn(false), WSError::WS_OK);
    EXPECT_EQ(sceneSession->IsKeepScreenOn(), false);
}

/**
 * @tc.name: IsKeepScreenOn01
 * @tc.desc: IsKeepScreenOn true
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, IsKeepScreenOn01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "IsKeepScreenOn01";
    info.bundleName_ = "IsKeepScreenOn01";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    ASSERT_EQ(WSError::WS_OK, sceneSession->SetKeepScreenOn(true));
    ASSERT_EQ(true, sceneSession->IsKeepScreenOn());
}

/**
 * @tc.name: IsKeepScreenOn02
 * @tc.desc: IsKeepScreenOn false
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, IsKeepScreenOn02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "IsKeepScreenOn02";
    info.bundleName_ = "IsKeepScreenOn02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    ASSERT_EQ(WSError::WS_OK, sceneSession->SetKeepScreenOn(false));
    ASSERT_EQ(false, sceneSession->IsKeepScreenOn());
}

/**
 * @tc.name: SetViewKeepScreenOn01
 * @tc.desc: SetViewKeepScreenOn true
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetViewKeepScreenOn01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetViewKeepScreenOn01";
    info.bundleName_ = "SetViewKeepScreenOn01";
    info.windowType_ = 1;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    EXPECT_EQ(sceneSession->SetViewKeepScreenOn(true), WSError::WS_OK);
    EXPECT_EQ(sceneSession->IsViewKeepScreenOn(), true);
    EXPECT_EQ(sceneSession->SetViewKeepScreenOn(false), WSError::WS_OK);
    EXPECT_EQ(sceneSession->IsViewKeepScreenOn(), false);
}

/**
 * @tc.name: IsViewKeepScreenOn01
 * @tc.desc: IsViewKeepScreenOn true
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, IsViewKeepScreenOn01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "IsViewKeepScreenOn01";
    info.bundleName_ = "IsViewKeepScreenOn01";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    ASSERT_EQ(WSError::WS_OK, sceneSession->SetViewKeepScreenOn(true));
    ASSERT_EQ(true, sceneSession->IsViewKeepScreenOn());
}

/**
 * @tc.name: IsViewKeepScreenOn02
 * @tc.desc: IsViewKeepScreenOn false
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, IsViewKeepScreenOn02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "IsViewKeepScreenOn02";
    info.bundleName_ = "IsViewKeepScreenOn02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    ASSERT_EQ(WSError::WS_OK, sceneSession->SetViewKeepScreenOn(false));
    ASSERT_EQ(false, sceneSession->IsViewKeepScreenOn());
}

/**
 * @tc.name: HandleActionUpdateWindowShadowEnabled01
 * @tc.desc: HandleActionUpdateWindowShadowEnabled
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, HandleActionUpdateWindowShadowEnabled01, TestSize.Level1)
{
    WSPropertyChangeAction action = WSPropertyChangeAction::ACTION_UPDATE_WINDOW_SHADOW_ENABLED;
    SessionInfo info;
    info.abilityName_ = "HandleActionUpdateWindowShadowEnabled";
    info.bundleName_ = "HandleActionUpdateWindowShadowEnabled";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    sceneSession->property_->SetWindowType(WindowType::APP_SUB_WINDOW_BASE);
    MockAccesstokenKit::MockAccessTokenKitRet(-1);
    sceneSession->containerColorList_.insert("abc");
    auto ret = sceneSession->HandleActionUpdateWindowShadowEnabled(property, action);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_PERMISSION, ret);

    sceneSession->containerColorList_.insert("HandleActionUpdateWindowShadowEnabled");
    ret = sceneSession->HandleActionUpdateWindowShadowEnabled(property, action);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_CALLING, ret);

    sceneSession->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    ret = sceneSession->HandleActionUpdateWindowShadowEnabled(property, action);
    EXPECT_EQ(WMError::WM_OK, ret);
}

/**
 * @tc.name: GetWindowName
 * @tc.desc: GetWindowName
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, GetWindowName, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "Background01";
    info.bundleName_ = "GetWindowName";
    sptr<Rosen::ISession> session_;
    sptr<SceneSession> sceneSession;
    sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    ASSERT_NE("ww", sceneSession->GetWindowName());
}

/**
 * @tc.name: IsDecorEnable
 * @tc.desc: IsDecorEnable
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, IsDecorEnable, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "IsDecorEnable";
    info.bundleName_ = "IsDecorEnable";
    info.windowType_ = 1;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    ASSERT_EQ(true, sceneSession->IsDecorEnable());
    SessionInfo info_;
    info_.abilityName_ = "Background01";
    info_.bundleName_ = "IsDecorEnable";
    info_.windowType_ = 1000;
    sptr<SceneSession> sceneSession1 = sptr<SceneSession>::MakeSptr(info_, nullptr);
    EXPECT_NE(sceneSession1, nullptr);
    ASSERT_EQ(false, sceneSession1->IsDecorEnable());
}

/**
 * @tc.name: IsDecorEnable01
 * @tc.desc: IsDecorEnable
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, IsDecorEnable01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "Background01";
    info.bundleName_ = "IsDecorEnable01";
    info.windowType_ = 1;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    EXPECT_NE(sceneSession->property_, nullptr);
    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sceneSession->property_->SetDecorEnable(true);
    sceneSession->property_->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    ASSERT_EQ(true, sceneSession->IsDecorEnable());
}

/**
 * @tc.name: UpdateNativeVisibility
 * @tc.desc: UpdateNativeVisibility
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, UpdateNativeVisibility, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "Background01";
    info.bundleName_ = "UpdateNativeVisibility";
    info.windowType_ = 1;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    sceneSession->UpdateNativeVisibility(false);
    ASSERT_EQ(false, sceneSession->IsVisible());
    sceneSession->NotifyWindowVisibility();

    sptr<SessionStageMocker> mockSessionStage = sptr<SessionStageMocker>::MakeSptr();
    ASSERT_NE(mockSessionStage, nullptr);
    sceneSession->sessionStage_ = mockSessionStage;
    sceneSession->NotifyWindowVisibility();
}

/**
 * @tc.name: SetPrivacyMode01
 * @tc.desc: Set PrivacyMode as false
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetPrivacyMode01, TestSize.Level0)
{
    SessionInfo info;
    info.abilityName_ = "SetPrivacyMode01";
    info.bundleName_ = "SetPrivacyMode01";
    info.windowType_ = 1;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    sceneSession->SetSurfaceNode(surfaceNode);
    sceneSession->SetPrivacyMode(false);
    ASSERT_EQ(false, sceneSession->property_->GetPrivacyMode());
    ASSERT_EQ(false, sceneSession->property_->GetSystemPrivacyMode());
}

/**
 * @tc.name: SetPrivacyMode02
 * @tc.desc: Set PrivacyMode as true
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetPrivacyMode02, TestSize.Level0)
{
    SessionInfo info;
    info.abilityName_ = "SetPrivacyMode02";
    info.bundleName_ = "SetPrivacyMode";
    info.windowType_ = 1;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    sceneSession->SetSurfaceNode(surfaceNode);
    sceneSession->SetPrivacyMode(true);
    ASSERT_EQ(true, sceneSession->property_->GetPrivacyMode());
    ASSERT_EQ(true, sceneSession->property_->GetSystemPrivacyMode());
}

/**
 * @tc.name: SetPrivacyMode03
 * @tc.desc: Set PrivacyMode as true
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetPrivacyMode03, TestSize.Level0)
{
    SessionInfo info;
    info.abilityName_ = "TestAbility";
    info.bundleName_ = "TestBundle";
    info.windowType_ = static_cast<uint32_t>(WindowType::APP_SUB_WINDOW_BASE);
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    auto runner = AppExecFwk::EventRunner::Create("SceneSessionTest");
    auto handler = std::make_shared<AppExecFwk::EventHandler>(runner);
    sceneSession->SetEventHandler(handler, handler);
    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    sceneSession->SetSurfaceNode(surfaceNode);
    sceneSession->SetPrivacyMode(true);
    EXPECT_EQ(sceneSession->appUseControlMap_.size(), 0);
}

/**
 * @tc.name: UpdatePrivacyModeControlInfo01
 * @tc.desc: UpdatePrivacyModeControlInfo01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, UpdatePrivacyModeControlInfo01, Function | SmallTest | Level3)
{
    SessionInfo info;
    info.bundleName_ = "testBundleName";
    info.abilityName_ = "testAbilityName";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetPrivacyMode(true);
    sceneSession->property_ = property;
    sceneSession->UpdatePrivacyModeControlInfo();
    EXPECT_EQ(sceneSession->appUseControlMap_.size(), 1);
    EXPECT_EQ(sceneSession->appUseControlMap_[ControlAppType::PRIVACY_WINDOW].isNeedControl, true);
}

/**
 * @tc.name: UpdatePrivacyModeControlInfo02
 * @tc.desc: UpdatePrivacyModeControlInfo02
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, UpdatePrivacyModeControlInfo02, Function | SmallTest | Level3)
{
    SessionInfo info;
    info.bundleName_ = "testBundleName";
    info.abilityName_ = "testAbilityName";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->property_ = nullptr;
    sptr<SceneSession::SpecificSessionCallback> specificSessionCb =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    sptr<SceneSession> subSession = sptr<SceneSession>::MakeSptr(info, specificSessionCb);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetPrivacyMode(true);
    subSession->property_ = property;
    sceneSession->AddSubSession(subSession);
    sceneSession->UpdatePrivacyModeControlInfo();
    EXPECT_EQ(sceneSession->appUseControlMap_.size(), 0);
}

/**
 * @tc.name: HasChildSessionInPrivacyMode
 * @tc.desc: HasChildSessionInPrivacyMode
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, HasChildSessionInPrivacyMode, Function | SmallTest | Level3)
{
    SessionInfo info;
    info.bundleName_ = "testBundleName";
    info.abilityName_ = "testAbilityName";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->property_ = nullptr;
    sptr<SceneSession::SpecificSessionCallback> specificSessionCb =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    sptr<SceneSession> subSession = sptr<SceneSession>::MakeSptr(info, specificSessionCb);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetPrivacyMode(false);
    subSession->property_ = property;

    subSession->subSession_.push_back(nullptr);
    subSession->AddSubSession(sptr<SceneSession>::MakeSptr(info, specificSessionCb));
    sptr<SceneSession::SpecificSessionCallback> specificSessionCb2 =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    sptr<SceneSession> subSession2 = sptr<SceneSession>::MakeSptr(info, specificSessionCb2);
    sptr<WindowSessionProperty> property2 = sptr<WindowSessionProperty>::MakeSptr();
    property2->SetPrivacyMode(true);
    subSession2->property_ = property2;
    subSession->AddSubSession(subSession2);

    sceneSession->AddSubSession(subSession);
    EXPECT_EQ(sceneSession->HasChildSessionInPrivacyMode(), true);
}

/**
 * @tc.name: HasChildSessionInPrivacyMode02
 * @tc.desc: HasChildSessionInPrivacyMode02
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, HasChildSessionInPrivacyMode02, Function | SmallTest | Level3)
{
    SessionInfo info;
    info.bundleName_ = "testBundleName";
    info.abilityName_ = "testAbilityName";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->property_ = nullptr;
    sptr<SceneSession::SpecificSessionCallback> dialogSessionCb =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    sptr<SceneSession> dialogSession = sptr<SceneSession>::MakeSptr(info, dialogSessionCb);
    dialogSessionCb->onGetSceneSessionByIdCallback_ = [&dialogSession](int32_t id) { return dialogSession; };
    sceneSession->BindDialogToParentSession(dialogSession);
    EXPECT_FALSE(sceneSession->HasChildSessionInPrivacyMode());
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetPrivacyMode(false);
    dialogSession->property_ = property;
    EXPECT_FALSE(sceneSession->HasChildSessionInPrivacyMode());
    dialogSession->property_->SetPrivacyMode(true);
    EXPECT_TRUE(sceneSession->HasChildSessionInPrivacyMode());

    dialogSession->property_->SetPrivacyMode(false);
    sptr<SceneSession> dialogSession2 = sptr<SceneSession>::MakeSptr(info, nullptr);
    dialogSession2->property_ = sptr<WindowSessionProperty>::MakeSptr();
    dialogSession2->property_->SetPrivacyMode(true);
    dialogSession->BindDialogToParentSession(dialogSession2);
    EXPECT_FALSE(sceneSession->HasChildSessionInPrivacyMode());
}

/**
 * @tc.name: UpdateScreenshotAppEventRegistered
 * @tc.desc: UpdateScreenshotAppEventRegistered01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, UpdateScreenshotAppEventRegistered01, TestSize.Level0)
{
    SessionInfo info;
    info.abilityName_ = "test";
    info.bundleName_ = "test";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    auto ret = sceneSession->UpdateScreenshotAppEventRegistered(0, true);
    EXPECT_NE(ret, WMError::WM_OK);
}

/**
 * @tc.name: SetNotifyScreenshotAppEventRegisteredFunc
 * @tc.desc: SetNotifyScreenshotAppEventRegisteredFunc01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetNotifyScreenshotAppEventRegisteredFunc01, TestSize.Level0)
{
    SessionInfo info;
    info.abilityName_ = "test";
    info.bundleName_ = "test";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    sceneSession->SetNotifyScreenshotAppEventRegisteredFunc([](int32_t persistentId, bool isRegister) {});
    EXPECT_NE(sceneSession->updateScreenshotAppEventRegisteredFunc_, nullptr);
}

/**
 * @tc.name: UpdateAcrossDisplaysChangeRegistered
 * @tc.desc: UpdateAcrossDisplaysChangeRegistered01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, UpdateAcrossDisplaysChangeRegistered01, TestSize.Level0)
{
    SessionInfo info;
    info.abilityName_ = "test";
    info.bundleName_ = "test";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_PANEL);
    auto ret = sceneSession->UpdateAcrossDisplaysChangeRegistered(true);
    EXPECT_NE(ret, WMError::WM_ERROR_INVALID_CALLING);

    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ret = sceneSession->UpdateAcrossDisplaysChangeRegistered(true);
    EXPECT_NE(ret, WMError::WM_OK);
}

/**
 * @tc.name: ColorMode01
 * @tc.desc: Test OnUpdateColorMode And GetAbilityColorMode
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, ColorMode01, TestSize.Level0)
{
    SessionInfo info;
    info.abilityName_ = "test";
    info.bundleName_ = "test";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    std::string colorMode = "dark";
    bool hasDarkRes = true;
    auto ret = sceneSession->OnUpdateColorMode(colorMode, hasDarkRes);
    EXPECT_NE(WMError::WM_OK, ret);

    std::string resMode = sceneSession->GetAbilityColorMode();
    EXPECT_NE("dark", resMode);

    hasDarkRes = false;
    ret = sceneSession->OnUpdateColorMode(colorMode, hasDarkRes);
    EXPECT_NE(WMError::WM_OK, ret);
    resMode = sceneSession->GetAbilityColorMode();
    EXPECT_NE("auto", resMode);

    colorMode = "light";
    ret = sceneSession->OnUpdateColorMode(colorMode, hasDarkRes);
    EXPECT_NE(WMError::WM_OK, ret);
    resMode = sceneSession->GetAbilityColorMode();
    EXPECT_NE("light", resMode);
}

/**
 * @tc.name: IsMainWindowFullScreenAcrossDisplays
 * @tc.desc: IsMainWindowFullScreenAcrossDisplays01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, IsMainWindowFullScreenAcrossDisplays01, TestSize.Level0)
{
    bool isAcrossDisplays = false;
    SessionInfo info;
    info.abilityName_ = "test";
    info.bundleName_ = "test";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_PANEL);
    auto ret = sceneSession->IsMainWindowFullScreenAcrossDisplays(isAcrossDisplays);
    EXPECT_NE(ret, WMError::WM_ERROR_INVALID_CALLING);

    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    ret = sceneSession->IsMainWindowFullScreenAcrossDisplays(isAcrossDisplays);
    EXPECT_NE(ret, WMError::WM_OK);

    sptr<SceneSession> parentSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    parentSession->property_->SetPersistentId(12);
    sceneSession->SetParentSession(parentSession);
    ret = sceneSession->IsMainWindowFullScreenAcrossDisplays(isAcrossDisplays);
    EXPECT_NE(ret, WMError::WM_ERROR_NULLPTR);

    sptr<SceneSession::SpecificSessionCallback> callBack = sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    ASSERT_NE(nullptr, callBack);
    sceneSession->specificCallback_ = callBack;
    auto task = [&parentSession](int32_t persistentId) { return parentSession; };
    callBack->onGetSceneSessionByIdCallback_ = task;

    ret = sceneSession->IsMainWindowFullScreenAcrossDisplays(isAcrossDisplays);
    EXPECT_NE(ret, WMError::WM_ERROR_NULLPTR);
}

/**
 * @tc.name: SetFullScreenWaterfallMode
 * @tc.desc: SetFullScreenWaterfallMode true
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetFullScreenWaterfallMode, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "test";
    info.bundleName_ = "test";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->pcFoldScreenController_ =
        sptr<PcFoldScreenController>::MakeSptr(wptr(sceneSession), sceneSession->GetPersistentId());
    sceneSession->SetFullScreenWaterfallMode(true);
    EXPECT_EQ(true, sceneSession->IsFullScreenWaterfallMode());

    sceneSession->pcFoldScreenController_ = nullptr;
    sceneSession->SetFullScreenWaterfallMode(true);
    EXPECT_EQ(false, sceneSession->IsFullScreenWaterfallMode());
}

/**
 * @tc.name: NotifySubSessionAcrossDisplaysChange
 * @tc.desc: NotifySubSessionAcrossDisplaysChange01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, NotifySubSessionAcrossDisplaysChange01, TestSize.Level0)
{
    SessionInfo info;
    info.abilityName_ = "test";
    info.bundleName_ = "test";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    sptr<SceneSession> subSession1 = sptr<SceneSession>::MakeSptr(info, nullptr);
    subSession1->isRegisterAcrossDisplaysChanged_ = false;
    sptr<SceneSession> subSession2 = sptr<SceneSession>::MakeSptr(info, nullptr);
    subSession2->isRegisterAcrossDisplaysChanged_ = true;
    subSession2->sessionStage_ = nullptr;
    sptr<SceneSession> subSession3 = sptr<SceneSession>::MakeSptr(info, nullptr);
    subSession3->isRegisterAcrossDisplaysChanged_ = true;
    sptr<SessionStageMocker> mockSessionStage = sptr<SessionStageMocker>::MakeSptr();
    ASSERT_NE(mockSessionStage, nullptr);
    subSession3->sessionStage_ = mockSessionStage;
    sptr<SceneSession> subSession4 = nullptr;
    sceneSession->subSession_.push_back(subSession1);
    sceneSession->subSession_.push_back(subSession2);
    sceneSession->subSession_.push_back(subSession3);
    sceneSession->subSession_.push_back(subSession4);
    auto ret = sceneSession->NotifySubSessionAcrossDisplaysChange(true);
    EXPECT_NE(WMError::WM_OK, ret);
}

/**
 * @tc.name: NotifyFollowedParentWindowAcrossDisplaysChange
 * @tc.desc: NotifyFollowedParentWindowAcrossDisplaysChange01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, NotifyFollowedParentWindowAcrossDisplaysChange01, TestSize.Level0)
{
    SessionInfo info;
    info.abilityName_ = "test";
    info.bundleName_ = "test";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);

    sptr<SceneSession> subSession1 = sptr<SceneSession>::MakeSptr(info, nullptr);
    subSession1->property_->SetPersistentId(1);
    subSession1->isFollowParentLayout_ = false;
    sptr<SceneSession> subSession2 = sptr<SceneSession>::MakeSptr(info, nullptr);
    subSession2->property_->SetPersistentId(2);
    subSession2->isFollowParentLayout_ = true;
    subSession2->sessionStage_ = nullptr;
    sptr<SceneSession> subSession3 = sptr<SceneSession>::MakeSptr(info, nullptr);
    subSession3->property_->SetPersistentId(3);
    subSession3->isFollowParentLayout_ = true;
    sptr<SessionStageMocker> mockSessionStage = sptr<SessionStageMocker>::MakeSptr();
    ASSERT_NE(mockSessionStage, nullptr);
    subSession3->sessionStage_ = mockSessionStage;
    sptr<SceneSession> subSession4 = nullptr;

    sceneSession->notifySurfaceBoundsChangeFuncMap_[1] = nullptr;
    sceneSession->notifySurfaceBoundsChangeFuncMap_[2] = nullptr;
    sceneSession->notifySurfaceBoundsChangeFuncMap_[3] = nullptr;
    sceneSession->notifySurfaceBoundsChangeFuncMap_[4] = nullptr;

    sptr<SceneSession::SpecificSessionCallback> callBack = sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    ASSERT_NE(nullptr, callBack);
    sceneSession->specificCallback_ = callBack;

    auto task = [&subSession1, &subSession2, &subSession3, &subSession4](int32_t persistentId) {
        if (persistentId == 1) {
            return subSession1;
        } else if (persistentId == 2) {
            return subSession2;
        } else if (persistentId == 3) {
            return subSession3;
        }
        return subSession4;
    };
    callBack->onGetSceneSessionByIdCallback_ = task;
    auto ret = sceneSession->NotifyFollowedParentWindowAcrossDisplaysChange(true);
    EXPECT_NE(WMError::WM_OK, ret);
}

/**
 * @tc.name: IsFloatingWindowAppType01
 * @tc.desc: IsFloatingWindowAppType true
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, IsFloatingWindowAppType01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "IsFloatingWindowAppType01";
    info.bundleName_ = "IsFloatingWindowAppType01";
    info.windowType_ = 1;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    EXPECT_NE(sceneSession->property_, nullptr);
    sceneSession->property_->SetFloatingWindowAppType(true);
    ASSERT_EQ(true, sceneSession->IsFloatingWindowAppType());
}

/**
 * @tc.name: IsFloatingWindowAppType02
 * @tc.desc: IsFloatingWindowAppType false
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, IsFloatingWindowAppType02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "IsFloatingWindowAppType02";
    info.bundleName_ = "IsFloatingWindowAppType02";
    info.windowType_ = 1;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    EXPECT_NE(sceneSession->property_, nullptr);
    ASSERT_EQ(false, sceneSession->IsFloatingWindowAppType());
}

/**
 * @tc.name: NotifyIsCustomAnimationPlaying
 * @tc.desc: NotifyIsCustomAnimationPlaying
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, NotifyIsCustomAnimationPlaying, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "Background01";
    info.bundleName_ = "IsFloatingWindowAppType";
    info.windowType_ = 1;
    sptr<Rosen::ISession> session_;
    sptr<SceneSession::SpecificSessionCallback> specificCallback_ =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    EXPECT_NE(specificCallback_, nullptr);
    sptr<SceneSession> sceneSession;
    sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    sceneSession->NotifyIsCustomAnimationPlaying(false);

    sceneSession->onIsCustomAnimationPlaying_ = [](bool status) {};
    sceneSession->NotifyIsCustomAnimationPlaying(false);
}

/**
 * @tc.name: ModalUIExtension
 * @tc.desc: ModalUIExtension
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, ModalUIExtension, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "ModalUIExtension";
    info.bundleName_ = "ModalUIExtension";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    EXPECT_FALSE(sceneSession->GetLastModalUIExtensionEventInfo());
    ExtensionWindowEventInfo extensionInfo;
    extensionInfo.persistentId = 12345;
    extensionInfo.pid = 1234;
    extensionInfo.windowRect = { 1, 2, 3, 4 };
    sceneSession->AddNormalModalUIExtension(extensionInfo);

    auto getInfo = sceneSession->GetLastModalUIExtensionEventInfo();
    EXPECT_TRUE(getInfo);
    EXPECT_EQ(getInfo.value().persistentId, extensionInfo.persistentId);
    EXPECT_EQ(getInfo.value().pid, extensionInfo.pid);
    EXPECT_EQ(getInfo.value().windowRect, extensionInfo.windowRect);

    Rect windowRect = { 5, 6, 7, 8 };
    extensionInfo.windowRect = windowRect;
    sceneSession->UpdateNormalModalUIExtension(extensionInfo);
    getInfo = sceneSession->GetLastModalUIExtensionEventInfo();
    EXPECT_TRUE(getInfo);
    EXPECT_EQ(getInfo.value().windowRect, windowRect);

    sceneSession->RemoveNormalModalUIExtension(extensionInfo.persistentId);
    EXPECT_FALSE(sceneSession->GetLastModalUIExtensionEventInfo());
}

/**
 * @tc.name: GetNormalModalUIExtensionEventInfo01
 * @tc.desc: Get modal extension event info by persistentId with hit, miss and removed cases
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, GetNormalModalUIExtensionEventInfo01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetNormalModalUIExtensionEventInfo01";
    info.bundleName_ = "GetNormalModalUIExtensionEventInfo01";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    // Not found in empty list
    EXPECT_FALSE(sceneSession->GetNormalModalUIExtensionEventInfo(2001));

    ExtensionWindowEventInfo extensionInfo;
    extensionInfo.persistentId = 2001;
    extensionInfo.pid = 201;
    extensionInfo.startModalExtensionTimeStamp = 12345;
    extensionInfo.windowRect = { 1, 2, 3, 4 };
    extensionInfo.uiExtRect = { 5, 6, 7, 8 };
    extensionInfo.hasUpdatedRect = true;
    extensionInfo.isConstrainedModal = false;
    sceneSession->AddNormalModalUIExtension(extensionInfo);

    // Found by exact persistentId with all fields copied
    auto getInfo = sceneSession->GetNormalModalUIExtensionEventInfo(2001);
    EXPECT_TRUE(getInfo);
    EXPECT_EQ(getInfo.value().persistentId, extensionInfo.persistentId);
    EXPECT_EQ(getInfo.value().pid, extensionInfo.pid);
    EXPECT_EQ(getInfo.value().startModalExtensionTimeStamp, extensionInfo.startModalExtensionTimeStamp);
    EXPECT_EQ(getInfo.value().windowRect, extensionInfo.windowRect);
    EXPECT_EQ(getInfo.value().uiExtRect, extensionInfo.uiExtRect);
    EXPECT_TRUE(getInfo.value().hasUpdatedRect);
    EXPECT_FALSE(getInfo.value().isConstrainedModal);

    // Other persistentId not found
    EXPECT_FALSE(sceneSession->GetNormalModalUIExtensionEventInfo(2002));

    // Removed from list
    sceneSession->RemoveNormalModalUIExtension(2001);
    EXPECT_FALSE(sceneSession->GetNormalModalUIExtensionEventInfo(2001));
}

/**
 * @tc.name: GetNormalModalUIExtensionEventInfo02
 * @tc.desc: Get modal extension event info among multiple entries by exact persistentId
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, GetNormalModalUIExtensionEventInfo02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetNormalModalUIExtensionEventInfo02";
    info.bundleName_ = "GetNormalModalUIExtensionEventInfo02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    ExtensionWindowEventInfo firstInfo;
    firstInfo.persistentId = 3001;
    firstInfo.pid = 301;
    firstInfo.startModalExtensionTimeStamp = 100;
    firstInfo.windowRect = { 1, 1, 1, 1 };
    sceneSession->AddNormalModalUIExtension(firstInfo);

    ExtensionWindowEventInfo secondInfo;
    secondInfo.persistentId = 3002;
    secondInfo.pid = 302;
    secondInfo.startModalExtensionTimeStamp = 200;
    secondInfo.windowRect = { 2, 2, 2, 2 };
    secondInfo.uiExtRect = { 3, 3, 3, 3 };
    sceneSession->AddNormalModalUIExtension(secondInfo);

    // Each persistentId hits its own entry without cross interference
    auto getFirst = sceneSession->GetNormalModalUIExtensionEventInfo(3001);
    EXPECT_TRUE(getFirst);
    EXPECT_EQ(getFirst.value().pid, firstInfo.pid);
    EXPECT_EQ(getFirst.value().windowRect, firstInfo.windowRect);
    EXPECT_EQ(getFirst.value().uiExtRect, firstInfo.uiExtRect);

    auto getSecond = sceneSession->GetNormalModalUIExtensionEventInfo(3002);
    EXPECT_TRUE(getSecond);
    EXPECT_EQ(getSecond.value().pid, secondInfo.pid);
    EXPECT_EQ(getSecond.value().windowRect, secondInfo.windowRect);
    EXPECT_EQ(getSecond.value().uiExtRect, secondInfo.uiExtRect);

    // Unknown persistentId not found
    EXPECT_FALSE(sceneSession->GetNormalModalUIExtensionEventInfo(3999));

    // Remove one entry, the other is unaffected
    sceneSession->RemoveNormalModalUIExtension(3001);
    EXPECT_FALSE(sceneSession->GetNormalModalUIExtensionEventInfo(3001));
    auto getRemain = sceneSession->GetNormalModalUIExtensionEventInfo(3002);
    EXPECT_TRUE(getRemain);
    EXPECT_EQ(getRemain.value().pid, secondInfo.pid);
}

/**
 * @tc.name: GetNormalModalUIExtensionEventInfo03
 * @tc.desc: Get modal extension event info reflects the latest updated state
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, GetNormalModalUIExtensionEventInfo03, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetNormalModalUIExtensionEventInfo03";
    info.bundleName_ = "GetNormalModalUIExtensionEventInfo03";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    ExtensionWindowEventInfo extensionInfo;
    extensionInfo.persistentId = 4001;
    extensionInfo.pid = 401;
    extensionInfo.startModalExtensionTimeStamp = 300;
    extensionInfo.windowRect = { 1, 2, 3, 4 };
    extensionInfo.uiExtRect = { 5, 6, 7, 8 };
    sceneSession->AddNormalModalUIExtension(extensionInfo);

    auto getInfo = sceneSession->GetNormalModalUIExtensionEventInfo(4001);
    EXPECT_TRUE(getInfo);
    EXPECT_FALSE(getInfo.value().hasUpdatedRect);

    // Update matches by persistentId and pid, then get returns the latest fields
    ExtensionWindowEventInfo updateInfo;
    updateInfo.persistentId = 4001;
    updateInfo.pid = 401;
    updateInfo.windowRect = { 9, 10, 11, 12 };
    updateInfo.uiExtRect = { 13, 14, 15, 16 };
    updateInfo.hasUpdatedRect = true;
    sceneSession->UpdateNormalModalUIExtension(updateInfo);

    getInfo = sceneSession->GetNormalModalUIExtensionEventInfo(4001);
    EXPECT_TRUE(getInfo);
    EXPECT_EQ(getInfo.value().windowRect, updateInfo.windowRect);
    EXPECT_EQ(getInfo.value().uiExtRect, updateInfo.uiExtRect);
    EXPECT_TRUE(getInfo.value().hasUpdatedRect);

    sceneSession->RemoveNormalModalUIExtension(4001);
    EXPECT_FALSE(sceneSession->GetNormalModalUIExtensionEventInfo(4001));
}

/**
 * @tc.name: NotifySessionRectChange
 * @tc.desc: NotifySessionRectChange
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, NotifySessionRectChange, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "NotifySessionRectChange";
    info.bundleName_ = "NotifySessionRectChangebundle";
    info.windowType_ = 1;
    sptr<Rosen::ISession> session_;
    sptr<SceneSession::SpecificSessionCallback> specificCallback_ =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    EXPECT_NE(specificCallback_, nullptr);
    sptr<SceneSession> sceneSession;
    sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    WSRect overlapRect = { 0, 0, 0, 0 };
    sceneSession->NotifySessionRectChange(overlapRect, SizeChangeReason::ROTATION, -1);
    sceneSession->NotifySessionRectChange(overlapRect, SizeChangeReason::ROTATION, 11);
    sceneSession->sessionRectChangeFunc_ = [](const WSRect& rect, SizeChangeReason reason, DisplayId displayId) {
        return;
    };
    sceneSession->NotifySessionRectChange(overlapRect, SizeChangeReason::ROTATION, -1);
    sceneSession->NotifySessionRectChange(overlapRect, SizeChangeReason::ROTATION, 11);

    auto oriProperty = sceneSession->GetSessionProperty();
    sceneSession->property_ = oriProperty;
    auto moveDragController = sptr<MoveDragController>::MakeSptr(wptr(sceneSession));
    sceneSession->moveDragController_ = moveDragController;
    SizeChangeReason reason = { SizeChangeReason::DRAG };
    sceneSession->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    sceneSession->systemConfig_.freeMultiWindowSupport_ = true;
    sceneSession->systemConfig_.freeMultiWindowEnable_ = true;
    sceneSession->dragResizeTypeDuringDrag_ = DragResizeType::RESIZE_SCALE;
    sceneSession->moveDragController_->isStartDrag_ = true;
    sceneSession->needNotifyDragEventOnNextVsync_ = true;
    sceneSession->NotifySessionRectChange(overlapRect, reason, 11);
    EXPECT_EQ(sceneSession->IsDragResizeScale(reason), true);
}

/**
 * @tc.name: SetSystemBarProperty
 * @tc.desc: SetSystemBarProperty
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetSystemBarProperty, TestSize.Level0)
{
    SessionInfo info;
    info.abilityName_ = "Background01";
    info.bundleName_ = "IsFloatingWindowAppType";
    info.windowType_ = 1;
    sptr<SceneSession::SpecificSessionCallback> specificCallback =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();

    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback);
    SystemBarProperty statusBarProperty;
    sceneSession->property_->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ASSERT_EQ(sceneSession->SetSystemBarProperty(WindowType::WINDOW_TYPE_FLOAT_CAMERA, statusBarProperty),
              WSError::WS_OK);
}

/**
 * @tc.name: SetSystemBarProperty02
 * @tc.desc: SetSystemBarProperty02
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetSystemBarProperty02, TestSize.Level0)
{
    SessionInfo info;
    info.abilityName_ = "Background01";
    info.bundleName_ = "IsFloatingWindowAppType";
    info.windowType_ = 1;
    sptr<SceneSession::SpecificSessionCallback> specificCallback =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback);
    SystemBarProperty statusBarProperty;
    ASSERT_EQ(sceneSession->SetSystemBarProperty(WindowType::WINDOW_TYPE_STATUS_BAR, statusBarProperty),
              WSError::WS_OK);
    auto propMap = sceneSession->property_->GetSystemBarProperty();
    ASSERT_EQ(statusBarProperty, propMap[WindowType::WINDOW_TYPE_STATUS_BAR]);
    sceneSession->property_->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ASSERT_EQ(sceneSession->SetSystemBarProperty(WindowType::WINDOW_TYPE_FLOAT_CAMERA, statusBarProperty),
              WSError::WS_OK);
}

/**
 * @tc.name: SetSystemBarProperty03
 * @tc.desc: SetSystemBarProperty03
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetSystemBarProperty03, TestSize.Level0)
{
    SessionInfo info;
    info.abilityName_ = "SetSystemBarProperty03";
    info.bundleName_ = "SetSystemBarProperty03";
    info.windowType_ = 1;
    sptr<SceneSession::SpecificSessionCallback> specificCallback =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    specificCallback->onNotifyWindowSystemBarPropertyChangeFunc_ = [](
        WindowType type, const SystemBarProperty& systemBarProperty) {};
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback);
    sceneSession->onSystemBarPropertyChange_ =[](
        const std::unordered_map<WindowType, SystemBarProperty>& propertyMap) {};
    SystemBarProperty statusBarProperty;
    EXPECT_EQ(sceneSession->SetSystemBarProperty(WindowType::WINDOW_TYPE_STATUS_BAR, statusBarProperty),
        WSError::WS_OK);
    auto propMap = sceneSession->property_->GetSystemBarProperty();
    EXPECT_EQ(statusBarProperty, propMap[WindowType::WINDOW_TYPE_STATUS_BAR]);
    EXPECT_EQ(sceneSession->SetSystemBarProperty(WindowType::WINDOW_TYPE_NAVIGATION_INDICATOR, statusBarProperty),
        WSError::WS_OK);
    sceneSession->specificCallback_->onNotifyWindowSystemBarPropertyChangeFunc_ = nullptr;
    EXPECT_EQ(sceneSession->SetSystemBarProperty(WindowType::WINDOW_TYPE_STATUS_BAR, statusBarProperty),
        WSError::WS_OK);
}

/**
 * @tc.name: OnShowWhenLocked
 * @tc.desc: OnShowWhenLocked
 * @tc.type: FUNC ok
 */
HWTEST_F(SceneSessionTest, OnShowWhenLocked, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "Background01";
    info.bundleName_ = "IsFloatingWindowAppType";
    info.windowType_ = 1;
    sptr<Rosen::ISession> session_;
    sptr<SceneSession::SpecificSessionCallback> specificCallback_ =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    EXPECT_NE(specificCallback_, nullptr);
    sptr<SceneSession> sceneSession;
    sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback_);
    EXPECT_NE(sceneSession, nullptr);
    auto res = sceneSession->OnShowWhenLocked(false);
    ASSERT_EQ(res, WSError::WS_OK);
}

/**
 * @tc.name: IsShowWhenLocked
 * @tc.desc: IsShowWhenLocked
 * @tc.type: FUNC ok
 */
HWTEST_F(SceneSessionTest, IsShowWhenLocked, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "Background01";
    info.bundleName_ = "IsFloatingWindowAppType";
    info.windowType_ = 1;
    sptr<Rosen::ISession> session_;
    sptr<SceneSession::SpecificSessionCallback> specificCallback_ =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    EXPECT_NE(specificCallback_, nullptr);
    sptr<SceneSession> sceneSession;
    sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback_);
    EXPECT_NE(sceneSession, nullptr);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    EXPECT_NE(property, nullptr);
    property->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ASSERT_EQ(sceneSession->IsShowWhenLocked(), false);
    sceneSession->property_ = property;
    sceneSession->SetTemporarilyShowWhenLocked(true);
    ASSERT_EQ(sceneSession->IsShowWhenLocked(), true);
    property->SetWindowFlags(4);
    sceneSession->SetTemporarilyShowWhenLocked(false);
    ASSERT_EQ(sceneSession->IsShowWhenLocked(), true);
    sceneSession->SetTemporarilyShowWhenLocked(true);
    ASSERT_EQ(sceneSession->IsShowWhenLocked(), true);
}

/**
 * @tc.name: TransferPointerEvent
 * @tc.desc: TransferPointerEvent
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, TransferPointerEvent, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "Background01";
    info.bundleName_ = "IsFloatingWindowAppType";
    sptr<SceneSession::SpecificSessionCallback> specificCallback_ =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    EXPECT_NE(specificCallback_, nullptr);
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback_);
    std::shared_ptr<MMI::PointerEvent> pointerEvent = nullptr;
    ASSERT_EQ(sceneSession->TransferPointerEvent(pointerEvent), WSError::WS_OK);

    std::shared_ptr<MMI::PointerEvent> pointerEvent_ = MMI::PointerEvent::Create();
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    property->SetMaximizeMode(MaximizeMode::MODE_FULL_FILL);
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    property->SetPersistentId(11);
    sceneSession->SetSessionProperty(property);
    ASSERT_EQ(sceneSession->TransferPointerEvent(pointerEvent_), WSError::WS_OK);
}

/**
 * @tc.name: TransferPointerEventDecorDialog
 * @tc.desc: TransferPointerEventDecorDialog
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, TransferPointerEventDecorDialog, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "TransferPointerEventDecorDialog";
    info.bundleName_ = "TransferPointerEventDecorDialogbundle";
    info.windowType_ = 1;
    sptr<Rosen::ISession> session_;
    sptr<SceneSession::SpecificSessionCallback> specificCallback_ =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback_);
    sceneSession->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(sceneSession));
    sceneSession->SetSessionState(SessionState::STATE_ACTIVE);
    std::shared_ptr<MMI::PointerEvent> pointerEvent_ = MMI::PointerEvent::Create();
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    property->SetMaximizeMode(MaximizeMode::MODE_FULL_FILL);
    property->SetWindowType(WindowType::WINDOW_TYPE_DIALOG);
    property->SetDecorEnable(true);
    property->SetDragEnabled(true);
    property->SetPersistentId(12);
    sceneSession->property_ = property;
    EXPECT_NE(sceneSession, nullptr);
}

/**
 * @tc.name: NotifyAddOrRemoveSnapshotWindowTest
 * @tc.desc: NotifyAddOrRemoveSnapshotWindowTest
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, NotifyAddOrRemoveSnapshotWindowTest, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "test";
    info.bundleName_ = "test";
    info.windowType_ = 1;
    auto specificCallback = sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback);
    EXPECT_NE(sceneSession, nullptr);
    sceneSession->showRecent_ = true;
    sceneSession->NotifyAddOrRemoveSnapshotWindow(true);
}

/**
 * @tc.name: ProcessWindowMoving
 * @tc.desc: ProcessWindowMoving
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, ProcessWindowMoving, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "ProcessWindowMoving";
    info.bundleName_ = "ProcessWindowMovingBundle";
    info.windowType_ = 1;
    auto specificCallback = sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback);
    EXPECT_NE(sceneSession, nullptr);
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    sceneSession->ProcessWindowMoving(pointerEvent);
}

/**
 * @tc.name: OnNeedAvoid
 * @tc.desc: OnNeedAvoid
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, OnNeedAvoid, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "Background01";
    info.bundleName_ = "IsFloatingWindowAppType";
    info.windowType_ = 1;
    sptr<Rosen::ISession> session_;
    sptr<SceneSession::SpecificSessionCallback> specificCallback_ =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    EXPECT_NE(specificCallback_, nullptr);
    sptr<SceneSession> sceneSession;
    sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback_);
    EXPECT_NE(sceneSession, nullptr);
    ASSERT_EQ(sceneSession->OnNeedAvoid(false), WSError::WS_OK);

    sceneSession->onNeedAvoid_ = [](bool state) {};
    ASSERT_EQ(sceneSession->OnNeedAvoid(false), WSError::WS_OK);
}

/**
 * @tc.name: SetCollaboratorType
 * @tc.desc: SetCollaboratorType
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetCollaboratorType, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "Background01";
    info.bundleName_ = "IsFloatingWindowAppType";
    info.windowType_ = 1;
    sptr<Rosen::ISession> session_;
    sptr<SceneSession::SpecificSessionCallback> specificCallback_ =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    EXPECT_NE(specificCallback_, nullptr);
    sptr<SceneSession> sceneSession;
    sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback_);
    EXPECT_NE(sceneSession, nullptr);
    sceneSession->SetCollaboratorType(2);
    ASSERT_EQ(sceneSession->GetCollaboratorType(), 2);
}

/**
 * @tc.name: GetAbilityInfo
 * @tc.desc: GetAbilityInfo
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, GetAbilityInfo, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "Background01";
    info.bundleName_ = "IsFloatingWindowAppType";
    info.windowType_ = 1;
    sptr<Rosen::ISession> session_;
    sptr<SceneSession::SpecificSessionCallback> specificCallback_ =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    EXPECT_NE(specificCallback_, nullptr);
    sptr<SceneSession> sceneSession;
    sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback_);
    EXPECT_NE(sceneSession, nullptr);
    std::shared_ptr<AppExecFwk::AbilityInfo> abilityInfo;
    sceneSession->SetAbilitySessionInfo(abilityInfo);
    ASSERT_EQ(sceneSession->GetAbilityInfo(), abilityInfo);
}

/**
 * @tc.name: UpdateCameraWindowStatus
 * @tc.desc: UpdateCameraWindowStatus
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, UpdateCameraWindowStatus, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "Background01";
    info.bundleName_ = "UpdateCameraWindowStatus";
    info.windowType_ = 1;
    sptr<Rosen::ISession> session_;
    sptr<SceneSession::SpecificSessionCallback> specificCallback_ =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    EXPECT_NE(specificCallback_, nullptr);
    sptr<SystemSession> sysSession;
    sysSession = sptr<SystemSession>::MakeSptr(info, specificCallback_);
    EXPECT_NE(sysSession, nullptr);
    specificCallback_->onCameraFloatSessionChange_ = [](uint32_t accessTokenId, bool isShowing) {};
    specificCallback_->onCameraSessionChange_ = [](uint32_t accessTokenId, bool isShowing) {};

    sysSession->UpdateCameraWindowStatus(false);
    sysSession = sptr<SystemSession>::MakeSptr(info, specificCallback_);
    sysSession->UpdateCameraWindowStatus(false);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    sysSession->property_ = property;
    sysSession->UpdateCameraWindowStatus(false);
    property->SetWindowType(WindowType::WINDOW_TYPE_FLOAT_CAMERA);
    sysSession->property_ = property;
    sysSession->UpdateCameraWindowStatus(false);
    property->SetWindowType(WindowType::WINDOW_TYPE_PIP);
    property->SetWindowMode(WindowMode::WINDOW_MODE_PIP);
    PiPTemplateInfo pipType;
    pipType.pipTemplateType = static_cast<uint32_t>(PiPTemplateType::VIDEO_CALL);
    sysSession->SetPiPTemplateInfo(pipType);
    sysSession->property_ = property;
    sysSession->UpdateCameraWindowStatus(false);
}

/**
 * @tc.name: GetRatioPreferenceKey
 * @tc.desc: GetRatioPreferenceKey
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, GetRatioPreferenceKey, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "ability";
    info.bundleName_ = "bundle";
    info.moduleName_ = "module";
    info.windowType_ = 1;
    sptr<Rosen::ISession> session_;
    sptr<SceneSession::SpecificSessionCallback> specificCallback_ =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    EXPECT_NE(specificCallback_, nullptr);
    sptr<SceneSession> sceneSession;
    sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    std::string key = info.bundleName_ + info.moduleName_ + info.abilityName_;
    sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback_);
    ASSERT_EQ(key, sceneSession->GetRatioPreferenceKey());

    std::string key2(30, 'a');
    std::string key3(80, 'a');
    sceneSession->sessionInfo_.bundleName_ = key2;
    sceneSession->sessionInfo_.moduleName_ = key2;
    sceneSession->sessionInfo_.abilityName_ = key2;
    ASSERT_EQ(key3, sceneSession->GetRatioPreferenceKey());
}

/**
 * @tc.name: NotifyPropertyWhenConnect
 * @tc.desc: NotifyPropertyWhenConnect
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, NotifyPropertyWhenConnect, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "ability";
    info.bundleName_ = "bundle";
    info.moduleName_ = "module";
    info.windowType_ = 1;
    sptr<Rosen::ISession> session_;
    sptr<SceneSession::SpecificSessionCallback> specificCallback_ =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    EXPECT_NE(specificCallback_, nullptr);
    sptr<SceneSession> sceneSession;
    sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    std::string key = info.bundleName_ + info.moduleName_ + info.abilityName_;
    sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback_);
    sceneSession->NotifyPropertyWhenConnect();
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    sceneSession->property_ = property;
    sceneSession->NotifyPropertyWhenConnect();
}

/**
 * @tc.name: CalcRectForStatusBar
 * @tc.desc: CalcRectForStatusBar
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, CalcRectForStatusBar, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "CalcRectForStatusBar";
    info.bundleName_ = "CalcRectForStatusBar";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    DMRect statusBarRect = sceneSession->CalcRectForStatusBar();
    ASSERT_EQ(statusBarRect.width_, 0);
    ASSERT_EQ(statusBarRect.height_, 0);

    sptr<SceneSession::SpecificSessionCallback> specificCallback_ =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback_);
    statusBarRect = sceneSession->CalcRectForStatusBar();
    ASSERT_EQ(statusBarRect.width_, 0);
    ASSERT_EQ(statusBarRect.height_, 0);

    WSRect rect({0, 0, 1, 1});
    sceneSession->GetLayoutController()->SetSessionRect(rect);
    sceneSession->specificCallback_->onGetSceneSessionVectorByTypeAndDisplayId_ =
        [&](WindowType type, uint64_t displayId) -> std::vector<sptr<SceneSession>> {
        std::vector<sptr<SceneSession>> vec;
        vec.push_back(sceneSession);
        return vec;
    };

    sceneSession->isVisible_ = false;
    statusBarRect = sceneSession->CalcRectForStatusBar();
    EXPECT_EQ(statusBarRect.width_, 1);
    EXPECT_EQ(statusBarRect.height_, 0);

    sceneSession->isVisible_ = true;
    statusBarRect = sceneSession->CalcRectForStatusBar();
    EXPECT_EQ(statusBarRect.width_, 1);
    EXPECT_EQ(statusBarRect.height_, 1);
}

/**
 * @tc.name: InitializeMoveInputBar
 * @tc.desc: InitializeMoveInputBar
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, InitializeMoveInputBar, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "InitializeMoveInputBar";
    info.bundleName_ = "InitializeMoveInputBar";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto property = sceneSession->GetSessionProperty();
    property->SetWindowType(WindowType::WINDOW_TYPE_INPUT_METHOD_STATUS_BAR);
    property->SetDisplayId(1);

    auto result = sceneSession->InitializeMoveInputBar();
    EXPECT_EQ(result, WSError::WS_ERROR_INVALID_OPERATION);
}

/**
 * @tc.name: OnSessionEvent
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, OnSessionEvent, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "OnSessionEvent";
    info.bundleName_ = "OnSessionEvent";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    sceneSession->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(sceneSession));
    sceneSession->OnSessionEvent(SessionEvent::EVENT_START_MOVE);
    sceneSession->moveDragController_->isStartDrag_ = true;
    sceneSession->moveDragController_->hasPointDown_ = true;
    ASSERT_EQ(sceneSession->OnSessionEvent(SessionEvent::EVENT_START_MOVE), WSError::WS_OK);
    ASSERT_EQ(sceneSession->OnSessionEvent(SessionEvent::EVENT_END_MOVE), WSError::WS_OK);

    SessionEventParam param;
    auto ret = sceneSession->OnSessionEvent(SessionEvent::EVENT_MAXIMIZE, param);
    EXPECT_EQ(ret, WSError::WS_OK);
}

/**
 * @tc.name: SyncSessionEvent
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SyncSessionEvent, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SyncSessionEvent";
    info.bundleName_ = "SyncSessionEvent";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowType(WindowType::WINDOW_TYPE_GLOBAL_SEARCH);
    property->isSystemCalling_ = true;
    sceneSession->SetSessionProperty(property);
    sceneSession->isActive_ = false;

    SessionEvent event = SessionEvent::EVENT_START_MOVE;
    auto result = sceneSession->SyncSessionEvent(event);
    ASSERT_EQ(result, WSError::WS_ERROR_NULLPTR);

    sceneSession->property_->isSystemCalling_ = false;
    result = sceneSession->SyncSessionEvent(event);
    ASSERT_EQ(result, WSError::WS_ERROR_NULLPTR);
}

/**
 * @tc.name: SetTopmost
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetTopmost, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetTopmost";
    info.bundleName_ = "SetTopmost";
    sptr<Rosen::ISession> session_;
    sptr<SceneSession> sceneSession = sptr<MainSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);

    auto result = sceneSession->SetTopmost(false);
    ASSERT_EQ(result, WSError::WS_OK);
    ASSERT_FALSE(sceneSession->IsTopmost());
}

/**
 * @tc.name: SetMainWindowTopmost
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetMainWindowTopmost, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetMainWindowTopmost";
    info.bundleName_ = "SetMainWindowTopmost";
    sptr<SceneSession> sceneSession = sptr<MainSession>::MakeSptr(info, nullptr);
    auto result = sceneSession->SetMainWindowTopmost(false);
    ASSERT_EQ(result, WSError::WS_OK);
    ASSERT_FALSE(sceneSession->IsMainWindowTopmost());
}

/**
 * @tc.name: TestUpdateSessionRectPosYNotHalfFolded
 * @tc.desc: Default display is not half-folded, should early return and not modify rect
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, TestUpdateSessionRectPosYNotHalfFolded, TestSize.Level1)
{
    auto& foldMgr = PcFoldScreenManager::GetInstance();
    foldMgr.UpdateFoldScreenStatus(DEFAULT_DISPLAY_ID,
                                   SuperFoldStatus::EXPANDED,
                                   { 0, 0, 2472, 1648 },
                                   { 0, 0, 0, 0 },
                                   { 0, 0, 0, 0 });
    WSRect rect = { 0, 100, 0, 0 };
    DisplayId displayId = VIRTUAL_DISPLAY_ID;
    session_->UpdateSessionRectPosYFromClient(SizeChangeReason::UNDEFINED, displayId, rect);
    EXPECT_EQ(rect.posY_, 100);
}

/**
 * @tc.name: TestUpdateSessionRectPosYHasSystemKeyboard
 * @tc.desc: System keyboard exists, should early return and not modify rect
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, TestUpdateSessionRectPosYHasSystemKeyboard, TestSize.Level1)
{
    auto& foldMgr = PcFoldScreenManager::GetInstance();
    foldMgr.UpdateFoldScreenStatus(DEFAULT_DISPLAY_ID,
                                   SuperFoldStatus::HALF_FOLDED,
                                   { 0, 0, 2472, 1648 },
                                   { 0, 1648, 2472, 1648 },
                                   { 0, 1649, 2472, 40 });
    foldMgr.UpdateSystemKeyboardStatus(true); // ensure HasSystemKeyboard() == true
    WSRect rect = { 0, 100, 0, 0 };
    DisplayId displayId = VIRTUAL_DISPLAY_ID;
    session_->UpdateSessionRectPosYFromClient(SizeChangeReason::UNDEFINED, displayId, rect);
    foldMgr.UpdateSystemKeyboardStatus(false); // reset state
    EXPECT_EQ(rect.posY_, 100);
}

/**
 * @tc.name: TestUpdateSessionRectPosYNotPcFoldDisplay
 * @tc.desc: configDisplayId is not a fold screen, should early return
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, TestUpdateSessionRectPosYNotPcFoldDisplay, TestSize.Level1)
{
    auto& foldMgr = PcFoldScreenManager::GetInstance();
    foldMgr.UpdateFoldScreenStatus(DEFAULT_DISPLAY_ID,
                                   SuperFoldStatus::HALF_FOLDED,
                                   { 0, 0, 2472, 1648 },
                                   { 0, 1648, 2472, 1648 },
                                   { 0, 1649, 2472, 40 });
    DisplayId notFoldDisplayId = 123;
    session_->configDisplayId_ = notFoldDisplayId;
    WSRect rect = { 0, 100, 0, 0 };

    // Case 1: When the reason is RESIZE, configDisplayId_ remains unchanged.
    session_->UpdateSessionRectPosYFromClient(SizeChangeReason::RESIZE, notFoldDisplayId, rect);
    EXPECT_EQ(rect.posY_, 100);

    // Case 2: When the reason is not RESIZE, configDisplayId_ is updated to the input value.
    session_->UpdateSessionRectPosYFromClient(SizeChangeReason::UNDEFINED, notFoldDisplayId, rect);
    EXPECT_EQ(rect.posY_, 100);
}

/**
 * @tc.name: TestUpdateSessionRectPosY_MoveToLowerScreen
 * @tc.desc: Move window from upper part to lower screen when using virtual display
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, TestUpdateSessionRectPosYMoveToLowerScreen, TestSize.Level1)
{
    auto& foldMgr = PcFoldScreenManager::GetInstance();
    foldMgr.UpdateFoldScreenStatus(DEFAULT_DISPLAY_ID,
                                   SuperFoldStatus::HALF_FOLDED,
                                   { 0, 0, 2472, 1648 },
                                   { 0, 1648, 2472, 1648 },
                                   { 0, 1649, 2472, 40 });
    session_->clientDisplayId_ = VIRTUAL_DISPLAY_ID;
    session_->configDisplayId_ = VIRTUAL_DISPLAY_ID;
    WSRect rect = { 0, 100, 0, 0 };
    DisplayId displayId = VIRTUAL_DISPLAY_ID;
    session_->UpdateSessionRectPosYFromClient(SizeChangeReason::RESIZE, displayId, rect);
    EXPECT_EQ(rect.posY_, 100 + 1648 + 40);
}

/**
 * @tc.name: TestUpdateSessionRectPosYAlreadyInLowerScreen
 * @tc.desc: Window already in lower screen, position should not change
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, TestUpdateSessionRectPosYAlreadyInLowerScreen, TestSize.Level1)
{
    auto& foldMgr = PcFoldScreenManager::GetInstance();
    foldMgr.UpdateFoldScreenStatus(DEFAULT_DISPLAY_ID,
                                   SuperFoldStatus::HALF_FOLDED,
                                   { 0, 0, 2472, 1648 },
                                   { 0, 1648, 2472, 1648 },
                                   { 0, 1649, 2472, 40 });
    session_->clientDisplayId_ = VIRTUAL_DISPLAY_ID;
    session_->configDisplayId_ = VIRTUAL_DISPLAY_ID;
    WSRect rect = { 0, 1700, 0, 0 };
    DisplayId displayId = VIRTUAL_DISPLAY_ID;
    session_->UpdateSessionRectPosYFromClient(SizeChangeReason::RESIZE, displayId, rect);
    EXPECT_EQ(rect.posY_, 1700);
}

/**
 * @tc.name: TestUpdateSessionRectPosYNegativePosY
 * @tc.desc: Negative posY means moving from lower to upper screen, should offset by session rect
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, TestUpdateSessionRectPosYNegativePosY, TestSize.Level1)
{
    auto& foldMgr = PcFoldScreenManager::GetInstance();
    foldMgr.UpdateFoldScreenStatus(DEFAULT_DISPLAY_ID,
                                   SuperFoldStatus::HALF_FOLDED,
                                   { 0, 0, 2472, 1648 },
                                   { 0, 1648, 2472, 1648 },
                                   { 0, 1649, 2472, 40 });
    WSRect sessionRect = { 0, 200, 0, 0 };
    session_->SetSessionRect(sessionRect);
    session_->clientDisplayId_ = VIRTUAL_DISPLAY_ID;
    session_->configDisplayId_ = VIRTUAL_DISPLAY_ID;
    WSRect rect = { 0, -100, 0, 0 };
    DisplayId displayId = VIRTUAL_DISPLAY_ID;
    session_->UpdateSessionRectPosYFromClient(SizeChangeReason::RESIZE, displayId, rect);
    EXPECT_EQ(rect.posY_, 100); // -100 + 200
}

/**
 * @tc.name: UpdateSessionRect
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, UpdateSessionRect, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateSessionRect";
    info.bundleName_ = "UpdateSessionRect";
    sptr<Rosen::ISession> session_;
    sptr<SceneSession::SpecificSessionCallback> specificCallback_ =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    EXPECT_NE(specificCallback_, nullptr);
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    sceneSession->isActive_ = true;

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowType(WindowType::WINDOW_TYPE_INPUT_METHOD_FLOAT);
    property->keyboardLayoutParams_.gravity_ = WindowGravity::WINDOW_GRAVITY_BOTTOM;

    sceneSession->SetSessionProperty(property);
    WSRect rect({ 1, 1, 1, 1 });
    SizeChangeReason reason = SizeChangeReason::MOVE;
    WSError result = sceneSession->UpdateSessionRect(rect, reason);
    ASSERT_EQ(result, WSError::WS_OK);
}

/**
 * @tc.name: UpdateSessionRect1
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, UpdateSessionRect1, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateSessionRect";
    info.bundleName_ = "UpdateSessionRect";
    sptr<Rosen::ISession> session_;
    sptr<SceneSession::SpecificSessionCallback> specificCallback_ =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    EXPECT_NE(specificCallback_, nullptr);
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    sceneSession->isActive_ = true;

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowType(WindowType::WINDOW_TYPE_INPUT_METHOD_FLOAT);
    property->keyboardLayoutParams_.gravity_ = WindowGravity::WINDOW_GRAVITY_BOTTOM;

    sceneSession->SetSessionProperty(property);
    WSRect rect({ 1, 1, 1, 1 });
    SizeChangeReason reason = SizeChangeReason::RESIZE;
    WSError result = sceneSession->UpdateSessionRect(rect, reason);
    ASSERT_EQ(result, WSError::WS_OK);
}

/**
 * @tc.name: UpdateSessionRect2
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, UpdateSessionRect2, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateSessionRect";
    info.bundleName_ = "UpdateSessionRect";
    sptr<Rosen::ISession> session_;
    sptr<SceneSession::SpecificSessionCallback> specificCallback_ =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    EXPECT_NE(specificCallback_, nullptr);
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    sceneSession->isActive_ = true;

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowType(WindowType::WINDOW_TYPE_INPUT_METHOD_FLOAT);
    property->keyboardLayoutParams_.gravity_ = WindowGravity::WINDOW_GRAVITY_BOTTOM;

    sceneSession->SetSessionProperty(property);
    WSRect rect({ 1, 1, 1, 1 });
    SizeChangeReason reason = SizeChangeReason::UNDEFINED;
    WSError result = sceneSession->UpdateSessionRect(rect, reason);
    ASSERT_EQ(result, WSError::WS_OK);
}

/**
 * @tc.name: UpdateSessionRect3
 * @tc.desc: test for isGlobal is true
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, UpdateSessionRect3, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateSessionRect";
    info.bundleName_ = "UpdateSessionRect";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->isActive_ = true;

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    property->keyboardLayoutParams_.gravity_ = WindowGravity::WINDOW_GRAVITY_BOTTOM;

    sceneSession->SetSessionProperty(property);
    SizeChangeReason reason = SizeChangeReason::UNDEFINED;
    WSRect oldRect({ 1, 1, 1, 1 });
    WSRect parentRect({ 10, 10, 1, 1 });

    sptr<SceneSession> parentSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->SetParentSession(parentSession);
    EXPECT_NE(sceneSession->GetParentSession(), nullptr);
    parentSession->SetSessionRect(parentRect);
    sceneSession->systemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;

    bool isGlobal = true;
    WSError result = sceneSession->UpdateSessionRect(oldRect, reason, isGlobal);
    ASSERT_EQ(result, WSError::WS_OK);

    WSRect newRect = sceneSession->GetSessionRect();
    ASSERT_EQ(newRect.posX_, oldRect.posX_ - parentRect.posX_);
    ASSERT_EQ(newRect.posY_, oldRect.posY_ - parentRect.posY_);
}

/**
 * @tc.name: UpdateSessionRect4
 * @tc.desc: test for isGlobal is true and multilevel subWindow
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, UpdateSessionRect4, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UpdateSessionRect4";
    info.bundleName_ = "UpdateSessionRect4";
    sptr<SceneSession> mainSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    mainSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    mainSession->property_->SetPersistentId(1111);
    mainSession->systemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    sptr<SceneSession> subSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    subSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    subSession->property_->SetPersistentId(1122);
    subSession->SetParentSession(mainSession);
    subSession->systemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    sptr<SceneSession> subSubSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    subSubSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    subSubSession->property_->SetPersistentId(1133);
    subSubSession->SetParentSession(subSession);
    subSubSession->systemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    // Test the changes in the rect value of the first-level subWindow in the phone scenario
    SizeChangeReason reason = SizeChangeReason::UNDEFINED;
    WSRect oldRect1({ 20, 20, 20, 20 });
    WSRect mainRect({ 10, 10, 10, 10 });
    mainSession->SetSessionRect(mainRect);
    bool isGlobal = true;
    WSError result = subSession->UpdateSessionRect(oldRect1, reason, isGlobal);
    EXPECT_EQ(result, WSError::WS_OK);
    WSRect newRect1 = subSession->GetSessionRect();
    EXPECT_EQ(newRect1.posX_, oldRect1.posX_ - mainRect.posX_);
    EXPECT_EQ(newRect1.posY_, oldRect1.posY_ - mainRect.posY_);
    mainSession->systemConfig_.freeMultiWindowSupport_ = true;
    mainSession->systemConfig_.freeMultiWindowEnable_ = true;
    result = mainSession->UpdateSessionRect(oldRect1, reason, isGlobal);
    result = mainSession->UpdateSessionRect(oldRect1, reason, isGlobal, true);
    mainSession->systemConfig_.freeMultiWindowEnable_ = false;
    result = mainSession->UpdateSessionRect(oldRect1, reason, isGlobal);
    result = mainSession->UpdateSessionRect(oldRect1, reason, isGlobal, true);
    subSubSession->systemConfig_.freeMultiWindowSupport_ = true;
    subSubSession->systemConfig_.freeMultiWindowEnable_ = true;
    result = subSubSession->UpdateSessionRect(oldRect1, reason, isGlobal);
    result = subSubSession->UpdateSessionRect(oldRect1, reason, isGlobal, true);
    subSubSession->systemConfig_.freeMultiWindowEnable_ = false;
    result = subSubSession->UpdateSessionRect(oldRect1, reason, isGlobal);
    result = subSubSession->UpdateSessionRect(oldRect1, reason, isGlobal, true);
    ASSERT_EQ(result, WSError::WS_OK);
    // Test the changes of rect values of multi-level subWindow in the phone scenario
    WSRect oldRect2({ 30, 30, 30, 30 });
    result = subSubSession->UpdateSessionRect(oldRect2, reason, isGlobal);
    EXPECT_EQ(result, WSError::WS_OK);
    WSRect newRect2 = subSubSession->GetSessionRect();
    EXPECT_EQ(newRect2.posX_, oldRect2.posX_ - mainRect.posX_);
    EXPECT_EQ(newRect2.posY_, oldRect2.posY_ - mainRect.posY_);
}

/**
 * @tc.name: GetStatusBarHeight
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, GetStatusBarHeight, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetStatusBarHeight";
    info.bundleName_ = "GetStatusBarHeight";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    int32_t height = sceneSession->GetStatusBarHeight();
    ASSERT_EQ(height, 0);
    SystemBarProperty propertyHide;
    propertyHide.enable_ = false;
    ASSERT_EQ(WSError::WS_OK, sceneSession->SetSystemBarProperty(WindowType::WINDOW_TYPE_STATUS_BAR, propertyHide));
    ASSERT_EQ(height, 0);
    sptr<SceneSession::SpecificSessionCallback> specificCallback_ =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    EXPECT_NE(specificCallback_, nullptr);
    sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback_);
    height = sceneSession->GetStatusBarHeight();
    ASSERT_EQ(height, 0);
    WSRect rect({ 0, 0, 0, 1 });
    sceneSession->GetLayoutController()->SetSessionRect(rect);
    specificCallback_->onGetSceneSessionVectorByTypeAndDisplayId_ =
        [&](WindowType type, uint64_t displayId) -> std::vector<sptr<SceneSession>> {
        std::vector<sptr<SceneSession>> vec;
        vec.push_back(sceneSession);
        return vec;
    };
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    EXPECT_NE(property, nullptr);
    sceneSession->property_ = property;
    height = sceneSession->GetStatusBarHeight();
    ASSERT_EQ(height, 1);
    ASSERT_EQ(WSError::WS_OK, sceneSession->SetSystemBarProperty(WindowType::WINDOW_TYPE_STATUS_BAR, propertyHide));
    ASSERT_EQ(height, 1);
}

/**
 * @tc.name: GetDockHeight
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, GetDockHeight, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetDockHeight";
    info.bundleName_ = "GetDockHeight";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    ASSERT_EQ(sceneSession->GetDockHeight(), 0);
    sptr<SceneSession::SpecificSessionCallback> specificCallback_ =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    EXPECT_NE(specificCallback_, nullptr);
    sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback_);
    ASSERT_EQ(sceneSession->GetDockHeight(), 0);
    WSRect rect({ 0, 0, 0, 112 });
    sceneSession->GetLayoutController()->SetSessionRect(rect);
    specificCallback_->onGetSceneSessionVectorByTypeAndDisplayId_ =
        [&](WindowType type, uint64_t displayId) -> std::vector<sptr<SceneSession>> {
        std::vector<sptr<SceneSession>> vec;
        vec.push_back(sceneSession);
        return vec;
    };
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    EXPECT_NE(property, nullptr);
    sceneSession->property_ = property;
    ASSERT_EQ(sceneSession->GetDockHeight(), 0);
    sceneSession->isVisible_ = true;
    ASSERT_EQ(sceneSession->GetDockHeight(), 0);
    sceneSession->property_->windowName_ = "SCBSmartDock";
    ASSERT_EQ(sceneSession->GetDockHeight(), 112);
}

/**
 * @tc.name: GetAppForceLandscapeConfig
 * @tc.desc: GetAppForceLandscapeConfig
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, GetAppForceLandscapeConfig, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetAppForceLandscapeConfig";
    info.bundleName_ = "GetAppForceLandscapeConfig";
    sptr<SceneSession::SpecificSessionCallback> specificCallback =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    EXPECT_NE(specificCallback, nullptr);
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    AppForceLandscapeConfig config = {};
    auto result = sceneSession->GetAppForceLandscapeConfig(config);
    ASSERT_EQ(result, WMError::WM_ERROR_NULLPTR);
}

/**
 * @tc.name: GetForceSplitEnable01
 * @tc.desc: GetForceSplitEnable when property is null
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, GetForceSplitEnable01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetForceSplitEnable01";
    info.bundleName_ = "GetForceSplitEnable01";
    // SetUp is not required; this test intentionally creates a fresh SceneSession to test null-property path
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    // No public API to set property_ to nullptr; direct access is intentional for testing null-property path
    sceneSession->property_ = nullptr;

    bool enable = false;
    auto result = sceneSession->GetForceSplitEnable(enable);
    ASSERT_EQ(result, WMError::WM_ERROR_NULLPTR);
}

/**
 * @tc.name: GetForceSplitEnable02
 * @tc.desc: GetForceSplitEnable when property is valid
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, GetForceSplitEnable02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetForceSplitEnable02";
    info.bundleName_ = "GetForceSplitEnable02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    sceneSession->SetSessionProperty(property);

    sceneSession->GetSessionProperty()->SetForceSplitEnable(true);
    bool enable = false;
    auto result = sceneSession->GetForceSplitEnable(enable);
    ASSERT_EQ(result, WMError::WM_OK);
    ASSERT_EQ(enable, true);

    sceneSession->GetSessionProperty()->SetForceSplitEnable(false);
    enable = true;
    result = sceneSession->GetForceSplitEnable(enable);
    ASSERT_EQ(result, WMError::WM_OK);
    ASSERT_EQ(enable, false);
}

/**
 * @tc.name: SetDefaultDisplayIdIfNeed
 * @tc.desc: SetDefaultDisplayIdIfNeed
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetDefaultDisplayIdIfNeed, TestSize.Level0)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    sceneSession->SetDefaultDisplayIdIfNeed();

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    EXPECT_NE(property, nullptr);
    property->SetDisplayId(-1);
    sceneSession->SetSessionProperty(property);
    sceneSession->SetDefaultDisplayIdIfNeed();
    EXPECT_EQ(property->GetDisplayId(), SCREEN_ID_INVALID);
}

/**
 * @tc.name: SetSessionGlobalRect/GetSessionGlobalRect
 * @tc.desc: SetSessionGlobalRect
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetSessionGlobalRect, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);
    WSRect test = { 100, 100, 100, 100 };
    sceneSession->SetSessionGlobalRect(test);
    sceneSession->SetScbCoreEnabled(true);
    EXPECT_EQ(test, sceneSession->GetSessionGlobalRect());
}

/**
 * @tc.name: SetSessionGlobalRect/GetSessionGlobalRect
 * @tc.desc: SetSessionGlobalRect
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetIsStatusBarVisibleInner01, TestSize.Level0)
{
    SessionInfo info;
    info.abilityName_ = "SetIsStatusBarVisibleInner01";
    info.bundleName_ = "SetIsStatusBarVisibleInner01";
    info.windowType_ = 1;
    sptr<SceneSession::SpecificSessionCallback> specificCallback =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    EXPECT_NE(specificCallback, nullptr);
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback);
    EXPECT_NE(sceneSession, nullptr);
    sceneSession->isStatusBarVisible_ = true;
    EXPECT_EQ(sceneSession->SetIsStatusBarVisibleInner(true), WSError::WS_OK);
    EXPECT_EQ(sceneSession->SetIsStatusBarVisibleInner(false), WSError::WS_ERROR_NULLPTR);

    sceneSession->isLastFrameLayoutFinishedFunc_ = [](bool& isLayoutFinished) { return WSError::WS_ERROR_NULLPTR; };
    EXPECT_EQ(sceneSession->SetIsStatusBarVisibleInner(true), WSError::WS_ERROR_NULLPTR);

    sceneSession->isLastFrameLayoutFinishedFunc_ = [](bool& isLayoutFinished) {
        isLayoutFinished = false;
        return WSError::WS_OK;
    };
    EXPECT_EQ(sceneSession->SetIsStatusBarVisibleInner(false), WSError::WS_OK);

    sceneSession->isLastFrameLayoutFinishedFunc_ = [](bool& isLayoutFinished) {
        isLayoutFinished = true;
        return WSError::WS_OK;
    };
    sceneSession->specificCallback_ = nullptr;
    EXPECT_EQ(sceneSession->SetIsStatusBarVisibleInner(false), WSError::WS_OK);
}

/**
 * @tc.name: SetMousePointerDownEventStatus
 * @tc.desc: SetMousePointerDownEventStatus
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetMousePointerDownEventStatus, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetMousePointerDownEventStatus";
    info.bundleName_ = "SetMousePointerDownEventStatus";
    info.windowType_ = 1;
    sptr<SceneSession::SpecificSessionCallback> specificCallback =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback);
    EXPECT_NE(sceneSession, nullptr);

    sceneSession->SetMousePointerDownEventStatus(true);
    EXPECT_EQ(sceneSession->GetMousePointerDownEventStatus(), true);
}

/**
 * @tc.name: SetFingerPointerDownStatus
 * @tc.desc: SetFingerPointerDownStatus
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetFingerPointerDownStatus, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetFingerPointerDownStatus";
    info.bundleName_ = "SetFingerPointerDownStatus";
    info.windowType_ = 1;
    sptr<SceneSession::SpecificSessionCallback> specificCallback =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback);
    EXPECT_NE(sceneSession, nullptr);

    sceneSession->SetFingerPointerDownStatus(0);
    sceneSession->SetFingerPointerDownStatus(1);
    auto fingerPointerDownStatusList = sceneSession->GetFingerPointerDownStatusList();
    EXPECT_EQ(fingerPointerDownStatusList.size(), 2);
    sceneSession->RemoveFingerPointerDownStatus(0);
    fingerPointerDownStatusList = sceneSession->GetFingerPointerDownStatusList();
    EXPECT_EQ(fingerPointerDownStatusList.size(), 1);

    sceneSession->RemoveFingerPointerDownStatus(1);
    fingerPointerDownStatusList = sceneSession->GetFingerPointerDownStatusList();
    EXPECT_EQ(fingerPointerDownStatusList.size(), 0);
}

/**
 * @tc.name: SetUIFirstSwitch
 * @tc.desc: SetUIFirstSwitch
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetUIFirstSwitch, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetUIFirstSwitch";
    info.bundleName_ = "SetUIFirstSwitch";
    info.windowType_ = 1;
    sptr<SceneSession::SpecificSessionCallback> specificCallback =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback);
    EXPECT_NE(sceneSession, nullptr);
    sceneSession->SetUIFirstSwitch(RSUIFirstSwitch::FORCE_DISABLE_NONFOCUS);
}

/**
 * @tc.name: IsFollowParentMultiScreenPolicy
 * @tc.desc: IsFollowParentMultiScreenPolicy
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, IsFollowParentMultiScreenPolicy, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession::SpecificSessionCallback> specificCallback =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback);
    EXPECT_EQ(sceneSession->IsFollowParentMultiScreenPolicy(), false);
}

/**
 * @tc.name: CloneWindow
 * @tc.desc: CloneWindow
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, CloneWindow, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "CloneWindow";
    info.bundleName_ = "CloneWindow";
    info.windowType_ = 1;
    sptr<SceneSession::SpecificSessionCallback> specificCallback =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback);
    EXPECT_NE(sceneSession, nullptr);
    uint64_t surfaceNodeId = 1;
    bool needOffScreen = false;
    sceneSession->SetSurfaceNode(nullptr);
    sceneSession->CloneWindow(surfaceNodeId, needOffScreen);
    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    sceneSession->SetSurfaceNode(surfaceNode);
    auto sfaceNode = sceneSession->GetSurfaceNode();
    sceneSession->CloneWindow(surfaceNodeId, needOffScreen);
    EXPECT_TRUE(sfaceNode != nullptr);
}

/**
 * @tc.name: GetGlobalOrWinRect
 * @tc.desc: GetGlobalOrWinRect
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, GetGlobalOrWinRect, Function | SmallTest | Level2)
{
    SessionInfo info;
    sptr<SceneSession::SpecificSessionCallback> specificCallback =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, specificCallback);
    sceneSession->GetLayoutController()->SetSessionRect({1, 1, 1, 1});
    sceneSession->SetSessionGlobalRect({2, 2, 1, 1});
    sceneSession->isScbCoreEnabled_ = true;
    sceneSession->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    auto rect = sceneSession->GetGlobalOrWinRect();
    EXPECT_EQ(1, rect.posX_);
    EXPECT_EQ(1, rect.posY_);

    sceneSession->systemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    sceneSession->systemConfig_.freeMultiWindowEnable_ = true;
    sceneSession->systemConfig_.freeMultiWindowSupport_ = true;
    rect = sceneSession->GetGlobalOrWinRect();
    EXPECT_EQ(1, rect.posX_);
    EXPECT_EQ(1, rect.posY_);

    sceneSession->systemConfig_.freeMultiWindowEnable_ = false;
    sceneSession->systemConfig_.freeMultiWindowSupport_ = false;
    rect = sceneSession->GetGlobalOrWinRect();
    EXPECT_EQ(2, rect.posX_);
    EXPECT_EQ(2, rect.posY_);
}

/**
 * @tc.name: GetWindowLimits
 * @tc.desc: Verify GetWindowLimits handles null property and valid property
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, GetWindowLimits, TestSize.Level1)
{
    SessionInfo info;
    auto sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);

    // Case 1: property_ is null → return default WindowLimits()
    {
        sceneSession->property_ = nullptr;
        WindowLimits limits = sceneSession->GetWindowLimits();

        EXPECT_EQ(limits.maxWidth_, static_cast<uint32_t>(INT32_MAX));
        EXPECT_EQ(limits.maxHeight_, static_cast<uint32_t>(INT32_MAX));
        EXPECT_EQ(limits.minWidth_, 1);
        EXPECT_EQ(limits.minHeight_, 1);
    }

    // Case 2: property_ valid → return property->limits_
    {
        auto property = sptr<WindowSessionProperty>::MakeSptr();
        WindowLimits expectedLimits(800, 600, 200, 100, 0.0, 0.0);

        property->SetWindowLimits(expectedLimits);
        sceneSession->property_ = property;
        WindowLimits limits = sceneSession->GetWindowLimits();

        EXPECT_EQ(limits.maxWidth_, 800);
        EXPECT_EQ(limits.maxHeight_, 600);
        EXPECT_EQ(limits.minWidth_, 200);
        EXPECT_EQ(limits.minHeight_, 100);
    }
}

/**
 * @tc.name: ApplySessionEventParam01
 * @tc.desc: EVENT_MAXIMIZE sets waterfallResidentState, titleButtonEventType_ and snapshotAnimationConfig_
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, ApplySessionEventParam01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "ApplySessionEventParam01";
    info.bundleName_ = "ApplySessionEventParam01";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);

    SessionEventParam param;
    param.waterfallResidentState = 1;
    param.titleButtonEventType_ = 2;
    param.snapshotAnimationConfig_.duration = 300;
    param.snapshotAnimationConfig_.delay = 50;

    sceneSession->ApplySessionEventParam(SessionEvent::EVENT_MAXIMIZE, param);

    EXPECT_EQ(sceneSession->sessionEventParam_.waterfallResidentState, 1u);
    EXPECT_EQ(sceneSession->sessionEventParam_.titleButtonEventType_, 2u);
    EXPECT_EQ(sceneSession->sessionEventParam_.snapshotAnimationConfig_.duration, 300);
    EXPECT_EQ(sceneSession->sessionEventParam_.snapshotAnimationConfig_.delay, 50);
}

/**
 * @tc.name: ApplySessionEventParam02
 * @tc.desc: EVENT_RECOVER only sets snapshotAnimationConfig_, other fields unchanged
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, ApplySessionEventParam02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "ApplySessionEventParam02";
    info.bundleName_ = "ApplySessionEventParam02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);

    // Set initial values via EVENT_MAXIMIZE
    SessionEventParam initParam;
    initParam.waterfallResidentState = 1;
    initParam.titleButtonEventType_ = 2;
    initParam.snapshotAnimationConfig_.duration = 100;
    sceneSession->ApplySessionEventParam(SessionEvent::EVENT_MAXIMIZE, initParam);

    // EVENT_RECOVER should only update snapshotAnimationConfig_
    SessionEventParam recoverParam;
    recoverParam.snapshotAnimationConfig_.duration = 500;
    recoverParam.snapshotAnimationConfig_.delay = 80;
    // Set other fields in param to non-zero to verify they are NOT applied
    recoverParam.waterfallResidentState = 99;
    recoverParam.titleButtonEventType_ = 99;

    sceneSession->ApplySessionEventParam(SessionEvent::EVENT_RECOVER, recoverParam);

    // snapshotAnimationConfig_ updated
    EXPECT_EQ(sceneSession->sessionEventParam_.snapshotAnimationConfig_.duration, 500);
    EXPECT_EQ(sceneSession->sessionEventParam_.snapshotAnimationConfig_.delay, 80);
    // Other fields unchanged from EVENT_MAXIMIZE
    EXPECT_EQ(sceneSession->sessionEventParam_.waterfallResidentState, 1u);
    EXPECT_EQ(sceneSession->sessionEventParam_.titleButtonEventType_, 2u);
}

/**
 * @tc.name: ApplySessionEventParam03
 * @tc.desc: EVENT_SWITCH_COMPATIBLE_MODE only sets compatibleStyleMode
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, ApplySessionEventParam03, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "ApplySessionEventParam03";
    info.bundleName_ = "ApplySessionEventParam03";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);

    // Set initial values via EVENT_MAXIMIZE
    SessionEventParam initParam;
    initParam.waterfallResidentState = 1;
    initParam.titleButtonEventType_ = 3;
    initParam.snapshotAnimationConfig_.duration = 200;
    sceneSession->ApplySessionEventParam(SessionEvent::EVENT_MAXIMIZE, initParam);

    // EVENT_SWITCH_COMPATIBLE_MODE should only update compatibleStyleMode
    SessionEventParam switchParam;
    switchParam.compatibleStyleMode = 5;
    sceneSession->ApplySessionEventParam(SessionEvent::EVENT_SWITCH_COMPATIBLE_MODE, switchParam);

    EXPECT_EQ(sceneSession->sessionEventParam_.compatibleStyleMode, 5u);
    // Other fields unchanged
    EXPECT_EQ(sceneSession->sessionEventParam_.waterfallResidentState, 1u);
    EXPECT_EQ(sceneSession->sessionEventParam_.titleButtonEventType_, 3u);
    EXPECT_EQ(sceneSession->sessionEventParam_.snapshotAnimationConfig_.duration, 200);
}

/**
 * @tc.name: ApplySessionEventParam04
 * @tc.desc: Default branch resets waterfallResidentState, compatibleStyleMode, titleButtonEventType_
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, ApplySessionEventParam04, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "ApplySessionEventParam04";
    info.bundleName_ = "ApplySessionEventParam04";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);

    // Set initial non-zero values via EVENT_MAXIMIZE
    SessionEventParam initParam;
    initParam.waterfallResidentState = 2;
    initParam.titleButtonEventType_ = 5;
    initParam.compatibleStyleMode = 3;
    sceneSession->ApplySessionEventParam(SessionEvent::EVENT_MAXIMIZE, initParam);

    // Trigger default branch with EVENT_MINIMIZE
    SessionEventParam unusedParam;
    sceneSession->ApplySessionEventParam(SessionEvent::EVENT_MINIMIZE, unusedParam);

    EXPECT_EQ(sceneSession->sessionEventParam_.waterfallResidentState, 0u);
    EXPECT_EQ(sceneSession->sessionEventParam_.compatibleStyleMode, 0u);
    EXPECT_EQ(sceneSession->sessionEventParam_.titleButtonEventType_, 0u);
}

/**
 * @tc.name: ApplySessionEventParam05
 * @tc.desc: EVENT_MAXIMIZE then EVENT_RECOVER only overrides snapshotAnimationConfig_
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, ApplySessionEventParam05, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "ApplySessionEventParam05";
    info.bundleName_ = "ApplySessionEventParam05";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);

    // First: EVENT_MAXIMIZE sets all three fields
    SessionEventParam maxParam;
    maxParam.waterfallResidentState = 2;
    maxParam.titleButtonEventType_ = 4;
    maxParam.snapshotAnimationConfig_.duration = 100;
    maxParam.snapshotAnimationConfig_.delay = 20;
    sceneSession->ApplySessionEventParam(SessionEvent::EVENT_MAXIMIZE, maxParam);

    // Second: EVENT_RECOVER overrides only snapshotAnimationConfig_
    SessionEventParam recoverParam;
    recoverParam.snapshotAnimationConfig_.duration = 400;
    recoverParam.snapshotAnimationConfig_.delay = 60;
    sceneSession->ApplySessionEventParam(SessionEvent::EVENT_RECOVER, recoverParam);

    // waterfallResidentState and titleButtonEventType_ preserved from EVENT_MAXIMIZE
    EXPECT_EQ(sceneSession->sessionEventParam_.waterfallResidentState, 2u);
    EXPECT_EQ(sceneSession->sessionEventParam_.titleButtonEventType_, 4u);
    // snapshotAnimationConfig_ updated by EVENT_RECOVER
    EXPECT_EQ(sceneSession->sessionEventParam_.snapshotAnimationConfig_.duration, 400);
    EXPECT_EQ(sceneSession->sessionEventParam_.snapshotAnimationConfig_.delay, 60);
}

/**
 * @tc.name: SetDragDisabledAreas01
 * @tc.desc: Set drag disable areas with valid property
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetDragDisabledAreas01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetDragDisabledAreas01";
    info.bundleName_ = "SetDragDisabledAreas01";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    auto property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    sceneSession->property_ = property;

    std::vector<Rect> areas;
    areas.push_back({ 0, 0, 100, 100 });
    areas.push_back({ 200, 200, 50, 50 });

    sceneSession->SetDragDisabledAreas(areas);

    auto result = sceneSession->GetDragDisabledAreas();
    EXPECT_EQ(result.size(), 2);
    EXPECT_EQ(result[0].posX_, 0);
    EXPECT_EQ(result[0].posY_, 0);
    EXPECT_EQ(result[0].width_, 100);
    EXPECT_EQ(result[0].height_, 100);
    EXPECT_EQ(result[1].posX_, 200);
    EXPECT_EQ(result[1].posY_, 200);
    EXPECT_EQ(result[1].width_, 50);
    EXPECT_EQ(result[1].height_, 50);
}

/**
 * @tc.name: SetDragDisabledAreas02
 * @tc.desc: Set drag disable areas with empty vector
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetDragDisabledAreas02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetDragDisabledAreas02";
    info.bundleName_ = "SetDragDisabledAreas02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    auto property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    sceneSession->property_ = property;

    std::vector<Rect> areas;
    sceneSession->SetDragDisabledAreas(areas);

    auto result = sceneSession->GetDragDisabledAreas();
    EXPECT_EQ(result.size(), 0);
}

/**
 * @tc.name: SetDragDisabledAreas03
 * @tc.desc: Set drag disable areas with null property
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetDragDisabledAreas03, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetDragDisabledAreas03";
    info.bundleName_ = "SetDragDisabledAreas03";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    sceneSession->property_ = nullptr;

    std::vector<Rect> areas;
    areas.push_back({ 0, 0, 100, 100 });
    sceneSession->SetDragDisabledAreas(areas);

    auto result = sceneSession->GetDragDisabledAreas();
    EXPECT_EQ(result.size(), 0);
}

/**
 * @tc.name: GetDragDisabledAreas01
 * @tc.desc: Get drag disable areas with null property
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, GetDragDisabledAreas01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetDragDisabledAreas01";
    info.bundleName_ = "GetDragDisabledAreas01";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    sceneSession->property_ = nullptr;

    auto result = sceneSession->GetDragDisabledAreas();
    EXPECT_EQ(result.size(), 0);
}

/**
 * @tc.name: GetDragDisabledAreas02
 * @tc.desc: Get drag disable areas after setting multiple areas
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, GetDragDisabledAreas02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetDragDisabledAreas02";
    info.bundleName_ = "GetDragDisabledAreas02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    auto property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    sceneSession->property_ = property;

    std::vector<Rect> areas;
    areas.push_back({ 10, 10, 200, 150 });
    areas.push_back({ 300, 400, 80, 60 });
    areas.push_back({ 500, 500, 1, 1 });

    sceneSession->SetDragDisabledAreas(areas);
    auto result = sceneSession->GetDragDisabledAreas();

    EXPECT_EQ(result.size(), 3);
    EXPECT_EQ(result[0], areas[0]);
    EXPECT_EQ(result[1], areas[1]);
    EXPECT_EQ(result[2], areas[2]);
}

/**
 * @tc.name: OnSessionEventWithCreateWindowWhenDragging01
 * @tc.desc: Test EVENT_CREATE_WINDOW_WHEN_DRAGGING with null moveDragController
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, OnSessionEventWithCreateWindowWhenDragging01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "OnSessionEventWithCreateWindowWhenDragging01";
    info.bundleName_ = "OnSessionEventWithCreateWindowWhenDragging01";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    sceneSession->moveDragController_ = nullptr;
    SessionEventParam param;
    auto result = sceneSession->OnSessionEvent(SessionEvent::EVENT_CREATE_WINDOW_WHEN_DRAGGING, param);
    EXPECT_EQ(result, WSError::WS_OK);
}

/**
 * @tc.name: OnSessionEventWithCreateWindowWhenDragging02
 * @tc.desc: Test EVENT_CREATE_WINDOW_WHEN_DRAGGING updates event param with drag position
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, OnSessionEventWithCreateWindowWhenDragging02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "OnSessionEventWithCreateWindowWhenDragging02";
    info.bundleName_ = "OnSessionEventWithCreateWindowWhenDragging02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    sceneSession->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(sceneSession));
    sceneSession->moveDragController_->InitMoveDragProperty();

    int32_t capturedGlobalPosX = -1;
    int32_t capturedGlobalPosY = -1;
    uint32_t capturedEventId = 0;
    sceneSession->RegisterSessionEventCallback(
        [&capturedEventId, &capturedGlobalPosX, &capturedGlobalPosY](uint32_t eventId, const SessionEventParam& param) {
            capturedEventId = eventId;
            capturedGlobalPosX = param.windowGlobalPosX_;
            capturedGlobalPosY = param.windowGlobalPosY_;
        });

    SessionEventParam param;
    auto result = sceneSession->OnSessionEvent(SessionEvent::EVENT_CREATE_WINDOW_WHEN_DRAGGING, param);
    EXPECT_EQ(result, WSError::WS_OK);
    EXPECT_EQ(capturedEventId, static_cast<uint32_t>(SessionEvent::EVENT_CREATE_WINDOW_WHEN_DRAGGING));
    EXPECT_EQ(capturedGlobalPosX, 0);
    EXPECT_EQ(capturedGlobalPosY, 0);
}

/**
 * @tc.name: OnSessionEventWithCreateWindowWhenDragging03
 * @tc.desc: Test EVENT_CREATE_WINDOW_WHEN_DRAGGING without registered callback
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, OnSessionEventWithCreateWindowWhenDragging03, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "OnSessionEventWithCreateWindowWhenDragging03";
    info.bundleName_ = "OnSessionEventWithCreateWindowWhenDragging03";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    sceneSession->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(sceneSession));
    sceneSession->moveDragController_->InitMoveDragProperty();

    SessionEventParam param;
    auto result = sceneSession->OnSessionEvent(SessionEvent::EVENT_CREATE_WINDOW_WHEN_DRAGGING, param);
    EXPECT_EQ(result, WSError::WS_OK);
}

/**
 * @tc.name: GetSessionGlobalPosition01
 * @tc.desc: Test GetSessionGlobalPosition with useUIExtension=false
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, GetSessionGlobalPosition01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetSessionGlobalPosition01";
    info.bundleName_ = "GetSessionGlobalPosition01";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    WSRect globalRect = { 100, 200, 300, 400 };
    sceneSession->SetSessionGlobalRect(globalRect);

    Vector2f position = sceneSession->GetSessionGlobalPosition(false);
    EXPECT_EQ(position.x_, 100);
    EXPECT_EQ(position.y_, 200);
}

/**
 * @tc.name: GetSessionGlobalPosition02
 * @tc.desc: Test GetSessionGlobalPosition with useUIExtension=true and modalUIExtension
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, GetSessionGlobalPosition02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetSessionGlobalPosition02";
    info.bundleName_ = "GetSessionGlobalPosition02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);

    sceneSession->SetSessionGlobalRect({ 50, 60, 100, 200 });
    sceneSession->SetScale(0.75f, 0.75f, 0.5f, 0.5f);

    ExtensionWindowEventInfo extensionInfo;
    extensionInfo.persistentId = 12345;
    extensionInfo.windowRect = { 100, 120, 200, 300 };
    sceneSession->AddNormalModalUIExtension(extensionInfo);

    Vector2f position = sceneSession->GetSessionGlobalPosition(true);
    
    int32_t expectedX = 100;
    int32_t expectedY = 120;
    EXPECT_EQ(position.x_, expectedX);
    EXPECT_EQ(position.y_, expectedY);
}

/**
 * @tc.name: SetStackRecoveryFlagChangeListener01
 * @tc.desc: test SetStackRecoveryFlagChangeListener and NotifyStackRecoveryFlagChange
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetStackRecoveryFlagChangeListener01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetStackRecoveryFlagChangeListener01";
    info.bundleName_ = "SetStackRecoveryFlagChangeListener01";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);

    bool callbackInvoked = false;
    bool callbackFlag = false;
    sceneSession->SetStackRecoveryFlagChangeListener([&callbackInvoked, &callbackFlag](bool stackRecoveryFlag) {
        callbackInvoked = true;
        callbackFlag = stackRecoveryFlag;
    });

    sceneSession->NotifyStackRecoveryFlagChange(true);
    EXPECT_TRUE(callbackInvoked);
    EXPECT_TRUE(callbackFlag);

    callbackInvoked = false;
    sceneSession->NotifyStackRecoveryFlagChange(false);
    EXPECT_TRUE(callbackInvoked);
    EXPECT_FALSE(callbackFlag);
}

/**
 * @tc.name: NotifyStackRecoveryFlagChangeNoCallback
 * @tc.desc: test NotifyStackRecoveryFlagChange when no callback is registered
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, NotifyStackRecoveryFlagChangeNoCallback, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "NotifyStackRecoveryFlagChangeNoCallback";
    info.bundleName_ = "NotifyStackRecoveryFlagChangeNoCallback";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);

    // No callback registered, should not crash
    sceneSession->NotifyStackRecoveryFlagChange(true);
    sceneSession->NotifyStackRecoveryFlagChange(false);
}

/**
 * @tc.name: SetStackRecoveryFlagChangeListener02
 * @tc.desc: test SetStackRecoveryFlagChangeListener with multiple callbacks
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest, SetStackRecoveryFlagChangeListener02, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetStackRecoveryFlagChangeListener02";
    info.bundleName_ = "SetStackRecoveryFlagChangeListener02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession, nullptr);

    int callCount = 0;
    sceneSession->SetStackRecoveryFlagChangeListener([&callCount](bool) {
        callCount++;
    });

    sceneSession->NotifyStackRecoveryFlagChange(true);
    EXPECT_EQ(callCount, 1);

    sceneSession->NotifyStackRecoveryFlagChange(false);
    EXPECT_EQ(callCount, 2);

    sceneSession->NotifyStackRecoveryFlagChange(true);
    EXPECT_EQ(callCount, 3);
}
} // namespace
} // namespace Rosen
} // namespace OHOS