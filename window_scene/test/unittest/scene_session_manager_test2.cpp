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
#include <regex>
#include <bundle_mgr_interface.h>
#include <bundlemgr/launcher_service.h>
#include "pointer_event.h"
#include "interfaces/include/ws_common.h"
#include "iremote_object_mocker.h"
#include "libxml/parser.h"
#include "libxml/tree.h"
#include "session_manager/include/scene_session_manager.h"
#include "session_info.h"
#include "session/host/include/scene_session.h"
#include "session/host/include/session_utils.h"
#include "session/host/include/main_session.h"
#include "session/host/include/move_drag_controller.h"
#include "window_display_isolation_policy.h"
#include "window_limits_threshold.h"
#include "window_manager_agent.h"
#include "window_manager_hilog.h"
#include "session_manager.h"
#include "zidl/window_manager_agent_interface.h"
#include "mock/mock_accesstoken_kit.h"
#include "mock/mock_session_stage.h"
#include "mock/mock_window_event_channel.h"
#include "context.h"
#include "iremote_object_mocker.h"

using namespace testing;
using namespace testing::ext;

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
namespace {
const std::string EMPTY_DEVICE_ID = "";
constexpr int WAIT_SLEEP_TIME = 1;
using ConfigItem = WindowSceneConfig::ConfigItem;
ConfigItem ReadConfig(const std::string& xmlStr)
{
    ConfigItem config;
    xmlDocPtr docPtr = xmlParseMemory(xmlStr.c_str(), xmlStr.length());
    if (docPtr == nullptr) {
        return config;
    }

    xmlNodePtr rootPtr = xmlDocGetRootElement(docPtr);
    if (rootPtr == nullptr || rootPtr->name == nullptr ||
        xmlStrcmp(rootPtr->name, reinterpret_cast<const xmlChar*>("Configs"))) {
        xmlFreeDoc(docPtr);
        return config;
    }

    std::map<std::string, ConfigItem> configMap;
    config.SetValue(configMap);
    WindowSceneConfig::ReadConfig(rootPtr, *config.mapValue_);
    xmlFreeDoc(docPtr);
    return config;
}
} // namespace
class SceneSessionManagerTest2 : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static bool gestureNavigationEnabled_;
    static ProcessGestureNavigationEnabledChangeFunc callbackFunc_;
    static sptr<SceneSessionManager> ssm_;

private:
    static constexpr uint32_t WAIT_SYNC_IN_NS = 200000;
};

sptr<SceneSessionManager> SceneSessionManagerTest2::ssm_ = nullptr;

bool SceneSessionManagerTest2::gestureNavigationEnabled_ = true;
ProcessGestureNavigationEnabledChangeFunc SceneSessionManagerTest2::callbackFunc_ =
    [](bool enable, const std::string& bundleName, GestureBackType type) { gestureNavigationEnabled_ = enable; };

void SceneSessionManagerTest2::SetUpTestCase()
{
    ssm_ = &SceneSessionManager::GetInstance();
}

void SceneSessionManagerTest2::TearDownTestCase()
{
    ssm_ = nullptr;
}

void SceneSessionManagerTest2::SetUp()
{
    ssm_->sceneSessionMap_.clear();
}

void SceneSessionManagerTest2::TearDown()
{
    MockAccesstokenKit::ChangeMockStateToInit();
    usleep(WAIT_SYNC_IN_NS);
    ssm_->sceneSessionMap_.clear();
}

namespace {
/**
 * @tc.name: SetGestureNavigationEnabled
 * @tc.desc: SceneSessionManager set gesture navigation enabled
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, SetGestureNavigationEnabled, TestSize.Level1)
{
    ASSERT_NE(callbackFunc_, nullptr);

    WMError result00 = ssm_->SetGestureNavigationEnabled(true);
    EXPECT_EQ(result00, WMError::WM_OK);

    ssm_->SetGestureNavigationEnabledChangeListener(callbackFunc_);
    WMError result01 = ssm_->SetGestureNavigationEnabled(true);
    EXPECT_EQ(result01, WMError::WM_OK);
    sleep(WAIT_SLEEP_TIME);
    EXPECT_EQ(gestureNavigationEnabled_, true);

    WMError result02 = ssm_->SetGestureNavigationEnabled(false);
    EXPECT_EQ(result02, WMError::WM_OK);
    sleep(WAIT_SLEEP_TIME);
    EXPECT_EQ(gestureNavigationEnabled_, false);

    ssm_->SetGestureNavigationEnabledChangeListener(nullptr);
    WMError result03 = ssm_->SetGestureNavigationEnabled(true);
    EXPECT_EQ(result03, WMError::WM_OK);
}

/**
 * @tc.name: RegisterWindowManagerAgent01
 * @tc.desc: SceneSesionManager rigister window manager agent
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, RegisterWindowManagerAgent01, TestSize.Level1)
{
    sptr<IWindowManagerAgent> windowManagerAgent = sptr<WindowManagerAgent>::MakeSptr();
    WindowManagerAgentType type = WindowManagerAgentType::WINDOW_MANAGER_AGENT_TYPE_FOCUS;

    ASSERT_EQ(WMError::WM_ERROR_INVALID_PERMISSION, ssm_->RegisterWindowManagerAgent(type, windowManagerAgent));
    ASSERT_EQ(WMError::WM_ERROR_INVALID_PERMISSION, ssm_->UnregisterWindowManagerAgent(type, windowManagerAgent));
}

/**
 * @tc.name: RegisterWindowManagerAgent02
 * @tc.desc: SceneSesionManager rigister window manager agent
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, RegisterWindowManagerAgent02, TestSize.Level1)
{
    sptr<IWindowManagerAgent> windowManagerAgent = sptr<WindowManagerAgent>::MakeSptr();
    WindowManagerAgentType type = WindowManagerAgentType::WINDOW_MANAGER_AGENT_TYPE_PROPERTY;

    EXPECT_EQ(WMError::WM_ERROR_INVALID_PERMISSION, ssm_->RegisterWindowManagerAgent(type, windowManagerAgent));
    EXPECT_EQ(WMError::WM_ERROR_INVALID_PERMISSION, ssm_->UnregisterWindowManagerAgent(type, windowManagerAgent));
}

/**
 * @tc.name: RegisterWindowPropertyChangeAgent01
 * @tc.desc: Register and unregister window property change agent
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, RegisterWindowPropertyChangeAgent01, TestSize.Level1)
{
    sptr<IWindowManagerAgent> windowManagerAgent = sptr<WindowManagerAgent>::MakeSptr();
    uint32_t interestInfo = static_cast<uint32_t>(WindowInfoKey::WINDOW_ID);
    ssm_->observedFlags_ = 0;
    ssm_->interestedFlags_ = 0;

    EXPECT_EQ(WMError::WM_ERROR_INVALID_PERMISSION,
        ssm_->RegisterWindowPropertyChangeAgent(WindowInfoKey::DISPLAY_ID, interestInfo, windowManagerAgent));
    EXPECT_EQ(ssm_->observedFlags_, static_cast<uint32_t>(WindowInfoKey::DISPLAY_ID));
    EXPECT_EQ(ssm_->interestedFlags_, static_cast<uint32_t>(WindowInfoKey::WINDOW_ID));
    EXPECT_EQ(WMError::WM_ERROR_INVALID_PERMISSION,
        ssm_->UnregisterWindowPropertyChangeAgent(WindowInfoKey::DISPLAY_ID, interestInfo, windowManagerAgent));
    EXPECT_EQ(0, ssm_->observedFlags_);
    EXPECT_EQ(0, ssm_->interestedFlags_);
}

/**
 * @tc.name: ConfigWindowLayout
 * @tc.desc: Verify ConfigWindowLayout handles invalid/valid configs correctly
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowLayout, TestSize.Level1)
{
    // Case 1: windowLayoutConfig is NOT a MAP → return false
    {
        ConfigItem layout;
        EXPECT_FALSE(layout.IsMap());

        bool ret = ssm_->ConfigWindowLayout(layout);
        EXPECT_FALSE(ret);
    }

    // Case 2: windowLayoutConfig is MAP → call ConfigMoveDrag → return true
    {
        ConfigItem layout;
        ConfigItem moveDrag;

        // Construct map: { "moveDrag": moveDrag }
        layout.SetValue({ { "moveDrag", moveDrag } });
        EXPECT_TRUE(layout.IsMap());

        bool ret = ssm_->ConfigWindowLayout(layout);
        EXPECT_TRUE(ret);
    }

    ssm_->taskScheduler_->PostVoidSyncTask([] {}, "WaitConfigWindowLayout");
}

/**
 * @tc.name: ConfigMoveDrag
 * @tc.desc: Verify ConfigMoveDrag only validates top-level type and returns expected values
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigMoveDrag, TestSize.Level1)
{
    // Case 1: moveDragConfig is NOT a MAP → return false
    {
        ConfigItem moveDrag;
        EXPECT_FALSE(moveDrag.IsMap());

        bool ret = ssm_->ConfigMoveDrag(moveDrag);
        EXPECT_FALSE(ret);
    }

    // Case 2: moveDragConfig is a MAP → return true (sub-config errors are ignored)
    {
        ConfigItem moveResample; // even if invalid, ConfigMoveDrag still returns true
        moveResample.SetValue(123); // not a map
        ConfigItem moveDrag;
        moveDrag.SetValue({ { "moveResample", moveResample } });

        bool ret = ssm_->ConfigMoveDrag(moveDrag);
        EXPECT_TRUE(ret);
    }
}

/**
 * @tc.name: ConfigMoveDragPublishesSnapshot
 * @tc.desc: Verify XML parsing, complete configuration publication and controller consumption.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigMoveDragPublishesSnapshot, TestSize.Level1)
{
    auto original = sptr<MoveDragController>::MakeSptr(wptr<SceneSession>());
    MoveDragConfig originalConfig;
    originalConfig.moveResampleConfig = original->moveResampleConfig_;
    originalConfig.movingEventThrottleIntervalUs = original->movingEventThrottleIntervalUs_;
    const std::string xmlStr =
        "<Configs>"
        "<moveDrag>"
        "<moveResample enable=\"true\">"
        "<resampleFpsRange>60 120</resampleFpsRange>"
        "<resamplePointerTypes>1 2</resamplePointerTypes>"
        "<secondaryPhase enable=\"true\">"
        "<leadTimeMs>3</leadTimeMs>"
        "</secondaryPhase>"
        "</moveResample>"
        "<movingEvent><throttleInterval>8000</throttleInterval></movingEvent>"
        "</moveDrag>"
        "</Configs>";
    const ConfigItem config = ReadConfig(xmlStr);
    EXPECT_TRUE(ssm_->ConfigMoveDrag(config["moveDrag"]));
    auto controller = sptr<MoveDragController>::MakeSptr(wptr<SceneSession>());
    const auto& resample = controller->moveResampleConfig_;
    EXPECT_TRUE(resample.enable);
    EXPECT_TRUE(resample.minFps.has_value());
    EXPECT_TRUE(resample.maxFps.has_value());
    EXPECT_EQ(resample.minFps.value_or(0), 60u);
    EXPECT_EQ(resample.maxFps.value_or(0), 120u);
    EXPECT_EQ(resample.pointerTypes, (std::set<int32_t> { 1, 2 }));
    EXPECT_TRUE(resample.secondaryPhaseEnable);
    EXPECT_EQ(resample.secondaryPhaseLeadTimeMs, 3);
    EXPECT_EQ(controller->movingEventThrottleIntervalUs_, 8000u);

    // A missing resampling item and an invalid throttle item publish default values.
    const std::string invalidXmlStr =
        "<Configs>"
        "<moveDrag>"
        "<movingEvent>"
        "<throttleInterval>-1</throttleInterval>"
        "</movingEvent>"
        "</moveDrag>"
        "</Configs>";
    const ConfigItem invalid = ReadConfig(invalidXmlStr);
    EXPECT_TRUE(ssm_->ConfigMoveDrag(invalid["moveDrag"]));
    auto fallback = sptr<MoveDragController>::MakeSptr(wptr<SceneSession>());
    const MoveResampleConfig defaults;
    EXPECT_EQ(fallback->moveResampleConfig_.ToString(), defaults.ToString());
    EXPECT_EQ(fallback->movingEventThrottleIntervalUs_, 0u);
    EXPECT_TRUE(controller->moveResampleConfig_.enable);
    EXPECT_EQ(controller->movingEventThrottleIntervalUs_, 8000u);
    MoveDragController::SetMoveDragConfig(originalConfig);
}

/**
 * @tc.name: ConfigMoveResampleWithInvalidConfig
 * @tc.desc: Verify ConfigMoveResample returns false for invalid config structure
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigMoveResampleWithInvalidConfig, TestSize.Level1)
{
    MoveDragConfig dragConfig;
    // Case 1: moveResampleConfig is NOT a MAP → return false
    {
        ConfigItem moveResample;
        moveResample.SetValue(123);

        EXPECT_FALSE(ssm_->ConfigMoveResample(moveResample, dragConfig));
    }

    // Case 2: enable MISSING → return false
    {
        ConfigItem moveResample;
        moveResample.SetValue(std::map<std::string, ConfigItem>{});

        EXPECT_FALSE(ssm_->ConfigMoveResample(moveResample, dragConfig));
    }

    // Case 3: enable NOT BOOL → return false
    {
        ConfigItem enableProp;
        enableProp.SetValue(std::string("not a bool"));
        ConfigItem moveResample;
        moveResample.SetProperty({ { "enable", enableProp } });
        moveResample.SetValue(std::map<std::string, ConfigItem>{});

        EXPECT_FALSE(ssm_->ConfigMoveResample(moveResample, dragConfig));
    }
}

/**
 * @tc.name: ConfigMoveResampleFpsRangeFallback
 * @tc.desc: Verify invalid fpsRange leaves fps range unlimited
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigMoveResampleFpsRangeFallback, TestSize.Level1)
{
    MoveDragConfig dragConfig;
    ConfigItem enableProp;
    enableProp.SetValue(true);

    // Case 1: resampleFpsRange INVALID TYPE → leave fps range unlimited, return true
    {
        ConfigItem fpsRange;
        fpsRange.SetValue(std::string("not an int array"));

        ConfigItem moveResample;
        moveResample.SetProperty({ { "enable", enableProp } });
        moveResample.SetValue({ { "resampleFpsRange", fpsRange } });

        EXPECT_TRUE(ssm_->ConfigMoveResample(moveResample, dragConfig));

        auto config = dragConfig.moveResampleConfig;
        EXPECT_TRUE(config.enable);
        EXPECT_FALSE(config.minFps.has_value());
        EXPECT_FALSE(config.maxFps.has_value());
    }

    // Case 2: resampleFpsRange SIZE != 2 → leave fps range unlimited, return true
    {
        ConfigItem fpsRange;
        fpsRange.SetValue(std::vector<int>{60, 120, 144});

        ConfigItem moveResample;
        moveResample.SetProperty({ { "enable", enableProp } });
        moveResample.SetValue({ { "resampleFpsRange", fpsRange } });

        EXPECT_TRUE(ssm_->ConfigMoveResample(moveResample, dragConfig));

        auto config = dragConfig.moveResampleConfig;
        EXPECT_TRUE(config.enable);
        EXPECT_FALSE(config.minFps.has_value());
        EXPECT_FALSE(config.maxFps.has_value());
    }
}


/**
 * @tc.name: ConfigMoveResampleFpsRangeValid
 * @tc.desc: Verify valid fpsRange is normalized and applied
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigMoveResampleFpsRangeValid, TestSize.Level1)
{
    MoveDragConfig dragConfig;
    ConfigItem enableProp;
    enableProp.SetValue(true);

    ConfigItem fpsRange;
    fpsRange.SetValue(std::vector<int>{120, 60}); // reversed

    ConfigItem moveResample;
    moveResample.SetProperty({ { "enable", enableProp } });
    moveResample.SetValue({ { "resampleFpsRange", fpsRange } });

    EXPECT_TRUE(ssm_->ConfigMoveResample(moveResample, dragConfig));

    auto config = dragConfig.moveResampleConfig;
    EXPECT_TRUE(config.enable);
    ASSERT_TRUE(config.minFps.has_value());
    ASSERT_TRUE(config.maxFps.has_value());
    EXPECT_EQ(*config.minFps, 60);
    EXPECT_EQ(*config.maxFps, 120);
}

/**
 * @tc.name: ConfigMoveResamplePointerTypesValid
 * @tc.desc: Verify valid pointerTypes is applied
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigMoveResamplePointerTypesValid, TestSize.Level1)
{
    MoveDragConfig dragConfig;
    ConfigItem enableProp;
    enableProp.SetValue(true);

    ConfigItem fpsRange;
    fpsRange.SetValue(std::vector<int>{60, 120});
    ConfigItem pointerTypes;
    pointerTypes.SetValue(std::vector<int>{
        MMI::PointerEvent::SOURCE_TYPE_MOUSE,
        MMI::PointerEvent::SOURCE_TYPE_TOUCHSCREEN,
        MMI::PointerEvent::SOURCE_TYPE_MOUSE,
    });

    ConfigItem moveResample;
    moveResample.SetProperty({ { "enable", enableProp } });
    moveResample.SetValue({ { "resampleFpsRange", fpsRange }, { "resamplePointerTypes", pointerTypes } });

    EXPECT_TRUE(ssm_->ConfigMoveResample(moveResample, dragConfig));

    auto config = dragConfig.moveResampleConfig;
    EXPECT_EQ(config.pointerTypes.size(), 2);
    EXPECT_TRUE(config.pointerTypes.find(MMI::PointerEvent::SOURCE_TYPE_MOUSE) != config.pointerTypes.end());
    EXPECT_TRUE(config.pointerTypes.find(MMI::PointerEvent::SOURCE_TYPE_TOUCHSCREEN) != config.pointerTypes.end());
}

/**
 * @tc.name: ConfigMoveResampleSecondaryPhaseValid
 * @tc.desc: Verify secondary phase enable and lead time are applied
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigMoveResampleSecondaryPhaseValid, TestSize.Level1)
{
    MoveDragConfig dragConfig;
    ConfigItem enableProp;
    enableProp.SetValue(true);
    ConfigItem secondaryEnableProp;
    secondaryEnableProp.SetValue(true);
    ConfigItem leadTime;
    leadTime.SetValue(std::vector<int>{2});

    ConfigItem secondaryPhase;
    secondaryPhase.SetProperty({ { "enable", secondaryEnableProp } });
    secondaryPhase.SetValue({ { "leadTimeMs", leadTime } });

    ConfigItem moveResample;
    moveResample.SetProperty({ { "enable", enableProp } });
    moveResample.SetValue({ { "secondaryPhase", secondaryPhase } });

    EXPECT_TRUE(ssm_->ConfigMoveResample(moveResample, dragConfig));

    auto config = dragConfig.moveResampleConfig;
    EXPECT_TRUE(config.secondaryPhaseEnable);
    EXPECT_EQ(config.secondaryPhaseLeadTimeMs, 2);
}

/**
 * @tc.name: ConfigMoveResampleSecondaryPhaseFallback
 * @tc.desc: Verify invalid secondary phase fields keep default values
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigMoveResampleSecondaryPhaseFallback, TestSize.Level1)
{
    MoveDragConfig dragConfig;
    ConfigItem enableProp;
    enableProp.SetValue(true);

    {
        ConfigItem leadTime;
        leadTime.SetValue(std::string("invalid"));
        ConfigItem secondaryPhase;
        secondaryPhase.SetValue({ { "leadTimeMs", leadTime } });
        ConfigItem moveResample;
        moveResample.SetProperty({ { "enable", enableProp } });
        moveResample.SetValue({ { "secondaryPhase", secondaryPhase } });

        EXPECT_TRUE(ssm_->ConfigMoveResample(moveResample, dragConfig));
        auto config = dragConfig.moveResampleConfig;
        EXPECT_FALSE(config.secondaryPhaseEnable);
        EXPECT_EQ(config.secondaryPhaseLeadTimeMs, 0);
    }

    ConfigItem secondaryEnableProp;
    secondaryEnableProp.SetValue(true);
    {
        ConfigItem leadTime;
        leadTime.SetValue(std::vector<int>{ -1 });
        ConfigItem secondaryPhase;
        secondaryPhase.SetProperty({ { "enable", secondaryEnableProp } });
        secondaryPhase.SetValue({ { "leadTimeMs", leadTime } });
        ConfigItem moveResample;
        moveResample.SetProperty({ { "enable", enableProp } });
        moveResample.SetValue({ { "secondaryPhase", secondaryPhase } });

        EXPECT_TRUE(ssm_->ConfigMoveResample(moveResample, dragConfig));
        auto config = dragConfig.moveResampleConfig;
        EXPECT_TRUE(config.secondaryPhaseEnable);
        EXPECT_EQ(config.secondaryPhaseLeadTimeMs, 0);
    }

    {
        ConfigItem leadTime;
        leadTime.SetValue(std::vector<int>{ 1, 2 });
        ConfigItem secondaryPhase;
        secondaryPhase.SetProperty({ { "enable", secondaryEnableProp } });
        secondaryPhase.SetValue({ { "leadTimeMs", leadTime } });
        ConfigItem moveResample;
        moveResample.SetProperty({ { "enable", enableProp } });
        moveResample.SetValue({ { "secondaryPhase", secondaryPhase } });

        EXPECT_TRUE(ssm_->ConfigMoveResample(moveResample, dragConfig));
        auto config = dragConfig.moveResampleConfig;
        EXPECT_TRUE(config.secondaryPhaseEnable);
        EXPECT_EQ(config.secondaryPhaseLeadTimeMs, 0);
    }
}

/**
 * @tc.name: ConfigMovingEventInvalidType
 * @tc.desc: Verify ConfigMovingEvent returns false when config is not a map
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigMovingEventInvalidType, TestSize.Level1)
{
    MoveDragConfig dragConfig;
    ConfigItem movingEvent;
    movingEvent.SetValue(123); // not a map

    EXPECT_FALSE(ssm_->ConfigMovingEvent(movingEvent, dragConfig));
}

/**
 * @tc.name: ConfigMovingEventInvalidThrottleIntervalType
 * @tc.desc: Verify ConfigMovingEvent returns false when throttleInterval is invalid
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigMovingEventInvalidThrottleIntervalType, TestSize.Level1)
{
    MoveDragConfig dragConfig;
    // Case 1: throttleInterval missing
    {
        ConfigItem movingEvent;
        movingEvent.SetValue(std::map<std::string, ConfigItem>{});

        EXPECT_FALSE(ssm_->ConfigMovingEvent(movingEvent, dragConfig));
    }

    // Case 2: throttleInterval not int array
    {
        ConfigItem throttle;
        throttle.SetValue(std::string("not int"));

        ConfigItem movingEvent;
        movingEvent.SetValue({ { "throttleInterval", throttle } });

        EXPECT_FALSE(ssm_->ConfigMovingEvent(movingEvent, dragConfig));
    }
}

/**
 * @tc.name: ConfigMovingEventInvalidThrottleIntervalSize
 * @tc.desc: Verify ConfigMovingEvent returns false when throttleInterval size is not 1
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigMovingEventInvalidThrottleIntervalSize, TestSize.Level1)
{
    MoveDragConfig dragConfig;
    ConfigItem throttle;
    throttle.SetValue(std::vector<int>{10, 20}); // size != 1

    ConfigItem movingEvent;
    movingEvent.SetValue({ { "throttleInterval", throttle } });

    EXPECT_FALSE(ssm_->ConfigMovingEvent(movingEvent, dragConfig));
}

/**
 * @tc.name: ConfigMovingEventNegativeThrottleInterval
 * @tc.desc: Verify ConfigMovingEvent returns false when throttleInterval < 0
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigMovingEventNegativeThrottleInterval, TestSize.Level1)
{
    MoveDragConfig dragConfig;
    ConfigItem throttle;
    throttle.SetValue(std::vector<int>{-1});

    ConfigItem movingEvent;
    movingEvent.SetValue({ { "throttleInterval", throttle } });

    EXPECT_FALSE(ssm_->ConfigMovingEvent(movingEvent, dragConfig));
}

/**
 * @tc.name: ConfigMovingEventValid
 * @tc.desc: Verify valid throttleInterval is applied correctly
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigMovingEventValid, TestSize.Level1)
{
    MoveDragConfig dragConfig;
    ConfigItem throttle;
    throttle.SetValue(std::vector<int>{16});

    ConfigItem movingEvent;
    movingEvent.SetValue({ { "throttleInterval", throttle } });

    EXPECT_TRUE(ssm_->ConfigMovingEvent(movingEvent, dragConfig));

    uint32_t interval = dragConfig.movingEventThrottleIntervalUs;
    EXPECT_EQ(interval, 16u);
}

/**
 * @tc.name: ConfigDisplayIsolationInvalid
 * @tc.desc: Verify invalid display isolation items are skipped without blocking valid items
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigDisplayIsolationInvalid, TestSize.Level1)
{
    const auto originalConfig = WindowDisplayIsolationPolicy::LoadDisplayIsolationSystemConfig();
    ConfigItem invalidType;
    invalidType.SetValue(std::vector<int>{5});
    EXPECT_FALSE(ssm_->ConfigDisplayIsolation(invalidType));
    auto policyConfig = WindowDisplayIsolationPolicy::LoadDisplayIsolationSystemConfig();
    EXPECT_EQ(policyConfig.moveIsolatedDisplayIds, originalConfig.moveIsolatedDisplayIds);
    EXPECT_EQ(policyConfig.dragIsolatedDisplayIds, originalConfig.dragIsolatedDisplayIds);

    ConfigItem negativeDisplayIds;
    negativeDisplayIds.SetValue(std::vector<int> { -1, 5 });
    ConfigItem validDisplayIds;
    validDisplayIds.SetValue(std::vector<int> { 7 });
    ConfigItem displayIsolation;
    displayIsolation.SetValue({
        { "moveIsolatedDisplayIds", negativeDisplayIds },
        { "dragIsolatedDisplayIds", validDisplayIds },
    });
    EXPECT_TRUE(ssm_->ConfigDisplayIsolation(displayIsolation));
    policyConfig = WindowDisplayIsolationPolicy::LoadDisplayIsolationSystemConfig();
    EXPECT_EQ(policyConfig.moveIsolatedDisplayIds, (std::set<DisplayId> { 5 }));
    EXPECT_EQ(policyConfig.dragIsolatedDisplayIds, (std::set<DisplayId> { 7 }));

    ConfigItem invalidDisplayIds;
    invalidDisplayIds.SetValue(std::string("5"));
    displayIsolation.SetValue({
        { "moveIsolatedDisplayIds", negativeDisplayIds },
        { "dragIsolatedDisplayIds", invalidDisplayIds },
    });
    EXPECT_TRUE(ssm_->ConfigDisplayIsolation(displayIsolation));
    policyConfig = WindowDisplayIsolationPolicy::LoadDisplayIsolationSystemConfig();
    EXPECT_EQ(policyConfig.moveIsolatedDisplayIds, (std::set<DisplayId> { 5 }));
    EXPECT_TRUE(policyConfig.dragIsolatedDisplayIds.empty());

    WindowDisplayIsolationPolicy::SaveDisplayIsolationSystemConfig(originalConfig);
}

/**
 * @tc.name: ConfigDisplayIsolationIndependentEmptySets
 * @tc.desc: Verify move and drag isolation sets can be configured independently or left empty
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigDisplayIsolationIndependentEmptySets, TestSize.Level1)
{
    const auto originalConfig = WindowDisplayIsolationPolicy::LoadDisplayIsolationSystemConfig();
    ConfigItem emptyDisplayIds;
    emptyDisplayIds.SetValue(std::vector<int> {});
    ConfigItem isolatedDisplayIds;
    isolatedDisplayIds.SetValue(std::vector<int> { 5 });
    ConfigItem displayIsolation;

    displayIsolation.SetValue({
        { "moveIsolatedDisplayIds", isolatedDisplayIds },
        { "dragIsolatedDisplayIds", emptyDisplayIds },
    });
    EXPECT_TRUE(ssm_->ConfigDisplayIsolation(displayIsolation));
    auto policyConfig = WindowDisplayIsolationPolicy::LoadDisplayIsolationSystemConfig();
    EXPECT_EQ(policyConfig.moveIsolatedDisplayIds, (std::set<DisplayId> { 5 }));
    EXPECT_TRUE(policyConfig.dragIsolatedDisplayIds.empty());

    displayIsolation.SetValue({
        { "dragIsolatedDisplayIds", isolatedDisplayIds },
    });
    EXPECT_TRUE(ssm_->ConfigDisplayIsolation(displayIsolation));
    policyConfig = WindowDisplayIsolationPolicy::LoadDisplayIsolationSystemConfig();
    EXPECT_TRUE(policyConfig.moveIsolatedDisplayIds.empty());
    EXPECT_EQ(policyConfig.dragIsolatedDisplayIds, (std::set<DisplayId> { 5 }));

    displayIsolation.SetValue(std::map<std::string, ConfigItem> {});
    EXPECT_TRUE(ssm_->ConfigDisplayIsolation(displayIsolation));
    policyConfig = WindowDisplayIsolationPolicy::LoadDisplayIsolationSystemConfig();
    EXPECT_TRUE(policyConfig.moveIsolatedDisplayIds.empty());
    EXPECT_TRUE(policyConfig.dragIsolatedDisplayIds.empty());

    WindowDisplayIsolationPolicy::SaveDisplayIsolationSystemConfig(originalConfig);
}

/**
 * @tc.name: ConfigDisplayIsolationValid
 * @tc.desc: Verify display isolation XML config is saved to system parameters
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigDisplayIsolationValid, TestSize.Level1)
{
    const auto originalConfig = WindowDisplayIsolationPolicy::LoadDisplayIsolationSystemConfig();
    const std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<windowLayout>"
        "<displayIsolation>"
        "<moveIsolatedDisplayIds>5 7</moveIsolatedDisplayIds>"
        "<dragIsolatedDisplayIds>5 8</dragIsolatedDisplayIds>"
        "</displayIsolation>"
        "</windowLayout>"
        "</Configs>";
    const ConfigItem config = ReadConfig(xmlStr);

    EXPECT_TRUE(ssm_->ConfigWindowLayout(config["windowLayout"]));
    ssm_->taskScheduler_->PostVoidSyncTask([] {}, "WaitConfigWindowLayout");
    const auto policyConfig = WindowDisplayIsolationPolicy::LoadDisplayIsolationSystemConfig();
    EXPECT_EQ(policyConfig.moveIsolatedDisplayIds, (std::set<DisplayId>{5, 7}));
    EXPECT_EQ(policyConfig.dragIsolatedDisplayIds, (std::set<DisplayId>{5, 8}));

    WindowDisplayIsolationPolicy::SaveDisplayIsolationSystemConfig(originalConfig);
}

/**
 * @tc.name: ConfigWindowSizeLimits01
 * @tc.desc: call ConfigWindowSizeLimits and check the systemConfig_.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowSizeLimits01, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<mainWindowSizeLimits>"
        "<miniWidth>10</miniWidth>"
        "<miniHeight>20</miniHeight>"
        "</mainWindowSizeLimits>"
        "<subWindowSizeLimits>"
        "<miniWidth>30</miniWidth>"
        "<miniHeight>40</miniHeight>"
        "</subWindowSizeLimits>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSizeLimits();
    EXPECT_EQ(ssm_->systemConfig_.miniWidthOfMainWindow_, static_cast<uint32_t>(10));
    EXPECT_EQ(ssm_->systemConfig_.miniHeightOfMainWindow_, static_cast<uint32_t>(20));
    EXPECT_EQ(ssm_->systemConfig_.miniWidthOfSubWindow_, static_cast<uint32_t>(30));
    EXPECT_EQ(ssm_->systemConfig_.miniHeightOfSubWindow_, static_cast<uint32_t>(40));
}

/**
 * @tc.name: ConfigWindowEffect01
 * @tc.desc: call ConfigWindowEffect all success focused
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowEffect01, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<windowEffect>"
        "<appWindows>"
        "<cornerRadius>"
        "<fullScreen>off</fullScreen>"
        "<split>off</split>"
        "<float>off</float>"
        "</cornerRadius>"
        "<shadow>"
        "<focused>"
        "<elevation>0</elevation>"
        "<color>#000000</color>"
        "<offsetX>1</offsetX>"
        "<offsetY>1</offsetY>"
        "<alpha>0</alpha>"
        "<radius>0.5</radius>"
        "</focused>"
        "</shadow>"
        "<shadowDark>"
        "<focused>"
        "<elevation>0</elevation>"
        "<color>#111111</color>"
        "<offsetX>2</offsetX>"
        "<offsetY>2</offsetY>"
        "<alpha>1</alpha>"
        "<radius>1</radius>"
        "</focused>"
        "</shadowDark>"
        "</appWindows>"
        "</windowEffect>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    EXPECT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.alpha_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.offsetX_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.offsetY_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.radius_, 0.5);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.focusedShadowDark_.alpha_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.focusedShadowDark_.offsetX_, 2);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.focusedShadowDark_.offsetY_, 2);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.focusedShadowDark_.radius_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.focusedShadowDark_.color_, "#ff111111");
    EXPECT_EQ(ssm_->appWindowSceneConfig_.floatCornerRadius_, 0);
    EXPECT_EQ(ssm_->systemConfig_.defaultCornerRadius_, 0);
}

/**
 * @tc.name: ConfigWindowEffect02
 * @tc.desc: call ConfigWindowEffect
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowEffect02, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<windowEffect>"
        "<appWindows>"
        "<cornerRadius>"
        "<fullScreen>off</fullScreen>"
        "<split>off</split>"
        "</cornerRadius>"
        "<shadow>"
        "<focused>"
        "<elevation>0</elevation>"
        "<alpha>0</alpha>"
        "</focused>"
        "<unfocused>"
        "<elevation>0</elevation>"
        "</unfocused>"
        "</shadow>"
        "</appWindows>"
        "</windowEffect>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    EXPECT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.alpha_, 0);
}

/**
 * @tc.name: ConfigWindowEffect03
 * @tc.desc: call ConfigWindowEffect ConfigAppWindowShadow unfocused
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowEffect03, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<windowEffect>"
        "<appWindows>"
        "<shadow>"
        "<unfocused>"
        "<elevation>0</elevation>"
        "<color>#000000</color>"
        "<offsetX>1</offsetX>"
        "<offsetY>1</offsetY>"
        "<alpha>0</alpha>"
        "<radius>0.5</radius>"
        "</unfocused>"
        "</shadow>"
        "<shadowDark>"
        "<unfocused>"
        "<elevation>0</elevation>"
        "<color>#111111</color>"
        "<offsetX>2</offsetX>"
        "<offsetY>2</offsetY>"
        "<alpha>1</alpha>"
        "<radius>1</radius>"
        "</unfocused>"
        "</shadowDark>"
        "</appWindows>"
        "</windowEffect>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.alpha_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.offsetX_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.offsetY_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.radius_, 0.5);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadowDark_.alpha_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadowDark_.offsetX_, 2);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadowDark_.offsetY_, 2);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadowDark_.radius_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadowDark_.color_, "#ff111111");
}

/**
 * @tc.name: ConfigWindowEffect04
 * @tc.desc: call ConfigWindowEffect all
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowEffect04, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<windowEffect>"
        "<appWindows>"
        "<cornerRadius>"
        "<fullScreen>off</fullScreen>"
        "<split>off</split>"
        "<float>off</float>"
        "</cornerRadius>"
        "<shadow>"
        "<focused>"
        "<elevation>0</elevation>"
        "<color>#000000</color>"
        "<offsetX>1</offsetX>"
        "<offsetY>1</offsetY>"
        "<alpha>0</alpha>"
        "<radius>0.5</radius>"
        "</focused>"
        "<unfocused>"
        "<elevation>0</elevation>"
        "<color>#000000</color>"
        "<offsetX>1</offsetX>"
        "<offsetY>1</offsetY>"
        "<alpha>0</alpha>"
        "<radius>0.5</radius>"
        "</unfocused>"
        "</shadow>"
        "</appWindows>"
        "</windowEffect>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    EXPECT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.alpha_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.offsetX_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.offsetY_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.radius_, 0.5);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.alpha_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.offsetX_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.offsetY_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.radius_, 0.5);
}

/**
 * @tc.name: ConfigWindowEffect05
 * @tc.desc: call ConfigWindowEffect all offsetX.size is not 1
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowEffect05, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<windowEffect>"
        "<appWindows>"
        "<shadow>"
        "<focused>"
        "<elevation>0</elevation>"
        "<offsetX>1</offsetX>"
        "<offsetX>2</offsetX>"
        "</focused>"
        "<unfocused>"
        "<elevation>0</elevation>"
        "<color>#000000</color>"
        "<offsetX>1</offsetX>"
        "<offsetY>1</offsetY>"
        "<alpha>0</alpha>"
        "<radius>0.5</radius>"
        "</unfocused>"
        "</shadow>"
        "</appWindows>"
        "</windowEffect>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.alpha_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.offsetX_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.offsetY_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.radius_, 0.5);
}

/**
 * @tc.name: ConfigWindowEffect06
 * @tc.desc: call ConfigWindowEffect offsetY.size is not 1
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowEffect06, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<windowEffect>"
        "<appWindows>"
        "<shadow>"
        "<focused>"
        "<elevation>0</elevation>"
        "<offsetY>1</offsetY>"
        "<offsetY>2</offsetY>"
        "</focused>"
        "<unfocused>"
        "<elevation>0</elevation>"
        "<color>#000000</color>"
        "<offsetX>1</offsetX>"
        "<offsetY>1</offsetY>"
        "<alpha>0</alpha>"
        "<radius>0.5</radius>"
        "</unfocused>"
        "</shadow>"
        "</appWindows>"
        "</windowEffect>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.alpha_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.offsetX_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.offsetY_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.radius_, 0.5);
}

/**
 * @tc.name: ConfigWindowEffect07
 * @tc.desc: call ConfigWindowEffect alpha.size is not 1
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowEffect07, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<windowEffect>"
        "<appWindows>"
        "<shadow>"
        "<focused>"
        "<elevation>0</elevation>"
        "<alpha>1</alpha>"
        "<alpha>2</alpha>"
        "</focused>"
        "<unfocused>"
        "<elevation>0</elevation>"
        "<color>#000000</color>"
        "<offsetX>1</offsetX>"
        "<offsetY>1</offsetY>"
        "<alpha>0</alpha>"
        "<radius>0.5</radius>"
        "</unfocused>"
        "</shadow>"
        "</appWindows>"
        "</windowEffect>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.alpha_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.offsetX_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.offsetY_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.radius_, 0.5);
}

/**
 * @tc.name: ConfigWindowEffect08
 * @tc.desc: call ConfigWindowEffect radius.size is not 1
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowEffect08, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<windowEffect>"
        "<appWindows>"
        "<shadow>"
        "<focused>"
        "<elevation>0</elevation>"
        "<radius>1</radius>"
        "<radius>2</radius>"
        "</focused>"
        "<unfocused>"
        "<elevation>0</elevation>"
        "<color>#000000</color>"
        "<offsetX>1</offsetX>"
        "<offsetY>1</offsetY>"
        "<alpha>0</alpha>"
        "<radius>0.5</radius>"
        "</unfocused>"
        "</shadow>"
        "</appWindows>"
        "</windowEffect>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.alpha_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.offsetX_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.offsetY_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.radius_, 0.5);
}

/**
 * @tc.name: ConfigWindowEffect09
 * @tc.desc: call ConfigWindowEffect radius.size is not 1
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowEffect09, TestSize.Level1)
{
    std::string xmlStr = "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
            "<windowEffect>"
                "<appWindows>"
                
                "</appWindows>"
            "</windowEffect>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    const auto& config = WindowSceneConfig::GetConfig();
    WindowSceneConfig::ConfigItem item = config["windowEffect"];
    ssm_->ConfigWindowEffect(item, ssm_->appWindowSceneConfig_);
    ASSERT_FLOAT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.radius_, 0);
    ASSERT_FLOAT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.alpha_, 0);
    ASSERT_FLOAT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.offsetX_, 0);
    ASSERT_FLOAT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.offsetY_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.color_, "#00000000");
    ASSERT_FLOAT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.radius_, 0);
    ASSERT_FLOAT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.alpha_, 0);
    ASSERT_FLOAT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.offsetX_, 0);
    ASSERT_FLOAT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.offsetY_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.color_, "#00000000");
}

/**
 * @tc.name: ConfigDecor
 * @tc.desc: call ConfigDecor fullscreen
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigDecor01, TestSize.Level1)
{
    std::string xmlStr1 =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<decor enable=\"111\">"
        "<supportedMode>fullscreen</supportedMode>"
        "</decor>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr1);
    ssm_->ConfigWindowSceneXml();

    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<decor enable=\"true\">"
        "<supportedMode>fullscreen</supportedMode>"
        "</decor>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    ASSERT_EQ(ssm_->systemConfig_.decorWindowModeSupportType_,
              static_cast<uint32_t>(WindowModeSupport::WINDOW_MODE_SUPPORT_FULLSCREEN));
}

/**
 * @tc.name: ConfigDecor
 * @tc.desc: call ConfigDecor
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigDecor02, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<decor enable=\"true\">"
        "</decor>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    ASSERT_EQ(ssm_->systemConfig_.decorWindowModeSupportType_, WindowModeSupport::WINDOW_MODE_SUPPORT_FULLSCREEN);
}

/**
 * @tc.name: ConfigDecor
 * @tc.desc: call ConfigDecor floating
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigDecor03, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<decor enable=\"true\">"
        "<supportedMode>floating</supportedMode>"
        "</decor>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    ASSERT_EQ(ssm_->systemConfig_.decorWindowModeSupportType_, WindowModeSupport::WINDOW_MODE_SUPPORT_FLOATING);
}

/**
 * @tc.name: ConfigDecor
 * @tc.desc: call ConfigDecor pip
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigDecor04, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<decor enable=\"true\">"
        "<supportedMode>pip</supportedMode>"
        "</decor>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    ASSERT_EQ(ssm_->systemConfig_.decorWindowModeSupportType_, WindowModeSupport::WINDOW_MODE_SUPPORT_PIP);
}

/**
 * @tc.name: ConfigDecor
 * @tc.desc: call ConfigDecor split
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigDecor05, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<decor enable=\"true\">"
        "<supportedMode>split</supportedMode>"
        "</decor>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    ASSERT_EQ(ssm_->systemConfig_.decorWindowModeSupportType_,
              WindowModeSupport::WINDOW_MODE_SUPPORT_SPLIT_PRIMARY |
                  WindowModeSupport::WINDOW_MODE_SUPPORT_SPLIT_SECONDARY);
}

/**
 * @tc.name: ConfigDecor
 * @tc.desc: call ConfigDecor default
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigDecor06, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<decor enable=\"true\">"
        "<supportedMode>111</supportedMode>"
        "</decor>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    ASSERT_EQ(ssm_->systemConfig_.decorWindowModeSupportType_, WINDOW_MODE_SUPPORT_ALL);
}

/**
 * @tc.name: ConfigWindowSceneXml01
 * @tc.desc: call defaultWindowMode
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowSceneXml01, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<defaultWindowMode>10</defaultWindowMode>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();

    std::string xmlStr1 =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<defaultWindowMode>102</defaultWindowMode>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr1);
    ssm_->ConfigWindowSceneXml();
    ASSERT_EQ(ssm_->systemConfig_.defaultWindowMode_, static_cast<WindowMode>(static_cast<uint32_t>(102)));
}

/**
 * @tc.name: ConfigWindowSceneXml02
 * @tc.desc: call defaultWindowMode
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowSceneXml02, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<defaultWindowMode>1 1</defaultWindowMode>"
        "<uiType>phone</uiType>"
        "<backgroundScreenLock enable=\"true\"></backgroundScreenLock>"
        "<rotationMode>windowRotation</rotationMode>"
        "<supportTypeFloatWindow enable=\"true\"></supportTypeFloatWindow>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();

    std::string xmlStr1 =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<defaultWindowMode>1</defaultWindowMode>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr1);
    ssm_->ConfigWindowSceneXml();
    ASSERT_EQ(ssm_->systemConfig_.defaultWindowMode_, static_cast<WindowMode>(static_cast<uint32_t>(1)));
}

/**
 * @tc.name: ConfigWindowSceneXml03
 * @tc.desc: call defaultMaximizeMode
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowSceneXml03, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<defaultMaximizeMode>1 1</defaultMaximizeMode>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();

    std::string xmlStr1 =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<defaultMaximizeMode>1</defaultMaximizeMode>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr1);
    ssm_->ConfigWindowSceneXml();
    ASSERT_EQ(SceneSession::maximizeMode_, static_cast<MaximizeMode>(static_cast<uint32_t>(1)));
}

/**
 * @tc.name: ConfigWindowSceneXml04
 * @tc.desc: call defaultMaximizeMode
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowSceneXml04, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<defaultMaximizeMode>111</defaultMaximizeMode>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();

    std::string xmlStr1 =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<defaultMaximizeMode>0</defaultMaximizeMode>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr1);
    ssm_->ConfigWindowSceneXml();
    ASSERT_EQ(SceneSession::maximizeMode_, static_cast<MaximizeMode>(static_cast<uint32_t>(0)));
}

/**
 * @tc.name: ConfigWindowSceneXml05
 * @tc.desc: call maxFloatingWindowSize
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowSceneXml05, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<maxFloatingWindowSize>1</maxFloatingWindowSize>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();

    std::string xmlStr1 =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<maxFloatingWindowSize>1</maxFloatingWindowSize>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr1);
    ssm_->ConfigWindowSceneXml();
    ASSERT_EQ(ssm_->systemConfig_.maxFloatingWindowSize_, static_cast<uint32_t>(1));
}

/**
 * @tc.name: ConfigWindowSceneXml07
 * @tc.desc: call backgroundScreenLock
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowSceneXml07, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<backgroundScreenLock enable=\"true\"></backgroundScreenLock>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    ASSERT_EQ(ssm_->appWindowSceneConfig_.backgroundScreenLock_, true);
}

/**
 * @tc.name: ConfigWindowSceneXml08
 * @tc.desc: call rotationMode
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowSceneXml08, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<rotationMode>rotation</rotationMode>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    ASSERT_EQ(ssm_->appWindowSceneConfig_.rotationMode_, "rotation");
}

/**
 * @tc.name: ConfigWindowAnimation01
 * @tc.desc: call ConfigWindowAnimation default
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowAnimation01, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<windowAnimation>"
        "<timing>"
        "<duration>350</duration>"
        "<curve name=\"easeOut\"></curve>"
        "</timing>"
        "<scale>0.7 0.7</scale>"
        "<rotation>0 0 1 0</rotation>"
        "<translate>0 0</translate>"
        "<opacity>0</opacity>"
        "</windowAnimation>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.duration_, 350);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.scaleX_, static_cast<float>(0.7));
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.scaleY_, static_cast<float>(0.7));
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.rotationX_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.rotationY_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.rotationZ_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.angle_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.translateX_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.translateY_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.opacity_, 0);
}

/**
 * @tc.name: ConfigWindowAnimation02
 * @tc.desc: call ConfigWindowAnimation no change
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowAnimation02, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<windowAnimation>"
        "<timing>"
        "<duration>350</duration>"
        "<curve name=\"easeOut\"></curve>"
        "</timing>"
        "</windowAnimation>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    ASSERT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.duration_, 350);
}

/**
 * @tc.name: ConfigWindowAnimation03
 * @tc.desc: call ConfigWindowAnimation no timing
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowAnimation03, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<windowAnimation>"
        "<timing>"
        "</timing>"
        "<scale>0.7 0.7</scale>"
        "<rotation>0 0 1 0</rotation>"
        "<translate>0 0</translate>"
        "<opacity>0</opacity>"
        "</windowAnimation>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.scaleX_, static_cast<float>(0.7));
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.scaleY_, static_cast<float>(0.7));
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.rotationX_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.rotationY_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.rotationZ_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.angle_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.translateX_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.translateY_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.opacity_, 0);
}

/**
 * @tc.name: ConfigWindowAnimation04
 * @tc.desc: call ConfigWindowAnimation default timing is not int
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowAnimation04, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<windowAnimation>"
        "<timing>"
        "<duration>aaa</duration>"
        "<curve></curve>"
        "</timing>"
        "<scale>0.7 0.7</scale>"
        "<rotation>0 0 1 0</rotation>"
        "<translate>0 0</translate>"
        "<opacity>0</opacity>"
        "</windowAnimation>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.scaleX_, static_cast<float>(0.7));
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.scaleY_, static_cast<float>(0.7));
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.rotationX_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.rotationY_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.rotationZ_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.angle_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.translateX_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.translateY_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.opacity_, 0);
}

/**
 * @tc.name: ConfigWindowAnimation05
 * @tc.desc: call ConfigWindowAnimation default timing is error size
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowAnimation05, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<windowAnimation>"
        "<timing>"
        "<duration>350 350</duration>"
        "<curve></curve>"
        "</timing>"
        "<scale>0.7 0.7</scale>"
        "<rotation>0 0 1 0</rotation>"
        "<translate>0 0</translate>"
        "<opacity>0</opacity>"
        "</windowAnimation>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.scaleX_, static_cast<float>(0.7));
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.scaleY_, static_cast<float>(0.7));
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.rotationX_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.rotationY_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.rotationZ_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.angle_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.translateX_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.translateY_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.opacity_, 0);
}

/**
 * @tc.name: ConfigWindowAnimation06
 * @tc.desc: call ConfigWindowAnimation default change is not int
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowAnimation06, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<windowAnimation>"
        "<timing>"
        "<duration>350</duration>"
        "<curve name=\"easeOut\"></curve>"
        "</timing>"
        "<scale>a a</scale>"
        "<rotation>a a a a</rotation>"
        "<translate>a a</translate>"
        "<opacity>a</opacity>"
        "</windowAnimation>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    ASSERT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.duration_, 350);
}

/**
 * @tc.name: ConfigWindowAnimation07
 * @tc.desc: call ConfigWindowAnimation default change error size
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowAnimation07, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<windowAnimation>"
        "<timing>"
        "<duration>350</duration>"
        "<curve name=\"easeOut\"></curve>"
        "</timing>"
        "<scale>0.7 0.7 0.7</scale>"
        "<rotation>0 0 1 0 1</rotation>"
        "<translate>0 0 1</translate>"
        "<opacity>0 1</opacity>"
        "</windowAnimation>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    ASSERT_EQ(ssm_->appWindowSceneConfig_.windowAnimation_.duration_, 350);
}

/**
 * @tc.name: ConfigStartingWindowAnimation01
 * @tc.desc: call ConfigStartingWindowAnimation default
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigStartingWindowAnimation01, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<startWindowTransitionAnimation enable=\"false\">"
        "<timing>"
        "<duration>200</duration>"
        "<curve name=\"linear\"></curve>"
        "</timing>"
        "<opacityStart>1</opacityStart>"
        "<opacityEnd>0</opacityEnd>"
        "</startWindowTransitionAnimation>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    EXPECT_EQ(ssm_->appWindowSceneConfig_.startingWindowAnimationConfig_.enabled_, false);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.startingWindowAnimationConfig_.duration_, 200);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.startingWindowAnimationConfig_.opacityStart_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.startingWindowAnimationConfig_.opacityEnd_, 0);
}

/**
 * @tc.name: ConfigStartingWindowAnimation02
 * @tc.desc: call ConfigStartingWindowAnimation default
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigStartingWindowAnimation02, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<startWindowTransitionAnimation enable=\"aaa\">"
        "<timing>"
        "<duration>200</duration>"
        "<curve name=\"linear\"></curve>"
        "</timing>"
        "<opacityStart>1</opacityStart>"
        "<opacityEnd>0</opacityEnd>"
        "</startWindowTransitionAnimation>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    EXPECT_EQ(ssm_->appWindowSceneConfig_.startingWindowAnimationConfig_.duration_, 200);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.startingWindowAnimationConfig_.opacityStart_, 1);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.startingWindowAnimationConfig_.opacityEnd_, 0);
}

/**
 * @tc.name: ConfigStartingWindowAnimation03
 * @tc.desc: call ConfigStartingWindowAnimation default
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigStartingWindowAnimation03, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<startWindowTransitionAnimation enable=\"false\">"
        "<timing>"
        "<duration>aaa</duration>"
        "<curve name=\"linear\"></curve>"
        "</timing>"
        "<opacityStart>aaa</opacityStart>"
        "<opacityEnd>aaa</opacityEnd>"
        "</startWindowTransitionAnimation>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    EXPECT_EQ(ssm_->appWindowSceneConfig_.startingWindowAnimationConfig_.enabled_, false);
}

/**
 * @tc.name: ConfigStartingWindowAnimation04
 * @tc.desc: call ConfigStartingWindowAnimation default
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigStartingWindowAnimation04, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<startWindowTransitionAnimation enable=\"false\">"
        "<timing>"
        "<duration>200 200</duration>"
        "<curve name=\"linear\"></curve>"
        "</timing>"
        "<opacityStart>1 1</opacityStart>"
        "<opacityEnd>0 1</opacityEnd>"
        "</startWindowTransitionAnimation>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    EXPECT_EQ(ssm_->appWindowSceneConfig_.startingWindowAnimationConfig_.enabled_, false);
}

/**
 * @tc.name: ConfigStartingWindowAnimation05
 * @tc.desc: call ConfigStartingWindowAnimation default
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigStartingWindowAnimation05, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<startWindowTransitionAnimation enable=\"false\">"
        "<timing>"
        "<duration>aaa aaa</duration>"
        "<curve name=\"linear\"></curve>"
        "</timing>"
        "<opacityStart>a a</opacityStart>"
        "<opacityEnd>a a</opacityEnd>"
        "</startWindowTransitionAnimation>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    EXPECT_EQ(ssm_->appWindowSceneConfig_.startingWindowAnimationConfig_.enabled_, false);
}

/**
 * @tc.name: ConfigSnapshotScale01
 * @tc.desc: call ConfigSnapshotScale and check the snapshotScale_.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigSnapshotScale01, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<snapshotScale>0.7</snapshotScale>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigSnapshotScale();
    EXPECT_EQ(ssm_->snapshotScale_, static_cast<float>(0.7));
}

/**
 * @tc.name: ConfigSnapshotScale02
 * @tc.desc: call ConfigSnapshotScale and check the snapshotScale_.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigSnapshotScale02, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<snapshotScale>0.7 0.7</snapshotScale>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigSnapshotScale();
    EXPECT_EQ(ssm_->snapshotScale_, 0.7f);
}

/**
 * @tc.name: ConfigSnapshotScale03
 * @tc.desc: call ConfigSnapshotScale and check the snapshotScale_.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigSnapshotScale03, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<snapshotScale>aaa</snapshotScale>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigSnapshotScale();
    EXPECT_EQ(ssm_->snapshotScale_, 0.7f);
}

/**
 * @tc.name: ConfigSnapshotScale04
 * @tc.desc: call ConfigSnapshotScale and check the snapshotScale_.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigSnapshotScale04, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<snapshotScale>-0.1</snapshotScale>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigSnapshotScale();
    EXPECT_EQ(ssm_->snapshotScale_, 0.7f);
}

/**
 * @tc.name: ConfigSnapshotScale05
 * @tc.desc: call ConfigSnapshotScale and check the snapshotScale_.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigSnapshotScale05, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<snapshotScale>1.5</snapshotScale>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigSnapshotScale();
    EXPECT_EQ(ssm_->snapshotScale_, 0.7f);
}

/**
 * @tc.name: ConfigAppDpiScale01
 * @tc.desc: call ConfigAppDpiScale when appDpiScaleConfig is not configured, keep default range.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigAppDpiScale01, TestSize.Level1)
{
    ssm_->SetMinDpiScale(0.8f);
    ssm_->SetMaxDpiScale(1.2f);
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<snapshotScale>0.7</snapshotScale>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigAppDpiScale();
    EXPECT_FLOAT_EQ(ssm_->GetMinDpiScale(), 0.8f);
    EXPECT_FLOAT_EQ(ssm_->GetMaxDpiScale(), 1.2f);
    ssm_->SetMinDpiScale(1.0f);
    ssm_->SetMaxDpiScale(1.0f);
}

/**
 * @tc.name: ConfigAppDpiScale02
 * @tc.desc: call ConfigAppDpiScale when enable is false, keep default range.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigAppDpiScale02, TestSize.Level1)
{
    ssm_->SetMinDpiScale(0.8f);
    ssm_->SetMaxDpiScale(1.2f);
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<appDpiScaleConfig enable=\"false\">"
        "<maxDpiScale>1.5</maxDpiScale>"
        "<minDpiScale>0.5</minDpiScale>"
        "</appDpiScaleConfig>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigAppDpiScale();
    EXPECT_FLOAT_EQ(ssm_->GetMinDpiScale(), 0.8f);
    EXPECT_FLOAT_EQ(ssm_->GetMaxDpiScale(), 1.2f);
    ssm_->SetMinDpiScale(1.0f);
    ssm_->SetMaxDpiScale(1.0f);
}

/**
 * @tc.name: ConfigAppDpiScale03
 * @tc.desc: call ConfigAppDpiScale with valid range, update min and max.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigAppDpiScale03, TestSize.Level1)
{
    ssm_->SetMinDpiScale(1.0f);
    ssm_->SetMaxDpiScale(1.0f);
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<appDpiScaleConfig enable=\"true\">"
        "<maxDpiScale>1.5</maxDpiScale>"
        "<minDpiScale>0.5</minDpiScale>"
        "</appDpiScaleConfig>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigAppDpiScale();
    EXPECT_FLOAT_EQ(ssm_->GetMinDpiScale(), 0.5f);
    EXPECT_FLOAT_EQ(ssm_->GetMaxDpiScale(), 1.5f);
    ssm_->SetMinDpiScale(1.0f);
    ssm_->SetMaxDpiScale(1.0f);
}

/**
 * @tc.name: ConfigAppDpiScale04
 * @tc.desc: call ConfigAppDpiScale when enable is invalid, still parse the range.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigAppDpiScale04, TestSize.Level1)
{
    ssm_->SetMinDpiScale(1.0f);
    ssm_->SetMaxDpiScale(1.0f);
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<appDpiScaleConfig enable=\"111\">"
        "<maxDpiScale>1.25</maxDpiScale>"
        "<minDpiScale>0.75</minDpiScale>"
        "</appDpiScaleConfig>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigAppDpiScale();
    EXPECT_FLOAT_EQ(ssm_->GetMinDpiScale(), 0.75f);
    EXPECT_FLOAT_EQ(ssm_->GetMaxDpiScale(), 1.25f);
    ssm_->SetMinDpiScale(1.0f);
    ssm_->SetMaxDpiScale(1.0f);
}

/**
 * @tc.name: ConfigAppDpiScale05
 * @tc.desc: call ConfigAppDpiScale with invalid maxDpiScale and minDpiScale items, keep current range.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigAppDpiScale05, TestSize.Level1)
{
    ssm_->SetMinDpiScale(0.8f);
    ssm_->SetMaxDpiScale(1.2f);
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<appDpiScaleConfig>"
        "<maxDpiScale>1.5 1.6</maxDpiScale>"
        "<minDpiScale>aaa</minDpiScale>"
        "</appDpiScaleConfig>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigAppDpiScale();
    EXPECT_FLOAT_EQ(ssm_->GetMinDpiScale(), 0.8f);
    EXPECT_FLOAT_EQ(ssm_->GetMaxDpiScale(), 1.2f);
    ssm_->SetMinDpiScale(1.0f);
    ssm_->SetMaxDpiScale(1.0f);
}

/**
 * @tc.name: ConfigAppDpiScale06
 * @tc.desc: call ConfigAppDpiScale with zero maxDpiScale and minDpiScale, keep current range.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigAppDpiScale06, TestSize.Level1)
{
    ssm_->SetMinDpiScale(0.8f);
    ssm_->SetMaxDpiScale(1.2f);
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<appDpiScaleConfig enable=\"true\">"
        "<maxDpiScale>0</maxDpiScale>"
        "<minDpiScale>0</minDpiScale>"
        "</appDpiScaleConfig>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigAppDpiScale();
    EXPECT_FLOAT_EQ(ssm_->GetMinDpiScale(), 0.8f);
    EXPECT_FLOAT_EQ(ssm_->GetMaxDpiScale(), 1.2f);
    ssm_->SetMinDpiScale(1.0f);
    ssm_->SetMaxDpiScale(1.0f);
}

/**
 * @tc.name: ConfigAppDpiScale07
 * @tc.desc: call ConfigAppDpiScale when minDpiScale is greater than maxDpiScale, keep current range.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigAppDpiScale07, TestSize.Level1)
{
    ssm_->SetMinDpiScale(0.8f);
    ssm_->SetMaxDpiScale(1.2f);
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<appDpiScaleConfig enable=\"true\">"
        "<maxDpiScale>1.0</maxDpiScale>"
        "<minDpiScale>2.0</minDpiScale>"
        "</appDpiScaleConfig>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigAppDpiScale();
    EXPECT_FLOAT_EQ(ssm_->GetMinDpiScale(), 0.8f);
    EXPECT_FLOAT_EQ(ssm_->GetMaxDpiScale(), 1.2f);
    ssm_->SetMinDpiScale(1.0f);
    ssm_->SetMaxDpiScale(1.0f);
}

/**
 * @tc.name: ConfigAppDpiScale08
 * @tc.desc: call ConfigAppDpiScale when only minDpiScale is configured, keep current max.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigAppDpiScale08, TestSize.Level1)
{
    ssm_->SetMinDpiScale(1.0f);
    ssm_->SetMaxDpiScale(1.0f);
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<appDpiScaleConfig enable=\"true\">"
        "<minDpiScale>0.5</minDpiScale>"
        "</appDpiScaleConfig>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigAppDpiScale();
    EXPECT_FLOAT_EQ(ssm_->GetMinDpiScale(), 0.5f);
    EXPECT_FLOAT_EQ(ssm_->GetMaxDpiScale(), 1.0f);
    ssm_->SetMinDpiScale(1.0f);
    ssm_->SetMaxDpiScale(1.0f);
}

/**
 * @tc.name: ConfigAppDpiScale09
 * @tc.desc: call ConfigAppDpiScale when only maxDpiScale is configured, keep current min.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigAppDpiScale09, TestSize.Level1)
{
    ssm_->SetMinDpiScale(1.0f);
    ssm_->SetMaxDpiScale(1.0f);
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<appDpiScaleConfig enable=\"true\">"
        "<maxDpiScale>1.5</maxDpiScale>"
        "</appDpiScaleConfig>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigAppDpiScale();
    EXPECT_FLOAT_EQ(ssm_->GetMinDpiScale(), 1.0f);
    EXPECT_FLOAT_EQ(ssm_->GetMaxDpiScale(), 1.5f);
    ssm_->SetMinDpiScale(1.0f);
    ssm_->SetMaxDpiScale(1.0f);
}

/**
 * @tc.name: ConfigAppDpiScale10
 * @tc.desc: call ConfigAppDpiScale with non-float maxDpiScale and multi-value minDpiScale, keep current range.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigAppDpiScale10, TestSize.Level1)
{
    ssm_->SetMinDpiScale(0.8f);
    ssm_->SetMaxDpiScale(1.2f);
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<appDpiScaleConfig enable=\"true\">"
        "<maxDpiScale>aaa</maxDpiScale>"
        "<minDpiScale>0.5 0.6</minDpiScale>"
        "</appDpiScaleConfig>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigAppDpiScale();
    EXPECT_FLOAT_EQ(ssm_->GetMinDpiScale(), 0.8f);
    EXPECT_FLOAT_EQ(ssm_->GetMaxDpiScale(), 1.2f);
    ssm_->SetMinDpiScale(1.0f);
    ssm_->SetMaxDpiScale(1.0f);
}

/**
 * @tc.name: ConfigSystemUIStatusBar01
 * @tc.desc: call ConfigSystemUIStatusBar default.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigSystemUIStatusBar01, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<systemUIStatusBar>"
        "<showInLandscapeMode>1</showInLandscapeMode>"
        "<immersiveStatusBarBgColor>#4c000000</immersiveStatusBarBgColor>"
        "<immersiveStatusBarContentColor>#ffffee</immersiveStatusBarContentColor>"
        "</systemUIStatusBar>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    sptr<SceneSessionManager> sceneSessionManager = sptr<SceneSessionManager>::MakeSptr();
    sceneSessionManager->ConfigWindowSceneXml();
    ASSERT_EQ(sceneSessionManager->appWindowSceneConfig_.systemUIStatusBarConfig_.showInLandscapeMode_, 1);
    ASSERT_STREQ(sceneSessionManager->appWindowSceneConfig_.systemUIStatusBarConfig_.immersiveStatusBarBgColor_.c_str(),
                 "#4c000000");
    ASSERT_STREQ(
        sceneSessionManager->appWindowSceneConfig_.systemUIStatusBarConfig_.immersiveStatusBarContentColor_.c_str(),
        "#ffffee");
}

/**
 * @tc.name: ConfigFreeMultiWindowForDefaultDragResizeType01
 * @tc.desc: call ConfigFreeMultiWindow and check the defaultDragResizeType_ default value.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigFreeMultiWindowForDefaultDragResizeType01, TestSize.Level1)
{
    ssm_->systemConfig_.freeMultiWindowConfig_.defaultDragResizeType_ = DragResizeType::RESIZE_TYPE_UNDEFINED;
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigFreeMultiWindow();
    EXPECT_EQ(ssm_->systemConfig_.freeMultiWindowConfig_.defaultDragResizeType_, DragResizeType::RESIZE_TYPE_UNDEFINED);
}

/**
 * @tc.name: ConfigFreeMultiWindowForDefaultDragResizeType02
 * @tc.desc: call ConfigFreeMultiWindow and check the defaultDragResizeType_ invalid string value.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigFreeMultiWindowForDefaultDragResizeType02, TestSize.Level1)
{
    ssm_->systemConfig_.freeMultiWindowConfig_.defaultDragResizeType_ = DragResizeType::RESIZE_TYPE_UNDEFINED;
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<freeMultiWindow enable=\"true\">"
        "<defaultDragResizeType>na</defaultDragResizeType>"
        "</freeMultiWindow>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigFreeMultiWindow();
    EXPECT_EQ(ssm_->systemConfig_.freeMultiWindowConfig_.defaultDragResizeType_, DragResizeType::RESIZE_TYPE_UNDEFINED);
}

/**
 * @tc.name: ConfigFreeMultiWindowForDefaultDragResizeType03
 * @tc.desc: call ConfigFreeMultiWindow and check the defaultDragResizeType_ invalid int value.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigFreeMultiWindowForDefaultDragResizeType03, TestSize.Level1)
{
    ssm_->systemConfig_.freeMultiWindowConfig_.defaultDragResizeType_ = DragResizeType::RESIZE_TYPE_UNDEFINED;
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<freeMultiWindow enable=\"true\">"
        "<defaultDragResizeType>-2</defaultDragResizeType>"
        "</freeMultiWindow>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigFreeMultiWindow();
    EXPECT_EQ(ssm_->systemConfig_.freeMultiWindowConfig_.defaultDragResizeType_, DragResizeType::RESIZE_TYPE_UNDEFINED);
}

/**
 * @tc.name: ConfigFreeMultiWindowForDefaultDragResizeType04
 * @tc.desc: call ConfigFreeMultiWindow and check the defaultDragResizeType_ exceeding the max value.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigFreeMultiWindowForDefaultDragResizeType04, TestSize.Level1)
{
    ssm_->systemConfig_.freeMultiWindowConfig_.defaultDragResizeType_ = DragResizeType::RESIZE_TYPE_UNDEFINED;
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<freeMultiWindow enable=\"true\">"
        "<defaultDragResizeType>999999</defaultDragResizeType>"
        "</freeMultiWindow>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigFreeMultiWindow();
    EXPECT_EQ(ssm_->systemConfig_.freeMultiWindowConfig_.defaultDragResizeType_, DragResizeType::RESIZE_TYPE_UNDEFINED);
}

/**
 * @tc.name: ConfigFreeMultiWindowForDefaultDragResizeType05
 * @tc.desc: call ConfigFreeMultiWindow and check the defaultDragResizeType_ valid value.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigFreeMultiWindowForDefaultDragResizeType05, TestSize.Level1)
{
    ssm_->systemConfig_.freeMultiWindowConfig_.defaultDragResizeType_ = DragResizeType::RESIZE_TYPE_UNDEFINED;
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<freeMultiWindow enable=\"true\">"
        "<defaultDragResizeType>2</defaultDragResizeType>"
        "</freeMultiWindow>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigFreeMultiWindow();
    EXPECT_EQ(ssm_->systemConfig_.freeMultiWindowConfig_.defaultDragResizeType_, DragResizeType::RESIZE_WHEN_DRAG_END);
}

/**
 * @tc.name: ConfigFreeMultiWindow
 * @tc.desc: call ConfigFreeMultiWindow.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigFreeMultiWindowTest, TestSize.Level1)
{
    ssm_->systemConfig_.freeMultiWindowConfig_.defaultDragResizeType_ = DragResizeType::RESIZE_TYPE_UNDEFINED;
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<freeMultiWindow enable=\"true\">"
        "<windowEffect>"
        "<appWindows>"
        "<shadow>"
        "<focused>"
        "<elevation>0</elevation>"
        "<offsetX>1</offsetX>"
        "<offsetY>2</offsetY>"
        "<radius>0.5</radius>"
        "</focused>"
        "<unfocused>"
        "<elevation>0</elevation>"
        "<color>#000000</color>"
        "<offsetX>1</offsetX>"
        "<offsetY>1</offsetY>"
        "<alpha>0</alpha>"
        "<radius>0.5</radius>"
        "</unfocused>"
        "</shadow>"
        "<shadowDark>"
        "<focused>"
        "<elevation>0</elevation>"
        "<offsetX>1</offsetX>"
        "<offsetY>2</offsetY>"
        "</focused>"
        "<unfocused>"
        "<elevation>0</elevation>"
        "<color>#000000</color>"
        "<offsetX>1</offsetX>"
        "<offsetY>1</offsetY>"
        "<alpha>0</alpha>"
        "<radius>0.5</radius>"
        "</unfocused>"
        "</shadowDark>"
        "</appWindows>"
        "</windowEffect>"
        "</freeMultiWindow>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigFreeMultiWindow();
    // freeMultiWindow windowEffect
    auto windowEffect = ssm_->systemConfig_.freeMultiWindowConfig_.appWindowSceneConfig_;
    
    EXPECT_FLOAT_EQ(windowEffect.focusedShadow_.alpha_, 0);
    EXPECT_FLOAT_EQ(windowEffect.focusedShadow_.offsetX_, 1);
    EXPECT_FLOAT_EQ(windowEffect.focusedShadow_.offsetY_, 2);
    EXPECT_FLOAT_EQ(windowEffect.focusedShadow_.radius_, 0.5);
    EXPECT_FLOAT_EQ(windowEffect.unfocusedShadow_.alpha_, 0);
    EXPECT_FLOAT_EQ(windowEffect.unfocusedShadow_.offsetX_, 1);
    EXPECT_FLOAT_EQ(windowEffect.unfocusedShadow_.offsetY_, 1);
    EXPECT_FLOAT_EQ(windowEffect.unfocusedShadow_.radius_, 0.5);
}

/**
 * @tc.name: ConfigFreeMultiWindow2
 * @tc.desc: call ConfigFreeMultiWindow2.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigFreeMultiWindowTest2, TestSize.Level1)
{
    ssm_->systemConfig_.freeMultiWindowConfig_.defaultDragResizeType_ = DragResizeType::RESIZE_TYPE_UNDEFINED;
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<windowEffect>"
        "<appWindows>"
        "<shadow>"
        "<focused>"
        "<elevation>0</elevation>"
        "<offsetX>1</offsetX>"
        "<offsetY>2</offsetY>"
        "<radius>40</radius>"
        "<alpha>1</alpha>"
        "</focused>"
        "<unfocused>"
        "<elevation>0</elevation>"
        "<color>#000000</color>"
        "<offsetX>1</offsetX>"
        "<offsetY>1</offsetY>"
        "<alpha>0</alpha>"
        "<radius>20</radius>"
        "</unfocused>"
        "</shadow>"
        "</appWindows>"
        "</windowEffect>"
        "<freeMultiWindow enable=\"true\">"
        "</freeMultiWindow>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigFreeMultiWindow();
    // freeMultiWindow windowEffect
    auto windowEffect = ssm_->systemConfig_.freeMultiWindowConfig_.appWindowSceneConfig_;
    
    EXPECT_FLOAT_EQ(windowEffect.focusedShadow_.alpha_, 1);
    EXPECT_FLOAT_EQ(windowEffect.focusedShadow_.offsetX_, 1);
    EXPECT_FLOAT_EQ(windowEffect.focusedShadow_.offsetY_, 2);
    EXPECT_FLOAT_EQ(windowEffect.focusedShadow_.radius_, 40);
    EXPECT_FLOAT_EQ(windowEffect.unfocusedShadow_.alpha_, 0);
    EXPECT_FLOAT_EQ(windowEffect.unfocusedShadow_.offsetX_, 1);
    EXPECT_FLOAT_EQ(windowEffect.unfocusedShadow_.offsetY_, 1);
    EXPECT_FLOAT_EQ(windowEffect.unfocusedShadow_.radius_, 20);
}

/**
 * @tc.name: LoadFreeMultiWindowConfigTest
 * @tc.desc: call LoadFreeMultiWindowConfig
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, LoadFreeMultiWindowConfigTest, TestSize.Level1)
{
    ssm_->systemConfig_.freeMultiWindowConfig_.defaultDragResizeType_ = DragResizeType::RESIZE_TYPE_UNDEFINED;
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<windowEffect>"
        "<appWindows>"
        "<shadow>"
        "<focused>"
        "<elevation>0</elevation>"
        "<alpha>1</alpha>"
        "<offsetX>2</offsetX>"
        "<offsetY>2</offsetY>"
        "<radius>0</radius>"
        "</focused>"
        "<unfocused>"
        "<elevation>0</elevation>"
        "<color>#000000</color>"
        "<offsetX>2</offsetX>"
        "<offsetY>2</offsetY>"
        "<alpha>1</alpha>"
        "<radius>0</radius>"
        "</unfocused>"
        "</shadow>"
        "<shadowDark>"
        "<focused>"
        "<elevation>0</elevation>"
        "<offsetX>2</offsetX>"
        "<offsetY>2</offsetY>"
        "</focused>"
        "<unfocused>"
        "<elevation>0</elevation>"
        "<color>#000000</color>"
        "<offsetX>2</offsetX>"
        "<offsetY>2</offsetY>"
        "<alpha>0</alpha>"
        "<radius>0.5</radius>"
        "</unfocused>"
        "</shadowDark>"
        "</appWindows>"
        "</windowEffect>"
        "<freeMultiWindow enable=\"true\">"
        "<windowEffect>"
        "<appWindows>"
        "<shadow>"
        "<focused>"
        "<elevation>0</elevation>"
        "<color>#000000</color>"
        "<alpha>0</alpha>"
        "<offsetX>3</offsetX>"
        "<offsetY>3</offsetY>"
        "<radius>0.5</radius>"
        "</focused>"
        "<unfocused>"
        "<elevation>0</elevation>"
        "<color>#000000</color>"
        "<offsetX>3</offsetX>"
        "<offsetY>3</offsetY>"
        "<alpha>0</alpha>"
        "<radius>0.5</radius>"
        "</unfocused>"
        "</shadow>"
        "<shadowDark>"
        "<focused>"
        "<elevation>0</elevation>"
        "<offsetX>3</offsetX>"
        "<offsetY>3</offsetY>"
        "<radius>0.5</radius>"
        "</focused>"
        "<unfocused>"
        "<elevation>0</elevation>"
        "<color>#000000</color>"
        "<offsetX>3</offsetX>"
        "<offsetY>3</offsetY>"
        "<alpha>0</alpha>"
        "<radius>0.5</radius>"
        "</unfocused>"
        "</shadowDark>"
        "</appWindows>"
        "</windowEffect>"
        "</freeMultiWindow>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigFreeMultiWindow();
    ASSERT_EQ(ssm_->systemConfig_.freeMultiWindowSupport_, true);
    // load windowEffect
    ssm_->LoadFreeMultiWindowConfig(false);
    EXPECT_FLOAT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.offsetX_, 2);
    EXPECT_FLOAT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.offsetY_, 2);
    EXPECT_FLOAT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.alpha_, 1);
    EXPECT_FLOAT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.radius_, 0);
    EXPECT_FLOAT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.alpha_, 1);
    EXPECT_FLOAT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.offsetX_, 2);
    EXPECT_FLOAT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.offsetY_, 2);
    EXPECT_FLOAT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.radius_, 0);

    // load FreeMultiWindow windowEffect config
    ssm_->LoadFreeMultiWindowConfig(true);
    EXPECT_FLOAT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.alpha_, 0);
    EXPECT_FLOAT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.offsetX_, 3);
    EXPECT_FLOAT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.offsetY_, 3);
    EXPECT_FLOAT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.radius_, 0.5);
    EXPECT_FLOAT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.alpha_, 0);
    EXPECT_FLOAT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.offsetX_, 3);
    EXPECT_FLOAT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.offsetY_, 3);
    EXPECT_FLOAT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.radius_, 0.5);
}

/**
 * @tc.name: LoadFreeMultiWindowConfigTest02
 * @tc.desc: call LoadFreeMultiWindowConfig
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, LoadFreeMultiWindowConfigTest02, TestSize.Level1)
{
    ssm_->systemConfig_.freeMultiWindowConfig_.defaultDragResizeType_ = DragResizeType::RESIZE_TYPE_UNDEFINED;
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<windowEffect>"
        "<appWindows>"
        "</appWindows>"
        "</windowEffect>"
        "<freeMultiWindow enable=\"true\">"
        "<windowEffect>"
        "<appWindows>"
        "<shadow>"
        "<focused>"
        "<elevation>0</elevation>"
        "<color>#F0900CE2</color>"
        "<alpha>0</alpha>"
        "<offsetX>3</offsetX>"
        "<offsetY>3</offsetY>"
        "<radius>0.5</radius>"
        "</focused>"
        "<unfocused>"
        "<elevation>0</elevation>"
        "<color>#F0E2BE0C</color>"
        "<offsetX>3</offsetX>"
        "<offsetY>3</offsetY>"
        "<alpha>0</alpha>"
        "<radius>0.5</radius>"
        "</unfocused>"
        "</shadow>"
        "</appWindows>"
        "</windowEffect>"
        "</freeMultiWindow>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigFreeMultiWindow();
    ASSERT_EQ(ssm_->systemConfig_.freeMultiWindowSupport_, true);
    // load windowEffect
    ssm_->LoadFreeMultiWindowConfig(false);
    ASSERT_FLOAT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.alpha_, 0);
    ASSERT_FLOAT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.offsetX_, 0);
    ASSERT_FLOAT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.offsetY_, 0);
    ASSERT_FLOAT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.radius_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.focusedShadow_.color_, "#00000000");
    ASSERT_FLOAT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.radius_, 0);
    ASSERT_FLOAT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.alpha_, 0);
    ASSERT_FLOAT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.offsetX_, 0);
    ASSERT_FLOAT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.offsetY_, 0);
    EXPECT_EQ(ssm_->appWindowSceneConfig_.unfocusedShadow_.color_, "#00000000");
}

/**
 * @tc.name: ConfigSingleHandBackgroundLayout01
 * @tc.desc: call ConfigSingleHandBackgroundLayout
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigSingleHandBackgroundLayout01, TestSize.Level1)
{
    std::string xmlStr = "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
            "<singleHandBackgroundLayout enable=\"true\">"
                "<singleHandBackgroundSettingButton>"
                    "<posX>423</posX>"
                    "<posY>35</posY>"
                    "<width>20</width>"
                    "<height>20</height>"
                "</singleHandBackgroundSettingButton>"
                "<isSettingButtonMirror enable=\"true\"/>"
                "<textContainerWidth>90</textContainerWidth>"
                "<singleHandBackgroundTitle>"
                    "<posX>0</posX>"
                    "<posY>29</posY>"
                    "<width>200</width>"
                    "<height>30</height>"
                    "<fontSize>16</fontSize>"
                    "<minFontSize>12</minFontSize>"
                    "<maxLines>1</maxLines>"
                    "<textAlign>0</textAlign>"
                    "<marginBottom>10</marginBottom>"
                    "<maxFontScale>default:1.15,fr:1.0</maxFontScale>"
                "</singleHandBackgroundTitle>"
                "<singleHandBackgroundContent>"
                    "<posX>0</posX>"
                    "<posY>39</posY>"
                    "<width>300</width>"
                    "<height>30</height>"
                    "<fontSize>16</fontSize>"
                    "<minFontSize>12</minFontSize>"
                    "<maxLines>2</maxLines>"
                    "<textAlign>0</textAlign>"
                    "<marginBottom>10</marginBottom>"
                    "<maxFontScale>default:1.15,es:1.0</maxFontScale>"
                "</singleHandBackgroundContent>"
                "<singleHandBackgroundIssueText>"
                    "<posX>0</posX>"
                    "<posY>31</posY>"
                    "<width>335</width>"
                    "<height>30</height>"
                    "<fontSize>16</fontSize>"
                    "<minFontSize>12</minFontSize>"
                    "<maxLines>1</maxLines>"
                    "<textAlign>0</textAlign>"
                    "<marginBottom>10</marginBottom>"
                    "<maxFontScale>default:1.0,zh-Hans:1.45</maxFontScale>"
                "</singleHandBackgroundIssueText>"
            "</singleHandBackgroundLayout>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.isCustomLayout, true);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.settingButtonRect.posX_, 423);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.settingButtonRect.posY_, 35);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.settingButtonRect.width_, 20);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.settingButtonRect.height_, 20);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.isSettingButtonMirror, true);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.textContainerWidth, 90);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.title.posX, 0);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.title.posY, 29);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.title.width, 200);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.title.height, 30);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.title.fontSize, 16);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.title.minFontSize, 12);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.title.maxLines, 1);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.title.textAlign, 0);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.title.marginBottom, 10);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.title.maxFontScale, "default:1.15,fr:1.0");
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.content.posX, 0);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.content.posY, 39);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.content.width, 300);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.content.height, 30);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.content.fontSize, 16);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.content.minFontSize, 12);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.content.maxLines, 2);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.content.textAlign, 0);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.content.marginBottom, 10);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.content.maxFontScale, "default:1.15,es:1.0");
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.issueText.posX, 0);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.issueText.posY, 31);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.issueText.width, 335);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.issueText.height, 30);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.issueText.fontSize, 16);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.issueText.minFontSize, 12);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.issueText.maxLines, 1);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.issueText.textAlign, 0);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.issueText.marginBottom, 10);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.issueText.maxFontScale, "default:1.0,zh-Hans:1.45");
}

/**
 * @tc.name: ConfigSingleHandBackgroundLayout02
 * @tc.desc: call ConfigSingleHandBackgroundLayout
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigSingleHandBackgroundLayout02, TestSize.Level1)
{
    std::string xmlStr = "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
            "<singleHandBackgroundLayout enable=\"true\">"
                "<singleHandBackgroundSettingButton>"
                    "<posX>423.1</posX>"
                    "<posY>35.1</posY>"
                    "<width>20.1</width>"
                    "<height>20.1</height>"
                "</singleHandBackgroundSettingButton>"
                "<isSettingButtonMirror enable=\"false\"/>"
                "<textContainerWidth>90.1</textContainerWidth>"
                "<singleHandBackgroundTitle>20</singleHandBackgroundTitle>"
                "<singleHandBackgroundContent>"
                    "<posX>1.2</posX>"
                    "<posY>39.9</posY>"
                    "<width>300.2</width>"
                    "<height>30.5</height>"
                    "<fontSize>16.5</fontSize>"
                    "<minFontSize>12.3</minFontSize>"
                    "<maxLines>2.6</maxLines>"
                    "<textAlign>2.5</textAlign>"
                    "<marginBottom>10.5</marginBottom>"
                "</singleHandBackgroundContent>"
                "<singleHandBackgroundIssueText>"
                    "<posX>5 5</posX>"
                    "<posY>35 35</posY>"
                    "<width>340 340</width>"
                    "<height>35 35</height>"
                    "<fontSize>20 20</fontSize>"
                    "<minFontSize>15 15</minFontSize>"
                    "<maxLines>3 3</maxLines>"
                    "<textAlign>2 2</textAlign>"
                    "<marginBottom>11 11</marginBottom>"
                    "<maxFontScale>default:1.0,zh-Hans:1.45</maxFontScale>"
                "</singleHandBackgroundIssueText>"
            "</singleHandBackgroundLayout>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.isCustomLayout, true);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.settingButtonRect.posX_, 423.1);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.settingButtonRect.posY_, 35.1);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.settingButtonRect.width_, 20.1);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.settingButtonRect.height_, 20.1);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.isSettingButtonMirror, false);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.textContainerWidth, 90.1);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.content.posX, 1.2);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.content.posY, 39.9);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.content.width, 300.2);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.content.height, 30.5);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.content.fontSize, 16.5);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.content.minFontSize, 12.3);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.content.maxLines, 2.6);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.content.textAlign, 2.5);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.content.marginBottom, 10.5);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.content.maxFontScale, "1");
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.issueText.posX, 5);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.issueText.posY, 35);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.issueText.width, 340);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.issueText.height, 35);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.issueText.fontSize, 20);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.issueText.minFontSize, 15);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.issueText.maxLines, 3);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.issueText.textAlign, 2);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.issueText.marginBottom, 11);
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.issueText.maxFontScale, "default:1.0,zh-Hans:1.45");
}

/**
 * @tc.name: ConfigSingleHandBackgroundLayout03
 * @tc.desc: call ConfigSingleHandBackgroundLayout
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigSingleHandBackgroundLayout03, TestSize.Level1)
{
    std::string xmlStr = "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
            "<singleHandBackgroundLayout enable=\"true\">"
                "<singleHandBackgroundSettingButton>"
                    "<posX>450 450</posX>"
                    "<posY>60 60</posY>"
                    "<width>22 22</width>"
                    "<height>23 23</height>"
                "</singleHandBackgroundSettingButton>"
            "</singleHandBackgroundLayout>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.isCustomLayout, true);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.settingButtonRect.posX_, 450);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.settingButtonRect.posY_, 60);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.settingButtonRect.width_, 22);
    ASSERT_NE(ssm_->singleHandBackgroundLayoutConfig_.settingButtonRect.height_, 23);
}

/**
 * @tc.name: ConfigSingleHandBackgroundLayout04
 * @tc.desc: call ConfigSingleHandBackgroundLayout
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigSingleHandBackgroundLayout04, TestSize.Level1)
{
    std::string xmlStr = "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
            "<singleHandBackgroundLayout enable=\"true\">"
                "<singleHandBackgroundSettingButton>20</singleHandBackgroundSettingButton>"
            "</singleHandBackgroundLayout>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    ssm_->ConfigWindowSceneXml();
    ssm_->GetSingleHandBackgroundLayoutConfig();
    ASSERT_EQ(ssm_->singleHandBackgroundLayoutConfig_.isCustomLayout, true);
}

/**
 * @tc.name: Init
 * @tc.desc: SceneSessionManager init
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, Init, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ssm_->Init();
    ssm_->RegisterAppListener();
    EXPECT_FALSE(g_logMsg.find("appMgrClient is nullptr.") != std::string::npos);
    
    ssm_->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    ssm_->Init();
    EXPECT_TRUE(g_logMsg.find("SSM init success.") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: RegisterBrightnessDataChangeListener
 * @tc.desc: SceneSessionManager RegisterBrightnessDataChangeListener
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, RegisterBrightnessDataChangeListener, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ssm_->RegisterBrightnessDataChangeListener();
    EXPECT_TRUE(g_logMsg.find("RegisterBrightnessDataChangeListener") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: UnregisterBrightnessDataChangeListener
 * @tc.desc: SceneSessionManager UnregisterBrightnessDataChangeListener
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, UnregisterBrightnessDataChangeListener, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ssm_->UnregisterBrightnessDataChangeListener();
    EXPECT_TRUE(g_logMsg.find("UnregisterBrightnessDataChangeListener") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 *@tc.name: HandleUserSwitching
 *@tc.desc: SceneSesionManager HandleUserSwitching
 *@tc.type: FUNC
*/
HWTEST_F(SceneSessionManagerTest2, HandleUserSwitching, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    ssm_->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    ssm_->HandleUserSwitching(true);
    EXPECT_TRUE(g_logMsg.find("taskScheduler is nullptr") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: LoadWindowSceneXml
 * @tc.desc: SceneSesionManager load window scene xml
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, LoadWindowSceneXml, TestSize.Level1)
{
    ssm_->LoadWindowSceneXml();
    ssm_->ConfigWindowSceneXml();
    ssm_->SetEnableInputEvent(true);
    ssm_->SetEnableInputEvent(false);
    EXPECT_EQ(ssm_->IsInputEventEnabled(), false);
}

/**
 * @tc.name: UpdateRecoveredSessionInfo
 * @tc.desc: SceneSessionManager load window scene xml
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, UpdateRecoveredSessionInfo, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    std::vector<int32_t> recoveredPersistentIds;
    ssm_->UpdateRecoveredSessionInfo(recoveredPersistentIds);
    recoveredPersistentIds.push_back(0);
    ssm_->UpdateRecoveredSessionInfo(recoveredPersistentIds);
    SessionInfo info;
    info.abilityName_ = "test1";
    info.bundleName_ = "test2";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    ssm_->sceneSessionMap_.insert({ 0, sceneSession });
    ssm_->UpdateRecoveredSessionInfo(recoveredPersistentIds);
    ssm_->sceneSessionMap_.erase(0);
}

/**
 * @tc.name: UpdateRecoveredSessionInfo02
 * @tc.desc: Test if failRecoverPersistentSet exist or not exist
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, UpdateRecoveredSessionInfo02, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);
    std::vector<int32_t> recoveredPersistentIds;
    recoveredPersistentIds.push_back(0);
    recoveredPersistentIds.push_back(1);
    SessionInfo info;
    info.abilityName_ = "UpdateRecoveredSessionInfo02";
    info.bundleName_ = "SceneSessionManagerTest2";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    ssm_->failRecoveredPersistentIdSet_.insert(0);
    ssm_->sceneSessionMap_.insert({ 1, sceneSession });
    ssm_->UpdateRecoveredSessionInfo(recoveredPersistentIds);
    EXPECT_FALSE(g_logMsg.find("Session is nullptr,") != std::string::npos);
    LOG_SetCallback(nullptr);
    ssm_->failRecoveredPersistentIdSet_.erase(0);
    ssm_->sceneSessionMap_.erase(1);
}

/**
 * @tc.name: NotifyCreateSubSession
 * @tc.desc: Test if createSubSessionFuncMap_ exist
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, NotifyCreateSubSession, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_NE(ssm_, nullptr);
    SessionInfo info;
    info.abilityName_ = "NotifyCreateSubSession";
    info.bundleName_ = "SceneSessionManagerTest2";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    NotifyCreateSubSessionFunc func;
    ssm_->createSubSessionFuncMap_.insert({ 1, func });
    ssm_->NotifyCreateSubSession(1, sceneSession, 256);
    EXPECT_FALSE(g_logMsg.find("SubSession is nullptr") != std::string::npos);
    LOG_SetCallback(nullptr);
    ssm_->createSubSessionFuncMap_.erase(1);
}

/**
 * @tc.name: SetSessionContinueState
 * @tc.desc: SceneSesionManager set session continue state
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, SetSessionContinueState, TestSize.Level1)
{
    MessageParcel* data = new MessageParcel();
    sptr<IRemoteObject> token = data->ReadRemoteObject();
    auto continueState = static_cast<ContinueState>(data->ReadInt32());
    WSError result02 = ssm_->SetSessionContinueState(nullptr, continueState);
    WSError result01 = ssm_->SetSessionContinueState(token, continueState);
    EXPECT_EQ(result02, WSError::WS_ERROR_INVALID_PARAM);
    EXPECT_EQ(result01, WSError::WS_ERROR_INVALID_PARAM);
    delete data;
}

/**
 * @tc.name: SetSessionContinueState002
 * @tc.desc: SceneSesionManager set session continue state
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, SetSessionContinueState002, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    MessageParcel* data = new MessageParcel();
    sptr<IRemoteObject> token = data->ReadRemoteObject();
    auto continueState = static_cast<ContinueState>(0);
    SessionInfo info;
    info.abilityName_ = "test1";
    info.bundleName_ = "test2";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    ssm_->sceneSessionMap_.insert({ 1000, sceneSession });
    ssm_->SetSessionContinueState(token, continueState);
    EXPECT_TRUE(g_logMsg.find("in") != std::string::npos);
    LOG_SetCallback(nullptr);
    delete data;
}

/**
 * @tc.name: StartWindowInfoReportLoop
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, StartWindowInfoReportLoop, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    ssm_->StartWindowInfoReportLoop();
    ssm_->eventHandler_ = nullptr;
    ssm_->StartWindowInfoReportLoop();
    ssm_->isReportTaskStart_ = true;
    ssm_->StartWindowInfoReportLoop();
}

/**
 * @tc.name: GetFocusWindowInfo
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, GetFocusWindowInfo, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    FocusChangeInfo info;
    ssm_->GetFocusWindowInfo(info);
}

/**
 * @tc.name: GetFocusWindowInfo
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, GetFocusWindowInfo2, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    FocusChangeInfo fcinfo;
    ssm_->GetFocusWindowInfo(fcinfo);

    SessionInfo info;
    info.abilityName_ = "BackgroundTask02";
    info.bundleName_ = "BackgroundTask02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ssm_->sceneSessionMap_.insert({ 0, sceneSession });
    ssm_->GetFocusWindowInfo(fcinfo);
}

/**
 * @tc.name: GetFocusWindowInfoByAbilityToken_SACalling
 * @tc.desc: Test function GetFocusWindowInfoByAbilityToken
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, GetFocusWindowInfoByAbilityToken_SACalling, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    ssm_->sceneSessionMap_.clear();
    MockAccesstokenKit::MockIsSACalling(false);
    FocusChangeInfo info;
    sptr<IRemoteObject> token;
    ssm_->GetFocusWindowInfoByAbilityToken(info, token);
    EXPECT_EQ(focusInfo.windowId_, INVALID_WINDOW_ID);
    MockAccesstokenKit::MockIsSACalling(true);
}

/**
 * @tc.name: GetFocusWindowInfoByAbilityToken
 * @tc.desc: Test function GetFocusWindowInfoByAbilityToken
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, GetFocusWindowInfoByAbilityToken, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    ssm_->sceneSessionMap_.clear();
    SessionInfo info;
    info.abilityName_ = "GetFocusWindowInfoByAbilityToken";
    info.bundleName_ = "GetFocusWindowInfoByAbilityToken";
    FocusChangeInfo focusInfo{};
    sptr<IRemoteObject> token = sptr<IRemoteObjectMocker>::MakeSptr();

    sptr<SceneSession> sceneSession = nullptr;
    ssm_->sceneSessionMap_.insert({ 1, sceneSession });
    ssm_->GetFocusWindowInfoByAbilityToken(focusInfo, token);
    EXPECT_EQ(focusInfo.windowId_, INVALID_WINDOW_ID);

    sptr<SceneSession> sceneSession1 = sptr<SceneSession>::MakeSptr(info, nullptr);
    ssm_->sceneSessionMap_.insert({ 2, sceneSession1 });
    ssm_->GetFocusWindowInfoByAbilityToken(focusInfo, token);
    EXPECT_EQ(focusInfo.windowId_, INVALID_WINDOW_ID);

    sceneSession1->SetAbilityToken(token);
    sceneSession1->property_->SetDisplayId(DISPLAY_ID_INVALID);
    ssm_->GetFocusWindowInfoByAbilityToken(focusInfo, token);
    EXPECT_EQ(focusInfo.windowId_, INVALID_WINDOW_ID);

    ssm_->windowFocusController_->AddFocusGroup(0, 0, DisplayGroupType::DEFAULT);
    sceneSession1->property_->SetDisplayId(DEFAULT_DISPLAY_ID);
    auto focusGroup = ssm_->windowFocusController_->GetFocusGroup(DEFAULT_DISPLAY_ID);
    sceneSession1->property_->SetPersistentId(2);
    focusGroup->SetFocusedSessionId(1);
    ssm_->GetFocusWindowInfoByAbilityToken(focusInfo, token);
    EXPECT_EQ(focusInfo.windowId_, INVALID_WINDOW_ID);

    focusGroup->SetFocusedSessionId(2);
    ssm_->GetFocusWindowInfoByAbilityToken(focusInfo, token);
    EXPECT_NE(focusInfo.windowId_, INVALID_WINDOW_ID);
    ssm_->windowFocusController_->RemoveFocusGroup(0, 0);
    ssm_->sceneSessionMap_.clear();
}

/**
 * @tc.name: SetSessionLabel
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, SetSessionLabel, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    ssm_->SetSessionLabel(nullptr, "test");

    SessionInfo info;
    info.abilityName_ = "BackgroundTask02";
    info.bundleName_ = "BackgroundTask02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ssm_->sceneSessionMap_.insert({ 100, sceneSession });
    ssm_->SetSessionLabel(nullptr, "test");
}

/**
 * @tc.name: SetSessionIcon
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, SetSessionIcon, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    ssm_->SetSessionIcon(nullptr, nullptr);

    SessionInfo info;
    info.abilityName_ = "BackgroundTask02";
    info.bundleName_ = "BackgroundTask02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ssm_->sceneSessionMap_.insert({ 100, sceneSession });
    ssm_->SetSessionIcon(nullptr, nullptr);
}

/**
 * @tc.name: InitWithRenderServiceAdded
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, InitWithRenderServiceAdded, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    ssm_->InitWithRenderServiceAdded();
}

/**
 * @tc.name: PendingSessionToForeground
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, PendingSessionToForeground, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    ssm_->PendingSessionToForeground(nullptr);

    SessionInfo info;
    info.abilityName_ = "BackgroundTask02";
    info.bundleName_ = "BackgroundTask02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ssm_->sceneSessionMap_.insert({ 100, sceneSession });
    ssm_->PendingSessionToForeground(nullptr);
}

/**
 * @tc.name: PendingSessionToForeground01
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, PendingSessionToForeground01, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    ASSERT_NE(nullptr, ssm_);
    SessionInfo info;
    info.abilityName_ = "BackgroundTask02";
    info.bundleName_ = "BackgroundTask02";
    sptr<SceneSession> sceneSession1 = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<SceneSession> sceneSession2 = sptr<SceneSession>::MakeSptr(info, nullptr);
    ssm_->sceneSessionMap_.insert({100, sceneSession1});
    ssm_->sceneSessionMap_.insert({ssm_->GetFocusedSessionId(0), sceneSession2});
    const sptr<IRemoteObject>& token = sptr<ISession>(sceneSession1)->AsObject();
    ssm_->PendingSessionToForeground(token);
    std::string log = "PendingSessionToForeground: id: " + std::to_string(sceneSession2->GetPersistentId());
    EXPECT_TRUE(g_logMsg.find(log) != std::string::npos);

    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: PendingSessionToForeground02
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, PendingSessionToForeground02, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    ASSERT_NE(nullptr, ssm_);
    SessionInfo info;
    info.abilityName_ = "BackgroundTask02";
    info.bundleName_ = "BackgroundTask02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ssm_->sceneSessionMap_.insert({100, sceneSession});
    const sptr<IRemoteObject>& token = sptr<ISession>(sceneSession)->AsObject();
    ssm_->PendingSessionToForeground(token);
    std::string log = "PendingSessionToForeground: id: " + std::to_string(sceneSession->GetPersistentId());
    EXPECT_TRUE(g_logMsg.find(log) != std::string::npos);

    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: PendingSessionToForeground03
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, PendingSessionToForeground03, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    ASSERT_NE(nullptr, ssm_);
    SessionInfo info;
    info.abilityName_ = "BackgroundTask02";
    info.bundleName_ = "BackgroundTask02";
    sptr<SceneSession> sceneSession1 = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<SceneSession> sceneSession2 = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession2->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_END);
    ssm_->sceneSessionMap_.insert({100, sceneSession1});
    ssm_->sceneSessionMap_.insert({ssm_->GetFocusedSessionId(0), sceneSession2});
    const sptr<IRemoteObject>& token = sptr<ISession>(sceneSession1)->AsObject();
    ssm_->PendingSessionToForeground(token);
    std::string log = "PendingSessionToForeground: id: " + std::to_string(sceneSession1->GetPersistentId());
    EXPECT_TRUE(g_logMsg.find(log) != std::string::npos);

    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetFocusSessionToken
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, GetFocusSessionToken, TestSize.Level1)
{
    WSError ret;
    sptr<IRemoteObject> token = sptr<IRemoteObjectMocker>::MakeSptr();
    ret = ssm_->GetFocusSessionToken(token);
    EXPECT_EQ(WSError::WS_ERROR_INVALID_PERMISSION, ret);

    SessionInfo info;
    info.abilityName_ = "BackgroundTask02";
    info.bundleName_ = "BackgroundTask02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ssm_->sceneSessionMap_.insert({ 100, sceneSession });
    ret = ssm_->GetFocusSessionToken(token);
    EXPECT_EQ(WSError::WS_ERROR_INVALID_PERMISSION, ret);
}

/**
 * @tc.name: GetFocusSessionElement
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, GetFocusSessionElement, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    AppExecFwk::ElementName element;
    ssm_->GetFocusSessionElement(element);

    SessionInfo info;
    info.abilityName_ = "BackgroundTask02";
    info.bundleName_ = "BackgroundTask02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ssm_->sceneSessionMap_.insert({ 100, sceneSession });
    ssm_->GetFocusSessionElement(element);
}

/**
 * @tc.name: GetAllAbilityInfos
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, GetAllAbilityInfos, TestSize.Level1)
{
    WSError ret;
    AAFwk::Want want;
    AppExecFwk::ElementName elementName = want.GetElement();
    int32_t userId = 1;
    std::vector<SCBAbilityInfo> scbAbilityInfos;

    ret = ssm_->GetAllAbilityInfos(want, userId, scbAbilityInfos);
    EXPECT_EQ(WSError::WS_ERROR_INVALID_PARAM, ret);

    elementName.bundleName_ = "test";
    ret = ssm_->GetAllAbilityInfos(want, userId, scbAbilityInfos);
    EXPECT_EQ(WSError::WS_ERROR_INVALID_PARAM, ret);

    elementName.abilityName_ = "test";
    ret = ssm_->GetAllAbilityInfos(want, userId, scbAbilityInfos);
    EXPECT_EQ(WSError::WS_ERROR_INVALID_PARAM, ret);

    elementName.bundleName_ = "";
    ret = ssm_->GetAllAbilityInfos(want, userId, scbAbilityInfos);
    EXPECT_EQ(WSError::WS_ERROR_INVALID_PARAM, ret);

    ssm_->bundleMgr_ = nullptr;
    ret = ssm_->GetAllAbilityInfos(want, userId, scbAbilityInfos);
    EXPECT_EQ(WSError::WS_ERROR_NULLPTR, ret);
}

/**
 * @tc.name: GetIsLayoutFullScreen
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, GetIsLayoutFullScreen, TestSize.Level1)
{
    WSError ret;
    bool isLayoutFullScreen = true;
    ret = ssm_->GetIsLayoutFullScreen(isLayoutFullScreen);
    EXPECT_EQ(WSError::WS_OK, ret);

    isLayoutFullScreen = false;
    ret = ssm_->GetIsLayoutFullScreen(isLayoutFullScreen);
    EXPECT_EQ(WSError::WS_OK, ret);

    SessionInfo info;
    info.abilityName_ = "BackgroundTask02";
    info.bundleName_ = "BackgroundTask02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ssm_->sceneSessionMap_.insert({ 100, sceneSession });
    isLayoutFullScreen = true;
    ret = ssm_->GetIsLayoutFullScreen(isLayoutFullScreen);
    EXPECT_EQ(WSError::WS_OK, ret);

    isLayoutFullScreen = false;
    ret = ssm_->GetIsLayoutFullScreen(isLayoutFullScreen);
    EXPECT_EQ(WSError::WS_OK, ret);
}

/**
 * @tc.name: UpdateSessionTouchOutsideListener
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, UpdateSessionTouchOutsideListener, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    {
        std::unique_lock<std::shared_mutex> lock(ssm_->sceneSessionMapMutex_);
        ssm_->sceneSessionMap_.clear();
    }
    int32_t persistentId = 100;
    ssm_->UpdateSessionTouchOutsideListener(persistentId, true);

    SessionInfo info;
    info.abilityName_ = "BackgroundTask02";
    info.bundleName_ = "BackgroundTask02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ssm_->sceneSessionMap_.insert({ 100, sceneSession });
    ssm_->UpdateSessionTouchOutsideListener(persistentId, true);

    ssm_->UpdateSessionTouchOutsideListener(persistentId, false);
}

/**
 * @tc.name: GetSessionSnapshotById
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, GetSessionSnapshotById, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    SessionSnapshot snapshot;
    std::string extraInfo;
    ssm_->GetSessionSnapshotById(100, snapshot, extraInfo);
}

/**
 * @tc.name: ClearSession
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ClearSession, TestSize.Level1)
{
    MockAccesstokenKit::MockAccessTokenKitRet(-1);
    auto ret = ssm_->ClearSession(100);
    EXPECT_EQ(WSError::WS_ERROR_INVALID_PERMISSION, ret);
}

/**
 * @tc.name: ClearAllSessions
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ClearAllSessions, TestSize.Level1)
{
    MockAccesstokenKit::MockAccessTokenKitRet(-1);
    auto ret = ssm_->ClearAllSessions();
    EXPECT_EQ(WSError::WS_ERROR_INVALID_PERMISSION, ret);
}

/**
 * @tc.name: GetTopWindowId
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, GetTopWindowId, TestSize.Level1)
{
    WMError ret;
    {
        std::unique_lock<std::shared_mutex> lock(ssm_->sceneSessionMapMutex_);
        ssm_->sceneSessionMap_.clear();
    }
    uint32_t persistentId = 100;
    uint32_t topWinId = 200;
    ret = ssm_->GetTopWindowId(persistentId, topWinId);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, ret);

    SessionInfo info;
    info.abilityName_ = "BackgroundTask02";
    info.bundleName_ = "BackgroundTask02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ssm_->sceneSessionMap_.insert({ 100, sceneSession });
    ret = ssm_->GetTopWindowId(persistentId, topWinId);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_PERMISSION, ret);
}

/**
 * @tc.name: InitPersistentStorage
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, InitPersistentStorage, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    {
        std::unique_lock<std::shared_mutex> lock(ssm_->sceneSessionMapMutex_);
        ssm_->sceneSessionMap_.clear();
    }
    ssm_->InitPersistentStorage();
}

/**
 * @tc.name: GetAccessibilityWindowInfo
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, GetAccessibilityWindowInfo, TestSize.Level1)
{
    WMError ret;
    {
        std::unique_lock<std::shared_mutex> lock(ssm_->sceneSessionMapMutex_);
        ssm_->sceneSessionMap_.clear();
    }
    std::vector<sptr<AccessibilityWindowInfo>> infos;
    ret = ssm_->GetAccessibilityWindowInfo(infos);
    EXPECT_EQ(WMError::WM_OK, ret);

    SessionInfo info;
    info.abilityName_ = "BackgroundTask02";
    info.bundleName_ = "BackgroundTask02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ssm_->sceneSessionMap_.insert({ 100, sceneSession });
    ret = ssm_->GetAccessibilityWindowInfo(infos);
    EXPECT_EQ(WMError::WM_OK, ret);
}

/**
 * @tc.name: OnScreenshot
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, OnScreenshot, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    {
        std::unique_lock<std::shared_mutex> lock(ssm_->sceneSessionMapMutex_);
        ssm_->sceneSessionMap_.clear();
    }
    DisplayId displayId = 0;
    ssm_->OnScreenshot(displayId);

    SessionInfo info;
    info.abilityName_ = "BackgroundTask02";
    info.bundleName_ = "BackgroundTask02";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ssm_->sceneSessionMap_.insert({ 100, sceneSession });
    ssm_->OnScreenshot(displayId);

    sceneSession->SetSessionState(SessionState::STATE_FOREGROUND);
    ssm_->OnScreenshot(displayId);
    sceneSession->SetSessionState(SessionState::STATE_ACTIVE);
    ssm_->OnScreenshot(displayId);
    sceneSession->SetSessionState(SessionState::STATE_DISCONNECT);
    ssm_->OnScreenshot(displayId);
    sceneSession->SetSessionState(SessionState::STATE_END);
    ssm_->OnScreenshot(displayId);
}

/**
 * @tc.name: GetSurfaceNodeIdsFromSubSession
 * @tc.desc: Test GetSurfaceNodeIdsFromSubSession;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, GetSurfaceNodeIdsFromSubSession, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    std::vector<uint64_t> surfaceNodeIds;
    auto ret = ssm_->GetSurfaceNodeIdsFromSubSession(nullptr, surfaceNodeIds);
    EXPECT_EQ(WMError::WM_DO_NOTHING, ret);

    SessionInfo info;
    info.abilityName_ = "GetSurfaceNodeIdsFromSubSession";
    info.bundleName_ = "GetSurfaceNodeIdsFromSubSession";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(nullptr, sceneSession);
    ret = ssm_->GetSurfaceNodeIdsFromSubSession(sceneSession, surfaceNodeIds);
    EXPECT_EQ(WMError::WM_DO_NOTHING, ret);

    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    ASSERT_NE(nullptr, surfaceNode);
    sceneSession->SetSurfaceNode(surfaceNode);
    sceneSession->SetLeashWinSurfaceNode(surfaceNode);

    sptr<SceneSession> subSession1 = sptr<SceneSession>::MakeSptr(info, nullptr);
    subSession1->SetSurfaceNode(surfaceNode);
    subSession1->SetLeashWinSurfaceNode(surfaceNode);
    sptr<SceneSession> subSession2 = sptr<SceneSession>::MakeSptr(info, nullptr);
    subSession2->surfaceNode_ = nullptr;
    sptr<SceneSession> subSession3 = nullptr;
    sceneSession->subSession_.push_back(subSession1);
    sceneSession->subSession_.push_back(subSession2);
    sceneSession->subSession_.push_back(subSession3);

    ret = ssm_->GetSurfaceNodeIdsFromSubSession(sceneSession, surfaceNodeIds);
    EXPECT_EQ(WMError::WM_OK, ret);
}

/**
 * @tc.name: SetSurfaceNodeIds
 * @tc.desc: Test SetSurfaceNodeIds;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, SetSurfaceNodeIds, TestSize.Level1)
{
    sptr<IDisplayChangeListener> listener = sptr<DisplayChangeListener>::MakeSptr();
    ASSERT_NE(nullptr, listener);
    DisplayId displayId = 9999;
    std::vector<uint64_t> surfaceNodeIds = { 1001, 1002 };
    listener->OnSetSurfaceNodeIds(displayId, surfaceNodeIds);

    ASSERT_NE(nullptr, ssm_);
    displayId = 10;

    SessionInfo info;
    info.abilityName_ = "SetSurfaceNodeIds";
    info.bundleName_ = "SetSurfaceNodeIds";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ssm_->sceneSessionMap_.insert({ 100001, sceneSession });
    auto ret = ssm_->SetSurfaceNodeIds(displayId, surfaceNodeIds);
    EXPECT_EQ(WMError::WM_OK, ret);

    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    ASSERT_NE(nullptr, surfaceNode);
    sceneSession->SetSurfaceNode(surfaceNode);
    sceneSession->GetSurfaceNode()->SetId(1001);
    ret = ssm_->SetSurfaceNodeIds(displayId, surfaceNodeIds);
    EXPECT_EQ(WMError::WM_OK, ret);
}

/**
 * @tc.name: OnVirtualScreenDisconnected
 * @tc.desc: Test OnVirtualScreenDisconnected;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, OnVirtualScreenDisconnected, TestSize.Level1)
{
    sptr<IDisplayChangeListener> listener = sptr<DisplayChangeListener>::MakeSptr();
    ASSERT_NE(nullptr, listener);
    listener->OnVirtualScreenDisconnected(9999);

    ASSERT_NE(nullptr, ssm_);
    ssm_->screenRSBlackListConfigMap_.clear();
    ssm_->sessionBlackListInfoMap_.clear();

    SessionInfo info;
    info.abilityName_ = "OnVirtualScreenDisconnected";
    info.bundleName_ = "OnVirtualScreenDisconnected";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    auto ret = ssm_->OnVirtualScreenDisconnected(1);
    EXPECT_EQ(WMError::WM_DO_NOTHING, ret);

    ssm_->sessionBlackListInfoMap_[1];
    ret = ssm_->OnVirtualScreenDisconnected(1);
    EXPECT_EQ(WMError::WM_OK, ret);

    ssm_->screenRSBlackListConfigMap_[1];
    ret = ssm_->OnVirtualScreenDisconnected(1);
    EXPECT_EQ(WMError::WM_OK, ret);

    ssm_->screenRSBlackListConfigMap_.clear();
    ssm_->sessionBlackListInfoMap_.clear();
}

/**
 * @tc.name: UpdateSubSessionBlackList
 * @tc.desc: Test UpdateSubSessionBlackList;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, UpdateSubSessionBlackList, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    ssm_->sessionBlackListInfoMap_.clear();
    SessionInfo info;
    info.abilityName_ = "UpdateSubSessionBlackList";
    info.bundleName_ = "UpdateSubSessionBlackList";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->persistentId_ = 9998;
    sceneSession->parentSession_ = nullptr;
    auto ret = ssm_->UpdateSubSessionBlackList(sceneSession);
    EXPECT_EQ(WMError::WM_DO_NOTHING, ret);

    sptr<SceneSession> parentSceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    parentSceneSession->persistentId_ = 100003;
    sceneSession->SetParentSession(parentSceneSession);
    ssm_->sessionBlackListInfoMap_[11].insert({ .windowId = 100001 });
    ssm_->sessionBlackListInfoMap_[11].insert({ .windowId = 100002 });
    EXPECT_EQ(2, ssm_->sessionBlackListInfoMap_[11].size());
    ret = ssm_->UpdateSubSessionBlackList(sceneSession);
    EXPECT_EQ(WMError::WM_DO_NOTHING, ret);

    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    ASSERT_NE(nullptr, surfaceNode);
    sceneSession->SetSurfaceNode(surfaceNode);
    sceneSession->GetSurfaceNode()->SetId(1001);
    sceneSession->SetLeashWinSurfaceNode(surfaceNode);

    sptr<SceneSession> sceneSession1 = sptr<SceneSession>::MakeSptr(info, nullptr);
    sptr<SceneSession> sceneSession2 = nullptr;
    ssm_->sceneSessionMap_.insert({ 9998, sceneSession });
    ssm_->sceneSessionMap_.insert({ 100001, sceneSession1 });
    ssm_->sceneSessionMap_.insert({ 100002, sceneSession2 });
    parentSceneSession->persistentId_ = 100002;
    ret = ssm_->UpdateSubSessionBlackList(sceneSession);
    EXPECT_EQ(WMError::WM_OK, ret);

    sceneSession->persistentId_ = 9999;
    ret = ssm_->UpdateSubSessionBlackList(sceneSession);
    EXPECT_EQ(WMError::WM_OK, ret);
}

/**
 * @tc.name: RemoveSessionFromBlackList
 * @tc.desc: Test RemoveSessionFromBlackList;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, RemoveSessionFromBlackList, TestSize.Level1)
{
    ASSERT_NE(nullptr, ssm_);
    ssm_->sessionBlackListInfoMap_.clear();
    SessionInfo info;
    info.abilityName_ = "RemoveSessionFromBlackList";
    info.bundleName_ = "RemoveSessionFromBlackList";
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->persistentId_ = 9998;
    auto ret = ssm_->RemoveSessionFromBlackList(sceneSession);
    EXPECT_EQ(WMError::WM_DO_NOTHING, ret);

    ssm_->sessionBlackListInfoMap_[11].insert({ .windowId = 9996 });
    ssm_->sessionBlackListInfoMap_[11].insert({ .windowId = 9997 });
    ssm_->sessionBlackListInfoMap_[12].insert({ .windowId = 9998 });
    ret = ssm_->RemoveSessionFromBlackList(sceneSession);
    EXPECT_EQ(WMError::WM_OK, ret);

    sceneSession->persistentId_ = 9996;
    ret = ssm_->RemoveSessionFromBlackList(sceneSession);
    EXPECT_EQ(WMError::WM_OK, ret);

    ret = ssm_->RemoveSessionFromBlackList(nullptr);
    EXPECT_EQ(WMError::WM_DO_NOTHING, ret);
}

/**
 * @tc.name: ProcessSubSessionForeground
 * @tc.desc: Test if pip window can be created;
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ProcessSubSessionForeground, TestSize.Level1)
{
    {
        std::unique_lock<std::shared_mutex> lock(ssm_->sceneSessionMapMutex_);
        ssm_->sceneSessionMap_.clear();
    }
    sptr<SceneSession> sceneSession = nullptr;
    ssm_->ProcessSubSessionForeground(sceneSession);

    SessionInfo info;
    info.abilityName_ = "BackgroundTask02";
    info.bundleName_ = "BackgroundTask02";
    sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    ASSERT_NE(nullptr, sceneSession);
    ssm_->ProcessSubSessionForeground(sceneSession);

    sptr<SceneSession> sub1 = nullptr;
    sptr<SceneSession> sub2 = sptr<SceneSession>::MakeSptr(info, nullptr);
    std::vector<sptr<SceneSession>> subs;
    std::vector<sptr<SceneSession>> dialogs;
    subs.push_back(sub1);
    subs.push_back(sub2);
    dialogs.push_back(sub1);
    dialogs.push_back(sub2);
    sceneSession->subSession_ = subs;
    ssm_->ProcessSubSessionForeground(sceneSession);
    sptr<SceneSession> sub3 = sptr<SceneSession>::MakeSptr(info, nullptr);
    sub3->state_ = SessionState::STATE_FOREGROUND;
    subs.push_back(sub3);
    dialogs.push_back(sub3);
    sceneSession->subSession_ = subs;
    ssm_->ProcessSubSessionForeground(sceneSession);
    sptr<SceneSession> sub4 = sptr<SceneSession>::MakeSptr(info, nullptr);
    sub4->state_ = SessionState::STATE_FOREGROUND;
    sub4->persistentId_ = 100;
    subs.push_back(sub4);
    dialogs.push_back(sub4);
    sceneSession->subSession_ = subs;
    ssm_->ProcessSubSessionForeground(sceneSession);

    ssm_->sceneSessionMap_.insert({ 0, sceneSession });
    ssm_->sceneSessionMap_.insert({ 100, sceneSession });
    ssm_->ProcessSubSessionForeground(sceneSession);
    ssm_->needBlockNotifyFocusStatusUntilForeground_ = true;
    ssm_->ProcessSubSessionForeground(sceneSession);
    ASSERT_NE(nullptr, ssm_);
}

/**
 * @tc.name: ConfigSystemUIStatusBar
 * @tc.desc: call ConfigSystemUIStatusBar default.
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigSystemUIStatusBar02, TestSize.Level1)
{
    std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<systemUIStatusBar>"
        "</systemUIStatusBar>"
        "</Configs>";
    WindowSceneConfig::config_ = ReadConfig(xmlStr);
    sptr<SceneSessionManager> sceneSessionManager = sptr<SceneSessionManager>::MakeSptr();
    ASSERT_NE(sceneSessionManager, nullptr);
    sceneSessionManager->ConfigWindowSceneXml();
}

/**
 * @tc.name: IsEnablePiPCreatePipWindowMode
 * @tc.desc: IsEnablePiPCreate when window mode is PiP
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, IsEnablePiPCreatePipWindowMode, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);

    Rect reqRect = { 0, 0, 10, 10 };
    property->SetRequestRect(reqRect);
    property->SetWindowMode(WindowMode::WINDOW_MODE_PIP);
    ASSERT_EQ(false, ssm_->IsEnablePiPCreate(property));
}

/**
 * @tc.name: UpdateGestureBackEnabled
 * @tc.desc: UpdateGestureBackEnabled
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, UpdateGestureBackEnabled, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    SessionInfo sessionInfo;
    sptr<SceneSession> sceneSession = ssm_->CreateSceneSession(sessionInfo, nullptr);
    ASSERT_NE(sceneSession, nullptr);
    sptr<SceneSession> nextSession = ssm_->CreateSceneSession(sessionInfo, nullptr);
    ASSERT_NE(nextSession, nullptr);
    sceneSession->property_ = sptr<WindowSessionProperty>::MakeSptr();
    nextSession->property_ = sptr<WindowSessionProperty>::MakeSptr();
    ssm_->sceneSessionMap_.insert({ 1, sceneSession });
    ssm_->sceneSessionMap_.insert({ 2, nextSession });
    sceneSession->persistentId_ = 1;
    nextSession->persistentId_ = 2;

    sceneSession->isEnableGestureBack_ = false;
    sceneSession->isEnableGestureBackHadSet_ = true;
    ssm_->UpdateGestureBackEnabled(1);
    sceneSession->isEnableGestureBack_ = true;
    ssm_->UpdateGestureBackEnabled(1);

    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sceneSession->property_->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    sceneSession->SetSessionState(SessionState::STATE_FOREGROUND);
    ssm_->NotifyEnterRecentTask(false);
    EXPECT_EQ(ssm_->enterRecent_.load(), false);
    sceneSession->UpdateFocus(true);
    EXPECT_EQ(sceneSession->IsFocused(), true);
    ssm_->UpdateGestureBackEnabled(1, 2);
    sleep(WAIT_SLEEP_TIME);
    sceneSession->SetSessionState(SessionState::STATE_ACTIVE);
    ssm_->UpdateGestureBackEnabled(1, 2);
    sleep(WAIT_SLEEP_TIME);

    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    ssm_->UpdateGestureBackEnabled(1);
    sleep(WAIT_SLEEP_TIME);

    sceneSession->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sceneSession->property_->SetWindowMode(WindowMode::WINDOW_MODE_UNDEFINED);
    ssm_->UpdateGestureBackEnabled(1);
    sleep(WAIT_SLEEP_TIME);

    sceneSession->property_->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    sceneSession->SetSessionState(SessionState::STATE_DISCONNECT);
    ssm_->UpdateGestureBackEnabled(1);
    sleep(WAIT_SLEEP_TIME);

    sceneSession->SetSessionState(SessionState::STATE_FOREGROUND);
    ssm_->NotifyEnterRecentTask(true);
    ssm_->UpdateGestureBackEnabled(1);
    sleep(WAIT_SLEEP_TIME);

    ssm_->NotifyEnterRecentTask(false);
    ssm_->UpdateGestureBackEnabled(1, 2);
    sleep(WAIT_SLEEP_TIME);
    sceneSession->UpdateFocus(false);
    ssm_->UpdateGestureBackEnabled(1);
    sleep(WAIT_SLEEP_TIME);

    ssm_->UpdateGestureBackEnabled(1, 3);
    sleep(WAIT_SLEEP_TIME);
    nextSession->property_->SetWindowType(WindowType::WINDOW_TYPE_PIP);
    ssm_->UpdateGestureBackEnabled(1, 2);
    sleep(WAIT_SLEEP_TIME);
    sceneSession->UpdateFocus(true);
    ssm_->UpdateGestureBackEnabled(1, 2);
    sleep(WAIT_SLEEP_TIME);

    ssm_->sceneSessionMap_.erase(1);
    ssm_->sceneSessionMap_.erase(2);
}

/**
 * @tc.name: SetAlivePersistentIds
 * @tc.desc: SetAlivePersistentIds
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, SetAlivePersistentIds, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    std::vector<int32_t> recoveredPersistentIds = { 0, 1, 2 };
    ssm_->SetAlivePersistentIds(recoveredPersistentIds);
    ASSERT_EQ(ssm_->alivePersistentIds_, recoveredPersistentIds);
}

/**
 * @tc.name: NotifyCreateToastSession
 * @tc.desc: NotifyCreateToastSession
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, NotifyCreateToastSession, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    ssm_->NotifyCreateToastSession(1, nullptr);
    SessionInfo Info;
    Info.persistentId_ = 1;
    int32_t persistentId = Info.persistentId_;
    Info.abilityName_ = "testInfo1a";
    Info.bundleName_ = "testInfo1b";
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(Info, nullptr);
    ssm_->NotifyCreateToastSession(persistentId, session);
}

/**
 * @tc.name: RecoverCachedDialogSession
 * @tc.desc: RecoverCachedDialogSession
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, RecoverCachedDialogSession, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ssm_->recoveringFinished_ = false;
    SessionInfo info;
    info.abilityName_ = "test1";
    info.bundleName_ = "test2";
    sptr<WindowSessionProperty> property;
    sptr<SceneSession> sceneSession = ssm_->CreateSceneSession(info, property);
    ASSERT_NE(sceneSession, nullptr);

    int32_t parentPersistentId = 1;
    ssm_->RecoverCachedDialogSession(parentPersistentId);
    EXPECT_EQ(ssm_->recoverDialogSessionCacheMap_[parentPersistentId].size(), 0);
    ssm_->recoverDialogSessionCacheMap_[parentPersistentId].emplace_back(sceneSession);
    EXPECT_EQ(ssm_->recoverDialogSessionCacheMap_[parentPersistentId].size(), 1);
    ssm_->recoverDialogSessionCacheMap_[parentPersistentId].emplace_back(sceneSession);
    EXPECT_EQ(ssm_->recoverDialogSessionCacheMap_[parentPersistentId].size(), 2);
    ssm_->RecoverCachedDialogSession(parentPersistentId);
    EXPECT_EQ(ssm_->recoverDialogSessionCacheMap_[parentPersistentId].size(), 0);
}

/**
 * @tc.name: ExtractSupportWindowModeFromMetaData
 * @tc.desc: ExtractSupportWindowModeFromMetaData
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ExtractSupportWindowModeFromMetaData, Function | SmallTest | Level3)
{
    ASSERT_NE(ssm_, nullptr);
    ssm_->recoveringFinished_ = false;
    SessionInfo info;
    info.abilityName_ = "test1";
    info.bundleName_ = "test2";
    sptr<WindowSessionProperty> property;
    sptr<SceneSession> sceneSession = ssm_->CreateSceneSession(info, property);
    ASSERT_NE(sceneSession, nullptr);

    ssm_->systemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    AppExecFwk::AbilityInfo abilityInfo;
    int ret = 0;
    std::vector<AppExecFwk::SupportWindowMode> updateWindowModes =
        ssm_->ExtractSupportWindowModeFromMetaData(std::make_shared<OHOS::AppExecFwk::AbilityInfo>(abilityInfo));
    EXPECT_EQ(ret, 0);

    ssm_->systemConfig_.windowUIType_ = WindowUIType::PHONE_WINDOW;
    ssm_->systemConfig_.freeMultiWindowEnable_ = false;
    updateWindowModes =
        ssm_->ExtractSupportWindowModeFromMetaData(std::make_shared<OHOS::AppExecFwk::AbilityInfo>(abilityInfo));
    EXPECT_EQ(ret, 0);
}

/**
 * @tc.name: ParseWindowModeFromMetaData
 * @tc.desc: ParseWindowModeFromMetaData
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ParseWindowModeFromMetaData, Function | SmallTest | Level3)
{
    ASSERT_NE(ssm_, nullptr);
    ssm_->recoveringFinished_ = false;
    SessionInfo info;
    info.abilityName_ = "test1";
    info.bundleName_ = "test2";
    sptr<WindowSessionProperty> property;
    sptr<SceneSession> sceneSession = ssm_->CreateSceneSession(info, property);
    ASSERT_NE(sceneSession, nullptr);

    std::vector<AppExecFwk::SupportWindowMode> updateWindowModes = { AppExecFwk::SupportWindowMode::FULLSCREEN,
                                                                     AppExecFwk::SupportWindowMode::SPLIT,
                                                                     AppExecFwk::SupportWindowMode::FLOATING };
    ASSERT_EQ(updateWindowModes, ssm_->ParseWindowModeFromMetaData("fullscreen,split,floating"));
}

/**
 * @tc.name: ConfigWindowLimitsThreshold01
 * @tc.desc: Verify limits threshold XML config is saved to system parameters
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowLimitsThreshold01, Function | SmallTest | Level1)
{
    const auto originalConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    const std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<windowLayout>"
        "<windowLimitsThreshold>"
        "<limitsThresholdEnabled enable=\"true\">"
        "<limitsThresholdPercentage>81</limitsThresholdPercentage>"
        "</limitsThresholdEnabled>"
        "</windowLimitsThreshold>"
        "</windowLayout>"
        "</Configs>";
    const ConfigItem config = ReadConfig(xmlStr);

    EXPECT_TRUE(ssm_->ConfigWindowLayout(config["windowLayout"]));
    ssm_->taskScheduler_->PostVoidSyncTask([] {}, "WaitConfigWindowLayout");
    const auto thresholdConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    EXPECT_TRUE(thresholdConfig.enable);
    EXPECT_EQ(thresholdConfig.limitsThresholdPercentage, 81);

    WindowLimitsThreshold::SaveLimitsThresholdConfig(originalConfig);
}

/**
 * @tc.name: ConfigWindowLimitsThreshold02
 * @tc.desc: ConfigWindowLimitsThreshold with invalid (non-map) config item
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowLimitsThreshold02, Function | SmallTest | Level1)
{
    const auto originalConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    const ConfigItem config = ReadConfig("<Configs></Configs>");

    // Non-map item (UNDIFINED default), config fails and no parameter is written
    EXPECT_FALSE(ssm_->ConfigWindowLimitsThreshold(config["windowLimitsThreshold"]));
    const auto thresholdConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    EXPECT_EQ(thresholdConfig.enable, originalConfig.enable);
    EXPECT_EQ(thresholdConfig.limitsThresholdPercentage, originalConfig.limitsThresholdPercentage);
}

/**
 * @tc.name: ConfigWindowLimitsThreshold03
 * @tc.desc: Enabled node without enable prop, config fails
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerTest2, ConfigWindowLimitsThreshold03, Function | SmallTest | Level1)
{
    const auto originalConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    const std::string xmlStr =
        "<?xml version='1.0' encoding=\"utf-8\"?>"
        "<Configs>"
        "<windowLayout>"
        "<windowLimitsThreshold>"
        "<limitsThresholdEnabled>"
        "<limitsThresholdPercentage>81</limitsThresholdPercentage>"
        "</limitsThresholdEnabled>"
        "</windowLimitsThreshold>"
        "</windowLayout>"
        "</Configs>";
    const ConfigItem config = ReadConfig(xmlStr);

    // limitsThresholdEnabled has no enable prop, GetProp returns non-bool, config fails
    // (ConfigWindowLayout ignores the threshold result and returns true, so test the unit directly)
    EXPECT_FALSE(ssm_->ConfigWindowLimitsThreshold(config["windowLayout"]["windowLimitsThreshold"]));
    const auto thresholdConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    EXPECT_EQ(thresholdConfig.enable, originalConfig.enable);

    WindowLimitsThreshold::SaveLimitsThresholdConfig(originalConfig);
}
} // namespace
} // namespace Rosen
} // namespace OHOS
