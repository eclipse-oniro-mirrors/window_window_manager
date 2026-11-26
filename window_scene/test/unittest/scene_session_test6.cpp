/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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

#include <algorithm>
#include <gtest/gtest.h>
#include <pointer_event.h>
#include <transaction/rs_transaction.h>

#include "display_manager.h"
#include "input_event.h"
#include "key_event.h"
#include "mock/mock_session_stage.h"
#include "mock/mock_accesstoken_kit.h"
#include "mock/mock_scene_session.h"
#include "mock_vsync_station.h"
#include "screen_manager.h"
#include "screen_session_manager_client/include/screen_session_manager_client.h"
#include "session/host/include/sub_session.h"
#include "session/host/include/main_session.h"
#include "session/host/include/scene_session.h"
#include "session/host/include/system_session.h"
#include <ui/rs_surface_node.h>
#include "wm_common.h"
#include "dm_common.h"

using namespace testing;
using namespace testing::ext;
namespace OHOS {
namespace Rosen {
namespace {
constexpr uint32_t SLEEP_TIME = 100000; // 100ms
std::string g_errlog;
void ScreenSessionLogCallback(const LogType type,
                              const LogLevel level,
                              const unsigned int domain,
                              const char* tag,
                              const char* msg)
{
    g_errlog = msg;
}
} // namespace

class SceneSessionTest6 : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;
};

void SceneSessionTest6::SetUpTestCase() {}

void SceneSessionTest6::TearDownTestCase() {}

void SceneSessionTest6::SetUp() {}

void SceneSessionTest6::TearDown() {}

namespace {

/**
 * @tc.name: RegisterNotifySurfaceBoundsChangeFunc
 * @tc.desc: RegisterNotifySurfaceBoundsChangeFunc
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, RegisterNotifySurfaceBoundsChangeFunc01, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    constexpr int sessionId = 10001;
    sceneSession->RegisterNotifySurfaceBoundsChangeFunc(sessionId, nullptr);
    ASSERT_EQ(nullptr, sceneSession->notifySurfaceBoundsChangeFuncMap_[sessionId]);

    auto task = [](const WSRect& rect, bool isGlobal, bool needFlush) {};
    sceneSession->RegisterNotifySurfaceBoundsChangeFunc(sessionId, std::move(task));
    ASSERT_NE(nullptr, sceneSession->notifySurfaceBoundsChangeFuncMap_[sessionId]);

    sceneSession->UnregisterNotifySurfaceBoundsChangeFunc(sessionId);
    ASSERT_EQ(nullptr, sceneSession->notifySurfaceBoundsChangeFuncMap_[sessionId]);
}

/**
 * @tc.name: NotifyUpdateGravity
 * @tc.desc: NotifyUpdateGravity
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyUpdateGravity01, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> subSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    int32_t subSessionId = subSession->GetPersistentId();

    sptr<MainSession> mainSession = sptr<MainSession>::MakeSptr(info, nullptr);
    ASSERT_NE(nullptr, mainSession);

    constexpr int sessionId = 10001;
    auto task = [](const WSRect& rect, bool isGlobal, bool needFlush) {};
    mainSession->RegisterNotifySurfaceBoundsChangeFunc(sessionId, std::move(task));
    mainSession->NotifyUpdateGravity();
    ASSERT_NE(nullptr, mainSession->notifySurfaceBoundsChangeFuncMap_[sessionId]);

    subSession->isFollowParentLayout_ = false;
    mainSession->RegisterNotifySurfaceBoundsChangeFunc(subSessionId, std::move(task));
    mainSession->NotifyUpdateGravity();
    ASSERT_NE(nullptr, mainSession->notifySurfaceBoundsChangeFuncMap_[subSessionId]);

    subSession->isFollowParentLayout_ = true;
    mainSession->NotifyUpdateGravity();
    ASSERT_NE(nullptr, mainSession->notifySurfaceBoundsChangeFuncMap_[subSessionId]);

    sptr<MoveDragController> followController =
        sptr<MoveDragController>::MakeSptr(wptr(subSession));
    ASSERT_NE(nullptr, followController);
    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    ASSERT_NE(nullptr, surfaceNode);
    auto rsUIDirector = RSUIDirector::Create(nullptr, nullptr);
    surfaceNode->SetRSUIContext(rsUIDirector->GetRSUIContext());
    subSession->surfaceNode_ = nullptr;
    subSession->moveDragController_ = nullptr;
    subSession->SetFrameGravity(Gravity::BOTTOM_LEFT, true);
    mainSession->NotifyUpdateGravity();
    ASSERT_NE(nullptr, mainSession->notifySurfaceBoundsChangeFuncMap_[subSessionId]);

    subSession->surfaceNode_ = surfaceNode;
    subSession->SetFrameGravity(Gravity::BOTTOM_LEFT, true);
    EXPECT_EQ(Gravity::BOTTOM_LEFT, surfaceNode->GetStagingProperties().GetFrameGravity());
    mainSession->NotifyUpdateGravity();
    ASSERT_NE(nullptr, mainSession->notifySurfaceBoundsChangeFuncMap_[subSessionId]);

    subSession->moveDragController_ = followController;
    mainSession->NotifyUpdateGravity();
    ASSERT_NE(nullptr, mainSession->notifySurfaceBoundsChangeFuncMap_[subSessionId]);
}

/**
 * @tc.name: GetSceneSessionById
 * @tc.desc: GetSceneSessionById
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, GetSceneSessionById01, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<SceneSession> findSession = sptr<SceneSession>::MakeSptr(info, nullptr);

    sceneSession->specificCallback_ = nullptr;
    sptr<SceneSession> ret = sceneSession->GetSceneSessionById(findSession->GetPersistentId());
    ASSERT_EQ(nullptr, ret);

    sptr<SceneSession::SpecificSessionCallback> callBack = sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    ASSERT_NE(nullptr, callBack);
    sceneSession->specificCallback_ = callBack;
    ret = sceneSession->GetSceneSessionById(findSession->GetPersistentId());
    ASSERT_EQ(nullptr, ret);

    auto task = [&findSession](int32_t persistentId) { return findSession; };
    callBack->onGetSceneSessionByIdCallback_ = task;
    ret = sceneSession->GetSceneSessionById(findSession->GetPersistentId());
    ASSERT_EQ(findSession->GetPersistentId(), ret->GetPersistentId());
}

/**
 * @tc.name: CheckAndGetAbilityInfoByWant
 * @tc.desc: CheckAndGetAbilityInfoByWant
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, CheckAndGetAbilityInfoByWant, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto want = std::make_shared<AAFwk::Want>();
    AppExecFwk::AbilityInfo abilityInfo;

    sceneSession->specificCallback_ = nullptr;
    bool ret = sceneSession->CheckAndGetAbilityInfoByWant(want, abilityInfo);
    EXPECT_FALSE(ret);

    sptr<SceneSession::SpecificSessionCallback> callBack = sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    sceneSession->specificCallback_ = callBack;
    ret = sceneSession->CheckAndGetAbilityInfoByWant(want, abilityInfo);
    EXPECT_FALSE(ret);

    auto task = [](const std::shared_ptr<AAFwk::Want>& want, AppExecFwk::AbilityInfo& abilityInfo) {
        return true;
    };
    callBack->onCheckAndGetAbilityInfoByWantCallback_ = task;
    ret = sceneSession->CheckAndGetAbilityInfoByWant(want, abilityInfo);
    EXPECT_TRUE(ret);
}

/**
 * @tc.name: GetSessionInfoByWant
 * @tc.desc: GetSessionInfoByWant
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, GetSessionInfoByWant, TestSize.Level1)
{
    SessionInfo info;
    info.bundleName_ = "GetSessionInfoByWant";
    info.moduleName_ = "GetSessionInfoByWant";
    info.abilityName_ = "GetSessionInfoByWant";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto want = std::make_shared<AAFwk::Want>();
    want->SetElementName("GetSessionInfoByWant", "GetSessionInfoByWant",
        "GetSessionInfoByWant", "GetSessionInfoByWant");
    SessionInfo ret = SceneSession::GetSessionInfoByWant(want, sceneSession);
    EXPECT_EQ(ret.bundleName_, info.bundleName_);

    want->SetElementName("deviceId", "bundleName",
        "moduleName", "abilityName");
    ret = SceneSession::GetSessionInfoByWant(want, sceneSession);
    EXPECT_EQ(ret.bundleName_, want->GetElement().GetBundleName());
}

/**
 * @tc.name: RestartApp
 * @tc.desc: RestartApp
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, RestartApp, TestSize.Level1)
{
    SessionInfo info;
    info.bundleName_ = "RestartApp";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    std::shared_ptr<AAFwk::Want> want = nullptr;
    EXPECT_EQ(sceneSession->RestartApp(want), WSError::WS_ERROR_INVALID_PARAM);

    want = std::make_shared<AAFwk::Want>();
    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    EXPECT_EQ(sceneSession->RestartApp(want), WSError::WS_ERROR_INVALID_SESSION);

    sceneSession->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    sceneSession->state_ = SessionState::STATE_BACKGROUND;
    EXPECT_EQ(sceneSession->RestartApp(want), WSError::WS_ERROR_INVALID_PERMISSION);

    sceneSession->state_ = SessionState::STATE_FOREGROUND;
    EXPECT_EQ(sceneSession->RestartApp(want), WSError::WS_ERROR_INVALID_OPERATION);

    want->SetBundle(info.bundleName_);
    EXPECT_EQ(sceneSession->RestartApp(want), WSError::WS_ERROR_INVALID_OPERATION);
}

/**
 * @tc.name: SetWindowAnchorInfoChangeFunc
 * @tc.desc: SetWindowAnchorInfoChangeFunc
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetWindowAnchorInfoChangeFunc01, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);

    sceneSession->SetWindowAnchorInfoChangeFunc(nullptr);
    EXPECT_EQ(nullptr, sceneSession->onWindowAnchorInfoChangeFunc_);

    NotifyWindowAnchorInfoChangeFunc func = [](const WindowAnchorInfo& windowAnchorInfo) {};
    sceneSession->SetWindowAnchorInfoChangeFunc(std::move(func));
    EXPECT_NE(nullptr, sceneSession->onWindowAnchorInfoChangeFunc_);
}

/**
 * @tc.name: SetWindowAnchorInfo
 * @tc.desc: SetWindowAnchorInfo01, check the param
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetWindowAnchorInfo01, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    WindowAnchorInfo windowAnchorInfo = { true, WindowAnchor::TOP_START, 0, 0 };

    WSError ret = sceneSession->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WSError::WS_ERROR_INVALID_OPERATION);

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    sceneSession->property_ = property;

    property->subWindowLevel_ = 100;
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    ret = sceneSession->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WSError::WS_ERROR_INVALID_OPERATION);

    property->subWindowLevel_ = 1;
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ret = sceneSession->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WSError::WS_ERROR_INVALID_OPERATION);

    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    ret = sceneSession->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WSError::WS_ERROR_DEVICE_NOT_SUPPORT);

    sceneSession->isFollowParentLayout_ = true;
    ret = sceneSession->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WSError::WS_ERROR_INVALID_OPERATION);

    sceneSession->isFollowParentLayout_ = false;
    sceneSession->systemConfig_.supportFollowRelativePositionToParent_ = true;
    ret = sceneSession->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WSError::WS_OK);
}

/**
 * @tc.name: SetWindowAnchorInfo
 * @tc.desc: SetWindowAnchorInfo02
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetWindowAnchorInfo02, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->subWindowLevel_ = 1;
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sceneSession->property_ = property;
    sceneSession->systemConfig_.supportFollowRelativePositionToParent_ = true;
    // test set isAnchorEnabled_
    sceneSession->windowAnchorInfo_.isAnchorEnabled_ = false;
    WindowAnchorInfo windowAnchorInfo = { true, WindowAnchor::TOP_START, 0, 0 };
    sptr<SceneSession> parentSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->parentSession_ = parentSession;
    sceneSession->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_TRUE(sceneSession->windowAnchorInfo_.isAnchorEnabled_);
    sceneSession->sessionStage_ = sptr<SessionStageMocker>::MakeSptr();

    //test after set flag, call func
    std::shared_ptr<bool> isCall = std::make_shared<bool>(false);
    NotifyWindowAnchorInfoChangeFunc callback = [isCall](const WindowAnchorInfo& windowAnchorInfo) {
        *isCall = true;
    };
    sceneSession->SetWindowAnchorInfoChangeFunc(std::move(callback));
    EXPECT_NE(nullptr, sceneSession->onWindowAnchorInfoChangeFunc_);
    sceneSession->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_TRUE(*isCall);
}

/**
 * @tc.name: SetWindowAnchorInfo
 * @tc.desc: SetWindowAnchorInfo03
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetWindowAnchorInfo03, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sceneSession->property_ = property;

    // create windowAnchorInfo
    WindowAnchorInfo windowAnchorInfo;
    windowAnchorInfo.isFromAttachOrDetach_ = false;
    sceneSession->systemConfig_.supportFollowRelativePositionToParent_ = false;
    WSError ret = sceneSession->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WSError::WS_ERROR_DEVICE_NOT_SUPPORT);
}

/**
 * @tc.name: CalcSubWindowRectByAnchor01
 * @tc.desc: CalcSubWindowRectByAnchor01, check the param
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, CalcSubWindowRectByAnchor01, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->subWindowLevel_ = 1;
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sceneSession->property_ = property;
    sceneSession->systemConfig_.supportFollowRelativePositionToParent_ = true;

    WindowAnchorInfo windowAnchorInfo = { false, WindowAnchor::TOP_START, 0, 0 };
    WSError ret = sceneSession->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WSError::WS_OK);

    WSRect parentRect;
    WSRect subRect;
    WSRect retRect;
    sceneSession->CalcSubWindowRectByAnchor(parentRect, subRect);
    EXPECT_EQ(subRect, retRect);

    parentRect = {0, 0, 1000, 1000};
    subRect = {0, 0, 400, 400};
    retRect = {0, 0, 400, 400};
    sceneSession->CalcSubWindowRectByAnchor(parentRect, subRect);
    EXPECT_EQ(subRect, retRect);

    sceneSession->windowAnchorInfo_.isAnchorEnabled_ = true;
    sceneSession->CalcSubWindowRectByAnchor(parentRect, subRect);
    EXPECT_EQ(subRect, retRect);
}

/**
 * @tc.name: CalcSubWindowRectByAnchor02
 * @tc.desc: CalcSubWindowRectByAnchor02
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, CalcSubWindowRectByAnchor02, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->subWindowLevel_ = 1;
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sceneSession->property_ = property;
    sceneSession->systemConfig_.supportFollowRelativePositionToParent_ = true;
    sptr<SceneSession> parentSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->parentSession_ = parentSession;

    WindowAnchorInfo windowAnchorInfo = { true, WindowAnchor::TOP_START, 0, 0 };
    WSError ret = sceneSession->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WSError::WS_OK);

    WSRect parentRect = {0, 0, 1000, 1000};
    WSRect subRect = {0, 0, 400, 400};
    WSRect retRect;

    sceneSession->CalcSubWindowRectByAnchor(parentRect, subRect);
    retRect = {0, 0, 400, 400};
    EXPECT_EQ(subRect, retRect);

    sceneSession->windowAnchorInfo_.windowAnchor_ = WindowAnchor::TOP;
    sceneSession->CalcSubWindowRectByAnchor(parentRect, subRect);
    retRect = {300, 0, 400, 400};
    EXPECT_EQ(subRect, retRect);

    sceneSession->windowAnchorInfo_.windowAnchor_ = WindowAnchor::TOP_END;
    sceneSession->CalcSubWindowRectByAnchor(parentRect, subRect);
    retRect = {600, 0, 400, 400};
    EXPECT_EQ(subRect, retRect);

    sceneSession->windowAnchorInfo_.windowAnchor_ = WindowAnchor::START;
    sceneSession->CalcSubWindowRectByAnchor(parentRect, subRect);
    retRect = {0, 300, 400, 400};
    EXPECT_EQ(subRect, retRect);
}

/**
 * @tc.name: CalcSubWindowRectByAnchor03
 * @tc.desc: CalcSubWindowRectByAnchor03
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, CalcSubWindowRectByAnchor03, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->subWindowLevel_ = 1;
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sceneSession->property_ = property;
    sceneSession->systemConfig_.supportFollowRelativePositionToParent_ = true;
    sptr<SceneSession> parentSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->parentSession_ = parentSession;

    WindowAnchorInfo windowAnchorInfo = { true, WindowAnchor::CENTER, 0, 0 };
    WSError ret = sceneSession->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WSError::WS_OK);

    WSRect parentRect = {0, 0, 1000, 1000};
    WSRect subRect = {0, 0, 400, 400};
    WSRect retRect;

    sceneSession->CalcSubWindowRectByAnchor(parentRect, subRect);
    retRect = {300, 300, 400, 400};
    EXPECT_EQ(subRect, retRect);

    sceneSession->windowAnchorInfo_.windowAnchor_ = WindowAnchor::END;
    sceneSession->CalcSubWindowRectByAnchor(parentRect, subRect);
    retRect = {600, 300, 400, 400};
    EXPECT_EQ(subRect, retRect);

    sceneSession->windowAnchorInfo_.windowAnchor_ = WindowAnchor::BOTTOM_START;
    sceneSession->CalcSubWindowRectByAnchor(parentRect, subRect);
    retRect = {0, 600, 400, 400};
    EXPECT_EQ(subRect, retRect);

    sceneSession->windowAnchorInfo_.windowAnchor_ = WindowAnchor::BOTTOM;
    sceneSession->CalcSubWindowRectByAnchor(parentRect, subRect);
    retRect = {300, 600, 400, 400};
    EXPECT_EQ(subRect, retRect);

    sceneSession->windowAnchorInfo_.windowAnchor_ = WindowAnchor::BOTTOM_END;
    sceneSession->CalcSubWindowRectByAnchor(parentRect, subRect);
    retRect = {600, 600, 400, 400};
    EXPECT_EQ(subRect, retRect);
}

/**
 * @tc.name: SetFollowParentRectFunc
 * @tc.desc: SetFollowParentRectFunc
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetFollowParentRectFunc01, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);

    sceneSession->SetFollowParentRectFunc(nullptr);
    ASSERT_EQ(nullptr, sceneSession->followParentRectFunc_);

    NotifyFollowParentRectFunc func = [](bool isFollow) {};
    sceneSession->SetFollowParentRectFunc(std::move(func));
    ASSERT_NE(nullptr, sceneSession->followParentRectFunc_);
}

/**
 * @tc.name: SetFollowParentWindowLayoutEnabled
 * @tc.desc: SetFollowParentWindowLayoutEnabled01, check the param
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetFollowParentWindowLayoutEnabled01, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);

    WSError ret = sceneSession->SetFollowParentWindowLayoutEnabled(true);
    ASSERT_EQ(ret, WSError::WS_ERROR_INVALID_OPERATION);

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    sceneSession->property_ = property;
    sceneSession->systemConfig_.supportFollowParentWindowLayout_ = true;
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ret = sceneSession->SetFollowParentWindowLayoutEnabled(true);
    ASSERT_EQ(ret, WSError::WS_ERROR_INVALID_OPERATION);

    property->subWindowLevel_ = 100;
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    ret = sceneSession->SetFollowParentWindowLayoutEnabled(true);
    ASSERT_EQ(ret, WSError::WS_ERROR_INVALID_OPERATION);

    property->SetWindowType(WindowType::WINDOW_TYPE_DIALOG);
    ret = sceneSession->SetFollowParentWindowLayoutEnabled(true);
    ASSERT_EQ(ret, WSError::WS_ERROR_INVALID_OPERATION);

    property->subWindowLevel_ = 1;
    ret = sceneSession->SetFollowParentWindowLayoutEnabled(true);
    ASSERT_EQ(ret, WSError::WS_OK);

    property->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ret = sceneSession->SetFollowParentWindowLayoutEnabled(true);
    ASSERT_EQ(ret, WSError::WS_ERROR_INVALID_OPERATION);

    property->subWindowLevel_ = 1;
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sceneSession->systemConfig_.supportFollowParentWindowLayout_ = false;
    ret = sceneSession->SetFollowParentWindowLayoutEnabled(true);
    ASSERT_EQ(ret, WSError::WS_ERROR_DEVICE_NOT_SUPPORT);
}


/**
 * @tc.name: SetFollowParentWindowLayoutEnabled
 * @tc.desc: SetFollowParentWindowLayoutEnabled02
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetFollowParentWindowLayoutEnabled02, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->subWindowLevel_ = 1;
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sceneSession->property_ = property;
    sceneSession->systemConfig_.supportFollowParentWindowLayout_ = true;
    // test set isFollowParentLayout_
    sceneSession->isFollowParentLayout_ = false;
    sceneSession->SetFollowParentWindowLayoutEnabled(true);
    ASSERT_TRUE(sceneSession->isFollowParentLayout_);
    // test after set flag, call func
    bool isCall = false;
    NotifyFollowParentRectFunc func = [&isCall](bool isFollow) { isCall = true; };
    sceneSession->SetFollowParentRectFunc(std::move(func));
    ASSERT_NE(nullptr, sceneSession->followParentRectFunc_);
    sceneSession->SetFollowParentWindowLayoutEnabled(true);
    ASSERT_TRUE(isCall);
}

/**
 * @tc.name: SetFollowParentWindowLayoutEnabled
 * @tc.desc: SetFollowParentWindowLayoutEnabled03, test register callback
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetFollowParentWindowLayoutEnabled03, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->subWindowLevel_ = 1;
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sceneSession->property_ = property;
    sceneSession->systemConfig_.supportFollowParentWindowLayout_ = true;

    sptr<MainSession> parentSession = sptr<MainSession>::MakeSptr(info, nullptr);
    ASSERT_NE(nullptr, parentSession);

    sceneSession->parentSession_ = parentSession;
    sceneSession->SetFollowParentWindowLayoutEnabled(true);
    ASSERT_NE(nullptr, parentSession->notifySurfaceBoundsChangeFuncMap_[sceneSession->GetPersistentId()]);
    WSRect rect;
    parentSession->NotifySubAndDialogFollowRectChange(rect, false, false);

    sceneSession->SetFollowParentWindowLayoutEnabled(false);
    ASSERT_EQ(nullptr, parentSession->notifySurfaceBoundsChangeFuncMap_[sceneSession->GetPersistentId()]);
}

/**
 * @tc.name: NotifyKeyboardAnimationCompleted
 * @tc.desc: NotifyKeyboardAnimationCompleted
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyKeyboardAnimationCompleted, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    sceneSession->property_ = property;
    sceneSession->sessionStage_ = nullptr;
    bool isShowAnimation = true;
    WSRect beginRect = { 0, 2720, 1260, 1020 };
    WSRect endRect = { 0, 1700, 1260, 1020 };
    sceneSession->NotifyKeyboardAnimationCompleted(isShowAnimation, beginRect, endRect);
    sceneSession->sessionStage_ = sptr<SessionStageMocker>::MakeSptr();
    EXPECT_NE(nullptr, sceneSession->sessionStage_);

    sceneSession->NotifyKeyboardDidShowRegistered(true);
    sceneSession->NotifyKeyboardAnimationCompleted(isShowAnimation, beginRect, endRect);

    isShowAnimation = false;
    beginRect = { 0, 1700, 1260, 1020 };
    endRect = { 0, 2720, 1260, 1020 };
    sceneSession->NotifyKeyboardAnimationCompleted(isShowAnimation, beginRect, endRect);
    sceneSession->NotifyKeyboardDidHideRegistered(true);
    sceneSession->NotifyKeyboardAnimationCompleted(isShowAnimation, beginRect, endRect);
}

/**
 * @tc.name: IsInCompatScaleStatus
 * @tc.desc: IsInCompatScaleStatus
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, IsInCompatScaleStatus, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "IsInCompatScaleStatus";
    info.bundleName_ = "IsInCompatScaleStatus";
    info.screenId_ = 0;
    sptr<SceneSession> session = sptr<MainSession>::MakeSptr(info, nullptr);

    EXPECT_FALSE(session->IsInCompatScaleStatus());
    session->SetScale(1.0f, 1.0f, 0.5f, 0.5f);

    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    compatibleModeProperty->SetIsAdaptToProportionalScale(true);
    session->property_->SetCompatibleModeProperty(compatibleModeProperty);
    EXPECT_FALSE(session->IsInCompatScaleStatus());

    compatibleModeProperty->SetIsAdaptToProportionalScale(false);
    compatibleModeProperty->SetIsAdaptToSimulationScale(true);
    EXPECT_FALSE(session->IsInCompatScaleStatus());
    compatibleModeProperty->SetIsAdaptToProportionalScale(true);
    EXPECT_FALSE(session->IsInCompatScaleStatus());

    session->SetScale(2.0f, 1.0f, 0.5f, 0.5f);
    EXPECT_TRUE(session->IsInCompatScaleStatus());
    session->SetScale(2.0f, 0.5f, 0.5f, 0.5f);
    EXPECT_TRUE(session->IsInCompatScaleStatus());
}

/**
 * @tc.name: IsInCompatScaleMode
 * @tc.desc: IsInCompatScaleMode
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, IsInCompatScaleMode, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "IsInCompatScaleMode";
    info.bundleName_ = "IsInCompatScaleMode";
    info.screenId_ = 0;
    sptr<SceneSession> session = sptr<MainSession>::MakeSptr(info, nullptr);
    EXPECT_FALSE(session->IsInCompatScaleMode());

    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    compatibleModeProperty->SetIsAdaptToProportionalScale(true);
    session->property_->SetCompatibleModeProperty(compatibleModeProperty);
    EXPECT_TRUE(session->IsInCompatScaleMode());

    compatibleModeProperty->SetIsAdaptToProportionalScale(false);
    compatibleModeProperty->SetIsAdaptToSimulationScale(true);
    EXPECT_TRUE(session->IsInCompatScaleMode());
    compatibleModeProperty->SetIsAdaptToProportionalScale(true);
    EXPECT_TRUE(session->IsInCompatScaleMode());
}

/**
 * @tc.name: IsInCompatScaleMode_forSubWindow
 * @tc.desc: IsInCompatScaleMode
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, IsInCompatScaleMode_forSubWindow, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "IsInCompatScaleMode_forSubWindow";
    info.bundleName_ = "IsInCompatScaleMode_forSubWindow";
    info.screenId_ = 0;
    sptr<SceneSession> subSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<SceneSession> mainSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_FALSE(subSession->IsInCompatScaleMode());
    subSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    EXPECT_FALSE(subSession->IsInCompatScaleMode());

    sptr<SceneSession::SpecificSessionCallback> callBack = sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    subSession->specificCallback_ = callBack;
    auto task = [&mainSession](int32_t persistentId) { return mainSession; };
    callBack->onGetSceneSessionByIdCallback_ = task;
    subSession->SetCallingPid(1);
    mainSession->SetCallingPid(2);
    EXPECT_FALSE(subSession->IsInCompatScaleMode());

    mainSession->SetCallingPid(1);
    EXPECT_FALSE(subSession->IsInCompatScaleMode());

    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    compatibleModeProperty->SetIsAdaptToProportionalScale(true);
    mainSession->property_->SetCompatibleModeProperty(compatibleModeProperty);
    EXPECT_TRUE(subSession->IsInCompatScaleMode());

    compatibleModeProperty->SetIsAdaptToProportionalScale(false);
    compatibleModeProperty->SetIsAdaptToSimulationScale(true);
    EXPECT_TRUE(subSession->IsInCompatScaleMode());
    compatibleModeProperty->SetIsAdaptToProportionalScale(true);
    EXPECT_TRUE(subSession->IsInCompatScaleMode());
}

/**
 * @tc.name: GetSystemAvoidArea
 * @tc.desc: GetSystemAvoidArea function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, GetSystemAvoidArea, Function | SmallTest | Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetSystemAvoidArea";
    info.bundleName_ = "GetSystemAvoidArea";

    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    ASSERT_NE(session->GetSessionProperty(), nullptr);
    session->GetSessionProperty()->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    EXPECT_EQ(WindowMode::WINDOW_MODE_FLOATING, session->GetSessionProperty()->GetWindowMode());
    info.windowType_ = static_cast<uint32_t>(WindowType::APP_MAIN_WINDOW_BASE);

    SystemSessionConfig systemConfig;
    systemConfig.windowUIType_ = WindowUIType::PHONE_WINDOW;
    session->SetSystemConfig(systemConfig);
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
    session->GetSessionProperty()->SetDisplayId(2025);
    session->SetIsMidScene(false);
    EXPECT_EQ(session->GetIsMidScene(), false);

    WSRect rect;
    AvoidArea avoidArea;
    session->GetSystemAvoidArea(rect, avoidArea);
    int32_t statusBarHeight = session->GetStatusBarHeight();
    auto display = DisplayManager::GetInstance().GetDefaultDisplay();
    ASSERT_NE(display, nullptr);
    float vpr = display->GetVirtualPixelRatio();
    int32_t maxFloatTitleBarHeight = 40;
    int height = std::min(static_cast<int32_t>(vpr * maxFloatTitleBarHeight), statusBarHeight);
    EXPECT_EQ(height, avoidArea.topRect_.height_);

    auto task = [](DisplayId displayId, WSRect& barArea) {
        barArea.height_ = 100;
    };
    session->RegisterGetStatusBarAvoidHeightFunc(std::move(task));
    session->GetSystemAvoidArea(rect, avoidArea);
    EXPECT_EQ(0, avoidArea.topRect_.height_);
}

/**
 * @tc.name: GetSystemAvoidArea_SubWindowUseMainSessionMode
 * @tc.desc: Sub window should use the main session window mode when calculating avoid area
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, GetSystemAvoidArea_SubWindowUseMainSessionMode, Function | SmallTest | Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetSystemAvoidArea_SubWindowUseMainSessionMode";
    info.bundleName_ = "GetSystemAvoidArea_SubWindowUseMainSessionMode";

    sptr<SceneSession> mainSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(mainSession, nullptr);
    mainSession->GetSessionProperty()->SetWindowMode(WindowMode::WINDOW_MODE_SPLIT);
    mainSession->GetSessionProperty()->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    sptr<SceneSession> subSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(subSession, nullptr);
    // sub window itself is fullscreen, but should follow the parent main session window mode (split)
    subSession->GetSessionProperty()->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    subSession->GetSessionProperty()->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    subSession->GetSessionProperty()->SetAvoidAreaOption(
        static_cast<uint32_t>(AvoidAreaOption::ENABLE_APP_SUB_WINDOW));
    subSession->parentSession_ = mainSession;

    SystemSessionConfig systemConfig;
    systemConfig.windowUIType_ = WindowUIType::PHONE_WINDOW;
    subSession->SetSystemConfig(systemConfig);
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
    subSession->GetSessionProperty()->SetDisplayId(2025);

    WSRect rect;
    AvoidArea avoidArea;
    subSession->GetSystemAvoidArea(rect, avoidArea);
    // main session is split, so the sub window should get a non-zero top avoid area
    EXPECT_GT(avoidArea.topRect_.height_, 0);
}

/**
 * @tc.name: GetSystemAvoidArea_SubWindowNoMainSessionFallback
 * @tc.desc: Sub window without parent should fall back to its own window mode
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, GetSystemAvoidArea_SubWindowNoMainSessionFallback, Function | SmallTest | Level1)
{
    SessionInfo info;
    info.abilityName_ = "GetSystemAvoidArea_SubWindowNoMainSessionFallback";
    info.bundleName_ = "GetSystemAvoidArea_SubWindowNoMainSessionFallback";

    sptr<SceneSession> subSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(subSession, nullptr);
    // no parent, GetMainSession returns nullptr, should fall back to its own window mode (fullscreen)
    subSession->GetSessionProperty()->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    subSession->GetSessionProperty()->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    subSession->GetSessionProperty()->SetAvoidAreaOption(
        static_cast<uint32_t>(AvoidAreaOption::ENABLE_APP_SUB_WINDOW));

    SystemSessionConfig systemConfig;
    systemConfig.windowUIType_ = WindowUIType::PHONE_WINDOW;
    subSession->SetSystemConfig(systemConfig);
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
    subSession->GetSessionProperty()->SetDisplayId(2025);

    WSRect rect;
    AvoidArea avoidArea;
    subSession->GetSystemAvoidArea(rect, avoidArea);
    // fullscreen is not floating or split, so no top avoid area is calculated
    EXPECT_EQ(0, avoidArea.topRect_.height_);
}

/**
 * @tc.name: NotifyWindowAttachStateListenerRegistered
 * @tc.desc: NotifyWindowAttachStateListenerRegistered about session
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyWindowAttachStateListenerRegistered_session, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->NotifyWindowAttachStateListenerRegistered(true);
    EXPECT_EQ(sceneSession->needNotifyAttachState_, true);
    sceneSession->NotifyWindowAttachStateListenerRegistered(false);
    EXPECT_EQ(sceneSession->needNotifyAttachState_, false);
}

/**
 * @tc.name: UpdateFollowScreenChange
 * @tc.desc: UpdateFollowScreenChange
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, UpdateFollowScreenChange, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(nullptr, sceneSession);
    bool isFollowScreenChange = true;
    sceneSession->specificCallback_ = nullptr;
    WSError ret = sceneSession->UpdateFollowScreenChange(isFollowScreenChange);
    EXPECT_EQ(WSError::WS_OK, ret);

    sptr<SceneSession::SpecificSessionCallback> callback = sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    ASSERT_NE(nullptr, callback);
    sceneSession->specificCallback_ = callback;
    ret = sceneSession->UpdateFollowScreenChange(isFollowScreenChange);
    EXPECT_EQ(WSError::WS_OK, ret);

    auto task = [] (bool isFollowScreenChange) {};
    callback->onUpdateFollowScreenChange_ = task;
    ret = sceneSession->UpdateFollowScreenChange(isFollowScreenChange);
    EXPECT_EQ(WSError::WS_OK, ret);
}

/**
 * @tc.name: RegisterFollowScreenChangeCallback
 * @tc.desc: RegisterFollowScreenChangeCallback
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, RegisterFollowScreenChangeCallback, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(nullptr, sceneSession);
    sceneSession->specificCallback_ = nullptr;
    auto task = [] (bool isFollowScreenChange) {};
    sceneSession->RegisterFollowScreenChangeCallback(std::move(task));
    EXPECT_EQ(nullptr, sceneSession->specificCallback_);

    sptr<SceneSession::SpecificSessionCallback> callback = sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    ASSERT_NE(nullptr, callback);
    sceneSession->specificCallback_ = callback;
    EXPECT_EQ(nullptr, callback->onUpdateFollowScreenChange_);
    sceneSession->RegisterFollowScreenChangeCallback(std::move(task));
    EXPECT_NE(nullptr, callback->onUpdateFollowScreenChange_);
}

/**
 * @tc.name: GetFollowScreenChange
 * @tc.desc: GetFollowScreenChange
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, GetFollowScreenChange01, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);

    bool isFollowScreenChange = true;
    sceneSession->SetFollowScreenChange(isFollowScreenChange);
    bool res = sceneSession->GetFollowScreenChange();
    EXPECT_EQ(res, isFollowScreenChange);

    isFollowScreenChange = false;
    sceneSession->SetFollowScreenChange(isFollowScreenChange);
    res = sceneSession->GetFollowScreenChange();
    EXPECT_EQ(res, isFollowScreenChange);

    isFollowScreenChange = true;
    sceneSession->SetFollowScreenChange(isFollowScreenChange);
    res = sceneSession->GetFollowScreenChange();
    EXPECT_EQ(res, isFollowScreenChange);
}

/**
 * @tc.name: HandleActionUpdateFollowScreenChange
 * @tc.desc: test HandleActionUpdateFollowScreenChange
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, HandleActionUpdateFollowScreenChange, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "HandleActionUpdateFollowScreenChange";
    info.bundleName_ = "HandleActionUpdateFollowScreenChange";
    info.isSystem_ = true;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetFollowScreenChange(true);
    WSPropertyChangeAction action = WSPropertyChangeAction::ACTION_UPDATE_FOLLOW_SCREEN_CHANGE;
    auto res = session->HandleActionUpdateFollowScreenChange(property, action);
    EXPECT_EQ(WMError::WM_OK, res);
}

/**
 * @tc.name: NotifyKeyboardAnimationWillBegin
 * @tc.desc: test for NotifyKeyboardAnimationWillBegin when sessionStage_ is nullptr
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyKeyboardAnimationWillBeginInvalidSessionStage, Function | SmallTest | Level1)
{
    g_errlog.clear();
    LOG_SetCallback(ScreenSessionLogCallback);
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->property_ = sptr<WindowSessionProperty>::MakeSptr();
    sceneSession->sessionStage_ = nullptr;
    bool isShowAnimation = true;
    WSRect beginRect = { 0, 2720, 1260, 1020 };
    WSRect endRect = { 0, 1700, 1260, 1020 };
    bool withAnimation = false;
    const std::shared_ptr<RSTransaction>& rsTransaction = std::make_shared<RSTransaction>();
    sceneSession->NotifyKeyboardAnimationWillBegin(isShowAnimation, beginRect, endRect, withAnimation, rsTransaction);
    if (HiLogIsLoggable(HILOG_DOMAIN_WINDOW, g_domainContents[static_cast<uint32_t>(WmsLogTag::DEFAULT)], LOG_DEBUG)) {
        EXPECT_TRUE(g_errlog.find("sessionStage_ is null") != std::string::npos);
    }
}

/**
 * @tc.name: NotifyKeyboardAnimationWillBegin
 * @tc.desc: NotifyKeyboardAnimationWillBegin when willShow notification not registered
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyKeyboardAnimationWillBeginNotRegisteredWillShow, Function | SmallTest | Level1)
{
    g_errlog.clear();
    LOG_SetCallback(ScreenSessionLogCallback);
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->property_ = sptr<WindowSessionProperty>::MakeSptr();
    bool isShowAnimation = true;
    WSRect beginRect = { 0, 2720, 1260, 1020 };
    WSRect endRect = { 0, 1700, 1260, 1020 };
    bool withAnimation = false;
    const std::shared_ptr<RSTransaction>& rsTransaction = std::make_shared<RSTransaction>();
    sceneSession->sessionStage_ = sptr<SessionStageMocker>::MakeSptr();

    sceneSession->NotifyKeyboardWillShowRegistered(false);
    sceneSession->NotifyKeyboardAnimationWillBegin(isShowAnimation, beginRect, endRect, withAnimation, rsTransaction);
    EXPECT_TRUE(g_errlog.find("keyboard will show listener is not registered") != std::string::npos);
}

/**
 * @tc.name: NotifyKeyboardAnimationWillBegin
 * @tc.desc: NotifyKeyboardAnimationWillBegin when willHide notification not registered
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyKeyboardAnimationWillBeginNotRegisteredWillHide, Function | SmallTest | Level1)
{
    g_errlog.clear();
    LOG_SetCallback(ScreenSessionLogCallback);
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->property_ = sptr<WindowSessionProperty>::MakeSptr();
    
    WSRect beginRect = { 0, 2720, 1260, 1020 };
    WSRect endRect = { 0, 1700, 1260, 1020 };
    bool withAnimation = false;
    const std::shared_ptr<RSTransaction>& rsTransaction = std::make_shared<RSTransaction>();
    sceneSession->sessionStage_ = sptr<SessionStageMocker>::MakeSptr();

    bool isShowAnimation = false;
    sceneSession->NotifyKeyboardWillHideRegistered(false);
    sceneSession->NotifyKeyboardAnimationWillBegin(isShowAnimation, beginRect, endRect, withAnimation, rsTransaction);
    EXPECT_TRUE(g_errlog.find("keyboard will hide listener is not registered") != std::string::npos);
}

/**
 * @tc.name: NotifyKeyboardAnimationWillBegin
 * @tc.desc: NotifyKeyboardAnimationWillBegin when willShow notification registered
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyKeyboardAnimationWillBeginRegisteredWillShow, Function | SmallTest | Level1)
{
    g_errlog.clear();
    LOG_SetCallback(ScreenSessionLogCallback);
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->property_ = sptr<WindowSessionProperty>::MakeSptr();

    WSRect beginRect = { 0, 2720, 1260, 1020 };
    WSRect endRect = { 0, 1700, 1260, 1020 };
    bool withAnimation = false;
    const std::shared_ptr<RSTransaction>& rsTransaction = std::make_shared<RSTransaction>();
    sceneSession->sessionStage_ = sptr<SessionStageMocker>::MakeSptr();

    bool isShowAnimation = true;
    sceneSession->NotifyKeyboardWillShowRegistered(true);
    sceneSession->NotifyKeyboardAnimationWillBegin(isShowAnimation, beginRect, endRect, withAnimation, rsTransaction);
    EXPECT_TRUE(g_errlog.find("keyboard will show listener is not registered") == std::string::npos);
}

/**
 * @tc.name: NotifyKeyboardAnimationWillBegin
 * @tc.desc: NotifyKeyboardAnimationWillBegin when willHide notification registered
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyKeyboardAnimationWillBeginRegisteredWillHide, Function | SmallTest | Level1)
{
    g_errlog.clear();
    LOG_SetCallback(ScreenSessionLogCallback);
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->property_ = sptr<WindowSessionProperty>::MakeSptr();
    WSRect beginRect = { 0, 2720, 1260, 1020 };
    WSRect endRect = { 0, 1700, 1260, 1020 };
    bool withAnimation = false;
    const std::shared_ptr<RSTransaction>& rsTransaction = std::make_shared<RSTransaction>();
    sceneSession->sessionStage_ = sptr<SessionStageMocker>::MakeSptr();

    bool isShowAnimation = false;
    sceneSession->NotifyKeyboardWillHideRegistered(true);
    sceneSession->NotifyKeyboardAnimationWillBegin(isShowAnimation, beginRect, endRect, withAnimation, rsTransaction);
    EXPECT_TRUE(g_errlog.find("keyboard will hide listener is not registered") == std::string::npos);
}

/**
 * @tc.name: NotifyKeyboardWillShowRegistered
 * @tc.desc: NotifyKeyboardWillShowRegistered
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyKeyboardWillShowRegistered, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->NotifyKeyboardWillShowRegistered(true);
    EXPECT_EQ(true, sceneSession->GetSessionProperty()->EditSessionInfo().isKeyboardWillShowRegistered_);
    sceneSession->NotifyKeyboardWillShowRegistered(false);
    EXPECT_EQ(false, sceneSession->GetSessionProperty()->EditSessionInfo().isKeyboardWillShowRegistered_);
}

/**
 * @tc.name: NotifyKeyboardWillHideRegistered
 * @tc.desc: NotifyKeyboardWillHideRegistered
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyKeyboardWillHideRegistered, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->NotifyKeyboardWillHideRegistered(true);
    EXPECT_EQ(true, sceneSession->GetSessionProperty()->EditSessionInfo().isKeyboardWillHideRegistered_);
    sceneSession->NotifyKeyboardWillHideRegistered(false);
    EXPECT_EQ(false, sceneSession->GetSessionProperty()->EditSessionInfo().isKeyboardWillHideRegistered_);
}

/**
 * @tc.name: NotifyKeyboardDidShowRegistered
 * @tc.desc: NotifyKeyboardDidShowRegistered
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyKeyboardDidShowRegistered, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->NotifyKeyboardDidShowRegistered(true);
    EXPECT_EQ(true, sceneSession->GetSessionProperty()->EditSessionInfo().isKeyboardDidShowRegistered_);
    sceneSession->NotifyKeyboardDidShowRegistered(false);
    EXPECT_EQ(false, sceneSession->GetSessionProperty()->EditSessionInfo().isKeyboardDidShowRegistered_);
}

/**
 * @tc.name: NotifyKeyboardDidHideRegistered
 * @tc.desc: NotifyKeyboardDidHideRegistered
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyKeyboardDidHideRegistered, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->NotifyKeyboardDidHideRegistered(true);
    EXPECT_EQ(true, sceneSession->GetSessionProperty()->EditSessionInfo().isKeyboardDidHideRegistered_);
    sceneSession->NotifyKeyboardDidHideRegistered(false);
    EXPECT_EQ(false, sceneSession->GetSessionProperty()->EditSessionInfo().isKeyboardDidHideRegistered_);
}

/**
 * @tc.name: CloseSpecificScene
 * @tc.desc: test CloseSpecificScene
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, CloseSpecificScene, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->sessionStage_ = nullptr;
    auto res = sceneSession->CloseSpecificScene();
    EXPECT_EQ(res, WSError::WS_ERROR_NULLPTR);
}

/**
 * @tc.name: SetSubWindowSourceFunc
 * @tc.desc: test SetSubWindowSourceFunc
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetSubWindowSourceFunc, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->SetSubWindowSourceFunc(nullptr);
    EXPECT_EQ(nullptr, sceneSession->subWindowSourceFunc_);
    NotifySetSubWindowSourceFunc func = [](SubWindowSource source) {};
    sceneSession->SetSubWindowSourceFunc(std::move(func));
    EXPECT_NE(nullptr, sceneSession->subWindowSourceFunc_);
}

/**
 * @tc.name: SetSubWindowSource
 * @tc.desc: test SetSubWindowSource
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetSubWindowSource, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    auto res = sceneSession->SetSubWindowSource(SubWindowSource::SUB_WINDOW_SOURCE_ARKUI);
    EXPECT_EQ(WSError::WS_ERROR_INVALID_WINDOW, res);
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sceneSession->property_ = property;
    // test set SubWindowSource::SUB_WINDOW_SOURCE_UNKNOWN
    sceneSession->subWindowSource_ = SubWindowSource::SUB_WINDOW_SOURCE_UNKNOWN;
    sceneSession->SetSubWindowSource(SubWindowSource::SUB_WINDOW_SOURCE_ARKUI);
    EXPECT_TRUE(sceneSession->subWindowSource_ == SubWindowSource::SUB_WINDOW_SOURCE_ARKUI);
}

/**
 * @tc.name: AnimateTo01
 * @tc.desc: test AnimateTo
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, AnimateTo01, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    WindowAnimationProperty animationProperty;
    animationProperty.targetScale = 1.5f;
    WindowAnimationOption animationOption;
    animationOption.curve = WindowAnimationCurve::INTERPOLATION_SPRING;
    animationOption.duration = 500;

    float resultScale = 0;
    WindowAnimationCurve curve = WindowAnimationCurve::LINEAR;
    auto callback = [&resultScale, &curve](const WindowAnimationProperty& animationProperty,
        const WindowAnimationOption& animationOption) {
        resultScale = animationProperty.targetScale;
        curve = animationOption.curve;
    };
    sceneSession->AnimateTo(animationProperty, animationOption);
    usleep(SLEEP_TIME);
    ASSERT_EQ(resultScale, 0);

    sceneSession->RegisterAnimateToCallback(callback);
    usleep(SLEEP_TIME);
    sceneSession->AnimateTo(animationProperty, animationOption);
    usleep(SLEEP_TIME);
    ASSERT_EQ(resultScale, animationProperty.targetScale);
    ASSERT_EQ(curve, WindowAnimationCurve::INTERPOLATION_SPRING);
}

/**
 * @tc.name: RegisterUpdateAppUseControlCallback
 * @tc.desc: RegisterUpdateAppUseControlCallback
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, RegisterUpdateAppUseControlCallback, Function | SmallTest | Level3)
{
    ControlInfo controlInfo = {
        .isNeedControl = true,
        .isControlRecentOnly = true
    };
    SessionInfo info;
    info.bundleName_ = "app";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto callback = [](ControlAppType type, bool isNeedControl, bool isControlRecentOnly) {};
    sceneSession->RegisterUpdateAppUseControlCallback(callback);
 
    std::unordered_map<std::string, std::unordered_map<ControlAppType, ControlInfo>> allAppUseMap;
    sceneSession->SetGetAllAppUseControlMapFunc([&allAppUseMap]() ->
        std::unordered_map<std::string, std::unordered_map<ControlAppType, ControlInfo>>& {return allAppUseMap;});
    sceneSession->RegisterUpdateAppUseControlCallback(callback);

    std::string key = "app#0";
    allAppUseMap[key][ControlAppType::APP_LOCK] = controlInfo;
    sceneSession->RegisterUpdateAppUseControlCallback(callback);
    ASSERT_NE(nullptr, sceneSession->onUpdateAppUseControlFunc_);
}

/**
 * @tc.name: RegisterUpdateAppUseControlCallbackHasPrivacyModeControl
 * @tc.desc: RegisterUpdateAppUseControlCallbackHasPrivacyModeControl
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, RegisterUpdateAppUseControlCallbackHasPrivacyModeControl, Function | SmallTest | Level3)
{
    SessionInfo info;
    info.bundleName_ = "app";
    info.hasPrivacyModeControl = true;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto callback = [](ControlAppType type, bool isNeedControl, bool isControlRecentOnly) {};
    sceneSession->RegisterUpdateAppUseControlCallback(callback);
    usleep(SLEEP_TIME);
    EXPECT_TRUE(sceneSession->appUseControlMap_[ControlAppType::PRIVACY_WINDOW].isNeedControl);
}

/**
 * @tc.name: SetFrameRectForPartialZoomIn
 * @tc.desc: SetFrameRectForPartialZoomIn
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetFrameRectForPartialZoomIn, Function | SmallTest | Level3)
{
    SessionInfo info;
    info.bundleName_ = "SetFrameRectForPartialZoomIn";
    info.abilityName_ = "SetFrameRectForPartialZoomIn";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    Rect frameRect = { 10, 10, 10, 10 };  // 10 is valid frame rect param
    MockAccesstokenKit::MockIsSACalling(true);
    EXPECT_EQ(sceneSession->SetFrameRectForPartialZoomIn(frameRect), WSError::WS_OK);

    MockAccesstokenKit::MockIsSACalling(false);
    EXPECT_EQ(sceneSession->SetFrameRectForPartialZoomIn(frameRect), WSError::WS_ERROR_INVALID_PERMISSION);
}

/**
 * @tc.name: SetFrameRectForPartialZoomInInner
 * @tc.desc: SetFrameRectForPartialZoomInInner
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetFrameRectForPartialZoomInInner, Function | SmallTest | Level3)
{
    SessionInfo info;
    info.bundleName_ = "SetFrameRectForPartialZoomInInner";
    info.abilityName_ = "SetFrameRectForPartialZoomInInner";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(sceneSession->mainHandler_, nullptr);
    EXPECT_EQ(sceneSession->GetSurfaceNode(), nullptr);

    Rect frameRect = { 10, 10, 10, 10 };  // 10 is valid frame rect param
    WSError ret = sceneSession->SetFrameRectForPartialZoomInInner(frameRect);
    EXPECT_EQ(ret, WSError::WS_OK);

    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    EXPECT_NE(surfaceNode, nullptr);
    sceneSession->surfaceNode_ = surfaceNode;
    ret = sceneSession->SetFrameRectForPartialZoomInInner(frameRect);
    EXPECT_EQ(ret, WSError::WS_OK);

    sceneSession->mainHandler_ = nullptr;
    ret = sceneSession->SetFrameRectForPartialZoomInInner(frameRect);
    EXPECT_EQ(ret, WSError::WS_ERROR_INVALID_WINDOW);
}

/**
 * @tc.name: SendPointerEventForHover
 * @tc.desc: SendPointerEventForHover
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SendPointerEventForHover, Function | SmallTest | Level3)
{
    SessionInfo info;
    info.bundleName_ = "SendPointerEventForHover";
    info.abilityName_ = "SendPointerEventForHover";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    WSError ret = sceneSession->SendPointerEventForHover(pointerEvent);
    EXPECT_EQ(ret, WSError::WS_ERROR_INVALID_SESSION);

    sceneSession->state_ = SessionState::STATE_FOREGROUND;
    ret = sceneSession->SendPointerEventForHover(pointerEvent);
    EXPECT_EQ(ret, WSError::WS_OK);
}

/**
 * @tc.name: TestUpdateGlobalDisplayRectFromClient
 * @tc.desc: Verify UpdateGlobalDisplayRectFromClient updates rect asynchronously when necessary.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, TestUpdateGlobalDisplayRectFromClient, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);

    // Case 1: Same rect, should early return and skip update
    {
        WSRect rect = session->GetGlobalDisplayRect();
        auto result = session->UpdateGlobalDisplayRectFromClient(rect, SizeChangeReason::MOVE);
        EXPECT_EQ(result, WSError::WS_OK);
    }

    // Case 2: Different rect, update should be posted and processed
    {
        WSRect rect = session->GetGlobalDisplayRect();
        WSRect newRect = { rect.posX_ + 10, rect.posY_ + 20, rect.width_, rect.height_ };
        auto result = session->UpdateGlobalDisplayRectFromClient(newRect, SizeChangeReason::MOVE);
        EXPECT_EQ(result, WSError::WS_OK);
    }
}

/**
 * @tc.name: PatchAINavigationBarArea
 * @tc.desc: PatchAINavigationBarArea
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, PatchAINavigationBarArea, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    AvoidArea avoidArea;
    AvoidArea avoidAreaEmpty;
    Rect rect = { 600, 2710, 500, 10 };
    session->PatchAINavigationBarArea(avoidArea);
    EXPECT_EQ(avoidArea, avoidAreaEmpty);
    avoidArea.topRect_ = { 600, 2710, 500, 10 };
    session->PatchAINavigationBarArea(avoidArea);
    EXPECT_EQ(avoidArea.bottomRect_, rect);
    avoidArea.topRect_ = { 0, 0, 0, 0 };
    avoidArea.leftRect_ = { 600, 2710, 500, 10 };
    session->PatchAINavigationBarArea(avoidArea);
    EXPECT_EQ(avoidArea.bottomRect_, rect);
    avoidArea.leftRect_ = { 0, 0, 0, 0 };
    avoidArea.rightRect_ = { 600, 2710, 500, 10 };
    session->PatchAINavigationBarArea(avoidArea);
    EXPECT_EQ(avoidArea.bottomRect_, rect);
}

/**
 * @tc.name: SetWindowTransitionAnimation
 * @tc.desc: SetWindowTransitionAnimation
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetWindowTransitionAnimation, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    WindowTransitionType transitionType = WindowTransitionType::DESTROY;
    TransitionAnimation animation;
    session->GetSessionProperty()->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    session->systemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    auto ret = session->SetWindowTransitionAnimation(transitionType, animation);
    ASSERT_EQ(ret, WSError::WS_ERROR_DEVICE_NOT_SUPPORT);

    session->GetSessionProperty()->SetIsPcAppInPad(true);
    ret = session->SetWindowTransitionAnimation(transitionType, animation);
    ASSERT_EQ(ret, WSError::WS_OK);
    session->GetSessionProperty()->SetIsPcAppInPad(false);
    ret = session->SetWindowTransitionAnimation(transitionType, animation);
    ASSERT_EQ(ret, WSError::WS_ERROR_DEVICE_NOT_SUPPORT);

    session->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    ret = session->SetWindowTransitionAnimation(transitionType, animation);
    ASSERT_EQ(ret, WSError::WS_OK);

    session->systemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    session->systemConfig_.freeMultiWindowEnable_ = false;
    session->systemConfig_.freeMultiWindowSupport_ = false;
    ret = session->SetWindowTransitionAnimation(transitionType, animation);
    ASSERT_EQ(ret, WSError::WS_ERROR_DEVICE_NOT_SUPPORT);

    session->systemConfig_.freeMultiWindowEnable_ = true;
    session->systemConfig_.freeMultiWindowSupport_ = true;
    ret = session->SetWindowTransitionAnimation(transitionType, animation);
    ASSERT_EQ(ret, WSError::WS_OK);

    session->GetSessionProperty()->SetWindowType(WindowType::WINDOW_TYPE_FLOAT);
    ret = session->SetWindowTransitionAnimation(transitionType, animation);
    ASSERT_EQ(ret, WSError::WS_ERROR_INVALID_CALLING);
}

/**
 * @tc.name: SetSceneAnimationConfig01
 * @tc.desc: SetSceneAnimationConfig01
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetSceneAnimationConfig01, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetSceneAnimationConfig01";
    info.bundleName_ = "SetSceneAnimationConfig01";
    sptr<SceneSession> sceneSession = sptr<MainSession>::MakeSptr(info, nullptr);
 
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowType(WindowType::WINDOW_TYPE_GLOBAL_SEARCH);
    sceneSession->SetSessionProperty(property);
    SceneAnimationConfig animationConfig;
    animationConfig.animationDelay_ = 0;
    animationConfig.animationDuration_ = 300;
    animationConfig.animationCurve_ = WindowAnimationCurve::LINEAR;
    animationConfig.animationParam_ = {0.0f, 0.0f, 0.0f, 0.0f};
    auto result = sceneSession->SetSceneAnimationConfig(animationConfig);
    EXPECT_EQ(result, WSError::WS_OK);
}

/**
 * @tc.name: SetSupportEnterWaterfallMode
 * @tc.desc: SetSupportEnterWaterfallMode
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetSupportEnterWaterfallMode, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    session->sessionStage_ = sptr<SessionStageMocker>::MakeSptr();
    session->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    session->GetSessionProperty()->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    session->SetSupportEnterWaterfallMode(true);

    session->GetSessionProperty()->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    session->SetSupportEnterWaterfallMode(true);
    EXPECT_TRUE(session->sessionStage_ != nullptr);
}

/**
 * @tc.name: SetSecurityLayerWhenEnterForeground
 * @tc.desc: SetSecurityLayerWhenEnterForeground function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetSecurityLayerWhenEnterForeground, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetSecurityLayerWhenEnterForeground";
    info.bundleName_ = "SetSecurityLayerWhenEnterForeground";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_EQ(nullptr, session->GetLeashWinShadowSurfaceNode());
    session->SetSecurityLayerWhenEnterForeground();

    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    EXPECT_NE(nullptr, surfaceNode);
    session->SetLeashWinSurfaceNode(surfaceNode);
    EXPECT_NE(nullptr, session->GetLeashWinShadowSurfaceNode());
    session->SetSecurityLayerWhenEnterForeground();
}

/**
 * @tc.name: TestSetContentAspectRatio
 * @tc.desc: Verify SetContentAspectRatio covers all branches
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, TestSetContentAspectRatio, TestSize.Level1)
{
    SessionInfo info;
    auto session = sptr<SceneSession>::MakeSptr(info, nullptr);

    // Case 1: sessionProperty is null
    session->property_ = nullptr;
    auto result = session->SetContentAspectRatio(1.5f, true, true);
    EXPECT_EQ(result, WSError::WS_ERROR_NULLPTR);

    // Case 2: aspect ratio is invalid
    session->property_ = sptr<WindowSessionProperty>::MakeSptr();
    WindowLimits limits(400, 200, 200, 100, FLT_MAX, 0.0f);
    session->property_->SetWindowLimits(limits);
    result = session->SetContentAspectRatio(0.5f, true, true);
    EXPECT_EQ(result, WSError::WS_ERROR_INVALID_PARAM);

    // Case 3: aspect ratio is valid, isPersistent and needUpdateRect are false
    result = session->SetContentAspectRatio(2.0f, false, false);
    EXPECT_EQ(result, WSError::WS_OK);

    // Case 4: aspect ratio is valid, isPersistent and needUpdateRect are true
    result = session->SetContentAspectRatio(2.0f, true, true);
    EXPECT_EQ(result, WSError::WS_OK);
}

/**
 * @tc.name: TestGetWindowDecoration
 * @tc.desc: Verify GetWindowDecoration covers all branches
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, TestGetWindowDecoration, TestSize.Level1)
{
    SessionInfo info;
    auto session = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto prop = session->GetSessionProperty();

    WindowDecoration emptyDecor{0, 0, 0, 0};

    // Case 1: Not visible
    session->SetDecorVisible(false);
    auto decor = session->GetWindowDecoration();
    EXPECT_EQ(decor, emptyDecor);

    // Case 2: Not enabled
    session->SetDecorVisible(true);
    session->systemConfig_.isSystemDecorEnable_ = false;
    decor = session->GetWindowDecoration();
    EXPECT_EQ(decor, emptyDecor);

    prop->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    prop->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    session->systemConfig_.decorWindowModeSupportType_ = WindowModeSupport::WINDOW_MODE_SUPPORT_ALL;
    session->systemConfig_.isSystemDecorEnable_ = true;

    // Case 3: display is null
    prop->SetDisplayId(DISPLAY_ID_INVALID);
    decor = session->GetWindowDecoration();
    EXPECT_EQ(decor, emptyDecor);
}

/**
 * @tc.name: TestRunAfterNVsyncsOnce
 * @tc.desc: Verify RunAfterNVsyncs executes callback after 1 vsync
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, TestRunAfterNVsyncsOnce, TestSize.Level1)
{
    SessionInfo info;
    auto session = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto mockVsyncStation = std::make_shared<MockVsyncStation>();
    session->SetVsyncStation(mockVsyncStation);

    bool taskExecuted = false;

    EXPECT_CALL(*mockVsyncStation, RequestVsync(_))
        .Times(1)
        .WillOnce(Invoke([&](const std::shared_ptr<VsyncCallback>& cb) {
            ASSERT_NE(cb, nullptr);
            cb->onCallback(0, 0);
        }));

    session->RunAfterNVsyncs(1, [&](int64_t, int64_t) {
        taskExecuted = true;
    });

    EXPECT_TRUE(taskExecuted);
}

/**
 * @tc.name: TestRunAfterNVsyncsThreeTimes
 * @tc.desc: Verify RunAfterNVsyncs executes callback after 3 vsyncs
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, TestRunAfterNVsyncsThreeTimes, TestSize.Level1)
{
    SessionInfo info;
    auto session = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto mockVsyncStation = std::make_shared<MockVsyncStation>();
    session->SetVsyncStation(mockVsyncStation);

    bool taskExecuted = false;
    int vsyncTimes = 0;

    EXPECT_CALL(*mockVsyncStation, RequestVsync(_))
        .Times(3)
        .WillRepeatedly(Invoke([&](const std::shared_ptr<VsyncCallback>& cb) {
            ASSERT_NE(cb, nullptr);
            if (++vsyncTimes <= 3) {
                cb->onCallback(0, 0);
            }
        }));

    session->RunAfterNVsyncs(3, [&](int64_t, int64_t) {
        taskExecuted = true;
    });

    EXPECT_EQ(vsyncTimes, 3);
    EXPECT_TRUE(taskExecuted);
}

/**
 * @tc.name: TestRunAfterNVsyncsWithNullVsyncStation
 * @tc.desc: Verify RunAfterNVsyncs does nothing when VsyncStation is null
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, TestRunAfterNVsyncsWithNullVsyncStation, TestSize.Level1)
{
    SessionInfo info;
    auto session = sptr<SceneSession>::MakeSptr(info, nullptr);

    bool taskExecuted = false;

    session->SetVsyncStation(nullptr);
    session->RunAfterNVsyncs(1, [&](int64_t, int64_t) {
        taskExecuted = true;
    });

    EXPECT_FALSE(taskExecuted);
}

/**
 * @tc.name: TestRestoreGravityWhenDragEndNormal
 * @tc.desc: Verify RestoreGravityWhenDragEnd triggers RestoreToPreDragGravity after delayed vsyncs
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, TestRestoreGravityWhenDragEndNormal, TestSize.Level1)
{
    SessionInfo info;
    auto session = sptr<SceneSession>::MakeSptr(info, nullptr);
    // Force PostTask to execute immediately
    session->handler_ = nullptr;

    auto moveDragController = sptr<MoveDragController>::MakeSptr(wptr(session));
    moveDragController->preDragGravity_ = Gravity::BOTTOM_RIGHT;
    session->moveDragController_ = moveDragController;

    struct RSSurfaceNodeConfig config;
    auto surfaceNode = RSSurfaceNode::Create(config);
    session->surfaceNode_ = surfaceNode;

    auto mockVsyncStation = std::make_shared<MockVsyncStation>();
    EXPECT_CALL(*mockVsyncStation, RequestVsync(_))
        .WillRepeatedly(Invoke([&](const std::shared_ptr<VsyncCallback>& cb) {
            ASSERT_NE(cb, nullptr);
            cb->onCallback(0, 0);
        }));
    session->SetVsyncStation(mockVsyncStation);

    session->RestoreGravityWhenDragEnd();

    Gravity gravity = surfaceNode->GetStagingProperties().GetFrameGravity();
    EXPECT_EQ(gravity, Gravity::BOTTOM_RIGHT);
    EXPECT_EQ(moveDragController->preDragGravity_, std::nullopt);
}

/**
 * @tc.name: DisableUIFirstIfNeed
 * @tc.desc: DisableUIFirstIfNeed function
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, DisableUIFirstIfNeed, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "DisableUIFirstIfNeed";
    info.bundleName_ = "DisableUIFirstIfNeed";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_EQ(false, session->isUIFirstEnabled_);
    EXPECT_EQ(nullptr, session->GetLeashWinShadowSurfaceNode());
    session->DisableUIFirstIfNeed();
    EXPECT_EQ(false, session->isUIFirstEnabled_);

    session->isUIFirstEnabled_ = true;
    EXPECT_EQ(true, session->isUIFirstEnabled_);
    EXPECT_EQ(nullptr, session->GetLeashWinShadowSurfaceNode());
    session->DisableUIFirstIfNeed();
    EXPECT_EQ(true, session->isUIFirstEnabled_);

    session->isUIFirstEnabled_ = true;
    EXPECT_EQ(true, session->isUIFirstEnabled_);
    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    EXPECT_NE(nullptr, surfaceNode);
    session->SetLeashWinSurfaceNode(surfaceNode);
    EXPECT_NE(nullptr, session->GetLeashWinShadowSurfaceNode());
    session->DisableUIFirstIfNeed();
    EXPECT_EQ(false, session->isUIFirstEnabled_);
}

/*
 * @tc.name: RegisterSnapshotSkipChangeCallback
 * @tc.desc: RegisterSnapshotSkipChangeCallback
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, RegisterSnapshotSkipChangeCallback, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "RegisterSnapshotSkipChangeCallback";
    info.bundleName_ = "RegisterSnapshotSkipChangeCallback";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->onSnapshotSkipChangeFunc_ = nullptr;
    sceneSession->RegisterSnapshotSkipChangeCallback(nullptr);
    EXPECT_EQ(sceneSession->onSnapshotSkipChangeFunc_, nullptr);
    NotifySnapshotSkipChangeFunc func = [](bool isSkip) {};
    sceneSession->RegisterSnapshotSkipChangeCallback(std::move(func));
    EXPECT_NE(sceneSession->onSnapshotSkipChangeFunc_, nullptr);
}
 
/**
 * @tc.name: HandleActionUpdateSnapshotSkip
 * @tc.desc: HandleActionUpdateSnapshotSkip
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, HandleActionUpdateSnapshotSkip, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(nullptr, sceneSession);
    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    sceneSession->shadowSurfaceNode_ = surfaceNode;
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetSnapshotSkip(false);
    WSPropertyChangeAction action = WSPropertyChangeAction::ACTION_UPDATE_SNAPSHOT_SKIP;
    WMError ret = sceneSession->HandleActionUpdateSnapshotSkip(property, action);
    EXPECT_EQ(ret, WMError::WM_OK);
 
    NotifySnapshotSkipChangeFunc func = [](bool isSkip) {};
    sceneSession->RegisterSnapshotSkipChangeCallback(std::move(func));
    ret = sceneSession->HandleActionUpdateSnapshotSkip(property, action);
    EXPECT_EQ(ret, WMError::WM_OK);
}

/**
 * @tc.name: NotifyRemovePrelaunchStartingWindow
 * @tc.desc: NotifyRemovePrelaunchStartingWindow test
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyRemovePrelaunchStartingWindow, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_NE(nullptr, sceneSession);
    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    WMError ret = sceneSession->NotifyRemovePrelaunchStartingWindow();
    EXPECT_EQ(ret, WMError::WM_OK);
}

/**
 * @tc.name: GetMoveRectForWindowDrag_Test
 * @tc.desc: GetMoveRectForWindowDrag_Test
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, GetMoveRectForWindowDrag, TestSize.Level0)
{
    SessionInfo info;
    // Case 1: sessionProperty is null
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    session->property_ = nullptr;
    WSRect rect1 = session->GetMoveRectForWindowDrag();
    EXPECT_EQ(rect1, session->GetGlobalOrWinRect());

    // Case 2: Window type is WINDOW_TYPE_INPUT_METHOD_FLOAT and keyboardPanelSession_ is not null
    session->property_ = sptr<WindowSessionProperty>::MakeSptr();
    session->property_->SetWindowType(WindowType::WINDOW_TYPE_INPUT_METHOD_FLOAT);
    session->keyboardPanelSession_ = sptr<SceneSession>::MakeSptr(info, nullptr);
    WSRect rect2 = session->GetMoveRectForWindowDrag();
    EXPECT_EQ(rect2, session->keyboardPanelSession_->GetSessionRect());

    // Case 3: Window type is WINDOW_TYPE_INPUT_METHOD_FLOAT and keyboardPanelSession_ is null
    session->keyboardPanelSession_ = nullptr;
    WSRect rect3 = session->GetMoveRectForWindowDrag();
    EXPECT_EQ(rect3, session->GetGlobalOrWinRect());

    // Case 4: Window type is not WINDOW_TYPE_INPUT_METHOD_FLOAT
    session->property_->SetWindowType(WindowType::WINDOW_TYPE_FLOAT);
    WSRect rect4 = session->GetMoveRectForWindowDrag();
    EXPECT_EQ(rect4, session->GetGlobalOrWinRect());
}

/**
 * @tc.name: TestIsCrossDisplayDragSupported
 * @tc.desc: Verify IsCrossDisplayDragSupported with different window types.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, TestIsCrossDisplayDragSupported, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);

    // Case 1: ANCO windows are not supported
    session->SetCollaboratorType(static_cast<int32_t>(CollaboratorType::RESERVE_TYPE));
    EXPECT_FALSE(session->IsCrossDisplayDragSupported());
    session->SetCollaboratorType(static_cast<int32_t>(CollaboratorType::DEFAULT_TYPE));

    // Case 2: Normal system windows are not supported
    session->GetSessionProperty()->SetWindowType(WindowType::SYSTEM_WINDOW_BASE);
    EXPECT_FALSE(session->IsCrossDisplayDragSupported());

    // Case 3: WINDOW_TYPE_FLOAT windows are supported
    session->GetSessionProperty()->SetWindowType(WindowType::WINDOW_TYPE_FLOAT);
    EXPECT_TRUE(session->IsCrossDisplayDragSupported());

    // Case 4: WINDOW_TYPE_SCREENSHOT windows are supported
    session->GetSessionProperty()->SetWindowType(WindowType::WINDOW_TYPE_SCREENSHOT);
    EXPECT_TRUE(session->IsCrossDisplayDragSupported());

    // Case 5: Input Windows are supported
    session->GetSessionProperty()->SetWindowType(WindowType::WINDOW_TYPE_INPUT_METHOD_FLOAT);
    EXPECT_TRUE(session->IsCrossDisplayDragSupported());
}

/**
 * @tc.name: TestRequestMoveResampleOnNextVsyncNotStartMove
 * @tc.desc: Skip resample when drag not started
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, TestRequestMoveResampleOnNextVsyncNotStartMove, TestSize.Level1)
{
    SessionInfo info;
    auto session = sptr<SceneSessionMocker>::MakeSptr(info, nullptr);

    session->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(session));

    // Simulate move not started
    session->moveDragController_->isStartMove_ = false;

    auto mockVsyncStation = std::make_shared<MockVsyncStation>();
    session->SetVsyncStation(mockVsyncStation);

    // Force PostTask to execute immediately
    session->handler_ = nullptr;

    EXPECT_CALL(*mockVsyncStation, RequestVsync(_))
        .WillRepeatedly(Invoke([&](const std::shared_ptr<VsyncCallback>& cb) {
            ASSERT_NE(cb, nullptr);
            cb->onCallback(0, 0);
        }));

    EXPECT_CALL(*session, SetSurfaceBounds(_, _, _)).Times(0);

    session->RequestMoveResampleOnNextVsync();
}

/**
 * @tc.name: TestRequestMoveResampleOnNextVsyncResampleInactive
 * @tc.desc: Skip resample when move resample is inactive
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, TestRequestMoveResampleOnNextVsyncResampleInactive, TestSize.Level1)
{
    SessionInfo info;
    auto session = sptr<SceneSessionMocker>::MakeSptr(info, nullptr);

    session->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(session));

    // Simulate move started but resample inactive
    session->moveDragController_->isStartMove_ = true;
    session->moveDragController_->moveDragProperty_.isMoveResampleActive_ = false;

    auto mockVsyncStation = std::make_shared<MockVsyncStation>();
    session->SetVsyncStation(mockVsyncStation);
    session->handler_ = nullptr;

    EXPECT_CALL(*mockVsyncStation, RequestVsync(_))
        .WillRepeatedly(Invoke([&](const std::shared_ptr<VsyncCallback>& cb) {
            ASSERT_NE(cb, nullptr);
            cb->onCallback(0, 0);
        }));

    EXPECT_CALL(*session, SetSurfaceBounds(_, _, _)).Times(0);

    session->RequestMoveResampleOnNextVsync();
}

/**
 * @tc.name: TestRequestMoveResampleOnNextVsyncResampleActive
 * @tc.desc: Resample updates target rect and schedules next vsync
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, TestRequestMoveResampleOnNextVsyncResampleActive, TestSize.Level1)
{
    SessionInfo info;
    auto session = sptr<SceneSessionMocker>::MakeSptr(info, nullptr);

    session->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(session));
    session->moveDragController_->isStartMove_ = true;
    session->moveDragController_->moveDragProperty_.isMoveResampleActive_ = true;
    session->moveDragController_->moveDragProperty_.isResampleFpsRangeChecked_ = true;

    auto mockVsyncStation = std::make_shared<MockVsyncStation>();
    session->SetVsyncStation(mockVsyncStation);
    session->handler_ = nullptr;

    int vsyncCount = 0;
    EXPECT_CALL(*mockVsyncStation, RequestVsync(_))
        .WillRepeatedly(Invoke([&](const std::shared_ptr<VsyncCallback>& cb) {
            ASSERT_NE(cb, nullptr);
            if (++vsyncCount <= 2) {
                cb->onCallback(0, 0);
            }
        }));

    EXPECT_CALL(*session, SetSurfaceBounds(_, true, true)).Times(AtLeast(1));

    session->RequestMoveResampleOnNextVsync();

    EXPECT_GE(vsyncCount, 2);
}

/**
 * @tc.name: TestGetVSyncPeriod
 * @tc.desc: Return no period without a station and forward the station period when available
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, TestGetVSyncPeriod, TestSize.Level1)
{
    SessionInfo info;
    auto session = sptr<SceneSession>::MakeSptr(info, nullptr);
    EXPECT_EQ(session->GetVSyncPeriod(), 0);

    auto mockVsyncStation = std::make_shared<MockVsyncStation>();
    session->SetVsyncStation(mockVsyncStation);
    EXPECT_CALL(*mockVsyncStation, GetVSyncPeriod()).WillOnce(Return(16000000));
    EXPECT_EQ(session->GetVSyncPeriod(), 16000000);
}

/**
 * @tc.name: TestRequestMoveResampleOnNextVsyncSecondaryPhase
 * @tc.desc: Perform the immediate and secondary-phase samples within one vsync period
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, TestRequestMoveResampleOnNextVsyncSecondaryPhase, TestSize.Level1)
{
    SessionInfo info;
    auto session = sptr<SceneSessionMocker>::MakeSptr(info, nullptr);
    session->moveDragController_ = sptr<MoveDragController>::MakeSptr(wptr(session));
    session->moveDragController_->isStartMove_ = true;
    session->moveDragController_->moveDragProperty_.isMoveResampleActive_ = true;
    session->moveDragController_->moveDragProperty_.isResampleFpsRangeChecked_ = true;
    session->moveDragController_->moveResampleConfig_.secondaryPhaseEnable = true;
    session->moveDragController_->moveResampleConfig_.secondaryPhaseLeadTimeMs = 1;

    auto mockVsyncStation = std::make_shared<MockVsyncStation>();
    session->SetVsyncStation(mockVsyncStation);
    session->handler_ = nullptr;

    int vsyncCount = 0;
    EXPECT_CALL(*mockVsyncStation, RequestVsync(_))
        .WillRepeatedly(Invoke([&](const std::shared_ptr<VsyncCallback>& cb) {
            ASSERT_NE(cb, nullptr);
            if (++vsyncCount == 1) {
                cb->onCallback(1000000, 0);
            }
        }));
    EXPECT_CALL(*mockVsyncStation, GetVSyncPeriod()).WillOnce(Return(16000000));
    EXPECT_CALL(*session, SetSurfaceBounds(_, true, true)).Times(2);

    session->RequestMoveResampleOnNextVsync();

    EXPECT_EQ(vsyncCount, 2);
}

/**
 * @tc.name: AddSidebarBlur1
 * @tc.desc: AddSidebarBlur
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, AddSidebarBlur1, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    g_errlog.clear();
    LOG_SetCallback(ScreenSessionLogCallback);
    session->AddSidebarBlur();
    EXPECT_TRUE(g_errlog.find("sessionStage is null") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: AddSidebarBlur2
 * @tc.desc: AddSidebarBlur
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, AddSidebarBlur2, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto sessionStageMocker = sptr<SessionStageMocker>::MakeSptr();
    session->sessionStage_ = sessionStageMocker;
    EXPECT_CALL(*sessionStageMocker, AddSidebarBlur()).Times(1);
    session->AddSidebarBlur();
}

/**
 * @tc.name: SetSidebarBlur1
 * @tc.desc: SetSidebarBlur
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetSidebarBlur1, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    g_errlog.clear();
    LOG_SetCallback(ScreenSessionLogCallback);
    session->SetSidebarBlur(false, false);
    EXPECT_TRUE(g_errlog.find("sessionStage is null") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetSidebarBlur2
 * @tc.desc: SetSidebarBlur
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetSidebarBlur2, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto sessionStageMocker = sptr<SessionStageMocker>::MakeSptr();
    session->sessionStage_ = sessionStageMocker;
    // Default SceneSession property has WINDOW_MODE_FULLSCREEN; set non-fullscreen
    // to test the DEFAULT_FLOAT / INITIAL branches (fullscreen branches covered by
    // SetSidebarBlur3 and SetSidebarBlur4).
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    session->property_ = property;

    EXPECT_CALL(*sessionStageMocker, SetSidebarBlurStyleWithType(SidebarBlurType::NONE)).Times(2);
    session->SetSidebarBlur(false, false);
    session->SetSidebarBlur(false, true);
    EXPECT_CALL(*sessionStageMocker, SetSidebarBlurStyleWithType(SidebarBlurType::INITIAL)).Times(1);
    session->SetSidebarBlur(true, false);
    EXPECT_CALL(*sessionStageMocker, SetSidebarBlurStyleWithType(SidebarBlurType::DEFAULT_FLOAT)).Times(1);
    session->SetSidebarBlur(true, true);
}

/**
 * @tc.name: SetSidebarBlur3
 * @tc.desc: SetSidebarBlur with fullscreen + needAnimation -> DEFAULT_MAXIMIZE
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetSidebarBlur3, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto sessionStageMocker = sptr<SessionStageMocker>::MakeSptr();
    session->sessionStage_ = sessionStageMocker;
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    session->property_ = property;

    EXPECT_CALL(*sessionStageMocker, SetSidebarBlurStyleWithType(SidebarBlurType::DEFAULT_MAXIMIZE)).Times(1);
    session->SetSidebarBlur(true, true);
}

/**
 * @tc.name: SetSidebarBlur4
 * @tc.desc: SetSidebarBlur with fullscreen + no animation -> DEFAULT_MAXIMIZE_NOANIMATE
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetSidebarBlur4, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto sessionStageMocker = sptr<SessionStageMocker>::MakeSptr();
    session->sessionStage_ = sessionStageMocker;
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    session->property_ = property;

    EXPECT_CALL(*sessionStageMocker, SetSidebarBlurStyleWithType(SidebarBlurType::DEFAULT_MAXIMIZE_NOANIMATE))
        .Times(1);
    session->SetSidebarBlur(true, false);
}

/**
 * @tc.name: SetSidebarBlur5
 * @tc.desc: SetSidebarBlur with fullscreen + not default -> NONE
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetSidebarBlur5, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto sessionStageMocker = sptr<SessionStageMocker>::MakeSptr();
    session->sessionStage_ = sessionStageMocker;
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    session->property_ = property;

    EXPECT_CALL(*sessionStageMocker, SetSidebarBlurStyleWithType(SidebarBlurType::NONE)).Times(2);
    session->SetSidebarBlur(false, true);
    session->SetSidebarBlur(false, false);
}

/**
 * @tc.name: SetSidebarBlur6
 * @tc.desc: SetSidebarBlur with non-fullscreen + needAnimation -> DEFAULT_FLOAT
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetSidebarBlur6, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto sessionStageMocker = sptr<SessionStageMocker>::MakeSptr();
    session->sessionStage_ = sessionStageMocker;
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    session->property_ = property;

    EXPECT_CALL(*sessionStageMocker, SetSidebarBlurStyleWithType(SidebarBlurType::DEFAULT_FLOAT)).Times(1);
    session->SetSidebarBlur(true, true);
    EXPECT_CALL(*sessionStageMocker, SetSidebarBlurStyleWithType(SidebarBlurType::INITIAL)).Times(1);
    session->SetSidebarBlur(true, false);
}

/**
 * @tc.name: SetSidebarBlurMaximize1
 * @tc.desc: SetSidebarBlurMaximize
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetSidebarBlurMaximize1, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    g_errlog.clear();
    LOG_SetCallback(ScreenSessionLogCallback);
    session->SetSidebarBlurMaximize(false);
    EXPECT_TRUE(g_errlog.find("sessionStage is null") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetSidebarBlurMaximize2
 * @tc.desc: SetSidebarBlurMaximize
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetSidebarBlurMaximize2, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto sessionStageMocker = sptr<SessionStageMocker>::MakeSptr();
    session->sessionStage_ = sessionStageMocker;
    EXPECT_CALL(*sessionStageMocker, SetSidebarBlurStyleWithType(SidebarBlurType::DEFAULT_FLOAT)).Times(1);
    session->SetSidebarBlurMaximize(false);
    EXPECT_CALL(*sessionStageMocker, SetSidebarBlurStyleWithType(SidebarBlurType::DEFAULT_MAXIMIZE)).Times(1);
    session->SetSidebarBlurMaximize(true);
}

/**
 * @tc.name: NotifyModeSwitchInfo
 * @tc.desc: NotifyModeSwitchInfo
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyModeSwitchInfo, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto sessionStageMocker = sptr<SessionStageMocker>::MakeSptr();
    session->sessionStage_ = sessionStageMocker;
    EXPECT_CALL(*sessionStageMocker, UpdateWindowUIType(session->systemConfig_.windowUIType_)).Times(1);
    session->NotifyModeSwitchInfo();
    session->sessionStage_ = nullptr;
    EXPECT_EQ(session->NotifyModeSwitchInfo(), WSError::WS_ERROR_NULLPTR);
}

/**
 * @tc.name: ClearAllModifiers
 * @tc.desc: ClearAllModifiers
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, ClearAllModifiers, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    g_errlog.clear();
    LOG_SetCallback(ScreenSessionLogCallback);
    session->ClearAllModifiers();
    EXPECT_TRUE(g_errlog.find("surfaceNode_ is null") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: ClearAllModifiers1
 * @tc.desc: ClearAllModifiers
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, ClearAllModifiers1, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    EXPECT_NE(surfaceNode, nullptr);
    session->surfaceNode_ = surfaceNode;
    session->ClearAllModifiers();
    EXPECT_NE(session->surfaceNode_, nullptr);
}

/**
 * @tc.name: UpdatePropertyWhenTriggerMode
 * @tc.desc: UpdatePropertyWhenTriggerMode
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, UpdatePropertyWhenTriggerMode, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto sessionStageMocker = sptr<SessionStageMocker>::MakeSptr();
    session->sessionStage_ = nullptr;
    EXPECT_CALL(*sessionStageMocker, UpdatePropertyWhenTriggerMode(session->property_)).Times(0);
    session->UpdatePropertyWhenTriggerMode();
    session->sessionStage_ = sessionStageMocker;
    EXPECT_CALL(*sessionStageMocker, UpdatePropertyWhenTriggerMode(session->property_)).Times(1);
    session->UpdatePropertyWhenTriggerMode();
}

/**
 * @tc.name: PreWindowPropertyConstructors
 * @tc.desc: Test PreWindowProperty constructors and assignment
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, PreWindowPropertyConstructors, Function | SmallTest | Level1)
{
    PreWindowProperty defaultProp;
    EXPECT_EQ(defaultProp.rotation, 0u);
    EXPECT_EQ(defaultProp.posX, 0);
    EXPECT_EQ(defaultProp.posY, 0);
    EXPECT_EQ(defaultProp.width, 0u);
    EXPECT_EQ(defaultProp.height, 0u);

    PreWindowProperty paramProp(90, 100, 200, 1920, 1080);
    EXPECT_EQ(paramProp.rotation, 90u);
    EXPECT_EQ(paramProp.posX, 100);
    EXPECT_EQ(paramProp.posY, 200);
    EXPECT_EQ(paramProp.width, 1920u);
    EXPECT_EQ(paramProp.height, 1080u);

    PreWindowProperty zeroProp(0, 0, 0, 0, 0);
    EXPECT_EQ(zeroProp.rotation, 0u);
    EXPECT_EQ(zeroProp.posX, 0);
    EXPECT_EQ(zeroProp.posY, 0);
    EXPECT_EQ(zeroProp.width, 0u);
    EXPECT_EQ(zeroProp.height, 0u);

    std::vector<uint32_t> rotations = {0, 90, 180, 270};
    for (uint32_t rotation : rotations) {
        PreWindowProperty rotationProp(rotation, 0, 0, 1920, 1080);
        EXPECT_EQ(rotationProp.rotation, rotation);
        EXPECT_EQ(rotationProp.posX, 0);
        EXPECT_EQ(rotationProp.posY, 0);
        EXPECT_EQ(rotationProp.width, 1920u);
        EXPECT_EQ(rotationProp.height, 1080u);
    }
}

/**
 * @tc.name: PreCalcWindowPropertyBasic
 * @tc.desc: Test PreCalcWindowProperty basic functionality
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, PreCalcWindowPropertyBasic, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);

    PreWindowProperty resultWithoutCallback = session->PreCalcWindowProperty();
    EXPECT_EQ(resultWithoutCallback.rotation, 0u);
    EXPECT_EQ(resultWithoutCallback.width, 0u);
    EXPECT_EQ(resultWithoutCallback.height, 0u);

    bool callbackCalled = false;
    NotifyPreCalcWindowPropertyFunc callback = [&callbackCalled]() {
        callbackCalled = true;
    };

    session->SetPreCalcWindowPropertyCallback(callback);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    PreWindowProperty resultWithCallback = session->PreCalcWindowProperty();
    EXPECT_TRUE(callbackCalled);
}

/**
 * @tc.name: PreCalcWindowPropertyWithValues
 * @tc.desc: Test PreCalcWindowProperty with actual values
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, PreCalcWindowPropertyWithValues, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);

    struct TestCase {
        uint32_t rotation;
        uint32_t width;
        uint32_t height;
    };

    std::vector<TestCase> testCases = {
        {0, 1920, 1080},
        {90, 1080, 1920},
        {180, 3840, 2160},
        {270, 2560, 1440}
    };

    for (const auto& testCase : testCases) {
        NotifyPreCalcWindowPropertyFunc callback = [session, testCase]() {
            PreWindowProperty prop(testCase.rotation, 0, 0, testCase.width, testCase.height);
            session->preWindowPropertyFuture_.SetValue(prop);
        };

        session->SetPreCalcWindowPropertyCallback(callback);
        std::this_thread::sleep_for(std::chrono::milliseconds(50));

        PreWindowProperty result = session->PreCalcWindowProperty();
        EXPECT_EQ(result.rotation, testCase.rotation);
        EXPECT_EQ(result.width, testCase.width);
        EXPECT_EQ(result.height, testCase.height);
    }
}

/**
 * @tc.name: ConfigDockAutoHide
 * @tc.desc: ConfigDockAutoHide test
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, ConfigDockAutoHide, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "ConfigDockAutoHide";
    info.bundleName_ = "ConfigDockAutoHide";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(nullptr, session);

    sptr<SessionStageMocker> mockSessionStage = sptr<SessionStageMocker>::MakeSptr();
    ASSERT_NE(nullptr, mockSessionStage);
    session->sessionStage_ = mockSessionStage;
    std::shared_ptr<AppExecFwk::AbilityInfo> abilityInfo = std::make_shared<AppExecFwk::AbilityInfo>();
    ASSERT_NE(nullptr, abilityInfo);
    session->SetAbilitySessionInfo(abilityInfo);

    session->sessionInfo_.isSystem_ = false;
    session->state_ = SessionState::STATE_FOREGROUND;
    bool isDockAutoHide = true;
    auto ret = session->ConfigDockAutoHide(isDockAutoHide);
    ASSERT_EQ(ret, WSError::WS_OK);
}

/**
 * @tc.name: GetCoordinateScaleFactor01
 * @tc.desc: Test GetCoordinateScaleFactor returns dpiForceScale_ when enabled, 1.0 otherwise
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, GetCoordinateScaleFactor01, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    // disabled by default -> 1.0
    EXPECT_FLOAT_EQ(session->GetCoordinateScaleFactor(), 1.0f);

    session->SetIsDpiForceScale(true);
    session->SetDpiForceScale(1.5f);
    EXPECT_FLOAT_EQ(session->GetCoordinateScaleFactor(), 1.5f);

    session->SetIsDpiForceScale(false);
    EXPECT_FLOAT_EQ(session->GetCoordinateScaleFactor(), 1.0f);
}

/**
 * @tc.name: DpiForceScaleGettersSetters01
 * @tc.desc: Test Set/Get for isDpiForceScale_, dpiForceScale_, windowStartDensity_
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, DpiForceScaleGettersSetters01, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    // defaults
    EXPECT_FALSE(session->GetIsDpiForceScale());
    EXPECT_FLOAT_EQ(session->GetDpiForceScale(), 1.0f);
    EXPECT_FLOAT_EQ(session->GetWindowStartDensity(), 0.0f);

    session->SetIsDpiForceScale(true);
    session->SetDpiForceScale(2.25f);
    session->SetWindowStartDensity(3.5f);
    EXPECT_TRUE(session->GetIsDpiForceScale());
    EXPECT_FLOAT_EQ(session->GetDpiForceScale(), 2.25f);
    EXPECT_FLOAT_EQ(session->GetWindowStartDensity(), 3.5f);
}

/**
 * @tc.name: GetScreenDensityById01
 * @tc.desc: Test GetScreenDensityById returns 0.0 when display not found
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, GetScreenDensityById01, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    // invalid display id -> nullptr display -> returns 0.0
    float density = session->GetScreenDensityById(static_cast<DisplayId>(999999));
    EXPECT_FLOAT_EQ(density, 0.0f);
}

/**
 * @tc.name: NotifyDpiForceScaleToClient01
 * @tc.desc: Test NotifyDpiForceScaleToClient no-op when sessionStage_ is nullptr
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyDpiForceScaleToClient01, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    session->sessionStage_ = nullptr;
    session->SetDpiForceScale(1.5f);
    session->SetIsDpiForceScale(true);
    session->SetWindowStartDensity(2.0f);
    // no crash, no-op
    session->NotifyDpiForceScaleToClient();
    SUCCEED();
}

/**
 * @tc.name: NotifyDpiForceScaleToClient02
 * @tc.desc: Test NotifyDpiForceScaleToClient invokes sessionStage_ when set
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyDpiForceScaleToClient02, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto sessionStageMocker = sptr<SessionStageMocker>::MakeSptr();
    session->sessionStage_ = sessionStageMocker;
    session->SetDpiForceScale(1.5f);
    session->SetIsDpiForceScale(true);
    session->SetWindowStartDensity(2.0f);
    EXPECT_CALL(*sessionStageMocker, UpdateDpiForceScaleChange(1.5f, true, 2.0f)).Times(1);
    session->NotifyDpiForceScaleToClient();
}

/**
 * @tc.name: NotifyDpiForceScaleToClient03
 * @tc.desc: Test start density not recorded when windowStartDensity<=0 and property is nullptr
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyDpiForceScaleToClient03, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto sessionStageMocker = sptr<SessionStageMocker>::MakeSptr();
    session->sessionStage_ = sessionStageMocker;
    session->SetDpiForceScale(1.5f);
    session->SetIsDpiForceScale(true);
    // windowStartDensity defaults to 0.0f and property is nullptr -> not recorded
    EXPECT_FLOAT_EQ(session->GetWindowStartDensity(), 0.0f);
    session->property_ = nullptr;
    EXPECT_CALL(*sessionStageMocker, UpdateDpiForceScaleChange(1.5f, true, 0.0f)).Times(1);
    session->NotifyDpiForceScaleToClient();
    // still not recorded
    EXPECT_FLOAT_EQ(session->GetWindowStartDensity(), 0.0f);
}

/**
 * @tc.name: NotifyDpiForceScaleToClient04
 * @tc.desc: Test start density not recorded when display query fails (density 0)
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyDpiForceScaleToClient04, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto sessionStageMocker = sptr<SessionStageMocker>::MakeSptr();
    session->sessionStage_ = sessionStageMocker;
    session->SetDpiForceScale(1.5f);
    session->SetIsDpiForceScale(true);
    // windowStartDensity defaults to 0.0f and property exists, but display not found
    session->property_->SetDisplayId(static_cast<DisplayId>(999999)); // no such display
    EXPECT_CALL(*sessionStageMocker, UpdateDpiForceScaleChange(1.5f, true, 0.0f)).Times(1);
    session->NotifyDpiForceScaleToClient();
    // GetScreenDensityById returned 0 -> still not recorded
    EXPECT_FLOAT_EQ(session->GetWindowStartDensity(), 0.0f);
}

/**
 * @tc.name: NotifyDpiForceScaleToClient05
 * @tc.desc: Test start density recorded from current screen density on first sync
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyDpiForceScaleToClient05, Function | SmallTest | Level1)
{
    auto display = DisplayManager::GetInstance().GetDefaultDisplay();
    ASSERT_NE(display, nullptr);
    float currDensity = display->GetVirtualPixelRatio();
    ASSERT_GT(currDensity, 0.0f);

    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto sessionStageMocker = sptr<SessionStageMocker>::MakeSptr();
    session->sessionStage_ = sessionStageMocker;
    session->SetDpiForceScale(1.5f);
    session->SetIsDpiForceScale(true);
    // windowStartDensity defaults to 0.0f, valid display -> recorded as screen density
    session->property_->SetDisplayId(display->GetId());
    EXPECT_CALL(*sessionStageMocker, UpdateDpiForceScaleChange(1.5f, true, currDensity)).Times(1);
    session->NotifyDpiForceScaleToClient();
    // recorded with current screen density and passed to client as windowStartDensity
    EXPECT_FLOAT_EQ(session->GetWindowStartDensity(), currDensity);
}

/**
 * @tc.name: NotifyDpiForceScaleToClient06
 * @tc.desc: Test existing start density is not overwritten by later sync
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyDpiForceScaleToClient06, Function | SmallTest | Level1)
{
    auto display = DisplayManager::GetInstance().GetDefaultDisplay();
    ASSERT_NE(display, nullptr);
    float currDensity = display->GetVirtualPixelRatio();
    ASSERT_GT(currDensity, 0.0f);

    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto sessionStageMocker = sptr<SessionStageMocker>::MakeSptr();
    session->sessionStage_ = sessionStageMocker;
    session->SetDpiForceScale(1.5f);
    session->SetIsDpiForceScale(true);
    session->SetWindowStartDensity(2.0f);
    session->property_->SetDisplayId(display->GetId());
    // already recorded (>0) -> keep original even though screen density differs
    EXPECT_CALL(*sessionStageMocker, UpdateDpiForceScaleChange(1.5f, true, 2.0f)).Times(1);
    session->NotifyDpiForceScaleToClient();
    EXPECT_FLOAT_EQ(session->GetWindowStartDensity(), 2.0f);
}

/**
 * @tc.name: NotifyDpiForceScaleToTs01
 * @tc.desc: Test NotifyDpiForceScaleToTs no-op when func not set
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyDpiForceScaleToTs01, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    // func defaults to nullptr -> no-op
    session->NotifyDpiForceScaleToTs();
    SUCCEED();
}

/**
 * @tc.name: NotifyDpiForceScaleToTs02
 * @tc.desc: Test SetDpiForceScaleChangeNotifyFunc + NotifyDpiForceScaleToTs invokes func
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifyDpiForceScaleToTs02, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    session->SetDpiForceScale(1.5f);
    session->SetIsDpiForceScale(true);
    session->SetWindowStartDensity(2.0f);

    float capturedScale = 0.0f;
    bool capturedIs = false;
    float capturedDensity = 0.0f;
    NotifyDpiForceScaleChangeFunc func = [&capturedScale, &capturedIs, &capturedDensity](
        float dpiForceScale, bool isDpiForceScale, float windowStartDensity) {
        capturedScale = dpiForceScale;
        capturedIs = isDpiForceScale;
        capturedDensity = windowStartDensity;
    };
    session->SetDpiForceScaleChangeNotifyFunc(func);
    session->NotifyDpiForceScaleToTs();
    EXPECT_FLOAT_EQ(capturedScale, 1.5f);
    EXPECT_TRUE(capturedIs);
    EXPECT_FLOAT_EQ(capturedDensity, 2.0f);
}

/**
 * @tc.name: UpdateDpiForceScale01
 * @tc.desc: Test UpdateDpiForceScale no-op when isDpiForceScale_ is false
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, UpdateDpiForceScale01, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    // isDpiForceScale_ defaults to false -> early return, dpiForceScale_ unchanged
    float before = session->GetDpiForceScale();
    session->UpdateDpiForceScale(1.0f, 1.0f, 0.05f);
    EXPECT_FLOAT_EQ(session->GetDpiForceScale(), before);
}

/**
 * @tc.name: UpdateDpiForceScale02
 * @tc.desc: Test UpdateDpiForceScale no-op when property is nullptr
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, UpdateDpiForceScale02, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    session->SetIsDpiForceScale(true);
    // property_ is set by SceneSession constructor; force nullptr to hit early return
    session->property_ = nullptr;
    session->UpdateDpiForceScale(1.0f, 1.0f, 0.05f);
    EXPECT_FLOAT_EQ(session->GetDpiForceScale(), 1.0f);
}

/**
 * @tc.name: UpdateDpiForceScale03
 * @tc.desc: Test UpdateDpiForceScale no-op when densities are non-positive
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, UpdateDpiForceScale03, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    session->SetIsDpiForceScale(true);
    session->SetWindowStartDensity(0.0f); // non-positive -> early return
    session->UpdateDpiForceScale(1.0f, 1.0f, 0.05f);
    EXPECT_FLOAT_EQ(session->GetDpiForceScale(), 1.0f);

    // windowStartDensity positive, but screen density 0 (invalid display) -> still skip
    session->SetWindowStartDensity(2.0f);
    session->property_->SetDisplayId(static_cast<DisplayId>(999999)); // no such display
    session->UpdateDpiForceScale(1.0f, 1.0f, 0.05f);
    EXPECT_FLOAT_EQ(session->GetDpiForceScale(), 1.0f);
}

/**
 * @tc.name: UpdateDpiForceScale04
 * @tc.desc: Test UpdateDpiForceScale skips when currScreenDensity is 0 (invalid display)
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, UpdateDpiForceScale04, Function | SmallTest | Level1)
{
    SessionInfo info;
    sptr<SceneSession> session = sptr<MainSession>::MakeSptr(info, nullptr);
    session->SetIsDpiForceScale(true);
    session->SetWindowStartDensity(2.0f);
    // GetScreenDensityById returns 0.0 (invalid display) -> currScreenDensity=0, skip
    session->property_->SetDisplayId(static_cast<DisplayId>(999999));
    session->UpdateDpiForceScale(1.0f, 1.0f, 0.05f);
    EXPECT_FLOAT_EQ(session->GetDpiForceScale(), 1.0f);
}

/**
 * @tc.name: UpdateDpiForceScale05
 * @tc.desc: Test UpdateDpiForceScale skips when dpiScaleStep is non-positive
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, UpdateDpiForceScale05, Function | SmallTest | Level1)
{
    auto display = DisplayManager::GetInstance().GetDefaultDisplay();
    ASSERT_NE(display, nullptr);
    float currDensity = display->GetVirtualPixelRatio();
    ASSERT_GT(currDensity, 0.0f);

    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    session->SetIsDpiForceScale(true);
    session->property_->SetDisplayId(display->GetId());
    session->SetWindowStartDensity(currDensity);
    session->SetDpiForceScale(1.25f);
    // densities are positive, but dpiScaleStep == 0.0f -> skip recalculation
    session->UpdateDpiForceScale(0.5f, 2.0f, 0.0f);
    EXPECT_FLOAT_EQ(session->GetDpiForceScale(), 1.25f);

    // negative dpiScaleStep -> still skip recalculation
    session->UpdateDpiForceScale(0.5f, 2.0f, -0.05f);
    EXPECT_FLOAT_EQ(session->GetDpiForceScale(), 1.25f);
}

/**
 * @tc.name: UpdateDpiForceScale06
 * @tc.desc: Test UpdateDpiForceScale recalculates and clamps when dpiScaleStep is positive
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, UpdateDpiForceScale06, Function | SmallTest | Level1)
{
    auto display = DisplayManager::GetInstance().GetDefaultDisplay();
    ASSERT_NE(display, nullptr);
    float currDensity = display->GetVirtualPixelRatio();
    ASSERT_GT(currDensity, 0.0f);

    SessionInfo info;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    session->SetIsDpiForceScale(true);
    session->property_->SetDisplayId(display->GetId());
    // ratio = currDensity / windowStartDensity = 2.0, which exceeds maxDpiScale
    session->SetWindowStartDensity(currDensity / 2.0f);
    session->SetDpiForceScale(1.0f);
    // positive step -> recalculate, round up to step and clamp to [0.5, 1.5]
    session->UpdateDpiForceScale(0.5f, 1.5f, 0.05f);
    EXPECT_FLOAT_EQ(session->GetDpiForceScale(), 1.5f);
}

/**
 * @tc.name: CalcSubWindowRectByAnchorDpi001
 * @tc.desc: parent session is dpi force scale, sub window rect should be calculated by scaled parent rect
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, CalcSubWindowRectByAnchorDpi001, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->subWindowLevel_ = 1;
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sceneSession->property_ = property;
    sceneSession->systemConfig_.supportFollowRelativePositionToParent_ = true;
    sptr<SceneSession> parentSceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->parentSession_ = parentSceneSession;
    parentSceneSession->SetIsDpiForceScale(true);
    parentSceneSession->SetDpiForceScale(2.0f);
    parentSceneSession->SetWindowStartDensity(2.0f);
 
    WindowAnchorInfo windowAnchorInfo = { true, WindowAnchor::TOP_START, 0, 0 };
    WSError ret = sceneSession->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WSError::WS_OK);
 
    WSRect parentRect = {0, 0, 1000, 1000};
    WSRect subRect = {0, 0, 400, 400};
    WSRect retRect;
 
    sceneSession->windowAnchorInfo_.windowAnchor_ = WindowAnchor::TOP;
    sceneSession->CalcSubWindowRectByAnchor(parentRect, subRect);
    retRect = {800, 0, 400, 400};
    EXPECT_EQ(subRect, retRect);
}
 
/**
 * @tc.name: CalcSubWindowRectByAnchorDpi002_TopEnd
 * @tc.desc: parent session is dpi force scale, sub window anchored to TOP_END uses scaled parent rect
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, CalcSubWindowRectByAnchorDpi002_TopEnd, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->subWindowLevel_ = 1;
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sceneSession->property_ = property;
    sceneSession->systemConfig_.supportFollowRelativePositionToParent_ = true;
    sptr<SceneSession> parentSceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->parentSession_ = parentSceneSession;
    parentSceneSession->SetIsDpiForceScale(true);
    parentSceneSession->SetDpiForceScale(2.0f);
    parentSceneSession->SetWindowStartDensity(2.0f);
 
    WindowAnchorInfo windowAnchorInfo = { true, WindowAnchor::TOP_START, 0, 0 };
    WSError ret = sceneSession->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WSError::WS_OK);
 
    WSRect parentRect = {0, 0, 1000, 1000};
    WSRect subRect = {0, 0, 400, 400};
    WSRect retRect;
 
    sceneSession->windowAnchorInfo_.windowAnchor_ = WindowAnchor::TOP_END;
    sceneSession->CalcSubWindowRectByAnchor(parentRect, subRect);
    retRect = {1600, 0, 400, 400};
    EXPECT_EQ(subRect, retRect);
}
 
/**
 * @tc.name: CalcSubWindowRectByAnchorDpi002
 * @tc.desc: parent session is not dpi force scale, sub window rect should be calculated by original parent rect
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, CalcSubWindowRectByAnchorDpi002, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->subWindowLevel_ = 1;
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sceneSession->property_ = property;
    sceneSession->systemConfig_.supportFollowRelativePositionToParent_ = true;
    sptr<SceneSession> parentSceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->parentSession_ = parentSceneSession;
 
    WindowAnchorInfo windowAnchorInfo = { true, WindowAnchor::TOP_START, 0, 0 };
    WSError ret = sceneSession->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WSError::WS_OK);
 
    WSRect parentRect = {0, 0, 1000, 1000};
    WSRect subRect = {0, 0, 400, 400};
    WSRect retRect;
 
    sceneSession->windowAnchorInfo_.windowAnchor_ = WindowAnchor::TOP;
    sceneSession->CalcSubWindowRectByAnchor(parentRect, subRect);
    retRect = {300, 0, 400, 400};
    EXPECT_EQ(subRect, retRect);
}
 
/**
 * @tc.name: NotifySubSessionParentSizeChangeDpi001
 * @tc.desc: parent session is dpi force scale and sub session is not, sub session size should be scaled
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, NotifySubSessionParentSizeChangeDpi001, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->SetIsDpiForceScale(true);
    sceneSession->SetDpiForceScale(2.0f);
    sceneSession->SetWindowStartDensity(2.0f);
 
    sptr<SceneSession> subSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    subSession->windowAnchorInfo_.isAnchoredByAttach_ = true;
    sptr<SessionStageMocker> mockStage = sptr<SessionStageMocker>::MakeSptr();
    subSession->sessionStage_ = mockStage;
    sceneSession->subSession_.push_back(subSession);
 
    Rect rect = {10, 20, 100, 200};
    Rect scaledRect = {10, 20, 200, 400};
    EXPECT_CALL(*mockStage, NotifySubWindowAfterParentWindowSizeChange(scaledRect)).Times(1);
    sceneSession->NotifySubSessionParentSizeChange(rect);
}
 
/**
 * @tc.name: SetWindowAnchorInfoDpi001
 * @tc.desc: parent session is dpi force scale, parent rect size should be scaled before notifying sub window
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetWindowAnchorInfoDpi001, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->subWindowLevel_ = 1;
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sceneSession->property_ = property;
    sceneSession->systemConfig_.supportFollowRelativePositionToParent_ = true;
 
    sptr<SceneSession> parentSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(parentSession, nullptr);
    parentSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    parentSession->SetSessionRect({0, 0, 100, 200});
    parentSession->SetIsDpiForceScale(true);
    parentSession->SetDpiForceScale(2.0f);
    parentSession->SetWindowStartDensity(2.0f);
 
    sceneSession->parentSession_ = parentSession;
    sptr<SessionStageMocker> mockStage = sptr<SessionStageMocker>::MakeSptr();
    sceneSession->sessionStage_ = mockStage;
 
    // parent rect {0, 0, 100, 200} scaled by dpi force scale 2.0 => {0, 0, 200, 400}
    Rect scaledRect = {0, 0, 200, 400};
    EXPECT_CALL(*mockStage, NotifySubWindowAfterParentWindowSizeChange(scaledRect)).Times(1);
 
    WindowAnchorInfo windowAnchorInfo = { true, true, WindowAnchor::TOP_START, 0, 0 };
    WSError ret = sceneSession->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WSError::WS_OK);
}
 
/**
 * @tc.name: SetWindowAnchorInfoDpi002
 * @tc.desc: parent session is not dpi force scale, parent rect size should not be scaled
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, SetWindowAnchorInfoDpi002, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->subWindowLevel_ = 1;
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sceneSession->property_ = property;
    sceneSession->systemConfig_.supportFollowRelativePositionToParent_ = true;
 
    sptr<SceneSession> parentSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(parentSession, nullptr);
    parentSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    parentSession->SetSessionRect({0, 0, 100, 200});
 
    sceneSession->parentSession_ = parentSession;
    sptr<SessionStageMocker> mockStage = sptr<SessionStageMocker>::MakeSptr();
    sceneSession->sessionStage_ = mockStage;
 
    // parent rect {0, 0, 100, 200} unchanged
    Rect scaledRect = {0, 0, 100, 200};
    EXPECT_CALL(*mockStage, NotifySubWindowAfterParentWindowSizeChange(scaledRect)).Times(1);
 
    WindowAnchorInfo windowAnchorInfo = { true, true, WindowAnchor::TOP_START, 0, 0 };
    WSError ret = sceneSession->SetWindowAnchorInfo(windowAnchorInfo);
    EXPECT_EQ(ret, WSError::WS_OK);
}
 
/**
 * @tc.name: IsNeedNotifySubSessionParentSizeChange001
 * @tc.desc: parent scale changes, sub session parent size change should be notified
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, IsNeedNotifySubSessionParentSizeChange001, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto layoutController = sceneSession->GetLayoutController();
    sptr<SceneSession> subSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    subSession->windowAnchorInfo_.isAnchoredByAttach_ = true;
    sptr<SessionStageMocker> mockStage = sptr<SessionStageMocker>::MakeSptr();
    subSession->sessionStage_ = mockStage;
    sceneSession->subSession_.push_back(subSession);
 
    layoutController->SetLastClientParentSize({0, 0, 100, 200});
    layoutController->SetScale(2.0f, 1.0f, 0.5f, 0.5f);
 
    Rect rect = {0, 0, 100, 200};
    EXPECT_CALL(*mockStage, NotifySubWindowAfterParentWindowSizeChange(rect)).Times(1);
    sceneSession->IsNeedNotifySubSessionParentSizeChange({0, 0, 100, 200});
}
 
/**
 * @tc.name: IsNeedNotifySubSessionParentSizeChange002
 * @tc.desc: parent size and scale are unchanged, sub session parent size change should not be notified
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, IsNeedNotifySubSessionParentSizeChange002, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto layoutController = sceneSession->GetLayoutController();
    sptr<SceneSession> subSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    subSession->windowAnchorInfo_.isAnchoredByAttach_ = true;
    sptr<SessionStageMocker> mockStage = sptr<SessionStageMocker>::MakeSptr();
    subSession->sessionStage_ = mockStage;
    sceneSession->subSession_.push_back(subSession);
 
    layoutController->SetLastClientParentSize({0, 0, 100, 200});
    layoutController->SetScale(1.0f, 1.0f, 0.5f, 0.5f);
 
    Rect rect = {0, 0, 100, 200};
    EXPECT_CALL(*mockStage, NotifySubWindowAfterParentWindowSizeChange(rect)).Times(0);
    sceneSession->IsNeedNotifySubSessionParentSizeChange({0, 0, 100, 200});
}
 
/**
 * @tc.name: ScaleStartMovingCoordinateDpi001
 * @tc.desc: dpi force scale enabled, moving coords should be scaled by dpi force scale
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, ScaleStartMovingCoordinateDpi001, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->SetIsDpiForceScale(true);
    sceneSession->SetDpiForceScale(2.0f);
 
    int32_t offsetX = 100;
    int32_t offsetY = 50;
    int32_t pointerPosX = 300;
    int32_t pointerPosY = 200;
    WSRect winRect = {100, 50, 800, 600};
    sceneSession->ScaleStartMovingCoordinate(offsetX, offsetY, pointerPosX, pointerPosY, winRect);
 
    EXPECT_EQ(offsetX, 200);
    EXPECT_EQ(offsetY, 100);
    EXPECT_EQ(pointerPosX, 600);
    EXPECT_EQ(pointerPosY, 400);
    EXPECT_EQ(winRect.posX_, 200);
    EXPECT_EQ(winRect.posY_, 100);
}
 
/**
 * @tc.name: ScaleStartMovingCoordinateDpi002
 * @tc.desc: dpi force scale disabled, moving coords should be unchanged
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionTest6, ScaleStartMovingCoordinateDpi002, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->SetIsDpiForceScale(false);
    sceneSession->SetDpiForceScale(2.0f);
 
    int32_t offsetX = 100;
    int32_t offsetY = 50;
    int32_t pointerPosX = 300;
    int32_t pointerPosY = 200;
    WSRect winRect = {100, 50, 800, 600};
    sceneSession->ScaleStartMovingCoordinate(offsetX, offsetY, pointerPosX, pointerPosY, winRect);
 
    EXPECT_EQ(offsetX, 100);
    EXPECT_EQ(offsetY, 50);
    EXPECT_EQ(pointerPosX, 300);
    EXPECT_EQ(pointerPosY, 200);
    EXPECT_EQ(winRect.posX_, 100);
    EXPECT_EQ(winRect.posY_, 50);
}
} // namespace
} // namespace Rosen
} // namespace OHOS
