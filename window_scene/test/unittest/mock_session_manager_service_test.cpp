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

#define private public
#define protected public
#include "mock_session_manager_service.h"
#undef private
#undef protected

#include <fcntl.h>
#include <unistd.h>

#include <algorithm>
#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "iremote_object_mocker.h"

#include "mock_accesstoken_kit.h"
#include "scene_session_manager.h"
#include "scene_session_manager_lite.h"
#include "session_manager/include/zidl/scene_session_manager_proxy.h"
#include "session_manager_service_proxy.h"
#include "zidl/session_manager_service_recover_proxy.h"
#include "wm_common.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {
class MockMockSessionManagerService : public MockSessionManagerService {
public:
    MOCK_METHOD(sptr<IRemoteObject>, GetSceneSessionManagerByUserId, (int32_t), (override));
    MOCK_METHOD(ErrCode,
                NotifySCBSnapshotSkipByUserIdAndBundleNames,
                (int32_t, const std::vector<std::string>&, const sptr<IRemoteObject>&),
                (override));
    MOCK_METHOD(int32_t, GetUserIdByCallingUid, (), (override));
    MOCK_METHOD(sptr<IRemoteObject>, GetSessionManagerServiceInner, (int32_t), (override));
    MOCK_METHOD(ErrCode, CheckClientIsSystemUser, (), (override));
    MOCK_METHOD(sptr<IRemoteObject>, GetSceneSessionManagerInner, (int32_t, bool), (override));
    MOCK_METHOD(sptr<IRemoteObject>, GetSceneSessionManager, (), (override));
};

class MockRecoverListener : public ISessionManagerServiceRecoverListener {
public:
    MOCK_METHOD0(AsObject, sptr<IRemoteObject>());
    MOCK_METHOD1(OnSessionManagerServiceRecover, void(const sptr<IRemoteObject>&));
    MOCK_METHOD7(OnWMSConnectionChanged,
                 void(int32_t userId,
                      int32_t screenId,
                      bool isConnected,
                      int32_t pid,
                      int32_t fromUserId,
                      int32_t fromPid,
                      const sptr<IRemoteObject>& sessionManagerService));
};

class LocalInterfaceRemoteMocker : public IRemoteObject {
public:
    explicit LocalInterfaceRemoteMocker(const sptr<IRemoteBroker>& broker)
        : IRemoteObject(ISceneSessionManager::GetDescriptor()), broker_(broker) {}

    bool IsProxyObject() const override { return false; }
    sptr<IRemoteBroker> AsInterface() override { return broker_; }
    int32_t GetObjectRefCount() override { return 0; }
    int SendRequest(uint32_t, MessageParcel&, MessageParcel&, MessageOption&) override { return 0; }
    bool CheckObjectLegality() const override { return true; }
    bool AddDeathRecipient(const sptr<DeathRecipient>&) override { return true; }
    bool RemoveDeathRecipient(const sptr<DeathRecipient>&) override { return true; }
    int Dump(int, const std::vector<std::u16string>&) override { return 0; }

private:
    sptr<IRemoteBroker> broker_;
};

class StubRemoteObjectMocker : public IRemoteObject {
public:
    explicit StubRemoteObjectMocker(const sptr<IRemoteBroker>& broker)
        : IRemoteObject(ISessionManagerServiceRecoverListener::GetDescriptor()), broker_(broker) {}

    bool IsProxyObject() const override { return false; }
    sptr<IRemoteBroker> AsInterface() override { return broker_; }
    int32_t GetObjectRefCount() override { return 0; }
    int SendRequest(uint32_t, MessageParcel&, MessageParcel&, MessageOption&) override { return 0; }
    bool CheckObjectLegality() const override { return true; }
    bool AddDeathRecipient(const sptr<DeathRecipient>&) override { return true; }
    bool RemoveDeathRecipient(const sptr<DeathRecipient>&) override { return true; }
    int Dump(int, const std::vector<std::u16string>&) override { return 0; }

private:
    sptr<IRemoteBroker> broker_;
};

namespace {
std::string g_errLog;
void MyLogCallback(const LogType type,
                   const LogLevel level,
                   const unsigned int domain,
                   const char* tag,
                   const char* msg)
{
    g_errLog += msg;
}

/**
 * @tc.name: SetSnapshotSkipByUserIdAndBundleNamesInner
 * @tc.desc: test the core function of SetSnapshotSkipByUserIdAndBundleNames
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, SetSnapshotSkipByUserIdAndBundleNamesInner, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    sptr<IRemoteObject> mockRemoteObject = sptr<IRemoteObjectMocker>::MakeSptr();
    EXPECT_CALL(mockMockSms, GetSceneSessionManagerByUserId(_))
        .Times(3)
        .WillOnce(Return(nullptr))
        .WillRepeatedly(Return(mockRemoteObject));
    EXPECT_CALL(mockMockSms, NotifySCBSnapshotSkipByUserIdAndBundleNames(_, _, _))
        .Times(2)
        .WillOnce(Return(ERR_INVALID_OPERATION))
        .WillRepeatedly(Return(ERR_OK));

    ErrCode ret = mockMockSms.SetSnapshotSkipByUserIdAndBundleNamesInner(100, { "notepad" });
    EXPECT_EQ(ERR_OK, ret);

    ret = mockMockSms.SetSnapshotSkipByUserIdAndBundleNamesInner(100, { "notepad" });
    EXPECT_EQ(ERR_INVALID_OPERATION, ret);

    ret = mockMockSms.SetSnapshotSkipByUserIdAndBundleNamesInner(100, { "notepad" });
    EXPECT_EQ(ERR_OK, ret);
}

/**
 * @tc.name: SetSnapshotSkipByIdNamesMapInner
 * @tc.desc: test the core function of SetSnapshotSkipByIdNamesMap
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, SetSnapshotSkipByIdNamesMapInner, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    sptr<IRemoteObject> mockRemoteObject = sptr<IRemoteObjectMocker>::MakeSptr();
    EXPECT_CALL(mockMockSms, GetSceneSessionManagerByUserId(_))
        .Times(3)
        .WillOnce(Return(nullptr))
        .WillRepeatedly(Return(mockRemoteObject));
    EXPECT_CALL(mockMockSms, NotifySCBSnapshotSkipByUserIdAndBundleNames(_, _, _))
        .Times(2)
        .WillOnce(Return(ERR_INVALID_OPERATION))
        .WillRepeatedly(Return(ERR_OK));

    int32_t ret = mockMockSms.SetSnapshotSkipByIdNamesMapInner({ { 100, { "notepad" } } });
    EXPECT_EQ(ERR_OK, ret);

    ret = mockMockSms.SetSnapshotSkipByIdNamesMapInner({ { 100, { "notepad" } } });
    EXPECT_EQ(ERR_INVALID_OPERATION, ret);

    ret = mockMockSms.SetSnapshotSkipByIdNamesMapInner({ { 100, { "notepad" } } });
    EXPECT_EQ(ERR_OK, ret);
}

/**
 * @tc.name: RecoverSCBSnapshotSkipByUserId
 * @tc.desc: test the function of RecoverSCBSnapshotSkipByUserId
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, RecoverSCBSnapshotSkipByUserId, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    sptr<IRemoteObject> mockRemoteObject = sptr<IRemoteObjectMocker>::MakeSptr();
    EXPECT_CALL(mockMockSms, GetSceneSessionManagerByUserId(_))
        .Times(4)
        .WillOnce(Return(mockRemoteObject))
        .WillOnce(Return(nullptr))
        .WillRepeatedly(Return(mockRemoteObject));
    EXPECT_CALL(mockMockSms, NotifySCBSnapshotSkipByUserIdAndBundleNames(_, _, _))
        .Times(3)
        .WillOnce(Return(ERR_OK))
        .WillOnce(Return(ERR_INVALID_OPERATION))
        .WillOnce(Return(ERR_OK));

    ErrCode ret = mockMockSms.SetSnapshotSkipByUserIdAndBundleNamesInner(100, { "notepad" });
    EXPECT_EQ(ERR_OK, ret);

    ret = mockMockSms.RecoverSCBSnapshotSkipByUserId(-1);
    EXPECT_EQ(ERR_INVALID_VALUE, ret);

    ret = mockMockSms.RecoverSCBSnapshotSkipByUserId(100);
    EXPECT_EQ(ERR_DEAD_OBJECT, ret);

    ret = mockMockSms.RecoverSCBSnapshotSkipByUserId(100);
    EXPECT_EQ(ERR_INVALID_OPERATION, ret);

    ret = mockMockSms.RecoverSCBSnapshotSkipByUserId(100);
    EXPECT_EQ(ERR_OK, ret);
}

/**
 * @tc.name: SetSessionManagerService
 * @tc.desc: test the function of SetSessionManagerService
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, SetSessionManagerService, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    bool ret;
    MockMockSessionManagerService mockMockSms;
    // Mock SessionManagerService
    auto service = sptr<RemoteObjectMocker>::MakeSptr();
    EXPECT_CALL(*service, AddDeathRecipient(_)).WillRepeatedly(Return(false));
    EXPECT_CALL(*service, IsProxyObject()).WillRepeatedly(Return(true));

    // branch 1: null service
    ret = mockMockSms.SetSessionManagerService(nullptr);
    EXPECT_EQ(false, ret);

    // branch 2: mock wms userId return -1
    EXPECT_CALL(mockMockSms, GetUserIdByCallingUid()).Times(1).WillOnce(Return(-1));
    ret = mockMockSms.SetSessionManagerService(service);
    EXPECT_EQ(false, ret);

    // branch 3: mock wms userId return 100
    EXPECT_CALL(mockMockSms, GetUserIdByCallingUid()).Times(1).WillOnce(Return(100));
    mockMockSms.defaultWMSUserId_ = INVALID_USER_ID;
    ret = mockMockSms.SetSessionManagerService(service);
    EXPECT_TRUE(g_errLog.find("Set defaultWMSUserId_") != std::string::npos);
    EXPECT_EQ(false, ret);

    // branch 4: cover the remaining branches
    EXPECT_CALL(mockMockSms, GetUserIdByCallingUid()).Times(1).WillOnce(Return(100));
    mockMockSms.defaultWMSUserId_ = 100;
    ret = mockMockSms.SetSessionManagerService(service);
    EXPECT_EQ(false, ret);

    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetSessionManagerService
 * @tc.desc: test the function of GetSessionManagerService
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, GetSessionManagerService, TestSize.Level1)
{
    sptr<IRemoteObject> sessionManagerService = nullptr;
    MockMockSessionManagerService mockMockSms;
    // branch 1: Mock GetUserIdByCallingUid() 返回非法用户id -1
    EXPECT_CALL(mockMockSms, GetUserIdByCallingUid()).Times(1).WillOnce(Return(-1));
    ErrCode ret = mockMockSms.GetSessionManagerService(sessionManagerService);
    EXPECT_EQ(ret, ERR_INVALID_VALUE);

    // branch 2: Mock GetUserIdByCallingUid() 返回系统用户id 0
    EXPECT_CALL(mockMockSms, GetUserIdByCallingUid()).Times(1).WillOnce(Return(0));
    ret = mockMockSms.GetSessionManagerService(sessionManagerService);
    EXPECT_EQ(ret, ERR_INVALID_VALUE);

    // branch 3: return ok
    EXPECT_CALL(mockMockSms, GetUserIdByCallingUid()).Times(1).WillOnce(Return(0));
    auto service = sptr<IRemoteObjectMocker>::MakeSptr();
    ASSERT_NE(nullptr, service);
    EXPECT_CALL(mockMockSms, GetSessionManagerServiceInner(_)).WillOnce(Return(service));
    ret = mockMockSms.GetSessionManagerService(sessionManagerService);
    EXPECT_EQ(ret, ERR_OK);
}

/**
 * @tc.name: GetSessionManagerServiceByUserId
 * @tc.desc: test the function of GetSessionManagerServiceByUserId
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, GetSessionManagerServiceByUserId, TestSize.Level1)
{
    int32_t userId = 100;
    MockMockSessionManagerService mockMockSms;
    sptr<IRemoteObject> sessionManagerService = nullptr;
    ErrCode ret;

    // branch 1: clientUserId <= INVALID_USER_ID
    EXPECT_CALL(mockMockSms, GetUserIdByCallingUid()).WillOnce(Return(-1));
    ret = mockMockSms.GetSessionManagerServiceByUserId(userId, sessionManagerService);
    EXPECT_EQ(ret, ERR_INVALID_VALUE);

    // branch 2: clientUserId != SYSTEM_USERID
    EXPECT_CALL(mockMockSms, GetUserIdByCallingUid()).WillOnce(Return(200));
    ret = mockMockSms.GetSessionManagerServiceByUserId(userId, sessionManagerService);
    EXPECT_EQ(ret, ERR_WOULD_BLOCK);

    // branch 3: SYSTEM_USERID
    EXPECT_CALL(mockMockSms, GetUserIdByCallingUid()).WillRepeatedly(Return(0));
    ret = mockMockSms.GetSessionManagerServiceByUserId(userId, sessionManagerService);
    EXPECT_EQ(ret, ERR_INVALID_VALUE);

    // branch 4: SYSTEM_USERID
    auto service = sptr<IRemoteObjectMocker>::MakeSptr();
    ASSERT_NE(nullptr, service);
    EXPECT_CALL(mockMockSms, GetSessionManagerServiceInner(_)).WillOnce(Return(service));
    ret = mockMockSms.GetSessionManagerServiceByUserId(userId, sessionManagerService);
    EXPECT_EQ(ret, ERR_OK);
}

/**
 * @tc.name: RegisterSMSRecoverListener
 * @tc.desc: test the function of RegisterSMSRecoverListener
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, RegisterSMSRecoverListener, TestSize.Level1)
{
    ErrCode ret;
    int32_t userId = 100;
    bool isLite = false;
    sptr<IRemoteObject> listener = nullptr;
    MockMockSessionManagerService mockMockSms;

    // branch 1: nullptr
    ret = mockMockSms.RegisterSMSRecoverListener(userId, isLite, listener);
    EXPECT_EQ(ret, ERR_INVALID_VALUE);

    // branch 2: clientUserId is INVALID_USER_ID
    listener = sptr<IRemoteObjectMocker>::MakeSptr();
    EXPECT_CALL(mockMockSms, GetUserIdByCallingUid()).Times(1).WillOnce(Return(-1));
    ret = mockMockSms.RegisterSMSRecoverListener(userId, isLite, listener);
    EXPECT_EQ(ret, ERR_INVALID_VALUE);

    // branch 3: clientUserId > INVALID_USER_ID (non-system user), iface_cast and
    // AddClientDeathRecipient succeed -> success path returns ERR_WOULD_BLOCK
    listener = sptr<IRemoteObjectMocker>::MakeSptr();
    EXPECT_CALL(mockMockSms, GetUserIdByCallingUid()).WillRepeatedly(Return(100));
    ret = mockMockSms.RegisterSMSRecoverListener(userId, isLite, listener);
    EXPECT_EQ(ret, ERR_WOULD_BLOCK);
}

/**
 * @tc.name: UnregisterSMSRecoverListener
 * @tc.desc: test the function of UnregisterSMSRecoverListener
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, UnregisterSMSRecoverListener, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t userId = 101;
    bool isLite = false;
    ErrCode ret;

    // branch 1
    EXPECT_CALL(mockMockSms, GetUserIdByCallingUid()).WillOnce(Return(-1));
    ret = mockMockSms.UnregisterSMSRecoverListener(userId, isLite);
    EXPECT_EQ(ret, ERR_INVALID_VALUE);

    EXPECT_CALL(mockMockSms, GetUserIdByCallingUid()).WillRepeatedly(Return(0));
    ret = mockMockSms.UnregisterSMSRecoverListener(userId, isLite);
    EXPECT_EQ(ret, ERR_OK);
}

/**
 * @tc.name: NotifySceneBoardAvailable
 * @tc.desc: test the function of NotifySceneBoardAvailable
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, NotifySceneBoardAvailable, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    MockAccesstokenKit::MockIsSystemApp(false);
    MockAccesstokenKit::MockIsSACalling(false);
    ErrCode resultCode = mockMockSms.NotifySceneBoardAvailable();
    EXPECT_EQ(resultCode, ERR_PERMISSION_DENIED);

    MockAccesstokenKit::MockIsSystemApp(true);
    MockAccesstokenKit::MockIsSACalling(true);
    // Mock GetUserIdByCallingUid() 返回非法用户-1
    EXPECT_CALL(mockMockSms, GetUserIdByCallingUid()).Times(1).WillOnce(Return(-1));
    resultCode = mockMockSms.NotifySceneBoardAvailable();
    EXPECT_EQ(resultCode, ERR_INVALID_VALUE);

    MockAccesstokenKit::MockIsSystemApp(true);
    MockAccesstokenKit::MockIsSACalling(true);
    // Mock GetUserIdByCallingUid() 返回合法用户100
    EXPECT_CALL(mockMockSms, GetUserIdByCallingUid()).Times(1).WillOnce(Return(100));
    resultCode = mockMockSms.NotifySceneBoardAvailable();
    EXPECT_EQ(resultCode, ERR_OK);
}

/**
 * @tc.name: NotifySceneBoardAvailableToSystemAppClient
 * @tc.desc: test the function of NotifySceneBoardAvailableToSystemAppClient
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, NotifySceneBoardAvailableToSystemAppClient, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    int32_t userId = 100;
    bool isLite = false;
    MockMockSessionManagerService mockMockSms;

    // branch 1: sessionManagerService is null
    EXPECT_CALL(mockMockSms, GetSessionManagerServiceInner(_)).WillRepeatedly(Return(nullptr));
    mockMockSms.NotifySceneBoardAvailableToSystemAppClient(userId, isLite);
    EXPECT_TRUE(g_errLog.find("SessionManagerService is null") != std::string::npos);

    // branch 2: 没有监听器，正常返回
    g_errLog.clear();
    auto service = sptr<IRemoteObjectMocker>::MakeSptr();
    EXPECT_CALL(mockMockSms, GetSessionManagerServiceInner(_)).WillRepeatedly(Return(service));
    mockMockSms.NotifySceneBoardAvailableToSystemAppClient(userId, isLite);

    // branch 3: 有监听器，调用 OnSessionManagerServiceRecover
    g_errLog.clear();
    EXPECT_CALL(mockMockSms, GetSessionManagerServiceInner(_)).WillRepeatedly(Return(service));
    
    auto listener = sptr<MockRecoverListener>::MakeSptr();
    mockMockSms.AddSMSRecoverListener(SYSTEM_USERID, 11111, userId, isLite, listener);
    
    mockMockSms.NotifySceneBoardAvailableToSystemAppClient(userId, isLite);
    EXPECT_TRUE(g_errLog.find("Call OnSessionManagerServiceRecover") != std::string::npos);

    // branch 4: userId == defaultWMSUserId，同时收集 INVALID_USER_ID 的监听器
    g_errLog.clear();
    mockMockSms.defaultWMSUserId_ = userId;
    auto listener2 = sptr<MockRecoverListener>::MakeSptr();
    mockMockSms.AddSMSRecoverListener(SYSTEM_USERID, 22222, INVALID_USER_ID, isLite, listener2);
    
    mockMockSms.NotifySceneBoardAvailableToSystemAppClient(userId, isLite);

    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: NotifySceneBoardAvailableToClient
 * @tc.desc: test the function of NotifySceneBoardAvailableToClient
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, NotifySceneBoardAvailableToClient, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    int32_t userId = 100;
    bool isLite = false;
    MockMockSessionManagerService mockMockSms;

    // branch 1: sessionManagerService is null
    EXPECT_CALL(mockMockSms, GetSessionManagerServiceInner(_)).WillOnce(Return(nullptr));
    mockMockSms.NotifySceneBoardAvailableToClient(userId, isLite);
    EXPECT_TRUE(g_errLog.find("SessionManagerService is null") != std::string::npos);

    // branch 2: 没有监听器，正常返回
    g_errLog.clear();
    auto service = sptr<IRemoteObjectMocker>::MakeSptr();
    EXPECT_CALL(mockMockSms, GetSessionManagerServiceInner(_)).WillOnce(Return(service));
    mockMockSms.NotifySceneBoardAvailableToClient(userId, isLite);

    // branch 3: 有监听器，调用 OnSessionManagerServiceRecover
    g_errLog.clear();
    EXPECT_CALL(mockMockSms, GetSessionManagerServiceInner(_)).WillOnce(Return(service));
    
    auto listener = sptr<MockRecoverListener>::MakeSptr();
    mockMockSms.AddSMSRecoverListener(userId, 11111, 100, isLite, listener);
    
    mockMockSms.NotifySceneBoardAvailableToClient(userId, isLite);
    EXPECT_TRUE(g_errLog.find("Call OnSessionManagerServiceRecover") != std::string::npos);

    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: NotifyWMSConnected
 * @tc.desc: test the function of NotifyWMSConnected
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, NotifyWMSConnected, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    int32_t userId = 100;
    DisplayId screenId = 0;
    bool isColdStart = true;
    MockMockSessionManagerService mockMockSms;

    // branch 1
    mockMockSms.defaultScreenId_ = screenId;
    mockMockSms.NotifyWMSConnected(userId, screenId, isColdStart);
    EXPECT_TRUE(g_errLog.find("Set defaultWMSUserId_") != std::string::npos);

    // branch 2
    isColdStart = false;
    screenId = 1;
    mockMockSms.NotifyWMSConnected(userId, screenId, isColdStart);
    EXPECT_TRUE(g_errLog.find("User switched") != std::string::npos);

    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: NotifyWMSConnectionChangedToClient
 * @tc.desc: test the function of NotifyWMSConnectionChangedToClient
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, NotifyWMSConnectionChangedToClient, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    int32_t wmsUserId = 100;
    DisplayId screenId = 0;
    bool isConnected = true;
    bool isLite = false;
    int32_t wmsPid = 12345;
    auto service = sptr<IRemoteObjectMocker>::MakeSptr();
    MockMockSessionManagerService mockMockSms;

    int32_t fromUserId = INVALID_USER_ID;
    int32_t fromPid = INVALID_PID;

    // branch 1: sessionManagerService is null
    EXPECT_CALL(mockMockSms, GetSessionManagerServiceInner(_)).WillOnce(Return(nullptr));
    mockMockSms.NotifyWMSConnectionChangedToClient(wmsUserId, screenId,
        isConnected, isLite, wmsPid, fromUserId, fromPid);
    EXPECT_TRUE(g_errLog.find("sessionManagerService is null") != std::string::npos);

    // branch 2: 没有监听器，正常返回
    g_errLog.clear();
    EXPECT_CALL(mockMockSms, GetSessionManagerServiceInner(_)).WillOnce(Return(service));
    mockMockSms.NotifyWMSConnectionChangedToClient(wmsUserId, screenId,
        isConnected, isLite, wmsPid, fromUserId, fromPid);

    // branch 3: 有监听器，调用 OnWMSConnectionChanged
    g_errLog.clear();
    EXPECT_CALL(mockMockSms, GetSessionManagerServiceInner(_)).WillOnce(Return(service));

    auto listener = sptr<MockRecoverListener>::MakeSptr();
    mockMockSms.AddSMSRecoverListener(SYSTEM_USERID, 11111, 100, isLite, listener);

    mockMockSms.NotifyWMSConnectionChangedToClient(wmsUserId, screenId,
        isConnected, isLite, wmsPid, fromUserId, fromPid);
    EXPECT_TRUE(g_errLog.find("OnWMSConnectionChanged") != std::string::npos);

    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: DefaultSceneSessionManager
 * @tc.desc: test the function of DefaultSceneSessionManager
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, DefaultSceneSessionManager, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    mockMockSms.defaultWMSUserId_ = 100;
    mockMockSms.sessionManagerServiceMap_[100] = sptr<IRemoteObjectMocker>::MakeSptr();
    mockMockSms.defaultSceneSessionManager_ = sptr<IRemoteObjectMocker>::MakeSptr();
    ON_CALL(mockMockSms, GetSessionManagerServiceInner(_)).WillByDefault(Invoke([&mockMockSms]() {
        return mockMockSms.MockSessionManagerService::GetSessionManagerServiceInner(100);
    }));
    std::vector<int32_t> persistentIds = { 111, 222 };
    std::vector<string> privacyWindowTags = { "tag1", "tag2" };
    mockMockSms.AddSkipSelfWhenShowOnVirtualScreenList(persistentIds, 100);
    mockMockSms.RemoveSkipSelfWhenShowOnVirtualScreenList(persistentIds, 100);
    mockMockSms.SetScreenPrivacyWindowTagSwitch(0, privacyWindowTags, false);
}

/**
 * @tc.name: NotifyWMSConnectionStatus
 * @tc.desc: test the function of NotifyWMSConnectionStatus
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, NotifyWMSConnectionStatus, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t userId = 100;
    {
        std::lock_guard<std::mutex> lock(mockMockSms.wmsConnectionStatusLock_);
        mockMockSms.wmsConnectionStatusMap_[userId] = true;
    }

    auto listener = sptr<MockRecoverListener>::MakeSptr();
    sptr<ISessionManagerServiceRecoverListener> smsListener = listener;
    EXPECT_CALL(mockMockSms, GetSessionManagerServiceInner(_)).WillRepeatedly(Invoke([&mockMockSms, userId]() {
        return mockMockSms.MockSessionManagerService::GetSessionManagerServiceInner(userId);
    }));
    // branch 1: wms connected but session manager service is not registered yet -> ERR_DEAD_OBJECT
    ErrCode errCode = mockMockSms.NotifyWMSConnectionStatus(userId, smsListener);
    EXPECT_EQ(errCode, ERR_DEAD_OBJECT);

    // branch 2: wms connected and session manager service exists -> notify listener -> ERR_OK
    {
        std::lock_guard<std::mutex> lock(mockMockSms.sessionManagerServiceMapMutex_);
        mockMockSms.sessionManagerServiceMap_[userId] = sptr<IRemoteObjectMocker>::MakeSptr();
    }
    {
        std::lock_guard<std::mutex> lock(mockMockSms.userId2ScreenIdMutex_);
        mockMockSms.userId2ScreenId_[userId] = 0;
    }
    EXPECT_CALL(*listener, OnWMSConnectionChanged(_, _, _, _, _, _, _)).Times(1);
    errCode = mockMockSms.NotifyWMSConnectionStatus(userId, smsListener);
    EXPECT_EQ(errCode, ERR_OK);
}

/**
 * @tc.name: CheckClientIsSystemUser
 * @tc.desc: test the function of CheckClientIsSystemUser
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, CheckClientIsSystemUser, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t SYSTEM_USERID = 0;
    int32_t INVALID_USER_ID = -1;
    int32_t clientUserId = 100;
    // 1. Mock GetUserIdByCallingUid() 返回U0用户id 0
    EXPECT_CALL(mockMockSms, GetUserIdByCallingUid())
        .Times(3)
        .WillOnce(Return(SYSTEM_USERID))
        .WillOnce(Return(INVALID_USER_ID))
        .WillOnce(Return(clientUserId));

    ErrCode result = mockMockSms.MockSessionManagerService::CheckClientIsSystemUser();
    EXPECT_EQ(result, ERR_OK);

    // 2. Mock GetUserIdByCallingUid() 返回非法用户id -1
    result = mockMockSms.MockSessionManagerService::CheckClientIsSystemUser();
    EXPECT_EQ(result, ERR_INVALID_VALUE);

    // 3. Mock GetUserIdByCallingUid() 返回非U0用户id 100
    result = mockMockSms.MockSessionManagerService::CheckClientIsSystemUser();
    EXPECT_EQ(result, ERR_WOULD_BLOCK);
}

/**
 * @tc.name: UpdateSceneSessionManagerFromCache
 * @tc.desc: test the function of UpdateSceneSessionManagerFromCache
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, UpdateSceneSessionManagerFromCache, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t userId = 100;
    bool isLite = true;
    // sceneSessionManager 为 nullptr，函数直接返回
    sptr<IRemoteObject> sceneSessionManager = nullptr;
    mockMockSms.UpdateSceneSessionManagerFromCache(userId, isLite, sceneSessionManager);
    EXPECT_TRUE(mockMockSms.sceneSessionManagerLiteMap_.empty());
    EXPECT_TRUE(mockMockSms.sceneSessionManagerMap_.empty());
    // isLite 为 true，sceneSessionManagerLiteMap_ 被更新
    sceneSessionManager = sptr<IRemoteObjectMocker>::MakeSptr();
    mockMockSms.UpdateSceneSessionManagerFromCache(userId, isLite, sceneSessionManager);
    EXPECT_EQ(mockMockSms.sceneSessionManagerLiteMap_.count(userId), 1); // which is 0
    EXPECT_EQ(mockMockSms.sceneSessionManagerMap_.count(userId), 0);
    // isLite 为 false，sceneSessionManagerMap_ 被更新
    isLite = false;
    mockMockSms.UpdateSceneSessionManagerFromCache(userId, isLite, sceneSessionManager);
    EXPECT_EQ(mockMockSms.sceneSessionManagerLiteMap_.count(userId), 1);
    EXPECT_EQ(mockMockSms.sceneSessionManagerMap_.count(userId), 1);
}

/**
 * @tc.name: GetSceneSessionManagerFromCache
 * @tc.desc: test the function of GetSceneSessionManagerFromCache
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, GetSceneSessionManagerFromCache, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    // userId 不存在于缓存中，返回nullptr
    int32_t userId = 100;
    bool isLite = true;
    sptr<IRemoteObject> result = mockMockSms.GetSceneSessionManagerFromCache(userId, isLite);
    EXPECT_EQ(result, nullptr);
    // userId 存在于缓存中，isLite 为 true，返回正确对象
    sptr<IRemoteObject> mockRemoteObject = sptr<IRemoteObjectMocker>::MakeSptr();
    {
        std::lock_guard<std::mutex> lock(mockMockSms.sceneSessionManagerLiteMapMutex_);
        mockMockSms.sceneSessionManagerLiteMap_[userId] = mockRemoteObject;
    }
    result = mockMockSms.GetSceneSessionManagerFromCache(userId, isLite);
    EXPECT_EQ(result, mockRemoteObject);
    // userId 存在于缓存中，isLite 为 false，返回正确对象
    isLite = false;
    {
        std::lock_guard<std::mutex> lock(mockMockSms.sceneSessionManagerMapMutex_);
        mockMockSms.sceneSessionManagerMap_[userId] = mockRemoteObject;
    }
    result = mockMockSms.GetSceneSessionManagerFromCache(userId, isLite);
    EXPECT_EQ(result, mockRemoteObject);
}

/**
 * @tc.name: GetSceneSessionManagerInner
 * @tc.desc: test the function of GetSceneSessionManagerInner
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, GetSceneSessionManagerInner, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t userId = 606;
    bool isLite = true;
    sptr<IRemoteObject> result;
    // 缓存命中，直接返回缓存对象
    sptr<IRemoteObject> mockRemoteObject = sptr<IRemoteObjectMocker>::MakeSptr();
    {
        std::lock_guard<std::mutex> lock(mockMockSms.sceneSessionManagerLiteMapMutex_);
        mockMockSms.sceneSessionManagerLiteMap_[userId] = mockRemoteObject;
    }
    result = mockMockSms.MockSessionManagerService::GetSceneSessionManagerInner(userId, isLite);
    mockMockSms.sceneSessionManagerLiteMap_.clear();
    EXPECT_NE(result, nullptr);
}

/**
 * @tc.name: GetSceneSessionManagerInner02
 * @tc.desc: test the function of GetSceneSessionManagerInner
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, GetSceneSessionManagerInner02, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t userId = 100;
    bool isLite = true;
    mockMockSms.sceneSessionManagerLiteMap_.clear();
    EXPECT_CALL(mockMockSms, GetSessionManagerServiceInner(userId)).WillOnce(Return(nullptr));
    sptr<IRemoteObject> result = mockMockSms.MockSessionManagerService::GetSceneSessionManagerInner(userId, isLite);
    EXPECT_EQ(result, nullptr);

    // GetSessionManagerServiceInner 不为 nullptr，但 iface_cast 失败
    sptr<IRemoteObject> mockSessionManagerService = sptr<IRemoteObjectMocker>::MakeSptr();
    EXPECT_CALL(mockMockSms, GetSessionManagerServiceInner(userId)).WillOnce(Return(mockSessionManagerService));
    result = mockMockSms.MockSessionManagerService::GetSceneSessionManagerInner(userId, isLite);
    EXPECT_EQ(result, nullptr);
}

/**
 * @tc.name: GetSceneSessionManagerByUserIdImpl
 * @tc.desc: test the function of GetSceneSessionManagerByUserIdImpl
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, GetSceneSessionManagerByUserIdImpl, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t userId = 100;
    bool isLite = true;
    bool checkClient = true;
    sptr<ISceneSessionManagerLite> result;
    // checkClient 为 true， CheckClientIsSystemUser 返回错误码
    EXPECT_CALL(mockMockSms, CheckClientIsSystemUser()).WillOnce(Return(ERR_INVALID_VALUE));
    ErrCode err = mockMockSms.GetSceneSessionManagerByUserIdImpl(userId, isLite, checkClient, result);
    EXPECT_EQ(err, ERR_INVALID_VALUE);
    EXPECT_EQ(result, nullptr);
    checkClient = false;

    // GetSceneSessionManagerInner 返回 nullptr
    EXPECT_CALL(mockMockSms, GetSceneSessionManagerInner(userId, isLite)).WillOnce(Return(nullptr));
    err = mockMockSms.GetSceneSessionManagerByUserIdImpl(userId, isLite, checkClient, result);
    EXPECT_EQ(err, ERR_DEAD_OBJECT);
    EXPECT_EQ(result, nullptr);

    sptr<IRemoteObject> mockRemoteObject = SceneSessionManagerLite::GetInstance().AsObject();
    EXPECT_CALL(mockMockSms, GetSceneSessionManagerInner(userId, isLite)).WillOnce(Return(mockRemoteObject));
    err = mockMockSms.GetSceneSessionManagerByUserIdImpl<ISceneSessionManagerLite>(userId, isLite, checkClient, result);
    EXPECT_EQ(err, ERR_OK);
}

/**
 * @tc.name: GetSceneSessionManagerByClient
 * @tc.desc: test the function of GetSceneSessionManagerByClient
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, GetSceneSessionManagerByClient, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t userId = 100;
    sptr<IRemoteObject> sceneSessionManager = nullptr;
    // 调用者不是系统用户， 返回错误码
    EXPECT_CALL(mockMockSms, CheckClientIsSystemUser()).WillOnce(Return(ERR_INVALID_VALUE));
    ErrCode result = mockMockSms.GetSceneSessionManagerByClient(userId, sceneSessionManager);

    EXPECT_EQ(result, ERR_INVALID_VALUE);
    EXPECT_EQ(sceneSessionManager, nullptr);
    // 调用者是系统用户， GetSceneSessionManagerInner 返回 nullptr
    EXPECT_CALL(mockMockSms, CheckClientIsSystemUser()).WillOnce(Return(ERR_OK));

    sptr<IRemoteObject> mockRemoteObject = sptr<IRemoteObjectMocker>::MakeSptr();
    EXPECT_CALL(mockMockSms, GetSceneSessionManagerInner(userId, false)).WillOnce(Return(mockRemoteObject));
    result = mockMockSms.GetSceneSessionManagerByClient(userId, sceneSessionManager);
    EXPECT_EQ(result, ERR_OK);
    EXPECT_NE(sceneSessionManager, nullptr);
}

/**
 * @tc.name: GetSceneSessionManagerLiteByClient
 * @tc.desc: test the function of GetSceneSessionManagerLiteByClient
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, GetSceneSessionManagerLiteByClient, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t userId = 100;
    sptr<IRemoteObject> sceneSessionManager = nullptr;
    // 调用者不是系统用户， 返回错误码
    EXPECT_CALL(mockMockSms, CheckClientIsSystemUser()).WillOnce(Return(ERR_INVALID_VALUE));
    ErrCode result = mockMockSms.GetSceneSessionManagerLiteByClient(userId, sceneSessionManager);

    EXPECT_EQ(result, ERR_INVALID_VALUE);
    EXPECT_EQ(sceneSessionManager, nullptr);
    // 调用者是系统用户， GetSceneSessionManagerLiteByClient 返回 nullptr
    EXPECT_CALL(mockMockSms, CheckClientIsSystemUser()).WillOnce(Return(ERR_OK));
    sptr<IRemoteObject> mockRemoteObject = sptr<IRemoteObjectMocker>::MakeSptr();
    EXPECT_CALL(mockMockSms, GetSceneSessionManagerInner(userId, true)).WillOnce(Return(mockRemoteObject));
    result = mockMockSms.GetSceneSessionManagerLiteByClient(userId, sceneSessionManager);
    EXPECT_EQ(result, ERR_OK);
    EXPECT_NE(sceneSessionManager, nullptr);
}

/**
 * @tc.name: RemoveSessionManagerServiceByUserId01
 * @tc.desc: test the function of RemoveSessionManagerServiceByUserId01
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, RemoveSessionManagerServiceByUserId01, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockMockSessionManagerService mockMockSms;
    int32_t userId = 666;

    mockMockSms.sessionManagerServiceMap_[userId] = nullptr;
    mockMockSms.sceneSessionManagerLiteMap_[userId] = nullptr;
    mockMockSms.sceneSessionManagerMap_[userId] = nullptr;
    mockMockSms.RemoveSessionManagerServiceByUserId(userId);
    EXPECT_TRUE(g_errLog.find("userId:") != std::string::npos);

    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: RemoveSessionManagerServiceByUserId02
 * @tc.desc: test the function of RemoveSessionManagerServiceByUserId02
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, RemoveSessionManagerServiceByUserId02, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t userId = 666;
    {
        std::lock_guard<std::mutex> lock(mockMockSms.sessionManagerServiceMapMutex_);
        mockMockSms.sessionManagerServiceMap_.clear();
    }
    {
        std::lock_guard<std::mutex> lock(mockMockSms.sceneSessionManagerLiteMapMutex_);
        mockMockSms.sceneSessionManagerLiteMap_.clear();
    }
    {
        std::lock_guard<std::mutex> lock(mockMockSms.sceneSessionManagerMapMutex_);
        mockMockSms.sceneSessionManagerMap_.clear();
    }
    mockMockSms.RemoveSessionManagerServiceByUserId(userId);
    {
        std::lock_guard<std::mutex> lock(mockMockSms.sessionManagerServiceMapMutex_);
        EXPECT_TRUE(mockMockSms.sessionManagerServiceMap_.empty());
    }
    {
        std::lock_guard<std::mutex> lock(mockMockSms.sceneSessionManagerLiteMapMutex_);
        EXPECT_TRUE(mockMockSms.sceneSessionManagerLiteMap_.empty());
    }
    {
        std::lock_guard<std::mutex> lock(mockMockSms.sceneSessionManagerMapMutex_);
        EXPECT_TRUE(mockMockSms.sceneSessionManagerMap_.empty());
    }
}

/**
 * @tc.name: GetSceneSessionManagerLiteBySA
 * @tc.desc: test the function of GetSceneSessionManagerLiteBySA
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, GetSceneSessionManagerLiteBySA, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t userId = 100;
    EXPECT_CALL(mockMockSms, GetSceneSessionManagerInner(userId, true)).WillOnce(Return(nullptr));
    auto result = mockMockSms.GetSceneSessionManagerLiteBySA(userId);
    EXPECT_EQ(result, nullptr);
    sptr<IRemoteObject> mockRemoteObject = SceneSessionManagerLite::GetInstance().AsObject();
    EXPECT_CALL(mockMockSms, GetSceneSessionManagerInner(userId, true)).WillOnce(Return(mockRemoteObject));
    result = mockMockSms.GetSceneSessionManagerLiteBySA(userId);
    EXPECT_NE(result, nullptr);
}

/**
 * @tc.name: GetSceneSessionManagerBySA
 * @tc.desc: test the function of GetSceneSessionManagerBySA
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, GetSceneSessionManagerBySA, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t userId = 100;
    EXPECT_CALL(mockMockSms, GetSceneSessionManagerInner(userId, false)).WillOnce(Return(nullptr));
    auto result = mockMockSms.GetSceneSessionManagerBySA(userId);
    EXPECT_EQ(result, nullptr);
    sptr<IRemoteObject> mockRemoteObject = SceneSessionManager::GetInstance().AsObject();
    EXPECT_CALL(mockMockSms, GetSceneSessionManagerInner(userId, false)).WillOnce(Return(mockRemoteObject));
    result = mockMockSms.GetSceneSessionManagerBySA(userId);
    EXPECT_NE(result, nullptr);
}

/**
 * @tc.name: RemoveFromMap
 * @tc.desc: test the function of RemoveFromMap
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, RemoveFromMap, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t userId = 100;
    sptr<IRemoteObject> mockObject = nullptr;
    std::map<int32_t, sptr<IRemoteObject>> testMap_{};
    std::mutex testMutex_;
    testMap_[userId] = mockObject;
    mockMockSms.RemoveFromMap(testMap_, testMutex_, userId);
    EXPECT_EQ(testMap_.find(userId), testMap_.end());

    userId = 101;
    size_t initialSize = testMap_.size();
    mockMockSms.RemoveFromMap(testMap_, testMutex_, userId);
    EXPECT_EQ(testMap_.size(), initialSize);
}

/**
 * @tc.name: RemoveSMSDeathRecipientByUserId
 * @tc.desc: test the function of RemoveSMSDeathRecipientByUserId
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, RemoveSMSDeathRecipientByUserId, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);

    MockMockSessionManagerService mockMockSms;
    int32_t userId = 100;
    sptr<IRemoteObject> mockObject = nullptr;
    mockMockSms.smsDeathRecipientMap_[userId] = nullptr;
    EXPECT_CALL(mockMockSms, GetSessionManagerServiceInner(userId)).WillOnce(Return(nullptr));
    mockMockSms.RemoveSMSDeathRecipientByUserId(userId);
    EXPECT_TRUE(g_errLog.find("userId:") != std::string::npos);

    g_errLog.clear();
    sptr<IRemoteObject> mockSessionManagerService = sptr<IRemoteObjectMocker>::MakeSptr();
    EXPECT_CALL(mockMockSms, GetSessionManagerServiceInner(userId)).WillRepeatedly(Return(mockSessionManagerService));
    mockMockSms.smsDeathRecipientMap_.clear();
    mockMockSms.RemoveSMSDeathRecipientByUserId(userId);
    EXPECT_TRUE(g_errLog.find("userId:") != std::string::npos);

    g_errLog.clear();
    mockMockSms.smsDeathRecipientMap_[userId] = nullptr;
    mockMockSms.RemoveSMSDeathRecipientByUserId(userId);
    EXPECT_TRUE(g_errLog.find("userId:") != std::string::npos);

    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: DumpSessionInfo
 * @tc.desc: test the function of DumpSessionInfo
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, DumpSessionInfo, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    std::vector<std::string> args;
    std::string info;
    int ret;

    // branch 1: empty args
    ret = mockMockSms.DumpSessionInfo(args, info);
    EXPECT_EQ(-1, ret);

    // branch 2: no -user, GetSceneSessionManagerByUserId returns nullptr
    args.emplace_back("-a");
    mockMockSms.defaultWMSUserId_ = 100;
    EXPECT_CALL(mockMockSms, GetSceneSessionManagerByUserId(_)).WillOnce(Return(nullptr));
    ret = mockMockSms.DumpSessionInfo(args, info);
    EXPECT_EQ(-1, ret);

    // branch 3: no -user, GetSceneSessionManagerByUserId returns remote, iface_cast fails
    auto sceneSessionManagerRemote = sptr<IRemoteObjectMocker>::MakeSptr();
    EXPECT_CALL(mockMockSms, GetSceneSessionManagerByUserId(_)).WillOnce(Return(sceneSessionManagerRemote));
    ret = mockMockSms.DumpSessionInfo(args, info);
    EXPECT_EQ(-1, ret);
}

/**
 * @tc.name: DumpSessionInfoWithUser
 * @tc.desc: test the function of DumpSessionInfo with -user parameter
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, DumpSessionInfoWithUser, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    std::string info;
    int ret;

    // branch 1: -user without value
    std::vector<std::string> args1 = {"-user"};
    ret = mockMockSms.DumpSessionInfo(args1, info);
    EXPECT_EQ(-1, ret);

    // branch 2: -user with illegal value (non-digit)
    std::vector<std::string> args2 = {"-user", "abc", "-a"};
    ret = mockMockSms.DumpSessionInfo(args2, info);
    EXPECT_EQ(-1, ret);

    // branch 3: -user all with no active users
    mockMockSms.screenId2UserId_.clear();
    std::vector<std::string> args3 = {"-user", "all", "-a"};
    ret = mockMockSms.DumpSessionInfo(args3, info);
    EXPECT_EQ(-1, ret);

    // branch 4: -user all with active users, GetSceneSessionManagerByUserId returns nullptr
    mockMockSms.screenId2UserId_[0] = 100;
    std::vector<std::string> args4 = {"-user", "all", "-a"};
    EXPECT_CALL(mockMockSms, GetSceneSessionManagerByUserId(_)).WillOnce(Return(nullptr));
    ret = mockMockSms.DumpSessionInfo(args4, info);
    EXPECT_EQ(-1, ret);

    // branch 5: -user with specified user id, GetSceneSessionManagerByUserId returns nullptr
    std::vector<std::string> args5 = {"-user", "100", "-a"};
    EXPECT_CALL(mockMockSms, GetSceneSessionManagerByUserId(_)).WillOnce(Return(nullptr));
    ret = mockMockSms.DumpSessionInfo(args5, info);
    EXPECT_EQ(-1, ret);

    // branch 6: -user only (no dump command after stripping -user)
    std::vector<std::string> args6 = {"-user", "100"};
    ret = mockMockSms.DumpSessionInfo(args6, info);
    EXPECT_EQ(-1, ret);

    // branch 7: -user with user id not in foreground
    std::vector<std::string> args7 = {"-user", "101", "-a"};
    ret = mockMockSms.DumpSessionInfo(args7, info);
    EXPECT_NE(0, ret);
    EXPECT_NE(info.find("not in foreground"), std::string::npos);

    // branch 8: -user with foreground user id, dump success with user header
    auto innerRemote = sptr<IRemoteObjectMocker>::MakeSptr();
    auto ssmProxy = sptr<SceneSessionManagerProxy>::MakeSptr(innerRemote);
    auto remoteWithLocalInterface = sptr<LocalInterfaceRemoteMocker>::MakeSptr(ssmProxy);
    EXPECT_CALL(mockMockSms, GetSceneSessionManagerByUserId(_))
        .WillOnce(Return(remoteWithLocalInterface));
    std::vector<std::string> args8 = {"-user", "100", "-a"};
    info.clear();
    ret = mockMockSms.DumpSessionInfo(args8, info);
    EXPECT_EQ(0, ret);
    EXPECT_NE(info.find("user ID: 100"), std::string::npos);
}

/**
 * @tc.name: Dump
 * @tc.desc: test the function of Dump with all branches
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, Dump, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int fd = open("/dev/null", O_WRONLY);
    ASSERT_GE(fd, 0);
    int ret;

    // case 1: invalid fd
    ret = mockMockSms.Dump(-1, {u"-a"});
    EXPECT_EQ(-1, ret);

    // case 2: empty params, show help info
    ret = mockMockSms.Dump(fd, {});
    EXPECT_EQ(0, ret);

    // case 3: -h, show help info
    ret = mockMockSms.Dump(fd, {u"-h"});
    EXPECT_EQ(0, ret);

    // case 4: illegal args, errCode == -1 arm
    ret = mockMockSms.Dump(fd, {u"-user", u"abc", u"-a"});
    EXPECT_EQ(0, ret);

    // case 5: user not in foreground, errCode == -2 arm
    mockMockSms.screenId2UserId_[0] = 100;
    ret = mockMockSms.Dump(fd, {u"-user", u"101", u"-a"});
    EXPECT_EQ(0, ret);

    // case 6: dump success, errCode == 0 arm
    auto innerRemote = sptr<IRemoteObjectMocker>::MakeSptr();
    auto ssmProxy = sptr<SceneSessionManagerProxy>::MakeSptr(innerRemote);
    auto remoteWithLocalInterface = sptr<LocalInterfaceRemoteMocker>::MakeSptr(ssmProxy);
    EXPECT_CALL(mockMockSms, GetSceneSessionManagerByUserId(_))
        .WillOnce(Return(remoteWithLocalInterface));
    ret = mockMockSms.Dump(fd, {u"-user", u"100", u"-a"});
    EXPECT_EQ(0, ret);

    close(fd);
}

/**
 * @tc.name: ShowHelpInfo
 * @tc.desc: test the function of ShowHelpInfo
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, ShowHelpInfo, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    std::string info;
    mockMockSms.ShowHelpInfo(info);
    EXPECT_NE(info.find("Usage:"), std::string::npos);
    EXPECT_NE(info.find(" -h"), std::string::npos);
    EXPECT_NE(info.find(" -a"), std::string::npos);
    EXPECT_NE(info.find(" -w {window id}"), std::string::npos);
    EXPECT_NE(info.find(" -user {all|id}"), std::string::npos);
    EXPECT_NE(info.find("-user all -a"), std::string::npos);
    EXPECT_NE(info.find("-user 100 -a"), std::string::npos);
}

/**
 * @tc.name: ShowIllegalArgsInfo
 * @tc.desc: test the function of ShowIllegalArgsInfo
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, ShowIllegalArgsInfo, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    std::string info;
    mockMockSms.ShowIllegalArgsInfo(info);
    EXPECT_NE(info.find("The arguments are illegal"), std::string::npos);
    EXPECT_NE(info.find("'-h'"), std::string::npos);
}

/**
 * @tc.name: DumpSessionInfoByUserId
 * @tc.desc: test the function of DumpSessionInfoByUserId
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, DumpSessionInfoByUserId, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    std::vector<std::string> args = {"-a"};
    std::string info;
    int ret;

    // branch 1: GetSceneSessionManagerByUserId returns nullptr
    EXPECT_CALL(mockMockSms, GetSceneSessionManagerByUserId(_)).WillOnce(Return(nullptr));
    ret = mockMockSms.DumpSessionInfoByUserId(100, args, info);
    EXPECT_EQ(-1, ret);

    // branch 2: GetSceneSessionManagerByUserId returns remote, iface_cast fails
    auto sceneSessionManagerRemote = sptr<IRemoteObjectMocker>::MakeSptr();
    EXPECT_CALL(mockMockSms, GetSceneSessionManagerByUserId(_)).WillOnce(Return(sceneSessionManagerRemote));
    ret = mockMockSms.DumpSessionInfoByUserId(100, args, info);
    EXPECT_EQ(-1, ret);
}

/**
 * @tc.name: ParseUserArg
 * @tc.desc: test the function of ParseUserArg
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, ParseUserArg, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    std::vector<int32_t> targetUserIds;
    std::vector<std::string> dumpArgs;
    std::string info;
    bool hasUserArg = false;
    int ret;

    // branch 1: -user without value
    std::vector<std::string> args1 = {"-user"};
    ret = mockMockSms.ParseUserArg(args1, targetUserIds, dumpArgs, hasUserArg, info);
    EXPECT_EQ(-1, ret);

    // branch 2: -user all with no active users
    mockMockSms.screenId2UserId_.clear();
    std::vector<std::string> args2 = {"-user", "all", "-a"};
    ret = mockMockSms.ParseUserArg(args2, targetUserIds, dumpArgs, hasUserArg, info);
    EXPECT_EQ(-1, ret);

    // branch 3: -user all with active users
    mockMockSms.screenId2UserId_[0] = 100;
    std::vector<std::string> args3 = {"-user", "all", "-a"};
    ret = mockMockSms.ParseUserArg(args3, targetUserIds, dumpArgs, hasUserArg, info);
    EXPECT_EQ(0, ret);
    EXPECT_TRUE(hasUserArg);
    EXPECT_EQ(dumpArgs.size(), 1u);
    EXPECT_EQ(dumpArgs[0], "-a");

    // branch 4: -user with invalid id
    std::vector<std::string> args4 = {"-user", "abc", "-a"};
    targetUserIds.clear();
    dumpArgs.clear();
    hasUserArg = false;
    ret = mockMockSms.ParseUserArg(args4, targetUserIds, dumpArgs, hasUserArg, info);
    EXPECT_EQ(-1, ret);

    // branch 5: -user with valid id
    std::vector<std::string> args5 = {"-user", "100", "-a"};
    targetUserIds.clear();
    dumpArgs.clear();
    hasUserArg = false;
    ret = mockMockSms.ParseUserArg(args5, targetUserIds, dumpArgs, hasUserArg, info);
    EXPECT_EQ(0, ret);
    EXPECT_TRUE(hasUserArg);
    EXPECT_EQ(targetUserIds[0], 100);

    // branch 6: -user with user id not in foreground
    std::vector<std::string> args6 = {"-user", "101", "-a"};
    targetUserIds.clear();
    dumpArgs.clear();
    info.clear();
    hasUserArg = false;
    ret = mockMockSms.ParseUserArg(args6, targetUserIds, dumpArgs, hasUserArg, info);
    EXPECT_NE(0, ret);
    EXPECT_TRUE(targetUserIds.empty());
    EXPECT_NE(info.find("not in foreground"), std::string::npos);
}

/**
 * @tc.name: IsDigitString
 * @tc.desc: test the function of IsDigitString
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, IsDigitString, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    EXPECT_FALSE(mockMockSms.IsDigitString(""));
    EXPECT_FALSE(mockMockSms.IsDigitString("abc"));
    EXPECT_FALSE(mockMockSms.IsDigitString("12a3"));
    EXPECT_TRUE(mockMockSms.IsDigitString("100"));
    EXPECT_TRUE(mockMockSms.IsDigitString("0"));
}

/**
 * @tc.name: GetSceneSessionManager
 * @tc.desc: test the function of GetSceneSessionManager
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, GetSceneSessionManager, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockSessionManagerService mockSms;
    mockSms.defaultWMSUserId_ = 100;
    sptr<IRemoteObject> sessionManagerService = nullptr;

    // branch 1: sessionManagerService is nullptr
    mockSms.GetSceneSessionManager();
    EXPECT_TRUE(g_errLog.find("Get session mgr service remote failed") != std::string::npos);

    // branch 2: set userId is not INVALID_USER_ID
    g_errLog.clear();
    sessionManagerService = sptr<IRemoteObjectMocker>::MakeSptr();
    mockSms.sessionManagerServiceMap_[100] = sessionManagerService;
    EXPECT_FALSE(g_errLog.find("Get session mgr service remote failed") != std::string::npos);

    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetProcessSurfaceNodeIdByPersistentId
 * @tc.desc: test the function of GetProcessSurfaceNodeIdByPersistentId
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, GetProcessSurfaceNodeIdByPersistentId, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockMockSessionManagerService mockMockSms;
    int32_t pid = 100;
    std::vector<uint64_t> windowIdList = {1, 2, 3};
    std::vector<uint64_t> surfaceNodeIds = {1, 2, 3};
    auto service = sptr<IRemoteObjectMocker>::MakeSptr();;

    // branch 1: mock GetSessionManagerServiceInner() return nullptr
    EXPECT_CALL(mockMockSms, GetSessionManagerServiceInner(_)).WillOnce(Return(nullptr));
    mockMockSms.GetProcessSurfaceNodeIdByPersistentId(pid, windowIdList, surfaceNodeIds);
    EXPECT_TRUE(g_errLog.find("Get session manager remote failed") != std::string::npos);

    // branch 2: mock GetSceneSessionManager() return nullptr
    EXPECT_CALL(mockMockSms, GetSessionManagerServiceInner(_)).WillOnce(Return(service));
    EXPECT_CALL(mockMockSms, GetSceneSessionManager()).WillOnce(Return(nullptr));
    mockMockSms.GetProcessSurfaceNodeIdByPersistentId(pid, windowIdList, surfaceNodeIds);
    EXPECT_TRUE(g_errLog.find("Get scene session manager remote failed") != std::string::npos);

    // branch 3: cover the other branches
    g_errLog.clear();
    EXPECT_CALL(mockMockSms, GetSessionManagerServiceInner(_)).WillOnce(Return(service));
    EXPECT_CALL(mockMockSms, GetSceneSessionManager()).WillOnce(Return(service));
    mockMockSms.GetProcessSurfaceNodeIdByPersistentId(pid, windowIdList, surfaceNodeIds);
    EXPECT_FALSE(g_errLog.find("Get scene session manager remote failed") != std::string::npos);

    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: AddSMSRecoverListener
 * @tc.desc: test the function of AddSMSRecoverListener
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, AddSMSRecoverListener, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t clientUserId = 100;
    int32_t pid = 12345;
    int32_t instanceUserId = 100;
    bool isLite = false;
    
    auto listener = sptr<MockRecoverListener>::MakeSptr();
    ASSERT_NE(listener, nullptr);
    
    mockMockSms.AddSMSRecoverListener(clientUserId, pid, instanceUserId, isLite, listener);
    
    auto listeners = mockMockSms.CollectListenersByClientUserId(clientUserId, isLite);
    EXPECT_EQ(listeners.size(), 1u);
    EXPECT_EQ(listeners[0].first, pid);
}

/**
 * @tc.name: UpdateUserId2PidMapping
 * @tc.desc: test the function of UpdateUserId2PidMapping
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, UpdateUserId2PidMapping, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t userId = 100;
    int32_t pid = 12345;
    
    mockMockSms.UpdateUserId2PidMapping(userId, pid);
    int32_t retrievedPid = mockMockSms.GetWmsPidByUserId(userId);
    EXPECT_EQ(retrievedPid, pid);
}

/**
 * @tc.name: GetWmsPidByUserId
 * @tc.desc: test the function of GetWmsPidByUserId
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, GetWmsPidByUserId, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t userId = 100;
    int32_t pid = 12345;

    int32_t retrievedPid = mockMockSms.GetWmsPidByUserId(999);
    EXPECT_EQ(retrievedPid, INVALID_PID);
    
    mockMockSms.UpdateUserId2PidMapping(userId, pid);
    retrievedPid = mockMockSms.GetWmsPidByUserId(userId);
    EXPECT_EQ(retrievedPid, pid);
}

/**
 * @tc.name: RemoveUserId2PidMapping
 * @tc.desc: test the function of RemoveUserId2PidMapping
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, RemoveUserId2PidMapping, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t userId = 100;
    int32_t pid = 12345;

    mockMockSms.UpdateUserId2PidMapping(userId, pid);
    mockMockSms.RemoveUserId2PidMapping(userId);
    
    int32_t retrievedPid = mockMockSms.GetWmsPidByUserId(userId);
    EXPECT_EQ(retrievedPid, INVALID_PID);
}

/**
 * @tc.name: GetDefaultWMSUserId
 * @tc.desc: test the function of GetDefaultWMSUserId
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, GetDefaultWMSUserId, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;

    int32_t defaultUserId = mockMockSms.GetDefaultWMSUserId();
    EXPECT_EQ(defaultUserId, INVALID_USER_ID);
    
    mockMockSms.defaultWMSUserId_ = 100;
    defaultUserId = mockMockSms.GetDefaultWMSUserId();
    EXPECT_EQ(defaultUserId, 100);
}

/**
 * @tc.name: RemoveSMSRecoverListener
 * @tc.desc: test the function of RemoveSMSRecoverListener
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, RemoveSMSRecoverListener, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t clientUserId = 100;
    int32_t pid = 12345;
    int32_t instanceUserId = 100;
    bool isLite = false;

    auto listener = sptr<MockRecoverListener>::MakeSptr();
    ASSERT_NE(listener, nullptr);

    mockMockSms.AddSMSRecoverListener(clientUserId, pid, instanceUserId, isLite, listener);
    auto listeners = mockMockSms.CollectListenersByClientUserId(clientUserId, isLite);
    EXPECT_EQ(listeners.size(), 1u);
    
    mockMockSms.RemoveSMSRecoverListener(clientUserId, pid, instanceUserId, isLite);
    listeners = mockMockSms.CollectListenersByClientUserId(clientUserId, isLite);
    EXPECT_EQ(listeners.size(), 0u);
}

/**
 * @tc.name: CollectListenersByClientUserId
 * @tc.desc: test the function of CollectListenersByClientUserId
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, CollectListenersByClientUserId, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t clientUserId = 100;
    bool isLite = false;
    auto listener1 = sptr<MockRecoverListener>::MakeSptr();
    auto listener2 = sptr<MockRecoverListener>::MakeSptr();

    mockMockSms.AddSMSRecoverListener(clientUserId, 11111, 100, isLite, listener1);
    mockMockSms.AddSMSRecoverListener(clientUserId, 22222, 101, isLite, listener2);

    auto listeners = mockMockSms.CollectListenersByClientUserId(clientUserId, isLite);
    EXPECT_EQ(listeners.size(), 2u);
    
    listeners = mockMockSms.CollectListenersByClientUserId(999, isLite);
    EXPECT_EQ(listeners.size(), 0u);
}

/**
 * @tc.name: CollectListenersByInstanceUserId
 * @tc.desc: test the function of CollectListenersByInstanceUserId
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, CollectListenersByInstanceUserId, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t clientUserId = 100;
    int32_t instanceUserId = 100;
    bool isLite = false;

    auto listener1 = sptr<MockRecoverListener>::MakeSptr();
    auto listener2 = sptr<MockRecoverListener>::MakeSptr();
    mockMockSms.AddSMSRecoverListener(clientUserId, 11111, instanceUserId, isLite, listener1);
    mockMockSms.AddSMSRecoverListener(clientUserId, 22222, 200, isLite, listener2);

    auto listeners = mockMockSms.CollectListenersByInstanceUserId(clientUserId, instanceUserId, isLite);
    EXPECT_EQ(listeners.size(), 1u);
    listeners = mockMockSms.CollectListenersByInstanceUserId(clientUserId, 999, isLite);
    EXPECT_EQ(listeners.size(), 0u);
}

/**
 * @tc.name: AddClientDeathRecipient
 * @tc.desc: test the function of AddClientDeathRecipient
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, AddClientDeathRecipient, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t clientUserId = 100;
    int32_t instanceUserId = 100;
    int32_t pid = 12345;
    bool isLite = false;

    auto service = sptr<IRemoteObjectMocker>::MakeSptr();
    bool ret = mockMockSms.AddClientDeathRecipient(service, clientUserId, instanceUserId, pid, isLite);
    EXPECT_EQ(ret, true);
}

/**
 * @tc.name: UpdateScreenUserInfo01
 * @tc.desc: test UpdateScreenUserInfo normal write
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, UpdateScreenUserInfo01, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    mockMockSms.UpdateScreenUserInfo(100, 0);
    EXPECT_EQ(mockMockSms.screenId2UserId_[0], 100);
    EXPECT_EQ(mockMockSms.userId2ScreenId_[100], 0u);
}

/**
 * @tc.name: UpdateScreenUserInfo02
 * @tc.desc: test UpdateScreenUserInfo same screen overwrite (user switch)
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, UpdateScreenUserInfo02, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    mockMockSms.UpdateScreenUserInfo(100, 0);
    mockMockSms.UpdateScreenUserInfo(200, 0);
    EXPECT_EQ(mockMockSms.screenId2UserId_[0], 200);
    EXPECT_EQ(mockMockSms.userId2ScreenId_[100], 0u);
    EXPECT_EQ(mockMockSms.userId2ScreenId_[200], 0u);
}

/**
 * @tc.name: UpdateScreenUserInfo03
 * @tc.desc: test UpdateScreenUserInfo same user cross-screen overwrite
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, UpdateScreenUserInfo03, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    mockMockSms.UpdateScreenUserInfo(100, 0);
    mockMockSms.UpdateScreenUserInfo(100, 1);
    EXPECT_EQ(mockMockSms.screenId2UserId_[1], 100);
    EXPECT_EQ(mockMockSms.userId2ScreenId_[100], 1u);
    EXPECT_EQ(mockMockSms.screenId2UserId_[0], 100);
}

/**
 * @tc.name: GetUserIdOnScreen01
 * @tc.desc: test GetUserIdOnScreen screenId not exist
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, GetUserIdOnScreen01, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    int32_t result = mockMockSms.GetUserIdOnScreen(0, 100);
    EXPECT_EQ(result, INVALID_USER_ID);
}

/**
 * @tc.name: GetUserIdOnScreen02
 * @tc.desc: test GetUserIdOnScreen self is current user
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, GetUserIdOnScreen02, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    mockMockSms.screenId2UserId_[0] = 100;
    int32_t result = mockMockSms.GetUserIdOnScreen(0, 100);
    EXPECT_EQ(result, INVALID_USER_ID);
}

/**
 * @tc.name: GetUserIdOnScreen03
 * @tc.desc: test GetUserIdOnScreen predecessor user exists
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, GetUserIdOnScreen03, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    mockMockSms.screenId2UserId_[0] = 200;
    int32_t result = mockMockSms.GetUserIdOnScreen(0, 100);
    EXPECT_EQ(result, 200);
}

/**
 * @tc.name: GetUserIdOnScreen04
 * @tc.desc: test GetUserIdOnScreen empty map
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, GetUserIdOnScreen04, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    mockMockSms.screenId2UserId_.clear();
    int32_t result = mockMockSms.GetUserIdOnScreen(999, 100);
    EXPECT_EQ(result, INVALID_USER_ID);
}

/**
 * @tc.name: RemoveScreenUserMappingIfMatched01
 * @tc.desc: test RemoveScreenUserMappingIfMatched matched erase
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, RemoveScreenUserMappingIfMatched01, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    mockMockSms.screenId2UserId_[0] = 100;
    mockMockSms.RemoveScreenUserMappingIfMatched(0, 100);
    EXPECT_EQ(mockMockSms.screenId2UserId_.find(0), mockMockSms.screenId2UserId_.end());
}

/**
 * @tc.name: RemoveScreenUserMappingIfMatched02
 * @tc.desc: test RemoveScreenUserMappingIfMatched userId mismatch no erase
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, RemoveScreenUserMappingIfMatched02, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    mockMockSms.screenId2UserId_[0] = 200;
    mockMockSms.RemoveScreenUserMappingIfMatched(0, 100);
    EXPECT_EQ(mockMockSms.screenId2UserId_[0], 200);
}

/**
 * @tc.name: RemoveScreenUserMappingIfMatched03
 * @tc.desc: test RemoveScreenUserMappingIfMatched screenId not exist
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, RemoveScreenUserMappingIfMatched03, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    mockMockSms.screenId2UserId_.clear();
    mockMockSms.RemoveScreenUserMappingIfMatched(0, 100);
    EXPECT_TRUE(mockMockSms.screenId2UserId_.empty());
}

/**
 * @tc.name: GetActiveUserIds01
 * @tc.desc: test GetActiveUserIds empty map
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, GetActiveUserIds01, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    mockMockSms.screenId2UserId_.clear();
    std::vector<int32_t> activeUserIds;
    ErrCode ret = mockMockSms.GetActiveUserIds(activeUserIds);
    EXPECT_EQ(ret, ERR_OK);
    EXPECT_TRUE(activeUserIds.empty());
}

/**
 * @tc.name: GetActiveUserIds02
 * @tc.desc: test GetActiveUserIds normal map
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, GetActiveUserIds02, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    mockMockSms.screenId2UserId_[0] = 100;
    mockMockSms.screenId2UserId_[1] = 200;
    std::vector<int32_t> activeUserIds;
    ErrCode ret = mockMockSms.GetActiveUserIds(activeUserIds);
    EXPECT_EQ(ret, ERR_OK);
    EXPECT_EQ(activeUserIds.size(), 2u);
    EXPECT_TRUE(std::find(activeUserIds.begin(), activeUserIds.end(), 100) != activeUserIds.end());
    EXPECT_TRUE(std::find(activeUserIds.begin(), activeUserIds.end(), 200) != activeUserIds.end());
}

/**
 * @tc.name: GetActiveUserIds03
 * @tc.desc: test GetActiveUserIds filter INVALID_USER_ID
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, GetActiveUserIds03, TestSize.Level1)
{
    MockMockSessionManagerService mockMockSms;
    mockMockSms.screenId2UserId_[0] = 100;
    mockMockSms.screenId2UserId_[2] = INVALID_USER_ID;
    std::vector<int32_t> activeUserIds;
    ErrCode ret = mockMockSms.GetActiveUserIds(activeUserIds);
    EXPECT_EQ(ret, ERR_OK);
    EXPECT_EQ(activeUserIds.size(), 1u);
    EXPECT_EQ(activeUserIds[0], 100);
}

/**
 * @tc.name: NotifyWMSConnectedFromUserId01
 * @tc.desc: test NotifyWMSConnected first connection fromUserId=INVALID
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, NotifyWMSConnectedFromUserId01, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockMockSessionManagerService mockMockSms;
    mockMockSms.screenId2UserId_.clear();
    mockMockSms.defaultScreenId_ = 0;

    mockMockSms.NotifyWMSConnected(100, 0, true);
    EXPECT_EQ(mockMockSms.screenId2UserId_[0], 100);
    EXPECT_EQ(mockMockSms.userId2ScreenId_[100], 0u);
    EXPECT_TRUE(g_errLog.find("fromUserId: -1") != std::string::npos);

    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: NotifyWMSConnectedFromUserId02
 * @tc.desc: test NotifyWMSConnected user switch fromUserId=predecessor
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, NotifyWMSConnectedFromUserId02, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockMockSessionManagerService mockMockSms;
    mockMockSms.screenId2UserId_[0] = 100;
    mockMockSms.userId2PidMap_[100] = 500;
    mockMockSms.defaultScreenId_ = 0;
    mockMockSms.defaultWMSUserId_ = 100;

    mockMockSms.NotifyWMSConnected(200, 0, false);
    EXPECT_EQ(mockMockSms.screenId2UserId_[0], 200);
    EXPECT_EQ(mockMockSms.userId2ScreenId_[200], 0u);
    EXPECT_TRUE(g_errLog.find("fromUserId: 100") != std::string::npos);

    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: NotifyWMSConnectedFromUserId03
 * @tc.desc: test NotifyWMSConnected same user reconnect fromUserId=INVALID
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, NotifyWMSConnectedFromUserId03, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockMockSessionManagerService mockMockSms;
    mockMockSms.screenId2UserId_[0] = 100;
    mockMockSms.defaultScreenId_ = 0;
    mockMockSms.defaultWMSUserId_ = 100;

    mockMockSms.NotifyWMSConnected(100, 0, true);
    EXPECT_EQ(mockMockSms.screenId2UserId_[0], 100);
    EXPECT_TRUE(g_errLog.find("fromUserId: -1") != std::string::npos);

    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: VerifyParamsForStartAbilityToBottom001
 * @tc.desc: VerifyParamsForStartAbilityToBottom with null params returns ERR_OK
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, VerifyParamsForStartAbilityToBottom001, TestSize.Level1)
{
    // Given: no window create params delivered
    sptr<WindowCreateParams> windowCreateParams = nullptr;
    MockMockSessionManagerService mockMockSms;
 
    // When: verify the start-to-bottom params
    ErrCode ret = mockMockSms.VerifyParamsForStartAbilityToBottom(windowCreateParams);
 
    // Then: nothing to verify, the call succeeds
    EXPECT_EQ(ERR_OK, ret);
}
 
/**
 * @tc.name: VerifyParamsForStartAbilityToBottom002
 * @tc.desc: VerifyParamsForStartAbilityToBottom without positionZ returns ERR_OK
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, VerifyParamsForStartAbilityToBottom002, TestSize.Level1)
{
    // Given: window create params without positionZ set
    sptr<WindowCreateParams> windowCreateParams = sptr<WindowCreateParams>::MakeSptr();
    ASSERT_NE(windowCreateParams, nullptr);
    ASSERT_EQ(windowCreateParams->positionZ, nullptr);
    MockMockSessionManagerService mockMockSms;
 
    // When: verify the start-to-bottom params
    ErrCode ret = mockMockSms.VerifyParamsForStartAbilityToBottom(windowCreateParams);
 
    // Then: no start-to-bottom request, the call succeeds
    EXPECT_EQ(ERR_OK, ret);
}
 
/**
 * @tc.name: VerifyParamsForStartAbilityToBottom003
 * @tc.desc: VerifyParamsForStartAbilityToBottom skips permission verify when positionZ is not BOTTOM
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, VerifyParamsForStartAbilityToBottom003, TestSize.Level1)
{
    // Given: positionZ TOP plus a denied permission state, which must be ignored
    sptr<WindowCreateParams> windowCreateParams = sptr<WindowCreateParams>::MakeSptr();
    ASSERT_NE(windowCreateParams, nullptr);
    windowCreateParams->positionZ = std::make_shared<int32_t>(static_cast<int32_t>(WindowPosition::TOP));
    MockAccesstokenKit::MockAccessTokenKitRet(-1); // permission denied state
    MockMockSessionManagerService mockMockSms;
 
    // When: verify the start-to-bottom params
    ErrCode ret = mockMockSms.VerifyParamsForStartAbilityToBottom(windowCreateParams);
 
    // Then: permission verify is skipped and the call still succeeds
    EXPECT_EQ(ERR_OK, ret);
    MockAccesstokenKit::ChangeMockStateToInit(); // restore mock state in case
}
 
/**
 * @tc.name: VerifyParamsForStartAbilityToBottom004
 * @tc.desc: VerifyParamsForStartAbilityToBottom denies BOTTOM without CONTROL_DEVICE permission
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, VerifyParamsForStartAbilityToBottom004, TestSize.Level1)
{
    // Given: positionZ BOTTOM without ohos.permission.CONTROL_DEVICE granted
    sptr<WindowCreateParams> windowCreateParams = sptr<WindowCreateParams>::MakeSptr();
    ASSERT_NE(windowCreateParams, nullptr);
    windowCreateParams->positionZ = std::make_shared<int32_t>(static_cast<int32_t>(WindowPosition::BOTTOM));
    MockAccesstokenKit::MockAccessTokenKitRet(-1); // permission denied
    MockMockSessionManagerService mockMockSms;
 
    // When: verify the start-to-bottom params
    ErrCode ret = mockMockSms.VerifyParamsForStartAbilityToBottom(windowCreateParams);
 
    // Then: the permission check fails and the request is denied
    EXPECT_EQ(ERR_PERMISSION_DENIED, ret);
    MockAccesstokenKit::ChangeMockStateToInit(); // restore mock state in case
}
 
/**
 * @tc.name: VerifyParamsForStartAbilityToBottom005
 * @tc.desc: VerifyParamsForStartAbilityToBottom allows BOTTOM with CONTROL_DEVICE permission granted
 * @tc.type: FUNC
 */
HWTEST(MockSessionManagerServiceTest, VerifyParamsForStartAbilityToBottom005, TestSize.Level1)
{
    // Given: positionZ BOTTOM with ohos.permission.CONTROL_DEVICE granted
    sptr<WindowCreateParams> windowCreateParams = sptr<WindowCreateParams>::MakeSptr();
    ASSERT_NE(windowCreateParams, nullptr);
    windowCreateParams->positionZ = std::make_shared<int32_t>(static_cast<int32_t>(WindowPosition::BOTTOM));
    MockAccesstokenKit::MockAccessTokenKitRet(0); // PERMISSION_GRANTED
    MockMockSessionManagerService mockMockSms;
 
    // When: verify the start-to-bottom params
    ErrCode ret = mockMockSms.VerifyParamsForStartAbilityToBottom(windowCreateParams);
 
    // Then: the permission check passes and the start-to-bottom request is allowed
    EXPECT_EQ(ERR_OK, ret);
    MockAccesstokenKit::ChangeMockStateToInit(); // restore mock state in case
}
} // namespace
} // namespace Rosen
} // namespace OHOS
