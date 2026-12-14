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

#include <ability_manager_client.h>
#include <session_info.h>

#include "iremote_object_mocker.h"
#include "iremote_session_manager_mocker.h"
#include "parameters.h"
#include "session_manager.h"
#include "session_manager/include/zidl/scene_session_manager_lite_proxy.h"
#include "session_manager_lite.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {
class SessionManagerTest : public Test {
public:
    void SetUp() override;
    void TearDown() override;
};

void SessionManagerTest::SetUp()
{
    OHOS::system::SetParameter("persist.dms.concurrentuser", "true");
}

void SessionManagerTest::TearDown()
{
    OHOS::system::SetParameter("persist.dms.concurrentuser", "false");
}

/**
 * @tc.name: OnWMSConnectionChangedCallback
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionManagerTest, OnWMSConnectionChangedCallback, Function | SmallTest | Level2)
{
    sptr<SessionManager> sm = &SessionManager::GetInstance(100);
    ASSERT_NE(nullptr, sm);
    bool funcInvoked = false;
    sm->wmsConnectionChangedFunc_ = [&](int32_t userId, int32_t screenId, bool isConnected, int32_t pid) {
        funcInvoked = true;
    };
    sm->OnWMSConnectionChangedCallback(101, DEFAULT_SCREEN_ID, true, INVALID_PID);
    sm->wmsConnectionChangedFunc_ = nullptr;
    ASSERT_EQ(funcInvoked, true);
}

/**
 * @tc.name: OnWMSConnectionChanged1
 * @tc.desc: wms disconnected
 * @tc.type: FUNC
 */
HWTEST_F(SessionManagerTest, OnWMSConnectionChanged1, Function | SmallTest | Level2)
{
    sptr<SessionManager> sm = &SessionManager::GetInstance(100);
    sptr<ISessionManagerService> sessionManagerService;
    sm->isWMSConnected_ = true;
    sm->currentServer_.userId = 100;
    sm->OnWMSConnectionChanged(100, DEFAULT_SCREEN_ID, false,
        INVALID_PID, INVALID_USER_ID, INVALID_PID, sessionManagerService);
    ASSERT_EQ(sm->isWMSConnected_, false);

    sm->currentServer_.userId = 101;
    sm->isWMSConnected_ = true;
    sm->OnWMSConnectionChanged(100, DEFAULT_SCREEN_ID, false,
        INVALID_PID, INVALID_USER_ID, INVALID_PID, sessionManagerService);
    ASSERT_EQ(sm->isWMSConnected_, false);
}

/**
 * @tc.name: OnWMSConnectionChanged2
 * @tc.desc: wms connected
 * @tc.type: FUNC
 */
HWTEST_F(SessionManagerTest, OnWMSConnectionChanged2, Function | SmallTest | Level2)
{
    sptr<SessionManager> sm = &SessionManager::GetInstance(100);
    sptr<ISessionManagerService> sessionManagerService;
    sm->isWMSConnected_ = false;
    sm->currentServer_.userId = INVALID_USER_ID;
    sm->OnWMSConnectionChanged(100, DEFAULT_SCREEN_ID, true,
        INVALID_PID, INVALID_USER_ID, INVALID_PID, sessionManagerService);
    ASSERT_EQ(sm->isWMSConnected_, true);

    // user switch
    sm->currentServer_.userId = 100;
    sm->isWMSConnected_ = true;
    sm->OnWMSConnectionChanged(101, DEFAULT_SCREEN_ID, true, INVALID_PID, 100, INVALID_PID, sessionManagerService);
    ASSERT_EQ(sm->isWMSConnected_, true);
}

/**
 * @tc.name: RegisterUserSwitchListener
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionManagerTest, RegisterUserSwitchListener, Function | SmallTest | Level2)
{
    sptr<SessionManager> sm = &SessionManager::GetInstance(100);
    sm->RegisterUserSwitchListener(nullptr);
    ASSERT_EQ(sm->userSwitchCallbackFunc_, nullptr);

    sm->RegisterUserSwitchListener([]() {});
    ASSERT_NE(sm->userSwitchCallbackFunc_, nullptr);
}

/**
 * @tc.name: OnUserSwitch
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionManagerTest, OnUserSwitch, Function | SmallTest | Level2)
{
    sptr<SessionManager> sm = &SessionManager::GetInstance(100);
    ASSERT_NE(nullptr, sm);

    // register the callback before triggering OnUserSwitch so we can observe whether it fires
    bool funInvoked = false;
    sm->userSwitchCallbackFunc_ = [&]() { funInvoked = true; };

    // branch 1: null service -> scene proxy stays null -> callback not invoked
    sm->OnUserSwitch(nullptr);
    ASSERT_EQ(nullptr, sm->sessionManagerServiceProxy_);
    EXPECT_FALSE(funInvoked);

    // branch 2: valid service -> scene session manager proxy is created -> callback invoked.
    auto service = sptr<IRemoteSessionManagerMocker>::MakeSptr();
    ASSERT_NE(nullptr, service);
    auto remote = sptr<IRemoteObjectMocker>::MakeSptr();
    ASSERT_NE(nullptr, remote);
    // Reference SceneSessionManagerProxy so its object file is linked into this test binary and its
    // BrokerDelegator is registered. Otherwise iface_cast<ISceneSessionManager> returns nullptr here
    // (the proxy is pulled from the static lib on demand) and the callback never fires.
    auto sceneProxy = sptr<SceneSessionManagerProxy>::MakeSptr(remote);
    ASSERT_NE(nullptr, sceneProxy);
    EXPECT_CALL(*service, GetSceneSessionManager()).Times(AtLeast(1)).WillRepeatedly(Return(remote));
    sm->OnUserSwitch(service);
    EXPECT_TRUE(funInvoked);

    // branch 3: callback not registered -> must not crash
    sm->userSwitchCallbackFunc_ = nullptr;
    sm->OnUserSwitch(service);

    sm->ClearSessionManagerProxy();
}

/**
 * @tc.name: RegisterWMSConnectionChangedListener
 * @tc.desc: WMSConnectionChangedCallbackFunc is null
 * @tc.type: FUNC
 */
HWTEST_F(SessionManagerTest, RegisterWMSConnectionChangedListener, Function | SmallTest | Level2)
{
    sptr<SessionManager> sm = &SessionManager::GetInstance(100);
    auto ret = sm->RegisterWMSConnectionChangedListener(nullptr);
    ASSERT_EQ(WMError::WM_ERROR_NULLPTR, ret);
}

/**
 * @tc.name: RegisterWMSConnectionChangedListener1
 * @tc.desc: normal test
 * @tc.type: FUNC
 */
HWTEST_F(SessionManagerTest, RegisterWMSConnectionChangedListener1, Function | SmallTest | Level2)
{
    sptr<SessionManager> sm = &SessionManager::GetInstance(100);
    // Pre-seed the mock proxy so InitMockSMSProxy() short-circuits without querying the real
    // WMS system ability, keeping this test deterministic.
    sptr<IRemoteObject> remoteObject = sptr<IRemoteObjectMocker>::MakeSptr();
    sm->mockSessionManagerServiceProxy_ = iface_cast<IMockSessionManagerInterface>(remoteObject);
    sm->isRecoverListenerRegistered_ = true;
    sm->currentServer_.userId = 100;
    sm->currentServer_.screenId = 0;
    sm->isWMSConnected_ = true;
    auto callbackFunc = [](int32_t userId, int32_t screenId, bool isConnected, int32_t pid) {};
    auto ret = sm->RegisterWMSConnectionChangedListener(callbackFunc);
    ASSERT_EQ(WMError::WM_OK, ret);
}

/**
 * @tc.name: UnregisterWMSConnectionChangedListener
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionManagerTest, UnregisterWMSConnectionChangedListener, Function | SmallTest | Level2)
{
    sptr<SessionManager> sm = &SessionManager::GetInstance(100);
    sptr<IRemoteObject> remoteObject = sptr<IRemoteObjectMocker>::MakeSptr();
    sm->mockSessionManagerServiceProxy_ = iface_cast<IMockSessionManagerInterface>(remoteObject);
    auto ret = sm->UnregisterWMSConnectionChangedListener();
    ASSERT_EQ(WMError::WM_OK, ret);
}

/**
 * @tc.name: OnWMSConnectionChangedGlobalScreenMatch
 * @tc.desc: global instance shouldUpdate=true when screenId matches
 * @tc.type: FUNC
 */
HWTEST_F(SessionManagerTest, OnWMSConnectionChangedGlobalScreenMatch, Function | SmallTest | Level2)
{
    sptr<SessionManager> smGlobal = &SessionManager::GetInstance(INVALID_USER_ID);
    sptr<ISessionManagerService> sms;
    smGlobal->currentServer_ = { 100, 0, 12345 };
    smGlobal->isWMSConnected_ = true;

    smGlobal->OnWMSConnectionChanged(200, 0, true, 23456, 100, 12345, sms);
    EXPECT_EQ(smGlobal->currentServer_.userId, 200);
    EXPECT_EQ(smGlobal->currentServer_.screenId, 0);
    EXPECT_EQ(smGlobal->isWMSConnected_, true);
}

/**
 * @tc.name: OnWMSConnectionChangedGlobalScreenMismatch
 * @tc.desc: global instance shouldUpdate=false when screenId doesn't match
 * @tc.type: FUNC
 */
HWTEST_F(SessionManagerTest, OnWMSConnectionChangedGlobalScreenMismatch, Function | SmallTest | Level2)
{
    sptr<SessionManager> smGlobal = &SessionManager::GetInstance(INVALID_USER_ID);
    sptr<ISessionManagerService> sms;
    smGlobal->currentServer_ = { 100, 0, 12345 };
    smGlobal->isWMSConnected_ = true;

    smGlobal->OnWMSConnectionChanged(200, 1, true, 23456, INVALID_USER_ID, INVALID_PID, sms);
    EXPECT_EQ(smGlobal->currentServer_.userId, 100);
    EXPECT_EQ(smGlobal->currentServer_.screenId, 0);
    EXPECT_EQ(smGlobal->isWMSConnected_, true);
}

/**
 * @tc.name: OnWMSConnectionChangedGlobalInitialScreen
 * @tc.desc: global instance shouldUpdate=true when currentServer.screenId=INVALID_SCREEN_ID_INT32
 * @tc.type: FUNC
 */
HWTEST_F(SessionManagerTest, OnWMSConnectionChangedGlobalInitialScreen, Function | SmallTest | Level2)
{
    sptr<SessionManager> smGlobal = &SessionManager::GetInstance(INVALID_USER_ID);
    sptr<ISessionManagerService> sms;
    smGlobal->currentServer_ = { INVALID_USER_ID, INVALID_SCREEN_ID_INT32, INVALID_PID };
    smGlobal->isWMSConnected_ = false;

    smGlobal->OnWMSConnectionChanged(100, 0, true, 12345, INVALID_USER_ID, INVALID_PID, sms);
    EXPECT_EQ(smGlobal->currentServer_.userId, 100);
    EXPECT_EQ(smGlobal->currentServer_.screenId, 0);
    EXPECT_EQ(smGlobal->isWMSConnected_, true);
}

/**
 * @tc.name: OnWMSConnectionChangedGlobalDisconnectMatch
 * @tc.desc: global instance disconnect shouldUpdate=true when userId matches
 * @tc.type: FUNC
 */
HWTEST_F(SessionManagerTest, OnWMSConnectionChangedGlobalDisconnectMatch, Function | SmallTest | Level2)
{
    sptr<SessionManager> smGlobal = &SessionManager::GetInstance(INVALID_USER_ID);
    sptr<ISessionManagerService> sms;
    smGlobal->currentServer_ = { 100, 0, 12345 };
    smGlobal->isWMSConnected_ = true;

    smGlobal->OnWMSConnectionChanged(100, 0, false, INVALID_PID, INVALID_USER_ID, INVALID_PID, sms);
    EXPECT_EQ(smGlobal->isWMSConnected_, false);
}

/**
 * @tc.name: OnWMSConnectionChangedGlobalDisconnectMismatch
 * @tc.desc: global instance disconnect shouldUpdate=false when userId doesn't match
 * @tc.type: FUNC
 */
HWTEST_F(SessionManagerTest, OnWMSConnectionChangedGlobalDisconnectMismatch, Function | SmallTest | Level2)
{
    sptr<SessionManager> smGlobal = &SessionManager::GetInstance(INVALID_USER_ID);
    sptr<ISessionManagerService> sms;
    smGlobal->currentServer_ = { 100, 0, 12345 };
    smGlobal->isWMSConnected_ = true;

    smGlobal->OnWMSConnectionChanged(200, 0, false, INVALID_PID, INVALID_USER_ID, INVALID_PID, sms);
    EXPECT_EQ(smGlobal->isWMSConnected_, true);
}

/**
 * @tc.name: OnWMSConnectionChangedPerUserMatch
 * @tc.desc: per-user instance shouldUpdate=true when userId matches userId_
 * @tc.type: FUNC
 */
HWTEST_F(SessionManagerTest, OnWMSConnectionChangedPerUserMatch, Function | SmallTest | Level2)
{
    sptr<SessionManager> sm = &SessionManager::GetInstance(100);
    sptr<ISessionManagerService> sms;
    sm->isWMSConnected_ = false;

    sm->OnWMSConnectionChanged(100, 0, true, 12345, INVALID_USER_ID, INVALID_PID, sms);
    EXPECT_EQ(sm->currentServer_.userId, 100);
    EXPECT_EQ(sm->isWMSConnected_, true);
}

/**
 * @tc.name: OnWMSConnectionChangedPerUserMismatch
 * @tc.desc: per-user instance shouldUpdate=false when userId doesn't match userId_
 * @tc.type: FUNC
 */
HWTEST_F(SessionManagerTest, OnWMSConnectionChangedPerUserMismatch, Function | SmallTest | Level2)
{
    sptr<SessionManager> sm = &SessionManager::GetInstance(100);
    sptr<ISessionManagerService> sms;
    sm->currentServer_ = { 100, 0, 12345 };
    sm->isWMSConnected_ = true;

    sm->OnWMSConnectionChanged(200, 0, true, 23456, INVALID_USER_ID, INVALID_PID, sms);
    EXPECT_EQ(sm->currentServer_.userId, 100);
    EXPECT_EQ(sm->isWMSConnected_, true);
}

/**
 * @tc.name: OnWMSConnectionChangedIsUserSwitched
 * @tc.desc: test isUserSwitched triggers old user disconnect callback
 * @tc.type: FUNC
 */
HWTEST_F(SessionManagerTest, OnWMSConnectionChangedIsUserSwitched, Function | SmallTest | Level2)
{
    sptr<SessionManager> smGlobal = &SessionManager::GetInstance(INVALID_USER_ID);
    sptr<ISessionManagerService> sms;
    smGlobal->currentServer_ = { 100, 0, 12345 };
    smGlobal->isWMSConnected_ = true;

    int32_t disconnectUserId = INVALID_USER_ID;
    smGlobal->wmsConnectionChangedFunc_ = [&](int32_t userId, int32_t screenId, bool isConnected, int32_t pid) {
        if (!isConnected) {
            disconnectUserId = userId;
        }
    };

    smGlobal->OnWMSConnectionChanged(200, 0, true, 23456, 100, 12345, sms);
    EXPECT_EQ(disconnectUserId, 100);
    EXPECT_EQ(smGlobal->currentServer_.userId, 200);

    smGlobal->wmsConnectionChangedFunc_ = nullptr;
}

/**
 * @tc.name: OnWMSConnectionChangedIsUserSwitchedFalse
 * @tc.desc: test no disconnect callback when isUserSwitched=false
 * @tc.type: FUNC
 */
HWTEST_F(SessionManagerTest, OnWMSConnectionChangedIsUserSwitchedFalse, Function | SmallTest | Level2)
{
    sptr<SessionManager> smGlobal = &SessionManager::GetInstance(INVALID_USER_ID);
    sptr<ISessionManagerService> sms;
    smGlobal->currentServer_ = { INVALID_USER_ID, INVALID_SCREEN_ID_INT32, INVALID_PID };
    smGlobal->isWMSConnected_ = false;

    int32_t disconnectUserId = INVALID_USER_ID;
    smGlobal->wmsConnectionChangedFunc_ = [&](int32_t userId, int32_t screenId, bool isConnected, int32_t pid) {
        if (!isConnected) {
            disconnectUserId = userId;
        }
    };

    smGlobal->OnWMSConnectionChanged(100, 0, true, 12345, INVALID_USER_ID, INVALID_PID, sms);
    EXPECT_EQ(disconnectUserId, INVALID_USER_ID);
    EXPECT_EQ(smGlobal->currentServer_.userId, 100);

    smGlobal->wmsConnectionChangedFunc_ = nullptr;
}
} // namespace Rosen

namespace AAFwk {
ErrCode AbilityManagerClient::StartUIAbilityBySCB(sptr<SessionInfo> sessionInfo,
    AbilityRuntime::StartParamsBySCB& params, bool& isColdStart)
{
    return ERR_INVALID_VALUE;
}

ErrCode AbilityManagerClient::MinimizeUIAbilityBySCB(sptr<SessionInfo> sessionInfo, bool fromUser,
    uint32_t sceneFlag, int32_t backgroundReason)
{
    return ERR_INVALID_VALUE;
}
} // namespace AAFwk
} // namespace OHOS
