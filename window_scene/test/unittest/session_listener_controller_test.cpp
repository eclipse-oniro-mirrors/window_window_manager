/*
 * Copyright (c) 2023-2025 Huawei Device Co., Ltd.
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
#include <pixel_map.h>

#include "display_manager_adapter.h"
#include "mission_listener_stub.h"
#include "scene_board_judgement.h"
#include "scene_session_manager.h"
#include "session/host/include/main_session.h"
#include "session/host/include/scene_session.h"
#include "session_listener_controller.h"
#include "singleton_container.h"
#include "window_manager_hilog.h"
#include "zidl/session_lifecycle_listener_stub.h"
#include "zidl/session_surface_listener_stub.h"

using namespace testing;
using namespace testing::ext;
using namespace OHOS::Media;
namespace OHOS {
namespace Rosen {
namespace {
    std::string g_logMsg;
    void MyLogCallback(const LogType type, const LogLevel level, const unsigned int domain, const char *tag,
        const char *msg)
    {
        g_logMsg = msg;
    }
}
static const std::string LISTENER_CONTROLLER_TEST_THREAD = "OS_ListenerControllerTest";

class MyMissionListener : public AAFwk::MissionListenerStub {
public:
    MyMissionListener() = default;
    ~MyMissionListener() = default;

    void OnMissionCreated(int32_t missionId) override
    {
        isMissionCreated_ = true;
    }

    void OnMissionDestroyed(int32_t missionId) override
    {
        isMissionDestroyed_ = true;
    }

    void OnMissionMovedToBackground(int32_t missionId) override
    {
        isMissionBackground_ = true;
    }

    void OnMissionSnapshotChanged(int32_t missionId) override
    {
        isMissionSnapshotChanged_ = true;
    }

    void OnMissionMovedToFront(int32_t missionId) override
    {
        isMissionMovedToFront_ = true;
    }

#ifdef SUPPORT_GRAPHICS
    void OnMissionIconUpdated(int32_t missionId, const std::shared_ptr<OHOS::Media::PixelMap>& icon) override
    {
        isMissionIconUpdated_ = true;
    }
#endif

    void OnMissionClosed(int32_t missionId) override
    {
        isMissionClosed_ = true;
    }

    void OnMissionLabelUpdated(int32_t missionId) override
    {
        isMissionLabelUpdated_ = true;
    }

    bool IsMissionCreated() const
    {
        return isMissionCreated_;
    }

    bool IsMissionDestroyed() const
    {
        return isMissionDestroyed_;
    }
    
    bool IsMissionBackground() const
    {
        return isMissionBackground_;
    }

    bool IsMissionSnapshotChanged() const
    {
        return isMissionSnapshotChanged_;
    }

    bool IsMissionMovedToFront() const
    {
        return isMissionMovedToFront_;
    }

    bool IsMissionIconUpdated() const
    {
        return isMissionIconUpdated_;
    }

    bool IsMissionClosed() const
    {
        return isMissionClosed_;
    }

    bool IsMissionLabelUpdated() const
    {
        return isMissionLabelUpdated_;
    }

private:
    bool isMissionCreated_ = false;
    bool isMissionDestroyed_ = false;
    bool isMissionSnapshotChanged_ = false;
    bool isMissionMovedToFront_ = false;
    bool isMissionIconUpdated_ = false;
    bool isMissionClosed_ = false;
    bool isMissionLabelUpdated_ = false;
    bool isMissionBackground_ = false;
};

class SessionListenerControllerTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;
    std::shared_ptr<TaskScheduler> taskScheduler_ = std::make_shared<TaskScheduler>(LISTENER_CONTROLLER_TEST_THREAD);
    std::shared_ptr<SessionListenerController> slController;
    static sptr<SceneSessionManager> ssm_;

private:
    static constexpr uint32_t WAIT_SYNC_IN_NS = 200000;
};

class MySessionLifecycleListener : public Rosen::SessionLifecycleListenerStub {
public:
    MySessionLifecycleListener() = default;
    ~MySessionLifecycleListener() override = default;
    void OnLifecycleEvent(SessionLifecycleEvent event, const LifecycleEventPayload& payload) override
    {
        event_ = event;
        payload_ = payload;
    }

    void OnAppInstanceLifecycleEvent(const LifecycleEventPayload& payload) override
    {
        appInstanceEventNotified_ = true;
        payload_ = payload;
    }

    bool IsAppInstanceEventNotified() const
    {
        return appInstanceEventNotified_;
    }

    const ISessionLifecycleListener::LifecycleEventPayload& GetPayload() const
    {
        return payload_;
    }

private:
    ISessionLifecycleListener::SessionLifecycleEvent event_;
    ISessionLifecycleListener::LifecycleEventPayload payload_;
    bool appInstanceEventNotified_ = false;
};

class MySessionSurfaceListener : public Rosen::SessionSurfaceListenerStub {
public:
    MySessionSurfaceListener() = default;
    ~MySessionSurfaceListener() override = default;

    void OnSessionSurfaceEvent(SessionSurfaceEvent event, const SurfaceEventPayload& payload) override
    {
        surfaceEvent_ = event;
        surfacePayload_ = payload;
        surfaceEventNotified_ = true;
    }

    bool IsSurfaceEventNotified() const
    {
        return surfaceEventNotified_;
    }

    const ISessionSurfaceListener::SurfaceEventPayload& GetSurfacePayload() const
    {
        return surfacePayload_;
    }

    SessionSurfaceEvent GetSurfaceEvent() const
    {
        return surfaceEvent_;
    }

private:
    SessionSurfaceEvent surfaceEvent_ = SessionSurfaceEvent::EVENT_END;
    ISessionSurfaceListener::SurfaceEventPayload surfacePayload_;
    bool surfaceEventNotified_ = false;
};

sptr<SceneSessionManager> SessionListenerControllerTest::ssm_ = nullptr;

void SessionListenerControllerTest::SetUpTestCase()
{
    ssm_ = &SceneSessionManager::GetInstance();
}

void SessionListenerControllerTest::TearDownTestCase()
{
    ssm_ = nullptr;
}

void SessionListenerControllerTest::SetUp()
{
    slController = std::make_shared<SessionListenerController>(taskScheduler_);
}

void SessionListenerControllerTest::TearDown()
{
    usleep(WAIT_SYNC_IN_NS);
}

namespace {
/**
 * @tc.name: AddSessionListener
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionListenerControllerTest, AddSessionListener, TestSize.Level1)
{
    sptr<ISessionListener> listener;
    ASSERT_EQ(listener, nullptr);
    WSError res = slController->AddSessionListener(listener);
    ASSERT_EQ(res, WSError::WS_ERROR_INVALID_PARAM);

    listener = sptr<MyMissionListener>::MakeSptr();
    EXPECT_NE(nullptr, listener);
    res = slController->AddSessionListener(listener);
    EXPECT_EQ(WSError::WS_OK, res);

    auto iSession = listener;
    WSError newRes = slController->AddSessionListener(iSession);
    EXPECT_EQ(WSError::WS_OK, newRes);
}

/**
 * @tc.name: DelSessionListener
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionListenerControllerTest, DelSessionListener, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    sptr<ISessionListener> listener;
    ASSERT_EQ(listener, nullptr);
    slController->DelSessionListener(listener);
    EXPECT_TRUE(g_logMsg.find("listener is invalid") != std::string::npos);
    int32_t persistentId = 1;
    slController->NotifySessionLabelUpdated(persistentId);
    EXPECT_TRUE(g_logMsg.find("1") != std::string::npos);

    listener = sptr<MyMissionListener>::MakeSptr();
    slController->DelSessionListener(listener);
    EXPECT_NE(nullptr, listener);
    EXPECT_FALSE(g_logMsg.find("success") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: NotifySessionCreated
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionCreated, TestSize.Level1)
{
    int32_t persistentId = -1;
    slController->NotifySessionCreated(persistentId);

    persistentId = 1;
    slController->NotifySessionCreated(persistentId);
    ASSERT_EQ(persistentId, 1);

    slController->NotifySessionCreated(persistentId);
    EXPECT_EQ(persistentId, 1);
}

/**
 * @tc.name: NotifySessionBackground
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionBackground, TestSize.Level1)
{
    int32_t persistentId = -1;
    ASSERT_NE(slController, nullptr);
    slController->NotifySessionBackground(persistentId);

    persistentId = 1;
    slController->NotifySessionBackground(persistentId);
}

/**
 * @tc.name: NotifySessionDestroyed
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionDestroyed, TestSize.Level1)
{
    int32_t persistentId = -1;
    slController->NotifySessionDestroyed(persistentId);

    persistentId = 1;
    slController->NotifySessionDestroyed(persistentId);
    ASSERT_EQ(persistentId, 1);

    slController->NotifySessionDestroyed(persistentId);
    EXPECT_EQ(1, persistentId);
}

/**
 * @tc.name: HandleUnInstallApp1
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionListenerControllerTest, HandleUnInstallApp1, TestSize.Level1)
{
    std::list<int32_t> sessions;
    slController->HandleUnInstallApp(sessions);
    EXPECT_EQ(0, sessions.size());
}

/**
 * @tc.name: HandleUnInstallApp2
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionListenerControllerTest, HandleUnInstallApp2, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    std::list<int32_t> sessions;
    sessions.push_front(1);
    slController->HandleUnInstallApp(sessions);
    EXPECT_NE(0, sessions.size());
    int32_t persistentId = 1;
    slController->NotifySessionLabelUpdated(persistentId);
    EXPECT_TRUE(g_logMsg.find("1") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: NotifySessionSnapshotChanged
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionSnapshotChanged, TestSize.Level1)
{
    int32_t persistentId = -1;
    slController->NotifySessionSnapshotChanged(persistentId);

    persistentId = 1;
    slController->NotifySessionSnapshotChanged(persistentId);
    ASSERT_EQ(persistentId, 1);
}

/**
 * @tc.name: NotifySessionMovedToFront
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionMovedToFront, TestSize.Level1)
{
    int32_t persistentId = -1;
    slController->NotifySessionMovedToFront(persistentId);

    persistentId = 1;
    slController->NotifySessionMovedToFront(persistentId);
    ASSERT_EQ(persistentId, 1);
}

/**
 * @tc.name: NotifySessionFocused
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionFocused, TestSize.Level1)
{
    int32_t persistentId = -1;
    slController->NotifySessionFocused(persistentId);

    persistentId = 1;
    slController->NotifySessionFocused(persistentId);
    ASSERT_EQ(persistentId, 1);
}

/**
 * @tc.name: NotifySessionUnfocused
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionUnfocused, TestSize.Level1)
{
    int32_t persistentId = -1;
    slController->NotifySessionUnfocused(persistentId);

    persistentId = 1;
    slController->NotifySessionUnfocused(persistentId);
    ASSERT_EQ(persistentId, 1);
}

/**
 * @tc.name: NotifySessionClosed
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionClosed, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    SessionInfo info;
    info.bundleName_ = "bundleName";
    info.moduleName_ = "moduleName";
    info.abilityName_ = "abilityName";
    info.appIndex_ = 0;
    info.persistentId_ = -1;
    slController->NotifySessionClosed(info);
    EXPECT_FALSE(g_logMsg.find("-1") != std::string::npos);

    info.persistentId_ = 1;
    slController->NotifySessionClosed(info);
    EXPECT_TRUE(g_logMsg.find("1") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: NotifySessionLabelUpdated
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionLabelUpdated, TestSize.Level1)
{
    int32_t persistentId = -1;
    slController->NotifySessionLabelUpdated(persistentId);

    persistentId = 1;
    slController->NotifySessionLabelUpdated(persistentId);
    ASSERT_EQ(persistentId, 1);
}

/**
 * @tc.name: OnListenerDied
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionListenerControllerTest, OnListenerDied, TestSize.Level1)
{
    sptr<IRemoteObject> remote;
    ASSERT_NE(nullptr, slController);
    slController->OnListenerDied(remote);
    EXPECT_EQ(nullptr, remote);

    if (SingletonContainer::Get<ScreenManagerAdapter>().InitDMSProxy()) {
        if (SceneBoardJudgement::IsSceneBoardEnabled()) {
            remote = SingletonContainer::Get<ScreenManagerAdapter>().screenSessionManagerServiceProxy_->AsObject();
        } else {
            remote = SingletonContainer::Get<ScreenManagerAdapter>().displayManagerServiceProxy_->AsObject();
        }
        slController->OnListenerDied(remote);
        EXPECT_NE(nullptr, remote);
    }
}

/**
 * @tc.name: NotifySessionIconChanged
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionIconChanged, TestSize.Level1)
{
#ifndef SUPPORT_GRAPHICS
#define SUPPORT_GRAPHICS
    int32_t persistentId = -1;

    int32_t pixelMapWidth = 4;
    int32_t pixelMapHeight = 3;
    std::unique_ptr<OHOS::Media::PixelMap> pixelMap = std::make_unique<OHOS::Media::PixelMap>();
    OHOS::Media::ImageInfo info;
    info.size.width = pixelMapWidth;
    info.size.height = pixelMapHeight;
    info.pixelFormat = OHOS::Media::PixelFormat::RGB_888;
    pixelMap->SetImageInfo(info);
    std::shared_ptr<OHOS::Media::PixelMap> icon = std::move(pixelMap);
    slController->NotifySessionIconChanged(persistentId, icon);
    sptr<MyMissionListener> myListener = sptr<MyMissionListener>::MakeSptr();
    EXPECT_NE(myListener, nullptr);
    bool res = myListener->IsMissionIconUpdated();
    EXPECT_EQ(res, false);

    persistentId = 1;
    sptr<ISessionListener> listener = sptr<MyMissionListener>::MakeSptr();
    EXPECT_NE(listener, nullptr);
    slController->sessionListeners_.push_back(listener);
    slController->NotifySessionIconChanged(persistentId, icon);
    res = myListener->IsMissionIconUpdated();
    EXPECT_EQ(res, true);
    slController->sessionListeners_.clear();
#endif
}

/**
 * @tc.name: ListenerDeathRecipient
 * @tc.desc: ListenerDeathRecipient class test
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, ListenerDeathRecipient, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "TaskSchedulerText: task_scheduler_test001 start";
    EXPECT_EQ(nullptr, slController->listenerDeathRecipient_);
    sptr<ISessionListener> listener = sptr<MyMissionListener>::MakeSptr();
    slController->AddSessionListener(listener);
    EXPECT_NE(nullptr, slController->listenerDeathRecipient_);

    if (SingletonContainer::Get<ScreenManagerAdapter>().InitDMSProxy()) {
        sptr<IRemoteObject> remote;
        if (SceneBoardJudgement::IsSceneBoardEnabled()) {
            remote = SingletonContainer::Get<ScreenManagerAdapter>().screenSessionManagerServiceProxy_->AsObject();
        } else {
            remote = SingletonContainer::Get<ScreenManagerAdapter>().displayManagerServiceProxy_->AsObject();
        }
        slController->listenerDeathRecipient_->OnRemoteDied(remote);
        EXPECT_NE(nullptr, remote);
    }
    GTEST_LOG_(INFO) << "TaskSchedulerText: task_scheduler_test001 end";
}

/**
 * @tc.name: Register
 * @tc.desc: Register By Bundle
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, RegisterSessionLifecycleListenerByBundles, TestSize.Level1)
{
    std::vector<std::string> bundleNameList1 = { "bundle1", "bundle2" };
    WMError res = slController->RegisterSessionLifecycleListener(nullptr, bundleNameList1);
    ASSERT_EQ(res, WMError::WM_ERROR_INVALID_PARAM);

    sptr<ISessionLifecycleListener> listener = sptr<MySessionLifecycleListener>::MakeSptr();
    ASSERT_NE(listener, nullptr);
    res = slController->RegisterSessionLifecycleListener(listener, bundleNameList1);
    ASSERT_EQ(res, WMError::WM_OK);

    std::vector<std::string> bundleNameList2;
    res = slController->RegisterSessionLifecycleListener(listener, bundleNameList2);
    ASSERT_EQ(res, WMError::WM_OK);
}

/**
 * @tc.name: Register
 * @tc.desc: Register By Id
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, RegisterSessionLifecycleListenerByIds, TestSize.Level1)
{
    std::vector<int32_t> persistentIdList1 = { 1, 2 };
    WMError res = slController->RegisterSessionLifecycleListener(nullptr, persistentIdList1);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_PARAM);

    sptr<ISessionLifecycleListener> listener = sptr<MySessionLifecycleListener>::MakeSptr();
    ASSERT_NE(listener, nullptr);
    res = slController->RegisterSessionLifecycleListener(listener, persistentIdList1);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_PARAM);

    std::vector<int32_t> persistentIdList2;
    res = slController->RegisterSessionLifecycleListener(listener, persistentIdList2);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_PARAM);

    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "MainAbility";
    info.moduleName_ = "entry";
    info.persistentId_ = 101;
    info.appIndex_ = 0;
    sptr<SceneSession> sceneSession = sptr<MainSession>::MakeSptr(info, nullptr);
    sceneSession->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    ssm_->sceneSessionMap_.insert({ 101, sceneSession });
    res = slController->RegisterSessionLifecycleListener(listener, persistentIdList1);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: RegisterSessionLifecycleListenerByAppInstance
 * @tc.desc: Register session lifecycle listener by bundle+appIndex+appInstanceKey
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, RegisterSessionLifecycleListenerByAppInstance, TestSize.Level1)
{
    std::string bundleName = "com.example.myapp";
    int32_t appIndex = 0;
    std::string appInstanceKey = "";
    WMError res = slController->RegisterSessionLifecycleListener(nullptr, bundleName, appIndex, appInstanceKey);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_PARAM);

    sptr<ISessionLifecycleListener> listener = sptr<MySessionLifecycleListener>::MakeSptr();
    ASSERT_NE(listener, nullptr);

    res = slController->RegisterSessionLifecycleListener(listener, "", appIndex, appInstanceKey);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_PARAM);

    res = slController->RegisterSessionLifecycleListener(listener, bundleName, -1, "appInstanceKey");
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_PARAM);

    res = slController->RegisterSessionLifecycleListener(listener, bundleName, appIndex, appInstanceKey);
    EXPECT_EQ(res, WMError::WM_OK);

    std::string tooLongBundleName(2048, 'a');
    res = slController->RegisterSessionLifecycleListener(listener, tooLongBundleName, appIndex, appInstanceKey);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: RegisterSessionLifecycleListenerByAppInstance_AppendSameKey
 * @tc.desc: Register by appInstance should append listeners when key already exists
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, RegisterSessionLifecycleListenerByAppInstance_AppendSameKey, TestSize.Level1)
{
    sptr<MySessionLifecycleListener> myListener1 = sptr<MySessionLifecycleListener>::MakeSptr();
    ASSERT_NE(myListener1, nullptr);

    sptr<MySessionLifecycleListener> myListener2 = sptr<MySessionLifecycleListener>::MakeSptr();
    ASSERT_NE(myListener2, nullptr);

    WMError res = slController->RegisterSessionLifecycleListener(myListener1, "com.example.myapp", 8, "same_key");
    ASSERT_EQ(res, WMError::WM_OK);
    res = slController->RegisterSessionLifecycleListener(myListener2, "com.example.myapp", 8, "same_key");
    ASSERT_EQ(res, WMError::WM_OK);

    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "MainAbility";
    info.moduleName_ = "entry";
    info.appIndex_ = 8;
    info.appInstanceKey_ = "same_key";
    info.persistentId_ = 208;
    sptr<SceneSession> session = sptr<MainSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);

    slController->NotifyAppInstanceLifecycleEvent(SessionState::STATE_ACTIVE, session);
    usleep(WAIT_SYNC_IN_NS);

    EXPECT_TRUE(myListener1->IsAppInstanceEventNotified());
    EXPECT_TRUE(myListener2->IsAppInstanceEventNotified());
}

/**
 * @tc.name: NotifyAppInstanceLifecycleEvent_MatchedAppInstance
 * @tc.desc: Notify app instance lifecycle event for matched bundle+appIndex+appInstanceKey
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, NotifyAppInstanceLifecycleEvent_MatchedAppInstance, TestSize.Level1)
{
    sptr<MySessionLifecycleListener> myListener = sptr<MySessionLifecycleListener>::MakeSptr();
    ASSERT_NE(myListener, nullptr);

    WMError res = slController->RegisterSessionLifecycleListener(myListener, "com.example.myapp", 1, "app_instance_a");
    ASSERT_EQ(res, WMError::WM_OK);

    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "MainAbility";
    info.moduleName_ = "entry";
    info.appIndex_ = 1;
    info.appInstanceKey_ = "app_instance_a";
    info.persistentId_ = 201;
    sptr<SceneSession> session = sptr<MainSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);

    slController->NotifyAppInstanceLifecycleEvent(SessionState::STATE_ACTIVE, session);
    usleep(WAIT_SYNC_IN_NS);

    EXPECT_TRUE(myListener->IsAppInstanceEventNotified());
    EXPECT_EQ(myListener->GetPayload().persistentId_, info.persistentId_);
    EXPECT_EQ(myListener->GetPayload().bundleName_, info.bundleName_);
    EXPECT_EQ(myListener->GetPayload().appIndex_, info.appIndex_);
    EXPECT_EQ(myListener->GetPayload().appInstanceKey_, info.appInstanceKey_);
    EXPECT_EQ(myListener->GetPayload().sessionState_, SessionState::STATE_ACTIVE);
}

/**
 * @tc.name: NotifyAppInstanceLifecycleEvent_MismatchedAppInstance
 * @tc.desc: Do not notify app instance lifecycle event when appInstanceKey does not match
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, NotifyAppInstanceLifecycleEvent_MismatchedAppInstance, TestSize.Level1)
{
    sptr<MySessionLifecycleListener> myListener = sptr<MySessionLifecycleListener>::MakeSptr();
    ASSERT_NE(myListener, nullptr);

    WMError res = slController->RegisterSessionLifecycleListener(myListener, "com.example.myapp", 2, "app_instance_a");
    ASSERT_EQ(res, WMError::WM_OK);

    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "MainAbility";
    info.moduleName_ = "entry";
    info.appIndex_ = 2;
    info.appInstanceKey_ = "app_instance_b";
    info.persistentId_ = 202;
    sptr<SceneSession> session = sptr<MainSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);

    slController->NotifyAppInstanceLifecycleEvent(SessionState::STATE_BACKGROUND, session);
    usleep(WAIT_SYNC_IN_NS);

    EXPECT_FALSE(myListener->IsAppInstanceEventNotified());
}

/**
 * @tc.name: ConstructBatchPayload
 * @tc.desc: Construct batch payload from scene sessions
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, ConstructBatchPayload, TestSize.Level1)
{
    std::vector<sptr<SceneSession>> sessions;

    SessionInfo info1;
    info1.bundleName_ = "com.example.myapp";
    info1.abilityName_ = "MainAbility1";
    info1.moduleName_ = "entry";
    info1.appIndex_ = 1;
    info1.persistentId_ = 301;
    info1.appInstanceKey_ = "instance_1";
    info1.screenId_ = 11;
    sptr<SceneSession> session1 = sptr<MainSession>::MakeSptr(info1, nullptr);
    ASSERT_NE(session1, nullptr);
    session1->SetSessionState(SessionState::STATE_ACTIVE);
    sessions.emplace_back(session1);

    SessionInfo info2;
    info2.bundleName_ = "com.example.myapp";
    info2.abilityName_ = "MainAbility2";
    info2.moduleName_ = "feature";
    info2.appIndex_ = 2;
    info2.persistentId_ = 302;
    info2.appInstanceKey_ = "instance_2";
    info2.screenId_ = 12;
    sptr<SceneSession> session2 = sptr<MainSession>::MakeSptr(info2, nullptr);
    ASSERT_NE(session2, nullptr);
    session2->SetSessionState(SessionState::STATE_BACKGROUND);
    sessions.emplace_back(session2);

    std::vector<ISessionLifecycleListener::LifecycleEventPayload> payloads;
    slController->ConstructBatchPayload(payloads, sessions);

    ASSERT_EQ(payloads.size(), 2);
    EXPECT_EQ(payloads[0].bundleName_, info1.bundleName_);
    EXPECT_EQ(payloads[0].abilityName_, info1.abilityName_);
    EXPECT_EQ(payloads[0].moduleName_, info1.moduleName_);
    EXPECT_EQ(payloads[0].appIndex_, info1.appIndex_);
    EXPECT_EQ(payloads[0].persistentId_, info1.persistentId_);
    EXPECT_EQ(payloads[0].appInstanceKey_, info1.appInstanceKey_);
    EXPECT_EQ(payloads[0].screenId_, info1.screenId_);
    EXPECT_EQ(payloads[0].sessionState_, SessionState::STATE_ACTIVE);

    EXPECT_EQ(payloads[1].bundleName_, info2.bundleName_);
    EXPECT_EQ(payloads[1].abilityName_, info2.abilityName_);
    EXPECT_EQ(payloads[1].moduleName_, info2.moduleName_);
    EXPECT_EQ(payloads[1].appIndex_, info2.appIndex_);
    EXPECT_EQ(payloads[1].persistentId_, info2.persistentId_);
    EXPECT_EQ(payloads[1].appInstanceKey_, info2.appInstanceKey_);
    EXPECT_EQ(payloads[1].screenId_, info2.screenId_);
    EXPECT_EQ(payloads[1].sessionState_, SessionState::STATE_BACKGROUND);
}

/**
 * @tc.name: ConstructBatchPayload_EmptySessions
 * @tc.desc: Construct batch payload with empty scene sessions
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, ConstructBatchPayload_EmptySessions, TestSize.Level1)
{
    std::vector<sptr<SceneSession>> sessions;
    std::vector<ISessionLifecycleListener::LifecycleEventPayload> payloads;

    slController->ConstructBatchPayload(payloads, sessions);
    ASSERT_TRUE(payloads.empty());
}

HWTEST_F(SessionListenerControllerTest, NotifyAppInstanceLifecycleEvent_NullSession, TestSize.Level1)
{
    sptr<MySessionLifecycleListener> myListener = sptr<MySessionLifecycleListener>::MakeSptr();
    ASSERT_NE(myListener, nullptr);

    WMError res = slController->RegisterSessionLifecycleListener(
        myListener, "com.example.myapp", 1, "");
    ASSERT_EQ(res, WMError::WM_OK);

    slController->NotifyAppInstanceLifecycleEvent(SessionState::STATE_ACTIVE, nullptr);
    usleep(WAIT_SYNC_IN_NS);

    EXPECT_FALSE(myListener->IsAppInstanceEventNotified());
}

HWTEST_F(SessionListenerControllerTest, NotifyAppInstanceLifecycleEvent_EmptyKeyWithMainSession, TestSize.Level1)
{
    sptr<MySessionLifecycleListener> myListener = sptr<MySessionLifecycleListener>::MakeSptr();
    ASSERT_NE(myListener, nullptr);

    SessionInfo mainInfo;
    mainInfo.bundleName_ = "com.example.myapp";
    mainInfo.abilityName_ = "MainAbility";
    mainInfo.moduleName_ = "entry";
    mainInfo.appIndex_ = 3;
    mainInfo.appInstanceKey_ = "main_instance_key";
    mainInfo.persistentId_ = 301;
    sptr<SceneSession> mainSession = sptr<MainSession>::MakeSptr(mainInfo, nullptr);
    ASSERT_NE(mainSession, nullptr);

    WMError res = slController->RegisterSessionLifecycleListener(
        myListener, "com.example.myapp", 3, "main_instance_key");
    ASSERT_EQ(res, WMError::WM_OK);

    SessionInfo subInfo;
    subInfo.bundleName_ = "com.example.myapp";
    subInfo.abilityName_ = "SubAbility";
    subInfo.moduleName_ = "entry";
    subInfo.appIndex_ = 3;
    subInfo.persistentId_ = 302;
    sptr<SceneSession> subSession = sptr<SceneSession>::MakeSptr(subInfo, nullptr);
    ASSERT_NE(subSession, nullptr);
    subSession->property_->SetWindowType(WindowType::APP_SUB_WINDOW_BASE);
    subSession->parentSession_ = mainSession;

    slController->NotifyAppInstanceLifecycleEvent(SessionState::STATE_ACTIVE, subSession);
    usleep(WAIT_SYNC_IN_NS);

    EXPECT_TRUE(myListener->IsAppInstanceEventNotified());
    EXPECT_TRUE(myListener->GetPayload().appInstanceKey_.empty());
}

HWTEST_F(SessionListenerControllerTest, NotifyAppInstanceLifecycleEvent_EmptyKeyNoMainSession, TestSize.Level1)
{
    sptr<MySessionLifecycleListener> myListener = sptr<MySessionLifecycleListener>::MakeSptr();
    ASSERT_NE(myListener, nullptr);

    WMError res = slController->RegisterSessionLifecycleListener(
        myListener, "com.example.myapp", 4, "");
    ASSERT_EQ(res, WMError::WM_OK);

    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "Ability";
    info.moduleName_ = "entry";
    info.appIndex_ = 4;
    info.persistentId_ = 401;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    session->property_->SetWindowType(WindowType::WINDOW_TYPE_INPUT_METHOD_FLOAT);

    slController->NotifyAppInstanceLifecycleEvent(SessionState::STATE_FOREGROUND, session);
    usleep(WAIT_SYNC_IN_NS);

    EXPECT_TRUE(myListener->IsAppInstanceEventNotified());
    EXPECT_TRUE(myListener->GetPayload().appInstanceKey_.empty());
}

HWTEST_F(SessionListenerControllerTest, NotifyAppInstanceLifecycleEvent_WildcardNotify, TestSize.Level1)
{
    sptr<MySessionLifecycleListener> specificListener = sptr<MySessionLifecycleListener>::MakeSptr();
    ASSERT_NE(specificListener, nullptr);

    sptr<MySessionLifecycleListener> wildcardListener = sptr<MySessionLifecycleListener>::MakeSptr();
    ASSERT_NE(wildcardListener, nullptr);

    WMError res = slController->RegisterSessionLifecycleListener(
        specificListener, "com.example.myapp", 5, "specific_key");
    ASSERT_EQ(res, WMError::WM_OK);
    res = slController->RegisterSessionLifecycleListener(
        wildcardListener, "com.example.myapp", 5, "");
    ASSERT_EQ(res, WMError::WM_OK);

    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "MainAbility";
    info.moduleName_ = "entry";
    info.appIndex_ = 5;
    info.appInstanceKey_ = "specific_key";
    info.persistentId_ = 501;
    sptr<SceneSession> session = sptr<MainSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);

    slController->NotifyAppInstanceLifecycleEvent(SessionState::STATE_ACTIVE, session);
    usleep(WAIT_SYNC_IN_NS);

    EXPECT_TRUE(specificListener->IsAppInstanceEventNotified());
    EXPECT_TRUE(wildcardListener->IsAppInstanceEventNotified());
}

HWTEST_F(SessionListenerControllerTest, NotifyAppInstanceListeners_EmptyKeyNotNotifySpecificListener, TestSize.Level1)
{
    sptr<MySessionLifecycleListener> specificListener = sptr<MySessionLifecycleListener>::MakeSptr();
    ASSERT_NE(specificListener, nullptr);

    sptr<MySessionLifecycleListener> wildcardListener = sptr<MySessionLifecycleListener>::MakeSptr();
    ASSERT_NE(wildcardListener, nullptr);

    WMError res = slController->RegisterSessionLifecycleListener(
        specificListener, "com.example.myapp", 6, "specific_key");
    ASSERT_EQ(res, WMError::WM_OK);
    res = slController->RegisterSessionLifecycleListener(
        wildcardListener, "com.example.myapp", 6, "");
    ASSERT_EQ(res, WMError::WM_OK);

    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "MainAbility";
    info.moduleName_ = "entry";
    info.appIndex_ = 6;
    info.persistentId_ = 601;
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(session, nullptr);
    session->property_->SetWindowType(WindowType::WINDOW_TYPE_INPUT_METHOD_FLOAT);

    slController->NotifyAppInstanceLifecycleEvent(SessionState::STATE_ACTIVE, session);
    usleep(WAIT_SYNC_IN_NS);

    EXPECT_FALSE(specificListener->IsAppInstanceEventNotified());
    EXPECT_TRUE(wildcardListener->IsAppInstanceEventNotified());
}

/**
 * @tc.name: UnregisterSessionLifecycleListener
 * @tc.desc: UnregisterSessionLifecycleListener
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, UnregisterSessionLifecycleListener, TestSize.Level1)
{
    WMError res = slController->UnregisterSessionLifecycleListener(nullptr);
    ASSERT_EQ(res, WMError::WM_ERROR_INVALID_PARAM);

    sptr<ISessionLifecycleListener> listener = sptr<MySessionLifecycleListener>::MakeSptr();
    ASSERT_NE(listener, nullptr);
    res = slController->UnregisterSessionLifecycleListener(listener);
    ASSERT_EQ(res, WMError::WM_OK);
}

/**
 * @tc.name: NotifySessionLifecycleEvent01
 * @tc.desc: NotifySessionLifecycleEvent01
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionLifecycleEvent01, Function | SmallTest | Level2)
{
    sptr<MySessionLifecycleListener> myListener = new MySessionLifecycleListener();
    sptr<ISessionLifecycleListener> listener = iface_cast<ISessionLifecycleListener>(myListener->AsObject());
    ASSERT_NE(listener, nullptr);
    std::vector<std::string> bundleNameList;
    slController->RegisterSessionLifecycleListener(listener, bundleNameList);

    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "MainAbility";
    info.moduleName_ = "entry";
    info.persistentId_ = 101;
    info.appIndex_ = 0;

    slController->NotifySessionLifecycleEvent(ISessionLifecycleListener::SessionLifecycleEvent::CREATED, info);
    usleep(WAIT_SYNC_IN_NS);
    ASSERT_EQ(myListener->event_, ISessionLifecycleListener::SessionLifecycleEvent::CREATED);

    slController->UnregisterSessionLifecycleListener(listener);
    bundleNameList.emplace_back("com.example.myapp");
    slController->RegisterSessionLifecycleListener(listener, bundleNameList);
    slController->NotifySessionLifecycleEvent(ISessionLifecycleListener::SessionLifecycleEvent::BACKGROUND, info);
    usleep(WAIT_SYNC_IN_NS);
    ASSERT_EQ(myListener->event_, ISessionLifecycleListener::SessionLifecycleEvent::BACKGROUND);
}

/**
 * @tc.name: NotifySessionLifecycleEvent02
 * @tc.desc: NotifySessionLifecycleEvent02
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionLifecycleEvent02, Function | SmallTest | Level2)
{
    sptr<MySessionLifecycleListener> myListener = new MySessionLifecycleListener();
    sptr<ISessionLifecycleListener> listener = iface_cast<ISessionLifecycleListener>(myListener->AsObject());
    ASSERT_NE(listener, nullptr);
    std::vector<int32_t> persistentIdList = { 102 };
    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "MainAbility";
    info.moduleName_ = "entry";
    info.persistentId_ = 102;
    info.appIndex_ = 0;
    sptr<SceneSession> sceneSession = sptr<MainSession>::MakeSptr(info, nullptr);
    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ssm_->sceneSessionMap_.insert({ 102, sceneSession });
    slController->RegisterSessionLifecycleListener(listener, persistentIdList);
    slController->NotifySessionLifecycleEvent(ISessionLifecycleListener::SessionLifecycleEvent::CREATED, info);
    usleep(WAIT_SYNC_IN_NS);
    EXPECT_EQ(myListener->event_, ISessionLifecycleListener::SessionLifecycleEvent::CREATED);
}

/**
 * @tc.name: NotifySessionLifecycleEvent03
 * @tc.desc: NotifySessionLifecycleEvent03
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionLifecycleEvent03, Function | SmallTest | Level2)
{
    sptr<MySessionLifecycleListener> myListener = new MySessionLifecycleListener();
    sptr<ISessionLifecycleListener> listener = iface_cast<ISessionLifecycleListener>(myListener->AsObject());
    ASSERT_NE(listener, nullptr);
    std::vector<int32_t> persistentIdList = { 103 };
    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "MainAbility";
    info.moduleName_ = "entry";
    info.persistentId_ = 103;
    info.appIndex_ = 0;
    sptr<SceneSession> sceneSession = sptr<MainSession>::MakeSptr(info, nullptr);
    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ssm_->sceneSessionMap_.insert({ 103, sceneSession });
    sceneSession->SetSessionState(SessionState::STATE_CONNECT);
    slController->RegisterSessionLifecycleListener(listener, persistentIdList);
    ssm_->RequestSceneSessionActivation(sceneSession, true);
    slController->NotifySessionLifecycleEvent(ISessionLifecycleListener::SessionLifecycleEvent::CREATED, info);
    usleep(WAIT_SYNC_IN_NS);
    EXPECT_EQ(myListener->event_, ISessionLifecycleListener::SessionLifecycleEvent::CREATED);

    sceneSession->SetSessionState(SessionState::STATE_ACTIVE);
    ssm_->RequestSceneSessionActivation(sceneSession, true);
    slController->NotifySessionLifecycleEvent(ISessionLifecycleListener::SessionLifecycleEvent::ACTIVE, info);
    usleep(WAIT_SYNC_IN_NS);
    EXPECT_EQ(myListener->event_, ISessionLifecycleListener::SessionLifecycleEvent::ACTIVE);
}

/**
 * @tc.name: NotifySessionTransferToTargetScreenEvent01_ByPersistentId
 * @tc.desc: NotifySessionTransferToTargetScreenEvent01_ByPersistentId
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionTransferToTargetScreenEvent01_ByPersistentId, TestSize.Level1)
{
    sptr<MySessionLifecycleListener> myListener = new MySessionLifecycleListener();
    sptr<ISessionLifecycleListener> listener = iface_cast<ISessionLifecycleListener>(myListener->AsObject());
    ASSERT_NE(listener, nullptr);
    std::vector<int32_t> persistentIdList = { 111 };
    slController->RegisterSessionLifecycleListener(listener, persistentIdList);

    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "MainAbility";
    info.moduleName_ = "entry";
    info.persistentId_ = -1;
    info.appIndex_ = 0;
    uint32_t resultCode = 0;
    uint64_t fromScreenId = 0;
    uint64_t toScreenId = 1;

    slController->NotifySessionTransferToTargetScreenEvent(info, resultCode, fromScreenId, toScreenId);
    usleep(WAIT_SYNC_IN_NS);
    EXPECT_EQ(myListener->event_, ISessionLifecycleListener::SessionLifecycleEvent::CREATED);

    info.persistentId_ = 111;
    LifeCycleChangeReason reason = LifeCycleChangeReason::BACK_TO_DESKTOP;
    slController->NotifySessionTransferToTargetScreenEvent(info, resultCode, fromScreenId, toScreenId, reason);
    usleep(WAIT_SYNC_IN_NS);
    EXPECT_EQ(myListener->event_, ISessionLifecycleListener::SessionLifecycleEvent::TRANSFER_TO_TARGET_SCREEN);
    EXPECT_EQ(myListener->payload_.persistentId_, info.persistentId_);
    EXPECT_EQ(myListener->payload_.fromScreenId_, fromScreenId);
    EXPECT_EQ(myListener->payload_.toScreenId_, toScreenId);
    EXPECT_EQ(myListener->payload_.resultCode_, resultCode);
    EXPECT_EQ(myListener->payload_.lifeCycleChangeReason_, reason);
}

/**
 * @tc.name: NotifySessionTransferToTargetScreenEvent02_ByBundleName
 * @tc.desc: NotifySessionTransferToTargetScreenEvent02_ByBundleName
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionTransferToTargetScreenEvent02_ByBundleName, TestSize.Level1)
{
    sptr<MySessionLifecycleListener> myListener = new MySessionLifecycleListener();
    sptr<ISessionLifecycleListener> listener = iface_cast<ISessionLifecycleListener>(myListener->AsObject());
    ASSERT_NE(listener, nullptr);
    std::vector<std::string> bundleNameList;
    bundleNameList.emplace_back("com.example.myapp");
    slController->RegisterSessionLifecycleListener(listener, bundleNameList);

    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "MainAbility";
    info.moduleName_ = "entry";
    info.persistentId_ = 11;
    info.appIndex_ = 0;
    uint32_t resultCode = 0;
    uint64_t fromScreenId = 0;
    uint64_t toScreenId = 1;

    slController->NotifySessionTransferToTargetScreenEvent(info, resultCode, fromScreenId, toScreenId);
    usleep(WAIT_SYNC_IN_NS);
    EXPECT_EQ(myListener->event_, ISessionLifecycleListener::SessionLifecycleEvent::TRANSFER_TO_TARGET_SCREEN);
    EXPECT_EQ(myListener->payload_.persistentId_, info.persistentId_);
    EXPECT_EQ(myListener->payload_.fromScreenId_, fromScreenId);
    EXPECT_EQ(myListener->payload_.toScreenId_, toScreenId);
    EXPECT_EQ(myListener->payload_.resultCode_, resultCode);
}

/**
 * @tc.name: NotifySessionTransferToTargetScreenEvent03_ByAll
 * @tc.desc: NotifySessionTransferToTargetScreenEvent03_ByAll
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionTransferToTargetScreenEvent03_ByAll, TestSize.Level1)
{
    sptr<MySessionLifecycleListener> myListener = new MySessionLifecycleListener();
    sptr<ISessionLifecycleListener> listener = iface_cast<ISessionLifecycleListener>(myListener->AsObject());
    ASSERT_NE(listener, nullptr);
    std::vector<std::string> bundleNameList;
    slController->RegisterSessionLifecycleListener(listener, bundleNameList);

    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "MainAbility";
    info.moduleName_ = "entry";
    info.persistentId_ = 11;
    info.appIndex_ = 0;
    uint32_t resultCode = 1;
    uint64_t fromScreenId = 2;
    uint64_t toScreenId = 3;

    slController->NotifySessionTransferToTargetScreenEvent(info, resultCode, fromScreenId, toScreenId);
    usleep(WAIT_SYNC_IN_NS);
    EXPECT_EQ(myListener->event_, ISessionLifecycleListener::SessionLifecycleEvent::TRANSFER_TO_TARGET_SCREEN);
    EXPECT_EQ(myListener->payload_.persistentId_, info.persistentId_);
    EXPECT_EQ(myListener->payload_.fromScreenId_, fromScreenId);
    EXPECT_EQ(myListener->payload_.toScreenId_, toScreenId);
    EXPECT_EQ(myListener->payload_.resultCode_, resultCode);
}

/**
 * @tc.name: RegisterSessionSurfaceListener_NullListener
 * @tc.desc: Register session surface listener with null listener
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, RegisterSessionSurfaceListener_NullListener, TestSize.Level1)
{
    std::vector<int32_t> persistentIdList = {1, 2};
    WMError res = slController->RegisterSessionSurfaceListener(nullptr, persistentIdList);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: RegisterSessionSurfaceListener_NoMatchingMainWindow
 * @tc.desc: Register session surface listener with persistentId not matching any main window
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, RegisterSessionSurfaceListener_NoMatchingMainWindow, TestSize.Level1)
{
    sptr<ISessionSurfaceListener> listener = sptr<MySessionSurfaceListener>::MakeSptr();
    ASSERT_NE(listener, nullptr);
    std::vector<int32_t> persistentIdList = {1, 2};
    WMError res = slController->RegisterSessionSurfaceListener(listener, persistentIdList);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: RegisterSessionSurfaceListener_EmptyIdList
 * @tc.desc: Register session surface listener with empty persistentIdList
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, RegisterSessionSurfaceListener_EmptyIdList, TestSize.Level1)
{
    sptr<ISessionSurfaceListener> listener = sptr<MySessionSurfaceListener>::MakeSptr();
    ASSERT_NE(listener, nullptr);
    std::vector<int32_t> persistentIdList;
    WMError res = slController->RegisterSessionSurfaceListener(listener, persistentIdList);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: RegisterSessionSurfaceListener_PartialMatchedIdList
 * @tc.desc: Register session surface listener with a list containing both valid and invalid persistentIds
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, RegisterSessionSurfaceListener_PartialMatchedIdList, TestSize.Level1)
{
    sptr<ISessionSurfaceListener> listener = sptr<MySessionSurfaceListener>::MakeSptr();
    ASSERT_NE(listener, nullptr);

    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "MainAbility";
    info.moduleName_ = "entry";
    info.persistentId_ = 101;
    info.appIndex_ = 0;
    sptr<SceneSession> sceneSession = sptr<MainSession>::MakeSptr(info, nullptr);
    sceneSession->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    ssm_->sceneSessionMap_[101] = sceneSession;

    // persistentIdList contains both a valid id (101) and an invalid id (999)
    std::vector<int32_t> persistentIdList = {999, 101};
    WMError res = slController->RegisterSessionSurfaceListener(listener, persistentIdList);
    EXPECT_EQ(res, WMError::WM_OK);

    ssm_->sceneSessionMap_.erase(sceneSession->GetPersistentId());
}

/**
 * @tc.name: RegisterSessionSurfaceListener_InvalidPersistentId
 * @tc.desc: Register with invalid persistentId
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, RegisterSessionSurfaceListener_InvalidPersistentId, TestSize.Level1)
{
    sptr<MySessionSurfaceListener> myListener = new MySessionSurfaceListener();
    sptr<ISessionSurfaceListener> listener = iface_cast<ISessionSurfaceListener>(myListener->AsObject());
    ASSERT_NE(listener, nullptr);

    std::vector<int32_t> invalidIdList = {-1, 0};
    WMError res = slController->RegisterSessionSurfaceListener(listener, invalidIdList);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: RegisterSessionSurfaceListener_ValidId
 * @tc.desc: Register session surface listener with valid persistentId
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, RegisterSessionSurfaceListener_ValidId, TestSize.Level1)
{
    sptr<MySessionSurfaceListener> myListener = new MySessionSurfaceListener();
    sptr<ISessionSurfaceListener> listener = iface_cast<ISessionSurfaceListener>(myListener->AsObject());
    ASSERT_NE(listener, nullptr);
    std::vector<int32_t> persistentIdList = {201};

    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "MainAbility";
    info.moduleName_ = "entry";
    info.persistentId_ = 201;
    info.appIndex_ = 0;
    sptr<SceneSession> sceneSession = sptr<MainSession>::MakeSptr(info, nullptr);
    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ssm_->sceneSessionMap_[201] = sceneSession;

    WMError res = slController->RegisterSessionSurfaceListener(listener, persistentIdList);
    EXPECT_EQ(res, WMError::WM_OK);

    ssm_->sceneSessionMap_.erase(sceneSession->GetPersistentId());
}

/**
 * @tc.name: RegisterSessionSurfaceListener_DuplicateRegistration
 * @tc.desc: Re-register session surface listener should unregister first then register
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, RegisterSessionSurfaceListener_DuplicateRegistration, TestSize.Level1)
{
    sptr<MySessionSurfaceListener> myListener = new MySessionSurfaceListener();
    sptr<ISessionSurfaceListener> listener = iface_cast<ISessionSurfaceListener>(myListener->AsObject());
    ASSERT_NE(listener, nullptr);

    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "MainAbility";
    info.moduleName_ = "entry";
    info.persistentId_ = 202;
    info.appIndex_ = 0;
    sptr<SceneSession> sceneSession = sptr<MainSession>::MakeSptr(info, nullptr);
    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ssm_->sceneSessionMap_[202] = sceneSession;

    std::vector<int32_t> persistentIdList1 = {202};
    WMError res = slController->RegisterSessionSurfaceListener(listener, persistentIdList1);
    EXPECT_EQ(res, WMError::WM_OK);

    std::vector<int32_t> persistentIdList2 = {202};
    res = slController->RegisterSessionSurfaceListener(listener, persistentIdList2);
    EXPECT_EQ(res, WMError::WM_OK);

    ssm_->sceneSessionMap_.erase(sceneSession->GetPersistentId());
}

/**
 * @tc.name: UnregisterSessionSurfaceListener_InvalidParam
 * @tc.desc: Unregister session surface listener with nullptr
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, UnregisterSessionSurfaceListener_InvalidParam, TestSize.Level1)
{
    WMError res = slController->UnregisterSessionSurfaceListener(nullptr);
    ASSERT_EQ(res, WMError::WM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: UnregisterSessionSurfaceListener_NotRegistered
 * @tc.desc: Unregister session surface listener that was never registered
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, UnregisterSessionSurfaceListener_NotRegistered, TestSize.Level1)
{
    sptr<ISessionSurfaceListener> listener = sptr<MySessionSurfaceListener>::MakeSptr();
    ASSERT_NE(listener, nullptr);
    WMError res = slController->UnregisterSessionSurfaceListener(listener);
    ASSERT_EQ(res, WMError::WM_OK);
}

/**
 * @tc.name: UnregisterSessionSurfaceListener_AfterRegister
 * @tc.desc: Register then unregister session surface listener
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, UnregisterSessionSurfaceListener_AfterRegister, TestSize.Level1)
{
    sptr<MySessionSurfaceListener> myListener = new MySessionSurfaceListener();
    sptr<ISessionSurfaceListener> listener = iface_cast<ISessionSurfaceListener>(myListener->AsObject());
    ASSERT_NE(listener, nullptr);

    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "MainAbility";
    info.moduleName_ = "entry";
    info.persistentId_ = 203;
    info.appIndex_ = 0;
    sptr<SceneSession> sceneSession = sptr<MainSession>::MakeSptr(info, nullptr);
    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ssm_->sceneSessionMap_[203] = sceneSession;

    std::vector<int32_t> persistentIdList = {203};
    WMError res = slController->RegisterSessionSurfaceListener(listener, persistentIdList);
    EXPECT_EQ(res, WMError::WM_OK);

    res = slController->UnregisterSessionSurfaceListener(listener);
    EXPECT_EQ(res, WMError::WM_OK);

    // After unregister, re-register with same listener should succeed
    res = slController->RegisterSessionSurfaceListener(listener, persistentIdList);
    EXPECT_EQ(res, WMError::WM_OK);

    ssm_->sceneSessionMap_.erase(sceneSession->GetPersistentId());
}

/**
 * @tc.name: NotifySessionSurfaceEvent_NoListener
 * @tc.desc: Notify session surface event when no listener is registered
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionSurfaceEvent_NoListener, TestSize.Level1)
{
    sptr<MySessionSurfaceListener> myListener = new MySessionSurfaceListener();
    sptr<ISessionSurfaceListener> listener = iface_cast<ISessionSurfaceListener>(myListener->AsObject());
    ASSERT_NE(listener, nullptr);

    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "MainAbility";
    info.moduleName_ = "entry";
    info.persistentId_ = 311;
    info.appIndex_ = 0;
    sptr<SceneSession> sceneSession = sptr<MainSession>::MakeSptr(info, nullptr);
    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ssm_->sceneSessionMap_[311] = sceneSession;
    ASSERT_NE(sceneSession, nullptr);

    slController->NotifySessionSurfaceEvent(SessionSurfaceEvent::LAYER_CHANGE, sceneSession, {1, 2, 3});
    usleep(WAIT_SYNC_IN_NS);

    EXPECT_FALSE(myListener->IsSurfaceEventNotified());
}

/**
 * @tc.name: NotifySessionSurfaceEvent_NullSession
 * @tc.desc: Notify session surface event with null session
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionSurfaceEvent_NullSession, TestSize.Level1)
{
    sptr<MySessionSurfaceListener> myListener = new MySessionSurfaceListener();
    sptr<ISessionSurfaceListener> listener = iface_cast<ISessionSurfaceListener>(myListener->AsObject());
    ASSERT_NE(listener, nullptr);

    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "MainAbility";
    info.moduleName_ = "entry";
    info.persistentId_ = 312;
    info.appIndex_ = 0;
    sptr<SceneSession> sceneSession = sptr<MainSession>::MakeSptr(info, nullptr);
    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ssm_->sceneSessionMap_[312] = sceneSession;

    std::vector<int32_t> persistentIdList = {312};
    WMError res = slController->RegisterSessionSurfaceListener(listener, persistentIdList);
    EXPECT_EQ(res, WMError::WM_OK);

    slController->NotifySessionSurfaceEvent(SessionSurfaceEvent::LAYER_CHANGE, nullptr);
    usleep(WAIT_SYNC_IN_NS);

    EXPECT_FALSE(myListener->IsSurfaceEventNotified());
}

/**
 * @tc.name: NotifySessionSurfaceEvent_LayerChange
 * @tc.desc: Notify session surface LAYER_CHANGE event to registered listener
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionSurfaceEvent_LayerChange, TestSize.Level1)
{
    sptr<MySessionSurfaceListener> myListener = new MySessionSurfaceListener();
    sptr<ISessionSurfaceListener> listener = iface_cast<ISessionSurfaceListener>(myListener->AsObject());
    ASSERT_NE(listener, nullptr);

    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "MainAbility";
    info.moduleName_ = "entry";
    info.persistentId_ = 313;
    info.appIndex_ = 0;
    sptr<SceneSession> sceneSession = sptr<MainSession>::MakeSptr(info, nullptr);
    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ssm_->sceneSessionMap_[313] = sceneSession;

    std::vector<int32_t> persistentIdList = {313};
    WMError res = slController->RegisterSessionSurfaceListener(listener, persistentIdList);
    EXPECT_EQ(res, WMError::WM_OK);

    std::vector<uint64_t> surfaceNodeIds = {10, 20, 30};
    slController->NotifySessionSurfaceEvent(SessionSurfaceEvent::LAYER_CHANGE, sceneSession, surfaceNodeIds);
    usleep(WAIT_SYNC_IN_NS);

    EXPECT_TRUE(myListener->IsSurfaceEventNotified());
    EXPECT_EQ(myListener->GetSurfaceEvent(), SessionSurfaceEvent::LAYER_CHANGE);
    EXPECT_EQ(myListener->GetSurfacePayload().targetPersistentId_, info.persistentId_);
    EXPECT_EQ(myListener->GetSurfacePayload().surfaceNodeIds_, surfaceNodeIds);

    ssm_->sceneSessionMap_.erase(sceneSession->GetPersistentId());
}

/**
 * @tc.name: NotifySessionSurfaceEvent_MultipleListeners
 * @tc.desc: Multiple listeners registered for same persistentId should all be notified
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionSurfaceEvent_MultipleListeners, TestSize.Level1)
{
    sptr<MySessionSurfaceListener> myListener1 = new MySessionSurfaceListener();
    sptr<ISessionSurfaceListener> listener1 = iface_cast<ISessionSurfaceListener>(myListener1->AsObject());
    ASSERT_NE(listener1, nullptr);

    sptr<MySessionSurfaceListener> myListener2 = new MySessionSurfaceListener();
    sptr<ISessionSurfaceListener> listener2 = iface_cast<ISessionSurfaceListener>(myListener2->AsObject());
    ASSERT_NE(listener2, nullptr);

    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "MainAbility";
    info.moduleName_ = "entry";
    info.persistentId_ = 303;
    info.appIndex_ = 0;
    sptr<SceneSession> sceneSession = sptr<MainSession>::MakeSptr(info, nullptr);
    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ssm_->sceneSessionMap_[303] = sceneSession;

    std::vector<int32_t> persistentIdList = {303};
    WMError res = slController->RegisterSessionSurfaceListener(listener1, persistentIdList);
    EXPECT_EQ(res, WMError::WM_OK);
    res = slController->RegisterSessionSurfaceListener(listener2, persistentIdList);
    EXPECT_EQ(res, WMError::WM_OK);

    std::vector<uint64_t> surfaceNodeIds = {40, 50};
    slController->NotifySessionSurfaceEvent(SessionSurfaceEvent::LAYER_CHANGE, sceneSession, surfaceNodeIds);
    usleep(WAIT_SYNC_IN_NS);

    EXPECT_TRUE(myListener1->IsSurfaceEventNotified());
    EXPECT_TRUE(myListener2->IsSurfaceEventNotified());

    ssm_->sceneSessionMap_.erase(sceneSession->GetPersistentId());
}

/**
 * @tc.name: NotifySessionSurfaceEvent_AfterUnregister
 * @tc.desc: Listener should not receive events after being unregistered
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionSurfaceEvent_AfterUnregister, TestSize.Level1)
{
    sptr<MySessionSurfaceListener> myListener = new MySessionSurfaceListener();
    sptr<ISessionSurfaceListener> listener = iface_cast<ISessionSurfaceListener>(myListener->AsObject());
    ASSERT_NE(listener, nullptr);

    SessionInfo info;
    info.bundleName_ = "com.example.myapp";
    info.abilityName_ = "MainAbility";
    info.moduleName_ = "entry";
    info.persistentId_ = 304;
    info.appIndex_ = 0;
    sptr<SceneSession> sceneSession = sptr<MainSession>::MakeSptr(info, nullptr);
    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ssm_->sceneSessionMap_[304] = sceneSession;

    std::vector<int32_t> persistentIdList = {304};
    WMError res = slController->RegisterSessionSurfaceListener(listener, persistentIdList);
    EXPECT_EQ(res, WMError::WM_OK);

    res = slController->UnregisterSessionSurfaceListener(listener);
    EXPECT_EQ(res, WMError::WM_OK);

    slController->NotifySessionSurfaceEvent(SessionSurfaceEvent::LAYER_CHANGE, sceneSession, {60});
    usleep(WAIT_SYNC_IN_NS);

    EXPECT_FALSE(myListener->IsSurfaceEventNotified());

    ssm_->sceneSessionMap_.erase(sceneSession->GetPersistentId());
}


/**
 * @tc.name: NotifySessionSurfaceEvent_SubCreate
 * @tc.desc: Notify session surface SUB_CREATE event to registered listener
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionSurfaceEvent_SubCreate, TestSize.Level1)
{
    sptr<MySessionSurfaceListener> myListener = new MySessionSurfaceListener();
    sptr<ISessionSurfaceListener> listener = iface_cast<ISessionSurfaceListener>(myListener->AsObject());
    ASSERT_NE(listener, nullptr);

    // Create parent session (persistentId = 401)
    SessionInfo parentInfo;
    parentInfo.bundleName_ = "com.example.myapp";
    parentInfo.abilityName_ = "MainAbility";
    parentInfo.moduleName_ = "entry";
    parentInfo.persistentId_ = 401;
    parentInfo.appIndex_ = 0;
    sptr<SceneSession> parentSession = sptr<MainSession>::MakeSptr(parentInfo, nullptr);
    parentSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ssm_->sceneSessionMap_[401] = parentSession;

    // Register listener for the parent session's persistentId
    std::vector<int32_t> persistentIdList = {401};
    WMError res = slController->RegisterSessionSurfaceListener(listener, persistentIdList);
    EXPECT_EQ(res, WMError::WM_OK);

    // Create sub session with parentPersistentId = 401
    SessionInfo subInfo;
    subInfo.bundleName_ = "com.example.myapp";
    subInfo.abilityName_ = "SubAbility";
    subInfo.moduleName_ = "entry";
    subInfo.persistentId_ = 402;
    subInfo.appIndex_ = 0;
    sptr<SceneSession> subSession = sptr<SceneSession>::MakeSptr(subInfo, nullptr);
    subSession->property_->SetWindowType(WindowType::APP_SUB_WINDOW_BASE);
    subSession->SetParentPersistentId(401);

    // Notify SUB_CREATE event with the sub session
    slController->NotifySessionSurfaceEvent(SessionSurfaceEvent::SUB_CREATE, subSession);
    usleep(WAIT_SYNC_IN_NS);

    EXPECT_TRUE(myListener->IsSurfaceEventNotified());
    EXPECT_EQ(myListener->GetSurfaceEvent(), SessionSurfaceEvent::SUB_CREATE);
    EXPECT_EQ(myListener->GetSurfacePayload().targetPersistentId_, 401);

    ssm_->sceneSessionMap_.erase(parentSession->GetPersistentId());
}

/**
 * @tc.name: NotifySessionSurfaceEvent_SubDestroy
 * @tc.desc: Notify session surface SUB_DESTROY event to registered listener
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionSurfaceEvent_SubDestroy, TestSize.Level1)
{
    sptr<MySessionSurfaceListener> myListener = new MySessionSurfaceListener();
    sptr<ISessionSurfaceListener> listener = iface_cast<ISessionSurfaceListener>(myListener->AsObject());
    ASSERT_NE(listener, nullptr);

    // Create parent session (persistentId = 411)
    SessionInfo parentInfo;
    parentInfo.bundleName_ = "com.example.myapp";
    parentInfo.abilityName_ = "MainAbility";
    parentInfo.moduleName_ = "entry";
    parentInfo.persistentId_ = 411;
    parentInfo.appIndex_ = 0;
    sptr<SceneSession> parentSession = sptr<MainSession>::MakeSptr(parentInfo, nullptr);
    parentSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ssm_->sceneSessionMap_[411] = parentSession;

    // Register listener for the parent session's persistentId
    std::vector<int32_t> persistentIdList = {411};
    WMError res = slController->RegisterSessionSurfaceListener(listener, persistentIdList);
    EXPECT_EQ(res, WMError::WM_OK);

    // Create sub session with parentPersistentId = 411
    SessionInfo subInfo;
    subInfo.bundleName_ = "com.example.myapp";
    subInfo.abilityName_ = "SubAbility";
    subInfo.moduleName_ = "entry";
    subInfo.persistentId_ = 412;
    subInfo.appIndex_ = 0;
    sptr<SceneSession> subSession = sptr<SceneSession>::MakeSptr(subInfo, nullptr);
    subSession->property_->SetWindowType(WindowType::APP_SUB_WINDOW_BASE);
    subSession->SetParentPersistentId(411);

    // Notify SUB_DESTROY event with the sub session
    slController->NotifySessionSurfaceEvent(SessionSurfaceEvent::SUB_DESTROY, subSession);
    usleep(WAIT_SYNC_IN_NS);

    EXPECT_TRUE(myListener->IsSurfaceEventNotified());
    EXPECT_EQ(myListener->GetSurfaceEvent(), SessionSurfaceEvent::SUB_DESTROY);
    EXPECT_EQ(myListener->GetSurfacePayload().targetPersistentId_, 411);

    ssm_->sceneSessionMap_.erase(parentSession->GetPersistentId());
}

/**
 * @tc.name: NotifySessionSurfaceEvent_ControlCreate
 * @tc.desc: Notify session surface CONTROL_CREATE event to registered listener
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionSurfaceEvent_ControlCreate, TestSize.Level1)
{
    sptr<MySessionSurfaceListener> myListener = new MySessionSurfaceListener();
    sptr<ISessionSurfaceListener> listener = iface_cast<ISessionSurfaceListener>(myListener->AsObject());
    ASSERT_NE(listener, nullptr);

    // Create main window session (persistentId = 421)
    SessionInfo mainInfo;
    mainInfo.bundleName_ = "com.example.myapp";
    mainInfo.abilityName_ = "MainAbility";
    mainInfo.moduleName_ = "entry";
    mainInfo.persistentId_ = 421;
    mainInfo.appIndex_ = 0;
    sptr<SceneSession> mainSession = sptr<MainSession>::MakeSptr(mainInfo, nullptr);
    mainSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ssm_->sceneSessionMap_[421] = mainSession;

    // Register listener for the main window session's persistentId
    std::vector<int32_t> persistentIdList = {421};
    WMError res = slController->RegisterSessionSurfaceListener(listener, persistentIdList);
    EXPECT_EQ(res, WMError::WM_OK);

    // Create control session with mainWindowPersistentId = 421
    SessionInfo controlInfo;
    controlInfo.bundleName_ = "com.example.myapp";
    controlInfo.abilityName_ = "ControlAbility";
    controlInfo.moduleName_ = "entry";
    controlInfo.persistentId_ = 422;
    controlInfo.appIndex_ = 0;
    controlInfo.mainWindowPersistentId_ = 421;
    sptr<SceneSession> controlSession = sptr<SceneSession>::MakeSptr(controlInfo, nullptr);
    controlSession->SetSessionInfo(controlInfo);
    controlSession->property_->SetWindowType(WindowType::WINDOW_TYPE_INPUT_METHOD_FLOAT);

    // Notify CONTROL_CREATE event with the control session
    slController->NotifySessionSurfaceEvent(SessionSurfaceEvent::CONTROL_CREATE, controlSession);
    usleep(WAIT_SYNC_IN_NS);

    EXPECT_TRUE(myListener->IsSurfaceEventNotified());
    EXPECT_EQ(myListener->GetSurfaceEvent(), SessionSurfaceEvent::CONTROL_CREATE);
    EXPECT_EQ(myListener->GetSurfacePayload().targetPersistentId_, 421);

    ssm_->sceneSessionMap_.erase(mainSession->GetPersistentId());
}

/**
 * @tc.name: NotifySessionSurfaceEvent_ControlDestroy
 * @tc.desc: Notify session surface CONTROL_DESTROY event to registered listener
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionSurfaceEvent_ControlDestroy, TestSize.Level1)
{
    sptr<MySessionSurfaceListener> myListener = new MySessionSurfaceListener();
    sptr<ISessionSurfaceListener> listener = iface_cast<ISessionSurfaceListener>(myListener->AsObject());
    ASSERT_NE(listener, nullptr);

    // Create main window session (persistentId = 431)
    SessionInfo mainInfo;
    mainInfo.bundleName_ = "com.example.myapp";
    mainInfo.abilityName_ = "MainAbility";
    mainInfo.moduleName_ = "entry";
    mainInfo.persistentId_ = 431;
    mainInfo.appIndex_ = 0;
    sptr<SceneSession> mainSession = sptr<MainSession>::MakeSptr(mainInfo, nullptr);
    mainSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ssm_->sceneSessionMap_[431] = mainSession;

    // Register listener for the main window session's persistentId
    std::vector<int32_t> persistentIdList = {431};
    WMError res = slController->RegisterSessionSurfaceListener(listener, persistentIdList);
    EXPECT_EQ(res, WMError::WM_OK);

    // Create control session with mainWindowPersistentId = 431
    SessionInfo controlInfo;
    controlInfo.bundleName_ = "com.example.myapp";
    controlInfo.abilityName_ = "ControlAbility";
    controlInfo.moduleName_ = "entry";
    controlInfo.persistentId_ = 432;
    controlInfo.appIndex_ = 0;
    controlInfo.mainWindowPersistentId_ = 431;
    sptr<SceneSession> controlSession = sptr<SceneSession>::MakeSptr(controlInfo, nullptr);
    controlSession->SetSessionInfo(controlInfo);
    controlSession->property_->SetWindowType(WindowType::WINDOW_TYPE_INPUT_METHOD_FLOAT);

    // Notify CONTROL_DESTROY event with the control session
    slController->NotifySessionSurfaceEvent(SessionSurfaceEvent::CONTROL_DESTROY, controlSession);
    usleep(WAIT_SYNC_IN_NS);

    EXPECT_TRUE(myListener->IsSurfaceEventNotified());
    EXPECT_EQ(myListener->GetSurfaceEvent(), SessionSurfaceEvent::CONTROL_DESTROY);
    EXPECT_EQ(myListener->GetSurfacePayload().targetPersistentId_, 431);

    ssm_->sceneSessionMap_.erase(mainSession->GetPersistentId());
}

/**
 * @tc.name: NotifySessionSurfaceEvent_SubCreate_NoParentSession
 * @tc.desc: SUB_CREATE event with no parent session in sceneSessionMap should not notify
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionSurfaceEvent_SubCreate_NoParentSession, TestSize.Level1)
{
    sptr<MySessionSurfaceListener> myListener = new MySessionSurfaceListener();
    sptr<ISessionSurfaceListener> listener = iface_cast<ISessionSurfaceListener>(myListener->AsObject());
    ASSERT_NE(listener, nullptr);

    // Register listener for persistentId 441 (no session in map)
    std::vector<int32_t> persistentIdList = {441};
    WMError res = slController->RegisterSessionSurfaceListener(listener, persistentIdList);
    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_PARAM);

    // Create sub session with parentPersistentId = 441 (no parent in map)
    SessionInfo subInfo;
    subInfo.bundleName_ = "com.example.myapp";
    subInfo.abilityName_ = "SubAbility";
    subInfo.moduleName_ = "entry";
    subInfo.persistentId_ = 442;
    subInfo.appIndex_ = 0;
    sptr<SceneSession> subSession = sptr<SceneSession>::MakeSptr(subInfo, nullptr);
    subSession->SetParentPersistentId(441);

    // Notify SUB_CREATE — parent session not in map, payload construction may fail
    slController->NotifySessionSurfaceEvent(SessionSurfaceEvent::SUB_CREATE, subSession);
    usleep(WAIT_SYNC_IN_NS);
}

/**
 * @tc.name: NotifySessionSurfaceEvent_ControlCreate_NoMainWindowSession
 * @tc.desc: CONTROL_CREATE event with no main window session in sceneSessionMap
 * @tc.type: CLASS
 */
HWTEST_F(SessionListenerControllerTest, NotifySessionSurfaceEvent_ControlCreate_NoMainWindowSession, TestSize.Level1)
{
    sptr<MySessionSurfaceListener> myListener = new MySessionSurfaceListener();
    sptr<ISessionSurfaceListener> listener = iface_cast<ISessionSurfaceListener>(myListener->AsObject());
    ASSERT_NE(listener, nullptr);

    // Create control session with mainWindowPersistentId = 451 (no main window in map)
    SessionInfo controlInfo;
    controlInfo.bundleName_ = "com.example.myapp";
    controlInfo.abilityName_ = "ControlAbility";
    controlInfo.moduleName_ = "entry";
    controlInfo.persistentId_ = 452;
    controlInfo.appIndex_ = 0;
    controlInfo.mainWindowPersistentId_ = 451;
    sptr<SceneSession> controlSession = sptr<SceneSession>::MakeSptr(controlInfo, nullptr);
    controlSession->SetSessionInfo(controlInfo);

    // Notify CONTROL_CREATE — main window not in map
    slController->NotifySessionSurfaceEvent(SessionSurfaceEvent::CONTROL_CREATE, controlSession);
    usleep(WAIT_SYNC_IN_NS);
}
} // namespace
} // namespace Rosen
} // namespace OHOS
