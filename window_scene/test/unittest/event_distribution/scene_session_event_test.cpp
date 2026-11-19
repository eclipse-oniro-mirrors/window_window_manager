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

#include <gtest/gtest.h>
#include "libxml/parser.h"
#include "libxml/tree.h"
#include "session/host/include/scene_session.h"
#include "session/host/include/zidl/session_interface.h"
#include "mock/mock_accesstoken_kit.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {
class SceneSessionEventTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;
    void ExpectSkipPointerInterceptFlag(const std::vector<sptr<SceneSession>>& sessions, bool expected);
private:
    static constexpr uint32_t WAIT_SYNC_IN_NS = 200000;
};

void SceneSessionEventTest::SetUpTestCase() {}

void SceneSessionEventTest::TearDownTestCase() {}

void SceneSessionEventTest::SetUp() {}

void SceneSessionEventTest::TearDown() {}

void SceneSessionEventTest::ExpectSkipPointerInterceptFlag(
    const std::vector<sptr<SceneSession>>& sessions, bool expected)
{
    for (const auto& session : sessions) {
        ASSERT_NE(nullptr, session);
        EXPECT_EQ(expected,
            session->GetSessionInfoAdvancedFeatureFlag(ADVANCED_FEATURE_BIT_SKIP_POINTER_EVENT_INTERCEPT));
    }
}

namespace {
/**
 * @tc.name: LockCursor
 * @tc.desc: LockCursor
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionEventTest, LockCursor, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "LockCursor";
    info.bundleName_ = "LockCursor";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    std::vector<int32_t> parameters;

    // The test does not have the permission
    MockAccesstokenKit::MockAccessTokenKitRet(-1);
    auto ret = sceneSession->LockCursor(parameters);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_PERMISSION);

    // Test CheckParameters: The format is incorrect(size<1).
    MockAccesstokenKit::MockAccessTokenKitRet(0);
    ret = sceneSession->LockCursor(parameters);
    EXPECT_EQ(ret, WMError::WM_ERROR_ILLEGAL_PARAM);
    
    // Test CheckParameters: The format is incorrect(length error).
    parameters.emplace_back(LOCK_CURSOR_LENGTH + 1);
    ret = sceneSession->LockCursor(parameters);
    EXPECT_EQ(ret, WMError::WM_ERROR_ILLEGAL_PARAM);

    // Test CheckParameters: The format is incorrect(size error).
    parameters.clear();
    parameters.emplace_back(LOCK_CURSOR_LENGTH);
    ret = sceneSession->LockCursor(parameters);
    EXPECT_EQ(ret, WMError::WM_ERROR_ILLEGAL_PARAM);

    // Test：session is null
    parameters.clear();
    parameters.emplace_back(LOCK_CURSOR_LENGTH);
    parameters.emplace_back(1);
    parameters.emplace_back(1);
    sceneSession->persistentId_ = 2;
    ret = sceneSession->LockCursor(parameters);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_SESSION);

    // test normal process
    parameters.clear();
    parameters.emplace_back(LOCK_CURSOR_LENGTH);
    parameters.emplace_back(1);
    parameters.emplace_back(1);
    sceneSession->persistentId_ = 1;
    ret = sceneSession->LockCursor(parameters);
    EXPECT_EQ(ret, WMError::WM_OK);

    // test normal process
    parameters.clear();
    parameters.emplace_back(LOCK_CURSOR_LENGTH);
    parameters.emplace_back(1);
    parameters.emplace_back(0);
    ret = sceneSession->LockCursor(parameters);
    EXPECT_EQ(ret, WMError::WM_OK);
}

/**
 * @tc.name: UnlockCursor
 * @tc.desc: UnlockCursor
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionEventTest, UnlockCursor, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "UnlockCursor";
    info.bundleName_ = "UnlockCursor";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    std::vector<int32_t> parameters;

    // The test does not have the permission.
    MockAccesstokenKit::MockAccessTokenKitRet(-1);
    auto ret = sceneSession->UnlockCursor(parameters);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_PERMISSION);

    // test CheckParameters: The format is incorrect(size<1).
    MockAccesstokenKit::MockAccessTokenKitRet(0);
    ret = sceneSession->UnlockCursor(parameters);
    EXPECT_EQ(ret, WMError::WM_ERROR_ILLEGAL_PARAM);
    
    // Test CheckParameters: The format is incorrect(length error).
    parameters.emplace_back(UNLOCK_CURSOR_LENGTH + 1);
    ret = sceneSession->UnlockCursor(parameters);
    EXPECT_EQ(ret, WMError::WM_ERROR_ILLEGAL_PARAM);

    // Test CheckParameters: The format is incorrect(size error).
    parameters.clear();
    parameters.emplace_back(UNLOCK_CURSOR_LENGTH);
    ret = sceneSession->UnlockCursor(parameters);
    EXPECT_EQ(ret, WMError::WM_ERROR_ILLEGAL_PARAM);

    // Test: session is null.
    parameters.clear();
    parameters.emplace_back(UNLOCK_CURSOR_LENGTH);
    parameters.emplace_back(1);
    sceneSession->persistentId_ = 2;
    ret = sceneSession->UnlockCursor(parameters);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_SESSION);

    // test normal process
    parameters.clear();
    parameters.emplace_back(UNLOCK_CURSOR_LENGTH);
    parameters.emplace_back(1);
    sceneSession->persistentId_ = 1;
    ret = sceneSession->UnlockCursor(parameters);
    EXPECT_EQ(ret, WMError::WM_OK);

    // test normal process(repeat)
    parameters.clear();
    parameters.emplace_back(UNLOCK_CURSOR_LENGTH);
    parameters.emplace_back(1);
    ret = sceneSession->UnlockCursor(parameters);
    EXPECT_EQ(ret, WMError::WM_OK);
}

/**
 * @tc.name: SetReceiveDragEventEnabled
 * @tc.desc: SetReceiveDragEventEnabled
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionEventTest, SetReceiveDragEventEnabled, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetReceiveDragEventEnabled";
    info.bundleName_ = "SetReceiveDragEventEnabled";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    std::vector<int32_t> parameters;

    // Test CheckParameters: The format is incorrect(size<1).
    MockAccesstokenKit::MockAccessTokenKitRet(0);
    auto ret = sceneSession->SetReceiveDragEventEnabled(parameters);
    EXPECT_EQ(ret, WMError::WM_ERROR_ILLEGAL_PARAM);
    
    // Test CheckParameters: The format is incorrect(length error).
    parameters.emplace_back(SET_RECEIVE_DRAG_EVENT_LENGTH + 1);
    ret = sceneSession->SetReceiveDragEventEnabled(parameters);
    EXPECT_EQ(ret, WMError::WM_ERROR_ILLEGAL_PARAM);

    // Test CheckParameters: The format is incorrect(size error).
    parameters.clear();
    parameters.emplace_back(SET_RECEIVE_DRAG_EVENT_LENGTH);
    ret = sceneSession->SetReceiveDragEventEnabled(parameters);
    EXPECT_EQ(ret, WMError::WM_ERROR_ILLEGAL_PARAM);

    // test normal process
    parameters.clear();
    parameters.emplace_back(SET_RECEIVE_DRAG_EVENT_LENGTH);
    parameters.emplace_back(1);
    sceneSession->persistentId_ = 1;
    ret = sceneSession->SetReceiveDragEventEnabled(parameters);
    EXPECT_EQ(ret, WMError::WM_OK);

    // test normal process
    parameters.clear();
    parameters.emplace_back(SET_RECEIVE_DRAG_EVENT_LENGTH);
    parameters.emplace_back(0);
    sceneSession->persistentId_ = 1;
    ret = sceneSession->SetReceiveDragEventEnabled(parameters);
    EXPECT_EQ(ret, WMError::WM_OK);
}

/**
 * @tc.name: SetSeparationTouchEnabled
 * @tc.desc: SetSeparationTouchEnabled
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionEventTest, SetSeparationTouchEnabled, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetSeparationTouchEnabled";
    info.bundleName_ = "SetSeparationTouchEnabled";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    std::vector<int32_t> parameters;

    // Test CheckParameters: The format is incorrect(size<1).
    MockAccesstokenKit::MockAccessTokenKitRet(0);
    auto ret = sceneSession->SetSeparationTouchEnabled(parameters);
    EXPECT_EQ(ret, WMError::WM_ERROR_ILLEGAL_PARAM);
    
    // Test CheckParameters: The format is incorrect(length error).
    parameters.emplace_back(WINDOW_SEPARATION_TOUCH_ENABLED_LENGTH + 1);
    ret = sceneSession->SetSeparationTouchEnabled(parameters);
    EXPECT_EQ(ret, WMError::WM_ERROR_ILLEGAL_PARAM);

    // Test CheckParameters: The format is incorrect(size error).
    parameters.clear();
    parameters.emplace_back(WINDOW_SEPARATION_TOUCH_ENABLED_LENGTH);
    ret = sceneSession->SetSeparationTouchEnabled(parameters);
    EXPECT_EQ(ret, WMError::WM_ERROR_ILLEGAL_PARAM);

    // test normal process
    parameters.clear();
    parameters.emplace_back(WINDOW_SEPARATION_TOUCH_ENABLED_LENGTH);
    parameters.emplace_back(1);
    sceneSession->persistentId_ = 1;
    ret = sceneSession->SetSeparationTouchEnabled(parameters);
    EXPECT_EQ(ret, WMError::WM_OK);

    // test normal process
    parameters.clear();
    parameters.emplace_back(WINDOW_SEPARATION_TOUCH_ENABLED_LENGTH);
    parameters.emplace_back(0);
    sceneSession->persistentId_ = 1;
    ret = sceneSession->SetSeparationTouchEnabled(parameters);
    EXPECT_EQ(ret, WMError::WM_OK);
}

/**
 * @tc.name: SetPointerInterceptable
 * @tc.desc: SetPointerInterceptable
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionEventTest, SetPointerInterceptable, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetPointerInterceptable";
    info.bundleName_ = "SetPointerInterceptable";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    std::vector<int32_t> parameters;

    // The caller is not a system caller.
    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockIsSystemApp(false);
    auto ret = sceneSession->SetPointerInterceptable(parameters);
    EXPECT_EQ(ret, WMError::WM_ERROR_NOT_SYSTEM_APP);
    MockAccesstokenKit::ChangeMockStateToInit();

    // Test CheckParameters: The format is incorrect(size<1).
    ret = sceneSession->SetPointerInterceptable(parameters);
    EXPECT_EQ(ret, WMError::WM_ERROR_ILLEGAL_PARAM);

    // Test CheckParameters: The format is incorrect(length error).
    parameters.emplace_back(SET_POINTER_EVENT_INTERCEPTABLE_LENGTH + 1);
    ret = sceneSession->SetPointerInterceptable(parameters);
    EXPECT_EQ(ret, WMError::WM_ERROR_ILLEGAL_PARAM);

    // Test CheckParameters: The format is incorrect(size error).
    parameters.clear();
    parameters.emplace_back(SET_POINTER_EVENT_INTERCEPTABLE_LENGTH);
    ret = sceneSession->SetPointerInterceptable(parameters);
    EXPECT_EQ(ret, WMError::WM_ERROR_ILLEGAL_PARAM);

    // Test: The windowId does not match.
    parameters.clear();
    parameters.emplace_back(SET_POINTER_EVENT_INTERCEPTABLE_LENGTH);
    parameters.emplace_back(2);
    parameters.emplace_back(1);
    sceneSession->persistentId_ = 1;
    ret = sceneSession->SetPointerInterceptable(parameters);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_SESSION);

    // test normal process: pointer event can be intercepted.
    parameters.clear();
    parameters.emplace_back(SET_POINTER_EVENT_INTERCEPTABLE_LENGTH);
    parameters.emplace_back(1);
    parameters.emplace_back(1);
    sceneSession->persistentId_ = 1;
    ret = sceneSession->SetPointerInterceptable(parameters);
    EXPECT_EQ(ret, WMError::WM_OK);
    EXPECT_FALSE(sceneSession->GetSessionInfoAdvancedFeatureFlag(
        ADVANCED_FEATURE_BIT_SKIP_POINTER_EVENT_INTERCEPT));

    // test normal process: pointer event can not be intercepted.
    parameters.clear();
    parameters.emplace_back(SET_POINTER_EVENT_INTERCEPTABLE_LENGTH);
    parameters.emplace_back(1);
    parameters.emplace_back(0);
    ret = sceneSession->SetPointerInterceptable(parameters);
    EXPECT_EQ(ret, WMError::WM_OK);
    EXPECT_TRUE(sceneSession->GetSessionInfoAdvancedFeatureFlag(
        ADVANCED_FEATURE_BIT_SKIP_POINTER_EVENT_INTERCEPT));
}

/**
 * @tc.name: SetPointerInterceptableSyncToSubSessions
 * @tc.desc: SetPointerInterceptable syncs the flag to sub windows and dialogs
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionEventTest, SetPointerInterceptableSyncToSubSessions, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetPointerInterceptableSyncToSubSessions";
    info.bundleName_ = "SetPointerInterceptableSyncToSubSessions";
    sptr<SceneSession::SpecificSessionCallback> specificSessionCb =
        sptr<SceneSession::SpecificSessionCallback>::MakeSptr();
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, specificSessionCb);
    sptr<SceneSession> subSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<SceneSession> dialogSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<SceneSession> dialogSubSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->persistentId_ = 1;
    subSession->persistentId_ = 2;
    dialogSession->persistentId_ = 3;
    dialogSubSession->persistentId_ = 4;
    subSession->SetParentSession(sceneSession);
    dialogSession->SetParentSession(sceneSession);
    dialogSubSession->SetParentSession(dialogSession);
    sceneSession->AddSubSession(subSession);
    dialogSession->AddSubSession(dialogSubSession);
    sceneSession->BindDialogToParentSession(dialogSession);
    specificSessionCb->onGetSceneSessionByIdCallback_ = [&dialogSession](int32_t sessionId) -> sptr<SceneSession> {
        if (dialogSession != nullptr && dialogSession->GetPersistentId() == sessionId) {
            return dialogSession;
        }
        return nullptr;
    };
    std::vector<sptr<SceneSession>> sessions = { sceneSession, subSession, dialogSession, dialogSubSession };

    // test normal process: pointer event can not be intercepted, the sub sessions follow the parent.
    std::vector<int32_t> parameters;
    parameters.emplace_back(SET_POINTER_EVENT_INTERCEPTABLE_LENGTH);
    parameters.emplace_back(1);
    parameters.emplace_back(0);
    auto ret = sceneSession->SetPointerInterceptable(parameters);
    EXPECT_EQ(ret, WMError::WM_OK);
    ExpectSkipPointerInterceptFlag(sessions, true);

    // test normal process: pointer event can be intercepted, the sub sessions follow the parent as well.
    parameters.clear();
    parameters.emplace_back(SET_POINTER_EVENT_INTERCEPTABLE_LENGTH);
    parameters.emplace_back(1);
    parameters.emplace_back(1);
    ret = sceneSession->SetPointerInterceptable(parameters);
    EXPECT_EQ(ret, WMError::WM_OK);
    ExpectSkipPointerInterceptFlag(sessions, false);
}

/**
 * @tc.name: SetPointerInterceptableSyncToToastSession
 * @tc.desc: SetPointerInterceptable syncs the flag to toast windows
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionEventTest, SetPointerInterceptableSyncToToastSession, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetPointerInterceptableSyncToToastSession";
    info.bundleName_ = "SetPointerInterceptableSyncToToastSession";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<SceneSession> toastSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->persistentId_ = 1;
    toastSession->persistentId_ = 2;
    toastSession->SetParentSession(sceneSession);
    sceneSession->AddToastSession(toastSession);
    std::vector<sptr<SceneSession>> sessions = { sceneSession, toastSession };

    // test normal process: pointer event can not be intercepted, the toast follows the parent.
    std::vector<int32_t> parameters;
    parameters.emplace_back(SET_POINTER_EVENT_INTERCEPTABLE_LENGTH);
    parameters.emplace_back(1);
    parameters.emplace_back(0);
    auto ret = sceneSession->SetPointerInterceptable(parameters);
    EXPECT_EQ(ret, WMError::WM_OK);
    ExpectSkipPointerInterceptFlag(sessions, true);

    // test normal process: pointer event can be intercepted, the toast follows the parent as well.
    parameters.clear();
    parameters.emplace_back(SET_POINTER_EVENT_INTERCEPTABLE_LENGTH);
    parameters.emplace_back(1);
    parameters.emplace_back(1);
    ret = sceneSession->SetPointerInterceptable(parameters);
    EXPECT_EQ(ret, WMError::WM_OK);
    ExpectSkipPointerInterceptFlag(sessions, false);
}

/**
 * @tc.name: SetPointerInterceptableInheritedByLaterSubSession
 * @tc.desc: A later sub session inherits the flag on attach, and takes the new parent's flag on reparent
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionEventTest, SetPointerInterceptableInheritedByLaterSubSession, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetPointerInterceptableInheritedByLaterSubSession";
    info.bundleName_ = "SetPointerInterceptableInheritedByLaterSubSession";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->persistentId_ = 1;
    std::vector<int32_t> parameters;
    parameters.emplace_back(SET_POINTER_EVENT_INTERCEPTABLE_LENGTH);
    parameters.emplace_back(1);
    parameters.emplace_back(0);
    auto ret = sceneSession->SetPointerInterceptable(parameters);
    EXPECT_EQ(ret, WMError::WM_OK);
    EXPECT_TRUE(sceneSession->GetSessionInfoAdvancedFeatureFlag(
        ADVANCED_FEATURE_BIT_SKIP_POINTER_EVENT_INTERCEPT));

    // The child window is created later, it inherits the flag when it attaches to the parent.
    sptr<SceneSession> subSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    subSession->persistentId_ = 2;
    EXPECT_FALSE(subSession->GetSessionInfoAdvancedFeatureFlag(
        ADVANCED_FEATURE_BIT_SKIP_POINTER_EVENT_INTERCEPT));
    subSession->SetParentSession(sceneSession);
    EXPECT_TRUE(subSession->GetSessionInfoAdvancedFeatureFlag(
        ADVANCED_FEATURE_BIT_SKIP_POINTER_EVENT_INTERCEPT));

    // Reparenting replaces the flag with the one of the new parent instead of keeping the old value.
    sptr<SceneSession> newParentSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    newParentSession->persistentId_ = 3;
    subSession->SetParentSession(newParentSession);
    EXPECT_FALSE(subSession->GetSessionInfoAdvancedFeatureFlag(
        ADVANCED_FEATURE_BIT_SKIP_POINTER_EVENT_INTERCEPT));
}

/**
 * @tc.name: SetPointerInterceptableWithInvalidSubSessions
 * @tc.desc: SetPointerInterceptable skips null sub/toast sessions and a dialog that can not be found
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionEventTest, SetPointerInterceptableWithInvalidSubSessions, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "SetPointerInterceptableWithInvalidSubSessions";
    info.bundleName_ = "SetPointerInterceptableWithInvalidSubSessions";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<SceneSession> subSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<SceneSession> dialogSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->persistentId_ = 1;
    subSession->persistentId_ = 2;
    dialogSession->persistentId_ = 3;
    sceneSession->AddSubSession(subSession);
    sceneSession->BindDialogToParentSession(dialogSession);
    // Cover the defensive branches: a null sub session, a null toast session,
    // and a dialog that the parent can not look up.
    sceneSession->subSession_.push_back(nullptr);
    sceneSession->dialogVec_.push_back(nullptr);
    sceneSession->toastSession_.push_back(nullptr);

    std::vector<int32_t> parameters;
    parameters.emplace_back(SET_POINTER_EVENT_INTERCEPTABLE_LENGTH);
    parameters.emplace_back(1);
    parameters.emplace_back(0);
    auto ret = sceneSession->SetPointerInterceptable(parameters);
    EXPECT_EQ(ret, WMError::WM_OK);
    EXPECT_TRUE(sceneSession->GetSessionInfoAdvancedFeatureFlag(
        ADVANCED_FEATURE_BIT_SKIP_POINTER_EVENT_INTERCEPT));
    EXPECT_TRUE(subSession->GetSessionInfoAdvancedFeatureFlag(
        ADVANCED_FEATURE_BIT_SKIP_POINTER_EVENT_INTERCEPT));
    EXPECT_TRUE(dialogSession->GetSessionInfoAdvancedFeatureFlag(
        ADVANCED_FEATURE_BIT_SKIP_POINTER_EVENT_INTERCEPT));
}

/**
 * @tc.name: RecoverWindowEffect
 * @tc.desc: RecoverWindowEffect
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionEventTest, RecoverWindowEffect, TestSize.Level1)
{
    SessionInfo info;
    info.abilityName_ = "RecoverWindowEffect";
    info.bundleName_ = "RecoverWindowEffect";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    NotifyRecoverWindowEffectFunc func;
    session->RegisterRecoverWindowEffectCallback(std::move(func));
    EXPECT_EQ(WSError::WS_OK, session->RecoverWindowEffect(true, true));

    func = [](bool recoverCorner, bool recoverShadow) { return; };
    session->RegisterRecoverWindowEffectCallback(std::move(func));
    EXPECT_EQ(WSError::WS_OK, session->RecoverWindowEffect(true, true));
    usleep(WAIT_SYNC_IN_NS);
}
} // namespace
} // namespace Rosen
} // namespace OHOS
