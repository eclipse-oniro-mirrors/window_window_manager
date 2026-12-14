/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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

#include <cfloat>
#include <climits>
#include <gtest/gtest.h>
#include <unistd.h>
#include "parameters.h"
#include "session_manager/include/scene_session_manager.h"
#include "session/host/include/scene_session.h"
#include "session/host/include/session_utils.h"
#include "session_info.h"
#include "wm_common.h"
#include "wm_math.h"
#include "mock/mock_accesstoken_kit.h"
#include "window_manager_hilog.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {

class SceneSessionManagerMoveResizeTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static sptr<SceneSessionManager> ssm_;

private:
    static constexpr uint32_t WAIT_SYNC_IN_US = 200000;
};

sptr<SceneSessionManager> SceneSessionManagerMoveResizeTest::ssm_ = nullptr;

void SceneSessionManagerMoveResizeTest::SetUpTestCase()
{
    ssm_ = &SceneSessionManager::GetInstance();
}

void SceneSessionManagerMoveResizeTest::TearDownTestCase()
{
    ssm_ = nullptr;
}

void SceneSessionManagerMoveResizeTest::SetUp()
{
    ssm_->sceneSessionMap_.clear();
}

void SceneSessionManagerMoveResizeTest::TearDown()
{
    usleep(WAIT_SYNC_IN_US);
    MockAccesstokenKit::ChangeMockStateToInit();
    ssm_->sceneSessionMap_.clear();
}

namespace {
class WindowUITypeGuard {
public:
    explicit WindowUITypeGuard(SceneSessionManager* ssm)
        : ssm_(ssm), oldUIType_(ssm->systemConfig_.windowUIType_) {}
    ~WindowUITypeGuard()
    {
        ssm_->systemConfig_.windowUIType_ = oldUIType_;
    }
private:
    SceneSessionManager* ssm_;
    WindowUIType oldUIType_;
};

constexpr int32_t MOVE_TEST_WINDOW_ID = 301;
constexpr int32_t MOVE_TEST_POS_X = 100;
constexpr int32_t MOVE_TEST_POS_Y = 200;
constexpr int32_t MOVE_TEST_WIDTH = 300;
constexpr int32_t MOVE_TEST_HEIGHT = 400;
constexpr uint32_t WAIT_ASYNC_EXEC_IN_US = 50000;

// SceneSessionManager::ResizeById converges the requested size through CalcResizeRectByLimits
// The merged limits depend on the device virtual pixel ratio, so the expected rect is derived here
// from the same public SessionUtils helpers instead of hard-coding device-specific pixel values.
WSRect CalcExpectedResizeRect(const sptr<SceneSessionManager>& ssm, const sptr<SceneSession>& session,
    int32_t width, int32_t height)
{
    WSRect rect = session->GetSessionRect();
    rect.width_ = width;
    rect.height_ = height;
    auto property = session->GetSessionProperty();
    WindowLimits limits = property != nullptr ? property->GetWindowLimits() : WindowLimits();
    float vpr = 1.5f;  // 1.5f: default virtual pixel ratio, same fallback as SceneSessionManager
    auto display = DisplayManager::GetInstance().GetDisplayById(
        property != nullptr ? property->GetDisplayId() : DISPLAY_ID_INVALID);
    if (display != nullptr) {
        vpr = display->GetVirtualPixelRatio();
    }
    SessionUtils::CalcFloatWindowRectLimits(ssm->systemConfig_.maxFloatingWindowSize_, vpr, limits);
    float aspectRatio = session->GetAspectRatio();
    if (!MathHelper::NearZero(aspectRatio)) {
        return SessionUtils::AdjustRectByAspectRatio(rect, limits, session->GetWindowDecoration(), aspectRatio);
    }
    rect = limits.ClampRect(rect);
    SessionUtils::FixSizeByRatio(rect, limits);
    return rect;
}
} // namespace

/**
 * @tc.name: MoveByIdPermissionDenied
 * @tc.desc: Permission denied when caller is neither SA nor has CONTROL_DEVICE permission
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerMoveResizeTest, MoveByIdPermissionDenied, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockAccessTokenKitRet(-1);
    ASSERT_EQ(ssm_->MoveById(MOVE_TEST_WINDOW_ID, MOVE_TEST_POS_X, MOVE_TEST_POS_Y).errCode,
        WSError::WS_ERROR_INVALID_PERMISSION);
}

/**
 * @tc.name: MoveByIdDeviceNotSupport
 * @tc.desc: Device not support when not in PC mode
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerMoveResizeTest, MoveByIdDeviceNotSupport, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    MockAccesstokenKit::MockIsSACalling(true);
    WindowUITypeGuard uiTypeGuard(ssm_.GetRefPtr());
    ssm_->systemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    ASSERT_EQ(ssm_->MoveById(MOVE_TEST_WINDOW_ID, MOVE_TEST_POS_X, MOVE_TEST_POS_Y).errCode,
        WSError::WS_ERROR_DEVICE_NOT_SUPPORT);
}

/**
 * @tc.name: MoveByIdSessionNotFound
 * @tc.desc: Session not found, returns 1300002 mapped error
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerMoveResizeTest, MoveByIdSessionNotFound, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    MockAccesstokenKit::MockIsSACalling(true);
    WindowUITypeGuard uiTypeGuard(ssm_.GetRefPtr());
    ssm_->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    ssm_->sceneSessionMap_.erase(MOVE_TEST_WINDOW_ID);
    ASSERT_EQ(ssm_->MoveById(MOVE_TEST_WINDOW_ID, MOVE_TEST_POS_X, MOVE_TEST_POS_Y).errCode,
        WSError::WS_ERROR_INVALID_WINDOW);
}

/**
 * @tc.name: MoveByIdSessionTerminated
 * @tc.desc: Session is terminating (disconnected), returns 1300002 mapped error
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerMoveResizeTest, MoveByIdSessionTerminated, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    MockAccesstokenKit::MockIsSACalling(true);
    WindowUITypeGuard uiTypeGuard(ssm_.GetRefPtr());
    ssm_->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;

    SessionInfo sessionInfo;
    sessionInfo.persistentId_ = MOVE_TEST_WINDOW_ID;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(sessionInfo, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->SetSessionState(SessionState::STATE_DISCONNECT);
    int32_t persistentId = sceneSession->GetPersistentId();
    ssm_->sceneSessionMap_.insert({ persistentId, sceneSession });
    ASSERT_EQ(ssm_->MoveById(persistentId, MOVE_TEST_POS_X, MOVE_TEST_POS_Y).errCode,
        WSError::WS_ERROR_INVALID_WINDOW);
    ssm_->sceneSessionMap_.erase(persistentId);
}

/**
 * @tc.name: MoveByIdNotMainWindow
 * @tc.desc: Window is not main window
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerMoveResizeTest, MoveByIdNotMainWindow, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    MockAccesstokenKit::MockIsSACalling(true);
    WindowUITypeGuard uiTypeGuard(ssm_.GetRefPtr());
    ssm_->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;

    SessionInfo sessionInfo;
    sessionInfo.persistentId_ = MOVE_TEST_WINDOW_ID;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(sessionInfo, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sceneSession->SetSessionState(SessionState::STATE_ACTIVE);
    int32_t persistentId = sceneSession->GetPersistentId();
    ssm_->sceneSessionMap_.insert({ persistentId, sceneSession });
    ASSERT_EQ(ssm_->MoveById(persistentId, MOVE_TEST_POS_X, MOVE_TEST_POS_Y).errCode,
        WSError::WS_ERROR_INVALID_CALLING);
    ssm_->sceneSessionMap_.erase(persistentId);
}

/**
 * @tc.name: MoveByIdNotFloating
 * @tc.desc: Window mode is not floating (fullscreen by default), returns 1300010 mapped error
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerMoveResizeTest, MoveByIdNotFloating, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    MockAccesstokenKit::MockIsSACalling(true);
    WindowUITypeGuard uiTypeGuard(ssm_.GetRefPtr());
    ssm_->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;

    SessionInfo sessionInfo;
    sessionInfo.persistentId_ = MOVE_TEST_WINDOW_ID;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(sessionInfo, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    // default window mode of WindowSessionProperty is WINDOW_MODE_FULLSCREEN
    sceneSession->SetSessionState(SessionState::STATE_ACTIVE);
    int32_t persistentId = sceneSession->GetPersistentId();
    ssm_->sceneSessionMap_.insert({ persistentId, sceneSession });
    // WS_ERROR_OPER_FULLSCREEN_FAILED maps to 1300010 on the js side (non-FLOATING rejection)
    ASSERT_EQ(ssm_->MoveById(persistentId, MOVE_TEST_POS_X, MOVE_TEST_POS_Y).errCode,
        WSError::WS_ERROR_OPER_FULLSCREEN_FAILED);
    ssm_->sceneSessionMap_.erase(persistentId);
}

/**
 * @tc.name: MoveByIdSuccess
 * @tc.desc: Move floating main window to target position success, verify request rect updated
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerMoveResizeTest, MoveByIdSuccess, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    MockAccesstokenKit::MockIsSACalling(true);
    WindowUITypeGuard uiTypeGuard(ssm_.GetRefPtr());
    ssm_->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;

    SessionInfo sessionInfo;
    sessionInfo.persistentId_ = MOVE_TEST_WINDOW_ID;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(sessionInfo, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    sceneSession->property_->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    sceneSession->SetSessionState(SessionState::STATE_ACTIVE);
    WSRect curRect = { 50, 60, MOVE_TEST_WIDTH, MOVE_TEST_HEIGHT };
    sceneSession->SetSessionRect(curRect);
    int32_t persistentId = sceneSession->GetPersistentId();
    ssm_->sceneSessionMap_.insert({ persistentId, sceneSession });

    ASSERT_EQ(ssm_->MoveById(persistentId, MOVE_TEST_POS_X, MOVE_TEST_POS_Y).errCode, WSError::WS_OK);

    // UpdateSessionRect posts to session thread; session created without handler executes inline,
    // wait briefly anyway in case a handler was set elsewhere
    usleep(WAIT_ASYNC_EXEC_IN_US);
    WSRect requestRect = sceneSession->GetSessionRequestRect();
    EXPECT_EQ(requestRect.posX_, MOVE_TEST_POS_X);
    EXPECT_EQ(requestRect.posY_, MOVE_TEST_POS_Y);

    ssm_->sceneSessionMap_.erase(persistentId);
}

/**
 * @tc.name: ResizeByIdPermissionDenied
 * @tc.desc: Permission denied when caller is neither SA nor has CONTROL_DEVICE permission
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerMoveResizeTest, ResizeByIdPermissionDenied, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockAccessTokenKitRet(-1);
    ASSERT_EQ(ssm_->ResizeById(MOVE_TEST_WINDOW_ID, MOVE_TEST_WIDTH, MOVE_TEST_HEIGHT).errCode,
        WSError::WS_ERROR_INVALID_PERMISSION);
}

/**
 * @tc.name: ResizeByIdDeviceNotSupport
 * @tc.desc: Device not support when not in PC mode
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerMoveResizeTest, ResizeByIdDeviceNotSupport, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    MockAccesstokenKit::MockIsSACalling(true);
    WindowUITypeGuard uiTypeGuard(ssm_.GetRefPtr());
    ssm_->systemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    ASSERT_EQ(ssm_->ResizeById(MOVE_TEST_WINDOW_ID, MOVE_TEST_WIDTH, MOVE_TEST_HEIGHT).errCode,
        WSError::WS_ERROR_DEVICE_NOT_SUPPORT);
}

/**
 * @tc.name: ResizeByIdInvalidSize
 * @tc.desc: Invalid size when width or height is not positive
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerMoveResizeTest, ResizeByIdInvalidSize, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    MockAccesstokenKit::MockIsSACalling(true);
    WindowUITypeGuard uiTypeGuard(ssm_.GetRefPtr());
    ssm_->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    ASSERT_EQ(ssm_->ResizeById(MOVE_TEST_WINDOW_ID, 0, MOVE_TEST_HEIGHT).errCode,
        WSError::WS_ERROR_INVALID_PARAM);
    ASSERT_EQ(ssm_->ResizeById(MOVE_TEST_WINDOW_ID, MOVE_TEST_WIDTH, -1).errCode,
        WSError::WS_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: ResizeByIdSessionNotFound
 * @tc.desc: Session not found, returns 1300002 mapped error
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerMoveResizeTest, ResizeByIdSessionNotFound, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    MockAccesstokenKit::MockIsSACalling(true);
    WindowUITypeGuard uiTypeGuard(ssm_.GetRefPtr());
    ssm_->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    ssm_->sceneSessionMap_.erase(MOVE_TEST_WINDOW_ID);
    ASSERT_EQ(ssm_->ResizeById(MOVE_TEST_WINDOW_ID, MOVE_TEST_WIDTH, MOVE_TEST_HEIGHT).errCode,
        WSError::WS_ERROR_INVALID_WINDOW);
}

/**
 * @tc.name: ResizeByIdNotMainWindow
 * @tc.desc: Window is not main window
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerMoveResizeTest, ResizeByIdNotMainWindow, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    MockAccesstokenKit::MockIsSACalling(true);
    WindowUITypeGuard uiTypeGuard(ssm_.GetRefPtr());
    ssm_->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;

    SessionInfo sessionInfo;
    sessionInfo.persistentId_ = MOVE_TEST_WINDOW_ID;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(sessionInfo, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sceneSession->SetSessionState(SessionState::STATE_ACTIVE);
    int32_t persistentId = sceneSession->GetPersistentId();
    ssm_->sceneSessionMap_.insert({ persistentId, sceneSession });
    ASSERT_EQ(ssm_->ResizeById(persistentId, MOVE_TEST_WIDTH, MOVE_TEST_HEIGHT).errCode,
        WSError::WS_ERROR_INVALID_CALLING);
    ssm_->sceneSessionMap_.erase(persistentId);
}

/**
 * @tc.name: ResizeByIdNotFloating
 * @tc.desc: Window mode is not floating (fullscreen by default)
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerMoveResizeTest, ResizeByIdNotFloating, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    MockAccesstokenKit::MockIsSACalling(true);
    WindowUITypeGuard uiTypeGuard(ssm_.GetRefPtr());
    ssm_->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;

    SessionInfo sessionInfo;
    sessionInfo.persistentId_ = MOVE_TEST_WINDOW_ID;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(sessionInfo, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    // default window mode of WindowSessionProperty is WINDOW_MODE_FULLSCREEN
    sceneSession->SetSessionState(SessionState::STATE_ACTIVE);
    int32_t persistentId = sceneSession->GetPersistentId();
    ssm_->sceneSessionMap_.insert({ persistentId, sceneSession });
    // WS_ERROR_OPER_FULLSCREEN_FAILED maps to 1300010 on the js side (non-FLOATING rejection)
    ASSERT_EQ(ssm_->ResizeById(persistentId, MOVE_TEST_WIDTH, MOVE_TEST_HEIGHT).errCode,
        WSError::WS_ERROR_OPER_FULLSCREEN_FAILED);
    ssm_->sceneSessionMap_.erase(persistentId);
}

/**
 * @tc.name: ResizeByIdSuccess
 * @tc.desc: Resize floating main window success, verify request rect updated with target size
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerMoveResizeTest, ResizeByIdSuccess, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    MockAccesstokenKit::MockIsSACalling(true);
    WindowUITypeGuard uiTypeGuard(ssm_.GetRefPtr());
    ssm_->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;

    SessionInfo sessionInfo;
    sessionInfo.persistentId_ = MOVE_TEST_WINDOW_ID;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(sessionInfo, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    sceneSession->property_->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    sceneSession->SetSessionState(SessionState::STATE_ACTIVE);
    WSRect curRect = { MOVE_TEST_POS_X, MOVE_TEST_POS_Y, MOVE_TEST_WIDTH, MOVE_TEST_HEIGHT };
    sceneSession->SetSessionRect(curRect);
    int32_t persistentId = sceneSession->GetPersistentId();
    ssm_->sceneSessionMap_.insert({ persistentId, sceneSession });

    // Choose a size that stays inside the system floating-window bounds (min 320vp x 240vp, max
    // maxFloatingWindowSize*vp) so the default app limits do not clamp it; the requested size is
    // then applied verbatim. The expected rect is still derived from the effective-limit contract
    // so the case is independent of the device density / max floating size.
    constexpr int32_t RESIZE_TEST_WIDTH = 1000;
    constexpr int32_t RESIZE_TEST_HEIGHT = 1100;
    WSRect expectedRect = CalcExpectedResizeRect(ssm_, sceneSession, RESIZE_TEST_WIDTH, RESIZE_TEST_HEIGHT);
    ASSERT_EQ(ssm_->ResizeById(persistentId, RESIZE_TEST_WIDTH, RESIZE_TEST_HEIGHT).errCode,
        WSError::WS_OK);

    // UpdateSessionRect posts to session thread; session created without handler executes inline,
    // wait briefly anyway in case a handler was set elsewhere
    usleep(WAIT_ASYNC_EXEC_IN_US);
    WSRect requestRect = sceneSession->GetSessionRequestRect();
    EXPECT_EQ(requestRect.width_, expectedRect.width_);
    EXPECT_EQ(requestRect.height_, expectedRect.height_);

    ssm_->sceneSessionMap_.erase(persistentId);
}


/**
 * @tc.name: ResizeByIdClampToMaxSizeLimits
 * @tc.desc: Resize succeeds and requested size clamps to max limits declared by target app
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerMoveResizeTest, ResizeByIdClampToMaxSizeLimits, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    MockAccesstokenKit::MockIsSACalling(true);
    WindowUITypeGuard uiTypeGuard(ssm_.GetRefPtr());
    ssm_->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;

    SessionInfo sessionInfo;
    sessionInfo.persistentId_ = MOVE_TEST_WINDOW_ID;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(sessionInfo, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    sceneSession->property_->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    sceneSession->SetSessionState(SessionState::STATE_ACTIVE);

    constexpr uint32_t MAX_WIDTH = 1500;
    constexpr uint32_t MAX_HEIGHT = 1600;
    sceneSession->property_->SetWindowLimits(WindowLimits(MAX_WIDTH, MAX_HEIGHT, 1, 1, FLT_MAX, 0.0f));
    int32_t persistentId = sceneSession->GetPersistentId();
    ssm_->sceneSessionMap_.insert({ persistentId, sceneSession });
    constexpr int32_t OVER_MAX_WIDTH = 1800;
    constexpr int32_t OVER_MAX_HEIGHT = 1900;
    // over-max width clamps to maxWidth, height within limits stays as requested
    WSRect expectedRect = CalcExpectedResizeRect(ssm_, sceneSession, OVER_MAX_WIDTH, 650);
    ASSERT_EQ(ssm_->ResizeById(persistentId, OVER_MAX_WIDTH, 650).errCode, WSError::WS_OK);
    usleep(WAIT_ASYNC_EXEC_IN_US);
    WSRect requestRect = sceneSession->GetSessionRequestRect();
    EXPECT_EQ(requestRect.width_, expectedRect.width_);
    EXPECT_EQ(requestRect.height_, expectedRect.height_);
    EXPECT_LT(requestRect.width_, OVER_MAX_WIDTH); // over-max width was clamped
    // over-max height clamps to maxHeight
    expectedRect = CalcExpectedResizeRect(ssm_, sceneSession, 1400, OVER_MAX_HEIGHT);
    ASSERT_EQ(ssm_->ResizeById(persistentId, 1400, OVER_MAX_HEIGHT).errCode, WSError::WS_OK);
    usleep(WAIT_ASYNC_EXEC_IN_US);
    requestRect = sceneSession->GetSessionRequestRect();
    EXPECT_EQ(requestRect.width_, expectedRect.width_);
    EXPECT_EQ(requestRect.height_, expectedRect.height_);
    EXPECT_LT(requestRect.height_, OVER_MAX_HEIGHT); // over-max height was clamped
    ssm_->sceneSessionMap_.erase(persistentId);
}

/**
 * @tc.name: ResizeByIdClampToMinSizeLimits
 * @tc.desc: Resize succeeds and requested size clamps to min limits declared by target app
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerMoveResizeTest, ResizeByIdClampToMinSizeLimits, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    MockAccesstokenKit::MockIsSACalling(true);
    WindowUITypeGuard uiTypeGuard(ssm_.GetRefPtr());
    ssm_->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;

    SessionInfo sessionInfo;
    sessionInfo.persistentId_ = MOVE_TEST_WINDOW_ID;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(sessionInfo, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    sceneSession->property_->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    sceneSession->SetSessionState(SessionState::STATE_ACTIVE);
    // The declared min limits must be no smaller than the system min floating size (320vp x 240vp),
    // otherwise the effective min is raised to the system min. 900x1000 is above the system min on
    // common densities, so the declared min is the binding one.
    constexpr uint32_t MIN_WIDTH = 900;
    constexpr uint32_t MIN_HEIGHT = 1000;
    sceneSession->property_->SetWindowLimits(
        WindowLimits(static_cast<uint32_t>(INT32_MAX), static_cast<uint32_t>(INT32_MAX),
            MIN_WIDTH, MIN_HEIGHT, FLT_MAX, 0.0f));
    int32_t persistentId = sceneSession->GetPersistentId();
    ssm_->sceneSessionMap_.insert({ persistentId, sceneSession });
    constexpr int32_t BELOW_MIN_WIDTH = 700;
    constexpr int32_t BELOW_MIN_HEIGHT = 800;
    // below-min width clamps to minWidth, height within limits stays as requested
    WSRect expectedRect = CalcExpectedResizeRect(ssm_, sceneSession, BELOW_MIN_WIDTH, 1200);
    ASSERT_EQ(ssm_->ResizeById(persistentId, BELOW_MIN_WIDTH, 1200).errCode, WSError::WS_OK);
    usleep(WAIT_ASYNC_EXEC_IN_US);
    WSRect requestRect = sceneSession->GetSessionRequestRect();
    EXPECT_EQ(requestRect.width_, expectedRect.width_);
    EXPECT_EQ(requestRect.height_, expectedRect.height_);
    EXPECT_GT(requestRect.width_, BELOW_MIN_WIDTH); // below-min width was clamped
    // below-min height clamps to minHeight
    expectedRect = CalcExpectedResizeRect(ssm_, sceneSession, 1200, BELOW_MIN_HEIGHT);
    ASSERT_EQ(ssm_->ResizeById(persistentId, 1200, BELOW_MIN_HEIGHT).errCode, WSError::WS_OK);
    usleep(WAIT_ASYNC_EXEC_IN_US);
    requestRect = sceneSession->GetSessionRequestRect();
    EXPECT_EQ(requestRect.width_, expectedRect.width_);
    EXPECT_EQ(requestRect.height_, expectedRect.height_);
    EXPECT_GT(requestRect.height_, BELOW_MIN_HEIGHT); // below-min height was clamped
    ssm_->sceneSessionMap_.erase(persistentId);
}

/**
 * @tc.name: ResizeByIdWithinSizeLimits
 * @tc.desc: Resize succeeds when requested size is within declared limits (boundary inclusive)
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerMoveResizeTest, ResizeByIdWithinSizeLimits, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    MockAccesstokenKit::MockIsSACalling(true);
    WindowUITypeGuard uiTypeGuard(ssm_.GetRefPtr());
    ssm_->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;

    SessionInfo sessionInfo;
    sessionInfo.persistentId_ = MOVE_TEST_WINDOW_ID;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(sessionInfo, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    sceneSession->property_->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    sceneSession->SetSessionState(SessionState::STATE_ACTIVE);
    // Keep the declared limits inside the system floating-window bounds so the effective limits
    // equal the declared ones and the boundary request is accepted unchanged.
    constexpr uint32_t MIN_WIDTH = 900;
    constexpr uint32_t MIN_HEIGHT = 1000;
    constexpr uint32_t MAX_WIDTH = 1500;
    constexpr uint32_t MAX_HEIGHT = 1600;
    sceneSession->property_->SetWindowLimits(WindowLimits(MAX_WIDTH, MAX_HEIGHT, MIN_WIDTH, MIN_HEIGHT,
        FLT_MAX, 0.0f));
    int32_t persistentId = sceneSession->GetPersistentId();
    ssm_->sceneSessionMap_.insert({ persistentId, sceneSession });
    // boundary values (equal to max) must pass
    ASSERT_EQ(ssm_->ResizeById(persistentId, MAX_WIDTH, MAX_HEIGHT).errCode,
        WSError::WS_OK);
    ssm_->sceneSessionMap_.erase(persistentId);
}

/**
 * @tc.name: ResizeByIdFixedAspectRatio
 * @tc.desc: Resize a window declaring a fixed aspect ratio, size converges to the ratio and limits
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerMoveResizeTest, ResizeByIdFixedAspectRatio, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    MockAccesstokenKit::MockIsSACalling(true);
    WindowUITypeGuard uiTypeGuard(ssm_.GetRefPtr());
    ssm_->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;

    SessionInfo sessionInfo;
    sessionInfo.persistentId_ = MOVE_TEST_WINDOW_ID;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(sessionInfo, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    sceneSession->property_->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    sceneSession->SetSessionState(SessionState::STATE_ACTIVE);
    // Limits must stay valid after merging with the system floating-window bounds, and the declared
    // min width/height must be large enough that the decoration-adjusted layout size stays positive
    // (a tiny min height such as 1px makes SetAspectRatio reject the ratio as INVALID_PARAM).
    // 2000x1900 with min 200x200 satisfies both.
    constexpr uint32_t MAX_WIDTH = 2000;
    constexpr uint32_t MAX_HEIGHT = 1900;
    constexpr uint32_t MIN_WIDTH = 200;
    constexpr uint32_t MIN_HEIGHT = 200;
    sceneSession->property_->SetWindowLimits(
        WindowLimits(MAX_WIDTH, MAX_HEIGHT, MIN_WIDTH, MIN_HEIGHT, FLT_MAX, 0.0f));
    WSRect curRect = { MOVE_TEST_POS_X, MOVE_TEST_POS_Y, 800, 600 };
    sceneSession->SetSessionRect(curRect);
    ASSERT_EQ(WSError::WS_OK, sceneSession->SetAspectRatio(1.0f));
    int32_t persistentId = sceneSession->GetPersistentId();
    ssm_->sceneSessionMap_.insert({ persistentId, sceneSession });
    // The aspect ratio correction depends on the window decoration (title bar), which is density
    // dependent, so derive the expected rect from the effective-limit contract.
    WSRect expectedRect = CalcExpectedResizeRect(ssm_, sceneSession, 800, 600);
    ASSERT_EQ(ssm_->ResizeById(persistentId, 800, 600).errCode, WSError::WS_OK);
    usleep(WAIT_ASYNC_EXEC_IN_US);
    WSRect requestRect = sceneSession->GetSessionRequestRect();
    EXPECT_EQ(requestRect.width_, expectedRect.width_);
    EXPECT_EQ(requestRect.height_, expectedRect.height_);
    ssm_->sceneSessionMap_.erase(persistentId);
}

/**
 * @tc.name: ResizeByIdFixSizeByRatioLimits
 * @tc.desc: Resize beyond ratio limits follows min/max ratio when one dimension is pinned by limits
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerMoveResizeTest, ResizeByIdFixSizeByRatioLimits, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    MockAccesstokenKit::MockIsSACalling(true);
    WindowUITypeGuard uiTypeGuard(ssm_.GetRefPtr());
    ssm_->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;

    SessionInfo sessionInfo;
    sessionInfo.persistentId_ = MOVE_TEST_WINDOW_ID;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(sessionInfo, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    sceneSession->property_->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    sceneSession->SetSessionState(SessionState::STATE_ACTIVE);
    // width pinned to PINNED_WIDTH by minWidth == maxWidth, maxRatio 1.0 forces height to follow.
    // PINNED_WIDTH must be above the system min width (320vp) so the pinned range survives the
    // merge with the system floating-window bounds; 1200 stays pinned on common densities.
    constexpr uint32_t PINNED_WIDTH = 1200;
    constexpr uint32_t MIN_HEIGHT = 1000;
    sceneSession->property_->SetWindowLimits(WindowLimits(PINNED_WIDTH, 1900, PINNED_WIDTH, MIN_HEIGHT,
        1.0f, 0.0f));
    int32_t persistentId = sceneSession->GetPersistentId();
    ssm_->sceneSessionMap_.insert({ persistentId, sceneSession });
    // clamped ratio 1200/1000 = 1.2 exceeds maxRatio 1.0, pinned width keeps 1200, height follows ratio
    WSRect expectedRect = CalcExpectedResizeRect(ssm_, sceneSession, 1400, 600);
    ASSERT_EQ(ssm_->ResizeById(persistentId, 1400, 600).errCode, WSError::WS_OK);
    usleep(WAIT_ASYNC_EXEC_IN_US);
    WSRect requestRect = sceneSession->GetSessionRequestRect();
    EXPECT_EQ(requestRect.width_, expectedRect.width_);
    EXPECT_EQ(requestRect.height_, expectedRect.height_);
    // maxRatio 1.0 with a pinned width forces a square result
    EXPECT_EQ(requestRect.width_, requestRect.height_);
    ssm_->sceneSessionMap_.erase(persistentId);
}

/**
 * @tc.name: ResizeByIdClampEqualToCurrentRect
 * @tc.desc: Resize converges to the current rect, no redundant session rect update is issued
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerMoveResizeTest, ResizeByIdClampEqualToCurrentRect, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    MockAccesstokenKit::MockIsSACalling(true);
    WindowUITypeGuard uiTypeGuard(ssm_.GetRefPtr());
    ssm_->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;

    SessionInfo sessionInfo;
    sessionInfo.persistentId_ = MOVE_TEST_WINDOW_ID;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(sessionInfo, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    sceneSession->property_->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    sceneSession->SetSessionState(SessionState::STATE_ACTIVE);
    // The current rect must be above the system min floating size (320vp x 240vp) so the declared
    // max limits stay valid after merging with the system bounds; 1500x1600 does that on common
    // densities. The over-max request then clamps exactly back to the current rect.
    constexpr int32_t CUR_WIDTH = 1500;
    constexpr int32_t CUR_HEIGHT = 1600;
    WSRect curRect = { MOVE_TEST_POS_X, MOVE_TEST_POS_Y, CUR_WIDTH, CUR_HEIGHT };
    sceneSession->SetSessionRect(curRect);
    sceneSession->property_->SetWindowLimits(
        WindowLimits(static_cast<uint32_t>(CUR_WIDTH), static_cast<uint32_t>(CUR_HEIGHT), 1, 1,
            FLT_MAX, 0.0f));
    int32_t persistentId = sceneSession->GetPersistentId();
    ssm_->sceneSessionMap_.insert({ persistentId, sceneSession });
    WSRect requestRectBefore = sceneSession->GetSessionRequestRect();
    // Sanity: the effective-limit clamp of the over-max request must land exactly on the current rect.
    WSRect expectedRect = CalcExpectedResizeRect(ssm_, sceneSession, CUR_WIDTH + 200, CUR_HEIGHT + 200);
    EXPECT_EQ(expectedRect.width_, CUR_WIDTH);
    EXPECT_EQ(expectedRect.height_, CUR_HEIGHT);
    // over-max request clamps back to the current rect: early return, request rect stays untouched
    ASSERT_EQ(ssm_->ResizeById(persistentId, CUR_WIDTH + 200, CUR_HEIGHT + 200).errCode, WSError::WS_OK);
    usleep(WAIT_ASYNC_EXEC_IN_US);
    WSRect requestRect = sceneSession->GetSessionRequestRect();
    EXPECT_EQ(requestRect.width_, requestRectBefore.width_);
    EXPECT_EQ(requestRect.height_, requestRectBefore.height_);
    // no redundant update was issued, so the request rect is not the raw over-max request
    EXPECT_NE(requestRect.width_, CUR_WIDTH + 200);
    // current rect keeps position and size
    WSRect sessionRect = sceneSession->GetSessionRect();
    EXPECT_EQ(sessionRect.width_, CUR_WIDTH);
    EXPECT_EQ(sessionRect.height_, CUR_HEIGHT);
    ssm_->sceneSessionMap_.erase(persistentId);
}
} // namespace Rosen
} // namespace OHOS
