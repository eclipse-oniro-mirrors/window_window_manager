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
#include "screen_session_manager_adapter.h"
#include "display_manager_agent_default.h"
#include "scene_board_judgement.h"
#include "screen_session_manager/include/screen_session_manager.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {
namespace {
    std::string g_errLog;
    void MyLogCallback(const LogType type, const LogLevel level, const unsigned int domain, const char *tag,
        const char *msg)
    {
        g_errLog += msg;
    }

    class TestAgentSharedRemote : public DisplayManagerAgentDefault {
    public:
        explicit TestAgentSharedRemote(const sptr<IRemoteObject>& remote) : remote_(remote) {}
        sptr<IRemoteObject> AsObject() override
        {
            return remote_;
        }
    private:
        sptr<IRemoteObject> remote_;
    };
}
class ScreenSessionManagerAdapterTest : public testing::Test {
public:
    void SetUp() override;
    void TearDown() override;
};
void ScreenSessionManagerAdapterTest::SetUp()
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
}
void ScreenSessionManagerAdapterTest::TearDown()
{
    LOG_SetCallback(nullptr);
}
namespace {
/**
 * @tc.name: OnDisplayChange01_DisplayInfo_Nullptr
 * @tc.desc: OnDisplayChange01_DisplayInfo_Nullptr
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, OnDisplayChange01_DisplayInfo_Nullptr, TestSize.Level1)
{
    sptr<DisplayInfo> displayInfo = nullptr;
    DisplayChangeEvent event = DisplayChangeEvent::UNKNOWN;
    int32_t uid = 1000;
    ScreenSessionManagerAdapter adapter;
    adapter.OnDisplayChange(displayInfo, event, uid);
    EXPECT_TRUE(g_errLog.find("Invalid display info") != std::string::npos);
}

/**
 * @tc.name: OnDisplayChange01_Agents_Null
 * @tc.desc: OnDisplayChange01_Agents_Null
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, OnDisplayChange01_Agents_Null, TestSize.Level1)
{
    if (!SceneBoardJudgement::IsSceneBoardEnabled()) {
        GTEST_SKIP();
    }
    sptr<DisplayInfo> displayInfo = new DisplayInfo();
    DisplayChangeEvent event = DisplayChangeEvent::UNKNOWN;
    int32_t uid = 1000;
    ScreenSessionManagerAdapter adapter;
    adapter.OnDisplayChange(displayInfo, event, uid);
    EXPECT_TRUE(g_errLog.find("agents is empty") != std::string::npos);
}

/**
 * @tc.name: OnDisplayChange02_DisplayInfo_Nullptr
 * @tc.desc: OnDisplayChange02_DisplayInfo_Nullptr
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, OnDisplayChange02_DisplayInfo_Nullptr, TestSize.Level1)
{
    sptr<DisplayInfo> displayInfo = nullptr;
    DisplayChangeEvent event = DisplayChangeEvent::UNKNOWN;
    ScreenSessionManagerAdapter adapter;
    adapter.OnDisplayChange(displayInfo, event);
    EXPECT_TRUE(g_errLog.find("Invalid display info") != std::string::npos);
}

/**
 * @tc.name: OnDisplayChange02_Agents_UPDATE_REFRESHRATE
 * @tc.desc: OnDisplayChange02_Agents_UPDATE_REFRESHRATE
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, OnDisplayChange02_Agents_UPDATE_REFRESHRATE, TestSize.Level1)
{
    sptr<DisplayInfo> displayInfo = new DisplayInfo();
    DisplayChangeEvent event = DisplayChangeEvent::UPDATE_REFRESHRATE;
    ScreenSessionManagerAdapter adapter;
    adapter.OnDisplayChange(displayInfo, event);
    EXPECT_TRUE(g_errLog.find("agent size: 0") == std::string::npos);  // can't record TLOGND log
    EXPECT_TRUE(g_errLog.find("OnDisplayChange agent is null") != std::string::npos);
}

/**
 * @tc.name  : OnDisplayChange02_WhenAgentsExist
 * @tc.number: OnDisplayChange02_WhenAgentsExist
 * @tc.desc  : verify that the OnDisplayChange function does not enter the empty agents branch when agents exist.
 */
HWTEST_F(ScreenSessionManagerAdapterTest, OnDisplayChange02_WhenAgentsExist, TestSize.Level1)
{
    // creating a valid displayInfo object
    sptr<DisplayInfo> displayInfo = new DisplayInfo();
    DisplayChangeEvent event = DisplayChangeEvent::UPDATE_ROTATION;

    // the simulated agents are not empty
    sptr<IDisplayManagerAgent> agent = new DisplayManagerAgentDefault();
    ScreenSessionManagerAdapter adapter;
    adapter.dmAgentContainer_.RegisterAgent(agent, DisplayManagerAgentType::DISPLAY_EVENT_LISTENER);

    // calling the tested function
    adapter.OnDisplayChange(displayInfo, event);

    // verify that the empty agents branch is not accessed
    EXPECT_TRUE(g_errLog.find("agent size: 1") != std::string::npos);
    EXPECT_TRUE(g_errLog.find("OnDisplayChange agent is null") == std::string::npos);
}

/**
 * @tc.name: OnDisplayAttributeChange_DisplayInfo_Nullptr
 * @tc.desc: OnDisplayAttributeChange_DisplayInfo_Nullptr
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, OnDisplayAttributeChange_DisplayInfo_Nullptr, TestSize.Level1)
{
    sptr<DisplayInfo> displayInfo = nullptr;
    std::vector<std::string> attributes = {};
    ScreenSessionManagerAdapter adapter;
    adapter.OnDisplayAttributeChange(displayInfo, attributes);
    EXPECT_TRUE(g_errLog.find("attributes is empty") != std::string::npos);
}

/**
 * @tc.name: IsAgentListenedAttributes_ContainsAttribute_ReturnTrue
 * @tc.desc: Test when listenedAttributes contains one of the attributes
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, IsAgentListenedAttributes_ContainsAttribute_ReturnTrue, TestSize.Level1)
{
    std::set<std::string> listenedAttributes = {"brightness", "rotation", "dpi"};
    std::vector<std::string> attributes = {"rotation", "refresh_rate"};
    ScreenSessionManagerAdapter adapter;
    bool result = adapter.IsAgentListenedAttributes(listenedAttributes, attributes);
    EXPECT_TRUE(result);
}

/**
 * @tc.name: IsAgentListenedAttributes_NotContainsAttribute_ReturnFalse
 * @tc.desc: Test when listenedAttributes does not contain any of the attributes
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, IsAgentListenedAttributes_NotContainsAttribute_ReturnFalse, TestSize.Level1)
{
    std::set<std::string> listenedAttributes = {"dpi", "density"};
    std::vector<std::string> attributes = {"rotation", "refresh_rate"};
    ScreenSessionManagerAdapter adapter;
    bool result = adapter.IsAgentListenedAttributes(listenedAttributes, attributes);
    EXPECT_FALSE(result);
}

/**
 * @tc.name: NotifyScreenModeChange_ScreenInfos_Empty
 * @tc.desc: NotifyScreenModeChange_ScreenInfos_Empty
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, NotifyScreenModeChange_ScreenInfos_Empty, TestSize.Level1)
{
    std::vector<sptr<ScreenInfo>> screenInfos = {};
    ScreenSessionManagerAdapter adapter;
    adapter.NotifyScreenModeChange(screenInfos);
    EXPECT_TRUE(g_errLog.find("Empty screen info vector received") != std::string::npos);
}

/**
 * @tc.name: NotifyScreenModeChange_ScreenInfos_NotEmpty
 * @tc.desc: NotifyScreenModeChange_ScreenInfos_NotEmpty
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, NotifyScreenModeChange_ScreenInfos_NotEmpty, TestSize.Level1)
{
    std::vector<sptr<ScreenInfo>> screenInfos = { new ScreenInfo() };
    ScreenSessionManagerAdapter adapter;
    adapter.NotifyScreenModeChange(screenInfos);
    EXPECT_TRUE(g_errLog.find("agent is null") != std::string::npos);
}

/**
 * @tc.name: OnScreenChange_ScreenInfos_Nullptr
 * @tc.desc: OnScreenChange_ScreenInfos_Nullptr
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, OnScreenChange_ScreenInfos_Nullptr, TestSize.Level1)
{
    sptr<ScreenInfo> screenInfo = nullptr;
    ScreenChangeEvent event = ScreenChangeEvent::UPDATE_ORIENTATION;
    ScreenSessionManagerAdapter adapter;
    adapter.OnScreenChange(screenInfo, event);
    EXPECT_TRUE(g_errLog.find("error, screenInfo is nullptr") != std::string::npos);
}

/**
 * @tc.name: OnDisplayCreate_DisplayInfo_Nullptr
 * @tc.desc: OnDisplayCreate_DisplayInfo_Nullptr
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, OnDisplayCreate_DisplayInfo_Nullptr, TestSize.Level1)
{
    if (!SceneBoardJudgement::IsSceneBoardEnabled()) {
        GTEST_SKIP();
    }
    sptr<DisplayInfo> displayInfo = nullptr;
    ScreenSessionManagerAdapter adapter;
    adapter.OnDisplayCreate(displayInfo);
    EXPECT_TRUE(g_errLog.find("displayInfo nullptr") != std::string::npos);
}

/**
 * @tc.name: OnScreenConnect_ScreenInfos_Nullptr
 * @tc.desc: OnScreenConnect_ScreenInfos_Nullptr
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, OnScreenConnect_ScreenInfos_Nullptr, TestSize.Level1)
{
    sptr<ScreenInfo> screenInfo = nullptr;
    ScreenSessionManagerAdapter adapter;
    adapter.OnScreenConnect(screenInfo);
    EXPECT_TRUE(g_errLog.find("screenInfo nullptr") != std::string::npos);
}

/**
 * @tc.name: NotifyFoldAngleChanged_FoldAngles_Empty
 * @tc.desc: NotifyFoldAngleChanged_FoldAngles_Empty
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, NotifyFoldAngleChanged_FoldAngles_Empty, TestSize.Level1)
{
    std::vector<float> foldAngles = {0.0f, 90.0f, 180.0f};
    ScreenSessionManagerAdapter adapter;
    adapter.NotifyFoldAngleChanged(foldAngles);
    EXPECT_TRUE(g_errLog.find("agent is null") != std::string::npos);
}

/**
 * @tc.name: NotifyCaptureStatusChanged_Agent_Empty
 * @tc.desc: NotifyCaptureStatusChanged_Agent_Empty
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, NotifyCaptureStatusChanged_Agent_Empty, TestSize.Level1)
{
    bool isCapture = false;
    ScreenSessionManagerAdapter adapter;
    adapter.NotifyCaptureStatusChanged(isCapture);
    EXPECT_TRUE(g_errLog.find("agent is null") != std::string::npos);
}

/**
 * @tc.name: NotifyDisplayChangeInfoChanged_Agent_Empty
 * @tc.desc: NotifyDisplayChangeInfoChanged_Agent_Empty
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, NotifyDisplayChangeInfoChanged_Agent_Empty, TestSize.Level1)
{
    sptr<DisplayChangeInfo> info = new DisplayChangeInfo();
    ScreenSessionManagerAdapter adapter;
    adapter.NotifyDisplayChangeInfoChanged(info);
    EXPECT_TRUE(g_errLog.find("agent is null") != std::string::npos);
}

/**
 * @tc.name: OnScreenshot_ScreenshotInfo_Nullptr
 * @tc.desc: OnScreenshot_ScreenshotInfo_Nullptr
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, OnScreenshot_ScreenshotInfo_Nullptr, TestSize.Level1)
{
    sptr<ScreenshotInfo> info = nullptr;
    ScreenSessionManagerAdapter adapter;
    adapter.OnScreenshot(info);
    EXPECT_TRUE(g_errLog.find("info is null") != std::string::npos);
}

/**
 * @tc.name: NotifyAbnormalScreenConnectChange_Agent_Empty
 * @tc.desc: NotifyAbnormalScreenConnectChange_Agent_Empty
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, NotifyAbnormalScreenConnectChange_Agent_Empty, TestSize.Level1)
{
    ScreenId screenId = 0;
    ScreenSessionManagerAdapter adapter;
    adapter.NotifyAbnormalScreenConnectChange(screenId);
    EXPECT_TRUE(g_errLog.find("agent is null") != std::string::npos);
}

/**
 * @tc.name: NotifyDisplayStateChangedById_Agents_Empty
 * @tc.desc: NotifyDisplayStateChangedById when no agents registered returns false
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, NotifyDisplayStateChangedById_Agents_Empty, TestSize.Level1)
{
    DisplayId displayId = 0;
    DisplayState state = DisplayState::ON;
    ScreenSessionManagerAdapter adapter;
    bool ret = adapter.NotifyDisplayStateChangedById(displayId, state);
    EXPECT_FALSE(ret);
    EXPECT_TRUE(g_errLog.find("agent is null") != std::string::npos);
}

/**
 * @tc.name: NotifyDisplayStateChangedById_WhenAgentsExist
 * @tc.desc: NotifyDisplayStateChangedById notifies registered agents successfully
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, NotifyDisplayStateChangedById_WhenAgentsExist, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> agent = new DisplayManagerAgentDefault();
    ScreenSessionManagerAdapter adapter;
    adapter.dmAgentContainer_.RegisterAgent(agent, DisplayManagerAgentType::DISPLAY_STATE_LISTENER);

    DisplayId displayId = 0;
    DisplayState state = DisplayState::OFF;
    bool ret = adapter.NotifyDisplayStateChangedById(displayId, state);
    EXPECT_TRUE(ret);
    EXPECT_TRUE(g_errLog.find("agent is null") == std::string::npos);
}

/**
 * @tc.name: NotifySpecifiedDisplayPowerEvent_Agents_Empty
 * @tc.desc: NotifySpecifiedDisplayPowerEvent when no agents registered returns false
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, NotifySpecifiedDisplayPowerEvent_Agents_Empty, TestSize.Level1)
{
    ScreenSessionManagerAdapter adapter;
    bool ret = adapter.NotifySpecifiedDisplayPowerEvent(0, DisplayPowerEvent::WAKE_UP, EventStatus::BEGIN);
    EXPECT_FALSE(ret);
    EXPECT_TRUE(g_errLog.find("agent is null") != std::string::npos);
}

/**
 * @tc.name: NotifySpecifiedDisplayPowerEvent_WhenAgentsExist
 * @tc.desc: NotifySpecifiedDisplayPowerEvent notifies registered agents successfully
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, NotifySpecifiedDisplayPowerEvent_WhenAgentsExist, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> agent = new DisplayManagerAgentDefault();
    ScreenSessionManagerAdapter adapter;
    adapter.dmAgentContainer_.RegisterAgent(agent, DisplayManagerAgentType::DISPLAY_POWER_EVENT_LISTENER);

    bool ret = adapter.NotifySpecifiedDisplayPowerEvent(0, DisplayPowerEvent::WAKE_UP, EventStatus::BEGIN);
    EXPECT_TRUE(ret);
    EXPECT_TRUE(g_errLog.find("agent is null") == std::string::npos);
}

/**
 * @tc.name: SecondaryDisplayAgentDeathCleanup01
 * @tc.desc: when a secondary display agent dies, the death callback removes its state from SSM
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, SecondaryDisplayAgentDeathCleanup01, TestSize.Level1)
{
    auto& ssm = ScreenSessionManager::GetInstance();
    // the death callback of the adapter updates the singleton SSM
    auto& adapter = ScreenSessionManagerAdapter::GetInstance();
    DisplayManagerAgentType type = DisplayManagerAgentType::SECONDARY_DISPLAY_AVAILABLE_LISTENER;
    sptr<IDisplayManagerAgent> agent = new DisplayManagerAgentDefault();
    ASSERT_TRUE(adapter.dmAgentContainer_.RegisterAgent(agent, type));
    int32_t agentPid = adapter.dmAgentContainer_.GetAgentPid(agent);
    ASSERT_NE(agentPid, INVALID_PID_ID);
    {
        std::lock_guard<std::mutex> lock(ssm.secondaryDisplayStateMutex_);
        ssm.secondaryDisplayStateMap_[agentPid] = true;
        ssm.candidatePid_ = agentPid;
    }
    EXPECT_TRUE(ssm.HasSecondaryDisplayAgent(agentPid));

    adapter.dmAgentContainer_.deathRecipient_->OnRemoteDied(wptr<IRemoteObject>(agent->AsObject()));
    EXPECT_EQ(adapter.dmAgentContainer_.GetAgentsByType(type).size(), 0);
    EXPECT_FALSE(ssm.HasSecondaryDisplayAgent(agentPid));
    std::lock_guard<std::mutex> lock(ssm.secondaryDisplayStateMutex_);
    EXPECT_EQ(ssm.secondaryDisplayStateMap_.count(agentPid), 0);
    EXPECT_EQ(ssm.candidatePid_, INVALID_PID);
}

/**
 * @tc.name: SecondaryDisplayAgentDeathCleanup02
 * @tc.desc: a null or unrelated remote object does not remove the state of registered agents
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, SecondaryDisplayAgentDeathCleanup02, TestSize.Level1)
{
    auto& ssm = ScreenSessionManager::GetInstance();
    auto& adapter = ScreenSessionManagerAdapter::GetInstance();
    DisplayManagerAgentType type = DisplayManagerAgentType::SECONDARY_DISPLAY_AVAILABLE_LISTENER;
    sptr<IDisplayManagerAgent> agent = new DisplayManagerAgentDefault();
    ASSERT_TRUE(adapter.dmAgentContainer_.RegisterAgent(agent, type));
    int32_t agentPid = adapter.dmAgentContainer_.GetAgentPid(agent);
    ASSERT_NE(agentPid, INVALID_PID_ID);
    {
        std::lock_guard<std::mutex> lock(ssm.secondaryDisplayStateMutex_);
        ssm.secondaryDisplayStateMap_[agentPid] = true;
        ssm.candidatePid_ = agentPid;
    }

    ssm.OnSecondaryDisplayClientDied(nullptr);
    sptr<IRemoteObject> unrelatedRemote = new DisplayManagerAgentDefault();
    ssm.OnSecondaryDisplayClientDied(unrelatedRemote);
    EXPECT_TRUE(ssm.HasSecondaryDisplayAgent(agentPid));
    {
        std::lock_guard<std::mutex> lock(ssm.secondaryDisplayStateMutex_);
        EXPECT_EQ(ssm.secondaryDisplayStateMap_.count(agentPid), 1);
        EXPECT_EQ(ssm.candidatePid_, agentPid);
    }

    EXPECT_EQ(DMError::DM_OK, ssm.UnregisterDisplayManagerAgent(agent, type));
    EXPECT_FALSE(ssm.HasSecondaryDisplayAgent(agentPid));
    std::lock_guard<std::mutex> lock(ssm.secondaryDisplayStateMutex_);
    EXPECT_EQ(ssm.secondaryDisplayStateMap_.count(agentPid), 0);
    ssm.candidatePid_ = INVALID_PID;
}

/**
 * @tc.name: AddDisplayIdToUserAgents_MatchUserId
 * @tc.desc: AddDisplayIdToUserAgents inserts displayId only for agents of the matching user
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, AddDisplayIdToUserAgents_MatchUserId, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> agent = new DisplayManagerAgentDefault();
    sptr<IDisplayManagerAgent> otherUserAgent = new DisplayManagerAgentDefault();
    ScreenSessionManagerAdapter adapter;
    adapter.SetAgentDisplayInfo(agent, 100, 1);
    adapter.SetAgentDisplayInfo(otherUserAgent, 101, 1);

    adapter.AddDisplayIdToUserAgents(100, 2);

    AgentDisplayInfo info = adapter.GetAgentDisplayInfo(agent);
    EXPECT_EQ(info.userId, 100);
    EXPECT_TRUE(info.displayIds.find(1) != info.displayIds.end());
    EXPECT_TRUE(info.displayIds.find(2) != info.displayIds.end());
    AgentDisplayInfo otherUserInfo = adapter.GetAgentDisplayInfo(otherUserAgent);
    EXPECT_TRUE(otherUserInfo.displayIds.find(2) == otherUserInfo.displayIds.end());

    EXPECT_TRUE(adapter.CheckNotifyAgentForConcurrentUser(100, info, 2));
    EXPECT_FALSE(adapter.CheckNotifyAgentForConcurrentUser(101, otherUserInfo, 2));
}

/**
 * @tc.name: AddDisplayIdToUserAgents_InvalidUserId
 * @tc.desc: AddDisplayIdToUserAgents does nothing when userId is invalid
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, AddDisplayIdToUserAgents_InvalidUserId, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> agent = new DisplayManagerAgentDefault();
    ScreenSessionManagerAdapter adapter;
    adapter.SetAgentDisplayInfo(agent, 100, 1);

    adapter.AddDisplayIdToUserAgents(INVALID_USER_ID, 2);

    AgentDisplayInfo info = adapter.GetAgentDisplayInfo(agent);
    EXPECT_TRUE(info.displayIds.find(2) == info.displayIds.end());
    EXPECT_TRUE(info.displayIds.find(1) != info.displayIds.end());
}

/**
 * @tc.name: AddDisplayIdToUserAgents_InvalidDisplayId
 * @tc.desc: AddDisplayIdToUserAgents does nothing when displayId is invalid
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, AddDisplayIdToUserAgents_InvalidDisplayId, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> agent = new DisplayManagerAgentDefault();
    ScreenSessionManagerAdapter adapter;
    adapter.SetAgentDisplayInfo(agent, 100, 1);

    adapter.AddDisplayIdToUserAgents(100, DISPLAY_ID_INVALID);

    AgentDisplayInfo info = adapter.GetAgentDisplayInfo(agent);
    EXPECT_TRUE(info.displayIds.find(DISPLAY_ID_INVALID) == info.displayIds.end());
    EXPECT_TRUE(info.displayIds.find(1) != info.displayIds.end());
}

/**
 * @tc.name: RemoveDisplayIdFromAllAgents_EraseFromAllUsers
 * @tc.desc: RemoveDisplayIdFromAllAgents erases displayId from every agent
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, RemoveDisplayIdFromAllAgents_EraseFromAllUsers, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> agent = new DisplayManagerAgentDefault();
    sptr<IDisplayManagerAgent> otherUserAgent = new DisplayManagerAgentDefault();
    ScreenSessionManagerAdapter adapter;
    adapter.SetAgentDisplayInfo(agent, 100, 1);
    adapter.SetAgentDisplayInfo(otherUserAgent, 101, 1);

    adapter.RemoveDisplayIdFromAllAgents(1);

    AgentDisplayInfo info = adapter.GetAgentDisplayInfo(agent);
    EXPECT_TRUE(info.displayIds.empty());
    AgentDisplayInfo otherUserInfo = adapter.GetAgentDisplayInfo(otherUserAgent);
    EXPECT_TRUE(otherUserInfo.displayIds.empty());
}

/**
 * @tc.name: RemoveDisplayIdFromAllAgents_InvalidDisplayId
 * @tc.desc: RemoveDisplayIdFromAllAgents does nothing when displayId is invalid
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, RemoveDisplayIdFromAllAgents_InvalidDisplayId, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> agent = new DisplayManagerAgentDefault();
    ScreenSessionManagerAdapter adapter;
    adapter.SetAgentDisplayInfo(agent, 100, 1);

    adapter.RemoveDisplayIdFromAllAgents(DISPLAY_ID_INVALID);

    AgentDisplayInfo info = adapter.GetAgentDisplayInfo(agent);
    EXPECT_TRUE(info.displayIds.find(1) != info.displayIds.end());
}

/**
 * @tc.name: AgentDisplayInfoLifecycle_CreateAndDestroy
 * @tc.desc: displayId added on create passes the filter and is removed on destroy
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, AgentDisplayInfoLifecycle_CreateAndDestroy, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> agent = new DisplayManagerAgentDefault();
    ScreenSessionManagerAdapter adapter;
    adapter.SetAgentDisplayInfo(agent, 100, 1);

    adapter.AddDisplayIdToUserAgents(100, 2);
    AgentDisplayInfo info = adapter.GetAgentDisplayInfo(agent);
    EXPECT_TRUE(adapter.CheckNotifyAgentForConcurrentUser(100, info, 2));

    adapter.RemoveDisplayIdFromAllAgents(2);
    info = adapter.GetAgentDisplayInfo(agent);
    EXPECT_FALSE(adapter.CheckNotifyAgentForConcurrentUser(100, info, 2));
    EXPECT_TRUE(info.displayIds.find(1) != info.displayIds.end());
}

/**
 * @tc.name: AgentDisplayInfoLifecycle_UserSwitch
 * @tc.desc: displayId transfers to the new foreground user and is removed from the old user
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, AgentDisplayInfoLifecycle_UserSwitch, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> oldUserAgent = new DisplayManagerAgentDefault();
    sptr<IDisplayManagerAgent> newUserAgent = new DisplayManagerAgentDefault();
    ScreenSessionManagerAdapter adapter;
    adapter.SetAgentDisplayInfo(oldUserAgent, 100, 1);
    adapter.SetAgentDisplayInfo(newUserAgent, 101, 3);

    adapter.RemoveDisplayIdFromAllAgents(1);
    adapter.AddDisplayIdToUserAgents(101, 1);

    AgentDisplayInfo oldUserInfo = adapter.GetAgentDisplayInfo(oldUserAgent);
    EXPECT_TRUE(oldUserInfo.displayIds.find(1) == oldUserInfo.displayIds.end());
    AgentDisplayInfo newUserInfo = adapter.GetAgentDisplayInfo(newUserAgent);
    EXPECT_TRUE(newUserInfo.displayIds.find(1) != newUserInfo.displayIds.end());
    EXPECT_TRUE(newUserInfo.displayIds.find(3) != newUserInfo.displayIds.end());
    EXPECT_TRUE(adapter.CheckNotifyAgentForConcurrentUser(101, newUserInfo, 1));
    EXPECT_FALSE(adapter.CheckNotifyAgentForConcurrentUser(100, oldUserInfo, 1));
}

/**
 * @tc.name: AgentDisplayInfo_SharedBinderIdentity
 * @tc.desc: display info is keyed by binder identity so a different wrapper of the same remote
 *           object can query and remove the entry
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, AgentDisplayInfo_SharedBinderIdentity, TestSize.Level1)
{
    sptr<IRemoteObject> remote = new DisplayManagerAgentDefault();
    sptr<IDisplayManagerAgent> registerAgent = new TestAgentSharedRemote(remote);
    sptr<IDisplayManagerAgent> unregisterAgent = new TestAgentSharedRemote(remote);
    ScreenSessionManagerAdapter adapter;
    adapter.SetAgentDisplayInfo(registerAgent, 100, 1);

    AgentDisplayInfo info = adapter.GetAgentDisplayInfo(unregisterAgent);
    EXPECT_EQ(info.userId, 100);
    EXPECT_TRUE(info.displayIds.find(1) != info.displayIds.end());

    adapter.RemoveAgentDisplayInfo(unregisterAgent->AsObject());
    AgentDisplayInfo removedInfo = adapter.GetAgentDisplayInfo(registerAgent);
    EXPECT_EQ(removedInfo.userId, INVALID_USER_ID);
    EXPECT_TRUE(removedInfo.displayIds.empty());
}

/**
 * @tc.name: RemoveAgentDisplayInfoIfUnregistered_KeepWhileRegistered
 * @tc.desc: display info is kept until the last registration of the agent is removed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, RemoveAgentDisplayInfoIfUnregistered_KeepWhileRegistered,
    TestSize.Level1)
{
    sptr<IRemoteObject> remote = new DisplayManagerAgentDefault();
    sptr<IDisplayManagerAgent> registerAgent = new TestAgentSharedRemote(remote);
    sptr<IDisplayManagerAgent> unregisterAgent = new TestAgentSharedRemote(remote);
    ScreenSessionManagerAdapter adapter;
    adapter.dmAgentContainer_.RegisterAgent(registerAgent, DisplayManagerAgentType::DISPLAY_EVENT_LISTENER);
    adapter.dmAgentContainer_.RegisterAgent(registerAgent, DisplayManagerAgentType::SCREEN_EVENT_LISTENER);
    adapter.SetAgentDisplayInfo(registerAgent, 100, 1);

    adapter.dmAgentContainer_.UnregisterAgent(unregisterAgent, DisplayManagerAgentType::DISPLAY_EVENT_LISTENER);
    adapter.RemoveAgentDisplayInfoIfUnregistered(unregisterAgent);
    AgentDisplayInfo info = adapter.GetAgentDisplayInfo(registerAgent);
    EXPECT_EQ(info.userId, 100);
    EXPECT_TRUE(info.displayIds.find(1) != info.displayIds.end());

    adapter.dmAgentContainer_.UnregisterAgent(unregisterAgent, DisplayManagerAgentType::SCREEN_EVENT_LISTENER);
    adapter.RemoveAgentDisplayInfoIfUnregistered(unregisterAgent);
    AgentDisplayInfo removedInfo = adapter.GetAgentDisplayInfo(registerAgent);
    EXPECT_EQ(removedInfo.userId, INVALID_USER_ID);
    EXPECT_TRUE(removedInfo.displayIds.empty());
}

/**
 * @tc.name: RemoveAgentDisplayInfoIfUnregistered_AttributeAgent
 * @tc.desc: display info of an attribute agent is kept until its attribute registration is removed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, RemoveAgentDisplayInfoIfUnregistered_AttributeAgent, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> agent = new DisplayManagerAgentDefault();
    ScreenSessionManagerAdapter adapter;
    uintptr_t key = reinterpret_cast<uintptr_t>(agent->AsObject().GetRefPtr());
    adapter.dmAttributeAgentContainer_.RegisterAttributeAgent(key, agent, { "attr1" });
    adapter.SetAgentDisplayInfo(agent, 100, 1);

    adapter.RemoveAgentDisplayInfoIfUnregistered(agent);
    AgentDisplayInfo info = adapter.GetAgentDisplayInfo(agent);
    EXPECT_EQ(info.userId, 100);
    EXPECT_TRUE(info.displayIds.find(1) != info.displayIds.end());

    adapter.dmAttributeAgentContainer_.UnRegisterAllAttributeAgent(key, agent);
    adapter.RemoveAgentDisplayInfoIfUnregistered(agent);
    AgentDisplayInfo removedInfo = adapter.GetAgentDisplayInfo(agent);
    EXPECT_EQ(removedInfo.userId, INVALID_USER_ID);
    EXPECT_TRUE(removedInfo.displayIds.empty());
}

/**
 * @tc.name: RemoveAgentDisplayInfo_DeathCleanup
 * @tc.desc: display info is removed by remote binder identity for dead agents
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, RemoveAgentDisplayInfo_DeathCleanup, TestSize.Level1)
{
    sptr<IRemoteObject> remote = new DisplayManagerAgentDefault();
    sptr<IDisplayManagerAgent> agent = new TestAgentSharedRemote(remote);
    ScreenSessionManagerAdapter adapter;
    adapter.dmAgentContainer_.RegisterAgent(agent, DisplayManagerAgentType::DISPLAY_EVENT_LISTENER);
    adapter.SetAgentDisplayInfo(agent, 100, 1);

    AgentDisplayInfo info = adapter.GetAgentDisplayInfo(agent);
    EXPECT_EQ(info.userId, 100);
    EXPECT_TRUE(info.displayIds.find(1) != info.displayIds.end());

    adapter.RemoveAgentDisplayInfo(remote);
    AgentDisplayInfo removedInfo = adapter.GetAgentDisplayInfo(agent);
    EXPECT_EQ(removedInfo.userId, INVALID_USER_ID);
    EXPECT_TRUE(removedInfo.displayIds.empty());
}

/**
 * @tc.name: RemoveAgentDisplayInfo_NullRemote
 * @tc.desc: RemoveAgentDisplayInfo does nothing when remoteObject is null
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, RemoveAgentDisplayInfo_NullRemote, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> agent = new DisplayManagerAgentDefault();
    ScreenSessionManagerAdapter adapter;
    adapter.SetAgentDisplayInfo(agent, 100, 1);

    adapter.RemoveAgentDisplayInfo(nullptr);

    AgentDisplayInfo info = adapter.GetAgentDisplayInfo(agent);
    EXPECT_EQ(info.userId, 100);
    EXPECT_TRUE(info.displayIds.find(1) != info.displayIds.end());
}

/**
 * @tc.name: RemoveAgentDisplayInfo_UnknownRemote
 * @tc.desc: RemoveAgentDisplayInfo with an unregistered remote is a no-op
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerAdapterTest, RemoveAgentDisplayInfo_UnknownRemote, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> agent = new DisplayManagerAgentDefault();
    ScreenSessionManagerAdapter adapter;
    adapter.SetAgentDisplayInfo(agent, 100, 1);

    sptr<IRemoteObject> unknownRemote = new DisplayManagerAgentDefault();
    adapter.RemoveAgentDisplayInfo(unknownRemote);

    AgentDisplayInfo info = adapter.GetAgentDisplayInfo(agent);
    EXPECT_EQ(info.userId, 100);
    EXPECT_TRUE(info.displayIds.find(1) != info.displayIds.end());
}
}
}
}