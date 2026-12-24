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
#include <parameter.h>
#include <parameters.h>

#include "common_test_utils.h"
#include "display_manager_agent_default.h"
#include "screen_session_manager/include/screen_session_manager.h"
#include "screen_scene_config.h"
#include "screen_setting_helper.h"
#include "fold_screen_state_internel.h"
#include "mock/mock_accesstoken_kit.h"
#include "mock/mock_session_permission.h"
#include "window_manager_hilog.h"
#include "test_client.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {
namespace {
constexpr uint32_t SLEEP_TIME_IN_US = 100000; // 100ms
constexpr uint32_t M_STATUS_WIDTH = 1008;
constexpr uint32_t F_STATUS_WIDTH = 2048;
constexpr uint32_t G_STATUS_WIDTH = 3184;
const ScreenId SCREENID = 1000;
constexpr uint32_t EXCEPTION_DPI = 10;
constexpr uint32_t PC_MODE_DPI = 304;
constexpr ScreenId SCREEN_ID_FULL = 0;
constexpr ScreenId SCREEN_ID_MAIN = 5;
const bool CORRECTION_ENABLE = system::GetIntParameter<int32_t>("const.system.sensor_correction_enable", 0) == 1;
const bool IS_SUPPORT_PC_MODE = system::GetBoolParameter("const.window.support_window_pcmode_switch", false);
const bool SUPPORT_COMPATIBLE_MODE =
    (system::GetIntParameter<int32_t>("const.settings.extend_display_function_list", 0) & 0x4) == 4;
bool g_isPcDevice = ScreenSceneConfig::GetExternalScreenDefaultMode() == "none";
const int32_t EXTEND_DISPLAY_FUNCTIONS = system::GetIntParameter("const.settings.extend_display_function_list", 0);
const int32_t RESOLUTION_EFFECT_OS_MODE_RECOVER =
    system::GetIntParameter("const.product.os_mode_restore_resolution", 0);
const int32_t RESOLUTION_EFFECT_FEATURE_MASK = 2;
const int32_t IS_OS_SWITCH_PAD_NEED_RECOVER_MASK = 1;
const bool IS_SUPPORT_RESOLUTION_EFFECT_CHANGE = EXTEND_DISPLAY_FUNCTIONS & RESOLUTION_EFFECT_FEATURE_MASK;
const bool IS_OS_SWITCH_PAD_NEED_RECOVER =
    RESOLUTION_EFFECT_OS_MODE_RECOVER & IS_OS_SWITCH_PAD_NEED_RECOVER_MASK;
const std::string SETTING_OFF_SCREEN_RENDERING_SWITCH_KEY = "off_screen_rendering_switch";
}
namespace {
    std::string g_errLog;
    void MyLogCallback(const LogType type, const LogLevel level, const unsigned int domain, const char* tag,
        const char* msg)
    {
        g_errLog += msg;
    }
}
class ScreenSessionManagerTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static sptr<ScreenSessionManager> ssm_;
    ScreenId DEFAULT_SCREEN_ID {0};
    sptr<ScreenSession> InitTestScreenSession(std::string name, ScreenId& screenId);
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

namespace {

/**
 * @tc.name: CalDefaultExtendScreenDensity
 * @tc.desc: CalDefaultExtendScreenDensity test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, CalDefaultExtendScreenDensity, TestSize.Level1)
{
    if (!SUPPORT_COMPATIBLE_MODE) {
        GTEST_SKIP();
    }
    auto ssm = new ScreenSessionManager();
    ASSERT_NE(ssm, nullptr);
    ssm->InitExtendScreenDpiOptions();
    ScreenProperty property = ScreenProperty();
    property.screenRealPPI_ = 0.0f;
    ssm->densityDpi_ = 1.0f;
    EXPECT_EQ(ssm->CalDefaultExtendScreenDensity(property), 1.0f);
    property.screenRealPPI_ = 160.0f;
    EXPECT_EQ(ssm->CalDefaultExtendScreenDensity(property), 1.6f);
}
 
/**
 * @tc.name: GetOptionalDpi
 * @tc.desc: GetOptionalDpi test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetOptionalDpi, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    float dpi = 160.0f;
    EXPECT_EQ(ssm_->GetOptionalDpi(dpi), 160.0f);
    dpi = 184.0f;
    EXPECT_EQ(ssm_->GetOptionalDpi(dpi), 184.0f);
}
 
/**
 * @tc.name: GetOrCalExtendScreenDefaultDensity
 * @tc.desc: GetOrCalExtendScreenDefaultDensity test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetOrCalExtendScreenDefaultDensity, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    sptr<ScreenSession> screenSession = new (std::nothrow) ScreenSession(0, ScreenProperty(), 0);
    auto property = screenSession->GetScreenProperty();
    float density = 1.0f;
    ssm_->GetOrCalExtendScreenDefaultDensity(screenSession, property, density);
    EXPECT_EQ(density, 1.0f);
}
 
/**
 * @tc.name: SetExtendScreenDpiFromSettingData
 * @tc.desc: SetExtendScreenDpiFromSettingData test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetExtendScreenDpiFromSettingData, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);
    ssm_->SetExtendScreenDpiFromSettingData();
    EXPECT_TRUE(g_errLog.find("screen session is null") != std::string::npos);
}

/**
 * @tc.name: SetExtendScreenDpi
 * @tc.desc: SetExtendScreenDpi test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetExtendScreenDpi, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);
    ssm_->SetExtendScreenDpi();
    EXPECT_TRUE(g_errLog.find("get setting extend screen dpi") != std::string::npos);
}
 
/**
 * @tc.name: SetExtendScreenIndepDpi
 * @tc.desc: SetExtendScreenIndepDpi test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetExtendScreenIndepDpi, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);
    ssm_->SetExtendScreenIndepDpi();
    bool offScreenRenderValue = true;
    ScreenSettingHelper::GetSettingOffScreenRenderValue(offScreenRenderValue,
        SETTING_OFF_SCREEN_RENDERING_SWITCH_KEY);
    EXPECT_EQ(g_errLog.find("current is not independent dpi mode.") != std::string::npos, offScreenRenderValue);
}

/**
 * @tc.name: SetScreenPowerForFold01
 * @tc.desc: SetScreenPowerForFold test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenPowerForFold01, TestSize.Level1)
{
    if (!FoldScreenStateInternel::IsFoldScreenDevice()) {
        GTEST_SKIP();
    }
    // 内屏预上电
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    sptr<ScreenSessionManager> ssm = sptr<ScreenSessionManager>::MakeSptr();
    ssm->SetRSScreenPowerStatusExt(SCREEN_ID_FULL, ScreenPowerStatus::POWER_STATUS_ON_ADVANCED);

    // 下电
    ssm->lastPowerForAllStatus_.store(ScreenPowerStatus::POWER_STATUS_ON_ADVANCED);
    ssm->lastScreenId_.store(SCREEN_ID_FULL);
    ssm->SetScreenPowerForFold(SCREEN_ID_FULL, ScreenPowerStatus::POWER_STATUS_OFF);
    if (FoldScreenStateInternel::IsSingleDisplayFoldDevice()) {
        EXPECT_TRUE(g_errLog.find("set advancedOn powerStatus off") != std::string::npos);
    } else {
        EXPECT_TRUE(g_errLog.find("set advancedOn powerStatus off") == std::string::npos);
    }
}

/**
 * @tc.name: SetScreenPowerForFold02
 * @tc.desc: SetScreenPowerForFold test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenPowerForFold02, TestSize.Level1)
{
    if (!FoldScreenStateInternel::IsFoldScreenDevice()) {
        GTEST_SKIP();
    }
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    sptr<ScreenSessionManager> ssm = sptr<ScreenSessionManager>::MakeSptr();
    ssm->SetRSScreenPowerStatusExt(SCREEN_ID_FULL, ScreenPowerStatus::POWER_STATUS_ON_ADVANCED);

    ssm->lastPowerForAllStatus_.store(ScreenPowerStatus::POWER_STATUS_OFF);
    ssm->lastScreenId_.store(SCREEN_ID_FULL);
    ssm->SetScreenPowerForFold(SCREEN_ID_FULL, ScreenPowerStatus::POWER_STATUS_OFF);
    EXPECT_TRUE(g_errLog.find("set advancedOn powerStatus off") == std::string::npos);
}

/**
 * @tc.name: SetScreenPowerForFold03
 * @tc.desc: SetScreenPowerForFold test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenPowerForFold03, TestSize.Level1)
{
    if (!FoldScreenStateInternel::IsFoldScreenDevice()) {
        GTEST_SKIP();
    }
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    sptr<ScreenSessionManager> ssm = sptr<ScreenSessionManager>::MakeSptr();
    ssm->SetRSScreenPowerStatusExt(SCREEN_ID_FULL, ScreenPowerStatus::POWER_STATUS_ON_ADVANCED);

    ssm->lastPowerForAllStatus_.store(ScreenPowerStatus::POWER_STATUS_ON_ADVANCED);
    ssm->lastScreenId_.store(SCREEN_ID_MAIN);
    ssm->SetScreenPowerForFold(SCREEN_ID_FULL, ScreenPowerStatus::POWER_STATUS_OFF);
    EXPECT_TRUE(g_errLog.find("set advancedOn powerStatus off") == std::string::npos);
}

/**
 * @tc.name: SetDisplayNodeSecurity
 * @tc.desc: SetDisplayNodeSecurity test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetDisplayNodeSecurity, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "createVirtualOption";
    virtualOption.width_ = 200;
    virtualOption.height_ = 100;
    virtualOption.isSecurity_ = true;
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    sptr<ScreenSession> screenSession = ssm_->GetScreenSession(screenId);
    ASSERT_NE(screenSession, nullptr);
    screenSession->SetDisplayNodeSecurity();
    EXPECT_TRUE(g_errLog.find("displayNode is null") != std::string::npos);

    Rosen::RSDisplayNodeConfig rsConfig;
    ScreenId rsScreenId = screenSession->GetRSScreenId();
    rsConfig.screenId = rsScreenId;
    screenSession->CreateDisplayNode(rsConfig);
    screenSession->SetDisplayNodeSecurity();
    EXPECT_TRUE(g_errLog.find("SetSecurityDisplay success") != std::string::npos);
    ssm_->DestroyVirtualScreen(screenId);
}

/**
 * @tc.name: GetForegroundConcurrentUser2
 * @tc.desc: GetForegroundConcurrentUser2
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetForegroundConcurrentUser2, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ssm_->displayConcurrentUserMap_.clear();
    std::shared_ptr<ScreenSessionManager::UserInfo> userInfo = nullptr;
    ssm_->GetForegroundConcurrentUser(100, userInfo);
    EXPECT_EQ(userInfo, nullptr);
    ssm_->displayConcurrentUserMap_[1000][100] = {true, 0};
    ssm_->GetForegroundConcurrentUser(100, userInfo);
    ASSERT_NE(userInfo, nullptr);
    EXPECT_EQ(true, userInfo->isForeground);
}

/**
 * @tc.name: SetVirtualScreenUser
 * @tc.desc: SetVirtualScreenUser
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetVirtualScreenUser, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);
    ssm_->displayConcurrentUserMap_.clear();
    sptr<ScreenSession> screenSession = new ScreenSession(1000, ScreenProperty(), 0);
    int32_t userId = 100;
    auto screenId = screenSession->GetScreenId();
    ssm_->SetVirtualScreenUser(screenId, userId);
    EXPECT_TRUE(g_errLog.find("invalid params") != std::string::npos);
    g_errLog.clear();
    ssm_->displayConcurrentUserMap_[1000][userId] = {false, 0};
    ssm_->SetVirtualScreenUser(screenId, userId);
    EXPECT_TRUE(g_errLog.find("invalid params") != std::string::npos);
    g_errLog.clear();
    ssm_->displayConcurrentUserMap_[1000][userId] = {true, 0};
    ssm_->SetVirtualScreenUser(screenId, userId);
    EXPECT_TRUE(g_errLog.find("invalid params") == std::string::npos);
    g_errLog.clear();
}

/**
 * @tc.name: UpdatePropertyByActiveModeChange001
 * @tc.desc: UpdatePropertyByActiveModeChange001
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, UpdatePropertyByActiveModeChange001, TestSize.Level1)
{
#ifdef WM_SCREEN_ACTIVE_MODE_ENABLE
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);
        sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "UpdateProperty";
    virtualOption.width_ = 200;
    virtualOption.height_ = 100;
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    sptr<ScreenSession> screenSession = ssm_->GetScreenSession(screenId);
    ASSERT_NE(screenSession, nullptr);
    screenSession->UpdatePropertyByActiveModeChange();
    EXPECT_TRUE(g_errLog.find("active mode bounds") != std::string::npos);
    g_errLog.clear();
#endif
}

/**
 * @tc.name: UpdatePropertyByActiveModeChange002
 * @tc.desc: UpdatePropertyByActiveModeChange002
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, UpdatePropertyByActiveModeChange002, TestSize.Level1)
{
#ifdef WM_SCREEN_ACTIVE_MODE_ENABLE
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);
        sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "UpdateProperty";
    virtualOption.width_ = 200;
    virtualOption.height_ = 100;
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    sptr<ScreenSession> screenSession = ssm_->GetScreenSession(screenId);
    ASSERT_NE(screenSession, nullptr);
    int32_t oldActiveIdx = screenSession->GetActiveId();
    int32_t testActiveIdx = -1;
    screenSession->SetActiveId(testActiveIdx);
    screenSession->UpdatePropertyByActiveModeChange();
    EXPECT_TRUE(g_errLog.find("mode is null") != std::string::npos);
    screenSession->SetActiveId(oldActiveIdx);
    g_errLog.clear();
#endif
}

/**
 * @tc.name: CheckAndNotifyChangeMode001
 * @tc.desc: CheckAndNotifyChangeMode001
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, CheckAndNotifyChangeMode001, TestSize.Level1)
{
#ifdef WM_SCREEN_ACTIVE_MODE_ENABLE
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "ChangeMode";
    virtualOption.width_ = 1920;
    virtualOption.height_ = 1080;
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    sptr<ScreenSession> screenSession = ssm_->GetScreenSession(screenId);
    ASSERT_NE(screenSession, nullptr);
    RRect testBounds = RRect({ 0, 0, 1280, 760}, 0.0f, 0.0f);
    RRect bounds = RRect({ 0, 0, 1920, 1080}, 0.0f, 0.0f);
    screenSession->SetBounds(bounds);
    ssm_->CheckAndNotifyChangeMode(testBounds, screenSession);
    EXPECT_TRUE(g_errLog.find("notify end") != std::string::npos);
    g_errLog.clear();
#endif
}

/**
 * @tc.name: CheckAndNotifyChangeMode002
 * @tc.desc: CheckAndNotifyChangeMode002
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, CheckAndNotifyChangeMode002, TestSize.Level1)
{
#ifdef WM_SCREEN_ACTIVE_MODE_ENABLE
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "ChangeMode";
    virtualOption.width_ = 200;
    virtualOption.height_ = 100;
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    sptr<ScreenSession> screenSession = ssm_->GetScreenSession(screenId);
    ASSERT_NE(screenSession, nullptr);
    RRect testBounds = RRect({ 0, 0, 1920, 1080}, 0.0f, 0.0f);
    RRect bounds = RRect({ 0, 0, 1920, 1080}, 0.0f, 0.0f);
    screenSession->SetBounds(bounds);
    ssm_->CheckAndNotifyChangeMode(testBounds, screenSession);
    EXPECT_TRUE(g_errLog.find("no notify") != std::string::npos);
    g_errLog.clear();
#endif
}

/**
 * @tc.name: CheckAndNotifyRefreshRate001
 * @tc.desc: CheckAndNotifyRefreshRate001
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, CheckAndNotifyRefreshRate001, TestSize.Level1)
{
#ifdef WM_SCREEN_ACTIVE_MODE_ENABLE
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "RefreshRate";
    virtualOption.width_ = 200;
    virtualOption.height_ = 100;
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    sptr<ScreenSession> screenSession = ssm_->GetScreenSession(screenId);
    ASSERT_NE(screenSession, nullptr);
    uint32_t testRefresh = 60;
    screenSession->UpdateRefreshRate(140);
    ssm_->CheckAndNotifyRefreshRate(testRefresh, screenSession);
    EXPECT_TRUE(g_errLog.find("notify end") != std::string::npos);
    g_errLog.clear();
#endif
}

/**
 * @tc.name: CheckAndNotifyRefreshRate002
 * @tc.desc: CheckAndNotifyRefreshRate002
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, CheckAndNotifyRefreshRate002, TestSize.Level1)
{
#ifdef WM_SCREEN_ACTIVE_MODE_ENABLE
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "RefreshRate001";
    virtualOption.width_ = 200;
    virtualOption.height_ = 100;
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    sptr<ScreenSession> screenSession = ssm_->GetScreenSession(screenId);
    ASSERT_NE(screenSession, nullptr);
    uint32_t testRefresh = 140;
    screenSession->UpdateRefreshRate(140);
    ssm_->CheckAndNotifyRefreshRate(testRefresh, screenSession);
    EXPECT_TRUE(g_errLog.find("no notify") != std::string::npos);
    g_errLog.clear();
#endif
}

/**
 * @tc.name: ReportScreenModeChangeEvent
 * @tc.desc: ReportScreenModeChangeEvent
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, ReportScreenModeChangeEvent, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);
    RSScreenModeInfo screenmode;
    screenmode.SetScreenWidth(1920);
    screenmode.SetScreenHeight(1080);
    screenmode.SetScreenRefreshRate(60);
    screenmode.SetScreenModeId(1050);
    ssm_->ReportScreenModeChangeEvent(screenmode, 0);
    EXPECT_FALSE(g_errLog.find("Write HiSysEvent error") != std::string::npos);
    g_errLog.clear();
}

/**
 * @tc.name: ReportRelativePositionChangeEvent
 * @tc.desc: ReportRelativePositionChangeEvent
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, ReportRelativePositionChangeEvent, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);
    ScreenId mainScreenId = 0;
    ScreenId externalScreenId = 16;
    MultiScreenPositionOptions mianOptions = {mainScreenId, 0, 0};
    MultiScreenPositionOptions externalOptions = {mainScreenId, 1920, 1080};
    std::string errmsg = "openHarmony";
    ssm_->ReportRelativePositionChangeEvent(mianOptions, externalOptions, errmsg);
    EXPECT_FALSE(g_errLog.find("Write HiSysEvent error") != std::string::npos);
    g_errLog.clear();
}

/**
 * @tc.name: SetScreenActiveMode001
 * @tc.desc: SetScreenActiveMode
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenActiveMode001, TestSize.Level1)
{
#ifdef WM_SCREEN_ACTIVE_MODE_ENABLE
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "SetScreenActiveMode";
    ASSERT_NE(ssm_, nullptr);
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());

    MockAccesstokenKit::MockIsSystemApp(false);
    MockSessionPermission::MockIsStarByHdcd(true);
    auto ret = ssm_->SetScreenActiveMode(screenId, 0);
    EXPECT_EQ(DMError::DM_ERROR_NOT_SYSTEM_APP, ret);

    MockAccesstokenKit::MockIsSystemApp(true);
    MockSessionPermission::MockIsStarByHdcd(false);
    ret = ssm_->SetScreenActiveMode(screenId, 0);
    EXPECT_EQ(DMError::DM_ERROR_NOT_SYSTEM_APP, ret);

    MockAccesstokenKit::MockIsSystemApp(true);
    MockSessionPermission::MockIsStarByHdcd(true);
    ssm_->DestroyVirtualScreen(screenId);
#endif
}

/**
 * @tc.name: SetScreenActiveMode002
 * @tc.desc: SetScreenActiveMode002
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenActiveMode002, TestSize.Level1)
{
#ifdef WM_SCREEN_ACTIVE_MODE_ENABLE
    MockAccesstokenKit::MockIsSystemApp(true);
    MockSessionPermission::MockIsStarByHdcd(true);
    ssm_->DestroyVirtualScreen(screenId);
    ScreenId screenId = -1ULL;
    ASSERT_NE(ssm_, nullptr);
    auto ret = ssm_->SetScreenActiveMode(ScreenId, 0);
    EXPECT_EQ(DMError::DM_ERROR_NULLPTR, ret);
#endif
}

/**
 * @tc.name: SetScreenActiveMode003
 * @tc.desc: SetScreenActiveMode003
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenActiveMode003, TestSize.Level1)
{
#ifdef WM_SCREEN_ACTIVE_MODE_ENABLE
    MockAccesstokenKit::MockIsSystemApp(true);
    MockSessionPermission::MockIsStarByHdcd(true);
    ssm_->DestroyVirtualScreen(screenId);
    ScreenId screenId = 501;
    ASSERT_NE(ssm_, nullptr);
    auto ret = ssm_->SetScreenActiveMode(ScreenId, 0);
    EXPECT_EQ(DMError::DM_ERROR_NULLPTR, ret);
#endif
}

/**
 * @tc.name: SetScreenActiveMode004
 * @tc.desc: SetScreenActiveMode004
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenActiveMode004, TestSize.Level1)
{
#ifdef WM_SCREEN_ACTIVE_MODE_ENABLE
    MockAccesstokenKit::MockIsSystemApp(true);
    MockSessionPermission::MockIsStarByHdcd(true);
    sptr<ScreenSession> screenSession = ssm_->GetOrCreateScreenSession(1050);
    screenSession = nullptr;
    auto ret = ssm_->SetScreenActiveMode(1050, 0);
    EXPECT_EQ(DMError::DM_ERROR_NULLPTR, ret);
    screenSession = ssm_->GetOrCreateScreenSession(1050);
    ret = ssm_->SetScreenActiveMode(1050, 0);
    EXPECT_EQ(DMError::DM_ERROR_NULLPTR, ret)
#endif
}

/**
 * @tc.name: SetScreenActiveMode005
 * @tc.desc: SetScreenActiveMode005
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenActiveMode005, TestSize.Level1)
{
#ifdef WM_SCREEN_ACTIVE_MODE_ENABLE
    MockAccesstokenKit::MockIsSystemApp(true);
    MockSessionPermission::MockIsStarByHdcd(true);
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    ASSERT_NE(displayManagerAgent, nullptr);
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "SetScreenActiveMode005";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());
    auto ret = ssm_->SetScreenActiveMode(1050, 0);
    EXPECT_EQ(DMError::DM_OK, ret);
#endif
}

/**
 * @tc.name: UpdateSessionByActiveModeChange001
 * @tc.desc: UpdateSessionByActiveModeChange
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, UpdateSessionByActiveModeChange001, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockAccesstokenKit::MockIsSystemApp(true);
    MockSessionPermission::MockIsStarByHdcd(true);
    sptr<ScreenSession> screenSession = nullptr;
    RSScreenModeInfo screenMode;
    ssm_->UpdateSessionByActiveModeChange(screenSession, screenMode);
    EXPECT_FALSE(g_errLog.find("screenSession is null") != std::string::npos);
    g_errLog.clear();
}

/**
 * @tc.name: UpdateSessionByActiveModeChange002
 * @tc.desc: UpdateSessionByActiveModeChange
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, UpdateSessionByActiveModeChange002, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockAccesstokenKit::MockIsSystemApp(true);
    MockSessionPermission::MockIsStarByHdcd(true);
    RSScreenModeInfo screenMode;
    sptr<ScreenSession> screenSession = ssm_->GetOrCreateScreenSession(1050);
    ssm_->UpdateSessionByActiveModeChange(screenSession, screenMode);
    EXPECT_TRUE(g_errLog.find("end") != std::string::npos);
    g_errLog.clear();
}


/**
 * @tc.name: RecoverScreenActiveMode001
 * @tc.desc: RecoverScreenActiveMode001
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RecoverScreenActiveMode001, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1058;
    EXPECT_FALSE(ssm_->RecoverScreenActiveMode(screenId));
    g_errLog.clear();
}

/**
 * @tc.name: RecoverScreenActiveMode002
 * @tc.desc: RecoverScreenActiveMode002
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RecoverScreenActiveMode002, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    ASSERT_NE(displayManagerAgent, nullptr);
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "RecoverScreenActiveMode002";
    auto screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());

    ScreenId rsScreenId = SCREEN_ID_INVALID;
    ssm_->screenIdManager_.ConvertToRsScreenId(screenId, rsScreenId);
    MockAccesstokenKit::MockIsSystemApp(false);
    MockSessionPermission::MockIsStarByHdcd(false);
    EXPECT_FALSE(ssm_->RecoverScreenActiveMode(rsScreenId));
    MockAccesstokenKit::MockIsSystemApp(true);
    MockSessionPermission::MockIsStarByHdcd(true);
    g_errLog.clear();
}

/**
 * @tc.name: SwitchScrollParam01
 * @tc.desc: SwitchScrollParam test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SwitchScrollParam01, TestSize.Level1)
{
    ScreenSceneConfig::scrollableParams_.clear();
    vector<FoldDisplayMode> displayModeALL = {
        FoldDisplayMode::SUB,
        FoldDisplayMode::MAIN,
        FoldDisplayMode::FULL,
        FoldDisplayMode::UNKNOWN,
        FoldDisplayMode::COORDINATION,
    };
    std::map<FoldDisplayMode, std::string> scrollVelocityScaleParam = {
        pair<FoldDisplayMode, std::string>(FoldDisplayMode::SUB, "1.0"),
        pair<FoldDisplayMode, std::string>(FoldDisplayMode::MAIN, "1.1"),
        pair<FoldDisplayMode, std::string>(FoldDisplayMode::FULL, "1.2"),
        pair<FoldDisplayMode, std::string>(FoldDisplayMode::UNKNOWN, "1.3"),
        pair<FoldDisplayMode, std::string>(FoldDisplayMode::COORDINATION, "1.4")
    };
    std::map<FoldDisplayMode, std::string> scrollFrictionParam = {
        pair<FoldDisplayMode, std::string>(FoldDisplayMode::SUB, "1.0"),
        pair<FoldDisplayMode, std::string>(FoldDisplayMode::MAIN, "2.0"),
        pair<FoldDisplayMode, std::string>(FoldDisplayMode::FULL, "3.0"),
        pair<FoldDisplayMode, std::string>(FoldDisplayMode::UNKNOWN, "4.0"),
        pair<FoldDisplayMode, std::string>(FoldDisplayMode::COORDINATION, "5.0"),
    };
    ScreenSessionManager* ssm = new ScreenSessionManager();
    ASSERT_NE(ssm, nullptr);
    system::SetParameter("persist.scrollable.velocityScale", "0");
    system::SetParameter("persist.scrollable.friction", "0");
    std::string ret1, ret2;
    for (FoldDisplayMode displayMode : displayModeALL) {
        ScrollableParam scrollableParam;
        scrollableParam.velocityScale_ = scrollVelocityScaleParam.count(displayMode) ?
            scrollVelocityScaleParam[displayMode] : "0";
        scrollableParam.friction_ = scrollFrictionParam.count(displayMode) ?
            scrollFrictionParam[displayMode] : "0";
        ScreenSceneConfig::scrollableParams_[displayMode] = scrollableParam;
        ssm->SwitchScrollParam(displayMode);
        ret1 = system::GetParameter("persist.scrollable.velocityScale", "0");
        ret2 = system::GetParameter("persist.scrollable.friction", "0");
        EXPECT_NE(ret1, "");
        EXPECT_NE(ret2, "");
    }
}

/**
 * @tc.name: SwitchScrollParam02
 * @tc.desc: SwitchScrollParam test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SwitchScrollParam02, TestSize.Level1)
{
    ScreenSceneConfig::scrollableParams_.clear();
    vector<FoldDisplayMode> displayModeALL = {
        FoldDisplayMode::SUB,
        FoldDisplayMode::MAIN,
        FoldDisplayMode::FULL,
        FoldDisplayMode::UNKNOWN,
        FoldDisplayMode::COORDINATION,
    };
    std::map<FoldDisplayMode, std::string> scrollVelocityScaleParam = {
        pair<FoldDisplayMode, std::string>(FoldDisplayMode::FULL, "2.0"),
        pair<FoldDisplayMode, std::string>(FoldDisplayMode::MAIN, "main"),
        pair<FoldDisplayMode, std::string>(FoldDisplayMode::UNKNOWN, "!!"),
    };
    std::map<FoldDisplayMode, std::string> scrollFrictionParam;
    ScreenSessionManager* ssm = new ScreenSessionManager();
    ASSERT_NE(ssm, nullptr);
    system::SetParameter("persist.scrollable.velocityScale", "0");
    system::SetParameter("persist.scrollable.friction", "0");
    std::string ret1, ret2;
    for (FoldDisplayMode displayMode : displayModeALL) {
        ScrollableParam scrollableParam;
        scrollableParam.velocityScale_ = scrollVelocityScaleParam.count(displayMode) ?
            scrollVelocityScaleParam[displayMode] : "0";
        scrollableParam.friction_ = scrollFrictionParam.count(displayMode) ?
            scrollFrictionParam[displayMode] : "0";
        ScreenSceneConfig::scrollableParams_[displayMode] = scrollableParam;
        ssm->SwitchScrollParam(displayMode);
        ret1 = system::GetParameter("persist.scrollable.velocityScale", "0");
        ret2 = system::GetParameter("persist.scrollable.friction", "0");
        EXPECT_NE(ret1, "");
        EXPECT_NE(ret2, "");
    }
}

/**
 * @tc.name: WakeUpPictureFrameBlock
 * @tc.desc: WakeUpPictureFrameBlock test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, WakeUpPictureFrameBlock, Function | SmallTest | Level3)
{
    ASSERT_NE(ssm_, nullptr);
    ssm_->pictureFrameReady_ = false;
    ssm_->pictureFrameBreak_ = false;
    ssm_->WakeUpPictureFrameBlock(DisplayEvent::SCREEN_LOCK_OFF);
    ASSERT_EQ(ssm_->pictureFrameReady_, false);
    ASSERT_EQ(ssm_->pictureFrameBreak_, false);
    ssm_->WakeUpPictureFrameBlock(DisplayEvent::SCREEN_LOCK_START_DREAM);
    ASSERT_EQ(ssm_->pictureFrameReady_, true);
    ssm_->WakeUpPictureFrameBlock(DisplayEvent::SCREEN_LOCK_END_DREAM);
    ASSERT_EQ(ssm_->pictureFrameBreak_, true);
}

/**
 * @tc.name: AddVirtualScreenBlockList
 * @tc.desc: AddVirtualScreenBlockList test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, AddVirtualScreenBlockList, Function | SmallTest | Level3)
{
    ASSERT_NE(ssm_, nullptr);
    std::vector<int32_t> persistentIds {0, 1, 2};
    ASSERT_EQ(DMError::DM_OK, ssm_->AddVirtualScreenBlockList(persistentIds));
}

/**
 * @tc.name: RemoveVirtualScreenBlockList
 * @tc.desc: RemoveVirtualScreenBlockList test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RemoveVirtualScreenBlockList, Function | SmallTest | Level3)
{
    ASSERT_NE(ssm_, nullptr);
    std::vector<int32_t> persistentIds {0, 1, 2};
    ASSERT_EQ(DMError::DM_OK, ssm_->RemoveVirtualScreenBlockList(persistentIds));
}

/**
 * @tc.name: BlockScreenWaitPictureFrameByCV
 * @tc.desc: BlockScreenWaitPictureFrameByCV test
 * @tc.type: FUNC
 */
 HWTEST_F(ScreenSessionManagerTest, BlockScreenWaitPictureFrameByCV, Function | SmallTest | Level3)
 {
     ASSERT_NE(ssm_, nullptr);
     ssm_->pictureFrameReady_ = true;
     ssm_->pictureFrameBreak_ = true;
     bool result = ssm_->BlockScreenWaitPictureFrameByCV(true);
     ASSERT_EQ(result, true);
     result = ssm_->BlockScreenWaitPictureFrameByCV(false);
     ASSERT_EQ(result, true);

     ASSERT_EQ(ssm_->pictureFrameReady_, false);
     ASSERT_EQ(ssm_->pictureFrameBreak_, false);
}

/**
 * @tc.name: DestroyExtendVirtualScreen001
 * @tc.desc: DestroyExtendVirtualScreen test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, DestroyExtendVirtualScreen001, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    ASSERT_NE(displayManagerAgent, nullptr);
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "createVirtualOption";
    auto virtualScreenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());

    sptr<ScreenSession> screenSession = ssm_->GetScreenSession(virtualScreenId);
    ASSERT_NE(screenSession, nullptr);
    screenSession->SetScreenType(ScreenType::VIRTUAL);
    ssm_->DestroyExtendVirtualScreen();
    screenSession->SetIsExtendVirtual(true);
    ssm_->DestroyExtendVirtualScreen();
    ssm_->DestroyVirtualScreen(virtualScreenId);
}

/**
 * @tc.name: CreateExtendVirtualScreen001
 * @tc.desc: CreateExtendVirtualScreen test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, CreateExtendVirtualScreen001, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    ASSERT_NE(displayManagerAgent, nullptr);
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "createVirtualOption";
    auto virtualScreenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());

    sptr<ScreenSession> virtualScreenSession = ssm_->GetScreenSession(virtualScreenId);
    virtualScreenSession->SetScreenType(ScreenType::REAL);
    ssm_->CreateExtendVirtualScreen(virtualScreenSession->GetRSScreenId(),
        virtualScreenSession->GetRSScreenId());
    ssm_->DestroyVirtualScreen(virtualScreenId);
}

/**
 * @tc.name: IsPhysicalExtendScreenInUse001
 * @tc.desc: CreateExtendVirtualScreen test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, IsPhysicalExtendScreenInUse001, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    sptr<IDisplayManagerAgent> displayManagerAgent = new(std::nothrow) DisplayManagerAgentDefault();
    ASSERT_NE(displayManagerAgent, nullptr);
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "createVirtualOption";
    auto virtualScreenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject());

    sptr<ScreenSession> virtualScreenSession = ssm_->GetScreenSession(virtualScreenId);
    ASSERT_NE(virtualScreenSession, nullptr);

    virtualScreenSession->SetScreenType(ScreenType::VIRTUAL);
    bool isInUse = true;
    ssm_->IsPhysicalExtendScreenInUse(virtualScreenSession->GetRSScreenId(), 100, isInUse);
    EXPECT_FALSE(isInUse);

    VirtualScreenOption physicalOption;
    physicalOption.name_ = "createPhysicalOption";
    auto physicalScreenId = ssm_->CreateVirtualScreen(physicalOption, displayManagerAgent->AsObject());
    sptr<ScreenSession> physicalScreenSession = ssm_->GetScreenSession(physicalScreenId);
    ASSERT_NE(physicalScreenSession, nullptr);

    physicalScreenSession->SetScreenType(ScreenType::REAL);
    physicalScreenSession->SetScreenCombination(ScreenCombination::SCREEN_EXTEND);
    bool isInUse1 = false;
    ssm_->IsPhysicalExtendScreenInUse(virtualScreenSession->GetRSScreenId(),
        physicalScreenSession->GetRSScreenId(), isInUse1);
    EXPECT_TRUE(isInUse1);

    physicalScreenSession->SetScreenType(ScreenType::VIRTUAL);
    bool isInUse2 = true;
    ssm_->IsPhysicalExtendScreenInUse(virtualScreenSession->GetRSScreenId(),
        physicalScreenSession->GetRSScreenId(), isInUse2);
    EXPECT_FALSE(isInUse2);

    ssm_->DestroyVirtualScreen(virtualScreenId);
    ssm_->DestroyVirtualScreen(physicalScreenId);
}

/**
 * @tc.name: SetForceCloseHdr01
 * @tc.desc: SetForceCloseHdr test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetForceCloseHdr01, Function | SmallTest | Level3)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 0;
    bool isForceCloseHdr = true;
    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockIsSystemApp(false);
    ssm_->SetForceCloseHdr(screenId, isForceCloseHdr);
    EXPECT_TRUE(g_errLog.find("permission denied!") != std::string::npos);
}

/**
 * @tc.name: SetForceCloseHdr02
 * @tc.desc: SetForceCloseHdr test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetForceCloseHdr02, Function | SmallTest | Level3)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 0;
    bool isForceCloseHdr = true;
    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockIsSystemApp(true);
    ssm_->SetForceCloseHdr(screenId, isForceCloseHdr);
    EXPECT_TRUE(g_errLog.find("permission denied!") == std::string::npos);
}

/**
 * @tc.name: SetForceCloseHdr03
 * @tc.desc: SetForceCloseHdr test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetForceCloseHdr03, Function | SmallTest | Level3)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 0;
    bool isForceCloseHdr = true;
    MockAccesstokenKit::MockIsSACalling(true);
    MockAccesstokenKit::MockIsSystemApp(true);
    ssm_->SetForceCloseHdr(screenId, isForceCloseHdr);
    EXPECT_TRUE(g_errLog.find("permission denied!") == std::string::npos);
}

/**
 * @tc.name: SetDefaultMultiScreenModeWhenSwitchUser01
 * @tc.desc: SetDefaultMultiScreenModeWhenSwitchUser test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetDefaultMultiScreenModeWhenSwitchUser01, Function | SmallTest | Level3)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockIsSystemApp(false);
    ssm_->SetDefaultMultiScreenModeWhenSwitchUser();
    EXPECT_TRUE(g_errLog.find("permission denied!") != std::string::npos);
}

/**
 * @tc.name: SetDefaultMultiScreenModeWhenSwitchUser02
 * @tc.desc: SetDefaultMultiScreenModeWhenSwitchUser test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetDefaultMultiScreenModeWhenSwitchUser02, Function | SmallTest | Level3)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockIsSystemApp(true);
    ssm_->SetDefaultMultiScreenModeWhenSwitchUser();
    EXPECT_TRUE(g_errLog.find("permission denied!") == std::string::npos);
}

/**
 * @tc.name: SetDefaultMultiScreenModeWhenSwitchUser03
 * @tc.desc: SetDefaultMultiScreenModeWhenSwitchUser test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetDefaultMultiScreenModeWhenSwitchUser03, Function | SmallTest | Level3)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockAccesstokenKit::MockIsSACalling(true);
    MockAccesstokenKit::MockIsSystemApp(true);
    ssm_->SetDefaultMultiScreenModeWhenSwitchUser();
    EXPECT_TRUE(g_errLog.find("permission denied!") == std::string::npos);
}

/**
 * @tc.name: NotifyExtendScreenCreateFinish01
 * @tc.desc: NotifyExtendScreenCreateFinish test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, NotifyExtendScreenCreateFinish01, Function | SmallTest | Level3)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockIsSystemApp(false);
    ssm_->NotifyExtendScreenCreateFinish();
    EXPECT_TRUE(g_errLog.find("permission denied!") != std::string::npos);
}

/**
 * @tc.name: NotifyExtendScreenCreateFinish02
 * @tc.desc: NotifyExtendScreenCreateFinish test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, NotifyExtendScreenCreateFinish02, Function | SmallTest | Level3)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockIsSystemApp(true);
    ssm_->NotifyExtendScreenCreateFinish();
    EXPECT_TRUE(g_errLog.find("permission denied!") == std::string::npos);
}

/**
 * @tc.name: NotifyExtendScreenCreateFinish03
 * @tc.desc: NotifyExtendScreenCreateFinish test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, NotifyExtendScreenCreateFinish03, Function | SmallTest | Level3)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockAccesstokenKit::MockIsSACalling(true);
    MockAccesstokenKit::MockIsSystemApp(true);
    ssm_->NotifyExtendScreenCreateFinish();
    EXPECT_TRUE(g_errLog.find("permission denied!") == std::string::npos);
}

/**
 * @tc.name: NotifyExtendScreenDestroyFinish01
 * @tc.desc: NotifyExtendScreenDestroyFinish test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, NotifyExtendScreenDestroyFinish01, Function | SmallTest | Level3)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockIsSystemApp(false);
    ssm_->NotifyExtendScreenDestroyFinish();
    EXPECT_TRUE(g_errLog.find("permission denied!") != std::string::npos);
}

/**
 * @tc.name: NotifyExtendScreenDestroyFinish02
 * @tc.desc: NotifyExtendScreenDestroyFinish test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, NotifyExtendScreenDestroyFinish02, Function | SmallTest | Level3)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockIsSystemApp(true);
    ssm_->NotifyExtendScreenDestroyFinish();
    EXPECT_TRUE(g_errLog.find("permission denied!") == std::string::npos);
}

/**
 * @tc.name: NotifyExtendScreenDestroyFinish03
 * @tc.desc: NotifyExtendScreenDestroyFinish test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, NotifyExtendScreenDestroyFinish03, Function | SmallTest | Level3)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockAccesstokenKit::MockIsSACalling(true);
    MockAccesstokenKit::MockIsSystemApp(true);
    ssm_->NotifyExtendScreenDestroyFinish();
    EXPECT_TRUE(g_errLog.find("permission denied!") == std::string::npos);
}

/**
 * @tc.name: SetFoldStatusExpandAndLocked01
 * @tc.desc: SetFoldStatusExpandAndLocked test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetFoldStatusExpandAndLocked01, Function | SmallTest | Level3)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockIsSystemApp(false);
    bool isLocked = true;
    ssm_->SetFoldStatusExpandAndLocked(isLocked);
    EXPECT_TRUE(g_errLog.find("permission denied!") != std::string::npos);
}

/**
 * @tc.name: SetFoldStatusExpandAndLocked02
 * @tc.desc: SetFoldStatusExpandAndLocked test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetFoldStatusExpandAndLocked02, Function | SmallTest | Level3)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockIsSystemApp(true);
    bool isLocked = true;
    ssm_->SetFoldStatusExpandAndLocked(isLocked);
    EXPECT_TRUE(g_errLog.find("permission denied!") == std::string::npos);
}

/**
 * @tc.name: SetFoldStatusExpandAndLocked03
 * @tc.desc: SetFoldStatusExpandAndLocked test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetFoldStatusExpandAndLocke03, Function | SmallTest | Level3)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockAccesstokenKit::MockIsSACalling(true);
    MockAccesstokenKit::MockIsSystemApp(true);
    bool isLocked = true;
    ssm_->SetFoldStatusExpandAndLocked(isLocked);
    EXPECT_TRUE(g_errLog.find("permission denied!") == std::string::npos);
}

/**
 * @tc.name: OnBeforeScreenPropertyChange
 * @tc.desc: OnBeforeScreenPropertyChange
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, OnBeforeScreenPropertyChange, Function | SmallTest | Level3)
{
    ASSERT_NE(ssm_, nullptr);
    ssm_->OnBeforeScreenPropertyChange(FoldStatus::UNKNOWN);
    ASSERT_EQ(ssm_->clientProxy_, nullptr);
}

/**
 * @tc.name: ScbStatusRecoveryWhenSwitchUser
 * @tc.desc: ScbStatusRecoveryWhenSwitchUser
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, ScbStatusRecoveryWhenSwitchUser, Function | SmallTest | Level3)
{
    ASSERT_NE(ssm_, nullptr);
    if (FoldScreenStateInternel::IsSecondaryDisplayFoldDevice()) {
        ScreenId id = ssm_->GetDefaultScreenId();
        sptr<ScreenSession> screenSession = ssm_->GetOrCreateScreenSession(id);
        ScreenProperty screenProperty = screenSession->GetScreenProperty();
        uint32_t currentWidth = screenProperty.GetBounds().rect_.GetWidth();
        std::vector<int32_t> oldScbPids_ = { 100 };
        int32_t newScbPid = 101;
        ssm_->ScbStatusRecoveryWhenSwitchUser(oldScbPids_, newScbPid);
        FoldDisplayMode mode = ssm_->GetFoldDisplayMode();
        if (mode == FoldDisplayMode::MAIN) {
            EXPECT_EQ(currentWidth, M_STATUS_WIDTH);
        } else if (mode == FoldDisplayMode::FULL) {
            EXPECT_EQ(currentWidth, F_STATUS_WIDTH);
        } else {
            EXPECT_EQ(currentWidth, G_STATUS_WIDTH);
        }
    }
}

/**
 * @tc.name: GetScreenAreaOfDisplayArea
 * @tc.desc: GetScreenAreaOfDisplayArea
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetScreenAreaOfDisplayArea, Function | SmallTest | Level3)
{
    ASSERT_NE(ssm_, nullptr);
    ssm_->screenSessionMap_.clear();
    DisplayId displayId = 0;
    DMRect displayArea = { 0, 0, 1, 1 };
    ScreenId screenId = 0;
    DMRect screenArea = DMRect::NONE();
    sptr<ScreenSession> screenSession = nullptr;
    auto ret = ssm_->GetScreenAreaOfDisplayArea(displayId, displayArea, screenId, screenArea);
    EXPECT_EQ(ret, DMError::DM_ERROR_NULLPTR);

    ScreenProperty property = ScreenProperty();
    screenSession = new (std::nothrow) ScreenSession(0, property, 0);
    ASSERT_NE(screenSession, nullptr);
    ssm_->screenSessionMap_.clear();
    ssm_->screenSessionMap_.insert(std::make_pair(0, screenSession));
    ret = ssm_->GetScreenAreaOfDisplayArea(displayId, displayArea, screenId, screenArea);
    EXPECT_EQ(ret, DMError::DM_ERROR_INVALID_PARAM);

    property.SetOffsetX(0);
    property.SetOffsetY(0);
    property.SetCreaseRect({100, 100, 100, 100});
    property.SetBounds({{0, 0, 100, 100}, 0, 0});
    property.SetPhyBounds({{0, 100, 0, 100}, 0, 0});
    displayArea = { 0, 0, 0, 0 };
    screenSession->screenId_ = 0;
    ret = ssm_->GetScreenAreaOfDisplayArea(displayId, displayArea, screenId, screenArea);
    EXPECT_EQ(ret, DMError::DM_OK);
}

/**
 * @tc.name: CalculateRotatedDisplay1
 * @tc.desc: CalculateRotatedDisplay1
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, CalculateRotatedDisplay1, Function | SmallTest | Level3)
{
    if (FoldScreenStateInternel::IsSecondaryDisplayFoldDevice()) {
        return;
    }

    ASSERT_NE(ssm_, nullptr);
    DMRect screenRegion = {0, 0, 100, 200};
    DMRect displayRegion = {0, 0, 200, 100};
    DMRect displayArea = {20, 10, 30, 40};

    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    Rotation rotation = Rotation::ROTATION_0;
    ssm_->CalculateRotatedDisplay(rotation, screenRegion, displayRegion, displayArea);
    DMRect expectedRect = {0, 0, 200, 100};
    EXPECT_TRUE(g_errLog.find("failed") == std::string::npos);
    g_errLog.clear();

    rotation = Rotation::ROTATION_90;
    displayRegion = {0, 0, 200, 100};
    displayArea = {20, 10, 30, 40};
    ssm_->CalculateRotatedDisplay(rotation, screenRegion, displayRegion, displayArea);
    expectedRect = {0, 0, 100, 200};
    EXPECT_EQ(displayRegion, expectedRect);
    expectedRect = {10, 150, 40, 30};
    EXPECT_EQ(displayArea, expectedRect);

    rotation = Rotation::ROTATION_180;
    displayRegion = {0, 0, 100, 200};
    displayArea = {20, 10, 30, 40};
    ssm_->CalculateRotatedDisplay(rotation, screenRegion, displayRegion, displayArea);
    EXPECT_TRUE(g_errLog.find("failed") == std::string::npos);
    LOG_SetCallback(nullptr);
    expectedRect = {50, 150, 30, 40};
    EXPECT_EQ(displayArea, expectedRect);

    rotation = Rotation::ROTATION_270;
    displayRegion = {0, 0, 200, 100};
    displayArea = {20, 10, 30, 40};
    ssm_->CalculateRotatedDisplay(rotation, screenRegion, displayRegion, displayArea);
    expectedRect = {0, 0, 100, 200};
    EXPECT_EQ(displayRegion, expectedRect);
    expectedRect = {50, 20, 40, 30};
    EXPECT_EQ(displayArea, expectedRect);
}

/**
 * @tc.name: CalculateRotatedDisplay2
 * @tc.desc: CalculateRotatedDisplay2
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, CalculateRotatedDisplay2, Function | SmallTest | Level3)
{
    if (!FoldScreenStateInternel::IsSecondaryDisplayFoldDevice()) {
        GTEST_SKIP();
    }

    ASSERT_NE(ssm_, nullptr);
    DMRect screenRegion = {0, 0, 100, 200};
    DMRect displayRegion = {0, 0, 200, 100};
    DMRect displayArea = {20, 10, 30, 40};

    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    Rotation rotation = Rotation::ROTATION_90;
    ssm_->CalculateRotatedDisplay(rotation, screenRegion, displayRegion, displayArea);
    DMRect expectedRect = {0, 0, 200, 100};
    EXPECT_TRUE(g_errLog.find("failed") == std::string::npos);

    rotation = Rotation::ROTATION_180;
    displayRegion = {0, 0, 200, 100};
    displayArea = {20, 10, 30, 40};
    ssm_->CalculateRotatedDisplay(rotation, screenRegion, displayRegion, displayArea);
    expectedRect = {0, 0, 100, 200};
    EXPECT_EQ(displayRegion, expectedRect);
    expectedRect = {10, 150, 40, 30};
    EXPECT_EQ(displayArea, expectedRect);

    rotation = Rotation::ROTATION_270;
    displayRegion = {0, 0, 100, 200};
    displayArea = {20, 10, 30, 40};
    ssm_->CalculateRotatedDisplay(rotation, screenRegion, displayRegion, displayArea);
    EXPECT_TRUE(g_errLog.find("failed") == std::string::npos);
    LOG_SetCallback(nullptr);

    expectedRect = {50, 150, 30, 40};
    EXPECT_EQ(displayArea, expectedRect);

    rotation = Rotation::ROTATION_0;
    displayRegion = {0, 0, 200, 100};
    displayArea = {20, 10, 30, 40};
    ssm_->CalculateRotatedDisplay(rotation, screenRegion, displayRegion, displayArea);
    expectedRect = {0, 0, 100, 200};
    EXPECT_EQ(displayRegion, expectedRect);
    expectedRect = {50, 20, 40, 30};
    EXPECT_EQ(displayArea, expectedRect);
}

/**
 * @tc.name: CalculateScreenArea
 * @tc.desc: CalculateScreenArea
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, CalculateScreenArea, Function | SmallTest | Level3)
{
    if (FoldScreenStateInternel::IsSecondaryDisplayFoldDevice()) {
        ASSERT_NE(ssm_, nullptr);
        DMRect displayRegion = DMRect::NONE();
        DMRect displayArea = {10, 20, 30, 40};
        DMRect screenRegion = DMRect::NONE();
        DMRect screenArea = DMRect::NONE();
        ssm_->CalculateScreenArea(displayRegion, displayArea, screenRegion, screenArea);
        EXPECT_EQ(screenArea, displayArea);
    }

    ASSERT_NE(ssm_, nullptr);
    DMRect displayRegion = {0, 0, 50, 100};
    DMRect displayArea = {10, 20, 30, 40};
    DMRect screenRegion = {0, 0, 50, 100};
    DMRect screenArea = DMRect::NONE();
    ssm_->CalculateScreenArea(displayRegion, displayArea, screenRegion, screenArea);
    EXPECT_EQ(screenArea, displayArea);

    screenRegion = {0, 0, 100, 200};
    ssm_->CalculateScreenArea(displayRegion, displayArea, screenRegion, screenArea);
    DMRect expectedRect = {20, 40, 60, 80};
    EXPECT_EQ(screenArea, expectedRect);
}

/**
 * @tc.name: ConvertIntToRotation
 * @tc.desc: ConvertIntToRotation
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, ConvertIntToRotation, Function | SmallTest | Level3)
{
    ASSERT_NE(ssm_, nullptr);
    int32_t rotation = 0;
    Rotation targetRotation = Rotation::ROTATION_0;
    targetRotation = ssm_->ConvertIntToRotation(rotation);
    EXPECT_EQ(targetRotation, Rotation::ROTATION_0);
    rotation = 100;
    targetRotation = ssm_->ConvertIntToRotation(rotation);
    EXPECT_EQ(targetRotation, Rotation::ROTATION_0);
    rotation = 90;
    targetRotation = ssm_->ConvertIntToRotation(rotation);
    EXPECT_EQ(targetRotation, Rotation::ROTATION_90);
    rotation = 180;
    targetRotation = ssm_->ConvertIntToRotation(rotation);
    EXPECT_EQ(targetRotation, Rotation::ROTATION_180);
    rotation = 270;
    targetRotation = ssm_->ConvertIntToRotation(rotation);
    EXPECT_EQ(targetRotation, Rotation::ROTATION_270);
}

/**
 * @tc.name: GetPhysicalScreenIds
 * @tc.desc: GetPhysicalScreenIds
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetPhysicalScreenIds, Function | SmallTest | Level3)
{
    ASSERT_NE(ssm_, nullptr);
    std::vector<ScreenId> screenIds;
    auto ret = ssm_->GetPhysicalScreenIds(screenIds);
    EXPECT_EQ(ret, DMError::DM_OK);

    ScreenId screenId = 11;
    sptr<ScreenSession> screenSession = nullptr;
    ssm_->screenSessionMap_.insert(std::make_pair(screenId, screenSession));
    std::vector<ScreenId> screenIds1;
    auto ret1 = ssm_->GetPhysicalScreenIds(screenIds1);
    EXPECT_EQ(ret, DMError::DM_OK);
}

/**
 * @tc.name: SetVirtualScreenAutoRotation01
 * @tc.desc: SetVirtualScreenAutoRotation test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetVirtualScreenAutoRotation01, Function | SmallTest | Level3)
{
    ScreenId screenId = 0;
    bool enable = true;
    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockIsSystemApp(false);
    auto ret = ssm_->SetVirtualScreenAutoRotation(screenId, enable);
    EXPECT_EQ(ret, DMError::DM_ERROR_INVALID_PERMISSION);
}

/**
 * @tc.name: SetVirtualScreenAutoRotation02
 * @tc.desc: SetVirtualScreenAutoRotation test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetVirtualScreenAutoRotation02, Function | SmallTest | Level3)
{
    ScreenId screenId = 0;
    bool enable = true;
    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockIsSystemApp(true);
    auto ret = ssm_->SetVirtualScreenAutoRotation(screenId, enable);
    EXPECT_EQ(ret, DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: SetVirtualScreenAutoRotation03
 * @tc.desc: SetVirtualScreenAutoRotation test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetVirtualScreenAutoRotation03, Function | SmallTest | Level3)
{
    ScreenId screenId = 0;
    bool enable = true;
    MockAccesstokenKit::MockIsSACalling(true);
    MockAccesstokenKit::MockIsSystemApp(true);
    auto ret = ssm_->SetVirtualScreenAutoRotation(screenId, enable);
    EXPECT_EQ(ret, DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: SetVirtualScreenCursorMode01
 * @tc.desc: SetVirtualScreenCursorMode with a screenId which does not exist
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetVirtualScreenCursorMode01, Function | SmallTest | Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId = 1888;
    auto ret = ssm_->SetVirtualScreenCursorMode(screenId, RSVirtualScreenCursorMode::HIDE);
    EXPECT_EQ(ret, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: SetVirtualScreenCursorMode02
 * @tc.desc: SetVirtualScreenCursorMode with a physical screen, only virtual screen is allowed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetVirtualScreenCursorMode02, Function | SmallTest | Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId = 0;
    auto ret = ssm_->SetVirtualScreenCursorMode(screenId, RSVirtualScreenCursorMode::FORCE_RENDER);
    EXPECT_EQ(ret, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: SetVirtualScreenCursorMode03
 * @tc.desc: SetVirtualScreenCursorMode on a virtual screen with all valid modes
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetVirtualScreenCursorMode03, Function | SmallTest | Level1)
{
    ASSERT_NE(ssm_, nullptr);
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "cursorModeValidOption";
    DMError errorCode = DMError::DM_OK;
    ScreenId screenId = ssm_->CreateVirtualScreen(virtualOption, displayManagerAgent->AsObject(), &errorCode);
    ASSERT_NE(screenId, SCREEN_ID_INVALID);

    auto ret = ssm_->SetVirtualScreenCursorMode(screenId, RSVirtualScreenCursorMode::HIDE);
    EXPECT_EQ(ret, DMError::DM_OK);

    EXPECT_EQ(DMError::DM_OK, ssm_->DestroyVirtualScreen(screenId));
}

/**
 * @tc.name: CreateScreenProperty
 * @tc.desc: CreateScreenProperty test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, CreateScreenProperty, Function | SmallTest | Level3)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId = 0;
    ScreenProperty property = ScreenProperty();
    EXPECT_EQ(DISPLAY_GROUP_ID_INVALID, property.GetDisplayGroupId());
    EXPECT_EQ(SCREEN_ID_INVALID, property.GetMainDisplayIdOfGroup());

    ssm_->CreateScreenProperty(screenId, property);
    EXPECT_EQ(DISPLAY_GROUP_ID_DEFAULT, property.GetDisplayGroupId());
    EXPECT_EQ(MAIN_SCREEN_ID_DEFAULT, property.GetMainDisplayIdOfGroup());

    property.SetDisplayGroupId(1);
    property.SetMainDisplayIdOfGroup(1);
    ssm_->CreateScreenProperty(screenId, property);
    EXPECT_EQ(1, property.GetDisplayGroupId());
    EXPECT_EQ(1, property.GetMainDisplayIdOfGroup());
}

/**
 * @tc.name: InitScreenProperty
 * @tc.desc: InitScreenProperty test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, InitScreenProperty, Function | SmallTest | Level3)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId = 0;
    ScreenProperty property = ScreenProperty();
    RSScreenModeInfo screenModeInfo = RSScreenModeInfo();
    screenModeInfo.SetScreenWidth(100);
    screenModeInfo.SetScreenHeight(200);
    RSScreenCapability screenCapability = RSScreenCapability();

    ssm_->InitScreenProperty(screenId, screenModeInfo, screenCapability, property);
    EXPECT_EQ(0, property.GetScreenAreaOffsetX());
    EXPECT_EQ(0, property.GetScreenAreaOffsetY());
    EXPECT_EQ(100, property.GetScreenAreaWidth());
    EXPECT_EQ(200, property.GetScreenAreaHeight());
}

/**
 * @tc.name: InitExtendScreenProperty
 * @tc.desc: InitExtendScreenProperty test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, InitExtendScreenProperty, Function | SmallTest | Level3)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId = 0;
    ScreenProperty property = ScreenProperty();
    property.SetBounds({{0, 0, 4000, 4000}, 0, 0});
    ScreenSceneConfig::enableConfig_["isSupportOffScreenRendering"] = true;
    ScreenSceneConfig::offScreenPPIThreshold_ = 100;
    ScreenSceneConfig::stringConfig_["externalScreenDefaultMode"] = "none";

    ssm_->Init();
    sptr<ScreenSession> screenSession = ssm_->GetScreenSessionInner(screenId, property);
    ssm_->InitExtendScreenProperty(screenId, screenSession, property);
    EXPECT_EQ(3840, screenSession->GetValidWidth());

    property.SetBounds({{0, 0, 1000, 1000}, 0, 0});
    ssm_->InitExtendScreenProperty(screenId, screenSession, property);
    EXPECT_EQ(3120, screenSession->GetValidWidth());
}

/**
 * @tc.name: GetOrCreateScreenSession
 * @tc.desc: GetOrCreateScreenSession
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetOrCreateScreenSession, Function | SmallTest | Level3)
{
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        sptr<ScreenSession> session = ssm_->GetOrCreateScreenSession(SCREENID);
        EXPECT_NE(session, nullptr);
    }
}

/**
 * @tc.name: SetScreenPrivacyWindowTagSwitch001
 * @tc.desc: SetScreenPrivacyWindowTagSwitch test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenPrivacyWindowTagSwitch001, TestSize.Level1)
{
    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockIsSystemApp(false);
    ScreenId mainScreenId = 0;
    std::vector<std::string> privacyWindowTag{"test1", "test2"};
    auto ret = ssm_->SetScreenPrivacyWindowTagSwitch(mainScreenId, privacyWindowTag, true);
    EXPECT_EQ(ret, DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: SetScreenPrivacyWindowTagSwitch002
 * @tc.desc: SetScreenPrivacyWindowTagSwitch test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenPrivacyWindowTagSwitch002, TestSize.Level1)
{
    MockAccesstokenKit::MockIsSACalling(true);
    MockAccesstokenKit::MockIsSystemApp(true);
    ScreenId mainScreenId = 0;
    ScreenId invalidScreenId = -1;
    std::vector<std::string> privacyWindowTag{"test1", "test2"};
    auto ret = ssm_->SetScreenPrivacyWindowTagSwitch(invalidScreenId, privacyWindowTag, true);
    EXPECT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    ret = ssm_->SetScreenPrivacyWindowTagSwitch(mainScreenId, privacyWindowTag, true);
    EXPECT_EQ(ret, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: UpdateSuperFoldRefreshRate
 * @tc.desc: UpdateSuperFoldRefreshRate test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, UpdateSuperFoldRefreshRate, TestSize.Level1)
{
    if (!FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        GTEST_SKIP();
    }
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    uint32_t tempRefreshRate = 60;
    sptr<ScreenSession> screenSession = nullptr;
    ssm_->UpdateSuperFoldRefreshRate(screenSession, tempRefreshRate);
    EXPECT_TRUE(g_errLog.find("screenSession is nullptr") != std::string::npos);

    ScreenId screenId = 1050;
    DMRect area{0, 0, 600, 800};
    screenSession = new (std::nothrow) ScreenSession(screenId, ScreenProperty(), 0);
    sptr<ScreenSession> fakescreenSession = nullptr;
    screenSession->SetFakeScreenSession(fakescreenSession);
    ssm_->UpdateSuperFoldRefreshRate(screenSession, tempRefreshRate);
    EXPECT_TRUE(g_errLog.find("fakeScreenSession is nullptr") != std::string::npos);
    g_errLog.clear();
}

/**
 * @tc.name: OnVerticalChangeBoundsWhenSwitchUser
 * @tc.desc: OnVerticalChangeBoundsWhenSwitchUser test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, OnVerticalChangeBoundsWhenSwitchUser, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId = 1050;
    DMRect area{0, 0, 600, 800};
    sptr<ScreenSession> screenSession = new (std::nothrow) ScreenSession(screenId, ScreenProperty(), 0);
    ASSERT_NE(screenSession, nullptr);
    ScreenProperty screenProperty = screenSession->GetScreenProperty();
    auto rotation = screenProperty.GetRotation();
    constexpr float SECONDARY_ROTATION_90 = 90.0F;
    screenProperty.SetRotation(SECONDARY_ROTATION_90);
    RRect bounds = screenProperty.GetBounds();
    ssm_->OnVerticalChangeBoundsWhenSwitchUser(screenSession, FoldDisplayMode::UNKNOWN);
    RRect afterbounds = screenProperty.GetBounds();
    EXPECT_EQ(bounds.rect_.GetHeight(), bounds.rect_.GetWidth());
}

/**
 * @tc.name: NotifyDisplayChangedByUid
 * @tc.desc: NotifyDisplayChangedByUid test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, NotifyDisplayChangedByUid, TestSize.Level1)
{
    g_errLog.clear();
    ASSERT_NE(ssm_, nullptr);
    ssm_->screenSessionMap_.clear();
    ScreenId screenId = 1050;
    sptr<ScreenSession> screenSession = new (std::nothrow) ScreenSession(screenId, ScreenProperty(), 0);
    ASSERT_NE(screenSession, nullptr);
    ssm_->screenSessionMap_[screenId] = screenSession;
    std::map<ScreenId, sptr<ScreenSession>> screenSessionMapCopy = ssm_->screenSessionMap_;
    ssm_->NotifyDisplayChangedByUid(screenSessionMapCopy, DisplayChangeEvent::DISPLAY_SIZE_CHANGED, 2002);
    ssm_->screenSessionMap_.clear();
    ssm_->screenSessionMap_[1051] = nullptr;
    std::map<ScreenId, sptr<ScreenSession>> screenSessionMapCopy1 = ssm_->screenSessionMap_;
    ssm_->NotifyDisplayChangedByUid(screenSessionMapCopy1, DisplayChangeEvent::DISPLAY_SIZE_CHANGED, 2002);
    EXPECT_TRUE(g_errLog.find("screenSession is nullptr") != std::string::npos);
}

/**
 * @tc.name: NotifyDisplayChangedByUidInner
 * @tc.desc: NotifyDisplayChangedByUidInner test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, NotifyDisplayChangedByUidInner, TestSize.Level1)
{
    g_errLog.clear();
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId = 1050;
    sptr<ScreenSession> screenSession = new (std::nothrow) ScreenSession(screenId, ScreenProperty(), 0);
    ASSERT_NE(screenSession, nullptr);
    ssm_->NotifyDisplayChangedByUidInner(screenSession->ConvertToDisplayInfo(),
        DisplayChangeEvent::DISPLAY_SIZE_CHANGED, 2002);
    EXPECT_TRUE(g_errLog.find("notify end") != std::string::npos);
}

/**
 * @tc.name: SynchronizePowerStatusPermissionDenied
 * @tc.desc: SynchronizePowerStatus test permission denied.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SynchronizePowerStatusPermissionDenied, Function | SmallTest | Level3)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockIsSystemApp(false);
    ScreenPowerState state = ScreenPowerState::POWER_ON;
    ssm_->SynchronizePowerStatus(state);
    EXPECT_TRUE(g_errLog.find("permission denied!") != std::string::npos);
}

/**
 * @tc.name: SynchronizePowerStatusNotSupport
 * @tc.desc: SynchronizePowerStatus not support state.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SynchronizePowerStatusNotSupport, Function | SmallTest | Level3)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockAccesstokenKit::MockIsSACalling(true);
    MockAccesstokenKit::MockIsSystemApp(true);
    ScreenPowerState state = ScreenPowerState::INVALID_STATE;
    ssm_->SynchronizePowerStatus(state);
    EXPECT_TRUE(g_errLog.find("not support!") != std::string::npos);
}

/**
 * @tc.name: SynchronizePowerStatusOk
 * @tc.desc: SynchronizePowerStatus test ok.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SynchronizePowerStatusOk, Function | SmallTest | Level3)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockAccesstokenKit::MockIsSACalling(true);
    MockAccesstokenKit::MockIsSystemApp(true);
    ScreenPowerState state = ScreenPowerState::POWER_ON;
#define FOLD_ABILITY_ENABLE
#define POWERMGR_DISPLAY_MANAGER_ENABLE
    ssm_->SynchronizePowerStatus(state);
#undef POWERMGR_DISPLAY_MANAGER_ENABLE
#undef FOLD_ABILITY_ENABLE
    EXPECT_TRUE(g_errLog.find("notify brightness") != std::string::npos);
}

/**
 * @tc.name: GetSuperFoldStatus
 * @tc.desc: GetSuperFoldStatus test SystemCalling false.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetSuperFoldStatus01, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockAccesstokenKit::MockIsSystemApp(false);
    MockAccesstokenKit::MockIsSACalling(false);
    SuperFoldStatus superFoldStatus = ssm_->GetSuperFoldStatus();
    EXPECT_TRUE(g_errLog.find("Permission Denied") != std::string::npos);
    EXPECT_EQ(superFoldStatus, SuperFoldStatus::UNKNOWN);
}

/**
 * @tc.name: GetSuperFoldStatus
 * @tc.desc: GetSuperFoldStatus test SystemCalling true.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetSuperFoldStatus02, TestSize.Level1)
{
    MockAccesstokenKit::MockIsSystemApp(true);
#define FOLD_ABILITY_ENABLE
    SuperFoldStatus superFoldStatus = ssm_->GetSuperFoldStatus();
    SuperFoldStatus status = SuperFoldStateManager::GetInstance().GetCurrentStatus();
#undef FOLD_ABILITY_ENABLE
    if (!FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        EXPECT_EQ(superFoldStatus, SuperFoldStatus::UNKNOWN);
    } else {
        EXPECT_EQ(superFoldStatus, status);
    }
}

/**
 * @tc.name: NotifyScreenMaskAppear
 * @tc.desc: NotifyScreenMaskAppear test SystemCalling false.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, NotifyScreenMaskAppear01, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockAccesstokenKit::MockIsSystemApp(false);
    MockAccesstokenKit::MockIsSACalling(false);
    ssm_->NotifyScreenMaskAppear();
    EXPECT_TRUE(g_errLog.find("Permission Denied") != std::string::npos);
}

/**
 * @tc.name: NotifyScreenMaskAppear
 * @tc.desc: NotifyScreenMaskAppear test SystemCalling true.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, NotifyScreenMaskAppear02, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    MockAccesstokenKit::MockIsSystemApp(true);
    ssm_->NotifyScreenMaskAppear();
    bool hasLog = g_errLog.find("not pc device") != std::string::npos ||
        g_errLog.find("screen mask appeared") != std::string::npos;
    EXPECT_TRUE(hasLog);
}

/**
 * @tc.name: TryToCancelScreenOff01
 * @tc.desc: TryToCancelScreenOff test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, TryToCancelScreenOff01, TestSize.Level1)
{
    g_errLog.clear();
    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockIsSystemApp(false);
    MockSessionPermission::MockIsStarByHdcd(false);
    ssm_->TryToCancelScreenOff();
    EXPECT_TRUE(g_errLog.find("Permission denied!") != std::string::npos);
}

/**
 * @tc.name: WaitUpdateAvailableAreaForPc01
 * @tc.desc: WaitUpdateAvailableAreaForPc test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, WaitUpdateAvailableAreaForPc01, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    bool temp = ScreenSessionManager::GetInstance().GetPcStatus();
    ScreenSessionManager::GetInstance().SetPcStatus(true);
    ScreenSessionManager::GetInstance().WaitUpdateAvailableAreaForPc();
    EXPECT_TRUE(g_errLog.find("need wait update available area") == std::string::npos);
    g_errLog.clear();
    ScreenSessionManager::GetInstance().SetPcStatus(temp);
}

/**
 * @tc.name: WaitUpdateAvailableAreaForPc02
 * @tc.desc: WaitUpdateAvailableAreaForPc test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, WaitUpdateAvailableAreaForPc02, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    bool temp = ScreenSessionManager::GetInstance().GetPcStatus();
    ScreenSessionManager::GetInstance().SetPcStatus(true);
    ScreenSessionManager::GetInstance().needWaitAvailableArea_ = true;
    ScreenSessionManager::GetInstance().WaitUpdateAvailableAreaForPc();
    EXPECT_TRUE(g_errLog.find("wait update available area timeout") != std::string::npos);
    g_errLog.clear();
    ScreenSessionManager::GetInstance().SetPcStatus(temp);
}

/**
 * @tc.name: UpdateAvailableAreaWhenDisplayAdd01
 * @tc.desc: UpdateAvailableArea WhenDisplayAdd notify all
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, UpdateAvailableAreaWhenDisplayAdd01, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    bool temp = ssm_->GetPcStatus();
    ssm_->SetPcStatus(true);
    ssm_->needWaitAvailableArea_ = true;

    ScreenId screenId = 1050;
    DMRect area{0, 0, 600, 900};
    DMRect area2{0, 0, 600, 800};
    sptr<ScreenSession> screenSession = new (std::nothrow) ScreenSession(screenId, ScreenProperty(), 0);
    ssm_->screenSessionMap_[screenId] = screenSession;
    auto screenSession1 = ssm_->GetScreenSession(screenId);
    EXPECT_EQ(screenSession1, screenSession);
    EXPECT_TRUE(screenSession->UpdateAvailableArea(area));
    ssm_->UpdateAvailableArea(screenId, area2);
    EXPECT_FALSE(ssm_->needWaitAvailableArea_);
    g_errLog.clear();
    ssm_->SetPcStatus(temp);
}

/**
 * @tc.name: UpdateAvailableAreaWhenDisplayAdd02
 * @tc.desc: UpdateAvailableArea WhenDisplayAdd not notify all
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, UpdateAvailableArea02, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    bool temp = ssm_->GetPcStatus();
    ssm_->SetPcStatus(true);
    ssm_->needWaitAvailableArea_ = false;

    ScreenId screenId = 1050;
    DMRect area{0, 0, 600, 800};
    sptr<ScreenSession> screenSession = new (std::nothrow) ScreenSession(screenId, ScreenProperty(), 0);
    ssm_->screenSessionMap_[screenId] = screenSession;
    ssm_->UpdateAvailableArea(screenId, area);
    auto screenSession1 = ssm_->GetScreenSession(screenId);
    EXPECT_EQ(screenSession1->GetAvailableArea(), area);
    EXPECT_FALSE(ssm_->needWaitAvailableArea_);
    g_errLog.clear();
    ssm_->SetPcStatus(temp);
}

/**
 * @tc.name: ConfigureDpi01
 * @tc.desc: ConfigureDpi01
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, ConfigureDpi01, Function | SmallTest | Level3)
{
    system::SetParameter("persist.sceneboard.ispcmode", "true");
    ScreenSceneConfig::intNumbersConfig_["pcModeDpi"].clear();
    ScreenSceneConfig::intNumbersConfig_["pcModeDpi"].emplace_back(EXCEPTION_DPI);
    ScreenSessionManager::GetInstance().ConfigureDpi();
    EXPECT_FALSE(ScreenSessionManager::GetInstance().densityDpi_ ==
        static_cast<float>(EXCEPTION_DPI) / BASELINE_DENSITY);

    ScreenSceneConfig::intNumbersConfig_["pcModeDpi"].clear();
    ScreenSceneConfig::intNumbersConfig_["pcModeDpi"].emplace_back(PC_MODE_DPI);
    ScreenSessionManager::GetInstance().ConfigureDpi();
    EXPECT_TRUE(ScreenSessionManager::GetInstance().densityDpi_ ==
        static_cast<float>(PC_MODE_DPI) / BASELINE_DENSITY);
    system::SetParameter("persist.sceneboard.ispcmode", "false");
}

/**
 * @tc.name: GetCancelSuspendStatus01
 * @tc.desc: GetCancelSuspendStatus01_BothFalse
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetCancelSuspendStatus01, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ssm_->sessionDisplayPowerController_->needCancelNotify_ = false;
    ssm_->sessionDisplayPowerController_->canceledSuspend_ = false;
    EXPECT_FALSE(ssm_->GetCancelSuspendStatus());
}

/**
 * @tc.name: GetCancelSuspendStatus02
 * @tc.desc: GetCancelSuspendStatus02_NeedCancelNotifyTrue
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetCancelSuspendStatus02, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ssm_->sessionDisplayPowerController_->needCancelNotify_ = true;
    ssm_->sessionDisplayPowerController_->canceledSuspend_ = false;
    EXPECT_TRUE(ssm_->GetCancelSuspendStatus());
}

/**
 * @tc.name: GetCancelSuspendStatus03
 * @tc.desc: GetCancelSuspendStatus03_CanceledSuspendTrue
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetCancelSuspendStatus03, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ssm_->sessionDisplayPowerController_->needCancelNotify_ = false;
    ssm_->sessionDisplayPowerController_->canceledSuspend_ = true;
    EXPECT_TRUE(ssm_->GetCancelSuspendStatus());
}

/**
 * @tc.name: GetCancelSuspendStatus04
 * @tc.desc: GetCancelSuspendStatus04_BothTrue
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetCancelSuspendStatus04, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ssm_->sessionDisplayPowerController_->needCancelNotify_ = true;
    ssm_->sessionDisplayPowerController_->canceledSuspend_ = true;
    EXPECT_TRUE(ssm_->GetCancelSuspendStatus());
}

/**
 * @tc.name: HasSameScreenCastInfo
 * @tc.desc: HasSameScreenCastInfo
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HasSameScreenCastInfo01, TestSize.Level1) {
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId = 1660;
    ScreenId mainScreenId = 0;
    EXPECT_FALSE(ssm_->HasSameScreenCastInfo(screenId, mainScreenId, ScreenCombination::SCREEN_MIRROR));
    ssm_->SetScreenCastInfo(screenId, mainScreenId, ScreenCombination::SCREEN_MIRROR);
    EXPECT_TRUE(ssm_->HasSameScreenCastInfo(screenId, mainScreenId, ScreenCombination::SCREEN_MIRROR));
    ssm_->RemoveScreenCastInfo(screenId);
    EXPECT_FALSE(ssm_->HasSameScreenCastInfo(screenId, mainScreenId, ScreenCombination::SCREEN_MIRROR));
}
 
/**
 * @tc.name: HasSameScreenCastInfo
 * @tc.desc: HasSameScreenCastInfo
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HasSameScreenCastInfo02, TestSize.Level1) {
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId = 1660;
    ScreenId mainScreenId1 = 0;
    ScreenId mainScreenId2 = 1;
    ssm_->SetScreenCastInfo(screenId, mainScreenId1, ScreenCombination::SCREEN_MIRROR);
    EXPECT_FALSE(ssm_->HasSameScreenCastInfo(mainScreenId1, mainScreenId2, ScreenCombination::SCREEN_MIRROR));
    EXPECT_FALSE(ssm_->HasSameScreenCastInfo(screenId, mainScreenId2, ScreenCombination::SCREEN_MIRROR));
    EXPECT_FALSE(ssm_->HasSameScreenCastInfo(screenId, mainScreenId1, ScreenCombination::SCREEN_EXPAND));
    EXPECT_TRUE(ssm_->HasSameScreenCastInfo(screenId, mainScreenId1, ScreenCombination::SCREEN_MIRROR));
    ssm_->RemoveScreenCastInfo(screenId);
}
 
/**
 * @tc.name: RemoveScreenCastInfo
 * @tc.desc: RemoveScreenCastInfo
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RemoveScreenCastInfo, TestSize.Level1) {
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId = 1660;
    ScreenId mainScreenId = 0;
    ScreenId screenIdNotExist = 1080;
    ssm_->SetScreenCastInfo(screenId, mainScreenId, ScreenCombination::SCREEN_MIRROR);
    EXPECT_TRUE(ssm_->HasSameScreenCastInfo(screenId, mainScreenId, ScreenCombination::SCREEN_MIRROR));
    ssm_->RemoveScreenCastInfo(screenIdNotExist);
    EXPECT_TRUE(ssm_->HasSameScreenCastInfo(screenId, mainScreenId, ScreenCombination::SCREEN_MIRROR));
    ssm_->RemoveScreenCastInfo(screenId);
    EXPECT_FALSE(ssm_->HasSameScreenCastInfo(screenId, mainScreenId, ScreenCombination::SCREEN_MIRROR));
}
 
/**
 * @tc.name: ChangeScreenGroup
 * @tc.desc: ChangeScreenGroup test screenCastInfo has same
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, ChangeScreenGroup, TestSize.Level1) {
    ASSERT_NE(ssm_, nullptr);
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId groupId = 1;
    ScreenId screenId = 4080;
    ScreenId mainScreenId = 0;
    sptr<ScreenSessionGroup> group =
        sptr<ScreenSessionGroup>::MakeSptr(groupId, SCREEN_ID_INVALID, "test", ScreenCombination::SCREEN_MIRROR);
    group->mirrorScreenId_ = mainScreenId;
    sptr<ScreenSession> screenSession = sptr<ScreenSession>::MakeSptr(screenId, ScreenProperty(), 0);
    ssm_->screenSessionMap_[screenId] = screenSession;
    std::vector<ScreenId> screens;
    screens.emplace_back(screenId);
    DMRect region = { 0, 0, 1, 1 };
    Point point;
    std::vector<Point> startPoints;
    startPoints.insert(startPoints.begin(), screens.size(), point);
    ssm_->ChangeScreenGroup(group, screens, startPoints, true, ScreenCombination::SCREEN_MIRROR, region);
    EXPECT_TRUE(g_errLog.find("has not same cast info") != std::string::npos);
    g_errLog.clear();
    ssm_->SetScreenCastInfo(screenId, mainScreenId, ScreenCombination::SCREEN_MIRROR);
    ssm_->ChangeScreenGroup(group, screens, startPoints, true, ScreenCombination::SCREEN_MIRROR, region);
    EXPECT_FALSE(g_errLog.find("has not same cast info") != std::string::npos);
    g_errLog.clear();
    ssm_->RemoveScreenCastInfo(screenId);
}

/**
 * @tc.name: ChangeMirrorScreenConfig
 * @tc.desc: ChangeMirrorScreenConfig
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, ChangeMirrorScreenConfig, TestSize.Level1) {
    ASSERT_NE(ssm_, nullptr);
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId groupId = 1;
    ScreenId screenId = 4080;
    ScreenId mainScreenId = 0;
    sptr<ScreenSessionGroup> group =
        sptr<ScreenSessionGroup>::MakeSptr(groupId, SCREEN_ID_INVALID, "test", ScreenCombination::SCREEN_MIRROR);
    sptr<ScreenSession> screenSession = sptr<ScreenSession>::MakeSptr(screenId, ScreenProperty(), 0);
    ssm_->screenSessionMap_[screenId] = screenSession;
    group->mirrorScreenId_ = mainScreenId;
    DMRect region = { 0, 0, 1, 1 };
    ssm_->ChangeMirrorScreenConfig(group, region, screenSession);
    EXPECT_TRUE(g_errLog.find("convert to rs id failed") != std::string::npos);
    g_errLog.clear();
    ssm_->screenIdManager_.UpdateScreenId(screenId, screenId);
    ssm_->ChangeMirrorScreenConfig(group, region, screenSession);
    EXPECT_TRUE(g_errLog.find("with region") != std::string::npos);
    g_errLog.clear();
    group = nullptr;
    ssm_->ChangeMirrorScreenConfig(group, region, screenSession);
    EXPECT_FALSE(g_errLog.find("with region") != std::string::npos);
    g_errLog.clear();
    screenSession = nullptr;
    ssm_->ChangeMirrorScreenConfig(group, region, screenSession);
    EXPECT_FALSE(g_errLog.find("with region") != std::string::npos);
    g_errLog.clear();
}

/*
 * @tc.name: RegisterSettingDuringCallStateObserver
 * @tc.desc: RegisterSettingDuringCallStateObserver
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RegisterSettingDuringCallStateObserver, Function | SmallTest | Level3)
{
    if (g_isPcDevice) {
        GTEST_SKIP();
    }
    ASSERT_NE(ssm_, nullptr);
    ssm_->RegisterSettingDuringCallStateObserver();
    if (FoldScreenStateInternel::IsDualDisplayFoldDevice() && ScreenSceneConfig::IsSupportDuringCall()) {
        ASSERT_NE(ScreenSettingHelper::duringCallStateObserver_, nullptr);
    } else {
        ASSERT_EQ(ScreenSettingHelper::duringCallStateObserver_, nullptr);
    }
}

/**
 * @tc.name: DoAodExitAndSetPowerTest
 * @tc.desc: DoAodExitAndSetPowerTest
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, DoAodExitAndSetPowerTest, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);

    ssm_->DoAodExitAndSetPower(0, ScreenPowerStatus::POWER_STATUS_ON);
    EXPECT_EQ(ssm_->GetScreenPower(0), ScreenPowerState::POWER_ON);
    usleep(100000);
    
    constexpr int maxRetry = 3;
    int retry = 0;
    bool powerState = false;
    while (!powerState && retry < maxRetry) {
        ssm_->DoAodExitAndSetPower(0, ScreenPowerStatus::POWER_STATUS_OFF);
        usleep(100000);
        powerState = ssm_->GetScreenPower(0) == ScreenPowerState::POWER_OFF;
        if (powerState)
        {
            break;
        }
        retry++;
    }
    EXPECT_TRUE(powerState);
    ssm_->DoAodExitAndSetPower(0, ScreenPowerStatus::POWER_STATUS_ON);
}

/**
 * @tc.name: AddScreenUnfreezeTask
 * @tc.desc: AddScreenUnfreezeTask test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, AddScreenUnfreezeTask, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    LOG_SetCallback(MyLogCallback);
    sptr<ScreenSession> screenSession = nullptr;
    g_errLog.clear();
    ssm_->AddScreenUnfreezeTask(screenSession, 0);
    EXPECT_TRUE(g_errLog.find("screenSession is nullptr") != std::string::npos);
    g_errLog.clear();
    ScreenId scrrenId = 111;
    screenSession = sptr<ScreenSession>::MakeSptr(scrrenId, ScreenProperty(), 0);
    ssm_->AddScreenUnfreezeTask(screenSession, 1000);
    EXPECT_TRUE(g_errLog.find("boot error and freeze screen over 5 minutes") != std::string::npos);
    g_errLog.clear();
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: CheckSetResolutionIsValid
 * @tc.desc: CheckSetResolutionIsValid test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, CheckSetResolutionIsValid, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ScreenId screenId = -1;
    ASSERT_EQ(DMError::DM_ERROR_NULLPTR, ssm_->CheckSetResolutionIsValid(screenId, 100, 100, 0.5));
    screenId = 111;
    sptr<ScreenSession> screenSession = nullptr;
    ssm_->screenSessionMap_.erase(screenId);
    ssm_->screenSessionMap_.insert(std::make_pair(screenId, screenSession));
    ASSERT_EQ(DMError::DM_ERROR_NULLPTR, ssm_->CheckSetResolutionIsValid(screenId, 100, 100, 0.5));
    screenSession = new (std::nothrow) ScreenSession(screenId, ScreenProperty(), 0);
    ssm_->screenSessionMap_.erase(screenId);
    ssm_->screenSessionMap_.insert(std::make_pair(screenId, screenSession));
    sptr<SupportedScreenModes> mode = nullptr;
    screenSession->modes_ = {mode};
    ASSERT_EQ(DMError::DM_ERROR_NULLPTR, ssm_->CheckSetResolutionIsValid(screenId, 100, 100, 0.5));
    mode = new SupportedScreenModes();
    mode->width_ = 1;
    mode->height_ = 1;
    screenSession->modes_ = {mode};
    ASSERT_EQ(DMError::DM_ERROR_INVALID_PARAM, ssm_->CheckSetResolutionIsValid(screenId, 0, 0, 10.5));
    ASSERT_EQ(DMError::DM_ERROR_INVALID_PARAM, ssm_->CheckSetResolutionIsValid(screenId, 1, 1, 10.5));
}

/**
 * @tc.name: UpdateDuringCallState
 * @tc.desc: UpdateDuringCallState
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, UpdateDuringCallState, Function | SmallTest | Level3)
{
    ASSERT_NE(ssm_, nullptr);
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ssm_->UpdateDuringCallState();
    if (FoldScreenStateInternel::IsDualDisplayFoldDevice() && ScreenSceneConfig::IsSupportDuringCall()) {
        ASSERT_EQ(ssm_->duringCallState_, 0);
    } else {
        EXPECT_TRUE(g_errLog.find("get setting during call state failed") == std::string::npos);
    }
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetDuringCallState
 * @tc.desc: SetDuringCallState
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetDuringCallState, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    bool value = false;
    ssm_->SetDuringCallState(value);
    EXPECT_TRUE(g_errLog.find("set during call state to") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetOldDisplayModeRotation
 * @tc.desc: GetOldDisplayModeRotation
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetOldDisplayModeRotation, TestSize.Level1)
{
    auto foldController = sptr<FoldScreenController>::MakeSptr(ssm_->displayInfoMutex_,
        ssm_->screenPowerTaskScheduler_);
    ASSERT_NE(foldController, nullptr);
    DisplayPhysicalResolution physicalSize_full;
    physicalSize_full.foldDisplayMode_ = FoldDisplayMode::FULL;
    physicalSize_full.physicalWidth_ = 2048;
    physicalSize_full.physicalHeight_ = 2232;
    DisplayPhysicalResolution physicalSize_main;
    physicalSize_main.foldDisplayMode_ = FoldDisplayMode::MAIN;
    physicalSize_main.physicalWidth_ = 1008;
    physicalSize_main.physicalHeight_ = 2232;
    DisplayPhysicalResolution physicalSize_global_full;
    physicalSize_global_full.foldDisplayMode_ = FoldDisplayMode::GLOBAL_FULL;
    physicalSize_global_full.physicalWidth_ = 3184;
    physicalSize_global_full.physicalHeight_ = 2232;
    ScreenSceneConfig::displayPhysicalResolution_.emplace_back(physicalSize_full);
    ScreenSceneConfig::displayPhysicalResolution_.emplace_back(physicalSize_main);
    ScreenSceneConfig::displayPhysicalResolution_.emplace_back(physicalSize_global_full);
    auto foldPolicy = foldController->GetFoldScreenPolicy(DisplayDeviceType::SECONDARY_DISPLAY_DEVICE);
    ASSERT_NE(foldPolicy, nullptr);
    foldPolicy->lastDisplayMode_ = FoldDisplayMode::MAIN;
    foldController->foldScreenPolicy_ = foldPolicy;
    ssm_->foldScreenController_ = foldController;
    std::unordered_map<FoldDisplayMode, int32_t> rotationCorrectionMap;
    rotationCorrectionMap.insert({FoldDisplayMode::GLOBAL_FULL, 3});
    ssm_->rotationCorrectionMap_ = rotationCorrectionMap;
    Rotation rotation = ssm_->GetOldDisplayModeRotation(FoldDisplayMode::MAIN, Rotation::ROTATION_0);
    EXPECT_EQ(rotation, Rotation::ROTATION_0);
    rotation = ssm_->GetOldDisplayModeRotation(FoldDisplayMode::GLOBAL_FULL, Rotation::ROTATION_0);
    if (CORRECTION_ENABLE) {
        EXPECT_EQ(rotation, Rotation::ROTATION_90);
    } else {
        EXPECT_EQ(rotation, Rotation::ROTATION_0);
    }
}
 
/**
 * @tc.name: SwapScreenWeightAndHeight
 * @tc.desc: SwapScreenWeightAndHeight
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SwapScreenWeightAndHeight, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    sptr<ScreenSession> screenSession = nullptr;
    ssm_->SwapScreenWeightAndHeight(screenSession);
    EXPECT_TRUE(g_errLog.find("screenSession is null") != std::string::npos);
    screenSession = sptr<ScreenSession>::MakeSptr();
    ScreenProperty property;
    RRect bounds;
    bounds.rect_.width_ = 100;
    bounds.rect_.height_ = 200;
    property.SetBounds(bounds);
    screenSession->SetScreenProperty(property);
    ssm_->SwapScreenWeightAndHeight(screenSession);
    auto afterBounds = screenSession->GetScreenProperty().GetBounds();
    EXPECT_EQ(afterBounds.rect_.width_, bounds.rect_.height_);
    EXPECT_EQ(afterBounds.rect_.height_, bounds.rect_.width_);
    g_errLog.clear();
}
 
/**
 * @tc.name: HandleScreenRotationAndBoundsWhenSetClient
 * @tc.desc: HandleScreenRotationAndBoundsWhenSetClient
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HandleScreenRotationAndBoundsWhenSetClient, TestSize.Level1)
{
    auto foldController = sptr<FoldScreenController>::MakeSptr(ssm_->displayInfoMutex_,
        ssm_->screenPowerTaskScheduler_);
    ASSERT_NE(foldController, nullptr);
    auto foldPolicy = foldController->GetFoldScreenPolicy(DisplayDeviceType::SINGLE_DISPLAY_DEVICE);
    ASSERT_NE(foldPolicy, nullptr);
    foldPolicy->lastDisplayMode_ = FoldDisplayMode::GLOBAL_FULL;
    foldController->foldScreenPolicy_ = foldPolicy;
    ssm_->foldScreenController_ = foldController;
    std::unordered_map<FoldDisplayMode, int32_t> rotationCorrectionMap;
    rotationCorrectionMap.insert({FoldDisplayMode::GLOBAL_FULL, 3});
    ssm_->rotationCorrectionMap_ = rotationCorrectionMap;
    ScreenId id = 123;
    sptr<ScreenSession> screenSession = sptr<ScreenSession>::MakeSptr(id, ScreenProperty(), 0);
    if (FoldScreenStateInternel::IsSecondaryDisplayFoldDevice()) {
        screenSession->SetRotation(Rotation::ROTATION_0);
        ssm_->HandleScreenRotationAndBoundsWhenSetClient(screenSession);
        EXPECT_EQ(screenSession->GetRotation(), Rotation::ROTATION_0);
        screenSession->SetRotation(Rotation::ROTATION_180);
        ssm_->HandleScreenRotationAndBoundsWhenSetClient(screenSession);
        EXPECT_EQ(screenSession->GetRotation(), Rotation::ROTATION_0);
        screenSession->SetRotation(Rotation::ROTATION_270);
        ssm_->HandleScreenRotationAndBoundsWhenSetClient(screenSession);
        EXPECT_EQ(screenSession->GetRotation(), Rotation::ROTATION_0);
    } else {
        screenSession->SetRotation(Rotation::ROTATION_270);
        ssm_->HandleScreenRotationAndBoundsWhenSetClient(screenSession);
        EXPECT_EQ(screenSession->GetRotation(), Rotation::ROTATION_270);
        screenSession->SetRotation(Rotation::ROTATION_270);
        foldPolicy->lastDisplayMode_ = FoldDisplayMode::UNKNOWN;
        ssm_->HandleScreenRotationAndBoundsWhenSetClient(screenSession);
        EXPECT_EQ(screenSession->GetRotation(), Rotation::ROTATION_270);
        screenSession->SetRotation(Rotation::ROTATION_0);
        ssm_->HandleScreenRotationAndBoundsWhenSetClient(screenSession);
        EXPECT_EQ(screenSession->GetRotation(), Rotation::ROTATION_0);
    }
}
 
/**
 * @tc.name: RemoveRotationCorrection
 * @tc.desc: RemoveRotationCorrection
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RemoveRotationCorrection, TestSize.Level1)
{
    auto afterRotation = ssm_->RemoveRotationCorrection(Rotation::ROTATION_270);
    EXPECT_EQ(afterRotation, Rotation::ROTATION_270);
}

/**
 * @tc.name: RemoveRotationCorrection
 * @tc.desc: RemoveRotationCorrection02
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RemoveRotationCorrection02, TestSize.Level1)
{
    auto afterRotation = ssm_->RemoveRotationCorrection(Rotation::ROTATION_270, FoldDisplayMode::MAIN);
    EXPECT_EQ(afterRotation, Rotation::ROTATION_270);
}

/**
 * @tc.name: GetConfigCorrectionByDisplayMode
 * @tc.desc: GetConfigCorrectionByDisplayMode
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetConfigCorrectionByDisplayMode, TestSize.Level1)
{
    ssm_->rotationCorrectionMap_.clear();
    bool correctionEnable = system::GetIntParameter<int32_t>("const.system.sensor_correction_enable", 0) == 1;
    if (correctionEnable) {
        auto rotation = ssm_->GetConfigCorrectionByDisplayMode(FoldDisplayMode::MAIN);
        EXPECT_EQ(rotation, Rotation::ROTATION_0);
        std::unordered_map<FoldDisplayMode, int32_t> rotationCorrectionMap;
        rotationCorrectionMap.insert({FoldDisplayMode::MAIN, 3});
        ssm_->rotationCorrectionMap_ = rotationCorrectionMap;
        rotation = ssm_->GetConfigCorrectionByDisplayMode(FoldDisplayMode::MAIN);
        EXPECT_EQ(rotation, Rotation::ROTATION_270);
 
    } else {
        auto rotation = ssm_->GetConfigCorrectionByDisplayMode(FoldDisplayMode::MAIN);
        EXPECT_EQ(rotation, Rotation::ROTATION_0);
    }
}
 
/**
 * @tc.name: InitRotationCorrectionMap
 * @tc.desc: rotationCorrectionMap not null
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, InitRotationCorrectionMap01, TestSize.Level1)
{
    ssm_->rotationCorrectionMap_.clear();
    std::unordered_map<FoldDisplayMode, int32_t> rotationCorrectionMap;
    rotationCorrectionMap.insert({FoldDisplayMode::MAIN, 3});
    ssm_->rotationCorrectionMap_ = rotationCorrectionMap;
    ssm_->InitRotationCorrectionMap("");
    EXPECT_TRUE(ssm_->rotationCorrectionMap_.find(FoldDisplayMode::MAIN) != ssm_->rotationCorrectionMap_.end());
    ssm_->rotationCorrectionMap_.clear();
    std::string config = "1,0;2,0;5,3;";
    ssm_->InitRotationCorrectionMap(config);
    EXPECT_EQ(ssm_->rotationCorrectionMap_[FoldDisplayMode::GLOBAL_FULL], 3);
}
 
/**
 * @tc.name: InitRotationCorrectionMap
 * @tc.desc: split failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, InitRotationCorrectionMap02, TestSize.Level1)
{
    ssm_->rotationCorrectionMap_.clear();
    ssm_->InitRotationCorrectionMap("");
    EXPECT_TRUE(ssm_->rotationCorrectionMap_.empty());
    ssm_->rotationCorrectionMap_.clear();
    std::string config = ";;";
    ssm_->InitRotationCorrectionMap(config);
    EXPECT_TRUE(ssm_->rotationCorrectionMap_.empty());
}
 
/**
 * @tc.name: InitRotationCorrectionMap
 * @tc.desc: InitRotationCorrectionMap
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, InitRotationCorrectionMap03, TestSize.Level1)
{
    ssm_->rotationCorrectionMap_.clear();
    std::string config = "1,0,1;1,0;2,0;5,3;3,a;a,a";
    ssm_->InitRotationCorrectionMap(config);
    EXPECT_EQ(ssm_->rotationCorrectionMap_[FoldDisplayMode::GLOBAL_FULL], 3);
}

/**
 * @tc.name: AddOrUpdateUserDisplayNode
 * @tc.desc: AddOrUpdateUserDisplayNode
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, AddOrUpdateUserDisplayNode, TestSize.Level1)
{
    RSDisplayNodeConfig config;
    auto node = std::make_shared<RSDisplayNode>(config);
    ASSERT_NE(ssm_, nullptr);
    ssm_->AddOrUpdateUserDisplayNode(100, 1, node);

    auto userIt = ssm_->userDisplayNodeMap_.find(100);
    ASSERT_NE(userIt, ssm_->userDisplayNodeMap_.end());
    
    auto& screenMap = userIt->second;
    auto screenIt = screenMap.find(1);
    ASSERT_NE(screenIt, screenMap.end());
    EXPECT_EQ(screenIt->second, node);
}

/**
 * @tc.name: RemoveUserDisplayNode
 * @tc.desc: RemoveUserDisplayNode
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RemoveUserDisplayNode, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    int32_t user1 = 100;
    int32_t user2 = 200;
    ScreenId screen1 = 1;
    ScreenId screen2 = 2;
    RSDisplayNodeConfig config;
    auto node1 = std::make_shared<RSDisplayNode>(config);
    auto node2 = std::make_shared<RSDisplayNode>(config);
    ssm_->userDisplayNodeMap_[user1].insert_or_assign(screen1, node1);
    ssm_->RemoveUserDisplayNode(user2, screen1);
    EXPECT_EQ(ssm_->userDisplayNodeMap_.size(), 1);
    
    ssm_->userDisplayNodeMap_[user2].insert_or_assign(screen2, node2);
    ssm_->RemoveUserDisplayNode(user2, screen1);
    EXPECT_EQ(ssm_->userDisplayNodeMap_.size(), 2);

    ssm_->userDisplayNodeMap_[user2].insert_or_assign(screen1, node2);
    ssm_->RemoveUserDisplayNode(user2, screen1);
    auto findRes = ssm_->userDisplayNodeMap_.find(user2);
    EXPECT_NE(findRes, ssm_->userDisplayNodeMap_.end());
    EXPECT_EQ(findRes->second.find(screen1), findRes->second.end());

    ssm_->RemoveUserDisplayNode(user2, screen2);
    EXPECT_EQ(ssm_->userDisplayNodeMap_.find(user2), ssm_->userDisplayNodeMap_.end());
}

/**
 * @tc.name: GetUserDisplayNodeMap
 * @tc.desc: GetUserDisplayNodeMap
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetUserDisplayNodeMap, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    int32_t user1 = 100;
    ScreenId screen1 = 1;
    RSDisplayNodeConfig config;
    auto node1 = std::make_shared<RSDisplayNode>(config);
    ssm_->userDisplayNodeMap_[user1].insert_or_assign(screen1, node1);
    auto res = ssm_->GetUserDisplayNodeMap(user1);
    auto it = res.find(screen1);
    ASSERT_NE(it, res.end());
    ASSERT_EQ(it->second, node1);
}

/**
 * @tc.name: SwitchUserDealUserDisplayNode
 * @tc.desc: SwitchUserDealUserDisplayNode
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SwitchUserDealUserDisplayNode, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    int32_t userId = 100;
    int32_t oldUserId = 0;
    ScreenId sc1 = 1;
    ScreenId sc2 = 2;
    ScreenId sc3 = 3;
    ScreenId sc4 = 4;

    auto realSession1 = sptr<ScreenSession>::MakeSptr();
    realSession1->SetScreenId(sc1);
    realSession1->SetIsRealScreen(true);
    
    auto realSession2 = sptr<ScreenSession>::MakeSptr();
    realSession2->SetScreenId(sc2);
    realSession2->SetIsRealScreen(true);
    
    auto virtualSession = sptr<ScreenSession>::MakeSptr();
    virtualSession->SetScreenId(sc3);
    virtualSession->SetIsRealScreen(false);

    ssm_->screenSessionMap_[sc1] = realSession1;
    ssm_->screenSessionMap_[sc2] = realSession2;
    ssm_->screenSessionMap_[sc3] = virtualSession;

    auto& userNodeMap = ssm_->userDisplayNodeMap_[userId];
    RSDisplayNodeConfig config;
    auto presetNode = std::make_shared<RSDisplayNode>(config);
    userNodeMap[sc1] = presetNode;
    userNodeMap[sc4] = presetNode;
    ssm_->SwitchUserDealUserDisplayNode(userId, oldUserId);

    // 验证结果
    auto& resultMap = ssm_->userDisplayNodeMap_[userId];
    EXPECT_EQ(resultMap[sc1], presetNode);
    EXPECT_NE(resultMap.find(sc2), resultMap.end());
    EXPECT_NE(resultMap[sc2], nullptr);
    EXPECT_NE(resultMap[sc2], presetNode);
    EXPECT_EQ(resultMap.find(sc4), resultMap.end());
    EXPECT_EQ(resultMap.find(sc3), resultMap.end());
}

/**
 * @tc.name: AddUserDisplayNodeOnTree
 * @tc.desc: AddUserDisplayNodeOnTree
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, AddUserDisplayNodeOnTree, TestSize.Level1)
{
    g_errLog.clear();
    int32_t userId = 100;
    ScreenId screenId1 = 1;
    ScreenId screenId2 = 2;
    RSDisplayNodeConfig config;
    auto node1 = std::make_shared<RSDisplayNode>(config);
    std::shared_ptr<RSDisplayNode> node2 = nullptr;
    ssm_->userDisplayNodeMap_[userId].insert_or_assign(screenId1, node1);
    ssm_->userDisplayNodeMap_[userId].insert_or_assign(screenId2, node2);
    ssm_->AddUserDisplayNodeOnTree(userId);
    
    EXPECT_TRUE(g_errLog.find("userId: ") != std::string::npos);
    g_errLog.clear();
}

/**
 * @tc.name: RemoveUserDisplayNodeFromTree
 * @tc.desc: RemoveUserDisplayNodeFromTree
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RemoveUserDisplayNodeFromTree, TestSize.Level1)
{
    int32_t userId = 100;
    int32_t oldUserId = 0;
    ScreenId screenId1 = 1;
    ScreenId screenId2 = 2;
    RSDisplayNodeConfig config;
    auto node1 = std::make_shared<RSDisplayNode>(config);
    std::shared_ptr<RSDisplayNode> node2 = nullptr;
    ssm_->userDisplayNodeMap_[userId].insert_or_assign(screenId1, node1);
    ssm_->userDisplayNodeMap_[userId].insert_or_assign(screenId2, node2);
    ssm_->AddUserDisplayNodeOnTree(userId);
    g_errLog.clear();
    ssm_->RemoveUserDisplayNodeFromTree(userId, oldUserId);
    EXPECT_TRUE(g_errLog.find("userId: ") != std::string::npos);
    g_errLog.clear();
}

/**
 * @tc.name: SetUserDisplayNodePositionZ
 * @tc.desc: SetUserDisplayNodePositionZ
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetUserDisplayNodePositionZ, TestSize.Level1)
{
    g_errLog.clear();
    int32_t userId = 100;
    float positionZ = 2.0f;
    ScreenId screenId1 = 1;
    ScreenId screenId2 = 2;
    RSDisplayNodeConfig config;
    auto node1 = std::make_shared<RSDisplayNode>(config);
    std::shared_ptr<RSDisplayNode> node2 = nullptr;
    ssm_->userDisplayNodeMap_[userId].insert_or_assign(screenId1, node1);
    ssm_->userDisplayNodeMap_[userId].insert_or_assign(screenId2, node2);
    ssm_->SetUserDisplayNodePositionZ(userId, positionZ);
    
    ASSERT_TRUE(g_errLog.find("positionZ:") != std::string::npos);
    g_errLog.clear();
}

/**
 * @tc.name: HandleNewUserDisplayNode
 * @tc.desc: HandleNewUserDisplayNode
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HandleNewUserDisplayNode, TestSize.Level1) {
    ASSERT_NE(ssm_, nullptr);
    int32_t oldUserId = 100;
    int32_t newUserId = 200;
    ssm_->currentUserId_ = oldUserId;
    g_errLog.clear();

    RSDisplayNodeConfig config;
    auto oldUserNode = std::make_shared<Rosen::RSDisplayNode>(config);
    auto newUserNode = std::make_shared<Rosen::RSDisplayNode>(config);

    ssm_->userDisplayNodeMap_[oldUserId][1] = oldUserNode;
    float position = 5.0f;
    oldUserNode->SetPositionZ(position);
    newUserNode->SetPositionZ(position);
    ssm_->HandleNewUserDisplayNode(newUserId, oldUserId, false);
    EXPECT_TRUE(g_errLog.find("deal with userDisplayNode") != std::string::npos);
    g_errLog.clear();
    EXPECT_TRUE(ssm_->userDisplayNodeMap_[newUserId].size() > 0);
}

/**
 * @tc.name: HandleFoldDeviceScreenConnect
 * @tc.desc: HandleFoldDeviceScreenConnect
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HandleFoldDeviceScreenConnect, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 0;
    ssm_->isCoordinationFlag_ = false;
    ScreenEvent screenEvent = ScreenEvent::CONNECTED;
    sptr<ScreenSession> session = nullptr;
    ssm_->HandleFoldDeviceScreenConnect(screenId, session, false, screenEvent);
    EXPECT_FALSE(g_errLog.find("event: connect") != std::string::npos);
    g_errLog.clear();

    session = sptr<ScreenSession>::MakeSptr();
    ssm_->clientProxy_ = nullptr;
    ssm_->HandleFoldDeviceScreenConnect(screenId, session, false, screenEvent);
    EXPECT_FALSE(g_errLog.find("event: connect") != std::string::npos);
    g_errLog.clear();
 
    ssm_->clientProxy_ = sptr<ScreenSessionManagerClientTest>::MakeSptr();
    ssm_->HandleFoldDeviceScreenConnect(screenId, session, false, screenEvent);
    EXPECT_TRUE(g_errLog.find("event: connect") != std::string::npos);
    g_errLog.clear();
 
    screenId = 1;
    ssm_->HandleFoldDeviceScreenConnect(screenId, session, true, screenEvent);
    EXPECT_FALSE(g_errLog.find("event: connect") != std::string::npos);
    g_errLog.clear();
 
    screenId = SCREEN_ID_MAIN;
    ssm_->HandleFoldDeviceScreenConnect(screenId, session, true, screenEvent);
    EXPECT_FALSE(g_errLog.find("event: connect") != std::string::npos);
    g_errLog.clear();
    
    ssm_->isCoordinationFlag_ = true;
    ssm_->HandleFoldDeviceScreenConnect(screenId, session, true, screenEvent);
    EXPECT_TRUE(g_errLog.find("event: connect") != std::string::npos);
    g_errLog.clear();
}

/**
 * @tc.name: FirstSCBConnect
 * @tc.desc: FirstSCBConnect
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, FirstSCBConnect, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ssm_->SetFirstSCBConnect(true);
    EXPECT_TRUE(ssm_->IsFirstSCBConnect());
    ssm_->SetFirstSCBConnect(false);
    EXPECT_FALSE(ssm_->IsFirstSCBConnect());
}

/**
 * @tc.name: HandleResolutionEffectChangeWhenRotate
 * @tc.desc: HandleResolutionEffectChangeWhenRotate
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HandleResolutionEffectChangeWhenRotate, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE || !FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        GTEST_SKIP();
    }
    LOG_SetCallback(MyLogCallback);
    g_errLog.clear();

    sptr<ScreenSession> screenSession = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession);
    screenSession->SetIsCurrentInUse(true);
    screenSession->SetScreenType(ScreenType::REAL);
    screenSession->isInternal_ = true;

    ssm_->HandleResolutionEffectChangeWhenRotate(ScreenPropertyChangeType::ROTATION_END, 0, 0);
    EXPECT_TRUE(g_errLog.find("Internal Session null") != std::string::npos);
    g_errLog.clear();

    ssm_->screenSessionMap_[51] = screenSession;
    // The screenId must match the internal session (51) added above, otherwise the handler
    // bails out at the "external screen not support" check before reaching the recovery
    // branch and no "recovery" log is ever printed.
    ssm_->HandleResolutionEffectChangeWhenRotate(ScreenPropertyChangeType::ROTATION_BEGIN, 0, 51);
    EXPECT_TRUE(g_errLog.find("recovery") != std::string::npos);
    g_errLog.clear();

    ssm_->HandleResolutionEffectChangeWhenRotate(ScreenPropertyChangeType::ROTATION_END, 90, 0);
    EXPECT_TRUE(g_errLog.find("start") != std::string::npos);
    g_errLog.clear();
    ssm_->screenSessionMap_.erase(51);
}

/**
 * @tc.name: CalculateTargetResolution
 * @tc.desc: CalculateTargetResolution
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, CalculateTargetResolution1, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);

    sptr<ScreenSession> screenSession1 = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession1);
    screenSession1->property_.SetScreenRealWidth(3120);
    screenSession1->property_.SetScreenRealHeight(2080);
    screenSession1->property_.UpdateScreenRotation(Rotation::ROTATION_0);
    sptr<ScreenSession> screenSession2 = new ScreenSession(52, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession2);
    screenSession2->property_.SetScreenRealWidth(1920);
    screenSession2->property_.SetScreenRealHeight(0);
    uint32_t width = 0;
    uint32_t height = 0;

    ssm_->CalculateTargetResolution(screenSession1, screenSession2, false, width, height);
    EXPECT_EQ(width, 0);
    EXPECT_EQ(height, 0);

    screenSession2->property_.SetScreenRealHeight(1080);
    // Pure calculation: the toggle is off, so no effect is needed and the state is not touched.
    EXPECT_FALSE(ssm_->CalculateTargetResolution(screenSession1, screenSession2, false, width, height));
    EXPECT_EQ(width, 3120);
    EXPECT_EQ(height, 2080);

    EXPECT_TRUE(ssm_->CalculateTargetResolution(screenSession1, screenSession2, true, width, height));
    EXPECT_EQ(width, 3120);
    EXPECT_EQ(height, 1755);

    screenSession2->property_.SetScreenRealWidth(1280);
    screenSession2->property_.SetScreenRealHeight(1024);
    ssm_->CalculateTargetResolution(screenSession1, screenSession2, true, width, height);
    EXPECT_EQ(width, 2600);
    EXPECT_EQ(height, 2080);

    screenSession1->property_.SetScreenRealWidth(2080);
    screenSession1->property_.SetScreenRealHeight(3120);
    screenSession1->property_.UpdateScreenRotation(Rotation::ROTATION_90);
    ssm_->CalculateTargetResolution(screenSession1, screenSession2, true, width, height);
    EXPECT_EQ(width, 2080);
    EXPECT_EQ(height, 2600);
}

/**
 * @tc.name: HandleResolutionEffectChange
 * @tc.desc: HandleResolutionEffectChange
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HandleResolutionEffectChange, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE) {
        GTEST_SKIP();
    }
    sptr<ScreenSession> screenSession1 = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession1);
    screenSession1->SetIsCurrentInUse(true);
    screenSession1->SetScreenType(ScreenType::REAL);
    screenSession1->isInternal_ = true;

    sptr<ScreenSession> screenSession2 = new ScreenSession(52, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession2);
    screenSession2->SetIsCurrentInUse(true);
    screenSession2->SetScreenType(ScreenType::REAL);
    screenSession2->isInternal_ = false;
    auto ret = ssm_->HandleResolutionEffectChange();
    EXPECT_FALSE(ret);

    ssm_->screenSessionMap_[51] = screenSession1;
    ssm_->screenSessionMap_[52] = screenSession2;
    sptr<ScreenSession> externalSession = nullptr;
    sptr<ScreenSession> internalSession = nullptr;
    ssm_->GetInternalAndExternalSession(internalSession, externalSession);
    EXPECT_EQ(internalSession, screenSession1);
    EXPECT_EQ(externalSession, screenSession2);

    screenSession2->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);
    ret = ssm_->HandleResolutionEffectChange();
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        EXPECT_FALSE(ret);
        screenSession1->property_.UpdateScreenRotation(Rotation::ROTATION_90);
        ret = ssm_->HandleResolutionEffectChange();
        EXPECT_EQ(!ret, ssm_->GetSuperFoldStatus() != SuperFoldStatus::EXPANDED);
    } else if (!IS_SUPPORT_PC_MODE) {
        bool effectFlag = false;
        ScreenSettingHelper::GetResolutionEffect(effectFlag, externalSession->GetSerialNumber());
        EXPECT_EQ(ret, effectFlag);
    }

    ssm_->screenSessionMap_.erase(51);
    ssm_->screenSessionMap_.erase(52);
}

/**
 * @tc.name: HandleResolutionEffectChange002
 * @tc.desc: HandleResolutionEffectChange002
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HandleResolutionEffectChange002, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE || !IS_SUPPORT_PC_MODE) {
        GTEST_SKIP();
    }
    sptr<ScreenSession> screenSession1 = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession1);
    screenSession1->SetIsCurrentInUse(true);
    screenSession1->SetScreenType(ScreenType::REAL);
    screenSession1->isInternal_ = true;

    sptr<ScreenSession> screenSession2 = new ScreenSession(52, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession2);
    screenSession2->SetIsCurrentInUse(true);
    screenSession2->SetScreenType(ScreenType::REAL);
    screenSession2->isInternal_ = false;
    ssm_->screenSessionMap_[51] = screenSession1;
    ssm_->screenSessionMap_[52] = screenSession2;
    screenSession2->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);
    bool ret = ssm_->HandleResolutionEffectChange();
    bool osSwitchPadRecovery = !g_isPcDevice && IS_OS_SWITCH_PAD_NEED_RECOVER;
    if (IS_SUPPORT_PC_MODE) {
        EXPECT_EQ(ret, !osSwitchPadRecovery);
    }
    ssm_->screenSessionMap_.erase(51);
    ssm_->screenSessionMap_.erase(52);
}
/**
 * @tc.name: SetResolutionEffect
 * @tc.desc: SetResolutionEffect
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetResolutionEffect, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE) {
        GTEST_SKIP();
    }
    sptr<ScreenSession> screenSession1 = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession1);
    screenSession1->SetIsCurrentInUse(true);
    screenSession1->SetScreenType(ScreenType::REAL);
    screenSession1->isInternal_ = true;

    sptr<ScreenSession> screenSession2 = new ScreenSession(52, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession2);
    screenSession2->SetIsCurrentInUse(true);
    screenSession2->SetScreenType(ScreenType::REAL);
    screenSession2->isInternal_ = false;

    ssm_->screenSessionMap_[51] = screenSession1;
    ssm_->screenSessionMap_[52] = screenSession2;
    sptr<ScreenSession> externalSession = nullptr;
    sptr<ScreenSession> internalSession = nullptr;
    ssm_->GetInternalAndExternalSession(internalSession, externalSession);
    EXPECT_EQ(internalSession, screenSession1);
    EXPECT_EQ(externalSession, screenSession2);

    auto ret = ssm_->SetResolutionEffect(51, 3120, 2080, true);
    EXPECT_FALSE(ret);

    ret = ssm_->SetResolutionEffect(52, 3120, 2080, true);
    EXPECT_FALSE(ret);

    screenSession2->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);
    ret = ssm_->SetResolutionEffect(51, 3120, 2080, true);
    EXPECT_TRUE(ret);
    ssm_->MarkResolutionEffectIdle();
    ssm_->screenSessionMap_.erase(51);
    ssm_->screenSessionMap_.erase(52);
}

namespace {
// Screen ids and internal-screen dims shared by the resolution-effect cast tests.
// The internal screen is a 3:2 panel (3120x2080); ids are arbitrary test-local values.
constexpr ScreenId CAST_EFFECT_INTERNAL_ID = 51;
constexpr ScreenId CAST_EFFECT_PHYSICAL_ID = 52;
constexpr ScreenId CAST_EFFECT_CAST_ID = 53;
constexpr ScreenId CAST_EFFECT_GROUP_ID = 60;
constexpr uint32_t CAST_EFFECT_REAL_WIDTH = 3120;
constexpr uint32_t CAST_EFFECT_REAL_HEIGHT = 2080;

// Shared three-screen fixture for the resolution-effect cast tests: internal screen 51
// (REAL, in use, 3120x2080 real/area dims), optional physical screen 52 (REAL, in use,
// given per-screen combination) and cast virtual screen 53 (VIRTUAL_MIRROR, given flag).
// Group 60 membership and the per-screen specifics (serial number, region, rotation)
// stay with each test.
struct CastEffectScreens {
    sptr<ScreenSession> internalSession;
    sptr<ScreenSession> physicalSession;
    sptr<ScreenSession> castSession;
    sptr<ScreenSessionGroup> castGroup;
    Point point = { 0, 0 };
    bool isPcNow = false;
};

void InitCastEffectScreens(sptr<ScreenSessionManager>& ssm, CastEffectScreens& screens,
    bool withPhysical, ScreenCombination physicalCombination, VirtualScreenFlag castFlag)
{
    screens.isPcNow = ssm->GetPcStatus();
    ssm->SetPcStatus(true);
    screens.internalSession = new ScreenSession(CAST_EFFECT_INTERNAL_ID, ScreenProperty(), 0);
    screens.internalSession->SetIsCurrentInUse(true);
    screens.internalSession->SetScreenType(ScreenType::REAL);
    screens.internalSession->isInternal_ = true;
    screens.internalSession->SetRealWidth(CAST_EFFECT_REAL_WIDTH);
    screens.internalSession->SetRealHeight(CAST_EFFECT_REAL_HEIGHT);
    screens.internalSession->SetScreenAreaWidth(CAST_EFFECT_REAL_WIDTH);
    screens.internalSession->SetScreenAreaHeight(CAST_EFFECT_REAL_HEIGHT);
    if (withPhysical) {
        screens.physicalSession = new ScreenSession(CAST_EFFECT_PHYSICAL_ID, ScreenProperty(), 0);
        screens.physicalSession->SetIsCurrentInUse(true);
        screens.physicalSession->SetScreenType(ScreenType::REAL);
        screens.physicalSession->isInternal_ = false;
        screens.physicalSession->SetScreenCombination(physicalCombination);
        ssm->screenSessionMap_[CAST_EFFECT_PHYSICAL_ID] = screens.physicalSession;
    }
    screens.castSession = new ScreenSession(CAST_EFFECT_CAST_ID, ScreenProperty(), 0);
    screens.castSession->SetScreenType(ScreenType::VIRTUAL);
    screens.castSession->SetVirtualScreenFlag(castFlag);
    screens.castSession->SetMirrorScreenType(MirrorScreenType::VIRTUAL_MIRROR);
    ssm->screenSessionMap_[CAST_EFFECT_INTERNAL_ID] = screens.internalSession;
    ssm->screenSessionMap_[CAST_EFFECT_CAST_ID] = screens.castSession;
}

// Creates a screen group with the given combination and adds the cast screen to it
// as the only child.
void AddCastGroup(sptr<ScreenSessionManager>& ssm, CastEffectScreens& screens,
    ScreenCombination combination)
{
    screens.castGroup = new ScreenSessionGroup(CAST_EFFECT_GROUP_ID, SCREEN_ID_INVALID,
        "castGroup", combination);
    screens.castGroup->screenSessionMap_.insert(std::make_pair(CAST_EFFECT_CAST_ID,
        std::make_pair(screens.castSession, screens.point)));
    screens.castSession->groupSmsId_ = CAST_EFFECT_GROUP_ID;
    ssm->smsScreenGroupMap_[CAST_EFFECT_GROUP_ID] = screens.castGroup;
}

void ClearCastEffectScreens(sptr<ScreenSessionManager>& ssm, CastEffectScreens& screens)
{
    if (screens.castGroup != nullptr) {
        ssm->smsScreenGroupMap_.erase(CAST_EFFECT_GROUP_ID);
    }
    ssm->screenSessionMap_.erase(CAST_EFFECT_INTERNAL_ID);
    ssm->screenSessionMap_.erase(CAST_EFFECT_PHYSICAL_ID);
    ssm->screenSessionMap_.erase(CAST_EFFECT_CAST_ID);
    ssm->SetPcStatus(screens.isPcNow);
}
}

/**
 * @tc.name: SetResolutionEffectForCastVirtualScreen
 * @tc.desc: Set resolution effect for a wireless mirror screen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetResolutionEffectForCastVirtualScreen, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE) {
        GTEST_SKIP();
    }
    CastEffectScreens screens;
    InitCastEffectScreens(ssm_, screens, true, ScreenCombination::SCREEN_EXTEND,
        VirtualScreenFlag::CAST);
    AddCastGroup(ssm_, screens, ScreenCombination::SCREEN_MIRROR);
    screens.castSession->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);
    auto& internalSession = screens.internalSession;
    auto& castSession = screens.castSession;

    EXPECT_TRUE(ssm_->SetResolutionEffect(51, 3120, 1755, true));
    EXPECT_EQ(internalSession->GetScreenProperty().GetScreenAreaWidth(), 3120u);
    EXPECT_EQ(internalSession->GetScreenProperty().GetScreenAreaHeight(), 1755u);
    EXPECT_EQ(castSession->GetMirrorScreenRegion().second.posX_, 0);
    EXPECT_EQ(castSession->GetMirrorScreenRegion().second.posY_, 162);
    EXPECT_EQ(castSession->GetMirrorScreenRegion().second.width_, 3120u);
    EXPECT_EQ(castSession->GetMirrorScreenRegion().second.height_, 1755u);
    // The effect is keyed on the cast screen that mirrors the internal screen.
    EXPECT_TRUE(ssm_->IsResolutionEffectActive());
    EXPECT_EQ(ssm_->GetResolutionEffectOwner(), 53u);

    EXPECT_TRUE(ssm_->RecoveryResolutionEffect());
    EXPECT_EQ(internalSession->GetScreenProperty().GetScreenAreaWidth(), 3120u);
    EXPECT_EQ(internalSession->GetScreenProperty().GetScreenAreaHeight(), 2080u);
    EXPECT_EQ(castSession->GetMirrorScreenRegion().second.width_, 0u);
    EXPECT_EQ(castSession->GetMirrorScreenRegion().second.height_, 0u);
    EXPECT_FALSE(ssm_->IsResolutionEffectActive());
    EXPECT_EQ(ssm_->GetResolutionEffectOwner(), SCREEN_ID_INVALID);
    ClearCastEffectScreens(ssm_, screens);
}

/**
 * @tc.name: SetResolutionEffectForCastScreenInExtendGroup
 * @tc.desc: Cast screen in extend group should not be treated as mirror external screen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetResolutionEffectForCastScreenInExtendGroup, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE) {
        GTEST_SKIP();
    }
    bool isPcNow = ssm_->GetPcStatus();
    ssm_->SetPcStatus(true);
    sptr<ScreenSession> internalSession = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(internalSession, nullptr);
    internalSession->SetIsCurrentInUse(true);
    internalSession->SetScreenType(ScreenType::REAL);
    internalSession->isInternal_ = true;
    internalSession->SetRealWidth(3120);
    internalSession->SetRealHeight(2080);
    internalSession->SetScreenAreaWidth(3120);
    internalSession->SetScreenAreaHeight(2080);

    sptr<ScreenSession> physicalSession = new ScreenSession(52, ScreenProperty(), 0);
    ASSERT_NE(physicalSession, nullptr);
    physicalSession->SetIsCurrentInUse(true);
    physicalSession->SetScreenType(ScreenType::REAL);
    physicalSession->SetScreenCombination(ScreenCombination::SCREEN_EXTEND);
    physicalSession->isInternal_ = false;

    // Cast virtual screen switched to an extend group; its group combination rules it
    // out as a mirror target even though the per-screen combination keeps the stale
    // SCREEN_MIRROR value.
    sptr<ScreenSession> castSession = new ScreenSession(53, ScreenProperty(), 0);
    ASSERT_NE(castSession, nullptr);
    castSession->SetScreenType(ScreenType::VIRTUAL);
    castSession->SetVirtualScreenFlag(VirtualScreenFlag::CAST);
    castSession->SetMirrorScreenType(MirrorScreenType::VIRTUAL_MIRROR);
    castSession->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);
    sptr<ScreenSessionGroup> extendGroup =
        new ScreenSessionGroup(60, SCREEN_ID_INVALID, "extendGroup", ScreenCombination::SCREEN_EXTEND);
    ASSERT_NE(extendGroup, nullptr);
    Point point = { 0, 0 };
    extendGroup->screenSessionMap_.insert(std::make_pair(53, std::make_pair(castSession, point)));
    castSession->groupSmsId_ = 60;

    ssm_->screenSessionMap_[51] = internalSession;
    ssm_->screenSessionMap_[52] = physicalSession;
    ssm_->screenSessionMap_[53] = castSession;
    ssm_->smsScreenGroupMap_[60] = extendGroup;

    // Rejected before any state transition: the state stays idle.
    EXPECT_FALSE(ssm_->SetResolutionEffect(51, 3120, 1755, true));
    EXPECT_EQ(internalSession->GetScreenProperty().GetScreenAreaWidth(), 3120u);
    EXPECT_EQ(internalSession->GetScreenProperty().GetScreenAreaHeight(), 2080u);
    EXPECT_FALSE(ssm_->IsResolutionEffectActive());
    EXPECT_EQ(ssm_->GetResolutionEffectOwner(), SCREEN_ID_INVALID);

    ssm_->screenSessionMap_.erase(51);
    ssm_->screenSessionMap_.erase(52);
    ssm_->screenSessionMap_.erase(53);
    ssm_->smsScreenGroupMap_.erase(60);
    ssm_->SetPcStatus(isPcNow);
}

/**
 * @tc.name: SetResolutionEffectPreferPhysicalMirrorOverCast
 * @tc.desc: An active physical mirror takes priority over the cast virtual fallback: the
 *           effect is keyed on the physical external screen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetResolutionEffectPreferPhysicalMirrorOverCast, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE) {
        GTEST_SKIP();
    }
    bool isPcNow = ssm_->GetPcStatus();
    ssm_->SetPcStatus(true);
    sptr<ScreenSession> internalSession = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(internalSession, nullptr);
    internalSession->SetIsCurrentInUse(true);
    internalSession->SetScreenType(ScreenType::REAL);
    internalSession->isInternal_ = true;
    internalSession->SetRealWidth(3120);
    internalSession->SetRealHeight(2080);

    // Physical external mirroring: per-screen combination only, no group membership, matching
    // the physical mirror paths that never touch group state.
    sptr<ScreenSession> physicalSession = new ScreenSession(52, ScreenProperty(), 0);
    ASSERT_NE(physicalSession, nullptr);
    physicalSession->SetIsCurrentInUse(true);
    physicalSession->SetScreenType(ScreenType::REAL);
    physicalSession->isInternal_ = false;
    physicalSession->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);

    // A cast virtual screen is also actively mirroring in its own group.
    sptr<ScreenSession> castSession = new ScreenSession(53, ScreenProperty(), 0);
    ASSERT_NE(castSession, nullptr);
    castSession->SetScreenType(ScreenType::VIRTUAL);
    castSession->SetVirtualScreenFlag(VirtualScreenFlag::CAST);
    castSession->SetMirrorScreenType(MirrorScreenType::VIRTUAL_MIRROR);
    sptr<ScreenSessionGroup> castGroup =
        new ScreenSessionGroup(60, SCREEN_ID_INVALID, "castGroup", ScreenCombination::SCREEN_MIRROR);
    ASSERT_NE(castGroup, nullptr);
    Point point = { 0, 0 };
    castGroup->screenSessionMap_.insert(std::make_pair(53, std::make_pair(castSession, point)));
    castSession->groupSmsId_ = 60;

    ssm_->screenSessionMap_[51] = internalSession;
    ssm_->screenSessionMap_[52] = physicalSession;
    ssm_->screenSessionMap_[53] = castSession;
    ssm_->smsScreenGroupMap_[60] = castGroup;

    EXPECT_TRUE(ssm_->SetResolutionEffect(51, 3120, 1755, true));
    // The physical mirror owns the effect; the cast fallback is not picked while it is active.
    EXPECT_TRUE(ssm_->IsResolutionEffectActive());
    EXPECT_EQ(ssm_->GetResolutionEffectOwner(), 52u);
    EXPECT_EQ(physicalSession->GetMirrorScreenRegion().second.posY_, 162);
    EXPECT_EQ(physicalSession->GetMirrorScreenRegion().second.width_, 3120u);
    EXPECT_EQ(physicalSession->GetMirrorScreenRegion().second.height_, 1755u);
    EXPECT_EQ(internalSession->GetScreenProperty().GetScreenAreaHeight(), 1755u);

    ssm_->MarkResolutionEffectIdle();
    ssm_->screenSessionMap_.erase(51);
    ssm_->screenSessionMap_.erase(52);
    ssm_->screenSessionMap_.erase(53);
    ssm_->smsScreenGroupMap_.erase(60);
    ssm_->SetPcStatus(isPcNow);
}

/**
 * @tc.name: SetResolutionEffectWithEffectNotNeeded
 * @tc.desc: A no-op apply (ratios already match) resets any previous crop and returns the
 *           effect state to idle
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetResolutionEffectWithEffectNotNeeded, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE) {
        GTEST_SKIP();
    }
    bool isPcNow = ssm_->GetPcStatus();
    ssm_->SetPcStatus(true);
    sptr<ScreenSession> internalSession = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(internalSession, nullptr);
    internalSession->SetIsCurrentInUse(true);
    internalSession->SetScreenType(ScreenType::REAL);
    internalSession->isInternal_ = true;
    internalSession->SetRealWidth(3120);
    internalSession->SetRealHeight(2080);

    sptr<ScreenSession> castSession = new ScreenSession(53, ScreenProperty(), 0);
    ASSERT_NE(castSession, nullptr);
    castSession->SetScreenType(ScreenType::VIRTUAL);
    castSession->SetVirtualScreenFlag(VirtualScreenFlag::CAST);
    castSession->SetMirrorScreenType(MirrorScreenType::VIRTUAL_MIRROR);
    sptr<ScreenSessionGroup> castGroup =
        new ScreenSessionGroup(60, SCREEN_ID_INVALID, "castGroup", ScreenCombination::SCREEN_MIRROR);
    ASSERT_NE(castGroup, nullptr);
    Point point = { 0, 0 };
    castGroup->screenSessionMap_.insert(std::make_pair(53, std::make_pair(castSession, point)));
    castSession->groupSmsId_ = 60;

    ssm_->screenSessionMap_[51] = internalSession;
    ssm_->screenSessionMap_[53] = castSession;
    ssm_->smsScreenGroupMap_[60] = castGroup;

    // Crop first: the effect is active with a cropped area.
    EXPECT_TRUE(ssm_->SetResolutionEffect(51, 3120, 1755, true));
    EXPECT_TRUE(ssm_->IsResolutionEffectActive());
    EXPECT_EQ(ssm_->GetResolutionEffectOwner(), 53u);

    // Then a no-op apply with the full resolution: accepted, crop reset, state back to idle.
    EXPECT_TRUE(ssm_->SetResolutionEffect(51, 3120, 2080, false));
    EXPECT_FALSE(ssm_->IsResolutionEffectActive());
    EXPECT_EQ(ssm_->GetResolutionEffectOwner(), SCREEN_ID_INVALID);
    EXPECT_EQ(internalSession->GetScreenProperty().GetScreenAreaWidth(), 3120u);
    EXPECT_EQ(internalSession->GetScreenProperty().GetScreenAreaHeight(), 2080u);
    EXPECT_EQ(castSession->GetMirrorScreenRegion().second.width_, 0u);
    EXPECT_EQ(castSession->GetMirrorScreenRegion().second.height_, 0u);

    ssm_->screenSessionMap_.erase(51);
    ssm_->screenSessionMap_.erase(53);
    ssm_->smsScreenGroupMap_.erase(60);
    ssm_->SetPcStatus(isPcNow);
}

/**
 * @tc.name: SetResolutionEffectForCastScreenWithoutGroup
 * @tc.desc: Unmarked virtual screen (flag DEFAULT, as created by the PC-to-pad wireless
 *           mirror channel) mirrored through the multi-screen mode-change path (fresh
 *           per-screen combination, never grouped): identified by the active mirror state
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetResolutionEffectForCastScreenWithoutGroup, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE) {
        GTEST_SKIP();
    }
    bool isPcNow = ssm_->GetPcStatus();
    ssm_->SetPcStatus(true);
    sptr<ScreenSession> internalSession = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(internalSession, nullptr);
    internalSession->SetIsCurrentInUse(true);
    internalSession->SetScreenType(ScreenType::REAL);
    internalSession->isInternal_ = true;
    internalSession->SetRealWidth(3120);
    internalSession->SetRealHeight(2080);

    // Wireless mirror channel that marks nothing on the virtual screen (flag DEFAULT,
    // type UNKNOWN), mirrors via SetMultiScreenMode -> CreateMirrorSession (per-screen
    // combination SCREEN_MIRROR, no group) and identifies itself only by the serial
    // number the effect toggle is keyed on.
    sptr<ScreenSession> castSession = new ScreenSession(53, ScreenProperty(), 0);
    ASSERT_NE(castSession, nullptr);
    castSession->SetScreenType(ScreenType::VIRTUAL);
    castSession->SetVirtualScreenFlag(VirtualScreenFlag::DEFAULT);
    castSession->SetMirrorScreenType(MirrorScreenType::VIRTUAL_MIRROR);
    castSession->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);
    castSession->SetSerialNumber("pad-serial");

    ssm_->screenSessionMap_[51] = internalSession;
    ssm_->screenSessionMap_[53] = castSession;

    // No group: the fresh per-screen combination must be accepted as a mirror target.
    EXPECT_TRUE(ssm_->SetResolutionEffect(51, 3120, 1755, true));
    EXPECT_TRUE(ssm_->IsResolutionEffectActive());
    EXPECT_EQ(ssm_->GetResolutionEffectOwner(), 53u);
    EXPECT_EQ(internalSession->GetScreenProperty().GetScreenAreaHeight(), 1755u);
    EXPECT_EQ(castSession->GetMirrorScreenRegion().second.posY_, 162);

    // Extend through the same path (CreateExtendSession): combination goes EXTEND, still
    // ungrouped -> no longer a mirror target, apply rejected before any state transition.
    ssm_->MarkResolutionEffectIdle();
    castSession->SetScreenCombination(ScreenCombination::SCREEN_EXTEND);
    EXPECT_FALSE(ssm_->SetResolutionEffect(51, 3120, 1755, true));
    EXPECT_FALSE(ssm_->IsResolutionEffectActive());
    EXPECT_EQ(ssm_->GetResolutionEffectOwner(), SCREEN_ID_INVALID);

    // Unmarked mirror target WITHOUT a serial (e.g. a recording mirror screen with a
    // custom region) must stay invisible to the cast lookup: neither the mirror-switch
    // region handling nor the effect may pick it.
    ssm_->screenSessionMap_.erase(53);
    castSession->SetSerialNumber("");
    castSession->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);
    sptr<ScreenSession> foundSession = nullptr;
    ssm_->GetCastVirtualMirrorSession(foundSession);
    EXPECT_EQ(foundSession, nullptr);

    ssm_->screenSessionMap_.erase(51);
    ssm_->SetPcStatus(isPcNow);
}

/**
 * @tc.name: RecoveryResolutionEffectOnOwnerExit
 * @tc.desc: Recover only when the external screen owning the effect exits; a cast screen
 *           exiting while the effect belongs to a physical mirror must keep it
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RecoveryResolutionEffectOnOwnerExit, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE) {
        GTEST_SKIP();
    }
    // Physical external mirroring the internal screen. The physical mirror paths
    // (PhysicalScreenMirrorSwitch / multi-screen mode change) only keep the per-screen
    // combination and never touch group state, so no group membership is set up here.
    CastEffectScreens screens;
    InitCastEffectScreens(ssm_, screens, true, ScreenCombination::SCREEN_MIRROR,
        VirtualScreenFlag::CAST);
    auto& internalSession = screens.internalSession;
    auto& castSession = screens.castSession;
    // HandleCastVirtualScreenMirrorRegion refuses to touch the cast region while a super fold
    // device is vertical (the fold state manager owns the region then), so keep the internal
    // screen landscape for the region-clearing assertions below, same as the
    // HandleCastVirtualScreenMirrorRegion test does.
    internalSession->SetRotation(Rotation::ROTATION_270);
    internalSession->SetScreenAreaHeight(1755);
    DMRect mockRegion = { 0, 162, 3120, 1755 };
    castSession->SetMirrorScreenRegion(castSession->GetScreenId(), mockRegion);

    // Effect keyed on the physical mirror; the cast screen exiting must keep it.
    ssm_->MarkResolutionEffectApplied(52);
    ssm_->RecoveryResolutionEffectOnOwnerExit({ 53 });
    EXPECT_TRUE(ssm_->IsResolutionEffectActive());
    EXPECT_EQ(internalSession->GetScreenProperty().GetScreenAreaHeight(), 1755u);
    EXPECT_EQ(castSession->GetMirrorScreenRegion().second.width_, 3120u);

    // The physical mirror owning the effect exits; now the effect must be recovered.
    ssm_->RecoveryResolutionEffectOnOwnerExit({ 52 });
    EXPECT_FALSE(ssm_->IsResolutionEffectActive());
    EXPECT_EQ(ssm_->GetResolutionEffectOwner(), SCREEN_ID_INVALID);
    EXPECT_EQ(internalSession->GetScreenProperty().GetScreenAreaWidth(), 3120u);
    EXPECT_EQ(internalSession->GetScreenProperty().GetScreenAreaHeight(), 2080u);
    EXPECT_EQ(castSession->GetMirrorScreenRegion().second.width_, 0u);
    EXPECT_EQ(castSession->GetMirrorScreenRegion().second.height_, 0u);

    // Effect keyed on the cast screen; that screen exiting recovers as well.
    internalSession->SetScreenAreaHeight(1755);
    ssm_->MarkResolutionEffectApplied(53);
    ssm_->RecoveryResolutionEffectOnOwnerExit({ 53 });
    EXPECT_FALSE(ssm_->IsResolutionEffectActive());
    EXPECT_EQ(internalSession->GetScreenProperty().GetScreenAreaHeight(), 2080u);

    ssm_->MarkResolutionEffectIdle();
    ClearCastEffectScreens(ssm_, screens);
}

/**
 * @tc.name: RemoveScreenFromMirrorGroup
 * @tc.desc: Mirror-to-extend through the mode-change path: the cast virtual screen is removed
 *           from its mirror group during the teardown, so the re-evaluation at the end of the
 *           mode change recovers the effect instead of re-applying it to the virtual screen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RemoveScreenFromMirrorGroup, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE) {
        GTEST_SKIP();
    }
    // Unmarked wireless mirror channel: group-managed by MakeMirror, so its mirror state lives
    // in the group; the per-screen combination is never set to mirror on that path.
    CastEffectScreens screens;
    InitCastEffectScreens(ssm_, screens, false, ScreenCombination::SCREEN_ALONE,
        VirtualScreenFlag::DEFAULT);
    screens.castSession->SetSerialNumber("pad-serial");
    AddCastGroup(ssm_, screens, ScreenCombination::SCREEN_MIRROR);
    auto& internalSession = screens.internalSession;
    auto& castSession = screens.castSession;
    auto& castGroup = screens.castGroup;

    // Guards: an unknown screen and a non-mirror group must leave the membership untouched.
    ssm_->RemoveScreenFromMirrorGroup(999);
    castGroup->combination_ = ScreenCombination::SCREEN_EXPAND;
    ssm_->RemoveScreenFromMirrorGroup(53);
    EXPECT_TRUE(castGroup->HasChild(53));
    castGroup->combination_ = ScreenCombination::SCREEN_MIRROR;

    // Guard: physical screens are deliberately out of scope, even as mirror-group members -
    // no current flow mirrors a physical screen group-managed and mode-changes it to extend,
    // so their behavior must stay byte-for-byte as before.
    sptr<ScreenSession> groupPhysicalSession = new ScreenSession(54, ScreenProperty(), 0);
    groupPhysicalSession->SetScreenType(ScreenType::REAL);
    castGroup->screenSessionMap_.insert(std::make_pair(54,
        std::make_pair(groupPhysicalSession, screens.point)));
    groupPhysicalSession->groupSmsId_ = 60;
    ssm_->screenSessionMap_[54] = groupPhysicalSession;
    ssm_->RemoveScreenFromMirrorGroup(54);
    EXPECT_TRUE(castGroup->HasChild(54));
    castGroup->screenSessionMap_.erase(54);
    ssm_->screenSessionMap_.erase(54);

    // Effect applied with the cast virtual as target, picked through the group state.
    EXPECT_TRUE(ssm_->IsActiveMirrorTarget(castSession));
    EXPECT_TRUE(ssm_->SetResolutionEffect(51, 3120, 1755, true));
    EXPECT_TRUE(ssm_->IsResolutionEffectActive());
    EXPECT_EQ(ssm_->GetResolutionEffectOwner(), 53u);
    EXPECT_EQ(internalSession->GetScreenProperty().GetScreenAreaHeight(), 1755u);

    // The mode-change teardown sequence: group exit first, then the per-screen combination
    // is switched to extend (CreateExtendSession in the real flow).
    ssm_->RemoveScreenFromMirrorGroup(53);
    EXPECT_FALSE(castGroup->HasChild(53));
    EXPECT_EQ(castSession->groupSmsId_, SCREEN_ID_INVALID);
    castSession->SetScreenCombination(ScreenCombination::SCREEN_EXTEND);
    EXPECT_FALSE(ssm_->IsActiveMirrorTarget(castSession));

    // The re-evaluation at the end of the mode change must recover, not re-apply.
    ssm_->HandleResolutionEffectChange();
    EXPECT_FALSE(ssm_->IsResolutionEffectActive());
    EXPECT_EQ(ssm_->GetResolutionEffectOwner(), SCREEN_ID_INVALID);
    EXPECT_EQ(internalSession->GetScreenProperty().GetScreenAreaWidth(), 3120u);
    EXPECT_EQ(internalSession->GetScreenProperty().GetScreenAreaHeight(), 2080u);
    EXPECT_EQ(castSession->GetMirrorScreenRegion().second.width_, 0u);
    // The empty mirror group is cleaned up on last child removal.
    EXPECT_TRUE(ssm_->smsScreenGroupMap_.find(60) == ssm_->smsScreenGroupMap_.end());
    ClearCastEffectScreens(ssm_, screens);
}

/**
 * @tc.name: CalculateTargetResolutionForCastScreen
 * @tc.desc: Cast virtual screen dims are orientation-aligned with the internal screen
 *           before the ratio calc, whichever order the cast engine reports them in
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, CalculateTargetResolutionForCastScreen, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE) {
        GTEST_SKIP();
    }
    sptr<ScreenSession> internalSession = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(internalSession, nullptr);
    internalSession->SetRealWidth(3120);
    internalSession->SetRealHeight(2080);
    internalSession->SetRotation(Rotation::ROTATION_90);

    // Cast virtual screens never rotate; the engine may report the 16:9 target dims
    // in swapped (portrait) order.
    sptr<ScreenSession> castSession = new ScreenSession(53, ScreenProperty(), 0);
    ASSERT_NE(castSession, nullptr);
    castSession->SetScreenType(ScreenType::VIRTUAL);
    castSession->SetRealWidth(1080);
    castSession->SetRealHeight(1920);

    uint32_t targetWidth = 0;
    uint32_t targetHeight = 0;
    EXPECT_TRUE(ssm_->CalculateTargetResolution(internalSession, castSession, true, targetWidth, targetHeight));
    EXPECT_EQ(targetWidth, 3120u);
    EXPECT_EQ(targetHeight, 1755u);

    // Landscape order must give the same result without a swap.
    castSession->SetRealWidth(1920);
    castSession->SetRealHeight(1080);
    targetWidth = 0;
    targetHeight = 0;
    EXPECT_TRUE(ssm_->CalculateTargetResolution(internalSession, castSession, true, targetWidth, targetHeight));
    EXPECT_EQ(targetWidth, 3120u);
    EXPECT_EQ(targetHeight, 1755u);

    // Non-fold PC: internal screen keeps ROTATION_0 with landscape dims.
    internalSession->SetRotation(Rotation::ROTATION_0);
    internalSession->SetRealWidth(2880);
    internalSession->SetRealHeight(1800);
    targetWidth = 0;
    targetHeight = 0;
    EXPECT_TRUE(ssm_->CalculateTargetResolution(internalSession, castSession, true, targetWidth, targetHeight));
    EXPECT_EQ(targetWidth, 2880u);
    EXPECT_EQ(targetHeight, 1620u);
}

/**
 * @tc.name: CalculateTargetResolutionWithSmartResolution
 * @tc.desc: with smart resolution (ROG) active the crop must be fitted to the soft resolution
 *           of the internal screen, while the external mirror target keeps using its real one
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, CalculateTargetResolutionWithSmartResolution, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);

    // Internal screen: physical 3120x2080, smart resolution active at 2340x1560.
    sptr<ScreenSession> internalSession = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, internalSession);
    internalSession->property_.SetScreenRealWidth(3120);
    internalSession->property_.SetScreenRealHeight(2080);
    internalSession->property_.SetRogScreenResolution(2340, 1560);
    internalSession->property_.UpdateScreenRotation(Rotation::ROTATION_0);
    // External mirror target 16:9; no smart resolution, so it falls back to the real one.
    sptr<ScreenSession> externalSession = new ScreenSession(52, ScreenProperty(), 0);
    ASSERT_NE(nullptr, externalSession);
    externalSession->property_.SetScreenRealWidth(1920);
    externalSession->property_.SetScreenRealHeight(1080);
    uint32_t targetWidth = 0;
    uint32_t targetHeight = 0;

    // Toggle off: pass through the soft base, not the physical 3120x2080.
    EXPECT_FALSE(ssm_->CalculateTargetResolution(internalSession, externalSession, false, targetWidth, targetHeight));
    EXPECT_EQ(targetWidth, 2340u);
    EXPECT_EQ(targetHeight, 1560u);

    // 16:9 is wider than 3:2, so the height is fitted to the soft width: 2340 * 1080 / 1920.
    EXPECT_TRUE(ssm_->CalculateTargetResolution(internalSession, externalSession, true, targetWidth, targetHeight));
    EXPECT_EQ(targetWidth, 2340u);
    EXPECT_EQ(targetHeight, 1316u);
}

/**
 * @tc.name: CalculateTargetResolutionSmartResolutionCropProof
 * @tc.desc: while the effect is active the internal bounds already hold the crop rect; the
 *           calculation must read the rog base and never compound the crop
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, CalculateTargetResolutionSmartResolutionCropProof, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);

    sptr<ScreenSession> internalSession = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, internalSession);
    internalSession->property_.SetScreenRealWidth(3120);
    internalSession->property_.SetScreenRealHeight(2080);
    internalSession->property_.SetRogScreenResolution(2340, 1560);
    internalSession->property_.UpdateScreenRotation(Rotation::ROTATION_0);
    // Simulate the rsId==0 loop-back state of an active effect: bounds = previous crop rect.
    internalSession->property_.SetBounds(RRect({ 0, 122, 2340, 1316 }, 0.0f, 0.0f));
    sptr<ScreenSession> externalSession = new ScreenSession(52, ScreenProperty(), 0);
    ASSERT_NE(nullptr, externalSession);
    externalSession->property_.SetScreenRealWidth(1920);
    externalSession->property_.SetScreenRealHeight(1080);
    uint32_t targetWidth = 0;
    uint32_t targetHeight = 0;

    EXPECT_TRUE(ssm_->CalculateTargetResolution(internalSession, externalSession, true, targetWidth, targetHeight));
    EXPECT_EQ(targetWidth, 2340u);
    EXPECT_EQ(targetHeight, 1316u);
}

/**
 * @tc.name: RecoveryResolutionEffectWithSmartResolution
 * @tc.desc: recovery must restore the soft resolution base, not clobber it with the physical one
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RecoveryResolutionEffectWithSmartResolution, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE) {
        GTEST_SKIP();
    }

    sptr<ScreenSession> screenSession1 = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession1);
    screenSession1->SetIsCurrentInUse(true);
    screenSession1->SetScreenType(ScreenType::REAL);
    screenSession1->isInternal_ = true;
    screenSession1->property_.SetScreenRealWidth(3120);
    screenSession1->property_.SetScreenRealHeight(2080);
    screenSession1->property_.SetRogScreenResolution(2340, 1560);
    // Leftover crop from the active effect.
    screenSession1->property_.SetMirrorWidth(2340);
    screenSession1->property_.SetMirrorHeight(1316);

    sptr<ScreenSession> screenSession2 = new ScreenSession(52, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession2);
    screenSession2->SetIsCurrentInUse(true);
    screenSession2->SetScreenType(ScreenType::REAL);
    screenSession2->isInternal_ = false;

    ssm_->screenSessionMap_[51] = screenSession1;
    ssm_->screenSessionMap_[52] = screenSession2;
    ssm_->MarkResolutionEffectApplied(52);
    auto ret = ssm_->RecoveryResolutionEffect();
    EXPECT_TRUE(ret);
    EXPECT_FALSE(ssm_->IsResolutionEffectActive());
    // Restored to the soft base 2340x1560, not the physical 3120x2080.
    EXPECT_EQ(screenSession1->GetScreenProperty().GetMirrorWidth(), 2340u);
    EXPECT_EQ(screenSession1->GetScreenProperty().GetMirrorHeight(), 1560u);
    EXPECT_EQ(screenSession1->GetScreenProperty().GetScreenAreaWidth(), 2340u);
    ssm_->MarkResolutionEffectIdle();
    ssm_->screenSessionMap_.erase(51);
    ssm_->screenSessionMap_.erase(52);
}

/**
 * @tc.name: SetResolutionEffect
 * @tc.desc: SetResolutionEffect
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RecoveryResolutionEffect, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE) {
        GTEST_SKIP();
    }
    sptr<ScreenSession> screenSession1 = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession1);
    screenSession1->SetIsCurrentInUse(true);
    screenSession1->SetScreenType(ScreenType::REAL);
    screenSession1->isInternal_ = true;

    sptr<ScreenSession> screenSession2 = new ScreenSession(52, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession2);
    screenSession2->SetIsCurrentInUse(true);
    screenSession2->SetScreenType(ScreenType::REAL);
    screenSession2->isInternal_ = false;

    ssm_->screenSessionMap_[51] = screenSession1;
    ssm_->screenSessionMap_[52] = screenSession2;
    sptr<ScreenSession> externalSession = nullptr;
    sptr<ScreenSession> internalSession = nullptr;
    ssm_->GetInternalAndExternalSession(internalSession, externalSession);
    ASSERT_EQ(internalSession, screenSession1);
    ASSERT_EQ(externalSession, screenSession2);

    ssm_->MarkResolutionEffectApplied(52);
    auto ret = ssm_->RecoveryResolutionEffect();
    EXPECT_TRUE(ret);
    EXPECT_FALSE(ssm_->IsResolutionEffectActive());
    ssm_->MarkResolutionEffectIdle();
    ssm_->screenSessionMap_.erase(51);
    ssm_->screenSessionMap_.erase(52);
}

/**
 * @tc.name: SetInternalScreenResolutionEffect001
 * @tc.desc: SetInternalScreenResolutionEffect001
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetInternalScreenResolutionEffect001, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);

    sptr<ScreenSession> screenSession = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession);
    screenSession->SetScreenType(ScreenType::REAL);

    DMRect targetRect = {0, 10, 3120, 2080};
    ssm_->SetInternalScreenResolutionEffect(screenSession, targetRect);
    auto screenProperty = screenSession->GetScreenProperty();
    EXPECT_EQ(screenProperty.GetInputOffsetY(), 10);

    DMRect targetRect2 = {0, 20, 3120, 1755};
    ssm_->SetInternalScreenResolutionEffect(screenSession, targetRect2);
    screenProperty = screenSession->GetScreenProperty();
    EXPECT_EQ(screenProperty.GetInputOffsetY(), 20);
}

/**
 * @tc.name: SetInternalScreenResolutionEffect002
 * @tc.desc: SetInternalScreenResolutionEffect002
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetInternalScreenResolutionEffect002, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);

    sptr<ScreenSession> screenSession = nullptr;
    DMRect targetRect = {0, 10, 3120, 2080};
    ssm_->SetInternalScreenResolutionEffect(screenSession, targetRect);
    EXPECT_TRUE(g_errLog.find("internalSession null") != std::string::npos);
    g_errLog.clear();
}

/**
 * @tc.name: SetExternalScreenResolutionEffect001
 * @tc.desc: SetExternalScreenResolutionEffect001
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetExternalScreenResolutionEffect001, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
 
    sptr<ScreenSession> screenSession = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession);
    screenSession->SetScreenType(ScreenType::REAL);
    screenSession->SetRSScreenId(51);

    DMRect targetRect1 = {0, 10, 3120, 2080};
    ssm_->MarkResolutionEffectIdle();
    ssm_->SetExternalScreenResolutionEffect(screenSession, targetRect1);
    auto screenProperty = screenSession->GetScreenProperty();
    EXPECT_EQ(screenProperty.GetMirrorWidth(), 0);
    EXPECT_EQ(screenProperty.GetMirrorHeight(), 0);
    DMRect expectedRect1 = {0, 0, 0, 0};
    EXPECT_EQ(screenSession->GetMirrorScreenRegion().second, expectedRect1);

    sptr<ScreenSession> phyScreenSession = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, phyScreenSession);
    phyScreenSession->SetRSScreenId(51);
    ssm_->physicalScreenSessionMap_[51] = phyScreenSession;
    ssm_->MarkResolutionEffectApplied(51);
    DMRect targetRect2 = {0, 10, 3120, 1755};
    ssm_->SetExternalScreenResolutionEffect(screenSession, targetRect2);
    auto physcreenProperty = screenSession->GetScreenProperty();
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice() &&
        ssm_->GetSuperFoldStatus() == SuperFoldStatus::EXPANDED) {
        EXPECT_EQ(physcreenProperty.GetMirrorWidth(), 3120);
        EXPECT_EQ(physcreenProperty.GetMirrorHeight(), 1755);
        EXPECT_EQ(screenSession->GetMirrorScreenRegion().second, targetRect2);
    }
 
    ssm_->physicalScreenSessionMap_.erase(51);
    ssm_->MarkResolutionEffectIdle();
}
 
/**
 * @tc.name: SetExternalScreenResolutionEffect002
 * @tc.desc: SetExternalScreenResolutionEffect002
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetExternalScreenResolutionEffect002, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
 
    sptr<ScreenSession> screenSession = nullptr;
    DMRect targetRect = {0, 10, 3120, 2080};
    ssm_->SetExternalScreenResolutionEffect(screenSession, targetRect);
    EXPECT_TRUE(g_errLog.find("externalSession null") != std::string::npos);
    g_errLog.clear();
}

/**
 * @tc.name: HandleCastVirtualScreenMirrorRegion
 * @tc.desc: HandleCastVirtualScreenMirrorRegion
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HandleCastVirtualScreenMirrorRegion, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE) {
        GTEST_SKIP();
    }
    sptr<ScreenSession> virtualSession = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, virtualSession);
    virtualSession->SetVirtualScreenFlag(VirtualScreenFlag::CAST);
    virtualSession->SetMirrorScreenType(MirrorScreenType::VIRTUAL_MIRROR);

    sptr<ScreenSession> internalSession = new ScreenSession(52, ScreenProperty(), 0);
    ASSERT_NE(nullptr, internalSession);
    internalSession->SetScreenType(ScreenType::REAL);
    internalSession->isInternal_ = true;
    RRect Bounds = RRect({ 0, 0, 100, 100}, 0.0f, 0.0f);
    internalSession->SetBounds(Bounds);
    internalSession->SetScreenAreaWidth(100);
    internalSession->SetScreenAreaHeight(100);
    bool ret = ssm_->HandleCastVirtualScreenMirrorRegion();
    EXPECT_FALSE(ret);

    ssm_->screenSessionMap_[51] = virtualSession;
    ssm_->screenSessionMap_[52] = internalSession;
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        ret = ssm_->HandleCastVirtualScreenMirrorRegion();
        EXPECT_FALSE(ret);
 
        internalSession->SetRotation(Rotation::ROTATION_180);
        ret = ssm_->HandleCastVirtualScreenMirrorRegion();
        EXPECT_FALSE(ret);
 
        internalSession->SetRotation(Rotation::ROTATION_270);
    }
    ret = ssm_->HandleCastVirtualScreenMirrorRegion();
    EXPECT_TRUE(ret);
    DMRect expectedRect1 = {0, 0, 0, 0};
    EXPECT_EQ(virtualSession->GetMirrorScreenRegion().second, expectedRect1);
    
    ssm_->MarkResolutionEffectApplied(51);
    ret = ssm_->HandleCastVirtualScreenMirrorRegion();
    DMRect expectedRect2 = {0, 0, 100, 100};
    EXPECT_EQ(virtualSession->GetMirrorScreenRegion().second, expectedRect2);
    ssm_->MarkResolutionEffectIdle();
    ssm_->screenSessionMap_.erase(51);
    ssm_->screenSessionMap_.erase(52);
}

/**
 * @tc.name: GetCastVirtualMirrorSession
 * @tc.desc: GetCastVirtualMirrorSession
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetCastVirtualMirrorSession, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);

    sptr<ScreenSession> virtualSession = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, virtualSession);
    virtualSession->SetVirtualScreenFlag(VirtualScreenFlag::CAST);
    virtualSession->SetMirrorScreenType(MirrorScreenType::VIRTUAL_MIRROR);

    sptr<ScreenSession> screenSession = nullptr;
    ssm_->GetCastVirtualMirrorSession(screenSession);
    EXPECT_EQ(screenSession, nullptr);
    ssm_->screenSessionMap_[51] = virtualSession;
    ssm_->GetCastVirtualMirrorSession(screenSession);
    EXPECT_EQ(screenSession, virtualSession);

    ssm_->screenSessionMap_.erase(51);
}

/**
 * @tc.name: SwitchModeOffScreenRenderingResetScreenProperty
 * @tc.desc: SwitchModeOffScreenRenderingResetScreenProperty
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SwitchModeOffScreenRenderingResetScreenProperty, TestSize.Level1)
{
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);
    sptr<ScreenSession> session = nullptr;
    g_errLog.clear();
    ssm_->SwitchModeOffScreenRenderingResetScreenProperty(session, true);
    EXPECT_TRUE(g_errLog.find("externalScreenSession is nullptr") != std::string::npos);
    session = sptr<ScreenSession>::MakeSptr();
    g_errLog.clear();
    ssm_->SwitchModeOffScreenRenderingResetScreenProperty(session, true);
    EXPECT_FALSE(g_errLog.find("SetExtendProperty screenId") != std::string::npos);
    g_errLog.clear();
    ssm_->SwitchModeOffScreenRenderingResetScreenProperty(session, false);
    EXPECT_TRUE(g_errLog.find("SetExtendProperty screenId") != std::string::npos);
    LOG_SetCallback(nullptr);
}
 
/**
 * @tc.name: SwitchModeOffScreenRenderingAdapter
 * @tc.desc: SwitchModeOffScreenRenderingAdapter
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SwitchModeOffScreenRenderingAdapter, TestSize.Level1)
{
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);
    std::vector<ScreenId> externalScreenIds;
    g_errLog.clear();
    ssm_->SwitchModeOffScreenRenderingAdapter(externalScreenIds);
    EXPECT_TRUE(g_errLog.find("externalScreenIds is empty") != std::string::npos);
    g_errLog.clear();
    ScreenId screenId = 666;
    externalScreenIds.emplace_back(screenId);
    ssm_->SwitchModeOffScreenRenderingAdapter(externalScreenIds);
    EXPECT_FALSE(g_errLog.find("externalScreenIds is empty") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetBrightnessInfo
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetBrightnessInfo, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GetBrightnessInfo start";
    ScreenBrightnessInfo brightnessInfo;
    ssm_->GetBrightnessInfo(0, brightnessInfo);
    EXPECT_NE(brightnessInfo.currentHeadroom, 0);
    EXPECT_NE(brightnessInfo.maxHeadroom, 0);
    EXPECT_NE(brightnessInfo.sdrNits, 0);
    GTEST_LOG_(INFO) << "GetBrightnessInfo end";
}

/**
 * @tc.name: GetSupportsInput
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetSupportsInput, TestSize.Level1)
{
    bool supportInput;
    auto ret = ssm_->GetSupportsInput(0, supportInput);
    EXPECT_EQ(ret, DMError::DM_ERROR_ILLEGAL_PARAM);
}

/**
 * @tc.name: SetSupportsInput
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetSupportsInput, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SetSupportsInput start";
    bool supportInput = false;
    auto ret = ssm_->SetSupportsInput(0, supportInput);
    EXPECT_EQ(ret, DMError::DM_ERROR_ILLEGAL_PARAM);
}

/**
 * @tc.name: RSIOPluginRenderParamUpdate
 * @tc.desc: RSIOPluginRenderParamUpdate with invalid display or params
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RSIOPluginRenderParamUpdate, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RSIOPluginRenderParamUpdate start";
    std::vector<uint8_t> params = { 0x01, 0x02, 0x03 };
    auto ret = ssm_->RSIOPluginRenderParamUpdate(DISPLAY_ID_INVALID, params);
    EXPECT_EQ(ret, DMError::DM_ERROR_INVALID_PARAM);

    ret = ssm_->RSIOPluginRenderParamUpdate(0, std::vector<uint8_t>());
    EXPECT_EQ(ret, DMError::DM_ERROR_INVALID_PARAM);

    DisplayId illegalDisplay = 10000;
    ret = ssm_->RSIOPluginRenderParamUpdate(illegalDisplay, params);
    EXPECT_EQ(ret, DMError::DM_ERROR_INVALID_PARAM);
    GTEST_LOG_(INFO) << "RSIOPluginRenderParamUpdate end";
}

/**
 * @tc.name: SetSkipColorSpaceConversion
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetSkipColorSpaceConversion, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SetSkipColorSpaceConversion start";
    bool isSkipColorSpaceConversion = true;
    auto ret = ssm_->SetSkipColorSpaceConversion(0, isSkipColorSpaceConversion);
    EXPECT_EQ(ret, DMError::DM_ERROR_ILLEGAL_PARAM);
    GTEST_LOG_(INFO) << "SetSkipColorSpaceConversion end";
}

/**
 * @tc.name: GetBundleName
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, GetBundleName, TestSize.Level1)
{
    std::string bundleName = "";
    DisplayId illegalDisplay = 10000;
    auto ret = ssm_->GetBundleName(illegalDisplay, bundleName);
    EXPECT_EQ(ret, DMError::DM_ERROR_ILLEGAL_PARAM);
}

/**
 * @tc.name: MockFoldDisplayModeAfterRotation
 * @tc.desc: test get and set foldDisplayModeAfterRotation
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, MockFoldDisplayModeAfterRotation, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ssm_->SetFoldDisplayModeAfterRotation(FoldDisplayMode::FULL);
    EXPECT_EQ(ssm_->GetFoldDisplayModeAfterRotation(), FoldDisplayMode::FULL);
}

/**
 * @tc.name: HandleDefaultMultiScreenModeTest1
 * @tc.desc: Test HandleDefaultMultiScreenMode when session null
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HandleDefaultMultiScreenModeTest1, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);

    sptr<ScreenSession> Session1 = nullptr;
    sptr<ScreenSession> Session2 = nullptr;
    sptr<ScreenSession> Session3 = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, Session3);

    ssm_->HandleDefaultMultiScreenMode(Session1, Session2);
    EXPECT_TRUE(g_errLog.find("Session is nullptr") != std::string::npos);
    g_errLog.clear();

    ssm_->HandleDefaultMultiScreenMode(Session3, Session2);
    EXPECT_TRUE(g_errLog.find("Session is nullptr") != std::string::npos);
    g_errLog.clear();

    ssm_->HandleDefaultMultiScreenMode(Session2, Session3);
    EXPECT_TRUE(g_errLog.find("Session is nullptr") != std::string::npos);
    g_errLog.clear();
}

/**
 * @tc.name: HandleDefaultMultiScreenModeTest2
 * @tc.desc: Test HandleDefaultMultiScreenMode with same rsid screen Session
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HandleDefaultMultiScreenModeTest2, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);

    sptr<ScreenSession> Session1 = new ScreenSession(51, ScreenProperty(), 0);
    sptr<ScreenSession> Session2 = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, Session1);
    ASSERT_NE(nullptr, Session2);

    ssm_->HandleDefaultMultiScreenMode(Session1, Session2);
    EXPECT_TRUE(g_errLog.find("same rsId") != std::string::npos);
    g_errLog.clear();
}

/**
 * @tc.name: HandleDefaultMultiScreenModeTest3
 * @tc.desc: Test HandleDefaultMultiScreenMode default mode excludes super fold multi display device
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HandleDefaultMultiScreenModeTest3, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);

    sptr<ScreenSession> Session1 = new ScreenSession(51, ScreenProperty(), 0);
    sptr<ScreenSession> Session2 = new ScreenSession(52, ScreenProperty(), 0);
    ASSERT_NE(nullptr, Session1);
    ASSERT_NE(nullptr, Session2);
    Session1->rsId_ = 51;
    Session2->rsId_ = 52;
    ssm_->HandleDefaultMultiScreenMode(Session1, Session2);
    if (IS_SUPPORT_PC_MODE && !FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
        EXPECT_TRUE(g_errLog.find("default mode mirror") != std::string::npos);
    } else {
        EXPECT_TRUE(g_errLog.find("default mode extend") != std::string::npos);
    }
    g_errLog.clear();
}

/**
 * @tc.name: SetScreenPowerForAll
 * @tc.desc: SetScreenPowerForAll test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetScreenPowerForAll, TestSize.Level1)
{
    ScreenTransitionState temp = ScreenStateMachine::GetInstance().GetTransitionState();
    ScreenStateMachine::GetInstance().SetTransitionState(ScreenTransitionState::WAIT_SCREEN_ADVANCED_ON_READY);
    PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_SUCCESS;
    ScreenPowerState state = ScreenPowerState::POWER_SUSPEND;
    EXPECT_FALSE(ssm_->SetScreenPowerForAll(state, reason));

    ScreenStateMachine::GetInstance().SetTransitionState(ScreenTransitionState::WAIT_SCREEN_ADVANCED_ON_READY);
    reason = PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_FAIL_SCREEN_ON;
    EXPECT_FALSE(ssm_->SetScreenPowerForAll(state, reason));

    ScreenStateMachine::GetInstance().SetTransitionState(ScreenTransitionState::WAIT_SCREEN_ADVANCED_ON_READY);
    reason = PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_FAIL_SCREEN_OFF;
    EXPECT_FALSE(ssm_->SetScreenPowerForAll(state, reason));
    ScreenStateMachine::GetInstance().SetTransitionState(temp);
}

/**
 * @tc.name: WakeupBegin
 * @tc.desc: WakeupBegin test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, WakeUpBegin01, TestSize.Level1)
{
    ScreenTransitionState temp = ScreenStateMachine::GetInstance().GetTransitionState();
    ScreenStateMachine::GetInstance().SetTransitionState(ScreenTransitionState::SCREEN_ADVANCED_ON);
    PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_SUCCESS;
    EXPECT_FALSE(ssm_->WakeUpBegin(reason));
    ScreenStateMachine::GetInstance().SetTransitionState(ScreenTransitionState::SCREEN_ADVANCED_ON);
    reason = PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_FAIL_SCREEN_OFF;
    EXPECT_FALSE(ssm_->WakeUpBegin(reason));
    ScreenStateMachine::GetInstance().SetTransitionState(ScreenTransitionState::SCREEN_ADVANCED_ON);
    reason = PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT;
    EXPECT_FALSE(ssm_->WakeUpBegin(reason));
    ScreenStateMachine::GetInstance().SetTransitionState(temp);
}

/*
 * @tc.name: CheckNeedNotifyTest
 * @tc.desc: Test CheckNeedNotifyTest check notify
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, CheckNeedNotifyTest, TestSize.Level1)
{
    std::vector<DisplayId> displayIds = {1, 2, 3};
    std::unordered_map<DisplayId, bool> privacyBundleDisplayId;
    
    bool result = ssm_->CheckNeedNotify(displayIds, privacyBundleDisplayId);
    EXPECT_FALSE(result);

    privacyBundleDisplayId = {{4, true}, {5, false}};
    result = ssm_->CheckNeedNotify(displayIds, privacyBundleDisplayId);
    EXPECT_FALSE(result);

    privacyBundleDisplayId = {{1, true}, {2, false}};
    result = ssm_->CheckNeedNotify(displayIds, privacyBundleDisplayId);
    EXPECT_TRUE(result);

    privacyBundleDisplayId = {{1, true}, {2, true}};
    result = ssm_->CheckNeedNotify(displayIds, privacyBundleDisplayId);
    EXPECT_TRUE(result);
}

/*
 * @tc.name: AddVirtualScreenWhiteList_systemCall
 * @tc.desc: AddVirtualScreenWhiteList systemCall
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, AddVirtualScreenWhiteList_systemCall, Function | SmallTest | Level3)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 0;
    const std::vector<uint64_t> missionIds = {5, 10, 15, 20, 25};

    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockIsSystemApp(false);
    DMError result = ScreenSessionManager::GetInstance().AddVirtualScreenWhiteList(screenId, missionIds);
    EXPECT_TRUE(g_errLog.find("Permission Denied") != std::string::npos);
    LOG_SetCallback(nullptr);
    MockAccesstokenKit::MockIsSACalling(true);
    MockAccesstokenKit::MockIsSystemApp(true);
}

/*
 * @tc.name: AddVirtualScreenWhiteList01
 * @tc.desc: Add valid missionIds to whitelist
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, AddVirtualScreenWhiteList01, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "AddVirtualScreenWhiteList01";
    // create screensession insert into screenSessionMap_
    auto defaultScreenSession = new ScreenSession();
    ScreenSessionManager::GetInstance().screenSessionMap_.insert(
        std::make_pair(ScreenSessionManager::GetInstance().GetDefaultScreenId(), defaultScreenSession));

    ScreenId virtualScreenId = ScreenSessionManager::GetInstance().CreateVirtualScreen(virtualOption,
        displayManagerAgent->AsObject());
    // verify virtualScreenId in screenSessionMap_
    auto it = ScreenSessionManager::GetInstance().screenSessionMap_.find(virtualScreenId);
    EXPECT_NE(it, ScreenSessionManager::GetInstance().screenSessionMap_.end());
    // create mirror
    std::vector<ScreenId> mirrorScreenIds;
    ScreenId mainScreenId(DEFAULT_SCREEN_ID);
    ScreenId screenGroupId{1};
    mirrorScreenIds.push_back(virtualScreenId);
    EXPECT_EQ(DMError::DM_OK,
        ScreenSessionManager::GetInstance().MakeMirror(mainScreenId, mirrorScreenIds, screenGroupId));
    // verify mirror
    auto screenSession = ScreenSessionManager::GetInstance().GetScreenSession(virtualScreenId);
    EXPECT_EQ(screenSession->GetScreenCombination(), ScreenCombination::SCREEN_MIRROR);

    // add whitelist
    const std::vector<uint64_t> validMissionIds = {5, 10, 15, 20, 25};
    DMError result = ScreenSessionManager::GetInstance().AddVirtualScreenWhiteList(virtualScreenId, validMissionIds);
    EXPECT_EQ(result, DMError::DM_OK);

    ScreenSessionManager::GetInstance().DestroyVirtualScreen(virtualScreenId);
}

/*
 * @tc.name: AddVirtualScreenWhiteList02
 * @tc.desc: Add empty missionIds to whitelist
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, AddVirtualScreenWhiteList02, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "AddVirtualScreenWhiteList02";
    ScreenId virtualScreenId = ScreenSessionManager::GetInstance().CreateVirtualScreen(virtualOption,
        displayManagerAgent->AsObject());

    const std::vector<uint64_t> testMissionIds;
    DMError result = ScreenSessionManager::GetInstance().AddVirtualScreenWhiteList(virtualScreenId, testMissionIds);

    EXPECT_EQ(result, DMError::DM_ERROR_INVALID_PARAM);
    ScreenSessionManager::GetInstance().DestroyVirtualScreen(virtualScreenId);
}

/*
 * @tc.name: AddVirtualScreenWhiteList03
 * @tc.desc: Add empty missionIds  or nullptr screenId to whitelist
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, AddVirtualScreenWhiteList03, TestSize.Level1)
{
    ScreenId virtualScreenId = INVALID_SCREEN_ID;
    const std::vector<uint64_t> testMissionIds = {5, 10, 15, 20, 25};
    DMError result = ScreenSessionManager::GetInstance().AddVirtualScreenWhiteList(virtualScreenId, testMissionIds);

    EXPECT_EQ(result, DMError::DM_ERROR_INVALID_PARAM);
    ScreenSessionManager::GetInstance().DestroyVirtualScreen(virtualScreenId);
}

/*
 * @tc.name: AddVirtualScreenWhiteList04
 * @tc.desc: screenSession nullptr
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, AddVirtualScreenWhiteList04, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "AddVirtualScreenWhiteList04";
    ScreenId virtualScreenId = ScreenSessionManager::GetInstance().CreateVirtualScreen(virtualOption,
        displayManagerAgent->AsObject());
    const std::vector<uint64_t> testMissionIds = {5, 10, 15, 20, 25};
    DMError result = ScreenSessionManager::GetInstance().AddVirtualScreenWhiteList(virtualScreenId, testMissionIds);

    EXPECT_EQ(result, DMError::DM_ERROR_INVALID_PARAM);
    ScreenSessionManager::GetInstance().DestroyVirtualScreen(virtualScreenId);
}

/*
 * @tc.name: RemoveVirtualScreenWhiteList_systemCall
 * @tc.desc: RemoveVirtualScreenWhiteList systemCall
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RemoveVirtualScreenWhiteList_systemCall, Function | SmallTest | Level3)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 0;
    const std::vector<uint64_t> missionIds = {5, 10, 15, 20, 25};

    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockIsSystemApp(false);
    DMError result = ScreenSessionManager::GetInstance().RemoveVirtualScreenWhiteList(screenId, missionIds);
    EXPECT_TRUE(g_errLog.find("Permission Denied") != std::string::npos);
    LOG_SetCallback(nullptr);
    MockAccesstokenKit::MockIsSACalling(true);
    MockAccesstokenKit::MockIsSystemApp(true);
}

/*
 * @tc.name: RemoveVirtualScreenWhiteList02
 * @tc.desc: Remove invalid screenId from whitelist
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RemoveVirtualScreenWhiteList02, TestSize.Level1)
{
    const std::vector<uint64_t> removeMissionIds = {5, 15};
    DMError removeResult = ScreenSessionManager::GetInstance().RemoveVirtualScreenWhiteList(INVALID_SCREEN_ID,
        removeMissionIds);
    EXPECT_EQ(removeResult, DMError::DM_ERROR_INVALID_PARAM);
}

/*
 * @tc.name: RemoveVirtualScreenWhiteList03
 * @tc.desc: Remove empty missionIds from whitelist
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RemoveVirtualScreenWhiteList03, TestSize.Level1)
{
    //  create virtual screen and add add missionIds
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "RemoveVirtualScreenWhiteList03";
    ScreenId virtualScreenId = ScreenSessionManager::GetInstance().CreateVirtualScreen(virtualOption,
        displayManagerAgent->AsObject());

    // remove missionIds
    const std::vector<uint64_t> removeMissionIds;
    DMError removeResult = ScreenSessionManager::GetInstance().RemoveVirtualScreenWhiteList(virtualScreenId,
        removeMissionIds);
    EXPECT_EQ(removeResult, DMError::DM_ERROR_INVALID_PARAM);
    ScreenSessionManager::GetInstance().DestroyVirtualScreen(virtualScreenId);
}

/*
 * @tc.name: RemoveVirtualScreenWhiteList04
 * @tc.desc: screenSession nullptr
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RemoveVirtualScreenWhiteList04, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "RemoveVirtualScreenWhiteList04";
    ScreenId virtualScreenId = ScreenSessionManager::GetInstance().CreateVirtualScreen(virtualOption,
        displayManagerAgent->AsObject());
    const std::vector<uint64_t> testMissionIds = {5, 10, 15, 20, 25};
    DMError result = ScreenSessionManager::GetInstance().RemoveVirtualScreenWhiteList(virtualScreenId, testMissionIds);

    EXPECT_EQ(result, DMError::DM_ERROR_INVALID_PARAM);
    ScreenSessionManager::GetInstance().DestroyVirtualScreen(virtualScreenId);
}

/*
 * @tc.name: VirtualScreenWhiteList_UniqueScreen
 * @tc.desc: VirtualScreenWhiteList UniqueScreen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, VirtualScreenWhiteList_UniqueScreen, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    VirtualScreenOption virtualOption;
    virtualOption.name_ = "VirtualScreenWhiteList_UniqueScreen";
    virtualOption.missionIds_ = {3, 4, 5};

    auto defaultScreenSession = new ScreenSession();
    ScreenSessionManager::GetInstance().screenSessionMap_.insert(
        std::make_pair(ScreenSessionManager::GetInstance().GetDefaultScreenId(), defaultScreenSession));

    ScreenId virtualScreenId = ScreenSessionManager::GetInstance().CreateVirtualScreen(virtualOption,
        displayManagerAgent->AsObject());
    auto it = ScreenSessionManager::GetInstance().screenSessionMap_.find(virtualScreenId);
    EXPECT_NE(it, ScreenSessionManager::GetInstance().screenSessionMap_.end());
    for (uint32_t i = 10; i < 2000; ++i) {
        virtualOption.missionIds_.emplace_back(i);
    }
    const std::vector<uint64_t> missionIds = virtualOption.missionIds_;
    std::vector<ScreenId> screenIdVector {};
    screenIdVector.push_back(virtualScreenId);
    std::vector<DisplayId> displayIds;
    UniqueScreenRotationOptions rotationOptions;
    rotationOptions.isRotationLocked_ = true;
    rotationOptions.rotation_ = static_cast<int32_t>(Rotation::ROTATION_90);
    // verify make unique screen succeed
    EXPECT_EQ(DMError::DM_OK, ScreenSessionManager::GetInstance().MakeUniqueScreen(screenIdVector,
        displayIds, rotationOptions));
    auto screenSession = ScreenSessionManager::GetInstance().GetScreenSession(virtualScreenId);
    EXPECT_EQ(screenSession->GetScreenCombination(), ScreenCombination::SCREEN_UNIQUE);
    // verify add/remove whitelist in unique screen
    DMError result = ScreenSessionManager::GetInstance().AddVirtualScreenWhiteList(virtualScreenId, missionIds);
    EXPECT_EQ(result, DMError::DM_ERROR_INVALID_PARAM);

    result = ScreenSessionManager::GetInstance().RemoveVirtualScreenWhiteList(virtualScreenId, missionIds);
    EXPECT_EQ(result, DMError::DM_ERROR_INVALID_PARAM);
    ScreenSessionManager::GetInstance().DestroyVirtualScreen(virtualScreenId);
}

/**
 * @tc.name: CheckAttributeChangeWithUid01
 * @tc.desc: CheckAttributeChangeWithUid01 test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, CheckAttributeChangeWithUid01, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);

    ssm_->CheckAttributeChangeWithUid(nullptr, 0);
    EXPECT_TRUE(g_errLog.find("DisplayInfo is nullptr") != std::string::npos);
    g_errLog.clear();
}

/**
 * @tc.name: CheckAttributeChangeWithUid02
 * @tc.desc: CheckAttributeChangeWithUid02 test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, CheckAttributeChangeWithUid02, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);
 
    DisplayId displayId = 985;
    int32_t uid = 123456;
    ssm_->lastDisplayInfoHookMap_[uid][displayId] = new DisplayInfo();
    sptr<DisplayInfo> displayInfo1 = ssm_->lastDisplayInfoHookMap_[uid][displayId];
    displayInfo1->SetDisplayId(displayId);
    ssm_->CheckAttributeChangeWithUid(displayInfo1, uid);
    EXPECT_TRUE(g_errLog.find("No attribute changed") != std::string::npos);
    ssm_->lastDisplayInfoHookMap_[uid].erase(displayId);
    g_errLog.clear();
}

/**
 * @tc.name: CheckAttributeChangeWithUid03
 * @tc.desc: CheckAttributeChangeWithUid03 test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, CheckAttributeChangeWithUid03, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);
 
    DisplayId displayId = 985;
    int32_t uid = 123456;
    ssm_->lastDisplayInfoHookMap_[uid][displayId] = new DisplayInfo();
    sptr<DisplayInfo> displayInfo1 = ssm_->lastDisplayInfoHookMap_[uid][displayId];
    displayInfo1->SetDisplayId(displayId);
    displayInfo1->SetRotation(Rotation::ROTATION_180);
    sptr<DisplayInfo> displayInfo2 = new DisplayInfo();
    displayInfo2->SetRotation(Rotation::ROTATION_270);
    displayInfo2->SetDisplayId(displayId);
    ssm_->CheckAttributeChangeWithUid(displayInfo2, uid);
    EXPECT_TRUE(g_errLog.find("No attribute changed") == std::string::npos);
    ssm_->lastDisplayInfoHookMap_[uid].erase(displayId);
    g_errLog.clear();
}

/**
 * @tc.name: NotifyDisplayAttributeChanged
 * @tc.desc: NotifyDisplayAttributeChanged test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, NotifyDisplayAttributeChanged, TestSize.Level1)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);
 
    auto displayInfo = ssm_->GetDefaultDisplayInfo();
    std::vector<std::string> attributes = {"rotation", "id"};
    ssm_->NotifyDisplayAttributeChanged(displayInfo, attributes);
    EXPECT_TRUE(g_errLog.find("NotifyDisplayAttributeChanged") != std::string::npos);
}

/**
 * @tc.name: HandleOsSwitchStatusChange
 * @tc.desc: HandleOsSwitchStatusChange
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HandleOsSwitchStatusChange, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE) {
        GTEST_SKIP();
    }
    LOG_SetCallback(MyLogCallback);
    g_errLog.clear();
 
    ssm_->HandleOsSwitchStatusChange();
    EXPECT_TRUE(g_errLog.find("Os Switch change") != std::string::npos);
    g_errLog.clear();
}

/**
 * @tc.name: HandleResolutionEffectAfterSwitchUser
 * @tc.desc: HandleResolutionEffectAfterSwitchUser
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HandleResolutionEffectAfterSwitchUser, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE) {
        GTEST_SKIP();
    }
    LOG_SetCallback(MyLogCallback);
    g_errLog.clear();
 
    sptr<ScreenSession> screenSession = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession);
    screenSession->SetIsCurrentInUse(true);
    screenSession->SetScreenType(ScreenType::REAL);
    screenSession->isInternal_ = true;
 
    ssm_->screenSessionMap_[51] = screenSession;
    ssm_->HandleResolutionEffectAfterSwitchUser();
    EXPECT_TRUE(g_errLog.find("RecoveryResolutionEffect") != std::string::npos);
    g_errLog.clear();
    ssm_->screenSessionMap_.erase(51);
}

/*
 * @tc.name: IsOnboardDisplay_systemCall
 * @tc.desc: IsOnboardDisplay systemCall
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, IsOnboardDisplay_systemCall, Function | SmallTest | Level3)
{
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    DisplayId displayId = 10;
    bool isOnboardDisplay = false;

    MockAccesstokenKit::MockIsSACalling(false);
    MockAccesstokenKit::MockIsSystemApp(false);
    ScreenSessionManager::GetInstance().IsOnboardDisplay(displayId, isOnboardDisplay);
    EXPECT_TRUE(g_errLog.find("Permission Denied") != std::string::npos);
    LOG_SetCallback(nullptr);
    MockAccesstokenKit::MockIsSACalling(true);
    MockAccesstokenKit::MockIsSystemApp(true);
}

/**
@tc.name: DoSetScreenPowerStatusTest
@tc.desc: when the power status is ON_ADVANCED and need to be set to OFF，first set the status to OFF_ADVANCED
@tc.type: FUNC
*/
HWTEST_F(ScreenSessionManagerTest, DoSetScreenPowerStatusTest, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);
    ssm_->SetRSScreenPowerStatusExt(SCREEN_ID_FULL, ScreenPowerStatus::POWER_STATUS_ON_ADVANCED,
        ScreenPowerOnReason::SAME_DISPLAY_TO_SINGLE_DISPLAY);

    ssm_->SetRSScreenPowerStatusExt(SCREEN_ID_FULL, ScreenPowerStatus::POWER_STATUS_OFF,
        ScreenPowerOnReason::SAME_DISPLAY_TO_SINGLE_DISPLAY);
    EXPECT_TRUE(g_errLog.find("set the power status to OFF_ADVANCED first") != std::string::npos);
}

/**
 * @tc.name: RegisterSettingCustomResolutionObserver
 * @tc.desc: RegisterSettingCustomResolutionObserver
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RegisterSettingCustomResolutionObserver, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ssm_->RegisterSettingCustomResolutionObserver();
}

/**
 * @tc.name: HandleCustomResolutionChange
 * @tc.desc: HandleCustomResolutionChange normal flow
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HandleCustomResolutionChange, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);

    sptr<ScreenSession> screenSession1 = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession1);
    screenSession1->SetIsCurrentInUse(true);
    screenSession1->SetScreenType(ScreenType::REAL);
    screenSession1->isInternal_ = true;

    ssm_->screenSessionMap_[51] = screenSession1;

    ssm_->HandleCustomResolutionChange();

    ssm_->screenSessionMap_.erase(51);
}

/**
 * @tc.name: HandleCustomResolutionChange02
 * @tc.desc: HandleCustomResolutionChange with internalSession null
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HandleCustomResolutionChange02, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);

    ssm_->HandleCustomResolutionChange();

    ssm_->screenSessionMap_.clear();
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: HandleCustomResolutionChange03
 * @tc.desc: HandleCustomResolutionChange with external screen present
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HandleCustomResolutionChange03, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);

    sptr<ScreenSession> screenSession1 = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession1);
    screenSession1->SetIsCurrentInUse(true);
    screenSession1->SetScreenType(ScreenType::REAL);
    screenSession1->isInternal_ = true;

    sptr<ScreenSession> screenSession2 = new ScreenSession(52, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession2);
    screenSession2->SetIsCurrentInUse(true);
    screenSession2->SetScreenType(ScreenType::REAL);
    screenSession2->isInternal_ = false;

    ssm_->screenSessionMap_[51] = screenSession1;
    ssm_->screenSessionMap_[52] = screenSession2;

    ssm_->HandleCustomResolutionChange();

    ssm_->screenSessionMap_.erase(51);
    ssm_->screenSessionMap_.erase(52);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: HandleCustomResolutionChange04
 * @tc.desc: HandleCustomResolutionChange04 normal flow verification
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HandleCustomResolutionChange04, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);

    sptr<ScreenSession> screenSession1 = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession1);
    screenSession1->SetIsCurrentInUse(true);
    screenSession1->SetScreenType(ScreenType::REAL);
    screenSession1->isInternal_ = true;

    ssm_->screenSessionMap_[51] = screenSession1;

    ssm_->customResolutionWidth_ = 1920;
    ssm_->customResolutionHeight_ = 1080;
    ssm_->HandleCustomResolutionChange();

    ssm_->screenSessionMap_.erase(51);
}

/**
 * @tc.name: SetCustomResolutionEffect
 * @tc.desc: SetCustomResolutionEffect normal application
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetCustomResolutionEffect, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);

    sptr<ScreenSession> screenSession1 = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession1);
    screenSession1->SetIsCurrentInUse(true);
    screenSession1->SetScreenType(ScreenType::REAL);
    screenSession1->isInternal_ = true;

    ssm_->screenSessionMap_[51] = screenSession1;

    ssm_->SetCustomResolutionEffect(51, 1920, 1080);

    ssm_->screenSessionMap_.erase(51);
}

/**
 * @tc.name: SetCustomResolutionEffect02
 * @tc.desc: SetCustomResolutionEffect with screenId mismatch
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetCustomResolutionEffect02, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);

    sptr<ScreenSession> screenSession1 = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession1);
    screenSession1->SetIsCurrentInUse(true);
    screenSession1->SetScreenType(ScreenType::REAL);
    screenSession1->isInternal_ = true;

    ssm_->screenSessionMap_[51] = screenSession1;

    ssm_->SetCustomResolutionEffect(99, 1920, 1080);

    ssm_->screenSessionMap_.erase(51);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetCustomResolutionEffect03
 * @tc.desc: SetCustomResolutionEffect exceeds real resolution
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetCustomResolutionEffect03, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);

    sptr<ScreenSession> screenSession1 = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession1);
    screenSession1->SetIsCurrentInUse(true);
    screenSession1->SetScreenType(ScreenType::REAL);
    screenSession1->isInternal_ = true;

    ssm_->screenSessionMap_[51] = screenSession1;

    ssm_->SetCustomResolutionEffect(51, 99999, 99999);

    ssm_->screenSessionMap_.erase(51);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: RecoveryCustomResolutionEffect
 * @tc.desc: RecoveryCustomResolutionEffect normal recovery
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RecoveryCustomResolutionEffect, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);

    sptr<ScreenSession> screenSession1 = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession1);
    screenSession1->SetIsCurrentInUse(true);
    screenSession1->SetScreenType(ScreenType::REAL);
    screenSession1->isInternal_ = true;

    ssm_->screenSessionMap_[51] = screenSession1;

    ssm_->RecoveryCustomResolutionEffect();

    ssm_->screenSessionMap_.erase(51);
}

/**
 * @tc.name: RecoveryCustomResolutionEffect02
 * @tc.desc: RecoveryCustomResolutionEffect with internalSession null
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RecoveryCustomResolutionEffect02, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);

    ssm_->screenSessionMap_.clear();
    ssm_->RecoveryCustomResolutionEffect();

    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: RestoreCustomResolution
 * @tc.desc: RestoreCustomResolution normal restore
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RestoreCustomResolution, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);

    sptr<ScreenSession> screenSession1 = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession1);
    screenSession1->SetIsCurrentInUse(true);
    screenSession1->SetScreenType(ScreenType::REAL);
    screenSession1->isInternal_ = true;

    ssm_->screenSessionMap_[51] = screenSession1;

    ssm_->RestoreCustomResolution();

    ssm_->screenSessionMap_.erase(51);
}

/**
 * @tc.name: RestoreCustomResolution02
 * @tc.desc: RestoreCustomResolution with internalSession null
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, RestoreCustomResolution02, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);

    ssm_->screenSessionMap_.clear();
    ssm_->RestoreCustomResolution();
}

/**
 * @tc.name: HandleResolutionEffectAfterSwitchUser02
 * @tc.desc: HandleResolutionEffectAfterSwitchUser with custom resolution
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, HandleResolutionEffectAfterSwitchUser02, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE) {
        GTEST_SKIP();
    }
    g_errLog.clear();
    LOG_SetCallback(MyLogCallback);

    sptr<ScreenSession> screenSession = new ScreenSession(51, ScreenProperty(), 0);
    ASSERT_NE(nullptr, screenSession);
    screenSession->SetIsCurrentInUse(true);
    screenSession->SetScreenType(ScreenType::REAL);
    screenSession->isInternal_ = true;

    ssm_->screenSessionMap_[51] = screenSession;
    ssm_->HandleResolutionEffectAfterSwitchUser();

    ssm_->screenSessionMap_.erase(51);
    LOG_SetCallback(nullptr);
}

namespace {
// Dual-internal topology (super-fold dual display): the full screen (51, rs id 0 — on the
// real device the default display always gets the smallest screen id) and the sub screen
// (54, rs id 5) are both REAL internal in-use, plus a CAST-flagged mirror virtual screen
// (52). This is the topology where the old last-wins internal slot resolved the sub screen.
// All three are registered into the session map; erase the three ids when done.
constexpr ScreenId DUAL_INTERNAL_FULL_ID = 51;
constexpr ScreenId DUAL_INTERNAL_FULL_RS_ID = 0;
constexpr ScreenId DUAL_INTERNAL_SUB_ID = 54;
constexpr ScreenId DUAL_INTERNAL_SUB_RS_ID = 5;
constexpr ScreenId DUAL_INTERNAL_CAST_ID = 52;
constexpr uint32_t DUAL_INTERNAL_SUB_DIM = 980;
void InitDualInternalEffectTopology(sptr<ScreenSession>& fullScreen, sptr<ScreenSession>& subScreen,
    sptr<ScreenSession>& castScreen)
{
    fullScreen = new ScreenSession(DUAL_INTERNAL_FULL_ID, DUAL_INTERNAL_FULL_RS_ID, "full",
        ScreenProperty(), nullptr);
    fullScreen->SetIsCurrentInUse(true);
    fullScreen->SetScreenType(ScreenType::REAL);
    fullScreen->isInternal_ = true;
    fullScreen->SetRealWidth(CAST_EFFECT_REAL_WIDTH);
    fullScreen->SetRealHeight(CAST_EFFECT_REAL_HEIGHT);
    fullScreen->SetScreenAreaWidth(CAST_EFFECT_REAL_WIDTH);
    fullScreen->SetScreenAreaHeight(CAST_EFFECT_REAL_HEIGHT);
    fullScreen->UpdateMirrorWidth(CAST_EFFECT_REAL_WIDTH);
    fullScreen->UpdateMirrorHeight(CAST_EFFECT_REAL_HEIGHT);

    subScreen = new ScreenSession(DUAL_INTERNAL_SUB_ID, DUAL_INTERNAL_SUB_RS_ID, "sub",
        ScreenProperty(), nullptr);
    subScreen->SetIsCurrentInUse(true);
    subScreen->SetScreenType(ScreenType::REAL);
    subScreen->isInternal_ = true;
    subScreen->SetRealWidth(DUAL_INTERNAL_SUB_DIM);
    subScreen->SetRealHeight(DUAL_INTERNAL_SUB_DIM);
    subScreen->SetScreenAreaWidth(DUAL_INTERNAL_SUB_DIM);
    subScreen->SetScreenAreaHeight(DUAL_INTERNAL_SUB_DIM);
    subScreen->UpdateMirrorWidth(DUAL_INTERNAL_SUB_DIM);
    subScreen->UpdateMirrorHeight(DUAL_INTERNAL_SUB_DIM);

    castScreen = new ScreenSession(DUAL_INTERNAL_CAST_ID, DUAL_INTERNAL_CAST_ID, "cast",
        ScreenProperty(), nullptr);
    castScreen->SetScreenType(ScreenType::VIRTUAL);
    castScreen->SetVirtualScreenFlag(VirtualScreenFlag::CAST);
    castScreen->SetMirrorScreenType(MirrorScreenType::VIRTUAL_MIRROR);
    castScreen->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);

    ScreenSessionManagerTest::ssm_->screenSessionMap_[DUAL_INTERNAL_FULL_ID] = fullScreen;
    ScreenSessionManagerTest::ssm_->screenSessionMap_[DUAL_INTERNAL_CAST_ID] = castScreen;
    ScreenSessionManagerTest::ssm_->screenSessionMap_[DUAL_INTERNAL_SUB_ID] = subScreen;
}
}

/*
 * @tc.name: InternalSlotOfScanMatchesFirstInternalScan
 * @tc.desc: GetInternalAndExternalSession's internal slot and GetInternalScreenSession share
 *           the same first-wins tie-break, so apply, recovery and the switch-user paths can
 *           never diverge on which screen is "the internal screen" (regression lock for the
 *           first/last-wins incident behind 0c0a7bc277)
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, InternalSlotOfScanMatchesFirstInternalScan, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    sptr<ScreenSession> fullScreen = nullptr;
    sptr<ScreenSession> subScreen = nullptr;
    sptr<ScreenSession> castScreen = nullptr;
    InitDualInternalEffectTopology(fullScreen, subScreen, castScreen);
    ASSERT_NE(nullptr, fullScreen);

    sptr<ScreenSession> internalSlot = nullptr;
    sptr<ScreenSession> externalSlot = nullptr;
    ssm_->GetInternalAndExternalSession(internalSlot, externalSlot);
    ASSERT_NE(nullptr, internalSlot);
    ASSERT_NE(nullptr, ssm_->GetInternalScreenSession());
    EXPECT_EQ(internalSlot->GetScreenId(), ssm_->GetInternalScreenSession()->GetScreenId());
    EXPECT_EQ(internalSlot->GetScreenId(), static_cast<ScreenId>(51));

    ssm_->screenSessionMap_.erase(51);
    ssm_->screenSessionMap_.erase(52);
    ssm_->screenSessionMap_.erase(54);
}

/*
 * @tc.name: SetResolutionEffectPinsFullScreenOnDualInternal
 * @tc.desc: On dual-internal devices the effect must crop and restore the full/default screen
 *           (rs id 0), not the sub screen the last-wins topology scan resolves
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerTest, SetResolutionEffectPinsFullScreenOnDualInternal, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE) {
        GTEST_SKIP();
    }
    bool isPcNow = ssm_->GetPcStatus();
    ssm_->SetPcStatus(true);

    sptr<ScreenSession> fullScreen = nullptr;
    sptr<ScreenSession> subScreen = nullptr;
    sptr<ScreenSession> castScreen = nullptr;
    InitDualInternalEffectTopology(fullScreen, subScreen, castScreen);
    ASSERT_NE(nullptr, fullScreen);

    EXPECT_TRUE(ssm_->SetResolutionEffect(51, 3120, 1755, true));
    // The full screen carries the crop (and its cursor region follows it)...
    EXPECT_EQ(fullScreen->GetScreenProperty().GetScreenAreaHeight(), 1755u);
    EXPECT_EQ(fullScreen->GetScreenProperty().GetMirrorWidth(), 3120u);
    EXPECT_EQ(fullScreen->GetScreenProperty().GetMirrorHeight(), 1755u);
    // ...while the sub screen the raw scan would have picked stays untouched.
    EXPECT_EQ(subScreen->GetScreenProperty().GetScreenAreaHeight(), 980u);
    EXPECT_EQ(subScreen->GetScreenProperty().GetMirrorWidth(), 980u);
    EXPECT_EQ(ssm_->GetResolutionEffectOwner(), 52u);

    EXPECT_TRUE(ssm_->RecoveryResolutionEffect());
    EXPECT_EQ(fullScreen->GetScreenProperty().GetScreenAreaHeight(), 2080u);
    EXPECT_EQ(fullScreen->GetScreenProperty().GetMirrorWidth(), 3120u);
    EXPECT_EQ(fullScreen->GetScreenProperty().GetMirrorHeight(), 2080u);
    EXPECT_EQ(subScreen->GetScreenProperty().GetScreenAreaHeight(), 980u);
    EXPECT_EQ(subScreen->GetScreenProperty().GetMirrorWidth(), 980u);
    EXPECT_FALSE(ssm_->IsResolutionEffectActive());

    ssm_->MarkResolutionEffectIdle();
    ssm_->screenSessionMap_.erase(51);
    ssm_->screenSessionMap_.erase(52);
    ssm_->screenSessionMap_.erase(54);
    ssm_->SetPcStatus(isPcNow);
}
}
}
}
