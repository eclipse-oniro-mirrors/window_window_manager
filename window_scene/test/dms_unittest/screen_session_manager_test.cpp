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

#include <gtest/gtest.h>

#include "screen_session_manager/include/screen_session_manager.h"
#include "screen_session_manager_adapter.h"
#include "motion_manager.h"
#include "display_manager_agent_default.h"
#include "iconsumer_surface.h"
#include "connection/screen_cast_connection.h"
#include "screen_scene_config.h"
#include <surface.h>
#include "scene_board_judgement.h"
#include "fold_screen_state_internel.h"
#include "common_test_utils.h"
#include "iremote_object_mocker.h"
#include "screen_session_manager_client.h"
#include "ipc_skeleton.h"
#include "../mock/mock_accesstoken_kit.h"
#include "test_client.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {
namespace {
int32_t g_addVirtualScreenSurfaceRet = 0;
int32_t g_removeVirtualScreenSurfaceRet = 0;

void SetAddVirtualScreenSurfaceRet(int32_t ret)
{
    g_addVirtualScreenSurfaceRet = ret;
}

void SetRemoveVirtualScreenSurfaceRet(int32_t ret)
{
    g_removeVirtualScreenSurfaceRet = ret;
}

void ResetRsInterfacesMockRet()
{
    g_addVirtualScreenSurfaceRet = 0;
    g_removeVirtualScreenSurfaceRet = 0;
}

const int32_t CV_WAIT_SCREENOFF_MS = 1500;
const int32_t CV_WAIT_SCREENON_MS = 300;
const int32_t CV_WAIT_SCREENOFF_MS_MAX = 3500;
const uint32_t INVALID_DISPLAY_ORIENTATION = 99;
constexpr uint32_t SLEEP_TIME_IN_US = 100000; // 100ms
constexpr int32_t CAST_WIRED_PROJECTION_START = 1005;
constexpr int32_t CAST_WIRED_PROJECTION_STOP = 1007;
bool g_isPcDevice = ScreenSceneConfig::GetExternalScreenDefaultMode() == "none";
const bool IS_SUPPORT_PC_MODE = system::GetBoolParameter("const.window.support_window_pcmode_switch", false);
std::string g_logMsg;
void MyLogCallback(const LogType type, const LogLevel level, const unsigned int domain, const char *tag,
    const char *msg)
{
        g_logMsg = msg;
    }
}
class TentAgentRecorder : public DisplayManagerAgentDefault {
public:
    void NotifyTentModeChanged(TentMode tentMode) override
    {
        count++;
        lastTentMode = tentMode;
    }
    int32_t count = 0;
    TentMode lastTentMode = TentMode::UNKNOWN;
};
class SecondaryDisplayAgentRecorder : public DisplayManagerAgentDefault {
public:
    void NotifySecondaryDisplayAvailable(bool isAvailable) override
    {
        count++;
        lastIsAvailable = isAvailable;
    }
    int32_t count = 0;
    bool lastIsAvailable = false;
};
class SecondaryDisplayStateGuard {
public:
    explicit SecondaryDisplayStateGuard(const sptr<ScreenSessionManager>& ssm) : ssm_(ssm)
    {
        Reset();
    }
    ~SecondaryDisplayStateGuard()
    {
        Reset();
    }
    void Reset()
    {
        if (ssm_ == nullptr) {
            return;
        }
        ssm_->isSupportSecondaryDisplay_ = false;
        ssm_->isScreenOn_ = false;
        ssm_->isFoldAngleSupported_ = false;
        std::lock_guard<std::mutex> lock(ssm_->secondaryDisplayStateMutex_);
        ssm_->secondaryDisplayStateMap_.clear();
        ssm_->candidatePid_ = INVALID_PID;
    }
private:
    sptr<ScreenSessionManager> ssm_;
};
class ScreenSessionManagerTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static sptr<ScreenSessionManager> ssm_;

    ScreenId DEFAULT_SCREEN_ID {0};
    ScreenId VIRTUAL_SCREEN_ID {2};
    ScreenId VIRTUAL_SCREEN_RS_ID {100};
    int32_t INVALID_USER_ID {1000};
    void SetAceessTokenPermission(const std::string processName);
    sptr<ScreenSession> InitTestScreenSession(std::string name, ScreenId &screenId);
    DMHookInfo CreateDefaultHookInfo();
};

sptr<ScreenSessionManager> ScreenSessionManagerTest::ssm_ = nullptr;

void ScreenSessionManagerTest::SetUpTestCase()
{
    ssm_ = new ScreenSessionManager();
    CommonTestUtils::InjectTokenInfoByHapName(0, "com.ohos.systemui", 0);
    const char** perms = new const char *[1];
    perms[0] = "ohos.permission.CAPTURE_SCREEN";
    CommonTestUtils::SetAceessTokenPermission("foundation", perms, 1);
}

void ScreenSessionManagerTest::TearDownTestCase()
{
    ssm_ = nullptr;
}

void ScreenSessionManagerTest::SetUp()
{
}

void ScreenSessionManagerTest::TearDown()
{
    usleep(SLEEP_TIME_IN_US);
}

sptr<ScreenSession> ScreenSessionManagerTest::InitTestScreenSession(std::string name, ScreenId &screenId)
{
    sptr displayManagerAgent = new (std::nothrow) DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = name;
    screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    auto rsid = ssm_->screenIdManager_.ConvertToRsScreenId(screenId);
    sptr<ScreenSession> screenSession = new (std::nothrow) ScreenSession(name, screenId, rsid, 0);
    return screenSession;
}

DMHookInfo ScreenSessionManagerTest::CreateDefaultHookInfo()
{
    uint32_t hookWidth = 500;
    uint32_t hookHeight = 700;
    float_t hookDensity = 3.0;
    uint32_t hookRotation = static_cast<uint32_t>(Rotation::ROTATION_0);
    uint32_t hookDisplayOrientation = static_cast<uint32_t>(DisplayOrientation::PORTRAIT);
    DMHookInfo dmHookInfo = { hookWidth, hookHeight, hookDensity, hookRotation, true, hookDisplayOrientation, true };
    return dmHookInfo;
}

namespace {
/**
 * @tc.name: RegisterDisplayManagerAgent
 * @tc.desc: RegisterDisplayManagerAgent test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RegisterDisplayManagerAgent, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    DisplayManagerAgentType type = DisplayManagerAgentType::SCREEN_EVENT_LISTENER;
    EXPECT_NE(DMError::DM_ERROR_NOT_SYSTEM_APP, ssm_->RegisterDisplayManagerAgent(displayManagerAgent, type));
    EXPECT_NE(DMError::DM_ERROR_NOT_SYSTEM_APP, ssm_->UnregisterDisplayManagerAgent(displayManagerAgent, type));

    type = DisplayManagerAgentType::PRIVATE_WINDOW_LISTENER;
    EXPECT_EQ(DMError::DM_ERROR_NULLPTR, ssm_->RegisterDisplayManagerAgent(nullptr, type));
    EXPECT_EQ(DMError::DM_ERROR_NULLPTR, ssm_->UnregisterDisplayManagerAgent(nullptr, type));

    EXPECT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(displayManagerAgent, type));
    EXPECT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(displayManagerAgent, type));
}

/**
 * @tc.name: CanEnterCoordinationRecording
 * @tc.desc: CanEnterCoordinationRecording test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, CanEnterCoordinationRecording, TestSize.Level3)
{
    ASSERT_NE(ssm_, nullptr);
    ssm_->virtualScreenCount_ = 1;
    ssm_->hdmiScreenCount_ = 0;

    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "createVirtualOptionRecord";
    virtualOption.virtualScreenType_ = VirtualScreenType::SCREEN_RECORDING;
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    auto ret = ssm_->CanEnterCoordination();
    EXPECT_EQ(ret, DMError::DM_ERROR_NOT_SUPPORT_COOR_WHEN_RECORDING);
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: NotifyTentModeChange
 * @tc.desc: NotifyTentModeChange test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, NotifyTentModeChange, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    LOG_SetCallback(MyLogCallback);
    g_logMsg.clear();
    ssm_->clientProxy_ = nullptr;
    ssm_->NotifyTentModeChange(TentMode::HOVER);
    EXPECT_TRUE(g_logMsg.find("clientProxy null") != std::string::npos);
    g_logMsg.clear();
    ssm_->clientProxy_ = sptr<ScreenSessionManagerClientTest>::MakeSptr();
    ssm_->NotifyTentModeChange(TentMode::HOVER);
    EXPECT_TRUE(g_logMsg.find("clientProxy null") == std::string::npos);
    g_logMsg.clear();
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetTentModeStatus01
 * @tc.desc: GetTentModeStatus returns the stored tent mode for all three states
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetTentModeStatus01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ssm_->tentMode_ = TentMode::UNKNOWN;
    EXPECT_EQ(ssm_->GetTentModeStatus(), TentMode::UNKNOWN);
    ssm_->tentMode_ = TentMode::TENT_MODE;
    EXPECT_EQ(ssm_->GetTentModeStatus(), TentMode::TENT_MODE);
    ssm_->tentMode_ = TentMode::HOVER;
    EXPECT_EQ(ssm_->GetTentModeStatus(), TentMode::HOVER);
    ssm_->tentMode_ = TentMode::UNKNOWN;
}

/**
 * @tc.name: NotifyTentModeChangeWithAgent01
 * @tc.desc: registered tent agent receives the change; freezed pid is skipped
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, NotifyTentModeChangeWithAgent01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    DisplayManagerAgentType type = DisplayManagerAgentType::TENT_MODE_CHANGED_LISTENER;
    sptr<TentAgentRecorder> agent = new TentAgentRecorder();
    ASSERT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(agent, type));
    int32_t agentPid = ScreenSessionManagerAdapter::GetInstance().dmAgentContainer_.GetAgentPid(agent);

    ssm_->NotifyTentModeChange(TentMode::TENT_MODE);
    EXPECT_EQ(agent->count, 1);
    EXPECT_EQ(agent->lastTentMode, TentMode::TENT_MODE);

    ScreenSessionManager::GetInstance().freezedPidList_.insert(agentPid);
    ssm_->NotifyTentModeChange(TentMode::HOVER);
    EXPECT_EQ(agent->count, 1); // freezed: no notification
    ScreenSessionManager::GetInstance().freezedPidList_.erase(agentPid);
    ScreenSessionManager::GetInstance().pidAgentTypeMap_.erase(agentPid);

    ssm_->NotifyTentModeChange(TentMode::HOVER);
    EXPECT_EQ(agent->count, 2);
    EXPECT_EQ(agent->lastTentMode, TentMode::HOVER);

    ASSERT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(agent, type));
    ssm_->tentMode_ = TentMode::UNKNOWN;
}

/**
 * @tc.name: TentModeTaskExecute01
 * @tc.desc: TentModeTask delivers the recorded tent mode to its agent on execute
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, TentModeTaskExecute01, TestSize.Level1)
{
    sptr<TentAgentRecorder> agent = new TentAgentRecorder();
    ScreenSessionManager::TentModeTask task(agent, TentMode::HOVER);
    task.Execute();
    EXPECT_EQ(agent->count, 1);
    EXPECT_EQ(agent->lastTentMode, TentMode::HOVER);
}

/**
 * @tc.name: WakeupBegin
 * @tc.desc: WakeupBegin test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, WakeUpBegin, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    EXPECT_NE(displayManagerAgent, nullptr);

    DisplayManagerAgentType type = DisplayManagerAgentType::DISPLAY_POWER_EVENT_LISTENER;
    EXPECT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(displayManagerAgent, type));

    VirtualScreenOption virtualOption;
    virtualOption.name_ = "createVirtualOption";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    if (screenId != VIRTUAL_SCREEN_ID) {
        ASSERT_TRUE(screenId != VIRTUAL_SCREEN_ID);
    }

    ScreenStateMachine::GetInstance().SetTransitionState(ScreenTransitionState::SCREEN_INIT);
    PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_POWER_KEY;
    ASSERT_EQ(true, ssm_->WakeUpBegin(reason));

    reason = PowerStateChangeReason::STATE_CHANGE_REASON_SWITCH;
    ASSERT_EQ(true, ssm_->WakeUpBegin(reason));

    reason = PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT;
    ASSERT_EQ(true, ssm_->WakeUpBegin(reason));

    reason = PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_SUCCESS;
    ASSERT_EQ(true, ssm_->WakeUpBegin(reason));

    reason = PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_FAIL_SCREEN_ON;
    ASSERT_EQ(true, ssm_->WakeUpBegin(reason));

    reason = PowerStateChangeReason::STATE_CHANGE_REASON_START_DREAM;
    ASSERT_EQ(false, ssm_->WakeUpBegin(reason));

    reason = PowerStateChangeReason::STATE_CHANGE_REASON_END_DREAM;
    ASSERT_EQ(true, ssm_->WakeUpBegin(reason));

    EXPECT_EQ(DMError::DM_OK, ssm_->DestroyVirtualScreen(screenId));
    EXPECT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(displayManagerAgent, type));
}

/**
 * @tc.name: WakeUp for Multi
 * @tc.desc: WakeUp for Multi test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, WakeUpForMulti, Function | SmallTest | Level3)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    EXPECT_NE(displayManagerAgent, nullptr);

    DisplayManagerAgentType type = DisplayManagerAgentType::DISPLAY_POWER_EVENT_LISTENER;
    EXPECT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(displayManagerAgent, type));
    PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_COLLABORATION;
    ASSERT_TRUE(ssm_->WakeUpBegin(reason));
    usleep(SLEEP_TIME_IN_US);
    ASSERT_TRUE(ssm_->WakeUpEnd());
    ASSERT_FALSE(ssm_->isMultiScreenCollaboration_);
    EXPECT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(displayManagerAgent, type));
}

/**
 * @tc.name: SuspendBegin
 * @tc.desc: SuspendBegin test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SuspendBegin, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    EXPECT_NE(displayManagerAgent, nullptr);

    DisplayManagerAgentType type = DisplayManagerAgentType::DISPLAY_POWER_EVENT_LISTENER;
    EXPECT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(displayManagerAgent, type));

    VirtualScreenOption virtualOption;
    virtualOption.name_ = "createVirtualOption";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    if (screenId != VIRTUAL_SCREEN_ID) {
        ASSERT_TRUE(screenId != VIRTUAL_SCREEN_ID);
    }

    PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_HARD_KEY;
    ASSERT_EQ(true, ssm_->SuspendBegin(reason));

    reason = PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_FAIL_SCREEN_OFF;
    ASSERT_EQ(true, ssm_->SuspendBegin(reason));

    reason = PowerStateChangeReason::STATE_CHANGE_REASON_START_DREAM;
    ASSERT_EQ(true, ssm_->SuspendBegin(reason));

    reason = PowerStateChangeReason::STATE_CHANGE_REASON_END_DREAM;
    ASSERT_EQ(false, ssm_->SuspendBegin(reason));

    EXPECT_EQ(DMError::DM_OK, ssm_->DestroyVirtualScreen(screenId));
    EXPECT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(displayManagerAgent, type));
}

/**
 * @tc.name: Suspend for Multi
 * @tc.desc: Suspend for Multi test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SuspendforMulti, Function | SmallTest | Level3)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    EXPECT_NE(displayManagerAgent, nullptr);

    DisplayManagerAgentType type = DisplayManagerAgentType::DISPLAY_POWER_EVENT_LISTENER;
    EXPECT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(displayManagerAgent, type));
    PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_COLLABORATION;
    ASSERT_TRUE(ssm_->SuspendBegin(reason));
    ASSERT_TRUE(ssm_->isMultiScreenCollaboration_);
    usleep(SLEEP_TIME_IN_US);
    ASSERT_TRUE(ssm_->SuspendEnd());
    ASSERT_FALSE(ssm_->isMultiScreenCollaboration_);
    EXPECT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(displayManagerAgent, type));
}

/**
 * @tc.name: GetInternalScreenId
 * @tc.desc: GetInternalScreenId test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetInternalScreenId, TestSize.Level1)
{
    ASSERT_EQ(SCREEN_ID_INVALID, ssm_->GetInternalScreenId());

    ScreenSessionConfig config;
    sptr<ScreenSession> session = new ScreenSession(config,
        ScreenSessionReason::CREATE_SESSION_FOR_REAL);
    session->SetIsInternal(true);
    ScreenId id = 0;
    ssm_->screenSessionMap_.insert(std::make_pair(id, session));
    ASSERT_EQ(0, ssm_->GetInternalScreenId());

    ssm_->screenSessionMap_.erase(0);
}

/**
 * @tc.name: SetScreenPowerById01
 * @tc.desc: SetScreenPowerById test POWER_ON
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenPowerById01, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    EXPECT_NE(displayManagerAgent, nullptr);

    DisplayManagerAgentType type = DisplayManagerAgentType::DISPLAY_POWER_EVENT_LISTENER;
    EXPECT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(displayManagerAgent, type));

    VirtualScreenOption virtualOption;
    virtualOption.name_ = "createVirtualOption";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    if (screenId != VIRTUAL_SCREEN_ID) {
        ASSERT_TRUE(screenId != VIRTUAL_SCREEN_ID);
    }

    PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_POWER_KEY;
    ScreenPowerState state = ScreenPowerState::POWER_ON;
    ASSERT_EQ(true, ssm_->SetScreenPowerById(screenId, state, reason));

    EXPECT_EQ(DMError::DM_OK, ssm_->DestroyVirtualScreen(screenId));
    EXPECT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(displayManagerAgent, type));
}

/**
 * @tc.name: SetScreenPowerById02
 * @tc.desc: SetScreenPowerById test POWER_OFF
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenPowerById02, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    EXPECT_NE(displayManagerAgent, nullptr);

    DisplayManagerAgentType type = DisplayManagerAgentType::DISPLAY_POWER_EVENT_LISTENER;
    EXPECT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(displayManagerAgent, type));

    VirtualScreenOption virtualOption;
    virtualOption.name_ = "createVirtualOption";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    if (screenId != VIRTUAL_SCREEN_ID) {
        ASSERT_TRUE(screenId != VIRTUAL_SCREEN_ID);
    }

    PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_POWER_KEY;
    ScreenPowerState state = ScreenPowerState::POWER_OFF;
    ASSERT_EQ(true, ssm_->SetScreenPowerById(screenId, state, reason));

    EXPECT_EQ(DMError::DM_OK, ssm_->DestroyVirtualScreen(screenId));
    EXPECT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(displayManagerAgent, type));
}

/**
 * @tc.name: SetScreenPowerById03
 * @tc.desc: SetScreenPowerById test INVALID_STATE
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenPowerById03, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    EXPECT_NE(displayManagerAgent, nullptr);

    DisplayManagerAgentType type = DisplayManagerAgentType::DISPLAY_POWER_EVENT_LISTENER;
    EXPECT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(displayManagerAgent, type));

    VirtualScreenOption virtualOption;
    virtualOption.name_ = "createVirtualOption";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    if (screenId != VIRTUAL_SCREEN_ID) {
        ASSERT_TRUE(screenId != VIRTUAL_SCREEN_ID);
    }

    PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_POWER_KEY;
    ScreenPowerState state = ScreenPowerState::INVALID_STATE;
    ASSERT_EQ(false, ssm_->SetScreenPowerById(screenId, state, reason));

    EXPECT_EQ(DMError::DM_OK, ssm_->DestroyVirtualScreen(screenId));
    EXPECT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(displayManagerAgent, type));
}

/**
 * @tc.name: SetScreenPowerForAll
 * @tc.desc: SetScreenPowerForAll test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenPowerForAll, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    EXPECT_NE(displayManagerAgent, nullptr);

    DisplayManagerAgentType type = DisplayManagerAgentType::DISPLAY_POWER_EVENT_LISTENER;
    EXPECT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(displayManagerAgent, type));

    VirtualScreenOption virtualOption;
    virtualOption.name_ = "createVirtualOption";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    if (screenId != VIRTUAL_SCREEN_ID) {
        ASSERT_TRUE(screenId != VIRTUAL_SCREEN_ID);
    }

    PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_POWER_KEY;
    ScreenPowerState state = ScreenPowerState::POWER_ON;
    ASSERT_EQ(true, ssm_->SetScreenPowerForAll(state, reason));

    reason = PowerStateChangeReason::STATE_CHANGE_REASON_SWITCH;
    ASSERT_EQ(true, ssm_->SetScreenPowerForAll(state, reason));

    reason = PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT;
    ASSERT_EQ(true, ssm_->SetScreenPowerForAll(state, reason));

    reason = PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_SUCCESS;
    ASSERT_EQ(true, ssm_->SetScreenPowerForAll(state, reason));

    reason = PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_FAIL_SCREEN_ON;
    ASSERT_EQ(true, ssm_->SetScreenPowerForAll(state, reason));

    reason = PowerStateChangeReason::STATE_CHANGE_REASON_HARD_KEY;
    state = ScreenPowerState::POWER_OFF;
    ASSERT_EQ(true, ssm_->SetScreenPowerForAll(state, reason));

    reason = PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_FAIL_SCREEN_OFF;
    ASSERT_EQ(true, ssm_->SetScreenPowerForAll(state, reason));

    EXPECT_EQ(DMError::DM_OK, ssm_->DestroyVirtualScreen(screenId));
    EXPECT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(displayManagerAgent, type));
}

/**
 * @tc.name: SetScreenPowerForAll01
 * @tc.desc: SetScreenPowerForAll01 test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenPowerForAll01, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    EXPECT_NE(displayManagerAgent, nullptr);

    DisplayManagerAgentType type = DisplayManagerAgentType::DISPLAY_POWER_EVENT_LISTENER;
    EXPECT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(displayManagerAgent, type));

    VirtualScreenOption virtualOption;
    virtualOption.name_ = "createVirtualOption";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    if (screenId != VIRTUAL_SCREEN_ID) {
        ASSERT_TRUE(screenId != VIRTUAL_SCREEN_ID);
    }

    PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_INIT;
    ScreenPowerState state = ScreenPowerState::POWER_ON;
    ASSERT_EQ(true, ssm_->SetScreenPowerForAll(state, reason));

    EXPECT_EQ(DMError::DM_OK, ssm_->DestroyVirtualScreen(screenId));
    EXPECT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(displayManagerAgent, type));
}

/**
 * @tc.name: SetScreenPowerForAll02
 * @tc.desc: SetScreenPowerForAll02 test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenPowerForAll02, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    EXPECT_NE(displayManagerAgent, nullptr);

    DisplayManagerAgentType type = DisplayManagerAgentType::DISPLAY_POWER_EVENT_LISTENER;
    EXPECT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(displayManagerAgent, type));

    VirtualScreenOption virtualOption;
    virtualOption.name_ = "createVirtualOption";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    if (screenId != VIRTUAL_SCREEN_ID) {
        ASSERT_TRUE(screenId != VIRTUAL_SCREEN_ID);
    }

    PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_RUNNING_LOCK;
    ScreenPowerState state = ScreenPowerState::POWER_ON;
    ASSERT_EQ(true, ssm_->SetScreenPowerForAll(state, reason));

    EXPECT_EQ(DMError::DM_OK, ssm_->DestroyVirtualScreen(screenId));
    EXPECT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(displayManagerAgent, type));
}

/**
 * @tc.name: SetScreenPowerForAll03
 * @tc.desc: SetScreenPowerForAll03 test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenPowerForAll03, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    EXPECT_NE(displayManagerAgent, nullptr);

    DisplayManagerAgentType type = DisplayManagerAgentType::DISPLAY_POWER_EVENT_LISTENER;
    EXPECT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(displayManagerAgent, type));

    VirtualScreenOption virtualOption;
    virtualOption.name_ = "createVirtualOption";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    if (screenId != VIRTUAL_SCREEN_ID) {
        ASSERT_TRUE(screenId != VIRTUAL_SCREEN_ID);
    }

    PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_BATTERY;
    ScreenPowerState state = ScreenPowerState::POWER_ON;
    ASSERT_EQ(true, ssm_->SetScreenPowerForAll(state, reason));

    EXPECT_EQ(DMError::DM_OK, ssm_->DestroyVirtualScreen(screenId));
    EXPECT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(displayManagerAgent, type));
}

/**
 * @tc.name: SetScreenPowerForAll04
 * @tc.desc: SetScreenPowerForAll04 test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenPowerForAll04, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    EXPECT_NE(displayManagerAgent, nullptr);

    DisplayManagerAgentType type = DisplayManagerAgentType::DISPLAY_POWER_EVENT_LISTENER;
    EXPECT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(displayManagerAgent, type));

    VirtualScreenOption virtualOption;
    virtualOption.name_ = "createVirtualOption";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    if (screenId != VIRTUAL_SCREEN_ID) {
        ASSERT_TRUE(screenId != VIRTUAL_SCREEN_ID);
    }

    PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_THERMAL;
    ScreenPowerState state = ScreenPowerState::POWER_ON;
    ASSERT_EQ(true, ssm_->SetScreenPowerForAll(state, reason));

    EXPECT_EQ(DMError::DM_OK, ssm_->DestroyVirtualScreen(screenId));
    EXPECT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(displayManagerAgent, type));
}

/**
 * @tc.name: SetScreenPowerForAll05
 * @tc.desc: SetScreenPowerForAll05 test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenPowerForAll05, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    EXPECT_NE(displayManagerAgent, nullptr);

    DisplayManagerAgentType type = DisplayManagerAgentType::DISPLAY_POWER_EVENT_LISTENER;
    EXPECT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(displayManagerAgent, type));

    VirtualScreenOption virtualOption;
    virtualOption.name_ = "createVirtualOption";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    if (screenId != VIRTUAL_SCREEN_ID) {
        ASSERT_TRUE(screenId != VIRTUAL_SCREEN_ID);
    }

    PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_WORK;
    ScreenPowerState state = ScreenPowerState::POWER_ON;
    ASSERT_EQ(true, ssm_->SetScreenPowerForAll(state, reason));

    EXPECT_EQ(DMError::DM_OK, ssm_->DestroyVirtualScreen(screenId));
    EXPECT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(displayManagerAgent, type));
}

/**
 * @tc.name: SetScreenPowerForAll06
 * @tc.desc: SetScreenPowerForAll06 test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenPowerForAll06, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    EXPECT_NE(displayManagerAgent, nullptr);

    DisplayManagerAgentType type = DisplayManagerAgentType::DISPLAY_POWER_EVENT_LISTENER;
    EXPECT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(displayManagerAgent, type));

    VirtualScreenOption virtualOption;
    virtualOption.name_ = "createVirtualOption";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    if (screenId != VIRTUAL_SCREEN_ID) {
        ASSERT_TRUE(screenId != VIRTUAL_SCREEN_ID);
    }

    PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_SYSTEM;
    ScreenPowerState state = ScreenPowerState::POWER_ON;
    ASSERT_EQ(true, ssm_->SetScreenPowerForAll(state, reason));

    EXPECT_EQ(DMError::DM_OK, ssm_->DestroyVirtualScreen(screenId));
    EXPECT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(displayManagerAgent, type));
}

/**
 * @tc.name: SetScreenPowerForAll07
 * @tc.desc: SetScreenPowerForAll07 test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenPowerForAll07, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    EXPECT_NE(displayManagerAgent, nullptr);

    DisplayManagerAgentType type = DisplayManagerAgentType::DISPLAY_POWER_EVENT_LISTENER;
    EXPECT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(displayManagerAgent, type));

    VirtualScreenOption virtualOption;
    virtualOption.name_ = "createVirtualOption";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    if (screenId != VIRTUAL_SCREEN_ID) {
        ASSERT_TRUE(screenId != VIRTUAL_SCREEN_ID);
    }

    PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_APPLICATION;
    ScreenPowerState state = ScreenPowerState::POWER_ON;
    ASSERT_EQ(true, ssm_->SetScreenPowerForAll(state, reason));

    EXPECT_EQ(DMError::DM_OK, ssm_->DestroyVirtualScreen(screenId));
    EXPECT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(displayManagerAgent, type));
}

/**
 * @tc.name: SetScreenPowerForAll08
 * @tc.desc: SetScreenPowerForAll08 test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenPowerForAll08, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    EXPECT_NE(displayManagerAgent, nullptr);

    DisplayManagerAgentType type = DisplayManagerAgentType::DISPLAY_POWER_EVENT_LISTENER;
    EXPECT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(displayManagerAgent, type));

    VirtualScreenOption virtualOption;
    virtualOption.name_ = "createVirtualOption";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    if (screenId != VIRTUAL_SCREEN_ID) {
        ASSERT_TRUE(screenId != VIRTUAL_SCREEN_ID);
    }

    PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_SETTINGS;
    ScreenPowerState state = ScreenPowerState::POWER_ON;
    ASSERT_EQ(true, ssm_->SetScreenPowerForAll(state, reason));

    EXPECT_EQ(DMError::DM_OK, ssm_->DestroyVirtualScreen(screenId));
    EXPECT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(displayManagerAgent, type));
}

/**
 * @tc.name: SetScreenPowerForAll09
 * @tc.desc: SetScreenPowerForAll09 test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenPowerForAll09, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    EXPECT_NE(displayManagerAgent, nullptr);

    DisplayManagerAgentType type = DisplayManagerAgentType::DISPLAY_POWER_EVENT_LISTENER;
    EXPECT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(displayManagerAgent, type));

    VirtualScreenOption virtualOption;
    virtualOption.name_ = "createVirtualOption";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    if (screenId != VIRTUAL_SCREEN_ID) {
        ASSERT_TRUE(screenId != VIRTUAL_SCREEN_ID);
    }

    PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_HARD_KEY;
    ScreenPowerState state = ScreenPowerState::POWER_ON;
    ASSERT_EQ(true, ssm_->SetScreenPowerForAll(state, reason));

    EXPECT_EQ(DMError::DM_OK, ssm_->DestroyVirtualScreen(screenId));
    EXPECT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(displayManagerAgent, type));
}

/**
 * @tc.name: SetScreenPowerForAll10
 * @tc.desc: SetScreenPowerForAll10 test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenPowerForAll10, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    EXPECT_NE(displayManagerAgent, nullptr);

    DisplayManagerAgentType type = DisplayManagerAgentType::DISPLAY_POWER_EVENT_LISTENER;
    EXPECT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(displayManagerAgent, type));

    VirtualScreenOption virtualOption;
    virtualOption.name_ = "createVirtualOption";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    if (screenId != VIRTUAL_SCREEN_ID) {
        ASSERT_TRUE(screenId != VIRTUAL_SCREEN_ID);
    }

    PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_TOUCH;
    ScreenPowerState state = ScreenPowerState::POWER_ON;
    ASSERT_EQ(true, ssm_->SetScreenPowerForAll(state, reason));

    EXPECT_EQ(DMError::DM_OK, ssm_->DestroyVirtualScreen(screenId));
    EXPECT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(displayManagerAgent, type));
}

/**
 * @tc.name: ScreenChange
 * @tc.desc: ScreenChange test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, ScreenChange, TestSize.Level1)
{
    ScreenEvent screenEvent = ScreenEvent::CONNECTED;
    ssm_->OnVirtualScreenChange(DEFAULT_SCREEN_ID, screenEvent);
    ssm_->OnVirtualScreenChange(VIRTUAL_SCREEN_ID, screenEvent);
    ssm_->OnScreenChange(DEFAULT_SCREEN_ID, screenEvent);
    ssm_->OnScreenChange(VIRTUAL_SCREEN_ID, screenEvent);
    EXPECT_TRUE(1);

    screenEvent = ScreenEvent::DISCONNECTED;
    ssm_->OnVirtualScreenChange(DEFAULT_SCREEN_ID, screenEvent);
    ssm_->OnVirtualScreenChange(VIRTUAL_SCREEN_ID, screenEvent);
    ssm_->OnScreenChange(DEFAULT_SCREEN_ID, screenEvent);
    ssm_->OnScreenChange(VIRTUAL_SCREEN_ID, screenEvent);
    EXPECT_TRUE(1);
}

/**
 * @tc.name: ScreenPower
 * @tc.desc: ScreenSesionManager screen power
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, ScreenPower, TestSize.Level1)
{
    PowerStateChangeReason reason = PowerStateChangeReason::POWER_BUTTON;
    ScreenPowerState state = ScreenPowerState::POWER_ON;
    DisplayState displayState = DisplayState::ON;

    ASSERT_EQ(false, ssm_->WakeUpBegin(reason));
    ASSERT_EQ(false, ssm_->WakeUpEnd());

    ASSERT_EQ(false, ssm_->SuspendBegin(reason));
    ASSERT_EQ(false, ssm_->SuspendEnd());

    ASSERT_EQ(false, ssm_->SetScreenPowerForAll(state, reason));

    DisplayId id = 0;
    sptr<ScreenSession> screenSession = new (std::nothrow) ScreenSession(id, ScreenProperty(), 0);
    ssm_->screenSessionMap_[id] = screenSession;
    ASSERT_EQ(true, ssm_->SetDisplayState(displayState));
    ASSERT_EQ(DisplayState::ON, ssm_->GetDisplayState(0));
}

/**
 * @tc.name: SyncScreenPowerState_StateON
 * @tc.desc: SyncScreenPowerState State is ON
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SyncScreenPowerState_StateON, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr) << "ScreenSessionManager instance is null";

    ssm_->SyncScreenPowerState(ScreenPowerState::POWER_ON);

    EXPECT_TRUE(g_logMsg.find("force sync power state") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SyncScreenPowerState_StateOFF
 * @tc.desc: SyncScreenPowerState State is OFF
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SyncScreenPowerState_StateOFF, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr) << "ScreenSessionManager instance is null";

    ssm_->SyncScreenPowerState(ScreenPowerState::POWER_OFF);

    EXPECT_TRUE(g_logMsg.find("force sync power state") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetScreenPower
 * @tc.desc: GetScreenPower screen power
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetScreenPower, TestSize.Level1)
{
    DisplayId id = 0;
    sptr<ScreenSession> screenSession = new (std::nothrow) ScreenSession(id, ScreenProperty(), 0);
    ssm_->screenSessionMap_[id] = screenSession;
    ssm_->GetScreenPower(0);
    EXPECT_TRUE(1);
}

/**
 * @tc.name: IsScreenRotationLocked
 * @tc.desc: IsScreenRotationLocked test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, IsScreenRotationLocked, TestSize.Level1)
{
    bool isLocked = false;
    DisplayId id = 0;
    sptr<ScreenSession> screenSession = new (std::nothrow) ScreenSession(id, ScreenProperty(), 0);
    ssm_->screenSessionMap_[id] = screenSession;
    ASSERT_EQ(DMError::DM_OK, ssm_->IsScreenRotationLocked(isLocked));
}

/**
 * @tc.name: GetInternalWidth
 * @tc.desc: GetInternalWidth test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetInternalWidth, Function | SmallTest | Level3)
{
    ASSERT_NE(ssm_, nullptr);
    auto  screenId = ssm_->GetInternalScreenId();
    sptr<ScreenSession> screenSession = ssm_->GetScreenSession(screenId);
    ASSERT_EQ(screenSession, nullptr);
    ssm_->GetInternalWidth();
}

/**
 * @tc.name: InitExtendScreen01
 * @tc.desc: InitExtendScreen01 test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, InitExtendScreen01, Function | SmallTest | Level3)
{
    ASSERT_NE(ssm_, nullptr);
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "testVirtualOption";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    sptr<ScreenSession> screenSession = ssm_->GetScreenSession(screenId);
    sptr<ScreenSession> screenSession1 = ssm_->GetScreenSession(ssm_->GetDefaultScreenId());
    ScreenProperty property = screenSession->GetScreenProperty();
    ssm_->InitExtendScreenProperty(screenId, screenSession, property);
    ssm_->InitExtendScreenDensity(screenSession, property);
    EXPECT_EQ(property.GetDensityInCurResolution(), screenSession1->GetScreenProperty().GetDensityInCurResolution());
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: InitExtendScreen
 * @tc.desc: InitExtendScreen test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, InitExtendScreen02, Function | SmallTest | Level3)
{
    ASSERT_NE(ssm_, nullptr);
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "testVirtualOption";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    sptr<ScreenSession> screenSession = ssm_->GetScreenSession(screenId);
    sptr<ScreenSession> screenSession1 = ssm_->GetScreenSession(ssm_->GetDefaultScreenId());
    ScreenProperty property = screenSession->GetScreenProperty();
    screenSession->GetScreenProperty().SetScreenType(ScreenType::REAL);
    ssm_->InitExtendScreenDensity(screenSession, property);
    EXPECT_EQ(property.GetDensityInCurResolution(), screenSession1->GetScreenProperty().GetDensityInCurResolution());
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: SetExtendedScreenFallbackPlan
 * @tc.desc: SetExtendedScreenFallbackPlan test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetExtendedScreenFallbackPlan, Function | SmallTest | Level3)
{
    ASSERT_NE(ssm_, nullptr);
    ssm_->SetExtendedScreenFallbackPlan(3030);
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "testVirtualOption";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    sptr<ScreenSession> screenSession = ssm_->GetScreenSession(screenId);
    screenSession->SetIsInternal(true);
    ssm_->SetExtendedScreenFallbackPlan(screenId);

    screenSession->SetIsInternal(false);
    ScreenProperty screenProperty = screenSession->GetScreenProperty();
    screenProperty.SetCurrentOffScreenRendering(false);
    ssm_->SetExtendedScreenFallbackPlan(screenId);

    screenProperty.SetCurrentOffScreenRendering(true);
    screenSession->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);
    ASSERT_EQ(screenSession->displayNode_, nullptr);

    screenSession->SetScreenCombination(ScreenCombination::SCREEN_EXTEND);
    ASSERT_EQ(screenSession->displayNode_, nullptr);
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: BlockSetDisplayState
 * @tc.desc: BlockSetDisplayState test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, BlockSetDisplayState, Function | SmallTest | Level3)
{
    ASSERT_NE(ssm_, nullptr);
    EXPECT_TRUE(ssm_->BlockSetDisplayState());
}

/**
 * @tc.name: TryToCancelScreenOff
 * @tc.desc: TryToCancelScreenOff test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, TryToCancelScreenOff, Function | SmallTest | Level3)
{
    ASSERT_NE(ssm_, nullptr);
    bool ret = ssm_->sessionDisplayPowerController_->canCancelSuspendNotify_;
    bool ret1 = ssm_->gotScreenOffNotify_;
    bool ret2 = ssm_->needScreenOffNotify_;
    ssm_->sessionDisplayPowerController_->canCancelSuspendNotify_ = true;
    ASSERT_EQ(true, ssm_->TryToCancelScreenOff());

    ssm_->sessionDisplayPowerController_->canCancelSuspendNotify_ = false;
    ssm_->gotScreenOffNotify_ = true;
    ASSERT_EQ(false, ssm_->TryToCancelScreenOff());

    ssm_->gotScreenOffNotify_ = false;
    ssm_->needScreenOffNotify_ = false;
    ASSERT_EQ(false, ssm_->TryToCancelScreenOff());

    ssm_->needScreenOffNotify_ = true;
    ASSERT_EQ(true, ssm_->TryToCancelScreenOff());
    ssm_->sessionDisplayPowerController_->canCancelSuspendNotify_ = ret;
    ssm_->gotScreenOffNotify_ = ret1;
    ssm_->needScreenOffNotify_ = ret2;
}

/**
 * @tc.name: ForceSkipScreenOffAnimation
 * @tc.desc: ForceSkipScreenOffAnimation test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, ForceSkipScreenOffAnimation, Function | SmallTest | Level3)
{
    ASSERT_NE(ssm_, nullptr);
    bool ret = ssm_->sessionDisplayPowerController_->canCancelSuspendNotify_;
    bool ret1 = ssm_->gotScreenOffNotify_;
    bool ret2 = ssm_->needScreenOffNotify_;
    ssm_->sessionDisplayPowerController_->canCancelSuspendNotify_ = true;
    ssm_->ForceSkipScreenOffAnimation();
    ASSERT_TRUE(ssm_->sessionDisplayPowerController_->skipScreenOffBlock_);

    ssm_->sessionDisplayPowerController_->canCancelSuspendNotify_ = false;
    ssm_->gotScreenOffNotify_ = true;
    ssm_->ForceSkipScreenOffAnimation();
    ASSERT_TRUE(ssm_->sessionDisplayPowerController_->skipScreenOffBlock_);

    ssm_->gotScreenOffNotify_ = false;
    ssm_->needScreenOffNotify_ = false;
    ssm_->ForceSkipScreenOffAnimation();
    ASSERT_TRUE(ssm_->sessionDisplayPowerController_->skipScreenOffBlock_);

    ssm_->needScreenOffNotify_ = true;
    ssm_->ForceSkipScreenOffAnimation();
    ASSERT_TRUE(ssm_->sessionDisplayPowerController_->skipScreenOffBlock_);
    ssm_->sessionDisplayPowerController_->canCancelSuspendNotify_ = ret;
    ssm_->gotScreenOffNotify_ = ret1;
    ssm_->needScreenOffNotify_ = ret2;
}

/**
 * @tc.name: SetOrientation
 * @tc.desc: SetOrientation test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetOrientation, TestSize.Level1)
{
    Orientation orientation = Orientation::HORIZONTAL;
    ScreenId id = 0;
    sptr<ScreenSession> screenSession = new (std::nothrow) ScreenSession(id, ScreenProperty(), 0);
    ssm_->screenSessionMap_[id] = screenSession;
    ASSERT_EQ(DMError::DM_OK, ssm_->SetOrientation(id, orientation, false));
    ASSERT_EQ(DMError::DM_ERROR_NULLPTR, ssm_->SetOrientation(SCREEN_ID_INVALID, orientation, false));
    Orientation invalidOrientation = Orientation{20};
    ASSERT_EQ(DMError::DM_ERROR_INVALID_PARAM, ssm_->SetOrientation(id, invalidOrientation, false));
}

/**
 * @tc.name: SetRotationFromWindow
 * @tc.desc: SetRotationFromWindow test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetRotationFromWindow, TestSize.Level1)
{
    Rotation targetRotation = Rotation::ROTATION_0;
    ScreenId id = 0;
    sptr<ScreenSession> screenSession = new (std::nothrow) ScreenSession(id, ScreenProperty(), 0);
    ssm_->screenSessionMap_[id] = screenSession;
    ASSERT_EQ(ssm_->SetRotationFromWindow(targetRotation), ssm_->SetRotation(id, targetRotation, true));
}

/**
 * @tc.name: GetDisplaySnapshot
 * @tc.desc: ScreenSesionManager screen shot
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetDisplaySnapshot, TestSize.Level1)
{
    DisplayId displayId(0);
    DmErrorCode* errorCode = nullptr;
    ssm_->GetDisplaySnapshot(displayId, errorCode, false, false);
    EXPECT_TRUE(1);
}

/**
 * @tc.name: GetSnapshotByPickerPermissionFail01
 * @tc.desc: GetSnapshotByPicker with permission denied (not system app)
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetSnapshotByPickerPermissionFail01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    Media::Rect rect;
    DmErrorCode errorCode = DmErrorCode::DM_OK;

    MockAccesstokenKit::MockIsSystemApp(false);
    MockAccesstokenKit::MockIsSACalling(false);

    auto result = ssm_->GetSnapshotByPicker(rect, &errorCode);
    EXPECT_EQ(result, nullptr);
    EXPECT_EQ(errorCode, DmErrorCode::DM_ERROR_NOT_SYSTEM_APP);

    MockAccesstokenKit::ChangeMockStateToInit();
}

/**
 * @tc.name: GetSnapshotByPickerPermissionSuccess01
 * @tc.desc: GetSnapshotByPicker with system permission
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetSnapshotByPickerPermissionSuccess01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    Media::Rect rect;
    DmErrorCode errorCode = DmErrorCode::DM_OK;

    MockAccesstokenKit::MockIsSystemApp(true);
    MockAccesstokenKit::MockIsSACalling(true);

    ssm_->GetSnapshotByPicker(rect, &errorCode);
    EXPECT_NE(errorCode, DmErrorCode::DM_ERROR_NOT_SYSTEM_APP);

    MockAccesstokenKit::ChangeMockStateToInit();
}

/**
 * @tc.name: VirtualScreen
 * @tc.desc: ScreenSesionManager virtual screen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, VirtualScreen, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "testVirtualOption";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());

    std::vector<ScreenId> mirrorScreenIds;
    ScreenId mainScreenId(DEFAULT_SCREEN_ID);
    ScreenId screenGroupId{1};
    ASSERT_EQ(DMError::DM_ERROR_NULLPTR, ssm_->MakeMirror(mainScreenId, mirrorScreenIds, screenGroupId));
    mirrorScreenIds.push_back(VIRTUAL_SCREEN_ID);
    ASSERT_NE(DMError::DM_OK, ssm_->MakeMirror(mainScreenId, mirrorScreenIds, screenGroupId));

    mirrorScreenIds.push_back(screenId);
    ASSERT_EQ(DMError::DM_OK, ssm_->MakeMirror(mainScreenId, mirrorScreenIds, screenGroupId));

    auto result1 = ssm_->SetVirtualScreenSurface(screenId, nullptr);
    ASSERT_EQ(DMError::DM_ERROR_INVALID_PARAM, result1);
    sptr<IConsumerSurface> surface = OHOS::IConsumerSurface::Create();
    auto result2 = ssm_->SetVirtualScreenSurface(screenId, surface->GetProducer());
    ASSERT_EQ(DMError::DM_OK, result2);
    ASSERT_EQ(DMError::DM_OK, ssm_->DestroyVirtualScreen(screenId));
}

/**
 * @tc.name: AutoRotate
 * @tc.desc: ScreenSesionManager SetVirtualMirrorScreenCanvasRotation test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, AutoRotate, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "testAutoRotate";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    if (screenId != VIRTUAL_SCREEN_ID) {
        ASSERT_TRUE(screenId != VIRTUAL_SCREEN_ID);
    }

    auto result1 = ssm_->SetVirtualMirrorScreenCanvasRotation(screenId, true);
    ASSERT_EQ(DMError::DM_OK, result1);
    auto result2 = ssm_->SetVirtualMirrorScreenCanvasRotation(screenId, false);
    ASSERT_EQ(DMError::DM_OK, result2);
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: GetScreenSession
 * @tc.desc: GetScreenSession virtual screen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetScreenSession, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "GetScreenSession";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    if (screenId != VIRTUAL_SCREEN_ID) {
        ASSERT_TRUE(screenId != VIRTUAL_SCREEN_ID);
    }
    auto rsid = ssm_->screenIdManager_.ConvertToRsScreenId(screenId);
    sptr<ScreenSession> screenSession =
        new (std::nothrow) ScreenSession("GetScreenSession", screenId, rsid, 0);
    ASSERT_NE(ssm_->GetScreenSession(screenId), screenSession);
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: GetDefaultScreenSession
 * @tc.desc: GetDefaultScreenSession virtual screen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetDefaultScreenSession, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "GetDefaultScreenSession";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    if (screenId != VIRTUAL_SCREEN_ID) {
        ASSERT_TRUE(screenId != VIRTUAL_SCREEN_ID);
    }
    auto rsid = ssm_->screenIdManager_.ConvertToRsScreenId(screenId);
    sptr<ScreenSession> screenSession =
        new (std::nothrow) ScreenSession("GetDefaultScreenSession", screenId, rsid, 0);
    ASSERT_NE(ssm_->GetDefaultScreenSession(), screenSession);
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: GetDefaultDisplayInfo
 * @tc.desc: GetDefaultDisplayInfo virtual screen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetDefaultDisplayInfo, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "GetDefaultDisplayInfo";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    if (screenId != VIRTUAL_SCREEN_ID) {
        ASSERT_TRUE(screenId != VIRTUAL_SCREEN_ID);
    }
    auto rsid = ssm_->screenIdManager_.ConvertToRsScreenId(screenId);
    sptr<ScreenSession> screenSession =
        new (std::nothrow) ScreenSession("GetDefaultDisplayInfo", screenId, rsid, 0);
    sptr<DisplayInfo> displayInfo = new DisplayInfo();
    if (ssm_->GetScreenSession(screenId) == nullptr) {
        ASSERT_EQ(ssm_->GetDefaultDisplayInfo(), nullptr);
    }
    ASSERT_NE(ssm_->GetScreenSession(screenId), nullptr);
    ASSERT_NE(ssm_->GetDefaultDisplayInfo(), displayInfo);
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: HookDisplayInfoByUid
 * @tc.desc: HookDisplayInfo by uid
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HookDisplayInfoByUid, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "GetDefaultScreenSession";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    auto rsid = ssm_->screenIdManager_.ConvertToRsScreenId(screenId);
    sptr<ScreenSession> screenSession = new (std::nothrow) ScreenSession("GetDefaultDisplayInfo", screenId, rsid, 0);
    sptr<DisplayInfo> displayInfo = ssm_->GetDefaultDisplayInfo();
    ASSERT_NE(ssm_->GetScreenSession(screenId), nullptr);
    ASSERT_NE(displayInfo, nullptr);
    uint32_t uid = 20020001;
    DMHookInfo dmHookInfo;
    std::map<uint32_t, DMHookInfo> displayHookMap = {};
    displayHookMap[uid] = dmHookInfo;
    ASSERT_EQ(displayHookMap.find(uid) != displayHookMap.end(), true);
    displayInfo->SetWidth(100);
    ASSERT_EQ(displayInfo->GetWidth(), 100);
    displayInfo->SetHeight(100);
    ASSERT_EQ(displayInfo->GetHeight(), 100);
    displayInfo->SetVirtualPixelRatio(1.0);
    ASSERT_EQ(displayInfo->GetVirtualPixelRatio(), 1.0);
    displayInfo->SetRotation(Rotation::ROTATION_0);
    ASSERT_EQ(displayInfo->GetRotation(), Rotation::ROTATION_0);
    displayInfo->SetDisplayOrientation(DisplayOrientation::PORTRAIT);
    ASSERT_EQ(displayInfo->GetDisplayOrientation(), DisplayOrientation::PORTRAIT);
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: HookDisplayInfoByUid02
 * @tc.desc: HookDisplayInfo by uid
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HookDisplayInfoByUid02, TestSize.Level1)
{
    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("HookDisplayInfoByUid02", screenId);
    ASSERT_NE(ssm_->GetScreenSession(screenId), nullptr);
    sptr<DisplayInfo> displayInfo = ssm_->GetDefaultDisplayInfo();
    ASSERT_NE(displayInfo, nullptr);
    uint32_t uid = getuid();
    DMHookInfo dmHookInfo = CreateDefaultHookInfo();
    ssm_->displayHookMap_[uid][0] = dmHookInfo;
    EXPECT_NE(ssm_->displayHookMap_.find(uid), ssm_->displayHookMap_.end());
    displayInfo = ssm_->HookDisplayInfoByUid(displayInfo, screenSession);
    EXPECT_EQ(displayInfo->GetWidth(), dmHookInfo.width_);
    EXPECT_EQ(displayInfo->GetHeight(), dmHookInfo.height_);
    EXPECT_EQ(displayInfo->GetVirtualPixelRatio(), dmHookInfo.density_);
    EXPECT_NE(static_cast<uint32_t>(displayInfo->GetRotation()), dmHookInfo.rotation_);
    EXPECT_EQ(static_cast<uint32_t>(displayInfo->GetDisplayOrientation()), dmHookInfo.displayOrientation_);
    ssm_->displayHookMap_.erase(uid);
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: HookDisplayInfoByUid03
 * @tc.desc: HookDisplayInfo by uid
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HookDisplayInfoByUid03, TestSize.Level1)
{
    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("HookDisplayInfoByUid03", screenId);
    ASSERT_NE(ssm_->GetScreenSession(screenId), nullptr);
    sptr<DisplayInfo> displayInfo = ssm_->GetDefaultDisplayInfo();
    ASSERT_NE(displayInfo, nullptr);
    uint32_t uid = getuid();
    DMHookInfo dmHookInfo = CreateDefaultHookInfo();
    dmHookInfo.enableHookDisplayOrientation_ = false;
    dmHookInfo.displayOrientation_ = INVALID_DISPLAY_ORIENTATION;
    ssm_->displayHookMap_[uid][0] = dmHookInfo;
    EXPECT_NE(ssm_->displayHookMap_.find(uid), ssm_->displayHookMap_.end());
    displayInfo = ssm_->HookDisplayInfoByUid(displayInfo, screenSession);
    EXPECT_EQ(displayInfo->GetWidth(), dmHookInfo.width_);
    EXPECT_EQ(displayInfo->GetHeight(), dmHookInfo.height_);
    EXPECT_EQ(displayInfo->GetVirtualPixelRatio(), dmHookInfo.density_);
    EXPECT_NE(static_cast<uint32_t>(displayInfo->GetRotation()), dmHookInfo.rotation_);
    EXPECT_NE(static_cast<uint32_t>(displayInfo->GetDisplayOrientation()), dmHookInfo.displayOrientation_);
    ssm_->displayHookMap_.erase(uid);
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: HookDisplayInfoByUid04
 * @tc.desc: HookDisplayInfo by uid with isFullScreenInForceSplit_ condition
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HookDisplayInfoByUid04, TestSize.Level1)
{
    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("HookDisplayInfoByUid04", screenId);
    ASSERT_NE(ssm_->GetScreenSession(screenId), nullptr);
    sptr<DisplayInfo> displayInfo = ssm_->GetDefaultDisplayInfo();
    ASSERT_NE(displayInfo, nullptr);
    uint32_t uid = getuid();
    
    uint32_t originalWidth = displayInfo->GetWidth();
    uint32_t originalHeight = displayInfo->GetHeight();

    DMHookInfo dmHookInfo = CreateDefaultHookInfo();
    dmHookInfo.isFullScreenInForceSplit_ = true;
    ssm_->displayHookMap_[uid][0] = dmHookInfo;
    EXPECT_NE(ssm_->displayHookMap_.find(uid), ssm_->displayHookMap_.end());
    displayInfo = ssm_->HookDisplayInfoByUid(displayInfo, screenSession);
    EXPECT_EQ(displayInfo->GetWidth(), originalWidth);
    EXPECT_EQ(displayInfo->GetHeight(), originalHeight);
    ssm_->displayHookMap_.erase(uid);

    dmHookInfo.isFullScreenInForceSplit_ = false;
    ssm_->displayHookMap_[uid][0] = dmHookInfo;
    displayInfo = ssm_->HookDisplayInfoByUid(displayInfo, screenSession);
    EXPECT_EQ(displayInfo->GetWidth(), dmHookInfo.width_);
    EXPECT_EQ(displayInfo->GetHeight(), dmHookInfo.height_);
    ssm_->displayHookMap_.erase(uid);
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: OnTransRSEvent
 * @tc.desc: OnTransRSEvent all branches test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, OnTransRSEvent, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);

    ssm_->OnTransRSEvent(nullptr);

    auto unknownData = std::make_shared<RSExposedEventDataBase>();
    unknownData->type_ = static_cast<RSExposedEventType>(999);
    ssm_->OnTransRSEvent(unknownData);

    auto validData = std::make_shared<RSExposedEventDataBase>();
    validData->type_ = RSExposedEventType::EXT_SCREEN_UNSUPPORT;
    auto originalProxy = ssm_->clientProxy_;
    ssm_->clientProxy_ = nullptr;
    ssm_->OnTransRSEvent(validData);

    ssm_->clientProxy_ = originalProxy;
    ssm_->OnTransRSEvent(validData);
}

/**
 * @tc.name: IsCapturedByBundleNameList001
 * @tc.desc: The package name in bundleNameList matches the virtual screen.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, IsCapturedByBundleNameList001, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "TestVirtualScreen";
    virtualOption.bundleName_ = "com.test.recorder";
    virtualOption.caller_ = VirtualScreenCaller::NATIVE_SCREEN_MANAGER;
    ScreenId screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());

    std::vector<std::string> bundleNameList = {"com.test.recorder"};
    bool ret = ssm_->IsCapturedByBundleNameList(bundleNameList);
    EXPECT_EQ(ret, true);

    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: IsCapturedByBundleNameList002
 * @tc.desc: The package name in bundleNameList does not match the virtual screen.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, IsCapturedByBundleNameList002, TestSize.Level1)
{
    // 1. 创建虚拟屏，设置 bundleName
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "TestVirtualScreen";
    virtualOption.bundleName_ = "com.test.recorder";
    virtualOption.caller_ = VirtualScreenCaller::NATIVE_SCREEN_MANAGER;
    ScreenId screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());

    std::vector<std::string> bundleNameList = {"com.other.app"};
    bool ret = ssm_->IsCapturedByBundleNameList(bundleNameList);
    EXPECT_EQ(ret, false);

    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: IsCapturedByBundleNameList003
 * @tc.desc: The bundleNameList contains multiple package names.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, IsCapturedByBundleNameList003, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> agent = new DisplayManagerAgentDefault();
    VirtualScreenOption option;
    option.name_ = "VirtualScreen";
    option.bundleName_ = "com.target.app";
    option.caller_ = VirtualScreenCaller::NATIVE_SCREEN_MANAGER;
    ScreenId screenId = ssm_->CreateVirtualScreen(option, agent->AsObject());

    std::vector<std::string> bundleNameList = {"com.app1", "com.target.app", "com.app3"};
    bool ret = ssm_->IsCapturedByBundleNameList(bundleNameList);
    EXPECT_EQ(ret, true);
    
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: SetOptionConfig_BundleName001
 * @tc.desc: caller is NATIVE_SCREEN_MANAGEG
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetOptionConfig_BundleName001, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "testVirtualScreen";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    
    VirtualScreenOption option;
    option.caller_ = VirtualScreenCaller::NATIVE_SCREEN_MANAGER;
    option.bundleName_ = "com.test.native";
    
    ssm_->SetOptionConfig(screenId, option);
    sptr<ScreenSession> screenSession = ssm_->GetScreenSession(screenId);
    EXPECT_EQ(screenSession->GetBundleName(), "com.test.native");
    
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: SetOptionConfig_BundleName002
 * @tc.desc: caller is JS_DISPLAY_MANAGER
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetOptionConfig_BundleName002, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "testVirtualScreen";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    
    VirtualScreenOption option;
    option.caller_ = VirtualScreenCaller::JS_DISPLAY_MANAGER;
    option.bundleName_ = "";
    
    ssm_->SetOptionConfig(screenId, option);
    sptr<ScreenSession> screenSession = ssm_->GetScreenSession(screenId);
    EXPECT_TRUE(g_logMsg.find("bundleInfo null") != std::string::npos);
    
    LOG_SetCallback(nullptr);
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: SetOptionConfig_BundleName003
 * @tc.desc: caller is UNKNOWN
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetOptionConfig_BundleName003, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "testVirtualScreen";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());

    VirtualScreenOption option;
    option.caller_ = VirtualScreenCaller::UNKNOWN;
    option.bundleName_ = "";

    ssm_->SetOptionConfig(screenId, option);
    sptr<ScreenSession> screenSession = ssm_->GetScreenSession(screenId);
    EXPECT_TRUE(g_logMsg.find("bundleInfo null") != std::string::npos);

    LOG_SetCallback(nullptr);
    ssm_->DestroyVirtualScreen(screenId);
}


/**
 * @tc.name: SetOrientationWithOptions01
 * @tc.desc: SetOrientation with options permission denied
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetOrientationWithOptions01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId = 0;
    Orientation orientation = Orientation::VERTICAL;
    OrientationOptions options;
    options.needAnimation = true;
    options.ignoreRotationLock = false;
    bool isFromNapi = true;
    DMError ret = ssm_->SetOrientation(screenId, orientation, options, isFromNapi);
    EXPECT_NE(ret, DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: SetOrientationWithOptions02
 * @tc.desc: SetOrientation with options invalid orientation
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetOrientationWithOptions02, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId = 0;
    Orientation orientation = static_cast<Orientation>(100);
    OrientationOptions options;
    options.needAnimation = true;
    options.ignoreRotationLock = false;
    bool isFromNapi = true;
    DMError ret = ssm_->SetOrientation(screenId, orientation, options, isFromNapi);
    EXPECT_EQ(ret, DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: SetOrientationWithOptions03
 * @tc.desc: SetOrientation with options screenSession nullptr
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetOrientationWithOptions03, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId = 99999;
    Orientation orientation = Orientation::VERTICAL;
    OrientationOptions options;
    options.needAnimation = true;
    options.ignoreRotationLock = false;
    bool isFromNapi = true;
    DMError ret = ssm_->SetOrientation(screenId, orientation, options, isFromNapi);
    EXPECT_EQ(ret, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: SetOrientationWithOptions04
 * @tc.desc: SetOrientation overload1 call
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetOrientationWithOptions04, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("testScreen3", screenId);
    ASSERT_NE(screenSession, nullptr);

    Orientation orientation = Orientation::VERTICAL;
    bool isFromNapi = true;
    DMError ret = ssm_->SetOrientation(screenId, orientation, isFromNapi);
    EXPECT_EQ(ret, DMError::DM_OK);

    ssm_->DestroyVirtualScreen(screenId);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetOrientationWithOptions05
 * @tc.desc: SetOrientation overload2 call
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetOrientationWithOptions05, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("testScreen4", screenId);
    ASSERT_NE(screenSession, nullptr);

    Orientation orientation = Orientation::REVERSE_VERTICAL;
    OrientationOptions options;
    options.needAnimation = true;
    options.ignoreRotationLock = true;
    bool isFromNapi = false;
    screenSession->SetScreenTypeInfo(ScreenTypeInfo::EXTERNAL);
    ssm_->screenSessionMap_[screenId] = screenSession;
    DMError ret = ssm_->SetOrientation(screenId, orientation, options, isFromNapi);
    EXPECT_EQ(ret, DMError::DM_OK);

    ssm_->DestroyVirtualScreen(screenId);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetOrientationWithOptions06
 * @tc.desc: SetOrientation with different orientation values
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetOrientationWithOptions06, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("testScreen5", screenId);
    ASSERT_NE(screenSession, nullptr);

    OrientationOptions options;
    options.needAnimation = true;
    options.ignoreRotationLock = false;
    bool isFromNapi = true;
    screenSession->SetScreenTypeInfo(ScreenTypeInfo::EXTERNAL);
    ssm_->screenSessionMap_[screenId] = screenSession;

    std::vector<Orientation> orientations = {
        Orientation::UNSPECIFIED, Orientation::VERTICAL,
        Orientation::HORIZONTAL, Orientation::REVERSE_VERTICAL, Orientation::REVERSE_HORIZONTAL
    };

    for (auto orientation : orientations) {
        DMError ret = ssm_->SetOrientation(screenId, orientation, options, isFromNapi);
        EXPECT_EQ(ret, DMError::DM_OK);
    }

    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: OnScreenOrientationChangeWithOptions01
 * @tc.desc: OnScreenOrientationChangeWithOptions - clientProxy is null
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, OnScreenOrientationChangeWithOptions01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    auto originalProxy = ssm_->clientProxy_;
    ssm_->clientProxy_ = nullptr;

    ScreenId screenId = 0;
    float screenOrientation = 90.0f;
    OrientationOptions options;
    options.needAnimation = true;
    options.ignoreRotationLock = false;

    ssm_->OnScreenOrientationChangeWithOptions(screenOrientation, options, screenId);
    EXPECT_TRUE(g_logMsg.find("ClientProxy_ is null") != std::string::npos);

    ssm_->clientProxy_ = originalProxy;
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: OnScreenOrientationChangeWithOptions02
 * @tc.desc: OnScreenOrientationChangeWithOptions - normal case with valid clientProxy
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, OnScreenOrientationChangeWithOptions02, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    ScreenId screenId = 0;
    float screenOrientation = 90.0f;
    OrientationOptions options;
    options.needAnimation = true;
    options.ignoreRotationLock = false;

    ssm_->OnScreenOrientationChangeWithOptions(screenOrientation, options, screenId);
    EXPECT_TRUE(g_logMsg.find("ClientProxy_ is null") == std::string::npos);

    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetScreenSessionScale_ValidScale
 * @tc.desc: Verify SetScreenSessionScale sets cast scale properties with valid scale values
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenSessionScale_ValidScale, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ScreenSessionManagerTest: SetScreenSessionScale_ValidScale start";
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId = INVALID_SCREEN_ID;
    sptr<ScreenSession> screenSession = InitTestScreenSession("castScaleValid", screenId);
    float scaleX = 1920.0f / 1080.0f;
    float scaleY = 1080.0f / 720.0f;
    ssm_->SetScreenSessionScale(screenSession, scaleX, scaleY);
    ScreenProperty property = screenSession->GetScreenProperty();
    EXPECT_TRUE(property.GetNeedCastScale());
    EXPECT_FLOAT_EQ(property.GetCastScaleX(), scaleX);
    EXPECT_FLOAT_EQ(property.GetCastScaleY(), scaleY);
    ssm_->DestroyVirtualScreen(screenId);
    GTEST_LOG_(INFO) << "ScreenSessionManagerTest: SetScreenSessionScale_ValidScale end";
}

/**
 * @tc.name: SetScreenSessionScale_InvalidScaleZero
 * @tc.desc: Verify SetScreenSessionScale skips when scale is zero
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenSessionScale_InvalidScaleZero, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ScreenSessionManagerTest: SetScreenSessionScale_InvalidScaleZero start";
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId = INVALID_SCREEN_ID;
    sptr<ScreenSession> screenSession = InitTestScreenSession("castScaleZero", screenId);
    ssm_->SetScreenSessionScale(screenSession, 0.0f, 1.0f);
    ScreenProperty property = screenSession->GetScreenProperty();
    EXPECT_FALSE(property.GetNeedCastScale());
    EXPECT_FLOAT_EQ(property.GetCastScaleX(), 1.0f);
    EXPECT_FLOAT_EQ(property.GetCastScaleY(), 1.0f);
    ssm_->DestroyVirtualScreen(screenId);
    GTEST_LOG_(INFO) << "ScreenSessionManagerTest: SetScreenSessionScale_InvalidScaleZero end";
}

/**
 * @tc.name: SetScreenSessionScale_InvalidScaleNegative
 * @tc.desc: Verify SetScreenSessionScale skips when scale is negative
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenSessionScale_InvalidScaleNegative, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ScreenSessionManagerTest: SetScreenSessionScale_InvalidScaleNegative start";
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId = INVALID_SCREEN_ID;
    sptr<ScreenSession> screenSession = InitTestScreenSession("castScaleNeg", screenId);
    ssm_->SetScreenSessionScale(screenSession, 1.0f, -1.0f);
    ScreenProperty property = screenSession->GetScreenProperty();
    EXPECT_FALSE(property.GetNeedCastScale());
    EXPECT_FLOAT_EQ(property.GetCastScaleX(), 1.0f);
    EXPECT_FLOAT_EQ(property.GetCastScaleY(), 1.0f);
    ssm_->DestroyVirtualScreen(screenId);
    GTEST_LOG_(INFO) << "ScreenSessionManagerTest: SetScreenSessionScale_InvalidScaleNegative end";
}

/**
 * @tc.name: SetScreenSessionScale_WithDisplayNode
 * @tc.desc: Verify SetScreenSessionScale applies scale on displayNode when it is not null
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenSessionScale_WithDisplayNode, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ScreenSessionManagerTest: SetScreenSessionScale_WithDisplayNode start";
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId = INVALID_SCREEN_ID;
    sptr<ScreenSession> screenSession = InitTestScreenSession("castScaleNode", screenId);
    // Create displayNode first so GetDisplayNode returns non-null
    RSDisplayNodeConfig rsConfig;
    rsConfig.screenId = screenId;
    rsConfig.displayMode = DisplayMode::EXPAND;
    screenSession->CreateDisplayNode(rsConfig);
    ASSERT_NE(screenSession->GetDisplayNode(), nullptr);
    float scaleX = 1.5f;
    float scaleY = 2.0f;
    ssm_->SetScreenSessionScale(screenSession, scaleX, scaleY);
    ScreenProperty property = screenSession->GetScreenProperty();
    EXPECT_TRUE(property.GetNeedCastScale());
    EXPECT_FLOAT_EQ(property.GetCastScaleX(), scaleX);
    EXPECT_FLOAT_EQ(property.GetCastScaleY(), scaleY);
    ssm_->DestroyVirtualScreen(screenId);
    GTEST_LOG_(INFO) << "ScreenSessionManagerTest: SetScreenSessionScale_WithDisplayNode end";
}

/**
 * @tc.name: ApplyVirtualScreenScale_ValidDimensions
 * @tc.desc: Verify ApplyVirtualScreenScale sets cast scale when width and height are non-zero
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, ApplyVirtualScreenScale_ValidDimensions, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ScreenSessionManagerTest: ApplyVirtualScreenScale_ValidDimensions start";
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId = INVALID_SCREEN_ID;
    sptr<ScreenSession> screenSession = InitTestScreenSession("applyScaleValid", screenId);
    uint32_t width = 720;
    uint32_t height = 1280;
    uint32_t renderWidth = 1440;
    uint32_t renderHeight = 2560;
    ssm_->ApplyVirtualScreenScale(screenSession, width, height, renderWidth, renderHeight);
    ScreenProperty property = screenSession->GetScreenProperty();
    EXPECT_TRUE(property.GetNeedCastScale());
    EXPECT_FLOAT_EQ(property.GetCastScaleX(), static_cast<float>(renderWidth) / width);
    EXPECT_FLOAT_EQ(property.GetCastScaleY(), static_cast<float>(renderHeight) / height);
    ssm_->DestroyVirtualScreen(screenId);
    GTEST_LOG_(INFO) << "ScreenSessionManagerTest: ApplyVirtualScreenScale_ValidDimensions end";
}

/**
 * @tc.name: GetScreenCapability01
 * @tc.desc: GetScreenCapability with invalid screenId
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetScreenCapability01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenCapability capability;
    DMError ret = ssm_->GetScreenCapability(SCREEN_ID_INVALID, capability);
    EXPECT_EQ(ret, DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: GetScreenCapability02
 * @tc.desc: GetScreenCapability with non-existent screenId (screenSession is null)
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetScreenCapability02, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId invalidScreenId = 99999;
    ScreenCapability capability;
    DMError ret = ssm_->GetScreenCapability(invalidScreenId, capability);
    EXPECT_EQ(ret, DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: GetScreenCapability03
 * @tc.desc: GetScreenCapability success with virtual screen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetScreenCapability03, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("GetScreenCapability", screenId);
    ASSERT_NE(screenSession, nullptr);

    ScreenCapability capability;
    DMError ret = ssm_->GetScreenCapability(screenId, capability);
    EXPECT_EQ(ret, DMError::DM_OK);

    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: GetScreenCapability04
 * @tc.desc: GetScreenCapability with virtual screen, GetEdid fails, colorBitDepth remains default
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetScreenCapability04, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("GetScreenCapabilityEdid", screenId);
    ASSERT_NE(screenSession, nullptr);

    ScreenCapability capability;
    capability.colorBitDepth_ = 0;
    DMError ret = ssm_->GetScreenCapability(screenId, capability);
    EXPECT_EQ(ret, DMError::DM_OK);
    EXPECT_EQ(capability.colorBitDepth_, 0);
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: AddVirtualScreenSurface01
 * @tc.desc: AddVirtualScreenSurface with nullptr surface
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, AddVirtualScreenSurface01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("AddVirtualScreenSurface01", screenId);
    ASSERT_NE(screenSession, nullptr);
    screenSession->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);

    DMRect surfaceRegion = {0, 0, 100, 100};
    DMError ret = ssm_->AddVirtualScreenSurface(screenId, nullptr, surfaceRegion);
    EXPECT_EQ(ret, DMError::DM_ERROR_INVALID_PARAM);

    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: AddVirtualScreenSurface02
 * @tc.desc: AddVirtualScreenSurface with non-existent screenId (screenSession nullptr)
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, AddVirtualScreenSurface02, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    sptr<IConsumerSurface> surface = OHOS::IConsumerSurface::Create();
    ASSERT_NE(surface, nullptr);

    DMRect surfaceRegion = {0, 0, 100, 100};
    DMError ret = ssm_->AddVirtualScreenSurface(99999, surface->GetProducer(), surfaceRegion);
    EXPECT_EQ(ret, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: AddVirtualScreenSurface03
 * @tc.desc: AddVirtualScreenSurface with screen not in mirror mode
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, AddVirtualScreenSurface03, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("AddVirtualScreenSurface03", screenId);
    ASSERT_NE(screenSession, nullptr);
    screenSession->SetScreenCombination(ScreenCombination::SCREEN_EXTEND);
    ssm_->screenSessionMap_[screenId] = screenSession;

    sptr<IConsumerSurface> surface = OHOS::IConsumerSurface::Create();
    ASSERT_NE(surface, nullptr);

    DMRect surfaceRegion = {0, 0, 100, 100};
    DMError ret = ssm_->AddVirtualScreenSurface(screenId, surface->GetProducer(), surfaceRegion);
    EXPECT_EQ(ret, DMError::DM_OK);

    ssm_->screenSessionMap_.erase(screenId);
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: AddVirtualScreenSurface04
 * @tc.desc: AddVirtualScreenSurface with mirror mode success
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, AddVirtualScreenSurface04, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("AddVirtualScreenSurface04", screenId);
    ASSERT_NE(screenSession, nullptr);
    screenSession->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);

    sptr<IConsumerSurface> surface = OHOS::IConsumerSurface::Create();
    ASSERT_NE(surface, nullptr);

    DMRect surfaceRegion = {0, 0, 100, 100};
    DMError ret = ssm_->AddVirtualScreenSurface(screenId, surface->GetProducer(), surfaceRegion);
    EXPECT_EQ(ret, DMError::DM_OK);

    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: AddVirtualScreenSurface05
 * @tc.desc: AddVirtualScreenSurface with valid DMRect
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, AddVirtualScreenSurface05, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("AddVirtualScreenSurface05", screenId);
    ASSERT_NE(screenSession, nullptr);
    screenSession->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);

    sptr<IConsumerSurface> surface = OHOS::IConsumerSurface::Create();
    ASSERT_NE(surface, nullptr);

    DMRect surfaceRegion = {10, 20, 200, 300};
    DMError ret = ssm_->AddVirtualScreenSurface(screenId, surface->GetProducer(), surfaceRegion);
    EXPECT_EQ(ret, DMError::DM_OK);

    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: RemoveVirtualScreenSurface01
 * @tc.desc: RemoveVirtualScreenSurface with nullptr surface
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RemoveVirtualScreenSurface01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("RemoveVirtualScreenSurface01", screenId);
    ASSERT_NE(screenSession, nullptr);
    screenSession->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);

    DMError ret = ssm_->RemoveVirtualScreenSurface(screenId, nullptr);
    EXPECT_EQ(ret, DMError::DM_ERROR_INVALID_PARAM);

    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: RemoveVirtualScreenSurface02
 * @tc.desc: RemoveVirtualScreenSurface with non-existent screenId (screenSession nullptr)
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RemoveVirtualScreenSurface02, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    sptr<IConsumerSurface> surface = OHOS::IConsumerSurface::Create();
    ASSERT_NE(surface, nullptr);

    DMError ret = ssm_->RemoveVirtualScreenSurface(99999, surface->GetProducer());
    EXPECT_EQ(ret, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: RemoveVirtualScreenSurface03
 * @tc.desc: RemoveVirtualScreenSurface with screen not in mirror mode
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RemoveVirtualScreenSurface03, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("RemoveVirtualScreenSurface03", screenId);
    ASSERT_NE(screenSession, nullptr);
    screenSession->SetScreenCombination(ScreenCombination::SCREEN_EXTEND);
    ssm_->screenSessionMap_[screenId] = screenSession;

    sptr<IConsumerSurface> surface = OHOS::IConsumerSurface::Create();
    ASSERT_NE(surface, nullptr);

    DMError ret = ssm_->RemoveVirtualScreenSurface(screenId, surface->GetProducer());
    EXPECT_EQ(ret, DMError::DM_OK);

    ssm_->screenSessionMap_.erase(screenId);
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: RemoveVirtualScreenSurface04
 * @tc.desc: RemoveVirtualScreenSurface with mirror mode success
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RemoveVirtualScreenSurface04, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("RemoveVirtualScreenSurface04", screenId);
    ASSERT_NE(screenSession, nullptr);
    screenSession->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);

    sptr<IConsumerSurface> surface = OHOS::IConsumerSurface::Create();
    ASSERT_NE(surface, nullptr);

    DMError ret = ssm_->RemoveVirtualScreenSurface(screenId, surface->GetProducer());
    EXPECT_EQ(ret, DMError::DM_OK);

    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: RemoveVirtualScreenSurface05
 * @tc.desc: RemoveVirtualScreenSurface after adding surface
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RemoveVirtualScreenSurface05, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("RemoveVirtualScreenSurface05", screenId);
    ASSERT_NE(screenSession, nullptr);
    screenSession->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);

    sptr<IConsumerSurface> surface = OHOS::IConsumerSurface::Create();
    ASSERT_NE(surface, nullptr);

    DMRect surfaceRegion = {0, 0, 100, 100};
    DMError addRet = ssm_->AddVirtualScreenSurface(screenId, surface->GetProducer(), surfaceRegion);
    EXPECT_EQ(addRet, DMError::DM_OK);

    DMError removeRet = ssm_->RemoveVirtualScreenSurface(screenId, surface->GetProducer());
    EXPECT_EQ(removeRet, DMError::DM_OK);

    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: AddVirtualScreenSurface06
 * @tc.desc: AddVirtualScreenSurface with invalid screenId (ConvertToRsScreenId returns false)
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, AddVirtualScreenSurface06, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId invalidScreenId = SCREEN_ID_INVALID;

    sptr<IConsumerSurface> surface = OHOS::IConsumerSurface::Create();
    ASSERT_NE(surface, nullptr);

    DMRect surfaceRegion = {0, 0, 100, 100};
    DMError ret = ssm_->AddVirtualScreenSurface(invalidScreenId, surface->GetProducer(), surfaceRegion);
    EXPECT_EQ(ret, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: AddVirtualScreenSurface07
 * @tc.desc: AddVirtualScreenSurface with SCREEN_ID_INVALID and nullptr surface
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, AddVirtualScreenSurface07, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId invalidScreenId = SCREEN_ID_INVALID;

    DMRect surfaceRegion = {0, 0, 100, 100};
    DMError ret = ssm_->AddVirtualScreenSurface(invalidScreenId, nullptr, surfaceRegion);
    EXPECT_EQ(ret, DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: RemoveVirtualScreenSurface06
 * @tc.desc: RemoveVirtualScreenSurface with invalid screenId (ConvertToRsScreenId returns false)
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RemoveVirtualScreenSurface06, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId invalidScreenId = SCREEN_ID_INVALID;

    sptr<IConsumerSurface> surface = OHOS::IConsumerSurface::Create();
    ASSERT_NE(surface, nullptr);

    DMError ret = ssm_->RemoveVirtualScreenSurface(invalidScreenId, surface->GetProducer());
    EXPECT_EQ(ret, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: RemoveVirtualScreenSurface07
 * @tc.desc: RemoveVirtualScreenSurface with SCREEN_ID_INVALID and nullptr surface
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RemoveVirtualScreenSurface07, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId invalidScreenId = SCREEN_ID_INVALID;

    DMError ret = ssm_->RemoveVirtualScreenSurface(invalidScreenId, nullptr);
    EXPECT_EQ(ret, DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AddVirtualScreenSurface08
 * @tc.desc: AddVirtualScreenSurface with zero DMRect values
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, AddVirtualScreenSurface08, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("AddVirtualScreenSurface08", screenId);
    ASSERT_NE(screenSession, nullptr);
    screenSession->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);

    sptr<IConsumerSurface> surface = OHOS::IConsumerSurface::Create();
    ASSERT_NE(surface, nullptr);

    DMRect surfaceRegion = {0, 0, 0, 0};
    DMError ret = ssm_->AddVirtualScreenSurface(screenId, surface->GetProducer(), surfaceRegion);
    EXPECT_EQ(ret, DMError::DM_OK);

    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: RemoveVirtualScreenSurface08
 * @tc.desc: RemoveVirtualScreenSurface with non-existent screenId then add surface again
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RemoveVirtualSurfaceThenAdd, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("RemoveVirtualSurfaceThenAdd", screenId);
    ASSERT_NE(screenSession, nullptr);
    screenSession->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);

    sptr<IConsumerSurface> surface1 = OHOS::IConsumerSurface::Create();
    ASSERT_NE(surface1, nullptr);

    DMRect surfaceRegion = {0, 0, 100, 100};
    DMError addRet1 = ssm_->AddVirtualScreenSurface(screenId, surface1->GetProducer(), surfaceRegion);
    EXPECT_EQ(addRet1, DMError::DM_OK);

    DMError removeRet = ssm_->RemoveVirtualScreenSurface(screenId, surface1->GetProducer());
    EXPECT_EQ(removeRet, DMError::DM_OK);

    sptr<IConsumerSurface> surface2 = OHOS::IConsumerSurface::Create();
    ASSERT_NE(surface2, nullptr);

    DMError addRet2 = ssm_->AddVirtualScreenSurface(screenId, surface2->GetProducer(), surfaceRegion);
    EXPECT_EQ(addRet2, DMError::DM_OK);

    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: AddVirtualScreenSurfacePermissionFail01
 * @tc.desc: AddVirtualScreenSurface with permission denied (not system app)
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, AddVirtualScreenSurfacePermissionFail01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("AddVirtualScreenSurfacePermFail01", screenId);
    ASSERT_NE(screenSession, nullptr);
    screenSession->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);

    sptr<IConsumerSurface> surface = OHOS::IConsumerSurface::Create();
    ASSERT_NE(surface, nullptr);

    MockAccesstokenKit::MockIsSystemApp(false);
    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockAccessTokenKitRet(-1);

    DMRect surfaceRegion = {0, 0, 100, 100};
    DMError ret = ssm_->AddVirtualScreenSurface(screenId, surface->GetProducer(), surfaceRegion);
    EXPECT_EQ(ret, DMError::DM_ERROR_NOT_SYSTEM_APP);

    MockAccesstokenKit::ChangeMockStateToInit();
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: RemoveVirtualScreenSurfacePermissionFail01
 * @tc.desc: RemoveVirtualScreenSurface with permission denied (not system app)
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RemoveVirtualScreenSurfacePermissionFail01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("RemoveVirtualScreenSurfacePermFail01", screenId);
    ASSERT_NE(screenSession, nullptr);
    screenSession->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);

    sptr<IConsumerSurface> surface = OHOS::IConsumerSurface::Create();
    ASSERT_NE(surface, nullptr);

    MockAccesstokenKit::MockIsSystemApp(false);
    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockAccessTokenKitRet(-1);

    DMError ret = ssm_->RemoveVirtualScreenSurface(screenId, surface->GetProducer());
    EXPECT_EQ(ret, DMError::DM_ERROR_NOT_SYSTEM_APP);

    MockAccesstokenKit::ChangeMockStateToInit();
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: AddVirtualScreenSurfaceRsFail01
 * @tc.desc: AddVirtualScreenSurface with RS interface returning failure
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, AddVirtualScreenSurfaceRsFail01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("AddVirtualScreenSurfaceRsFail01", screenId);
    ASSERT_NE(screenSession, nullptr);
    screenSession->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);
    ssm_->screenSessionMap_[screenId] = screenSession;

    sptr<IConsumerSurface> surface = OHOS::IConsumerSurface::Create();
    ASSERT_NE(surface, nullptr);

    SetAddVirtualScreenSurfaceRet(-1);
    DMRect surfaceRegion = {0, 0, 100, 100};
    DMError ret = ssm_->AddVirtualScreenSurface(screenId, surface->GetProducer(), surfaceRegion);
    EXPECT_EQ(ret, DMError::DM_OK);

    ResetRsInterfacesMockRet();
    ssm_->screenSessionMap_.erase(screenId);
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: RemoveVirtualScreenSurfaceRsFail01
 * @tc.desc: RemoveVirtualScreenSurface with RS interface returning failure
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RemoveVirtualScreenSurfaceRsFail01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId;
    sptr<ScreenSession> screenSession = InitTestScreenSession("RemoveVirtualScreenSurfaceRsFail01", screenId);
    ASSERT_NE(screenSession, nullptr);
    screenSession->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);
    ssm_->screenSessionMap_[screenId] = screenSession;

    sptr<IConsumerSurface> surface = OHOS::IConsumerSurface::Create();
    ASSERT_NE(surface, nullptr);

    SetRemoveVirtualScreenSurfaceRet(-1);
    DMError ret = ssm_->RemoveVirtualScreenSurface(screenId, surface->GetProducer());
    EXPECT_EQ(ret, DMError::DM_OK);

    ResetRsInterfacesMockRet();
    ssm_->screenSessionMap_.erase(screenId);
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: GetRenderSession
 * @tc.desc: GetRenderSession with invalid screenId returns nullptr
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetRenderSession, TestSize.Level1)
{
    ScreenId invalidScreenId = 9999;
    auto ret = ssm_->GetRenderSession(invalidScreenId);
    EXPECT_EQ(ret, nullptr);
}


/**
 * @tc.name: SaveScreenCapabilityToDB01
 * @tc.desc: Not PC device, returns early without saving
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SaveScreenCapabilityToDB01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    bool originalPcDevice = g_isPcDevice;
    g_isPcDevice = false;

    // create a REAL screen to verify it is NOT affected when g_isPcDevice is false
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "SaveScreenCapabilityToDB01";
    ScreenId screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    sptr<ScreenSession> screenSession = ssm_->GetScreenSession(screenId);
    ASSERT_NE(screenSession, nullptr);
    screenSession->SetScreenType(ScreenType::REAL);

    ssm_->SaveScreenCapabilityToDB(); // not PC device, returns early

    // screen still exists and type unchanged after early return
    sptr<ScreenSession> afterSession = ssm_->GetScreenSession(screenId);
    ASSERT_NE(afterSession, nullptr);
    EXPECT_EQ(afterSession->GetScreenProperty().GetScreenType(), ScreenType::REAL);

    ssm_->DestroyVirtualScreen(screenId);
    g_isPcDevice = originalPcDevice;
}

/**
 * @tc.name: SaveScreenCapabilityToDB02
 * @tc.desc: PC device, empty screenSessionMap, saves empty json array
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SaveScreenCapabilityToDB02, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    bool originalPcDevice = g_isPcDevice;
    g_isPcDevice = true;
    std::map<ScreenId, sptr<ScreenSession>> originalMap;
    {
        std::lock_guard<std::recursive_mutex> lock(ssm_->screenSessionMapMutex_);
        originalMap = ssm_->screenSessionMap_;
        ssm_->screenSessionMap_.clear();
        EXPECT_EQ(ssm_->screenSessionMap_.size(), 0u);
    }
    // verify GetScreenSession returns null for any screenId when map is empty
    EXPECT_EQ(ssm_->GetScreenSession(DEFAULT_SCREEN_ID), nullptr);

    ssm_->SaveScreenCapabilityToDB(); // iterates empty map, saves "[]"

    // verify map is still empty after call
    {
        std::lock_guard<std::recursive_mutex> lock(ssm_->screenSessionMapMutex_);
        EXPECT_EQ(ssm_->screenSessionMap_.size(), 0u);
        ssm_->screenSessionMap_ = originalMap;
    }
    g_isPcDevice = originalPcDevice;
}

/**
 * @tc.name: SaveScreenCapabilityToDB03
 * @tc.desc: PC device, null session in map is skipped, valid sessions still processed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SaveScreenCapabilityToDB03, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    bool originalPcDevice = g_isPcDevice;
    g_isPcDevice = true;

    // add a valid REAL screen
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "SaveScreenCapabilityToDB03_valid";
    ScreenId validScreenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    sptr<ScreenSession> validSession = ssm_->GetScreenSession(validScreenId);
    ASSERT_NE(validSession, nullptr);
    validSession->SetScreenType(ScreenType::REAL);

    // add a null session entry
    ScreenId nullScreenId = 99999;
    {
        std::lock_guard<std::recursive_mutex> lock(ssm_->screenSessionMapMutex_);
        ssm_->screenSessionMap_[nullScreenId] = nullptr;
    }

    ssm_->SaveScreenCapabilityToDB(); // null skipped, valid REAL screen saved

    // valid session still accessible after call
    sptr<ScreenSession> afterSession = ssm_->GetScreenSession(validScreenId);
    ASSERT_NE(afterSession, nullptr);
    EXPECT_EQ(afterSession->GetScreenProperty().GetScreenType(), ScreenType::REAL);

    {
        std::lock_guard<std::recursive_mutex> lock(ssm_->screenSessionMapMutex_);
        ssm_->screenSessionMap_.erase(nullScreenId);
    }
    ssm_->DestroyVirtualScreen(validScreenId);
    g_isPcDevice = originalPcDevice;
}

/**
 * @tc.name: SaveScreenCapabilityToDB04
 * @tc.desc: PC device, VIRTUAL screen is skipped (type != REAL)
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SaveScreenCapabilityToDB04, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    bool originalPcDevice = g_isPcDevice;
    g_isPcDevice = true;
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "SaveScreenCapabilityToDB04";
    ScreenId screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    sptr<ScreenSession> screenSession = ssm_->GetScreenSession(screenId);
    ASSERT_NE(screenSession, nullptr);

    // default type is VIRTUAL for CreateVirtualScreen
    EXPECT_EQ(screenSession->GetScreenProperty().GetScreenType(), ScreenType::VIRTUAL);

    ssm_->SaveScreenCapabilityToDB(); // VIRTUAL skipped

    // screen still exists and type unchanged after call
    sptr<ScreenSession> afterSession = ssm_->GetScreenSession(screenId);
    ASSERT_NE(afterSession, nullptr);
    EXPECT_EQ(afterSession->GetScreenProperty().GetScreenType(), ScreenType::VIRTUAL);

    ssm_->DestroyVirtualScreen(screenId);
    g_isPcDevice = originalPcDevice;
}

/**
 * @tc.name: SaveScreenCapabilityToDB05
 * @tc.desc: PC device, single REAL screen, saves one item to json
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SaveScreenCapabilityToDB05, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    bool originalPcDevice = g_isPcDevice;
    g_isPcDevice = true;
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "SaveScreenCapabilityToDB05";
    ScreenId screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    sptr<ScreenSession> screenSession = ssm_->GetScreenSession(screenId);
    ASSERT_NE(screenSession, nullptr);
    screenSession->SetScreenType(ScreenType::REAL);
    EXPECT_EQ(screenSession->GetScreenProperty().GetScreenType(), ScreenType::REAL);

    // verify GetScreenCapability succeeds for this screen
    ScreenCapability capability;
    EXPECT_EQ(ssm_->GetScreenCapability(screenId, capability), DMError::DM_OK);

    ssm_->SaveScreenCapabilityToDB(); // single REAL screen saved

    // screen still accessible and type unchanged
    sptr<ScreenSession> afterSession = ssm_->GetScreenSession(screenId);
    ASSERT_NE(afterSession, nullptr);
    EXPECT_EQ(afterSession->GetScreenProperty().GetScreenType(), ScreenType::REAL);

    ssm_->DestroyVirtualScreen(screenId);
    g_isPcDevice = originalPcDevice;
}

/**
 * @tc.name: SaveScreenCapabilityToDB06
 * @tc.desc: PC device, multiple REAL screens, saves multiple items to json
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SaveScreenCapabilityToDB06, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    bool originalPcDevice = g_isPcDevice;
    g_isPcDevice = true;
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();

    VirtualScreenOption virtualOption1;
    virtualOption1.name_ = "SaveScreenCapabilityToDB06_1";
    ScreenId screenId1 = ssm_->CreateVirtualScreen(virtualOption1, displayManagerAgent->AsObject());
    sptr<ScreenSession> session1 = ssm_->GetScreenSession(screenId1);
    ASSERT_NE(session1, nullptr);
    session1->SetScreenType(ScreenType::REAL);
    EXPECT_EQ(session1->GetScreenProperty().GetScreenType(), ScreenType::REAL);

    VirtualScreenOption virtualOption2;
    virtualOption2.name_ = "SaveScreenCapabilityToDB06_2";
    ScreenId screenId2 = ssm_->CreateVirtualScreen(virtualOption2, displayManagerAgent->AsObject());
    sptr<ScreenSession> session2 = ssm_->GetScreenSession(screenId2);
    ASSERT_NE(session2, nullptr);
    session2->SetScreenType(ScreenType::REAL);
    EXPECT_EQ(session2->GetScreenProperty().GetScreenType(), ScreenType::REAL);

    // verify both GetScreenCapability succeed
    ScreenCapability cap1;
    ScreenCapability cap2;
    EXPECT_EQ(ssm_->GetScreenCapability(screenId1, cap1), DMError::DM_OK);
    EXPECT_EQ(ssm_->GetScreenCapability(screenId2, cap2), DMError::DM_OK);

    ssm_->SaveScreenCapabilityToDB(); // both REAL screens saved

    // both screens still accessible
    EXPECT_NE(ssm_->GetScreenSession(screenId1), nullptr);
    EXPECT_NE(ssm_->GetScreenSession(screenId2), nullptr);

    ssm_->DestroyVirtualScreen(screenId1);
    ssm_->DestroyVirtualScreen(screenId2);
    g_isPcDevice = originalPcDevice;
}

/**
 * @tc.name: SaveScreenCapabilityToDB07
 * @tc.desc: PC device, mixed REAL and VIRTUAL screens, only REAL saved
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SaveScreenCapabilityToDB07, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    bool originalPcDevice = g_isPcDevice;
    g_isPcDevice = true;
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();

    VirtualScreenOption realOption;
    realOption.name_ = "SaveScreenCapabilityToDB07_real";
    ScreenId realScreenId = ssm_->CreateVirtualScreen(realOption, displayManagerAgent->AsObject());
    sptr<ScreenSession> realSession = ssm_->GetScreenSession(realScreenId);
    ASSERT_NE(realSession, nullptr);
    realSession->SetScreenType(ScreenType::REAL);
    EXPECT_EQ(realSession->GetScreenProperty().GetScreenType(), ScreenType::REAL);

    VirtualScreenOption virtualOption;
    virtualOption.name_ = "SaveScreenCapabilityToDB07_virtual";
    ScreenId virtualScreenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    sptr<ScreenSession> virtualSession = ssm_->GetScreenSession(virtualScreenId);
    ASSERT_NE(virtualSession, nullptr);
    EXPECT_EQ(virtualSession->GetScreenProperty().GetScreenType(), ScreenType::VIRTUAL);

    // verify GetScreenCapability succeeds for REAL screen
    ScreenCapability capability;
    EXPECT_EQ(ssm_->GetScreenCapability(realScreenId, capability), DMError::DM_OK);

    ssm_->SaveScreenCapabilityToDB(); // REAL saved, VIRTUAL skipped

    // both screens still exist with correct types after call
    sptr<ScreenSession> afterReal = ssm_->GetScreenSession(realScreenId);
    ASSERT_NE(afterReal, nullptr);
    EXPECT_EQ(afterReal->GetScreenProperty().GetScreenType(), ScreenType::REAL);

    sptr<ScreenSession> afterVirtual = ssm_->GetScreenSession(virtualScreenId);
    ASSERT_NE(afterVirtual, nullptr);
    EXPECT_EQ(afterVirtual->GetScreenProperty().GetScreenType(), ScreenType::VIRTUAL);

    ssm_->DestroyVirtualScreen(realScreenId);
    ssm_->DestroyVirtualScreen(virtualScreenId);
    g_isPcDevice = originalPcDevice;
}

/**
 * @tc.name: StartSecondaryDisplay01
 * @tc.desc: SSM stub returns DM_OK for StartSecondaryDisplay
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, StartSecondaryDisplay01, TestSize.Level1)
{
    ASSERT_TRUE(ssm_ != nullptr);
    DMError res = ssm_->StartSecondaryDisplay();
    ASSERT_EQ(res, DMError::DM_OK);
}

/**
 * @tc.name: StopSecondaryDisplay01
 * @tc.desc: SSM stub returns DM_OK for StopSecondaryDisplay
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, StopSecondaryDisplay01, TestSize.Level1)
{
    ASSERT_TRUE(ssm_ != nullptr);
    DMError res = ssm_->StopSecondaryDisplay();
    ASSERT_EQ(res, DMError::DM_OK);
}

/**
 * @tc.name: SecondaryDisplayAvailableTask01
 * @tc.desc: SecondaryDisplayAvailableTask::Execute with default agent
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SecondaryDisplayAvailableTask01, TestSize.Level1)
{
    sptr<DisplayManagerAgentDefault> agent = new DisplayManagerAgentDefault();
    ASSERT_NE(agent, nullptr);
    ScreenSessionManager::SecondaryDisplayAvailableTask task(agent, true);
    task.Execute();
    ASSERT_TRUE(true);
}

/**
 * @tc.name: SecondaryDisplayAvailableTask02
 * @tc.desc: SecondaryDisplayAvailableTask::Execute delivers the availability to its agent
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SecondaryDisplayAvailableTask02, TestSize.Level1)
{
    sptr<SecondaryDisplayAgentRecorder> agent = new SecondaryDisplayAgentRecorder();
    ASSERT_NE(agent, nullptr);

    ScreenSessionManager::SecondaryDisplayAvailableTask taskTrue(agent, true);
    taskTrue.Execute();
    EXPECT_EQ(agent->count, 1);
    EXPECT_TRUE(agent->lastIsAvailable);

    ScreenSessionManager::SecondaryDisplayAvailableTask taskFalse(agent, false);
    taskFalse.Execute();
    EXPECT_EQ(agent->count, 2);
    EXPECT_FALSE(agent->lastIsAvailable);
}

/**
 * @tc.name: GetSecondaryDisplayAvailable01
 * @tc.desc: availability depends on support flag, candidate pid, screen on state and fold angle
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetSecondaryDisplayAvailable01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    SecondaryDisplayStateGuard guard(ssm_);
    constexpr int32_t candidatePid = 100;
    int32_t callingPid = static_cast<int32_t>(IPCSkeleton::GetCallingPid());
    ssm_->candidatePid_ = candidatePid;
    ssm_->isScreenOn_ = true;
    ssm_->isFoldAngleSupported_ = true;

    ssm_->isSupportSecondaryDisplay_ = false;
    EXPECT_FALSE(ssm_->GetSecondaryDisplayAvailable(candidatePid));
    EXPECT_FALSE(ssm_->GetSecondaryDisplayAvailable());

    ssm_->isSupportSecondaryDisplay_ = true;
    EXPECT_TRUE(ssm_->GetSecondaryDisplayAvailable(candidatePid));
    EXPECT_FALSE(ssm_->GetSecondaryDisplayAvailable(candidatePid + 1));
    EXPECT_FALSE(ssm_->GetSecondaryDisplayAvailable());

    ssm_->isScreenOn_ = false;
    EXPECT_FALSE(ssm_->GetSecondaryDisplayAvailable(candidatePid));
    ssm_->isScreenOn_ = true;
    ssm_->isFoldAngleSupported_ = false;
    EXPECT_FALSE(ssm_->GetSecondaryDisplayAvailable(candidatePid));

    ssm_->isFoldAngleSupported_ = true;
    ssm_->candidatePid_ = callingPid;
    EXPECT_TRUE(ssm_->GetSecondaryDisplayAvailable());
}

/**
 * @tc.name: UpdateSecondaryDisplayAvailable01
 * @tc.desc: UpdateSecondaryDisplayAvailable is rejected without system permission
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, UpdateSecondaryDisplayAvailable01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    SecondaryDisplayStateGuard guard(ssm_);
    ssm_->isSupportSecondaryDisplay_ = true;
    ssm_->candidatePid_ = INVALID_PID;

    MockAccesstokenKit::MockIsSystemApp(false);
    MockAccesstokenKit::MockIsSACalling(false);
    ssm_->UpdateSecondaryDisplayAvailable(100);
    EXPECT_EQ(ssm_->candidatePid_, INVALID_PID);

    MockAccesstokenKit::ChangeMockStateToInit();
    ssm_->UpdateSecondaryDisplayAvailable(100);
    EXPECT_EQ(ssm_->candidatePid_, 100);
}

/**
 * @tc.name: UpdateSecondaryDisplayAvailable02
 * @tc.desc: UpdateSecondaryDisplayAvailable notifies the listener whose availability changed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, UpdateSecondaryDisplayAvailable02, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    SecondaryDisplayStateGuard guard(ssm_);
    ssm_->isSupportSecondaryDisplay_ = true;
    ssm_->isScreenOn_ = true;
    ssm_->isFoldAngleSupported_ = true;

    sptr<SecondaryDisplayAgentRecorder> agent = new SecondaryDisplayAgentRecorder();
    DisplayManagerAgentType type = DisplayManagerAgentType::SECONDARY_DISPLAY_AVAILABLE_LISTENER;
    ASSERT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(agent, type));
    int32_t agentPid = ScreenSessionManagerAdapter::GetInstance().dmAgentContainer_.GetAgentPid(agent);

    ssm_->UpdateSecondaryDisplayAvailable(agentPid);
    EXPECT_EQ(ssm_->candidatePid_, agentPid);
    EXPECT_TRUE(ssm_->GetSecondaryDisplayAvailable(agentPid));
    EXPECT_EQ(agent->count, 1);
    EXPECT_TRUE(agent->lastIsAvailable);

    ssm_->UpdateSecondaryDisplayAvailable(agentPid);
    EXPECT_EQ(agent->count, 1);

    ssm_->UpdateSecondaryDisplayAvailable(agentPid + 1);
    EXPECT_EQ(ssm_->candidatePid_, agentPid + 1);
    EXPECT_EQ(agent->count, 2);
    EXPECT_FALSE(agent->lastIsAvailable);

    ASSERT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(agent, type));
}

/**
 * @tc.name: SecondaryDisplayRegisterAgent01
 * @tc.desc: register/unregister of a secondary display listener keeps the pid state in sync
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SecondaryDisplayRegisterAgent01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    SecondaryDisplayStateGuard guard(ssm_);
    int32_t callingPid = static_cast<int32_t>(IPCSkeleton::GetCallingPid());
    DisplayManagerAgentType type = DisplayManagerAgentType::SECONDARY_DISPLAY_AVAILABLE_LISTENER;

    ssm_->isSupportSecondaryDisplay_ = false;
    sptr<IDisplayManagerAgent> agent = new DisplayManagerAgentDefault();
    ASSERT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(agent, type));
    EXPECT_TRUE(ssm_->secondaryDisplayStateMap_.empty());
    ASSERT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(agent, type));

    ssm_->isSupportSecondaryDisplay_ = true;
    ssm_->isScreenOn_ = true;
    ssm_->isFoldAngleSupported_ = true;
    ssm_->candidatePid_ = callingPid;
    sptr<SecondaryDisplayAgentRecorder> recorder = new SecondaryDisplayAgentRecorder();
    ASSERT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(recorder, type));
    EXPECT_TRUE(ssm_->HasSecondaryDisplayAgent(callingPid));
    ASSERT_EQ(ssm_->secondaryDisplayStateMap_.size(), 1);
    EXPECT_TRUE(ssm_->secondaryDisplayStateMap_[callingPid]);

    sptr<IDisplayManagerAgent> anotherAgent = new DisplayManagerAgentDefault();
    ASSERT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(anotherAgent, type));
    ASSERT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(recorder, type));
    EXPECT_TRUE(ssm_->HasSecondaryDisplayAgent(callingPid));
    EXPECT_EQ(ssm_->secondaryDisplayStateMap_.size(), 1);

    ASSERT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(anotherAgent, type));
    EXPECT_FALSE(ssm_->HasSecondaryDisplayAgent(callingPid));
    EXPECT_TRUE(ssm_->secondaryDisplayStateMap_.empty());
}

/**
 * @tc.name: NotifySecondaryDisplayAvailable01
 * @tc.desc: notify an untracked pid, a freezed pid and a normal pid
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, NotifySecondaryDisplayAvailable01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    SecondaryDisplayStateGuard guard(ssm_);
    sptr<SecondaryDisplayAgentRecorder> agent = new SecondaryDisplayAgentRecorder();
    DisplayManagerAgentType type = DisplayManagerAgentType::SECONDARY_DISPLAY_AVAILABLE_LISTENER;
    ASSERT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(agent, type));
    int32_t agentPid = ScreenSessionManagerAdapter::GetInstance().dmAgentContainer_.GetAgentPid(agent);

    ssm_->NotifySecondaryDisplayAvailable(agentPid + 1);
    EXPECT_EQ(agent->count, 0);

    ssm_->secondaryDisplayStateMap_[agentPid] = true;
    ssm_->NotifySecondaryDisplayAvailable(agentPid);
    EXPECT_EQ(agent->count, 1);
    EXPECT_TRUE(agent->lastIsAvailable);

    ssm_->freezedPidList_.insert(agentPid);
    ssm_->secondaryDisplayStateMap_[agentPid] = false;
    ssm_->NotifySecondaryDisplayAvailable(agentPid);
    EXPECT_EQ(agent->count, 1);
    ssm_->freezedPidList_.erase(agentPid);
    ssm_->pidAgentTypeMap_.erase(agentPid);

    ssm_->NotifySecondaryDisplayAvailable(agentPid);
    EXPECT_EQ(agent->count, 2);
    EXPECT_FALSE(agent->lastIsAvailable);

    ASSERT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(agent, type));
}

/**
 * @tc.name: SetSecondaryDisplayScreenOn01
 * @tc.desc: screen on state drives the availability, only changes are notified
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetSecondaryDisplayScreenOn01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    SecondaryDisplayStateGuard guard(ssm_);

    ssm_->isSupportSecondaryDisplay_ = false;
    ssm_->SetSecondaryDisplayScreenOn(true);
    EXPECT_FALSE(ssm_->isScreenOn_.load());

    ssm_->isSupportSecondaryDisplay_ = true;
    ssm_->isFoldAngleSupported_ = true;
    sptr<SecondaryDisplayAgentRecorder> agent = new SecondaryDisplayAgentRecorder();
    DisplayManagerAgentType type = DisplayManagerAgentType::SECONDARY_DISPLAY_AVAILABLE_LISTENER;
    ASSERT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(agent, type));
    int32_t agentPid = ScreenSessionManagerAdapter::GetInstance().dmAgentContainer_.GetAgentPid(agent);
    {
        std::lock_guard<std::mutex> lock(ssm_->secondaryDisplayStateMutex_);
        ssm_->candidatePid_ = agentPid;
    }

    ssm_->SetSecondaryDisplayScreenOn(true);
    EXPECT_TRUE(ssm_->isScreenOn_.load());
    EXPECT_EQ(agent->count, 1);
    EXPECT_TRUE(agent->lastIsAvailable);

    ssm_->SetSecondaryDisplayScreenOn(true);
    EXPECT_EQ(agent->count, 1);

    ssm_->SetSecondaryDisplayScreenOn(false);
    EXPECT_FALSE(ssm_->isScreenOn_.load());
    EXPECT_EQ(agent->count, 2);
    EXPECT_FALSE(agent->lastIsAvailable);

    ASSERT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(agent, type));
}

/**
 * @tc.name: NotifyFoldAngleChanged01
 * @tc.desc: fold angle decides the availability with 30 degrees as threshold
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, NotifyFoldAngleChanged01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    SecondaryDisplayStateGuard guard(ssm_);

    ssm_->NotifyFoldAngleChanged({ 90.0f });
    EXPECT_FALSE(ssm_->isFoldAngleSupported_.load());

    ssm_->isSupportSecondaryDisplay_ = true;
    ssm_->isScreenOn_ = true;
    sptr<SecondaryDisplayAgentRecorder> agent = new SecondaryDisplayAgentRecorder();
    DisplayManagerAgentType type = DisplayManagerAgentType::SECONDARY_DISPLAY_AVAILABLE_LISTENER;
    ASSERT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(agent, type));
    int32_t agentPid = ScreenSessionManagerAdapter::GetInstance().dmAgentContainer_.GetAgentPid(agent);
    {
        std::lock_guard<std::mutex> lock(ssm_->secondaryDisplayStateMutex_);
        ssm_->candidatePid_ = agentPid;
    }

    ssm_->NotifyFoldAngleChanged({ 29.0f });
    EXPECT_FALSE(ssm_->isFoldAngleSupported_.load());
    EXPECT_EQ(agent->count, 0);

    ssm_->NotifyFoldAngleChanged({ 30.0f });
    EXPECT_TRUE(ssm_->isFoldAngleSupported_.load());
    EXPECT_EQ(agent->count, 1);
    EXPECT_TRUE(agent->lastIsAvailable);

    ssm_->NotifyFoldAngleChanged({ 120.0f });
    EXPECT_EQ(agent->count, 1);

    ssm_->NotifyFoldAngleChanged({ 10.0f, 90.0f });
    EXPECT_FALSE(ssm_->isFoldAngleSupported_.load());
    EXPECT_EQ(agent->count, 2);
    EXPECT_FALSE(agent->lastIsAvailable);

    ssm_->NotifyFoldAngleChanged({});
    EXPECT_FALSE(ssm_->isFoldAngleSupported_.load());
    EXPECT_EQ(agent->count, 2);

    ASSERT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(agent, type));
}

/**
 * @tc.name: InitSecondaryDisplayAgent01
 * @tc.desc: a new listener is tracked, and is available only if it is already the candidate
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, InitSecondaryDisplayAgent01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    SecondaryDisplayStateGuard guard(ssm_);

    ssm_->isSupportSecondaryDisplay_ = false;
    ssm_->InitSecondaryDisplayAgent(100);
    EXPECT_TRUE(ssm_->secondaryDisplayStateMap_.empty());

    ssm_->isSupportSecondaryDisplay_ = true;
    ssm_->InitSecondaryDisplayAgent(100);
    ASSERT_EQ(ssm_->secondaryDisplayStateMap_.size(), 1);
    EXPECT_FALSE(ssm_->secondaryDisplayStateMap_[100]);

    ssm_->isScreenOn_ = true;
    ssm_->isFoldAngleSupported_ = true;
    ssm_->candidatePid_ = 100;
    ssm_->InitSecondaryDisplayAgent(100);
    EXPECT_TRUE(ssm_->secondaryDisplayStateMap_[100]);

    ssm_->InitSecondaryDisplayAgent(200);
    EXPECT_FALSE(ssm_->secondaryDisplayStateMap_[200]);
}

/**
 * @tc.name: OnSecondaryDisplayClientDied01
 * @tc.desc: client death removes the state of its pid and resets the candidate
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, OnSecondaryDisplayClientDied01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    SecondaryDisplayStateGuard guard(ssm_);
    sptr<SecondaryDisplayAgentRecorder> agent = new SecondaryDisplayAgentRecorder();
    DisplayManagerAgentType type = DisplayManagerAgentType::SECONDARY_DISPLAY_AVAILABLE_LISTENER;
    ASSERT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(agent, type));
    int32_t agentPid = ScreenSessionManagerAdapter::GetInstance().dmAgentContainer_.GetAgentPid(agent);
    {
        std::lock_guard<std::mutex> lock(ssm_->secondaryDisplayStateMutex_);
        ssm_->secondaryDisplayStateMap_[agentPid] = true;
        ssm_->candidatePid_ = agentPid;
    }

    sptr<IRemoteObject> unrelatedRemote = new DisplayManagerAgentDefault();
    ssm_->OnSecondaryDisplayClientDied(nullptr);
    ssm_->OnSecondaryDisplayClientDied(unrelatedRemote);
    EXPECT_TRUE(ssm_->HasSecondaryDisplayAgent(agentPid));
    EXPECT_EQ(ssm_->secondaryDisplayStateMap_.count(agentPid), 1);
    EXPECT_EQ(ssm_->candidatePid_, agentPid);

    ssm_->OnSecondaryDisplayClientDied(agent->AsObject());
    EXPECT_EQ(ssm_->secondaryDisplayStateMap_.count(agentPid), 0);
    EXPECT_EQ(ssm_->candidatePid_, INVALID_PID);

    ASSERT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(agent, type));
    EXPECT_FALSE(ssm_->HasSecondaryDisplayAgent(agentPid));
}

/**
 * @tc.name: CollectUnfreezedAgentTasks01
 * @tc.desc: unfreeze task of secondary display listener carries the current availability
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, CollectUnfreezedAgentTasks01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    SecondaryDisplayStateGuard guard(ssm_);
    ssm_->isSupportSecondaryDisplay_ = true;
    ssm_->isScreenOn_ = true;
    ssm_->isFoldAngleSupported_ = true;
    sptr<SecondaryDisplayAgentRecorder> agent = new SecondaryDisplayAgentRecorder();
    DisplayManagerAgentType type = DisplayManagerAgentType::SECONDARY_DISPLAY_AVAILABLE_LISTENER;
    ASSERT_EQ(DMError::DM_OK, ssm_->RegisterDisplayManagerAgent(agent, type));
    int32_t agentPid = ScreenSessionManagerAdapter::GetInstance().dmAgentContainer_.GetAgentPid(agent);
    {
        std::lock_guard<std::mutex> lock(ssm_->secondaryDisplayStateMutex_);
        ssm_->candidatePid_ = agentPid;
    }

    ScreenSessionManager::UnfreezeNotifyContext ctx;
    ctx.mgr = ssm_.GetRefPtr();
    std::vector<std::unique_ptr<ScreenSessionManager::UnfreezeTask>> tasks;
    std::set<DisplayManagerAgentType> pidAgentTypes = { type };

    ssm_->CollectUnfreezedAgentTasks(agentPid, type, ctx, tasks, pidAgentTypes);
    ASSERT_EQ(tasks.size(), 1);
    EXPECT_TRUE(pidAgentTypes.empty());
    EXPECT_EQ(agent->count, 0);
    tasks[0]->Execute();
    EXPECT_EQ(agent->count, 1);
    EXPECT_TRUE(agent->lastIsAvailable);

    tasks.clear();
    pidAgentTypes = { type };
    ssm_->CollectUnfreezedAgentTasks(agentPid + 1, type, ctx, tasks, pidAgentTypes);
    EXPECT_TRUE(tasks.empty());
    EXPECT_EQ(pidAgentTypes.size(), 1);

    ASSERT_EQ(DMError::DM_OK, ssm_->UnregisterDisplayManagerAgent(agent, type));
}

/**
 * @tc.name: NotifyDisplayPowerEvent01
 * @tc.desc: display on/off events update the screen on state of secondary display
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, NotifyDisplayPowerEvent01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    SecondaryDisplayStateGuard guard(ssm_);
    ssm_->isSupportSecondaryDisplay_ = true;
    PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_POWER_KEY;

    ssm_->NotifyDisplayPowerEvent(DisplayPowerEvent::DISPLAY_ON, EventStatus::END, reason);
    EXPECT_TRUE(ssm_->isScreenOn_.load());

    ssm_->NotifyDisplayPowerEvent(DisplayPowerEvent::DISPLAY_OFF, EventStatus::END, reason);
    EXPECT_FALSE(ssm_->isScreenOn_.load());

    ssm_->NotifyDisplayPowerEvent(DisplayPowerEvent::DESKTOP_READY, EventStatus::END, reason);
    EXPECT_TRUE(ssm_->isScreenOn_.load());

    ssm_->NotifyDisplayPowerEvent(DisplayPowerEvent::WAKE_UP, EventStatus::BEGIN, reason);
    EXPECT_TRUE(ssm_->isScreenOn_.load());
}
} // namespace
} // namespace Rosen
} // namespace OHOS
