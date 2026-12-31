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

#include "screen_session_manager/include/screen_session_manager.h"

#include <algorithm>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <string_ex.h>
#include <unique_fd.h>
#include <unordered_set>
#include <cmath>
#include "input_manager.h"

#include <hitrace_meter.h>
#ifdef DEVICE_STATUS_ENABLE
#include <interaction_manager.h>
#endif // DEVICE_STATUS_ENABLE
#include <input_manager.h>
#include <ipc_skeleton.h>
#include <parameter.h>
#include <parameters.h>
#include <privacy_kit.h>
#include <system_ability_definition.h>
#include <transaction/rs_interfaces.h>
#include <xcollie/watchdog.h>
#include <hisysevent.h>
#include <power_mgr_client.h>
#include <screen_power_utils.h>

#include "dm_common.h"
#include "fold_screen_state_internel.h"
#ifdef WM_MULTI_SCREEN_ENABLE
#include "multi_screen_manager.h"
#include "multi_screen_power_change_manager.h"
#include "multi_screen_change_utils.h"
#endif
#include "os_account_manager.h"
#include "pipeline/rs_node_map.h"
#include "rs_adapter.h"
#include "scene_board_judgement.h"
#include "session_permission.h"
#include "screen_scene_config.h"
#include "string_util.h"
#include "surface_capture_future.h"
#include "sys_cap_util.h"
#include "tracepoint/tracepoint.h"
#include "permission.h"
#include "window_manager_hilog.h"
#include "screen_rotation_property.h"
#include "screen_sensor_connector.h"
#include "screen_setting_helper.h"
#include "screen_session_dumper.h"
#include "label/wm_label.h"
#include "mock_session_manager_service.h"
#include "connection/screen_snapshot_picker_connection.h"
#include "connection/screen_cast_connection.h"
#include "publish/screen_session_publish.h"
#include "dms_xcollie.h"
#include "screen_scene_config.h"
#include "screen_sensor_plugin.h"
#include "screen_cache.h"
#include "product_config.h"
#ifdef POWERMGR_DISPLAY_MANAGER_ENABLE
#include <display_power_mgr_client.h>
#endif
#ifdef FOLD_ABILITY_ENABLE
#include "fold_screen_controller/super_fold_sensor_manager.h"
#include "fold_screen_controller/super_fold_state_manager.h"
#include "fold_screen_controller/secondary_fold_sensor_manager.h"
#include "fold_screen_controller/super_fold_policy.h"
#endif
#include "screen_aod_plugin.h"
#include "wm_single_instance.h"
#include "dms_global_mutex.h"
#include "dms_task_scheduler.h"
#include "screen_session_manager_adapter.h"
#include "zidl/idisplay_manager_agent.h"
#include "window_helper.h"
#include "wm_common.h"
#include "screen_sensor_mgr.h"
#include "fold_screen_base_controller.h"
#include "product_ext_wrapper.h"
#include "screen_manager/rs_surface_region_config.h"
#include "screen_power_mgr.h"
#include "bundle_info_helper.h"
#include "screen_manager/screen_types.h"
#include "zidl/session_surface_listener_interface.h"
#include "window_mirror_listener.h"
namespace OHOS::Rosen {
namespace {
#if (defined(__aarch64__) || defined(__x86_64__))
const std::string EXT_PLUGIN_SO_PATH = "/system/lib64/libdm_extension.z.so";
#else
const std::string EXT_PLUGIN_SO_PATH = "/system/lib/libdm_extension.z.so";
#endif
const std::string SCREEN_SESSION_MANAGER_THREAD = "OS_ScreenSessionManager";
const std::string SCREEN_SESSION_MANAGER_SCREEN_POWER_THREAD = "OS_ScreenSessionManager_ScreenPower";
const std::string SCREEN_CAPTURE_PERMISSION = "ohos.permission.CAPTURE_SCREEN";
const std::string CUSTOM_SCREEN_CAPTURE_PERMISSION = "ohos.permission.CUSTOM_SCREEN_CAPTURE";
const std::string CUSTOM_SCREEN_RECORDING_PERMISSION = "ohos.permission.CUSTOM_SCREEN_RECORDING";
const std::string BOOTEVENT_BOOT_COMPLETED = "bootevent.boot.completed";
const std::string BOOT_ANIMATION_FINISHED = "bootevent.bootanimation.finished";
const std::string ACCESS_VIRTUAL_SCREEN_PERMISSION = "ohos.permission.ACCESS_VIRTUAL_SCREEN";
const std::string IS_PC_MODE_KEY = "persist.sceneboard.ispcmode";
const std::string PC_MODE_DPI_KEY = "pcModeDpi";
const int32_t CV_WAIT_SCREENON_MS = 300;
const int32_t CV_WAIT_SCREENOFF_MS_MAX = 3500;
const int32_t CV_WAIT_SCREENOFF_MS = 1500;
const int32_t CV_WAIT_BUFFER_AVAILABLE_MS = 8 * 1000 * 1000;
const int32_t CV_WAIT_SCBSWITCH_MS = 3000;
const int32_t CV_WAIT_USERSWITCH_MS = 3000;
#ifdef WM_MULTI_USR_ABILITY_ENABLE
const int64_t SWITCH_USER_DISPLAYMODE_CHANGE_DELAY = 500;
#endif
const int32_t SCREEN_OFF_MIN_DELAY_TIME = 300;
const int32_t SCREEN_WAIT_PICTURE_FRAME_TIME = 1500;
const std::string STATUS_FOLD_HALF = "-z";
const std::string STATUS_EXPAND = "-y";
const std::string STATUS_EXPAND_WITH_SECOND_EXPAND = "-yy";
const std::string STATUS_FOLD = "-p";
const std::string SETTING_LOCKED_KEY = "settings.general.accelerometer_rotation_status";
const ScreenId SCREEN_ID_DEFAULT = 0;
const ScreenId RS_ID_DEFAULT = 0;
const ScreenId SCREEN_ID_FULL = 0;
constexpr size_t MAX_RENDER_PARAM_SIZE = 65536; // 64KB, below IPC parcel limit
const ScreenId SCREEN_ID_MAIN = 5;
const ScreenId SCREEN_ID_PC = 4;
const ScreenId SCREEN_ID_PC_MAIN = 9;
constexpr uint64_t MINIMUM_VIRTUAL_SCREEN_ID = 1000;
constexpr uint64_t MIN_SET_VIRTUAL_SCREEN_ID = 500;
constexpr uint64_t MAX_SET_VIRTUAL_SCREEN_ID = 900;
const ScreenId CONTROL_PANEL_PHYSICAL_ID = 0;
const ScreenId CO_DRIVER_PANEL_PHYSICAL_ID = 6;
constexpr int32_t INVALID_SCB_PID = -1;
static bool g_foldScreenFlag = system::GetParameter("const.window.foldscreen.type", "") != "";
static bool g_setLocalResolution = system::GetIntParameter<int32_t>("const.settings.inner_display_resolution", 0);
static int32_t g_screenRotationOffSet = system::GetIntParameter<int32_t>("const.fold.screen_rotation.offset", 0);
static const int32_t ROTATION_90 = 1;
static const int32_t ROTATION_270 = 3;
#ifdef FOLD_ABILITY_ENABLE
constexpr int32_t REMOVE_DISPLAY_MODE = 0;
constexpr uint32_t MAX_RETRY_NUM = 3;
constexpr uint32_t RETRY_WAIT_MS = 100;
const uint32_t SCREEN_STATE_AOD_OP_TIMEOUT_MS = 300;
#endif
const unsigned int XCOLLIE_TIMEOUT_10S = 10;
const unsigned int XCOLLIE_TIMEOUT_30S = 30;
constexpr int32_t CAST_WIRED_PROJECTION_START = 1005;
constexpr int32_t CAST_WIRED_PROJECTION_STOP = 1007;
constexpr uint32_t SLEEP_TIME_US = 10000;
constexpr int32_t RES_FAILURE_FOR_PRIVACY_WINDOW = -2;
constexpr int32_t IRREGULAR_REFRESH_RATE_SKIP_THRETHOLD = 10;
constexpr float EXTEND_SCREEN_DPI_DEFAULT_PARAMETER = 1.0f;
constexpr float EXTEND_SCREEN_DPI_FOR_PHONE_GAP = 0.4f;
constexpr float ADAPTIVE_SCALE_RATIO_MIN = 0.0f;
constexpr float ADAPTIVE_SCALE_RATIO_MAX = 1.0f;
constexpr float ADAPTIVE_METRIC_MIN = 0.0f;
constexpr float SECONDARY_DISPLAY_FOLD_ANGLE_THRESHOLD = 30.0f;
constexpr size_t MAX_WINDOW_MIRROR_WINDOW_NUM = 1000;

template <typename T>
std::string JoinIds(const std::vector<T>& ids)
{
    std::ostringstream oss;
    for (const auto& id : ids) {
        oss << id << " ";
    }
    return oss.str();
}

bool IsAdaptiveScaleRatioValid(float scaleRatio)
{
    return scaleRatio > ADAPTIVE_SCALE_RATIO_MIN && scaleRatio < ADAPTIVE_SCALE_RATIO_MAX;
}

int32_t ScaleToPixel(float value, float scaleRatio)
{
    return std::max(1, static_cast<int32_t>(std::lround(value * scaleRatio)));
}

// Scales display size by scaleRatio so the app renders at a lower resolution.
void ScaleAdaptiveDisplaySize(const sptr<DisplayInfo>& displayInfo, float scaleRatio)
{
    displayInfo->SetWidth(ScaleToPixel(displayInfo->GetWidth(), scaleRatio));
    displayInfo->SetHeight(ScaleToPixel(displayInfo->GetHeight(), scaleRatio));
    displayInfo->SetAvailableWidth(static_cast<uint32_t>(ScaleToPixel(
        displayInfo->GetAvailableWidth(), scaleRatio)));
    displayInfo->SetAvailableHeight(static_cast<uint32_t>(ScaleToPixel(
        displayInfo->GetAvailableHeight(), scaleRatio)));
}

// Scales all metrics by the same ratio so the vp layout keeps unchanged and only the
// render resolution drops.
void ScaleAdaptiveDisplayMetrics(const sptr<DisplayInfo>& displayInfo, float scaleRatio)
{
    float density = displayInfo->GetVirtualPixelRatio();
    float densityInCurResolution = displayInfo->GetDensityInCurResolution();
    float defaultDensity = displayInfo->GetDefaultVirtualPixelRatio();
    float xDpi = displayInfo->GetXDpi();
    float yDpi = displayInfo->GetYDpi();
    if (density > ADAPTIVE_METRIC_MIN) {
        displayInfo->SetVirtualPixelRatio(density * scaleRatio);
        displayInfo->SetDpi(static_cast<int32_t>(std::lround(density * scaleRatio * DOT_PER_INCH)));
    }
    if (densityInCurResolution > ADAPTIVE_METRIC_MIN) {
        displayInfo->SetDensityInCurResolution(densityInCurResolution * scaleRatio);
    }
    if (defaultDensity > ADAPTIVE_METRIC_MIN) {
        displayInfo->SetDefaultVirtualPixelRatio(defaultDensity * scaleRatio);
    }
    if (xDpi > ADAPTIVE_METRIC_MIN) {
        displayInfo->SetXDpi(xDpi * scaleRatio);
    }
    if (yDpi > ADAPTIVE_METRIC_MIN) {
        displayInfo->SetYDpi(yDpi * scaleRatio);
    }
}

// Explicit overrides; 0 keeps the original. dpi follows density x 160.
void OverrideAdaptiveDisplayMetrics(const sptr<DisplayInfo>& displayInfo,
    const DMAdaptiveResolutionConfig& config)
{
    if (config.density_ > ADAPTIVE_METRIC_MIN) {
        displayInfo->SetVirtualPixelRatio(config.density_);
        displayInfo->SetDensityInCurResolution(config.density_);
        displayInfo->SetDefaultVirtualPixelRatio(config.density_);
        displayInfo->SetDpi(static_cast<int32_t>(std::lround(config.density_ * DOT_PER_INCH)));
    }
    if (config.xDpi_ > ADAPTIVE_METRIC_MIN) {
        displayInfo->SetXDpi(config.xDpi_);
    }
    if (config.yDpi_ > ADAPTIVE_METRIC_MIN) {
        displayInfo->SetYDpi(config.yDpi_);
    }
}

static const int32_t AUTO_ROTATE_OFF = 0;
static const int NOTIFY_EVENT_FOR_DUAL_FAILED = 0;
static const int NOTIFY_EVENT_FOR_DUAL_SUCESS = 1;
static const int NO_NEED_NOTIFY_EVENT_FOR_DUAL = 2;
static bool g_isPcDevice = false;
static bool g_isVirtualScreenBoot = false;
static float g_extendScreenDpiCoef = EXTEND_SCREEN_DPI_DEFAULT_PARAMETER;
static uint32_t g_internalWidth = 3120;
#ifdef WM_MULTI_SCREEN_CTL_ABILITY_ENABLE
constexpr uint32_t NUMBER_OF_PHYSICAL_SCREEN = 2;
constexpr uint32_t NUMBER_OF_PHYSICAL_SCREEN_THREE = 3;
constexpr bool ADD_VOTE = true;
constexpr bool REMOVE_VOTE = false;
constexpr uint32_t OLED_60_HZ = 60;
#endif
constexpr uint32_t FOUR_K_WIDTH = 3840;
constexpr uint32_t THREE_K_WIDTH = 3000;
constexpr uint32_t ONE_K_WIDTH = 1920;
constexpr uint32_t ONE_K_HEIGHT = 1080;
constexpr uint32_t DEFAULT_PHY_WIDTH = 530;
constexpr uint32_t DEFAULT_PHY_HEIGHT = 290;
constexpr uint32_t DEFAULT_ONE_K_DENSITY = 1;
constexpr uint32_t WAIT_FOR_DEFAULT_DISPLAY_TIMEOUT_MS = 10000; 

const int32_t ROTATE_POLICY = system::GetIntParameter("const.window.device.rotate_policy", 0);
const int32_t DESKTOPPCTYPE = system::GetIntParameter("const.product.has_buildin_screen", 1);
const bool SUPPORT_DPI_SCALING = system::GetBoolParameter("const.desktop.is_support_scale_with_dpi", false);
constexpr int32_t FOLDABLE_DEVICE { 2 };
constexpr float DEFAULT_PIVOT = 0.5f;
constexpr float DEFAULT_SCALE = 1.0f;
constexpr float SECONDARY_ROTATION_90 = 90.0F;
constexpr float SECONDARY_ROTATION_270 = 270.0F;
static const constexpr char* SET_SETTING_DPI_KEY {"default_display_dpi"};
const std::vector<std::string> ROTATION_DEFAULT = {"0", "1", "2", "3"};
const std::vector<std::string> ORIENTATION_DEFAULT = {"0", "1", "2", "3"};
std::vector<float> extendScreenDpiOptions {};
constexpr int32_t EXTEND_SCREEN_DPI_OPTIONS_COUNT { 16 }; // The number of supported independent dpi
constexpr float EXTEND_SCREEN_DPI_MIN_VALUE { 136.0f }; // Minimum value supported by independent dpi
constexpr float EXTEND_SCREEN_DPI_INCREASE_STEP { 24.0f }; // The difference in adjacent gears supported by independent dpi
constexpr float EXTEND_SCREEN_DPI_BASELINE { 160.0f };
static bool g_offScreenRenderValue = true;
const std::string SETTING_OFF_SCREEN_RENDERING_SWITCH_KEY = "off_screen_rendering_switch";
const int32_t SCREEN_SCAN_TYPE = system::GetIntParameter<int32_t>("const.window.screen.scan_type", 0);
constexpr float PHYSICAL_MASS = 1.6f;

constexpr int32_t SCAN_TYPE_VERTICAL = 1;
constexpr int32_t ROTATION_90_INT = 90;
constexpr int32_t ROTATION_180_INT = 180;
constexpr int32_t ROTATION_270_INT = 270;
constexpr uint32_t ROTATION_MOD = 4;

#ifdef WM_MULTI_SCREEN_ENABLE
const ScreenId SCREEN_ID_OUTER_ONLY = 0;
const std::string SCREEN_EXTEND = "extend";
const std::string SCREEN_MIRROR = "mirror";
const std::string MULTI_SCREEN_EXIT_STR = "exit";
const std::string MULTI_SCREEN_ENTER_STR = "enter";
const int32_t CV_WAIT_SCREEN_MASK_MS = 500;
#endif
const bool IS_COORDINATION_SUPPORT =
    OHOS::system::GetBoolParameter("const.window.foldabledevice.is_coordination_support", false);
const static uint32_t MAX_INTERVAL_US = 1800000000; //30分钟
const int32_t MAP_SIZE = 300;
const int32_t PRODUCT_CODE_SIZE = 4;
const std::string NO_EXIST_BUNDLE_NAME = "null";
ScreenCache<int32_t, std::string> g_uidVersionMap(MAP_SIZE, NO_EXIST_BUNDLE_NAME);

const std::string FAULT_DESCRIPTION = "842003014";
const std::string FAULT_SUGGESTION = "542003014";
constexpr uint32_t COMMON_EVENT_SERVICE_ID = 3299;
const bool IS_SUPPORT_PC_MODE = system::GetBoolParameter("const.window.support_window_pcmode_switch", false);
const std::set<std::string> INDIVIDUAL_SCREEN_GROUP_SET = {
    "CeliaView", "DevEcoViewer", "Cooperation-multi", "HwCast_AppModeDisplay", "HiCar", "SuperLauncher",
    "MultiScreenInteract"};
const long GET_HDR_PIXELMAP_TIMEOUT = 2000;
const int32_t CV_WAIT_UPDATE_AVAILABLE_MS = 500;
const static uint32_t PIXMAP_VECTOR_SIZE = 2;
static const uint32_t SDR_PIXMAP = 0;

const int32_t MAIN_STATUS_WIDTH = 0;
const int32_t MAIN_STATUS_HEIGHT = 1;
const int32_t FULL_STATUS_WIDTH = 2;
const int32_t FULL_STATUS_HEIGHT = 3;
const int32_t GLOBAL_FULL_STATUS_WIDTH = 4;
const int32_t SCREEN_HEIGHT = 5;
const int32_t FULL_STATUS_OFFSET_X = 6;
const int32_t FULL_STATUS_OFFSET_Y = 7;
const int32_t GLOBAL_FULL_STATUS_OFFSET_Y = 8;

constexpr int32_t STATUS_PARAM_VALID_INDEX = 4;
constexpr uint32_t MAIN_STATUS_DEFAULT_WIDTH = 1008;
constexpr uint32_t SCREEN_DEFAULT_HEIGHT = 2232;
const ScreenId SCREEN_GROUP_ID_DEFAULT = 1;
const std::string SCREEN_NAME_EXTEND = "ExtendedDisplay";
const std::string SCREEN_NAME_CAST = "CastEngine";

const bool CORRECTION_ENABLE = system::GetIntParameter<int32_t>("const.system.sensor_correction_enable", 0) == 1;
const std::string DISPLAYMODE_CORRECTION = system::GetParameter("const.dms.rotation_correction", "");
constexpr uint32_t EXPECT_DISPLAY_MODE_CORRECTION_SIZE = 2;
constexpr int32_t PARAM_NUM_TEN = 10;
const int32_t AOD_POWER_ON = 0;
const int32_t AOD_POWER_OFF = 1;

const std::string DEVICE_TYPE = system::GetParameter("const.product.devicetype", "unknown");
const std::vector<std::string> CAPTURE_DEVICE = {"phone", "2in1", "tablet", "default"};

constexpr int32_t COLD_SWITCH_ANIMATE_TIMEOUT_MILLISECONDS = 18000;
constexpr int32_t HOT_SWITCH_ANIMATE_MODECHANGE_TIMEOUT_MILLISECONDS = 1000;
constexpr int32_t HOT_SWITCH_ANIMATE_TIMEOUT_MILLISECONDS = 0;

constexpr float POSITION_Z_DEFAULT = 2.0f;
constexpr float POSITION_Z_HIGH = 3.0f;
constexpr float POSITION_Z_LOW = 1.0f;

const uint32_t FOLD_SCREEN_STATE_MACHINE_REF_COUNT = 1;
const uint32_t SCREEN_STATE_MACHINE_REF_COUNT = 0;

const uint32_t FREEZE_SCREEN_MAX_COUNT = 150;
const uint32_t FREEZE_SCREEN_RETRY_DELAY_MS = 2000;
const uint32_t UNFREEZE_SCREEN_DELAY_MS = 2000;
const std::string REAL_DEVICE_RADIUS = system::GetParameter("const.product.real_device_radius", "");

const int32_t RSERROR_SUCCESS = 0;

const int32_t EXTEND_DISPLAY_FUNCTIONS = system::GetIntParameter("const.settings.extend_display_function_list", 0);
const int32_t RESOLUTION_EFFECT_OS_MODE_RECOVER =
    system::GetIntParameter("const.product.os_mode_restore_resolution", 0);
const int32_t RESOLUTION_EFFECT_FEATURE_MASK = 2;
const int32_t IS_OS_SWITCH_PAD_NEED_RECOVER_MASK = 1;
const int32_t SUPPORT_COMPATIBLE_MODE_MASK = 4;
const bool SUPPORT_COMPATIBLE_MODE =
    (EXTEND_DISPLAY_FUNCTIONS & SUPPORT_COMPATIBLE_MODE_MASK) == SUPPORT_COMPATIBLE_MODE_MASK;
const bool IS_SUPPORT_RESOLUTION_EFFECT_CHANGE = EXTEND_DISPLAY_FUNCTIONS & RESOLUTION_EFFECT_FEATURE_MASK;	 
const bool IS_OS_SWITCH_PAD_NEED_RECOVER =
    RESOLUTION_EFFECT_OS_MODE_RECOVER & IS_OS_SWITCH_PAD_NEED_RECOVER_MASK;

static const std::map<ScreenPowerStatus, DisplayPowerEvent> SCREEN_STATUS_POWER_EVENT_MAP = {
    {ScreenPowerStatus::POWER_STATUS_ON, DisplayPowerEvent::DISPLAY_ON},
    {ScreenPowerStatus::POWER_STATUS_OFF, DisplayPowerEvent::DISPLAY_OFF},
    {ScreenPowerStatus::POWER_STATUS_DOZE, DisplayPowerEvent::DISPLAY_DOZE},
    {ScreenPowerStatus::POWER_STATUS_DOZE_SUSPEND, DisplayPowerEvent::DISPLAY_DOZE_SUSPEND}
};

static const std::map<DisplayState, ScreenPowerEvent> POWER_STATE_CHANGE_MAP = {
    {DisplayState::DOZE, ScreenPowerEvent::SET_DISPLAY_STATE_DOZE},
    {DisplayState::DOZE_SUSPEND, ScreenPowerEvent::SET_DISPLAY_STATE_DOZE_SUSPEND}
};

static const std::unordered_map<std::string, GraphicCM_ColorSpaceType> GRAPHIC_COLOR_SPACE_MAP = {
    {"sRGB", GraphicCM_ColorSpaceType::GRAPHIC_CM_SRGB_FULL},
    {"p3", GraphicCM_ColorSpaceType::GRAPHIC_CM_P3_FULL}
};

#ifdef TP_FEATURE_ENABLE
constexpr int32_t TP_TYPE_EXTENDED_SCREEN = 32;
#endif

inline bool IsAgentTypeNeedFilter(DisplayManagerAgentType type)
{
    return type == DisplayManagerAgentType::DISPLAY_EVENT_LISTENER ||
           type == DisplayManagerAgentType::SCREEN_EVENT_LISTENER ||
           type == DisplayManagerAgentType::BRIGHTNESS_INFO_CHANGED_LISTENER ||
           type == DisplayManagerAgentType::CAPTURE_STATUS_CHANGED_LISTENER ||
           type == DisplayManagerAgentType::PRIVATE_WINDOW_LISTENER;
}

// based on the bundle_util
// LCOV_EXCL_START
inline int32_t GetUserIdByCallingUid()
{
    int32_t uid = IPCSkeleton::GetCallingUid();
    TLOGD(WmsLogTag::WMS_MULTI_USER, "get calling uid(%{public}d)", uid);
    if (uid <= INVALID_UID) {
        TLOGNFE(WmsLogTag::WMS_MULTI_USER, "uid is illegal: %{public}d", uid);
        return INVALID_USER_ID;
    }
    return uid / BASE_USER_RANGE;
}
// LCOV_EXCL_STOP
} // namespace

WM_IMPLEMENT_SINGLE_INSTANCE(ScreenSessionManager)

void ScreenSessionManager::InitExtendScreenDpiOptions()
{
    for (int i = 0; i < EXTEND_SCREEN_DPI_OPTIONS_COUNT; ++i) {
        extendScreenDpiOptions.push_back(EXTEND_SCREEN_DPI_MIN_VALUE
            + EXTEND_SCREEN_DPI_INCREASE_STEP * static_cast<float>(i));
    }
}

static void* g_dmsExtHandler = nullptr;
void ScreenSessionManager::LoadDmsExtension()
{
    TLOGNFE(WmsLogTag::DMS, "LoadDmsExtension start");
    if (g_dmsExtHandler != nullptr) {
        dlclose(g_dmsExtHandler);
        g_dmsExtHandler = nullptr;
    }
    int32_t cnt = 0;
    int32_t retryTimes = 3;
    do {
        cnt++;
        g_dmsExtHandler = dlopen(EXT_PLUGIN_SO_PATH.c_str(), RTLD_NOW | RTLD_NODELETE);
        TLOGNFI(WmsLogTag::DMS, "dlopen %{public}s, retry cnt: %{public}d", EXT_PLUGIN_SO_PATH.c_str(), cnt);
        if (g_dmsExtHandler == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "dlopen failed: %{public}s", dlerror());
        }
        usleep(SLEEP_TIME_US);
    } while (!g_dmsExtHandler && cnt < retryTimes);
}
bool ScreenSessionManager::GetScreenSessionMngSystemAbility()
{
#ifdef FOLD_ABILITY_ENABLE
    DMS::ProductExtWrapper::InitProductExtWrapper();
#else
    ScreenSessionManager::LoadDmsExtension();
#endif
    return SystemAbility::MakeAndRegisterAbility(&ScreenSessionManager::GetInstance());
}
const bool REGISTER_RESULT = !SceneBoardJudgement::IsSceneBoardEnabled() ? false : ScreenSessionManager::GetScreenSessionMngSystemAbility();

ScreenSessionManager::ScreenSessionManager()
    : SystemAbility(DISPLAY_MANAGER_SERVICE_SA_ID, true), rsInterface_(RSInterfaces::GetInstance())
{
    screenEventTracker_.RecordEvent("Dms construct.");
    LoadScreenSceneXml();
    screenOffDelay_ = CV_WAIT_SCREENOFF_MS;
    screenOnDelay_ = CV_WAIT_SCREENON_MS;
    taskScheduler_ = std::make_shared<SafeTaskScheduler>(SCREEN_SESSION_MANAGER_THREAD);
    screenPowerTaskScheduler_ = std::make_shared<SafeTaskScheduler>(SCREEN_SESSION_MANAGER_SCREEN_POWER_THREAD);
    ffrtQueueHelper_ = std::make_shared<FfrtQueueHelper>();
    screenCutoutController_ = new (std::nothrow) ScreenCutoutController();
    if (!screenCutoutController_) {
        TLOGNFE(WmsLogTag::DMS, "screenCutoutController_ is nullptr");
    }
    sessionDisplayPowerController_ = new SessionDisplayPowerController(
        std::bind(&ScreenSessionManager::NotifyDisplayStateChange, this,
            std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4));
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        g_foldScreenFlag = false;
    }
    if (FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
        HandleSuperMultiFoldScreenPowerInit();
    }
    ScreenStateMachine::GetInstance().SetTransitionState(ScreenTransitionState::SCREEN_INIT);
    if (g_foldScreenFlag) {
        ScreenStateMachine::GetInstance().InitStateMachine(FOLD_SCREEN_STATE_MACHINE_REF_COUNT);
        HandleFoldScreenPowerInit();
    } else {
        ScreenStateMachine::GetInstance().InitStateMachine(SCREEN_STATE_MACHINE_REF_COUNT);
    }
    if (FoldScreenStateInternel::IsSecondaryDisplayFoldDevice() ||
        FoldScreenStateInternel::IsSecondaryDisplaySuperFoldDevice()) {
        InitSecondaryDisplayPhysicalParams();
    }
    SetFirstSCBConnect(true);
    SetOnBootAnimation(true);
    isBoot_ = ScreenSceneConfig::GetIsBoot();
    WatchParameter(BOOTEVENT_BOOT_COMPLETED.c_str(), BootFinishedCallback, this);

    isSupportCapture_ = IsSupportCapture();
    isSupportSecondaryDisplay_ = system::GetBoolParameter("const.display.support_secondary_display", false);
    if (SUPPORT_COMPATIBLE_MODE) {
        InitExtendScreenDpiOptions();
    }
}

bool SortByScreenId(const ScreenId& screenIdA, const ScreenId& screenIdB)
{
    return static_cast<int32_t>(screenIdA) < static_cast<int32_t>(screenIdB);
}

// LCOV_EXCL_START
bool ScreenSessionManager::GetPcStatus() const
{
    std::lock_guard<std::mutex> lock(setPcStatusMutex_);
    return g_isPcDevice;
}

void ScreenSessionManager::SetPcStatus(bool isPc) {
    std::lock_guard<std::mutex> lock(setPcStatusMutex_);
    g_isPcDevice = isPc;
}

void ScreenSessionManager::SetNeedAnotherScreenKeepOffFake(bool needAnotherScreenKeepOffFake)
{
    needAnotherScreenKeepOffFakeFlag_.store(needAnotherScreenKeepOffFake, std::memory_order_release);
}

bool ScreenSessionManager::GetNeedAnotherScreenKeepOffFake()
{
    return needAnotherScreenKeepOffFakeFlag_.load(std::memory_order_acquire);
}

ScreenRotation ScreenSessionManager::ConvertOffsetToCorrectRotation(int32_t phyOffset)
{
    ScreenRotation offsetRotation = ScreenRotation::ROTATION_0;
    switch (phyOffset) {
        case 90: // Rotation 90 degree
            offsetRotation = ScreenRotation::ROTATION_270;
            break;
        case 180: // Rotation 180 degree
            offsetRotation = ScreenRotation::ROTATION_180;
            break;
        case 270: // Rotation 270 degree
            offsetRotation = ScreenRotation::ROTATION_90;
            break;
        default:
            offsetRotation = ScreenRotation::ROTATION_0;
            break;
    }
    return offsetRotation;
}

Rotation ScreenSessionManager::ConvertIntToRotation(int32_t rotation)
{
    Rotation targetRotation = Rotation::ROTATION_0;
    switch (rotation) {
        case ROTATION_90_INT:
            targetRotation = Rotation::ROTATION_90;
            break;
        case ROTATION_180_INT:
            targetRotation = Rotation::ROTATION_180;
            break;
        case ROTATION_270_INT:
            targetRotation = Rotation::ROTATION_270;
            break;
        default:
            targetRotation = Rotation::ROTATION_0;
            break;
    }
    return targetRotation;
}

void ScreenSessionManager::HandleFoldScreenPowerInit()
{
#ifdef FOLD_ABILITY_ENABLE
    TLOGNFI(WmsLogTag::DMS, "Enter");
    if (FoldScreenStateInternel::IsLoadDmsExt()) {
        foldScreenController_ = new (std::nothrow) DMS::FoldScreenBaseController();
    } else {
        foldScreenController_ = new (std::nothrow) FoldScreenController(displayInfoMutex_, screenPowerTaskScheduler_);
    }
    
    if (!foldScreenController_) {
        TLOGNFE(WmsLogTag::DMS, "foldScreenController_ is nullptr");
        return;
    }
    if (FoldScreenStateInternel::IsLoadDmsExt()) {
        InitScreenActiveModeRectMap();
    }
    foldScreenController_->SetOnBootAnimation(true);
    if (FoldScreenStateInternel::IsSingleDisplayPocketFoldDevice()) {
        SetFoldScreenPowerInit([&]() {
            foldScreenController_->BootAnimationFinishPowerInit();
            FixPowerStatus();
            foldScreenController_->SetOnBootAnimation(false);
            RegisterApplicationStateObserver();
        });
    } else {
        // 后续其他设备rs上电规格将陆续迁移到BootAnimationFinishPowerInit中
        FoldScreenPowerInit();
    }
#endif
}

void ScreenSessionManager::HandleSuperMultiFoldScreenPowerInit()
{
#ifdef FOLD_ABILITY_ENABLE
    TLOGNFI(WmsLogTag::DMS, "register power init");
    SuperFoldPolicy::GetInstance().SetOnBootAnimation(true);
    SetFoldScreenPowerInit([&]() {
        TLOGNFI(WmsLogTag::DMS, "init super multi screen power");
        SuperFoldPolicy::GetInstance().BootAnimationFinishPowerInit();
        FixPowerStatus();
        SuperFoldPolicy::GetInstance().SetOnBootAnimation(false);
    });
#endif
}

void ScreenSessionManager::InitScreenActiveModeRectMap()
{
    if (foldScreenController_ == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "foldScreenController is nullptr");
        return;
    }
    std::lock_guard<std::mutex> lock(screenActiveModeRectMapMutex_);
    screenActiveModeRectMap_ = foldScreenController_->GetScreenActiveModeRectMap();
}

const std::map<FoldDisplayMode, RRect>& ScreenSessionManager::GetScreenActiveModeRectMap()
{
    std::lock_guard<std::mutex> lock(screenActiveModeRectMapMutex_);
    return screenActiveModeRectMap_;
}

bool ScreenSessionManager::IsSupportCoordination()
{
    // only psd return false
    return !FoldScreenStateInternel::IsDualDisplayFoldDevice() || IS_COORDINATION_SUPPORT;
}

void ScreenSessionManager::FoldScreenPowerInit()
{
#ifdef FOLD_ABILITY_ENABLE
    SetFoldScreenPowerInit([&]() {
        if (!foldScreenController_) {
            TLOGNFE(WmsLogTag::DMS, "foldScreenController_ is nullptr");
            return;
        }
        foldScreenController_->SetIsClearingBootAnimation(true);
        // PostBootPowerTask
        PostBootPowerTask();
        ScreenStateMachine::GetInstance().IncScreenStateInitRef();
        FixPowerStatus(true);
        foldScreenController_->SetIsClearingBootAnimation(false);
        foldScreenController_->SetOnBootAnimation(false);
        RegisterApplicationStateObserver();
    });
#endif
}

void ScreenSessionManager::PostBootPowerTask() {
#ifdef FOLD_ABILITY_ENABLE
    ScreenId currentScreenId = foldScreenController_->GetCurrentScreenId();
    int64_t timeStamp = 50;
#ifdef TP_FEATURE_ENABLE
    int32_t tpType = 12;
    std::string fullTpChange = "0";
    std::string mainTpChange = "1";
#endif
    auto bootPowerTask = [&] {
        if (currentScreenId == SCREEN_ID_FULL) {
            TLOGNFI(WmsLogTag::DMS, "ScreenSessionManager Fold Screen Power Full animation Init 1.");
            SetRSScreenPowerStatusExt(SCREEN_ID_FULL, ScreenPowerStatus::POWER_STATUS_OFF_FAKE);
            if (IsSupportCoordination()) {
                SetNeedAnotherScreenKeepOffFake(true);
                SetRSScreenPowerStatusExt(SCREEN_ID_MAIN, ScreenPowerStatus::POWER_STATUS_ON);
                SetNeedAnotherScreenKeepOffFake(false);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(timeStamp));
            TLOGNFI(WmsLogTag::DMS, "ScreenSessionManager Fold Screen Power Full animation Init 2.");
#ifdef TP_FEATURE_ENABLE
            rsInterface_.SetTpFeatureConfig(tpType, fullTpChange.c_str());
#endif
            SetRSScreenPowerStatusExt(SCREEN_ID_MAIN, ScreenPowerStatus::POWER_STATUS_OFF);
            foldScreenController_->AddOrRemoveDisplayNodeToTree(SCREEN_ID_MAIN, REMOVE_DISPLAY_MODE);
            SetRSScreenPowerStatusExt(SCREEN_ID_FULL, ScreenPowerStatus::POWER_STATUS_ON,
                ScreenPowerOnReason::SAME_DISPLAY_TO_SINGLE_DISPLAY);
        } else if (currentScreenId == SCREEN_ID_MAIN) {
            TLOGNFI(WmsLogTag::DMS, "ScreenSessionManager Fold Screen Power Main animation Init 3.");
            SetRSScreenPowerStatusExt(SCREEN_ID_MAIN, ScreenPowerStatus::POWER_STATUS_OFF_FAKE);
            if (IsSupportCoordination()) {
                SetNeedAnotherScreenKeepOffFake(true);
                SetRSScreenPowerStatusExt(SCREEN_ID_FULL, ScreenPowerStatus::POWER_STATUS_ON);
                SetNeedAnotherScreenKeepOffFake(false);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(timeStamp));
            TLOGNFI(WmsLogTag::DMS, "ScreenSessionManager Fold Screen Power Main animation Init 4.");
#ifdef TP_FEATURE_ENABLE
            rsInterface_.SetTpFeatureConfig(tpType, mainTpChange.c_str());
#endif
            SetRSScreenPowerStatusExt(SCREEN_ID_FULL, ScreenPowerStatus::POWER_STATUS_OFF);
            foldScreenController_->AddOrRemoveDisplayNodeToTree(SCREEN_ID_FULL, REMOVE_DISPLAY_MODE);
            SetRSScreenPowerStatusExt(SCREEN_ID_MAIN, ScreenPowerStatus::POWER_STATUS_ON,
                ScreenPowerOnReason::SAME_DISPLAY_TO_SINGLE_DISPLAY);
        } else {
            TLOGNFI(WmsLogTag::DMS, "ScreenSessionManager Fold Screen Power Init, invalid active screen id");
        }
    };
    screenPowerTaskScheduler_->PostVoidSyncTask(bootPowerTask, __func__);
#endif
}

void ScreenSessionManager::FixPowerStatus(bool isSync)
{
    if (!PowerMgr::PowerMgrClient::GetInstance().IsScreenOn()) {
        if (isSync) {
            PowerMgr::PowerMgrClient::GetInstance().WakeupDevice();
        } else {
            PowerMgr::PowerMgrClient::GetInstance().WakeupDeviceAsync();
        }
        TLOGNFI(WmsLogTag::DMS, "Fix Screen Power State");
    }
}

void ScreenSessionManager::Init()
{
    if (ScreenSceneConfig::GetExternalScreenDefaultMode() == "none" ||
        system::GetBoolParameter(IS_PC_MODE_KEY, false)) {
        g_isPcDevice = true;
    }
    if (system::GetParameter("soc.boot.mode", "") != "rescue") {
        uint64_t interval = g_isPcDevice ? 10 * 1000 : 5 * 1000; // 10 second for PC
        if (HiviewDFX::Watchdog::GetInstance().AddThread(
            SCREEN_SESSION_MANAGER_THREAD, taskScheduler_->GetEventHandler(), interval)) {
            TLOGNFW(WmsLogTag::DMS, "Add thread %{public}s to watchdog failed.", SCREEN_SESSION_MANAGER_THREAD.c_str());
        }
        if (HiviewDFX::Watchdog::GetInstance().AddThread(
            SCREEN_SESSION_MANAGER_SCREEN_POWER_THREAD, screenPowerTaskScheduler_->GetEventHandler(), interval)) {
            TLOGNFW(WmsLogTag::DMS, "Add thread %{public}s to watchdog failed.",
                SCREEN_SESSION_MANAGER_SCREEN_POWER_THREAD.c_str());
        }
    } else {
        TLOGNFI(WmsLogTag::DMS, "Dms in rescue mode, not need watchdog.");
        screenEventTracker_.RecordEvent("Dms in rescue mode, not need watchdog.");
    }
    if (!LoadMotionSensor()) {
        screenEventTracker_.RecordEvent("Dms load motion plugin failed.");
        TLOGNFW(WmsLogTag::DMS, "load motion plugin failed.");
    }
    AodLibInit();
    RegisterScreenChangeListener();
    RegisterRSListeners();
    if(FoldScreenStateInternel::IsSecondaryDisplayFoldDevice() ||
        FoldScreenStateInternel::IsLoadDmsExt() ||
        FoldScreenStateInternel::IsSingleDisplayPocketFoldDevice() ||
        FoldScreenStateInternel::IsSingleDisplayFoldDevice()) {
        RegisterFoldNotSwitchingListener();
    }
    if (!ScreenSceneConfig::IsSupportRotateWithSensor()) {
        TLOGNFI(WmsLogTag::DMS, "Current type not support SetSensorSubscriptionEnabled.");
    } else if (IsOnBootAnimation() ||
        GetScreenPower(SCREEN_ID_FULL) == ScreenPowerState::POWER_ON ||
        GetScreenPower(SCREEN_ID_MAIN) == ScreenPowerState::POWER_ON) {
        // 多屏设备只要有屏幕亮,GetScreenPower获取的任意一块屏幕状态均是ON
        SetSensorSubscriptionEnabled();
        screenEventTracker_.RecordEvent("Dms subscribed to sensor successfully.");
    }
    ScreenSessionPublish::GetInstance().InitPublishEvents();
    screenEventTracker_.RecordEvent("Dms init end.");
    WaitForDefaultDisplayReady();
}

void ScreenSessionManager::WaitForDefaultDisplayReady()
{
    if (HasInternalScreen()) {
        TLOGNFI(WmsLogTag::DMS, "has build in screen, no need to wait");
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "waiting for physical screen to be detected");
    auto task = [this] {
        std::lock_guard<std::mutex> lock(onScreenChangeMutex_);
        if (HasRealScreenConnect()) {
            TLOGNFW(WmsLogTag::DMS, "has hotpluged screen");
            return;
        }
        TLOGNFW(WmsLogTag::DMS, "timeout waiting for physical screen, active screen change callback");
        OnScreenChange(NONE_PHYSICAL_SCREEN_ID, ScreenEvent::CONNECTED);
    };
    taskScheduler_->RemoveTask("WaitForDefaultDisplayReady");
    taskScheduler_->PostAsyncTask(task, "WaitForDefaultDisplayReady", WAIT_FOR_DEFAULT_DISPLAY_TIMEOUT_MS);
}


void ScreenSessionManager::CreateScreenForBoot()
{
    if (HasRealScreenConnect()) {
        TLOGNFW(WmsLogTag::DMS, "has hotpluged screen");
        return;
    }
    sptr<ScreenSession> defaultScreenSession =
        CreateDefaultVirtualScreen(ScreenSessionReason::CREATE_SESSION_FOR_VIRTUAL);
    if (defaultScreenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    ScreenId rsScreenId = defaultScreenSession->GetRSScreenId();
    if (GetClientProxy() == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "boot client proxy is nullptr");
#ifdef POWERMGR_DISPLAY_MANAGER_ENABLE
    if (isBoot_ && isUpdatePowerStateNeeded_) {
        TLOGNFI(WmsLogTag::DMS, "Update screen power state to display power manager");
        DisplayPowerMgr::DisplayPowerMgrClient::GetInstance().UpdateScreenPowerState(true);
        isUpdatePowerStateNeeded_ = false;
    }
#endif
    } else {
        TLOGNFI(WmsLogTag::DMS, "boot screen connect");
        HandleScreenConnectEvent(defaultScreenSession, defaultScreenSession->GetScreenId(), ScreenEvent::CONNECTED);
    }
    g_isVirtualScreenBoot = true;
}

sptr<ScreenSession> ScreenSessionManager::CreateDefaultVirtualScreen(ScreenSessionReason reason)
{
    sptr<Surface> psurface_ = nullptr; // producer surface
    ScreenId defaultRSScreenId = rsInterface_.CreateVirtualScreen("PCVirtualScreen", ONE_K_WIDTH,
        ONE_K_HEIGHT, psurface_, SCREEN_ID_INVALID, 0, {});
    INC_DMS_LABEL(LABEL_CREATE_DEFAULT_VIRTUAL_SCREEN);
    if (defaultRSScreenId == SCREEN_ID_INVALID) {
        INC_DMS_LABEL(LABEL_CREATE_DEFAULT_VIRTUAL_SCREEN_FAIL);
        TLOGNFE(WmsLogTag::DMS, "vitual screen create failed");
        return nullptr;
    }
    ScreenProperty property;
    RSScreenModeInfo screenModeInfo = RSScreenModeInfo();
    screenModeInfo.SetScreenWidth(ONE_K_WIDTH);
    screenModeInfo.SetScreenHeight(ONE_K_HEIGHT);
    RSScreenCapability screenCapability = RSScreenCapability();
    screenCapability.SetPhyWidth(DEFAULT_PHY_WIDTH);
    screenCapability.SetPhyHeight(DEFAULT_PHY_HEIGHT);
    InitScreenProperty(SCREEN_ID_DEFAULT, screenModeInfo, screenCapability, property);
    {
        std::lock_guard<std::recursive_mutex> lock_phy(phyScreenPropMapMutex_);
        phyScreenPropMap_[defaultRSScreenId] = property;
    }
    
    auto screenSession = CreateZeroScreenSession(SCREEN_ID_DEFAULT, defaultRSScreenId, property, reason);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        rsInterface_.RemoveVirtualScreen(defaultRSScreenId);
        return nullptr;
    }
    // Register DMS as listener so power events can be dispatched on the placeholder
    // virtual screen, consistent with GetOrCreateScreenSession and CreateVirtualScreen.
    screenSession->RegisterScreenChangeListener(this);
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMap_.insert(std::make_pair(SCREEN_ID_DEFAULT, screenSession));
    }
    {
        std::lock_guard<std::recursive_mutex> lock(physicalScreenSessionMapMutex_);
        physicalScreenSessionMap_[SCREEN_ID_DEFAULT] = screenSession;
    }
    screenIdManager_.CreateScreenId(SCREEN_ID_DEFAULT, defaultRSScreenId);
    return screenSession;
}

sptr<ScreenSession> ScreenSessionManager::CreateZeroScreenSession(ScreenId screenId, ScreenId rsId,
    ScreenProperty& property, ScreenSessionReason reason)
{
    std::string screenName = "PCVirtualScreen";
    ScreenSessionConfig config = {
        .screenId = screenId,
        .rsId = rsId,
        .defaultScreenId = screenId,
        .name = screenName,
        .property = property,
    };
    sptr<ScreenSession> screenSession = nullptr;
    screenSession = new ScreenSession(config, reason);
    screenSession->SetIsExtend(false);
    screenSession->SetScreenCombination(ScreenCombination::SCREEN_MAIN);
    screenSession->SetIsInternal(true);
    screenSession->SetIsCurrentInUse(true);
    screenSession->SetIsPcUse(g_isPcDevice ? true : false);
    screenSession->SetDisplayGroupId(DISPLAY_GROUP_ID_DEFAULT);
    screenSession->SetMainDisplayIdOfGroup(MAIN_SCREEN_ID_DEFAULT);
    screenSession->SetScreenType(ScreenType::VIRTUAL);
    screenSession->SetScreenTypeInfo(ScreenTypeInfo::VIRTUAL);
    return screenSession;
}

void ScreenSessionManager::OneScreenConnect(sptr<ScreenSession> connectScreenSession,
    ScreenId screenId, bool& needChangeScreenSession)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    if (HasInternalScreen()) {
        TLOGNFW(WmsLogTag::DMS, "has build in screen");
        return;
    }
    if (CountRealPhysicalScreens() > 1) {
        TLOGNFW(WmsLogTag::DMS, "has real screen connect");
        return;
    }
    auto currentScreenSession = GetScreenSession(SCREEN_ID_DEFAULT);
    if (currentScreenSession != nullptr) {
        needChangeScreenSession = true;
    }
    if (needChangeScreenSession) {
        ScreenId zeroScreenRsId = currentScreenSession->GetRSScreenId();
        std::shared_ptr<RSDisplayNode> displayNode = nullptr;
        displayNode = currentScreenSession->GetDisplayNode();
        DeleteScreen(currentScreenSession);
        ExtendScreenChangetoMainScreen(connectScreenSession);
        connectScreenSession->SetDisplayNode(displayNode);
        rsInterface_.RemoveVirtualScreen(zeroScreenRsId);
        ScreenId firstScreenRsId = connectScreenSession->GetRSScreenId();
        ChangeDisplayNode(firstScreenRsId);
        NotifyInfoChange(connectScreenSession);
        NotifyScreenConnected(connectScreenSession->ConvertToScreenInfo());
        // VGA (analog signal) may briefly lose sync during sleep and re-trigger a hot-plug
        // cycle when the device wakes up. The hot-plug races with WakeUpBegin and can leave
        // screenSessionMap_ empty at the moment WakeUpBegin dispatches the power event, so
        // SCB never receives the wake-up notification and the lock-screen user avatar is not
        // redrawn. By the time we reach this branch the physical screen has taken over
        // SCREEN_ID_DEFAULT, so we replay the power event for SCB here. DISPLAY_OFF_CANCELED
        // is the only event that reliably triggers SCB to redraw the avatar. The replay is
        // gated by wakeupPowerEventDropped_ to avoid spamming SCB on every normal hot-plug.
        if (wakeupPowerEventDropped_.exchange(false)) {
            TLOGNFI(WmsLogTag::DMS, "[UL_POWER]replay wake-up power event after OneScreenConnect");
            NotifyDisplayPowerEvent(DisplayPowerEvent::DISPLAY_OFF_CANCELED, EventStatus::END,
                PowerStateChangeReason::STATE_CHANGE_REASON_INIT);
        }
    } else {
        ExtendScreenChangetoMainScreen(connectScreenSession);
    }
#endif 
}

void ScreenSessionManager::ExtendScreenChangetoMainScreen(sptr<ScreenSession> screenSession)
{
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    auto rsScreenId = screenSession->GetRSScreenId();
    auto screenId = screenSession->GetScreenId();
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMap_.erase(screenId);
        screenSessionMap_.insert(std::make_pair(SCREEN_ID_DEFAULT, screenSession));
    }
    screenIdManager_.UpdateScreenId(rsScreenId, SCREEN_ID_DEFAULT);
    screenSession->SetScreenId(SCREEN_ID_DEFAULT);
    screenSession->SetIsExtend(false);
    screenSession->SetScreenCombination(ScreenCombination::SCREEN_MAIN);
    screenSession->SetIsInternal(true);
    screenSession->SetIsCurrentInUse(true);
}

void ScreenSessionManager::NotifyInfoChange(sptr<ScreenSession> screenSession)
{
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    auto displayInfo = screenSession->ConvertToDisplayInfo();
    auto screenInfo = screenSession->ConvertToScreenInfo();
    NotifyDisplayChanged(displayInfo, DisplayChangeEvent::DISPLAY_SIZE_CHANGED);
    NotifyScreenChanged(screenInfo, ScreenChangeEvent::CHANGE_MODE);
    screenSession->PropertyChange(screenSession->GetScreenProperty(), ScreenPropertyChangeReason::CHANGE_MODE);
    OnPropertyChange(screenSession->GetScreenProperty(), ScreenPropertyChangeReason::CHANGE_MODE,
        screenSession->GetScreenId());
    SetVirtualPixelRatio(screenSession->GetScreenId(), screenSession->GetScreenProperty().GetVirtualPixelRatio());
    NotifyScreenModeChange();
    TLOGNFI(WmsLogTag::DMS, "notify end");

}

void ScreenSessionManager::DeleteScreen(sptr<ScreenSession> screenSession)
{
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    ScreenId rsScreenId = screenSession->GetRSScreenId();
    ScreenId screenId = screenSession->GetScreenId();
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMap_.erase(screenId);
    }
    {
        std::lock_guard<std::recursive_mutex> lock_phy(phyScreenPropMapMutex_);
        phyScreenPropMap_.erase(rsScreenId);
    }
    {
        std::lock_guard<std::recursive_mutex> lock(physicalScreenSessionMapMutex_);
        physicalScreenSessionMap_.erase(rsScreenId);
    }
}

void ScreenSessionManager::ChangeDisplayNode(ScreenId screenId)
{
    auto clientProxy = GetClientProxy();
    if (clientProxy == nullptr) {
        TLOGNFW(WmsLogTag::DMS, "boot client proxy is nullptr");
    } else {
        clientProxy->SetDisplayNodeRSScreenId(SCREEN_ID_DEFAULT, screenId);
    }
}

bool ScreenSessionManager::OneScreenDisconnect(ScreenId disconnectedScreenId, ScreenEvent screenEvent)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    if (screenEvent != ScreenEvent::DISCONNECTED) {
        TLOGNFW(WmsLogTag::DMS, "is screen connect");
        return false;
    }
    if (HasInternalScreen()) {
        TLOGNFW(WmsLogTag::DMS, "has build in screen");
        return false;
    }

    if (HasRealScreenConnect()) {
        TLOGNFW(WmsLogTag::DMS, "has real screen connect");
        return false;
    }
    if (CountRealPhysicalScreens() > 1) {
        TLOGNFW(WmsLogTag::DMS, "has real screen connect");
        return false;
    }
    auto currentScreenSession = GetScreenSession(SCREEN_ID_DEFAULT);
    if (currentScreenSession == nullptr) {
        TLOGNFW(WmsLogTag::DMS, "screenSession is nullptr");
        return false;
    }
    std::shared_ptr<RSDisplayNode> displayNode = nullptr;
    displayNode = currentScreenSession->GetDisplayNode();
    DeleteScreen(currentScreenSession);
    sptr<ScreenSession> defaultScreenSession =
        CreateDefaultVirtualScreen(ScreenSessionReason::CREATE_SESSION_WITHOUT_DISPLAY_NODE);
    if (defaultScreenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return false;
    }
    defaultScreenSession->SetDisplayNode(displayNode);
    ChangeDisplayNode(defaultScreenSession->GetRSScreenId());
    NotifyInfoChange(defaultScreenSession);
#endif
    return true;
}

// the device has build in scereen
bool ScreenSessionManager::HasInternalScreen()
{
    if (DESKTOPPCTYPE == 0) {
        TLOGNFI(WmsLogTag::DMS, "no internal screen");
        return false;
    }
    return true;
}

// Has the RS already been inserted into to screen
bool ScreenSessionManager::HasRealScreenConnect()
{
    auto defaultScreenId = rsInterface_.GetDefaultScreenId();
    std::ostringstream oss;
    oss << "first hot-pluggedsceen id : " << defaultScreenId;
    TLOGNFI(WmsLogTag::DMS, "%{public}s", oss.str().c_str());
    screenEventTracker_.RecordEvent(oss.str());
    if (defaultScreenId == INVALID_SCREEN_ID) {
        return false;
    }
    return true;
}

int32_t ScreenSessionManager::CountRealPhysicalScreens()
{
    int32_t sum = 0;
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (auto sessionIt : screenSessionMap_) {
        auto screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
            continue;
        }
        if (screenSession->GetScreenProperty().GetScreenType() == ScreenType::REAL) {
            sum++;
        }
    }
    TLOGNFI(WmsLogTag::DMS, "count real physical screens number: %{public}d", sum);
    return sum;
}

int32_t ScreenSessionManager::CountRealPhysicalScreensNotInternal()
{
    int32_t sum = 0;
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (const auto& sessionIt : screenSessionMap_) {
        sptr<ScreenSession> screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr!");
            continue;
        }
        if (screenSession->GetScreenProperty().GetScreenType() == ScreenType::REAL &&
            !screenSession->GetIsInternal()) {
            sum++;
        }
    }
    TLOGI(WmsLogTag::DMS, "count real physical screen number: %{public}d", sum);
    return sum;
}

void ScreenSessionManager::AodLibInit()
{
    static bool isNeedLoadAodLib = FoldScreenStateInternel::IsSingleDisplayPocketFoldDevice() ||
        FoldScreenStateInternel::IsDualDisplayFoldDevice() ||
        FoldScreenStateInternel::IsSingleDisplayFoldDevice() ||
        FoldScreenStateInternel::IsLoadDmsExt();
    if (isNeedLoadAodLib) {
        if (!LoadAodLib()) {
            TLOGNFE(WmsLogTag::DMS, "load aod lib failed");
        }
    }
}

void ScreenSessionManager::OnStart()
{
    TLOGNFI(WmsLogTag::DMS, "start");
    DmsXcollie dmsXcollie("DMS:OnStart", XCOLLIE_TIMEOUT_10S,
        [this](void *) { screenEventTracker_.LogWarningAllInfos(); });
    Init();
    sptr<ScreenSessionManager> dms(this);
    dms->IncStrongRef(nullptr);
    if (!Publish(dms)) {
        TLOGNFE(WmsLogTag::DMS, "Publish DMS failed");
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "DMS SA AddSystemAbilityListener");
    (void)AddSystemAbilityListener(SENSOR_SERVICE_ABILITY_ID);
    (void)AddSystemAbilityListener(COMMON_EVENT_SERVICE_ID);
    screenEventTracker_.RecordEvent("Dms AddSystemAbilityListener finished.");
    TLOGNFI(WmsLogTag::DMS, "DMS SA OnStart end");
    screenEventTracker_.RecordEvent("Dms onstart end.");
}

void ScreenSessionManager::OnAddSystemAbility(int32_t systemAbilityId, const std::string& deviceId)
{
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "OnAddSystemAbility: %d", systemAbilityId);
    TLOGNFI(WmsLogTag::DMS, "receive sa add:%{public}d", systemAbilityId);
    if (systemAbilityId == SENSOR_SERVICE_ABILITY_ID) {
#if defined(SENSOR_ENABLE) && defined(FOLD_ABILITY_ENABLE)
        if (!g_foldScreenFlag) {
            TLOGNFI(WmsLogTag::DMS, "current device is not fold phone.");
            return;
        }
        if (!foldScreenController_ || !isFoldScreenOuterScreenReady_) {
            TLOGNFI(WmsLogTag::DMS, "foldScreenController_ is null or outer screen is not ready.");
            return;
        }
        if (GetDisplayState(foldScreenController_->GetCurrentScreenId()) == DisplayState::ON) {
            DMS::ScreenSensorMgr::GetInstance().RegisterPostureCallback();
            TLOGNFI(WmsLogTag::DMS, "Recover Posture sensor finished");
        }

        DMS::ScreenSensorMgr::GetInstance().RegisterHallCallback();
        TLOGNFI(WmsLogTag::DMS, "Recover Hall sensor finished");
        screenEventTracker_.RecordEvent("Dms recover Posture and Hall sensor finished.");
#endif
    } else if (systemAbilityId == COMMON_EVENT_SERVICE_ID) {
        auto task = []() {
            ScreenSessionPublish::GetInstance().RegisterLowTempSubscriber();
            ScreenSessionPublish::GetInstance().RegisterUserSwitchedSubscriber();
#ifdef FOLD_ABILITY_ENABLE
            ScreenSessionPublish::GetInstance().RegisterOnehopDeviceDownSubscriber();
#endif
        };
        taskScheduler_->PostAsyncTask(task, "RegisterCommonEventSubscriber");
    }
}

bool ScreenSessionManager::IsNeedAddInputServiceAbility()
{
    TLOGNFI(WmsLogTag::DMS, "current device is not pc");
    return false;
}

DMError ScreenSessionManager::RegisterDisplayManagerAgent(
    const sptr<IDisplayManagerAgent>& displayManagerAgent, DisplayManagerAgentType type)
{
    auto pid = IPCSkeleton::GetCallingPid();
    TLOGNFI(WmsLogTag::DMS, "type: %{public}u, pid: %{public}d", type, pid);
    DmsXcollie dmsXcollie("DMS:RegisterDisplayManagerAgent", XCOLLIE_TIMEOUT_10S);
    if ((type == DisplayManagerAgentType::SCREEN_EVENT_LISTENER ||
        type == DisplayManagerAgentType::PRIVATE_WINDOW_LISTENER) &&
        !SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), pid);
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    if (type < DisplayManagerAgentType::DISPLAY_POWER_EVENT_LISTENER
        || type >= DisplayManagerAgentType::DISPLAY_MANAGER_MAX_AGENT_TYPE) {
        TLOGNFE(WmsLogTag::DMS, "DisplayManagerAgentType: %{public}u", static_cast<uint32_t>(type));
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    if ((displayManagerAgent == nullptr) || (displayManagerAgent->AsObject() == nullptr)) {
        TLOGNFE(WmsLogTag::DMS, "displayManagerAgent invalid");
        return DMError::DM_ERROR_NULLPTR;
    }
    if (type == DisplayManagerAgentType::DISPLAY_EVENT_LISTENER) {
        auto uid = IPCSkeleton::GetCallingUid();
        std::unique_lock<std::shared_mutex> lock(uidAndPidMapMutex_);
        auto& pidList = uidAndPidMap_[uid];
        if (std::find(pidList.begin(), pidList.end(), pid) == pidList.end()) {
            pidList.push_back(pid);
        }
    }
    if (type == DisplayManagerAgentType::BRIGHTNESS_INFO_CHANGED_LISTENER &&
        ScreenSessionManagerAdapter::GetInstance().dmAgentContainer_.GetAgentsByType(
        DisplayManagerAgentType::BRIGHTNESS_INFO_CHANGED_LISTENER).size() == 0) {
        RegisterBrightnessInfoChangeListener();
    }
    if (IsConcurrentUser() && IsAgentTypeNeedFilter(type)) {
        int32_t callingUid = IPCSkeleton::GetCallingUid();
        int32_t userId = GetUserIdByUid(callingUid);
        std::vector<DisplayId> displayIds = GetAllDisplayIds(userId);
        for (auto displayId : displayIds) {
            ScreenSessionManagerAdapter::GetInstance().SetAgentDisplayInfo(displayManagerAgent, userId, displayId);
        }
        TLOGNFI(WmsLogTag::DMS, "type: %{public}u, uid: %{public}d, userId: %{public}d", type, callingUid, userId);
    }
    if (type == DisplayManagerAgentType::SECONDARY_DISPLAY_AVAILABLE_LISTENER) {
        InitSecondaryDisplayAgent(static_cast<int32_t>(IPCSkeleton::GetCallingPid()));
    }
    return ScreenSessionManagerAdapter::GetInstance().dmAgentContainer_.RegisterAgent(
        displayManagerAgent, type) ? DMError::DM_OK : DMError::DM_ERROR_NULLPTR;
}

DMError ScreenSessionManager::RegisterDisplayAttributeAgent(const std::vector<std::string>& attributes,
    const sptr<IDisplayManagerAgent>& displayManagerAgent)
{
    TLOGD(WmsLogTag::DMS, "called");
    if ((displayManagerAgent == nullptr) || (displayManagerAgent->AsObject() == nullptr)) {
        TLOGE(WmsLogTag::DMS, "displayManagerAgent invalid");
        return DMError::DM_ERROR_NULLPTR;
    }
    if (attributes.empty() ) {
        TLOGE(WmsLogTag::DMS, "attributes size less than 0");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    auto uid = IPCSkeleton::GetCallingUid();
    auto pid = IPCSkeleton::GetCallingPid();
    {
        std::unique_lock<std::shared_mutex> lock(uidAndPidMapMutex_);
        auto& pidList = uidAndPidMap_[uid];
        if (std::find(pidList.begin(), pidList.end(), pid) == pidList.end()) {
            pidList.push_back(pid);
        }
    }
    if (IsConcurrentUser()) {
        int32_t userId = GetUserIdByUid(uid);
        std::vector<DisplayId> displayIds = GetAllDisplayIds(userId);
        for (auto displayId : displayIds) {
            ScreenSessionManagerAdapter::GetInstance().SetAgentDisplayInfo(displayManagerAgent, userId, displayId);
        }
        TLOGNFI(WmsLogTag::DMS, "register attribute agent, uid: %{public}d, userId: %{public}d",
            uid, userId);
    }
    uintptr_t key = reinterpret_cast<uintptr_t>(displayManagerAgent->AsObject().GetRefPtr());
    bool ret = ScreenSessionManagerAdapter::GetInstance().dmAttributeAgentContainer_.RegisterAttributeAgent(key,
        displayManagerAgent, attributes);
    if (!ret) {
        TLOGE(WmsLogTag::DMS, "register attributes agent failed");
        return DMError::DM_ERROR_NULLPTR;
    }
    return DMError::DM_OK;
}

DMError ScreenSessionManager::UnRegisterDisplayAttribute(const std::vector<std::string>& attributes,
    const sptr<IDisplayManagerAgent>& displayManagerAgent)
{
    TLOGNFI(WmsLogTag::DMS, "called");
    if ((displayManagerAgent == nullptr) || (displayManagerAgent->AsObject() == nullptr)) {
        TLOGE(WmsLogTag::DMS, "displayManagerAgent invalid");
        return DMError::DM_ERROR_NULLPTR;
    }
    if (attributes.empty()) {
        TLOGE(WmsLogTag::DMS, "attributes is empty");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    uintptr_t key = reinterpret_cast<uintptr_t>(displayManagerAgent->AsObject().GetRefPtr());
    bool ret = ScreenSessionManagerAdapter::GetInstance().dmAttributeAgentContainer_.UnRegisterAttribute(key,
        displayManagerAgent, attributes);
    if (!ret) {
        TLOGE(WmsLogTag::DMS, "unregister attributes failed");
        return DMError::DM_ERROR_NULLPTR;
    }
    if (IsConcurrentUser()) {
        ScreenSessionManagerAdapter::GetInstance().RemoveAgentDisplayInfoIfUnregistered(displayManagerAgent);
    }
    return DMError::DM_OK;
}

DMError ScreenSessionManager::UnregisterDisplayManagerAgent(
    const sptr<IDisplayManagerAgent>& displayManagerAgent, DisplayManagerAgentType type)
{
    TLOGNFI(WmsLogTag::DMS, "type: %{public}u, pid: %{public}d", type, IPCSkeleton::GetCallingPid());
    if ((type == DisplayManagerAgentType::SCREEN_EVENT_LISTENER ||
        type == DisplayManagerAgentType::PRIVATE_WINDOW_LISTENER) &&
        !SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "unregister display manager agent permission denied!");
        TLOGNFE(WmsLogTag::DMS, "calling clientName: %{public}s, calling pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    if ((displayManagerAgent == nullptr) || (displayManagerAgent->AsObject() == nullptr)) {
        TLOGNFE(WmsLogTag::DMS, "displayManagerAgent invalid");
        return DMError::DM_ERROR_NULLPTR;
    }
    if (type == DisplayManagerAgentType::DISPLAY_ATTRIBUTE_CHANGED_LISTENER) {
        uintptr_t key = reinterpret_cast<uintptr_t>(displayManagerAgent->AsObject().GetRefPtr());
        auto ret = ScreenSessionManagerAdapter::GetInstance().dmAttributeAgentContainer_.UnRegisterAllAttributeAgent(
            key, displayManagerAgent);
        if (ret && IsConcurrentUser()) {
            ScreenSessionManagerAdapter::GetInstance().RemoveAgentDisplayInfoIfUnregistered(displayManagerAgent);
        }
        return ret ? DMError::DM_OK : DMError::DM_ERROR_NULLPTR;
    }
    auto ret = ScreenSessionManagerAdapter::GetInstance().dmAgentContainer_.UnregisterAgent(displayManagerAgent, type);
    if (IsConcurrentUser()) {
        ScreenSessionManagerAdapter::GetInstance().RemoveAgentDisplayInfoIfUnregistered(displayManagerAgent);
    }
    if (type == DisplayManagerAgentType::BRIGHTNESS_INFO_CHANGED_LISTENER &&
        ScreenSessionManagerAdapter::GetInstance().dmAgentContainer_.GetAgentsByType(
        DisplayManagerAgentType::BRIGHTNESS_INFO_CHANGED_LISTENER).size() == 0) {
        UnRegisterBrightnessInfoChangeListener();
    }
    if (type == DisplayManagerAgentType::SECONDARY_DISPLAY_AVAILABLE_LISTENER) {
        int32_t secondaryPid = static_cast<int32_t>(IPCSkeleton::GetCallingPid());
        if (!HasSecondaryDisplayAgent(secondaryPid)) {
            std::lock_guard<std::mutex> lock(secondaryDisplayStateMutex_);
            secondaryDisplayStateMap_.erase(secondaryPid);
        }
        TLOGNFI(WmsLogTag::DMS, "secondary display agent unregistered, pid: %{public}d", secondaryPid);
    }
    return ret ? DMError::DM_OK : DMError::DM_ERROR_NULLPTR;
}
// LCOV_EXCL_STOP

void ScreenSessionManager::LoadScreenSceneXml()
{
    if (ScreenSceneConfig::LoadConfigXml()) {
        ScreenSceneConfig::DumpConfig();
        if (!ScreenSceneConfig::GetDisplaysConfigs().empty()) {
            ScreenSceneConfig::DumpDisplaysConfigs();
        }
        ConfigureScreenScene();
    }
}

void ScreenSessionManager::ConfigureScreenScene()
{
    auto numbersConfig = ScreenSceneConfig::GetIntNumbersConfig();
    auto enableConfig = ScreenSceneConfig::GetEnableConfig();
    auto stringConfig = ScreenSceneConfig::GetStringConfig();
    ConfigureDpi();
    if (numbersConfig.count("defaultDeviceRotationOffset") != 0) {
        defaultDeviceRotationOffset_ = static_cast<uint32_t>(numbersConfig["defaultDeviceRotationOffset"][0]);
        TLOGD(WmsLogTag::DMS, "defaultDeviceRotationOffset = %{public}u", defaultDeviceRotationOffset_);
    }
    if (numbersConfig.count("subDeviceRotationOffset") != 0) {
        subDeviceRotationOffset_ = static_cast<uint32_t>(numbersConfig["subDeviceRotationOffset"][0]);
        TLOGD(WmsLogTag::DMS, "subDeviceRotationOffset = %{public}u", subDeviceRotationOffset_);
    }
    if (enableConfig.count("isWaterfallDisplay") != 0) {
        bool isWaterfallDisplay = static_cast<bool>(enableConfig["isWaterfallDisplay"]);
        TLOGD(WmsLogTag::DMS, "isWaterfallDisplay = %{public}d", isWaterfallDisplay);
    }
    if (enableConfig.count("enableRog") != 0) {
        bool enableRog = static_cast<bool>(enableConfig["enableRog"]);
        TLOGD(WmsLogTag::DMS, "enableRog = %{public}d", enableRog);
    }
    if (numbersConfig.count("curvedScreenBoundary") != 0) {
        std::vector<int> vtBoundary = static_cast<std::vector<int>>(numbersConfig["curvedScreenBoundary"]);
        TLOGD(WmsLogTag::DMS, "vtBoundary.size=%{public}u", static_cast<uint32_t>(vtBoundary.size()));
    }
    if (stringConfig.count("subDisplayCutoutPath") != 0) {
        std::string subDisplayCutoutPath = static_cast<std::string>(stringConfig["subDisplayCutoutPath"]);
        TLOGD(WmsLogTag::DMS, "subDisplayCutoutPath = %{public}s.", subDisplayCutoutPath.c_str());
        ScreenSceneConfig::SetSubCutoutSvgPath(subDisplayCutoutPath);
    }
    if (stringConfig.count("rotationPolicy") != 0) {
        std::string rotationPolicy = static_cast<std::string>(stringConfig["rotationPolicy"]);
        TLOGD(WmsLogTag::DMS, "rotationPolicy = %{public}s.", rotationPolicy.c_str());
        deviceScreenConfig_.rotationPolicy_ = rotationPolicy;
    }
    if (stringConfig.count("defaultRotationPolicy") != 0) {
        std::string defaultRotationPolicy = stringConfig["defaultRotationPolicy"];
        TLOGD(WmsLogTag::DMS, "defaultRotationPolicy = %{public}s.", defaultRotationPolicy.c_str());
        deviceScreenConfig_.defaultRotationPolicy_ = defaultRotationPolicy;
    }
    if (enableConfig.count("isRightPowerButton") != 0) {
        bool isRightPowerButton = static_cast<bool>(enableConfig["isRightPowerButton"]);
        TLOGD(WmsLogTag::DMS, "isRightPowerButton = %{public}d", isRightPowerButton);
        deviceScreenConfig_.isRightPowerButton_ = isRightPowerButton;
    }
    ConfigureWaterfallDisplayCompressionParams();
    ConfigureCastParams();

    if (numbersConfig.count("buildInDefaultOrientation") != 0) {
        Orientation orientation = static_cast<Orientation>(numbersConfig["buildInDefaultOrientation"][0]);
        TLOGD(WmsLogTag::DMS, "orientation = %{public}d", orientation);
    }
    {
        std::lock_guard<std::mutex> lock(allDisplayPhysicalResolutionMutex_);
        allDisplayPhysicalResolution_ = ScreenSceneConfig::GetAllDisplayPhysicalConfig();
    }

    if (numbersConfig.count("waitCoordinationReadyMaxTime") != 0) {
        waitCoordinationReadyMaxTime_ = static_cast<int32_t>(numbersConfig["waitCoordinationReadyMaxTime"][0]);
        TLOGD(WmsLogTag::DMS, "waitCoordinationReadyMaxTime=%{public}d", waitCoordinationReadyMaxTime_.load());
    }
}

void ScreenSessionManager::ConfigureDpi()
{
    auto numbersConfig = ScreenSceneConfig::GetIntNumbersConfig();
    if (numbersConfig.count("dpi") != 0) {
        uint32_t densityDpi = static_cast<uint32_t>(numbersConfig["dpi"][0]);
        TLOGNFI(WmsLogTag::DMS, "densityDpi = %{public}u", densityDpi);
        if (densityDpi >= DOT_PER_INCH_MINIMUM_VALUE && densityDpi <= DOT_PER_INCH_MAXIMUM_VALUE) {
            isDensityDpiLoad_ = true;
            defaultDpi = densityDpi;
            cachedSettingDpi_ = defaultDpi;
            densityDpi_ = static_cast<float>(densityDpi) / BASELINE_DENSITY;
        }
    }
    if (numbersConfig.count("subDpi") != 0) {
        uint32_t subDensityDpi = static_cast<uint32_t>(numbersConfig["subDpi"][0]);
        TLOGNFI(WmsLogTag::DMS, "subDensityDpi = %{public}u", subDensityDpi);
        if (subDensityDpi >= DOT_PER_INCH_MINIMUM_VALUE && subDensityDpi <= DOT_PER_INCH_MAXIMUM_VALUE) {
            isDensityDpiLoad_ = true;
            subDensityDpi_ = static_cast<float>(subDensityDpi) / BASELINE_DENSITY;
        }
    }
    const bool isPcMode = system::GetBoolParameter(IS_PC_MODE_KEY, false);
    if (isPcMode && numbersConfig.count(PC_MODE_DPI_KEY) != 0 && numbersConfig[PC_MODE_DPI_KEY].size() > 0) {
        uint32_t pcModeDpi = static_cast<uint32_t>(numbersConfig[PC_MODE_DPI_KEY][0]);
        if (pcModeDpi >= DOT_PER_INCH_MINIMUM_VALUE && pcModeDpi <= DOT_PER_INCH_MAXIMUM_VALUE) {
            pcModeDpi_ = pcModeDpi;
            isDensityDpiLoad_ = true;
            defaultDpi = pcModeDpi_;
            cachedSettingDpi_ = pcModeDpi_;
            densityDpi_ = static_cast<float>(pcModeDpi_) / BASELINE_DENSITY;
        }
        TLOGNFI(WmsLogTag::DMS, "config pcmode densityDpi: %{public}f", densityDpi_);
    }
}

void ScreenSessionManager::ConfigureCastParams()
{
    auto stringConfig = ScreenSceneConfig::GetStringConfig();
    if (stringConfig.count("castBundleName") == 0) {
        TLOGNFE(WmsLogTag::DMS, "not find cast bundleName in config xml");
        return;
    }
    std::string castBundleName = static_cast<std::string>(stringConfig["castBundleName"]);
    TLOGD(WmsLogTag::DMS, "castBundleName = %{public}s", castBundleName.c_str());
    ScreenCastConnection::GetInstance().SetBundleName(castBundleName);
    if (stringConfig.count("castAbilityName") == 0) {
        TLOGNFE(WmsLogTag::DMS, "not find cast ability in config xml");
        return;
    }
    std::string castAbilityName = static_cast<std::string>(stringConfig["castAbilityName"]);
    TLOGD(WmsLogTag::DMS, "castAbilityName = %{public}s", castAbilityName.c_str());
    ScreenCastConnection::GetInstance().SetAbilityName(castAbilityName);
}

void ScreenSessionManager::ConfigureWaterfallDisplayCompressionParams()
{
    auto numbersConfig = ScreenSceneConfig::GetIntNumbersConfig();
    auto enableConfig = ScreenSceneConfig::GetEnableConfig();
    if (enableConfig.count("isWaterfallAreaCompressionEnableWhenHorizontal") != 0) {
        bool enable = static_cast<bool>(enableConfig["isWaterfallAreaCompressionEnableWhenHorizontal"]);
        TLOGD(WmsLogTag::DMS, "isWaterfallAreaCompressionEnableWhenHorizontal=%{public}d.", enable);
    }
    ScreenSceneConfig::SetCurvedCompressionAreaInLandscape();
}

// LCOV_EXCL_START
void ScreenSessionManager::ConfigureScreenSnapshotParams()
{
    auto stringConfig = ScreenSceneConfig::GetStringConfig();
    if (stringConfig.count("screenSnapshotBundleName") == 0) {
        TLOGNFE(WmsLogTag::DMS, "not find screen snapshot bundleName in config xml");
        return;
    }
    std::string screenSnapshotBundleName = static_cast<std::string>(stringConfig["screenSnapshotBundleName"]);
    TLOGD(WmsLogTag::DMS, "screenSnapshotBundleName = %{public}s.", screenSnapshotBundleName.c_str());
    ScreenSnapshotPickerConnection::GetInstance().SetBundleName(screenSnapshotBundleName);
    if (stringConfig.count("screenSnapshotAbilityName") == 0) {
        TLOGNFE(WmsLogTag::DMS, "not find screen snapshot ability in config xml");
        return;
    }
    std::string screenSnapshotAbilityName = static_cast<std::string>(stringConfig["screenSnapshotAbilityName"]);
    TLOGD(WmsLogTag::DMS, "screenSnapshotAbilityName = %{public}s.", screenSnapshotAbilityName.c_str());
    ScreenSnapshotPickerConnection::GetInstance().SetAbilityName(screenSnapshotAbilityName);
}
// LCOV_EXCL_STOP

// LCOV_EXCL_START
void ScreenSessionManager::RegisterScreenChangeListener()
{
    TLOGNFI(WmsLogTag::DMS, "start");
    auto res = rsInterface_.SetScreenChangeCallback(
        DmUtils::wrap_callback([this](ScreenId screenId, ScreenEvent screenEvent, ScreenChangeReason reason, 
            sptr<IRemoteObject> connectToRenderToken) {
            std::lock_guard<std::mutex> lock(onScreenChangeMutex_);
            OnScreenChange(screenId, screenEvent, reason, connectToRenderToken);
        })
    );
    if (res != StatusCode::SUCCESS) {
        auto task = [this]() { RegisterScreenChangeListener(); };
        taskScheduler_->PostAsyncTask(task, "RegisterScreenChangeListener", 50);  // Retry after 50 ms.
        screenEventTracker_.RecordEvent("Dms OnScreenChange register failed.");
    } else {
        screenEventTracker_.RecordEvent("Dms OnScreenChange register success.");
    }
}

void ScreenSessionManager::RegisterRSListeners()
{
    TLOGNFI(WmsLogTag::DMS, "RegisterRSListeners Start");
    DoRegisterRSListeners();
}

void ScreenSessionManager::DoRegisterRSListeners()
{
    auto res = rsInterface_.RegisterExposedEventCallback(RSExposedEventType::EXT_SCREEN_UNSUPPORT,
        DmUtils::wrap_callback([this](const std::shared_ptr<RSExposedEventDataBase>& param) {
            OnTransRSEvent(param);
        })
    );
    if (res != StatusCode::SUCCESS && retryCount_-- > 0) {
        auto task = [this]() { DoRegisterRSListeners(); };
        taskScheduler_->PostAsyncTask(task, "RegisterRSListeners", 50);
        screenEventTracker_.RecordEvent("Dms register rs events failed, will retry.");
    } else if (res != StatusCode::SUCCESS) {
        TLOGNFE(WmsLogTag::DMS, "Dms register rs events failed after max retries.");
        screenEventTracker_.RecordEvent("Dms register rs events failed after max retries.");
    } else {
        screenEventTracker_.RecordEvent("Dms register rs events success.");
    }
}

sptr<RSEventDataBase> ScreenSessionManager::ConvertRSExposedEventDataBase(
    const std::shared_ptr<RSExposedEventDataBase>& rsRawData)
{
    if (!rsRawData) {
        return nullptr;
    }

    switch (rsRawData->type_) {
        case RSExposedEventType::EXT_SCREEN_UNSUPPORT: {
            sptr<RSEventDataBase> rsData = new (std::nothrow) RSExtScreenUnsupportEventData();
            return rsData;
        }
        default: {
            TLOGNFW(WmsLogTag::DMS, "Unknown RSExposedEventType: %{public}u", rsRawData->type_);
            break;
        }
    }
    return nullptr;
}

void ScreenSessionManager::OnTransRSEvent(const std::shared_ptr<RSExposedEventDataBase>& rsRawData)
{
    if(!rsRawData) {
        TLOGNFE(WmsLogTag::DMS, "Rsdata is null");
        return;
    }
    sptr<RSEventDataBase> rsData = ConvertRSExposedEventDataBase(rsRawData);
    if (!rsData) {
        return;
    }
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFE(WmsLogTag::DMS, "ClientProxy is null.");
        return;
    }
    clientProxy->OnTransRSEvent(rsData);
    return;
}

void ScreenSessionManager::RegisterFoldNotSwitchingListener()
{
    TLOGNFI(WmsLogTag::DMS, "start");
    auto res = rsInterface_.SetScreenSwitchingNotifyCallback(
        [this](bool isSwitching) {
            OnFoldStatusChange(isSwitching);
        });
    if (res != StatusCode::SUCCESS) {
        auto task = [this]() { RegisterFoldNotSwitchingListener(); };
        taskScheduler_->PostAsyncTask(task, "RegisterFoldNotSwitchingListener", 50);  // Retry after 50 ms.
        screenEventTracker_.RecordEvent("Dms fold not switching register failed.");
    } else {
        screenEventTracker_.RecordEvent("Dms fold not switching register success.");
    }
}

void ScreenSessionManager::ReportFoldDisplayTime(uint64_t screenId, int64_t rsFirstFrameTime)
{
#ifdef FOLD_ABILITY_ENABLE
    TLOGNFI(WmsLogTag::DMS, "[UL_FOLD]ReportFoldDisplayTime rsFirstFrameTime: %{public}" PRId64
            ", screenId: %{public}" PRIu64, rsFirstFrameTime, screenId);
    if (foldScreenController_ != nullptr && foldScreenController_->GetIsFirstFrameCommitReported() == false) {
        int64_t foldStartTime = foldScreenController_->GetStartTimePoint().time_since_epoch().count();
        int32_t ret = HiSysEventWrite(
            OHOS::HiviewDFX::HiSysEvent::Domain::WINDOW_MANAGER,
            "DISPLAY_MODE",
            OHOS::HiviewDFX::HiSysEvent::EventType::BEHAVIOR,
            "FOLD_TIME", rsFirstFrameTime - foldStartTime);
        foldScreenController_->SetIsFirstFrameCommitReported(true);
        if (ret != 0) {
            TLOGNFE(WmsLogTag::DMS, "[UL_FOLD]Write HiSysEvent error, ret: %{public}d", ret);
        }
    }
#endif
}

void ScreenSessionManager::RegisterFirstFrameCommitCallback()
{
#ifdef FOLD_ABILITY_ENABLE
    TLOGNFI(WmsLogTag::DMS, "[UL_FOLD]start");
    auto callback = [=](uint64_t screenId, int64_t rsFirstFrameTime) {
        ReportFoldDisplayTime(screenId, rsFirstFrameTime);
        if (foldScreenController_ != nullptr) {
            foldScreenController_->NotifyFirstFrameCommit(screenId, rsFirstFrameTime);
        }
    };
    RSInterfaces::GetInstance().RegisterFirstFrameCommitCallback(DmUtils::wrap_callback(callback));
#endif
}
// LCOV_EXCL_STOP

void ScreenSessionManager::RegisterRefreshRateChangeListener()
{
    static bool isRegisterRefreshRateListener = false;
    // LCOV_EXCL_START
    if (!isRegisterRefreshRateListener) {
        TLOGNFW(WmsLogTag::DMS, "call rsInterface_ RegisterHgmRefreshRateUpdateCallback");
        auto res = rsInterface_.RegisterHgmRefreshRateUpdateCallback(
            DmUtils::wrap_callback([this](uint32_t refreshRate) { OnHgmRefreshRateChange(refreshRate); })
        );
        TLOGNFW(WmsLogTag::DMS, "call rsInterface_ RegisterHgmRefreshRateUpdateCallback end");
        if (res != StatusCode::SUCCESS) {
            TLOGNFE(WmsLogTag::DMS, "failed");
            screenEventTracker_.RecordEvent("Dms RefreshRateChange register failed.");
        } else {
            isRegisterRefreshRateListener = true;
            screenEventTracker_.RecordEvent("Dms RefreshRateChange register success.");
        }
    }
    // LCOV_EXCL_STOP
}

void ScreenSessionManager::NotifyTentModeChange(TentMode tentMode)
{
    tentMode_ = tentMode;
    TLOGD(WmsLogTag::DMS, "change tentMode to: %{public}" PRIu32, static_cast<uint32_t>(tentMode));
    ScreenSessionManagerAdapter::GetInstance().NotifyTentModeChanged(tentMode);
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFW(WmsLogTag::DMS, "clientProxy null");
        return;
    }
    clientProxy->OnTentModeChange(tentMode);
}

void ScreenSessionManager::NotifyScreenClosedStateChange(ScreenClosedState screenClosedState)
{
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFW(WmsLogTag::DMS, "clientProxy null");
        return;
    }
    TLOGD(WmsLogTag::DMS, "change screenClosedState to: %{public}" PRIu32, static_cast<uint32_t>(screenClosedState));
    clientProxy->OnScreenClosedStateChange(screenClosedState);
}

void ScreenSessionManager::OnVirtualScreenChange(ScreenId screenId, ScreenEvent screenEvent,
    const UniqueScreenRotationOptions& rotationOptions, int32_t userId)
{
    TLOGNFI(WmsLogTag::DMS, "Notify scb virtual screen change, ScreenId: %{public}" PRIu64 ", ScreenEvent: %{public}d",
        screenId, static_cast<int>(screenEvent));
    if (screenEvent == ScreenEvent::CONNECTED) {
        OnVirtualScreenConnect(screenId, rotationOptions, userId);
    } else if (screenEvent == ScreenEvent::DISCONNECTED) {
        OnVirtualScreenDisConnect(screenId, rotationOptions);
    }
}

void ScreenSessionManager::OnVirtualScreenConnect(ScreenId screenId,
    const UniqueScreenRotationOptions& rotationOptions, int32_t userId)
{
    auto screenSession = GetScreenSession(screenId);
    if (!screenSession) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    sptr<IScreenSessionManagerClient> clientProxy = nullptr;
    if (IsConcurrentUser()) {
        std::lock_guard<std::mutex> lock(multiClientProxyMapMutex_);
        auto it = multiClientProxyMap_.find(userId);
        clientProxy = it != multiClientProxyMap_.end() ? it->second : nullptr;
    } else {
        clientProxy = GetClientProxy();
    }

    TLOGNFI(WmsLogTag::DMS, "screenCombination:%{public}d, screenName:%{public}s",
        screenSession->GetScreenCombination(), screenSession->GetName().c_str());

    if (screenSession->GetScreenCombination() == ScreenCombination::SCREEN_UNIQUE &&
        INDIVIDUAL_SCREEN_GROUP_SET.find(screenSession->GetName()) != INDIVIDUAL_SCREEN_GROUP_SET.end()) {
        screenSession->SetDisplayGroupId(displayGroupNum_++);
        screenSession->SetMainDisplayIdOfGroup(screenId);
    } else {
        // Unique screens outside of INDIVIDUAL_SCREEN_GROUP_SET are placed in the default group.
        screenSession->SetDisplayGroupId(DISPLAY_GROUP_ID_DEFAULT);
        screenSession->SetMainDisplayIdOfGroup(MAIN_SCREEN_ID_DEFAULT);
    }

    if (clientProxy) {
        clientProxy->OnScreenConnectionChanged(GetSessionOption(screenSession, screenId, rotationOptions),
            ScreenEvent::CONNECTED);
    }
}

void ScreenSessionManager::GetVirtualScreenUser(int32_t& userId, ScreenId screenId)
{
    if (SessionPermission::IsSACalling()) {
        userId = GetUserIdByCallingUid();
        return;
    }
    std::lock_guard<std::mutex> lock(concurrentUserVirtualScreenMapMutex_);
    for (auto it = concurrentUserVirtualScreenMap_.begin(); it != concurrentUserVirtualScreenMap_.end(); it++) {
        auto& screenIds = it->second;
        auto screenIdIt = std::find(screenIds.begin(), screenIds.end(), screenId);
        if (screenIdIt != screenIds.end()) {
            userId = it->first;
            break;
        }
    }
}

void ScreenSessionManager::OnVirtualScreenDisConnect(ScreenId screenId,
    const UniqueScreenRotationOptions& rotationOptions)
{
    auto screenSession = GetScreenSession(screenId);
    if (!screenSession) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }

    std::map<int32_t, sptr<IScreenSessionManagerClient>> multiClientProxyMap;
    {
        std::lock_guard<std::mutex> lock(multiClientProxyMapMutex_);
        multiClientProxyMap = multiClientProxyMap_;
    }

    for (const auto& [userId, clientProxy] : multiClientProxyMap) {
        if (clientProxy != nullptr) {
            clientProxy->OnScreenConnectionChanged(GetSessionOption(screenSession, screenId),
                ScreenEvent::DISCONNECTED);
        }
    }
}

void ScreenSessionManager::OnVirtualScreenChange(ScreenId screenId, ScreenEvent screenEvent, int32_t userId)
{
    return OnVirtualScreenChange(screenId, screenEvent, UniqueScreenRotationOptions(), userId);
}

// LCOV_EXCL_START
bool ScreenSessionManager::IsDefaultMirrorMode(ScreenId screenId)
{
    if (IsConcurrentUser()) {
        return false;
    }
    if (screenId != SCREEN_ID_MAIN && screenId != SCREEN_ID_FULL &&
        screenId != SCREEN_ID_PC_MAIN && screenId != SCREEN_ID_PC) {
        return true;
    }
    return false;
}

void ScreenSessionManager::FreeDisplayMirrorNodeInner(const sptr<ScreenSession> mirrorSession)
{
    if (mirrorSession == nullptr) {
        return;
    }
    {
        std::shared_ptr<RSDisplayNode> displayNode = mirrorSession->GetDisplayNode();
        if (displayNode == nullptr) {
            return;
        }
        if (!g_isPcDevice) {
            hdmiScreenCount_ = hdmiScreenCount_ > 0 ? hdmiScreenCount_ - 1 : 0;
            NotifyCaptureStatusChanged();
        }
        displayNode->RemoveFromTree();
        mirrorSession->ReleaseDisplayNode();
        displayNode = nullptr;
    }
    TLOGNFI(WmsLogTag::DMS, "free displayNode");
    RSTransactionAdapter::FlushImplicitTransaction(mirrorSession->GetRSUIContext());
}

void ScreenSessionManager::SetScreenCorrection()
{
    ScreenRotation screenRotation = ScreenRotation::ROTATION_0;
    ScreenId screenId = SCREEN_ID_DEFAULT;
    std::ostringstream oss;
    if (g_foldScreenFlag) {
        if (FoldScreenStateInternel::IsSingleDisplayPocketFoldDevice()) {
            screenRotation = static_cast<ScreenRotation>(ROTATION_90);
            screenId = SCREEN_ID_MAIN;
        } else {
            screenRotation = static_cast<ScreenRotation>(g_screenRotationOffSet);
            screenId = SCREEN_ID_FULL;
        }
    } else {
        std::vector<std::string> phyOffsets = FoldScreenStateInternel::GetPhyRotationOffset();
        int32_t phyOffset = static_cast<int32_t>(std::stoi(phyOffsets[0]));
        screenRotation = ConvertOffsetToCorrectRotation(phyOffset);
        if (FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
            screenId = SCREEN_ID_MAIN;
        }
    }
    auto rsUIContext = GetRsUIContextByScreenId(screenId);
    if (rsUIContext == nullptr) {
        TLOGNFI(WmsLogTag::DMS, "rsUIContext is nullptr");
        return;
    }
    auto rsRenderInterface = rsUIContext->GetRSRenderInterface();
    if (rsRenderInterface == nullptr) {
        TLOGNFI(WmsLogTag::DMS, "rsRenderInterface is nullptr");
        return;
    }
    auto correctionRet = rsRenderInterface->SetLogicalCameraRotationCorrection(screenId,
        static_cast<ScreenRotation>(GetCurrentConfigCorrection()));
    auto ret = rsInterface_.SetScreenCorrection(screenId, screenRotation);
    oss << "screenRotation: " << static_cast<int32_t>(screenRotation) << " ret value: " << ret;
    oss << "correctionRet:" << correctionRet;
    TLOGNFW(WmsLogTag::DMS, "%{public}s", oss.str().c_str());
    screenEventTracker_.RecordEvent(oss.str());
}

void ScreenSessionManager::AdaptSuperHorizonalBoot(sptr<ScreenSession> screenSession, ScreenId screenId)
{
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice() && screenSession->isInternal_) {
        auto screenMode = rsInterface_.GetScreenActiveMode(screenId);
        int32_t screenWidth = screenMode.GetScreenWidth();
        int32_t screenHeight = screenMode.GetScreenHeight();
        RRect screenBounds = RRect({ 0, 0, screenHeight, screenWidth }, 0.0f, 0.0f);
        screenSession->SetBounds(screenBounds);
        screenSession->SetHorizontalRotation();
        screenSession->SetValidWidth(screenHeight);
        screenSession->SetValidHeight(screenWidth);
    }
}

ScreenId ScreenSessionManager::GenerateSmsScreenId(ScreenId rsScreenId)
{
    const std::vector<DisplayConfig>& displaysConfigs = ScreenSceneConfig::GetDisplaysConfigs();
    for (const auto& conf : displaysConfigs) {
        if (conf.physicalId != rsScreenId || conf.logicalId == INVALID_SCREEN_ID) {
            continue;
        }
        screenIdManager_.UpdateScreenId(rsScreenId, conf.logicalId);
        return conf.logicalId;
    }
    if (!HasInternalScreen() && !GetScreenSession(SCREEN_ID_DEFAULT)) {
        screenIdManager_.UpdateScreenId(rsScreenId, SCREEN_ID_DEFAULT);
    } else {
        screenIdManager_.UpdateScreenId(rsScreenId, rsScreenId);
    }
    return rsScreenId;
}

void ScreenSessionManager::SetRogToRs(ScreenId screenId, const RogResolution& rogSize)
{
    if (screenId == SCREEN_ID_DEFAULT && rogSize.isSupportRog) {
        auto res = RSInterfaces::GetInstance().SetRogScreenResolution(screenId, rogSize.width, rogSize.height,
        static_cast<ScreenSamplingMode>(rogSize.rogMode));
        if (res != 0) {
            TLOGNFE(WmsLogTag::DMS, "Failed to SetRogScreenResolution, errorCode::%{public}d", res);
        } else {
            TLOGNFI(WmsLogTag::DMS, "SetRogScreenResolution success");
        }
    } else {
        TLOGNFI(WmsLogTag::DMS, "not support rog");
    }
}

void ScreenSessionManager::ClearAllVirtualScreens()
{
    TLOGNFI(WmsLogTag::DMS, "Enter");
    std::map<ScreenId, sptr<ScreenSession>> screenSessionMap;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMap = screenSessionMap_;
    }
    for (const auto& sessionIt : screenSessionMap) {
        sptr<ScreenSession> screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr, ScreenId: %{public}" PRIu64,
                sessionIt.first);
            continue;
        }
        if (screenSession->GetScreenProperty().GetScreenType() == ScreenType::VIRTUAL) {
            DestroyVirtualScreen(screenSession->GetScreenId());
            TLOGNFI(WmsLogTag::DMS, "destory screenId: %{public}" PRIu64, screenSession->GetScreenId());
        }
    }
}

void ScreenSessionManager::OnScreenChange(ScreenId screenId, ScreenEvent screenEvent, ScreenChangeReason reason,
    sptr<IRemoteObject> connectToRenderToken)
{
    if(screenId == NONE_PHYSICAL_SCREEN_ID && screenEvent == ScreenEvent::CONNECTED) {
        if (!g_isVirtualScreenBoot && reason == ScreenChangeReason::DEFAULT){
            TLOGNFW(WmsLogTag::DMS, "invaild screenid,Create virtual screen for boot");
            CreateScreenForBoot();
            return;
        }
        if (reason == ScreenChangeReason::HWCDEAD){
            ClearAllVirtualScreens();
            g_isVirtualScreenBoot = false;
            CreateScreenForBoot();
            TLOGNFW(WmsLogTag::DMS, "HWCDEAD");
            return;
        }
        if (g_isVirtualScreenBoot && reason == ScreenChangeReason::DEFAULT){
            return;
        }
    } 
    taskScheduler_->RemoveTask("WaitForDefaultDisplayReady");
    if (reason == ScreenChangeReason::HWCDEAD && screenEvent == ScreenEvent::DISCONNECTED) {
        TLOGNFW(WmsLogTag::DMS, "composer dead, ignore");
        return;
    }
    if (reason == ScreenChangeReason::HWCDEAD && GetScreenSession(GenerateSmsScreenId(screenId))) {
        TLOGNFW(WmsLogTag::DMS,
                "composer restart and screensession connected, SetRogScreenResolution while ExceptionReconnect");
        RogResolution rogSize = ScreenSceneConfig::GetRogResolution(0, 0);
        SetRogToRs(screenId, rogSize);
        // composer restart, notify powermgr poweron pc outer screen
        if (screenId != SCREEN_ID_DEFAULT && g_isPcDevice) {
            NotifyAbnormalScreenConnectChange(screenId);
            TLOGNFW(WmsLogTag::DMS, "screenId: %{public}" PRIu64 " ScreenChangeReason: %{public}d",
                screenId, static_cast<int>(reason));
        }
        return;
    }
    if (!isCutoutLoad_ && screenEvent == ScreenEvent::CONNECTED) {
        isCutoutLoad_ = true;
        auto stringConfig = ScreenSceneConfig::GetStringConfig();
        if (stringConfig.count("defaultDisplayCutoutPath") != 0) {
            std::string defaultDisplayCutoutPath = static_cast<std::string>(stringConfig["defaultDisplayCutoutPath"]);
            TLOGD(WmsLogTag::DMS, "defaultDisplayCutoutPath = %{public}s.", defaultDisplayCutoutPath.c_str());
            ScreenSceneConfig::SetCutoutSvgPath(GetDefaultScreenId(), defaultDisplayCutoutPath);
        }
    }
    if (g_isPcDevice) {
        OnScreenChangeForPC(screenId, screenEvent, reason, connectToRenderToken);
    } else {
        OnScreenChangeDefault(screenId, screenEvent, reason, connectToRenderToken);
    }
}
 
void ScreenSessionManager::OnScreenChangeForPC(ScreenId screenId, ScreenEvent screenEvent, ScreenChangeReason reason,
    sptr<IRemoteObject> connectToRenderToken)
{
    std::lock_guard<std::mutex> lock(screenChangeMutex_);
    std::ostringstream oss;
    oss << "OnScreenChange triggered. screenId: " << static_cast<int32_t>(screenId)
        << "  screenEvent: " << static_cast<int32_t>(screenEvent);
    screenEventTracker_.RecordEvent(oss.str());
    TLOGNFW(WmsLogTag::DMS, "screenId: %{public}" PRIu64 " screenEvent: %{public}d",
        screenId, static_cast<int>(screenEvent));
    SetScreenCorrection();
    sptr<ScreenSession> screenSession = GetOrCreateScreenSession(screenId, connectToRenderToken);
    if (!screenSession) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    AdaptSuperHorizonalBoot(screenSession, screenId);
    if (g_isPcDevice) {
        auto physicalScreenSession = GetOrCreatePhysicalScreenSession(screenId, connectToRenderToken);
        if (!physicalScreenSession) {
            TLOGNFE(WmsLogTag::DMS, "physicalScreenSession is nullptr");
            return;
        }
    }
    OnFoldScreenChange(screenSession);
    if (screenEvent == ScreenEvent::CONNECTED) {
        connectScreenNumber_ ++;
        bool needChangesScreenSession =false;
        OneScreenConnect(screenSession, screenId, needChangesScreenSession);
        if (needChangesScreenSession) {
            UpdateScreenTypeInfo(screenSession);
            TLOGNFE(WmsLogTag::DMS, "no need connect");
            return;
        }
        DestroyExtendVirtualScreen();
        HandleScreenConnectEvent(screenSession, screenId, screenEvent);
    } else if (screenEvent == ScreenEvent::DISCONNECTED) {
        connectScreenNumber_ --;
        HandleScreenDisconnectEvent(screenSession, screenId, screenEvent);
    } else {
        TLOGNFE(WmsLogTag::DMS, "screenEvent error!");
    }
    SaveScreenCapabilityToDB();
    NotifyScreenModeChange();
}

void ScreenSessionManager::OnScreenChangeDefault(ScreenId screenId, ScreenEvent screenEvent, ScreenChangeReason reason,
    sptr<IRemoteObject> connectToRenderToken)
{
    std::ostringstream oss;
    oss << "OnScreenChange triggered. screenId: " << static_cast<int32_t>(screenId)
        << "  screenEvent: " << static_cast<int32_t>(screenEvent);
    screenEventTracker_.RecordEvent(oss.str());
    TLOGNFW(WmsLogTag::DMS, "screenId: %{public}" PRIu64 " screenEvent: %{public}d",
        screenId, static_cast<int>(screenEvent));
    SetScreenCorrection();
    auto screenSession = GetOrCreateScreenSession(screenId, connectToRenderToken);
    if (!screenSession) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    if (g_isPcDevice) {
        auto physicalScreenSession = GetOrCreatePhysicalScreenSession(screenId);
        if (!physicalScreenSession) {
            TLOGNFE(WmsLogTag::DMS, "physicalScreenSession is nullptr");
            return;
        }
    }
    OnFoldScreenChange(screenSession);
    if (screenEvent == ScreenEvent::CONNECTED) {
        connectScreenNumber_ ++;
        HandleScreenConnectEvent(screenSession, screenId, screenEvent);
    } else if (screenEvent == ScreenEvent::DISCONNECTED) {
        HandleDisconnectEventDefault(screenSession, screenId, screenEvent, reason);
    } else {
        TLOGNFE(WmsLogTag::DMS, "screenEvent error!");
    }
    NotifyScreenModeChange();
}

void ScreenSessionManager::HandleDisconnectEventDefault(sptr<ScreenSession> screenSession,
    ScreenId screenId, ScreenEvent screenEvent, ScreenChangeReason reason)
{
    connectScreenNumber_ --;
    if (reason == ScreenChangeReason::PROCESS_DISCONNECTED && IsConcurrentUser()) {
        if (screenSession->GetScreenProperty().GetScreenType() == ScreenType::VIRTUAL) {
            DestroyVirtualScreen(screenSession->GetScreenId());
            TLOGNFW(WmsLogTag::DMS, "destroy virtual screen , ScreenId: %{public}" PRIu64""
                , screenSession->GetScreenId());
            return;
        }
        HandleProcessDisconnectEvent(screenSession, screenId, screenEvent);
    } else {
        HandleScreenDisconnectEvent(screenSession, screenId, screenEvent);
    }     
}

void ScreenSessionManager::DestroyExtendVirtualScreen()
{
    TLOGNFI(WmsLogTag::DMS, "start");
    std::map<ScreenId, sptr<ScreenSession>> screenSessionMap;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMap = screenSessionMap_;
    }
    for (const auto& sessionIt : screenSessionMap) {
        sptr<ScreenSession> screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr, ScreenId: %{public}" PRIu64,
                sessionIt.first);
            continue;
        }
        if (screenSession->GetScreenProperty().GetScreenType() == ScreenType::VIRTUAL &&
            screenSession->GetIsExtendVirtual()) {
            DestroyVirtualScreen(screenSession->GetScreenId());
            TLOGNFI(WmsLogTag::DMS, "destory screenId: %{public}" PRIu64, screenSession->GetScreenId());
        }
    }
}

void ScreenSessionManager::OnFoldScreenChange(sptr<ScreenSession>& screenSession)
{
#ifdef FOLD_ABILITY_ENABLE
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        SuperFoldSensorManager::GetInstance().SetTaskScheduler(screenPowerTaskScheduler_);
        if (!IsDefaultMirrorMode(screenSession->GetScreenId())) {
            SuperFoldSensorManager::GetInstance().RegisterPostureCallback();
            SuperFoldSensorManager::GetInstance().RegisterHallCallback();
        }
        SetSensorSubscriptionEnabled();
        screenEventTracker_.RecordEvent("Dms subscribed to sensor successfully.");
    }

    if (FoldScreenStateInternel::IsSecondaryDisplayFoldDevice()) {
        SecondaryFoldSensorManager::GetInstance().RegisterPostureCallback();
        SecondaryFoldSensorManager::GetInstance().RegisterHallCallback();
        SetSensorSubscriptionEnabled();
        screenEventTracker_.RecordEvent("secondary device: Dms subscribed to sensor successfully.");
    }

    if (foldScreenController_ != nullptr) {
        RegisterFirstFrameCommitCallback();
        screenSession->SetFoldScreen(true);
    }
#endif
}

void ScreenSessionManager::OnFoldStatusChange(bool isSwitching)
{
#ifdef FOLD_ABILITY_ENABLE
    if (foldScreenController_ == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "fold screen controller is not initialized.");
        return;
    }
    if (!isSwitching) {
        TLOGNFI(WmsLogTag::DMS, "receive switching end.");
        foldScreenController_->SetdisplayModeChangeStatus(false);
    }
#endif
}

void ScreenSessionManager::NotifyScreenModeChange(ScreenId disconnectedScreenId)
{
    TLOGNFI(WmsLogTag::DMS, "NotifyScreenModeChange start");
    auto task = [=] {
        auto agents = ScreenSessionManagerAdapter::GetInstance().dmAgentContainer_.GetAgentsByType(DisplayManagerAgentType::SCREEN_MODE_CHANGE_EVENT_LISTENER);
        if (agents.empty()) {
            TLOGNE(WmsLogTag::DMS, "NotifyScreenModeChange agent is null");
            return;
        }
        std::vector<sptr<ScreenInfo>> screenInfos;
        std::vector<ScreenId> screenIds = GetAllScreenIds();
        for (auto screenId : screenIds) {
            if (disconnectedScreenId == screenId) {
                continue;
            }
            TLOGNI(WmsLogTag::DMS, "screenId:%{public}" PRIu64, screenId);
            auto screenSession = GetScreenSession(screenId);
            if (!screenSession) {
                TLOGNFE(WmsLogTag::DMS, "screenSession is null");
                continue;
            }
            auto screenInfo = screenSession->ConvertToScreenInfo();
            if (!screenInfo) {
                TLOGNFE(WmsLogTag::DMS, "screenInfo is null");
                continue;
            }
            screenInfos.emplace_back(screenInfo);
        }

        ScreenSessionManagerAdapter::GetInstance().NotifyScreenModeChange(screenInfos);
    };
    taskScheduler_->PostAsyncTask(task, "NotifyScreenModeChange");
}

void ScreenSessionManager::NotifyAbnormalScreenConnectChange(ScreenId screenId)
{
    ScreenSessionManagerAdapter::GetInstance().NotifyAbnormalScreenConnectChange(screenId);
}

void ScreenSessionManager::SendCastEvent(const bool &isPlugIn)
{
    TLOGNFI(WmsLogTag::DMS, "isPlugIn:%{public}d", isPlugIn);
    if (!ScreenCastConnection::GetInstance().CastConnectExtension(static_cast<int32_t>(isPlugIn))) {
        TLOGNFE(WmsLogTag::DMS, "CastConnectionExtension failed");
        return;
    }
    if (!ScreenCastConnection::GetInstance().IsConnectedSync()) {
        TLOGNFE(WmsLogTag::DMS, "CastConnectionExtension connected failed");
        ScreenCastConnection::GetInstance().CastDisconnectExtension();
        return;
    }
    MessageParcel data;
    MessageParcel reply;
    if (isPlugIn) {
        ScreenCastConnection::GetInstance().SendMessageToCastService(CAST_WIRED_PROJECTION_START, data, reply);
    } else {
        ScreenCastConnection::GetInstance().SendMessageToCastService(CAST_WIRED_PROJECTION_STOP, data, reply);
    }
    ScreenCastConnection::GetInstance().CastDisconnectExtension();
}

void ScreenSessionManager::NotifyCastWhenScreenConnectChange(bool isConnected)
{
    if (g_isPcDevice) {
        TLOGNFI(WmsLogTag::DMS, "pc device");
        return;
    }
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return;
    }
    if (isConnected) {
        auto task = [this]() {
            SendCastEvent(true);
            ScreenSessionPublish::GetInstance().PublishCastPlugInEvent();
        };
        taskScheduler_->PostAsyncTask(task, "SendCastEventTrue");
        TLOGNFI(WmsLogTag::DMS, "PostAsyncTask SendCastEventTrue");
    } else {
        auto task = [this]() {
            SendCastEvent(false);
            ScreenSessionPublish::GetInstance().PublishCastPlugOutEvent();
        };
        taskScheduler_->PostAsyncTask(task, "SendCastEventFalse");
        TLOGNFI(WmsLogTag::DMS, "PostAsyncTask SendCastEventFalse");
    }
}

void ScreenSessionManager::PhyMirrorConnectWakeupScreen()
{
#ifdef WM_MULTI_SCREEN_ENABLE
    if (ScreenSceneConfig::GetExternalScreenDefaultMode() == "mirror" &&
        !system::GetBoolParameter(IS_PC_MODE_KEY, false)) {
        TLOGNFI(WmsLogTag::DMS, "Connect to an external screen to wakeup the phone screen");
        if (!IS_SUPPORT_PC_MODE) {
            FixPowerStatus();
        }
    }
#endif
}

bool ScreenSessionManager::GetIsCurrentInUseById(ScreenId screenId)
{
    auto session = GetScreenSession(screenId);
    if (session == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "session not found");
        return false;
    }
    if (!session->GetIsCurrentInUse()) {
        TLOGNFE(WmsLogTag::DMS, "session not in use");
        return false;
    }
    return true;
}

bool ScreenSessionManager::FindRecoveryInfo(sptr<ScreenSession> defaultScreen,
    sptr<ScreenSession> screenSession, MultiScreenModeInfo& info)
{
    std::map<std::string, MultiScreenModeInfo> multiScreenInfoMap =
        ScreenSettingHelper::GetMultiScreenModeInfo();
    LogMultiScreenInfoMap(multiScreenInfoMap);
    std::string connectSerialNumber = screenSession->GetSerialNumber();
    TLOGNFI(WmsLogTag::DMS, "connectSerialNumber: %{public}s, rsScreenId: %{public}" PRIu64,
        connectSerialNumber.c_str(), screenSession->GetRSScreenId());
    std::string defaultSerialNumber = defaultScreen->GetSerialNumber();
    std::string recoveryKey = defaultSerialNumber + " " + connectSerialNumber;
    if (connectSerialNumber < defaultSerialNumber) {
        recoveryKey = connectSerialNumber + " " + defaultSerialNumber;
    }
    TLOGNFI(WmsLogTag::DMS, "defaultSerialNumber: %{public}s, recoveryKey: %{public}s",
        defaultSerialNumber.c_str(), recoveryKey.c_str());
    if (!CheckMapHasKey(multiScreenInfoMap, recoveryKey)) {
        TLOGNFI(WmsLogTag::DMS, "recoveryKey not found in map, key: %{public}s", recoveryKey.c_str());
        return false;
    }
    info = multiScreenInfoMap[recoveryKey];
    TLOGNFI(WmsLogTag::DMS,
        "found recovery info, mainScreen: %{public}s, "
        "isSameSerial: %{public}d, screenDetails size: %{public}zu",
        info.mainScreen.c_str(), info.isSameSerialNumber, info.screenDetails.size());
    if (info.mainScreen.empty()) {
        TLOGE(WmsLogTag::DMS, "mainScreen is empty, skip recovery");
        return false;
    }
    return true;
}

void ScreenSessionManager::LogMultiScreenInfoMap(
    const std::map<std::string, MultiScreenModeInfo>& multiScreenInfoMap)
{
    std::ostringstream oss;
    oss << "size=" << multiScreenInfoMap.size() << " {";
    for (const auto& [key, modeInfo] : multiScreenInfoMap) {
        oss << "[" << key << ": main=" << modeInfo.mainScreen
            << ", isSameSerial=" << modeInfo.isSameSerialNumber
            << ", details={";
        for (const auto& [serial, detail] : modeInfo.screenDetails) {
            oss << serial << "->mode="
                << static_cast<uint32_t>(detail.screenMode)
                << ",id=" << detail.position.screenId_
                << ",pos=(" << detail.position.startX_
                << "," << detail.position.startY_ << "); ";
        }
        oss << "}], ";
    }
    oss << "}";
    TLOGNFI(WmsLogTag::DMS, "multiScreenInfoMap: %{public}s", oss.str().c_str());
}

bool ScreenSessionManager::TrySetMultiScreenRelativePositionBySavedPosition(
    sptr<ScreenSession>& mainSession, sptr<ScreenSession>& extendSession)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    if (mainSession == nullptr || extendSession == nullptr) {
        TLOGNFI(WmsLogTag::DMS, "skip saved position recovery, mainSession:%{public}d, extendSession:%{public}d",
            mainSession != nullptr, extendSession != nullptr);
        return false;
    }

    MultiScreenModeInfo info;
    uint32_t aX = 0;
    uint32_t aY = 0;
    uint32_t bX = 0;
    uint32_t bY = 0;
    if (!FindRecoveryInfo(mainSession, extendSession, info) ||
        !GetSavedScreenPosition(info, mainSession, aX, aY) ||
        !GetSavedScreenPosition(info, extendSession, bX, bY)) {
        TLOGNFI(WmsLogTag::DMS, "no valid saved position, fallback to default");
        return false;
    }
    TLOGNFI(WmsLogTag::DMS, "recover by saved position, A id:%{public}" PRIu64 " pos:(%{public}u,%{public}u), "
        "B id:%{public}" PRIu64 " pos:(%{public}u,%{public}u)", mainSession->GetScreenId(), aX, aY,
        extendSession->GetScreenId(), bX, bY);

    ScreenProperty mainProperty = mainSession->GetScreenProperty();
    ScreenProperty extendProperty = extendSession->GetScreenProperty();
    int32_t mainWidth = mainProperty.GetBounds().rect_.GetWidth();
    int32_t mainHeight = mainProperty.GetBounds().rect_.GetHeight();
    int32_t extendWidth = extendProperty.GetBounds().rect_.GetWidth();
    int32_t extendHeight = extendProperty.GetBounds().rect_.GetHeight();

    int32_t direction = ScreenSettingHelper::GetUserSetExtendDeviceDirection(
        mainSession->GetSerialNumber(), extendSession->GetSerialNumber());
    int64_t offsetX = 0;
    int64_t offsetY = 0;
    if (!CalcSavedPositionOffset(aX, aY, bX, bY, mainWidth, mainHeight, extendWidth, extendHeight,
        offsetX, offsetY, direction)) {
        return false;
    }

    return SetRecoveredRelativePosition(mainSession, extendSession, aX, aY, offsetX, offsetY);

#else
    return false;
#endif
}

bool ScreenSessionManager::SetRecoveredRelativePosition(sptr<ScreenSession>& mainSession,
    sptr<ScreenSession>& extendSession, uint32_t aX, uint32_t aY, int64_t offsetX, int64_t offsetY)
{
    int64_t mainStartX = static_cast<int64_t>(aX);
    int64_t mainStartY = static_cast<int64_t>(aY);
    int64_t extendStartX = mainStartX + offsetX;
    int64_t extendStartY = mainStartY + offsetY;
    int64_t minStartX = std::min(mainStartX, extendStartX);
    if (minStartX < 0) {
        mainStartX -= minStartX;
        extendStartX -= minStartX;
    }
    int64_t minStartY = std::min(mainStartY, extendStartY);
    if (minStartY < 0) {
        mainStartY -= minStartY;
        extendStartY -= minStartY;
    }

    ScreenId mainScreenId = g_isPcDevice ? mainSession->GetRSScreenId() : mainSession->GetScreenId();
    ScreenId extendScreenId = g_isPcDevice ? extendSession->GetRSScreenId() : extendSession->GetScreenId();
    MultiScreenPositionOptions mainOptions = { mainScreenId,
        static_cast<uint32_t>(mainStartX), static_cast<uint32_t>(mainStartY) };
    MultiScreenPositionOptions extendOptions = { extendScreenId,
        static_cast<uint32_t>(extendStartX), static_cast<uint32_t>(extendStartY) };
    TLOGNFI(WmsLogTag::DMS,
        "set recovered relative pos, main id:%{public}" PRIu64 " pos:(%{public}u,%{public}u), "
        "extend id:%{public}" PRIu64 " pos:(%{public}u,%{public}u)",
        mainOptions.screenId_, mainOptions.startX_, mainOptions.startY_,
        extendOptions.screenId_, extendOptions.startX_, extendOptions.startY_);
    auto ret = SetMultiScreenRelativePosition(mainOptions, extendOptions);
    if (ret != DMError::DM_OK) {
        TLOGNFE(WmsLogTag::DMS, "set recovered relative pos failed, DMError:%{public}d, fallback to default",
            static_cast<int32_t>(ret));
        return false;
    }
    return true;
}

#ifdef WM_MULTI_SCREEN_ENABLE
namespace {
constexpr int32_t EXTEND_DIRECTION_VERTICAL = 2;
constexpr double ADJACENT_RATIO = 0.15;

int64_t CalcPerpendicularAdjacentOffset(int64_t aStart, int64_t aLen, int64_t bStart, int64_t bLen)
{
    int64_t overlap = std::max<int64_t>(0,
        std::min(aStart + aLen, bStart + bLen) - std::max(aStart, bStart));
    int64_t needOverlap = static_cast<int64_t>(
        std::ceil(ADJACENT_RATIO * static_cast<double>(std::min(aLen, bLen))));
    if (overlap >= needOverlap) {
        TLOGNFI(WmsLogTag::DMS, "perpendicular keep saved offset, overlap:%{public}" PRId64
            ", needOverlap:%{public}" PRId64, overlap, needOverlap);
        return bStart - aStart;
    }
    int64_t offset = (bStart >= aStart) ? (aLen - needOverlap) : (needOverlap - bLen);
    TLOGNFI(WmsLogTag::DMS, "perpendicular overlap insufficient, overlap:%{public}" PRId64
        ", needOverlap:%{public}" PRId64 ", offset:%{public}" PRId64, overlap, needOverlap, offset);
    return offset;
}
} // namespace
#endif

bool ScreenSessionManager::CalcSavedPositionOffset(uint32_t aX, uint32_t aY, uint32_t bX, uint32_t bY,
    int32_t mainWidth, int32_t mainHeight, int32_t extendWidth, int32_t extendHeight,
    int64_t& offsetX, int64_t& offsetY, int32_t direction)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    const int64_t aXi = static_cast<int64_t>(aX);
    const int64_t aYi = static_cast<int64_t>(aY);
    const int64_t bXi = static_cast<int64_t>(bX);
    const int64_t bYi = static_cast<int64_t>(bY);
    const int64_t mw = static_cast<int64_t>(mainWidth);
    const int64_t mh = static_cast<int64_t>(mainHeight);
    const int64_t ew = static_cast<int64_t>(extendWidth);
    const int64_t eh = static_cast<int64_t>(extendHeight);
    if (direction == EXTEND_DIRECTION_VERTICAL) {
        offsetY = (bYi >= aYi) ? mh : -eh;
        offsetX = CalcPerpendicularAdjacentOffset(aXi, mw, bXi, ew);
        TLOGNFI(WmsLogTag::DMS, "vertical(up-down) restore, dir:%{public}d, offset:(%{public}" PRId64
            ",%{public}" PRId64 "), a:(%{public}" PRId64 ",%{public}" PRId64 "), b:(%{public}" PRId64
            ",%{public}" PRId64 ")", direction, offsetX, offsetY, aXi, aYi, bXi, bYi);
    } else {
        offsetX = (bXi >= aXi) ? mw : -ew;
        offsetY = CalcPerpendicularAdjacentOffset(aYi, mh, bYi, eh);
        TLOGNFI(WmsLogTag::DMS, "horizontal(left-right) restore, dir:%{public}d, offset:(%{public}" PRId64
            ",%{public}" PRId64 "), a:(%{public}" PRId64 ",%{public}" PRId64 "), b:(%{public}" PRId64
            ",%{public}" PRId64 ")", direction, offsetX, offsetY, aXi, aYi, bXi, bYi);
    }
    return true;
#else
    return false;
#endif
}

bool ScreenSessionManager::GetSavedScreenPosition(const MultiScreenModeInfo& info,
    const sptr<ScreenSession>& session, uint32_t& startX, uint32_t& startY)
{
    ScreenId screenId = session->GetRSScreenId();
    std::string key = info.isSameSerialNumber ?
        session->GetSerialNumber() + std::to_string(screenId) : session->GetSerialNumber();
    auto detailIt = info.screenDetails.find(key);
    if (detailIt == info.screenDetails.end()) {
        TLOGNFI(WmsLogTag::DMS, "saved position not found, key:%{public}s", key.c_str());
        return false;
    }
    startX = detailIt->second.position.startX_;
    startY = detailIt->second.position.startY_;
    TLOGNFI(WmsLogTag::DMS, "get saved position, key:%{public}s, pos:(%{public}u,%{public}u)",
        key.c_str(), startX, startY);
    return true;
}

void ScreenSessionManager::SetMultiScreenDefaultRelativePosition()
{
#ifdef WM_MULTI_SCREEN_ENABLE
    MultiScreenPositionOptions mainOptions;
    MultiScreenPositionOptions extendOptions;
    sptr<ScreenSession> mainSession = nullptr;
    sptr<ScreenSession> extendSession = nullptr;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        for (auto sessionIt : screenSessionMap_) {
            auto screenSession = sessionIt.second;
            if (screenSession == nullptr) {
                TLOGNFI(WmsLogTag::DMS, "screenSession is nullptr, ScreenId: %{public}" PRIu64,
                    sessionIt.first);
                continue;
            }
            if (screenSession->GetIsRealScreen()) {
                if (screenSession->GetIsExtend() && extendSession == nullptr) {
                    extendSession = screenSession;
                } else {
                    mainSession = screenSession;
                }
            }
        }
    }
    if (extendSession != nullptr && mainSession != nullptr) {
        if (TrySetMultiScreenRelativePositionBySavedPosition(mainSession, extendSession)) {
            return;
        }
        ScreenProperty mainProperty = mainSession->GetScreenProperty();
        int32_t mainWidth = mainProperty.GetBounds().rect_.GetWidth();
        int32_t mainHeight = mainProperty.GetBounds().rect_.GetHeight();
        if (FoldScreenStateInternel::IsSuperFoldDisplayDevice() && GetIsPhysicalExtendScreenConnected() &&
            mainHeight > mainWidth) {
            mainWidth = mainHeight;
        }
        if (g_isPcDevice) {
            mainOptions = { mainSession->GetRSScreenId(), 0, 0 };
            extendOptions = { extendSession->GetRSScreenId(), mainWidth, 0 };
        } else {
            mainOptions = { mainSession->GetScreenId(), 0, 0 };
            extendOptions = { extendSession->GetScreenId(), mainWidth, 0 };
        }
        auto ret = SetMultiScreenRelativePosition(mainOptions, extendOptions);
        if (ret != DMError::DM_OK) {
            TLOGNFE(WmsLogTag::DMS, "set Relative Position failed, DMError:%{public}d", static_cast<int32_t>(ret));
        }
    }
#endif
}

void ScreenSessionManager::GetAndMergeEdidInfo(sptr<ScreenSession> screenSession)
{
    ScreenId rsScreenId = screenSession->GetRSScreenId();
    BaseEdid edid;
    if (!GetEdid(rsScreenId, edid)) {
        TLOGNFE(WmsLogTag::DMS, "get EDID failed.");
        return;
    }
    std::string serialNumber = ConvertEdidToString(edid);
    screenSession->SetSerialNumber(serialNumber);
    if (g_isPcDevice) {
        if (!edid.displayProductName.empty()) {
            screenSession->SetName(edid.displayProductName);
        } else {
            std::string productCodeStr;
            std::string connector = "-";
            std::ostringstream oss;
            oss << std::hex << std::uppercase << std::setw(PRODUCT_CODE_SIZE) << std::setfill('0') << edid.productCode;
            productCodeStr = oss.str();
            screenSession->SetName(edid.manufacturerName + connector + productCodeStr);
        }
    }
}

std::string ScreenSessionManager::ConvertEdidToString(const BaseEdid& edid)
{
    TLOGNFI(WmsLogTag::DMS, "edidInfo enter");
    std::string edidInfo = edid.manufacturerName + std::to_string(edid.productCode)
        + std::to_string(edid.serialNumber) + std::to_string(edid.weekOfManufactureOrModelYearFlag)
        + std::to_string(edid.yearOfManufactureOrModelYear);
    std::hash<std::string> hasher;
    std::size_t hashValue = hasher(edidInfo);
    std::ostringstream oss;
    oss << std::hex << std::uppercase << hashValue;
    return oss.str();
}

void ScreenSessionManager::LockLandExtendIfScreenInfoNull(sptr<ScreenSession>& screenSession)
{
#ifdef FOLD_ABILITY_ENABLE
   if (!FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        TLOGNFI(WmsLogTag::DMS, "not superFoldDisplayDevice");
        return;
   }
   if (GetIsPhysicalExtendScreenConnected()) {
        SetIsExtendModeLocked(true);
        SetExpandAndHorizontalLocked(true);
   }
#endif
}

bool ScreenSessionManager::RecoverRestoredMultiScreenMode(sptr<ScreenSession> screenSession)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    if (screenSession->GetScreenProperty().GetScreenType() != ScreenType::REAL) {
        TLOGNFI(WmsLogTag::DMS, "not real screen, return before recover.");
        return true;
    }
    std::map<std::string, MultiScreenInfo> multiScreenInfoMap = ScreenSettingHelper::GetMultiScreenInfo();
    std::string serialNumber = screenSession->GetSerialNumber();
    if (!CheckMultiScreenInfoMap(multiScreenInfoMap, serialNumber)) {
        if (HasInternalScreen() && IsDefaultMirrorMode(screenSession->GetRSScreenId())) {
            TLOGNFI(WmsLogTag::DMS, "new user recover recommended resolution rsid: %{public}" PRIu64,
                screenSession->GetRSScreenId());
            RecoverScreenActiveMode(screenSession->GetRSScreenId());
        }
        LockLandExtendIfScreenInfoNull(screenSession);
        return false;
    }
    auto info = multiScreenInfoMap[serialNumber];
    if (info.outerOnly) {
        SetIsOuterOnlyMode(true);
        RecoverScreenActiveMode(info.secondaryScreenOption.screenId_);
        MultiScreenModeChange(SCREEN_ID_OUTER_ONLY, SCREEN_ID_OUTER_ONLY, "off");
        return true;
    }
    sptr<ScreenSession> internalSession = GetInternalScreenSession();
    if (internalSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "internalSession is nullptr");
        return false;
    }
    if (info.isExtendMain) {
        TLOGNFI(WmsLogTag::DMS, "extend screen is main");
        info.mainScreenOption.screenId_ = screenSession->GetRSScreenId();
        info.secondaryScreenOption.screenId_ = internalSession->GetRSScreenId();
        RecoverScreenActiveMode(info.mainScreenOption.screenId_);
    } else {
        TLOGNFI(WmsLogTag::DMS, "extend screen is not main");
        info.mainScreenOption.screenId_ = internalSession->GetRSScreenId();
        info.secondaryScreenOption.screenId_ = screenSession->GetRSScreenId();
        RecoverScreenActiveMode(info.secondaryScreenOption.screenId_);
    }
    if (info.multiScreenMode == MultiScreenMode::SCREEN_MIRROR) {
        SetMultiScreenMode(info.mainScreenOption.screenId_, info.secondaryScreenOption.screenId_, info.multiScreenMode);
        TLOGNFW(WmsLogTag::DMS, "mirror, return befor OnScreenConnectionChanged");
        ReportHandleScreenEvent(ScreenEvent::CONNECTED, ScreenCombination::SCREEN_MIRROR);
        return true;
    }
    SetMultiScreenMode(info.mainScreenOption.screenId_, info.secondaryScreenOption.screenId_, info.multiScreenMode);
    auto ret = SetMultiScreenRelativePosition(info.mainScreenOption, info.secondaryScreenOption);
    if (ret != DMError::DM_OK) {
        SetMultiScreenDefaultRelativePosition();
    }
    ReportHandleScreenEvent(ScreenEvent::CONNECTED, ScreenCombination::SCREEN_EXTEND);
    return true;
#else
    return false;
#endif
}

bool ScreenSessionManager::RecoverScreenActiveMode(ScreenId rsScreenId)
{
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "ssm:GetScreenPower");
    auto state = RSInterfaces::GetInstance().GetScreenPowerStatus(rsScreenId);
    if (state != ScreenPowerStatus::POWER_STATUS_ON) {
        TLOGNFW(WmsLogTag::DMS, "rsid:%{public}" PRIu64", screen power is:%{public}u, on need recover",
            rsScreenId, static_cast<uint32_t>(state));
        return false;
    }
    sptr<ScreenSession> screenSession = GetScreenSessionByRsId(rsScreenId);
    if (!screenSession) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr, rsid: %{public}" PRIu64, rsScreenId);
        return false;
    }
    std::vector<sptr<SupportedScreenModes>> modes = screenSession->GetScreenModes();
    if (modes.empty()) {
        TLOGNFE(WmsLogTag::DMS, "modes is empty");
        return false;
    }
    int32_t activeId = -1;
    std::map<std::string, SupportedScreenModes> resolutionMap = ScreenSettingHelper::GetResolutionMode();
    std::string serialNumber = screenSession->GetSerialNumber();
    if (CheckResolutionMode(resolutionMap, serialNumber)) {
        auto info = resolutionMap[serialNumber];
        activeId = GetActiveIdxInModes(modes, info);
    } else {
        // interface not support parameter zero
        activeId = static_cast<int32_t>(modes.size()) - 2; // corresponds to the second-to-last element in list
    }
    TLOGNFI(WmsLogTag::DMS, "activeId: %{public}d", activeId);
    if (activeId < 0) {
        TLOGNFE(WmsLogTag::DMS, "no matching resolution, activeId: %{public}d", activeId);
        return false;
    }
    DMError ret = SetScreenActiveMode(screenSession->GetScreenId(), static_cast<uint32_t>(activeId));
    if (ret != DMError::DM_OK) {
        TLOGNFE(WmsLogTag::DMS, "recover error, rsid: %{public}" PRIu64", activeId: %{public}u",
            rsScreenId, activeId);
        return false;
    }
    return true;
}

int32_t ScreenSessionManager::GetActiveIdxInModes(const std::vector<sptr<SupportedScreenModes>>& modes,
                          const SupportedScreenModes& edidInfo)
{
    // RanderService need the index of SupportedScreenModes
    for (size_t i = 0; i < modes.size() - 1; ++i) {
        const auto& mode = modes[i];
        if (mode == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "mode is nullptr!");
            continue;
        }
        TLOGNFI(WmsLogTag::DMS, "supportmodelist, id: %{public}u, w:%{public}u, h:%{public}u, refreshRate:%{public}u",
            mode->id_, mode->width_, mode->height_, mode->refreshRate_);
        if (mode->width_ == edidInfo.width_ &&
            mode->height_ == edidInfo.height_ &&
            mode->refreshRate_ == edidInfo.refreshRate_) {
            TLOGNFW(WmsLogTag::DMS,
                "remode, index:%{public}d,modeid: %{public}u, w:%{public}u, h:%{public}u, refreshRate:%{public}u",
                static_cast<int32_t>(i), mode->id_, mode->width_, mode->height_, mode->refreshRate_);
            return static_cast<int32_t>(i);
        }
    }
    return -1;
}

bool ScreenSessionManager::CheckMultiScreenInfoMap(std::map<std::string, MultiScreenInfo> multiScreenInfoMap,
    const std::string& serialNumber)
{
    if (multiScreenInfoMap.empty()) {
        TLOGNFE(WmsLogTag::DMS, "no restored screen, use default mode!");
        return false;
    }
    if (serialNumber.size() == 0) {
        TLOGNFE(WmsLogTag::DMS, "serialNumber empty!");
        return false;
    }
    if (multiScreenInfoMap.find(serialNumber) == multiScreenInfoMap.end()) {
        TLOGNFE(WmsLogTag::DMS, "screen not found, use default mode!");
        return false;
    }
    return true;
}

bool ScreenSessionManager::CheckResolutionMode(std::map<std::string, SupportedScreenModes> resolutionMap,
    const std::string& serialNumber)
{
    if (resolutionMap.empty()) {
        TLOGNFE(WmsLogTag::DMS, "no restored screen, use default mode!");
        return false;
    }
    if (serialNumber.size() == 0) {
        TLOGNFE(WmsLogTag::DMS, "serialNumber empty!");
        return false;
    }
    if (resolutionMap.find(serialNumber) == resolutionMap.end()) {
        TLOGNFE(WmsLogTag::DMS, "screen not found, use default mode!");
        return false;
    }
    return true;
}

void ScreenSessionManager::ReportHandleScreenEvent(ScreenEvent screenEvent, ScreenCombination screenCombination)
{
    MultiScreenMode multiScreenMode;
    if (screenCombination == ScreenCombination::SCREEN_EXTEND) {
        multiScreenMode = MultiScreenMode::SCREEN_EXTEND;
    } else {
        multiScreenMode = MultiScreenMode::SCREEN_MIRROR;
    }
    int32_t ret = HiSysEventWrite(
        OHOS::HiviewDFX::HiSysEvent::Domain::WINDOW_MANAGER,
        "EXTEND_DISPLAY_PLUG_IN_AND_OUT",
        OHOS::HiviewDFX::HiSysEvent::EventType::BEHAVIOR,
        "PLUG_IN_AND_OUT", static_cast<int32_t>(screenEvent),
        "DISPLAY_CONNECT_NUM", connectScreenNumber_,
        "DISPLAY_INUSED_NUM", GetCurrentInUseScreenNumber(),
        "EXTENSION_DISPLAY_MODE_STATUS", static_cast<int32_t>(multiScreenMode),
        "MAIN_DISPLAY_ID", GetInternalScreenId());
    if (ret != 0) {
        TLOGNFE(WmsLogTag::DMS, "Write HiSysEvent error, ret: %{public}d", ret);
    }
}

int32_t ScreenSessionManager::GetCurrentInUseScreenNumber()
{
    int32_t inUseScreenNumber_ = 0;
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (auto sessionIt : screenSessionMap_) {
        auto screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr!");
            continue;
        }
        if (screenSession->GetScreenProperty().GetScreenType() == ScreenType::REAL &&
            screenSession->GetIsCurrentInUse()) {
            TLOGNFI(WmsLogTag::DMS, "found screenId = %{public}" PRIu64, sessionIt.first);
            inUseScreenNumber_++;
        }
    }
    return inUseScreenNumber_;
}

bool ScreenSessionManager::SetCastPrivacyToRS(sptr<ScreenSession> screenSession, bool enable)
{
    bool phyMirrorEnable = IsDefaultMirrorMode(screenSession->GetScreenId());
    if (screenSession->GetScreenProperty().GetScreenType() != ScreenType::REAL || !phyMirrorEnable) {
        TLOGNFE(WmsLogTag::DMS, "screen is not real or external, screenId:%{public}" PRIu64"",
            screenSession->GetScreenId());
        return false;
    }
    ScreenId rsScreenId = INVALID_SCREEN_ID;
    if (!screenIdManager_.ConvertToRsScreenId(screenSession->GetScreenId(), rsScreenId) ||
        rsScreenId == INVALID_SCREEN_ID) {
        TLOGNFE(WmsLogTag::DMS, "No corresponding rsId");
        return false;
    }
    rsInterface_.SetCastScreenEnableSkipWindow(rsScreenId, enable);
    return true;
}

void ScreenSessionManager::SetCastPrivacyFromSettingData()
{
    bool enable = true;
    bool isOK = ScreenSettingHelper::GetSettingCast(enable);
    TLOGNFI(WmsLogTag::DMS, "get setting cast done, isOK: %{public}u, enable: %{public}u", isOK, enable);
    std::map<ScreenId, sptr<ScreenSession>> screenSessionMap;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMap = screenSessionMap_;
    }
    for (const auto& sessionIt : screenSessionMap) {
        auto screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr, screenId:%{public}" PRIu64"", sessionIt.first);
            continue;
        }
        bool isSuc = SetCastPrivacyToRS(screenSession, enable);
        SetScreenPrivacyWindowTagSwitch(sessionIt.first, { "SCB_KEYBOARD_FLOATING", "SCB_FLOATING_WINDOW" }, enable);
        TLOGNFI(WmsLogTag::DMS, "set cast privacy done, isSuc:%{public}d, enable:%{public}d, screenId:%{public}" PRIu64"",
            isSuc, enable, sessionIt.first);
    }
}

void ScreenSessionManager::RegisterSettingWireCastObserver(sptr<ScreenSession>& screenSession)
{
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    bool phyMirrorEnable = IsDefaultMirrorMode(screenSession->GetScreenId());
    if (!g_isPcDevice && phyMirrorEnable && screenSession->GetScreenProperty().GetScreenType() == ScreenType::REAL) {
        TLOGNFI(WmsLogTag::DMS, "Register Setting wire cast Observer");
        SettingObserver::UpdateFunc updateFunc = [this](const std::string& key) { SetCastPrivacyFromSettingData(); };
        ScreenSettingHelper::RegisterSettingWireCastObserver(DmUtils::wrap_callback(updateFunc));
    }
}

void ScreenSessionManager::UnregisterSettingWireCastObserver(ScreenId screenId)
{
    if (g_isPcDevice) {
        return;
    }
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        for (const auto& sessionIt : screenSessionMap_) {
            auto screenSession = sessionIt.second;
            if (screenSession == nullptr) {
                TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr, screenId:%{public}" PRIu64"", sessionIt.first);
                continue;
            }
            bool phyMirrorEnable = IsDefaultMirrorMode(screenSession->GetScreenId());
            if (screenSession->GetScreenProperty().GetScreenType() != ScreenType::REAL || !phyMirrorEnable) {
                TLOGNFE(WmsLogTag::DMS, "screen is not real or external, screenId:%{public}" PRIu64"", sessionIt.first);
                continue;
            }
            if (screenSession ->GetScreenCombination() == ScreenCombination::SCREEN_MIRROR &&
                screenSession->GetScreenId() != screenId) {
                return;
            }
        }
    }
    ScreenSettingHelper::UnregisterSettingWireCastObserver();
    TLOGNFI(WmsLogTag::DMS, "unregister Setting wire cast Observer");
}

void ScreenSessionManager::NotifyUserClientProxy(sptr<ScreenSession> screenSession, ScreenId screenId,
                                                 ScreenEvent screenEvent)
{
    TLOGNFW(WmsLogTag::DMS, "screen connect and notify to scb");
    DisplayId displayId = screenSession->GetDisplayId();
    int32_t userId = GetForegroundConcurrentUser(displayId);
    if (userId == INVALID_USER_ID) {
        TLOGNFW(WmsLogTag::DMS, "not notify to scb, scb not start, displayId: %{public}" PRIu64, displayId);
        return;
    }
    std::map<int32_t, sptr<IScreenSessionManagerClient>> tempMultiClientProxyMap;
    {
        std::lock_guard<std::mutex> lock(multiClientProxyMapMutex_);
        tempMultiClientProxyMap = multiClientProxyMap_;
    }
    auto iter = tempMultiClientProxyMap.find(userId);
    if (iter == tempMultiClientProxyMap.end()) {
        TLOGNFE(WmsLogTag::DMS, "not notify to scb, client proxy not found, displayId: %{public}" PRIu64"", displayId);
        return;
    }
    auto userClientProxy = iter->second;
    if (!userClientProxy) {
        TLOGNFE(WmsLogTag::DMS, "notify to scb, client proxy is nullptr, displayId: %{public}" PRIu64"", displayId);
        return;
    }
    userClientProxy->OnScreenConnectionChanged(GetSessionOption(screenSession, displayId), screenEvent);
    TLOGNFW(WmsLogTag::DMS, "screen connect and notify to scb, user: %{public}d, displayId: %{public}" PRIu64,
        currentUserIdForSettings_, screenId);
}

void ScreenSessionManager::UpdateScreenTypeInfo(sptr<ScreenSession> screenSession)
{
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screen session is nullptr");
        return;
    }
    ScreenTypeInfo typeInfo = ScreenTypeInfo::VIRTUAL;
    ScreenType type = screenSession->GetScreenProperty().GetScreenType();
    if (type == ScreenType::VIRTUAL) {
        typeInfo = ScreenTypeInfo::VIRTUAL;
    } else if (type == ScreenType::REAL) {
        ScreenId rsScreenId = screenSession->GetRSScreenId();
        if (DESKTOPPCTYPE == 0) {
            typeInfo = ScreenTypeInfo::EXTERNAL;
        } else {
            if (rsScreenId == SCREEN_ID_DEFAULT || rsScreenId == SCREEN_ID_MAIN ||
                rsScreenId == SCREEN_ID_FULL || rsScreenId == SCREEN_ID_PC_MAIN) {
                typeInfo = ScreenTypeInfo::BUILT_IN;
            } else {
                typeInfo = ScreenTypeInfo::EXTERNAL;
            }
        }
    }
    screenSession->SetScreenTypeInfo(typeInfo);
    auto phyScreenSession = GetOrCreatePhysicalScreenSession(screenSession->GetRSScreenId());
    if (phyScreenSession == nullptr) {
        return;
    }
    phyScreenSession->SetScreenTypeInfo(typeInfo);
}

void ScreenSessionManager::HandleScreenConnectEvent(sptr<ScreenSession> screenSession,
    ScreenId screenId, ScreenEvent screenEvent)
{
    AddOrUpdateUserDisplayNode(currentUserId_, screenId, screenSession->GetDisplayNode());
    InitRotationCorrectionMap(DISPLAYMODE_CORRECTION);
    {
        std::shared_lock<std::shared_mutex> lock(ssmRotationCorrectionMutex_);
        screenSession->SetRotationCorrectionMap(rotationCorrectionMap_);
    }
    bool phyMirrorEnable = IsDefaultMirrorMode(screenId);
    if (!HasInternalScreen() && CountRealPhysicalScreens() > 1) {
        phyMirrorEnable = true;
    }
    HandlePhysicalMirrorConnect(screenSession, phyMirrorEnable);
#ifdef POWERMGR_DISPLAY_MANAGER_ENABLE
    if (isBoot_ && isUpdatePowerStateNeeded_) {
        TLOGNFI(WmsLogTag::DMS, "Update screen power state to display power manager");
        DisplayPowerMgr::DisplayPowerMgrClient::GetInstance().UpdateScreenPowerState(true);
        isUpdatePowerStateNeeded_ = false;
    }
#endif
    UpdateScreenTypeInfo(screenSession);
    ScreenConnectionChanged(screenSession, screenId, screenEvent, phyMirrorEnable);
    if (FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
        ExitCoordination("screen connect");
        auto displayMode = GetFoldDisplayMode();
        if (displayMode == FoldDisplayMode::MAIN) {
            PowerMgr::PowerMgrClient::GetInstance().SuspendDevice();
        }
        SetTpFeatureWhenScreenConnect(screenSession);
    }
    const auto isExternalRealScreen = [](sptr<ScreenSession> s) {
        return s && s->GetScreenProperty().GetScreenType() == ScreenType::REAL && !s->isInternal_;
    };

    if (g_setLocalResolution && isExternalRealScreen(screenSession)) {
        TLOGNFI(WmsLogTag::DMS, "External screen connected, disable custom resolution");
        RecoveryCustomResolutionEffect();
    }
    if (phyMirrorEnable || IsConcurrentUser()) {
        TLOGNFW(WmsLogTag::DMS, "HandleScreenConnectEven. SCreenId: %{public}" PRIu64, screenSession->GetScreenId());
        NotifyScreenConnected(screenSession->ConvertToScreenInfo());
        // when display add, need wait update available area, ensure display info is accurate
        WaitUpdateAvailableAreaForPc();
        NotifyDisplayCreate(screenSession->ConvertToDisplayInfo());
    }
    TLOGNFW(WmsLogTag::DMS, "connect end. ScreenId: %{public}" PRIu64, screenId);
}

void ScreenSessionManager::HandleFoldDeviceScreenConnect(ScreenId screenId, const sptr<ScreenSession>& screenSession,
    bool phyMirrorEnable, ScreenEvent screenEvent)
{
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    auto clientProxy = GetClientProxy();
    if ((screenId == 0 || (screenId == SCREEN_ID_MAIN && isCoordinationFlag_)) && clientProxy) {
        TLOGNFW(WmsLogTag::DMS, "event: connect %{public}" PRIu64 ", %{public}" PRIu64 ", "
            "name=%{public}s", screenId, screenSession->GetRSScreenId(), screenSession->GetName().c_str());
        clientProxy->OnScreenConnectionChanged(GetSessionOption(screenSession, screenId), screenEvent);
    }
    if (phyMirrorEnable) {
        NotifyScreenConnected(screenSession->ConvertToScreenInfo());
        NotifyDisplayCreate(screenSession->ConvertToDisplayInfo());
    }
}

void ScreenSessionManager::ScreenConnectionChanged(sptr<ScreenSession>& screenSession,
    ScreenId screenId, ScreenEvent screenEvent, bool phyMirrorEnable)
{
    auto clientProxy = GetClientProxy();
#ifdef FOLD_ABILITY_ENABLE
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        SuperFoldStateManager::GetInstance().RefreshExternalRegion();
    }
    if (!g_isPcDevice) {
        if (foldScreenController_ != nullptr) {
            HandleFoldDeviceScreenConnect(screenId, screenSession, phyMirrorEnable, screenEvent);
            return;
        }
    }

#endif
    if (IsConcurrentUser()) {
        NotifyUserClientProxy(screenSession, screenId, screenEvent);
    } else if (clientProxy && g_isPcDevice) {
        {
            std::unique_lock<std::mutex> lock(displayAddMutex_);
            needWaitAvailableArea_ = true;
        }
        clientProxy->OnScreenConnectionChanged(GetSessionOption(screenSession, screenId), screenEvent);
        sptr<ScreenSession> internalSession = GetInternalScreenSession();
        if (!RecoverRestoredMultiScreenMode(screenSession)) {
            SetMultiScreenDefaultRelativePosition();
            ReportHandleScreenEvent(ScreenEvent::CONNECTED, ScreenCombination::SCREEN_EXTEND);
        }
        sptr<ScreenSession> newInternalSession = GetInternalScreenSession();
        if (newInternalSession != nullptr && internalSession != nullptr &&
            internalSession->GetScreenId() != newInternalSession->GetScreenId()) {
            TLOGNFW(WmsLogTag::DMS, "main screen changed, reset screenSession.");
            screenSession = internalSession;
        }
        SetExtendedScreenFallbackPlan(screenSession->GetScreenId());
    } else if (clientProxy && !g_isPcDevice && !phyMirrorEnable) {
        TLOGNFW(WmsLogTag::DMS, "screen connect and notify to scb.");
        clientProxy->OnScreenConnectionChanged(GetSessionOption(screenSession, screenId), screenEvent);
    }
}

void ScreenSessionManager::WaitUpdateAvailableAreaForPc()
{
    std::unique_lock<std::mutex> lock(displayAddMutex_);
    TLOGNFI(WmsLogTag::DMS, "begin wait notify display. need wait: %{public}d", needWaitAvailableArea_);
    if (g_isPcDevice && needWaitAvailableArea_) {
        TLOGNFI(WmsLogTag::DMS, "need wait update available area");
        if (DmUtils::safe_wait_for(displayAddCV_, lock, std::chrono::milliseconds(CV_WAIT_UPDATE_AVAILABLE_MS)) ==
            std::cv_status::timeout) {
            TLOGNFE(WmsLogTag::DMS, "wait update available area timeout");
            needWaitAvailableArea_ = false;
        }
    }
}

void ScreenSessionManager::HandleDisconnectEventInner(sptr<ScreenSession> screenSession,
    ScreenId screenId, ScreenEvent screenEvent, bool phyMirrorEnable)
{
    if (!screenSession) {
       TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
       return;
    }
    ScreenId matchscreenId = screenSession->GetScreenId();
    if (IsConcurrentUser()) {
        std::map<DisplayId, std::map<int32_t, UserInfo>> tempMap;
        {
            std::lock_guard<std::mutex> lock(displayConcurrentUserMapMutex_);
            tempMap = displayConcurrentUserMap_;
        }
        // delete all displaynode if screenId matched in displayConcurrentUserMap_
        auto matchscreenIt = tempMap.find(matchscreenId);
        if (matchscreenIt == tempMap.end()) {
            TLOGNFI(WmsLogTag::DMS, "Can't find matchscreenId: %{public}" PRIu64 "in displayConcurrentUserMap_",
                matchscreenId);
            return;
        }
        for (const auto& [userId, UserInfo] : tempMap[matchscreenId]) {
            TLOGNFI(WmsLogTag::DMS, "find match userId %{public}d with screenId %{public}" PRIu64 " from userMap",
                  userId, matchscreenId);
            RemoveUserDisplayNode(userId, matchscreenId);
        }
    } else {
        RemoveUserDisplayNode(currentUserId_, matchscreenId);
    }
    RemoveScreenCastInfo(screenId);
    if (g_isPcDevice) {
        ScreenId rsId = screenSession->GetRSScreenId();
        if (screenId != rsId && screenSession->GetScreenProperty().GetScreenType() == ScreenType::REAL) {
            screenSession = GetScreenSessionByRsId(screenId);
            if (!screenSession) {
                TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr, rsid: %{public}" PRIu64, rsId);
                return;
            }
        }
    }
    HandlePCScreenDisconnect(screenSession);
    HandlePhysicalMirrorDisconnect(screenSession, screenId, phyMirrorEnable);
    HandleMapWhenScreenDisconnect(screenId);
    if (IsConcurrentUser()) {
        DisplayId displayId = screenSession->GetDisplayId();
        std::map<DisplayId, std::map<int32_t, UserInfo>> tempMap;
        {
            std::lock_guard<std::mutex> lock(displayConcurrentUserMapMutex_);
            tempMap = displayConcurrentUserMap_;
        }
        auto displayIt = tempMap.find(displayId);
        if (displayIt == tempMap.end()) {
            TLOGNFW(WmsLogTag::DMS, "Can't find screen in screenConcurrentUsersMap,"
                  "invalid screenId: %{public}" PRIu64, screenId);
            return;
        }

        const auto& userMap = displayIt->second;
        for (const auto& it : userMap) {
            sptr<IScreenSessionManagerClient> clientProxy;
            {
                std::lock_guard<std::mutex> lock(multiClientProxyMapMutex_);
                clientProxy = multiClientProxyMap_[it.first];
            }
            if (clientProxy) {
                TLOGNFI(WmsLogTag::DMS, "disconnect screen: %{public}" PRIu64 " user: %{public}d", displayId, it.first);
                clientProxy->OnScreenConnectionChanged(GetSessionOption(screenSession, displayId),
                    ScreenEvent::DISCONNECTED);
            }
        }
    } else {
        auto clientProxy = GetClientProxy();
        if (clientProxy) {
            clientProxy->OnScreenConnectionChanged(GetSessionOption(screenSession, screenId),
                ScreenEvent::DISCONNECTED);
        }
    }
#ifdef WM_MULTI_SCREEN_ENABLE
    SetIsPhysicalExtendScreenConnected(false);
    SetIsExtendModeLocked(false);
    SetExpandAndHorizontalLocked(false);
#endif
    if (g_isPcDevice) {
        ScreenCombination screenCombination = screenSession->GetScreenCombination();
        ReportHandleScreenEvent(ScreenEvent::DISCONNECTED, screenCombination);
    }
    if (g_isPcDevice || IS_SUPPORT_PC_MODE) {
        SetMultiScreenFrameControl();
    }
    if (!(screenId == SCREEN_ID_MAIN && isCoordinationFlag_ == true)) {
        std::lock_guard<std::recursive_mutex> lock_phy(phyScreenPropMapMutex_);
        phyScreenPropMap_.erase(screenId);
    }
}

void ScreenSessionManager::HandleScreenDisconnectEvent(sptr<ScreenSession> screenSession,
    ScreenId screenId, ScreenEvent screenEvent)
{
    if (!screenSession) {
       TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
       return;
    }
    bool phyMirrorEnable = IsDefaultMirrorMode(screenId);
    HandleDisconnectEventInner(screenSession, screenId, screenEvent, phyMirrorEnable);
    if (phyMirrorEnable || IsConcurrentUser()) {
        NotifyScreenDisconnected(screenSession->GetScreenId());
        NotifyDisplayDestroy(screenSession->GetScreenId());
    }
    if (!g_isPcDevice && phyMirrorEnable) {
        UnregisterSettingWireCastObserver(screenId);
    }

    const auto isExternalRealScreen = [](sptr<ScreenSession> s) {
        return s && s->GetScreenProperty().GetScreenType() == ScreenType::REAL && !s->isInternal_;
    };
    ScreenDisconnectWakeUpDevice();
    SetTpFeatureWhenScreenDisconnect();
    if (g_setLocalResolution && isExternalRealScreen(screenSession)) {
        TLOGNFI(WmsLogTag::DMS, "External screen disconnected, check if need restore custom resolution");
        RestoreCustomResolution();
    }
    TLOGNFW(WmsLogTag::DMS, "disconnect success. ScreenId: %{public}" PRIu64 "", screenId);
}

void ScreenSessionManager::SetTpFeatureWhenScreenConnect(sptr<ScreenSession> screenSession)
{
    if (!screenSession) {
       TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
       return;
    }
#ifdef TP_FEATURE_ENABLE
    if (screenSession->GetScreenProperty().GetScreenTypeInfo() == ScreenTypeInfo::EXTERNAL) {
        std::string connectExtendedScreen_Tp = "1";
        TLOGNFI(WmsLogTag::DMS, "Set Tp Feature When Screen Connect");
        rsInterface_.SetTpFeatureConfig(TP_TYPE_EXTENDED_SCREEN, connectExtendedScreen_Tp.c_str());
    }
#endif
}

void ScreenSessionManager::SetTpFeatureWhenScreenDisconnect()
{
#ifdef TP_FEATURE_ENABLE
    if (FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice() && CountRealPhysicalScreensNotInternal() <= 0) {
        std::string disconnectExtendedScreen_Tp = "0";
        TLOGNFI(WmsLogTag::DMS, "Set Tp Feature When Screen Disconnect");
        rsInterface_.SetTpFeatureConfig(TP_TYPE_EXTENDED_SCREEN, disconnectExtendedScreen_Tp.c_str());
    }
#endif
}

void ScreenSessionManager::ScreenDisconnectWakeUpDevice()
{
    if (FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice() && CountRealPhysicalScreensNotInternal() <= 0) {
        FixPowerStatus();
    }
}

void ScreenSessionManager::HandleProcessDisconnectEvent(sptr<ScreenSession> screenSession,
    ScreenId screenId, ScreenEvent screenEvent)
{
    if (!screenSession) {
       TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
       return;
    }
    bool phyMirrorEnable = IsDefaultMirrorMode(screenId);
    HandleDisconnectEventInner(screenSession, screenId, screenEvent, phyMirrorEnable);
    if (phyMirrorEnable || IsConcurrentUser()) {
        NotifyScreenDisconnected(screenSession->GetScreenId());
        NotifyDisplayDestroy(screenSession->GetScreenId());
    }
    if (!g_isPcDevice && phyMirrorEnable) {
        UnregisterSettingWireCastObserver(screenId);
    }
    TLOGNFW(WmsLogTag::DMS, "disconnect success. ScreenId: %{public}" PRIu64 "", screenId);
}

void ScreenSessionManager::HandlePhysicalMirrorConnect(sptr<ScreenSession> screenSession, bool phyMirrorEnable)
{
    if (phyMirrorEnable) {
        PhyMirrorConnectWakeupScreen();
        NotifyCastWhenScreenConnectChange(true);
        isPhyScreenConnected_ = true;
        RegisterSettingWireCastObserver(screenSession);
        if (!g_isPcDevice) {
            ScreenPowerUtils::EnablePowerForceTimingOut();
            DisablePowerOffRenderControl(0);
        }
        HandlePhysicalMirrorColorSpaceWithDeviceType();
    }
}

void ScreenSessionManager::HandlePhysicalMirrorColorSpaceWithDeviceType()
{
    std::string deviceType = DEVICE_TYPE;
    std::transform(deviceType.begin(), deviceType.end(), deviceType.begin(), ::tolower);
    if (deviceType == "pc" || g_isPcDevice) {
        HandlePhysicalMirrorColorSpace(GraphicCM_ColorSpaceType::GRAPHIC_CM_SRGB_FULL);
        return;
    }
    if (deviceType == "phone") {
        HandlePhysicalMirrorColorSpace(GraphicCM_ColorSpaceType::GRAPHIC_CM_P3_FULL);
        return;
    }
    if (deviceType == "tablet") {
        RegisterSettingWiredScreenGamutObserver();
        return;
    }
}

void ScreenSessionManager::HandlePhysicalMirrorColorSpace(GraphicCM_ColorSpaceType colorSpace)
{
    if (colorSpace == lastPhysicalMirrorColorSpace_) {
        return;
    }
    lastPhysicalMirrorColorSpace_ = colorSpace;
    auto screenIds = GetAllScreenIds();
    if (screenIds.empty()) {
        TLOGNFE(WmsLogTag::DMS, "no screenId");
        return;
    }
    for (ScreenId screenId : screenIds) {
        if (!IsDefaultMirrorMode(screenId)) {
            continue;
        }
        auto screenSession = GetScreenSession(screenId);
        if (screenSession == nullptr || screenSession->GetScreenProperty().GetScreenType() == ScreenType::VIRTUAL) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr or virtual");
            return;
        }
        HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "ssm:SetScreenColorSpace(%" PRIu64", %u)", screenId, colorSpace);
        int32_t ret = RSInterfaces::GetInstance().SetScreenColorSpace(screenId, colorSpace);
        if (ret != StatusCode::SUCCESS) {
            TLOGE(WmsLogTag::DMS,
                  "SetMirrorColorSpace fail! ret:%{public}d, screenId:%{public}" PRIu64", colorSpace:%{public}d",
                  ret,
                  screenId,
                  colorSpace);
            return;
        }
        TLOGI(WmsLogTag::DMS,
              "SetMirrorColorSpace success, screenId:%{public}" PRIu64", colorSpace:%{public}d",
              screenId,
              colorSpace);
    }
}

void ScreenSessionManager::HandlePhysicalMirrorDisconnect(sptr<ScreenSession> screenSession, ScreenId screenId,
    bool phyMirrorEnable)
{
    if (phyMirrorEnable) {
        // Owner-guarded: a physical mirror leaving must only recover the effect keyed on it;
        // an ongoing cast-owned effect survives the physical mirror teardown.
        RecoveryResolutionEffectOnOwnerExit({ screenSession->GetScreenId() });
        NotifyCastWhenScreenConnectChange(false);
        FreeDisplayMirrorNodeInner(screenSession);
        isPhyScreenConnected_ = false;
        if (!g_isPcDevice) {
            std::vector<ScreenId> screenIdsToExclude = { screenId };
            if (!HasCastEngineOrPhyMirror(screenIdsToExclude)) {
                ScreenPowerUtils::DisablePowerForceTimingOut();
                ScreenPowerUtils::LightAndLockScreen("light and lock screen");
            }
        }
    }
}

void ScreenSessionManager::HandleMapWhenScreenDisconnect(ScreenId screenId)
{
    {
        ScreenId smsId = screenId;
        if (IsConcurrentUser() || !HasInternalScreen()) {
            if (!screenIdManager_.ConvertToSmsScreenId(screenId, smsId)) {
                smsId = screenId;
            }
        }
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMap_.erase(smsId);
    }
    {
        std::lock_guard<std::recursive_mutex> lock(physicalScreenSessionMapMutex_);
        physicalScreenSessionMap_.erase(screenId);
    }

    DMS::ScreenPowerMgr::GetInstance().ClearScreenPowerStatus(screenId);
}

void ScreenSessionManager::HandlePCScreenDisconnect(sptr<ScreenSession>& screenSession)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    ScreenCombination screenCombination = screenSession->GetScreenCombination();
    if (!g_isPcDevice) {
        TLOGNFE(WmsLogTag::DMS, "not PC device, return before process.");
        return;
    }
    if (screenCombination == ScreenCombination::SCREEN_MAIN) {
        TLOGNFW(WmsLogTag::DMS, "reset to inner screen to main.");
        HandleMainScreenDisconnect(screenSession);
    }
    screenCombination = screenSession->GetScreenCombination();
    if (screenCombination == ScreenCombination::SCREEN_EXTEND) {
        MultiScreenManager::GetInstance().MultiScreenReportDataToRss(SCREEN_EXTEND, MULTI_SCREEN_EXIT_STR);
    } else {
        MultiScreenManager::GetInstance().MultiScreenReportDataToRss(SCREEN_MIRROR, MULTI_SCREEN_EXIT_STR);
        NotifyCaptureStatusChanged(false);
    }
    MultiScreenPositionOptions defaultOptions = { GetDefaultScreenId(), 0, 0 };
    SetRelativePositionForDisconnect(defaultOptions);
#endif
}

void ScreenSessionManager::HandleMainScreenDisconnect(sptr<ScreenSession>& screenSession)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    if (!g_isPcDevice) {
        TLOGNFE(WmsLogTag::DMS, "not PC device, return before process.");
        return;
    }
    if (screenSession->GetScreenCombination() != ScreenCombination::SCREEN_MAIN) {
        TLOGNFE(WmsLogTag::DMS, "not main session, return before process.");
        return;
    }
    sptr<ScreenSession> internalSession = nullptr;
    if (HasInternalScreen()) {
        internalSession = GetInternalScreenSession();
    } else {
        internalSession = GetLastMainScreenSession(screenSession->GetRSScreenId());
    }
    if (internalSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "internalSession is nullptr");
        return;
    }
    if (GetIsOuterOnlyMode()) {
        TLOGNFI(WmsLogTag::DMS, "exit outer only mode.");
        SetIsOuterOnlyMode(false);
        ExitOuterOnlyMode(internalSession->GetRSScreenId(), screenSession->GetRSScreenId(),
            MultiScreenMode::SCREEN_MIRROR);
    } else {
        SetIsOuterOnlyMode(false);
        MultiScreenModeChange(internalSession->GetRSScreenId(), screenSession->GetRSScreenId(), SCREEN_MIRROR);
    }
    if (!HasInternalScreen()) {
        screenSession = GetLastMainScreenSession(screenSession->GetRSScreenId());
        return;
    }
    if (screenSession->GetScreenId() == screenSession->GetRSScreenId()) {
        TLOGNFW(WmsLogTag::DMS, "main screen changed, reset screenSession.");
        screenSession = internalSession;
    } else {
        if (!screenSession->GetIsInternal() && screenSession->GetIsCurrentInUse()) {
            TLOGNFW(WmsLogTag::DMS, "main screen not changed, reset internal session.");
            sptr<ScreenSession> newInternalSession = GetInternalScreenSession();
            ResetInternalScreenSession(newInternalSession, screenSession);
            screenSession = newInternalSession;
        }
    }
#endif
}

void ScreenSessionManager::ResetInternalScreenSession(sptr<ScreenSession>& innerScreen,
    sptr<ScreenSession>& externalScreen)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    if (innerScreen == nullptr || externalScreen == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screen sessions null.");
        return;
    }
    std::ostringstream oss;
    oss << "innerScreen screenId: " << innerScreen->GetScreenId()
        << ", rsId: " << innerScreen->GetRSScreenId()
        << ", externalScreen screenId: " << externalScreen->GetScreenId()
        << ", rsId: " << externalScreen->GetRSScreenId();
    oss << std::endl;
    TLOGNFW(WmsLogTag::DMS, "%{public}s", oss.str().c_str());

    /* reset display node */
    auto mainNode = innerScreen->GetDisplayNode();
    auto extendNode = externalScreen->GetDisplayNode();
    ScreenId innerRSId = innerScreen->GetRSScreenId();
    ScreenId externalRSId = externalScreen->GetRSScreenId();
    if (mainNode != nullptr) {
        mainNode->SetScreenId(externalRSId);
        RSInterfaces::GetInstance().SetScreenOffset(externalRSId, 0, 0);
    }
    if (extendNode != nullptr) {
        extendNode->SetScreenId(innerRSId);
        RSInterfaces::GetInstance().SetScreenOffset(innerRSId, 0, 0);
    }
    RSTransactionAdapter::FlushImplicitTransaction({innerScreen->GetRSUIContext(), externalScreen->GetRSUIContext()});

    /* reset physical info */
    MultiScreenChangeUtils::ScreenPhysicalInfoChange(innerScreen, externalScreen);

    /* reset relative position */
    innerScreen->SetStartPosition(0, 0);
    externalScreen->SetStartPosition(0, 0);
    SetPhysicalStartPosition(innerScreen, 0, 0);
    SetPhysicalStartPosition(externalScreen, 0, 0);

    /* reset combination */
    innerScreen->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);
    externalScreen->SetScreenCombination(ScreenCombination::SCREEN_MAIN);
    innerScreen->SetIsExtend(true);
    externalScreen->SetIsExtend(false);

    /* set screen available */
    innerScreen->SetScreenInUseStatus(true);
    externalScreen->SetScreenInUseStatus(true);
#endif
}

void ScreenSessionManager::OnHgmRefreshRateChange(uint32_t refreshRate)
{
    GetDefaultScreenId();
    TLOGD(WmsLogTag::DMS, "Set refreshRate: %{public}u, defaultScreenId: %{public}" PRIu64"",
        refreshRate, defaultScreenId_);
    sptr<ScreenSession> screenSession = GetScreenSession(defaultScreenId_);
    if (screenSession) {
        screenSession->UpdateRefreshRate(refreshRate);
        NotifyDisplayChanged(screenSession->ConvertToDisplayInfo(),
            DisplayChangeEvent::UPDATE_REFRESHRATE);
        UpdateCoordinationRefreshRate(refreshRate);
        UpdateSuperFoldRefreshRate(screenSession, refreshRate);
        std::map<ScreenId, sptr<ScreenSession>> screenSessionMap;
        {
            std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
            screenSessionMap = screenSessionMap_;
        }
        for (const auto &sessionItem : screenSessionMap) {
            const auto &screenSessionItem = sessionItem.second;
            const auto &screenType = screenSessionItem->GetScreenProperty().GetScreenType();
            if (screenType == ScreenType::VIRTUAL) {
                screenSessionItem->UpdateRefreshRate(refreshRate);
                screenSessionItem->SetSupportedRefreshRate({refreshRate});
                NotifyDisplayChanged(screenSessionItem->ConvertToDisplayInfo(),
                    DisplayChangeEvent::UPDATE_REFRESHRATE);
            }
        }
    } else {
        TLOGNFE(WmsLogTag::DMS, "Get default screen session failed.");
    }
    return;
}

void ScreenSessionManager::UpdateSuperFoldRefreshRate(sptr<ScreenSession> screenSession, uint32_t refreshRate)
{
    if (!FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        TLOGD(WmsLogTag::DMS, "not super fold display device.");
        return;
    }
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    sptr<ScreenSession> fakeScreenSession = screenSession->GetFakeScreenSession();
    if (fakeScreenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "fakeScreenSession is nullptr");
        return;
    }
    fakeScreenSession->UpdateRefreshRate(refreshRate);
    if (screenSession->GetScreenProperty().GetIsFakeInUse()) {
        NotifyDisplayChanged(fakeScreenSession->ConvertToDisplayInfo(), DisplayChangeEvent::UPDATE_REFRESHRATE);
        TLOGD(WmsLogTag::DMS, "notify success");
    }
}

bool ScreenSessionManager::IsPhysicalScreenAndInUse(sptr<ScreenSession> screenSession) const
{
    if (!screenSession) {
        return false;
    }
    if (screenSession->GetScreenProperty().GetScreenType() == ScreenType::REAL &&
        screenSession->GetIsCurrentInUse()) {
        return true;
    }
    return false;
}

void ScreenSessionManager::SetMultiScreenFrameControl(void)
{
#ifdef WM_MULTI_SCREEN_CTL_ABILITY_ENABLE
    uint32_t count = 0;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        for (auto sessionIt : screenSessionMap_) {
            if (IsPhysicalScreenAndInUse(sessionIt.second)) {
                count++;
            }
        }
    }
    uint32_t screenNumber = NUMBER_OF_PHYSICAL_SCREEN;
    if (FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
        screenNumber = NUMBER_OF_PHYSICAL_SCREEN_THREE;
    }
    if (count >= screenNumber) {
        TLOGNFW(WmsLogTag::DMS, "MultiScreen control frame rate to 60");
        EventInfo event = { "VOTER_MUTIPHYSICALSCREEN", ADD_VOTE, OLED_60_HZ, OLED_60_HZ };
        rsInterface_.NotifyRefreshRateEvent(event);
    } else {
        TLOGNFW(WmsLogTag::DMS, "Disabling frame rate control");
        EventInfo event = { "VOTER_MUTIPHYSICALSCREEN", REMOVE_VOTE };
        rsInterface_.NotifyRefreshRateEvent(event);
    }
#endif
}

sptr<ScreenSession> ScreenSessionManager::GetScreenSession(ScreenId screenId) const
{
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    if (screenSessionMap_.empty()) {
        screenEventTracker_.LogWarningAllInfos();
    }
    auto iter = screenSessionMap_.find(screenId);
    if (iter == screenSessionMap_.end()) {
        TLOGNFW(WmsLogTag::DMS, "not found screen session id: %{public}" PRIu64, screenId);
        return nullptr;
    }
    return iter->second;
}

sptr<IRemoteObject> ScreenSessionManager::GetRenderSession(ScreenId screenId)
{
    auto screenSession = GetScreenSession(screenId);
    if (!screenSession) {
        TLOGE(WmsLogTag::DMS, "GetRenderSession: screenSession is null, screenId: %{public}" PRIu64, screenId);
        return nullptr;
    }
    return screenSession->GetRenderSession();
}

sptr<ScreenSession> ScreenSessionManager::GetDefaultScreenSession()
{
    GetDefaultScreenId();
    return GetScreenSession(defaultScreenId_);
}

bool ScreenSessionManager::IsHook(int32_t uid)
{
    if (uid == INVALID_UID) {
        uid = IPCSkeleton::GetCallingUid();
    }
    {
        std::shared_lock<std::shared_mutex> lock(hookInfoMutex_);
        if (displayHookMap_.find(uid) != displayHookMap_.end() && !displayHookMap_[uid].empty()) {
            TLOGNFI(WmsLogTag::DMS, "is true");
            return true;
        }
    }
    return false;
}

bool ScreenSessionManager::IsValidDisplayOrientation(uint32_t displayOrientation)
{
    return displayOrientation == static_cast<uint32_t>(DisplayOrientation::PORTRAIT) ||
           displayOrientation == static_cast<uint32_t>(DisplayOrientation::LANDSCAPE) ||
           displayOrientation == static_cast<uint32_t>(DisplayOrientation::PORTRAIT_INVERTED) ||
           displayOrientation == static_cast<uint32_t>(DisplayOrientation::LANDSCAPE_INVERTED);
}

bool ScreenSessionManager::FindHookInfoByDisplay(int32_t uid, DisplayId displayId, DMHookInfo& hookInfo)
{
    std::shared_lock<std::shared_mutex> lock(hookInfoMutex_);
    auto it = displayHookMap_.find(uid);
    if (it == displayHookMap_.end() || it->second.empty()) {
        return false;
    }
    auto invalidIt = it->second.find(DISPLAY_ID_INVALID);
    if (invalidIt != it->second.end()) {
        TLOGD(WmsLogTag::DMS, "No display id is specified; by default, hook all displays.");
        hookInfo = invalidIt->second;
        return true;
    }
    auto dispIt = it->second.find(displayId);
    if (dispIt != it->second.end()) {
        TLOGD(WmsLogTag::DMS, "hook displayId: %{public}" PRIu64, displayId);
        hookInfo = dispIt->second;
        return true;
    }
    return false;
}

sptr<DisplayInfo> ScreenSessionManager::HookDisplayInfoByUid(sptr<DisplayInfo> displayInfo,
    const sptr<ScreenSession>& screenSession, int32_t uid)
{
    if (displayInfo == nullptr) {
        TLOGNFI(WmsLogTag::DMS, "ConvertToDisplayInfo error, displayInfo is nullptr.");
        return nullptr;
    }
    if (uid == INVALID_UID) {
        uid = IPCSkeleton::GetCallingUid();
    }
    DMHookInfo info;
    if (!FindHookInfoByDisplay(uid, displayInfo->GetDisplayId(), info)) {
        ApplyAdaptiveResolutionHook(displayInfo, uid);
        return displayInfo;
    }
    TLOGNFI(WmsLogTag::DMS, "hW: %{public}u, hH: %{public}u, hD: %{public}f, hR: %{public}u, hER: %{public}d, hO: %{public}u, hEO: %{public}d, "
        "hDFS: %{public}f, hAX: %{public}d, hAY: %{public}d, hAW: %{public}u, hAH: %{public}u, dW: %{public}u, dH: %{public}u, dR: %{public}u, dO: %{public}u",
        info.width_, info.height_, info.density_, info.rotation_, info.enableHookRotation_, info.displayOrientation_, info.enableHookDisplayOrientation_, info.dpiForceScale_, info.actualRect_.posX_,
        info.actualRect_.posY_, info.actualRect_.width_, info.actualRect_.height_, displayInfo->GetWidth(), displayInfo->GetHeight(), static_cast<uint32_t>(displayInfo->GetRotation()),
        static_cast<uint32_t>(displayInfo->GetDisplayOrientation()));

    if (!info.isFullScreenInForceSplit_) {
        displayInfo->SetWidth(info.width_);
        displayInfo->SetHeight(info.height_);
    }
    displayInfo->SetVirtualPixelRatio(info.density_);
    if (info.enableHookRotation_) {
        if (screenSession) {
            Rotation targetRotation = screenSession->ConvertIntToRotation(static_cast<int32_t>(info.rotation_));
            displayInfo->SetRotation(targetRotation);
            DisplayOrientation targetOrientation = screenSession->CalcDisplayOrientation(targetRotation,
                FoldDisplayMode::UNKNOWN);
        TLOGNFI(WmsLogTag::DMS, "tR: %{public}u, tO: %{public}u", targetRotation, targetOrientation);
            displayInfo->SetDisplayOrientation(targetOrientation);
        } else {
        TLOGNFI(WmsLogTag::DMS, "ConvertToDisplayInfo error, screenSession is nullptr.");
            return nullptr;
        }
    }
    if (info.enableHookDisplayOrientation_ && IsValidDisplayOrientation(info.displayOrientation_)) {
        displayInfo->SetDisplayOrientation(static_cast<DisplayOrientation>(info.displayOrientation_));
    }
    displayInfo->SetActualPosX(info.actualRect_.posX_);
    displayInfo->SetActualPosY(info.actualRect_.posY_);
    displayInfo->SetActualWidth(info.actualRect_.width_);
    displayInfo->SetActualHeight(info.actualRect_.height_);
    ApplyAvailableAreaHook(displayInfo, info, uid);
    ApplyAdaptiveResolutionHook(displayInfo, uid);
    return displayInfo;
}

void ScreenSessionManager::ApplyAvailableAreaHook(const sptr<DisplayInfo>& displayInfo,
    const DMHookInfo& info, int32_t uid)
{
    if (info.displayId_ == DISPLAY_ID_INVALID) {
        displayInfo->SetAvailableWidth(info.width_);
        displayInfo->SetAvailableHeight(info.height_);
    } else {
        if (info.dpiForceScale_ <= 0 || std::fabs(info.dpiForceScale_ - 1.0f) < 1e-6f) {
            return;
        }
        auto areaWidth = static_cast<uint32_t>(displayInfo->GetAvailableWidth() / info.dpiForceScale_);
        auto areaHeight = static_cast<uint32_t>(displayInfo->GetAvailableHeight() / info.dpiForceScale_);
        displayInfo->SetAvailableWidth(areaWidth);
        displayInfo->SetAvailableHeight(areaHeight);
        TLOGNFI(WmsLogTag::WMS_IMMS, "DisplayHookInfo uid=%{public}d, displayId=%{public}" PRIu64 ", "
            "avaiWidth=%{public}u, avaiHeight=%{public}u, scale=%{public}f",
            uid, info.displayId_, areaWidth, areaHeight, info.dpiForceScale_);
    }
}

// A map entry means the config is active: entries are only inserted after the ratio
// is validated at the IPC entry (UpdateAdaptiveResolutionHook).
bool ScreenSessionManager::IsAdaptiveResolutionActive(int32_t uid, DMAdaptiveResolutionConfig& config)
{
    std::shared_lock<std::shared_mutex> lock(adaptiveResolutionMutex_);
    auto it = adaptiveResolutionMap_.find(uid);
    if (it == adaptiveResolutionMap_.end()) {
        return false;
    }
    config = it->second;
    return true;
}

void ScreenSessionManager::ApplyAdaptiveResolutionHook(const sptr<DisplayInfo>& displayInfo, int32_t uid)
{
    DMAdaptiveResolutionConfig config;
    if (!IsAdaptiveResolutionActive(uid, config)) {
        return;
    }
    ScaleAdaptiveDisplaySize(displayInfo, config.scaleRatio_);
    if (config.autoMetrics_) {
        ScaleAdaptiveDisplayMetrics(displayInfo, config.scaleRatio_);
    } else {
        OverrideAdaptiveDisplayMetrics(displayInfo, config);
    }
    TLOGD(WmsLogTag::DMS, "[ApplyAdaptiveResolutionHook] uid: %{public}d, ratio: %{public}f, "
        "size: %{public}dx%{public}d, density: %{public}f, dpi: %{public}d, autoMetrics: %{public}d",
        uid, config.scaleRatio_, displayInfo->GetWidth(), displayInfo->GetHeight(),
        displayInfo->GetVirtualPixelRatio(), displayInfo->GetDpi(), config.autoMetrics_);
}

sptr<DisplayInfo> ScreenSessionManager::GetDefaultDisplayInfo(int32_t userId)
{
    TLOGI(WmsLogTag::DMS, "get userId %{public}u", userId);
    ScreenId screenId = GetDefaultDisplayIdByUserId(userId);
    TLOGI(WmsLogTag::DMS, "get screenId %{public}" PRIu64" with userId %{public}u", screenId, userId);
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    std::lock_guard<std::recursive_mutex> lock_info(displayInfoMutex_);
    if (screenSession) {
        sptr<DisplayInfo> displayInfo = screenSession->ConvertToDisplayInfo();
        if (displayInfo == nullptr) {
            TLOGNFI(WmsLogTag::DMS, "ConvertToDisplayInfo error, displayInfo is nullptr.");
            return nullptr;
        }
        HandleRotationCorrectionExemption(displayInfo);
        displayInfo = HookDisplayInfoByUid(displayInfo, screenSession);
        return displayInfo;
    } else {
        TLOGNFE(WmsLogTag::DMS, "failed");
        return nullptr;
    }
}

// Lightweight per-user default display resolution: returns this user's default display
// id WITHOUT constructing the full DisplayInfo (rotation correction / hook skipped).
// Single-user: cached default screen id (O(1)); concurrent users: queries OsAccount for
// the foreground display id, then lock + O(n) cross-check against displayConcurrentUserMap_
// (n is the number of screens, usually <= 3) to confirm the user is live on that display.
// Module-internal resolver, used as the authoritative data source by the window side.
DisplayId ScreenSessionManager::GetDefaultDisplayIdByUserId(int32_t userId)
{
    if (IsConcurrentUser()) {
        if (userId == CONCURRENT_USER_ID_DEFAULT) {
            userId = GetUserIdByCallingUid();
            TLOGNFI(WmsLogTag::DMS, "concurrentuser open, get userId %{public}u by calling uid", userId);
        }
    } else {
        userId = USER_ID_DEFAULT;
    }
    ScreenId screenId = INVALID_SCREEN_ID;
    if (userId == USER_ID_DEFAULT) {
        screenId = GetDefaultScreenId();
    } else {
        screenId = GetUserDefaultDisplayIdForConcurrentUser(userId);
    }
#ifdef FOLD_ABILITY_ENABLE
    if (FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
        auto currentScreenId = SuperFoldPolicy::GetInstance().GetCurrentScreenId();
        if (currentScreenId != SCREEN_ID_INVALID) {
            screenId = currentScreenId;
        }
    }
#endif
    if (screenId == INVALID_SCREEN_ID || screenId == SCREEN_ID_INVALID) {
        TLOGD(WmsLogTag::DMS, "no default display id for userId %{public}u", userId);
        return DISPLAY_ID_INVALID;
    }
    return screenId;
}

sptr<DisplayInfo> ScreenSessionManager::GetDisplayInfoById(DisplayId displayId)
{
    return GetDisplayInfoById(displayId, false);
}

sptr<DisplayInfo> ScreenSessionManager::GetDisplayInfoById(DisplayId displayId, bool isGetActualInfo)
{
    TLOGD(WmsLogTag::DMS, "enter, displayId: %{public}" PRIu64" ", displayId);
    std::map<ScreenId, sptr<ScreenSession>> screenSessionMapCopy;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMapCopy = screenSessionMap_;
    }
    for (auto sessionIt : screenSessionMapCopy) {
        auto screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFI(WmsLogTag::DMS, "screenSession is nullptr, ScreenId: %{public}" PRIu64 "",
                sessionIt.first);
            continue;
        }

        sptr<DisplayInfo> displayInfo = FindDisplayInfoInSession(screenSession, displayId, isGetActualInfo);
        if (displayInfo != nullptr) {
            TLOGD(WmsLogTag::DMS, "success");
            return displayInfo;
        }

        if (!FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
            continue;
        }
        if (!screenSession->GetScreenProperty().GetIsFakeInUse()) {
            continue;
        }
        sptr<DisplayInfo> fakeDisplayInfo = FindDisplayInfoInSession(screenSession->GetFakeScreenSession(),
            displayId, isGetActualInfo);
        if (fakeDisplayInfo != nullptr) {
            TLOGD(WmsLogTag::DMS, "find fake success");
            return fakeDisplayInfo;
        }
    }
    
    TLOGNFE(WmsLogTag::DMS, "failed. displayId: %{public}" PRIu64" ", displayId);
    return nullptr;
}

sptr<DisplayInfo> ScreenSessionManager::FindDisplayInfoInSession(const sptr<ScreenSession>& screenSession, DisplayId displayId, bool isGetActualInfo)
{
    if (screenSession == nullptr) {
        return nullptr;
    }

    sptr<DisplayInfo> displayInfo = screenSession->ConvertToDisplayInfo();
    if (displayInfo == nullptr) {
        TLOGNFI(WmsLogTag::DMS, "ConvertToDisplayInfo error, displayInfo is nullptr.");
        return nullptr;
    }

    HandleRotationCorrectionExemption(displayInfo);
    if (displayId == displayInfo->GetDisplayId()) {
        if (!isGetActualInfo) {
            return HookDisplayInfoByUid(displayInfo, screenSession);
        }
        return displayInfo;
    }

    return nullptr;
}

void ScreenSessionManager::HandleRotationCorrectionExemption(sptr<DisplayInfo>& displayInfo)
{
    if (!CORRECTION_ENABLE || SessionPermission::IsSACalling()) {
        return;
    }
    FoldDisplayMode foldDisplayMode = GetCurrentDisplayMode();
    FoldDisplayMode foldDisplayModeAfterRotation = GetFoldDisplayModeAfterRotation();
    if (foldDisplayModeAfterRotation != FoldDisplayMode::UNKNOWN) {
        foldDisplayMode = foldDisplayModeAfterRotation;
    }
    {
        std::shared_lock<std::shared_mutex> lock(ssmRotationCorrectionMutex_);
        auto it = rotationCorrectionMap_.find(foldDisplayMode);
        if (it != rotationCorrectionMap_.end() && it->second == 0 &&
            !IsSupportRotationCorrectionByWhiteList(foldDisplayMode)) {
            TLOGD(WmsLogTag::DMS, "Not supported in mode:%{public}u", foldDisplayMode);
            return;
        }
    }
    std::vector<std::string> rotationCorrectionExemptionList;
    {
        std::shared_lock<std::shared_mutex> lock(rotationCorrectionExemptionMutex_);
        if (rotationCorrectionExemptionList_.empty() && IsRotationCorrectionWhiteListEmpty()) {
            TLOGD(WmsLogTag::DMS, "rotationCorrectionExemptionList and rotationCorrectionWhiteList are empty");
            return;
        }
        rotationCorrectionExemptionList = rotationCorrectionExemptionList_;
    }
    std::string bundleName;
    auto pid = IPCSkeleton::GetCallingPid();
    auto bundleInfo = SysCapUtil::GetBundleInfo(pid);
    if (bundleInfo != nullptr) {
        bundleName = bundleInfo->name_;
    } else {
        TLOGD(WmsLogTag::DMS, "bundleInfo null");
        bundleName = SysCapUtil::GetBundleName();
    }
    if (std::find(rotationCorrectionExemptionList.begin(), rotationCorrectionExemptionList.end(), bundleName) !=
        rotationCorrectionExemptionList.end()) {
        Rotation rotation = RemoveRotationCorrection(displayInfo->GetRotation(), foldDisplayMode);
        displayInfo->SetRotation(rotation);
        TLOGNFI(WmsLogTag::DMS, "rotation: %{public}d, bundleName: %{public}s", rotation, bundleName.c_str());
    }
    RotationCorrectionWhiteConfig config;
    if (GetRotationCorrectionWhiteConfigByBundleName(bundleName, config)) {
        Rotation rotation = CorrectionRotationByWhiteConfig(config, displayInfo->GetRotation(), foldDisplayMode);
        TLOGNFI(WmsLogTag::DMS, "correct rotation by white config, old:%{public}d, new:%{public}d, bundleName:"
            "%{public}s", displayInfo->GetRotation(), rotation, bundleName.c_str());
        displayInfo->SetRotation(rotation);
    }
}

FoldDisplayMode ScreenSessionManager::GetCurrentDisplayMode()
{
    FoldDisplayMode foldDisplayMode = GetFoldDisplayMode();
    if (foldScreenController_ != nullptr) {
        foldDisplayMode = foldScreenController_->GetCurrentDisplayMode();
    }
    return foldDisplayMode;
}
 
void ScreenSessionManager::GetRotationCorrectionExemptionListFromDatabase(bool isForce)
{
    {
        std::shared_lock<std::shared_mutex> lock(rotationCorrectionExemptionMutex_);
        if (!isForce && !(rotationCorrectionExemptionList_.empty() && needReinstallExemptionList_)) {
            TLOGD(WmsLogTag::DMS, "no need query databese. exemptionListIsEmpty: %{public}d, needReinstall: %{public}d",
                rotationCorrectionExemptionList_.empty(), needReinstallExemptionList_);
            return;
        }
    }
    std::vector<std::string> rotationCorrectionExemptionList;
    bool ret = ScreenSettingHelper::GetRotationCorrectionExemptionList(rotationCorrectionExemptionList);
    if (!ret) {
        TLOGNFE(WmsLogTag::DMS, "get correction exemption list failed");
        std::unique_lock<std::shared_mutex> lock(rotationCorrectionExemptionMutex_);
        needReinstallExemptionList_ = true;
        return;
    }
    std::unique_lock<std::shared_mutex> lock(rotationCorrectionExemptionMutex_);
    rotationCorrectionExemptionList_ = rotationCorrectionExemptionList;
    if (rotationCorrectionExemptionList.size() <= 0) {
        TLOGNFE(WmsLogTag::DMS, "rotationCorrectionExemptionList is empty");
        needReinstallExemptionList_ = false;
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "success");
}
 
void ScreenSessionManager::RegisterRotationCorrectionExemptionListObserver()
{
    if (!CORRECTION_ENABLE) {
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "register start");
    SettingObserver::UpdateFunc updateFunc = [&](const std::string& key) {
        GetRotationCorrectionExemptionListFromDatabase(true);
    };
    ScreenSettingHelper::RegisterRotationCorrectionExemptionListObserver(updateFunc);
}

bool ScreenSessionManager::IsSupportRotationCorrectionByWhiteList(FoldDisplayMode mode) const
{
    std::shared_lock<std::shared_mutex> lock(rotationCorrectionWhiteModeMutex_);
    return rotationCorrectionWhiteMode_.find(mode) != rotationCorrectionWhiteMode_.end();
}

void ScreenSessionManager::InitRotationCorrectionWhiteModeByWhiteList(
    const std::unordered_map<std::string, RotationCorrectionWhiteConfig>& whiteList)
{
    std::unique_lock<std::shared_mutex> lock(rotationCorrectionWhiteModeMutex_);
    rotationCorrectionWhiteMode_.clear();
    for (const auto& [key, config] : whiteList) {
        for (const auto& [mode, useLogicCamera] : config.useLogicCamera) {
            if (useLogicCamera) {
                TLOGI(WmsLogTag::DMS, "add mode:%{public}u", mode);
                rotationCorrectionWhiteMode_.insert(mode);
            }
        }
    }
}

bool ScreenSessionManager::IsRotationCorrectionWhiteListEmpty() const
{
    std::shared_lock<std::shared_mutex> lock(rotationCorrectionWhiteMutex_);
    return rotationCorrectionWhiteList_.empty();
}

bool ScreenSessionManager::GetRotationCorrectionWhiteConfigByBundleName(const std::string& bundleName,
    RotationCorrectionWhiteConfig& config)
{
    std::shared_lock<std::shared_mutex> lock(rotationCorrectionWhiteMutex_);
    if (rotationCorrectionWhiteList_.empty()) {
        TLOGD(WmsLogTag::DMS, "rotationCorrectionWhiteList empty, return");
        return false;
    }
    auto it = rotationCorrectionWhiteList_.find(bundleName);
    if (it != rotationCorrectionWhiteList_.end()) {
        config = it->second;
        return true;
    }
    TLOGD(WmsLogTag::DMS, "app is not in rotationCorrectionWhiteList, name:%{public}s", bundleName.c_str());
    return false;
}

void ScreenSessionManager::GetRotationCorrectionWhiteListFromDatabase()
{
    std::unordered_map<std::string, RotationCorrectionWhiteConfig> rotationCorrectionWhiteList;
    bool ret = ScreenSettingHelper::GetRotationCorrectionWhiteList(rotationCorrectionWhiteList);
    if (!ret) {
        TLOGE(WmsLogTag::DMS, "get correction White list failed");
        return;
    }
    TLOGI(WmsLogTag::DMS, "success, list size:%{public}zu", rotationCorrectionWhiteList.size());
    InitRotationCorrectionWhiteModeByWhiteList(rotationCorrectionWhiteList);
    {
        std::unique_lock<std::shared_mutex> lock(rotationCorrectionWhiteMutex_);
        rotationCorrectionWhiteList_ = std::move(rotationCorrectionWhiteList);
    }
}

void ScreenSessionManager::RegisterRotationCorrectionWhiteListObserver()
{
    if (!CORRECTION_ENABLE) {
        TLOGD(WmsLogTag::DMS, "no need register");
        return;
    }
    TLOGI(WmsLogTag::DMS, "register start");
    SettingObserver::UpdateFunc updateFunc = [this](const std::string& key) { GetRotationCorrectionWhiteListFromDatabase(); };
    ScreenSettingHelper::RegisterRotationCorrectionWhiteListObserver(updateFunc);
}

sptr<DisplayInfo> ScreenSessionManager::GetVisibleAreaDisplayInfoById(DisplayId displayId)
{
    TLOGD(WmsLogTag::DMS, "enter, displayId: %{public}" PRIu64" ", displayId);
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (auto sessionIt : screenSessionMap_) {
        auto screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFI(WmsLogTag::DMS, "screenSession is nullptr, ScreenId: %{public}" PRIu64 "",
                sessionIt.first);
            continue;
        }
        sptr<DisplayInfo> displayInfo = screenSession->ConvertToRealDisplayInfo();
        if (displayInfo == nullptr) {
            TLOGNFI(WmsLogTag::DMS, "ConvertToDisplayInfo error, displayInfo is nullptr.");
            continue;
        }
        if (displayId == displayInfo->GetDisplayId()) {
            TLOGD(WmsLogTag::DMS, "success");
            HandleRotationCorrectionExemption(displayInfo);
            displayInfo = HookDisplayInfoByUid(displayInfo, screenSession);
            if (!FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
                return displayInfo;
            }
#ifdef FOLD_ABILITY_ENABLE
            HandleSuperFoldDisplayInfoWhenKeyboardOn(screenSession, displayInfo);
#endif
            return displayInfo;
        }
        // DISPLAY_ID_FAKE(999) hangs on the fake screen session, query it when
        // the main session does not match.
        if (!FoldScreenStateInternel::IsSuperFoldDisplayDevice() ||
            !screenSession->GetScreenProperty().GetIsFakeInUse()) {
            continue;
        }
        auto fakeSession = screenSession->GetFakeScreenSession();
        if (fakeSession == nullptr) {
            continue;
        }
        sptr<DisplayInfo> fakeDisplayInfo = fakeSession->ConvertToRealDisplayInfo();
        if (fakeDisplayInfo != nullptr && displayId == fakeDisplayInfo->GetDisplayId()) {
            TLOGD(WmsLogTag::DMS, "fake success");
            HandleRotationCorrectionExemption(fakeDisplayInfo);
            return HookDisplayInfoByUid(fakeDisplayInfo, fakeSession);
        }
    }
    TLOGNFE(WmsLogTag::DMS, "GetVisibleAreaDisplayInfoById failed. displayId: %{public}" PRIu64" ", displayId);
    return nullptr;
}

void ScreenSessionManager::HandleSuperFoldDisplayInfoWhenKeyboardOn(
    const sptr<ScreenSession>& screenSession, sptr<DisplayInfo>& displayInfo)
{
#ifdef FOLD_ABILITY_ENABLE
    if (screenSession == nullptr || !screenSession->GetIsInternal()) {
        TLOGNFI(WmsLogTag::DMS, "screenSession is nullptr or is not internal");
        return;
    }
    if (displayInfo == nullptr) {
        TLOGNFI(WmsLogTag::DMS, "displayInfo is nullptr");
        return;
    }
    SuperFoldStatus status = SuperFoldStateManager::GetInstance().GetCurrentStatus();
    bool isSystemKeyboardOn = SuperFoldStateManager::GetInstance().GetSystemKeyboardStatus();
    RRect bounds = screenSession->GetScreenProperty().GetBounds();
    uint32_t screenWidth = bounds.rect_.GetWidth();
    uint32_t screenHeight = bounds.rect_.GetHeight();
    // Adjust screen height when physical keyboard attach or touchPad virtual Keyboard on
    if (status == SuperFoldStatus::KEYBOARD || isSystemKeyboardOn) {
        if (screenWidth > screenHeight) {
            std::swap(screenWidth, screenHeight);
        }
        DMRect creaseRect = screenSession->GetScreenProperty().GetCreaseRect();
        if (creaseRect.posY_ > 0) {
            displayInfo->SetHeight(creaseRect.posY_);
        } else {
            displayInfo->SetHeight(screenHeight / HALF_SCREEN_PARAM);
        }
        displayInfo->SetWidth(screenWidth);
    } else {
        displayInfo->SetWidth(screenWidth);
        displayInfo->SetHeight(screenHeight);
    }
#endif
}

sptr<DisplayInfo> ScreenSessionManager::GetDisplayInfoByScreen(ScreenId screenId)
{
    TLOGD(WmsLogTag::DMS, "enter, screenId: %{public}" PRIu64"", screenId);
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (auto sessionIt : screenSessionMap_) {
        auto screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFI(WmsLogTag::DMS, "screenSession is nullptr, ScreenId:%{public}" PRIu64"",
                sessionIt.first);
            continue;
        }
        sptr<DisplayInfo> displayInfo = screenSession->ConvertToDisplayInfo();
        if (displayInfo == nullptr) {
            TLOGNFI(WmsLogTag::DMS, "error, displayInfo is nullptr.");
            continue;
        }
        if (screenId == displayInfo->GetScreenId()) {
            return displayInfo;
        }
    }
    TLOGNFE(WmsLogTag::DMS, "failed. screenId: %{public}" PRIu64" ", screenId);
    return nullptr;
}

DisplayId ScreenSessionManager::GetFakeDisplayId(sptr<ScreenSession> screenSession)
{
    sptr<ScreenSession> fakeScreenSession = screenSession->GetFakeScreenSession();
    if (fakeScreenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "error, fakeScreenSession is nullptr.");
        return DISPLAY_ID_INVALID;
    }
    sptr<DisplayInfo> fakeDisplayInfo = fakeScreenSession->ConvertToDisplayInfo();
    if (fakeDisplayInfo == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "error, fakeDisplayInfo is nullptr.");
        return DISPLAY_ID_INVALID;
    }
    DisplayId fakeDisplayId = fakeDisplayInfo->GetDisplayId();
    return fakeDisplayId;
}

std::vector<DisplayId> ScreenSessionManager::GetAllDisplayIds(int32_t userId)
{
    TLOGD(WmsLogTag::DMS, "enter");
    std::vector<DisplayId> filterScreenIds;
    if (!IsConcurrentUser()) {
        userId = USER_ID_DEFAULT;
    }
    if (IsConcurrentUser() && userId == CONCURRENT_USER_ID_DEFAULT) {
        userId = GetUserIdByCallingUid();
        TLOGNFI(WmsLogTag::DMS, "concurrent user, userId: %{public}u", userId);
    }
    filterScreenIds = GetUserDisplayIds(userId);
    return GetAllDisplayIdsInner(filterScreenIds, userId);
}

std::vector<DisplayId> ScreenSessionManager::GetAllDisplayIdsInner(
    const std::vector<DisplayId>& filterScreenIds, const int32_t& userId)
{
    std::vector<DisplayId> res;
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (const auto& [screenId, screenSession] : screenSessionMap_) {
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr, ScreenId:%{public}" PRIu64 "", screenId);
            continue;
        }
        const ScreenProperty& prop = screenSession->GetScreenProperty();
        if (prop.GetScreenType() == ScreenType::VIRTUAL) {
            DisplayId displayId = screenSession->GetDisplayId();
            if (CheckVirtualScreenUser(screenSession, userId)) {
                res.push_back(displayId);
            }
            continue;
        }
        if (userId != USER_ID_DEFAULT &&
            std::find(filterScreenIds.begin(), filterScreenIds.end(), screenId) == filterScreenIds.end()) {
            continue;
        }
        DisplayId displayId = screenSession->GetAvailableDisplayId();
        if (displayId == DISPLAY_ID_INVALID) {
            continue;
        }
        res.push_back(displayId);
        if (FoldScreenStateInternel::IsSuperFoldDisplayDevice() && prop.GetIsFakeInUse()) {

            DisplayId fakeDisplayId = GetFakeDisplayId(screenSession);
            if (fakeDisplayId == DISPLAY_ID_FAKE) {
                res.push_back(fakeDisplayId);
                TLOGNFI(WmsLogTag::DMS, "add fakeDisplayId: %{public}" PRIu64 "", fakeDisplayId);
            }
        }
    }
    return res;
}

bool ScreenSessionManager::CheckVirtualScreenUser(const sptr<ScreenSession>& screenSession, int32_t userId)
{
    DisplayId displayId = screenSession->GetDisplayId();
    if (IsConcurrentUser()) {
        int32_t screenUserId = INVALID_USER_ID;
        GetVirtualScreenUser(screenUserId, screenSession->GetScreenId());
        if (screenUserId == userId || userId == USER_ID_DEFAULT) {
            return true;
        }
    } else {
        if (displayId != DISPLAY_ID_INVALID) {
            return true;
        }
    }
    return false;
}

void ScreenSessionManager::CalculateXYPosition(sptr<ScreenSession> firstScreenSession,
    sptr<ScreenSession> secondaryScreenSession)
{
    if (firstScreenSession != nullptr &&
        firstScreenSession->GetScreenCombination() == ScreenCombination::SCREEN_MAIN) {
        firstScreenSession->SetXYPosition(0, 0);
        SetPhysicalXYPosition(firstScreenSession, 0, 0);
        NotifyDisplayChanged(firstScreenSession->ConvertToDisplayInfo(), DisplayChangeEvent::DISPLAY_SIZE_CHANGED);
        CalculateSecondryXYPosition(firstScreenSession, secondaryScreenSession);
    } else if (secondaryScreenSession != nullptr &&
        secondaryScreenSession->GetScreenCombination() == ScreenCombination::SCREEN_MAIN) {
        secondaryScreenSession->SetXYPosition(0, 0);
        SetPhysicalXYPosition(secondaryScreenSession, 0, 0);
        NotifyDisplayChanged(secondaryScreenSession->ConvertToDisplayInfo(), DisplayChangeEvent::DISPLAY_SIZE_CHANGED);
        CalculateSecondryXYPosition(secondaryScreenSession, firstScreenSession);
    } else {
        TLOGNFE(WmsLogTag::DMS, "CalculateXYPosition error!");
    }
}

void ScreenSessionManager::CalculateSecondryXYPosition(sptr<ScreenSession> firstScreenSession,
    sptr<ScreenSession> secondaryScreenSession)
{
    if (firstScreenSession == nullptr || secondaryScreenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    ScreenProperty firstScreenProperty = firstScreenSession->GetScreenProperty();
    ScreenProperty secondaryScreenProperty = secondaryScreenSession->GetScreenProperty();
    int32_t firstStartX = static_cast<int32_t>(firstScreenProperty.GetStartX());
    int32_t firstStartY = static_cast<int32_t>(firstScreenProperty.GetStartY());
    int32_t secondaryStartX = static_cast<int32_t>(secondaryScreenProperty.GetStartX());
    int32_t secondaryStartY = static_cast<int32_t>(secondaryScreenProperty.GetStartY());
    int32_t secondaryX = -firstStartX + secondaryStartX;
    int32_t secondaryY = -firstStartY + secondaryStartY;
    secondaryScreenSession->SetXYPosition(secondaryX, secondaryY);
    SetPhysicalXYPosition(secondaryScreenSession, secondaryX, secondaryY);
    NotifyDisplayChanged(secondaryScreenSession->ConvertToDisplayInfo(), DisplayChangeEvent::DISPLAY_SIZE_CHANGED);
}

void ScreenSessionManager::SetPhysicalXYPosition(sptr<ScreenSession> screenSession, int32_t x, int32_t y)
{
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    sptr<ScreenSession> physicalScreen = GetPhysicalScreenSession(screenSession->GetRSScreenId());
    if (physicalScreen == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "physicalScreen is nullptr");
        return;
    }
    physicalScreen->SetXYPosition(x, y);
}

void ScreenSessionManager::SetPhysicalStartPosition(sptr<ScreenSession> screenSession, uint32_t startX, uint32_t startY)
{
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    sptr<ScreenSession> physicalScreen = GetPhysicalScreenSession(screenSession->GetRSScreenId());
    if (physicalScreen == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "physicalScreen is nullptr");
        return;
    }
    physicalScreen->SetStartPosition(startX, startY);
}

DMError ScreenSessionManager::CheckVirtualScreenPermission()
{
    bool isCallingByThirdParty = Permission::CheckCallingPermission(ACCESS_VIRTUAL_SCREEN_PERMISSION);
    if (isCallingByThirdParty) {
        return DMError::DM_OK;
    }
    if (SessionPermission::IsShellCall()) {
        return DMError::DM_OK;
    }
    if (!Permission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied, sys or shell");
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    if (!Permission::CheckCallingPermission(SCREEN_CAPTURE_PERMISSION)) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied, capture");
        return DMError::DM_ERROR_INVALID_PERMISSION;
    }
    return DMError::DM_OK;
}

sptr<ScreenInfo> ScreenSessionManager::GetScreenInfoById(ScreenId screenId, bool isNeedUnused)
{
    if (!SessionPermission::IsSystemCalling() &&
        !Permission::CheckCallingPermission(ACCESS_VIRTUAL_SCREEN_PERMISSION)) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied.calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return nullptr;
    }
    auto screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "cannot find screenInfo: %{public}" PRIu64"", screenId);
        return nullptr;
    }
    return screenSession->ConvertToScreenInfo(isNeedUnused);
}

void ScreenSessionManager::ReportScreenModeChangeEvent(const RSScreenModeInfo& screenMode, uint32_t result)
{
    int32_t ret = HiSysEventWrite(
        OHOS::HiviewDFX::HiSysEvent::Domain::WINDOW_MANAGER,
        "SCREEN_MODE_CHANGE",
        OHOS::HiviewDFX::HiSysEvent::EventType::STATISTIC,
        "SCREEN_WIDTH", static_cast<uint16_t>(screenMode.GetScreenWidth()),
        "SCREEN_HEIGHT", static_cast<uint16_t>(screenMode.GetScreenHeight()),
        "SCREEN_REFRASH_RATE", static_cast<uint16_t>(screenMode.GetScreenRefreshRate()),
        "ERROR_CODE", static_cast<uint16_t>(result));
    if (ret != 0) {
        TLOGNFE(WmsLogTag::DMS, "Write HiSysEvent error, ret: %{public}d", ret);
    }
}

void ScreenSessionManager::GetStaticAndDynamicSession()
{
    TLOGD(WmsLogTag::DMS, "enter");
    sptr<ScreenSession> mainScreenSession = ScreenSessionManager::GetInstance().GetScreenSessionByRsId(SCREEN_ID_FULL);
    if (mainScreenSession == nullptr) {
        TLOGE(WmsLogTag::DMS, "mainScreenSession is null");
        return;
    }
    std::map<ScreenId, sptr<ScreenSession>> screenSessionMapCopy;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMapCopy = screenSessionMap_;
    }
    sptr<ScreenSession> secondarySession;
    for (const auto& sessionIt : screenSessionMapCopy) {
        sptr<ScreenSession> tempSessionSession = sessionIt.second;
        if (tempSessionSession == nullptr) {
            TLOGE(WmsLogTag::DMS, "screenSession is nullptr!");
            continue;
        }
        if (tempSessionSession->GetIsExtendVirtual()) {
            secondarySession = tempSessionSession;
            break;
        }
    }
    if (secondarySession == nullptr) {
        TLOGE(WmsLogTag::DMS, "secondarySession is null");
        return;
    }
    uint32_t borderingAreaPercent = secondarySession->GetBorderingAreaPercent();
    CalculateStartWhenTransferState(secondarySession, mainScreenSession, borderingAreaPercent);
}

bool ScreenSessionManager::CheckPercent(std::map<std::string, uint32_t> percentMap,
    const std::string& serialNumber)
{
    if (percentMap.empty()) {
        TLOGE(WmsLogTag::DMS, "no restored screen, use default mode!");
        return false;
    }
    if (serialNumber.size() == 0) {
        TLOGE(WmsLogTag::DMS, "serialNumber empty!");
        return false;
    }
    if (percentMap.find(serialNumber) == percentMap.end()) {
        TLOGE(WmsLogTag::DMS, "screen not found, use default mode!");
        return false;
    }
    return true;
}

void ScreenSessionManager::CalculateStartWhenTransferState(sptr<ScreenSession> staticSession,
    sptr<ScreenSession> dynamicSession, uint32_t borderingAreaPercent)
{
    if (staticSession == nullptr || dynamicSession == nullptr) {
        TLOGE(WmsLogTag::DMS, "screenSession is null");
        return;
    }
    auto staticProperty = staticSession->GetScreenProperty();
    auto dynamicProperty = dynamicSession->GetScreenProperty();
    auto staticBounds = staticProperty.GetBounds();
    auto dynamicBounds = dynamicProperty.GetBounds();
    uint32_t staticScreenStartX = staticProperty.GetStartX();
    uint32_t staticScreenStartY = staticProperty.GetStartY();
    uint32_t dynamicScreenStartX = dynamicProperty.GetStartX();
    uint32_t dynamicScreenStartY = dynamicProperty.GetStartY();
    uint32_t staticWidth = staticBounds.rect_.GetWidth();
    uint32_t staticHeight = staticBounds.rect_.GetHeight();
    uint32_t dynamicWidth = dynamicBounds.rect_.GetWidth();
    uint32_t dynamicHeight = dynamicBounds.rect_.GetHeight();
    dynamicSession->ConvertBScreenHeight(dynamicHeight);
    MultiScreenPositionOptions staticScreenOptions = { staticSession->GetRSScreenId(),
        staticScreenStartX, staticScreenStartY };
    MultiScreenPositionOptions dynamicScreenOption = { dynamicSession->GetRSScreenId(),
        dynamicScreenStartX, dynamicScreenStartY };
    std::string positions = "init start";
    LogPositions(positions, staticScreenOptions, dynamicScreenOption);
    if (staticScreenStartX == 0) {
        // static on left
        HandleStaticOnLeft(staticScreenOptions, dynamicScreenOption, borderingAreaPercent, staticHeight,
            staticWidth, dynamicHeight);
    } else {
        // static on right
        HandleStaticOnRight(staticScreenOptions, dynamicScreenOption, borderingAreaPercent, dynamicWidth,
            staticHeight, dynamicHeight);
    }
    auto ret = SetMultiScreenRelativePosition(dynamicScreenOption, staticScreenOptions);
    if (ret != DMError::DM_OK) {
        SetMultiScreenDefaultRelativePosition();
    }
    staticSession->PropertyChange(staticSession->GetScreenProperty(),
        ScreenPropertyChangeReason::RELATIVE_POSITION_CHANGE);
    dynamicSession->PropertyChange(dynamicSession->GetScreenProperty(),
        ScreenPropertyChangeReason::RELATIVE_POSITION_CHANGE);
    NotifyScreenModeChange();
}

void ScreenSessionManager::HandleStaticOnLeft(MultiScreenPositionOptions& staticScreenOptions,
    MultiScreenPositionOptions& dynamicScreenOption, uint32_t adjacentPercentage, uint32_t staticHeight,
    uint32_t staticWidth, uint32_t dynamicHeight)
{
    uint32_t staticScreenStartX = staticScreenOptions.startX_;
    uint32_t staticScreenStartY = staticScreenOptions.startY_;
    uint32_t dynamicScreenStartX = dynamicScreenOption.startX_;
    uint32_t dynamicScreenStartY = dynamicScreenOption.startY_;
    std::string positions;
    // staticScreenStartX == 0
    if (dynamicScreenStartX == 0 && dynamicScreenStartY == staticHeight) {
        positions = "sStart:[0, 0], dStart:[0, dSY == sH]";
        LogPositions(positions, staticScreenOptions, dynamicScreenOption);
        return;
    } else if (dynamicScreenStartX > 0 && dynamicScreenStartY == staticHeight && dynamicScreenStartX != staticWidth ) {
        positions = "sStart:[0, any], dStart:[0 < dSX < sW, dSY == sH]";
        LogPositions(positions, staticScreenOptions, dynamicScreenOption);
        return;
    } else if (staticScreenStartY == 0 && dynamicScreenStartX == staticWidth) {
        positions = "sStart:[0, 0], dStart:[dSX == sW, dSY > 0]";
        LogPositions(positions, staticScreenOptions, dynamicScreenOption);
        return;
    } else if (staticScreenStartY > 0 && dynamicScreenStartX == staticWidth) {
        positions = "sStart:[0, 0 < sSY], dStart:[dSX == sW, dSY == 0]";
        AdjustTheBorderingAreaPercent(adjacentPercentage, dynamicHeight, staticScreenStartY);
    } else if (dynamicScreenStartY == 0 && dynamicScreenStartX < staticWidth && dynamicScreenStartX > 0 ) {
        positions = "sStart:[0, 0 < sSY], dStart:[0 < dSX < sW ,dSY == 0]";
        staticScreenStartY = dynamicHeight;
        AdjustTheBorderingAreaPercent(adjacentPercentage, staticWidth, dynamicScreenStartX);
    } else if (dynamicScreenStartY == 0 && dynamicScreenStartX == 0) {
        positions = "sStart:[0, 0 < sSY], dStart:[0,0]";
        staticScreenStartY = dynamicHeight;
    } else {
        positions = "other case";
        LogPositions(positions, staticScreenOptions, dynamicScreenOption);
        return;
    }
    staticScreenOptions.startY_ = staticScreenStartY;
    dynamicScreenOption.startX_ = dynamicScreenStartX;
    LogPositions(positions, staticScreenOptions, dynamicScreenOption);
}

void ScreenSessionManager::HandleStaticOnRight(MultiScreenPositionOptions& staticScreenOptions,
    MultiScreenPositionOptions& dynamicScreenOption, uint32_t adjacentPercentage, uint32_t dynamicWidth,
    uint32_t staticHeight, uint32_t dynamicHeight)
{
    // staticScreenStartX > 0
    uint32_t staticScreenStartX = staticScreenOptions.startX_;
    uint32_t staticScreenStartY = staticScreenOptions.startY_;
    uint32_t dynamicScreenStartX = dynamicScreenOption.startX_;
    uint32_t dynamicScreenStartY = dynamicScreenOption.startY_;
    // staticScreenStartX > 0
    std::string positions;
    if (dynamicScreenStartY == 0 && dynamicScreenStartX == 0) {
        positions = "dStart:[0, 0], sStart:[0 < sSX, 0 < sSY]";
        staticScreenStartX = dynamicWidth;
        AdjustTheBorderingAreaPercent(adjacentPercentage, dynamicHeight, staticScreenStartY);
    } else if (dynamicScreenStartY > 0 && dynamicScreenStartX == 0 && dynamicScreenStartY != staticHeight &&
        staticScreenStartY == 0) {
        positions = "dStart:[0, 0 < dSY < sH], sStart:[sSX == dW, 0]";
        staticScreenStartX = dynamicWidth;
        AdjustTheBorderingAreaPercent(adjacentPercentage, staticHeight, dynamicScreenStartY);
    } else if (dynamicScreenStartY == staticHeight && dynamicScreenStartX == 0 && staticScreenStartY == 0) {
        positions = "dStart:[0, dSY == sH], sStart:[0, ssX < dW]";
        AdjustTheBorderingAreaPercent(adjacentPercentage, dynamicWidth, staticScreenStartX);
    } else {
        positions = "other case";
        LogPositions(positions, staticScreenOptions, dynamicScreenOption);
        return;
    }
    staticScreenOptions.startX_ = staticScreenStartX;
    staticScreenOptions.startY_ = staticScreenStartY;
    dynamicScreenOption.startY_ = dynamicScreenStartY;
    LogPositions(positions, staticScreenOptions, dynamicScreenOption);
}

void ScreenSessionManager::AdjustTheBorderingAreaPercent(uint32_t adjacentPercent, uint32_t length,
    uint32_t& adjacentStart)
{
    adjacentStart = static_cast<uint32_t>(length * adjacentPercent / 100); // int changeto percent
    TLOGI(WmsLogTag::DMS, "adjacentStart: %{public}u", adjacentStart);
}

void ScreenSessionManager::LogPositions(const std::string& positions,
    const MultiScreenPositionOptions& mainScreenOptions,
    const MultiScreenPositionOptions& secondScreenOption)
{
    TLOGI(WmsLogTag::DMS,
          "StartPosition:%{public}s, static ID:%{public}" PRIu64", X:%{public}u, Y:%{public}u,"
          "dynamic ID:%{public}" PRIu64", X:%{public}u, Y:%{public}u",
          positions.c_str(), mainScreenOptions.screenId_, mainScreenOptions.startX_,
          mainScreenOptions.startY_, secondScreenOption.screenId_, secondScreenOption.startX_,
          secondScreenOption.startY_);
}

void ScreenSessionManager::CheckAndNotifyRefreshRate(uint32_t refreshRate,
    sptr<ScreenSession> updatedScreenSession)
{
    if (updatedScreenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is null");
        return;
    }
    bool isRefreshRateChanged  = refreshRate != updatedScreenSession->GetRefreshRate();
    if (isRefreshRateChanged) {
        NotifyDisplayChanged(updatedScreenSession->ConvertToDisplayInfo(), DisplayChangeEvent::UPDATE_REFRESHRATE);
        TLOGNFI(WmsLogTag::DMS, "notify end");
    } else {
        TLOGNFI(WmsLogTag::DMS, "no notify");
    }
}

void ScreenSessionManager::CheckAndNotifyChangeMode(const RRect& bounds, sptr<ScreenSession> updatedScreenSession)
{
    if (updatedScreenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is null");
        return;
    }
    ScreenProperty property = updatedScreenSession->GetScreenProperty();
    property.SetPropertyChangeReason(ScreenPropertyChangeReason::ACTIVE_MODE_CHANGE);
    updatedScreenSession->PropertyChange(property, ScreenPropertyChangeReason::CHANGE_MODE);
    RRect updateBounds = property.GetBounds();
    bool isSizeChanged =
        std::fabs(bounds.rect_.width_  - updateBounds.rect_.width_) >=  FLT_EPSILON ||
        std::fabs(bounds.rect_.height_ - updateBounds.rect_.height_) >= FLT_EPSILON;
    if (isSizeChanged) {
        NotifyDisplayChanged(updatedScreenSession->ConvertToDisplayInfo(), DisplayChangeEvent::DISPLAY_SIZE_CHANGED);
        TLOGNFI(WmsLogTag::DMS, "notify end");
    } else {
        TLOGNFI(WmsLogTag::DMS, "no notify");
    }
    NotifyScreenChanged(updatedScreenSession->ConvertToScreenInfo(), ScreenChangeEvent::CHANGE_MODE);
    NotifyScreenModeChange();
}

DMError ScreenSessionManager::SetScreenActiveMode(ScreenId screenId, uint32_t modeId)
{
#ifdef WM_SCREEN_ACTIVE_MODE_ENABLE
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied!  calling: %{public}s, calling pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    if (screenId == SCREEN_ID_INVALID) {
        TLOGNFE(WmsLogTag::DMS, "invalid screenId");
        return DMError::DM_ERROR_NULLPTR;
    }
    {
        ScreenId rsScreenId = SCREEN_ID_INVALID;
        sptr<ScreenSession> screenSession = GetScreenSession(screenId);
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is null");
            return DMError::DM_ERROR_NULLPTR;
        }
        ScreenId phyScreenId = screenSession->GetPhyScreenId();
        ScreenId finalScreenId = (phyScreenId == SCREEN_ID_INVALID) ? screenId : phyScreenId;
        rsScreenId = finalScreenId;
        RRect screenBounds = screenSession->GetScreenProperty().GetBounds();
        TLOGI_LIMITN_MIN(WmsLogTag::DMS, THREE_TIMES, "Screen Bounds: Width=%{public}f, Height=%{public}f",
            screenBounds.rect_.width_, screenBounds.rect_.height_);
        uint32_t refreshRate = screenSession->GetRefreshRate();
        RSScreenModeInfo screenMode = RSScreenModeInfo();
        HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "ssm:SetScreenActiveMode(%" PRIu64", %u)", screenId, modeId);
        auto ret = rsInterface_.SetScreenActiveMode(rsScreenId, modeId); // modeId need activeIdx
        const char* logPrefix = (ret == StatusCode::SUCCESS) ? "RS success" : "RS fail";
        TLOGNFW(WmsLogTag::DMS, "%{public}s, rsScreenid: %{public}" PRIu64 ", modeId: %{public}u, ret:%{public}d",
            logPrefix, rsScreenId, modeId, ret);
        if (!(ret == StatusCode::SUCCESS || ret == StatusCode::HDI_ERR_NOT_SUPPORT)) {
            ReportScreenModeChangeEvent(screenMode, ret);
            return DMError::DM_ERROR_RENDER_SERVICE_FAILED;
        }
        int setScreenActiveId = HiviewDFX::XCollie::GetInstance().SetTimer("SetScreenActiveModeCallRS",
        XCOLLIE_TIMEOUT_10S, nullptr, nullptr, HiviewDFX::XCOLLIE_FLAG_LOG);
        TLOGNFW(WmsLogTag::DMS, "call rsInterface_ GetScreenActiveMode rsid: %{public}" PRIu64, rsScreenId);
        screenMode = rsInterface_.GetScreenActiveMode(rsScreenId);
        HiviewDFX::XCollie::GetInstance().CancelTimer(setScreenActiveId);
        ReportScreenModeChangeEvent(screenMode, ret);
        UpdateSessionByActiveModeChange(screenSession, screenMode);
        CheckAndNotifyChangeMode(screenBounds, screenSession);
        CheckAndNotifyRefreshRate(refreshRate, screenSession);
    }
#endif
    return DMError::DM_OK;
}

void ScreenSessionManager::UpdateSessionByActiveModeChange(sptr<ScreenSession> screenSession,
    RSScreenModeInfo screenMode)
{
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is null");
        return;
    }
    int32_t activeIdx = screenMode.GetScreenModeId();
    if (!g_isPcDevice) {
        screenSession->activeIdx_ = activeIdx;
        screenSession->UpdatePropertyByScreenMode(screenMode);
    } else {
        sptr<ScreenSession> phyScreenSession = GetOrCreatePhysicalScreenSession(screenSession->GetRSScreenId());
        if (phyScreenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "phyScreenSession is null");
            return;
        }
        ScreenProperty property = screenSession->GetScreenProperty();
        uint32_t startXcopy = property.GetStartX();
        uint32_t startYcopy = property.GetStartY();
        int32_t retxCopy = property.GetX();
        int32_t retyCopy = property.GetY();
        phyScreenSession->activeIdx_ = activeIdx;
        phyScreenSession->UpdatePropertyByActiveModeChange();
        InitExtendScreenProperty(phyScreenSession->GetScreenId(), phyScreenSession,
            phyScreenSession->GetScreenProperty());
        ScreenProperty PhyProperty = phyScreenSession->GetScreenProperty();
        screenSession->SetScreenProperty(PhyProperty);
        screenSession->activeIdx_ = activeIdx;
        screenSession->SetStartPosition(startXcopy, startYcopy);
        screenSession->SetXYPosition(retxCopy, retyCopy);
        screenSession->SetScreenOffScreenRendering();
#ifdef FOLD_ABILITY_ENABLE
        if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
            SuperFoldStateManager::GetInstance().RefreshExternalRegion();
        }
#endif
        HandleResolutionEffectChange();
    }
    TLOGNFI(WmsLogTag::DMS, "end");
}

bool ScreenSessionManager::ConvertScreenIdToRsScreenId(ScreenId screenId, ScreenId& rsScreenId)
{
    return screenIdManager_.ConvertToRsScreenId(screenId, rsScreenId);
}

void ScreenSessionManager::UpdateDisplayHookInfo(int32_t uid, bool enable, const DMHookInfo& hookInfo)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return;
    }
    std::map<ScreenId, sptr<ScreenSession>> screenSessionMapCopy;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMapCopy = screenSessionMap_;
    }
    float lastDpiForceScale = 0.0f; 
    {
        std::unique_lock<std::shared_mutex> lock(hookInfoMutex_);
        if (enable) {
            if (uid != 0) {
                DisplayId displayId = hookInfo.displayId_;
                lastDpiForceScale = displayHookMap_[uid][displayId].dpiForceScale_;
                displayHookMap_[uid][displayId] = hookInfo;
                std::ostringstream oss;
                oss << "hW: " << hookInfo.width_ << ", hH: " << hookInfo.height_ << ", hD: " << hookInfo.density_
                    << ", hR: " << hookInfo.rotation_ << ", hER: " << hookInfo.enableHookRotation_
                    << ", hO: " << hookInfo.displayOrientation_ << ", hEO: " << hookInfo.enableHookDisplayOrientation_
                    << ", hAX: " << hookInfo.actualRect_.posX_ << ", hAY: " << hookInfo.actualRect_.posY_
                    << ", hAW: " << hookInfo.actualRect_.width_ << ", hAH: " << hookInfo.actualRect_.height_
                    << ", hDId: " << displayId << ", hDFS: " << hookInfo.dpiForceScale_;
                std::regex pattern("%");
                TLOGD(WmsLogTag::DMS, "update hookinfo %{public}s",
                    std::regex_replace(oss.str(), pattern, "%%").c_str());
            }
        } else {
            displayHookMap_.erase(uid);
        }
    }
    NotifyDisplayChangedByUid(screenSessionMapCopy, DisplayChangeEvent::DISPLAY_SIZE_CHANGED, uid);
    if (enable && uid != 0 && hookInfo.displayId_ != DISPLAY_ID_INVALID) {
        DMRect area;
        if (GetAvailableArea(hookInfo.displayId_, area) == DMError::DM_OK &&
            fabs(lastDpiForceScale - (hookInfo.dpiForceScale_)) > 1e-6) {
            NotifyHookAvailableAreaChanged(area, hookInfo.displayId_, uid);
        }
    }
    if (uid != 0 && hookInfo.displayId_ == DISPLAY_ID_INVALID) {
        NotifyHookAvailableAreaChanged(uid);
    }
}

void ScreenSessionManager::UpdateAdaptiveResolutionHook(int32_t uid, bool enable,
    const DMAdaptiveResolutionConfig& config)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "[UpdateAdaptiveResolutionHook] permission denied!");
        return;
    }
    std::map<ScreenId, sptr<ScreenSession>> screenSessionMapCopy;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMapCopy = screenSessionMap_;
    }
    bool active = enable && IsAdaptiveScaleRatioValid(config.scaleRatio_);
    bool effectChanged = false;
    bool notifyDisplay = false;
    size_t mapSize = 0;
    {
        std::unique_lock<std::shared_mutex> lock(adaptiveResolutionMutex_);
        auto it = adaptiveResolutionMap_.find(uid);
        bool wasActive = it != adaptiveResolutionMap_.end();
        bool metricChanged = active && wasActive && !it->second.HasSameEffect(config);
        effectChanged = active != wasActive || metricChanged;
        // A system clear carries no origin settings; an SA disable speaks for itself.
        notifyDisplay = active ? config.notifyDisplay_ : (config.systemModified_ ?
            wasActive && it->second.notifyDisplay_ : config.notifyDisplay_);
        if (active) {
            adaptiveResolutionMap_[uid] = config;
        } else {
            adaptiveResolutionMap_.erase(uid);
        }
        mapSize = adaptiveResolutionMap_.size();
    }
    TLOGNI(WmsLogTag::DMS, "[UpdateAdaptiveResolutionHook] uid: %{public}d, enable: %{public}d, "
        "active: %{public}d, effectChanged: %{public}d, mapSize: %{public}zu, ratio: %{public}f, "
        "autoMetrics: %{public}d, notifyDisplay: %{public}d",
        uid, enable, active, effectChanged, mapSize,
        config.scaleRatio_, config.autoMetrics_, notifyDisplay);
    if (effectChanged && notifyDisplay) {
        TLOGNI(WmsLogTag::DMS, "[AdaptiveDisplayNotify] uid: %{public}d, event: DISPLAY_SIZE_CHANGED",
            uid);
        NotifyDisplayChangedByUid(screenSessionMapCopy, DisplayChangeEvent::DISPLAY_SIZE_CHANGED, uid);
    }
}

void ScreenSessionManager::NotifyDisplayChangedByUid(const std::map<ScreenId, sptr<ScreenSession>>& screenSessionMap,
    DisplayChangeEvent event, int32_t uid)
{
    for (const auto& sessionIt : screenSessionMap) {
        auto screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
            continue;
        }
        NotifyDisplayChangedByUidInner(screenSession->ConvertToDisplayInfo(), event, uid);
    }
}

void ScreenSessionManager::NotifyDisplayChangedByUidInner(sptr<DisplayInfo> displayInfo,
    DisplayChangeEvent event, int32_t uid)
{
    if (displayInfo == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "displayInfo is nullptr.");
        return;
    }
    auto task = [=] {
        ScreenSessionManagerAdapter::GetInstance().OnDisplayChange(displayInfo, event, uid);
    };
    taskScheduler_->PostAsyncTask(task, "NotifyDisplayChanged");
    CheckAttributeChangeWithUid(displayInfo, uid);
    TLOGNFI(WmsLogTag::DMS, "notify end");
}

void ScreenSessionManager::GetDisplayHookInfo(int32_t uid, DMHookInfo& hookInfo)
{
    std::shared_lock<std::shared_mutex> lock(hookInfoMutex_);
    auto it = displayHookMap_.find(uid);
    if (it == displayHookMap_.end() || it->second.empty()) {
        return;
    }
    auto screenIt = it->second.find(hookInfo.displayId_);
    if (screenIt != it->second.end()) {
        hookInfo = screenIt->second;
    }
}

bool ScreenSessionManager::IsDisplayHookedByUid(int32_t uid)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "[IsDisplayHookedByUid] permission denied!");
        return false;
    }
    return IsHook(uid);
}

void ScreenSessionManager::NotifyIsFullScreenInForceSplitMode(int32_t uid, bool isFullScreen)
{
    TLOGNFI(WmsLogTag::DMS, "uid: %{public}d isFullScreen: %{public}d", uid, isFullScreen);
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return;
    }
    {
        std::unique_lock<std::shared_mutex> lock(hookInfoMutex_);
        auto it = displayHookMap_.find(uid);
        if (uid == 0 || it == displayHookMap_.end() || it->second.empty()) {
            TLOGNFE(WmsLogTag::DMS, "invalid uid: %{public}d", uid);
            return;
        }
        for (auto& [displayId, hookInfo] : it->second) {
            hookInfo.isFullScreenInForceSplit_ = isFullScreen;
        }
    }
    std::map<ScreenId, sptr<ScreenSession>> screenSessionMapCopy;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMapCopy = screenSessionMap_;
    }
    NotifyDisplayChangedByUid(screenSessionMapCopy, DisplayChangeEvent::DISPLAY_SIZE_CHANGED, uid);
}

bool ScreenSessionManager::IsFreezed(const int32_t& agentPid, const DisplayManagerAgentType& agentType)
{
    std::lock_guard<std::mutex> lock(freezedPidListMutex_);
    if (freezedPidList_.count(agentPid) == 0) {
        return false;
    }
    // 冻结的应用记录应用 pid 和注册的 agentType
    if (pidAgentTypeMap_.count(agentPid) == 0) {
        std::set agentTypes = { agentType };
        pidAgentTypeMap_[agentPid] = agentTypes;
    } else {
        pidAgentTypeMap_[agentPid].insert(agentType);
    }
    TLOGD(WmsLogTag::DMS, "Agent is freezed, no need notify. PID: %{public}d.", agentPid);
    return true;
}

void ScreenSessionManager::NotifyScreenChanged(sptr<ScreenInfo> screenInfo, ScreenChangeEvent event)
{
    if (screenInfo == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "error, screenInfo is nullptr.");
        return;
    }
    {
        std::lock_guard<std::mutex> lock(lastStatusUpdateMutex_);
        lastScreenChangeEvent_ = event;
    }
    auto task = [=] {
        if (IsConcurrentUser()) {
            if (screenInfo == nullptr) {
                TLOGNFE(WmsLogTag::DMS, "error, screenInfo is nullptr.");
                return;
            }
            ScreenId screenId = screenInfo->GetScreenId();
            auto screenSession = GetScreenSession(screenId);
            if (screenSession == nullptr) {
                TLOGNFE(WmsLogTag::DMS, "error, screenSession is nullptr.");
                return;
            }
            DisplayId displayId = screenSession->GetDisplayId();
            ScreenSessionManagerAdapter::GetInstance().OnScreenChangeForConcurrentUser(
                screenInfo, event, displayId);
        } else {
            ScreenSessionManagerAdapter::GetInstance().OnScreenChange(screenInfo, event);
        }
    };
    taskScheduler_->PostAsyncTask(task, "NotifyScreenChanged:SID:" + std::to_string(screenInfo->GetScreenId()));
}

DMError ScreenSessionManager::SetVirtualPixelRatio(ScreenId screenId, float virtualPixelRatio)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
#ifdef FOLD_ABILITY_ENABLE
    // deal device special config
    if (foldScreenController_ != nullptr) {
        float specialVpr = foldScreenController_->GetSpecialVirtualPixelRatio();
        if (fabs(specialVpr - (-1.0f)) > 1e-6) {
            TLOGNFI(WmsLogTag::DMS, "current device need set special vpr: %{public}f", specialVpr);
            virtualPixelRatio = specialVpr;
        }
    }
#endif

    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (!screenSession) {
        TLOGNFE(WmsLogTag::DMS, "screen session is nullptr");
        return DMError::DM_ERROR_UNKNOWN;
    }
    if (screenSession->isScreenGroup_) {
        TLOGNFE(WmsLogTag::DMS, "cannot set virtual pixel ratio to the combination. screen: %{public}" PRIu64"",
            screenId);
        return DMError::DM_ERROR_NULLPTR;
    }
    // less to 1e-6 mean equal
    if (fabs(screenSession->GetScreenProperty().GetVirtualPixelRatio() - virtualPixelRatio) < 1e-6) {
        TLOGNFE(WmsLogTag::DMS,
            "The density is equivalent to the original value, no update operation is required, aborted.");
        return DMError::DM_OK;
    }
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "ssm:SetVirtualPixelRatio(%" PRIu64", %f)", screenId,
        virtualPixelRatio);
    screenSession->SetVirtualPixelRatio(virtualPixelRatio);
    if (SUPPORT_DPI_SCALING) {
        screenSession->SetDensityInCurResolution(virtualPixelRatio);
    }
    SetFakeSessionVirtualPixelRatio(screenSession, virtualPixelRatio);
    std::map<DisplayId, sptr<DisplayInfo>> emptyMap;
    OnPropertyChange(screenSession->GetScreenProperty(), ScreenPropertyChangeReason::VIRTUAL_PIXEL_RATIO_CHANGE,
        screenId);
    NotifyDisplayStateChange(screenId, screenSession->ConvertToDisplayInfo(),
        emptyMap, DisplayStateChangeType::VIRTUAL_PIXEL_RATIO_CHANGE);
    NotifyScreenChanged(screenSession->ConvertToScreenInfo(), ScreenChangeEvent::VIRTUAL_PIXEL_RATIO_CHANGED);
    NotifyDisplayChanged(screenSession->ConvertToDisplayInfo(),
        DisplayChangeEvent::DISPLAY_VIRTUAL_PIXEL_RATIO_CHANGED);
    if (g_isPcDevice) {
        sptr<ScreenSession> physicalScreen = GetPhysicalScreenSession(screenSession->GetRSScreenId());
        if (physicalScreen) {
            physicalScreen->SetVirtualPixelRatio(virtualPixelRatio);
        }
    }
    return DMError::DM_OK;
}

void ScreenSessionManager::SetFakeSessionVirtualPixelRatio(sptr<ScreenSession> screenSession, float virtualPixelRatio)
{
    if (!FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        TLOGD(WmsLogTag::DMS, "not superFoldDisplayDevice");
        return;
    }
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    sptr<ScreenSession> fakeScreenSession = screenSession->GetFakeScreenSession();
    if (fakeScreenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "fakeScreenSession is nullptr");
        return;
    }
    fakeScreenSession->SetVirtualPixelRatio(virtualPixelRatio);
    if (screenSession->GetScreenProperty().GetIsFakeInUse()) {
        NotifyDisplayChanged(fakeScreenSession->ConvertToDisplayInfo(),
            DisplayChangeEvent::DISPLAY_VIRTUAL_PIXEL_RATIO_CHANGED);
        TLOGNFI(WmsLogTag::DMS, "notify success");
    }
}

DMError ScreenSessionManager::SetVirtualPixelRatioSystem(ScreenId screenId, float virtualPixelRatio)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }

    auto clientProxy = GetClientProxy();
    if (clientProxy) {
        clientProxy->SetVirtualPixelRatioSystem(screenId, virtualPixelRatio);
    }
    return DMError::DM_OK;
}

DMError ScreenSessionManager::SetDefaultDensityDpi(ScreenId screenId, float virtualPixelRatio)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }

    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (!screenSession) {
        TLOGNFE(WmsLogTag::DMS, "screen session is nullptr");
        return DMError::DM_ERROR_UNKNOWN;
    }
    if (screenSession->isScreenGroup_) {
        TLOGNFE(WmsLogTag::DMS, "cannot set virtual pixel ratio to the combination. screen: %{public}" PRIu64"",
            screenId);
        return DMError::DM_ERROR_NULLPTR;
    }
    // less to 1e-6 mean equal
    if (fabs(screenSession->GetScreenProperty().GetDefaultDensity() - virtualPixelRatio) < 1e-6) {
        TLOGNFE(WmsLogTag::DMS,
            "The density is equivalent to the original value, no update operation is required, aborted.");
        return DMError::DM_OK;
    }
    screenSession->SetDefaultDensity(virtualPixelRatio);
    return DMError::DM_OK;
}

DMError ScreenSessionManager::SetResolution(ScreenId screenId, uint32_t width, uint32_t height, float virtualPixelRatio)
{
    RogResolution rogSize = ScreenSceneConfig::GetRogResolution(0, 0);
    if (rogSize.width == width && rogSize.height == height) {
        TLOGNFE(WmsLogTag::DMS, "skip apsROG by same param");
        return DMError::DM_OK;
    }
    TLOGNFI(WmsLogTag::DMS,
        "ScreenId: %{public}" PRIu64 ", w: %{public}u, h: %{public}u, virtualPixelRatio: %{public}f",
        screenId, width, height, virtualPixelRatio);
    DMError ret = CheckSetResolutionIsValid(screenId, width, height, virtualPixelRatio);
    if (ret != DMError::DM_OK) {
        return ret;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "Get ScreenSession failed");
        return DMError::DM_ERROR_NULLPTR;
    }
    screenSession->FreezeScreen(true);
    if (rsInterface_.SetRogScreenResolution(screenId, width, height, static_cast<ScreenSamplingMode>(rogSize.rogMode, 
        static_cast<ScreenSamplingMode>(rogSize.rogMode))) != 0) {
        TLOGNFE(WmsLogTag::DMS, "Failed to SetRogScreenResolution");
        screenSession->FreezeScreen(false);
        rsInterface_.ForceRefreshOneFrameWithNextVSync();
        return DMError::DM_ERROR_IPC_FAILED;
    }
    // update setting default dpi when change resolution
    uint32_t defaultResolutionDpi = virtualPixelRatio * BASELINE_DENSITY;
    (void)ScreenSettingHelper::SetSettingDefaultDpi(defaultResolutionDpi, SET_SETTING_DPI_KEY);
    
    auto property = screenSession->GetScreenProperty();
    auto defaultDensity = property.GetDefaultDensity();
    auto curResolutionScale = property.GetDensityInCurResolution() / defaultDensity;
    auto vprScale = property.GetVirtualPixelRatio() / defaultDensity;
    screenSession->SetDensityInCurResolution(virtualPixelRatio * curResolutionScale);
    screenSession->SetDefaultDensity(virtualPixelRatio);
    screenSession->SetVirtualPixelRatio(virtualPixelRatio * vprScale);
    float rogScaleRatio = virtualPixelRatio / densityDpi_;
    screenSession->SetVprScaleRatio(rogScaleRatio);
    screenSession->SetRogScreenResolution(width, height);
    ScreenSceneConfig::UpdateCutoutBoundRect(static_cast<uint64_t>(screenId), rogScaleRatio);

    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "ssm:SetResolution(%" PRIu64", %u, %u, %f)",
        screenId, width, height, virtualPixelRatio);
    screenSession->UpdatePropertyByResolution(width, height);
    std::map<DisplayId, sptr<DisplayInfo>> emptyMap;
    auto displayInfo = screenSession->ConvertToDisplayInfo();
    auto screenInfo = screenSession->ConvertToScreenInfo();
    NotifyDisplayChanged(displayInfo, DisplayChangeEvent::DISPLAY_SIZE_CHANGED);
    NotifyScreenChanged(screenInfo, ScreenChangeEvent::CHANGE_MODE);
    NotifyDisplayStateChange(screenId, displayInfo, emptyMap, DisplayStateChangeType::RESOLUTION_CHANGE);
    screenSession->PropertyChange(screenSession->GetScreenProperty(), ScreenPropertyChangeReason::CHANGE_MODE);
    ScreenSceneConfig::SetRogResolution(RogResolution{ true, false, 0, defaultResolutionDpi, width, height });
    SetRogParameter(width, height, defaultResolutionDpi, 1);
    // unfreeze screen when system boot completed
    WatchParameter(BOOTEVENT_BOOT_COMPLETED.c_str(), BootFinishedUnfreezeCallback, this);
    // add asyc task to judge when to unfreeze screen
    AddScreenUnfreezeTask(screenSession, 0);
    // The soft resolution just resized the render space the mirror black-edge effect crops
    // into. Re-fit the crop from the new base instead of leaving a stale rect from the
    // previous resolution while the effect is still marked active. Only the internal screen
    // carries the effect; SetResolution on any other screen leaves it alone.
    if (IsResolutionEffectActive()) {
        sptr<ScreenSession> internalSession = GetInternalScreenSession();
        if (internalSession != nullptr && internalSession->GetScreenId() == screenId) {
            HandleResolutionEffectChange();
        }
    }
    return DMError::DM_OK;
}

static inline bool IsVertical(Rotation rotation)
{
    return rotation == Rotation::ROTATION_0 || rotation == Rotation::ROTATION_180;
}

void ScreenSessionManager::HandleResolutionEffectChangeWhenRotate(ScreenPropertyChangeType type, int rotation, ScreenId screenId)
{
    TLOGNFI(WmsLogTag::DMS, "start");
    if (!FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        TLOGNFE(WmsLogTag::DMS, "not support");
        return;
    }
#ifdef FOLD_ABILITY_ENABLE
    sptr<ScreenSession> internalSession = GetInternalScreenSession();
    if (internalSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "Internal Session null");
        return;
    }
    if (screenId != internalSession->GetScreenId()) {
        TLOGNFI(WmsLogTag::DMS, "external screen not support");
        return;
    }
    Rotation targetRotation = ConvertIntToRotation(rotation);
    if (!IsVertical(targetRotation) && (type == ScreenPropertyChangeType::ROTATION_END)) {
        HandleResolutionEffectChange();
        sptr<ScreenSession> externalSession = GetExternalSession();
        if (g_setLocalResolution && (externalSession == nullptr || !externalSession->GetIsCurrentInUse())) {
            HandleCustomResolutionChange();
        }
    } else if (IsVertical(targetRotation) && (type == ScreenPropertyChangeType::ROTATION_BEGIN ||
        type == ScreenPropertyChangeType::UNSPECIFIED)) {
        //It's need Recovery when start rotate to vertical and in muiltuser the rotato is UNSPECIFIED.
        RecoveryResolutionEffect();
    }
#endif
}

bool ScreenSessionManager::IsResolutionEffectActive() const
{
    return curResolutionEffectEnable_.load();
}

ScreenId ScreenSessionManager::GetResolutionEffectOwner() const
{
    return resolutionEffectOwnerId_.load();
}

bool ScreenSessionManager::IsResolutionEffectOwnedByAnyOf(const std::vector<ScreenId>& screenIds) const
{
    ScreenId ownerId = GetResolutionEffectOwner();
    return std::find(screenIds.begin(), screenIds.end(), ownerId) != screenIds.end();
}

void ScreenSessionManager::MarkResolutionEffectApplied(ScreenId ownerId)
{
    // Owner first: readers gate on the enabled flag, so once enabled is observed the owner
    // must already point at the new target.
    resolutionEffectOwnerId_.store(ownerId);
    curResolutionEffectEnable_.store(true);
}

void ScreenSessionManager::MarkResolutionEffectIdle()
{
    // Enabled first, symmetric rationale: an observed invalid owner implies the effect is off.
    curResolutionEffectEnable_.store(false);
    resolutionEffectOwnerId_.store(SCREEN_ID_INVALID);
}

// The black-edge math must run in the space the screen actually renders in. With smart
// resolution (ROG) active on the internal screen that space is the soft resolution while
// screenReal* stays physical, so rects computed from the real resolution land mis-scaled and
// mis-centered when written into the bounds-space property. The base must also be crop-proof:
// the effect machinery rewrites bounds (rsId==0 loop-back), valid/area/mirror dims, but never
// the rog fields, and every writer of the soft resolution maintains them. Screens without
// smart resolution keep rog at 0 and fall back to the real resolution, so their behavior is
// unchanged.
static void GetEffectBaseResolution(const sptr<ScreenSession>& screenSession, uint32_t& width, uint32_t& height)
{
    ScreenProperty property = screenSession->GetScreenProperty();
    if (property.GetRogWidth() != 0 && property.GetRogHeight() != 0) {
        width = property.GetRogWidth();
        height = property.GetRogHeight();
        return;
    }
    width = property.GetScreenRealWidth();
    height = property.GetScreenRealHeight();
}

bool ScreenSessionManager::HandleResolutionEffectChange()
{
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE) {
        TLOGNFE(WmsLogTag::DMS, "not support");
        return false;
    }
    TLOGNFI(WmsLogTag::DMS, "start");
    sptr<ScreenSession> internalSession = nullptr;
    sptr<ScreenSession> externalSession = nullptr;
    GetInternalAndExternalSession(internalSession, externalSession);
    GetMirrorExternalSession(externalSession);
    if (internalSession == nullptr || externalSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "internal or external Session null");
        // No eligible mirror target remains, restore the full resolution if the effect is on.
        RecoveryResolutionEffect();
        return false;
    }
    bool effectFlag = false;
    ScreenSettingHelper::GetResolutionEffect(effectFlag, externalSession->GetSerialNumber());
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice() && (IsVertical(internalSession->GetRotation()) ||
        GetSuperFoldStatus() != SuperFoldStatus::EXPANDED)){
        TLOGNFI(WmsLogTag::DMS, "SuperFoldDisplayDevice status not support");
        return false;
    }
    // A PC-mode-switchable device currently in pad mode must recover any effect left over
    // from PC mode instead of re-applying it (restored from PR 17822).
    bool osSwitchPadRecovery = IS_SUPPORT_PC_MODE && !g_isPcDevice && IS_OS_SWITCH_PAD_NEED_RECOVER;
    if(!effectFlag || osSwitchPadRecovery || !IsActiveMirrorTarget(externalSession)) {
        RecoveryResolutionEffect();
        return false;
    }
    uint32_t targetWidth = 0;
    uint32_t targetHeight = 0;
    bool effectNeeded = CalculateTargetResolution(internalSession, externalSession, effectFlag,
        targetWidth, targetHeight);
    if (targetWidth != 0 && targetHeight != 0) {
        SetResolutionEffect(internalSession->GetScreenId(), targetWidth, targetHeight, effectNeeded);
    }
    return true;
}

bool ScreenSessionManager::CalculateTargetResolution(const sptr<ScreenSession>& internalSession,
    const sptr<ScreenSession>& externalSession, const bool& effectFlag,
    uint32_t& targetWidth, uint32_t& targetHeight)
{
    // Base both screens on the render-space resolution: soft resolution under smart
    // resolution (ROG), real resolution otherwise. External mirror targets never run ROG,
    // so the fallback keeps their behavior identical.
    uint32_t innerWidth = 0;
    uint32_t innerHeight = 0;
    uint32_t externalWidth = 0;
    uint32_t externalHeight = 0;
    GetEffectBaseResolution(internalSession, innerWidth, innerHeight);
    GetEffectBaseResolution(externalSession, externalWidth, externalHeight);
    if (externalSession->GetScreenProperty().GetScreenType() == ScreenType::VIRTUAL) {
        // Virtual screens never rotate (always ROTATION_0), so the rotation comparison used
        // for physical screens is meaningless for them, and the cast engine may report the
        // target dims either in landscape or in swapped order. Align the reported orientation
        // with the internal screen's current orientation so the ratio is computed in the same
        // space whichever convention the engine uses.
        if ((externalWidth > externalHeight) != (innerWidth > innerHeight)) {
            std::swap(externalWidth, externalHeight);
        }
    } else if (IsVertical(internalSession->GetRotation()) != IsVertical(externalSession->GetRotation())) {
        std::swap(externalWidth, externalHeight);
    }
    targetWidth = innerWidth;
    targetHeight = innerHeight;
    if (innerHeight == 0 || externalHeight == 0) {
        return false;
    }
    float innerResolution = static_cast<float>(innerWidth) / innerHeight;
    float externalResolution = static_cast<float>(externalWidth) / externalHeight;
    float diffResolution = innerResolution - externalResolution;
    TLOGNFI(WmsLogTag::DMS, "innerResolution:%{public}f, externalResolution %{public}f",
        innerResolution, externalResolution);
    if (externalResolution == 0) {
        return false;
    }
    if (effectFlag && std::fabs(diffResolution) >= FLT_EPSILON) {
        if (externalResolution > innerResolution ) {
            targetHeight = static_cast<uint32_t>(innerWidth / externalResolution);
        } else {
            targetWidth = static_cast<uint32_t>(innerHeight * externalResolution);
        }
        return true;
    }
    return false;
}

bool ScreenSessionManager::SetResolutionEffect(ScreenId screenId, uint32_t width, uint32_t height,
    bool effectNeeded)
{
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE) {
        TLOGNFW(WmsLogTag::DMS, "not support");
        return false;
    }
    TLOGNFI(WmsLogTag::DMS, "change resolution according to extend screen when in mirror screen combination: "
        "%{public}" PRIu64 " %{public}d %{public}d", screenId, width, height);
    sptr<ScreenSession> internalSession = nullptr;
    sptr<ScreenSession> externalSession = nullptr;
    GetInternalAndExternalSession(internalSession, externalSession);
    GetMirrorExternalSession(externalSession);
    if (externalSession == nullptr || !IsActiveMirrorTarget(externalSession)) {
        return false;
    }
    if (internalSession == nullptr || internalSession->GetScreenId() != screenId) {
        TLOGNFE(WmsLogTag::DMS, "only internal session valid");
        return false;
    }
    uint32_t baseWidth = 0;
    uint32_t baseHeight = 0;
    GetEffectBaseResolution(internalSession, baseWidth, baseHeight);
    // Calculate the center position in the render-space resolution
    DMRect toRect = {
        std::floor((baseWidth - width) / 2),
        std::floor((baseHeight - height) / 2),
        width,
        height
    };
    TLOGNFI(WmsLogTag::DMS, "toRect %{public}d %{public}d %{public}d %{public}d",
        toRect.posX_, toRect.posY_, toRect.width_, toRect.height_);
    // All checks passed, so the bookkeeping is transitioned before the setters below: they read
    // the active flag to pick between the cropped and the full-rect configuration. A no-op apply
    // (ratios already match) resets any previous crop and returns the state to idle.
    if (effectNeeded) {
        MarkResolutionEffectApplied(externalSession->GetScreenId());
    } else {
        MarkResolutionEffectIdle();
    }
    SetInternalScreenResolutionEffect(internalSession, toRect);
    SetExternalScreenResolutionEffect(externalSession, toRect);
    HandleCastVirtualScreenMirrorRegion();
    NotifyScreenModeChange();
    return true;
}

bool ScreenSessionManager::RecoveryResolutionEffect()
{
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE || (!g_isPcDevice && IS_OS_SWITCH_PAD_NEED_RECOVER)) {
        TLOGNFW(WmsLogTag::DMS, "not support");
        return false;
    }
    // No inactive guard here on purpose: before the owner-keyed state machine this function
    // ran unconditionally, and its SetInternalScreenResolutionEffect call doubled as the
    // de-facto initializer of the internal screen's mirror region. Gating it left non-PC
    // devices with a never-initialized mirrorWidth (0,0), tripping the MMI cursor fallback.
    TLOGNFI(WmsLogTag::DMS, "recovery inner and external screen resolution");
    // Only the internal screen is needed here; the external one is resolved through the owner
    // below. Deliberately not gated on "current in use": the internal screen must be restorable
    // even if it is momentarily not the active display.
    sptr<ScreenSession> internalSession = GetInternalScreenSession();
    if (internalSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "internalSession null");
        return false;
    }
    // Restore in the same render-space resolution the effect was applied in: the soft
    // resolution under smart resolution (ROG), the real resolution otherwise. Restoring the
    // physical rect on a smart-resolution screen would clobber the soft bounds.
    uint32_t baseWidth = 0;
    uint32_t baseHeight = 0;
    GetEffectBaseResolution(internalSession, baseWidth, baseHeight);
    DMRect realResolutionRect = { 0, 0, baseWidth, baseHeight };
    TLOGNFI(WmsLogTag::DMS, "realResolutionRect %{public}d %{public}d %{public}d %{public}d",
        realResolutionRect.posX_, realResolutionRect.posY_, realResolutionRect.width_, realResolutionRect.height_);
    // Capture the owner and settle the bookkeeping up front; its region is reset from the local
    // copy below. The owner may be a physical mirror (not in any group) or a cast virtual screen.
    // If it is already gone, HandleCastVirtualScreenMirrorRegion below still clears a remaining
    // cast screen.
    ScreenId ownerId = GetResolutionEffectOwner();
    MarkResolutionEffectIdle();
    SetInternalScreenResolutionEffect(internalSession, realResolutionRect);
    sptr<ScreenSession> externalSession = GetScreenSession(ownerId);
    if (externalSession == nullptr) {
        // Owner invalid = never applied or already recovered, so no effect reset is owed (the
        // owner attribution in RecoveryResolutionEffectOnOwnerExit stays untouched). The current
        // mirror target still needs its cursor params reconciled to the region it legitimately
        // holds: the params are meant to describe the stored region, but nothing enforces the
        // pairing. Session creation writes full mode dims without a region, the mode-switch
        // property swap moves params alone, and the plain mirror switch writes only the region,
        // so a stale mirrorWidth has no other cleanup and would skew the multiinput cursor. The
        // region itself is never touched here — caller-set regions (MakeMirror rect variants)
        // and super-fold managed folded regions are not ours to wipe.
        sptr<ScreenSession> internalProbe = nullptr;
        GetInternalAndExternalSession(internalProbe, externalSession);
        GetMirrorExternalSession(externalSession);
        ReconcileMirrorCursorParams(externalSession);
    } else {
        uint32_t ownerBaseWidth = 0;
        uint32_t ownerBaseHeight = 0;
        GetEffectBaseResolution(externalSession, ownerBaseWidth, ownerBaseHeight);
        DMRect ownerRealRect = { 0, 0, ownerBaseWidth, ownerBaseHeight };
        TLOGNFI(WmsLogTag::DMS, "ownerRealRect %{public}d %{public}d %{public}d %{public}d",
            ownerRealRect.posX_, ownerRealRect.posY_, ownerRealRect.width_, ownerRealRect.height_);
        SetExternalScreenResolutionEffect(externalSession, ownerRealRect);
    }
    HandleCastVirtualScreenMirrorRegion();
    NotifyScreenModeChange();
    return true;
}

// LCOV_EXCL_STOP
void ScreenSessionManager::SetInternalScreenResolutionEffect(const sptr<ScreenSession>& internalSession, DMRect& targetRect)
{
    if (internalSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "internalSession null");
        return;
    }
    // Setting the display area of the internal screen
    auto oldProperty = internalSession->GetScreenProperty();
    auto newProperty = internalSession->GetPropertyByResolution(targetRect);
    newProperty.SetPropertyChangeReason(ScreenPropertyChangeReason::RESOLUTION_EFFECT_CHANGE);
    newProperty.SetSuperFoldStatusChangeEvent(SuperFoldStatusChangeEvents::RESOLUTION_EFFECT_CHANGE);
    internalSession->NotifyListenerPropertyChange(newProperty, ScreenPropertyChangeReason::RESOLUTION_EFFECT_CHANGE);
    oldProperty.SetInputOffset(newProperty.GetInputOffsetX(), newProperty.GetInputOffsetY());
    if (GetSuperFoldStatus() != SuperFoldStatus::KEYBOARD) {
        oldProperty.SetScreenAreaWidth(newProperty.GetScreenAreaWidth());
        oldProperty.SetScreenAreaHeight(newProperty.GetScreenAreaHeight());
        oldProperty.SetMirrorWidth(newProperty.GetMirrorWidth());
        oldProperty.SetMirrorHeight(newProperty.GetMirrorHeight());
    }
    internalSession->SetScreenProperty(oldProperty);
    // Black out invalid area
    auto clientProxy = GetClientProxy();
    if (clientProxy == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "clientProxy_ is null");
        return;
    }
    clientProxy->SetInternalClipToBounds(internalSession->GetScreenId(), IsResolutionEffectActive());
}

void ScreenSessionManager::SetExternalScreenResolutionEffect(const sptr<ScreenSession>& externalSession, DMRect& targetRect)
{
    if (externalSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "externalSession null");
        return;
    }
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice() && GetSuperFoldStatus() != SuperFoldStatus::EXPANDED) {
        TLOGNFE(WmsLogTag::DMS, "no need handle");
        return;
    }
    //all zero, means full screen mirror.
    DMRect mirrorRegion = targetRect;
    if (!IsResolutionEffectActive()) {
        mirrorRegion = {0, 0, 0, 0};
    }
    externalSession->SetMirrorScreenRegion(externalSession->GetScreenId(), mirrorRegion);
    externalSession->EnableMirrorScreenRegion();
    // Parameters required for multiinput cursor
    externalSession->UpdateMirrorWidth(mirrorRegion.width_);
    externalSession->UpdateMirrorHeight(mirrorRegion.height_);
    sptr<ScreenSession> phyScreenSession = GetPhysicalScreenSession(externalSession->GetRSScreenId());
    if (phyScreenSession) {
        phyScreenSession->UpdateMirrorWidth(mirrorRegion.width_);
        phyScreenSession->UpdateMirrorHeight(mirrorRegion.height_);
    }
}

bool ScreenSessionManager::HandleCastVirtualScreenMirrorRegion()
{
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE) {
        TLOGNFW(WmsLogTag::DMS, "not support");
        return false;
    }
    TLOGNFI(WmsLogTag::DMS, "SetVirtualScreenMirrorRegion");
    sptr<ScreenSession> internalSession = nullptr;
    sptr<ScreenSession> virtualSession = nullptr;
    GetCastVirtualMirrorSession(virtualSession);
    internalSession = GetInternalScreenSession();
    if (virtualSession == nullptr || internalSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "ScreenSession Null");
        return false;
    }
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice() && IsVertical(internalSession->GetRotation())) {
        TLOGNFI(WmsLogTag::DMS, "SuperFoldDisplayDevice Vertical");
        return false;
    }
    //all zero, means full screen mirror.
    DMRect mirrorRegion = DMRect::NONE();
    if (IsResolutionEffectActive()) {
        auto property = internalSession->GetScreenProperty();
        mirrorRegion = DMRect{property.GetInputOffsetX(), property.GetInputOffsetY(),
            property.GetScreenAreaWidth(), property.GetScreenAreaHeight()};
    }
    virtualSession->SetMirrorScreenRegion(virtualSession->GetScreenId(), mirrorRegion);
    virtualSession->EnableMirrorScreenRegion();
    return true;
}

void ScreenSessionManager::ReconcileMirrorCursorParams(const sptr<ScreenSession>& screenSession)
{
    if (screenSession == nullptr) {
        return;
    }
    // Align the multiinput cursor params with the mirror region the screen currently holds.
    // A mismatch is not an anomaly but the stale state being cleaned: creation-time mode dims,
    // the mode-switch property swap, and region-only plain mirror switches each write one side
    // without the other. Writers that keep the pairing (this machinery, SuperFoldStateManager's
    // fold-state refresh) make this idempotent. A NONE region means full-screen mirror ->
    // width/height 0.
    DMRect mirrorRegion = screenSession->GetMirrorScreenRegion().second;
    screenSession->UpdateMirrorWidth(mirrorRegion.width_);
    screenSession->UpdateMirrorHeight(mirrorRegion.height_);
    sptr<ScreenSession> phyScreenSession = GetPhysicalScreenSession(screenSession->GetRSScreenId());
    if (phyScreenSession != nullptr) {
        phyScreenSession->UpdateMirrorWidth(mirrorRegion.width_);
        phyScreenSession->UpdateMirrorHeight(mirrorRegion.height_);
    }
}

void ScreenSessionManager::GetCastVirtualMirrorSession(sptr<ScreenSession>& virtualSession)
{
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (auto sessionIt : screenSessionMap_) {
        auto screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr!");
            continue;
        }
        if (screenSession->GetMirrorScreenType() != MirrorScreenType::VIRTUAL_MIRROR) {
            continue;
        }
        // CAST-flagged screens are the cast-engine channel: identified by the flag alone
        // (their mirror state is validated by the callers). Wireless mirror channels that
        // create the virtual screen without any marking (e.g. PC-to-pad collaboration,
        // flag DEFAULT + type UNKNOWN) are identified by actually being an active mirror
        // target AND carrying a serial number. The serial is the per-screen key of the
        // effect toggle, so only cast-channel screens have one; local virtual screens
        // (screenshot / recording / HiCar / assistant views) never do, which keeps them
        // out of both the mirror-region handling on the plain mirror-switch path and the
        // effect's external-screen pick.
        if (screenSession->GetVirtualScreenFlag() == VirtualScreenFlag::CAST ||
            (IsActiveMirrorTarget(screenSession) && !screenSession->GetSerialNumber().empty())) {
            TLOGNFI(WmsLogTag::DMS, "virtual id: %{public}" PRIu64", flag:%{public}u",
                screenSession->GetScreenId(), static_cast<uint32_t>(screenSession->GetVirtualScreenFlag()));
            virtualSession = screenSession;
            return;
        }
    }
    TLOGNFI(WmsLogTag::DMS, "no virtual mirror screen");
}

bool ScreenSessionManager::IsActiveMirrorTarget(const sptr<ScreenSession>& screenSession)
{
    if (screenSession == nullptr) {
        return false;
    }
    // Mirror state is maintained on disjoint fields depending on how the screen got there:
    // - Group transitions (MakeMirror / MakeExpand via ChangeScreenGroup) keep the group's
    //   combination and membership authoritative, but the per-screen combination is not
    //   updated on every transition (stale SCREEN_MIRROR after MakeExpand).
    // - The multi-screen mode-change path (SetMultiScreenMode -> CreateMirrorSession /
    //   CreateExtendSession) switches the display node between MIRROR/EXPAND and keeps the
    //   per-screen combination fresh, but never touches group state.
    // - Physical external screens are switched to mirror by paths that never touch group
    //   state (PhysicalScreenMirrorSwitch / multi-screen mode change) and keep the
    //   per-screen combination fresh.
    // So for a virtual screen: member of a group -> the group decides; not in any group
    // -> the per-screen combination decides.
    if (screenSession->GetScreenProperty().GetScreenType() == ScreenType::VIRTUAL) {
        auto screenGroup = GetAbstractScreenGroup(screenSession->groupSmsId_);
        if (screenGroup != nullptr && screenGroup->HasChild(screenSession->GetScreenId())) {
            return screenGroup->GetScreenCombination() == ScreenCombination::SCREEN_MIRROR;
        }
        return screenSession->GetScreenCombination() == ScreenCombination::SCREEN_MIRROR;
    }
    return screenSession->GetScreenCombination() == ScreenCombination::SCREEN_MIRROR;
}

void ScreenSessionManager::GetMirrorExternalSession(sptr<ScreenSession>& externalSession)
{
    if (IsActiveMirrorTarget(externalSession)) {
        return;
    }
    sptr<ScreenSession> castVirtualSession = nullptr;
    GetCastVirtualMirrorSession(castVirtualSession);
    if (IsActiveMirrorTarget(castVirtualSession)) {
        externalSession = castVirtualSession;
    }
}

void ScreenSessionManager::RecoveryResolutionEffectOnOwnerExit(const std::vector<ScreenId>& screenIds)
{
    if (!IsResolutionEffectActive()) {
        return;
    }
    // The effect is keyed on a single external screen, so restore only when that screen is
    // among the exiting ones: a cast screen leaving while the effect belongs to a physical
    // mirror (or vice versa) must keep it. See IsResolutionEffectOwnedByAnyOf.
    if (!IsResolutionEffectOwnedByAnyOf(screenIds)) {
        TLOGNFI(WmsLogTag::DMS, "owner: %{public}" PRIu64 " not exiting, keep resolution effect",
            GetResolutionEffectOwner());
        return;
    }
    RecoveryResolutionEffect();
}
// LCOV_EXCL_START

DMError ScreenSessionManager::GetDensityInCurResolution(ScreenId screenId, float& virtualPixelRatio)
{
    DmsXcollie dmsXcollie("DMS:GetDensityInCurResolution", XCOLLIE_TIMEOUT_10S);
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "Get ScreenSession failed");
        return DMError::DM_ERROR_NULLPTR;
    }

    virtualPixelRatio = screenSession->GetScreenProperty().GetDensityInCurResolution();
    return DMError::DM_OK;
}

DMError ScreenSessionManager::GetScreenColorGamut(ScreenId screenId, ScreenColorGamut& colorGamut)
{
#ifdef WM_SCREEN_COLOR_GAMUT_ENABLE
    TLOGNFI(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64 "", screenId);
    if (screenId == SCREEN_ID_INVALID) {
        TLOGNFE(WmsLogTag::DMS, "screenId invalid");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    return screenSession->GetScreenColorGamut(colorGamut);
#else
    return DMError::DM_OK;
#endif
}

DMError ScreenSessionManager::SetScreenColorGamut(ScreenId screenId, int32_t colorGamutIdx)
{
#ifdef WM_SCREEN_COLOR_GAMUT_ENABLE
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }

    TLOGNFI(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64 ", colorGamutIdx %{public}d",
        screenId, colorGamutIdx);
    if (screenId == SCREEN_ID_INVALID) {
        TLOGNFE(WmsLogTag::DMS, "screenId invalid");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    return screenSession->SetScreenColorGamut(colorGamutIdx);
#else
    return DMError::DM_OK;
#endif
}

DMError ScreenSessionManager::GetScreenGamutMap(ScreenId screenId, ScreenGamutMap& gamutMap)
{
#ifdef WM_SCREEN_COLOR_GAMUT_ENABLE
    TLOGNFI(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64 "", screenId);
    if (screenId == SCREEN_ID_INVALID) {
        TLOGNFE(WmsLogTag::DMS, "screenId invalid");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    return screenSession->GetScreenGamutMap(gamutMap);
#else
    return DMError::DM_OK;
#endif
}

DMError ScreenSessionManager::SetScreenGamutMap(ScreenId screenId, ScreenGamutMap gamutMap)
{
#ifdef WM_SCREEN_COLOR_GAMUT_ENABLE
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }

    TLOGNFI(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64 ", ScreenGamutMap %{public}u",
        screenId, static_cast<uint32_t>(gamutMap));
    if (screenId == SCREEN_ID_INVALID) {
        TLOGNFE(WmsLogTag::DMS, "screenId invalid");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    return screenSession->SetScreenGamutMap(gamutMap);
#else
    return DMError::DM_OK;
#endif
}

DMError ScreenSessionManager::SetScreenColorTransform(ScreenId screenId)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }

    TLOGNFI(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64 "", screenId);
    if (screenId == SCREEN_ID_INVALID) {
        TLOGNFE(WmsLogTag::DMS, "screenId invalid");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    return screenSession->SetScreenColorTransform();
}

sptr<ScreenSession> ScreenSessionManager::GetPhysicalScreenSession(ScreenId screenId, ScreenId defScreenId,
    ScreenProperty property, sptr<IRemoteObject> connectToRenderToken)
{
    sptr<ScreenSession> screenSession = nullptr;
    ScreenSessionConfig config;
    if (g_isPcDevice) {
        config = {
            .screenId = screenId,
            .rsId = screenId,
            .defaultScreenId = defScreenId,
            .property = property,
            .renderSession = connectToRenderToken,
        };
        screenSession = new ScreenSession(config, ScreenSessionReason::CREATE_SESSION_FOR_REAL);
    } else {
        sptr<ScreenSession> defaultScreen = GetDefaultScreenSession();
        if (defaultScreen == nullptr || defaultScreen->GetDisplayNode() == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "default screen null");
            return screenSession;
        }
        NodeId nodeId = defaultScreen->GetDisplayNode()->GetId();
        TLOGNFI(WmsLogTag::DMS, "physical mirror screen nodeId: %{public}" PRIu64, nodeId);
        config = {
            .screenId = screenId,
            .rsId = screenId,
            .defaultScreenId = defScreenId,
            .mirrorNodeId = nodeId,
            .property = property,
            .renderSession = connectToRenderToken,
        };
        screenSession = new ScreenSession(config, ScreenSessionReason::CREATE_SESSION_FOR_MIRROR);
        screenSession->SetIsPhysicalMirrorSwitch(true);
#ifdef FOLD_ABILITY_ENABLE
        if (foldScreenController_ != nullptr && FoldScreenStateInternel::IsSecondaryDisplayFoldDevice()) {
            DMRect mainScreenRegion = {0, 0, 0, 0};
            foldScreenController_->SetMainScreenRegion(mainScreenRegion);
            screenSession->SetMirrorScreenRegion(screenId, mainScreenRegion);
            screenSession->SetIsEnableRegionRotation(true);
            screenSession->EnableMirrorScreenRegion();
        }
#endif
    }
    return screenSession;
}

sptr<ScreenSession> ScreenSessionManager::CreatePhysicalMirrorSessionInner(ScreenId screenId, ScreenId defScreenId,
    ScreenProperty property, sptr<IRemoteObject> connectToRenderToken)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    sptr<ScreenSession> screenSession = nullptr;
    if (system::GetBoolParameter("persist.edm.disallow_mirror", false)) {
        TLOGNFW(WmsLogTag::DMS, "mirror disabled by edm!");
        return screenSession;
    }
    screenSession = GetPhysicalScreenSession(screenId, defScreenId, property, connectToRenderToken);
    if (!screenSession) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is null");
        return nullptr;
    }
    if (HasInternalScreen() || CountRealPhysicalScreens() > 0) {
        MultiScreenManager::GetInstance().MultiScreenReportDataToRss(SCREEN_EXTEND, MULTI_SCREEN_ENTER_STR);
    }
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        TLOGNFI(WmsLogTag::DMS, "set ExtendConnect flag = true.");
        SetIsPhysicalExtendScreenConnected(true);
        extendScreenConnectStatus_.store(ExtendScreenConnectStatus::CONNECT);
        OnExtendScreenConnectStatusChange(screenId, ExtendScreenConnectStatus::CONNECT);
    }
    if (g_isPcDevice) {
        // pc is none, pad&&phone is mirror
        InitExtendScreenProperty(screenId, screenSession, property);
        screenSession->SetName(SCREEN_NAME_EXTEND);
        screenSession->SetIsExtend(true);
        screenSession->SetScreenCombination(ScreenCombination::SCREEN_EXTEND);
    } else {
        screenSession->SetIsExtend(true);
        screenSession->SetName(SCREEN_NAME_CAST);
        screenSession->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);
        screenSession->SetVirtualScreenFlag(VirtualScreenFlag::CAST);
    }
    GetAndMergeEdidInfo(screenSession);
    screenSession->SetMirrorScreenType(MirrorScreenType::PHYSICAL_MIRROR);
    screenSession->SetIsPcUse(g_isPcDevice ? true : false);
    screenSession->SetIsInternal(false);
    screenSession->SetIsRealScreen(true);
    screenSession->SetIsCurrentInUse(true);
    NotifyScreenChanged(screenSession->ConvertToScreenInfo(), ScreenChangeEvent::SCREEN_SWITCH_CHANGE);
    if (!g_isPcDevice) {
        hdmiScreenCount_ = hdmiScreenCount_ + 1;
        NotifyCaptureStatusChanged();
    }
    return screenSession;
#else
    return nullptr;
#endif
}

sptr<ScreenSession> ScreenSessionManager::GetScreenSessionInner(ScreenId screenId, ScreenProperty property,
    sptr<IRemoteObject> connectToRenderToken)
{
    ScreenId defScreenId = GetDefaultScreenId();
    TLOGNFW(WmsLogTag::DMS, "screenId:%{public}" PRIu64 "", screenId);
    if (IsDefaultMirrorMode(screenId) || !HasInternalScreen()) {
#ifdef WM_MULTI_SCREEN_ENABLE
        return CreatePhysicalMirrorSessionInner(screenId, defScreenId, property, connectToRenderToken);
#else
        return nullptr;
#endif
    }
    std::string screenName = GetScreenName(screenId);
    if (screenId == SCREEN_ID_MAIN) {
        screenName = "SubScreen";
    }
    ScreenId smsId = screenId;
    if (IsConcurrentUser()) {
        if (!screenIdManager_.ConvertToSmsScreenId(screenId, smsId)) {
            smsId = screenId;
        }
    }
    ScreenSessionConfig config = {
        .screenId = smsId,
        .rsId = screenId,
        .defaultScreenId = defScreenId,
        .name = screenName,
        .property = property,
        .renderSession = connectToRenderToken,
    };
    sptr<ScreenSession> screenSession = nullptr;
    screenSession = new ScreenSession(config, ScreenSessionReason::CREATE_SESSION_FOR_REAL);
    screenSession->SetIsExtend(false);
    screenSession->SetScreenCombination(ScreenCombination::SCREEN_MAIN);
    screenSession->SetIsInternal(true);
    screenSession->SetIsRealScreen(true);
    screenSession->SetIsCurrentInUse(true);
    screenSession->SetIsPcUse(g_isPcDevice ? true : false);
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        InitFakeScreenSession(screenSession, connectToRenderToken);
    }
    return screenSession;
}

void ScreenSessionManager::SetupScreenDensityProperties(const ScreenId& screenId, ScreenProperty& property,
                                                        const RRect& bounds)
{
    TLOGD(WmsLogTag::DMS, "Start to setup screen density properties");
    ScreenId phyScreenId = GetPhyScreenId(screenId);
    if (IsConcurrentUser()) {
        bool found = false;
        const std::vector<DisplayConfig>& displayConfigs = ScreenSceneConfig::GetDisplaysConfigs();
        for (const auto& it : displayConfigs) {
            if (it.physicalId == screenId && it.dpi) {
                float screenDpi = static_cast<float>(it.dpi) / BASELINE_DENSITY;
                TLOGNFI(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64 ", DensityDpi: %{public}d", screenId, it.dpi);
                property.SetScreenDensityProperties(screenDpi);
                found = true;
                break;
            }
        }
        if (!found) {
            TLOGNFI(WmsLogTag::DMS, "find no match dpi, use default densityDpi_ = %{public}f", densityDpi_);
            property.SetScreenDensityProperties(densityDpi_);
        }
    } else if (isDensityDpiLoad_) {
        if (phyScreenId == SCREEN_ID_MAIN) {
            TLOGNFI(WmsLogTag::DMS, "subDensityDpi_ = %{public}f", subDensityDpi_);
            property.SetScreenDensityProperties(subDensityDpi_);
        } else {
            TLOGNFI(WmsLogTag::DMS, "densityDpi_ = %{public}f, rogDpi_ = %{public}f", densityDpi_, rogDpi_);
            RogResolution rogSize = ScreenSceneConfig::GetRogResolution(property.GetPhyBounds().rect_.GetWidth(),
                                                                        property.GetPhyBounds().rect_.GetHeight());
            if (screenId == SCREEN_ID_DEFAULT && rogSize.isSupportRog) {
                float rogDpi = rogSize.dpi;
                defaultDpi = static_cast<uint32_t>(rogDpi);
                cachedSettingDpi_ = static_cast<uint32_t>(rogDpi);
                rogDpi_ = rogDpi / BASELINE_DENSITY;
                property.SetScreenDensityProperties(rogDpi_);
            } else {
                property.SetScreenDensityProperties(densityDpi_);
            }
        }
    } else {
        property.UpdateVirtualPixelRatio(bounds);
    }
}

void ScreenSessionManager::CreateScreenProperty(ScreenId screenId, ScreenProperty& property)
{
    int id = HiviewDFX::XCollie::GetInstance().SetTimer("CreateScreenPropertyCallRS", XCOLLIE_TIMEOUT_10S, nullptr,
        nullptr, HiviewDFX::XCOLLIE_FLAG_LOG);
    TLOGNFW(WmsLogTag::DMS, "Call rsInterface_ GetScreenActiveMode ScreenId: %{public}" PRIu64, screenId);
    ScreenId getScreenId = GetPhyScreenId(screenId);
    auto screenMode = rsInterface_.GetScreenActiveMode(getScreenId);
    TLOGNFW(WmsLogTag::DMS, "get screenWidth: %{public}d, screenHeight: %{public}d",
        static_cast<uint32_t>(screenMode.GetScreenWidth()), static_cast<uint32_t>(screenMode.GetScreenHeight()));
    auto screenBounds = GetScreenBounds(screenId, screenMode);
    auto screenRefreshRate = screenMode.GetScreenRefreshRate();
    TLOGNFW(WmsLogTag::DMS, "Call rsInterface_ GetScreenCapability ScreenId: %{public}" PRIu64, getScreenId);
    auto screenCapability = rsInterface_.GetScreenCapability(getScreenId);
    HiviewDFX::XCollie::GetInstance().CancelTimer(id);
    TLOGNFW(WmsLogTag::DMS, "Call RS interface end, create ScreenProperty begin");
    InitScreenProperty(screenId, screenMode, screenCapability, property);
    SetupScreenDensityProperties(screenId, property, screenBounds);
    property.SetRefreshRate(screenRefreshRate);
#ifdef FOLD_ABILITY_ENABLE
    if (foldScreenController_ != nullptr && screenId == 0
        && (g_screenRotationOffSet == ROTATION_90 || g_screenRotationOffSet == ROTATION_270)) {
        screenBounds = RRect({ 0, 0, screenMode.GetScreenHeight(), screenMode.GetScreenWidth() }, 0.0f, 0.0f);
        property.SetBounds(screenBounds);
    }
    sptr<FoldCreaseRegion> creaseRegion = GetCurrentFoldCreaseRegion();
    if (creaseRegion != nullptr) {
        std::vector<DMRect> creaseRects = creaseRegion->GetCreaseRects();
        if (creaseRects.size() > 0) {
            property.SetCreaseRect(creaseRects[0]);
        }
    }
#endif
    property.CalcDefaultDisplayOrientation();
    property.SetScreenShape(ScreenSettingHelper::GetScreenShape(screenId));
    DisplayGroupId groupId = DISPLAY_GROUP_ID_DEFAULT;
    ScreenId mainDisplayId = MAIN_SCREEN_ID_DEFAULT;
    if (IsConcurrentUser() && screenId != MAIN_SCREEN_ID_DEFAULT) {
        groupId = displayGroupNum_++;
        mainDisplayId = screenId;
        screenIdManager_.ConvertToSmsScreenId(screenId, mainDisplayId);
    }
    if (FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice() && screenId == SCREEN_ID_MAIN) {
        groupId = DISPLAY_GROUP_ID_SECONDARY;
        mainDisplayId = SCREEN_ID_MAIN;
    }
    if (property.GetDisplayGroupId() == DISPLAY_GROUP_ID_INVALID) {
        property.SetDisplayGroupId(groupId);
    }
    if (property.GetMainDisplayIdOfGroup() == SCREEN_ID_INVALID) {
        property.SetMainDisplayIdOfGroup(mainDisplayId);
    }
    InitDeviceRotationOffset(screenId, property);
}

void ScreenSessionManager::InitDeviceRotationOffset(ScreenId screenId, ScreenProperty& screenProperty)
{
    if (screenId == SCREEN_ID_MAIN) {
        screenProperty.SetDefaultDeviceRotationOffset(subDeviceRotationOffset_);
    } else if (screenId == SCREEN_ID_FULL) {
        screenProperty.SetDefaultDeviceRotationOffset(defaultDeviceRotationOffset_);
    }
}

const std::string ScreenSessionManager::GetScreenName(ScreenId screenId)
{
    if (!IsConcurrentUser()) {
        TLOGNFI(WmsLogTag::DMS, "Not a concurrent user, returning default screen name");
        return "UNKNOWN";
    }
    std::string screenName("UNKNOWN");
    const std::vector<DisplayConfig>& displayConfigs = ScreenSceneConfig::GetDisplaysConfigs();
    for (const auto& it : displayConfigs) {
        if (it.physicalId == screenId && !it.name.empty()) {
            screenName = it.name;
            TLOGNFI(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64 ", ScreenName: %{public}s", screenId,
                screenName.c_str());
            break;
        }
    }
    return screenName;
}

void ScreenSessionManager::SetRogParameter(uint32_t width, uint32_t height, float dpi, bool isSupportRog)
{
    system::SetParameter("persist.window.screen.width", std::to_string(width));
    system::SetParameter("persist.window.screen.height", std::to_string(height));
    system::SetParameter("persist.window.screen.dpi", std::to_string(static_cast<uint32_t>(dpi)));
    system::SetParameter("persist.window.screen.isSupportRog", std::to_string(isSupportRog));
}

void ScreenSessionManager::ValidateRogProperty(ScreenId screenId, const RRect& screenPhyBounds,
                                               ScreenProperty& property)
{
    RogResolution rogSize =
        ScreenSceneConfig::GetRogResolution(screenPhyBounds.rect_.width_, screenPhyBounds.rect_.height_);
    TLOGNFI(WmsLogTag::DMS, "ValidateRogProperty width = %{public}d, height = %{public}d, dpi = %{public}f",
            rogSize.width, rogSize.height, rogSize.dpi);
    if (isBoot_) {
        if (rogSize.isSupportRog) {
            if (rogSize.width > 0 && rogSize.height > 0 && rogSize.dpi > 0) {
                SetRogParameter(rogSize.width, rogSize.height, rogSize.dpi, rogSize.isSupportRog);
                property.SetRogScreenResolution(rogSize.width, rogSize.height);
                TLOGI(WmsLogTag::DMS, "success, save rog");
            } else {
                SetRogParameter(screenPhyBounds.rect_.width_, screenPhyBounds.rect_.height_, defaultDpi, 0);
                TLOGE(WmsLogTag::DMS, "fail, not support rog");
            }
        } else {
            SetRogParameter(screenPhyBounds.rect_.width_, screenPhyBounds.rect_.height_, defaultDpi, 0);
            TLOGE(WmsLogTag::DMS, "close by aps, not support rog");
        }
    } else {
        TLOGNFI(WmsLogTag::DMS, "SetRogScreenResolution while ExceptionReboot");
        SetRogToRs(screenId, rogSize);
    }
}

void ScreenSessionManager::InitScreenProperty(ScreenId screenId, RSScreenModeInfo& screenMode,
    RSScreenCapability& screenCapability, ScreenProperty& property)
{
    auto screenBounds = GetScreenBounds(screenId, screenMode);
    auto screenPhyBounds = GetPhyScreenBounds(screenId, screenMode);
    if (screenId == SCREEN_ID_DEFAULT) {
        ValidateRogProperty(screenId, screenPhyBounds, property);
    }
    property.SetRotation(0.0f);
    property.SetPhyWidth(screenCapability.GetPhyWidth());
    property.SetPhyHeight(screenCapability.GetPhyHeight());
    property.SetValidWidth(screenBounds.rect_.width_);
    property.SetValidHeight(screenBounds.rect_.height_);
    property.SetDpiPhyBounds(screenCapability.GetPhyWidth(), screenCapability.GetPhyHeight());
    property.SetPhyBounds(screenPhyBounds);
    property.SetBounds(screenBounds);
    property.SetAvailableArea({0, 0, screenMode.GetScreenWidth(), screenMode.GetScreenHeight()});
    property.SetPhysicalTouchBounds(GetCurrentConfigCorrection());
    property.SetCurrentOffScreenRendering(false);
    RogResolution rogSize =
        ScreenSceneConfig::GetRogResolution(screenPhyBounds.rect_.width_, screenPhyBounds.rect_.height_);
    if (screenId == SCREEN_ID_DEFAULT && rogSize.isSupportRog) {
        property.SetScreenRealWidth(property.GetPhyBounds().rect_.GetWidth());
        property.SetScreenRealHeight(property.GetPhyBounds().rect_.GetHeight());
        // Persist the soft resolution on the property: ValidateRogProperty only saves it at
        // first boot, so without this a DMS restart (session re-created while bounds are
        // restored from the persist parameters) leaves rog at 0 and the resolution effect
        // would wrongly fall back to the physical base.
        property.SetRogScreenResolution(rogSize.width, rogSize.height);
    } else {
        property.SetScreenRealWidth(property.GetBounds().rect_.GetWidth());
        property.SetScreenRealHeight(property.GetBounds().rect_.GetHeight());
    }
    property.SetScreenRealPPI();
    property.SetScreenRealDPI();
    property.SetScreenAreaOffsetX(property.GetPhyBounds().rect_.GetLeft());
    property.SetScreenAreaOffsetY(property.GetPhyBounds().rect_.GetTop());
    property.SetScreenAreaWidth(property.GetPhyBounds().rect_.GetWidth());
    property.SetScreenAreaHeight(property.GetPhyBounds().rect_.GetHeight());
}

RRect ScreenSessionManager::GetScreenBounds(ScreenId screenId, RSScreenModeInfo& screenMode)
{
    if (FoldScreenStateInternel::IsSecondaryDisplayFoldDevice() &&
        GetCoordinationFlag() && screenId == SCREEN_ID_MAIN) {
        if (screenParams_.size() < STATUS_PARAM_VALID_INDEX) {
            TLOGNFE(WmsLogTag::DMS, "invalid param num, use default");
            return RRect({ 0, 0, MAIN_STATUS_DEFAULT_WIDTH, SCREEN_DEFAULT_HEIGHT }, 0.0f, 0.0f);
        }
        return RRect({ 0, 0, screenParams_[MAIN_STATUS_WIDTH], screenParams_[MAIN_STATUS_HEIGHT] }, 0.0f, 0.0f);
    }
    RogResolution rogSize =
        ScreenSceneConfig::GetRogResolution(screenMode.GetScreenWidth(), screenMode.GetScreenHeight());
    if (screenId == SCREEN_ID_DEFAULT && rogSize.isSupportRog) {
        float rogDpi = rogSize.dpi;
        defaultDpi = static_cast<uint32_t>(rogDpi);
        cachedSettingDpi_ = static_cast<uint32_t>(rogDpi);
        rogDpi_ = rogDpi / BASELINE_DENSITY;
        TLOGNFI(WmsLogTag::DMS, "Set ROG ScreenBounds");
        return RRect({ 0, 0, rogSize.width, rogSize.height }, 0.0f, 0.0f);
    }
    return RRect({ 0, 0, screenMode.GetScreenWidth(), screenMode.GetScreenHeight() }, 0.0f, 0.0f);
}

RRect ScreenSessionManager::GetPhyScreenBounds(ScreenId screenId, RSScreenModeInfo& screenMode)
{
    if (FoldScreenStateInternel::IsSecondaryDisplayFoldDevice() && GetCoordinationFlag() &&
        screenId == SCREEN_ID_MAIN) {
        if (screenParams_.size() < STATUS_PARAM_VALID_INDEX) {
            TLOGNFE(WmsLogTag::DMS, "invalid param num, use default");
            return RRect({ 0, 0, MAIN_STATUS_DEFAULT_WIDTH, SCREEN_DEFAULT_HEIGHT }, 0.0f, 0.0f);
        }
        return RRect({ 0, 0, screenParams_[MAIN_STATUS_WIDTH], screenParams_[MAIN_STATUS_HEIGHT] }, 0.0f, 0.0f);
    }
    return RRect({ 0, 0, screenMode.GetScreenWidth(), screenMode.GetScreenHeight() }, 0.0f, 0.0f);
}

void ScreenSessionManager::GetInternalWidth()
{
    ScreenId screenId = GetInternalScreenId();
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screen session is null");
        return;
    }
    ScreenProperty screenProperty = screenSession->GetScreenProperty();
    uint32_t screenWidth = screenProperty.GetPhyBounds().rect_.GetWidth();
    uint32_t screenHeight = screenProperty.GetPhyBounds().rect_.GetHeight();
    g_internalWidth = (screenWidth > screenHeight) ? screenWidth : screenHeight;
    TLOGNFI(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64", g_internalWidth is:%{public}u",
        screenId, static_cast<uint32_t>(g_internalWidth));
    return;
}

void ScreenSessionManager::InitExtendScreenProperty(ScreenId screenId, sptr<ScreenSession> session,
    ScreenProperty property)
{
    if (!g_isPcDevice) {
        TLOGNFW(WmsLogTag::DMS, "not PC device");
        return;
    }
    bool isSupportOffScreenRendering = ScreenSceneConfig::IsSupportOffScreenRendering();
    if (!isSupportOffScreenRendering || !g_offScreenRenderValue) {
        TLOGNFW(WmsLogTag::DMS, "current is not OffScreenRendering");
        return;
    }
    GetInternalWidth();
    TLOGD(WmsLogTag::DMS, "g_internalWidth: %{public}u", static_cast<uint32_t>(g_internalWidth));
    float offScreenPPIThreshold = static_cast<float>(ScreenSceneConfig::GetOffScreenPPIThreshold());
    uint32_t screenWidth = property.GetBounds().rect_.GetWidth();
    uint32_t screenHeight = property.GetBounds().rect_.GetHeight();
    float screenPPI = property.GetScreenRealPPI();
    if (screenWidth == 0) {
        TLOGNFE(WmsLogTag::DMS, "screenWidth is zero");
        return;
    }
    if (screenWidth > FOUR_K_WIDTH) {
        float scale = static_cast<float>(FOUR_K_WIDTH) / screenWidth;
        uint32_t screenAdjustHeight = static_cast<uint32_t>(std::round(screenHeight * scale));
        auto screenBounds = RRect({ 0, 0, FOUR_K_WIDTH, screenAdjustHeight }, 0.0f, 0.0f);
        session->SetExtendProperty(screenBounds, true);
        session->SetAvailableArea({0, 0, FOUR_K_WIDTH, screenAdjustHeight});
        session->SetValidWidth(FOUR_K_WIDTH);
        session->SetValidHeight(screenAdjustHeight);
        TLOGD(WmsLogTag::DMS, "screenWidth > 4K, screenId:%{public}" PRIu64"", screenId);
    } else if (screenWidth < THREE_K_WIDTH && screenPPI < offScreenPPIThreshold) {
        float scale = static_cast<float>(g_internalWidth) / screenWidth;
        uint32_t screenAdjustHeight = static_cast<uint32_t>(std::round(screenHeight * scale));
        auto screenBounds = RRect({ 0, 0, g_internalWidth, screenAdjustHeight }, 0.0f, 0.0f);
        session->SetExtendProperty(screenBounds, true);
        session->SetAvailableArea({0, 0, g_internalWidth, screenAdjustHeight});
        session->SetValidWidth(g_internalWidth);
        session->SetValidHeight(screenAdjustHeight);
        TLOGD(WmsLogTag::DMS, "screenWidth < g_internalWidth, screenId:%{public}" PRIu64"", screenId);
    } else {
        TLOGNFW(WmsLogTag::DMS, "no need adjust, screenId:%{public}" PRIu64"", screenId);
        return;
    }
    std::ostringstream oss;
    oss << "screenId:" << screenId
        << ", screenWidth: " <<  session->GetScreenProperty().GetBounds().rect_.GetWidth()
        << ", screenHeight: " << session->GetScreenProperty().GetBounds().rect_.GetHeight()
        << ", propertyCurrentOffScreenRendering: " << session->GetScreenProperty().GetCurrentOffScreenRendering()
        << ", screenPPI: " << screenPPI;
    TLOGNFW(WmsLogTag::DMS, "%{public}s", oss.str().c_str());
}

void ScreenSessionManager::SetExtendedScreenFallbackPlan(ScreenId screenId)
{
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screen session is null");
        return;
    }
    if (screenSession->GetIsInternal()) {
        TLOGNFW(WmsLogTag::DMS, "screen is internal");
        SetInnerScreenFallbackPlan(screenSession);
        return;
    }
    ScreenProperty screenProperty = screenSession->GetScreenProperty();
    if (!screenProperty.GetCurrentOffScreenRendering()) {
        TLOGNFI(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64", propertyCurrentOffScreenRendering is false", screenId);
        return;
    }
    uint32_t screenAdjustWidth = 0;
    uint32_t screenAdjustHeight = 0;
    if (screenSession->GetScreenCombination() == ScreenCombination::SCREEN_MIRROR) {
        TLOGD(WmsLogTag::DMS, "Screen is mirror");
        screenAdjustWidth = screenProperty.GetScreenRealWidth();
        screenAdjustHeight = screenProperty.GetScreenRealHeight();
    } else {
        TLOGD(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64", setPhysicalScreenResolution", screenId);
        screenAdjustWidth = screenProperty.GetBounds().rect_.GetWidth();
        screenAdjustHeight = screenProperty.GetBounds().rect_.GetHeight();
    }
    ScreenId rsScreenId = SCREEN_ID_INVALID;
    if (!screenIdManager_.ConvertToRsScreenId(screenId, rsScreenId)) {
        TLOGNFE(WmsLogTag::DMS, "No corresponding rsId.");
        return;
    }
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "ssm:SetPhysicalScreenResolution(%" PRIu64")", screenId);
    int32_t res = rsInterface_.SetPhysicalScreenResolution(rsScreenId, screenAdjustWidth, screenAdjustHeight);
    if ((screenSession->GetScreenCombination() == ScreenCombination::SCREEN_EXTEND ||
        screenSession->GetScreenCombination() == ScreenCombination::SCREEN_MAIN) && !screenSession->GetIsInternal()) {
        screenSession->PropertyChange(screenSession->GetScreenProperty(), ScreenPropertyChangeReason::UNDEFINED);
        screenSession->SetFrameGravity(Rosen::Gravity::RESIZE);
    } else {
        screenSession->SetFrameGravity(Rosen::Gravity::TOP_LEFT);
    }
    if (res != StatusCode::SUCCESS) {
        TLOGNFE(WmsLogTag::DMS, "RS SetPhysicalScreenResolution failed.");
        screenEventTracker_.RecordEvent("SetPhysicalScreenResolution failed.");
    } else {
        TLOGNFI(WmsLogTag::DMS, "RS SetPhysicalScreenResolution success.");
        screenEventTracker_.RecordEvent("SetPhysicalScreenResolution success.");
    }
    TLOGNFI(WmsLogTag::DMS, "screenId:%{public}" PRIu64 ", screenAdjustWidth:%{public}u, screenAdjustHeight:%{public}u",
        screenId, screenAdjustWidth, screenAdjustHeight);
}

void ScreenSessionManager::SetInnerScreenFallbackPlan(sptr<ScreenSession> screenSession)
{
    ScreenProperty screenProperty = screenSession->GetScreenProperty();
    uint32_t screenAdjustWidth = screenProperty.GetScreenRealWidth();
    uint32_t screenAdjustHeight = screenProperty.GetScreenRealHeight();
    ScreenId screenId = screenSession->GetScreenId();
    ScreenId rsScreenId = SCREEN_ID_INVALID;
    if (!screenIdManager_.ConvertToRsScreenId(screenId, rsScreenId)) {
        TLOGNFE(WmsLogTag::DMS, "No corresponding rsId.");
        return;
    }
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "ssm:SetPhysicalScreenResolution(%" PRIu64")", screenId);
    int32_t res = rsInterface_.SetPhysicalScreenResolution(rsScreenId, screenAdjustWidth, screenAdjustHeight);
    if (res != StatusCode::SUCCESS) {
        TLOGNFE(WmsLogTag::DMS, "RS SetPhysicalScreenResolution failed.");
        screenEventTracker_.RecordEvent("SetPhysicalScreenResolution failed.");
    } else {
        TLOGNFI(WmsLogTag::DMS, "RS SetPhysicalScreenResolution success.");
        screenEventTracker_.RecordEvent("SetPhysicalScreenResolution success.");
    }
    TLOGNFI(WmsLogTag::DMS, "screenId:%{public}" PRIu64 ", screenAdjustWidth:%{public}u, screenAdjustHeight:%{public}u",
        screenId, screenAdjustWidth, screenAdjustHeight);
}

float ScreenSessionManager::CalDefaultExtendScreenDensity(ScreenProperty& property)
{
    float PPI = property.GetScreenRealPPI();
    if (PPI > EPSILON && EXTEND_SCREEN_DPI_BASELINE > EPSILON) {
        float defaultExtendScreenDPI = std::ceil(PPI * PHYSICAL_MASS);
        return defaultExtendScreenDPI / EXTEND_SCREEN_DPI_BASELINE;
    } else {
        return densityDpi_;
    }
}
 
float ScreenSessionManager::GetOptionalDpi(const float dpi) {
    if (dpi <= EXTEND_SCREEN_DPI_BASELINE + EPSILON) {
        return EXTEND_SCREEN_DPI_BASELINE;
    }
    if (extendScreenDpiOptions.empty()) {
        return dpi;
    }
    auto it = std::lower_bound(extendScreenDpiOptions.begin(), extendScreenDpiOptions.end(), dpi);
    if (it == extendScreenDpiOptions.end()) {
        return extendScreenDpiOptions.back();
    } else {
        float optionDpi_ = *it;
        if (optionDpi_ - dpi > EXTEND_SCREEN_DPI_INCREASE_STEP / 2) {
            optionDpi_ -= EXTEND_SCREEN_DPI_INCREASE_STEP;
        }
        return optionDpi_;
    }
}
 
void ScreenSessionManager::GetOrCalExtendScreenDefaultDensity(const sptr<ScreenSession> session,
    ScreenProperty& property, float& extendDensity)
{
    if (!SUPPORT_COMPATIBLE_MODE) {
        TLOGNFI(WmsLogTag::DMS, "Not Support.");
        return;
    }
    std::map<std::string, std::string> dpiMap = ScreenSettingHelper::GetDpiMode();
    std::string serialNumber = session->GetSerialNumber();
    auto it = dpiMap.find(serialNumber);
    if (it == dpiMap.end() || !WindowHelper::IsFloatingNumber(it->second)) {
        float density_ = CalDefaultExtendScreenDensity(property);
        float dpi = GetOptionalDpi(density_ * EXTEND_SCREEN_DPI_BASELINE);
        extendDefaultDensity_ = dpi / EXTEND_SCREEN_DPI_BASELINE;
        if (g_offScreenRenderValue) {
            return;
        }
        extendDensity = extendDefaultDensity_;
        g_extendScreenDpiCoef = EXTEND_SCREEN_DPI_DEFAULT_PARAMETER;
        TLOGNFW(WmsLogTag::DMS, "get setting dpi fail, use extend screen default dpi: "
        "%{public}f", extendDensity);
    } else {
        if (g_offScreenRenderValue) {
            return;
        }
        g_extendScreenDpiCoef = std::stof(it->second) / EXTEND_SCREEN_DPI_BASELINE;
        extendDensity = EXTEND_SCREEN_DPI_DEFAULT_PARAMETER;
        TLOGNFI(WmsLogTag::DMS, "get setting dpi: %{public}f", g_extendScreenDpiCoef);
    }
}

void ScreenSessionManager::InitExtendScreenDensity(sptr<ScreenSession> session, ScreenProperty property)
{
    if (session->GetScreenProperty().GetScreenType() != ScreenType::REAL || session->isInternal_
 	         || !HasInternalScreen()) {
        // 表示非拓展屏
        TLOGNFW(WmsLogTag::DMS, "Not expandable screen, no need to set dpi");
        return;
    }
    ScreenId mainScreenId = GetDefaultScreenId();
    sptr<ScreenSession> screenSession = GetScreenSession(mainScreenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    float extendDensity = screenSession->GetScreenProperty().GetDensity();
    GetOrCalExtendScreenDefaultDensity(session, property, extendDensity);
    float curResolution = screenSession->GetScreenProperty().GetDensityInCurResolution();
    float defaultDensity = screenSession->GetScreenProperty().GetDefaultDensity();
    TLOGNFW(WmsLogTag::DMS, "extendDensity = %{public}f", extendDensity);
    session->SetVirtualPixelRatio(extendDensity * g_extendScreenDpiCoef);
    session->SetDefaultDensity(defaultDensity * EXTEND_SCREEN_DPI_DEFAULT_PARAMETER);
    session->SetDensityInCurResolution(curResolution);
    ScreenId screenId = session->GetScreenId();
    property.SetVirtualPixelRatio(extendDensity * g_extendScreenDpiCoef);
    property.SetDefaultDensity(defaultDensity * EXTEND_SCREEN_DPI_DEFAULT_PARAMETER);
    property.SetDensityInCurResolution(curResolution);
    {
        std::lock_guard<std::recursive_mutex> lock_phy(phyScreenPropMapMutex_);
        phyScreenPropMap_[screenId] = property;
    }
    return;
}

sptr<ScreenSession> ScreenSessionManager::GetOrCreateScreenSession(ScreenId screenId,
    sptr<IRemoteObject> connectToRenderToken)
{
    TLOGNFW(WmsLogTag::DMS, "ENTER. ScreenId: %{public}" PRIu64 "", screenId);
    sptr<ScreenSession> screenSession = nullptr;
    if (!HasInternalScreen()) {
        screenSession = GetScreenSessionByRsId(screenId);
    } else {
        screenSession = GetScreenSession(screenId);
    }
    if (screenSession) {
        TLOGNFW(WmsLogTag::DMS, "screenSession Exist ScreenId: %{public}" PRIu64, screenId);
        return screenSession;
    }
    if (g_isPcDevice) {
        std::lock_guard<std::recursive_mutex> lock_phy(phyScreenPropMapMutex_);
        int count = 0;
        for (const auto& entry : phyScreenPropMap_) {
            if (entry.first != SCREEN_ID_MAIN && entry.first != SCREEN_ID_FULL &&
                entry.first != SCREEN_ID_PC_MAIN) {
                    count++;
            }
        }

        if (count > 1) {
            // pc is none, pad&&phone is mirror
            TLOGNFW(WmsLogTag::DMS, "only support one external screen");
            return nullptr;
        }
    }
    ScreenId smsScreenId = GenerateSmsScreenId(screenId);
    TLOGNFI(WmsLogTag::DMS, "get the mapping between rsScreenId: %{public}" PRIu64 " and smsScreenId: %{public}" PRIu64,
        screenId, smsScreenId);
    ScreenProperty property;
    CreateScreenProperty(screenId, property);
    TLOGNFW(WmsLogTag::DMS, "call create screen property end");
    screenEventTracker_.RecordEvent("CreateScreenProperty by rsInterface success.");
    {
        std::lock_guard<std::recursive_mutex> lock_phy(phyScreenPropMapMutex_);
        phyScreenPropMap_[screenId] = property;
    }

    if (HandleFoldScreenSessionCreate(screenId) == false) {
        return nullptr;
    }

    sptr<ScreenSession> session = GetScreenSessionInner(screenId, property, connectToRenderToken);
    if (session == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "get screen session fail ScreenId: %{public}" PRIu64, screenId);
        return session;
    }
    session->RegisterScreenChangeListener(this);
    InitExtendScreenDensity(session, property);
    InitAbstractScreenModesInfo(session);
    session->groupSmsId_ = 1;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMap_[smsScreenId] = session;
    }
    if (g_isPcDevice || IS_SUPPORT_PC_MODE) {
        SetMultiScreenFrameControl();
    }
    screenEventTracker_.RecordEvent("create screen session success.");
    RogResolution rogSize = ScreenSceneConfig::GetRogResolution(property.GetPhyBounds().rect_.GetWidth(),
                                                                property.GetPhyBounds().rect_.GetHeight());
    if (screenId == SCREEN_ID_DEFAULT && rogSize.isSupportRog) {
        float rogScaleRatio = rogDpi_ / densityDpi_;
        TLOGNFI(WmsLogTag::DMS, "rogDpi_: %{public}f, densityDpi_: %{public}f, rogScaleRatio: %{public}f", rogDpi_, densityDpi_, rogScaleRatio);
        session->SetVprScaleRatio(rogScaleRatio);
        ScreenSceneConfig::UpdateCutoutBoundRect(static_cast<uint64_t>(screenId), rogScaleRatio);
        SetRogToRs(screenId, rogSize);
    }
    SetHdrFormats(GetPhyScreenId(screenId), session);
    SetColorSpaces(GetPhyScreenId(screenId), session);
    SetSupportedRefreshRate(session);
    if (session->GetFakeScreenSession() != nullptr) {
        std::vector<uint32_t> supportedRefreshRateFake = session->GetSupportedRefreshRate();
        sptr<ScreenSession> screenSessionFake = session->GetFakeScreenSession();
        screenSessionFake->SetSupportedRefreshRate(std::move(supportedRefreshRateFake));
    }
    RegisterRefreshRateChangeListener();
    session->SetPhyScreenId(screenId);
    TLOGNFW(WmsLogTag::DMS, "CreateScreenSession success. ScreenId: %{public}" PRIu64 "", screenId);
    return session;
}

bool ScreenSessionManager::HandleFoldScreenSessionCreate(ScreenId screenId)
{
#ifdef FOLD_ABILITY_ENABLE
    if (foldScreenController_ != nullptr) {
        // sensor may earlier than screen connect, when physical screen property changed, update
        foldScreenController_->UpdateForPhyScreenPropertyChange();
        /* folder screen outer screenId is 5 */
        if (screenId == SCREEN_ID_MAIN) {
            SetPostureAndHallSensorEnabled();
            if (FoldScreenStateInternel::IsSingleDisplayPocketFoldDevice() ||
                (FoldScreenStateInternel::IsDualDisplayFoldDevice() && ScreenSceneConfig::IsSupportTentMode()) ||
                FoldScreenStateInternel::IsSingleDisplaySuperFoldDevice()
                || FoldScreenStateInternel::IsSingleDisplayFoldDevice()) {
                ScreenSensorConnector::SubscribeTentSensor();
            }
            isFoldScreenOuterScreenReady_ = true;
            if (!FoldScreenStateInternel::IsDualDisplayFoldDevice() && isCoordinationFlag_ == false) {
                return false;
            }
        }
    }
#endif
    return true;
}

void ScreenSessionManager::OnGetHdrFormats(ScreenId screenId, const sptr<ScreenSession>& session,
    const std::vector<ScreenHDRFormat>& rsHdrFormats)
{
    if (rsHdrFormats.empty()) {
        return;
    }
    if (session == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "session is nullptr!");
        return;
    }

    std::vector<uint32_t> hdrFormats(rsHdrFormats.size());
    std::transform(rsHdrFormats.begin(), rsHdrFormats.end(), hdrFormats.begin(), [](ScreenHDRFormat val) {
        return static_cast<uint32_t>(val);
    });
    session->AddHdrFormats(hdrFormats);
    sptr<ScreenSession> fakeScreenSession = session->GetFakeScreenSession();
    if (fakeScreenSession != nullptr) {
        std::vector<uint32_t> hdrFormatsFake = session->GetHdrFormats();
        fakeScreenSession->AddHdrFormats(std::move(hdrFormatsFake));
    }
}

void ScreenSessionManager::SetHdrFormats(ScreenId screenId, sptr<ScreenSession>& session)
{
    TLOGNFI(WmsLogTag::DMS, "SetHdrFormats %{public}" PRIu64, screenId);
    std::vector<ScreenHDRFormat> rsHdrFormat;
    auto hdrFormatsCallback = DmUtils::wrap_callback([this, session](ScreenId screenId,
        const std::vector<ScreenHDRFormat>& rsHdrFormats) {
            OnGetHdrFormats(screenId, session, rsHdrFormats);
        });
    auto status = rsInterface_.GetScreenSupportedHDRFormats(screenId, rsHdrFormat, hdrFormatsCallback);
    if (static_cast<StatusCode>(status) != StatusCode::SUCCESS) {
        TLOGNFE(WmsLogTag::DMS, "get hdr format failed! status code: %{public}d", status);
    } else {
        std::vector<uint32_t> hdrFormat(rsHdrFormat.size());
        std::transform(rsHdrFormat.begin(), rsHdrFormat.end(), hdrFormat.begin(), [](int val) {
            return static_cast<uint32_t>(val);
        });
        session->SetHdrFormats(std::move(hdrFormat));
    }
}

void ScreenSessionManager::SetColorSpaces(ScreenId screenId, sptr<ScreenSession>& session)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "spaces permission denied!");
        return;
    }

    TLOGNFI(WmsLogTag::DMS, "SetColorSpaces %{public}" PRIu64, screenId);
    std::vector<GraphicCM_ColorSpaceType> rsColorSpace;
    auto status = rsInterface_.GetScreenSupportedColorSpaces(screenId, rsColorSpace);
    if (static_cast<StatusCode>(status) != StatusCode::SUCCESS) {
        TLOGNFE(WmsLogTag::DMS, "get color space failed! status code: %{public}d", status);
    } else {
        std::vector<uint32_t> colorSpace(rsColorSpace.size());
        std::transform(rsColorSpace.begin(), rsColorSpace.end(), colorSpace.begin(), [](int val) {
            return static_cast<uint32_t>(val);
        });
        session->SetColorSpaces(std::move(colorSpace));
    }
}

DMError ScreenSessionManager::GetBrightnessInfo(DisplayId displayId, ScreenBrightnessInfo& brightnessInfo)
{
    if (!IsDisplayAccessAllowed(displayId)) {
        TLOGNFE(WmsLogTag::DMS, "current user does not support access displayId: %{public}" PRIu64, displayId);
        return DMError::DM_ERROR_ILLEGAL_PARAM;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(displayId);
    if (displayId == DISPLAY_ID_FAKE) {
        if (GetSuperFoldStatus() == SuperFoldStatus::EXPANDED) {
            TLOGNFE(WmsLogTag::DMS, "GetScreenSession failed");
            return DMError::DM_ERROR_ILLEGAL_PARAM;
        }
        std::vector<DisplayId> displayIds = GetAllDisplayIds();
        auto iter = std::find(displayIds.begin(), displayIds.end(), DISPLAY_ID_FAKE);
        if (iter == displayIds.end()) {
            TLOGNFE(WmsLogTag::DMS, "GetScreenSession failed");
            return DMError::DM_ERROR_ILLEGAL_PARAM;
        }
        screenSession = GetScreenSession(SCREEN_ID_FULL);
    }
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "GetScreenSession failed");
        return DMError::DM_ERROR_ILLEGAL_PARAM;
    }
    TLOGD(WmsLogTag::DMS, "displayId:%{public}" PRIu64", rsId:%{public}" PRIu64"", displayId, screenSession->rsId_);
    BrightnessInfo rsBrightnessInfo;
    auto rsUIContext = screenSession->GetRSUIContext();
    if (rsUIContext == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "rsUIContext is nullptr");
        return DMError::DM_ERROR_ILLEGAL_PARAM;;
    }
    auto rsRenderInterface = rsUIContext->GetRSRenderInterface();
    if (rsRenderInterface == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "rsRenderInterface is nullptr");
        return DMError::DM_ERROR_ILLEGAL_PARAM;;
    }
    auto status = rsRenderInterface->GetBrightnessInfo(screenSession->GetPhyScreenId(), rsBrightnessInfo);
    if (static_cast<StatusCode>(status) != StatusCode::SUCCESS) {
        TLOGNFE(WmsLogTag::DMS, "get screen brightness info failed! status code:%{public}d", status);
        return DMError::DM_ERROR_ILLEGAL_PARAM;
    }
    TLOGNFI(WmsLogTag::DMS, "RS brightnessInfo currentHeadroom:%{public}f maxHeadroom:%{public}f sdrNits:%{public}f "
          "brightnessPosition: %{public}.4f", rsBrightnessInfo.currentHeadroom, rsBrightnessInfo.maxHeadroom,
          rsBrightnessInfo.sdrNits, rsBrightnessInfo.brightnessPosition);
    brightnessInfo.currentHeadroom = rsBrightnessInfo.currentHeadroom;
    brightnessInfo.maxHeadroom = rsBrightnessInfo.maxHeadroom;
    brightnessInfo.sdrNits = rsBrightnessInfo.sdrNits;
    brightnessInfo.brightnessPosition = rsBrightnessInfo.brightnessPosition;
    return DMError::DM_OK;
}

DMError ScreenSessionManager::GetSupportsInput(DisplayId displayId, bool& supportsInput)
{
    TLOGNFI(WmsLogTag::DMS, "start");
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(displayId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "GetScreenSession failed");
        return DMError::DM_ERROR_ILLEGAL_PARAM;
    }
    supportsInput = screenSession->GetSupportsInput();
    return DMError::DM_OK;
}

DMError ScreenSessionManager::SetSupportsInput(DisplayId displayId, bool supportsInput)
{
    TLOGNFI(WmsLogTag::DMS, "start");
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(displayId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "GetScreenSession failed");
        return DMError::DM_ERROR_ILLEGAL_PARAM;
    }
    screenSession->SetSupportsInput(supportsInput);
    return DMError::DM_OK;
}

DMError ScreenSessionManager::RSIOPluginRenderParamUpdate(DisplayId displayId, const std::vector<uint8_t>& params)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    TLOGNFI(WmsLogTag::DMS, "displayId: %{public}" PRIu64 ", params size %{public}zu",
        displayId, params.size());
    if (displayId == DISPLAY_ID_INVALID) {
        TLOGNFE(WmsLogTag::DMS, "displayId invalid");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    if (params.empty() || params.size() > MAX_RENDER_PARAM_SIZE) {
        TLOGNFE(WmsLogTag::DMS, "params invalid, size %{public}zu", params.size());
        return DMError::DM_ERROR_INVALID_PARAM;
    }
 
    ScreenId rsId = SCREEN_ID_INVALID;
    if (!ConvertScreenIdToRsScreenId(displayId, rsId)) {
        TLOGNFE(WmsLogTag::DMS, "Get rs ScreenId failed");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    int32_t ret = rsInterface_.SetPostProcessingShader(rsId, params);
    if (ret != 0) {
        TLOGE(WmsLogTag::DMS, "Set post processing shader failed! rsId %{public}" PRIu64 ", ret %{public}d",
            rsId, ret);
        return DMError::DM_ERROR_RENDER_SERVICE_FAILED;
    }
    return DMError::DM_OK;
}

DMError ScreenSessionManager::SetSkipColorSpaceConversion(DisplayId displayId, bool isSkipColorSpaceConversion)
{
    TLOGNFI(WmsLogTag::DMS, "displayId: %{public}" PRIu64", isSkipColorSpaceConversion: %{public}d",
        displayId, isSkipColorSpaceConversion);
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    // convert displayId to screenId
    sptr<ScreenSession> screenSession = GetScreenSession(displayId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "GetScreenSession failed");
        return DMError::DM_ERROR_ILLEGAL_PARAM;
    }
    ScreenId screenId = screenSession->GetScreenId();
    ScreenId rsScreenId = SCREEN_ID_INVALID;
    if (!screenIdManager_.ConvertToRsScreenId(screenId, rsScreenId)) {
        TLOGNFE(WmsLogTag::DMS, "convert to rsScreenId failed, screenId: %{public}" PRIu64, screenId);
        return DMError::DM_ERROR_ILLEGAL_PARAM;
    }
    rsInterface_.SetSkipColorSpaceConversion(rsScreenId, isSkipColorSpaceConversion);
    return DMError::DM_OK;
}

DMError ScreenSessionManager::GetBundleName(DisplayId displayId, std::string& bundleName)
{
    TLOGNFI(WmsLogTag::DMS, "start");
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(displayId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "GetScreenSession failed");
        return DMError::DM_ERROR_ILLEGAL_PARAM;
    }
    bundleName = screenSession->GetBundleName();
    return DMError::DM_OK;
}

static std::vector<int> GetDeviceRadiusFormConfig(float dpi)
{
    std::vector<int> result;
    std::string token;
    std::string radiusStr(REAL_DEVICE_RADIUS);
    std::vector<std::string> radius = FoldScreenStateInternel::StringSplit(radiusStr, ',');
    for (const auto& item : radius) {
        float value = 0.0f;
        if (!StringUtil::ConvertStringToFloat(item, value)) {
            TLOGNW(WmsLogTag::DMS, "Invalid radius value: %{public}s", item.c_str());
            break;
        }
        if (value > 0) {
            int radiusPx = static_cast<int>(std::ceil(dpi * value)); //convert radius vp to px
            TLOGNFI(WmsLogTag::DMS, "radiusPx=%{public}d, value=%{public}f", radiusPx, value);
            result.push_back(radiusPx);
        } else {
            break;
        }
    }
    return result;
}

DMError ScreenSessionManager::GetRoundedCorner(DisplayId displayId, int& radius)
{
    TLOGD(WmsLogTag::DMS, "start");
    sptr<ScreenSession> screenSession = GetScreenSession(displayId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "GetScreenSession failed");
        return DMError::DM_ERROR_DEVICE_NOT_SUPPORT;
    }
    auto deviceRadius = GetDeviceRadiusFormConfig(screenSession->GetVirtualPixelRatio());
    if (deviceRadius.empty()) {
        return DMError::DM_OK;
    }
    if (screenSession->GetPhyScreenId() == 0) {
        radius = deviceRadius[0];
    } else if (screenSession->GetPhyScreenId() == 5 && deviceRadius.size() > 1) {
        radius = deviceRadius[1];
    }
    HookRadius(displayId, radius);
    return DMError::DM_OK;
}

void ScreenSessionManager::HookRadius(DisplayId displayId, int& radius)
{
    if (!IsHook()) {
        return;
    }
    sptr<DisplayInfo> displayInfo = GetDisplayInfoById(displayId);
    if (!displayInfo) {
        TLOGE(WmsLogTag::DMS, "displayInfo invaild");
        return;
    }
    uint32_t hookWidth = displayInfo->GetWidth();
    uint32_t hookHeight = displayInfo->GetHeight();
    if (hookWidth == 0 || hookHeight == 0) {
        TLOGE(WmsLogTag::DMS, "is zero");
        return;
    }
    float scalex = static_cast<float>(displayInfo->GetActualWidth()) / hookWidth;
    float scaley = static_cast<float>(displayInfo->GetActualHeight()) / hookHeight;
    float scalexy = (scalex + scaley) / 2;
    radius = static_cast<int>(radius / scalexy);
    TLOGNFI(WmsLogTag::DMS, "radius: %{public}d", radius);
}

void ScreenSessionManager::SetSupportedRefreshRate(sptr<ScreenSession>& session)
{
    ScreenId rsScreenId = screenIdManager_.ConvertToRsScreenId(GetPhyScreenId(session->screenId_));
    if (g_isPcDevice && !HasInternalScreen() && rsScreenId == SCREEN_ID_INVALID) {
        TLOGNFW(WmsLogTag::DMS, "convert to rsScreenId failed, fallback to rsId: %{public}" PRIu64,
            session->rsId_);
        rsScreenId = session->rsId_;
    }
    std::vector<RSScreenModeInfo> allModes = rsInterface_.GetScreenSupportedModes(rsScreenId);
    if (allModes.size() == 0) {
        TLOGNFE(WmsLogTag::DMS, "allModes is empty, screenId=%{public}" PRIu64"", session->rsId_);
        return;
    }
    std::set<uint32_t> uniqueRefreshRates;
    for (const RSScreenModeInfo& rsScreenModeInfo : allModes) {
        uniqueRefreshRates.insert(rsScreenModeInfo.GetScreenRefreshRate());
    }
    std::vector<uint32_t> supportedRefreshRate(uniqueRefreshRates.begin(), uniqueRefreshRates.end());
    session->SetSupportedRefreshRate(std::move(supportedRefreshRate));
}

ScreenId ScreenSessionManager::GetDefaultScreenId()
{
    if (HasInternalScreen()) {
        if (defaultScreenId_ == INVALID_SCREEN_ID) {
            defaultScreenId_ = rsInterface_.GetDefaultScreenId();
            std::ostringstream oss;
            oss << "Default screen id : " << defaultScreenId_;
            TLOGNFI(WmsLogTag::DMS, "%{public}s", oss.str().c_str());
            screenEventTracker_.RecordEvent(oss.str());
        }
    } else {
        ScreenId smsScreenId = SCREEN_ID_INVALID;
        screenIdManager_.ConvertToSmsScreenId(rsInterface_.GetMainScreenId(), smsScreenId);
        defaultScreenId_ = smsScreenId;
    }
    TLOGD(WmsLogTag::DMS, "defaultScreenId_ = %{public}" PRIu64, defaultScreenId_);
    return defaultScreenId_;
}

bool ScreenSessionManager::WakeUpBegin(PowerStateChangeReason reason)
{
    // 该接口当前只有Power调用
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "[UL_POWER]ssm:WakeUpBegin(%u)", reason);
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return false;
    }
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER]reason: %{public}u", reason);
    if (reason == PowerStateChangeReason::STATE_CHANGE_REASON_START_DREAM) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]wakeup cannot start dream");
        return false;
    }
    if (!CanWakeUpDevice()) {
        return false;
    }
    if (reason == PowerStateChangeReason::STATE_CHANGE_REASON_END_DREAM) {
        NotifyDisplayPowerEvent(DisplayPowerEvent::DISPLAY_END_DREAM, EventStatus::BEGIN, reason);
        return BlockScreenWaitPictureFrameByCV(false);
    }
    ScreenPowerEvent event = ScreenPowerEvent::WAKEUP_BEGIN;
    if (IsPreBright(reason)) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]ap aod cannot pre bright");
        event = ScreenPowerEvent::WAKEUP_BEGIN_PRE_BRIGHT;
    }
    ScreenPowerInfoType type = reason;
    if (ScreenStateMachine::GetInstance().GetTransitionState() == ScreenTransitionState::SCREEN_INIT) {
        return DoWakeUpBegin(reason);
    }
    if (reason == PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_SUCCESS ||
        reason == PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_FAIL_SCREEN_OFF) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]WakeUpBegin reason: %{public}u", reason);
        return ScreenStateMachine::GetInstance().HandlePowerStateChange(ScreenPowerEvent::WAKEUP_BEGIN_ADVANCED, type);
    }
    return ScreenStateMachine::GetInstance().HandlePowerStateChange(event, type);
}

bool ScreenSessionManager::IsPreBright(PowerStateChangeReason reason)
{
    return reason == PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT ||
        reason == PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_FAIL_SCREEN_OFF;
}

bool ScreenSessionManager::CanWakeUpDevice()
{
    if (FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
        auto displayMode = GetFoldDisplayMode();
        if (displayMode == FoldDisplayMode::MAIN &&
            CountRealPhysicalScreensNotInternal() > 0) {
            TLOGNFI(WmsLogTag::DMS, "[UL_POWER]has not internal physical screen, return");
            return false;
        }
    }
    return true;
}

bool ScreenSessionManager::DoWakeUpBegin(PowerStateChangeReason reason)
{
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER]reason: %{public}u", reason);
    currentWakeUpReason_ = reason;
    // 多屏协作灭屏不通知锁屏
    if (reason == PowerStateChangeReason::STATE_CHANGE_REASON_COLLABORATION) {
        isMultiScreenCollaboration_ = true;
        return true;
    }
    lastWakeUpReason_ = reason;
    bool ret = NotifyDisplayPowerEvent(DisplayPowerEvent::WAKE_UP, EventStatus::BEGIN, reason);
    // On PC, a hot-plug event can empty screenSessionMap_ right before WakeUpBegin fires,
    // which makes NotifyDisplayPowerEvent fail. Remember the dropped state so OneScreenConnect
    // can replay the power event after the physical screen takes over SCREEN_ID_DEFAULT.
    wakeupPowerEventDropped_.store(!ret);
    if (!ret) {
        TLOGNFE(WmsLogTag::DMS, "[UL_POWER]wake-up power event dropped, will replay on next OneScreenConnect");
    }
    return ret;
}

bool ScreenSessionManager::WakeUpEnd()
{
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "[UL_POWER]ssm:WakeUpEnd");
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return false;
    }
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER]WakeUpEnd enter");
    // 多屏协作灭屏不通知锁屏
    if (isMultiScreenCollaboration_) {
        isMultiScreenCollaboration_ = false;
        return true;
    }
    return NotifyDisplayPowerEvent(DisplayPowerEvent::WAKE_UP, EventStatus::END,
        PowerStateChangeReason::STATE_CHANGE_REASON_INIT);
}

DMError ScreenSessionManager::SetScreenSwitchState(ScreenClosedState screenClosedState, bool isScreenOn)
{
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "[UL_POWER]ssm:SetScreenSwitchState(%u, %d)",
        screenClosedState, isScreenOn);
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_INVALID_PERMISSION;
    }
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER]screenClosedState: %{public}u, isScreenOn: %{public}d",
        static_cast<uint32_t>(screenClosedState), isScreenOn);
#ifdef FOLD_ABILITY_ENABLE
    if (FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
        return SuperFoldPolicy::GetInstance().SetScreenSwitchState(screenClosedState, isScreenOn);
    }
#endif
    return DMError::DM_ERROR_DEVICE_NOT_SUPPORT;
}

bool ScreenSessionManager::SuspendBegin(PowerStateChangeReason reason)
{
    // only power use
    powerStateChangeReason_ = reason;
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "[UL_POWER]ssm:SuspendBegin(%u)", reason);
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return false;
    }
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER]Reason: %{public}u", static_cast<uint32_t>(reason));
    if (reason == PowerStateChangeReason::STATE_CHANGE_REASON_END_DREAM) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]suspend cannot end dream");
        return false;
    }
    ScreenPowerEvent event = ScreenPowerEvent::SUSPEND_BEGIN;
    if (IsPreBright(reason)) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]ap aod cannot pre bright off");
        event = ScreenPowerEvent::SUSPEND_BEGIN_PRE_BRIGHT;
    }
    if (reason == PowerStateChangeReason::STATE_CHANGE_REASON_START_DREAM) {
        NotifyDisplayPowerEvent(DisplayPowerEvent::DISPLAY_START_DREAM, EventStatus::BEGIN, reason);
        return BlockScreenWaitPictureFrameByCV(true);
    }
    ScreenPowerInfoType type = reason;
    if (ScreenStateMachine::GetInstance().GetTransitionState() == ScreenTransitionState::SCREEN_INIT) {
        return DoSuspendBegin(reason);
    }
    return ScreenStateMachine::GetInstance().HandlePowerStateChange(event, type);
}

bool ScreenSessionManager::DoSuspendBegin(PowerStateChangeReason reason)
{
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER]Reason: %{public}u", static_cast<uint32_t>(reason));
    gotScreenlockFingerprint_ = false;
    lastWakeUpReason_ = PowerStateChangeReason::STATE_CHANGE_REASON_INIT;
    if (reason == PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_FAIL_SCREEN_OFF) {
        lastWakeUpReason_ = PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_FAIL_SCREEN_OFF;
    }
    // 多屏协作灭屏不通知锁屏
    gotScreenOffNotify_  = false;

    sessionDisplayPowerController_->isSuspendBegin_ = true;
    sessionDisplayPowerController_->SuspendBegin(reason);
    if (reason == PowerStateChangeReason::STATE_CHANGE_REASON_COLLABORATION) {
        isMultiScreenCollaboration_ = true;
        return true;
    }
    bool res = NotifyDisplayPowerEvent(DisplayPowerEvent::SLEEP, EventStatus::BEGIN, reason);
    if (!g_isPcDevice && reason != PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT &&
        reason != PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_SUCCESS &&
        reason != PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_FAIL_SCREEN_ON &&
        reason != PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_FAIL_SCREEN_OFF &&
        reason != PowerStateChangeReason::STATE_CHANGE_REASON_COLLABORATION) {
        sessionDisplayPowerController_->canCancelSuspendNotify_ = true;
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]can Cancel SuspendNotify: %{public}d",
            sessionDisplayPowerController_->canCancelSuspendNotify_);
    }
    return res;
}

bool ScreenSessionManager::IsSystemSleep()
{
    return powerStateChangeReason_ == PowerStateChangeReason::STATE_CHANGE_REASON_SYSTEM ||
        powerStateChangeReason_ == PowerStateChangeReason::STATE_CHANGE_REASON_HARD_KEY;
}

bool ScreenSessionManager::SuspendEnd()
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return false;
    }
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER] enter");
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "[UL_POWER]ssm:SuspendEnd");
    // 多屏协作灭屏不通知锁屏
    if (isMultiScreenCollaboration_) {
        isMultiScreenCollaboration_ = false;
        return true;
    }
    return NotifyDisplayPowerEvent(DisplayPowerEvent::SLEEP, EventStatus::END,
        PowerStateChangeReason::STATE_CHANGE_REASON_INIT);
}

ScreenId ScreenSessionManager::GetInternalScreenId()
{
    ScreenId screenId = SCREEN_ID_INVALID;
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (auto sessionIt : screenSessionMap_) {
        auto screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr!");
            continue;
        }
        if (screenSession->GetScreenProperty().GetScreenType() == ScreenType::REAL && screenSession->isInternal_) {
            TLOGNFI(WmsLogTag::DMS, "found screenId = %{public}" PRIu64, sessionIt.first);
            screenId = sessionIt.first;
            break;
        }
    }
    return screenId;
}

sptr<ScreenSession> ScreenSessionManager::GetInternalScreenSession()
{
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (auto sessionIt : screenSessionMap_) {
        sptr<ScreenSession> screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr!");
            continue;
        }
        if (screenSession->GetScreenProperty().GetScreenType() == ScreenType::REAL && screenSession->isInternal_) {
            TLOGNFI(WmsLogTag::DMS, "found screenSession, Id = %{public}" PRIu64, sessionIt.first);
            return screenSession;
        }
    }
    return nullptr;
}

sptr<ScreenSession> ScreenSessionManager::GetLastMainScreenSession(ScreenId rsScreenId)
{
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (auto sessionIt : screenSessionMap_) {
        sptr<ScreenSession> screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr!");
            continue;
        }
        if (screenSession->GetScreenProperty().GetScreenType() == ScreenType::REAL &&
            screenSession->GetRSScreenId() != rsScreenId) {
            TLOGNFI(WmsLogTag::DMS, "found last one screenSession, Id = %{public}" PRIu64,
                screenSession->GetRSScreenId());
            return screenSession;
        }
    }
    return nullptr;
}

void ScreenSessionManager::GetInternalAndExternalSession(sptr<ScreenSession>& internalSession,
    sptr<ScreenSession>& externalSession)
{
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (auto sessionIt : screenSessionMap_) {
        auto screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr!");
            continue;
        }
        if (!screenSession->GetIsCurrentInUse()) {
            TLOGNFE(WmsLogTag::DMS, "screenSession not in use!");
            continue;
        }
        if (screenSession->GetScreenProperty().GetScreenType() != ScreenType::REAL) {
            continue;
        }
        if (screenSession->isInternal_) {
            TLOGNFI(WmsLogTag::DMS, "internal screenId = %{public}" PRIu64, sessionIt.first);
            // First-wins, same tie-break as GetInternalScreenSession: the default/full display
            // is always assigned the smallest screen id, so on dual-internal devices (super-
            // fold dual display, where the sub screen is REAL+internal too) the full screen
            // every internal-screen consumer keys on (mirror region, cast, resolution effect)
            // wins. The old last-wins resolved the sub screen instead.
            internalSession = internalSession == nullptr ? screenSession : internalSession;
        } else {
            TLOGNFI(WmsLogTag::DMS, "external screenId = %{public}" PRIu64, sessionIt.first);
            externalSession = screenSession;
        }
    }
}

sptr<ScreenSession> ScreenSessionManager::GetExternalSession()
{
    std::map<ScreenId, sptr<ScreenSession>> screenSessionMap;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMap = screenSessionMap_;
    }
    for (const auto& sessionIt : screenSessionMap) {
        auto screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr!");
            continue;
        }
        if (!screenSession->GetIsCurrentInUse()) {
            TLOGNFE(WmsLogTag::DMS, "screenSession not in use!");
            continue;
        }
        if (screenSession->GetScreenProperty().GetScreenType() != ScreenType::REAL ||
            screenSession->isInternal_) {
            continue;
        }
        TLOGNFI(WmsLogTag::DMS, "external screenId = %{public}" PRIu64, sessionIt.first);
        return screenSession;
    }
    return nullptr;
}

bool ScreenSessionManager::SetScreenPowerById(ScreenId screenId, ScreenPowerState state,
    PowerStateChangeReason reason)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return false;
    }
    TLOGNFI(WmsLogTag::DMS, "screen id:%{public}" PRIu64 ", state:%{public}u, reason:%{public}u",
        screenId, state, static_cast<uint32_t>(reason));

    bool isPowerSet = false;
    if (g_isPcDevice) {
        isPowerSet = SetScreenPowerByIdForPC(screenId, state);
    } else {
        isPowerSet = SetScreenPowerByIdDefault(screenId, state);
    }
    return isPowerSet;
}

bool ScreenSessionManager::SetScreenPowerByIdForPC(ScreenId screenId, ScreenPowerState state)
{
    std::lock_guard<std::mutex> lock(screenPowerMutex_);
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        return SetScreenPowerByIdDefault(screenId, state);
    }
    switch (state) {
        case ScreenPowerState::POWER_ON: {
            TLOGNFI(WmsLogTag::DMS, "[UL_POWER]Set ScreenPowerStatus: POWER_STATUS_ON");
#ifdef WM_MULTI_SCREEN_ENABLE
            if (GetIsOuterOnlyMode() && !GetIsOuterOnlyModeBeforePowerOff()) {
                MultiScreenModeChange(screenId, screenId, "on");
            }
#endif
            break;
        }
        case ScreenPowerState::POWER_OFF: {
            TLOGNFI(WmsLogTag::DMS, "[UL_POWER]Set ScreenPowerStatus: POWER_STATUS_OFF");
#ifdef WM_MULTI_SCREEN_ENABLE
            if (!GetIsOuterOnlyMode() && !GetIsOuterOnlyModeBeforePowerOff()) {
                MultiScreenModeChange(screenId, screenId, "off");
                SetIsOuterOnlyModeBeforePowerOff(false);
            }
#endif
            break;
        }
        default: {
            TLOGNFW(WmsLogTag::DMS, "[UL_POWER]SetScreenPowerById state not support");
            return false;
        }
    }
    return true;
}

bool ScreenSessionManager::SetScreenPowerByIdDefault(ScreenId screenId, ScreenPowerState state)
{
    ScreenPowerStatus status;
    switch (state) {
        case ScreenPowerState::POWER_ON: {
            status = ScreenPowerStatus::POWER_STATUS_ON;
            TLOGNFI(WmsLogTag::DMS, "[UL_POWER]Set ScreenPowerStatus: POWER_STATUS_ON");
            break;
        }
        case ScreenPowerState::POWER_OFF: {
            status = ScreenPowerStatus::POWER_STATUS_OFF;
            TLOGNFI(WmsLogTag::DMS, "[UL_POWER]Set ScreenPowerStatus: POWER_STATUS_OFF");
            break;
        }
        default: {
            TLOGNFW(WmsLogTag::DMS, "[UL_POWER]SetScreenPowerById state not support");
            return false;
        }
    }

    if(DealMultiScreenOff(screenId, status)) {
        return true;
    }

    CallRsSetScreenPowerStatusSync(screenId, status);
    return true;
}

// when there are multiple physical screens and one screen is turned off individually, the state machine should be switched to Screen_On.
bool ScreenSessionManager::DealMultiScreenOff(ScreenId screenId, ScreenPowerStatus status)
{
    if (!g_isPcDevice || status != ScreenPowerStatus::POWER_STATUS_OFF) {
        return false;
    }
    bool hasOtherScreenPowerOn = false;
    auto screenIds = GetAllScreenIds();
    for (auto sid : screenIds) {
        if (sid == screenId) {
            continue;
        }
        auto session = GetScreenSession(sid);
        if (session && session->GetScreenProperty().GetScreenType() == ScreenType::REAL) {
            if (DMS::ScreenPowerMgr::GetInstance().IsScreenPowerOn(sid)) {
                hasOtherScreenPowerOn = true;
                break;
            }
        }
    }
    if (hasOtherScreenPowerOn) {
        PowerStateChangeReason reason = PowerStateChangeReason::STATE_CHANGE_REASON_FOR_ONE_SCREEN_OFF;
        CallRsSetScreenPowerStatusSync(screenId, status, reason);
        return true;
    }
    return false;
}

bool ScreenSessionManager::IsPreBrightAuthFail(void)
{
    return lastWakeUpReason_ == PowerStateChangeReason::
        STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_FAIL_SCREEN_OFF;
}

bool ScreenSessionManager::BlockSetDisplayState(void)
{
    return prePowerStateChangeReason_ == PowerStateChangeReason::POWER_BUTTON;
}

bool ScreenSessionManager::SetDisplayState(DisplayState state)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return false;
    }
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER]state: %{public}d", state);
    DmsXcollie dmsXcollie("DMS:SetScreenOffDelayTime", XCOLLIE_TIMEOUT_30S);
    if (!sessionDisplayPowerController_) {
        TLOGNFE(WmsLogTag::DMS, "[UL_POWER]sessionDisplayPowerController_ is null");
        return false;
    }
    if (state == DisplayState::ON && !CanWakeUpDevice()) {
        return false;
    }
    if (ScreenStateMachine::GetInstance().GetTransitionState() == ScreenTransitionState::SCREEN_INIT) {
        return DoSetDisplayState(state);
    } else {
        ScreenPowerInfoType type = state;
        // mark has received aod notification during power callback.
        aodNotifyFlag_ = AodStatus::UNKNOWN;
        ScreenPowerEvent screenPowerEvent = ScreenPowerEvent::SET_DISPLAY_STATE;
        auto iter = POWER_STATE_CHANGE_MAP.find(state);
        if (iter != POWER_STATE_CHANGE_MAP.end()) {
            screenPowerEvent = iter->second;
        }
        bool ret = ScreenStateMachine::GetInstance().HandlePowerStateChange(screenPowerEvent, type);
        ScreenPowerStatus status = ScreenStateMachine::GetInstance().GetCurrentPowerStatus();
        if (status == ScreenPowerStatus::POWER_STATUS_SUSPEND) {
            ScreenStateMachine::GetInstance().HandlePowerStateChange(ScreenPowerEvent::DMS_POWER_CB_END, type);
            if (aodNotifyFlag_ == AodStatus::SUCCESS) {
                ret = ScreenStateMachine::GetInstance().HandlePowerStateChange(ScreenPowerEvent::AOD_ENTER_SUCCESS, type);
            } else if (aodNotifyFlag_ == AodStatus::FAILURE) {
                ret = ScreenStateMachine::GetInstance().HandlePowerStateChange(ScreenPowerEvent::AOD_ENTER_FAIL, type);
            }
        }
        return ret;
    }
}

bool ScreenSessionManager::DoSetDisplayState(DisplayState state)
{
    if (!sessionDisplayPowerController_) {
        TLOGNFE(WmsLogTag::DMS, "[UL_POWER]sessionDisplayPowerController_ is null");
        return false;
    }
    auto screenIds = GetAllScreenIds();
    if (screenIds.empty()) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]no screen info");
        return sessionDisplayPowerController_->SetDisplayState(state);
    }

    UpdateDisplayState(screenIds, state);
    bool ret = sessionDisplayPowerController_->SetDisplayState(state);
    if (!ret && state == DisplayState::OFF) {
        state = lastDisplayState_;
        UpdateDisplayState(screenIds, state);
    }
    lastDisplayState_ = state;
    return ret;
}

void ScreenSessionManager::UpdateDisplayState(std::vector<ScreenId> screenIds, DisplayState state)
{
    for (auto screenId : screenIds) {
        sptr<ScreenSession> screenSession = GetScreenSession(screenId);
        if (screenSession == nullptr) {
            TLOGNFW(WmsLogTag::DMS, "[UL_POWER]screenId: %{public}" PRIu64, screenId);
            continue;
        }
        screenSession->UpdateDisplayState(state);
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]displayState: %{public}u",
            screenSession->GetScreenProperty().GetDisplayState());
    }
}

void ScreenSessionManager::BlockScreenOnByCV(void)
{
    if (keyguardDrawnDone_ == false) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]screenOnCV_ set");
        needScreenOnWhenKeyguardNotify_ = true;
        std::unique_lock<std::mutex> lock(screenOnMutex_);
        if (DmUtils::safe_wait_for(screenOnCV_, lock, std::chrono::milliseconds(screenOnDelay_)) == std::cv_status::timeout) {
            TLOGNFI(WmsLogTag::DMS, "[UL_POWER]wait ScreenOnCV_ timeout");
        }
    }
}

void ScreenSessionManager::BlockScreenOffByCV(void)
{
    if (gotScreenOffNotify_ == false) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]delay:%{public}d", screenOffDelay_);
        needScreenOffNotify_ = true;
        std::unique_lock<std::mutex> lock(screenOffMutex_);
        if (DmUtils::safe_wait_for(screenOffCV_, lock, std::chrono::milliseconds(screenOffDelay_)) == std::cv_status::timeout) {
            isScreenLockSuspend_ = false;
            needScreenOffNotify_ = false;
            TLOGNFI(WmsLogTag::DMS, "[UL_POWER]wait ScreenOffCV_ timeout, isScreenLockSuspend_ is false");
        }
    }
}

bool ScreenSessionManager::TryToCancelScreenOff()
{
    std::lock_guard<std::mutex> notifyLock(sessionDisplayPowerController_->notifyMutex_);
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "Permission denied!");
        return false;
    }
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER]about to cancel suspend, can:%{public}d, got:%{public}d, need:%{public}d",
        sessionDisplayPowerController_->canCancelSuspendNotify_, gotScreenOffNotify_, needScreenOffNotify_);
    if (sessionDisplayPowerController_->canCancelSuspendNotify_) {
        sessionDisplayPowerController_->needCancelNotify_ = true;
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]notify cancel screenoff");
        ScreenSessionManager::GetInstance().NotifyDisplayPowerEvent(DisplayPowerEvent::DISPLAY_OFF_CANCELED,
            EventStatus::BEGIN, PowerStateChangeReason::STATE_CHANGE_REASON_INIT);
        return true;
    }
    if (gotScreenOffNotify_ == false && needScreenOffNotify_ == true) {
        std::unique_lock <std::mutex> lock(screenOffMutex_);
        sessionDisplayPowerController_->canceledSuspend_ = true;
        screenOffCV_.notify_all();
        needScreenOffNotify_ = false;
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]cancel wait and notify cancel screenoff");
        ScreenSessionManager::GetInstance().NotifyDisplayPowerEvent(DisplayPowerEvent::DISPLAY_OFF_CANCELED,
            EventStatus::BEGIN, PowerStateChangeReason::STATE_CHANGE_REASON_INIT);
        return true;
    }
    TLOGNFW(WmsLogTag::DMS, "[UL_POWER]failed to cancel suspend");
    return false;
}

void ScreenSessionManager::ForceSkipScreenOffAnimation()
{
    std::lock_guard<std::mutex> notifyLock(sessionDisplayPowerController_->notifyMutex_);
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER]about to skip animation, can:%{public}d, got:%{public}d, need:%{public}d",
        sessionDisplayPowerController_->canCancelSuspendNotify_, gotScreenOffNotify_, needScreenOffNotify_);
    if (sessionDisplayPowerController_->canCancelSuspendNotify_) {
        sessionDisplayPowerController_->skipScreenOffBlock_ = true;
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]skip screenoff animation");
        return;
    }
    if (gotScreenOffNotify_ == false && needScreenOffNotify_ == true) {
        std::unique_lock <std::mutex> lock(screenOffMutex_);
        screenOffCV_.notify_all();
        needScreenOffNotify_ = false;
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]skip wait");
        return;
    }
}

bool ScreenSessionManager::SetScreenBrightness(const DmsScreenBrightnessData& brightnessData)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "set screen brightness permission denied!");
        return false;
    }
    RsScreenBrightnessData data{brightnessData.screenId, brightnessData.level, brightnessData.brightnessPosition};
    TLOGD(WmsLogTag::DMS, "screenId: %{public}" PRIu64", level: %{public}u, brightnessPosition: %{public}f",
        data.screenId, data.level, data.brightnessPosition);
    RSInterfaces::GetInstance().SetScreenBacklight(data);
    return true;
}

uint32_t ScreenSessionManager::GetScreenBrightness(uint64_t screenId)
{
    uint32_t level = static_cast<uint32_t>(RSInterfaces::GetInstance().GetScreenBacklight(screenId));
    TLOGI_LIMITN_MIN(WmsLogTag::DMS, THREE_TIMES, "screenId: %{public}" PRIu64", level: %{public}u", screenId, level);
    return level;
}

int32_t ScreenSessionManager::SetScreenOffDelayTime(int32_t delay)
{
    DmsXcollie dmsXcollie("DMS:SetScreenOffDelayTime", XCOLLIE_TIMEOUT_10S);
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "set screen off delay time permission denied!");
        return 0;
    }

    if (delay > SCREEN_OFF_MIN_DELAY_TIME && delay < CV_WAIT_SCREENOFF_MS) {
        screenOffDelay_ = CV_WAIT_SCREENOFF_MS;
    } else if (delay > CV_WAIT_SCREENOFF_MS_MAX) {
        screenOffDelay_ = CV_WAIT_SCREENOFF_MS_MAX;
    } else {
        screenOffDelay_ = delay;
    }
    TLOGNFI(WmsLogTag::DMS, "delay:%{public}d, screenOffDelay_:%{public}d",
        delay, screenOffDelay_);
    return screenOffDelay_;
}

int32_t ScreenSessionManager::SetScreenOnDelayTime(int32_t delay)
{
    DmsXcollie dmsXcollie("DMS:SetScreenOnDelayTime", XCOLLIE_TIMEOUT_10S);
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "set screen off delay time permission denied!");
        return 0;
    }

    if (delay > CV_WAIT_SCREENON_MS) {
        screenOnDelay_ = CV_WAIT_SCREENON_MS;
    } else {
        screenOnDelay_ = delay;
    }
    TLOGNFI(WmsLogTag::DMS, "screenOnDelay_:%{public}d", screenOnDelay_);
    return screenOnDelay_;
}

void ScreenSessionManager::SetCameraStatus(int32_t cameraStatus, int32_t cameraPosition)
{
#ifdef WM_CAM_MODE_ABILITY_ENABLE
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "set camera status permission denied!");
        return;
    }
    if ((cameraStatus_ == cameraStatus) && (cameraPosition_ == cameraPosition)) {
        return;  // no need to update
    }
    cameraStatus_ = cameraStatus;
    cameraPosition_ = cameraPosition;
    TLOGNFI(WmsLogTag::DMS, "SetCameraStatus, cameraStatus:%{public}d, cameraPosition:%{public}d",
        cameraStatus, cameraPosition);
#endif
}

bool ScreenSessionManager::IsScreenLockSuspend(void)
{
    return isScreenLockSuspend_;
}

void ScreenSessionManager::NotifyDisplayStateChange(DisplayId defaultDisplayId, sptr<DisplayInfo> displayInfo,
    const std::map<DisplayId, sptr<DisplayInfo>>& displayInfoMap, DisplayStateChangeType type)
{
    auto clientProxy = GetClientProxy();
    if (clientProxy) {
        clientProxy->OnDisplayStateChanged(defaultDisplayId, displayInfo, displayInfoMap, type);
    }
}

void ScreenSessionManager::NotifyScreenshot(DisplayId displayId)
{
    auto clientProxy = GetClientProxy();
    if (clientProxy) {
        clientProxy->OnScreenshot(displayId);
    }
}

bool ScreenSessionManager::SetSpecifiedScreenPower(ScreenId screenId, ScreenPowerState state,
    PowerStateChangeReason reason)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return false;
    }
    TLOGNFI(WmsLogTag::DMS, "screen id:%{public}" PRIu64 ", state:%{public}u",
        screenId, state);

    ScreenPowerStatus status;
    switch (state) {
        case ScreenPowerState::POWER_ON: {
            status = ScreenPowerStatus::POWER_STATUS_ON;
            break;
        }
        case ScreenPowerState::POWER_OFF: {
            status = ScreenPowerStatus::POWER_STATUS_OFF;
            break;
        }
        default: {
            TLOGNFW(WmsLogTag::DMS, "[UL_POWER]SetScreenPowerStatus state not support");
            return false;
        }
    }

    CallRsSetScreenPowerStatusSync(screenId, status);
    if (reason == PowerStateChangeReason::STATE_CHANGE_REASON_COLLABORATION) {
        return true;
    }
    return NotifyDisplayPowerEvent(state == ScreenPowerState::POWER_ON ? DisplayPowerEvent::DISPLAY_ON :
        DisplayPowerEvent::DISPLAY_OFF, EventStatus::END, reason);
}

void ScreenSessionManager::SetLockDisplayModeWhenShutDown(PowerStateChangeReason reason, bool isLock)
{
#ifdef FOLD_ABILITY_ENABLE
    if (reason == PowerStateChangeReason::STATE_CHANGE_REASON_SHUT_DOWN &&
        FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
        SuperFoldPolicy::GetInstance().LockDisplayMode(isLock);
    }
#endif
    if (foldScreenController_ != nullptr && reason == PowerStateChangeReason::STATE_CHANGE_REASON_SHUT_DOWN) {
        TLOGNFI(WmsLogTag::DMS, "lock display mode when shut down");
        foldScreenController_->SetIsClearingBootAnimation(isLock);
    }
}

bool ScreenSessionManager::DoSetScreenPowerForAll(ScreenPowerState state, PowerStateChangeReason reason, bool isApAod)
{
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER]state: %{public}u, reason: %{public}u",
        static_cast<uint32_t>(state), static_cast<uint32_t>(reason));
    ScreenPowerStatus status;
    SetLockDisplayModeWhenShutDown(reason, true);
    if (!GetPowerStatus(state, reason, status)) {
        return false;
    }
    if (g_isPcDevice && reason == PowerStateChangeReason::POWER_BUTTON && state == ScreenPowerState::POWER_OFF) {
        isDeviceShutDown_ = true;
    } else {
        isDeviceShutDown_ = false;
    }
    gotScreenOffNotify_  = false;
    keyguardDrawnDone_ = false;
    TLOGD(WmsLogTag::DMS, "keyguardDrawnDone_ is false");
    prePowerStateChangeReason_ = reason;
    return SetScreenPower(status, reason, isApAod);
}

bool ScreenSessionManager::SetScreenPowerForAll(ScreenPowerState state, PowerStateChangeReason reason)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return false;
    }
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER]state: %{public}u, reason: %{public}u",
        static_cast<uint32_t>(state), static_cast<uint32_t>(reason));
    ScreenTransitionState screenTransitionState = ScreenStateMachine::GetInstance().GetTransitionState();
    if (screenTransitionState == ScreenTransitionState::WAIT_SCREEN_ADVANCED_ON_READY){
        ScreenPowerInfoType type = std::make_tuple(state,reason, false);
        if (reason == PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_SUCCESS ||
        reason == PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_FAIL_SCREEN_ON){
            return ScreenStateMachine::GetInstance().HandlePowerStateChange(
                ScreenPowerEvent::SET_SCREEN_POWER_FOR_ALL_POWER_ON, type);
        } else if (reason == PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_FAIL_SCREEN_OFF){
            return ScreenStateMachine::GetInstance().HandlePowerStateChange(
                ScreenPowerEvent::SET_SCREEN_POWER_FOR_ALL_POWER_OFF, type);
        }
    }
    return DoSetScreenPowerForAll(state, reason);
}

bool ScreenSessionManager::GetPowerStatus(ScreenPowerState state, PowerStateChangeReason reason,
    ScreenPowerStatus& status)
{
    switch (state) {
        case ScreenPowerState::POWER_ON: {
            if (reason == PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT) {
                // 预亮屏
                status = ScreenPowerStatus::POWER_STATUS_ON_ADVANCED;
                TLOGNFI(WmsLogTag::DMS, "[UL_POWER]POWER_STATUS_ON_ADVANCED");
            } else {
                status = ScreenPowerStatus::POWER_STATUS_ON;
                TLOGNFI(WmsLogTag::DMS, "[UL_POWER]POWER_STATUS_ON");
            }
            break;
        }
        case ScreenPowerState::POWER_OFF: {
            if (reason == PowerStateChangeReason::STATE_CHANGE_REASON_PRE_BRIGHT_AUTH_FAIL_SCREEN_OFF) {
                // 预亮屏时指纹认证失败
                status = ScreenPowerStatus::POWER_STATUS_OFF_ADVANCED;
                TLOGNFI(WmsLogTag::DMS, "[UL_POWER]POWER_STATUS_OFF_ADVANCED");
            } else {
                status = ScreenPowerStatus::POWER_STATUS_OFF;
                TLOGNFI(WmsLogTag::DMS, "[UL_POWER]POWER_STATUS_OFF");
            }
            rsInterface_.MarkPowerOffNeedProcessOneFrame();
            break;
        }
        case ScreenPowerState::POWER_SUSPEND: {
            status = ScreenPowerStatus::POWER_STATUS_SUSPEND;
            TLOGNFI(WmsLogTag::DMS, "[UL_POWER] POWER_SUSPEND");
            rsInterface_.MarkPowerOffNeedProcessOneFrame();
            break;
        }
        case ScreenPowerState::POWER_DOZE: {
            status = ScreenPowerStatus::POWER_STATUS_DOZE;
            TLOGNFI(WmsLogTag::DMS, "[UL_POWER]Set ScreenPowerStatus: POWER_STATUS_DOZE");
            break;
        }
        case ScreenPowerState::POWER_DOZE_SUSPEND: {
            status = ScreenPowerStatus::POWER_STATUS_DOZE_SUSPEND;
            TLOGNFI(WmsLogTag::DMS, "[UL_POWER]Set ScreenPowerStatus: POWER_STATUS_DOZE_SUSPEND");
            break;
        }
        default: {
            TLOGNFW(WmsLogTag::DMS, "[UL_POWER]not support");
            return false;
        }
    }
    return true;
}

void ScreenSessionManager::ExitCoordination(const std::string& reason)
{
#ifdef FOLD_ABILITY_ENABLE
    if (foldScreenController_ != nullptr) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER] reason:%{public}s", reason.c_str());
        foldScreenController_->ExitCoordination();
    }
    if (FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
        SuperFoldPolicy::GetInstance().ExitCoordination();
    }
#endif
}

void ScreenSessionManager::TryToRecoverFoldDisplayMode(ScreenPowerStatus status)
{
#ifdef FOLD_ABILITY_ENABLE
    if (foldScreenController_ == nullptr) {
        TLOGNFW(WmsLogTag::DMS, "foldScreenController_ is null");
        return;
    }
    isRecoveringDisplayMode_ = true;
    if (status == ScreenPowerStatus::POWER_STATUS_OFF || status == ScreenPowerStatus::POWER_STATUS_OFF_ADVANCED ||
        status == ScreenPowerStatus::POWER_STATUS_OFF_FAKE || status == ScreenPowerStatus::POWER_STATUS_SUSPEND ||
        status == ScreenPowerStatus::POWER_STATUS_DOZE || status == ScreenPowerStatus::POWER_STATUS_DOZE_SUSPEND) {
        foldScreenController_->RecoverDisplayMode();
    }
    isRecoveringDisplayMode_ = false;
#endif
}

bool ScreenSessionManager::IsInRecoveryProcess() {
    return isRecoveringDisplayMode_;
}

bool ScreenSessionManager::SetScreenPower(ScreenPowerStatus status, PowerStateChangeReason reason, bool isApAod)
{
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER] enter status:%{public}u, reason:%{public}u", status, reason);
    auto screenIds = GetAllScreenIds();
    if (screenIds.empty()) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER] screenIds empty");
        return false;
    }

    bool isOffScreen = status == ScreenPowerStatus::POWER_STATUS_OFF ||
        status == ScreenPowerStatus::POWER_STATUS_SUSPEND ||
        status == ScreenPowerStatus::POWER_STATUS_DOZE || status == ScreenPowerStatus::POWER_STATUS_DOZE_SUSPEND;
    if (isOffScreen) {
        ExitCoordination("Press PowerKey");
    }
    DisplayPowerEvent notifyEvent = DisplayPowerEvent::DISPLAY_OFF;
    auto iter = SCREEN_STATUS_POWER_EVENT_MAP.find(status);
    if (iter != SCREEN_STATUS_POWER_EVENT_MAP.end()) {
        notifyEvent = iter->second;
    }
    if (isOffScreen && gotScreenlockFingerprint_ == true &&
        prePowerStateChangeReason_ != PowerStateChangeReason::STATE_CHANGE_REASON_SHUT_DOWN) {
        gotScreenlockFingerprint_ = false;
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER] screenlockFingerprint or shutdown");
        ScreenStateMachine::GetInstance().ToTransition(ScreenTransitionState::SCREEN_ON, true);
        return NotifyDisplayPowerEvent(notifyEvent, EventStatus::END, reason);
    }
#ifdef FOLD_ABILITY_ENABLE
    if (foldScreenController_ != nullptr) {
        CallRsSetScreenPowerStatusSyncForFold(status, isApAod);
        CallRsSetScreenPowerStatusSyncForExtend(screenIds, status, reason);
        TryToRecoverFoldDisplayMode(status);
    } else {
        SetRsSetScreenPowerStatusSync(screenIds, status, reason, isApAod);
    }
#else
    SetRsSetScreenPowerStatusSync(screenIds, status, reason, isApAod);
#endif
    HandlerSensor(status, reason);
    if (isOffScreen && gotScreenlockFingerprint_ == true) {
        gotScreenlockFingerprint_ = false;
    }
    return NotifyDisplayPowerEvent(notifyEvent, EventStatus::END, reason);
}

bool ScreenSessionManager::isNeedSkipPowerOn(ScreenId screenId)
{
    if (GetIsOuterOnlyMode() == true && screenId == SCREEN_ID_FULL && HasInternalScreen()) {
        TLOGNFI(WmsLogTag::DMS, "Power on skip");
        return true;
    }
    if (!HasInternalScreen() && GetIsOuterOnlyMode() == true && screenId != SCREEN_ID_DEFAULT) {
        TLOGNFI(WmsLogTag::DMS, "Power on skip");
        return true;
    }
    return false;
}

void ScreenSessionManager::CallRsSetScreenPowerStatusSyncWithFallback(std::vector<ScreenId>& screenIds,
ScreenPowerStatus status, PowerStateChangeReason reason, bool isApAod)
{
    std::vector<ScreenId> rsScreenIds;
    rsScreenIds.reserve(screenIds.size());
    for (auto screenId : screenIds) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER] %{public}s, screen id is %{public}d",
        status == ScreenPowerStatus::POWER_STATUS_ON ? "Power on" : "Power off", (int)screenId);
        if (status == ScreenPowerStatus::POWER_STATUS_ON && isNeedSkipPowerOn(screenId)) {
            continue;
        }
        if (HasInternalScreen()) {
            rsScreenIds.push_back(screenId);
            continue;
        }
        ScreenId rsScreenId = SCREEN_ID_INVALID;
        if (!ConvertToRsScreenIdWithFallback(screenId, rsScreenId)) {
            continue;
        }
        rsScreenIds.push_back(rsScreenId);
    }
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER][PERF] collect rsScreenIds done, inputNum:%{public}zu, "
    "validNum:%{public}zu, status:%{public}u", screenIds.size(), rsScreenIds.size(),
    static_cast<uint32_t>(status));
    if (!rsScreenIds.empty()) {
        PostScreenPowerEventSync(rsScreenIds, status, reason, isApAod);
    }
}

bool ScreenSessionManager::ConvertToRsScreenIdWithFallback(ScreenId screenId, ScreenId& rsScreenId)
{
    rsScreenId = SCREEN_ID_INVALID;
    if (!screenIdManager_.ConvertToRsScreenId(screenId, rsScreenId)) {
        auto screenSession = GetScreenSession(screenId);
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "No corresponding rsId, skip screen: %{public}" PRIu64, screenId);
            return false;
        }
        rsScreenId = screenSession->GetRSScreenId();
        TLOGNFW(WmsLogTag::DMS, "convert to rsScreenId failed, fallback to rsId: %{public}" PRIu64, rsScreenId);
    }
    return true;
}

void ScreenSessionManager::SetRsSetScreenPowerStatusSync(std::vector<ScreenId>& screenIds,
    ScreenPowerStatus status, PowerStateChangeReason reason, bool isApAod)
{
#ifdef FOLD_ABILITY_ENABLE
    if (FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
        ScreenId currentScreenId = SuperFoldPolicy::GetInstance().GetCurrentScreenId();
        CallRsSetScreenPowerStatusSync(currentScreenId, status, reason);
        CallRsSetScreenPowerStatusSyncForExtend(screenIds, status, reason);
        SuperFoldPolicy::GetInstance().RecoverDisplayMode();
        return;
    }
#endif
    if (g_isPcDevice && status == ScreenPowerStatus::POWER_STATUS_ON) {
        std::sort(screenIds.begin(), screenIds.end(), SortByScreenId);
        CallRsSetScreenPowerStatusSyncWithFallback(screenIds, status, reason, isApAod);
    } else if (g_isPcDevice && (status == ScreenPowerStatus::POWER_STATUS_OFF ||
        status == ScreenPowerStatus::POWER_STATUS_SUSPEND)) {
        std::sort(screenIds.begin(), screenIds.end(), SortByScreenId);
        std::reverse(screenIds.begin(), screenIds.end());
        CallRsSetScreenPowerStatusSyncWithFallback(screenIds, status, reason, isApAod);
    } else {
        for (auto screenId : screenIds) {
            CallRsSetScreenPowerStatusSync(screenId, status, reason, isApAod);
        }
    }
}

void ScreenSessionManager::CallRsSetScreenPowerStatusSyncForExtend(const std::vector<ScreenId>& screenIds,
    ScreenPowerStatus status, PowerStateChangeReason reason)
{
    for (auto screenId : screenIds) {
        auto session = GetScreenSession(screenId);
        if (session && session->GetScreenProperty().GetScreenType() == ScreenType::REAL && !session->isInternal_) {
            CallRsSetScreenPowerStatusSync(screenId, status, reason);
        }
    }
}

ScreenPowerEvent ScreenSessionManager::ConvertScreenStateEvent(ScreenPowerStatus status)
{
    switch (status) {
        case ScreenPowerStatus::POWER_STATUS_OFF:
        case ScreenPowerStatus::POWER_STATUS_OFF_FAKE:
            return ScreenPowerEvent::POWER_OFF;
        case ScreenPowerStatus::POWER_STATUS_ON:
            return ScreenPowerEvent::POWER_ON;
        case ScreenPowerStatus::POWER_STATUS_SUSPEND:
            return ScreenPowerEvent::SUSPEND;
        case ScreenPowerStatus::POWER_STATUS_ON_ADVANCED:
            return ScreenPowerEvent::E_ADVANCED_ON;
        case ScreenPowerStatus::POWER_STATUS_OFF_ADVANCED:
            return ScreenPowerEvent::E_ADVANCED_OFF;
        case ScreenPowerStatus::POWER_STATUS_DOZE:
            return ScreenPowerEvent::E_DOZE;
        case ScreenPowerStatus::POWER_STATUS_DOZE_SUSPEND:
            return ScreenPowerEvent::E_DOZE_SUSPEND;
        default:
            return ScreenPowerEvent::POWER_ON;
    }
}

ScreenTransitionState ScreenSessionManager::ConvertPowerStatus2ScreenState(ScreenPowerStatus status, bool isApAod)
{
    switch (status) {
        case ScreenPowerStatus::POWER_STATUS_OFF:
        case ScreenPowerStatus::POWER_STATUS_OFF_FAKE:
        case ScreenPowerStatus::POWER_STATUS_OFF_ADVANCED:
            return ScreenTransitionState::SCREEN_OFF;
        case ScreenPowerStatus::POWER_STATUS_ON:
            return ScreenTransitionState::SCREEN_ON;
        case ScreenPowerStatus::POWER_STATUS_SUSPEND:
            return ScreenTransitionState::WAIT_SCREEN_CTRL_RSP;
        case ScreenPowerStatus::POWER_STATUS_ON_ADVANCED:
            return ScreenTransitionState::SCREEN_ADVANCED_ON;
        case ScreenPowerStatus::POWER_STATUS_DOZE:
            return isApAod ? ScreenTransitionState::SCREEN_AP_DOZE : ScreenTransitionState::SCREEN_DOZE;
        case ScreenPowerStatus::POWER_STATUS_DOZE_SUSPEND:
            return isApAod ? ScreenTransitionState::SCREEN_AP_DOZE_SUSPEND : ScreenTransitionState::SCREEN_DOZE_SUSPEND;
        default:
            return ScreenTransitionState::SCREEN_ON;
    }
}

#ifdef FOLD_ABILITY_ENABLE
void ScreenSessionManager::SetScreenPowerForFold(ScreenPowerStatus status)
{
    if (foldScreenController_ == nullptr) {
        TLOGNFW(WmsLogTag::DMS, "foldScreenController_ is null");
        return;
    }
    SetScreenPowerForFold(foldScreenController_->GetCurrentScreenId(), status);
}

void ScreenSessionManager::SetScreenPowerForFold(ScreenId screenId, ScreenPowerStatus status)
{
    if (ScreenStateMachine::GetInstance().GetTransitionState() == ScreenTransitionState::SCREEN_INIT) {
        SetRSScreenPowerStatusExt(screenId, status);
    } else if (status == ScreenPowerStatus::POWER_STATUS_OFF) {
        SetRSScreenPowerStatus(screenId, status, ScreenPowerEvent::POWER_OFF_DIRECTLY);
    } else if (status == ScreenPowerStatus::POWER_STATUS_ON) {
        SetRSScreenPowerStatus(screenId, status, ScreenPowerEvent::POWER_ON_DIRECTLY);
    }
}

void ScreenSessionManager::TriggerDisplayModeUpdate(FoldDisplayMode targetDisplayMode)
{
    auto updateDisplayModeTask = [=] {
#ifdef FOLD_ABILITY_ENABLE
        if (FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
            SuperFoldPolicy::GetInstance().UpdateToLastDisplayMode();
            return;
        }
#endif
        TLOGNI(WmsLogTag::DMS, "start change displaymode to lastest mode");
        foldScreenController_->RecoverDisplayModeFromCacheMode(targetDisplayMode);
    };
    taskScheduler_->PostAsyncTask(updateDisplayModeTask, "updateDisplayModeTask");
}
#endif

void ScreenSessionManager::CallRsSetScreenPowerStatusSync(ScreenId screenId, ScreenPowerStatus status,
    PowerStateChangeReason reason, bool isApAod)
{
    screenPowerTaskScheduler_->PostVoidSyncTask([this, screenId, status, reason, isApAod] {
        ApplyScreenPowerStatusRs(screenId, status, reason, isApAod);
    }, "rsInterface_.SetScreenPowerStatus task");
    PostProcessScreenPowerStatus(screenId, status);
}

void ScreenSessionManager::PostScreenPowerEventSync(std::vector<ScreenId>& screenIds,
    ScreenPowerStatus status, PowerStateChangeReason reason, bool isApAod)
{
    screenPowerTaskScheduler_->PostVoidSyncTask(
        [this, screenIds, status, reason, isApAod] {
            for (auto screenId : screenIds) {
                ApplyScreenPowerStatusRs(screenId, status, reason, isApAod);
            }
        },
        "ScreenPowerEventRs");
    for (auto screenId : screenIds) {
        PostProcessScreenPowerStatus(screenId, status);
    }
}

void ScreenSessionManager::ApplyScreenPowerStatusRs(ScreenId screenId, ScreenPowerStatus status,
PowerStateChangeReason reason, bool isApAod)
{
    bool phyMirrorEnable = IsDefaultMirrorMode(screenId);
    if (phyMirrorEnable && !g_isPcDevice) {
        auto screenSession = GetScreenSession(screenId);
        if (screenSession == nullptr) {
            return;
        }
        auto sourceMode = screenSession->GetSourceMode();
        if (status != ScreenPowerStatus::POWER_STATUS_ON &&
            (powerStateChangeReason_ == PowerStateChangeReason::STATE_CHANGE_REASON_COLLABORATION ||
            reason == PowerStateChangeReason::STATE_CHANGE_REASON_APPCAST)) {
            return;
        }
        if (sourceMode == ScreenSourceMode::SCREEN_UNIQUE &&
            status != ScreenPowerStatus::POWER_STATUS_ON &&
            powerStateChangeReason_ == PowerStateChangeReason::STATE_CHANGE_REASON_HARD_KEY) {
            return;
        }
    }
    auto transState = ConvertPowerStatus2ScreenState(status, isApAod);
    if (reason == PowerStateChangeReason::STATE_CHANGE_REASON_FOR_ONE_SCREEN_OFF) {
        transState = ScreenTransitionState::SCREEN_ON;
    }
    SetRSScreenPowerStatusExt(screenId, status);
    if (ScreenStateMachine::GetInstance().GetTransitionState() != ScreenTransitionState::SCREEN_INIT) {
        ScreenStateMachine::GetInstance().ToTransition(transState, false);
    }
}

void ScreenSessionManager::PostProcessScreenPowerStatus(ScreenId screenId, ScreenPowerStatus status)
{
    #ifdef WM_MULTI_SCREEN_ENABLE
    if (g_isPcDevice && status == ScreenPowerStatus::POWER_STATUS_ON &&
        IsDefaultMirrorMode(screenId)) {
        TLOGNFI(WmsLogTag::DMS, "set screen active mode,rsScreenId:%{public}" PRIu64, screenId);
        if (RecoverScreenActiveMode(screenId)) {
            RecoverMultiScreenRelativePosition(screenId);
        }
    }
    #endif
}

void ScreenSessionManager::RecoverMultiScreenRelativePosition(ScreenId screenId)
{
    sptr<ScreenSession> screenSession = GetScreenSessionByRsId(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr!");
        return;
    }
    std::map<std::string, MultiScreenInfo> multiScreenInfoMap = ScreenSettingHelper::GetMultiScreenInfo();
    std::string serialNumber = screenSession->GetSerialNumber();
    if (!CheckMultiScreenInfoMap(multiScreenInfoMap, serialNumber)) {
        return;
    }
    auto info = multiScreenInfoMap[serialNumber];
    if (info.outerOnly || GetIsOuterOnlyMode() == true) {
        TLOGNFI(WmsLogTag::DMS, "is outer only");
        return;
    }
    sptr<ScreenSession> internalSession = GetInternalScreenSession();
    if(internalSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "internalSession is nullptr!");
        return;
    }
    if(info.isExtendMain) {
        TLOGNFI(WmsLogTag::DMS, "extend screen is main");
        info.mainScreenOption.screenId_ = screenSession->GetRSScreenId();
        info.secondaryScreenOption.screenId_ = internalSession->GetRSScreenId();
    } else {
        TLOGNFI(WmsLogTag::DMS, "extend screen is not main");
        info.mainScreenOption.screenId_ = internalSession->GetRSScreenId();
        info.secondaryScreenOption.screenId_ = screenSession->GetRSScreenId();
    }
    auto ret = SetMultiScreenRelativePosition(info.mainScreenOption, info.secondaryScreenOption);
    if (ret != DMError::DM_OK) {
        SetMultiScreenDefaultRelativePosition();
    }
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        GetStaticAndDynamicSession();
    }
}

void ScreenSessionManager::CallRsSetScreenPowerStatusSyncForFold(ScreenPowerStatus status, bool isApAod)
{
#ifdef FOLD_ABILITY_ENABLE
    auto rsSetScreenPowerStatusTask = [=] {
        if (foldScreenController_ == nullptr) {
            TLOGNW(WmsLogTag::DMS, "foldScreenController_ is null");
            return;
        }
        ScreenId screenId = foldScreenController_->GetCurrentScreenId();
        lastPowerForAllStatus_.store(status);
        lastScreenId_.store(screenId);
        auto transState = ConvertPowerStatus2ScreenState(status, isApAod);
        SetRSScreenPowerStatusExt(screenId, status);
        if (ScreenStateMachine::GetInstance().GetTransitionState() != ScreenTransitionState::SCREEN_INIT) {
            ScreenStateMachine::GetInstance().ToTransition(transState, false);
        }
    };
    screenPowerTaskScheduler_->PostVoidSyncTask(rsSetScreenPowerStatusTask, __func__);
#endif
}

void ScreenSessionManager::SetKeyguardDrawnDoneFlag(bool flag)
{
    keyguardDrawnDone_ = flag;
}

void ScreenSessionManager::HandlerSensor(ScreenPowerStatus status, PowerStateChangeReason reason)
{
    if (!ScreenSceneConfig::IsSupportRotateWithSensor()) {
        TLOGNFW(WmsLogTag::DMS, "not supportRotateWithSensor.");
        return;
    }
    if (status == ScreenPowerStatus::POWER_STATUS_ON) {
        DmsXcollie dmsXcollie("DMS:SubscribeRotationSensor", XCOLLIE_TIMEOUT_10S);
        TLOGNFI(WmsLogTag::DMS, "subscribe sensor when power on");
        ScreenSensorConnector::SubscribeRotationSensor();
#if defined(SENSOR_ENABLE) && defined(FOLD_ABILITY_ENABLE)
        if (g_foldScreenFlag && reason != PowerStateChangeReason::STATE_CHANGE_REASON_DISPLAY_SWITCH) {
            DMS::ScreenSensorMgr::GetInstance().RegisterPostureCallback();
            if (FoldScreenStateInternel::IsSecondaryDisplayFoldDevice()) {
                SecondaryFoldSensorManager::GetInstance().PowerKeySetScreenActiveRect();
            }
            if (FoldScreenStateInternel::IsLoadDmsExt() && foldScreenController_ != nullptr) {
                foldScreenController_->PowerkeySetScreenActiveRect();
            }
        } else {
            TLOGD(WmsLogTag::DMS, "not fold product, switch screen reason, failed register posture.");
        }
#endif
    } else if (status == ScreenPowerStatus::POWER_STATUS_OFF || status == ScreenPowerStatus::POWER_STATUS_SUSPEND ||
        status == ScreenPowerStatus::POWER_STATUS_DOZE || status == ScreenPowerStatus::POWER_STATUS_DOZE_SUSPEND) {
        UnregisterInHandlerSensorWithPowerOff(reason);
    } else {
        TLOGNFI(WmsLogTag::DMS, "state not support");
        screenEventTracker_.RecordEvent("HandlerSensor start!");
    }
}

void ScreenSessionManager::UnregisterInHandlerSensorWithPowerOff(PowerStateChangeReason reason)
{
    TLOGNFI(WmsLogTag::DMS, "unsubscribe sensor when off");
    if (isMultiScreenCollaboration_) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]MultiScreenCollaboration, not unsubscribe rotation sensor");
    } else {
        DmsXcollie dmsXcollie("DMS:UnsubscribeRotationSensor", XCOLLIE_TIMEOUT_10S);
        ScreenSensorConnector::UnsubscribeRotationSensor();
    }
#if defined(SENSOR_ENABLE) && defined(FOLD_ABILITY_ENABLE)
    if (g_foldScreenFlag && reason != PowerStateChangeReason::STATE_CHANGE_REASON_DISPLAY_SWITCH &&
        !FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        DMS::ScreenSensorMgr::GetInstance().UnRegisterPostureCallback();
    } else {
        TLOGD(WmsLogTag::DMS, "not fold product, failed unregister posture.");
    }
#endif
}

void ScreenSessionManager::BootFinishedCallback(const char *key, const char *value, void *context)
{
    if (strcmp(key, BOOTEVENT_BOOT_COMPLETED.c_str()) == 0 && strcmp(value, "true") == 0) {
        TLOGNFI(WmsLogTag::DMS, "boot animation completed");
        auto &that = *reinterpret_cast<ScreenSessionManager *>(context);
        that.SetRotateLockedFromSettingData();
        that.SetDpiFromSettingData();
        if (SUPPORT_COMPATIBLE_MODE) {
            ScreenSettingHelper::GetSettingOffScreenRenderValue(g_offScreenRenderValue,
                SETTING_OFF_SCREEN_RENDERING_SWITCH_KEY);
            that.RegisterOffScreenRenderingSettingSwitchObserver();
            that.RegisterSettingExtendScreenIndepDpiObserver();
        }
        that.SetBorderingAreaPercent();
        that.UpdateDisplayState(that.GetAllScreenIds(), DisplayState::ON);
        that.RegisterSettingDpiObserver();
        that.RegisterSettingExtendScreenDpiObserver();
        that.RegisterRotationCorrectionExemptionListObserver();
        that.RegisterRotationCorrectionWhiteListObserver();
        that.RegisterSettingBorderingAreaPercentObserver();
        if (FoldScreenStateInternel::IsDualDisplayFoldDevice()) {
            that.RegisterSettingDuringCallStateObserver();
        }
        // Fallback path: also trigger fold screen power init here so that the
        // foundation-restart case (boot animation does not replay) still works.
        // Idempotency is guaranteed by std::call_once inside the callback.
        if (that.foldScreenPowerInit_ != nullptr) {
            that.foldScreenPowerInit_();
        }
        that.SetOnBootAnimation(false);
        that.RegisterSettingRotationObserver();
        that.RegisterSettingResolutionEffectObserver();
        that.RegisterSettingOsSwitchStatusObserver();
        if (g_setLocalResolution) {
            that.RegisterSettingCustomResolutionObserver();
        }
        that.RegisterSettingCoordinationReadyObserver();
        if (that.defaultDpi) {
            uint32_t initDefaultDpi;
            auto ret = ScreenSettingHelper::GetSettingValue(initDefaultDpi, SET_SETTING_DPI_KEY);
            if (ret && initDefaultDpi == that.defaultDpi) {
                TLOGE(WmsLogTag::DMS, "set setting defaultDpi completed, value:%{public}d", initDefaultDpi);
                return;
            }
            ret = ScreenSettingHelper::SetSettingDefaultDpi(that.defaultDpi, SET_SETTING_DPI_KEY);
            if (!ret) {
                TLOGNFE(WmsLogTag::DMS, "set setting defaultDpi failed");
            } else {
                TLOGNFI(WmsLogTag::DMS, "set setting defaultDpi:%{public}d", that.defaultDpi);
            }
        }
#ifdef FOLD_ABILITY_ENABLE
        if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
            auto screenSession = that.GetDefaultScreenSession();
            if (screenSession == nullptr) {
                TLOGNFE(WmsLogTag::DMS, "screen session is null!");
                return;
            }
            ScreenId screenId = screenSession->GetScreenId();
            SuperFoldStatus status = SuperFoldStateManager::GetInstance().GetCurrentStatus();
            TLOGNFI(WmsLogTag::DMS, "SuperFoldStatus: %{public}u", status);
            that.OnSuperFoldStatusChange(screenId, status);
            float sensorRotation = screenSession->GetSensorRotation();
            TLOGNFI(WmsLogTag::DMS, "sensorRotation: %{public}f", sensorRotation);
            if (sensorRotation >= 0.0f) {
                that.OnSensorRotationChange(sensorRotation, screenId, false);
            }
            screenSession->PropertyChange(screenSession->GetScreenProperty(),
                ScreenPropertyChangeReason::SUPER_FOLD_STATUS_CHANGE);
        }
#endif
    }
}

void ScreenSessionManager::SetFoldScreenPowerInit(std::function<void()> foldScreenPowerInit)
{
    // Wrap the callback so the power-init body runs exactly once across all
    // callers (BootFinishedCallback / NotifyBootAnimationFinished) and threads.
    foldScreenPowerInit_ = [cb = std::move(foldScreenPowerInit)]() {
        static std::once_flag onceFlag;
        std::call_once(onceFlag, [&cb]() {
            if (cb != nullptr) { cb(); }
        });
    };
}

void ScreenSessionManager::NotifyBootAnimationFinished()
{
    TLOGNFI(WmsLogTag::DMS, "boot animation finished, trigger fold screen power init");
    if (foldScreenPowerInit_ != nullptr) {
        foldScreenPowerInit_();
    }
}

void ScreenSessionManager::SetRotateLockedFromSettingData()
{
    uint32_t autoRotateStatus = AUTO_ROTATE_OFF;  // 0代表自动旋转关闭,1代表自动旋转打开
    bool islocked = true;
    // ret为true表示从数据库读到了值，并赋给了autoRotateStatus
    bool ret = ScreenSettingHelper::GetSettingValue(autoRotateStatus, SETTING_LOCKED_KEY);
    TLOGNFI(WmsLogTag::DMS, "get autoRotateStatus from settingdata: %{public}u", autoRotateStatus);
    if (autoRotateStatus) {
        islocked =false;
    }
    if (ret) {
        TLOGNFI(WmsLogTag::DMS, "get islocked success");
        SetScreenRotationLockedFromJs(islocked);
    }
}

void ScreenSessionManager::RegisterSettingCoordinationReadyObserver()
{
    TLOGI(WmsLogTag::DMS, "Register setting coordination ready observer");
    SettingObserver::UpdateFunc updateFunc = [this](const std::string& key) { UpdateCoordinationReadyFromSettingData(); };
    ScreenSettingHelper::RegisterSettingCoordinationReadyObserver(DmUtils::wrap_callback(updateFunc));
}

void ScreenSessionManager::UpdateCoordinationReadyFromSettingData()
{
    bool isCoordinationReady;
    ScreenSettingHelper::GetSettingIsCoordinationReady(isCoordinationReady);
    TLOGI(WmsLogTag::DMS, "isCoordinationReady: %{public}d", isCoordinationReady);
    if (isCoordinationReady == isCoordinationReady_.load()) {
        return;
    }
    isCoordinationReady_ = isCoordinationReady;
    if (isCoordinationReady_.load()) {
        NotifyCoordinationReadyCV();
    }
}

void ScreenSessionManager::SetWaitingForCoordinationReady(bool isWaitingForCoordinationReady)
{
    isWaitingForCoordinationReady_ = isWaitingForCoordinationReady;
}

bool ScreenSessionManager::GetWaitingForCoordinationReady() const
{
    return isWaitingForCoordinationReady_.load();
}

void ScreenSessionManager::WaitForCoordinationReady(std::unique_lock<std::mutex>& lock)
{
    SetWaitingForCoordinationReady(true);
    bool isCoordinationReady = isCoordinationReady_.load();
    TLOGI(WmsLogTag::DMS, "begin wait coordination ready. need wait: %{public}d", isCoordinationReady);
    if (!isCoordinationReady) {
        lock.unlock();
        {
            std::unique_lock<std::mutex> cvLock(coordinationReadyMutex_);
            if (DmUtils::safe_wait_for(coordinationReadyCV_, cvLock,
                std::chrono::milliseconds(waitCoordinationReadyMaxTime_.load())) == std::cv_status::timeout) {
                TLOGW(WmsLogTag::DMS, "Wait dual display ready timeout, still enter coordination mode.");
            }
        }
        lock.lock();
    }
    SetWaitingForCoordinationReady(false);
}

void ScreenSessionManager::NotifyCoordinationReadyCV()
{
    std::unique_lock<std::mutex> cvLock(coordinationReadyMutex_);
    coordinationReadyCV_.notify_all();
}

void ScreenSessionManager::RegisterSettingResolutionEffectObserver()
{
    TLOGNFI(WmsLogTag::DMS, "Register Setting Observer");
    SettingObserver::UpdateFunc updateFunc = [&](const std::string& key) { SetResolutionEffectFromSettingData(); };
    ScreenSettingHelper::RegisterSettingResolutionEffectObserver(updateFunc);
}

void ScreenSessionManager::SetResolutionEffectFromSettingData()
{
    TLOGNFI(WmsLogTag::DMS, "update ResolutionEffect enable");
    HandleResolutionEffectChange();
}

void ScreenSessionManager::RegisterSettingOsSwitchStatusObserver()
{
    TLOGNFI(WmsLogTag::DMS, "Register Setting Observer");
    SettingObserver::UpdateFunc updateFunc = [&](const std::string& key) { HandleOsSwitchStatusChange(); };
    ScreenSettingHelper::RegisterSettingOsSwitchStatusObserver(DmUtils::wrap_callback(updateFunc));
}

void ScreenSessionManager::HandleOsSwitchStatusChange()
{
    std::string status = "";
    ScreenSettingHelper::GetOsSwitchStatus(status);
    TLOGNFI(WmsLogTag::DMS, "Os Switch change, status:%{public}s, ispcmode:%{public}d", status.c_str(), g_isPcDevice);
    // handle resolution recovery when os switch from pcmode to padmode.
    HandleOsSwitchResolutionStatusChange(status);
    bool isOsSwitchToPadNeedRecovery = IS_SUPPORT_PC_MODE && g_isPcDevice && IS_OS_SWITCH_PAD_NEED_RECOVER;
    if (status == "start" && isOsSwitchToPadNeedRecovery) {
        RecoveryResolutionEffect();
    }
    if (status == "end" && g_isPcDevice) {
        HandleResolutionEffectChange();
    }
}
 
void ScreenSessionManager::HandleOsSwitchResolutionStatusChange(const std::string& status)
{
    sptr<ScreenSession> internalSession = nullptr;
    sptr<ScreenSession> externalSession = nullptr;
    GetInternalAndExternalSession(internalSession, externalSession);
    if (externalSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "extend session is null.");
        return;
    }
    if (status == "start" && g_isPcDevice) {
        TLOGNFI(WmsLogTag::DMS, "Os Switch change to Padmode, start resolution recovery.");
        int32_t activeId = -1;
 
        std::vector<sptr<SupportedScreenModes>> modes = externalSession->GetScreenModes();
        if (modes.empty()) {
            TLOGNFE(WmsLogTag::DMS, "modes is empty");
            return;
        }
        // interface not support parameter zero
        activeId = static_cast<int32_t>(modes.size()) - 2; // corresponds to the second-to-last element in list
        TLOGNFI(WmsLogTag::DMS, "activeId: %{public}d", activeId);
        if (activeId < 0) {
            TLOGNFE(WmsLogTag::DMS, "no matching resolution, activeId: %{public}d", activeId);
            return;
        }
        TLOGNFI(WmsLogTag::DMS, "will SetScreenActiveMode, activeId: %{public}d", activeId);
        DMError ret = SetScreenActiveMode(externalSession->GetScreenId(), static_cast<uint32_t>(activeId));
        if (ret != DMError::DM_OK) {
            TLOGNFE(WmsLogTag::DMS, "recover error, activeId: %{public}u", activeId);
            return;
        }
    }
}

void ScreenSessionManager::RegisterSettingCustomResolutionObserver()
{
    TLOGNFI(WmsLogTag::DMS, "Register Setting Custom Resolution Observer");
    SettingObserver::UpdateFunc updateFunc = [&](const std::string& key) { HandleCustomResolutionChange(); };
    ScreenSettingHelper::RegisterSettingCustomResolutionObserver(DmUtils::wrap_callback(updateFunc));
}

void ScreenSessionManager::HandleCustomResolutionChange()
{
    TLOGNFI(WmsLogTag::DMS, "HandleCustomResolutionChange start");
    uint32_t width = 0;
    uint32_t height = 0;
    if (!ScreenSettingHelper::GetCustomResolution(width, height)) {
        TLOGNFE(WmsLogTag::DMS, "GetCustomResolution failed");
        RecoveryCustomResolutionEffect();
        return;
    }
    if (width <= 0 || height <= 0) {
        TLOGNFE(WmsLogTag::DMS, "invalid custom resolution");
        return;
    }

    sptr<ScreenSession> internalSession = GetInternalScreenSession();
    if (internalSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "internalSession is null");
        return;
    }

    if (!IsVertical(internalSession->GetRotation())) {
        std::swap(width, height);
    }
    customResolutionWidth_ = width;
    customResolutionHeight_ = height;
    TLOGNFI(WmsLogTag::DMS, "width:%{public}u, height:%{public}u", width, height);
    SetCustomResolutionEffect(internalSession->GetScreenId(), width, height);
}

void ScreenSessionManager::SetCustomResolutionEffect(ScreenId screenId, uint32_t width, uint32_t height)
{
    TLOGNFI(WmsLogTag::DMS, "SetCustomResolutionEffect screenId:%{public}" PRIu64
        ", width:%{public}u, height:%{public}u", screenId, width, height);
    sptr<ScreenSession> internalSession = GetInternalScreenSession();
    if (internalSession == nullptr || internalSession->GetScreenId() != screenId) {
        TLOGNFE(WmsLogTag::DMS, "internalSession is null or screenId mismatch");
        return;
    }
    uint32_t realWidth = internalSession->GetScreenProperty().GetScreenRealWidth();
    uint32_t realHeight = internalSession->GetScreenProperty().GetScreenRealHeight();
    if (width > realWidth || height > realHeight) {
        TLOGNFE(WmsLogTag::DMS, "custom resolution exceeds real resolution");
        return;
    }
    DMRect targetRect = {
        static_cast<int32_t>(std::floor((realWidth - width) / 2)),
        static_cast<int32_t>(std::floor((realHeight - height) / 2)),
        width,
        height
    };
    TLOGNFI(WmsLogTag::DMS, "targetRect posX:%{public}d, posY:%{public}d, width:%{public}u, height:%{public}u",
        targetRect.posX_, targetRect.posY_, targetRect.width_, targetRect.height_);

    auto oldProperty = internalSession->GetScreenProperty();
    auto newProperty = internalSession->GetPropertyByResolution(targetRect);
    newProperty.SetPropertyChangeReason(ScreenPropertyChangeReason::RESOLUTION_EFFECT_CHANGE);
    newProperty.SetSuperFoldStatusChangeEvent(SuperFoldStatusChangeEvents::RESOLUTION_EFFECT_CHANGE);
    internalSession->NotifyListenerPropertyChange(newProperty, ScreenPropertyChangeReason::RESOLUTION_EFFECT_CHANGE);
    oldProperty.SetInputOffset(newProperty.GetInputOffsetX(), newProperty.GetInputOffsetY());

    if (GetSuperFoldStatus() != SuperFoldStatus::KEYBOARD) {
        TLOGNFE(WmsLogTag::DMS, "GetSuperFoldStatus SuperFoldStatus::KEYBOARD");
        oldProperty.SetScreenAreaWidth(newProperty.GetScreenAreaWidth());
        oldProperty.SetScreenAreaHeight(newProperty.GetScreenAreaHeight());
        oldProperty.SetMirrorWidth(newProperty.GetMirrorWidth());
        oldProperty.SetMirrorHeight(newProperty.GetMirrorHeight());
    }

    internalSession->SetScreenProperty(oldProperty);

    auto clientProxy = GetClientProxy();
    if (clientProxy == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "clientProxy_ is null");
        return;
    }
    TLOGNFE(WmsLogTag::DMS, "SetInternalClipToBounds");
    clientProxy->SetInternalClipToBounds(internalSession->GetScreenId(), true);
    NotifyScreenModeChange();
}

void ScreenSessionManager::RecoveryCustomResolutionEffect()
{
    TLOGNFI(WmsLogTag::DMS, "RecoveryCustomResolutionEffect start");
    sptr<ScreenSession> internalSession = GetInternalScreenSession();
    if (internalSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "internalSession is null");
        return;
    }
    auto internalProperty = internalSession->GetScreenProperty();
    DMRect realResolutionRect = {
        0, 0,
        internalProperty.GetScreenRealWidth(),
        internalProperty.GetScreenRealHeight()
    };
    TLOGNFI(WmsLogTag::DMS, "realResolutionRect width:%{public}u, height:%{public}u",
        realResolutionRect.width_, realResolutionRect.height_);

    auto oldProperty = internalSession->GetScreenProperty();
    auto newProperty = internalSession->GetPropertyByResolution(realResolutionRect);
    newProperty.SetPropertyChangeReason(ScreenPropertyChangeReason::RESOLUTION_EFFECT_CHANGE);
    internalSession->NotifyListenerPropertyChange(newProperty, ScreenPropertyChangeReason::RESOLUTION_EFFECT_CHANGE);
    oldProperty.SetInputOffset(0, 0);
    oldProperty.SetScreenAreaWidth(realResolutionRect.width_);
    oldProperty.SetScreenAreaHeight(realResolutionRect.height_);
    oldProperty.SetMirrorWidth(realResolutionRect.width_);
    oldProperty.SetMirrorHeight(realResolutionRect.height_);
    internalSession->SetScreenProperty(oldProperty);

    auto clientProxy = GetClientProxy();
    if (clientProxy != nullptr) {
        clientProxy->SetInternalClipToBounds(internalSession->GetScreenId(), false);
    }
    NotifyScreenModeChange();
}

void ScreenSessionManager::RestoreCustomResolution()
{
    uint32_t width = 0;
    uint32_t height = 0;
    if (ScreenSettingHelper::GetCustomResolution(width, height)) {
        TLOGNFI(WmsLogTag::DMS, "Restore custom resolution width:%{public}u, height:%{public}u",
            width, height);
        ScreenSettingHelper::SetCustomResolution(width, height);
        sptr<ScreenSession> internalSession = GetInternalScreenSession();
        if (internalSession != nullptr) {
            if (!IsVertical(internalSession->GetRotation())) {
                std::swap(width, height);
            }
            customResolutionWidth_ = width;
            customResolutionHeight_ = height;
            SetCustomResolutionEffect(internalSession->GetScreenId(), width, height);
        }
    }
}
void ScreenSessionManager::RegisterSettingDpiObserver()
{
    TLOGNFI(WmsLogTag::DMS, "Register Setting Dpi Observer");
    SettingObserver::UpdateFunc updateFunc = [&](const std::string& key) { SetDpiFromSettingData(); };
    ScreenSettingHelper::RegisterSettingDpiObserver(DmUtils::wrap_callback(updateFunc));
}

void ScreenSessionManager::RegisterOffScreenRenderingSettingSwitchObserver()
{
    TLOGNFI(WmsLogTag::DMS, "Register off screen rendering Setting Switch Observer");
    SettingObserver::UpdateFunc updateFunc = [&](const std::string& key) { SetExtendScreenDpiFromSettingData(); };
    ScreenSettingHelper::RegisterSettingOffScreenRenderObserver(DmUtils::wrap_callback(updateFunc));
}
 
void ScreenSessionManager::SetExtendScreenDpiFromSettingData()
{
#ifdef WM_MULTI_SCREEN_ENABLE
    ScreenSettingHelper::GetSettingOffScreenRenderValue(g_offScreenRenderValue,
        SETTING_OFF_SCREEN_RENDERING_SWITCH_KEY); 
    sptr<ScreenSession> externalSession = GetExternalSession();
    if (externalSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "extend screen session is null.");
        return;
    }
    auto externalScreenProperty = externalSession->GetScreenProperty();
    RRect previousScreenBounds = externalScreenProperty.GetBounds();
    sptr<ScreenSession> phyScreenSession = GetPhysicalScreenSession(externalSession->GetRSScreenId());
    if (g_offScreenRenderValue) {
        InitExtendScreenProperty(phyScreenSession->GetScreenId(), phyScreenSession,
            phyScreenSession->GetScreenProperty());
        InitExtendScreenProperty(externalSession->GetScreenId(), externalSession, externalScreenProperty);
        SetExtendScreenDpi();
    } else {      
        auto externalphyBounds = externalScreenProperty.GetPhyBounds();
        externalSession->SetExtendProperty(externalphyBounds, false);
        phyScreenSession->SetExtendProperty(externalphyBounds, false);
        uint32_t screenWidth = externalphyBounds.rect_.GetWidth();
        uint32_t screenHeight = externalphyBounds.rect_.GetHeight();
        externalSession->SetAvailableArea({0, 0, screenWidth, screenHeight});
        externalSession->SetValidWidth(screenWidth);
        externalSession->SetValidHeight(screenHeight);
        SetExtendScreenIndepDpi();
        TLOGNFI(WmsLogTag::DMS, "set extend property, width: %{public}u, height: %{public}u",
            screenWidth, screenHeight);
    }
    externalSession->SetExtendPhysicalScreenResolution(g_offScreenRenderValue);
    CheckAndNotifyChangeMode(previousScreenBounds, externalSession);
#endif
}

void ScreenSessionManager::SetDpiFromSettingData()
{
    uint32_t settingDpi;
    bool ret = ScreenSettingHelper::GetSettingDpi(settingDpi);
    if (!ret) {
        settingDpi = defaultDpi;
        TLOGNFW(WmsLogTag::DMS, "get setting dpi failed,use default dpi,defaultDpi: %{public}u", settingDpi);
    } else {
        TLOGNFI(WmsLogTag::DMS, "get setting dpi success,settingDpi: %{public}u", settingDpi);
    }
    if (settingDpi >= DOT_PER_INCH_MINIMUM_VALUE && settingDpi <= DOT_PER_INCH_MAXIMUM_VALUE
        && cachedSettingDpi_ != settingDpi) {
        cachedSettingDpi_ = settingDpi;
        float dpi = static_cast<float>(settingDpi) / BASELINE_DENSITY;
        ScreenId defaultScreenId = GetDefaultScreenId();
        if (g_isPcDevice) {
            ScreenId screenId = screenIdManager_.ConvertToSmsScreenId(RS_ID_DEFAULT);
            if (screenId != SCREEN_ID_INVALID) {
                TLOGNFI(WmsLogTag::DMS, "get ScreenId:%{public}" PRIu64" for rsId successful", screenId);
                defaultScreenId = screenId;
            }
        }
        SetVirtualPixelRatio(defaultScreenId, dpi);
        if (g_isPcDevice && g_offScreenRenderValue) {
            SetExtendPixelRatio(dpi * g_extendScreenDpiCoef);
        }
    } else {
        TLOGNFE(WmsLogTag::DMS, "setting dpi error, settingDpi: %{public}d", settingDpi);
    }
}

void ScreenSessionManager::SetExtendPixelRatio(const float& dpi)
{
    auto screenIds = GetAllScreenIds();
    if (screenIds.empty()) {
        TLOGNFE(WmsLogTag::DMS, "no screenId");
        return;
    }
    for (auto screenId : screenIds) {
        auto screenSession = GetScreenSession(screenId);
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screensession is nullptr, screenId: %{public}" PRIu64"", screenId);
            continue;
        }
        if (screenSession->GetScreenProperty().GetScreenType() == ScreenType::REAL && !screenSession->isInternal_) {
            SetVirtualPixelRatio(screenId, dpi);
        }
    }
}

std::vector<ScreenId> ScreenSessionManager::GetAllScreenIds()
{
    std::vector<ScreenId> res;
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (const auto& iter : screenSessionMap_) {
        res.emplace_back(iter.first);
    }
    return res;
}

DMError ScreenSessionManager::GetPhysicalScreenIds(std::vector<ScreenId>& screenIds)
{
    TLOGNFI(WmsLogTag::DMS, "enter");
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }

    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (const auto& iter : screenSessionMap_) {
        auto screenSession = iter.second;
        auto screenId = iter.first;
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screensession is nullptr, screenId: %{public}" PRIu64, screenId);
            continue;
        }
        if (screenSession->GetScreenProperty().GetScreenType() == ScreenType::REAL
            && screenId != SCREEN_ID_INVALID) {
            screenIds.emplace_back(screenId);
        }
    }
    return DMError::DM_OK;
}

DisplayState ScreenSessionManager::GetDisplayState(DisplayId displayId)
{
    return sessionDisplayPowerController_->GetDisplayState(displayId);
}

void ScreenSessionManager::NotifyDisplayEvent(DisplayEvent event)
{
    TLOGD(WmsLogTag::DMS, "[UL_POWER] receive keyguardDrawnDone");
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return;
    }
    sessionDisplayPowerController_->NotifyDisplayEvent(event);
    if (event == DisplayEvent::KEYGUARD_DRAWN) {
        keyguardDrawnDone_ = true;
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]keyguardDrawnDone_ is true");
        if (needScreenOnWhenKeyguardNotify_) {
            std::unique_lock <std::mutex> lock(screenOnMutex_);
            screenOnCV_.notify_all();
            TLOGNFI(WmsLogTag::DMS, "[UL_POWER]screenOnCV_ notify one");
            needScreenOnWhenKeyguardNotify_ = false;
        }
    }
    if (event == DisplayEvent::SCREEN_LOCK_SUSPEND) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]screen lock suspend");
        if (isPhyScreenConnected_) {
            isScreenLockSuspend_ = false;
            TLOGNFI(WmsLogTag::DMS, "[UL_POWER]isScreenLockSuspend__  is false");
        } else {
            isScreenLockSuspend_ = true;
        }
        SetGotScreenOffAndWakeUpBlock();
    }
    if (event == DisplayEvent::SCREEN_LOCK_OFF) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]screen lock off");
        isScreenLockSuspend_ = false;
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]isScreenLockSuspend__  is false");
        SetGotScreenOffAndWakeUpBlock();
    }
    if (event == DisplayEvent::SCREEN_LOCK_FINGERPRINT) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]screen lock fingerprint");
        gotScreenlockFingerprint_ = true;
        SetGotScreenOffAndWakeUpBlock();
    }
    if (event == DisplayEvent::SCREEN_LOCK_DOZE_FINISH) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]screen lock doze finish");
        SetGotScreenOffAndWakeUpBlock();
    }
    WakeUpPictureFrameBlock(event);
}

void ScreenSessionManager::SetGotScreenOffAndWakeUpBlock()
{
    gotScreenOffNotify_ = true;
    if (needScreenOffNotify_) {
        ScreenOffCVNotify();
    }
}

void ScreenSessionManager::ScreenOffCVNotify(void)
{
    std::unique_lock <std::mutex> lock(screenOffMutex_);
    screenOffCV_.notify_all();
    needScreenOffNotify_ = false;
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER]screenOffCV_ notify one");
}

ScreenPowerState ScreenSessionManager::GetScreenPower(ScreenId screenId)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return ScreenPowerState::INVALID_STATE;
    }
    ScreenId rsScreenId = screenId;
    if (IsConcurrentUser() || g_isPcDevice) {
        if (!screenIdManager_.ConvertToRsScreenId(screenId, rsScreenId)) {
            TLOGNFE(WmsLogTag::DMS, "convert rsScreenId failed, screenId: %{public}" PRIu64"", screenId);
            rsScreenId = screenId;
        }
    }
    auto state = static_cast<ScreenPowerState>(RSInterfaces::GetInstance().GetScreenPowerStatus(rsScreenId));
    std::ostringstream oss;
    oss << "GetScreenPower state:" << static_cast<uint32_t>(state) << " screenId:" << static_cast<uint64_t>(screenId);
    TLOGNFI(WmsLogTag::DMS, "%{public}s", oss.str().c_str());
    screenEventTracker_.RecordEvent(oss.str());
    return state;
}

ScreenPowerState ScreenSessionManager::GetFoldScreenPowerState()
{
    ScreenPowerState state = ScreenPowerState::INVALID_STATE;
    {
        std::lock_guard<std::recursive_mutex> lock_phy(phyScreenPropMapMutex_);
        if (phyScreenPropMap_.empty()) {
            TLOGNFI(WmsLogTag::DMS, "phyScreenPropMap_ is empty");
            return ScreenPowerState::POWER_ON;
        }
        for (const auto& screen : phyScreenPropMap_) {
            state = static_cast<ScreenPowerState>(RSInterfaces::GetInstance().GetScreenPowerStatus(screen.first));
            TLOGNFI(WmsLogTag::DMS, "screenId: %{public}" PRIu64", state: %{public}u",
                screen.first, static_cast<uint32_t>(state));
            if (state == ScreenPowerState::POWER_ON) {
                break;
            }
        }
    }
    if (state == ScreenPowerState::POWER_BUTT) {
        state = ScreenPowerState::POWER_ON;
    }
    return state;
}

ScreenPowerState ScreenSessionManager::GetScreenPower()
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return ScreenPowerState::INVALID_STATE;
    }
    ScreenPowerState state = ScreenPowerState::INVALID_STATE;

    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "ssm:GetScreenPower");
#ifdef FOLD_ABILITY_ENABLE
    if (!g_foldScreenFlag || FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        if (!HasInternalScreen() && g_isPcDevice) {
            state = GetScreenPower(GetDefaultScreenId());
        } else {
            state = static_cast<ScreenPowerState>(RSInterfaces::GetInstance()
                .GetScreenPowerStatus(GetDefaultScreenId()));
        }
    } else {
            state = GetFoldScreenPowerState();
    }
#else
    state = static_cast<ScreenPowerState>(RSInterfaces::GetInstance()
            .GetScreenPowerStatus(GetDefaultScreenId()));
#endif
    std::ostringstream oss;
    oss << "GetScreenPower state:" << static_cast<uint32_t>(state);
    TLOGNFI(WmsLogTag::DMS, "%{public}s", oss.str().c_str());
    screenEventTracker_.RecordEvent(oss.str());
    return state;
}

void ScreenSessionManager::SyncScreenPowerState(ScreenPowerState state)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return;
    }
    if (state == ScreenPowerState::POWER_ON) {
        ScreenStateMachine::GetInstance().HandlePowerStateChange(
            ScreenPowerEvent::SYNC_POWER_ON, PowerStateChangeReason::STATE_CHANGE_REASON_UNKNOWN);
    }
    TLOGNFI(WmsLogTag::DMS, "force sync power state: %{public}d", static_cast<int>(state));
}

DMError ScreenSessionManager::IsScreenRotationLocked(bool& isLocked)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    sptr<ScreenSession> screenSession = GetDefaultScreenSession();
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "fail to get default screenSession");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    isLocked = screenSession->IsScreenRotationLocked();
    TLOGNFI(WmsLogTag::DMS, "isLocked: %{public}u", isLocked);
    return DMError::DM_OK;
}

DMError ScreenSessionManager::SetScreenRotationLocked(bool isLocked)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    sptr<ScreenSession> screenSession = GetDefaultScreenSession();
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "fail to get default screenSession");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    screenSession->SetScreenRotationLocked(isLocked);
    TLOGNFI(WmsLogTag::DMS, "isLocked: %{public}u", isLocked);
    return DMError::DM_OK;
}

DMError ScreenSessionManager::SetScreenRotationLockedFromJs(bool isLocked)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    sptr<ScreenSession> screenSession = GetDefaultScreenSession();
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "fail to get default screenSession");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    screenSession->SetScreenRotationLockedFromJs(isLocked);
    TLOGNFI(WmsLogTag::DMS, "isLocked: %{public}u", isLocked);
    return DMError::DM_OK;
}

void ScreenSessionManager::NotifyAndPublishEvent(sptr<DisplayInfo> displayInfo, ScreenId screenId,
    sptr<ScreenSession> screenSession)
{
    if (displayInfo == nullptr || screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "error, displayInfo or screenSession is nullptr");
        return;
    }
    NotifyDisplayChanged(displayInfo, DisplayChangeEvent::UPDATE_ROTATION);
    NotifyScreenChanged(screenSession->ConvertToScreenInfo(), ScreenChangeEvent::UPDATE_ROTATION);
    UpdateDisplayScaleState(screenId);
    std::map<DisplayId, sptr<DisplayInfo>> emptyMap;
    NotifyDisplayStateChange(GetDefaultScreenId(), screenSession->ConvertToDisplayInfo(),
        emptyMap, DisplayStateChangeType::UPDATE_ROTATION);
    std::string identity = IPCSkeleton::ResetCallingIdentity();
    ScreenSessionPublish::GetInstance().PublishDisplayRotationEvent(
        displayInfo->GetScreenId(), displayInfo->GetRotation());
    IPCSkeleton::SetCallingIdentity(identity);
}

void ScreenSessionManager::UpdateScreenDirectionInfo(ScreenId screenId, const ScreenDirectionInfo& directionInfo,
    ScreenPropertyChangeType screenPropertyChangeType, const RRect& bounds)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return;
    }
    if (screenPropertyChangeType == ScreenPropertyChangeType::ROTATION_END) {
        TLOGNFI(WmsLogTag::DMS, "ROTATION_END");
        return;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "fail, cannot find screen %{public}" PRIu64"",
            screenId);
        return;
    }
    float screenComponentRotation = directionInfo.screenRotation_;
    float rotation = directionInfo.rotation_;
    float phyRotation = directionInfo.phyRotation_;

    // Rotation update flow: server → client → server, involving two state changes:
    // 1st change: triggered on server when displayMode is modified;
    // 2nd change: triggered by client after completing the displayMode transition;
    // Due to unkown reason, the response to the 1st change may arrive after the 2nd,
    // causing rotation state inconsistency. A locking mechanism is introduced here to enforce sequential updates.
    std::lock_guard<std::recursive_mutex> lock_info(displayInfoMutex_);
    screenSession->SetPhysicalRotation(phyRotation);
    screenSession->SetScreenComponentRotation(screenComponentRotation);
    screenSession->UpdateRotationOrientation(rotation, GetFoldDisplayMode(), bounds);
    TLOGNFI(WmsLogTag::DMS, "screenId: %{public}" PRIu64 ", rotation: %{public}f, screenComponentRotation: %{public}f",
        screenId, rotation, screenComponentRotation);
}

void ScreenSessionManager::UpdateScreenRotationProperty(ScreenId screenId, const RRect& bounds, float rotation,
    ScreenPropertyChangeType screenPropertyChangeType, bool isSwitchUser)
{
    std::ostringstream oss;
    std::string changeType = TransferPropertyChangeTypeToString(screenPropertyChangeType);
    oss << "screenId: " << screenId << " rotation: " << rotation << " width: " << bounds.rect_.width_ \
        << " height: " << bounds.rect_.height_ << " type: " << changeType;
    screenEventTracker_.RecordBoundsEvent(oss.str());
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "fail, cannot find screen %{public}" PRIu64"", screenId);
        return;
    }
    {
        DmsXcollie dmsXcollie("DMS:UpdateScreenRotationProperty:CacheForRotation", XCOLLIE_TIMEOUT_10S);
        if (screenPropertyChangeType == ScreenPropertyChangeType::ROTATION_BEGIN) {
            // Rs is used to mark the start of the rotation animation
            TLOGNFI(WmsLogTag::DMS, "EnableCacheForRotation");
            RSInterfaces::GetInstance().EnableCacheForRotation();
        } else if (screenPropertyChangeType == ScreenPropertyChangeType::ROTATION_END) {
            // Rs is used to mark the end of the rotation animation
            TLOGNFI(WmsLogTag::DMS, "DisableCacheForRotation");
            RSInterfaces::GetInstance().DisableCacheForRotation();
            HandleResolutionEffectChangeWhenRotate(screenPropertyChangeType, rotation, screenId);
            return;
        } else if (screenPropertyChangeType == ScreenPropertyChangeType::ROTATION_UPDATE_PROPERTY_ONLY ||
            screenPropertyChangeType == ScreenPropertyChangeType::ROTATION_UPDATE_PROPERTY_ONLY_NOT_NOTIFY) {
            sptr<DisplayInfo> displayInfo = screenSession->ConvertToDisplayInfo();
            TLOGNFI(WmsLogTag::DMS, "Update Screen Rotation Property Only");
            {
                std::lock_guard<std::recursive_mutex> lock_info(displayInfoMutex_);
                screenSession->UpdatePropertyOnly(bounds, rotation, GetFoldDisplayMode());
            }
            if (screenPropertyChangeType != ScreenPropertyChangeType::ROTATION_UPDATE_PROPERTY_ONLY_NOT_NOTIFY) {
                NotifyDisplayChanged(displayInfo, DisplayChangeEvent::UPDATE_ROTATION);
                NotifyScreenChanged(screenSession->ConvertToScreenInfo(), ScreenChangeEvent::UPDATE_ROTATION);
            }
            if (!isSwitchUser) {
                screenSession->UpdateDisplayNodeRotation(GetFoldDisplayMode());
            }
            return;
        }
    }
    {
        std::lock_guard<std::recursive_mutex> lock_info(displayInfoMutex_);
        screenSession->UpdatePropertyAfterRotation(bounds, rotation, GetFoldDisplayMode());
    }
    if (g_isPcDevice) {
        sptr<ScreenSession> physicalScreen = GetPhysicalScreenSession(screenSession->GetRSScreenId());
        if (physicalScreen) {
           physicalScreen->UpdatePropertyAfterRotation(bounds, rotation, GetFoldDisplayMode());
        }
        GetStaticAndDynamicSession();
        NotifyScreenModeChange();
    }
    SetFoldDisplayModeAfterRotation(GetFoldDisplayMode());
    SetFirstSCBConnect(false);
    sptr<DisplayInfo> displayInfo = screenSession->ConvertToDisplayInfo();
    NotifyAndPublishEvent(displayInfo, screenId, screenSession);
}

void ScreenSessionManager::NotifyDisplayChanged(sptr<DisplayInfo> displayInfo, DisplayChangeEvent event)
{
    CheckAttributeChange(displayInfo);
    auto task = [=] {
        if (IsConcurrentUser()) {
            ScreenSessionManagerAdapter::GetInstance().OnDisplayChangeForConcurrentUser(displayInfo, event);
        } else {
            ScreenSessionManagerAdapter::GetInstance().OnDisplayChange(displayInfo, event);
        }
    };
    taskScheduler_->PostAsyncTask(task, "NotifyDisplayChanged");
}

void ScreenSessionManager::CheckAttributeChange(sptr<DisplayInfo> displayInfo)
{
    if (displayInfo == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "DisplayInfo is nullptr");
        return;
    }
    DisplayId displayId = displayInfo->GetDisplayId();
    std::vector<std::string> attributes;
    std::lock_guard<std::mutex> lock(lastDisplayInfoMapMutex_);
    if (lastDisplayInfoMap_.find(displayId) == lastDisplayInfoMap_.end()) {
        lastDisplayInfoMap_.insert({displayId, sptr<DisplayInfo>::MakeSptr()});
    }
    auto lastDisplayInfo = lastDisplayInfoMap_[displayId];
    if (lastDisplayInfo == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "LastDisplayInfo of displayId: %{public}" PRIu64 "is nullptr", displayId);
        return;
    }
    GetChangedListenableAttribute(lastDisplayInfo, displayInfo, attributes);
    if (attributes.empty()) {
        TLOGW(WmsLogTag::DMS, "No attribute changed");
        return;
    }
    TLOGD(WmsLogTag::DMS, "has %{public}d attributes changed", (int32_t)attributes.size());

    std::ostringstream oss;
    oss << "current changed attributes:[";
    for (const auto& attribute : attributes) {
        oss << attribute << ",";
    }
    if (attributes.size() == 1 && attributes[0] == "refreshRate") {
        TLOGD(WmsLogTag::DMS, "%{public}s]", oss.str().c_str());
    } else {
        TLOGNFI(WmsLogTag::DMS, "%{public}s]", oss.str().c_str());
    }
    NotifyDisplayAttributeChanged(displayInfo, attributes);
    lastDisplayInfoMap_[displayId] = displayInfo;
}

void ScreenSessionManager::CheckAttributeChangeWithUid(sptr<DisplayInfo> displayInfo, int32_t uid)
{
    if (displayInfo == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "DisplayInfo is nullptr");
        return;
    }
    DisplayId displayId = displayInfo->GetDisplayId();
    sptr<ScreenSession> screenSession = GetScreenSession(displayId);
    HookDisplayInfoByUid(displayInfo, screenSession, uid);

    std::lock_guard<std::mutex> lock(lastDisplayInfoHookMapMutex_);
    if (lastDisplayInfoHookMap_.find(uid) == lastDisplayInfoHookMap_.end() ||
        lastDisplayInfoHookMap_[uid].find(displayId) == lastDisplayInfoHookMap_[uid].end()) {
        lastDisplayInfoHookMap_[uid][displayId] = sptr<DisplayInfo>::MakeSptr();
    }
    auto lastDisplayInfo = lastDisplayInfoHookMap_[uid][displayId];
    if (lastDisplayInfo == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "LastDisplayInfo of displayId: %{public}" PRIu64 "is nullptr", displayId);
        return;
    }
    std::vector<std::string> attributes;
    GetChangedListenableAttribute(lastDisplayInfo, displayInfo, attributes);
    if (attributes.empty()) {
        TLOGNFW(WmsLogTag::DMS, "No attribute changed");
        return;
    }

    std::ostringstream oss;
    oss << "current changed attributes:[";
    for (const auto& attribute : attributes) {
        oss << attribute << ",";
    }
    std::string logStr = oss.str();
    TLOGD(WmsLogTag::DMS, "uid is: %{public}d, %{public}s]", uid, logStr.c_str());

    NotifyDisplayAttributeChanged(displayInfo, attributes, uid);
    lastDisplayInfoHookMap_[uid][displayId] = displayInfo;
}
 
namespace {
bool IsDisplayIdChanged(const sptr<DisplayInfo>& d1, const sptr<DisplayInfo>& d2)
{
    return d1->GetDisplayId() != d2->GetDisplayId();
}

bool IsDisplayNameChanged(const sptr<DisplayInfo>& d1, const sptr<DisplayInfo>& d2)
{
    return d1->GetName() != d2->GetName();
}

bool IsAliveStatusChanged(const sptr<DisplayInfo>& d1, const sptr<DisplayInfo>& d2)
{
    return d1->GetAliveStatus() != d2->GetAliveStatus();
}

bool IsDisplayStateChanged(const sptr<DisplayInfo>& d1, const sptr<DisplayInfo>& d2)
{
    return d1->GetDisplayState() != d2->GetDisplayState();
}

bool IsRefreshRateChanged(const sptr<DisplayInfo>& d1, const sptr<DisplayInfo>& d2)
{
    return d1->GetRefreshRate() != d2->GetRefreshRate();
}

bool IsRotationChanged(const sptr<DisplayInfo>& d1, const sptr<DisplayInfo>& d2)
{
    return d1->GetRotation() != d2->GetRotation();
}

bool IsWidthChanged(const sptr<DisplayInfo>& d1, const sptr<DisplayInfo>& d2)
{
    return d1->GetWidth() != d2->GetWidth();
}

bool IsHeightChanged(const sptr<DisplayInfo>& d1, const sptr<DisplayInfo>& d2)
{
    return d1->GetHeight() != d2->GetHeight();
}

bool IsDisplayOrientationChanged(const sptr<DisplayInfo>& d1, const sptr<DisplayInfo>& d2)
{
    return d1->GetDisplayOrientation() != d2->GetDisplayOrientation();
}

bool IsXDpiChanged(const sptr<DisplayInfo>& d1, const sptr<DisplayInfo>& d2)
{
    return d1->GetXDpi() != d2->GetXDpi();
}

bool IsYDpiChanged(const sptr<DisplayInfo>& d1, const sptr<DisplayInfo>& d2)
{
    return d1->GetYDpi() != d2->GetYDpi();
}

bool IsColorSpacesChanged(const sptr<DisplayInfo>& d1, const sptr<DisplayInfo>& d2)
{
    return d1->GetColorSpaces() != d2->GetColorSpaces();
}

bool IsHdrFormatsChanged(const sptr<DisplayInfo>& d1, const sptr<DisplayInfo>& d2)
{
    return d1->GetHdrFormats() != d2->GetHdrFormats();
}

bool IsAvailableWidthChanged(const sptr<DisplayInfo>& d1, const sptr<DisplayInfo>& d2)
{
    return d1->GetAvailableWidth() != d2->GetAvailableWidth();
}

bool IsAvailableHeightChanged(const sptr<DisplayInfo>& d1, const sptr<DisplayInfo>& d2)
{
    return d1->GetAvailableHeight() != d2->GetAvailableHeight();
}

bool IsScreenShapeChanged(const sptr<DisplayInfo>& d1, const sptr<DisplayInfo>& d2)
{
    return d1->GetScreenShape() != d2->GetScreenShape();
}

bool IsXChanged(const sptr<DisplayInfo>& d1, const sptr<DisplayInfo>& d2)
{
    return d1->GetX() != d2->GetX();
}

bool IsYChanged(const sptr<DisplayInfo>& d1, const sptr<DisplayInfo>& d2)
{
    return d1->GetY() != d2->GetY();
}

bool IsDisplaySourceModeChanged(const sptr<DisplayInfo>& d1, const sptr<DisplayInfo>& d2)
{
    return d1->GetDisplaySourceMode() != d2->GetDisplaySourceMode();
}

bool IsSupportedRefreshRateChanged(const sptr<DisplayInfo>& d1, const sptr<DisplayInfo>& d2)
{
    return d1->GetSupportedRefreshRate() != d2->GetSupportedRefreshRate();
}

bool IsVirtualPixelRatioChanged(const sptr<DisplayInfo>& d1, const sptr<DisplayInfo>& d2)
{
    return d1->GetVirtualPixelRatio() != d2->GetVirtualPixelRatio();
}

using DisplayAttrCompareFunc = bool(*)(const sptr<DisplayInfo>&, const sptr<DisplayInfo>&);
struct DisplayAttributeCompareEntry {
    DisplayAttrCompareFunc compare;
    std::initializer_list<const char*> names;
};

constexpr DisplayAttributeCompareEntry DISPLAY_ATTRIBUTE_COMPARE_ENTRIES[] = {
    {IsDisplayIdChanged, {"id"}},
    {IsDisplayNameChanged, {"name"}},
    {IsAliveStatusChanged, {"alive"}},
    {IsDisplayStateChanged, {"state"}},
    {IsRefreshRateChanged, {"refreshRate"}},
    {IsRotationChanged, {"rotation"}},
    {IsWidthChanged, {"width"}},
    {IsHeightChanged, {"height"}},
    {IsDisplayOrientationChanged, {"orientation"}},
    {IsXDpiChanged, {"xDPI"}},
    {IsYDpiChanged, {"yDPI"}},
    {IsColorSpacesChanged, {"colorSpaces"}},
    {IsHdrFormatsChanged, {"hdrFormats"}},
    {IsAvailableWidthChanged, {"availableWidth"}},
    {IsAvailableHeightChanged, {"availableHeight"}},
    {IsScreenShapeChanged, {"screenShape"}},
    {IsXChanged, {"x"}},
    {IsYChanged, {"y"}},
    {IsDisplaySourceModeChanged, {"sourceMode"}},
    {IsSupportedRefreshRateChanged, {"supportedRefreshRates"}},
    {IsVirtualPixelRatioChanged, {"densityDPI", "densityPixels", "scaledDensity"}},
};
}

void ScreenSessionManager::GetChangedListenableAttribute(sptr<DisplayInfo> displayInfo1, sptr<DisplayInfo> displayInfo2,
    std::vector<std::string>& attributes)
{
    if (displayInfo1 == nullptr || displayInfo2 == nullptr) {
        return;
    }

    for (const auto& entry : DISPLAY_ATTRIBUTE_COMPARE_ENTRIES) {
        if (entry.compare(displayInfo1, displayInfo2)) {
            for (const char* name : entry.names) {
                attributes.emplace_back(name);
            }
        }
    }
}
 
void ScreenSessionManager::NotifyDisplayAttributeChanged(sptr<DisplayInfo> displayInfo,
    const std::vector<std::string>& attributes, int32_t uid)
{
    TLOGD(WmsLogTag::DMS, "called");
    auto task = [=] {
        if (IsConcurrentUser()) {
            DisplayId displayId = displayInfo != nullptr ? displayInfo->GetDisplayId() : DISPLAY_ID_INVALID;
            ScreenSessionManagerAdapter::GetInstance().OnDisplayAttributeChangeForConcurrentUser(
                displayInfo, attributes, displayId, uid);
        } else {
            if (uid != INVALID_UID) {
                ScreenSessionManagerAdapter::GetInstance().OnDisplayAttributeChange(displayInfo, attributes, uid);
            } else {
                ScreenSessionManagerAdapter::GetInstance().OnDisplayAttributeChange(displayInfo, attributes);
            }
        }
    };
    taskScheduler_->PostAsyncTask(task, "NotifyDisplayAttributeChanged");
}

DMError ScreenSessionManager::SetOrientation(ScreenId screenId, Orientation orientation, bool isFromNapi)
{
    return SetOrientationInternal(screenId, orientation, nullptr, isFromNapi);
}

DMError ScreenSessionManager::SetOrientation(ScreenId screenId, Orientation orientation,
    const OrientationOptions& options, bool isFromNapi)
{
    return SetOrientationInternal(screenId, orientation, &options, isFromNapi);
}

DMError ScreenSessionManager::SetOrientationInternal(ScreenId screenId, Orientation orientation,
    const OrientationOptions* options, bool isFromNapi)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied. calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    if (orientation < Orientation::UNSPECIFIED || orientation > Orientation::REVERSE_HORIZONTAL) {
        TLOGNFE(WmsLogTag::DMS, "Set: %{public}u", static_cast<uint32_t>(orientation));
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "Cannot find screen %{public}" PRIu64"", screenId);
        return DMError::DM_ERROR_NULLPTR;
    }
    if (options != nullptr && screenSession->GetScreenProperty().GetScreenTypeInfo() != ScreenTypeInfo::EXTERNAL) {
        TLOGNFE(WmsLogTag::DMS, "Only available in external screen");
        return DMError::DM_ERROR_NULLPTR;
    }
    // just for get orientation test
    screenSession->SetOrientation(orientation);
    if (options == nullptr) {
        screenSession->ScreenOrientationChange(orientation, GetFoldDisplayMode(), isFromNapi);
    } else {
        screenSession->ScreenOrientationChange(orientation, GetFoldDisplayMode(), *options, isFromNapi);
    }
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "ssm:SetOrientation");
    return DMError::DM_OK;
}

bool ScreenSessionManager::SetRotation(ScreenId screenId, Rotation rotationAfter, bool isFromWindow)
{
    TLOGNFI(WmsLogTag::DMS,
        "Enter, screenId: %{public}" PRIu64 ", rotation: %{public}u, isFromWindow: %{public}u,",
        screenId, rotationAfter, isFromWindow);
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "error, cannot get screen with screenId: %{public}" PRIu64, screenId);
        return false;
    }
    if (rotationAfter == screenSession->GetRotation()) {
        TLOGNFE(WmsLogTag::DMS, "rotation not changed. screen %{public}" PRIu64" rotation %{public}u",
            screenId, rotationAfter);
        return false;
    }
    TLOGNFI(WmsLogTag::DMS, "set orientation. rotation %{public}u", rotationAfter);
    screenSession->SetRotation(rotationAfter);
    screenSession->PropertyChange(screenSession->GetScreenProperty(), ScreenPropertyChangeReason::ROTATION);
    NotifyScreenChanged(screenSession->ConvertToScreenInfo(), ScreenChangeEvent::UPDATE_ROTATION);
    NotifyDisplayChanged(screenSession->ConvertToDisplayInfo(), DisplayChangeEvent::UPDATE_ROTATION);
    return true;
}

void ScreenSessionManager::SetSensorSubscriptionEnabled()
{
    isAutoRotationOpen_ = system::GetParameter("persist.display.ar.enabled", "1") == "1";
    if (!isAutoRotationOpen_) {
        TLOGNFE(WmsLogTag::DMS, "autoRotation is not open");
        return;
    }
    DmsXcollie dmsXcollie("DMS:SetSensorSubscriptionEnabled", XCOLLIE_TIMEOUT_10S);
    ScreenSensorConnector::SubscribeRotationSensor();
    TLOGNFI(WmsLogTag::DMS, "subscribe rotation sensor successful");
}

void ScreenSessionManager::SetPostureAndHallSensorEnabled()
{
#if defined(SENSOR_ENABLE) && defined(FOLD_ABILITY_ENABLE)
    if (!g_foldScreenFlag) {
        TLOGNFI(WmsLogTag::DMS, "current device is not fold phone.");
        return;
    }

    DMS::ScreenSensorMgr::GetInstance().RegisterPostureCallback();
    DMS::ScreenSensorMgr::GetInstance().RegisterHallCallback();
    if (FoldScreenStateInternel::IsSingleDisplayPocketFoldDevice() &&
        !FoldScreenSensorManager::GetInstance().GetSensorRegisterStatus()) {
        TLOGNFI(WmsLogTag::DMS, "subscribe hall and posture failed, force change to full screen!");
        TriggerFoldStatusChange(FoldStatus::EXPAND);
    }
    TLOGNFI(WmsLogTag::DMS, "subscribe Posture and Hall sensor successful");
    screenEventTracker_.RecordEvent("Dms subscribe Posture and Hall sensor finished.");
#endif
}

bool ScreenSessionManager::SetRotationFromWindow(Rotation targetRotation)
{
    sptr<DisplayInfo> displayInfo = GetDefaultDisplayInfo();
    if (displayInfo == nullptr) {
        return false;
    }
    return SetRotation(displayInfo->GetScreenId(), targetRotation, true);
}

sptr<SupportedScreenModes> ScreenSessionManager::GetScreenModesByDisplayId(DisplayId displayId)
{
    auto displayInfo = GetDisplayInfoById(displayId);
    if (displayInfo == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "can not get display.");
        return nullptr;
    }
    auto screenInfo = GetScreenInfoById(displayInfo->GetScreenId());
    if (screenInfo == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "can not get screen.");
        return nullptr;
    }
    auto modes = screenInfo->GetModes();
    auto id = screenInfo->GetModeId();
    if (id >= modes.size()) {
        TLOGNFE(WmsLogTag::DMS, "can not get screenMode.");
        return nullptr;
    }
    return modes[id];
}

sptr<ScreenInfo> ScreenSessionManager::GetScreenInfoByDisplayId(DisplayId displayId)
{
    auto displayInfo = GetDisplayInfoById(displayId);
    if (displayInfo == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "can not get displayInfo.");
        return nullptr;
    }
    return GetScreenInfoById(displayInfo->GetScreenId());
}

int ScreenSessionManager::NotifyPowerEventForDualDisplay(DisplayPowerEvent event, EventStatus status,
    PowerStateChangeReason reason)
{
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    if (screenSessionMap_.empty()) {
        TLOGNFE(WmsLogTag::DMS, "[UL_POWER]screenSessionMap is empty");
        return NOTIFY_EVENT_FOR_DUAL_FAILED;
    }
#ifdef FOLD_ABILITY_ENABLE
    // The on/off screen will send a notification based on the number of screens.
    // The dual display device just notify the current screen usage
    if (FoldScreenStateInternel::IsDualDisplayFoldDevice()) {
        ScreenId currentScreenId = foldScreenController_->GetCurrentScreenId();
        auto iter = screenSessionMap_.find(currentScreenId);
        if (iter != screenSessionMap_.end() && iter->second != nullptr) {
            iter->second->PowerStatusChange(event, status, reason);
        }
        return NOTIFY_EVENT_FOR_DUAL_SUCESS;
    }
#endif
    return NO_NEED_NOTIFY_EVENT_FOR_DUAL;
}

bool ScreenSessionManager::NotifyDisplayPowerEvent(DisplayPowerEvent event, EventStatus status,
    PowerStateChangeReason reason)
{
    if (event == DisplayPowerEvent::DISPLAY_ON || event == DisplayPowerEvent::DISPLAY_OFF ||
        event == DisplayPowerEvent::DESKTOP_READY) {
        SetSecondaryDisplayScreenOn(
            event == DisplayPowerEvent::DISPLAY_ON || event == DisplayPowerEvent::DESKTOP_READY);
    }
    bool notifyResult = ScreenSessionManagerAdapter::GetInstance().NotifyDisplayPowerEvent(event, status);
    if (!notifyResult) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER] Agents failed to notify");
        return false;
    }
    auto ret = NotifyPowerEventForDualDisplay(event, status, reason);
    if (ret == NOTIFY_EVENT_FOR_DUAL_FAILED) {
        TLOGNFE(WmsLogTag::DMS, "[UL_POWER]NotifyPowerEventForDualDisplay ret false");
        return false;
    } else if (ret == NOTIFY_EVENT_FOR_DUAL_SUCESS) {
        TLOGD(WmsLogTag::DMS, "[UL_POWER]NotifyPowerEventForDualDisplay ret sucess");
        return true;
    }
    auto screenIds = GetAllScreenIds();
    if (screenIds.empty()) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]no screenID");
        return false;
    }
    auto screenId = screenIds[0];
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "[UL_POWER]Cannot get ScreenSession, screenId: %{public}" PRIu64"", screenId);
        return false;
    }
    screenSession->PowerStatusChange(event, status, reason);
    return true;
}

bool ScreenSessionManager::NotifyDisplayStateChanged(DisplayId id, DisplayState state)
{
    return ScreenSessionManagerAdapter::GetInstance().NotifyDisplayStateChanged(id, state);
}

DMError ScreenSessionManager::GetAllScreenInfos(std::vector<sptr<ScreenInfo>>& screenInfos, bool isNeedUnused)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    std::vector<ScreenId> screenIds = GetAllScreenIds();
    for (auto screenId : screenIds) {
        if (!IsDisplayAccessAllowed(screenId)) {
            TLOGNFE(WmsLogTag::DMS, "current user does not support access screenId: %{public}" PRIu64, screenId);
            continue;
        }
        auto screenInfo = GetScreenInfoById(screenId, isNeedUnused);
        if (screenInfo == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "cannot find screenInfo: %{public}" PRIu64"", screenId);
            continue;
        }
        screenInfos.emplace_back(screenInfo);
    }
    return DMError::DM_OK;
}

std::vector<ScreenId> ScreenSessionManager::GetAllScreenIds() const
{
    std::vector<ScreenId> res;
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (const auto& iter : screenSessionMap_) {
        res.emplace_back(iter.first);
    }
    return res;
}

DMError ScreenSessionManager::GetScreenSupportedColorGamuts(ScreenId screenId,
    std::vector<ScreenColorGamut>& colorGamuts)
{
    TLOGNFI(WmsLogTag::DMS, "ENTER");
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    sptr<ScreenSession> screen = GetScreenSession(screenId);
    if (screen == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "nullptr");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    return screen->GetScreenSupportedColorGamuts(colorGamuts);
}

DMError ScreenSessionManager::GetPixelFormat(ScreenId screenId, GraphicPixelFormat& pixelFormat)
{
    TLOGNFI(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64, screenId);
    if (screenId == SCREEN_ID_INVALID) {
        TLOGNFE(WmsLogTag::DMS, "screenId invalid");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    return screenSession->GetPixelFormat(pixelFormat);
}

DMError ScreenSessionManager::SetPixelFormat(ScreenId screenId, GraphicPixelFormat pixelFormat)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }

    TLOGNFI(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64 ", pixelFormat %{public}d",
        screenId, pixelFormat);
    if (screenId == SCREEN_ID_INVALID) {
        TLOGNFE(WmsLogTag::DMS, "screenId invalid");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    return screenSession->SetPixelFormat(pixelFormat);
}

DMError ScreenSessionManager::GetSupportedHDRFormats(ScreenId screenId,
    std::vector<ScreenHDRFormat>& hdrFormats)
{
    TLOGNFI(WmsLogTag::DMS, "GetSupportedHDRFormats %{public}" PRIu64, screenId);
#ifdef WM_SCREEN_HDR_FORMAT_ENABLE
    sptr<ScreenSession> screen = GetScreenSession(screenId);
    if (screen == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "nullptr");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    return screen->GetSupportedHDRFormats(hdrFormats);
#else
    return DMError::DM_OK;
#endif
}

DMError ScreenSessionManager::GetScreenHDRFormat(ScreenId screenId, ScreenHDRFormat& hdrFormat)
{
#ifdef WM_SCREEN_HDR_FORMAT_ENABLE
    TLOGNFI(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64, screenId);
    if (screenId == SCREEN_ID_INVALID) {
        TLOGNFE(WmsLogTag::DMS, "screenId invalid");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    return screenSession->GetScreenHDRFormat(hdrFormat);
#else
    return DMError::DM_OK;
#endif
}

DMError ScreenSessionManager::SetScreenHDRFormat(ScreenId screenId, int32_t modeIdx)
{
#ifdef WM_SCREEN_HDR_FORMAT_ENABLE
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }

    TLOGNFI(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64 ", modeIdx %{public}d", screenId, modeIdx);
    if (screenId == SCREEN_ID_INVALID) {
        TLOGNFE(WmsLogTag::DMS, "screenId invalid");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    return screenSession->SetScreenHDRFormat(modeIdx);
#else
    return DMError::DM_OK;
#endif
}

DMError ScreenSessionManager::GetSupportedColorSpaces(ScreenId screenId,
    std::vector<GraphicCM_ColorSpaceType>& colorSpaces)
{
    TLOGNFI(WmsLogTag::DMS, "GetSupportedColorSpaces %{public}" PRIu64, screenId);
#ifdef WM_SCREEN_COLOR_SPACE_ENABLE
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "nullptr");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    return screenSession->GetSupportedColorSpaces(colorSpaces);
#else
    return DMError::DM_OK;
#endif
}

DMError ScreenSessionManager::GetScreenColorSpace(ScreenId screenId, GraphicCM_ColorSpaceType& colorSpace)
{
#ifdef WM_SCREEN_COLOR_SPACE_ENABLE
    TLOGNFI(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64, screenId);
    if (screenId == SCREEN_ID_INVALID) {
        TLOGNFE(WmsLogTag::DMS, "screenId invalid");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    return screenSession->GetScreenColorSpace(colorSpace);
#else
    return DMError::DM_OK;
#endif
}

DMError ScreenSessionManager::SetScreenColorSpace(ScreenId screenId, GraphicCM_ColorSpaceType colorSpace)
{
#ifdef WM_SCREEN_COLOR_SPACE_ENABLE
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }

    TLOGNFI(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64 ", colorSpace %{public}d",
        screenId, colorSpace);
    if (screenId == SCREEN_ID_INVALID) {
        TLOGNFE(WmsLogTag::DMS, "screenId invalid");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    return screenSession->SetScreenColorSpace(colorSpace);
#else
    return DMError::DM_OK;
#endif
}

void ScreenSessionManager::AddVirtualScreenDeathRecipient(const sptr<IRemoteObject>& displayManagerAgent,
    ScreenId smsScreenId)
{
    if (deathRecipient_ == nullptr) {
        TLOGNFW(WmsLogTag::DMS, "Create deathRecipient");
        deathRecipient_ =
            new(std::nothrow) AgentDeathRecipient([this](const sptr<IRemoteObject>& agent) { OnRemoteDied(agent); });
    }
    std::lock_guard<std::mutex> lock(screenAgentMapMutex_);
    if (deathRecipient_ != nullptr) {
        auto agIter = screenAgentMap_.find(displayManagerAgent);
        if (agIter == screenAgentMap_.end()) {
            displayManagerAgent->AddDeathRecipient(deathRecipient_);
        }
    }
    screenAgentMap_[displayManagerAgent].emplace_back(smsScreenId);
}

ScreenId ScreenSessionManager::CreateVirtualScreen(VirtualScreenOption option,
    const sptr<IRemoteObject>& displayManagerAgent, DMError* errorCode)
{
    INC_DMS_LABEL(LABEL_CREATE_VIRTUAL_SCREEN);
    DMError err = CheckVirtualScreenPermission();
    if (err == DMError::DM_ERROR_INVALID_PERMISSION) {
        INC_DMS_LABEL(LABEL_CREATE_VIRTUAL_SCREEN_FAIL_INVALID_PERMMISION);
        *errorCode = err;
        return ERROR_ID_NO_PERMISSION;
    } else if (err == DMError::DM_ERROR_NOT_SYSTEM_APP) {
        INC_DMS_LABEL(LABEL_CREATE_VIRTUAL_SCREEN_FAIL_NOT_SYSTEM_APP);
        *errorCode = err;
        return ERROR_ID_NOT_SYSTEM_APP;
    }
    if (option.virtualScreenType_ != VirtualScreenType::SCREEN_RECORDING) {
        ExitCoordination("CreateVirtualScreen(cast)");
    }
    TLOGNFI(WmsLogTag::DMS, "ENTER, virtualScreenType: %{public}u", static_cast<uint32_t>(option.virtualScreenType_));
    if (SessionPermission::IsBetaVersion()) {
        CheckAndSendHiSysEvent("CREATE_VIRTUAL_SCREEN", "hmos.screenrecorder");
    }
    auto clientProxy = GetClientProxy();
    if (clientProxy && option.missionIds_.size() > 0) {
        std::vector<uint64_t> surfaceNodeIds;
        clientProxy->OnGetSurfaceNodeIdsFromMissionIdsChanged(option.missionIds_, surfaceNodeIds);
        option.missionIds_ = FilterMissionIdsBySurfaceNodeIds(option.missionIds_, surfaceNodeIds);
    }
    ScreenId associatedScreenId = GetAssociatedScreenId(option);
    TLOGNFI(WmsLogTag::DMS, "missionID size:%{public}ud, associatedScreenId: %{public}" PRIu64,
        static_cast<uint32_t>(option.missionIds_.size()), associatedScreenId);
    uint32_t width = option.width_;
    uint32_t height = option.height_;
    if (option.renderWidth_ > 0 && option.renderHeight_ > 0) {
        width = option.renderWidth_;
        height = option.renderHeight_;
    }
    RSVirtualScreenOption rsOption;
    rsOption.name = option.name_;
    rsOption.width = width;
    rsOption.height = height;
    rsOption.surface = option.surface_;
    rsOption.associatedScreenId = associatedScreenId;
    rsOption.flags = option.flags_;
    rsOption.whiteList = option.missionIds_;
    rsOption.hdrMode = option.hdrMode_;
    rsOption.scene = option.virtualScreenScene_;
    rsOption.voteMode = option.virtualScreenVoteMode_;
    int32_t rsErrorCode = 0;
    ScreenId rsId = SCREEN_ID_INVALID;
    WM_TP_START(DMS_CREATE_VIRTUAL_SCREEN_RS_CREATE, &rsId);
    rsId = rsInterface_.CreateVirtualScreen(rsOption, &rsErrorCode);
    WM_TP_END;
    if (rsId == SCREEN_ID_INVALID) {
        *errorCode = rsErrorCode == StatusCode::HDR_NOT_SUPPORT ? DMError::DM_ERROR_HDR_NOT_SUPPORT
                                                                : DMError::DM_ERROR_INVALID_PARAM;
        TLOGNFE(WmsLogTag::DMS, "rsId is invalid, rsErrorCode: %{public}d, errorCode: %{public}d",
            rsErrorCode, *errorCode);
        return SCREEN_ID_INVALID;
    }
    TLOGNFW(WmsLogTag::DMS, "rsId: %{public}" PRIu64"", rsId);
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "ssm:CreateVirtualScreen(%s)", option.name_.c_str());
    ScreenId smsScreenId = SCREEN_ID_INVALID;
    
    if (option.screenId_ != -1) {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        if (screenSessionMap_.find(option.screenId_) != screenSessionMap_.end()) {
            TLOGNFE(WmsLogTag::DMS, "screenId_ %{public}d already exists", option.screenId_);
            *errorCode = DMError::DM_ERROR_INVALID_PARAM;
            return SCREEN_ID_INVALID;
        }
        smsScreenId = option.screenId_;
    }
    
    if (!screenIdManager_.ConvertToSmsScreenId(rsId, smsScreenId)) {
        TLOGNFW(WmsLogTag::DMS, "!ConvertToSmsScreenId(rsId, smsScreenId)");
        if (option.screenId_ == -1) {
            smsScreenId = screenIdManager_.CreateAndGetNewScreenId(rsId);
        } else {
            screenIdManager_.CreateScreenId(smsScreenId, rsId);
        }
        auto screenSession = InitVirtualScreen(smsScreenId, rsId, option, associatedScreenId);
        if (screenSession == nullptr) {
            TLOGNFW(WmsLogTag::DMS, "screenSession is nullptr");
            screenIdManager_.DeleteScreenId(smsScreenId);
            *errorCode = DMError::DM_ERROR_NULLPTR;
            return SCREEN_ID_INVALID;
        }
        ApplyVirtualScreenScale(screenSession, option.width_, option.height_, option.renderWidth_, option.renderHeight_);
        screenSession->SetName(option.name_);
        screenSession->SetVirtualScreenType(option.virtualScreenType_);
        screenSession->SetMirrorScreenType(MirrorScreenType::VIRTUAL_MIRROR);
        screenSession->SetSecurity(option.isSecurity_);
        {
            std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
            screenSessionMap_.insert(std::make_pair(smsScreenId, screenSession));
        }
        screenSession->SetVirtualScreenFlag(option.virtualScreenFlag_);
        TLOGNFI(WmsLogTag::DMS, "virtualScreenFlag: %{public}d", option.virtualScreenFlag_);
        screenSession->SetRecordPolicies(option.recordPolicies_);
        TLOGNFI(WmsLogTag::DMS, "recordPolicies size: %{public}d",
            static_cast<uint32_t>(option.recordPolicies_.size()));
        NotifyScreenConnected(screenSession->ConvertToScreenInfo());
        TLOGNFW(WmsLogTag::DMS, "create success. ScreenId: %{public}" PRIu64", rsId: %{public}" PRIu64"",
            smsScreenId, rsId);
        if (displayManagerAgent == nullptr) {
            virtualScreenCount_ = virtualScreenCount_ + 1;
            NotifyCaptureStatusChanged();
            return smsScreenId;
        }
        AddVirtualScreenDeathRecipient(displayManagerAgent, smsScreenId);
    }
    virtualScreenCount_ = virtualScreenCount_ + 1;
    NotifyCaptureStatusChanged();
    SetOptionConfig(smsScreenId, option);
    ReportCreateVirtualScreen(smsScreenId);
    return smsScreenId;
}

ScreenId ScreenSessionManager::GetAssociatedScreenId(const VirtualScreenOption& option)
{
    if (!IsConcurrentUser()) {
        TLOGNFI(WmsLogTag::DMS, "not support mulyi-screen nulti-user");
        return MAIN_SCREEN_ID_DEFAULT;
    }
    auto userId = INVALID_USER_ID;
    if (option.userId_ !=  INVALID_USER_ID){
        userId = option.userId_;
    } else {
        userId = GetUserIdByCallingUid();
    }
    std::shared_ptr<UserInfo> userInfo = nullptr;
    if (userId == INVALID_USER_ID) {
        userId = GetForegroundConcurrentUser(CONTROL_PANEL_PHYSICAL_ID);
        const auto displayUserMap = GetDisplayConcurrentUserMap();
        auto displayIt = displayUserMap.find(CONTROL_PANEL_PHYSICAL_ID);
        if (displayIt == displayUserMap.end()) {
            TLOGNFE(WmsLogTag::DMS, "Can not find CONTROL_PANEL_PHYSICAL_ID in displayConcurrentUserMap");
            return MAIN_SCREEN_ID_DEFAULT;
        }
        const auto &userMap = displayIt->second;
        auto userIt = userMap.find(userId);
        if (userIt == userMap.end()) {
            TLOGNFE(WmsLogTag::DMS, "Can not find userId: %{public}" PRId32, userId);
            return MAIN_SCREEN_ID_DEFAULT;
        }
        userInfo = std::make_shared<UserInfo>(userIt->second);
    } else {
        GetForegroundConcurrentUser(userId, userInfo);
    }
    if (userInfo == nullptr || !userInfo->isForeground) {
        TLOGNFE(WmsLogTag::DMS, "userInfo is nullptr or is not foreground");
        return MAIN_SCREEN_ID_DEFAULT;
    }
    DisplayId displayid = GetUserDisplayId(userId);
    auto displayInfo = GetDisplayInfoById(displayid);
    if (displayInfo == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "displayInfo is nullptr");
        return MAIN_SCREEN_ID_DEFAULT;
    }
    auto associatedScreenId = screenIdManager_.ConvertToRsScreenId(displayInfo->GetScreenId());
    TLOGNFI(WmsLogTag::DMS, "associatedScreenId: %{public}" PRIu64, associatedScreenId);
    return associatedScreenId;
}

void ScreenSessionManager::SetScreenSessionScale(const sptr<ScreenSession>& screenSession,
    float scaleX, float scaleY)
{
    if (scaleX <= 0.0f || scaleY <= 0.0f) {
        TLOGNFI(WmsLogTag::DMS, "scale is invalid");
        return;
    }
    auto screenProperty = screenSession->GetScreenProperty();
    screenProperty.SetCastScaleX(scaleX);
    screenProperty.SetCastScaleY(scaleY);
    screenProperty.SetNeedCastScale(true);
    screenSession->SetScreenProperty(screenProperty);
    TLOGNFI(WmsLogTag::DMS, "screenId:%{public}" PRIu64", scaleX:%{public}f, scaleY:%{public}f",
        screenSession->GetScreenId(), scaleX, scaleY);
    auto displayNode = screenSession->GetDisplayNode();
    if (displayNode != nullptr) {
        displayNode->SetPivot(0.0f, 0.0f);
        displayNode->SetScale(scaleX, scaleY);
        RSTransactionAdapter::FlushImplicitTransaction(screenSession->GetRSUIContext());
    }
}

void ScreenSessionManager::ApplyVirtualScreenScale(const sptr<ScreenSession>& screenSession,
    uint32_t width, uint32_t height, uint32_t renderWidth, uint32_t renderHeight)
{
    if (width != 0 && height != 0) {
        auto scaleX = static_cast<float>(renderWidth) / width;
        auto scaleY = static_cast<float>(renderHeight) / height;
        SetScreenSessionScale(screenSession, scaleX, scaleY);
    }
}

// filter valid missionIds, by dynamic whitelist
std::vector<uint64_t> ScreenSessionManager::FilterMissionIdsBySurfaceNodeIds(const std::vector<uint64_t>& missionIds,
    const std::vector<uint64_t>& surfaceNodeIds)
{
    std::unordered_set<uint64_t> validIds(surfaceNodeIds.begin(), surfaceNodeIds.end());  // unordered_set for fast searching
    std::vector<uint64_t> filteredMissionIds;  // keep valid missionIds
    for (const auto& id : missionIds) {
        if (validIds.find(id) != validIds.end()) {
            TLOGNFI(WmsLogTag::DMS, "validMissionId: %{public}" PRIu64, id);
            filteredMissionIds.push_back(id);
        }
    }
    return filteredMissionIds;
}

bool ScreenSessionManager::RegisterClientDeathListener(sptr<IRemoteObject> reverseDeathAgent)
{
    if (!reverseDeathAgent) {
        TLOGE(WmsLogTag::DMS, "reverseDeathAgent is null");
        return false;
    }
    int32_t pid = IPCSkeleton::GetCallingPid();
    if (SessionPermission::IsSACalling()) {
        TLOGI(WmsLogTag::DMS, "pid: %{public}d is SA calling, return", pid);
        return true;
    }
    // add death callback
    auto reverDeathRecipient = new AgentDeathRecipient([this, reverseDeathAgent]
        (const sptr<IRemoteObject>& agent) { SysCapUtil::RemoveBundleInfo(reverseDeathAgent); });
    SysCapUtil::UpdateBundleInfo(pid, reverseDeathAgent);
    bool result = reverseDeathAgent->AddDeathRecipient(reverDeathRecipient);
    auto bundleInfo = SysCapUtil::GetBundleInfo(pid);
    if (bundleInfo) {
        TLOGI(WmsLogTag::DMS, "pid: %{public}u, bundle name: %{public}s",
            pid, bundleInfo->name_.c_str());
    }
    return result;
}

bool ScreenSessionManager::SetVirtualScreenUser(ScreenId screenId, int32_t userId)
{
    TLOGI(WmsLogTag::DMS, "Input userId: %{public}d", userId);
    std::shared_ptr<UserInfo> userInfo = nullptr;
    if (userId == INVALID_UID) {
        userId = GetUserIdByCallingUid();
    } else {
        GetForegroundConcurrentUser(userId, userInfo);
        if (userInfo == nullptr || userInfo->isForeground == false) {
            TLOGNFE(WmsLogTag::DMS, "invalid params");
            return false;
        }
    }
    TLOGNFI(WmsLogTag::DMS, "Set virtual screenId:%{public}" PRIu64 "to userId: %{public}" PRId32, screenId, userId);
    if (SessionPermission::IsSACalling()) {
        std::lock_guard<std::mutex> lock(saUserVirtualScreensMutex_);
        SAUserVirtualScreens_.push_back(screenId);
    } else {
        std::lock_guard<std::mutex> lock(concurrentUserVirtualScreenMapMutex_);
        concurrentUserVirtualScreenMap_[userId].emplace_back(screenId);
    }
    return true;
}

DMError ScreenSessionManager::SetVirtualScreenSurface(ScreenId screenId, sptr<IBufferProducer> surface)
{
    bool isCallingByThirdParty = Permission::CheckCallingPermission(ACCESS_VIRTUAL_SCREEN_PERMISSION);
    DMError err = CheckVirtualScreenPermission();
    if (err != DMError::DM_OK) {
        return err;
    }
    if (surface == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "surface is null");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "No such screen.");
        return isCallingByThirdParty ? DMError::DM_ERROR_NULLPTR : DMError::DM_ERROR_INVALID_PARAM;
    }
    TLOGNFW(WmsLogTag::DMS, "enter set virtual screen surface");
    ScreenId rsScreenId = SCREEN_ID_INVALID;
    int32_t res = -1;
    if (screenIdManager_.ConvertToRsScreenId(screenId, rsScreenId)) {
        sptr<Surface> pSurface = Surface::CreateSurfaceAsProducer(surface);
        if (pSurface != nullptr) {
            res = rsInterface_.SetVirtualScreenSurface(rsScreenId, pSurface);
        }
    }
    if (res != 0) {
        TLOGNFE(WmsLogTag::DMS, "fail to set virtual screen surface in RenderService");
        return DMError::DM_ERROR_RENDER_SERVICE_FAILED;
    }
    return DMError::DM_OK;
}

DMError ScreenSessionManager::AddVirtualScreenSurface(ScreenId screenId,
    sptr<IBufferProducer> surface, const DMRect& surfaceRegion)
{
    bool isCallingByThirdParty = Permission::CheckCallingPermission(ACCESS_VIRTUAL_SCREEN_PERMISSION);
    DMError err = CheckVirtualScreenPermission();
    if (err != DMError::DM_OK) {
        return err;
    }
    if (surface == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "surface is null");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "No such screen.");
        return isCallingByThirdParty ? DMError::DM_ERROR_NULLPTR : DMError::DM_ERROR_INVALID_PARAM;
    }
    ScreenId rsScreenId = SCREEN_ID_INVALID;
    int32_t res = -1;
    if (screenIdManager_.ConvertToRsScreenId(screenId, rsScreenId)) {
        sptr<Surface> pSurface = Surface::CreateSurfaceAsProducer(surface);
        if (pSurface != nullptr) {
            std::vector<SurfaceRegionConfig> surfaceRegionConfigs;
            RectI region(surfaceRegion.posX_, surfaceRegion.posY_, surfaceRegion.width_, surfaceRegion.height_);
            SurfaceRegionConfig surfaceRegionConfig;
            surfaceRegionConfig.surface = pSurface;
            surfaceRegionConfig.region = region;
            surfaceRegionConfigs.emplace_back(surfaceRegionConfig);
            res = rsInterface_.AddVirtualScreenSurface(rsScreenId, surfaceRegionConfigs);
        }
    }
    if (res != 0) {
        TLOGNFE(WmsLogTag::DMS, "fail to add virtual screen surface in RenderService");
        return DMError::DM_ERROR_RENDER_SERVICE_FAILED;
    }
    return DMError::DM_OK;
}

DMError ScreenSessionManager::RemoveVirtualScreenSurface(ScreenId screenId, sptr<IBufferProducer> surface)
{
    bool isCallingByThirdParty = Permission::CheckCallingPermission(ACCESS_VIRTUAL_SCREEN_PERMISSION);
    DMError err = CheckVirtualScreenPermission();
    if (err != DMError::DM_OK) {
        return err;
    }
    if (surface == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "surface is null");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "No such screen.");
        return isCallingByThirdParty ? DMError::DM_ERROR_NULLPTR : DMError::DM_ERROR_INVALID_PARAM;
    }
    TLOGNFW(WmsLogTag::DMS, "enter remove virtual screen surface, screenId:%{public}" PRIu64, screenId);
    ScreenId rsScreenId = SCREEN_ID_INVALID;
    int32_t res = -1;
    if (screenIdManager_.ConvertToRsScreenId(screenId, rsScreenId)) {
        sptr<Surface> pSurface = Surface::CreateSurfaceAsProducer(surface);
        if (pSurface != nullptr) {
            std::vector<sptr<Surface>> surfaces;
            surfaces.emplace_back(pSurface);
            res = rsInterface_.RemoveVirtualScreenSurface(rsScreenId, surfaces);
        }
    }
    if (res != 0) {
        TLOGNFE(WmsLogTag::DMS, "fail to remove virtual screen surface in RenderService");
        return DMError::DM_ERROR_RENDER_SERVICE_FAILED;
    }
    return DMError::DM_OK;
}


DMError ScreenSessionManager::AddVirtualScreenBlockList(const std::vector<int32_t>& persistentIds)
{
    if (!Permission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling clientName: %{public}s, calling pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    MockSessionManagerService::GetInstance().AddSkipSelfWhenShowOnVirtualScreenList(
        persistentIds, GetUserIdByCallingUid());
    return DMError::DM_OK;
}

DMError ScreenSessionManager::RemoveVirtualScreenBlockList(const std::vector<int32_t>& persistentIds)
{
    if (!Permission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling clientName: %{public}s, calling pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    MockSessionManagerService::GetInstance().RemoveSkipSelfWhenShowOnVirtualScreenList(
        persistentIds, GetUserIdByCallingUid());
    return DMError::DM_OK;
}

DMError ValidateParameters(ScreenId screenId, const std::vector<uint64_t>& missionIds, const char* logPrefix)
{
    if (screenId == INVALID_SCREEN_ID) {
        TLOGE(WmsLogTag::DMS, "%{public}s::screenId is invalid", logPrefix);
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    if (missionIds.empty()) {
        TLOGE(WmsLogTag::DMS, "%{public}s::missionIds is empty", logPrefix);
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    TLOGI(WmsLogTag::DMS, "%{public}s::screenId:%{public}" PRIu64, logPrefix, screenId);
    return DMError::DM_OK;
}

DMError ScreenSessionManager::AddVirtualScreenWhiteList(ScreenId screenId, const std::vector<uint64_t>& missionIds)
{
    if (!Permission::IsSystemCalling()) {
        TLOGE(WmsLogTag::DMS, "Permission Denied! calling clientName: %{public}s, calling pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    auto err = ValidateParameters(screenId, missionIds, "AddWhiteList");
    if (err != DMError::DM_OK) {
        return err;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGE(WmsLogTag::DMS, "screensession is nullptr");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    if (screenSession->GetScreenCombination() != ScreenCombination::SCREEN_MIRROR) {
        TLOGE(WmsLogTag::DMS, "not mirror");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    auto rsId = screenIdManager_.ConvertToRsScreenId(screenId);
    int32_t rsErrCode = rsInterface_.AddVirtualScreenWhiteList(rsId, missionIds);
    TLOGNFI(WmsLogTag::DMS, "AddWhiteList::rsErrCode:%{public}d", rsErrCode);
    return (rsErrCode == static_cast<int32_t>(DMError::DM_OK)) ? DMError::DM_OK : DMError::DM_ERROR_INVALID_PARAM;
}

DMError ScreenSessionManager::RemoveVirtualScreenWhiteList(ScreenId screenId, const std::vector<uint64_t>& missionIds)
{
    if (!Permission::IsSystemCalling()) {
        TLOGE(WmsLogTag::DMS, "Permission Denied! calling clientName: %{public}s, calling pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    auto err = ValidateParameters(screenId, missionIds, "RemoveWhiteList");
    if (err != DMError::DM_OK) {
        return err;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGE(WmsLogTag::DMS, "screensession is nullptr");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    if (screenSession->GetScreenCombination() != ScreenCombination::SCREEN_MIRROR) {
        TLOGE(WmsLogTag::DMS, "not mirror");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    auto rsId = screenIdManager_.ConvertToRsScreenId(screenId);
    int32_t rsErrCode = rsInterface_.RemoveVirtualScreenWhiteList(rsId, missionIds);
    TLOGNFI(WmsLogTag::DMS, "RemoveWhiteList::rsErrCode:%{public}d", rsErrCode);
    return (rsErrCode == static_cast<int32_t>(DMError::DM_OK)) ? DMError::DM_OK : DMError::DM_ERROR_INVALID_PARAM;
}

DMError ScreenSessionManager::SetScreenPrivacyMaskImage(ScreenId screenId,
    const std::shared_ptr<Media::PixelMap>& privacyMaskImg)
{
    if (!Permission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling clientName: %{public}s, calling pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    if (!IsDisplayAccessAllowed(screenId)) {
        TLOGNFE(WmsLogTag::DMS, "current user does not support access screenId: %{public}" PRIu64, screenId);
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "No such screen.");
        return DMError::DM_ERROR_NULLPTR;
    }
    ScreenId rsScreenId = SCREEN_ID_INVALID;
    if (!screenIdManager_.ConvertToRsScreenId(screenId, rsScreenId)) {
        TLOGNFE(WmsLogTag::DMS, "No corresponding rsId.");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    int32_t res = -1;
    if (privacyMaskImg == nullptr) {
        TLOGNFI(WmsLogTag::DMS, "Clearing screen privacy mask image for screenId: %{public}" PRIu64"",
            static_cast<uint64_t>(screenId));
        HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "ssm:SetScreenSecurityMask(%" PRIu64")", screenId);
        res = rsInterface_.SetScreenSecurityMask(rsScreenId, nullptr);
        if (res != 0) {
            TLOGNFE(WmsLogTag::DMS, "Fail to set privacy mask image in RenderService");
            return DMError::DM_ERROR_RENDER_SERVICE_FAILED;
        }
        return DMError::DM_OK;
    }
    TLOGNFI(WmsLogTag::DMS, "Setting screen privacy mask image for screenId: %{public}" PRIu64"",
        static_cast<uint64_t>(screenId));
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "ssm:SetScreenSecurityMask(%" PRIu64")", screenId);
    res = rsInterface_.SetScreenSecurityMask(rsScreenId, privacyMaskImg);
    if (res != 0) {
        TLOGNFE(WmsLogTag::DMS, "Fail to set privacy mask image in RenderService");
        return DMError::DM_ERROR_RENDER_SERVICE_FAILED;
    }
    return DMError::DM_OK;
}

DMError ScreenSessionManager::IsOnboardDisplay(DisplayId displayId, bool& isOnboardDisplay)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    TLOGD(WmsLogTag::DMS, "displayID is %{public}" PRIu64, displayId);
#ifdef FOLD_ABILITY_ENABLE
    ScreenId boardId;
    auto displayInfo = GetDisplayInfoById(displayId);
    if (displayInfo == nullptr) {
        TLOGE(WmsLogTag::DMS, "displayInfo is null");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    if (g_isPcDevice) {
        if (!screenIdManager_.ConvertToRsScreenId(displayInfo->GetScreenId(), boardId)) {
            TLOGE(WmsLogTag::DMS, "no rsid");
            return DMError::DM_ERROR_INVALID_PARAM;
        }
    } else {
        boardId = displayInfo->GetScreenId();
    }
    TLOGD(WmsLogTag::DMS, "boardId %{public}" PRIu64, boardId);
    const auto& boardList = DMS::ProductConfig::GetInstance().GetBoardList();
    bool isBoardListExist = (std::find(boardList.begin(), boardList.end(), boardId) != boardList.end());
    isOnboardDisplay = isBoardListExist;

    std::ostringstream oss;
    for (auto val : boardList) {
        oss << val << " ";
    }
    TLOGD(WmsLogTag::DMS, "boardList [%{public}s], isBoardListExist %{public}s", oss.str().c_str(),
        isBoardListExist ? "true" : "false");
    return DMError::DM_OK;
#endif
    return DMError::DM_OK;
}

DMError ScreenSessionManager::SetVirtualMirrorScreenScaleMode(ScreenId screenId, ScreenScaleMode scaleMode)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "No such screen.");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    ScreenId rsScreenId = SCREEN_ID_INVALID;
    if (!screenIdManager_.ConvertToRsScreenId(screenId, rsScreenId)) {
        TLOGNFE(WmsLogTag::DMS, "No corresponding rsId");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    bool res = rsInterface_.SetVirtualMirrorScreenScaleMode(rsScreenId, scaleMode);
    if (!res) {
        TLOGNFE(WmsLogTag::DMS, "failed in RenderService");
        return DMError::DM_ERROR_RENDER_SERVICE_FAILED;
    }
    return DMError::DM_OK;
}

DMError ScreenSessionManager::SetVirtualMirrorScreenCanvasRotation(ScreenId screenId, bool autoRotate)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "No such screen.");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    TLOGNFW(WmsLogTag::DMS, "enter set virtual mirror screen canvas rotation");
    bool res = false;
    ScreenId rsScreenId = SCREEN_ID_INVALID;
    if (!screenIdManager_.ConvertToRsScreenId(screenId, rsScreenId)) {
        TLOGNFE(WmsLogTag::DMS, "No corresponding rsId");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    res = rsInterface_.SetVirtualMirrorScreenCanvasRotation(rsScreenId, autoRotate);
    if (!res) {
        TLOGNFE(WmsLogTag::DMS, "failed in RenderService");
        return DMError::DM_ERROR_RENDER_SERVICE_FAILED;
    }
    if (FoldScreenStateInternel::IsSecondaryDisplayFoldDevice()) {
        screenSession->SetIsEnableCanvasRotation(autoRotate);
    }
    TLOGNFW(WmsLogTag::DMS, "success");
    return DMError::DM_OK;
}

void UpdatePropertyChangeReason(sptr<ScreenSession> screenSession, ScreenPropertyChangeReason& reason)
{
    if (reason == ScreenPropertyChangeReason::VIRTUAL_SCREEN_RESIZE
        && screenSession->GetDisplaySourceMode() == DisplaySourceMode::EXTEND) {
        reason = ScreenPropertyChangeReason::CHANGE_MODE;
    }
}

DMError ScreenSessionManager::ResizeVirtualScreen(ScreenId screenId, uint32_t width, uint32_t height,
    uint32_t renderWidth, uint32_t renderHeight)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    if (IsConcurrentUser()) {
        int32_t userId = GetUserIdByCallingUid();
        int32_t screenUserId = INVALID_USER_ID;
        GetVirtualScreenUser(screenUserId, screenId);
        if (screenUserId != userId && userId != USER_ID_DEFAULT && screenUserId != INVALID_USER_ID) {
            TLOGE(WmsLogTag::DMS, "Permission denied for user %{public}d to resize screen %{public}" PRIu64,
                userId, screenId);
            return DMError::DM_ERROR_INVALID_PERMISSION;
        }
    }
    TLOGNFW(WmsLogTag::DMS, "screenId: %{public}" PRIu64", width: %{public}u, height: %{public}u.",
        screenId, width, height);
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr || screenSession->GetScreenProperty().GetScreenType() != ScreenType::VIRTUAL) {
        TLOGNFE(WmsLogTag::DMS, "No such screen or not virtual screen.");
        return DMError::DM_ERROR_NULLPTR;
    }
    if (screenSession->GetActiveScreenMode()->width_ == width &&
        screenSession->GetActiveScreenMode()->height_ == height) {
        TLOGNFE(WmsLogTag::DMS, "Target width and height of the screen are the same as the current values");
        return DMError::DM_ERROR_NULLPTR;
    }
    ScreenId rsScreenId = SCREEN_ID_INVALID;
    if (!screenIdManager_.ConvertToRsScreenId(screenId, rsScreenId)) {
        TLOGNFE(WmsLogTag::DMS, "No corresponding rsId");
        return DMError::DM_ERROR_NULLPTR;
    }
    int32_t rsRet = RSERROR_SUCCESS;
    if (renderWidth > 0 && renderHeight > 0) {
        WM_TP_START(DMS_RESIZE_VIRTUAL_SCREEN_RS_RESIZE, &rsRet);
        rsRet = rsInterface_.ResizeVirtualScreen(rsScreenId, renderWidth, renderHeight);
        WM_TP_END;
    } else {
        WM_TP_START(DMS_RESIZE_VIRTUAL_SCREEN_RS_RESIZE, &rsRet);
        rsRet = rsInterface_.ResizeVirtualScreen(rsScreenId, width, height);
        WM_TP_END;
    }
    if (rsRet != RSERROR_SUCCESS) {
        TLOGNFE(WmsLogTag::DMS, "RS side failed in resizing virtual screen, rsRet: %{public}d", rsRet);
        return DMError::DM_ERROR_RENDER_SERVICE_FAILED;
    }
    ApplyVirtualScreenScale(screenSession, width, height, renderWidth, renderHeight);
    screenSession->Resize(width, height);
    ScreenPropertyChangeReason reason = ScreenPropertyChangeReason::VIRTUAL_SCREEN_RESIZE;
    UpdatePropertyChangeReason(screenSession, reason);
    screenSession->PropertyChange(screenSession->GetScreenProperty(), reason);
    return DMError::DM_OK;
}

DMError ScreenSessionManager::DestroyVirtualScreen(ScreenId screenId, bool isCallingByThirdParty)
{
    DMError error = CheckDestroyVirtualScreenPermission(isCallingByThirdParty);
    if (error != DMError::DM_OK) {
        return error;
    }
    if (IsConcurrentUser()) {
        int32_t userId = GetUserIdByCallingUid();
        int32_t screenUserId = INVALID_USER_ID;
        GetVirtualScreenUser(screenUserId, screenId);
        if (screenUserId != userId && userId != USER_ID_DEFAULT && screenUserId != INVALID_USER_ID) {
            TLOGE(WmsLogTag::DMS, "Permission denied for user %{public}d to destroy screen %{public}" PRIu64,
                userId, screenId);
            return DMError::DM_ERROR_INVALID_PERMISSION;
        }
    }
    error = ValidateVirtualScreenId(screenId);
    if (error != DMError::DM_OK) {
        return error;
    }

    TLOGNFW(WmsLogTag::DMS, "start");
    auto screen = GetScreenSession(screenId);
    RecoveryResolutionEffectOnOwnerExit({ screenId });
    OnVirtualScreenChange(screenId, ScreenEvent::DISCONNECTED);
    ScreenId rsScreenId = SCREEN_ID_INVALID;
    screenIdManager_.ConvertToRsScreenId(screenId, rsScreenId);
    RemoveScreenFromAgentMap(screenId);

    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "ssm:DestroyVirtualScreen(%" PRIu64")", screenId);
    ProcessVirtualScreenDestroy(screenId, rsScreenId, screen);

    if (rsScreenId == SCREEN_ID_INVALID) {
        TLOGNFE(WmsLogTag::DMS, "No corresponding rsScreenId");
        return isCallingByThirdParty ? DMError::DM_ERROR_NULLPTR : DMError::DM_ERROR_INVALID_PARAM;
    }
    screenIdManager_.DeleteScreenId(screenId);
    virtualScreenCount_ = virtualScreenCount_ > 0 ? virtualScreenCount_ - 1 : 0;
    NotifyCaptureStatusChanged();
    rsInterface_.RemoveVirtualScreen(rsScreenId);
    ReportDestoryVirtualScreen(rsScreenId);
    return DMError::DM_OK;
}

DMError ScreenSessionManager::DisableMirror(bool disableOrNot)
{
    TLOGNFW(WmsLogTag::DMS, "start %{public}d", disableOrNot);
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    TLOGNFI(WmsLogTag::DMS, "enter %{public}d", disableOrNot);
    if (disableOrNot) {
        std::vector<ScreenId> screenIds;
        auto allScreenIds = GetAllScreenIds();
        for (auto screenId : allScreenIds) {
            auto screen = GetScreenSession(screenId);
            if (screen && screen->GetScreenProperty().GetScreenType() == ScreenType::VIRTUAL) {
                screenIds.push_back(screenId);
            }
        }
        StopMirror(screenIds);
    }
    return DMError::DM_OK;
}

void ScreenSessionManager::MirrorSwitchNotify(ScreenId screenId)
{
    auto mirrorScreen = GetScreenSession(screenId);
    if (mirrorScreen != nullptr) {
        mirrorScreen->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);
        NotifyScreenChanged(mirrorScreen->ConvertToScreenInfo(), ScreenChangeEvent::SCREEN_SWITCH_CHANGE);
    }
}

DMError ScreenSessionManager::DoMakeMirrorConcurrentUserCheck(const ScreenId& mainScreenId,
                                                              std::vector<ScreenId>& mirrorScreenIds)
{
    if (!IsConcurrentUser()) {
        return DMError::DM_OK;
    }
    int32_t userId = GetUserIdByCallingUid();
    std::vector<DisplayId> allDisplayIds;
    std::vector<DisplayId> userRealDisplayIds = GetUserDisplayIds(userId);
    std::vector<DisplayId> userVirtualDisplayIds = GetUserVirtualDisplayIds(userId);
    allDisplayIds.insert(allDisplayIds.end(), userRealDisplayIds.begin(), userRealDisplayIds.end());
    allDisplayIds.insert(allDisplayIds.end(), userVirtualDisplayIds.begin(), userVirtualDisplayIds.end());

    if (std::find(allDisplayIds.begin(), allDisplayIds.end(), mainScreenId) == allDisplayIds.end()) {
        TLOGNFE(WmsLogTag::DMS, "current user does not support access mainScreenId: %{public}" PRIu64, mainScreenId);
        return DMError::DM_ERROR_NULLPTR;
    }
    std::vector<ScreenId> validMirrorScreenIds;
    for (ScreenId screenId : mirrorScreenIds) {
        if (std::find(allDisplayIds.begin(), allDisplayIds.end(), screenId) == allDisplayIds.end()) {
            TLOGNFE(WmsLogTag::DMS, "current user does not support access screenId: %{public}" PRIu64, screenId);
            int32_t screenUserId = INVALID_USER_ID;
            GetVirtualScreenUser(screenUserId, screenId);
            TLOGNFE(
                WmsLogTag::DMS, "screenId: %{public}" PRIu64 "belong to userid: %{public}d", screenId, screenUserId);
            continue;
        }
        validMirrorScreenIds.emplace_back(screenId);
    }
    mirrorScreenIds = validMirrorScreenIds;
    return DMError::DM_OK;
}

DMError ScreenSessionManager::DoMakeMirror(ScreenId mainScreenId, std::vector<ScreenId> mirrorScreenIds,
    DMRect mainScreenRegion, ScreenId& screenGroupId, const RotationOption& rotationOption, bool forceMirror)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    TLOGNFW(WmsLogTag::DMS, "enter!");
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    if (system::GetBoolParameter("persist.edm.disallow_mirror", false)) {
        TLOGNFW(WmsLogTag::DMS, "disabled by edm!");
        return DMError::DM_ERROR_INVALID_PERMISSION;
    }
    if (DoMakeMirrorConcurrentUserCheck(mainScreenId, mirrorScreenIds) != DMError::DM_OK) {
        return DMError::DM_ERROR_NULLPTR;
    }
    TLOGNFW(WmsLogTag::DMS, "mainScreenId :%{public}" PRIu64"", mainScreenId);
    auto allMirrorScreenIds = GetAllValidScreenIds(mirrorScreenIds);
    auto iter = std::find(allMirrorScreenIds.begin(), allMirrorScreenIds.end(), mainScreenId);
    if (iter != allMirrorScreenIds.end()) {
        allMirrorScreenIds.erase(iter);
    }
    auto mainScreen = GetScreenSession(mainScreenId);
    if (mainScreen == nullptr || allMirrorScreenIds.empty()) {
        TLOGNFE(WmsLogTag::DMS, "MakeMirror fail. mainScreen :%{public}" PRIu64", screens size:%{public}u",
            mainScreenId, static_cast<uint32_t>(allMirrorScreenIds.size()));
        return DMError::DM_ERROR_NULLPTR;
    }
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "dms:MakeMirror start");
    TLOGNFI(WmsLogTag::DMS, "make mirror start");
    auto task = [this, allMirrorScreenIds] {
        for (ScreenId screenId : allMirrorScreenIds) {
            OnVirtualScreenChange(screenId, ScreenEvent::DISCONNECTED);
        }
    };
    if (ffrtQueueHelper_ != nullptr) {
        ffrtQueueHelper_->SubmitTaskToHead(task, __func__);
    }
    DMError makeResult = MultiScreenManager::GetInstance().MirrorSwitch(mainScreenId,
        allMirrorScreenIds, mainScreenRegion, screenGroupId, rotationOption, forceMirror);
    if (makeResult != DMError::DM_OK) {
        TLOGNFE(WmsLogTag::DMS, "MakeMirror set mirror failed.");
        return makeResult;
    }
    for (ScreenId screenId : allMirrorScreenIds) {
        MirrorSwitchNotify(screenId);
        auto screenSession = GetScreenSession(screenId);
        if (screenSession != nullptr && mainScreen != nullptr) {
            screenSession->SetDisplayGroupId(mainScreen->GetDisplayGroupId());
            screenSession->SetMainDisplayIdOfGroup(mainScreen->GetMainDisplayIdOfGroup());
        }
    }
    // Re-evaluate the resolution effect after every mirror switch: it applies the effect
    // when the toggle is on for the new target, re-keys it to a physical external that
    // joins while the effect is active (e.g. physical mirror made during an ongoing
    // wireless cast), and recovers when no eligible mirror target remains.
    HandleResolutionEffectChange();
    RegisterCastObserver(allMirrorScreenIds);
    TLOGNFW(WmsLogTag::DMS, "make mirror notify scb end makeResult=%{public}d", makeResult);
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "dms:MakeMirror end");
    return makeResult;
#else
    return DMError::DM_OK;
#endif
}

DMError ScreenSessionManager::MakeMirror(ScreenId mainScreenId, std::vector<ScreenId> mirrorScreenIds,
    ScreenId& screenGroupId, const RotationOption& rotationOption, bool forceMirror)
{
#ifdef FOLD_ABILITY_ENABLE
    if (foldScreenController_ != nullptr && FoldScreenStateInternel::IsSecondaryDisplayFoldDevice()) {
        DMRect mainScreenRegion = DMRect::NONE();
        foldScreenController_->SetMainScreenRegion(mainScreenRegion);
        return DoMakeMirror(mainScreenId, mirrorScreenIds, mainScreenRegion, screenGroupId, rotationOption,
            forceMirror);
    }
#endif
    return DoMakeMirror(mainScreenId, mirrorScreenIds, DMRect::NONE(), screenGroupId, rotationOption, forceMirror);
}

DMError ScreenSessionManager::MakeMirrorForRecord(const std::vector<ScreenId>& mainScreenIds,
    std::vector<ScreenId>& mirrorScreenIds, ScreenId& screenGroupId, const RotationOption& rotationOption)
{
#ifdef FOLD_ABILITY_ENABLE
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    auto realScreenId = SuperFoldPolicy::GetInstance().GetRealScreenId(mainScreenIds);
    TLOGNFI(WmsLogTag::DMS, "realScreenId: %{public}" PRIu64, static_cast<uint64_t>(realScreenId));
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice() && realScreenId != SCREEN_ID_INVALID) {
        DMRect mainScreenRect = SuperFoldPolicy::GetInstance().GetRecordRect(mainScreenIds);
        std::ostringstream oss;
        oss << "Rect: x: " << mainScreenRect.posX_ << 
            "y: " << mainScreenRect.posY_ <<
            "width: " << mainScreenRect.width_ <<
            "height: " << mainScreenRect.height_;
        TLOGNFI(WmsLogTag::DMS, "mainScreenRect: %{public}s", oss.str().c_str());
        auto makeResult = DoMakeMirror(realScreenId, mirrorScreenIds, mainScreenRect, screenGroupId,
            rotationOption);
        if (makeResult == DMError::DM_OK) {
            SuperFoldStateManager::GetInstance().AddMirrorVirtualScreenIds(mirrorScreenIds);
        }
        return makeResult;
    }
    return DMError::DM_ERROR_INVALID_PARAM;
#else
    if (mainScreenIds.size() == 1) {
        return DoMakeMirror(mainScreenIds[0], mirrorScreenIds, DMRect::NONE(), screenGroupId, rotationOption);
    } else {
        return DMError::DM_ERROR_INVALID_PARAM;
    }
#endif
}

DMError ScreenSessionManager::QueryMultiScreenCapture(const std::vector<ScreenId>& displayIdList, DMRect& rect)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    if (GetAllValidDisplayIds(displayIdList).size() != displayIdList.size()) {
        // has invalid screenId in displayIdList
        std::string displayIdListStr = "";
        if (StringUtil::VectorToString(displayIdList, displayIdListStr)) {
            TLOGE(WmsLogTag::DMS, "fail, query invalid display id: %{public}s.", displayIdListStr.c_str());
        }
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    DMError ret = DMError::DM_ERROR_DEVICE_NOT_SUPPORT;
#ifdef FOLD_ABILITY_ENABLE
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        ret = SuperFoldPolicy::GetInstance().QueryMultiScreenCapture(displayIdList, rect);
    }
#endif
    return ret;
}

std::vector<DisplayId> ScreenSessionManager::GetAllValidDisplayIds(const std::vector<DisplayId>& displayIds)
{
    std::vector<DisplayId> allDisplayIds = GetAllDisplayIds();
    std::vector<DisplayId> validDisplayIds{};
    for (auto displayId : displayIds) {
        auto it = std::find(allDisplayIds.begin(), allDisplayIds.end(), displayId);
        if (it == allDisplayIds.end()) {
            continue;
        }
        validDisplayIds.emplace_back(displayId);
    }
    return validDisplayIds;
}

DMError ScreenSessionManager::MakeMirror(ScreenId mainScreenId, std::vector<ScreenId> mirrorScreenIds,
                                         DMRect mainScreenRegion, ScreenId& screenGroupId)
{
    return DoMakeMirror(mainScreenId, mirrorScreenIds, mainScreenRegion, screenGroupId);
}

void ScreenSessionManager::RegisterCastObserver(std::vector<ScreenId>& mirrorScreenIds)
{
    for (ScreenId screenId : mirrorScreenIds) {
        auto screenSession = GetScreenSession(screenId);
        if (GetVirtualScreenFlag(screenId) == VirtualScreenFlag::CAST &&
        screenSession->GetScreenProperty().GetScreenType() == ScreenType::VIRTUAL) {
            {
                std::lock_guard<std::mutex> lock(mirrorScreenIdsMutex_);
                mirrorScreenIds_ = mirrorScreenIds;
            }
            TLOGNFI(WmsLogTag::DMS, "Register Setting cast Observer");
            SettingObserver::UpdateFunc updateFunc = [&](const std::string& key) { SetCastFromSettingData(); };
            ScreenSettingHelper::RegisterSettingCastObserver(DmUtils::wrap_callback(updateFunc));
        }
    }
}

void ScreenSessionManager::SetCastFromSettingData()
{
    bool enable;
    bool ret = ScreenSettingHelper::GetSettingCast(enable);
    if (!ret) {
        TLOGNFW(WmsLogTag::DMS, "get setting cast failed, default enable false");
        enable = false;
    } else {
        TLOGNFI(WmsLogTag::DMS, "get setting cast success, enable: %{public}u", enable);
    }

    std::vector<ScreenId> mirrorScreenIdsCopy;
    {
        std::lock_guard<std::mutex> lock(mirrorScreenIdsMutex_);
        mirrorScreenIdsCopy = mirrorScreenIds_;
    }
    for (ScreenId screenId : mirrorScreenIdsCopy) {
        ScreenId rsScreenId = SCREEN_ID_INVALID;
        if (!screenIdManager_.ConvertToRsScreenId(screenId, rsScreenId)) {
            TLOGNFE(WmsLogTag::DMS, "No corresponding rsId");
            continue;
        }
        rsInterface_.SetCastScreenEnableSkipWindow(rsScreenId, enable);
    }
}

void ScreenSessionManager::RegisterSettingRotationObserver()
{
    TLOGNFI(WmsLogTag::DMS, "start");
    SettingObserver::UpdateFunc updateFunc = [&](const std::string& key) {
        int32_t rotation = -1;
        int32_t screenId = -1;
        if (ScreenSettingHelper::GetSettingRotation(rotation) &&
            ScreenSettingHelper::GetSettingRotationScreenId(screenId)) {
            TLOGNFI(WmsLogTag::DMS, "current dms setting rotation:%{public}d, screenId:%{public}d",
                rotation, screenId);
        } else {
            TLOGNFI(WmsLogTag::DMS, "get current dms setting rotation and screenId failed");
        }
    };
    ScreenSettingHelper::RegisterSettingRotationObserver(DmUtils::wrap_callback(updateFunc));
}

DMError ScreenSessionManager::StopMirror(const std::vector<ScreenId>& mirrorScreenIds)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    std::vector<ScreenId> screenIds;
    if (IsConcurrentUser()) {
        for (ScreenId screenId : mirrorScreenIds) {
            if (!IsDisplayAccessAllowed(screenId)) {
                TLOGNFE(WmsLogTag::DMS, "current user does not support access screenId: %{public}" PRIu64, screenId);
                continue;
            }
            screenIds.emplace_back(screenId);
        }
    } else {
        screenIds = mirrorScreenIds;
    }
    auto allMirrorScreenIds = GetAllValidScreenIds(screenIds);
    if (allMirrorScreenIds.empty()) {
        TLOGNFW(WmsLogTag::DMS, "done. screens' size:%{public}u",
            static_cast<uint32_t>(allMirrorScreenIds.size()));
        return DMError::DM_OK;
    }

    DMError ret = StopScreens(allMirrorScreenIds, ScreenCombination::SCREEN_MIRROR);
    if (ret != DMError::DM_OK) {
        TLOGNFE(WmsLogTag::DMS, "failed.");
        return ret;
    }
    RecoveryResolutionEffectOnOwnerExit(allMirrorScreenIds);
    UnRegisterCastObserver(allMirrorScreenIds);
#ifdef FOLD_ABILITY_ENABLE
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        SuperFoldStateManager::GetInstance().ClearMirrorVirtualScreenIds(screenIds);
    }
#endif
    return DMError::DM_OK;
}

void ScreenSessionManager::UnRegisterCastObserver(std::vector<ScreenId>& mirrorScreenIds)
{
    for (ScreenId screenId : mirrorScreenIds) {
        auto screenSession = GetScreenSession(screenId);
        if (GetVirtualScreenFlag(screenId) == VirtualScreenFlag::CAST &&
        screenSession->GetScreenProperty().GetScreenType() == ScreenType::VIRTUAL) {
            ScreenSettingHelper::UnregisterSettingCastObserver();
        }
    }
}

DMError ScreenSessionManager::StopScreens(const std::vector<ScreenId>& screenIds, ScreenCombination stopCombination)
{
    for (ScreenId screenId : screenIds) {
        TLOGNFW(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64"", screenId);
        auto screen = GetScreenSession(screenId);
        if (screen == nullptr) {
            TLOGNFW(WmsLogTag::DMS, "screen:%{public}" PRIu64" is nullptr", screenId);
            continue;
        }
        sptr<ScreenSessionGroup> screenGroup = GetAbstractScreenGroup(screen->groupSmsId_);
        if (!screenGroup) {
            TLOGNFW(WmsLogTag::DMS, "groupDmsId:%{public}" PRIu64"is not in smsScreenGroupMap_",
                screen->groupSmsId_);
            continue;
        }
        if (screenGroup->combination_ != stopCombination) {
            TLOGNFW(WmsLogTag::DMS, "try to stop screen in another combination");
            continue;
        }
        if (screenGroup->combination_ == ScreenCombination::SCREEN_MIRROR &&
            screen->screenId_ == screenGroup->mirrorScreenId_) {
            TLOGNFW(WmsLogTag::DMS, "try to stop main mirror screen");
            continue;
        }
        bool res = RemoveChildFromGroup(screen, screenGroup);
        if (res) {
            NotifyScreenGroupChanged(screen->ConvertToScreenInfo(), ScreenGroupChangeEvent::REMOVE_FROM_GROUP);
        }
    }
    return DMError::DM_OK;
}

VirtualScreenFlag ScreenSessionManager::GetVirtualScreenFlag(ScreenId screenId)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return VirtualScreenFlag::DEFAULT;
    }
    auto screen = GetScreenSession(screenId);
    if (screen == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screen session null");
        return VirtualScreenFlag::DEFAULT;
    }
    return screen->GetVirtualScreenFlag();
}

DMError ScreenSessionManager::SetVirtualScreenFlag(ScreenId screenId, VirtualScreenFlag screenFlag)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    if (screenFlag < VirtualScreenFlag::DEFAULT || screenFlag >= VirtualScreenFlag::MAX) {
        TLOGNFE(WmsLogTag::DMS, "range error");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    auto screen = GetScreenSession(screenId);
    if (screen == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screen session null");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    screen->SetVirtualScreenFlag(screenFlag);
    return DMError::DM_OK;
}

DMError ScreenSessionManager::SetVirtualScreenRefreshRate(ScreenId screenId, uint32_t refreshInterval)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! clientName: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    TLOGNFW(WmsLogTag::DMS, "screenId: %{public}" PRIu64", refreshInterval:  %{public}u",
        screenId, refreshInterval);
    if (screenId == GetDefaultScreenId()) {
        TLOGNFE(WmsLogTag::DMS, "cannot set refresh rate of main screen id: %{public}" PRIu64, GetDefaultScreenId());
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    if (refreshInterval == 0) {
        TLOGNFE(WmsLogTag::DMS, "refresh interval is 0.");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    auto screenSession = GetScreenSession(screenId);
    auto defaultScreenSession = GetDefaultScreenSession();
    if (screenSession == nullptr || defaultScreenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is null.");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    ScreenId rsScreenId = SCREEN_ID_INVALID;
    if (!screenIdManager_.ConvertToRsScreenId(screenId, rsScreenId)) {
        TLOGNFE(WmsLogTag::DMS, "No corresponding rsId.");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    int32_t res = rsInterface_.SetScreenSkipFrameInterval(rsScreenId, refreshInterval);
    if (res != StatusCode::SUCCESS) {
        TLOGNFE(WmsLogTag::DMS, "rsInterface error: %{public}d", res);
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    // when skipFrameInterval > 10 means the skipFrameInterval is the virtual screen refresh rate
    if (refreshInterval > IRREGULAR_REFRESH_RATE_SKIP_THRETHOLD) {
        screenSession->UpdateRefreshRate(refreshInterval);
        screenSession->SetSupportedRefreshRate({refreshInterval});
    } else {
        screenSession->UpdateRefreshRate(defaultScreenSession->GetRefreshRate() / refreshInterval);
        screenSession->SetSupportedRefreshRate({defaultScreenSession->GetRefreshRate() / refreshInterval});
    }
    NotifyDisplayChanged(screenSession->ConvertToDisplayInfo(), DisplayChangeEvent::UPDATE_REFRESHRATE);
    TLOGNFW(WmsLogTag::DMS, "refreshInterval is %{public}d", refreshInterval);
    return DMError::DM_OK;
}

DMError ScreenSessionManager::VirtualScreenUniqueSwitch(const std::vector<ScreenId>& screenIds,
    const UniqueScreenRotationOptions& rotationOptions)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    TLOGNFW(WmsLogTag::DMS, "enter");
    auto defaultScreen = GetDefaultScreenSession();
    if (!defaultScreen) {
        TLOGNFE(WmsLogTag::DMS, "default screen is nullptr");
        return DMError::DM_ERROR_NULLPTR;
    }
    defaultScreen->groupSmsId_ = 1;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        auto iter = smsScreenGroupMap_.find(defaultScreen->groupSmsId_);
        if (iter != smsScreenGroupMap_.end()) {
            smsScreenGroupMap_.erase(iter);
        }
    }
    // Update the rotation-orientation mapping based on the device form factor
    Rotation rotation = defaultScreen->GetScreenProperty().GetDeviceRotation();
    int32_t orientation = GetDeviceOrientationAPI14(defaultScreen, rotation);
    TLOGD(WmsLogTag::DMS, "default screenSession deviceRotation: %{public}d, orientationAPI14: %{public}d",
        rotation, orientation);
    UniqueScreenRotationOptions modifiedOptions = rotationOptions;
    if (defaultScreen->UpdateRotationOrientationMap(modifiedOptions, static_cast<int32_t>(rotation),
        orientation)) {
        TLOGNFI(WmsLogTag::DMS, "update rotationOrientationMap success");
    } else {
        TLOGNFI(WmsLogTag::DMS, "update rotationOrientationMap failed");
    }

    DMError uniqueSwitchRet = MultiScreenManager::GetInstance().VirtualScreenUniqueSwitch(defaultScreen, screenIds,
        modifiedOptions);
    TLOGNFW(WmsLogTag::DMS, "result: %{public}d", uniqueSwitchRet);
    return uniqueSwitchRet;
#else
    return DMError::DM_OK;
#endif
}

int32_t ScreenSessionManager::GetDeviceOrientationAPI14(sptr<ScreenSession> screenSession, Rotation rotation)
{
    RRect bounds = screenSession->GetScreenProperty().GetBounds();
    DisplayOrientation deviceOrientation =
        screenSession->CalcDeviceOrientationWithBounds(rotation, GetFoldDisplayMode(), bounds);
    return static_cast<int32_t>(deviceOrientation);
}

DMError ScreenSessionManager::MakeUniqueScreen(const std::vector<ScreenId>& screenIds,
    std::vector<DisplayId>& displayIds, const UniqueScreenRotationOptions& rotationOptions)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    TLOGD(WmsLogTag::DMS,
          "rotationOptions passes through, isRotationLocked: %{public}d, rotation: %{public}d",
          rotationOptions.isRotationLocked_, rotationOptions.rotation_);
    bool isCallingByThirdParty = Permission::CheckCallingPermission(ACCESS_VIRTUAL_SCREEN_PERMISSION);
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd() && !isCallingByThirdParty) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    TLOGNFW(WmsLogTag::DMS, "enter!");
    if (screenIds.empty()) {
        TLOGNFE(WmsLogTag::DMS, "screen is empty");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    std::vector<ScreenId> validScreenIds;
    for (auto screenId : screenIds) {
        if (!IsDefaultMirrorMode(screenId)) {
            continue;
        }
        validScreenIds.emplace_back(screenId);
    }
    auto allUniqueScreenIds = GetAllValidScreenIds(validScreenIds);
    if (allUniqueScreenIds.empty()) {
        TLOGNFE(WmsLogTag::DMS, "screenIds is invalid.");
        return DMError::DM_ERROR_NULLPTR;
    }
    ScreenId uniqueScreenId = validScreenIds[0];
    auto uniqueScreen = GetScreenSession(uniqueScreenId);
    if (uniqueScreen != nullptr) {
        if (uniqueScreen->GetSourceMode() == ScreenSourceMode::SCREEN_UNIQUE) {
            TLOGNFW(WmsLogTag::DMS, "make unique ignore");
            return DMError::DM_OK;
        }
        if (isCallingByThirdParty || uniqueScreen->GetName() == "Cooperation" ||
            uniqueScreen->GetName() == "Cooperation-multi" ||
            uniqueScreen->GetName() == "GeneralUniqueScreen") {
            uniqueScreen->SetInnerName("CustomScbScreen");
        }
        return MultiScreenManager::GetInstance().UniqueSwitch(allUniqueScreenIds, displayIds, rotationOptions);
    }
    return DoMakeUniqueScreenOld(allUniqueScreenIds, displayIds, isCallingByThirdParty);
#else
    return DMError::DM_ERROR_DEVICE_NOT_SUPPORT;
#endif
}

DMError ScreenSessionManager::DoMakeUniqueScreenOld(const std::vector<ScreenId>& allUniqueScreenIds,
    std::vector<DisplayId>& displayIds, bool isCallingByThirdParty)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    std::unordered_set<std::shared_ptr<RSUIContext>> rsUIContexts;
    for (auto screenId : allUniqueScreenIds) {
        ScreenId rsScreenId = SCREEN_ID_INVALID;
        bool res = ConvertScreenIdToRsScreenId(screenId, rsScreenId);
        TLOGNFI(WmsLogTag::DMS, "unique screenId: %{public}" PRIu64" rsScreenId: %{public}" PRIu64,
            screenId, rsScreenId);
        if (!res) {
            TLOGNFE(WmsLogTag::DMS, "convert screenId to rsScreenId failed");
            continue;
        }
        auto screenSession = GetScreenSession(screenId);
        if (!screenSession) {
            TLOGNFE(WmsLogTag::DMS, "screen session is nullptr");
            continue;
        }
        displayIds.emplace_back(static_cast<uint64_t>(screenId));
        Rosen::RSDisplayNodeConfig rsConfig;
        rsConfig.screenId = rsScreenId;
        screenSession->CreateDisplayNode(rsConfig);
        screenSession->SetDisplayNodeScreenId(rsScreenId);
        if (isCallingByThirdParty) {
            screenSession->SetInnerName("CustomScbScreen");
        }
        // notify scb to build Screen widget
        OnVirtualScreenChange(screenId, ScreenEvent::CONNECTED);
        rsUIContexts.insert(screenSession->GetRSUIContext());
    }
    TLOGD(WmsLogTag::DMS, "flush data");
    RSTransactionAdapter::FlushImplicitTransaction(rsUIContexts);
    TLOGNFI(WmsLogTag::DMS, "end");
#endif
    return DMError::DM_OK;
}

void ScreenSessionManager::NotifyScreenConnectCompletion(ScreenId screenId)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    TLOGNFI(WmsLogTag::DMS, "ENTER, screenId:%{public}" PRIu64, screenId);
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return;
    }
    MultiScreenManager::GetInstance().NotifyScreenConnectCompletion(screenId);
#endif
}

DMError ScreenSessionManager::MakeExpand(std::vector<ScreenId> screenId,
                                        std::vector<Point> startPoint, ScreenId& screenGroupId)
{
    TLOGNFI(WmsLogTag::DMS, "enter!");
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! pid: %{public}d", IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    if (screenId.empty() || startPoint.empty() || screenId.size() != startPoint.size()) {
        TLOGNFE(WmsLogTag::DMS, "create expand fail, screenId size:%{public}ud,startPoint size:%{public}ud",
            static_cast<uint32_t>(screenId.size()), static_cast<uint32_t>(startPoint.size()));
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    std::map<ScreenId, Point> pointsMap;
    uint32_t size = screenId.size();
    for (uint32_t i = 0; i < size; i++) {
        if (pointsMap.find(screenId[i]) != pointsMap.end()) {
            continue;
        }
        pointsMap[screenId[i]] = startPoint[i];
    }
    ScreenId defaultScreenId = GetDefaultScreenId();
    auto allExpandScreenIds = GetAllValidScreenIds(screenId);
    auto iter = std::find(allExpandScreenIds.begin(), allExpandScreenIds.end(), defaultScreenId);
    if (iter != allExpandScreenIds.end()) {
        allExpandScreenIds.erase(iter);
    }
    if (allExpandScreenIds.empty()) {
        TLOGNFE(WmsLogTag::DMS, "allExpandScreenIds is empty. make expand failed.");
        return DMError::DM_ERROR_NULLPTR;
    }
    std::shared_ptr<RSDisplayNode> rsDisplayNode;
    std::vector<Point> points;
    for (uint32_t i = 0; i < allExpandScreenIds.size(); i++) {
        ScreenId expandScreenId = allExpandScreenIds[i];
        if (pointsMap.find(expandScreenId) == pointsMap.end()) {
            continue;
        }
        points.emplace_back(pointsMap[expandScreenId]);
        rsDisplayNode = GetRSDisplayNodeByScreenId(expandScreenId);
        if (rsDisplayNode != nullptr) {
            SetScreenOffset(expandScreenId, pointsMap[expandScreenId].posX_, pointsMap[expandScreenId].posY_);
        }
    }
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "dms:MakeExpand");
    if (!OnMakeExpand(allExpandScreenIds, points)) {
        return DMError::DM_ERROR_NULLPTR;
    }
    RecoveryResolutionEffectOnOwnerExit(allExpandScreenIds);
    auto screen = GetScreenSession(allExpandScreenIds[0]);
    if (screen == nullptr || GetAbstractScreenGroup(screen->groupSmsId_) == nullptr) {
        return DMError::DM_ERROR_NULLPTR;
    }
    screenGroupId = screen->groupSmsId_;
    return DMError::DM_OK;
}

bool ScreenSessionManager::OnMakeExpand(std::vector<ScreenId> screenId, std::vector<Point> startPoint)
{
    ScreenId defaultScreenId = GetDefaultScreenId();
    TLOGNFI(WmsLogTag::DMS, "defaultScreenId:%{public}" PRIu64"", defaultScreenId);
    auto defaultScreen = GetScreenSession(defaultScreenId);
    if (defaultScreen == nullptr) {
        TLOGNFI(WmsLogTag::DMS, "failed.");
        return false;
    }
    auto group = GetAbstractScreenGroup(defaultScreen->groupSmsId_);
    if (group == nullptr) {
        group = AddToGroupLocked(defaultScreen);
        if (group == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "group is nullptr");
            return false;
        }
        NotifyScreenGroupChanged(defaultScreen->ConvertToScreenInfo(), ScreenGroupChangeEvent::ADD_TO_GROUP);
    }
    bool filterExpandScreen = group->combination_ == ScreenCombination::SCREEN_EXPAND;
    ChangeScreenGroup(group, screenId, startPoint, filterExpandScreen, ScreenCombination::SCREEN_EXPAND);
    TLOGNFI(WmsLogTag::DMS, "success");
    return true;
}

DMError ScreenSessionManager::StopExpand(const std::vector<ScreenId>& expandScreenIds)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    auto allExpandScreenIds = GetAllValidScreenIds(expandScreenIds);
    if (allExpandScreenIds.empty()) {
        TLOGNFI(WmsLogTag::DMS, "done. screens' size:%{public}u",
            static_cast<uint32_t>(allExpandScreenIds.size()));
        return DMError::DM_OK;
    }

    DMError ret = StopScreens(allExpandScreenIds, ScreenCombination::SCREEN_EXPAND);
    if (ret != DMError::DM_OK) {
        TLOGNFE(WmsLogTag::DMS, "stop expand failed.");
        return ret;
    }

    return DMError::DM_OK;
}

bool ScreenSessionManager::ScreenIdManager::ConvertToRsScreenId(ScreenId smsScreenId, ScreenId& rsScreenId) const
{
    std::shared_lock lock(screenIdMapMutex_);
    auto iter = sms2RsScreenIdMap_.find(smsScreenId);
    if (iter == sms2RsScreenIdMap_.end()) {
        return false;
    }
    rsScreenId = iter->second;
    return true;
}

ScreenId ScreenSessionManager::ScreenIdManager::ConvertToRsScreenId(ScreenId screenId) const
{
    ScreenId rsScreenId = SCREEN_ID_INVALID;
    ConvertToRsScreenId(screenId, rsScreenId);
    return rsScreenId;
}

ScreenId ScreenSessionManager::ScreenIdManager::ConvertToSmsScreenId(ScreenId rsScreenId) const
{
    ScreenId smsScreenId = SCREEN_ID_INVALID;
    ConvertToSmsScreenId(rsScreenId, smsScreenId);
    return smsScreenId;
}

bool ScreenSessionManager::ScreenIdManager::ConvertToSmsScreenId(ScreenId rsScreenId, ScreenId& smsScreenId) const
{
    std::shared_lock lock(screenIdMapMutex_);
    auto iter = rs2SmsScreenIdMap_.find(rsScreenId);
    if (iter == rs2SmsScreenIdMap_.end()) {
        return false;
    }
    smsScreenId = iter->second;
    return true;
}

ScreenId ScreenSessionManager::ScreenIdManager::CreateAndGetNewScreenId(ScreenId rsScreenId)
{
    std::unique_lock lock(screenIdMapMutex_);
    ScreenId smsScreenId = smsScreenCount_++;
    TLOGNFI(WmsLogTag::DMS, "screenId: %{public}" PRIu64"", smsScreenId);
    if (sms2RsScreenIdMap_.find(smsScreenId) != sms2RsScreenIdMap_.end()) {
        TLOGNFW(WmsLogTag::DMS, "screenId: %{public}" PRIu64" exit", smsScreenId);
    }
    sms2RsScreenIdMap_[smsScreenId] = rsScreenId;
    if (rsScreenId == SCREEN_ID_INVALID) {
        return smsScreenId;
    }
    if (rs2SmsScreenIdMap_.find(rsScreenId) != rs2SmsScreenIdMap_.end()) {
        TLOGNFW(WmsLogTag::DMS, "rsScreenId: %{public}" PRIu64" exit", rsScreenId);
    }
    rs2SmsScreenIdMap_[rsScreenId] = smsScreenId;
    return smsScreenId;
}

void ScreenSessionManager::ScreenIdManager::CreateScreenId(ScreenId smsScreenId, ScreenId rsScreenId)
{
    std::unique_lock lock(screenIdMapMutex_);
    TLOGNFI(WmsLogTag::DMS, "screenId: %{public}" PRIu64"", smsScreenId);
    if (sms2RsScreenIdMap_.find(smsScreenId) != sms2RsScreenIdMap_.end()) {
        TLOGNFW(WmsLogTag::DMS, "screenId: %{public}" PRIu64" exit", smsScreenId);
    }
    sms2RsScreenIdMap_[smsScreenId] = rsScreenId;
    if (rsScreenId == SCREEN_ID_INVALID) {
        return;
    }
    if (rs2SmsScreenIdMap_.find(rsScreenId) != rs2SmsScreenIdMap_.end()) {
        TLOGNFW(WmsLogTag::DMS, "rsScreenId: %{public}" PRIu64" exit", rsScreenId);
    }
    rs2SmsScreenIdMap_[rsScreenId] = smsScreenId;
}

void ScreenSessionManager::ScreenIdManager::UpdateScreenId(ScreenId rsScreenId, ScreenId smsScreenId)
{
    std::unique_lock lock(screenIdMapMutex_);
    rs2SmsScreenIdMap_[rsScreenId] = smsScreenId;
    sms2RsScreenIdMap_[smsScreenId] = rsScreenId;
    TLOGNFI(WmsLogTag::DMS, "rsScreenId: %{public}" PRIu64" smsScreenId: %{public}" PRIu64"", rsScreenId, smsScreenId);
}

bool ScreenSessionManager::ScreenIdManager::DeleteScreenId(ScreenId smsScreenId)
{
    std::unique_lock lock(screenIdMapMutex_);
    auto iter = sms2RsScreenIdMap_.find(smsScreenId);
    if (iter == sms2RsScreenIdMap_.end()) {
        return false;
    }
    ScreenId rsScreenId = iter->second;
    sms2RsScreenIdMap_.erase(smsScreenId);
    rs2SmsScreenIdMap_.erase(rsScreenId);
    TLOGD(WmsLogTag::DMS, "DeleteScreenId: smsScreenId: %{public}d",static_cast<uint32_t>(smsScreenId));
    return true;
}

bool ScreenSessionManager::ScreenIdManager::HasRsScreenId(ScreenId smsScreenId) const
{
    std::shared_lock lock(screenIdMapMutex_);
    return rs2SmsScreenIdMap_.find(smsScreenId) != rs2SmsScreenIdMap_.end();
}

sptr<ScreenSession> ScreenSessionManager::InitVirtualScreen(ScreenId smsScreenId, ScreenId rsId,
    VirtualScreenOption option, ScreenId associatedScreenId)
{
    TLOGNFI(WmsLogTag::DMS, "Enter");
    auto associatedScreenSession = GetScreenSession(associatedScreenId);
    if (associatedScreenSession == nullptr) {
        TLOGE(WmsLogTag::DMS, "Get screenSession of screenId: %{public}" PRIu64 "failed", associatedScreenId);
        return nullptr;
    }
    ScreenSessionConfig config = {
        .screenId = smsScreenId,
        .rsId = rsId,
        .defaultScreenId = GetDefaultScreenId(),
        .name = option.name_,
        .renderSession = associatedScreenSession->GetRenderSession(),
    };
    sptr<ScreenSession> screenSession =
        new(std::nothrow) ScreenSession(config, ScreenSessionReason::CREATE_SESSION_WITHOUT_DISPLAY_NODE);
    sptr<SupportedScreenModes> info = new(std::nothrow) SupportedScreenModes();
    if (screenSession == nullptr || info == nullptr) {
        TLOGNFI(WmsLogTag::DMS, "new screenSession or info failed");
        screenIdManager_.DeleteScreenId(smsScreenId);
        rsInterface_.RemoveVirtualScreen(rsId);
        return nullptr;
    }
    info->width_ = option.width_;
    info->height_ = option.height_;
    auto defaultScreen = GetScreenSession(GetDefaultScreenId());
    if (defaultScreen != nullptr) {
        info->refreshRate_ = defaultScreen->GetRefreshRate();
        screenSession->UpdateRefreshRate(info->refreshRate_);
        std::vector<uint32_t> virtualRefreshRateVec = {info->refreshRate_};
        screenSession->SetSupportedRefreshRate(std::move(virtualRefreshRateVec));
    }
    screenSession->modes_.emplace_back(info);
    screenSession->activeIdx_ = 0;
    screenSession->SetScreenType(ScreenType::VIRTUAL);
    screenSession->SetScreenTypeInfo(ScreenTypeInfo::VIRTUAL);
    screenSession->SetVirtualPixelRatio(option.density_);
    screenSession->SetIsPcUse(g_isPcDevice ? true : false);
    screenSession->SetDisplayBoundary(RectF(0, 0, option.width_, option.height_), 0);
    screenSession->SetPhyBounds(RectF(0, 0, option.width_, option.height_));
    screenSession->RegisterScreenChangeListener(this);
    screenSession->SetSerialNumber(option.serialNumber_);
    screenSession->SetPhyWidthAndHeight(option.phyWidth_, option.phyHeight_);
    screenSession->SetValidWidth(option.width_);
    screenSession->SetValidHeight(option.height_);
    screenSession->SetRealWidth(option.width_);
    screenSession->SetRealHeight(option.height_);
    screenSession->SetScreenAreaWidth(option.width_);
    screenSession->SetScreenAreaHeight(option.height_);
    InitRotationCorrectionMap(DISPLAYMODE_CORRECTION);
    screenSession->SetRotationCorrectionMap(rotationCorrectionMap_);
    return screenSession;
}

bool ScreenSessionManager::InitAbstractScreenModesInfo(sptr<ScreenSession>& screenSession)
{
    TLOGNFW(WmsLogTag::DMS, "Call rsInterface_ GetScreenSupportedModes");
    ScreenId rsScreenId = screenIdManager_.ConvertToRsScreenId(screenSession->screenId_);
    if (g_isPcDevice && !HasInternalScreen() && rsScreenId == SCREEN_ID_INVALID) {
        TLOGNFW(WmsLogTag::DMS, "convert to rsScreenId failed, fallback to rsId: %{public}" PRIu64,
            screenSession->rsId_);
        rsScreenId = screenSession->rsId_;
    }
    std::vector<RSScreenModeInfo> allModes = rsInterface_.GetScreenSupportedModes(rsScreenId);
    if (allModes.size() == 0) {
        TLOGNFE(WmsLogTag::DMS, "allModes.size() == 0, screenId=%{public}" PRIu64"", screenSession->rsId_);
        return false;
    }
    for (const RSScreenModeInfo& rsScreenModeInfo : allModes) {
        sptr<SupportedScreenModes> info = new(std::nothrow) SupportedScreenModes();
        if (info == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "create SupportedScreenModes failed");
            return false;
        }
        info->id_ = static_cast<uint32_t>(rsScreenModeInfo.GetScreenModeId());
        info->width_ = static_cast<uint32_t>(rsScreenModeInfo.GetScreenWidth());
        info->height_ = static_cast<uint32_t>(rsScreenModeInfo.GetScreenHeight());
        info->refreshRate_ = rsScreenModeInfo.GetScreenRefreshRate();
        screenSession->modes_.push_back(info);
        TLOGNFW(WmsLogTag::DMS, "fill screen idx:%{public}d w/h:%{public}d/%{public}d/%{public}u",
            rsScreenModeInfo.GetScreenModeId(), info->width_, info->height_, info->refreshRate_);
    }
    TLOGNFW(WmsLogTag::DMS, "Call rsInterface_ GetScreenActiveMode");
    int32_t activeModeId = rsInterface_.GetScreenActiveMode(screenSession->rsId_).GetScreenModeId();
    TLOGNFW(WmsLogTag::DMS, "fill screen activeModeId:%{public}d", activeModeId);
    if (static_cast<std::size_t>(activeModeId) >= allModes.size()) {
        TLOGNFE(WmsLogTag::DMS, "activeModeId exceed, screenId=%{public}" PRIu64", activeModeId:%{public}d/%{public}ud",
            screenSession->rsId_, activeModeId, static_cast<uint32_t>(allModes.size()));
        return false;
    }
    screenSession->activeIdx_ = activeModeId;
    return true;
}

sptr<ScreenSession> ScreenSessionManager::InitAndGetScreen(ScreenId rsScreenId)
{
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    ScreenId smsScreenId = screenIdManager_.CreateAndGetNewScreenId(rsScreenId);
    RSScreenCapability screenCapability = rsInterface_.GetScreenCapability(rsScreenId);
    TLOGNFI(WmsLogTag::DMS, "Screen name is %{public}s, phyWidth is %{public}u, phyHeight is %{public}u",
        screenCapability.GetName().c_str(), screenCapability.GetPhyWidth(), screenCapability.GetPhyHeight());
    ScreenSessionConfig config = {
        .screenId = smsScreenId,
        .rsId = rsScreenId,
        .defaultScreenId = GetDefaultScreenId(),
        .name = screenCapability.GetName(),
    };
    sptr<ScreenSession> screenSession =
        new(std::nothrow) ScreenSession(config, ScreenSessionReason::CREATE_SESSION_FOR_VIRTUAL);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession == nullptr.");
        screenIdManager_.DeleteScreenId(smsScreenId);
        return nullptr;
    }
    if (!InitAbstractScreenModesInfo(screenSession)) {
        screenIdManager_.DeleteScreenId(smsScreenId);
        TLOGNFE(WmsLogTag::DMS, "failed.");
        return nullptr;
    }
    TLOGNFI(WmsLogTag::DMS, "screenSessionMap_ add screenId=%{public}" PRIu64"", smsScreenId);
    screenSessionMap_.insert(std::make_pair(smsScreenId, screenSession));
    return screenSession;
}

bool ScreenSessionManager::IsExtendMode()
{
    std::vector<ScreenId> mainVector;
    std::vector<ScreenId> extendVector;
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (const auto& pair : screenSessionMap_) {
        sptr<ScreenSession> session = pair.second;
        if (!session) {
            TLOGNFE(WmsLogTag::DMS, "screenId=%{public}" PRIu64", session is null", pair.first);
            continue;
        }
        if (session->GetScreenCombination() == ScreenCombination::SCREEN_EXTEND) {
            extendVector.push_back(session->GetScreenId());
        }
        if (session->GetScreenCombination() == ScreenCombination::SCREEN_MAIN) {
            mainVector.push_back(session->GetScreenId());
        }
    }
    std::ostringstream oss;
    oss << "main screenId:";
    for (const auto& screenId : mainVector) {
        oss << static_cast<uint64_t>(screenId);
    }
    oss << ", extend screenId:";
    for (const auto& screenId : extendVector) {
        oss << static_cast<uint64_t>(screenId);
    }
    oss << std::endl;
    TLOGNFI(WmsLogTag::DMS, "%{public}s", oss.str().c_str());
    return mainVector.size() > 0 && extendVector.size() > 0;
}

sptr<ScreenSessionGroup> ScreenSessionManager::AddToGroupLocked(sptr<ScreenSession> newScreen, bool isUnique)
{
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    sptr<ScreenSessionGroup> res;
    if (smsScreenGroupMap_.empty()) {
        TLOGNFI(WmsLogTag::DMS, "connect the first screen");
        res = AddAsFirstScreenLocked(newScreen, isUnique);
    } else {
        res = AddAsSuccedentScreenLocked(newScreen);
    }
    return res;
}

sptr<ScreenSessionGroup> ScreenSessionManager::AddAsFirstScreenLocked(sptr<ScreenSession> newScreen, bool isUnique)
{
    ScreenId smsGroupScreenId(1);
    std::ostringstream buffer;
    buffer << "ScreenGroup_" << smsGroupScreenId;
    std::string name = buffer.str();
    // default ScreenCombination is mirror
    isExpandCombination_ = system::GetParameter("persist.display.expand.enabled", "0") == "1";
    sptr<ScreenSessionGroup> screenGroup;
    if (isExpandCombination_) {
        screenGroup = new(std::nothrow) ScreenSessionGroup(smsGroupScreenId,
            SCREEN_ID_INVALID, name, ScreenCombination::SCREEN_EXPAND);
    } else if (isUnique) {
        screenGroup = new(std::nothrow) ScreenSessionGroup(smsGroupScreenId,
            SCREEN_ID_INVALID, name, ScreenCombination::SCREEN_UNIQUE);
    } else {
        screenGroup = new(std::nothrow) ScreenSessionGroup(smsGroupScreenId,
            SCREEN_ID_INVALID, name, ScreenCombination::SCREEN_MIRROR);
    }
    if (screenGroup == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "new ScreenSessionGroup failed");
        screenIdManager_.DeleteScreenId(smsGroupScreenId);
        return nullptr;
    }
    screenGroup->groupSmsId_ = 1;
    Point point;
    if (g_isPcDevice) {
        if (IsExtendMode()) {
            point = {newScreen->GetScreenProperty().GetStartX(), newScreen->GetScreenProperty().GetStartY()};
        }
    }
    if (!screenGroup->AddChild(newScreen, point, GetScreenSession(GetDefaultScreenId()), g_isPcDevice)) {
        TLOGNFE(WmsLogTag::DMS, "fail to add screen to group. screen=%{public}" PRIu64"", newScreen->screenId_);
        screenIdManager_.DeleteScreenId(smsGroupScreenId);
        return nullptr;
    }
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    auto iter = smsScreenGroupMap_.find(smsGroupScreenId);
    if (iter != smsScreenGroupMap_.end()) {
        TLOGNFE(WmsLogTag::DMS, "group screen existed. id=%{public}" PRIu64"", smsGroupScreenId);
        smsScreenGroupMap_.erase(iter);
    }
    smsScreenGroupMap_.insert(std::make_pair(smsGroupScreenId, screenGroup));
    screenGroup->mirrorScreenId_ = newScreen->screenId_;
    TLOGNFI(WmsLogTag::DMS, "connect new group screen, screenId: %{public}" PRIu64", screenGroupId: %{public}" PRIu64", "
        "combination:%{public}u", newScreen->screenId_, smsGroupScreenId,
        newScreen->GetScreenProperty().GetScreenType());
    return screenGroup;
}

sptr<ScreenSessionGroup> ScreenSessionManager::AddAsSuccedentScreenLocked(sptr<ScreenSession> newScreen)
{
    ScreenId defaultScreenId = GetDefaultScreenId();
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    auto iter = screenSessionMap_.find(defaultScreenId);
    if (iter == screenSessionMap_.end()) {
        TLOGNFE(WmsLogTag::DMS, "defaultScreenId:%{public}" PRIu64" is not in screenSessionMap_.",
            defaultScreenId);
        return nullptr;
    }
    auto screen = iter->second;
    auto screenGroupIter = smsScreenGroupMap_.find(screen->groupSmsId_);
    if (screenGroupIter == smsScreenGroupMap_.end()) {
        TLOGNFE(WmsLogTag::DMS, "groupSmsId:%{public}" PRIu64" is not in smsScreenGroupMap_.",
            screen->groupSmsId_);
        return nullptr;
    }
    auto screenGroup = screenGroupIter->second;
    Point point;
    if (screenGroup->combination_ == ScreenCombination::SCREEN_EXPAND) {
        sptr<SupportedScreenModes> activemode = screen->GetActiveScreenMode();
        if (activemode == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "groupSmsId:%{public}" PRIu64" activemode is nullptr",
            screen->groupSmsId_);
            return nullptr;
        } else {
            point = {activemode->width_, 0};
        }
    }
    screenGroup->AddChild(newScreen, point, screen);
    return screenGroup;
}

sptr<ScreenSessionGroup> ScreenSessionManager::RemoveFromGroupLocked(sptr<ScreenSession> screen)
{
    TLOGNFI(WmsLogTag::DMS, "start");
    auto groupSmsId = screen->groupSmsId_;
    sptr<ScreenSessionGroup> screenGroup = GetAbstractScreenGroup(groupSmsId);
    if (!screenGroup) {
        TLOGNFE(WmsLogTag::DMS, "groupSmsId:%{public}" PRIu64"is not in smsScreenGroupMap_.",
            groupSmsId);
        return nullptr;
    }
    if (!RemoveChildFromGroup(screen, screenGroup)) {
        return nullptr;
    }
    return screenGroup;
}

bool ScreenSessionManager::RemoveChildFromGroup(sptr<ScreenSession> screen, sptr<ScreenSessionGroup> screenGroup)
{
    auto rsUIContext = screen ? screen->GetRSUIContext() : nullptr;
    bool res = screenGroup->RemoveChild(screen);
    RSTransactionAdapter::FlushImplicitTransaction(rsUIContext);
    TLOGNFI(WmsLogTag::DMS, "remove child and call flush.");
    if (!res) {
        TLOGNFE(WmsLogTag::DMS, "remove screen:%{public}" PRIu64" failed from screenGroup:%{public}" PRIu64".",
            screen->screenId_, screen->groupSmsId_);
        return false;
    }
    if (screenGroup->GetChildCount() == 0) {
        // Group removed, need to do something.
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        smsScreenGroupMap_.erase(screenGroup->screenId_);
        screenSessionMap_.erase(screenGroup->screenId_);
        TLOGNFE(WmsLogTag::DMS, "screenSessionMap_ remove screen:%{public}" PRIu64, screenGroup->screenId_);
    }
    return true;
}

void ScreenSessionManager::RemoveScreenFromMirrorGroup(ScreenId screenId)
{
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFW(WmsLogTag::DMS, "screen:%{public}" PRIu64 " session not found", screenId);
        return;
    }
    // Scope deliberately limited to virtual screens: only a cast virtual mirror channel can
    // have its mirror established group-managed (MakeMirror) and then be torn down by this
    // non-ChangeScreenGroup path. Physical screens never hit both paths in one flow, so they
    // are left untouched to keep the mode-change behavior for them exactly as before.
    if (screenSession->GetScreenProperty().GetScreenType() != ScreenType::VIRTUAL) {
        return;
    }
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    sptr<ScreenSessionGroup> screenGroup = GetAbstractScreenGroup(screenSession->groupSmsId_);
    if (screenGroup == nullptr || !screenGroup->HasChild(screenId) ||
        screenGroup->GetScreenCombination() != ScreenCombination::SCREEN_MIRROR) {
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "screen:%{public}" PRIu64 " exit mirror group:%{public}" PRIu64,
        screenId, screenSession->groupSmsId_);
    // Group-managed screens (mirror established through ChangeScreenGroup) must complete the
    // group teardown when a non-ChangeScreenGroup path ends their mirror, otherwise the group
    // keeps reporting mirror and consumers reading it (e.g. IsActiveMirrorTarget for virtual
    // screens) see a stale active mirror target. RemoveChild releases the mirror display node;
    // the caller reconfigures it, the same remove-then-reconfigure order ChangeScreenGroup
    // uses when moving a screen out of a mirror group.
    if (RemoveFromGroupLocked(screenSession) != nullptr) {
        NotifyScreenGroupChanged(screenSession->ConvertToScreenInfo(),
            ScreenGroupChangeEvent::REMOVE_FROM_GROUP);
    }
}

DMError ScreenSessionManager::SetMirror(ScreenId screenId, std::vector<ScreenId> screens, DMRect mainScreenRegion,
    const RotationOption& rotationOption, bool forceMirror)
{
    TLOGNFI(WmsLogTag::DMS, "screenId:%{public}" PRIu64"", screenId);
    sptr<ScreenSession> screen = GetScreenSession(screenId);
    if (screen == nullptr || screen->GetScreenCombination() == ScreenCombination::SCREEN_MIRROR) {
        TLOGNFE(WmsLogTag::DMS, "screen is nullptr or screenCommbination is mirror.");
        return DMError::DM_ERROR_NULLPTR;
    }
    screen->groupSmsId_ = 1;
    auto group = GetAbstractScreenGroup(screen->groupSmsId_);
    if (group == nullptr) {
        group = AddToGroupLocked(screen);
        if (group == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "group is nullptr");
            return DMError::DM_ERROR_NULLPTR;
        }
        NotifyScreenGroupChanged(screen->ConvertToScreenInfo(), ScreenGroupChangeEvent::ADD_TO_GROUP);
    }
    Point point;
    std::vector<Point> startPoints;
    startPoints.insert(startPoints.begin(), screens.size(), point);
    bool filterMirroredScreen =
        group->combination_ == ScreenCombination::SCREEN_MIRROR && group->mirrorScreenId_ == screen->screenId_
            && !forceMirror;
    group->mirrorScreenId_ = screen->screenId_;
    ChangeScreenGroup(group, screens, startPoints, filterMirroredScreen, ScreenCombination::SCREEN_MIRROR,
        mainScreenRegion, rotationOption);
    TLOGNFI(WmsLogTag::DMS, "success");
    return DMError::DM_OK;
}

sptr<ScreenSessionGroup> ScreenSessionManager::GetAbstractScreenGroup(ScreenId smsScreenId)
{
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    auto iter = smsScreenGroupMap_.find(smsScreenId);
    if (iter == smsScreenGroupMap_.end()) {
        TLOGNFE(WmsLogTag::DMS, "did not find screen:%{public}" PRIu64"", smsScreenId);
        return nullptr;
    }
    return iter->second;
}

bool ScreenSessionManager::CheckScreenInScreenGroup(sptr<ScreenSession> screen) const
{
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    auto groupSmsId = screen->groupSmsId_;
    auto iter = smsScreenGroupMap_.find(groupSmsId);
    if (iter == smsScreenGroupMap_.end()) {
        TLOGNFE(WmsLogTag::DMS, "groupSmsId:%{public}" PRIu64"is not in smsScreenGroupMap_.", groupSmsId);
        return false;
    }
    sptr<ScreenSessionGroup> screenGroup = iter->second;
    return screenGroup->HasChild(screen->screenId_);
}

void ScreenSessionManager::ChangeScreenGroup(sptr<ScreenSessionGroup> group, const std::vector<ScreenId>& screens,
    const std::vector<Point>& startPoints, bool filterScreen, ScreenCombination combination, DMRect mainScreenRegion,
    const RotationOption& rotationOption)
{
    std::map<ScreenId, bool> removeChildResMap;
    std::vector<ScreenId> addScreens;
    std::vector<Point> addChildPos;
    for (uint64_t i = 0; i != screens.size(); i++) {
        ScreenId screenId = screens[i];
        TLOGNFI(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64"", screenId);
        auto screen = GetScreenSession(screenId);
        if (screen == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screen:%{public}" PRIu64" is nullptr", screenId);
            continue;
        }
        TLOGNFI(WmsLogTag::DMS, "Screen->groupSmsId_: %{public}" PRIu64"", screen->groupSmsId_);
        screen->groupSmsId_ = 1;
        if (!HasSameScreenCastInfo(screen->GetScreenId(), group->mirrorScreenId_, combination)) {
            TLOGNFI(WmsLogTag::DMS, "has not same cast info");
            filterScreen = false;
        }
        if (filterScreen && screen->groupSmsId_ == group->screenId_ && group->HasChild(screen->screenId_)) {
            if (combination != ScreenCombination::SCREEN_MIRROR ||
                (screen->GetMirrorScreenRegion().second == mainScreenRegion &&
                screen->GetScreenCombination() == ScreenCombination::SCREEN_MIRROR)) {
                TLOGNFI(WmsLogTag::DMS, "screen%{public}" PRIu64" already in group", screenId);
                continue;
            }
            TLOGNFI(WmsLogTag::DMS, "Screen: %{public}" PRIu64
                ", apply new region, x:%{public}d y:%{public}d w:%{public}u h:%{public}u", screenId,
                mainScreenRegion.posX_, mainScreenRegion.posY_, mainScreenRegion.width_, mainScreenRegion.height_);
        }
        if (CheckScreenInScreenGroup(screen)) {
            NotifyDisplayDestroy(screenId);
        }
        auto originGroup = RemoveFromGroupLocked(screen);
        addChildPos.emplace_back(startPoints[i]);
        removeChildResMap[screenId] = originGroup != nullptr;
        addScreens.emplace_back(screenId);
        if (combination == ScreenCombination::SCREEN_MIRROR) {
            ChangeMirrorScreenConfig(group, mainScreenRegion, screen);
        }
        NotifyScreenChanged(screen->ConvertToScreenInfo(), ScreenChangeEvent::SCREEN_SOURCE_MODE_CHANGE);
        NotifyDisplayChanged(screen->ConvertToDisplayInfo(), DisplayChangeEvent::SOURCE_MODE_CHANGED);
        SetScreenCastInfo(screen->GetScreenId(), group->mirrorScreenId_, combination);
    }
    group->combination_ = combination;
    AddScreenToGroup(group, addScreens, addChildPos, removeChildResMap, rotationOption);
}

void ScreenSessionManager::ChangeMirrorScreenConfig(const sptr<ScreenSessionGroup>& group,
        const DMRect& mainScreenRegion, sptr<ScreenSession>& screen)
{
    if (screen == nullptr) {
        return;
    }
    auto screenId = screen->GetScreenId();
    if (group == nullptr) {
        return;
    }
    auto mirrorScreenId = group->mirrorScreenId_;
    ScreenId rsScreenId = SCREEN_ID_INVALID;
    if (!ConvertScreenIdToRsScreenId(screenId, rsScreenId)) {
        TLOGNFE(WmsLogTag::DMS, "Screen: %{public}" PRIu64" convert to rs id failed", mirrorScreenId);
        return;
    }
    screen->SetMirrorScreenRegion(rsScreenId, mainScreenRegion);
    screen->SetIsPhysicalMirrorSwitch(false);
    IsEnableRegionRotation(screen);
    TLOGNFI(WmsLogTag::DMS, "Screen: %{public}" PRIu64" mirror to %{public}"
        PRIu64" with region, x:%{public}d y:%{public}d w:%{public}u h:%{public}u",
        screenId, mirrorScreenId, mainScreenRegion.posX_, mainScreenRegion.posY_,
        mainScreenRegion.width_, mainScreenRegion.height_);
}

bool ScreenSessionManager::HasSameScreenCastInfo(ScreenId screenId,
    ScreenId castScreenId, ScreenCombination screenCombination)
{
    std::shared_lock<std::shared_mutex> lock(screenCastInfoMapMutex_);
    auto iter = screenCastInfoMap_.find(screenId);
    if (iter != screenCastInfoMap_.end() && iter->second.first == castScreenId &&
        iter->second.second == screenCombination) {
        return true;
    }
    return false;
}

void ScreenSessionManager::SetScreenCastInfo(ScreenId screenId,
    ScreenId castScreenId, ScreenCombination screenCombination)
{
    std::unique_lock<std::shared_mutex> lock(screenCastInfoMapMutex_);
    screenCastInfoMap_.insert_or_assign(screenId, std::make_pair(castScreenId, screenCombination));
    TLOGNFI(WmsLogTag::DMS,
        "screenId:%{public}" PRIu64 ",castScreenId:%{public}" PRIu64 ",screenCombination:%{public}d",
        screenId, castScreenId, screenCombination);
}

void ScreenSessionManager::RemoveScreenCastInfo(ScreenId screenId)
{
    std::unique_lock<std::shared_mutex> lock(screenCastInfoMapMutex_);
    auto iter = screenCastInfoMap_.find(screenId);
    if (iter == screenCastInfoMap_.end()) {
        return;
    }
    screenCastInfoMap_.erase(iter);
    TLOGNFI(WmsLogTag::DMS, "screenId:%{public}" PRIu64 "", screenId);
}

void ScreenSessionManager::IsEnableRegionRotation(sptr<ScreenSession> screenSession)
{
    if (!FoldScreenStateInternel::IsSecondaryDisplayFoldDevice()) {
        screenSession->SetIsEnableRegionRotation(false);
        TLOGNFI(WmsLogTag::DMS, "Region rotation is not supported");
        return;
    }
    if (screenSession->GetName() == "screen_capture_file" || screenSession->GetName() == "screen_capture") {
        screenSession->SetIsEnableRegionRotation(false);
    } else {
        screenSession->SetIsEnableRegionRotation(true);
    }
    TLOGNFI(WmsLogTag::DMS, "Screen session name: %{public}s", screenSession->GetName().c_str());
}

void ScreenSessionManager::AddScreenToGroup(sptr<ScreenSessionGroup> group,
    const std::vector<ScreenId>& addScreens, const std::vector<Point>& addChildPos,
    std::map<ScreenId, bool>& removeChildResMap, const RotationOption& rotationOption)
{
    std::vector<sptr<ScreenInfo>> addToGroup;
    std::vector<sptr<ScreenInfo>> removeFromGroup;
    std::vector<sptr<ScreenInfo>> changeGroup;
    for (uint64_t i = 0; i != addScreens.size(); i++) {
        ScreenId screenId = addScreens[i];
        sptr<ScreenSession> screen = GetScreenSession(screenId);
        if (screen == nullptr) {
            continue;
        }
        Point expandPoint = addChildPos[i];
        TLOGNFI(WmsLogTag::DMS, "screenId: %{public}" PRIu64", Point: %{public}d, %{public}d",
            screen->screenId_, expandPoint.posX_, expandPoint.posY_);
        bool addChildRes = group->AddChild(screen, expandPoint, GetScreenSession(group->mirrorScreenId_),
            false, rotationOption);
        if (removeChildResMap[screenId] && addChildRes) {
            changeGroup.emplace_back(screen->ConvertToScreenInfo());
            TLOGD(WmsLogTag::DMS, "changeGroup");
        } else if (removeChildResMap[screenId]) {
            TLOGD(WmsLogTag::DMS, "removeChild");
            removeFromGroup.emplace_back(screen->ConvertToScreenInfo());
        } else if (addChildRes) {
            TLOGD(WmsLogTag::DMS, "AddChild");
            addToGroup.emplace_back(screen->ConvertToScreenInfo());
        } else {
            TLOGD(WmsLogTag::DMS, "default, AddChild failed");
        }
        NotifyDisplayCreate(screen->ConvertToDisplayInfo());
    }

    NotifyScreenGroupChanged(removeFromGroup, ScreenGroupChangeEvent::REMOVE_FROM_GROUP);
    NotifyScreenGroupChanged(changeGroup, ScreenGroupChangeEvent::CHANGE_GROUP);
    NotifyScreenGroupChanged(addToGroup, ScreenGroupChangeEvent::ADD_TO_GROUP);
}

void ScreenSessionManager::RemoveVirtualScreenFromGroup(std::vector<ScreenId> screens)
{
    TLOGNFW(WmsLogTag::DMS, "enter!");
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return;
    }
    if (screens.empty()) {
        return;
    }
    std::vector<sptr<ScreenInfo>> removeFromGroup;
    for (ScreenId screenId : screens) {
        auto screen = GetScreenSession(screenId);
        if (screen == nullptr || screen->GetScreenProperty().GetScreenType() != ScreenType::VIRTUAL) {
            continue;
        }
        auto originGroup = GetAbstractScreenGroup(screen->groupSmsId_);
        if (originGroup == nullptr) {
            continue;
        }
        if (!originGroup->HasChild(screenId)) {
            continue;
        }
        RemoveFromGroupLocked(screen);
        removeFromGroup.emplace_back(screen->ConvertToScreenInfo());
    }
    NotifyScreenGroupChanged(removeFromGroup, ScreenGroupChangeEvent::REMOVE_FROM_GROUP);
}

const std::shared_ptr<RSDisplayNode> ScreenSessionManager::GetRSDisplayNodeByScreenId(ScreenId smsScreenId) const
{
    static std::shared_ptr<RSDisplayNode> notFound = nullptr;
    sptr<ScreenSession> screen = GetScreenSession(smsScreenId);
    if (screen == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screen == nullptr!");
        return notFound;
    }
    if (screen->GetDisplayNode() == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "displayNode_ == nullptr!");
        return notFound;
    }
    TLOGNFI(WmsLogTag::DMS, "screen: %{public}" PRIu64", nodeId: %{public}" PRIu64" ",
        screen->screenId_, screen->GetDisplayNode()->GetId());
    return screen->GetDisplayNode();
}

std::shared_ptr<RSDisplayNode> ScreenSessionManager::GetDisplayNodeByDisplayId(DisplayId displayId)
{
    std::shared_ptr<RSDisplayNode> displayNode = nullptr;
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (auto sessionIt : screenSessionMap_) {
        auto screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr!");
            continue;
        }
        sptr<DisplayInfo> displayInfo = screenSession->ConvertToDisplayInfo();
        if (displayInfo == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "displayInfo is nullptr!");
            continue;
        }
        if (displayId == displayInfo->GetDisplayId()) {
            if (sessionIt.first == SCREEN_ID_INVALID) {
                TLOGNFE(WmsLogTag::DMS, "screenId is invalid!");
                continue;
            }
            displayNode = screenSession->GetDisplayNode();
            break;
        }
    }
    return displayNode;
}

bool ScreenSessionManager::IsFakeDisplayExist()
{
#ifdef FOLD_ABILITY_ENABLE
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice() &&
        SuperFoldPolicy::GetInstance().IsFakeDisplayExist()) {
        return true;
    }
#endif
    return false;
}

std::shared_ptr<Media::PixelMap> ScreenSessionManager::GetScreenSnapshot(DisplayId displayId, bool isUseDma,
    bool isCaptureFullOfScreen, const std::vector<NodeId>& surfaceNodesList, SnapshotScaleInfo scaleInfo)
{
    DisplayId realDisplayId = displayId;
#ifdef FOLD_ABILITY_ENABLE
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice() && displayId == DISPLAY_ID_FAKE) {
        if (!SuperFoldPolicy::GetInstance().IsFakeDisplayExist()) {
            TLOGNFE(WmsLogTag::DMS, "fake display is not exist!");
            return nullptr;
        }
        realDisplayId = 0;
    }
#endif
    TLOGNFW(WmsLogTag::DMS, "dma=%{public}d, dId:%{public}" PRIu64 ", calling:%{public}s, pid:%{public}d",
        isUseDma, realDisplayId, SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
    std::shared_ptr<RSDisplayNode> displayNode = GetDisplayNodeByDisplayId(realDisplayId);
    if (displayNode == nullptr || displayNode->GetRSUIContext() == nullptr ||
        displayNode->GetRSUIContext()->GetRSRenderInterface() == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "displayNode is null!");
        return nullptr;
    }
    std::shared_ptr<SurfaceCaptureFuture> callback = std::make_shared<SurfaceCaptureFuture>();
    RSSurfaceCaptureConfig config;
    config.isHdrCapture = false;
    config.useDma = isUseDma;
#ifdef FOLD_ABILITY_ENABLE
    config.scaleX = scaleInfo.scaleX;
    config.scaleY = scaleInfo.scaleY;
    config.mainScreenRect = scaleInfo.rect;
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice() &&
        SuperFoldPolicy::GetInstance().IsNeedSetSnapshotRect(displayId) &&
        (config.mainScreenRect.right_ == 0 || config.mainScreenRect.bottom_ == 0)) {
        config.mainScreenRect = SuperFoldPolicy::GetInstance().GetSnapshotRect(displayId, isCaptureFullOfScreen);
    }
#endif
    config.blackList = surfaceNodesList;
    if (surfaceNodesList.size() > 0) {
        TLOGNFI(WmsLogTag::DMS, "Snapshot filtering surfaceNodesList surfaceNodes, size:%{public}ud",
            static_cast<uint32_t>(surfaceNodesList.size()));
    }

    bool ret = displayNode->GetRSUIContext()->GetRSRenderInterface()->TakeSurfaceCapture(displayNode, callback, config);
    if (!ret) {
        TLOGNFE(WmsLogTag::DMS, "TakeSurfaceCapture failed");
        return nullptr;
    }
    std::shared_ptr<Media::PixelMap> screenshot = callback->GetResult(GET_HDR_PIXELMAP_TIMEOUT);  // wait for <= 2000ms
    if (screenshot == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "Failed to get pixelmap from RS, return nullptr!");
    } else {
        TLOGD(WmsLogTag::DMS, "Sucess to get pixelmap from RS!");
    }
    // notify dm listener
    sptr<ScreenshotInfo> snapshotInfo = new ScreenshotInfo();
    snapshotInfo->SetTrigger(SysCapUtil::GetClientName());
    snapshotInfo->SetDisplayId(displayId);
    OnScreenshot(snapshotInfo);
    return screenshot;
}

std::vector<std::shared_ptr<Media::PixelMap>> ScreenSessionManager::GetScreenHDRSnapshot(
    DisplayId displayId, bool isUseDma, bool isCaptureFullOfScreen, const std::vector<NodeId>& surfaceNodesList,
    DisplayIntentType displayIntent)
{
    DisplayId realDisplayId = displayId;
#ifdef FOLD_ABILITY_ENABLE
    static bool isSuperFoldDisplayDevice = FoldScreenStateInternel::IsSuperFoldDisplayDevice();
    if (isSuperFoldDisplayDevice && displayId == DISPLAY_ID_FAKE) {
        if (!SuperFoldPolicy::GetInstance().IsFakeDisplayExist()) {
            TLOGNFE(WmsLogTag::DMS, "fake display is not exist!");
            return {nullptr, nullptr};
        }
        realDisplayId = 0;
    }
#endif
    std::shared_ptr<RSDisplayNode> displayNode = GetDisplayNodeByDisplayId(realDisplayId);
    if (displayNode == nullptr || displayNode->GetRSUIContext() == nullptr ||
        displayNode->GetRSUIContext()->GetRSRenderInterface() == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "displayNode is null!");
        return {nullptr, nullptr};
    }
    std::shared_ptr<SurfaceCaptureFuture> callback = std::make_shared<SurfaceCaptureFuture>();
    RSSurfaceCaptureConfig config;
    config.isHdrCapture = true;
    config.useDma = isUseDma;
    config.displayIntent = static_cast<DisplayIntent>(displayIntent);
    TLOGNFI(WmsLogTag::DMS, "take surface capture with dma=%{public}d, calling:%{public}s, pid:%{public}d",
            isUseDma, SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
#ifdef FOLD_ABILITY_ENABLE
    if (foldScreenController_ != nullptr && FoldScreenStateInternel::IsSecondaryDisplayFoldDevice()) {
        config.mainScreenRect = foldScreenController_->GetScreenSnapshotRect();
    }
    if (isSuperFoldDisplayDevice && SuperFoldPolicy::GetInstance().IsNeedSetSnapshotRect(displayId)) {
        config.mainScreenRect = SuperFoldPolicy::GetInstance().GetSnapshotRect(displayId, isCaptureFullOfScreen);
    }
#endif
    config.blackList = surfaceNodesList;
    if (surfaceNodesList.size() > 0) {
        TLOGNFI(WmsLogTag::DMS, "Snapshot filter, size:%{public}ud", static_cast<uint32_t>(surfaceNodesList.size()));
    }
    bool ret = displayNode->GetRSUIContext()->GetRSRenderInterface()->TakeSurfaceCapture(displayNode, callback, config);
    if (!ret) {
        TLOGNFE(WmsLogTag::DMS, "TakeSurfaceCapture failed");
        return {nullptr, nullptr};
    }
    // wait for <= 2000ms
    std::vector<std::shared_ptr<Media::PixelMap>> screenshotVec = callback->GetHDRResult(GET_HDR_PIXELMAP_TIMEOUT);
    if (screenshotVec.size() != PIXMAP_VECTOR_SIZE || screenshotVec[0] == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "Failed to get pixelmap vector from RS, return nullptr!");
        return {nullptr, nullptr};
    }
    // notify dm listener
    sptr<ScreenshotInfo> snapshotInfo = new ScreenshotInfo();
    snapshotInfo->SetTrigger(SysCapUtil::GetClientName());
    snapshotInfo->SetDisplayId(displayId);
    OnScreenshot(snapshotInfo);
    return screenshotVec;
}

bool ScreenSessionManager::CheckSavePermission(bool& isUserSave)
{
    if (SessionPermission::IsShellCall()) {
        return true;
    }
    if (Permission::CheckCallingPermission(CUSTOM_SCREEN_CAPTURE_PERMISSION)) {
        TLOGD(WmsLogTag::DMS, "user_grant permission");
        isUserSave = true;
        return true;
    }
    if (!Permission::IsSystemCalling()) {
        return false;
    }
    if (Permission::CheckCallingPermission(SCREEN_CAPTURE_PERMISSION) ||
        Permission::CheckCallingPermission(CUSTOM_SCREEN_RECORDING_PERMISSION)) {
        return true;
    }
    return false;
}

std::shared_ptr<Media::PixelMap> ScreenSessionManager::GetDisplaySnapshot(DisplayId displayId,
    DmErrorCode* errorCode, bool isUseDma, bool isCaptureFullOfScreen)
{
    TLOGD(WmsLogTag::DMS, "enter!");
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsShellCall() &&
        !Permission::CheckCallingPermission(CUSTOM_SCREEN_CAPTURE_PERMISSION) && errorCode) {
        *errorCode = DmErrorCode::DM_ERROR_NOT_SYSTEM_APP;
        return nullptr;
    }
    if (system::GetBoolParameter("persist.edm.disallow_screenshot", false) && errorCode) {
        TLOGNFI(WmsLogTag::DMS, "snapshot disabled by edm!");
        *errorCode = DmErrorCode::DM_ERROR_NO_PERMISSION;
        return nullptr;
    }
    if (!IsDisplayAccessAllowed(displayId)) {
        TLOGNFE(WmsLogTag::DMS, "current user does not support access displayId: %{public}" PRIu64, displayId);
        return nullptr;
    }
    if (displayId == DISPLAY_ID_FAKE && !IsFakeDisplayExist() && errorCode) {
        *errorCode = DmErrorCode::DM_ERROR_INVALID_SCREEN;
        TLOGNFE(WmsLogTag::DMS, "fake display not exist!");
        return nullptr;
    }
    bool isUserSave = false;
    if (CheckSavePermission(isUserSave)) {
        HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "ssm:GetDisplaySnapshot(%" PRIu64")", displayId);
        auto res = GetScreenSnapshot(displayId, isUseDma, isCaptureFullOfScreen);
        if (isUserSave) {
            AddPermissionUsedRecord(CUSTOM_SCREEN_CAPTURE_PERMISSION,
                static_cast<int32_t>(res != nullptr), static_cast<int32_t>(res == nullptr));
        }
        if (res != nullptr) {
            NotifyScreenshot(displayId);
            if (SessionPermission::IsBetaVersion()) {
                CheckAndSendHiSysEvent("GET_DISPLAY_SNAPSHOT", "hmos.screenshot");
            }
        }
        isScreenShot_ = true;
        NotifyCaptureWhenSnapShot(true, displayId);
        return res;
    } else if (errorCode) {
        *errorCode = DmErrorCode::DM_ERROR_NO_PERMISSION;
    }
    return nullptr;
}

std::vector<std::shared_ptr<Media::PixelMap>> ScreenSessionManager::GetDisplayHDRSnapshot(DisplayId displayId,
    DmErrorCode& errorCode, bool isUseDma, bool isCaptureFullOfScreen, DisplayIntentType displayIntent)
{
    TLOGNFI(WmsLogTag::DMS, "enter!");
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsShellCall() &&
        !Permission::CheckCallingPermission(CUSTOM_SCREEN_CAPTURE_PERMISSION)) {
        errorCode = DmErrorCode::DM_ERROR_NOT_SYSTEM_APP;
        return {nullptr, nullptr};
    }
    if (system::GetBoolParameter("persist.edm.disallow_screenshot", false)) {
        TLOGNFE(WmsLogTag::DMS, "snapshot disabled by edm!");
        errorCode = DmErrorCode::DM_ERROR_NO_PERMISSION;
        return {nullptr, nullptr};
    }
    if (!IsDisplayAccessAllowed(displayId)) {
        TLOGNFE(WmsLogTag::DMS, "current user does not support access displayId: %{public}" PRIu64, displayId);
        return { nullptr, nullptr };
    }
    if (displayId == DISPLAY_ID_FAKE && !IsFakeDisplayExist()) {
        TLOGNFE(WmsLogTag::DMS, "fake display not exist!");
        errorCode = DmErrorCode::DM_ERROR_INVALID_SCREEN;
        return {nullptr, nullptr};
    }
    if ((Permission::IsSystemCalling() && (Permission::CheckCallingPermission(SCREEN_CAPTURE_PERMISSION) ||
        Permission::CheckCallingPermission(CUSTOM_SCREEN_RECORDING_PERMISSION))) || SessionPermission::IsShellCall()) {
        HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "ssm:GetDisplayHDRSnapshot(%" PRIu64")", displayId);
        std::vector<std::shared_ptr<Media::PixelMap>> res = GetScreenHDRSnapshot(
            displayId, isUseDma, isCaptureFullOfScreen, {}, displayIntent);
        if (res.size() == PIXMAP_VECTOR_SIZE && res[SDR_PIXMAP] != nullptr) {
            NotifyScreenshot(displayId);
            if (SessionPermission::IsBetaVersion()) {
                CheckAndSendHiSysEvent("GET_DISPLAY_SNAPSHOT", "hmos.screenshot");
            }
        } else {
            TLOGNFE(WmsLogTag::DMS, "GetScreenHDRSnapshot get PixelMap vector failed");
        }
        isScreenShot_ = true;
        NotifyCaptureWhenSnapShot(true, displayId);
        return res;
    } else {
        errorCode = DmErrorCode::DM_ERROR_NO_PERMISSION;
    }
    return {nullptr, nullptr};
}

std::shared_ptr<Media::PixelMap> ScreenSessionManager::GetDisplaySnapshotWithOption(const CaptureOption& option,
    DmErrorCode* errorCode)
{
    TLOGD(WmsLogTag::DMS, "enter!");
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsShellCall() &&
        !SessionPermission::IsSACalling() &&
        !Permission::CheckCallingPermission(CUSTOM_SCREEN_CAPTURE_PERMISSION)) {
        if (errorCode != nullptr) {
            *errorCode = DmErrorCode::DM_ERROR_NOT_SYSTEM_APP;
        }
        return nullptr;
    }
    if (system::GetBoolParameter("persist.edm.disallow_screenshot", false)) {
        TLOGNFI(WmsLogTag::DMS, "snapshot was disabled by edm!");
        return nullptr;
    }
    if (!IsDisplayAccessAllowed(option.displayId_)) {
        TLOGNFE(WmsLogTag::DMS, "current user does not support access displayId: %{public}" PRIu64, option.displayId_);
        return nullptr;
    }
    if (option.displayId_ == DISPLAY_ID_FAKE && !IsFakeDisplayExist() && errorCode) {
        TLOGNFE(WmsLogTag::DMS, "fake display not exist!");
        *errorCode = DmErrorCode::DM_ERROR_INVALID_SCREEN;
        return nullptr;
    }
    bool isUserSave = false;
    if (CheckSavePermission(isUserSave)) {
        HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "ssm:GetDisplaySnapshot(%" PRIu64")", option.displayId_);
        DMRect orgRect = CalcRectsWithRotation(option.displayId_, option.rect);
        Drawing::Rect rect = { static_cast<float>(orgRect.posX_), static_cast<float>(orgRect.posY_),
            static_cast<float>(orgRect.posX_ + static_cast<int32_t>(orgRect.width_)),
            static_cast<float>(orgRect.posY_ + static_cast<int32_t>(orgRect.height_)) };
        SnapshotScaleInfo scaleInfo = {option.scaleX_, option.scaleY_, rect};
        auto res = GetScreenSnapshot(option.displayId_, true, option.isCaptureFullOfScreen_, option.surfaceNodesList_,
            scaleInfo);
        if (isUserSave) {
            AddPermissionUsedRecord(CUSTOM_SCREEN_CAPTURE_PERMISSION,
                static_cast<int32_t>(res != nullptr), static_cast<int32_t>(res == nullptr));
        }
        if (res != nullptr) {
            if (SessionPermission::IsBetaVersion()) {
                CheckAndSendHiSysEvent("GET_DISPLAY_SNAPSHOT", "hmos.screenshot");
            }
            TLOGNFI(WmsLogTag::DMS, "isNeedNotify_:%{public}d", option.isNeedNotify_);
            if (option.isNeedNotify_) {
                isScreenShot_ = true;
                NotifyScreenshot(option.displayId_);
                NotifyCaptureWhenSnapShot(true, option.displayId_);
            }
        }
        return res;
    } else if (errorCode) {
        *errorCode = DmErrorCode::DM_ERROR_NO_PERMISSION;
    }
    return nullptr;
}

// RS needs to use the actual origin on the screen,
// while DMS needs to convert the logical origin to the physical origin.
DMRect ScreenSessionManager::CalcRectsWithRotation(DisplayId displayId, const DMRect &rect)
{
    auto screenSession = GetScreenSession(displayId);
    if (!screenSession) {
        TLOGNFE(WmsLogTag::DMS, "Failed to get screen session for displayId: %{public}" PRIu64, displayId);
        return DMRect::NONE();
    }
    ScreenProperty property = screenSession->GetScreenProperty();
    FoldDisplayMode displayMode = GetFoldDisplayMode();
    int32_t boundaryOffset = 0;
    if ((FoldScreenStateInternel::IsSecondaryDisplayFoldDevice() ||
        FoldScreenStateInternel::IsSecondaryDisplaySuperFoldDevice()) && displayMode == FoldDisplayMode::FULL) {
        boundaryOffset = static_cast<int32_t>(screenParams_[FULL_STATUS_OFFSET_X]);
    }
    Rotation rotation = CalcPhysicalRotation(property.GetDeviceRotation(), displayMode);
    int32_t screenWidth = property.GetBounds().rect_.GetWidth();
    int32_t screenHeight = property.GetBounds().rect_.GetHeight();
    DMRect calRect = rect;
    switch (rotation) {
        case Rotation::ROTATION_0:
            calRect = DMRect{rect.posX_, rect.posY_ + boundaryOffset, rect.width_, rect.height_};
            break;
        case Rotation::ROTATION_90:
            calRect =
                DMRect{rect.posY_, screenWidth - rect.posX_ - rect.width_ + boundaryOffset, rect.height_, rect.width_};
            break;
        case Rotation::ROTATION_180:
            calRect = DMRect{screenWidth - rect.posX_ - rect.width_, screenHeight - rect.posY_ - rect.height_ + boundaryOffset,
                rect.width_, rect.height_};
            break;
        case Rotation::ROTATION_270:
            calRect = DMRect{
                screenHeight - rect.posY_ - rect.height_, rect.posX_ + boundaryOffset, rect.height_, rect.width_};
            break;
        default:
            break;
    }
    return calRect;
}

Rotation ScreenSessionManager::CalcPhysicalRotation(Rotation orgRotation, FoldDisplayMode displayMode)
{
    std::vector<std::string> phyOffsets = FoldScreenStateInternel::GetPhyRotationOffset();
    int32_t rotationOffset = 0;
    if (!phyOffsets.empty()) {
        int index = 0;
        if (g_foldScreenFlag && phyOffsets.size() > 1 &&
            (displayMode == FoldDisplayMode::FULL || FoldScreenStateInternel::IsSecondaryDisplayFoldDevice())) {
            index = 1;
        }
        if (!ScreenSettingHelper::ConvertStrToInt32(phyOffsets[index], rotationOffset)) {
            TLOGNFE(WmsLogTag::DMS,
                    "CalcRectsWithRotation transfer PhyRotationOffset[%d] failed: %{public}s",
                    index, phyOffsets[index].c_str());
        }
    }
    Rotation rotation = RemoveRotationCorrection(orgRotation, displayMode);
    return static_cast<Rotation>((static_cast<uint32_t>(rotation) + static_cast<uint32_t>(rotationOffset) / 90) %
        ROTATION_MOD);
}

std::vector<std::shared_ptr<Media::PixelMap>> ScreenSessionManager::GetDisplayHDRSnapshotWithOption(
    const CaptureOption& option, DmErrorCode& errorCode)
{
    TLOGD(WmsLogTag::DMS, "enter!");
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsShellCall() &&
        !SessionPermission::IsSACalling()) {
        errorCode = DmErrorCode::DM_ERROR_NOT_SYSTEM_APP;
        return {nullptr, nullptr};
    }
    if (system::GetBoolParameter("persist.edm.disallow_screenshot", false)) {
        TLOGNFE(WmsLogTag::DMS, "snapshot was disabled by edm!");
        errorCode = DmErrorCode::DM_ERROR_NO_PERMISSION;
        return {nullptr, nullptr};
    }
    if (!IsDisplayAccessAllowed(option.displayId_)) {
        TLOGNFE(WmsLogTag::DMS, "current user does not support access displayId: %{public}" PRIu64, option.displayId_);
        return { nullptr, nullptr };
    }
    if (option.displayId_ == DISPLAY_ID_FAKE && !IsFakeDisplayExist()) {
        TLOGNFE(WmsLogTag::DMS, "fake display not exist!");
        errorCode = DmErrorCode::DM_ERROR_INVALID_SCREEN;
        return {nullptr, nullptr};
    }
    if ((Permission::IsSystemCalling() && (Permission::CheckCallingPermission(SCREEN_CAPTURE_PERMISSION) ||
        Permission::CheckCallingPermission(CUSTOM_SCREEN_RECORDING_PERMISSION))) || SessionPermission::IsShellCall()) {
        HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER,
            "ssm:GetDisplayHDRSnapshotWithOption(%" PRIu64")", option.displayId_);
        std::vector<std::shared_ptr<Media::PixelMap>> res = GetScreenHDRSnapshot(
            option.displayId_, true, option.isCaptureFullOfScreen_, option.surfaceNodesList_, option.displayIntent_);
        if (res.size() == PIXMAP_VECTOR_SIZE && res[SDR_PIXMAP] != nullptr) {
            if (SessionPermission::IsBetaVersion()) {
                CheckAndSendHiSysEvent("GET_DISPLAY_SNAPSHOT", "hmos.screenshot");
            }
            TLOGNI(WmsLogTag::DMS, "isNeedNotify_:%{public}d", option.isNeedNotify_);
            if (option.isNeedNotify_) {
                isScreenShot_ = true;
                NotifyScreenshot(option.displayId_);
                NotifyCaptureWhenSnapShot(true, option.displayId_);
            }
        }
        return res;
    } else {
        errorCode = DmErrorCode::DM_ERROR_NO_PERMISSION;
    }
    return {nullptr, nullptr};
}

std::shared_ptr<Media::PixelMap> ScreenSessionManager::GetSnapshotByPicker(Media::Rect &rect, DmErrorCode* errorCode)
{
    TLOGD(WmsLogTag::DMS, "ENTER!");
    *errorCode = DmErrorCode::DM_ERROR_SYSTEM_INNORMAL;
    std::lock_guard<std::mutex> lock(snapBypickerMutex_);

    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsShellCall() &&
        !SessionPermission::IsSACalling()) {
        *errorCode = DmErrorCode::DM_ERROR_NOT_SYSTEM_APP;
        return nullptr;
    }
    
    if (system::GetBoolParameter("persist.edm.disallow_screenshot", false)) {
        *errorCode = DmErrorCode::DM_ERROR_NO_PERMISSION;
        TLOGNFI(WmsLogTag::DMS, "snapshot was disabled by edm!");
        return nullptr;
    }
    ScreenId screenId = SCREEN_ID_INVALID;
    // get snapshot area frome Screenshot extension
    if (!GetSnapshotArea(rect, errorCode, screenId)) {
        return nullptr;
    }
    auto screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "can not get screen session");
        return nullptr;
    }
    sptr<DisplayInfo> displayInfo = screenSession->ConvertToDisplayInfo();
    if (displayInfo == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "can not get default display");
        return nullptr;
    }
    DisplayId displayId = displayInfo->GetDisplayId();
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "ssm:GetSnapshotByPicker(%" PRIu64")", displayId);
    auto pixelMap = GetScreenSnapshot(displayId, false);
    if (pixelMap != nullptr && SessionPermission::IsBetaVersion()) {
        CheckAndSendHiSysEvent("GET_DISPLAY_SNAPSHOT", "hmos.screenshot");
    }
    isScreenShot_ = true;
    NotifyCaptureStatusChanged();
    *errorCode = DmErrorCode::DM_OK;
    return pixelMap;
}

bool ScreenSessionManager::GetSnapshotArea(Media::Rect &rect, DmErrorCode* errorCode, ScreenId &screenId)
{
    ConfigureScreenSnapshotParams();
    if (ScreenSnapshotPickerConnection::GetInstance().SnapshotPickerConnectExtension()) {
        int32_t ret = ScreenSnapshotPickerConnection::GetInstance().GetScreenSnapshotInfo(rect, screenId);
        if (ret != 0) {
            TLOGNFE(WmsLogTag::DMS, "GetScreenSnapshotInfo failed");
            ScreenSnapshotPickerConnection::GetInstance().SnapshotPickerDisconnectExtension();
            if (ret == RES_FAILURE_FOR_PRIVACY_WINDOW) {
                *errorCode = DmErrorCode::DM_ERROR_INVALID_CALLING;
            } else {
                *errorCode = DmErrorCode::DM_ERROR_DEVICE_NOT_SUPPORT;
            }
            return false;
        }
        ScreenSnapshotPickerConnection::GetInstance().SnapshotPickerDisconnectExtension();
    } else {
        *errorCode = DmErrorCode::DM_ERROR_DEVICE_NOT_SUPPORT;
        TLOGNFE(WmsLogTag::DMS, "SnapshotPickerConnectExtension failed");
        return false;
    }
    return true;
}

bool ScreenSessionManager::OnRemoteDied(const sptr<IRemoteObject>& agent)
{
    if (agent == nullptr) {
        return false;
    }
    std::vector<ScreenId> screenVecCopy;
    {
        std::lock_guard<std::mutex> lock(screenAgentMapMutex_);
        auto agentIter = screenAgentMap_.find(agent);
        if (agentIter != screenAgentMap_.end()) {
            screenVecCopy = agentIter->second;
        }
    }
    bool ret = true;
    for (const auto screenId : screenVecCopy) {
        auto screenSession = GetScreenSession(screenId);
        if (screenSession && screenSession->GetScreenCombination() == ScreenCombination::SCREEN_MIRROR) {
            TLOGNFI(WmsLogTag::DMS, "stop mirror in OnRemoteDied: %{public}" PRIu64, screenId);
            StopMirror(std::vector<ScreenId>(1, screenId));
        }
        TLOGNFI(WmsLogTag::DMS, "destroy screenId in OnRemoteDied: %{public}" PRIu64, screenId);
        DMError res = DestroyVirtualScreen(screenId);
        ReportDestoryVirtualScreenDeath(screenId);
        if (res != DMError::DM_OK) {
            TLOGNFE(WmsLogTag::DMS, "destroy failed in OnRemoteDied: %{public}" PRIu64, screenId);
            ret = false;
        }
    }
    return ret;
}

std::vector<ScreenId> ScreenSessionManager::GetAllValidScreenIds(const std::vector<ScreenId>& screenIds) const
{
    std::vector<ScreenId> validScreenIds;
    for (ScreenId screenId : screenIds) {
        auto screenIdIter = std::find(validScreenIds.begin(), validScreenIds.end(), screenId);
        if (screenIdIter != validScreenIds.end()) {
            continue;
        }
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        auto iter = screenSessionMap_.find(screenId);
        if (iter != screenSessionMap_.end() && iter->second != nullptr &&
                iter->second->GetScreenProperty().GetScreenType() != ScreenType::UNDEFINED) {
            validScreenIds.emplace_back(screenId);
        }
    }
    return validScreenIds;
}

sptr<ScreenGroupInfo> ScreenSessionManager::GetScreenGroupInfoById(ScreenId screenId)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return nullptr;
    }
    auto screenSessionGroup = GetAbstractScreenGroup(screenId);
    if (screenSessionGroup == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "cannot find screenGroupInfo: %{public}" PRIu64"", screenId);
        return nullptr;
    }
    return screenSessionGroup->ConvertToScreenGroupInfo();
}

void ScreenSessionManager::NotifyScreenConnected(sptr<ScreenInfo> screenInfo)
{
    if (screenInfo == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "error, screenInfo is nullptr.");
        return;
    }
    auto task = [=] {
        TLOGNI(WmsLogTag::DMS, "screenId:%{public}" PRIu64"", screenInfo->GetScreenId());
        OnScreenConnect(screenInfo);
    };
    taskScheduler_->PostAsyncTask(task, "NotifyScreenConnected");
}

void ScreenSessionManager::NotifyScreenDisconnected(ScreenId screenId)
{
    auto task = [=] {
        TLOGNI(WmsLogTag::DMS, "notify screenId:%{public}" PRIu64"", screenId);
        OnScreenDisconnect(screenId);
    };
    taskScheduler_->PostAsyncTask(task, "NotifyScreenDisconnected");
}

void ScreenSessionManager::NotifyDisplayCreate(sptr<DisplayInfo> displayInfo)
{
    if (IsConcurrentUser()) {
        ScreenSessionManagerAdapter::GetInstance().OnDisplayCreateForConcurrentUser(displayInfo);
    } else {
        ScreenSessionManagerAdapter::GetInstance().OnDisplayCreate(displayInfo);
    }
}

void ScreenSessionManager::NotifyDisplayDestroy(DisplayId displayId)
{
    if (IsConcurrentUser()) {
        ScreenSessionManagerAdapter::GetInstance().OnDisplayDestroyForConcurrentUser(displayId);
        auto task = [displayId] { ScreenSessionManagerAdapter::GetInstance().RemoveDisplayIdFromAllAgents(displayId); };
        taskScheduler_->PostAsyncTask(task, "RemoveDisplayIdFromAgents");
    } else {
        ScreenSessionManagerAdapter::GetInstance().OnDisplayDestroy(displayId);
    }
}

void ScreenSessionManager::NotifyScreenGroupChanged(
    const sptr<ScreenInfo>& screenInfo, ScreenGroupChangeEvent event)
{
    if (screenInfo == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenInfo is nullptr.");
        return;
    }
    std::string trigger = SysCapUtil::GetClientName();
    auto task = [=] {
        TLOGNI(WmsLogTag::DMS, "screenId:%{public}" PRIu64", trigger:[%{public}s]",
            screenInfo->GetScreenId(), trigger.c_str());
        OnScreenGroupChange(trigger, screenInfo, event);
    };
    taskScheduler_->PostAsyncTask(task, "NotifyScreenGroupChanged:PID");
}

void ScreenSessionManager::NotifyScreenGroupChanged(
    const std::vector<sptr<ScreenInfo>>& screenInfo, ScreenGroupChangeEvent event)
{
    if (screenInfo.empty()) {
        return;
    }
    std::string trigger = SysCapUtil::GetClientName();
    auto task = [=] {
        TLOGNI(WmsLogTag::DMS, "trigger:[%{public}s]", trigger.c_str());
        OnScreenGroupChange(trigger, screenInfo, event);
    };
    taskScheduler_->PostAsyncTask(task, "NotifyScreenGroupChanged");
}

void ScreenSessionManager::NotifyPrivateSessionStateChanged(bool hasPrivate)
{
    ScreenSessionManagerAdapter::GetInstance().NotifyPrivateWindowStateChanged(hasPrivate);
}

void ScreenSessionManager::SetScreenPrivacyState(bool hasPrivate)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "enter, hasPrivate: %{public}d", hasPrivate);
    ScreenId id = GetDefaultScreenId();
    auto screenSession = GetScreenSession(id);
    {
        std::lock_guard<std::mutex> lock(hasPrivateWindowForegroundMutex_);
        hasPrivateWindowForeground_.clear();
        hasPrivateWindowForeground_[id] = hasPrivate;
    }
    NotifyPrivateSessionStateChanged(hasPrivate);
}

void ScreenSessionManager::SetPrivacyStateByDisplayId(std::unordered_map<DisplayId, bool>& privacyBundleDisplayId)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return;
    }
    std::ostringstream oss; 
    for (const auto& [displayId, isPrivate] : privacyBundleDisplayId) {
        oss << "[id: " << displayId
            << ", priv: " << (isPrivate ? "T" : "F") << "] ";
    }
    const std::vector<DisplayId> displayIds = GetAllDisplayIds();
    // all display use or to calculate private state
    if (IsConcurrentUser()) {
        std::lock_guard<std::mutex> lock(hasPrivateWindowForegroundMutex_);
        for (const auto& [displayId, hasPrivate] : privacyBundleDisplayId) {
            if (std::find(displayIds.begin(), displayIds.end(), displayId) == displayIds.end()) {
                TLOGNFW(WmsLogTag::DMS, "invalid displayId=%{public}" PRIu64, displayId);
                continue;
            }
            auto iter = hasPrivateWindowForeground_.find(displayId);
            if (iter == hasPrivateWindowForeground_.end() || iter->second != hasPrivate) {
                hasPrivateWindowForeground_[displayId] = hasPrivate;
                NotifyPrivateWindowStateChangedForDisplay(hasPrivate, displayId);
                TLOGNFI(WmsLogTag::DMS, "notify displayId=%{public}" PRIu64 ", hasPrivate=%{public}d",
                    displayId, hasPrivate);
            }
        }
    } else {
        bool isNeedNotify = CheckNeedNotify(displayIds, privacyBundleDisplayId);
        bool allDisplayHasPrivate = false;
        if (isNeedNotify) {
            {
                std::lock_guard<std::mutex> lock(hasPrivateWindowForegroundMutex_);
                allDisplayHasPrivate = std::any_of(hasPrivateWindowForeground_.begin(),
                    hasPrivateWindowForeground_.end(), [](const auto& pair) { return pair.second; });
            }
            NotifyPrivateSessionStateChanged(allDisplayHasPrivate);
        }
        TLOGNFI(WmsLogTag::DMS, "notify=%{public}d, allP=%{public}d, %{public}s", isNeedNotify,
            allDisplayHasPrivate, oss.str().c_str());
    }
}

bool ScreenSessionManager::CheckNeedNotify(const std::vector<DisplayId>& displayIds,
        std::unordered_map<DisplayId, bool>& privacyBundleDisplayId)
{
    bool isNeedNotify = false;
    std::lock_guard<std::mutex> lock(hasPrivateWindowForegroundMutex_);
    if (privacyBundleDisplayId.empty()) {
        TLOGNFE(WmsLogTag::DMS, "privacyBundleDisplayId is empty.");
        return isNeedNotify;
    }
    // determine whether the hasPrivate value corresponding to displayId in hasPrivateWindowForeground_
    // matches the status in privacyBundleDisplayId
    for (auto it = privacyBundleDisplayId.begin(); it != privacyBundleDisplayId.end();) {
        DisplayId displayId = it->first;
        bool hasPrivate = it->second;
        if (std::find(displayIds.begin(), displayIds.end(), displayId) == displayIds.end()) {
            TLOGNFW(WmsLogTag::DMS, "invalid displayId=%{public}" PRIu64, displayId);
            it = privacyBundleDisplayId.erase(it);
            continue;
        }
        auto iter = hasPrivateWindowForeground_.find(displayId);
        if (iter != hasPrivateWindowForeground_.end() && iter->second != hasPrivate) {
            isNeedNotify = true;
            iter->second = hasPrivate;
        } else if (iter == hasPrivateWindowForeground_.end()) {
            isNeedNotify = true;
            hasPrivateWindowForeground_[displayId] = hasPrivate;
        }
        ++it;
    }
    // clear hasPrivateWindowForeground_ not include id that not in displayIds
    for (auto iter = hasPrivateWindowForeground_.begin(); iter != hasPrivateWindowForeground_.end();) {
        if (std::find(displayIds.begin(), displayIds.end(), iter->first) == displayIds.end()) {
            iter = hasPrivateWindowForeground_.erase(iter);
        } else {
            ++iter;
        }
    }
    return isNeedNotify;
}

void ScreenSessionManager::SetScreenPrivacyWindowList(DisplayId id, std::vector<std::string> privacyWindowList)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "Permmission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return;
    }
    TLOGW_LIMITN_MIN(WmsLogTag::DMS, THREE_TIMES, "SetPrivList enter");
    std::vector<ScreenId> screenIds = GetAllScreenIds();
    auto iter = std::find(screenIds.begin(), screenIds.end(), id);
    if (iter == screenIds.end()) {
        TLOGNFE(WmsLogTag::DMS, "invalid displayId");
        return;
    }
    auto screenSession = GetScreenSession(id);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "can not get id: %{public}" PRIu64" screen now", id);
        return;
    }
    NotifyPrivateWindowListChanged(id, privacyWindowList);
}

void ScreenSessionManager::NotifyPrivateWindowListChanged(DisplayId id, std::vector<std::string> privacyWindowList)
{
    ScreenSessionManagerAdapter::GetInstance().NotifyPrivateStateWindowListChanged(id, privacyWindowList);
}

DMError ScreenSessionManager::HasPrivateWindow(DisplayId id, bool& hasPrivateWindow)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "Permmision Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    if (!IsDisplayAccessAllowed(id)) {
        TLOGNFE(WmsLogTag::DMS, "current user does not support access displayId: %{public}" PRIu64, id);
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    std::vector<DisplayId> displayIds = GetAllDisplayIds();
    auto iter = std::find(displayIds.begin(), displayIds.end(), id);
    if (iter == displayIds.end()) {
        TLOGNFE(WmsLogTag::DMS, "invalid displayId");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    {
        std::lock_guard<std::mutex> lock(hasPrivateWindowForegroundMutex_);
        auto iter = hasPrivateWindowForeground_.find(id);
        if (iter != hasPrivateWindowForeground_.end()) {
            hasPrivateWindow = iter->second;
        } else {
            hasPrivateWindow = false;
        }
    }
    TLOGD(WmsLogTag::DMS, "id: %{public}" PRIu64" privW: %{public}u",
        id, static_cast<uint32_t>(hasPrivateWindow));
    return DMError::DM_OK;
}

void ScreenSessionManager::OnScreenGroupChange(const std::string& trigger,
    const sptr<ScreenInfo>& screenInfo, ScreenGroupChangeEvent groupEvent)
{
    if (screenInfo == nullptr) {
        return;
    }
    std::vector<sptr<ScreenInfo>> screenInfos;
    screenInfos.push_back(screenInfo);
    OnScreenGroupChange(trigger, screenInfos, groupEvent);
}

void ScreenSessionManager::OnScreenGroupChange(const std::string& trigger,
    const std::vector<sptr<ScreenInfo>>& screenInfos, ScreenGroupChangeEvent groupEvent)
{
    ScreenSessionManagerAdapter::GetInstance().OnScreenGroupChange(trigger, screenInfos, groupEvent);
}

void ScreenSessionManager::OnScreenConnect(const sptr<ScreenInfo> screenInfo)
{
    if (IsConcurrentUser()) {
        if (screenInfo) {
            ScreenId screenId = screenInfo->GetScreenId();
            auto screenSession = GetScreenSession(screenId);
            if (screenSession == nullptr) {
                TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr.");
                return;
            }
            DisplayId displayId = screenSession->GetDisplayId();
            ScreenSessionManagerAdapter::GetInstance().OnScreenConnectForConcurrentUser(screenInfo, displayId);
        }
    } else {
        ScreenSessionManagerAdapter::GetInstance().OnScreenConnect(screenInfo);
    }
    NotifyScreenModeChange();
}

void ScreenSessionManager::OnScreenDisconnect(ScreenId screenId)
{
    if (IsConcurrentUser()) {
        DisplayId displayId = static_cast<DisplayId>(screenId);
        ScreenSessionManagerAdapter::GetInstance().OnScreenDisconnectForConcurrentUser(screenId, displayId);
    } else {
        ScreenSessionManagerAdapter::GetInstance().OnScreenDisconnect(screenId);
    }
    NotifyScreenModeChange(screenId);
}

void ScreenSessionManager::OnScreenshot(sptr<ScreenshotInfo> info)
{
    ScreenSessionManagerAdapter::GetInstance().OnScreenshot(info);
}

sptr<CutoutInfo> ScreenSessionManager::GetCutoutInfo(DisplayId displayId)
{
    DmsXcollie dmsXcollie("DMS:GetCutoutInfo", XCOLLIE_TIMEOUT_10S);
    return screenCutoutController_ ? screenCutoutController_->GetScreenCutoutInfo(displayId) : nullptr;
}

sptr<CutoutInfo> ScreenSessionManager::GetCutoutInfo(DisplayId displayId, int32_t width,
                                                    int32_t height, Rotation rotation)
{
    DmsXcollie dmsXcollie("DMS:GetCutoutInfo", XCOLLIE_TIMEOUT_10S);
    return screenCutoutController_ ? screenCutoutController_->GetScreenCutoutInfo(displayId, width, height, rotation) :
            nullptr;
}

DMError ScreenSessionManager::HasImmersiveWindow(ScreenId screenId, bool& immersive)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFI(WmsLogTag::DMS, "clientProxy_ is null");
        return DMError::DM_ERROR_NULLPTR;
    }
    clientProxy->OnImmersiveStateChanged(screenId, immersive);
    return DMError::DM_OK;
}

std::string ScreenSessionManager::TransferTypeToString(ScreenType type) const
{
    std::string screenType;
    switch (type) {
        case ScreenType::REAL:
            screenType = "REAL";
            break;
        case ScreenType::VIRTUAL:
            screenType = "VIRTUAL";
            break;
        default:
            screenType = "UNDEFINED";
            break;
    }
    return screenType;
}

std::string ScreenSessionManager::TransferPropertyChangeTypeToString(ScreenPropertyChangeType type) const
{
    std::string screenType;
    switch (type) {
        case ScreenPropertyChangeType::UNSPECIFIED:
            screenType = "UNSPECIFIED";
            break;
        case ScreenPropertyChangeType::ROTATION_BEGIN:
            screenType = "ROTATION_BEGIN";
            break;
        case ScreenPropertyChangeType::ROTATION_END:
            screenType = "ROTATION_END";
            break;
        case ScreenPropertyChangeType::ROTATION_UPDATE_PROPERTY_ONLY:
            screenType = "ROTATION_UPDATE_PROPERTY_ONLY";
            break;
        case ScreenPropertyChangeType::ROTATION_UPDATE_PROPERTY_ONLY_NOT_NOTIFY:
            screenType = "ROTATION_UPDATE_PROPERTY_ONLY_NOT_NOTIFY";
            break;
        default:
            screenType = "UNDEFINED";
            break;
    }
    return screenType;
}

void ScreenSessionManager::DumpAllScreensInfo(std::string& dumpInfo)
{
    if (!(SessionPermission::IsSACalling() || SessionPermission::IsStartByHdcd())) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return;
    }
    std::ostringstream oss;
    oss << "--------------------------------------Free Screen"
        << "--------------------------------------"
        << std::endl;
    oss << "ScreenName           Type     IsGroup DmsId RsId                 ActiveIdx VPR Rotation Orientation "
        << "RequestOrientation NodeId               "
        << std::endl;
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (auto sessionIt : screenSessionMap_) {
        auto screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            continue;
        }
        sptr<ScreenInfo> screenInfo = screenSession->ConvertToScreenInfo();
        if (screenInfo == nullptr) {
            continue;
        }
        std::string screenType = TransferTypeToString(screenInfo->GetType());
        NodeId nodeId = (screenSession->GetDisplayNode() == nullptr) ?
            SCREEN_ID_INVALID : screenSession->GetDisplayNode()->GetId();
        oss << std::left << std::setw(21) << screenInfo->GetName()  // 21 is width
            << std::left << std::setw(9) << screenType  // 9 is width
            << std::left << std::setw(8) << (screenSession->isScreenGroup_ ? "true" : "false")  // 8 is width
            << std::left << std::setw(6) << screenSession->screenId_  // 6 is width
            << std::left << std::setw(21) << screenSession->rsId_  // 21 is width
            << std::left << std::setw(10) << screenSession->activeIdx_  // 10 is width
            << std::left << std::setw(4) << screenInfo->GetVirtualPixelRatio()  // 4 is width
            << std::left << std::setw(9) << static_cast<uint32_t>(screenInfo->GetRotation())  // 9 is width
            << std::left << std::setw(12) << static_cast<uint32_t>(screenInfo->GetOrientation())  // 12 is width
            << std::left << std::setw(19)  // 19 is width
                << static_cast<uint32_t>(screenSession->GetScreenRequestedOrientation())
            << std::left << std::setw(21) << nodeId  // 21 is width
            << std::endl;
    }
    oss << "total screen num: " << screenSessionMap_.size() << std::endl;
    dumpInfo.append(oss.str());
}

void ScreenSessionManager::DumpSpecialScreenInfo(ScreenId id, std::string& dumpInfo)
{
    if (!(SessionPermission::IsSACalling() || SessionPermission::IsStartByHdcd())) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return;
    }
    std::ostringstream oss;
    sptr<ScreenSession> session = GetScreenSession(id);
    if (!session) {
        TLOGNFE(WmsLogTag::DMS, "Get screen session failed.");
        oss << "This screen id is invalid.";
        dumpInfo.append(oss.str());
        return;
    }
    sptr<ScreenInfo> screenInfo = GetScreenInfoById(id);
    if (screenInfo == nullptr) {
        return;
    }
    std::string screenType = TransferTypeToString(screenInfo->GetType());
    NodeId nodeId = (session->GetDisplayNode() == nullptr) ?
        SCREEN_ID_INVALID : session->GetDisplayNode()->GetId();
    oss << "ScreenName: " << screenInfo->GetName() << std::endl;
    oss << "Type: " << screenType << std::endl;
    oss << "IsGroup: " << (session->isScreenGroup_ ? "true" : "false") << std::endl;
    oss << "DmsId: " << id << std::endl;
    oss << "RsId: " << session->rsId_ << std::endl;
    oss << "ActiveIdx: " << session->activeIdx_ << std::endl;
    oss << "VPR: " << screenInfo->GetVirtualPixelRatio() << std::endl;
    oss << "Rotation: " << static_cast<uint32_t>(screenInfo->GetRotation()) << std::endl;
    oss << "Orientation: " << static_cast<uint32_t>(screenInfo->GetOrientation()) << std::endl;
    oss << "RequestOrientation: " << static_cast<uint32_t>(session->GetScreenRequestedOrientation()) << std::endl;
    oss << "NodeId: " << nodeId << std::endl;
    dumpInfo.append(oss.str());
}

// --- Fold Screen ---
ScreenProperty ScreenSessionManager::GetPhyScreenProperty(ScreenId screenId)
{
    std::lock_guard<std::recursive_mutex> lock_phy(phyScreenPropMapMutex_);
    ScreenProperty property;
    auto iter = phyScreenPropMap_.find(screenId);
    if (iter == phyScreenPropMap_.end()) {
        TLOGNFI(WmsLogTag::DMS, "error,id:%{public}" PRIu64, screenId);
        return property;
    }
    return iter->second;
}

void ScreenSessionManager::UpdateCameraBackSelfie(bool isCameraBackSelfie)
{
    if (isCameraBackSelfie_ == isCameraBackSelfie) {
        return;
    }
    isCameraBackSelfie_ = isCameraBackSelfie;

    auto screenSession = GetDefaultScreenSession();
    if (!screenSession) {
        TLOGNFW(WmsLogTag::DMS, "screenSession is null, notify camera back selfie failed");
        return;
    }
    screenSession->HandleCameraBackSelfieChange(isCameraBackSelfie);

    if (isCameraBackSelfie) {
        if (!FoldScreenStateInternel::IsSecondaryDisplayFoldDevice()) {
            TLOGNFI(WmsLogTag::DMS, "isBackSelfie, SetScreenCorrection MAIN to 270");
            rsInterface_.SetScreenCorrection(SCREEN_ID_MAIN, static_cast<ScreenRotation>(ROTATION_270));
        }
    } else {
        TLOGNFI(WmsLogTag::DMS, "exit BackSelfie, SetScreenCorrection MAIN to 90");
        SetScreenCorrection();
    }
}

void ScreenSessionManager::SetFoldDisplayMode(const FoldDisplayMode displayMode)
{
    SetFoldDisplayModeInner(displayMode);
}

DMError ScreenSessionManager::SetFoldDisplayModeInner(const FoldDisplayMode displayMode, std::string reason)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d, reason: %{public}s",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid(), reason.c_str());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
#ifdef FOLD_ABILITY_ENABLE
    if (FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
        return SetFoldDisplayModeForSuperMultiDevice(displayMode, reason);
    }
    if (!g_foldScreenFlag) {
        return DMError::DM_ERROR_INVALID_MODE_ID;
    }
    if (foldScreenController_ == nullptr) {
        TLOGNFI(WmsLogTag::DMS, "foldScreenController_ is null");
        return DMError::DM_ERROR_INVALID_MODE_ID;
    }
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    TLOGNFI(WmsLogTag::DMS, "calling clientName: %{public}s, calling pid: %{public}d, setmode: %{public}d",
        SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid(), displayMode);
    if (foldScreenController_->GetTentMode() &&
        (displayMode == FoldDisplayMode::FULL || displayMode == FoldDisplayMode::COORDINATION)) {
        TLOGNFW(WmsLogTag::DMS, "in TentMode, SetFoldDisplayMode to %{public}d failed", displayMode);
        return DMError::DM_ERROR_NOT_SUPPORT_COOR_WHEN_TENTMODE;
    } else if ((FoldScreenStateInternel::IsSingleDisplayPocketFoldDevice() ||
        FoldScreenStateInternel::IsSecondaryDisplayFoldDevice() || 
        FoldScreenStateInternel::IsSingleDisplaySuperFoldDevice()) &&
        displayMode == FoldDisplayMode::COORDINATION) {
        DMError err = CanEnterCoordination();
        if (err != DMError::DM_OK) {
            return err;
        }
    }
    if (reason.compare("backSelfie") == 0) {
        UpdateCameraBackSelfie(true);
    }
    if (reason == "exitCoordinationMode" || reason == "exitBackSelfie") {
        TLOGNFW(WmsLogTag::DMS, "SetBackSelf false");
        foldScreenController_->SetBackSelf(false);
        ExitCoordinationAndRecoverDisplayMode();
        return DMError::DM_OK;
    }
    foldScreenController_->SetDisplayMode(displayMode);
    if (reason.compare("backSelfie") == 0) {
        TLOGNFW(WmsLogTag::DMS, "SetBackSelf true");
        foldScreenController_->SetBackSelf(true);
    }
    NotifyClientProxyUpdateFoldDisplayMode(displayMode);
#endif
    return DMError::DM_OK;
}

DMError ScreenSessionManager::SetFoldDisplayModeForSuperMultiDevice(
    const FoldDisplayMode displayMode, std::string& reason)
{
    DMError ret = DMError::DM_OK;
    TLOGNFI(WmsLogTag::DMS, "calling clientName: %{public}s, calling pid: %{public}d, setmode: %{public}d,",
        SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid(), displayMode);
#ifdef FOLD_ABILITY_ENABLE
    if (reason == "exitCoordinationMode" || reason == "exitBackSelfie") {
        SuperFoldPolicy::GetInstance().ExitCoordination();
        return DMError::DM_OK;
    }
    if (displayMode == FoldDisplayMode::COORDINATION && CountRealPhysicalScreensNotInternal() > 0) {
        TLOGI(WmsLogTag::DMS, "has external screen can not enter coordination");
        return DMError::DM_ERROR_NOT_SUPPORT_COOR_WHEN_HAS_EXTERNAL_SCREEN;
    }
    ret = SuperFoldPolicy::GetInstance().ChangeScreenDisplayMode(displayMode);
#endif
    return ret;
}

void ScreenSessionManager::ExitCoordinationAndRecoverDisplayMode()
{
    TLOGNFI(WmsLogTag::DMS, "exitCoordinationMode");
    ExitCoordination("exitCoordinationFromInner");
    foldScreenController_->RecoverDisplayMode();
}

DMError ScreenSessionManager::SetFoldDisplayModeFromJs(const FoldDisplayMode displayMode, std::string reason)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! clientName: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    return SetFoldDisplayModeInner(displayMode, reason);
}

void ScreenSessionManager::UpdateDisplayScaleState(ScreenId screenId)
{
    auto session = GetScreenSession(screenId);
    if (session == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "session is null");
        return;
    }
    const ScreenProperty& property = session->GetScreenProperty();
    if (std::fabs(property.GetScaleX() - DEFAULT_SCALE) < FLT_EPSILON &&
        std::fabs(property.GetScaleY() - DEFAULT_SCALE) < FLT_EPSILON &&
        std::fabs(property.GetPivotX() - DEFAULT_PIVOT) < FLT_EPSILON &&
        std::fabs(property.GetPivotY() - DEFAULT_PIVOT) < FLT_EPSILON) {
        TLOGD(WmsLogTag::DMS, "The scale and pivot is default value now. There is no need to update");
        return;
    }
    SetDisplayScaleInner(screenId, property.GetScaleX(), property.GetScaleY(), property.GetPivotX(),
                         property.GetPivotY());
}

void ScreenSessionManager::SetDisplayScaleInner(ScreenId screenId, const float& scaleX, const float& scaleY,
                                                const float& pivotX, const float& pivotY)
{
    auto session = GetScreenSession(screenId);
    if (session == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "session is null");
        return;
    }
    if (pivotX > 1.0f || pivotX < 0.0f || pivotY > 1.0f || pivotY < 0.0f) {
        TLOGNFE(WmsLogTag::DMS, "pivotX [%{public}f] and pivotY [%{public}f] should be in [0.0~1.0f]", pivotX, pivotY);
        return;
    }
    float translateX = 0.0f;
    float translateY = 0.0f;
    if (FoldScreenStateInternel::IsSecondaryDisplayFoldDevice()) {
        CalcDisplayNodeTranslateOnPocketFoldRotation(session, scaleX, scaleY, pivotX, pivotY,
            translateX, translateY);
    } else if (FoldScreenStateInternel::IsSingleDisplayPocketFoldDevice()) {
        if (FoldDisplayMode::MAIN == GetFoldDisplayMode()) {
            CalcDisplayNodeTranslateOnPocketFoldRotation(session, scaleX, scaleY, pivotX, pivotY,
                translateX, translateY);
        } else {
            CalcDisplayNodeTranslateOnRotation(session, scaleX, scaleY, pivotX, pivotY, translateX, translateY);
        }
    } else if (ROTATE_POLICY == FOLDABLE_DEVICE && FoldDisplayMode::FULL == GetFoldDisplayMode()) {
        CalcDisplayNodeTranslateOnFoldableRotation(session, scaleX, scaleY, pivotX, pivotY, translateX, translateY);
    } else if (SCREEN_SCAN_TYPE == SCAN_TYPE_VERTICAL) {
        CalcDisplayNodeTranslateOnVerticalScanRotation(session, ScaleProperty(scaleX, scaleY, pivotX, pivotY),
                                                       translateX, translateY);
    } else {
        CalcDisplayNodeTranslateOnRotation(session, scaleX, scaleY, pivotX, pivotY, translateX, translateY);
    }
    TLOGNFW(WmsLogTag::DMS,
          "screenId %{public}" PRIu64 ", scale [%{public}f, %{public}f], "
          "pivot [%{public}f, %{public}f], translate [%{public}f, %{public}f]",
          screenId, scaleX, scaleY, pivotX, pivotY, translateX, translateY);
    session->SetScreenScale(scaleX, scaleY, pivotX, pivotY, translateX, translateY);
    NotifyDisplayStateChange(GetDefaultScreenId(), session->ConvertToDisplayInfo(), {},
                             DisplayStateChangeType::UPDATE_SCALE);
}

void ScreenSessionManager::CalcDisplayNodeTranslateOnFoldableRotation(sptr<ScreenSession>& session, const float& scaleX,
                                                                      const float& scaleY, const float& pivotX,
                                                                      const float& pivotY, float& translateX,
                                                                      float& translateY)
{
    if (session == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "session is nullptr");
        return;
    }
    const ScreenProperty& screenProperty = session->GetScreenProperty();
    auto screenWidth = screenProperty.GetBounds().rect_.GetWidth();
    auto screenHeight = screenProperty.GetBounds().rect_.GetHeight();
    Rotation rotation = session->GetRotation();
    float rotatedPivotX = DEFAULT_PIVOT;
    float rotatedPivotY = DEFAULT_PIVOT;
    float width = 0.0f;
    float height = 0.0f;
    switch (rotation) {
        case Rotation::ROTATION_0:
            rotatedPivotX = pivotY;
            rotatedPivotY = 1.0f - pivotX;
            width = screenHeight;
            height = screenWidth;
            break;
        case Rotation::ROTATION_90:
            rotatedPivotX = 1.0f - pivotX;
            rotatedPivotY = 1.0f - pivotY;
            width = screenWidth;
            height = screenHeight;
            break;
        case Rotation::ROTATION_180:
            rotatedPivotX = 1.0f - pivotY;
            rotatedPivotY = pivotX;
            width = screenHeight;
            height = screenWidth;
            break;
        case Rotation::ROTATION_270:
            rotatedPivotX = pivotX;
            rotatedPivotY = pivotY;
            width = screenWidth;
            height = screenHeight;
            break;
        default:
            TLOGNFE(WmsLogTag::DMS, "Unknown Rotation %{public}d", rotation);
            break;
    }
    translateX = (DEFAULT_PIVOT - rotatedPivotX) * (scaleX - DEFAULT_SCALE) * width;
    translateY = (DEFAULT_PIVOT - rotatedPivotY) * (scaleY - DEFAULT_SCALE) * height;
}

void ScreenSessionManager::CalcDisplayNodeTranslateOnPocketFoldRotation(sptr<ScreenSession>& session,
                                                                        const float& scaleX, const float& scaleY,
                                                                        const float& pivotX, const float& pivotY,
                                                                        float& translateX, float& translateY)
{
    if (session == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "session is nullptr");
        return;
    }
    const ScreenProperty& screenProperty = session->GetScreenProperty();
    auto screenWidth = screenProperty.GetBounds().rect_.GetWidth();
    auto screenHeight = screenProperty.GetBounds().rect_.GetHeight();
    Rotation rotation = session->GetRotation();
    float rotatedPivotX = DEFAULT_PIVOT;
    float rotatedPivotY = DEFAULT_PIVOT;
    float width = 0.0f;
    float height = 0.0f;
    switch (rotation) {
        case Rotation::ROTATION_0:
            rotatedPivotX = 1.0f - pivotY;
            rotatedPivotY = pivotX;
            width = screenHeight;
            height = screenWidth;
            break;
        case Rotation::ROTATION_90:
            rotatedPivotX = pivotX;
            rotatedPivotY = pivotY;
            width = screenWidth;
            height = screenHeight;
            break;
        case Rotation::ROTATION_180:
            rotatedPivotX = pivotY;
            rotatedPivotY = 1.0f - pivotX;
            width = screenHeight;
            height = screenWidth;
            break;
        case Rotation::ROTATION_270:
            rotatedPivotX = 1.0f - pivotX;
            rotatedPivotY = 1.0f - pivotY;
            width = screenWidth;
            height = screenHeight;
            break;
        default:
            TLOGNFE(WmsLogTag::DMS, "Unknown Rotation %{public}d", rotation);
            break;
    }
    translateX = (DEFAULT_PIVOT - rotatedPivotX) * (scaleX - DEFAULT_SCALE) * width;
    translateY = (DEFAULT_PIVOT - rotatedPivotY) * (scaleY - DEFAULT_SCALE) * height;
}

void ScreenSessionManager::CalcDisplayNodeTranslateOnVerticalScanRotation(const sptr<ScreenSession>& session,
                                                                          const ScaleProperty& scalep,
                                                                          float& translateX, float& translateY)
{
    if (session == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "session is nullptr");
        return;
    }
    auto screenProperty = session->GetScreenProperty();
    auto screenWidth = screenProperty.GetBounds().rect_.GetWidth();
    auto screenHeight = screenProperty.GetBounds().rect_.GetHeight();
    Rotation rotation = session->GetRotation();
    float rotatedPivotX = DEFAULT_PIVOT;
    float rotatedPivotY = DEFAULT_PIVOT;
    float width = 0.0f;
    float height = 0.0f;
    switch (rotation) {
        case Rotation::ROTATION_90:
            rotatedPivotX = scalep.pivotX;
            rotatedPivotY = scalep.pivotY;
            width = screenWidth;
            height = screenHeight;
            break;
        case Rotation::ROTATION_180:
            rotatedPivotX = scalep.pivotY;
            rotatedPivotY = 1.0f - scalep.pivotX;
            width = screenHeight;
            height = screenWidth;
            break;
        case Rotation::ROTATION_270:
            rotatedPivotX = 1.0f - scalep.pivotX;
            rotatedPivotY = 1.0f - scalep.pivotY;
            width = screenWidth;
            height = screenHeight;
            break;
        case Rotation::ROTATION_0:
            rotatedPivotX = 1.0f - scalep.pivotY;
            rotatedPivotY = scalep.pivotX;
            width = screenHeight;
            height = screenWidth;
            break;
        default:
            TLOGNFE(WmsLogTag::DMS, "Unknown Rotation %{public}d", rotation);
            break;
    }
    translateX = (DEFAULT_PIVOT - rotatedPivotX) * (scalep.scaleX - DEFAULT_SCALE) * width;
    translateY = (DEFAULT_PIVOT - rotatedPivotY) * (scalep.scaleY - DEFAULT_SCALE) * height;
}

void ScreenSessionManager::CalcDisplayNodeTranslateOnRotation(sptr<ScreenSession>& session, const float& scaleX,
                                                              const float& scaleY, const float& pivotX,
                                                              const float& pivotY, float& translateX, float& translateY)
{
    if (session == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "session is nullptr");
        return;
    }
    const ScreenProperty& screenProperty = session->GetScreenProperty();
    auto screenWidth = screenProperty.GetBounds().rect_.GetWidth();
    auto screenHeight = screenProperty.GetBounds().rect_.GetHeight();
    Rotation rotation = session->GetRotation();
    float rotatedPivotX = DEFAULT_PIVOT;
    float rotatedPivotY = DEFAULT_PIVOT;
    float width = 0.0f;
    float height = 0.0f;
    switch (rotation) {
        case Rotation::ROTATION_0:
            rotatedPivotX = pivotX;
            rotatedPivotY = pivotY;
            width = screenWidth;
            height = screenHeight;
            break;
        case Rotation::ROTATION_90:
            rotatedPivotX = pivotY;
            rotatedPivotY = 1.0f - pivotX;
            width = screenHeight;
            height = screenWidth;
            break;
        case Rotation::ROTATION_180:
            rotatedPivotX = 1.0f - pivotX;
            rotatedPivotY = 1.0f - pivotY;
            width = screenWidth;
            height = screenHeight;
            break;
        case Rotation::ROTATION_270:
            rotatedPivotX = 1.0f - pivotY;
            rotatedPivotY = pivotX;
            width = screenHeight;
            height = screenWidth;
            break;
        default:
            TLOGNFE(WmsLogTag::DMS, "Unknown Rotation %{public}d", rotation);
            break;
    }
    translateX = (DEFAULT_PIVOT - rotatedPivotX) * (scaleX - DEFAULT_SCALE) * width;
    translateY = (DEFAULT_PIVOT - rotatedPivotY) * (scaleY - DEFAULT_SCALE) * height;
}

void ScreenSessionManager::SetDisplayScale(ScreenId screenId, float scaleX, float scaleY, float pivotX,
    float pivotY)
{
    if (!SessionPermission::IsSACalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return;
    }
    if (!FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        SetDisplayScaleInner(screenId, scaleX, scaleY, pivotX, pivotY);
    } else {
        TLOGNFI(WmsLogTag::DMS, "Does not support three click zoom in function");
    }
}

void ScreenSessionManager::SetFoldStatusLocked(bool locked)
{
#ifdef FOLD_ABILITY_ENABLE
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! clientName: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return;
    }
    HandleSuperFoldStatusLocked(locked);
    if (!g_foldScreenFlag) {
        return;
    }
    if (foldScreenController_ == nullptr) {
        TLOGNFI(WmsLogTag::DMS, "foldScreenController_ is null");
        return;
    }
    foldScreenController_->LockDisplayStatus(locked);
#endif
}

DMError ScreenSessionManager::SetFoldStatusLockedFromJs(bool locked)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! clientName: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    SetFoldStatusLocked(locked);
    return DMError::DM_OK;
}

DMError ScreenSessionManager::ForceSetFoldStatusAndLock(FoldStatus targetFoldStatus)
{
#ifdef FOLD_ABILITY_ENABLE
    TLOGD(WmsLogTag::DMS, "Entry ForceSetFoldStatusAndLock");
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! clientName: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    if (foldScreenController_ == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "foldScreenController is null");
        return DMError::DM_ERROR_NULLPTR;
    }
    return foldScreenController_->ForceSetFoldStatusAndLock(targetFoldStatus);
#else
    return DMError::DM_ERROR_DEVICE_NOT_SUPPORT;
#endif
}

DMError ScreenSessionManager::RestorePhysicalFoldStatus()
{
#ifdef FOLD_ABILITY_ENABLE
    TLOGD(WmsLogTag::DMS, "Entry RestorePhysicalFoldStatus");
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! clientName: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    if (foldScreenController_ == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "foldScreenController is null");
        return DMError::DM_ERROR_NULLPTR;
    }
    return foldScreenController_->RestorePhysicalFoldStatus();
#else
    return DMError::DM_ERROR_DEVICE_NOT_SUPPORT;
#endif
}

bool ScreenSessionManager::GetPhysicalFoldLockFlag() const
{
#ifdef FOLD_ABILITY_ENABLE
    if (foldScreenController_ == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "foldScreenController is null");
        return false;
    }
    return foldScreenController_->GetPhysicalFoldLockFlag();
#else
    return false;
#endif
}

FoldStatus ScreenSessionManager::GetPhysicalFoldStatus() const
{
#ifdef FOLD_ABILITY_ENABLE
    if (foldScreenController_ == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "foldScreenController is null");
        return FoldStatus::UNKNOWN;
    }
    return foldScreenController_->GetPhysicalFoldStatus();
#else
    return FoldStatus::UNKNOWN;
#endif
}

FoldDisplayMode ScreenSessionManager::GetFoldDisplayMode()
{
#ifdef FOLD_ABILITY_ENABLE
    DmsXcollie dmsXcollie("DMS:GetFoldDisplayMode", XCOLLIE_TIMEOUT_10S);
    if (FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
        return SuperFoldPolicy::GetInstance().GetCurrentDisplayMode();
    }
    if (!g_foldScreenFlag) {
        return FoldDisplayMode::UNKNOWN;
    }
    if (foldScreenController_ == nullptr) {
        TLOGD(WmsLogTag::DMS, "foldScreenController_ is null");
        return FoldDisplayMode::UNKNOWN;
    }
    if (IsSpecialApp()) {
        return FoldDisplayMode::MAIN;
    }
    return foldScreenController_->GetDisplayMode();
#else
    return FoldDisplayMode::UNKNOWN;
#endif
}

bool ScreenSessionManager::IsFoldable()
{
#ifdef FOLD_ABILITY_ENABLE
    // Most applications do not adapt to Lem rotation and are temporarily treated as non fold device
    if (FoldScreenStateInternel::IsDualDisplayFoldDevice()) {
        return false;
    }

    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        return true;
    }

    if (!g_foldScreenFlag) {
        return false;
    }
    if (foldScreenController_ == nullptr) {
        TLOGNFI(WmsLogTag::DMS, "foldScreenController_ is null");
        return false;
    }
    if (IsSpecialApp()) {
        return false;
    }
    return foldScreenController_->IsFoldable();
#else
    return false;
#endif
}

bool ScreenSessionManager::IsCaptured()
{
    if (ScreenSceneConfig::GetExternalScreenDefaultMode() == "none") {
        // 如果当前是PC拓展模式，非截屏，录屏，投屏，则返回false
        return isScreenShot_ || virtualScreenCount_ > 0 || (hdmiScreenCount_ > 0 && !IsExtendMode());
    } else {
        return isScreenShot_ || virtualScreenCount_ > 0 || hdmiScreenCount_ > 0;
    }
}

bool ScreenSessionManager::IsCapturedByBundleNameList(const std::vector<std::string>& bundleNameList)
{
    if (bundleNameList.empty()) {
        return false;
    }
    std::unordered_set<std::string> bundleNameSet(bundleNameList.begin(), bundleNameList.end());

    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (auto& sessionItem : screenSessionMap_) {
        auto screenSession = sessionItem.second;
        if (screenSession == nullptr) {
            continue;
        }
        if (screenSession->GetScreenProperty().GetScreenType() != ScreenType::VIRTUAL) {
            continue;
        }
        const std::string& bundleName = screenSession->GetBundleName();
        if (bundleNameSet.count(bundleName)) {
            TLOGI(WmsLogTag::DMS, "Found capturing app: %{public}s", bundleName.c_str());
            return true;
        }
    }

    return false;
}

bool ScreenSessionManager::IsMultiScreenCollaboration()
{
    return isMultiScreenCollaboration_;
}

bool ScreenSessionManager::HasCastEngineOrPhyMirror(const std::vector<ScreenId>& screenIdsToExclude)
{
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (auto sessionItem : screenSessionMap_) {
        auto screenId = sessionItem.first;
        auto screenSession = sessionItem.second;
        if (screenSession == nullptr) {
            TLOGNFI(WmsLogTag::DMS, "screenSession is null");
            continue;
        }
        if (std::find(screenIdsToExclude.begin(), screenIdsToExclude.end(), screenId) != screenIdsToExclude.end()) {
            continue;
        }
        auto screenType = screenSession->GetScreenProperty().GetScreenType();
        if (screenType == ScreenType::VIRTUAL
            && screenSession->GetName() == SCREEN_NAME_CAST) {
            return true;
        }

        if (IsDefaultMirrorMode(screenId) && screenType == ScreenType::REAL &&
            screenSession->GetScreenCombination() == ScreenCombination::SCREEN_MIRROR) {
            return true;
        }
    }
    return false;
}

FoldStatus ScreenSessionManager::GetFoldStatus()
{
#ifdef FOLD_ABILITY_ENABLE
    DmsXcollie dmsXcollie("DMS:GetFoldStatus", XCOLLIE_TIMEOUT_10S);
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        SuperFoldStatus status = SuperFoldStateManager::GetInstance().GetCurrentStatus();
        return SuperFoldStateManager::GetInstance().MatchSuperFoldStatusToFoldStatus(status);
    }
    if (!g_foldScreenFlag) {
        return FoldStatus::UNKNOWN;
    }
    if (foldScreenController_ == nullptr) {
        TLOGNFI(WmsLogTag::DMS, "foldScreenController_ is null");
        return FoldStatus::UNKNOWN;
    }
    if (IsSpecialApp()) {
        return FoldStatus::UNKNOWN;
    }
    FoldStatus foldStatusNew = foldScreenController_->GetFoldStatus();
    if (!Permission::IsSystemCalling()) {
        if (FoldScreenStateInternel::IsSecondaryDisplaySuperFoldDevice()) {
            switch (foldStatusNew) {
                case FoldStatus::FOLD_STATE_EXPAND_WITH_SECOND_HALF_FOLDED:
                case FoldStatus::FOLD_STATE_HALF_FOLDED_WITH_SECOND_EXPAND:
                    foldStatusNew = FoldStatus::EXPAND;
                    break;
                default : {
                    TLOGW(WmsLogTag::DMS, "foldStatus is unknown.");
                }
           }
        }
    }
    return foldStatusNew;
#else
    return FoldStatus::UNKNOWN;
#endif
}

SuperFoldStatus ScreenSessionManager::GetSuperFoldStatus()
{
#ifdef FOLD_ABILITY_ENABLE
    DmsXcollie dmsXcollie("DMS:GetSuperFoldStatus", XCOLLIE_TIMEOUT_10S);
    if (!FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        return SuperFoldStatus::UNKNOWN;
    }
    SuperFoldStatus status = SuperFoldStateManager::GetInstance().GetCurrentStatus();
    return status;
#else
    return SuperFoldStatus::UNKNOWN;
#endif
}

float ScreenSessionManager::GetSuperRotation()
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        std::string clientName = SysCapUtil::GetClientName();
        TLOGNFE(WmsLogTag::DMS, "Permission denied! calling: %{public}s, pid: %{public}d",
            clientName.c_str(), IPCSkeleton::GetCallingPid());
        return -1.f;
    }
    DmsXcollie dmsXcollie("DMS:GetSuperRotation", XCOLLIE_TIMEOUT_10S);
    if (!FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        return -1.f;
    }
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        for (auto sessionIt : screenSessionMap_) {
            auto screenSession = sessionIt.second;
            if (screenSession == nullptr) {
                TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
                continue;
            }
            if (screenSession->GetIsInternal()) {
                float rotation = static_cast<int>(screenSession->GetRotation()) * 90.f;
                TLOGNFI(WmsLogTag::DMS, "is internal, screenId = %{public}" PRIu64 ", rotation = %{public}f",
                    sessionIt.first, rotation);
                return rotation;
            } else {
                TLOGNFI(WmsLogTag::DMS, "not internal, screenId = %{public}" PRIu64"", sessionIt.first);
            }
        }
    }
    TLOGNFE(WmsLogTag::DMS, "all screenSession is nullptr or not internal");
    return -1.f;
}

bool ScreenSessionManager::GetIsLandscapeLockStatus()
{
    return isLandscapeLockStatus_;
}

void ScreenSessionManager::SetIsLandscapeLockStatus(bool isLandscapeLockStatus)
{
    isLandscapeLockStatus_ = isLandscapeLockStatus;
    TLOGNFW(WmsLogTag::DMS, "statemachine landscape locked is: %{public}d", static_cast<int32_t>(isLandscapeLockStatus_));
}

void ScreenSessionManager::SetLandscapeLockStatus(bool isLocked)
{
#ifdef FOLD_ABILITY_ENABLE
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! pid: %{public}d", IPCSkeleton::GetCallingPid());
        return;
    }
    if (!FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        TLOGNFI(WmsLogTag::DMS, "not super fold display device.");
        return;
    }
    if (isLocked) {
        SetIsLandscapeLockStatus(true);
        SuperFoldSensorManager::GetInstance().DriveStateMachineToExpand();
    } else {
        SetIsLandscapeLockStatus(false);
        SuperFoldSensorManager::GetInstance().SetStateMachineToActived();
    }
#endif
}

// This function is only used for the driver state machine and flag extend screen connect status
void ScreenSessionManager::SetExpandAndHorizontalLocked(bool isLocked)
{
#ifdef FOLD_ABILITY_ENABLE
    if (!FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        TLOGNFI(WmsLogTag::DMS, "not super fold display device.");
        return;
    }
    if (isLocked) {
        // driver state machine to expand
        SuperFoldSensorManager::GetInstance().DriveStateMachineToExpand();
        // extend screen connect status connect
        extendScreenConnectStatus_.store(ExtendScreenConnectStatus::CONNECT);
        OnExtendScreenConnectStatusChange(SCREEN_ID_DEFAULT, ExtendScreenConnectStatus::CONNECT);
    } else {
        // driver state machine to expand
        SuperFoldSensorManager::GetInstance().SetStateMachineToActived();
        // extend screen connect status disconnect
        OnExtendScreenConnectStatusChange(SCREEN_ID_DEFAULT, ExtendScreenConnectStatus::DISCONNECT);
        // flag extend screen status connect use in scb
        extendScreenConnectStatus_.store(ExtendScreenConnectStatus::DISCONNECT);
    }
#endif
}

ExtendScreenConnectStatus ScreenSessionManager::GetExtendScreenConnectStatus()
{
#ifdef WM_MULTI_SCREEN_ENABLE
    DmsXcollie dmsXcollie("DMS:GetExtendScreenConnectStatus", XCOLLIE_TIMEOUT_10S);
    return extendScreenConnectStatus_.load();
#else
    return ExtendScreenConnectStatus::UNKNOWN;
#endif
}

bool ScreenSessionManager::GetIsPhysicalExtendScreenConnected() const
{
    return isExtendScreenConnected_;
}

void ScreenSessionManager::SetIsPhysicalExtendScreenConnected(bool isExtendScreenConnected)
{
    isExtendScreenConnected_ = isExtendScreenConnected;
}

bool ScreenSessionManager::GetIsExtendModeLocked()
{
    return isExtendMode_;
}
 
void ScreenSessionManager::SetIsExtendModeLocked(bool isExtendMode)
{
    isExtendMode_ = isExtendMode;
    TLOGNFW(WmsLogTag::DMS, "statemachine extend modelocked is: %{public}d", isExtendMode);
}

bool ScreenSessionManager::GetIsFoldStatusLocked()
{
    return isFoldStatusLocked_;
}

void ScreenSessionManager::SetIsFoldStatusLocked(bool isFoldStatusLocked)
{
    isFoldStatusLocked_ = isFoldStatusLocked;
    TLOGNFW(WmsLogTag::DMS, "statemachine fold status locked is: %{public}d", isFoldStatusLocked);
}

void ScreenSessionManager::SetFoldStatusExpandAndLocked(bool isLocked)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return;
    }
#ifdef FOLD_ABILITY_ENABLE
    if (!FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        TLOGNFI(WmsLogTag::DMS, "not super fold display device.");
        return;
    }
    SetIsFoldStatusLocked(isLocked);
    if (isLocked == true) {
        SuperFoldSensorManager::GetInstance().HandleFoldStatusLockedToExpand();
    } else {
        SuperFoldSensorManager::GetInstance().HandleFoldStatusUnlocked();
    }
#endif
}

void ScreenSessionManager::HandleSuperFoldStatusLocked(bool isLocked)
{
#ifdef FOLD_ABILITY_ENABLE
    if (!FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        TLOGNFI(WmsLogTag::DMS, "not super fold display device.");
        return;
    }
    SetIsFoldStatusLocked(isLocked);
    if (isLocked == true) {
        TLOGNFI(WmsLogTag::DMS, "Fold status is locked.");
    } else {
        SuperFoldSensorManager::GetInstance().HandleFoldStatusUnlocked();
    }
#endif
}

bool ScreenSessionManager::GetIsOuterOnlyMode()
{
    return isOuterOnlyMode_;
}

void ScreenSessionManager::SetIsOuterOnlyMode(bool isOuterOnlyMode)
{
    isOuterOnlyMode_ = isOuterOnlyMode;
}

bool ScreenSessionManager::GetIsOuterOnlyModeBeforePowerOff()
{
    return isOuterOnlyModeBeforPowerOff_;
}

void ScreenSessionManager::SetIsOuterOnlyModeBeforePowerOff(bool isOuterOnlyModeBeforPowerOff)
{
    isOuterOnlyModeBeforPowerOff_ = isOuterOnlyModeBeforPowerOff;
}

bool ScreenSessionManager::GetTentMode()
{
#ifdef FOLD_ABILITY_ENABLE
    if (!g_foldScreenFlag) {
        return false;
    }
    if (foldScreenController_ == nullptr) {
        TLOGNFI(WmsLogTag::DMS, "foldScreenController_ is null");
        return false;
    }
    return foldScreenController_->GetTentMode();
#else
    return false;
#endif
}

TentMode ScreenSessionManager::GetTentModeStatus()
{
    return tentMode_.load();
}

sptr<FoldCreaseRegion> ScreenSessionManager::GetCurrentFoldCreaseRegion()
{
#ifdef FOLD_ABILITY_ENABLE
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        return SuperFoldStateManager::GetInstance().GetCurrentFoldCreaseRegion();
    }
    if (!g_foldScreenFlag) {
        return nullptr;
    }
    if (foldScreenController_ == nullptr) {
        TLOGNFI(WmsLogTag::DMS, "foldScreenController_ is null");
        return nullptr;
    }
    return foldScreenController_->GetCurrentFoldCreaseRegion();
#else
    return nullptr;
#endif
}

DMError ScreenSessionManager::GetLiveCreaseRegion(FoldCreaseRegion& region)
{
#ifdef FOLD_ABILITY_ENABLE
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        if (FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice() &&
            GetFoldDisplayMode() == FoldDisplayMode::MAIN) {
            region = FoldCreaseRegion(0, {});
            return DMError::DM_OK;
        }
        region = SuperFoldStateManager::GetInstance().GetLiveCreaseRegion();
        return DMError::DM_OK;
    }
    if (!g_foldScreenFlag) {
        region = FoldCreaseRegion(0, {});
        return DMError::DM_OK;
    }
    if (foldScreenController_ == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "foldScreenController_ is null");
        return DMError::DM_ERROR_INVALID_MODE_ID;
    }
    region = foldScreenController_->GetLiveCreaseRegion();
    return DMError::DM_OK;
#else
    region = FoldCreaseRegion(0, {});
    return DMError::DM_OK;
#endif
}

uint32_t ScreenSessionManager::GetCurvedCompressionArea()
{
    return ScreenSceneConfig::GetCurvedCompressionAreaInLandscape();
}

void ScreenSessionManager::NotifyFoldStatusChanged(FoldStatus foldStatus)
{
#ifdef FOLD_ABILITY_ENABLE
    if (FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
        if (!SuperFoldPolicy::GetInstance().SetAndCheckFoldStatus(foldStatus)) {
            TLOGNFI(WmsLogTag::DMS, "no need notify foldStatus:%{public}d", foldStatus);
            return;
        }
    }
    NotifyFoldStatusChangedInner(foldStatus);
#endif
}
 
void ScreenSessionManager::NotifyFoldStatusChangedInner(FoldStatus foldStatus)
{
#ifdef FOLD_ABILITY_ENABLE
    sptr<ScreenSession> screenSession = GetDefaultScreenSession();
    if (screenSession != nullptr) {
        if (foldStatus == FoldStatus::FOLDED && !FoldScreenStateInternel::IsSecondaryDisplayFoldDevice()) {
            screenSession->SetDefaultDeviceRotationOffset(subDeviceRotationOffset_);
        } else {
            screenSession->SetDefaultDeviceRotationOffset(defaultDeviceRotationOffset_);
        }
    }
    if (foldStatus == FoldStatus::FOLDED || oldFoldStatus_ == FoldStatus::FOLDED) {
        if (foldStatus == FoldStatus::FOLDED && oldFoldStatus_ == FoldStatus::FOLDED) {
            TLOGNFE(WmsLogTag::DMS, "folded to folded");
        }
        if (screenSession != nullptr && FoldScreenStateInternel::IsSingleDisplayPocketFoldDevice()) {
            if (foldStatus == FoldStatus::FOLDED) {
                // sub screen default rotation offset is 270
                screenSession->SetDefaultDeviceRotationOffset(270);
                auto property = screenSession->GetScreenProperty();
                SetVirtualPixelRatio(GetDefaultScreenId(), subDensityDpi_);
            } else {
                float dpi = static_cast<float>(cachedSettingDpi_) / BASELINE_DENSITY;
                TLOGNFI(WmsLogTag::DMS, "Set inner screen dpi: %{public}f", dpi);
                SetVirtualPixelRatio(GetDefaultScreenId(), dpi);
            }
        }
    }
    oldFoldStatus_ = foldStatus;
    ScreenSessionManagerAdapter::GetInstance().NotifyFoldStatusChanged(foldStatus);
    if (lowTemp_ == LowTempMode::LOW_TEMP_ON) {
        ScreenSessionPublish::GetInstance().PublishSmartNotificationEvent(FAULT_DESCRIPTION, FAULT_SUGGESTION);
    }
#endif
}

void ScreenSessionManager::SetLowTemp(LowTempMode lowTemp)
{
    std::lock_guard<std::mutex> lock(lowTempMutex_);
    if (lowTemp == LowTempMode::LOW_TEMP_ON && lowTemp_ != lowTemp) {
        TLOGNFI(WmsLogTag::DMS, "device enter low temperature mode.");
        ScreenSessionPublish::GetInstance().PublishSmartNotificationEvent(FAULT_DESCRIPTION, FAULT_SUGGESTION);
    }
    if (lowTemp == LowTempMode::LOW_TEMP_OFF) {
        TLOGNFI(WmsLogTag::DMS, "device exit low temperature mode.");
    }
    lowTemp_ = lowTemp;
}


void ScreenSessionManager::NotifyFoldAngleChanged(std::vector<float> foldAngles)
{
    if (isSupportSecondaryDisplay_ && !foldAngles.empty()) {
        float foldAngle = foldAngles.front();
        bool angleSupported = foldAngle >= SECONDARY_DISPLAY_FOLD_ANGLE_THRESHOLD;
        bool prevSupported = isFoldAngleSupported_.exchange(angleSupported);
        if (angleSupported != prevSupported) {
            TLOGNFI(WmsLogTag::DMS, "foldAngle: %{public}f, angleSupported: %{public}d", foldAngle, angleSupported);
            UpdateSecondaryDisplayAvailable();
        }
    }
    {
        std::lock_guard<std::mutex> lock(lastStatusUpdateMutex_);
        lastFoldAngles_ = foldAngles;
    }
    auto agents = ScreenSessionManagerAdapter::GetInstance().dmAgentContainer_.GetAgentsByType(
        DisplayManagerAgentType::FOLD_ANGLE_CHANGED_LISTENER);
    if (agents.empty()) {
        TLOGNFI(WmsLogTag::DMS, "agents is empty");
        return;
    }

    ScreenSessionManagerAdapter::GetInstance().NotifyFoldAngleChanged(foldAngles);
}

void ScreenSessionManager::NotifyCaptureStatusChanged()
{
    ScreenSessionManagerAdapter::GetInstance().NotifyCaptureStatusChanged();
}

void ScreenSessionManager::NotifyCaptureStatusChanged(bool isCapture)
{
    ScreenSessionManagerAdapter::GetInstance().NotifyCaptureStatusChanged(isCapture);
}

void ScreenSessionManager::NotifyCaptureWhenSnapShot(bool isCapture, DisplayId displayId)
{
    if (IsConcurrentUser()) {
        NotifyCaptureStatusChangedForDisplay(isCapture, displayId);
    } else {
        NotifyCaptureStatusChanged();
    }
}

void ScreenSessionManager::NotifyCaptureStatusChangedForDisplay(bool isCapture, DisplayId displayId)
{
    TLOGNFI(WmsLogTag::DMS, "isCapture: %{public}d, displayId: %{public}" PRIu64, isCapture, displayId);
    int32_t foregroundUserId = GetForegroundConcurrentUser(displayId);
    auto agents = ScreenSessionManagerAdapter::GetInstance().GetFilteredAgents(
        DisplayManagerAgentType::CAPTURE_STATUS_CHANGED_LISTENER, displayId, foregroundUserId);
    for (auto& agent : agents) {
        agent->NotifyCaptureStatusChanged(isCapture);
    }
}

void ScreenSessionManager::NotifyPrivateWindowStateChangedForDisplay(bool hasPrivate, DisplayId displayId)
{
    TLOGNFI(WmsLogTag::DMS, "hasPrivate: %{public}d, displayId: %{public}" PRIu64, hasPrivate, displayId);
    int32_t foregroundUserId = GetForegroundConcurrentUser(displayId);
    auto agents = ScreenSessionManagerAdapter::GetInstance().GetFilteredAgents(
        DisplayManagerAgentType::PRIVATE_WINDOW_LISTENER, displayId, foregroundUserId);
    for (auto& agent : agents) {
        agent->NotifyPrivateWindowStateChanged(hasPrivate);
    }
}

void ScreenSessionManager::NotifyDisplayChangeInfoChanged(const sptr<DisplayChangeInfo>& info)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! clientName: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return;
    }
    auto agents = ScreenSessionManagerAdapter::GetInstance().dmAgentContainer_.GetAgentsByType(
        DisplayManagerAgentType::DISPLAY_UPDATE_LISTENER);
    if (agents.empty()) {
        return;
    }

    {
        std::lock_guard<std::mutex> lock(lastStatusUpdateMutex_);
        lastDisplayChangeInfo_ = info;
    }
    ScreenSessionManagerAdapter::GetInstance().NotifyDisplayChangeInfoChanged(info);
}

void ScreenSessionManager::RefreshMirrorScreenRegion(ScreenId screenId)
{
#if defined(FOLD_ABILITY_ENABLE) && defined(WM_MULTI_SCREEN_ENABLE)
    auto screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "can not get screen session");
        return;
    }
    DMRect mainScreenRegion = {0, 0, 0, 0};
    foldScreenController_->SetMainScreenRegion(mainScreenRegion);
    ScreenId rsScreenId = SCREEN_ID_INVALID;
    if (!ConvertScreenIdToRsScreenId(screenId, rsScreenId)) {
        TLOGNFE(WmsLogTag::DMS, "Screen: %{public}" PRIu64" convert to rs id failed", screenId);
    } else {
        screenSession->SetMirrorScreenRegion(rsScreenId, mainScreenRegion);
        screenSession->EnableMirrorScreenRegion();
    }
#endif
}

void ScreenSessionManager::NotifyDisplayModeChanged(FoldDisplayMode displayMode)
{
    NotifyClientProxyUpdateFoldDisplayMode(displayMode);
    if (CORRECTION_ENABLE) {
        SetScreenCorrection();
    }
    ScreenSessionManagerAdapter::GetInstance().NotifyDisplayModeChanged(displayMode);
#ifdef FOLD_ABILITY_ENABLE
    if (foldScreenController_ != nullptr && FoldScreenStateInternel::IsSecondaryDisplayFoldDevice()) {
        auto screenIds = GetAllScreenIds();
        for (auto screenId : screenIds) {
            RefreshMirrorScreenRegion(screenId);
        }
    }
#endif
}

void ScreenSessionManager::NotifyScreenMagneticStateChanged(bool isMagneticState)
{
    ScreenSessionManagerAdapter::GetInstance().NotifyScreenMagneticStateChanged(isMagneticState);
}

void ScreenSessionManager::RegisterBrightnessInfoChangeListener()
{
    TLOGNFI(WmsLogTag::DMS, "start");
    auto res = rsInterface_.SetBrightnessInfoChangeCallback(
        [this](ScreenId screenId, BrightnessInfo brightnessInfo) {
            NotifyBrightnessInfoChanged(screenId, brightnessInfo);
        });
    if (res != StatusCode::SUCCESS) {
        auto task = [this]() {
            RegisterBrightnessInfoChangeListener();
        };
        taskScheduler_->PostAsyncTask(task, "RegisterBrightnessInfoChangeListener", 50); // retry after 50ms.
        screenEventTracker_.RecordEvent("dms brightness info register failed");
        TLOGNFW(WmsLogTag::DMS, "dms brightness info register failed");
    } else {
        screenEventTracker_.RecordEvent("dms brightness info register success");
    }
}

void ScreenSessionManager::UnRegisterBrightnessInfoChangeListener()
{
    TLOGNFI(WmsLogTag::DMS, "start");
    auto res = rsInterface_.SetBrightnessInfoChangeCallback(nullptr);
    if (res != StatusCode::SUCCESS) {
        auto task = [this]() {
            UnRegisterBrightnessInfoChangeListener();
        };
        taskScheduler_->PostAsyncTask(task, "UnRegisterBrightnessInfoChangeListener", 50); // retry after 50ms.
        screenEventTracker_.RecordEvent("dms brightness info unregister failed");
        TLOGNFW(WmsLogTag::DMS, "dms brightness info unregister failed");
    } else {
        screenEventTracker_.RecordEvent("dms brightness info unregister success");
    }
}

bool ScreenSessionManager::IsNotifyFakeDisplayBrightnessInfoNeeded(const ScreenId& logicalScreenId) 
{
    if (!(GetSuperFoldStatus() == SuperFoldStatus::HALF_FOLDED) || !(logicalScreenId == SCREEN_ID_FULL)) 
    {
        return false;
    }
    std::vector<DisplayId> displayIds = GetAllDisplayIds();
    auto iter = std::find(displayIds.begin(), displayIds.end(), DISPLAY_ID_FAKE);
    if (iter == displayIds.end()) {
        return false;
    }
    return true;
}

void ScreenSessionManager::NotifyBrightnessInfoChanged(ScreenId rsId, const BrightnessInfo& info)
{
    if (IsConcurrentUser()) {
        NotifyBrightnessInfoChangedForConcurrrentUser(rsId, info);
    } else {
        NotifyBrightnessInfoChangedDefault(rsId, info);
    }
}

void ScreenSessionManager::NotifyBrightnessInfoChangedDefault(ScreenId rsId, const BrightnessInfo& info)
{
    TLOGD(WmsLogTag::DMS, "notify brightness info rsId %{public}" PRIu64"", rsId);
    auto agents = ScreenSessionManagerAdapter::GetInstance().dmAgentContainer_.GetAgentsByType(DisplayManagerAgentType::BRIGHTNESS_INFO_CHANGED_LISTENER);
    if (agents.empty()) {
        TLOGNFI(WmsLogTag::DMS, "Agent is empty");
        return;
    }
    ScreenId smsScreenId = SCREEN_ID_INVALID;
    if (!screenIdManager_.ConvertToSmsScreenId(rsId, smsScreenId)) {
        return;
    }
    if (smsScreenId == SCREEN_ID_INVALID) {
        TLOGNFW(WmsLogTag::DMS, "smsScreenId is invalid");
        return;
    }
    ScreenId logicalScreenId = smsScreenId;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        for (const auto& iter : screenSessionMap_) {
            auto session = iter.second;
            if (session != nullptr && session->GetPhyScreenId() == smsScreenId) {
                logicalScreenId = session->GetScreenId();
                TLOGD(WmsLogTag::DMS, "transform rsId %{public}" PRIu64" to screenId %{public}" PRIu64" ",
                    rsId, logicalScreenId);
                break;
            }
        }
    }
    if (logicalScreenId != 0) {
        TLOGD(WmsLogTag::DMS, "ignore transform rsId %{public}" PRIu64"to logicalScreenId %{public}" PRIu64" ", rsId, logicalScreenId);
        return;
    }
    ScreenBrightnessInfo screenBrightnessInfo;
    screenBrightnessInfo.currentHeadroom = info.currentHeadroom;
    screenBrightnessInfo.maxHeadroom = info.maxHeadroom;
    screenBrightnessInfo.sdrNits = info.sdrNits;
    screenBrightnessInfo.brightnessPosition = info.brightnessPosition;
    TLOGD(WmsLogTag::DMS, "screenBrightnessInfo currentHeadroom:%{public}f maxHeadroom:%{public}f sdrNits:%{public}f "
        "brightnessPosition:%{public}.4f", screenBrightnessInfo.currentHeadroom, screenBrightnessInfo.maxHeadroom,
        screenBrightnessInfo.sdrNits, screenBrightnessInfo.brightnessPosition);
    for (auto& agent : agents) {
        int32_t agentPid = ScreenSessionManagerAdapter::GetInstance().dmAgentContainer_.GetAgentPid(agent);
        if (!IsFreezed(agentPid, DisplayManagerAgentType::BRIGHTNESS_INFO_CHANGED_LISTENER) && agent != nullptr) {
            if (IsNotifyFakeDisplayBrightnessInfoNeeded(logicalScreenId)) {
                agent->NotifyBrightnessInfoChanged(SCREEN_ID_FAKE, screenBrightnessInfo);
            }
            agent->NotifyBrightnessInfoChanged(logicalScreenId, screenBrightnessInfo);
        }
    }
}

void ScreenSessionManager::NotifyBrightnessInfoChangedForConcurrrentUser(ScreenId rsId, const BrightnessInfo& info)
{
    TLOGD(WmsLogTag::DMS, "notify brightness info rsId %{public}" PRIu64, rsId);
    ScreenId smsScreenId = SCREEN_ID_INVALID;
    if (!screenIdManager_.ConvertToSmsScreenId(rsId, smsScreenId)) {
        return;
    }
    TLOGD(WmsLogTag::DMS, "smsScreenId %{public}" PRIu64, smsScreenId);
    if (smsScreenId == SCREEN_ID_INVALID) {
        TLOGNFE(WmsLogTag::DMS, "smsScreenId is invalid");
        return;
    }
    ScreenBrightnessInfo screenBrightnessInfo;
    screenBrightnessInfo.currentHeadroom = info.currentHeadroom;
    screenBrightnessInfo.maxHeadroom = info.maxHeadroom;
    screenBrightnessInfo.sdrNits = info.sdrNits;
    screenBrightnessInfo.brightnessPosition = info.brightnessPosition;
    TLOGD(WmsLogTag::DMS, "screenBrightnessInfo currentHeadroom:%{public}f maxHeadroom:%{public}f sdrNits:%{public}f "
        "brightnessPosition:%{public}.4f", screenBrightnessInfo.currentHeadroom, screenBrightnessInfo.maxHeadroom,
        screenBrightnessInfo.sdrNits, screenBrightnessInfo.brightnessPosition);
    DisplayId displayId = static_cast<DisplayId>(smsScreenId);
    int32_t foregroundUserId = GetForegroundConcurrentUser(displayId);
    auto agents = ScreenSessionManagerAdapter::GetInstance().GetFilteredAgents(
        DisplayManagerAgentType::BRIGHTNESS_INFO_CHANGED_LISTENER, displayId, foregroundUserId);
    for (auto& agent : agents) {
        agent->NotifyBrightnessInfoChanged(smsScreenId, screenBrightnessInfo);
    }
}

void ScreenSessionManager::NotifyRecordingDisplayChanged(const std::vector<DisplayId>& displayIds)
{
    auto agents = ScreenSessionManagerAdapter::GetInstance().
        dmAgentContainer_.GetAgentsByType(DisplayManagerAgentType::SCREEN_EVENT_LISTENER);
    if (agents.empty()) {
        TLOGI(WmsLogTag::DMS, "Agent is empty");
        return;
    }
    for (auto& agent : agents) {
        agent->NotifyRecordingDisplayChanged(displayIds);
    }
}

void ScreenSessionManager::SetDisplayNodeScreenId(ScreenId screenId, ScreenId displayNodeScreenId)
{
    TLOGNFI(WmsLogTag::DMS, "screenId: %{public}" PRIu64 " displayNodeScreenId: %{public}" PRIu64,
        screenId, displayNodeScreenId);
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "ssm:SetDisplayNodeScreenId");
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFI(WmsLogTag::DMS, "clientProxy_ is null");
        return;
    }
    clientProxy->SetDisplayNodeScreenId(screenId, displayNodeScreenId);
#ifdef DEVICE_STATUS_ENABLE
    SetDragWindowScreenId(screenId, displayNodeScreenId);
#endif // DEVICE_STATUS_ENABLE
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "SetMultiWindowScreenId");
    MMI::InputManager::GetInstance()->SetMultiWindowScreenId(screenId, displayNodeScreenId);
}

#ifdef DEVICE_STATUS_ENABLE
void ScreenSessionManager::SetDragWindowScreenId(ScreenId screenId, ScreenId displayNodeScreenId)
{
    auto interactionManager = Msdp::DeviceStatus::InteractionManager::GetInstance();
    if (interactionManager != nullptr) {
        interactionManager->SetDragWindowScreenId(screenId, displayNodeScreenId);
    }
}
#endif // DEVICE_STATUS_ENABLE

void ScreenSessionManager::UpdateScbDisplayModeMap()
{
    auto clientProxyNow = GetClientProxy();
    int32_t userIdNow = INVALID_USER_ID;
    int32_t nowScbPid = INVALID_SCB_PID;
    if (!clientProxyNow) {
        TLOGNFE(WmsLogTag::DMS, "clientProxy_ is null");
        return;
    }
    // find userid from client
    std::map<int32_t, sptr<IScreenSessionManagerClient>> multiClientProxyMap;
    {
        std::lock_guard<std::mutex> lock(multiClientProxyMapMutex_);
        multiClientProxyMap = multiClientProxyMap_;
    }
    for (const auto& [userId, clientProxy] : multiClientProxyMap) {
        if (clientProxy == clientProxyNow) {
            TLOGNFI(WmsLogTag::DMS, "userid is %{public}d", userId);
            userIdNow = userId;
        }
    }
    // find pid from userid
    auto pidIter = userPidMap_.find(userIdNow);
    if (pidIter == userPidMap_.end()) {
        TLOGNFE(WmsLogTag::DMS, "user not found in userPidMap");
        return;
    }
    nowScbPid = pidIter->second;
    // add mode in scbmodemap
    FoldDisplayMode nowScbDisplayMode = GetFoldDisplayMode();
    TLOGNFI(WmsLogTag::DMS, "NowScbPid: %{public}d, cur mode: %{public}u", nowScbPid, nowScbDisplayMode);
    {
        std::unique_lock<std::mutex> lock(oldScbDisplayModeMapMutex_);
        oldScbDisplayModeMap_.insert_or_assign(nowScbPid, nowScbDisplayMode);
    }
    return;
}

void ScreenSessionManager::OnPropertyChange(const ScreenProperty& newProperty, ScreenPropertyChangeReason reason,
    ScreenId screenId)
{
    TLOGNFI(WmsLogTag::DMS, "screenId: %{public}" PRIu64 " reason: %{public}d", screenId, static_cast<int>(reason));
    // Update display orientation when boot animation
    if (IsOnBootAnimation()) {
        UpdateDisplayOrientationWhenBootAnimation(screenId, newProperty);
    }
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFI(WmsLogTag::DMS, "clientProxy_ is null");
#ifdef FOLD_ABILITY_ENABLE
        if (foldScreenController_ != nullptr && !FoldScreenStateInternel::IsSecondaryDisplayFoldDevice()) {
            foldScreenController_->SetdisplayModeChangeStatus(false);
        }
#endif
        return;
    }
    // update scb map when change displaymode
    UpdateScbDisplayModeMap();
    clientProxy->OnPropertyChanged(screenId, newProperty, reason);
}

void ScreenSessionManager::UpdateDisplayOrientationWhenBootAnimation(ScreenId screenId,
    const ScreenProperty& screenProperty)
{
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (!screenSession) {
        TLOGNFE(WmsLogTag::DMS, "Get screen session failed, screenId: %{public}" PRIu64, screenId);
        return;
    }
    auto displayOrientation = screenSession->CalcDisplayOrientation(screenProperty.GetScreenRotation(),
        screenProperty.GetDisplayMode());
    auto deviceOrientation = screenSession->CalcDeviceOrientationWithBounds(screenProperty.GetDeviceRotation(),
        screenProperty.GetDisplayMode(), screenProperty.GetBounds());
    auto currProperty = screenSession->GetScreenProperty();
    currProperty.SetDisplayOrientation(displayOrientation);
    currProperty.SetDeviceOrientation(deviceOrientation);
    screenSession->SetScreenProperty(currProperty);
    TLOGNFI(WmsLogTag::DMS, "DisplayOrientation is: %{public}d, deviceOrientation is: %{public}d",
        screenSession->GetScreenProperty().GetDisplayOrientation(),
        screenSession->GetScreenProperty().GetDeviceOrientation());
}

void ScreenSessionManager::OnFoldPropertyChange(ScreenId screenId, const ScreenProperty& newProperty,
    ScreenPropertyChangeReason reason, FoldDisplayMode displayMode)
{
    TLOGNFI(WmsLogTag::DMS, "screenId: %{public}" PRIu64 " reason: %{public}d", screenId, static_cast<int>(reason));
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
#ifdef FOLD_ABILITY_ENABLE
        if (foldScreenController_ != nullptr && !FoldScreenStateInternel::IsSecondaryDisplayFoldDevice()) {
            foldScreenController_->SetdisplayModeChangeStatus(false);
        }
#endif
        TLOGNFE(WmsLogTag::DMS, "clientProxy_ is null");
        return;
    }

    // 1. Configure properties prior to notifying the application.
    // 2. The reset operation is triggered subsequent to SCB completing property calculations.
    ScreenProperty midProperty;
    bool result = clientProxy->OnFoldPropertyChange(screenId, newProperty, reason, displayMode, midProperty);
    if (!result) {
        TLOGNFE(WmsLogTag::DMS, "result is failed");
#ifdef FOLD_ABILITY_ENABLE
        sptr<ScreenSession> screenSession = GetScreenSession(screenId);
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr, screenId: %{public}" PRIu64 "", screenId);
            return;
        }
        SuperFoldStatusChangeEvents changeEvent = newProperty.GetSuperFoldStatusChangeEvent();
        SuperFoldStateManager::GetInstance().HandleSuperFoldDisplayInServer(screenSession, changeEvent);
#endif
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "OnFoldPropertyChange get process data,screenId: %{public}" PRIu64
        ", rotation:%{public}f, width:%{public}f, height:%{public}f", screenId,
        midProperty.GetRotation(), midProperty.GetBounds().rect_.GetWidth(), midProperty.GetBounds().rect_.GetHeight());

    // update scb map when change displaymode
    UpdateScbDisplayModeMap();
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "Cannot get ScreenSession, screenId: %{public}" PRIu64"", screenId);
        return;
    }
    screenSession->UpdateScbScreenPropertyToServer(midProperty);

    // Temporarily set screen property for app while property change is in progress
    // SuperFoldDisplayDevice notify app when property is ready,so no need to modify
    if (!FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        Rotation rotation = Rotation::ROTATION_0;
        screenSession->AddRotationCorrection(rotation, displayMode);
        screenSession->SetRotationAndScreenRotationOnly(rotation);
        screenSession->SetOrientationMatchRotation(rotation, displayMode);
        TLOGD(WmsLogTag::DMS, "init rotation= %{public}u", rotation);
    }
}

void ScreenSessionManager::OnPowerStatusChange(DisplayPowerEvent event, EventStatus status,
    PowerStateChangeReason reason)
{
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER]event: %{public}d, status: %{public}d, reason: %{public}d",
        static_cast<int>(event),
        static_cast<int>(status), static_cast<int>(reason));
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER] clientProxy_ is null");
        return;
    }
    clientProxy->OnPowerStatusChanged(event, status, reason);
}

void ScreenSessionManager::OnSensorRotationChange(float sensorRotation, ScreenId screenId, bool isSwitchUser)
{
    TLOGD(WmsLogTag::WMS_ROTATION, "screenId: %{public}" PRIu64 " sensorRotation: %{public}f", screenId, sensorRotation);
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFI(WmsLogTag::WMS_ROTATION, "clientProxy_ is null");
        return;
    }
    clientProxy->OnSensorRotationChanged(screenId, sensorRotation, isSwitchUser);
}

void ScreenSessionManager::OnHoverStatusChange(int32_t hoverStatus, bool needRotate, ScreenId screenId)
{
    TLOGNFI(WmsLogTag::DMS, "screenId: %{public}" PRIu64 " hoverStatus: %{public}d", screenId, hoverStatus);
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFI(WmsLogTag::DMS, "clientProxy_ is null");
        return;
    }
    clientProxy->OnHoverStatusChanged(screenId, hoverStatus, needRotate);
}

void ScreenSessionManager::OnScreenOrientationChange(float screenOrientation, ScreenId screenId)
{
    TLOGNFI(WmsLogTag::DMS, "screenId: %{public}" PRIu64 " screenOrientation: %{public}f", screenId, screenOrientation);
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFI(WmsLogTag::DMS, "ClientProxy_ is null");
        return;
    }
    clientProxy->OnScreenOrientationChanged(screenId, screenOrientation);
}

void ScreenSessionManager::OnScreenOrientationChangeWithOptions(float screenOrientation,
    const OrientationOptions& options, ScreenId screenId)
{
    TLOGNFI(WmsLogTag::DMS,
        "screenId: %{public}" PRIu64 " orientation: %{public}f, needAnimation: %{public}d, ignRotLock: %{public}d",
        screenId, screenOrientation, options.needAnimation, options.ignoreRotationLock);
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFI(WmsLogTag::DMS, "ClientProxy_ is null");
        return;
    }
    clientProxy->OnScreenOrientationChangedWithOptions(screenId, screenOrientation, options);
}

void ScreenSessionManager::OnScreenRotationLockedChange(bool isLocked, ScreenId screenId)
{
    TLOGNFI(WmsLogTag::DMS, "screenId: %{public}" PRIu64 " isLocked: %{public}d", screenId, isLocked);
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFI(WmsLogTag::DMS, "ClientProxy_ is null");
        return;
    }
    clientProxy->OnScreenRotationLockedChanged(screenId, isLocked);
}

void ScreenSessionManager::OnCameraBackSelfieChange(bool isCameraBackSelfie, ScreenId screenId)
{
    TLOGNFI(WmsLogTag::DMS, "screenId: %{public}" PRIu64 " isCameraBackSelfie: %{public}d", screenId, isCameraBackSelfie);
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFI(WmsLogTag::DMS, "clientProxy_ is null");
        return;
    }
    clientProxy->OnCameraBackSelfieChanged(screenId, isCameraBackSelfie);
}

void ScreenSessionManager::NotifyClientProxyUpdateFoldDisplayMode(FoldDisplayMode displayMode)
{
    auto clientProxy = GetClientProxy();
    if (clientProxy) {
        TLOGNFI(WmsLogTag::DMS, "displayMode = %{public}d",
            static_cast<int>(displayMode));
        clientProxy->OnUpdateFoldDisplayMode(displayMode);
    }
}

void ScreenSessionManager::BlockScbByAvailabelBuffer()
{
    std::unique_lock<std::mutex> lock(scbBufferAvailableMutex_);
    if (DmUtils::safe_wait_for(scbBufferAvailableCV_, lock, std::chrono::milliseconds(CV_WAIT_BUFFER_AVAILABLE_MS))
        == std::cv_status::timeout) {
        TLOGNFI(WmsLogTag::DMS, "available wait scbBufferAvailableCV_ timeout");
    }
}

void ScreenSessionManager::ScbClientDeathCallback(int32_t deathScbPid)
{
    TLOGNFI(WmsLogTag::DMS, "Enter ScbClientDeathCallback, deathScbPid: %{public}d, currentScbPid: %{public}d",
        deathScbPid, currentScbPId_);
    std::unique_lock<std::mutex> lock(oldScbPidsMutex_);
    if (DmUtils::safe_wait_for(scbSwitchCV_, lock, std::chrono::milliseconds(CV_WAIT_SCBSWITCH_MS))
        == std::cv_status::timeout) {
        TLOGNFE(WmsLogTag::DMS, "set client task deathScbPid:%{public}d, timeout: %{public}d",
            deathScbPid, CV_WAIT_SCBSWITCH_MS);
    }
    {
        std::lock_guard<std::mutex> lock(clientProxyPidMapMutex_);
        auto iter = clientProxyPidMap_.find(deathScbPid);
        if (iter != clientProxyPidMap_.end() && iter->second == GetClientProxy()) {
            SetClientProxy(nullptr);
            TLOGNFI(WmsLogTag::DMS, "death callback and set clientProxy null");
        }
        clientProxyPidMap_.erase(deathScbPid);
    }
    if (currentScbPId_ == INVALID_SCB_PID) {
        SetClientProxy(nullptr);
        TLOGNFE(WmsLogTag::DMS, "Current scb pid is invalid, set clientProxy null");
    }
    std::ostringstream oss;
    oss << "Scb client death: " << deathScbPid;
    TLOGNFI(WmsLogTag::DMS, "%{public}s", oss.str().c_str());
    screenEventTracker_.RecordEvent(oss.str());
    oldScbPids_.erase(std::remove(oldScbPids_.begin(), oldScbPids_.end(), deathScbPid), oldScbPids_.end());
    {
        std::unique_lock<std::mutex> lock(oldScbDisplayModeMapMutex_);
        oldScbDisplayModeMap_.erase(deathScbPid);
    }
    deathPidVector_.push_back(deathScbPid);
}

void ScreenSessionManager::AddScbClientDeathRecipient(const sptr<IScreenSessionManagerClient>& scbClient,
    int32_t scbPid)
{
    sptr<ScbClientListenerDeathRecipient> scbClientDeathListener =
        new (std::nothrow) ScbClientListenerDeathRecipient(scbPid);
    if (scbClientDeathListener == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "add scb: %{public}d death listener failed", scbPid);
        return;
    }
    if (scbClient != nullptr && scbClient->AsObject() != nullptr) {
        TLOGNFI(WmsLogTag::DMS, "add scb: %{public}d death listener", scbPid);
        scbClient->AsObject()->AddDeathRecipient(scbClientDeathListener);
    }
}

void ScreenSessionManager::SwitchUser()
{
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "dms:SwitchUser");
#ifdef WM_MULTI_USR_ABILITY_ENABLE
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied, clientName: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return;
    }
    auto userId = GetUserIdByCallingUid();
    auto newScbPid = IPCSkeleton::GetCallingPid();
    if (userId == currentUserId_) {
        TLOGNFE(WmsLogTag::DMS, "switch user not change");
        return;
    }
    currentUserIdForSettings_ = userId;
    if (g_isPcDevice && userSwitching_) {
        std::unique_lock<std::mutex> lock(switchUserMutex_);
        if (DmUtils::safe_wait_for(switchUserCV_, lock, std::chrono::milliseconds(CV_WAIT_USERSWITCH_MS)) == std::cv_status::timeout) {
            TLOGNFI(WmsLogTag::DMS, "wait switchUserCV_ timeout");
            userSwitching_ = false;
        }
    }
    DisplayId defaultId = GetDefaultScreenId();
    int32_t oldUserId = currentUserId_;
    if (IsConcurrentUser()) {
        if (ActiveUser(userId, oldUserId, newScbPid)) {
            TLOGNFI(WmsLogTag::DMS, "activeuser success, oldUserId: %{public}d", oldUserId);
        } else {
            TLOGNFI(WmsLogTag::DMS, "use currentUserId_: %{public}d", oldUserId);
        }
    }
    SwitchScbNodeHandle(userId, oldUserId, newScbPid, false);
    NotifyWMSScreenConnected(userId, defaultId, false);
    ReportUserSwitch(userId);
#endif
}

void ScreenSessionManager::NotifyWMSScreenConnected(int32_t userId, DisplayId defaultId, bool isColdStart)
{
    if (IsConcurrentUser()) {
        std::vector<DisplayId> displayIds = GetUserDisplayIds(userId);
        for (const auto& displayId : displayIds) {
            MockSessionManagerService::GetInstance().NotifyWMSConnected(userId, displayId, isColdStart);
        }
    } else {
        MockSessionManagerService::GetInstance().NotifyWMSConnected(userId, defaultId, isColdStart);
    }
}

void ScreenSessionManager::SetDefaultMultiScreenModeWhenSwitchUser()
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "switching user, change screen mode.");
    if (!g_isPcDevice) {
        TLOGNFW(WmsLogTag::DMS, "not pc device.");
        return;
    }
#ifdef WM_MULTI_USR_ABILITY_ENABLE
    sptr<ScreenSession> innerSession = nullptr;
    sptr<ScreenSession> externalSession = nullptr;
    GetInternalAndExternalSession(innerSession, externalSession);
    if (!innerSession || !externalSession) {
        TLOGNFE(WmsLogTag::DMS, "screen session is null.");
        return;
    }
    UpdateSwitchUser(true);
    TLOGNFE(WmsLogTag::DMS, "innerSession screenId: %{public}" PRIu64 ", rsId: %{public}" PRIu64,
        innerSession->GetScreenId(), innerSession->GetRSScreenId());
    TLOGNFE(WmsLogTag::DMS, "externalSession screenId: %{public}" PRIu64 ", rsId: %{public}" PRIu64,
        externalSession->GetScreenId(), externalSession->GetRSScreenId());
    if (externalSession->GetScreenCombination() != ScreenCombination::SCREEN_MIRROR) {
        if (GetIsOuterOnlyMode()) {
            TLOGNFI(WmsLogTag::DMS, "exit outer only mode.");
            SetIsOuterOnlyMode(false);
            ExitOuterOnlyMode(innerSession->GetRSScreenId(), externalSession->GetRSScreenId(),
                MultiScreenMode::SCREEN_MIRROR);
            switchUserCV_.notify_all();
            UpdateSwitchUser(false);
        } else {
            TLOGNFI(WmsLogTag::DMS, "change to mirror.");
            SetIsOuterOnlyMode(false);
            MultiScreenModeChange(innerSession->GetRSScreenId(), externalSession->GetRSScreenId(), SCREEN_MIRROR);
        }
    } else {
        TLOGNFI(WmsLogTag::DMS, "already mirror.");
        switchUserCV_.notify_all();
        UpdateSwitchUser(false);
    }
#endif
}

FoldDisplayMode ScreenSessionManager::FindPidInDisplayModeMap(int32_t newScbPid)
{
    FoldDisplayMode oldScbDisplayMode = GetFoldDisplayMode();
    std::unique_lock<std::mutex> lock(oldScbDisplayModeMapMutex_);
    auto iter = oldScbDisplayModeMap_.find(newScbPid);
    TLOGNFI(WmsLogTag::DMS, "newScbPid: %{public}d, cur mode: %{public}u", newScbPid, oldScbDisplayMode);
    if (iter != oldScbDisplayModeMap_.end()) {
        oldScbDisplayMode = iter->second;
    }
    return oldScbDisplayMode;
}

void ScreenSessionManager::HandleFoldStatusChangeWhenSwitchUser(
    sptr<ScreenSession>& screenSession, FoldDisplayMode oldScbDisplayMode)
{
#ifdef WM_MULTI_USR_ABILITY_ENABLE
    auto foldStatus = GetFoldStatus();
    TLOGNFE(WmsLogTag::DMS, "old mode: %{public}u, cur mode: %{public}u", oldScbDisplayMode, GetFoldDisplayMode());
    
    if (FoldScreenStateInternel::IsSecondaryDisplayFoldDevice() ||
        FoldScreenStateInternel::IsSecondaryDisplaySuperFoldDevice()) {
        screenSession->UpdatePropertyByFoldControl(screenSession->GetScreenProperty());
        OnVerticalChangeBoundsWhenSwitchUser(screenSession, oldScbDisplayMode);
        ScreenPropertyChangeReason reason = FoldDisplayMode::MAIN == GetFoldDisplayMode() ?
            ScreenPropertyChangeReason::FOLD_SCREEN_FOLDING :
            ScreenPropertyChangeReason::FOLD_SCREEN_EXPAND_SWITCH_USER;
        screenSession->PropertyChange(screenSession->GetScreenProperty(), reason);
        return;
    }
    
    if (foldStatus == FoldStatus::EXPAND || foldStatus == FoldStatus::HALF_FOLD) {
        screenSession->UpdatePropertyByFoldControl(GetPhyScreenProperty(SCREEN_ID_FULL));
        OnBeforeScreenPropertyChange(foldStatus);
        screenSession->PropertyChange(screenSession->GetScreenProperty(),
            ScreenPropertyChangeReason::FOLD_SCREEN_EXPAND_SWITCH_USER);
        return;
    }
    
    if (foldStatus == FoldStatus::FOLDED) {
        screenSession->UpdatePropertyByFoldControl(GetPhyScreenProperty(SCREEN_ID_MAIN));
        OnBeforeScreenPropertyChange(foldStatus);
        screenSession->PropertyChange(screenSession->GetScreenProperty(),
            ScreenPropertyChangeReason::FOLD_SCREEN_FOLDING_SWITCH_USER);
        return;
    }
    
#ifdef FOLD_ABILITY_ENABLE
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        ScreenId screenId = screenSession->GetScreenId();
        SuperFoldStatus status = SuperFoldStateManager::GetInstance().GetCurrentStatus();
        OnSuperFoldStatusChange(screenId, status);
        TLOGNFI(WmsLogTag::DMS, "foldStatus: %{public}u", status);
        return;
    }
#endif
    
    TLOGNFE(WmsLogTag::DMS, "unsupport foldStatus: %{public}u", foldStatus);
#endif
}

void ScreenSessionManager::ScbStatusRecoveryWhenSwitchUser(std::vector<int32_t> oldScbPids, int32_t newScbPid)
{
#ifdef WM_MULTI_USR_ABILITY_ENABLE
    sptr<ScreenSession> screenSession = GetDefaultScreenSession();
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "fail to get default screenSession");
        return;
    }
    if (g_foldScreenFlag) {
        NotifyFoldStatusChanged(GetFoldStatus());
        NotifyDisplayModeChanged(GetFoldDisplayMode());
    }
    
    int64_t delayTime = 0;
    FoldDisplayMode oldScbDisplayMode = FindPidInDisplayModeMap(newScbPid);
    bool needHandleFoldChange = g_foldScreenFlag && oldScbDisplayMode != GetFoldDisplayMode() &&
        !FoldScreenStateInternel::IsDualDisplayFoldDevice();
    
    if (needHandleFoldChange) {
        delayTime = SWITCH_USER_DISPLAYMODE_CHANGE_DELAY;
        HandleFoldStatusChangeWhenSwitchUser(screenSession, oldScbDisplayMode);
    } else {
        screenSession->UpdateValidRotationToScb();
    }
    
    auto task = [=] {
        auto clientProxy = GetClientProxy();
        if (!clientProxy) {
            TLOGNFE(WmsLogTag::DMS, "ScbStatusRecoveryWhenSwitchUser clientProxy_ is null");
            return;
        }
        clientProxy->SwitchUserCallback(oldScbPids, newScbPid);
        RecoverMultiScreenModeWhenSwitchUser(oldScbPids, newScbPid);
    };
    taskScheduler_->PostAsyncTask(task, "clientProxy_ SwitchUserCallback task", delayTime);
#endif
}

Rotation ScreenSessionManager::GetOldDisplayModeRotation(FoldDisplayMode oldDisplayMode, Rotation rotation)
{
    auto currentDisplayMode = GetFoldDisplayMode();
    if (currentDisplayMode == oldDisplayMode) {
        return rotation;
    }
    auto oldRotationoffset = GetConfigCorrectionByDisplayMode(oldDisplayMode);
    auto rotationoffset = GetCurrentConfigCorrection();
    return static_cast<Rotation>(
        (static_cast<uint32_t>(rotation) - static_cast<uint32_t>(rotationoffset) +
        static_cast<uint32_t>(oldRotationoffset) + ROTATION_MOD) % ROTATION_MOD);
}
 
void ScreenSessionManager::SwapScreenWeightAndHeight(sptr<ScreenSession>& screenSession)
{
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    RRect bounds = screenSession->GetScreenProperty().GetBounds();
    auto lastWidth = bounds.rect_.GetWidth();
    auto lastHeight = bounds.rect_.GetHeight();
    RRect afterBounds =
        RRect({ 0, bounds.rect_.GetTop(), lastHeight, lastWidth}, 0.0f, 0.0f);
    screenSession->SetBounds(afterBounds);
    TLOGNFI(WmsLogTag::DMS, "before width:%{public}f, height:%{public}f,after width:%{public}f, height:%{public}f",
        lastWidth, lastHeight, afterBounds.rect_.GetWidth(), afterBounds.rect_.GetHeight());
}
 
void ScreenSessionManager::OnVerticalChangeBoundsWhenSwitchUser(sptr<ScreenSession>& screenSession,
    FoldDisplayMode oldScbDisplayMode)
{
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    auto bounds = screenSession->GetScreenProperty().GetBounds();
    auto rotation = screenSession->GetRotation();
    // set rotation to old displayMode
    auto oldRotation = GetOldDisplayModeRotation(oldScbDisplayMode, screenSession->GetRotation());
    screenSession->SetRotation(oldRotation);
    screenSession->SetBounds(bounds);
    auto correctionRotation = GetCurrentConfigCorrection();
    float rotationValue = (static_cast<uint32_t>(rotation) - static_cast<uint32_t>(correctionRotation) +
        ROTATION_MOD) % ROTATION_MOD * SECONDARY_ROTATION_90;
    if (std::fabs(rotationValue - SECONDARY_ROTATION_90) < FLT_EPSILON ||
        std::fabs(rotationValue - SECONDARY_ROTATION_270) < FLT_EPSILON ) {
        RRect afterBounds =
            RRect({ 0, bounds.rect_.GetTop(), bounds.rect_.GetHeight(), bounds.rect_.GetWidth()}, 0.0f, 0.0f);
        screenSession->SetBounds(afterBounds);
        TLOGNFI(WmsLogTag::DMS, "before width:%{public}f, height:%{public}f,after width:%{public}f, height:%{public}f",
            bounds.rect_.GetWidth(), bounds.rect_.GetHeight(),
            afterBounds.rect_.GetWidth(), afterBounds.rect_.GetHeight());
    }
}

void ScreenSessionManager::RecoverMultiScreenModeWhenSwitchUser(std::vector<int32_t> oldScbPids, int32_t newScbPid)
{
    if (!g_isPcDevice) {
        TLOGNFI(WmsLogTag::DMS, "not PC device, return before recover.");
        return;
    }
    bool extendScreenConnected = false;
    ScreenId extendScreenId = SCREEN_ID_INVALID;
    std::map<ScreenId, sptr<ScreenSession>> screenSessionMap;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMap = screenSessionMap_;
    }
    for (const auto& [screenId, screenSession] : screenSessionMap) {
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
            continue;
        }
        if (screenSession->GetScreenProperty().GetScreenType() == ScreenType::REAL &&
            screenSession->GetIsExtend()) {
            TLOGNFI(WmsLogTag::DMS, "recover extend screen, screenId = %{public}" PRIu64, screenId);
            extendScreenConnected = true;
            extendScreenId = screenId;
            RecoverMultiScreenMode(screenSession);
        } else if (screenSession->GetScreenProperty().GetScreenType() == ScreenType::REAL &&
            !screenSession->GetIsExtend()) {
            SetExtendedScreenFallbackPlan(screenId);
        }
    }
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        if (extendScreenConnected) {
            OnExtendScreenConnectStatusChange(extendScreenId, ExtendScreenConnectStatus::CONNECT);
        } else {
            OnExtendScreenConnectStatusChange(extendScreenId, ExtendScreenConnectStatus::DISCONNECT);
        }
    }
}

bool ScreenSessionManager::IsSuperFoldMultiPadMode()
{
    if (!FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
        return false;
    }
    if (!IS_SUPPORT_PC_MODE) {
        return false;
    }
    return !g_isPcDevice;
}

bool ScreenSessionManager::HandleSwitchPcMode(bool isTargetPcMode)
{
    if (!IS_SUPPORT_PC_MODE) {
        return g_isPcDevice;
    }
    {
        std::lock_guard<std::mutex> lock(pcModeSwitchMutex_);
        if (isTargetPcMode) {
            if (isPhyScreenConnected_) {
                HandlePhysicalMirrorColorSpace(GraphicCM_ColorSpaceType::GRAPHIC_CM_SRGB_FULL);
            }
            TLOGNFI(WmsLogTag::DMS, "PcMode change isPcDevice true");
            g_isPcDevice = true;
        } else {
            TLOGNFI(WmsLogTag::DMS, "PadMode change isPcDevice false");
            g_isPcDevice = false;
        }
        ReportModeChange(g_isPcDevice);
    }
    HandleFoldStatusWhenSwitchMode(isTargetPcMode);
    return g_isPcDevice;
}

void ScreenSessionManager::HandleFoldStatusWhenSwitchMode(bool isTargetPcMode)
{
#ifdef FOLD_ABILITY_ENABLE
    if (!FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
        return;
    }
    if (isTargetPcMode) {
        TLOGNFI(WmsLogTag::DMS, "switch to pc mode, replay sensor to recover fold status");
        SuperFoldSensorManager::GetInstance().SetStateMachineToActived();
    } else {
        TLOGNFI(WmsLogTag::DMS, "switch to pad mode, reset fold status to expand");
        SuperFoldStateManager::GetInstance().ResetSuperFoldStatus();
    }
#endif
}

void ScreenSessionManager::SwitchModeHandleExternalScreen(bool isSwitchToPcMode)
{
    if(!IS_SUPPORT_PC_MODE){
        return;
    }
    ConfigureDpi();
    std::ostringstream oss;
    std::vector<ScreenId> externalScreenIds;
    bool hasExternalScreen = false;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        for (const auto& iter : screenSessionMap_) {
            auto screenSession = iter.second;
            if (screenSession == nullptr) {
                continue;
            }
            ScreenId screenId = screenSession->GetScreenId();
            if (IsDefaultMirrorMode(screenId) && screenSession->GetIsRealScreen()) {
                externalScreenIds.emplace_back(screenId);
                hasExternalScreen = true;
                SetScreenNameWhenSwitchMode(screenSession, isSwitchToPcMode);
                screenSession->SetVirtualScreenFlag(isSwitchToPcMode ?
                    VirtualScreenFlag::DEFAULT : VirtualScreenFlag::CAST);
                oss << screenId << ",";
                SwitchModeOffScreenRenderingResetScreenProperty(screenSession, isSwitchToPcMode);
                screenSession->SetDensityInCurResolution(densityDpi_);
            }
        }
    }
    TLOGNFI(WmsLogTag::DMS, "screenIds:%{public}s", oss.str().c_str());
    if (hasExternalScreen) {
        ScreenId screenGroupId = SCREEN_GROUP_ID_DEFAULT;
        MakeMirror(SCREEN_ID_DEFAULT, externalScreenIds, screenGroupId);
        if (!isSwitchToPcMode) {
            TLOGNFI(WmsLogTag::DMS, "notify cast screen connect");
            NotifyCastWhenScreenConnectChange(true);
            NotifyScreenModeChange();
            ScreenPowerUtils::EnablePowerForceTimingOut();
            DisablePowerOffRenderControl(SCREEN_ID_FULL);
        } else {
            ScreenPowerUtils::DisablePowerForceTimingOut();
        }
    }
    HandlePhySessionWhenSwitchToPCMode();
    SwitchModeOffScreenRenderingAdapter(externalScreenIds);
    SetExtendScreenDpi();
}

void ScreenSessionManager::HandlePhySessionWhenSwitchToPCMode()
{
    if (!g_isPcDevice) {
        return;
    }
    sptr<ScreenSession> internalSession = GetInternalScreenSession();
    if (internalSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "internal session is null.");
        return;
    }
    sptr<ScreenSession> internalPhySession = GetOrCreatePhysicalScreenSession(internalSession->GetRSScreenId());
    if (internalPhySession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "internal phy session is null.");
        return;
    }
}

void ScreenSessionManager::SwitchModeOffScreenRenderingResetScreenProperty(const sptr<ScreenSession>& externalScreenSession,
    bool isSwitchToPcMode)
{
    if (externalScreenSession == nullptr) {
        TLOGNFI(WmsLogTag::DMS, "externalScreenSession is nullptr");
        return;
    }
    ScreenId screenId = externalScreenSession->GetScreenId();
    auto screenProperty = externalScreenSession->GetScreenProperty();
    if (isSwitchToPcMode) {
        InitExtendScreenProperty(screenId, externalScreenSession, screenProperty);
    } else {
        uint32_t screenRealWidth = screenProperty.GetScreenRealWidth();
        uint32_t screenRealHeight = screenProperty.GetScreenRealHeight();
        auto screenBounds = RRect({ 0, 0, screenRealWidth, screenRealHeight }, 0.0f, 0.0f);
        externalScreenSession->SetExtendProperty(screenBounds, true);
        TLOGNFI(WmsLogTag::DMS, "SetExtendProperty screenId:%{public}" PRIu64", width:%{public}d, height:%{public}d",
            screenId, screenRealWidth, screenRealHeight);
    }
}

void ScreenSessionManager::SwitchModeOffScreenRenderingAdapter(const std::vector<ScreenId>& externalScreenIds)
{
    if (externalScreenIds.empty()) {
        TLOGNFI(WmsLogTag::DMS, "externalScreenIds is empty");
        return;
    }
    for (const auto& screenId : externalScreenIds) {
        SetExtendedScreenFallbackPlan(screenId);
    }
}

void ScreenSessionManager::SetScreenNameWhenSwitchMode(const sptr<ScreenSession>& screenSession, bool isSwitchToPcMode)
{
    if (screenSession == nullptr) {
        TLOGNFI(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    std::string screenName = "UNKNOWN";
    if (isSwitchToPcMode) {
        ScreenId rsScreenId = screenIdManager_.ConvertToRsScreenId(screenSession->GetScreenId());
        BaseEdid edid;
        if (GetEdid(rsScreenId, edid)) {
            screenName = edid.displayProductName;
        } else {
            screenName = SCREEN_NAME_EXTEND;
        }
    } else {
        screenName = SCREEN_NAME_CAST;
    }
    screenSession->SetName(screenName);
    TLOGNFI(WmsLogTag::DMS, "screenName:%{public}s", screenName.c_str());
}

bool ScreenSessionManager::IsConcurrentUser()
{
    return ScreenSceneConfig::IsConcurrentUser();
}

bool ScreenSessionManager::ActiveUser(int32_t newUserId, int32_t& oldUserId, int32_t newScbPid)
{
    std::vector<DisplayId> displayIds;
    ErrCode err = AccountSA::OsAccountManager::GetForegroundOsAccountDisplayIds(newUserId, displayIds);
    if (err != ERR_OK) {
        TLOGNFE(WmsLogTag::DMS, "active user failed, get user display failed, errorCode: %{public}d, user: %{public}d",
            err, newUserId);
        return false;
    }
    if (displayIds.empty()) {
        TLOGNFE(WmsLogTag::DMS, "active user failed, user displayIds not found");
        return false;
    }
    {
        std::lock_guard<std::mutex> lock(displayConcurrentUserMapMutex_);
        oldUserId = INVALID_USER_ID;
        for (const auto& displayId : displayIds) {
            TLOGNFI(WmsLogTag::DMS, "add or update user info in displayConcurrentUserMap,"
                "newuserId: %{public}d, displayId: %{public}" PRIu64 ", newScbPid: %{public}d",
                newUserId, displayId, newScbPid);
            for (auto& [userId, UserInfo] : displayConcurrentUserMap_[displayId]) {
                if (UserInfo.isForeground) {
                    oldUserId = userId;
                    UserInfo.isForeground = false;
                    TLOGNFI(WmsLogTag::DMS, "deactivate user, userId: %{public}d, displayId: %{public}" PRIu64,
                        userId, displayId);
                }
            }
            displayConcurrentUserMap_[displayId][newUserId] = { true, newScbPid };
        }
    }
    for (const auto& displayId : displayIds) {
        ScreenSessionManagerAdapter::GetInstance().RemoveDisplayIdFromAllAgents(displayId);
        ScreenSessionManagerAdapter::GetInstance().AddDisplayIdToUserAgents(newUserId, displayId);
    }
    return true;
}

DisplayId ScreenSessionManager::GetUserDisplayId(int32_t targetUserId) const
{
    std::lock_guard<std::mutex> lock(displayConcurrentUserMapMutex_);
    for (const auto& [displayId, userMap] : displayConcurrentUserMap_) {
        auto it = userMap.find(targetUserId);
        if (it != userMap.end()) {
            // If the pid in deathPidVector, it means the user already been deactivated
            if (!CheckPidInDeathPidVector(it->second.pid)) {
                TLOGNFI(WmsLogTag::DMS, "find displayId: %{public}" PRIu64" with userId: %{public}d",
                    displayId, targetUserId);
                return displayId;
            }
        }
    }
    TLOGNFI(WmsLogTag::DMS, "find no displayId with userId: %{public}d", targetUserId);
    return DISPLAY_ID_INVALID;
}

DisplayId ScreenSessionManager::GetUserDefaultDisplayIdForConcurrentUser(int32_t targetUserId) const
{
    DisplayId id = DISPLAY_ID_INVALID;
    ErrCode err = AccountSA::OsAccountManager::GetForegroundOsAccountDisplayId(targetUserId, id);
    if (err != ERR_OK) {
        TLOGNFE(WmsLogTag::DMS, "errorCode: %{public}d, user: %{public}d", err, targetUserId);
        return DISPLAY_ID_INVALID;
    }
    TLOGD(WmsLogTag::DMS, "Foreground displayId: %{public}" PRIu64 ", user: %{public}d", id, targetUserId);
    // check the user state from map
    std::lock_guard<std::mutex> lock(displayConcurrentUserMapMutex_);
    for (const auto& [displayId, userMap] : displayConcurrentUserMap_) {
        auto it = userMap.find(targetUserId);
        if (it != userMap.end() && displayId == id) {
            // If the pid in deathPidVector, it means the user already been deactivated
            if (!CheckPidInDeathPidVector(it->second.pid)) {
                TLOGNFI(WmsLogTag::DMS, "find displayId: %{public}" PRIu64 " with userId: %{public}d",
                    displayId, targetUserId);
                return displayId;
            }
        }
    }
    TLOGD(WmsLogTag::DMS, "find no displayId with userId: %{public}d", targetUserId);
    return DISPLAY_ID_INVALID;
}

std::vector<DisplayId> ScreenSessionManager::GetUserDisplayIds(int32_t targetUserId) const
{
    std::lock_guard<std::mutex> lock(displayConcurrentUserMapMutex_);
    std::vector<DisplayId> userDisplayIds;
    for (const auto& [displayId, userMap] : displayConcurrentUserMap_) {
        auto it = userMap.find(targetUserId);
        if (it != userMap.end()) {
            // If the pid in deathPidVector, it means the user already been deactivated
            if (it->second.isForeground && !CheckPidInDeathPidVector(it->second.pid)) {
                TLOGNFI(WmsLogTag::DMS, "find displayId: %{public}" PRIu64" with userId: %{public}d",
                    displayId, targetUserId);
                userDisplayIds.emplace_back(displayId);
            }
        }
    }
    return userDisplayIds;
}

std::vector<DisplayId> ScreenSessionManager::GetUserVirtualDisplayIds(int32_t targetUserId) const
{
    std::lock_guard<std::mutex> lock(concurrentUserVirtualScreenMapMutex_);
    std::vector<DisplayId> userDisplayIds;
    auto iter = concurrentUserVirtualScreenMap_.find(targetUserId);
    if (iter != concurrentUserVirtualScreenMap_.end()) {
        userDisplayIds = iter->second;
    }
    if (SessionPermission::IsSACalling()) {
        std::lock_guard<std::mutex> lock(saUserVirtualScreensMutex_);
        userDisplayIds.insert(userDisplayIds.end(), SAUserVirtualScreens_.begin(), SAUserVirtualScreens_.end());
    }
    for (auto id : userDisplayIds) {
        TLOGI(WmsLogTag::DMS, "targetUserId:%{public}d userDisplayIds size:%{public}d id:%{public}" PRIu64,
            targetUserId, static_cast<int32_t>(userDisplayIds.size()), id);
    }
    return userDisplayIds;
}

bool ScreenSessionManager::IsDisplayAccessAllowed(const DisplayId& displayId)
{
    if (!IsConcurrentUser() || SessionPermission::IsSACalling()) {
        return true;
    }
    int32_t userId = GetUserIdByCallingUid();

    if (userId == USER_ID_DEFAULT) {
        TLOGI(WmsLogTag::DMS, "displayId:%{public}" PRIu64 " userId: %{public}d", displayId, userId);
        return true;
    }

    std::vector<DisplayId> userDisplayIds;
    std::vector<DisplayId> userRealDisplayIds = GetUserDisplayIds(userId);
    std::vector<DisplayId> userVirtualDisplayIds = GetUserVirtualDisplayIds(userId);
    userDisplayIds.insert(userDisplayIds.end(), userRealDisplayIds.begin(), userRealDisplayIds.end());
    userDisplayIds.insert(userDisplayIds.end(), userVirtualDisplayIds.begin(), userVirtualDisplayIds.end());

    auto it = std::find(userDisplayIds.begin(), userDisplayIds.end(), displayId);
    bool belongsToUser = (it != userDisplayIds.end());
    TLOGI(WmsLogTag::DMS, "displayId:%{public}" PRIu64 " userId:%{public}d belongsToUser:%{public}d",
        displayId, userId, belongsToUser);
    return belongsToUser;
}

void ScreenSessionManager::SetClient(const sptr<IScreenSessionManagerClient>& client)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied, clientName: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return;
    }
    if (!client) {
        TLOGNFE(WmsLogTag::DMS, "SetClient client is null");
        return;
    }
    bool isPcMode = system::GetBoolParameter(IS_PC_MODE_KEY, false);
    HandleSwitchPcMode(isPcMode);
    if (g_isPcDevice && userSwitching_) {
        std::unique_lock<std::mutex> lock(switchUserMutex_);
        if (DmUtils::safe_wait_for(switchUserCV_, lock, std::chrono::milliseconds(CV_WAIT_USERSWITCH_MS)) == std::cv_status::timeout) {
            TLOGNFE(WmsLogTag::DMS, "wait switchUserCV_ timeout");
            userSwitching_ = false;
        }
    }
    SetClientProxy(client);
    auto userId = GetUserIdByCallingUid();
    auto newScbPid = IPCSkeleton::GetCallingPid();
    {
        std::lock_guard<std::recursive_mutex> lock(userPidMapMutex_);
        userPidMap_[userId] = newScbPid;
    }
    {
        std::lock_guard<std::mutex> lock(clientProxyPidMapMutex_);
        clientProxyPidMap_[newScbPid] = client;
    }

    std::ostringstream oss;
    oss << "set client userId: " << userId
        << " newScbPid: " << newScbPid
        << " clientName: " << SysCapUtil::GetClientName();
    TLOGNFI(WmsLogTag::DMS, "%{public}s", oss.str().c_str());
    screenEventTracker_.RecordEvent(oss.str());
    currentUserIdForSettings_ = userId;
    int32_t oldUserId = currentUserId_;
    DisplayId defaultId = GetDefaultScreenId();
    if (IsConcurrentUser()) {
        if (ActiveUser(userId, oldUserId, newScbPid)) {
            TLOGNFI(WmsLogTag::DMS, "activeuser success, oldUserId: %{public}d", oldUserId);
        } else {
            TLOGNFI(WmsLogTag::DMS, "use currentUserId_: %{public}d", oldUserId);
        }
    }
    SwitchUserDealUserDisplayNode(userId, oldUserId);
    SwitchModeHandleExternalScreen(isPcMode);
    NotifyWMSScreenConnected(userId, defaultId, true);
    NotifyClientProxyUpdateFoldDisplayMode(GetFoldDisplayMode());
    SetClientInner(userId, oldUserId, client);
    SwitchScbNodeHandle(userId, oldUserId, newScbPid, true);
    AddScbClientDeathRecipient(client, newScbPid);
    SwitchUserResetDisplayNodeScreenId();
    ReportUserSwitch(userId);
}

void ScreenSessionManager::SwitchUserResetDisplayNodeScreenId()
{
    static bool isNeedSwitchScreen = FoldScreenStateInternel::IsSingleDisplayPocketFoldDevice() ||
        FoldScreenStateInternel::IsSingleDisplayFoldDevice() ||
        FoldScreenStateInternel::IsSingleDisplaySuperFoldDevice() ||
        FoldScreenStateInternel::IsSecondaryDisplaySuperFoldDevice();
    if (isNeedSwitchScreen) {
        FoldDisplayMode displayMode = GetFoldDisplayMode();
        if (displayMode == FoldDisplayMode::MAIN) {
            TLOGNFI(WmsLogTag::DMS, "switch screen to main");
            SetDisplayNodeScreenId(SCREEN_ID_FULL, SCREEN_ID_MAIN);
        } else {
            TLOGNFI(WmsLogTag::DMS, "switch screen to full");
            SetDisplayNodeScreenId(SCREEN_ID_FULL, SCREEN_ID_FULL);
        }
    }
}

void ScreenSessionManager::HandleResolutionEffectAfterSwitchUser() {
    if (!IS_SUPPORT_RESOLUTION_EFFECT_CHANGE || (!g_isPcDevice && IS_OS_SWITCH_PAD_NEED_RECOVER)) {
        return;
    }
    RecoveryResolutionEffect();
    // Re-register on every product: the observer binds to the settings table of the user
    // current at registration time, so after a switch it keeps watching the OLD user's
    // table and toggles made in the new user never fire (they only take effect on the next
    // rotation-triggered re-read, e.g. screen off/on). The historical IS_SUPPORT_PC_MODE
    // skip guarded the fresh registration's initial callback from racing the pc-mode flag;
    // both switch paths settle that flag (HandleSwitchPcMode in SetClient / HotSwitch)
    // before reaching here, so the re-register is safe.
    ScreenSettingHelper::UnregisterSettingResolutionEffectObserver();
    RegisterSettingResolutionEffectObserver();
    if (g_setLocalResolution) {
        ScreenSettingHelper::UnregisterSettingCustomResolutionObserver();
        RegisterSettingCustomResolutionObserver();
    }
    //ensure updateavilibearea success after switch user
    auto internalSession = GetInternalScreenSession();
    if (internalSession == nullptr) {
        TLOGE(WmsLogTag::DMS, "Internal Session null");
        return;
    }
    if (g_isPcDevice) {
        internalSession->PropertyChange(internalSession->GetScreenProperty(), ScreenPropertyChangeReason::CHANGE_MODE);
    }
}

void ScreenSessionManager::SwitchScbNodeHandle(int32_t newUserId, int32_t oldUserId, int32_t newScbPid, bool coldBoot)
{
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "dms:SwitchScbNodeHandle");
#ifdef WM_MULTI_USR_ABILITY_ENABLE
    std::ostringstream oss;
    oss << "  oldUserId: " << oldUserId
        << "  currentScbPId: " << currentScbPId_
        << "  newUserId: " << newUserId
        << "  newScbPid: " << newScbPid
        << "  coldBoot: " << static_cast<int32_t>(coldBoot);
    TLOGNFI(WmsLogTag::DMS, "%{public}s", oss.str().c_str());
    screenEventTracker_.RecordEvent(oss.str());

    HandleNewUserDisplayNode(newUserId, oldUserId, coldBoot);
    std::unique_lock<std::mutex> lock(oldScbPidsMutex_);
    if (currentScbPId_ != INVALID_SCB_PID) {
        auto pidIter = std::find(oldScbPids_.begin(), oldScbPids_.end(), currentScbPId_);
        if (pidIter == oldScbPids_.end() && currentScbPId_ > 0) {
            oldScbPids_.emplace_back(currentScbPId_);
        }
        oldScbPids_.erase(std::remove(oldScbPids_.begin(), oldScbPids_.end(), newScbPid), oldScbPids_.end());
        if (oldScbPids_.size() == 0) {
            TLOGNFE(WmsLogTag::DMS, "swicth user failed, oldScbPids is null");
            screenEventTracker_.RecordEvent("swicth user failed, oldScbPids is null");
        }
    }
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFE(WmsLogTag::DMS, "clientProxy is null");
        return;
    }
    // switch user
    bool isNeedSwitchWait = false;
    if (coldBoot) {
        clientProxy->SwitchUserCallback(oldScbPids_, newScbPid);
        {
            std::lock_guard<std::mutex> lock(multiClientProxyMapMutex_);
            multiClientProxyMap_[newUserId] = clientProxy;
        }
        UpdateScbDisplayModeMap();
    } else {
        isNeedSwitchWait = (GetFoldDisplayMode() != FindPidInDisplayModeMap(newScbPid));
        HotSwitch(newUserId, newScbPid);
    }
    UpdateDisplayScaleState(GetDefaultScreenId());
    WaitSwitchUserAnimationFinishTask(newUserId, oldUserId, isNeedSwitchWait, coldBoot);
    currentUserId_ = newUserId;
    currentScbPId_ = newScbPid;
    scbSwitchCV_.notify_all();
    HandleResolutionEffectAfterSwitchUser();
#endif
}

void ScreenSessionManager::NotifyCastWhenSwitchScbNode()
{
    std::map<ScreenId, sptr<ScreenSession>> screenSessionMapCopy;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMapCopy = screenSessionMap_;
    }
    for (const auto& sessionIt : screenSessionMapCopy) {
        auto screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr, screenId:%{public}" PRIu64"", sessionIt.first);
            continue;
        }
        if (screenSession->GetScreenProperty().GetScreenType() != ScreenType::REAL ||
            !IsDefaultMirrorMode(screenSession->GetScreenId())) {
            TLOGNFE(WmsLogTag::DMS, "screen is not real or external, screenId:%{public}" PRIu64"", sessionIt.first);
            continue;
        }
        bool isScreenMirror = screenSession ->GetScreenCombination() == ScreenCombination::SCREEN_MIRROR;
        NotifyCastWhenScreenConnectChange(isScreenMirror);
        return;
    }
}

void ScreenSessionManager::NotifyOnehopDeviceDown()
{
#ifdef FOLD_ABILITY_ENABLE
    SuperFoldSensorManager::GetInstance().HandleOnehopDeviceDown();
#endif
}

void ScreenSessionManager::HotSwitch(int32_t newUserId, int32_t newScbPid)
{
    // hot switch
    std::map<int32_t, sptr<IScreenSessionManagerClient>> multiClientProxyMapCopy;
    {
        std::lock_guard<std::mutex> lock(multiClientProxyMapMutex_);
        multiClientProxyMapCopy = multiClientProxyMap_;
    }
    if (multiClientProxyMapCopy.count(newUserId) == 0) {
        TLOGNFE(WmsLogTag::DMS, "not found client proxy. userId:%{public}d.", newUserId);
        return;
    }
    if (newUserId == currentUserId_) {
        TLOGNFI(WmsLogTag::DMS, "switch user not change");
        return;
    }
    if (FoldScreenStateInternel::IsSingleDisplayPocketFoldDevice() ||
        FoldScreenStateInternel::IsSingleDisplaySuperFoldDevice()) {
        // Delete the screen whose ID is 5 generated by Coordination before switching the private space.
        SessionOption option = {
            .screenId_ = SCREEN_ID_MAIN
        };
        auto clientProxy = GetClientProxy();
        if (clientProxy) {
            clientProxy->OnScreenConnectionChanged(option, ScreenEvent::DISCONNECTED);
        }
    }
    SetClientProxy(multiClientProxyMapCopy[newUserId]);
    bool isTargetUserPcDevice = g_isPcDevice;
    {
        std::lock_guard<std::mutex> lock(userIdDisplayInfoMapMutex_);
        auto iter = userIdDisplayInfoMap_.find(newUserId);
        if (iter != userIdDisplayInfoMap_.end()) {
            isTargetUserPcDevice = iter->second.isPcDevice;
        }
    }
    if (isTargetUserPcDevice != g_isPcDevice) {
        TLOGNFI(WmsLogTag::DMS, "HotSwitch userId:%{public}d, change isPcDevice from %{public}d to %{public}d",
            newUserId, g_isPcDevice, isTargetUserPcDevice);
        HandleSwitchPcMode(isTargetUserPcDevice);
        SwitchModeHandleExternalScreen(isTargetUserPcDevice);
    }
    ScbStatusRecoveryWhenSwitchUser(oldScbPids_, newScbPid);
}

int32_t ScreenSessionManager::GetCurrentUserId()
{
    return currentUserIdForSettings_;
}

void ScreenSessionManager::SetClientInner(int32_t newUserId, int32_t oldUserId,
    const sptr<IScreenSessionManagerClient>& clientProxy)
{
    if (!clientProxy) {
        TLOGNFE(WmsLogTag::DMS, "clientProxy is null");
        return;
    }
    bool isSuperFoldDeviceBootUp = FoldScreenStateInternel::IsSuperFoldDisplayDevice() && IsFirstSCBConnect();
    std::vector<DisplayId> targetDisplays = GetUserDisplayIds(newUserId);
    std::map<ScreenId, sptr<ScreenSession>> screenSessionMap;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMap = screenSessionMap_;
    }
    for (auto& iter : screenSessionMap) {
        if (!iter.second) {
            TLOGNFI(WmsLogTag::DMS, "not notify screen: %{public}" PRIu64 " to user: %{public}d", iter.first, newUserId);
            continue;
        }
        if (isSuperFoldDeviceBootUp && iter.second->isInternal_) {
            iter.second->SetHorizontalRotation();
#ifdef FOLD_ABILITY_ENABLE
            SuperFoldStatus status = SuperFoldStateManager::GetInstance().GetCurrentStatus();
            OnSuperFoldStatusChange(iter.first, status);
            TLOGNFI(WmsLogTag::DMS, "foldStatus: %{public}u", status);
#endif
        }
        if (IsConcurrentUser()) {
            if (std::find(targetDisplays.begin(), targetDisplays.end(), iter.first) == targetDisplays.end()) {
                continue;
            }
        }
        TLOGNFI(WmsLogTag::DMS, "notify screen: %{public}" PRIu64" to user: %{public}d", iter.first, newUserId);
        if (isSuperFoldDeviceBootUp && iter.second->isInternal_) {
            iter.second->SetHorizontalRotation();
        }
        // In the rotating state, after scb restarts, the screen information needs to be reset.
        HandleScreenRotationAndBoundsWhenSetClient(iter.second);
        if (iter.second->GetScreenCombination() == ScreenCombination::SCREEN_MIRROR) {
            TLOGNFI(WmsLogTag::DMS, "current screen is extend and mirror, return before OnScreenConnectionChanged");
            RecoverMultiScreenMode(iter.second);
            continue;
        }
        clientProxy->OnScreenConnectionChanged(GetSessionOption(iter.second, iter.first), ScreenEvent::CONNECTED);
        RecoverMultiScreenMode(iter.second);
    }
}  

void ScreenSessionManager::HandleScreenRotationAndBoundsWhenSetClient(sptr<ScreenSession>& screenSession)
{
    float phyWidth = 0.0f;
    float phyHeight = 0.0f;
    bool isReset = true;
    int32_t boundaryOffset = 0;
    ScreenId screenId = screenSession->GetScreenId();
    GetCurrentScreenPhyBounds(phyWidth, phyHeight, isReset, screenId);
    auto localRotation = screenSession->GetRotation();
    if (FoldScreenStateInternel::IsSecondaryDisplayFoldDevice()) {
        FoldDisplayMode displayMode = GetFoldDisplayMode();
        if (displayMode == FoldDisplayMode::FULL) {
            boundaryOffset = static_cast<int32_t>(screenParams_[FULL_STATUS_OFFSET_X]);
            phyWidth = screenParams_[FULL_STATUS_WIDTH];
        } else if (displayMode == FoldDisplayMode::MAIN) {
            phyWidth = screenParams_[MAIN_STATUS_WIDTH];
            phyHeight = screenParams_[MAIN_STATUS_HEIGHT];
        }
    }
    TLOGNFI(WmsLogTag::DMS, "phyWidth:%{public}f, phyHeight:%{public}f, localRotation:%{public}u",
        phyWidth, phyHeight, localRotation);
    if (FoldScreenStateInternel::IsSecondaryDisplayFoldDevice() ||
        FoldScreenStateInternel::IsLoadDmsExt()) {
        auto bounds = screenSession->GetScreenProperty().GetBounds();
        screenSession->SetRotation(Rotation::ROTATION_0);
        TLOGNFI(WmsLogTag::DMS, "rotation:%{public}d", screenSession->GetRotation());
        screenSession->SetBounds(bounds);
        auto rotationWithoutCorrection = RemoveRotationCorrection(localRotation);
        if ((rotationWithoutCorrection == Rotation::ROTATION_90 || rotationWithoutCorrection == Rotation::ROTATION_270)
            && !IsFirstSCBConnect()) {
            SwapScreenWeightAndHeight(screenSession);
        }
    } else if (!FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        bool isModeChanged = localRotation != Rotation::ROTATION_0;
        if (isModeChanged && isReset) {
            TLOGNFI(WmsLogTag::DMS, "screen(id:%{public}" PRIu64 ") current is not default mode, reset it", screenId);
            SetRotation(screenId, Rotation::ROTATION_0, false);
            SetPhysicalRotationClientInner(screenId, 0);
            screenSession->SetDisplayBoundary(RectF(0, boundaryOffset, phyWidth, phyHeight), 0);
        }
    }
}

void ScreenSessionManager::SetPhysicalRotationClientInner(ScreenId screenId, int rotation)
{
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "fail, cannot find screen %{public}" PRIu64"",
            screenId);
        return;
    }
    screenSession->SetPhysicalRotation(rotation);
    screenSession->SetScreenComponentRotation(rotation);
    TLOGNFI(WmsLogTag::DMS, "SetPhysicalRotationClientInner end");
}

void ScreenSessionManager::HandleDefaultMultiScreenMode(sptr<ScreenSession> internalSession,
    sptr<ScreenSession> screenSession)
{
    if (internalSession == nullptr || screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "Session is nullptr");
        return;
    }
    ScreenId innerRsId = internalSession->GetRSScreenId();
    ScreenId externalRsId = screenSession->GetRSScreenId();
    if (innerRsId == externalRsId) {
        TLOGNFW(WmsLogTag::DMS, "same rsId: %{public}" PRIu64, innerRsId);
        return;
    }
    if (IS_SUPPORT_PC_MODE && !FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
        TLOGNFI(WmsLogTag::DMS, "default mode mirror");
        SetMultiScreenMode(innerRsId, externalRsId, MultiScreenMode::SCREEN_MIRROR);
        ReportHandleScreenEvent(ScreenEvent::CONNECTED, ScreenCombination::SCREEN_MIRROR);
    } else {
        TLOGNFI(WmsLogTag::DMS, "default mode extend");
        SetMultiScreenMode(innerRsId, externalRsId, MultiScreenMode::SCREEN_EXTEND);
        SetMultiScreenDefaultRelativePosition();
        ReportHandleScreenEvent(ScreenEvent::CONNECTED, ScreenCombination::SCREEN_EXTEND);
    }
}

void ScreenSessionManager::RecoverMultiScreenMode(sptr<ScreenSession> screenSession)
{
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is null!");
        return;
    }
    if (!g_isPcDevice || screenSession->GetScreenProperty().GetScreenType() != ScreenType::REAL) {
        TLOGNFI(WmsLogTag::DMS, "not real screen, no need recover");
        return;
    }
    if (isDeviceShutDown_) {
        TLOGNFI(WmsLogTag::DMS, "device shut down, no need recover!");
        isDeviceShutDown_ = false;
        return;
    }
    sptr<ScreenSession> internalSession = nullptr;
    if (HasInternalScreen()) {
        internalSession = GetInternalScreenSession();
    } else {
        internalSession = GetLastMainScreenSession(screenSession->GetRSScreenId());
    }
    if (!RecoverRestoredMultiScreenMode(screenSession)) {
        HandleDefaultMultiScreenMode(internalSession, screenSession);
    }
    sptr<ScreenSession> newInternalSession = GetInternalScreenSession();
    if (newInternalSession != nullptr && internalSession != nullptr &&
        internalSession->GetScreenId() != newInternalSession->GetScreenId()) {
        TLOGNFW(WmsLogTag::DMS, "main screen changed, reset screenSession.");
        screenSession = internalSession;
    }
    SetExtendedScreenFallbackPlan(screenSession->GetScreenId());
    if (screenSession->GetScreenCombination() == ScreenCombination::SCREEN_EXTEND) {
        screenSession->PropertyChange(screenSession->GetScreenProperty(),
            ScreenPropertyChangeReason::UNDEFINED);
    }
}

void ScreenSessionManager::GetCurrentScreenPhyBounds(float& phyWidth, float& phyHeight,
                                                     bool& isReset, const ScreenId& screenId)
{
#ifdef FOLD_ABILITY_ENABLE
    if (foldScreenController_ != nullptr) {
        FoldDisplayMode displayMode = GetFoldDisplayMode();
        TLOGNFI(WmsLogTag::DMS, "fold screen with displayMode = %{public}u", displayMode);
        if (FoldScreenStateInternel::IsDualDisplayFoldDevice()) {
            auto phyBounds = GetPhyScreenProperty(screenId).GetPhyBounds();
            phyWidth = phyBounds.rect_.width_;
            phyHeight = phyBounds.rect_.height_;
            if (displayMode == FoldDisplayMode::UNKNOWN) {
                isReset = false;
            }
            return;
        }
        if (displayMode == FoldDisplayMode::MAIN) {
            auto phyBounds = GetPhyScreenProperty(SCREEN_ID_MAIN).GetPhyBounds();
            phyWidth = phyBounds.rect_.width_;
            phyHeight = phyBounds.rect_.height_;
        } else if (displayMode == FoldDisplayMode::FULL || displayMode == FoldDisplayMode::GLOBAL_FULL) {
            auto phyBounds = GetPhyScreenProperty(SCREEN_ID_FULL).GetPhyBounds();
            phyWidth = phyBounds.rect_.width_;
            phyHeight = phyBounds.rect_.height_;
            if (g_screenRotationOffSet == ROTATION_90 || g_screenRotationOffSet == ROTATION_270) {
                std::swap(phyWidth, phyHeight);
            }
        } else {
            isReset = false;
        }
        return;
    }
#endif
    int id = HiviewDFX::XCollie::GetInstance().SetTimer("GetCurrentScreenPhyBounds", XCOLLIE_TIMEOUT_10S, nullptr,
        nullptr, HiviewDFX::XCOLLIE_FLAG_LOG);
    ScreenId rsScreenId = screenId;
    if (IsConcurrentUser()) {
        if (!screenIdManager_.ConvertToRsScreenId(screenId, rsScreenId)) {
            rsScreenId = screenId;
        }
    }
    auto remoteScreenMode = rsInterface_.GetScreenActiveMode(rsScreenId);
    HiviewDFX::XCollie::GetInstance().CancelTimer(id);
    phyWidth = remoteScreenMode.GetScreenWidth();
    phyHeight = remoteScreenMode.GetScreenHeight();
}

ScreenProperty ScreenSessionManager::GetScreenProperty(ScreenId screenId)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        std::string clientName = SysCapUtil::GetClientName();
        TLOGNFE(WmsLogTag::DMS, "Permission Denied.calling: %{public}s, pid: %{public}d",
            clientName.c_str(), IPCSkeleton::GetCallingPid());
        return {};
    }
    DmsXcollie dmsXcollie("DMS:GetScreenProperty", XCOLLIE_TIMEOUT_10S);
    auto screenSession = GetScreenSession(screenId);
    if (!screenSession) {
        TLOGNFI(WmsLogTag::DMS, "screenSession is null");
        return {};
    }
    return screenSession->GetScreenProperty();
}

std::shared_ptr<RSDisplayNode> ScreenSessionManager::GetDisplayNode(ScreenId screenId)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        std::string clientName = SysCapUtil::GetClientName();
        TLOGNFE(WmsLogTag::DMS, "Permission Denied.calling: %{public}s, pid: %{public}d",
            clientName.c_str(), IPCSkeleton::GetCallingPid());
        return nullptr;
    }
    DmsXcollie dmsXcollie("DMS:GetDisplayNode", XCOLLIE_TIMEOUT_10S);
    auto screenSession = GetScreenSession(screenId);
    if (!screenSession) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is null");
        return nullptr;
    }
    return screenSession->GetDisplayNode();
}

sptr<ScreenSession> ScreenSessionManager::CreateScreenSessionForAnim(ScreenId screenId)
{
    TLOGW(WmsLogTag::DMS, "[DMS_ANIM], create screen session for anim, Id: %{public}" PRIu64, screenId);
    auto screenSession = GetScreenSession(SCREEN_ID_FULL);
    if (screenSession == nullptr) {
        TLOGE(WmsLogTag::DMS, "[DMS_ANIM]screenSession is null, screenId: %{public}" PRIu64, screenId);
        return nullptr;
    }
    auto iter = phyScreenPropMap_.find(screenId);
    if (iter == phyScreenPropMap_.end()) {
        TLOGNFI(WmsLogTag::DMS, "[DMS_ANIM]error,id:%{public}" PRIu64, screenId);
        return nullptr;
    }
 
    ScreenId defScreenId = GetDefaultScreenId();
    ScreenSessionConfig config = {
        .screenId = screenId,
        .rsId = screenId,
        .defaultScreenId = defScreenId,
        .name = "SubScreen",
        .property = iter->second,
        .renderSession = screenSession->GetRenderSession(),
    };
 
    sptr<ScreenSession> tmpScreen = new ScreenSession(config, ScreenSessionReason::CREATE_SESSION_FOR_REAL);
    auto rsUIDirector = tmpScreen->GetRSUIDirector();
    if (rsUIDirector != nullptr) {
        rsUIDirector->SetUITaskRunner([this](const std::function<void()>& task, uint32_t delay) {
            if (taskScheduler_ != nullptr) {
                auto taskCopy = task;
                taskScheduler_->PostAsyncTask(std::move(taskCopy), "FoldAnimRSCallback", delay);
            }
        }, 0, true);
        TLOGI(WmsLogTag::DMS, "[DMS_ANIM] anim RSUIDirector task runner set, screenId: %{public}" PRIu64,
            screenId);
    } else {
        TLOGW(WmsLogTag::DMS, "[DMS_ANIM] anim RSUIDirector is null, screenId: %{public}" PRIu64, screenId);
    }
    return tmpScreen;
}

ScreenCombination ScreenSessionManager::GetScreenCombination(ScreenId screenId)
{
    DmsXcollie dmsXcollie("DMS:GetScreenCombination", XCOLLIE_TIMEOUT_10S);
    auto screenSession = GetScreenSession(screenId);
    if (!screenSession) {
        TLOGNFI(WmsLogTag::DMS, "screenSession is null");
        return ScreenCombination::SCREEN_ALONE;
    }
    return screenSession->GetScreenCombination();
}

int ScreenSessionManager::Dump(int fd, const std::vector<std::u16string>& args)
{
    TLOGNFI(WmsLogTag::DMS, "Dump begin");
    sptr<ScreenSessionDumper> dumper = new ScreenSessionDumper(fd, args);
    if (dumper == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "dumper is nullptr");
        return -1;
    }
    {
        std::lock_guard<std::mutex> lock(freezedPidListMutex_);
        dumper->DumpFreezedPidList(freezedPidList_);
    }
    dumper->DumpEventTracker(screenEventTracker_);
    {
        std::lock_guard<std::mutex> lock(oldScbPidsMutex_);
        dumper->DumpMultiUserInfo(oldScbPids_, currentUserId_, currentScbPId_);
    }
    dumper->ExecuteDumpCmd();
    TLOGNFI(WmsLogTag::DMS, "dump end");
    return 0;
}

void ScreenSessionManager::TriggerFoldStatusChange(FoldStatus foldStatus)
{
#ifdef FOLD_ABILITY_ENABLE
    TLOGNFI(WmsLogTag::DMS, "enter foldStatus = %{public}d.", foldStatus);
    if (foldScreenController_ == nullptr) {
        return;
    }
    foldScreenController_->SetFoldStatus(foldStatus);
    FoldDisplayMode displayMode = foldScreenController_->GetModeMatchStatus();
    SetFoldDisplayMode(displayMode);
    NotifyFoldStatusChanged(foldStatus);
#endif
}

int ScreenSessionManager::NotifyFoldStatusChanged(const std::string& statusParam)
{
#ifdef FOLD_ABILITY_ENABLE
    TLOGNFI(WmsLogTag::DMS, "is dump log");
    if (statusParam.empty()) {
        return -1;
    }
    FoldStatus foldStatus = FoldStatus::UNKNOWN;
    FoldDisplayMode displayMode = FoldDisplayMode::UNKNOWN;
    if (statusParam == STATUS_FOLD_HALF) {
        foldStatus = FoldStatus::HALF_FOLD;
        displayMode = FoldDisplayMode::FULL;
    } else if (statusParam == STATUS_EXPAND) {
        foldStatus = FoldStatus::EXPAND;
        displayMode = FoldDisplayMode::FULL;
    } else if (statusParam == STATUS_FOLD) {
        foldStatus = FoldStatus::FOLDED;
        displayMode = FoldDisplayMode::MAIN;
    } else if (statusParam == STATUS_EXPAND_WITH_SECOND_EXPAND) {
        foldStatus = FoldStatus::FOLD_STATE_EXPAND_WITH_SECOND_EXPAND;
        displayMode = FoldDisplayMode::GLOBAL_FULL;
    } else {
        TLOGNFW(WmsLogTag::DMS, "status not support");
        return -1;
    }
    if (foldScreenController_ != nullptr) {
        foldScreenController_->SetFoldStatus(foldStatus);
    }
    SetFoldDisplayMode(displayMode);
    NotifyFoldStatusChanged(foldStatus);
#endif
    return 0;
}

void ScreenSessionManager::NotifyAvailableAreaChanged(DMRect area, DisplayId displayId)
{
    ScreenSessionManagerAdapter::GetInstance().NotifyAvailableAreaChanged(area, displayId);
    NotifyAvailableAttributeChanged(area, displayId);
    NotifyHookAvailableAreaChanged(area, displayId);
}

void ScreenSessionManager::NotifyHookAvailableAreaChanged(DMRect area, DisplayId displayId)
{
    std::vector<std::pair<int32_t, float>> uidScales; // uid -> dpiForceScale
    {
        std::shared_lock<std::shared_mutex> lock(hookInfoMutex_);
        for (auto& [uid, hookMap] : displayHookMap_) {
            auto screenIt = hookMap.find(displayId);
            if (screenIt != hookMap.end()) {
                uidScales.emplace_back(uid, screenIt->second.dpiForceScale_);
            }
        }
    }
    for (auto& [uid, curScale] : uidScales) {
        DMRect hookArea = area;
        if (curScale > 0) {
            hookArea.width_ = static_cast<uint32_t>(area.width_ / curScale);
            hookArea.height_ = static_cast<uint32_t>(area.height_ / curScale);
        }
        TLOGNFI(WmsLogTag::DMS, "NotifyHookAvailableAreaChanged uid=%{public}d, displayId=%{public}" PRIu64
            ", scale=%{public}f, area=[%{public}d,%{public}d,%{public}u,%{public}u]",
            uid, displayId, curScale, hookArea.posX_, hookArea.posY_, hookArea.width_, hookArea.height_);
        ScreenSessionManagerAdapter::GetInstance().NotifyAvailableAreaChanged(hookArea, displayId, uid);
    }
}

void ScreenSessionManager::NotifyHookAvailableAreaChanged(DMRect area, DisplayId displayId, int32_t uid)
{
    float curScale = 0.0f;
    bool found = false;
    {
        std::shared_lock<std::shared_mutex> lock(hookInfoMutex_);
        auto hookMap = displayHookMap_.find(uid);
        if (hookMap == displayHookMap_.end()) {
            return;
        }
        auto screenIt = hookMap->second.find(displayId);
        if (screenIt == hookMap->second.end()) {
            return;
        }
        curScale = screenIt->second.dpiForceScale_;
        found = true;
    }
    if (!found) {
        return;
    }
    DMRect hookArea = area;
    if (curScale > 0) {
        hookArea.width_ = static_cast<uint32_t>(area.width_ / curScale);
        hookArea.height_ = static_cast<uint32_t>(area.height_ / curScale);
    }
    TLOGNFI(WmsLogTag::DMS, "NotifyHookAvailableAreaChanged uid=%{public}d, displayId=%{public}" PRIu64
        ", scale=%{public}f, area=[%{public}d,%{public}d,%{public}u,%{public}u]",
        uid, displayId, curScale, hookArea.posX_, hookArea.posY_, hookArea.width_, hookArea.height_);
    ScreenSessionManagerAdapter::GetInstance().NotifyAvailableAreaChanged(hookArea, displayId, uid);
}

void ScreenSessionManager::NotifyHookAvailableAreaChanged(int32_t uid)
{
    DisplayId displayId = DISPLAY_ID_INVALID;
    auto defaultScreen = GetDefaultScreenSession();
    if (defaultScreen) {
        displayId = defaultScreen->GetDisplayId();
    } else {
        TLOGNFI(WmsLogTag::DMS, " defaultScreen is null");
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "displayId: %{public}" PRIu64" ", displayId);
    DMRect area;
    if (GetHookedAvailableArea(displayId, uid, area) == DMError::DM_OK) {
        ScreenSessionManagerAdapter::GetInstance().NotifyAvailableAreaChanged(area, displayId, uid);
    }
}

void ScreenSessionManager::NotifyAvailableAttributeChanged(const DMRect& area, DisplayId displayId)
{
    std::lock_guard<std::mutex> lock(lastDisplayInfoMapMutex_);
    if (lastDisplayInfoMap_.find(displayId) == lastDisplayInfoMap_.end()) {
        lastDisplayInfoMap_.insert({displayId, std::move(new DisplayInfo())});
    }
    auto lastDisplayInfo = lastDisplayInfoMap_[displayId];
    if (lastDisplayInfo == nullptr) {
        TLOGE(WmsLogTag::DMS, "LastDisplayInfo of displayId: %{public}" PRIu64 "is nullptr", displayId);
        return;
    }
    
    std::vector<std::string> attributes;
    if (area.width_ != lastDisplayInfo->GetAvailableWidth()) {
        TLOGD(WmsLogTag::DMS, "AvailableWidth changed");
        attributes.push_back("availableWidth");
        lastDisplayInfo->SetAvailableWidth(area.width_);
    }
    if (area.height_ != lastDisplayInfo->GetAvailableHeight()) {
        TLOGD(WmsLogTag::DMS, "AvailableHeight changed");
        attributes.push_back("availableHeight");
        lastDisplayInfo->SetAvailableHeight(area.height_);
    }
    
    if (attributes.empty()) {
        TLOGI(WmsLogTag::DMS, "No available area attribute change");
        return;
    }
    sptr<DisplayInfo> displayInfo = GetDisplayInfoById(displayId);
    if (displayInfo == nullptr) {
        TLOGE(WmsLogTag::DMS, "Get displayInfo by displayId: %{public}" PRIu64 "failed", displayId);
        return;
    }
    NotifyDisplayAttributeChanged(displayInfo, attributes);
}

DMError ScreenSessionManager::GetHookedAvailableArea(DisplayId displayId, int32_t uid, DMRect& area)
{
    auto displayInfo = GetDisplayInfoById(displayId, true);
    if (displayInfo == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "can not get displayInfo.");
        return DMError::DM_ERROR_NULLPTR;
    }
    auto session = GetScreenSession(displayInfo->GetScreenId());
    auto hooked = HookDisplayInfoByUid(displayInfo, session, uid);
    if (hooked == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "hook display info failed, uid: %{public}d", uid);
        return DMError::DM_ERROR_NULLPTR;
    }
    area = { 0, 0, hooked->GetAvailableWidth(), hooked->GetAvailableHeight() };
    TLOGNFI(WmsLogTag::DMS,
        "displayId: %{public}" PRIu64 ", uid: %{public}d, AvailableArea: [%{public}d, %{public}d, %{public}u, %{public}u]",
        static_cast<DisplayId>(displayId), uid, area.posX_, area.posY_, area.width_, area.height_);
    return DMError::DM_OK;
}

DMError ScreenSessionManager::GetAvailableArea(DisplayId displayId, DMRect& area)
{
    auto displayInfo = GetDisplayInfoById(displayId);
    if (displayInfo == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "can not get displayInfo.");
        return DMError::DM_ERROR_NULLPTR;
    }
    if (IsHook()) {
        area = { 0, 0, displayInfo->GetAvailableWidth(), displayInfo->GetAvailableHeight() };
        TLOGNFI(WmsLogTag::DMS, "hook availablearea.");
        return DMError::DM_OK;
    }
    sptr<ScreenSession> screenSession;
    if (displayId == DISPLAY_ID_FAKE) {
        if (!FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
            return DMError::DM_ERROR_NULLPTR;
        }
        ScreenId internalScreenId = GetInternalScreenId();
        sptr<ScreenSession> internalScreenSession = GetScreenSession(internalScreenId);
        if (internalScreenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "internal session is nullptr.");
            return DMError::DM_ERROR_NULLPTR;
        }
        if (!internalScreenSession->GetScreenProperty().GetIsFakeInUse()) {
            return DMError::DM_ERROR_NULLPTR;
        }
        screenSession = internalScreenSession->GetFakeScreenSession();
    } else {
        screenSession = GetScreenSession(displayInfo->GetScreenId());
    }
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "can not get screen now");
        return DMError::DM_ERROR_NULLPTR;
    }
    area = screenSession->GetAvailableArea();
    return DMError::DM_OK;
}

DMError ScreenSessionManager::GetExpandAvailableArea(DisplayId displayId, DMRect& area)
{
    auto displayInfo = GetDisplayInfoById(displayId);
    if (displayInfo == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "can not get displayInfo.");
        return DMError::DM_ERROR_NULLPTR;
    }
    sptr<ScreenSession> screenSession;
    screenSession = GetScreenSession(displayInfo->GetScreenId());
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "can not get screen now");
        return DMError::DM_ERROR_NULLPTR;
    }
    area = screenSession->GetExpandAvailableArea();
    return DMError::DM_OK;
}

void ScreenSessionManager::UpdateAvailableArea(ScreenId screenId, DMRect area)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "update available area permission denied!");
        return;
    }
    if (GetUserIdByCallingUid() != currentUserId_) {
        TLOGNFE(WmsLogTag::DMS, "not currentuser, callingUid:%{public}d, currentUserId:%{public}d",
            GetUserIdByCallingUid(), currentUserId_);
        return;
    }
    auto screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "can not get default screen now");
        return;
    }
    if (!screenSession->UpdateAvailableArea(area)) {
        return;
    }
    if (g_isPcDevice) {
        {
            std::unique_lock<std::mutex> lock(displayAddMutex_);
            if (needWaitAvailableArea_) {
                TLOGNFI(WmsLogTag::DMS, "need notify add display.");
                displayAddCV_.notify_all();
                needWaitAvailableArea_ = false;
            }
        }
        sptr<ScreenSession> physicalScreen = GetPhysicalScreenSession(screenSession->GetRSScreenId());
        if (physicalScreen) {
            physicalScreen->UpdateAvailableArea(area);
        }
    }
    NotifyAvailableAreaChanged(area, screenId);
}

void ScreenSessionManager::UpdateSuperFoldAvailableArea(ScreenId screenId, DMRect bArea, DMRect cArea)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "update super fold available area permission denied!");
        return;
    }

    auto screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "can not get default screen now");
        return;
    }
    if (screenSession->UpdateAvailableArea(bArea)) {
        if (g_isPcDevice) {
            sptr<ScreenSession> physicalScreen = GetPhysicalScreenSession(screenSession->GetRSScreenId());
            if (physicalScreen) {
                physicalScreen->UpdateAvailableArea(bArea);
            }
        }
        NotifyAvailableAreaChanged(bArea, screenId);
        NotifyDisplayChanged(screenSession->ConvertToDisplayInfo(),
            DisplayChangeEvent::SUPER_FOLD_AVAILABLE_AREA_UPDATE);
    }
    auto fakeScreenSession = screenSession->GetFakeScreenSession();
    if (fakeScreenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "can not get fake screen now");
        return;
    }
    bool ret = fakeScreenSession->UpdateAvailableArea(cArea);
    if (!screenSession->GetScreenProperty().GetIsFakeInUse()) {
        TLOGNFE(WmsLogTag::DMS, "fake screen session is not in use");
        {
            std::lock_guard<std::mutex> lock(lastDisplayInfoMapMutex_);
            lastDisplayInfoMap_.erase(fakeScreenSession->GetScreenId());
        }
        return;
    }
    if (ret && cArea.width_ > 0) {
        NotifyAvailableAreaChanged(cArea, fakeScreenSession->GetScreenId());
        NotifyDisplayChanged(fakeScreenSession->ConvertToDisplayInfo(),
            DisplayChangeEvent::SUPER_FOLD_AVAILABLE_AREA_UPDATE);
    }
}

void ScreenSessionManager::UpdateSuperFoldExpandAvailableArea(ScreenId screenId, DMRect area)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "update super fold available area permission denied!");
        return;
    }

    auto screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "can not get default screen now");
        return;
    }
    if (screenSession->UpdateExpandAvailableArea(area)) {
        TLOGNFI(WmsLogTag::DMS,
            "ExpandAvailableArea x: %{public}d, y: %{public}d, width: %{public}d, height: %{public}d",
            area.posX_, area.posY_, area.width_, area.height_);
    }
    if (g_isPcDevice) {
        sptr<ScreenSession> physicalScreen = GetPhysicalScreenSession(screenSession->GetRSScreenId());
        if (physicalScreen) {
            physicalScreen->UpdateExpandAvailableArea(area);
        }
    }
}

void ScreenSessionManager::NotifyFoldToExpandCompletion(bool foldToExpand)
{
#ifdef FOLD_ABILITY_ENABLE
    TLOGNFI(WmsLogTag::DMS, "ENTER");
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied, clientName: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return;
    }
    if (!FoldScreenStateInternel::IsDualDisplayFoldDevice() &&
        !FoldScreenStateInternel::IsSuperFoldDisplayDevice() &&
        !FoldScreenStateInternel::IsSecondaryDisplayFoldDevice() &&
        !FoldScreenStateInternel::IsSecondaryDisplaySuperFoldDevice()) {
        SetDisplayNodeScreenId(SCREEN_ID_FULL, foldToExpand ? SCREEN_ID_FULL : SCREEN_ID_MAIN);
    }
    if (FoldScreenStateInternel::IsSecondaryDisplayFoldDevice()) {
        SetDisplayNodeScreenId(SCREEN_ID_FULL, SCREEN_ID_FULL);
    }
    if (FoldScreenStateInternel::IsSecondaryDisplaySuperFoldDevice()) {
        SetDisplayNodeScreenId(SCREEN_ID_FULL,
            GetFoldDisplayMode() == FoldDisplayMode::MAIN ? SCREEN_ID_MAIN : SCREEN_ID_FULL);

    }
    /* Avoid fold to expand process queues */
    if (foldScreenController_ != nullptr) {
        foldScreenController_->SetdisplayModeChangeStatus(false);
    }
    sptr<ScreenSession> screenSession = GetDefaultScreenSession();
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "fail to get default screenSession");
        return;
    }
    screenSession->UpdateRotationAfterBoot(foldToExpand);
#endif
}

void ScreenSessionManager::RecordEventFromScb(std::string description, bool needRecordEvent)
{
    TLOGD(WmsLogTag::DMS, "%{public}s", description.c_str());
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied, clientName: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return;
    }
    if (needRecordEvent) {
        screenEventTracker_.RecordEvent(description);
    }
}

void ScreenSessionManager::CheckAndSendHiSysEvent(const std::string& eventName, const std::string& bundleName) const
{
    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "ssm:CheckAndSendHiSysEvent");
    if (eventName != "CREATE_VIRTUAL_SCREEN") {
        if (!Permission::CheckIsCallingBundleName(bundleName)) {
            TLOGD(WmsLogTag::DMS, "BundleName not in whitelist!");
            return;
        }
    }
    int32_t eventRet = HiSysEventWrite(
        OHOS::HiviewDFX::HiSysEvent::Domain::WINDOW_MANAGER,
        eventName, // CREATE_VIRTUAL_SCREEN, GET_DISPLAY_SNAPSHOT
        OHOS::HiviewDFX::HiSysEvent::EventType::STATISTIC,
        "PID", getpid(),
        "UID", getuid());
    TLOGNFI(WmsLogTag::DMS, "%{public}s: Write HiSysEvent ret:%{public}d", eventName.c_str(), eventRet);
}

void ScreenSessionManager::ReportMultScreenChange(ScreenId mainScreenId, ScreenId secondaryScreenId,
MultiScreenMode screenMode) const
{
    int32_t mode = static_cast<int32_t>(screenMode);
    TLOGNFI(WmsLogTag::DMS, "ReportMultScreenChange screenMode: %{public}d", mode);
    TLOGNFI(WmsLogTag::DMS, "mainScreenId: %{public}" PRIu64", secondaryScreenId:%{public}" PRIu64"",
    mainScreenId, secondaryScreenId);
    auto screenSession = GetScreenSession(secondaryScreenId);
    if (!screenSession) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    int connection_mode = static_cast<int32_t>(screenSession->GetIsRealScreen());
    int32_t ret = HiSysEventWrite(
    OHOS::HiviewDFX::HiSysEvent::Domain::WINDOW_MANAGER,
    "SCREEN_CHANGE",
    OHOS::HiviewDFX::HiSysEvent::EventType::BEHAVIOR,
    "MAIN_SCREEN_ID", mainScreenId,
    "SECONDARY_SCREEN_ID", secondaryScreenId,
    "CONNECTION_MODE", connection_mode,
    "MULTISCREEN_MODE", mode);
    if (ret != 0) {
        TLOGE(WmsLogTag::DMS, "ReportMultScreenChange Write HiSysEvent error, ret: %{public}d", ret);
    }
}

void ScreenSessionManager::ReportCreateVirtualScreen(ScreenId ScreenId) const
{
    TLOGNFI(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64, ScreenId);
    int32_t ret = HiSysEventWrite(
    OHOS::HiviewDFX::HiSysEvent::Domain::WINDOW_MANAGER,
    "SCREEN_CHANGE",
    OHOS::HiviewDFX::HiSysEvent::EventType::BEHAVIOR,
    "CREATE_VIRTUAL_SCREEN", ScreenId);
    if (ret != 0) {
        TLOGE(WmsLogTag::DMS, "ReportCreateVirtualScreen Write HiSysEvent error, ret: %{public}d", ret);
    }
}

void ScreenSessionManager::ReportDestoryVirtualScreen(ScreenId ScreenId) const
{
    TLOGNFI(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64, ScreenId);
    int32_t ret = HiSysEventWrite(
    OHOS::HiviewDFX::HiSysEvent::Domain::WINDOW_MANAGER,
    "SCREEN_CHANGE",
    OHOS::HiviewDFX::HiSysEvent::EventType::BEHAVIOR,
    "DESTORY_VIRTUAL_SCREEN", ScreenId);
    if (ret != 0) {
        TLOGE(WmsLogTag::DMS, "ReportDestoryVirtualScreen Write HiSysEvent error, ret: %{public}d", ret);
    }
}

void ScreenSessionManager::ReportDestoryVirtualScreenDeath(ScreenId ScreenId) const
{
    TLOGNFI(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64, ScreenId);
    int32_t ret = HiSysEventWrite(
    OHOS::HiviewDFX::HiSysEvent::Domain::WINDOW_MANAGER,
    "SCREEN_CHANGE",
    OHOS::HiviewDFX::HiSysEvent::EventType::BEHAVIOR,
    "DESTORY_VIRTUAL_SCREEN_DEATH", ScreenId);
    if (ret != 0) {
        TLOGE(WmsLogTag::DMS, "ReportDestoryVirtualScreenDeath Write HiSysEvent error, ret: %{public}d", ret);
    }
}

void ScreenSessionManager::ReportModeChange(bool isPcDevice) const
{
    int32_t mode = static_cast<int32_t>(isPcDevice);
    TLOGNFI(WmsLogTag::DMS, "mode: %{public}d", mode);
    int32_t ret = HiSysEventWrite(
    OHOS::HiviewDFX::HiSysEvent::Domain::WINDOW_MANAGER,
    "SCREEN_CHANGE",
    OHOS::HiviewDFX::HiSysEvent::EventType::BEHAVIOR,
    "MODE_CHANGE", mode);
    if (ret != 0) {
        TLOGE(WmsLogTag::DMS, "ReportModeChange Write HiSysEvent error, ret: %{public}d", ret);
    }
}

void ScreenSessionManager::ReportUserSwitch(int32_t userId) const
{
    TLOGNFI(WmsLogTag::DMS, "userId: %{public}d", userId);
    int32_t ret = HiSysEventWrite(
    OHOS::HiviewDFX::HiSysEvent::Domain::WINDOW_MANAGER,
    "SCREEN_CHANGE",
    OHOS::HiviewDFX::HiSysEvent::EventType::BEHAVIOR,
    "USER_SWITCH", userId);
    if (ret != 0) {
        TLOGE(WmsLogTag::DMS, "ReportUserSwitch Write HiSysEvent error, ret: %{public}d", ret);
    }
}

DMError ScreenSessionManager::ProxyForFreeze(const std::set<int32_t>& pidList, bool isProxy)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    {
        std::lock_guard<std::mutex> lock(freezedPidListMutex_);
        for (auto pid : pidList) {
            if (isProxy) {
                freezedPidList_.insert(pid);
            } else {
                freezedPidList_.erase(pid); // set删除不存在的元素不会引发异常
            }
        }
    }
    if (isProxy) {
        return DMError::DM_OK;
    }

    // 进程解冻时刷新一次displaychange
    sptr<ScreenSession> screenSession = GetScreenSession(GetDefaultScreenId());
    if (!screenSession) {
        return DMError::DM_ERROR_NULLPTR;
    }
    auto task = [=] {
        NotifyUnfreezed(pidList, screenSession);
    };
    taskScheduler_->PostAsyncTask(task, "ProxyForUnFreeze NotifyDisplayChanged");
    return DMError::DM_OK;
}

void ScreenSessionManager::DisplayEventTask::Execute() { agent->OnDisplayChange(displayInfo, DisplayChangeEvent::DISPLAY_UNFREEZED); }
void ScreenSessionManager::DisplayModeTask::Execute() { agent->NotifyDisplayModeChanged(displayMode); }
void ScreenSessionManager::FoldStatusTask::Execute() { agent->NotifyFoldStatusChanged(status); }
void ScreenSessionManager::TentModeTask::Execute() { agent->NotifyTentModeChanged(tentMode); }
void ScreenSessionManager::SecondaryDisplayAvailableTask::Execute()
{
    agent->NotifySecondaryDisplayAvailable(isAvailable);
}
void ScreenSessionManager::FoldAngleTask::Execute()  { agent->NotifyFoldAngleChanged(foldAngles); }
void ScreenSessionManager::ScreenEventTask::Execute()  { agent->OnScreenChange(screenInfo, event); }
void ScreenSessionManager::DisplayUpdateTask::Execute()  { agent->NotifyDisplayChangeInfoChanged(displayChangeInfo); }
void ScreenSessionManager::AvailableAreaTask::Execute()  { agent->NotifyAvailableAreaChanged(area, displayId); }
void ScreenSessionManager::AttributeTask::Execute()
{
    agent->OnDisplayAttributeChange(displayInfo, attributes);
    manager->UpdateLastDisplayInfo(displayId, displayInfo);
}

bool ScreenSessionManager::UnfreezeTask::IsAgentAlive() const
{
    if (agent == nullptr) {
        return false;
    }
    auto obj = agent->AsObject();
    if (obj == nullptr) {
        return false;
    }
    return !obj->IsObjectDead();
}


void ScreenSessionManager::CollectUnfreezedAttributeTasks(int32_t pid, DisplayManagerAgentType agentType,
    const UnfreezeNotifyContext& ctx, std::vector<std::unique_ptr<ScreenSessionManager::UnfreezeTask>>& tasks,
    std::set<DisplayManagerAgentType>& pidAgentTypes)
{
    auto displayInfo = ctx.displayInfo;
    if (displayInfo == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "DisplayInfo is nullptr");
        return;
    }
    DisplayId displayId = displayInfo->GetDisplayId();
    sptr<DisplayInfo> lastDisplayInfo = new DisplayInfo();
    if (lastDisplayInfo == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "LastDisplayInfo of displayId: %{public}" PRIu64 "is nullptr", displayId);
        return;
    }
    std::vector<std::string> attributes;
    ctx.mgr->GetChangedListenableAttribute(lastDisplayInfo, displayInfo, attributes);
    if (attributes.empty()) {
        TLOGNFW(WmsLogTag::DMS, "No attribute changed");
        return;
    }
    auto attributeAgentsMap =
        ScreenSessionManagerAdapter::GetInstance().dmAttributeAgentContainer_.GetAttributeAgentsMap();
    bool hasTask = false;
    for (auto& it : attributeAgentsMap) {
        auto agent = it.second.first;
        int32_t agentPid =
            ScreenSessionManagerAdapter::GetInstance().dmAttributeAgentContainer_.GetAgentPid(agent);
        if (agent == nullptr || agentPid != pid) {
            continue;
        }
        tasks.push_back(std::make_unique<AttributeTask>(agent, displayInfo, attributes, displayId, ctx.mgr));
        hasTask = true;
    }
    if (hasTask) {
        pidAgentTypes.erase(agentType);
    }
}

void ScreenSessionManager::CollectUnfreezedAgentTasks(int32_t pid, DisplayManagerAgentType agentType,
    const UnfreezeNotifyContext& ctx, std::vector<std::unique_ptr<ScreenSessionManager::UnfreezeTask>>& tasks,
    std::set<DisplayManagerAgentType>& pidAgentTypes)
{
    auto agents = ScreenSessionManagerAdapter::GetInstance().dmAgentContainer_.GetAgentsByType(agentType);
    bool hasTask = false;
    for (auto agent : agents) {
        int32_t agentPid = ScreenSessionManagerAdapter::GetInstance().dmAgentContainer_.GetAgentPid(agent);
        if (agent == nullptr || agentPid != pid) {
            continue;
        }
        hasTask = true;
        if (agentType == DisplayManagerAgentType::DISPLAY_EVENT_LISTENER) {
            tasks.push_back(std::make_unique<DisplayEventTask>(agent, ctx.displayInfo));
        } else if (agentType == DisplayManagerAgentType::DISPLAY_MODE_CHANGED_LISTENER) {
            tasks.push_back(std::make_unique<DisplayModeTask>(agent, ctx.mgr->GetFoldDisplayMode()));
        } else if (agentType == DisplayManagerAgentType::FOLD_STATUS_CHANGED_LISTENER) {
            tasks.push_back(std::make_unique<FoldStatusTask>(agent, ctx.mgr->GetFoldStatus()));
        } else if (agentType == DisplayManagerAgentType::TENT_MODE_CHANGED_LISTENER) {
            tasks.push_back(std::make_unique<TentModeTask>(agent, ctx.mgr->GetTentModeStatus()));
        } else if (agentType == DisplayManagerAgentType::SECONDARY_DISPLAY_AVAILABLE_LISTENER) {
            tasks.push_back(std::make_unique<SecondaryDisplayAvailableTask>(agent,
                ctx.mgr->GetSecondaryDisplayAvailable(agentPid)));
        } else if (agentType == DisplayManagerAgentType::FOLD_ANGLE_CHANGED_LISTENER) {
            tasks.push_back(std::make_unique<FoldAngleTask>(agent, ctx.lastFoldAngles));
        } else if (agentType == DisplayManagerAgentType::SCREEN_EVENT_LISTENER) {
            tasks.push_back(std::make_unique<ScreenEventTask>(agent, ctx.screenInfo, ctx.lastScreenChangeEvent));
        } else if (agentType == DisplayManagerAgentType::DISPLAY_UPDATE_LISTENER) {
            tasks.push_back(std::make_unique<DisplayUpdateTask>(agent, ctx.lastDisplayChangeInfo));
        } else if (agentType == DisplayManagerAgentType::AVAILABLE_AREA_CHANGED_LISTENER) {
            DisplayId displayId = ctx.displayInfo == nullptr ? DISPLAY_ID_INVALID : ctx.displayInfo->GetDisplayId();
            tasks.push_back(std::make_unique<AvailableAreaTask>(agent, ctx.availableArea, displayId));
        } else {
            hasTask = false;
            TLOGNFI(WmsLogTag::DMS, "Unknown agentType.");
        }
    }
    if (hasTask) {
        pidAgentTypes.erase(agentType);
    }
}

void ScreenSessionManager::CollectUnfreezedTasks(const std::set<int32_t>& unfreezedPidList,
    const UnfreezeNotifyContext& ctx, std::vector<std::unique_ptr<ScreenSessionManager::UnfreezeTask>>& tasks,
    std::vector<std::pair<int32_t, std::set<DisplayManagerAgentType>>>& logData,
    std::map<int32_t, std::set<DisplayManagerAgentType>>& pidAgentTypeMap)
{
    std::lock_guard<std::mutex> lock(ctx.mgr->freezedPidListMutex_);
    for (auto iter = pidAgentTypeMap.begin(); iter != pidAgentTypeMap.end();) {
        int32_t pid = iter->first;
        if (unfreezedPidList.count(pid) == 0) {
            ++iter;
            continue;
        }
        auto& pidAgentTypes = iter->second;
        logData.push_back({pid, pidAgentTypes});

        auto agentTypesCopy = pidAgentTypes;
        for (auto agentType : agentTypesCopy) {
            if (agentType == DisplayManagerAgentType::DISPLAY_ATTRIBUTE_CHANGED_LISTENER) {
                CollectUnfreezedAttributeTasks(pid, agentType, ctx, tasks, pidAgentTypes);
            } else {
                CollectUnfreezedAgentTasks(pid, agentType, ctx, tasks, pidAgentTypes);
            }
        }
        if (pidAgentTypes.empty()) {
            iter = pidAgentTypeMap.erase(iter);
        } else {
            ++iter;
        }
    }
}

void LogUnfreezedInfo(const std::vector<std::pair<int32_t, std::set<DisplayManagerAgentType>>>& logData)
{
    if (logData.empty()) {
        return;
    }
    std::string result = "pid, agentType:";
    for (auto& entry : logData) {
        result.append(std::to_string(entry.first)).append(",");
        for (auto type : entry.second) {
            result.append(std::to_string(static_cast<int32_t>(type))).append(" ");
        }
        result.append("|");
    }
    TLOGNFW(WmsLogTag::DMS, "%{public}s", result.c_str());
}

std::vector<std::unique_ptr<ScreenSessionManager::UnfreezeTask>> ScreenSessionManager::BuildUnfreezedTasks(
    const std::set<int32_t>& unfreezedPidList,
    const UnfreezeNotifyContext& ctx,
    std::map<int32_t, std::set<DisplayManagerAgentType>>& pidAgentTypeMap)
{
    std::vector<std::unique_ptr<ScreenSessionManager::UnfreezeTask>> tasks;
    std::vector<std::pair<int32_t, std::set<DisplayManagerAgentType>>> logData;
    CollectUnfreezedTasks(unfreezedPidList, ctx, tasks, logData, pidAgentTypeMap);
    LogUnfreezedInfo(logData);
    return tasks;
}


void ScreenSessionManager::NotifyUnfreezed(const std::set<int32_t>& unfreezedPidList,
    const sptr<ScreenSession>& screenSession)
{
    UnfreezeNotifyContext ctx;
    ctx.mgr = this;
    ctx.displayInfo = screenSession->ConvertToDisplayInfo();
    if (ctx.displayInfo != nullptr) {
        ctx.screenInfo = GetScreenInfoById(ctx.displayInfo->GetScreenId());
        ctx.availableArea = screenSession->GetAvailableArea();
    }
    {
        std::lock_guard<std::mutex> lock(lastStatusUpdateMutex_);
        ctx.lastFoldAngles = lastFoldAngles_;
        ctx.lastScreenChangeEvent = lastScreenChangeEvent_;
        ctx.lastDisplayChangeInfo = lastDisplayChangeInfo_;
    }

    auto tasks = BuildUnfreezedTasks(unfreezedPidList, ctx, pidAgentTypeMap_);
    for (auto& task : tasks) {
        unfreezeTaskQueue_.push_back(std::move(task));
    }
    SubmitUnfreezeBatch();
}

void ScreenSessionManager::SubmitUnfreezeBatch()
{
    size_t count = std::min(UNFREEZE_BATCH_SIZE, unfreezeTaskQueue_.size());
    for (size_t i = 0; i < count; i++) {
        auto task = std::move(unfreezeTaskQueue_.front());
        unfreezeTaskQueue_.pop_front();
        bool isLastInBatch = (i == count - 1);
        auto sharedTask = std::shared_ptr<UnfreezeTask>(std::move(task));
        if (sharedTask->IsAgentAlive()) {
            sharedTask->Execute();
        }
        if (isLastInBatch && !unfreezeTaskQueue_.empty()) {
            taskScheduler_->PostAsyncTask([this] {
                SubmitUnfreezeBatch();
            },"SubmitUnfreezeBatch");
        }
    }
}

void ScreenSessionManager::UpdateLastDisplayInfo(DisplayId displayId, sptr<DisplayInfo> displayInfo)
{
    std::lock_guard<std::mutex> lock(lastDisplayInfoMapMutex_);
    lastDisplayInfoMap_[displayId] = displayInfo;
}

DMError ScreenSessionManager::ResetAllFreezeStatus()
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    std::lock_guard<std::mutex> lock(freezedPidListMutex_);
    freezedPidList_.clear();
    pidAgentTypeMap_.clear();
    TLOGNFI(WmsLogTag::DMS, "freezedPidList_ has been clear.");
    return DMError::DM_OK;
}

DeviceScreenConfig ScreenSessionManager::GetDeviceScreenConfig()
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied.calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return {};
    }
    DmsXcollie dmsXcollie("DMS:GetDeviceScreenConfig", XCOLLIE_TIMEOUT_10S);
    return deviceScreenConfig_;
}

void ScreenSessionManager::RegisterApplicationStateObserver()
{
#if defined(SENSOR_ENABLE) && defined(FOLD_ABILITY_ENABLE)
    std::string identify = IPCSkeleton::ResetCallingIdentity();
    DMS::ScreenSensorMgr::GetInstance().RegisterApplicationStateObserver();
    IPCSkeleton::SetCallingIdentity(identify);
#endif
}

void ScreenSessionManager::SetVirtualScreenBlackList(ScreenId screenId, std::vector<uint64_t>& windowIdList,
    std::vector<uint64_t> surfaceIdList, std::vector<uint8_t> typeBlackList)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return;
    }
    TLOGNFW(WmsLogTag::DMS, "screenId: %{public}" PRIu64, screenId);
    ScreenId rsScreenId = SCREEN_ID_INVALID;
    if (!ConvertScreenIdToRsScreenId(screenId, rsScreenId)) {
        TLOGNFE(WmsLogTag::DMS, "No corresponding rsId");
        return;
    }
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFE(WmsLogTag::DMS, "clientProxy_ is nullptr");
        return;
    }
    if (windowIdList.empty()) {
        TLOGNFI(WmsLogTag::DMS, "WindowIdList is empty");
        clientProxy->OnSetSurfaceNodeIdsChanged(rsScreenId, surfaceIdList);
        rsInterface_.SetVirtualScreenTypeBlackList(rsScreenId, typeBlackList);
        return;
    }
    std::vector<uint64_t> surfaceNodeIdsToRS;
    clientProxy->OnGetSurfaceNodeIdsFromMissionIdsChanged(windowIdList, surfaceNodeIdsToRS);
    if (!surfaceIdList.empty()) {
        for (auto surfaceId : surfaceIdList) {
            auto it = std::find(surfaceNodeIdsToRS.begin(), surfaceNodeIdsToRS.end(), surfaceId);
            if (it != surfaceNodeIdsToRS.end()) {
                continue;
            }
            surfaceNodeIdsToRS.push_back(surfaceId);
        }
    }
    std::ostringstream oss;
    oss << "surfaceNodeIdsToRS[" << rsScreenId << "]: ";
    for (auto val : surfaceNodeIdsToRS) {
        oss << val << " ";
    }
    TLOGNFW(WmsLogTag::DMS, "%{public}s", oss.str().c_str());
    rsInterface_.SetVirtualScreenTypeBlackList(rsScreenId, typeBlackList);
    clientProxy->OnSetSurfaceNodeIdsChanged(rsScreenId, surfaceNodeIdsToRS);
}

void ScreenSessionManager::SetVirtualScreenBlackList(ScreenId screenId, std::vector<uint64_t>& windowIdList)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return;
    }
    TLOGNFW(WmsLogTag::DMS, "screenId: %{public}" PRIu64, screenId);
    ScreenId rsScreenId = SCREEN_ID_INVALID;
    if (!ConvertScreenIdToRsScreenId(screenId, rsScreenId)) {
        TLOGNFE(WmsLogTag::DMS, "No corresponding rsId");
        return;
    }
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFE(WmsLogTag::DMS, "clientProxy_ is nullptr");
        return;
    }
    if (windowIdList.empty()) {
        TLOGNFI(WmsLogTag::DMS, "WindowIdList is empty");
        std::vector<uint64_t> surfaceNodeIdsToRS;
        clientProxy->OnSetSurfaceNodeIdsChanged(rsScreenId, surfaceNodeIdsToRS);
        return;
    }
    std::vector<uint64_t> surfaceNodeIdsToRS;
    clientProxy->OnGetSurfaceNodeIdsFromMissionIdsChanged(windowIdList, surfaceNodeIdsToRS);
    std::ostringstream oss;
    oss << "surfaceNodeIdsToRS[" << rsScreenId << "]: ";
    for (auto val : surfaceNodeIdsToRS) {
        oss << val << " ";
    }
    TLOGNFW(WmsLogTag::DMS, "%{public}s", oss.str().c_str());
    clientProxy->OnSetSurfaceNodeIdsChanged(rsScreenId, surfaceNodeIdsToRS);
}

void ScreenSessionManager::SetVirtualDisplayMuteFlag(ScreenId screenId, bool muteFlag)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return;
    }
    sptr<ScreenSession> virtualScreenSession = GetScreenSession(screenId);
    if (!virtualScreenSession) {
        TLOGNFE(WmsLogTag::DMS, "ScreenSession is null");
        return;
    }
    std::shared_ptr<RSDisplayNode> virtualDisplayNode = virtualScreenSession->GetDisplayNode();
    if (virtualDisplayNode) {
        virtualDisplayNode->SetVirtualScreenMuteStatus(muteFlag);
    } else {
        TLOGNFE(WmsLogTag::DMS, "DisplayNode is null");
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "flush displayNode mute");
    RSTransactionAdapter::FlushImplicitTransaction(virtualScreenSession->GetRSUIContext());
    TLOGNFW(WmsLogTag::DMS, "screenId: %{public}" PRIu64 " muteFlag: %{public}d", screenId, muteFlag);
}

void ScreenSessionManager::DisablePowerOffRenderControl(ScreenId screenId)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "screenId: %{public}" PRIu64, screenId);
    ScreenId rsScreenId = SCREEN_ID_INVALID;
    if (!ConvertScreenIdToRsScreenId(screenId, rsScreenId)) {
        TLOGNFE(WmsLogTag::DMS, "No corresponding rsId");
        return;
    }
    rsInterface_.DisablePowerOffRenderControl(rsScreenId);
}

void ScreenSessionManager::ReportFoldStatusToScb(std::vector<std::string>& screenFoldInfo)
{
    auto clientProxy = GetClientProxy();
    if (clientProxy) {
        auto screenInfo = GetDefaultScreenSession();
        int32_t rotation = -1;
        if (screenInfo != nullptr) {
            rotation = static_cast<int32_t>(screenInfo->GetRotation());
        }
        screenFoldInfo.emplace_back(std::to_string(rotation));

        clientProxy->OnFoldStatusChangedReportUE(screenFoldInfo);
    }
}

std::vector<DisplayPhysicalResolution> ScreenSessionManager::GetAllDisplayPhysicalResolution()
{
    std::lock_guard<std::mutex> lock(allDisplayPhysicalResolutionMutex_);
    if (allDisplayPhysicalResolution_.empty()) {
        sptr<ScreenSession> defaultScreen = GetDefaultScreenSession();
        if (defaultScreen == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "default screen null");
            return allDisplayPhysicalResolution_;
        }
        ScreenProperty defaultScreenProperty = defaultScreen->GetScreenProperty();
        DisplayPhysicalResolution defaultSize;
        defaultSize.foldDisplayMode_ = FoldDisplayMode::UNKNOWN;
        defaultSize.physicalWidth_ = defaultScreenProperty.GetPhyBounds().rect_.width_;
        defaultSize.physicalHeight_ = defaultScreenProperty.GetPhyBounds().rect_.height_;
        allDisplayPhysicalResolution_.emplace_back(defaultSize);
    }
    return allDisplayPhysicalResolution_;
}

void ScreenSessionManager::InitSecondaryDisplayPhysicalParams()
{
    std::vector<DisplayPhysicalResolution> resolutions = ScreenSceneConfig::GetAllDisplayPhysicalConfig();
    for (auto &resolution : resolutions) {
        if (FoldDisplayMode::MAIN == resolution.foldDisplayMode_) {
            screenParams_.push_back(resolution.physicalWidth_);
            screenParams_.push_back(resolution.physicalHeight_);
        } else if (FoldDisplayMode::FULL == resolution.foldDisplayMode_) {
            screenParams_.push_back(resolution.physicalWidth_);
            screenParams_.push_back(resolution.physicalHeight_);
        } else if (FoldDisplayMode::GLOBAL_FULL == resolution.foldDisplayMode_) {
            screenParams_.push_back(resolution.physicalWidth_);
            screenParams_.push_back(resolution.physicalHeight_);
        } else {
            TLOGNFW(WmsLogTag::DMS, "unKnown displayMode");
        }
    }
    if (screenParams_.size() < STATUS_PARAM_VALID_INDEX) {
        TLOGNFE(WmsLogTag::DMS, "invalid param num");
        return;
    }
    // M mode offsetX
    screenParams_.push_back(screenParams_[GLOBAL_FULL_STATUS_WIDTH] - screenParams_[FULL_STATUS_WIDTH]);
    // M mode offsetY
    screenParams_.push_back(screenParams_[MAIN_STATUS_HEIGHT] - screenParams_[FULL_STATUS_HEIGHT]);
    // G mode offsetY
    screenParams_.push_back(screenParams_[MAIN_STATUS_HEIGHT] - screenParams_[SCREEN_HEIGHT]);
    TLOGNFI(WmsLogTag::DMS,
        "PhysicalResolution : mainStatusWidth_= %{public}d, fullStatusWidth_= %{public}d, gloablFullStatusWidth_="
        "%{public}d, screenHeight_= %{public}d, m_offsetX= %{public}d, m_offsetY= %{public}d, g_offsetY= %{public}d,",
        screenParams_[MAIN_STATUS_WIDTH], screenParams_[FULL_STATUS_WIDTH],
        screenParams_[GLOBAL_FULL_STATUS_WIDTH], screenParams_[SCREEN_HEIGHT],
        screenParams_[FULL_STATUS_OFFSET_X], screenParams_[FULL_STATUS_OFFSET_Y],
        screenParams_[GLOBAL_FULL_STATUS_OFFSET_Y]);
}

nlohmann::ordered_json ScreenSessionManager::GetCapabilityJson(FoldStatus foldStatus, FoldDisplayMode displayMode,
    std::vector<std::string> rotation, std::vector<std::string> orientation)
{
    nlohmann::ordered_json capabilityInfo;
    capabilityInfo["foldStatus"] = std::to_string(static_cast<int32_t>(foldStatus));
    capabilityInfo["foldDisplayMode"] = std::to_string(static_cast<int32_t>(displayMode));
    capabilityInfo["rotation"] = rotation;
    capabilityInfo["orientation"] = orientation;
    return capabilityInfo;
}

DMError ScreenSessionManager::GetDisplayCapability(std::string& capabilitInfo)
{
    if (g_foldScreenFlag) {
        if (FoldScreenStateInternel::IsSecondaryDisplayFoldDevice() ||
            FoldScreenStateInternel::IsSecondaryDisplaySuperFoldDevice()) {
            return GetSecondaryDisplayCapability(capabilitInfo);
        }
        return GetFoldableDeviceCapability(capabilitInfo);
    }
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        return GetSuperFoldCapability(capabilitInfo);
    }

    std::string deviceTypeTmp = DEVICE_TYPE;
    std::transform(deviceTypeTmp.begin(), deviceTypeTmp.end(), deviceTypeTmp.begin(), ::tolower);
    bool isTvDevice = (deviceTypeTmp == "tv");
    std::vector<std::string> orientation = ORIENTATION_DEFAULT;
    bool isChildWatch = false;
    const std::string CHILD_WATCH = system::GetParameter("const.dms.rotation_correction", "");
    if (CHILD_WATCH == "child") {
        isChildWatch = true;
    }
    if ((g_isPcDevice && !FoldScreenStateInternel::IsSuperFoldDisplayDevice()) || isTvDevice || isChildWatch ||
        IsConcurrentUser()) {
        orientation = {"1", "0", "3", "2"};
    }
    nlohmann::ordered_json jsonDisplayCapabilityList;
    jsonDisplayCapabilityList["capability"] = nlohmann::json::array();
    nlohmann::ordered_json capabilityInfo = GetCapabilityJson(FoldStatus::UNKNOWN, FoldDisplayMode::UNKNOWN,
        ROTATION_DEFAULT, orientation);
    jsonDisplayCapabilityList["capability"].push_back(std::move(capabilityInfo));
    jsonDisplayCapabilityList["foldScreenType"] = g_foldScreenType;

    capabilitInfo = jsonDisplayCapabilityList.dump();
    return DMError::DM_OK;
}

DMError ScreenSessionManager::GetSecondaryDisplayCapability(std::string& capabilitInfo)
{
    nlohmann::ordered_json jsonDisplayCapabilityList;
    jsonDisplayCapabilityList["capability"] = nlohmann::json::array();
    std::vector<std::string> orientation = {"3", "0", "1", "2"};
    if (CORRECTION_ENABLE) {
        orientation = ORIENTATION_DEFAULT;
    }
    if (FoldScreenStateInternel::IsSecondaryDisplaySuperFoldDevice()) {
        AddSecondaryDisplaySuperCapability(orientation, jsonDisplayCapabilityList);
    } else {
        nlohmann::ordered_json fCapabilityInfo = GetCapabilityJson(FoldStatus::FOLDED, FoldDisplayMode::MAIN,
            ROTATION_DEFAULT, ORIENTATION_DEFAULT);
        jsonDisplayCapabilityList["capability"].push_back(std::move(fCapabilityInfo));
        nlohmann::ordered_json nCapability = GetCapabilityJson(FoldStatus::FOLD_STATE_FOLDED_WITH_SECOND_EXPAND,
            FoldDisplayMode::MAIN, ROTATION_DEFAULT, ORIENTATION_DEFAULT);
        jsonDisplayCapabilityList["capability"].push_back(std::move(nCapability));
        nlohmann::ordered_json mCapabilityInfo = GetCapabilityJson(FoldStatus::EXPAND, FoldDisplayMode::FULL,
            ROTATION_DEFAULT, ORIENTATION_DEFAULT);
        jsonDisplayCapabilityList["capability"].push_back(std::move(mCapabilityInfo));
        nlohmann::ordered_json gCapability = GetCapabilityJson(FoldStatus::FOLD_STATE_EXPAND_WITH_SECOND_EXPAND,
            FoldDisplayMode::FULL, ROTATION_DEFAULT, orientation);
        jsonDisplayCapabilityList["capability"].push_back(std::move(gCapability));
    }
    jsonDisplayCapabilityList["foldScreenType"] = g_foldScreenType;
#ifdef FOLD_ABILITY_ENABLE
    if (foldScreenController_) {
        nlohmann::ordered_json foldCreaseRegion = foldScreenController_->GetFoldCreaseRegionJson();
        jsonDisplayCapabilityList["allCreaseRegion"] = foldCreaseRegion;
    }
#endif

    capabilitInfo = jsonDisplayCapabilityList.dump();
    return DMError::DM_OK;
}

void ScreenSessionManager::AddSecondaryDisplaySuperCapability(std::vector<std::string> specialOrientation,
    nlohmann::ordered_json& jsonDisplayCapabilityList)
{
    nlohmann::ordered_json fCapabilityInfo = GetCapabilityJson(FoldStatus::FOLDED, FoldDisplayMode::MAIN,
        ROTATION_DEFAULT, ORIENTATION_DEFAULT);
    jsonDisplayCapabilityList["capability"].push_back(std::move(fCapabilityInfo));
    nlohmann::ordered_json fCapability = GetCapabilityJson(FoldStatus::FOLD_STATE_FOLDED_WITH_SECOND_HALF_FOLDED,
        FoldDisplayMode::MAIN, ROTATION_DEFAULT, ORIENTATION_DEFAULT);
    jsonDisplayCapabilityList["capability"].push_back(std::move(fCapability));
    nlohmann::ordered_json nCapabilityInfo = GetCapabilityJson(FoldStatus::FOLD_STATE_FOLDED_WITH_SECOND_EXPAND,
        FoldDisplayMode::MAIN, ROTATION_DEFAULT, ORIENTATION_DEFAULT);
    jsonDisplayCapabilityList["capability"].push_back(std::move(nCapabilityInfo));
    nlohmann::ordered_json vCapabilityInfo = GetCapabilityJson(FoldStatus::EXPAND, FoldDisplayMode::MAIN,
        ROTATION_DEFAULT, ORIENTATION_DEFAULT);
    jsonDisplayCapabilityList["capability"].push_back(std::move(vCapabilityInfo));
    nlohmann::ordered_json vCapability = GetCapabilityJson(FoldStatus::HALF_FOLD, FoldDisplayMode::MAIN,
        ROTATION_DEFAULT, ORIENTATION_DEFAULT);
    jsonDisplayCapabilityList["capability"].push_back(std::move(vCapability));

    nlohmann::ordered_json mCapability = GetCapabilityJson(FoldStatus::FOLD_STATE_EXPAND_WITH_SECOND_HALF_FOLDED,
        FoldDisplayMode::FULL, ROTATION_DEFAULT, ORIENTATION_DEFAULT);
    jsonDisplayCapabilityList["capability"].push_back(std::move(mCapability));

    nlohmann::ordered_json lmCapabilityInfo = GetCapabilityJson(FoldStatus::FOLD_STATE_HALF_FOLDED_WITH_SECOND_EXPAND,
        FoldDisplayMode::FULL, ROTATION_DEFAULT, ORIENTATION_DEFAULT);
    jsonDisplayCapabilityList["capability"].push_back(std::move(lmCapabilityInfo));

    nlohmann::ordered_json gCapabilityInfo = GetCapabilityJson(FoldStatus::FOLD_STATE_EXPAND_WITH_SECOND_EXPAND,
        FoldDisplayMode::FULL, ROTATION_DEFAULT, specialOrientation);
    jsonDisplayCapabilityList["capability"].push_back(std::move(gCapabilityInfo));
    nlohmann::ordered_json gCapability = GetCapabilityJson(FoldStatus::FOLD_STATE_HALF_FOLDED_WITH_SECOND_HALF_FOLDED,
        FoldDisplayMode::FULL, ROTATION_DEFAULT, specialOrientation);
    jsonDisplayCapabilityList["capability"].push_back(std::move(gCapability));
}

DMError ScreenSessionManager::GetFoldableDeviceCapability(std::string& capabilitInfo)
{
    nlohmann::ordered_json jsonDisplayCapabilityList;
    jsonDisplayCapabilityList["capability"] = nlohmann::json::array();
    FoldStatus expandStatus = FoldStatus::EXPAND;
    FoldStatus foldStatus = FoldStatus::FOLDED;
    FoldDisplayMode expandDisplayMode = FoldDisplayMode::FULL;
    FoldDisplayMode foldDisplayMode = FoldDisplayMode::MAIN;
    if (FoldScreenStateInternel::IsDualDisplayFoldDevice()) {
        expandDisplayMode = FoldDisplayMode::MAIN;
        foldDisplayMode = FoldDisplayMode::SUB;
    }
    std::vector<std::string> orientationExpand = ORIENTATION_DEFAULT;
    if (FoldScreenStateInternel::IsSingleDisplaySuperFoldDevice() && !CORRECTION_ENABLE) {
        orientationExpand = {"3", "0", "1", "2"};
    }
    nlohmann::ordered_json expandCapabilityInfo = GetCapabilityJson(expandStatus, expandDisplayMode,
        ROTATION_DEFAULT, orientationExpand);
    jsonDisplayCapabilityList["capability"].push_back(std::move(expandCapabilityInfo));
    nlohmann::ordered_json halfFoldCapabilityInfo = GetCapabilityJson(FoldStatus::HALF_FOLD, FoldDisplayMode::FULL,
        ROTATION_DEFAULT, orientationExpand);
    jsonDisplayCapabilityList["capability"].push_back(std::move(halfFoldCapabilityInfo));
    nlohmann::ordered_json foldCapabilityInfo = GetCapabilityJson(foldStatus, foldDisplayMode,
        ROTATION_DEFAULT, ORIENTATION_DEFAULT);
    jsonDisplayCapabilityList["capability"].push_back(std::move(foldCapabilityInfo));
    jsonDisplayCapabilityList["foldScreenType"] = g_foldScreenType;
#ifdef FOLD_ABILITY_ENABLE
    if (foldScreenController_) {
        nlohmann::ordered_json foldCreaseRegion = foldScreenController_->GetFoldCreaseRegionJson();
        jsonDisplayCapabilityList["allCreaseRegion"] = foldCreaseRegion;
    }
#endif

    capabilitInfo = jsonDisplayCapabilityList.dump();
    return DMError::DM_OK;
}

DMError ScreenSessionManager::GetSuperFoldCapability(std::string& capabilitInfo)
{
    nlohmann::ordered_json jsonDisplayCapabilityList;
    jsonDisplayCapabilityList["capability"] = nlohmann::json::array();
    if (FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
        nlohmann::ordered_json expandCapabilityInfo = GetCapabilityJson(FoldStatus::EXPAND, FoldDisplayMode::FULL,
            ROTATION_DEFAULT, ORIENTATION_DEFAULT);
        jsonDisplayCapabilityList["capability"].push_back(std::move(expandCapabilityInfo));
        nlohmann::ordered_json foldCapabilityInfo = GetCapabilityJson(FoldStatus::FOLDED, FoldDisplayMode::MAIN,
            ROTATION_DEFAULT, ORIENTATION_DEFAULT);
        jsonDisplayCapabilityList["capability"].push_back(std::move(foldCapabilityInfo));
        nlohmann::ordered_json halfFoldCapabilityInfo = GetCapabilityJson(FoldStatus::HALF_FOLD, FoldDisplayMode::FULL,
            ROTATION_DEFAULT, ORIENTATION_DEFAULT);
        jsonDisplayCapabilityList["capability"].push_back(std::move(halfFoldCapabilityInfo));
    } else {
        nlohmann::ordered_json expandCapabilityInfo = GetCapabilityJson(FoldStatus::EXPAND, FoldDisplayMode::UNKNOWN,
            ROTATION_DEFAULT, ORIENTATION_DEFAULT);
        jsonDisplayCapabilityList["capability"].push_back(std::move(expandCapabilityInfo));
        nlohmann::ordered_json foldCapabilityInfo = GetCapabilityJson(FoldStatus::FOLDED, FoldDisplayMode::UNKNOWN,
            ROTATION_DEFAULT, ORIENTATION_DEFAULT);
        jsonDisplayCapabilityList["capability"].push_back(std::move(foldCapabilityInfo));
        nlohmann::ordered_json halfFoldCapabilityInfo = GetCapabilityJson(FoldStatus::HALF_FOLD, FoldDisplayMode::UNKNOWN,
            ROTATION_DEFAULT, ORIENTATION_DEFAULT);
        jsonDisplayCapabilityList["capability"].push_back(std::move(halfFoldCapabilityInfo));
    }
    jsonDisplayCapabilityList["foldScreenType"] = g_foldScreenType;
#ifdef FOLD_ABILITY_ENABLE
    nlohmann::ordered_json foldCreaseRegion = SuperFoldStateManager::GetInstance().GetFoldCreaseRegionJson();
    jsonDisplayCapabilityList["allCreaseRegion"] = foldCreaseRegion;
#endif
    jsonDisplayCapabilityList["isMultiDevice"] = FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice();

    capabilitInfo = jsonDisplayCapabilityList.dump();
    return DMError::DM_OK;
}

bool ScreenSessionManager::SetVirtualScreenStatus(ScreenId screenId, VirtualScreenStatus screenStatus)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return false;
    }
    TLOGNFI(WmsLogTag::DMS, "set virtual screen status enter, screenId: %{public}" PRIu64 " screenStatus: %{public}d",
        screenId, static_cast<int32_t>(screenStatus));
    ScreenId rsScreenId = SCREEN_ID_INVALID;
    if (!ConvertScreenIdToRsScreenId(screenId, rsScreenId)) {
        TLOGNFE(WmsLogTag::DMS, "No corresponding rsId");
        return false;
    }

    DmsXcollie dmsXcollie("DMS:SetVirtualScreenStatus", XCOLLIE_TIMEOUT_10S);
    return rsInterface_.SetVirtualScreenStatus(rsScreenId, screenStatus);
}

void ScreenSessionManager::PauseMirrorByRecordPolicy()
{
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (auto sessionIt : screenSessionMap_) {
        const auto& screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            continue;
        }
        if (screenSession->GetScreenProperty().GetScreenType() != ScreenType::VIRTUAL ||
            screenSession->GetScreenCombination() != ScreenCombination::SCREEN_MIRROR) {
            continue;
        }
        auto recordPolicies = screenSession->GetRecordPolicies();
        if (std::find(recordPolicies.begin(), recordPolicies.end(),
            RecordPolicy::AUTO_PAUSE) == recordPolicies.end()) {
            continue;
        }
        TLOGNFI(WmsLogTag::DMS, "pause mirror virtual screen by record policy, screenId: %{public}" PRIu64,
            screenSession->GetScreenId());
        SetVirtualScreenStatus(screenSession->GetScreenId(), VirtualScreenStatus::VIRTUAL_SCREEN_PAUSE);
    }
}

sptr<ScreenSession> ScreenSessionManager::GetOrCreateFakeScreenSession(sptr<ScreenSession> screenSession,
    sptr<IRemoteObject> connectToRenderToken)
{
    sptr<ScreenSession> fakeScreenSession = screenSession->GetFakeScreenSession();
    if (fakeScreenSession != nullptr) {
        TLOGNFI(WmsLogTag::DMS, "fake screen session has exist");
        return fakeScreenSession;
    }
    ScreenProperty screenProperty = screenSession->GetScreenProperty();
    ScreenSessionConfig config = {
        .screenId = SCREEN_ID_FAKE,
        .defaultScreenId = SCREEN_ID_INVALID,
        .property = screenProperty,
        .renderSession = connectToRenderToken,
    };
    fakeScreenSession =
        new(std::nothrow) ScreenSession(config, ScreenSessionReason::CREATE_SESSION_WITHOUT_DISPLAY_NODE);
    if (fakeScreenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "fakeScreenSession is nullptr");
        return nullptr;
    }
    return fakeScreenSession;
}

void ScreenSessionManager::InitFakeScreenSession(sptr<ScreenSession> screenSession,
    sptr<IRemoteObject> connectToRenderToken)
{
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screen session is null");
        return;
    }
    sptr<ScreenSession> fakeScreenSession = GetOrCreateFakeScreenSession(screenSession, connectToRenderToken);
    if (fakeScreenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "get or create fake screen session failed");
        return;
    }
    ScreenProperty screenProperty = screenSession->GetScreenProperty();
    uint32_t screenWidth = screenProperty.GetBounds().rect_.GetWidth();
    uint32_t screenHeight = screenProperty.GetBounds().rect_.GetHeight();
    uint32_t fakeScreenHeight = screenHeight / HALF_SCREEN_PARAM;
    uint32_t yPosition = fakeScreenHeight;
    DMRect creaseRect = screenProperty.GetCreaseRect();
    if (creaseRect.height_ > 0) {
        fakeScreenHeight = screenHeight - (static_cast<uint32_t>(creaseRect.posY_) + creaseRect.height_);
        yPosition = screenHeight - fakeScreenHeight;
    }
    fakeScreenSession->SetIsFakeSession(true);
    fakeScreenSession->UpdatePropertyByResolution(screenWidth, fakeScreenHeight);
    fakeScreenSession->SetXYPosition(0, yPosition);
    fakeScreenSession->SetScreenCombination(ScreenCombination::SCREEN_EXTEND);
    screenSession->UpdatePropertyByFakeBounds(screenWidth, fakeScreenHeight);
    screenSession->SetFakeScreenSession(fakeScreenSession);
    screenSession->SetIsFakeInUse(true);
}

DMError ScreenSessionManager::SetVirtualScreenSecurityExemption(ScreenId screenId, uint32_t pid,
    std::vector<uint64_t>& windowIdList, bool exemptAll)
{
    if (!(Permission::IsSystemCalling() && Permission::CheckCallingPermission(SCREEN_CAPTURE_PERMISSION)) &&
        !SessionPermission::IsShellCall()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return DMError::DM_ERROR_INVALID_CALLING;
    }
    std::vector<uint64_t> surfaceNodeIds;
    if (!windowIdList.empty()) {
        MockSessionManagerService::GetInstance().GetProcessSurfaceNodeIdByPersistentId(
            pid, windowIdList, surfaceNodeIds);
    }
    auto rsId = screenIdManager_.ConvertToRsScreenId(screenId);
    auto ret = rsInterface_.SetVirtualScreenSecurityExemptionList(rsId, surfaceNodeIds, exemptAll);

    std::ostringstream oss;
    oss << "screenId:" << screenId << ", rsID: " << rsId << ", pid: " << pid
        << ", exemptAll: " << exemptAll << ", winListSize:[ ";
    for (auto val : windowIdList) {
        oss << val << " ";
    }
    oss << "]" << ", surfaceListSize:[ ";
    for (auto val : surfaceNodeIds) {
        oss << val << " ";
    }
    oss << "]" << ", ret: " << ret;
    TLOGNFI(WmsLogTag::DMS, "%{public}s", oss.str().c_str());
    return ret == 0 ? DMError::DM_OK : DMError::DM_ERROR_UNKNOWN;
}

void ScreenSessionManager::SetDefaultScreenId(ScreenId defaultScreenId)
{
    defaultScreenId_ = defaultScreenId;
}

sptr<IScreenSessionManagerClient> ScreenSessionManager::GetClientProxy()
{
    std::lock_guard<std::mutex> lock(clientProxyMutex_);
    return clientProxy_;
}

void ScreenSessionManager::SetClientProxy(const sptr<IScreenSessionManagerClient>& client)
{
    std::lock_guard<std::mutex> lock(clientProxyMutex_);
    clientProxy_ = client;
}

bool ScreenSessionManager::CanAnimateScreenFold()
{
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFE(WmsLogTag::DMS, "clientProxy_ is null");
        return false;
    }
    return clientProxy->CanAnimateScreenFold();
}

DMError ScreenSessionManager::SetMultiScreenMode(ScreenId mainScreenId, ScreenId secondaryScreenId,
    MultiScreenMode screenMode)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    TLOGNFW(WmsLogTag::DMS, "mainScreenId:%{public}" PRIu64",secondaryScreenId:%{public}" PRIu64",Mode:%{public}u",
        mainScreenId, secondaryScreenId, screenMode);
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    auto ret = CheckMultiScreen(mainScreenId, secondaryScreenId, screenMode);
    if (ret != DMError::DM_OK) {
        return ret;
    }
    CreateExtendVirtualScreen(mainScreenId, secondaryScreenId);
    {
        std::lock_guard<std::recursive_mutex> lock(screenModeChangeMutex_);
        auto combination = screenMode == MultiScreenMode::SCREEN_MIRROR ?
            ScreenCombination::SCREEN_MIRROR : ScreenCombination::SCREEN_EXTEND;
        if (mainScreenId == secondaryScreenId) {
            TLOGNFI(WmsLogTag::DMS, "set to outer only mode.");
            RecoveryResolutionEffect();
            SetIsOuterOnlyMode(true);
            MultiScreenModeChange(mainScreenId, mainScreenId, "off");
            SetScreenCastInfo(secondaryScreenId, mainScreenId, combination);
            return DMError::DM_OK;
        }
        if (GetIsOuterOnlyMode()) {
            SetIsOuterOnlyMode(false);
            TLOGNFI(WmsLogTag::DMS, "exit outer only mode.");
            ExitOuterOnlyMode(mainScreenId, secondaryScreenId, screenMode);
            SetScreenCastInfo(secondaryScreenId, mainScreenId, combination);
            return DMError::DM_OK;
        }
        SetMultiScreenModeInner(mainScreenId, secondaryScreenId, screenMode);
        sptr<ScreenSession> secondaryScreenSession = GetScreenSessionByRsId(secondaryScreenId);
        combination = screenMode == MultiScreenMode::SCREEN_MIRROR ?
            ScreenCombination::SCREEN_MIRROR : ScreenCombination::SCREEN_EXPAND;
        SetScreenCastInfo(secondaryScreenId, mainScreenId, combination);
    }
    NotifyScreenModeChange();
    ReportMultScreenChange(mainScreenId, secondaryScreenId, screenMode);
#endif
    return DMError::DM_OK;
}

DMError ScreenSessionManager::CheckMultiScreen(ScreenId mainScreenId, ScreenId secondaryScreenId,
    MultiScreenMode screenMode)
{
    if (!g_isPcDevice) {
        return DMError::DM_ERROR_INVALID_MODE_ID;
    }
    bool isInUse = false;
    IsPhysicalExtendScreenInUse(mainScreenId, secondaryScreenId, isInUse);
    if (isInUse) {
        TLOGNFW(WmsLogTag::DMS, "physical extend screen in use");
        return DMError::DM_ERROR_INVALID_MODE_ID;
    }
    auto screenSession = GetScreenSessionByRsId(secondaryScreenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return DMError::DM_ERROR_INVALID_MODE_ID;
    }
    auto screenType = screenSession->GetScreenProperty().GetScreenType();
    if (screenMode == MultiScreenMode::SCREEN_EXTEND && screenType == ScreenType::VIRTUAL &&
        IsExtendVirtualScreenExist()) {
        TLOGNFW(WmsLogTag::DMS, "extend virtual screen in use");
        return DMError::DM_ERROR_INVALID_MODE_ID;
    }
    return DMError::DM_OK;
}

void ScreenSessionManager::SetMultiScreenModeInner(ScreenId mainScreenId, ScreenId secondaryScreenId,
    MultiScreenMode screenMode)
{
    TLOGNFI(WmsLogTag::DMS, "enter");
    if (screenMode == MultiScreenMode::SCREEN_MIRROR) {
        MultiScreenModeChange(mainScreenId, secondaryScreenId, "mirror");
        SetExtendedScreenFallbackPlan(secondaryScreenId);
        sptr<ScreenSession> screenSession = GetScreenSession(secondaryScreenId);
        if (screenSession && screenSession->GetScreenCombination() == ScreenCombination::SCREEN_MIRROR) {
            MultiScreenPositionOptions defaultOptions = { GetDefaultScreenId(), 0, 0 };
            SetRelativePositionForDisconnect(defaultOptions);
            NotifyCaptureStatusChanged(true);
        }
    } else if (screenMode == MultiScreenMode::SCREEN_EXTEND) {
        bool lastScreenMirror = false;
        sptr<ScreenSession> screenSession = GetScreenSession(secondaryScreenId);
        if (screenSession && screenSession->GetScreenCombination() == ScreenCombination::SCREEN_MIRROR) {
            lastScreenMirror = true;
        }
        MultiScreenModeChange(mainScreenId, secondaryScreenId, "extend");
        SetExtendedScreenFallbackPlan(secondaryScreenId);
        if (screenSession && screenSession->GetScreenCombination() == ScreenCombination::SCREEN_EXTEND
            && lastScreenMirror) {
            NotifyCaptureStatusChanged(false);
        }
    } else {
        TLOGNFE(WmsLogTag::DMS, "operate mode error");
    }
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        RecoverMultiScreenRelativePosition(secondaryScreenId);
    }
    auto combination = screenMode == MultiScreenMode::SCREEN_MIRROR ?
        ScreenCombination::SCREEN_MIRROR : ScreenCombination::SCREEN_EXPAND;
    SetScreenCastInfo(secondaryScreenId, mainScreenId, combination);
}

void ScreenSessionManager::ExitOuterOnlyMode(ScreenId mainScreenId, ScreenId secondaryScreenId,
    MultiScreenMode screenMode)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    ScreenCombination innerCombination = ScreenCombination::SCREEN_MAIN;
    ScreenCombination externalCombination = ScreenCombination::SCREEN_EXTEND;
    sptr<ScreenSession> internalSession = nullptr;
    if (!HasInternalScreen()) {
        internalSession = GetUnuseScreenSession();
    } else {
        internalSession = GetInternalScreenSession();
    }
    if (internalSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "internalSession is nullptr");
        return;
    }
    ScreenCombination combination = ScreenCombination::SCREEN_EXTEND;
    if (screenMode == MultiScreenMode::SCREEN_MIRROR) {
        combination = ScreenCombination::SCREEN_MIRROR;
    }
    if (internalSession->GetRSScreenId() == mainScreenId) {
        innerCombination = ScreenCombination::SCREEN_MAIN;
        externalCombination = combination;
    } else if (internalSession->GetRSScreenId() == secondaryScreenId) {
        innerCombination = combination;
        externalCombination = ScreenCombination::SCREEN_MAIN;
    } else {
        TLOGNFW(WmsLogTag::DMS, "invalid param, use default mode.");
    }
    MultiScreenPowerChangeManager::GetInstance().SetInnerAndExternalCombination(innerCombination, externalCombination);
    
    if (HasInternalScreen()) {
        MultiScreenModeChange(mainScreenId, mainScreenId, "on");
    } else {
        MultiScreenModeChange(mainScreenId, secondaryScreenId, "on");
    }
#endif
}

void ScreenSessionManager::IsPhysicalExtendScreenInUse(ScreenId mainScreenId, ScreenId secondaryScreenId,
    bool& isInUse)
{
    TLOGNFI(WmsLogTag::DMS, "enter");
    sptr<ScreenSession> mainScreenSession = GetScreenSessionByRsId(mainScreenId);
    sptr<ScreenSession> secondaryScreenSession = GetScreenSessionByRsId(secondaryScreenId);
    if (mainScreenSession == nullptr || secondaryScreenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr!");
        isInUse = false;
        return;
    }
    if (mainScreenSession->GetScreenProperty().GetScreenType() == ScreenType::VIRTUAL ||
        secondaryScreenSession->GetScreenProperty().GetScreenType() == ScreenType::VIRTUAL) {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        for (const auto& sessionIt : screenSessionMap_) {
            auto screenSession = sessionIt.second;
            if (screenSession == nullptr) {
                TLOGNFE(WmsLogTag::DMS, "session is nullptr!");
                continue;
            }
            if (screenSession->GetScreenProperty().GetScreenType() == ScreenType::REAL &&
                (screenSession->GetScreenCombination() == ScreenCombination::SCREEN_MIRROR ||
                 screenSession->GetScreenCombination() == ScreenCombination::SCREEN_EXTEND)) {
                TLOGNFI(WmsLogTag::DMS, "physical extend screen in use screenid: %{public}" PRIu64,
                    screenSession->GetScreenId());
                isInUse = true;
                return;
            }
        }
    }
    isInUse = false;
    return;
}

void ScreenSessionManager::CreateExtendVirtualScreen(ScreenId mainScreenId, ScreenId secondaryScreenId)
{
    TLOGNFI(WmsLogTag::DMS, "Enter");
    sptr<ScreenSession> mainSession = GetScreenSessionByRsId(mainScreenId);
    sptr<ScreenSession> secondarySession = GetScreenSessionByRsId(secondaryScreenId);
    if (mainSession == nullptr || secondarySession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr!");
        return;
    }
    if (secondarySession->GetScreenProperty().GetScreenType() != ScreenType::VIRTUAL) {
        return;
    }
    std::shared_ptr<RSDisplayNode> mianDisplayNode = mainSession->GetDisplayNode();
    if (mianDisplayNode == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "displayNode is null.");
        return;
    }
    if (secondarySession->GetDisplayNode() == nullptr) {
        ScreenId rsScreenId = secondarySession->GetRSScreenId();
        Rosen::RSDisplayNodeConfig rsConfig = { rsScreenId, DisplayMode::MIRROR, mianDisplayNode->GetId() };
        secondarySession->CreateDisplayNode(rsConfig);
        secondarySession->SetDisplayNodeScreenId(rsScreenId);
        secondarySession->SetDisplayNodeSecurity();
        secondarySession->SetIsCurrentInUse(true);
        secondarySession->SetIsExtend(true);
        secondarySession->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);
        secondarySession->SetIsExtendVirtual(true);
        secondarySession->SetDisplayGroupId(DISPLAY_GROUP_ID_DEFAULT);
        secondarySession->SetMainDisplayIdOfGroup(MAIN_SCREEN_ID_DEFAULT);
        secondarySession->SetIsInternal(false);
        TLOGNFI(WmsLogTag::DMS, "screenId: %{public}" PRIu64", rsScreenId:%{public}" PRIu64"",
            secondaryScreenId, rsScreenId);
    }
    NotifyDisplayCreate(secondarySession->ConvertToDisplayInfo());
    OnPropertyChange(secondarySession->GetScreenProperty(), ScreenPropertyChangeReason::CHANGE_MODE,
        secondarySession->GetScreenId());
}

DMError ScreenSessionManager::SetMultiScreenRelativePosition(MultiScreenPositionOptions mainScreenOptions,
    MultiScreenPositionOptions secondScreenOption)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    TLOGNFI(WmsLogTag::DMS,
        "mID:%{public}" PRIu64", X:%{public}u, Y:%{public}u,sID:%{public}" PRIu64", X:%{public}u, Y:%{public}u",
        mainScreenOptions.screenId_, mainScreenOptions.startX_, mainScreenOptions.startY_,
        secondScreenOption.screenId_, secondScreenOption.startX_, secondScreenOption.startY_);
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! clientName: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    sptr<ScreenSession> firstScreenSession = nullptr;
    sptr<ScreenSession> secondScreenSession = nullptr;
    if (g_isPcDevice) {
        firstScreenSession = GetScreenSessionByRsId(mainScreenOptions.screenId_);
        secondScreenSession = GetScreenSessionByRsId(secondScreenOption.screenId_);
    } else {
        firstScreenSession = GetScreenSession(mainScreenOptions.screenId_);
        secondScreenSession = GetScreenSession(secondScreenOption.screenId_);
    }
    if (!firstScreenSession || !secondScreenSession) {
        TLOGNFE(WmsLogTag::DMS, "ScreenSession is null");
        return DMError::DM_ERROR_NULLPTR;
    }
    if (!FoldScreenStateInternel::IsSuperFoldDisplayDevice() &&
        !MultiScreenManager::GetInstance().AreScreensTouching(firstScreenSession, secondScreenSession,
        mainScreenOptions, secondScreenOption)) {
        const std::string errmsg = "Options incorrect";
        ReportRelativePositionChangeEvent(mainScreenOptions, secondScreenOption, errmsg);
        TLOGNFE(WmsLogTag::DMS, "Options incorrect");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    SetMultiScreenRelativePositionInner(firstScreenSession, secondScreenSession, mainScreenOptions,
        secondScreenOption);
#endif
    return DMError::DM_OK;
}

void ScreenSessionManager::SetMultiScreenRelativePositionInner(sptr<ScreenSession>& firstScreenSession,
    sptr<ScreenSession>& secondScreenSession, MultiScreenPositionOptions mainScreenOptions,
    MultiScreenPositionOptions secondScreenOption)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    firstScreenSession->SetStartPosition(mainScreenOptions.startX_, mainScreenOptions.startY_);
    secondScreenSession->SetStartPosition(secondScreenOption.startX_, secondScreenOption.startY_);
    CalculateXYPosition(firstScreenSession, secondScreenSession);
    firstScreenSession->PropertyChange(firstScreenSession->GetScreenProperty(),
        ScreenPropertyChangeReason::RELATIVE_POSITION_CHANGE);
    secondScreenSession->PropertyChange(secondScreenSession->GetScreenProperty(),
        ScreenPropertyChangeReason::RELATIVE_POSITION_CHANGE);
    if (g_isPcDevice) {
        sptr<ScreenSession> firstPhysicalScreen = GetPhysicalScreenSession(firstScreenSession->GetRSScreenId());
        sptr<ScreenSession> secondPhysicalScreen = GetPhysicalScreenSession(secondScreenSession->GetRSScreenId());
        if (firstPhysicalScreen && secondPhysicalScreen) {
            firstPhysicalScreen->SetStartPosition(mainScreenOptions.startX_, mainScreenOptions.startY_);
            secondPhysicalScreen->SetStartPosition(secondScreenOption.startX_, secondScreenOption.startY_);
            const std::string errmsg = "success";
            ReportRelativePositionChangeEvent(mainScreenOptions, secondScreenOption, errmsg);
        }
    }
    std::shared_ptr<RSDisplayNode> firstDisplayNode = firstScreenSession->GetDisplayNode();
    std::shared_ptr<RSDisplayNode> secondDisplayNode = secondScreenSession->GetDisplayNode();
    if (firstDisplayNode && secondDisplayNode) {
        SetScreenOffset(firstScreenSession->GetScreenId(), mainScreenOptions.startX_, mainScreenOptions.startY_);
        SetScreenOffset(secondScreenSession->GetScreenId(), secondScreenOption.startX_, secondScreenOption.startY_);
    } else {
        TLOGNFW(WmsLogTag::DMS, "DisplayNode is null");
    }
    TLOGNFI(WmsLogTag::DMS, "free displayNode");
    RSTransactionAdapter::FlushImplicitTransaction(
        {firstScreenSession->GetRSUIContext(), secondScreenSession->GetRSUIContext()});
#endif
}

void ScreenSessionManager::SetRelativePositionForDisconnect(MultiScreenPositionOptions defaultScreenOptions)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    TLOGNFI(WmsLogTag::DMS, "mID:%{public}" PRIu64", X:%{public}u, Y:%{public}u",
        defaultScreenOptions.screenId_, defaultScreenOptions.startX_, defaultScreenOptions.startY_);
    sptr<ScreenSession> defaultScreenSession = GetScreenSession(defaultScreenOptions.screenId_);
    if (!defaultScreenSession) {
        TLOGNFE(WmsLogTag::DMS, "ScreenSession is null");
        return;
    }
    defaultScreenSession->SetStartPosition(defaultScreenOptions.startX_, defaultScreenOptions.startY_);
    SetPhysicalStartPosition(defaultScreenSession, defaultScreenOptions.startX_, defaultScreenOptions.startY_);
    const std::string errmsg = "default position";
    ReportRelativePositionChangeEvent(defaultScreenOptions, defaultScreenOptions, errmsg);
    CalculateXYPosition(defaultScreenSession);
    defaultScreenSession->PropertyChange(defaultScreenSession->GetScreenProperty(),
        ScreenPropertyChangeReason::RELATIVE_POSITION_CHANGE);
    std::shared_ptr<RSDisplayNode> defaultDisplayNode = defaultScreenSession->GetDisplayNode();
    if (defaultDisplayNode) {
        SetScreenOffset(defaultScreenSession->GetScreenId(),
            defaultScreenOptions.startX_, defaultScreenOptions.startY_);
    } else {
        TLOGNFW(WmsLogTag::DMS, "DisplayNode is null");
    }
    TLOGNFI(WmsLogTag::DMS, "free displayNode");
    RSTransactionAdapter::FlushImplicitTransaction(defaultScreenSession->GetRSUIContext());
#endif
}

void ScreenSessionManager::ReportRelativePositionChangeEvent(MultiScreenPositionOptions& mainScreenOptions,
    MultiScreenPositionOptions& secondScreenOption, const std::string& errMsg)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    int32_t ret = HiSysEventWrite(
        OHOS::HiviewDFX::HiSysEvent::Domain::WINDOW_MANAGER,
        "SCREEN_RELATIVE_POSITION_CHANGE",
        OHOS::HiviewDFX::HiSysEvent::EventType::STATISTIC,
        "INNER_SCREEN_CODE", mainScreenOptions.screenId_,
        "INNER_SCREEN_STARTX", static_cast<uint16_t>(mainScreenOptions.startX_),
        "INNER_SCREEN_STARTY", static_cast<uint16_t>(mainScreenOptions.startY_),
        "EXTEND_SCREEN_CODE", secondScreenOption.screenId_,
        "EXTEND_SCREEN_STARTX", static_cast<uint16_t>(secondScreenOption.startX_),
        "EXTEND_SCREEN_STARTY", static_cast<uint16_t>(secondScreenOption.startY_),
        "ERROR_MSG",errMsg);
    if (ret != 0) {
        TLOGNFE(WmsLogTag::DMS, "Write HiSysEvent error, ret: %{public}d", ret);
    }
#endif
}

void ScreenSessionManager::MultiScreenModeChange(ScreenId mainScreenId, ScreenId secondaryScreenId,
    const std::string& operateMode)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    std::lock_guard<std::recursive_mutex> lock(screenModeChangeMutex_);
    TLOGNFW(WmsLogTag::DMS, "mainId=%{public}" PRIu64" secondId=%{public}" PRIu64" operateType: %{public}s",
        mainScreenId, secondaryScreenId, operateMode.c_str());
    OnScreenModeChange(ScreenModeChangeEvent::BEGIN);
    if (g_isPcDevice) {
        std::unique_lock<std::mutex> lock(screenMaskMutex_);
        if (DmUtils::safe_wait_for(screenMaskCV_, lock,
            std::chrono::milliseconds(CV_WAIT_SCREEN_MASK_MS)) == std::cv_status::timeout) {
            TLOGNFI(WmsLogTag::DMS, "wait screenMaskMutex_ timeout");
        }
    }
    sptr<ScreenSession> firstSession = nullptr;
    sptr<ScreenSession> secondarySession = nullptr;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        for (auto sessionIt : screenSessionMap_) {
            auto screenSession = sessionIt.second;
            if (screenSession == nullptr) {
                TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr!");
                continue;
            }
            if (!screenSession->GetIsCurrentInUse()) {
                TLOGNFE(WmsLogTag::DMS, "current screen: %{public}" PRIu64" is not in user!", sessionIt.first);
                continue;
            }
            if (screenSession->GetRSScreenId() == mainScreenId) {
                firstSession = screenSession;
            }
            if (screenSession->GetRSScreenId() == secondaryScreenId) {
                secondarySession = screenSession;
            }
        }
    }
    if (operateMode == "off") {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        for (auto sessionIt : screenSessionMap_) {
            auto screenSession = sessionIt.second;
            if (screenSession == nullptr) {
                TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr!");
                continue;
            }
            if (!screenSession->GetIsCurrentInUse() || screenSession->GetIsExtendVirtual()) {
                TLOGNFE(WmsLogTag::DMS, "current screen: %{public}" PRIu64" is not in user or extend virtual!",
                    sessionIt.first);
                continue;
            }
            if (HasInternalScreen()) {
                if (FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice() &&
                    screenSession->GetRSScreenId() == SCREEN_ID_MAIN) {
                    continue;
                }
                if (screenSession->GetIsInternal()) {
                    firstSession = screenSession;
                } else {
                    secondarySession = screenSession;
                }
            } else {
                if (screenSession->GetRSScreenId() == secondaryScreenId) {
                    secondarySession  = screenSession;
                } else {
                    firstSession = screenSession;
                }
            }

        }
    }
    if (operateMode == "on") {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        for (auto sessionIt : screenSessionMap_) {
            auto screenSession = sessionIt.second;
            if (screenSession == nullptr) {
                TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr!");
                continue;
            }
            if (!screenSession->GetIsCurrentInUse() || screenSession->GetIsExtendVirtual()) {
                TLOGNFE(WmsLogTag::DMS, "current screen: %{public}" PRIu64" is not in user or extend virtual",
                    sessionIt.first);
                continue;
            }
            if (FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice() &&
                screenSession->GetRSScreenId() == SCREEN_ID_MAIN) {
                continue;
            }
            if (screenSession->isInUse() == false) {
                firstSession  = screenSession;
            } else {
                secondarySession = screenSession;
            }
        }
    }
    if (firstSession != nullptr && secondarySession != nullptr && firstSession != secondarySession) {
        if (operateMode == "off") {
            SetIsOuterOnlyMode(true);
            SetIsOuterOnlyModeBeforePowerOff(true);
        } else {
            SetIsOuterOnlyMode(false);
            SetIsOuterOnlyModeBeforePowerOff(false);
        }
        ScreenCombination firstCombination = firstSession->GetScreenCombination();
        ScreenCombination secondaryCombination = secondarySession->GetScreenCombination();

        MultiScreenManager::GetInstance().MultiScreenModeChange(firstSession, secondarySession, operateMode);
        if ((firstCombination == ScreenCombination::SCREEN_MIRROR ||
            secondaryCombination == ScreenCombination::SCREEN_MIRROR) &&
            operateMode == SCREEN_EXTEND) {
            MultiScreenManager::GetInstance().MultiScreenReportDataToRss(SCREEN_MIRROR, MULTI_SCREEN_EXIT_STR);
            MultiScreenManager::GetInstance().MultiScreenReportDataToRss(SCREEN_EXTEND, MULTI_SCREEN_ENTER_STR);
            NotifyDisplayChanged(secondarySession->ConvertToDisplayInfo(),
                DisplayChangeEvent::SOURCE_MODE_CHANGED);
        } else if ((firstCombination == ScreenCombination::SCREEN_EXTEND ||
            secondaryCombination == ScreenCombination::SCREEN_EXTEND) &&
            operateMode == SCREEN_MIRROR) {
            MultiScreenManager::GetInstance().MultiScreenReportDataToRss(SCREEN_EXTEND, MULTI_SCREEN_EXIT_STR);
            MultiScreenManager::GetInstance().MultiScreenReportDataToRss(SCREEN_MIRROR, MULTI_SCREEN_ENTER_STR);
            NotifyDisplayChanged(secondarySession->ConvertToDisplayInfo(),
                DisplayChangeEvent::SOURCE_MODE_CHANGED);
        } else {
            std::map<DisplayId, sptr<DisplayInfo>> emptyMap;
            NotifyDisplayStateChange(firstSession->GetScreenId(), firstSession->ConvertToDisplayInfo(),
                emptyMap, DisplayStateChangeType::VIRTUAL_PIXEL_RATIO_CHANGE);
            NotifyDisplayStateChange(secondarySession->GetScreenId(), secondarySession->ConvertToDisplayInfo(),
                emptyMap, DisplayStateChangeType::VIRTUAL_PIXEL_RATIO_CHANGE);
        }
    } else {
        TLOGNFE(WmsLogTag::DMS, "params error");
    }
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        if (secondarySession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "session is nullptr");
            return;
        }
        if (secondarySession->GetIsExtendVirtual() == false &&
            secondarySession->GetScreenCombination() == ScreenCombination::SCREEN_MIRROR &&
            GetSuperFoldStatus() == SuperFoldStatus::HALF_FOLDED) {
            SuperFoldStateManager::GetInstance().RefreshExternalRegion();
        }
    }
    NotifyScreenModeChange();
    OnScreenModeChange(ScreenModeChangeEvent::END);
#endif
}

sptr<ScreenSession> ScreenSessionManager::GetUnuseScreenSession()
{
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (auto sessionIt : screenSessionMap_) {
        sptr<ScreenSession> screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr!");
            continue;
        }
        if (screenSession->GetScreenProperty().GetScreenType() == ScreenType::REAL &&
            screenSession->isInUse() == false) {
            TLOGNFI(WmsLogTag::DMS, "found unuse screenSession, screenId: %{public}" PRIu64,
                screenSession->GetRSScreenId());
            return screenSession;
        }
    }
    return nullptr;
}

bool ScreenSessionManager::HasExtendVirtualScreen()
{
    TLOGNFI(WmsLogTag::DMS, "start");
    bool hasExtendVirtualScreen = false;
    std::map<ScreenId, sptr<ScreenSession>> screenSessionMap;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMap = screenSessionMap_;
    }
    for (const auto& sessionIt : screenSessionMap) {
        sptr<ScreenSession> screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr, ScreenId: %{public}" PRIu64,
                sessionIt.first);
            continue;
        }
        if (screenSession->GetScreenProperty().GetScreenType() == ScreenType::VIRTUAL &&
            screenSession->GetIsExtendVirtual()) {
            hasExtendVirtualScreen = true;
            TLOGNFI(WmsLogTag::DMS, "is true, screenId: %{public}" PRIu64, screenSession->GetScreenId());
            break;
        }
    }
    return hasExtendVirtualScreen;
}

bool ScreenSessionManager::IsExtendVirtualScreenExist()
{
    TLOGNFI(WmsLogTag::DMS, "start");
    bool isExtendVirtualScreenExist = false;
    std::map<ScreenId, sptr<ScreenSession>> screenSessionMap;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMap = screenSessionMap_;
    }
    for (const auto& sessionIt : screenSessionMap) {
        sptr<ScreenSession> screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr, ScreenId: %{public}" PRIu64,
                sessionIt.first);
            continue;
        }
        if (screenSession->GetScreenProperty().GetScreenType() == ScreenType::VIRTUAL &&
            screenSession->GetScreenCombination() == ScreenCombination::SCREEN_EXTEND) {
            isExtendVirtualScreenExist = true;
            TLOGNFI(WmsLogTag::DMS, "is true, screenId: %{public}" PRIu64, screenSession->GetScreenId());
            break;
        }
    }
    return isExtendVirtualScreenExist;
}

void ScreenSessionManager::SwitchScrollParam(FoldDisplayMode displayMode)
{
    auto task = [=] {
        TLOGNFI(WmsLogTag::DMS, "SwitchScrollParam");
        std::map<FoldDisplayMode, ScrollableParam> scrollableParams = ScreenSceneConfig::GetAllScrollableParam();
        std::string scrollVelocityScale = scrollableParams.count(displayMode) != 0 ?
            scrollableParams[displayMode].velocityScale_ : "0";
        std::string scrollFriction = scrollableParams.count(displayMode) != 0 ?
            scrollableParams[displayMode].friction_ : "0";
        system::SetParameter("persist.scrollable.velocityScale", scrollVelocityScale);
        system::SetParameter("persist.scrollable.friction", scrollFriction);
    };
    if (ffrtQueueHelper_ != nullptr) {
        ffrtQueueHelper_->SubmitTask(std::move(task), "SwitchScrollParam");
    } else {
        taskScheduler_->PostAsyncTask(std::move(task), "SwitchScrollParam");
    }
}

void ScreenSessionManager::MultiScreenModeChange(const std::string& firstScreenIdStr,
    const std::string& secondaryScreenIdStr, const std::string& secondaryChandeMode)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! clientName: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return;
    }
    if (!ScreenSettingHelper::IsNumber(firstScreenIdStr) || !ScreenSettingHelper::IsNumber(secondaryScreenIdStr)) {
        TLOGNFE(WmsLogTag::DMS, "param denied!");
        return;
    }
    ScreenId firstScreenId = static_cast<ScreenId>(std::stoi(firstScreenIdStr));
    ScreenId secondaryScreenId = static_cast<ScreenId>(std::stoi(secondaryScreenIdStr));

    if (secondaryChandeMode == "mirror" || secondaryChandeMode == "extend" ||
        secondaryChandeMode == "on" || secondaryChandeMode == "off") {
        MultiScreenModeChange(firstScreenId, secondaryScreenId, secondaryChandeMode);
    } else {
        TLOGNFE(WmsLogTag::DMS, "dumper params error");
    }
#endif
}

void ScreenSessionManager::OnScreenExtendChange(ScreenId mainScreenId, ScreenId extendScreenId)
{
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFI(WmsLogTag::DMS, "clientProxy_ is null");
        return;
    }
    clientProxy->OnScreenExtendChanged(mainScreenId, extendScreenId);
}

void ScreenSessionManager::OnTentModeChanged(int tentType, int32_t hall)
{
#ifdef FOLD_ABILITY_ENABLE
    if (!foldScreenController_) {
        TLOGNFI(WmsLogTag::DMS, "foldScreenController_ is null");
        return;
    }
    foldScreenController_->OnTentModeChanged(tentType, hall);
#endif
}

void ScreenSessionManager::SetCoordinationFlag(bool isCoordinationFlag)
{
    TLOGNFI(WmsLogTag::DMS, "set coordination flag %{public}d", isCoordinationFlag);
    isCoordinationFlag_ = isCoordinationFlag;
}

bool ScreenSessionManager::GetCoordinationFlag()
{
    return isCoordinationFlag_;
}

void ScreenSessionManager::OnSecondaryDisplayClientDied(const sptr<IRemoteObject>& remoteObject)
{
    if (remoteObject == nullptr) {
        return;
    }
    auto& adapter = ScreenSessionManagerAdapter::GetInstance();
    auto agents = adapter.dmAgentContainer_.GetAgentsByType(
        DisplayManagerAgentType::SECONDARY_DISPLAY_AVAILABLE_LISTENER);
    for (auto& agent : agents) {
        if (agent == nullptr || agent->AsObject() != remoteObject) {
            continue;
        }
        int32_t deathPid = adapter.dmAgentContainer_.GetAgentPid(agent);
        TLOGNFI(WmsLogTag::DMS, "secondary display client died, pid: %{public}d", deathPid);
        std::lock_guard<std::mutex> lock(secondaryDisplayStateMutex_);
        secondaryDisplayStateMap_.erase(deathPid);
        if (candidatePid_ == deathPid) {
            candidatePid_ = INVALID_PID;
        }
        return;
    }
}

bool ScreenSessionManager::HasSecondaryDisplayAgent(int32_t pid)
{
    auto& adapter = ScreenSessionManagerAdapter::GetInstance();
    auto agents = adapter.dmAgentContainer_.GetAgentsByType(
        DisplayManagerAgentType::SECONDARY_DISPLAY_AVAILABLE_LISTENER);
    for (auto& agent : agents) {
        if (agent != nullptr && adapter.dmAgentContainer_.GetAgentPid(agent) == pid) {
            return true;
        }
    }
    return false;
}

void ScreenSessionManager::SetSecondaryDisplayScreenOn(bool isScreenOn)
{
    if (!isSupportSecondaryDisplay_ || isScreenOn_.exchange(isScreenOn) == isScreenOn) {
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "isScreenOn_: %{public}d", isScreenOn_.load());
    UpdateSecondaryDisplayAvailable();
}

void ScreenSessionManager::InitSecondaryDisplayAgent(int32_t pid)
{
    if (!isSupportSecondaryDisplay_) {
        return;
    }
    std::lock_guard<std::mutex> lock(secondaryDisplayStateMutex_);
    bool baseAvailable = isScreenOn_.load() && isFoldAngleSupported_.load();
    secondaryDisplayStateMap_[pid] = (pid == candidatePid_) && baseAvailable;
    TLOGNFI(WmsLogTag::DMS, "pid: %{public}d, available: %{public}d", pid, secondaryDisplayStateMap_[pid]);
}

void ScreenSessionManager::UpdateSecondaryDisplayAvailable(int32_t pid)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFW(WmsLogTag::DMS, "permission denied, callingPid: %{public}d", IPCSkeleton::GetCallingPid());
        return;
    }
    {
        std::lock_guard<std::mutex> lock(secondaryDisplayStateMutex_);
        candidatePid_ = pid;
        TLOGNFI(WmsLogTag::DMS, "UpdateSecondaryDisplayAvailable pid: %{public}d", pid);
    }
    UpdateSecondaryDisplayAvailable();
}

void ScreenSessionManager::UpdateSecondaryDisplayAvailable()
{
    std::vector<int32_t> changedPids;
    {
        std::lock_guard<std::mutex> lock(secondaryDisplayStateMutex_);
        bool baseAvailable = isScreenOn_.load() && isFoldAngleSupported_.load();
        for (auto& [pid, currentAvailable] : secondaryDisplayStateMap_) {
            bool available = (pid == candidatePid_) && baseAvailable;
            if (currentAvailable == available) {
                continue;
            }
            currentAvailable = available;
            changedPids.emplace_back(pid);
        }
    }
    for (int32_t pid : changedPids) {
        NotifySecondaryDisplayAvailable(pid);
    }
}

void ScreenSessionManager::NotifySecondaryDisplayAvailable(int32_t pid)
{
    bool isAvailable = false;
    {
        std::lock_guard<std::mutex> lock(secondaryDisplayStateMutex_);
        auto iter = secondaryDisplayStateMap_.find(pid);
        if (iter == secondaryDisplayStateMap_.end()) {
            TLOGNFI(WmsLogTag::DMS, "pid is not in secondaryDisplayStateMap_: %{public}d", pid);
            return;
        }
        isAvailable = iter->second;
    }
    auto& adapter = ScreenSessionManagerAdapter::GetInstance();
    auto agents = adapter.dmAgentContainer_.GetAgentsByType(
        DisplayManagerAgentType::SECONDARY_DISPLAY_AVAILABLE_LISTENER);
    for (auto& agent : agents) {
        if (agent == nullptr || adapter.dmAgentContainer_.GetAgentPid(agent) != pid) {
            continue;
        }
        if (IsFreezed(pid, DisplayManagerAgentType::SECONDARY_DISPLAY_AVAILABLE_LISTENER)) {
            continue;
        }
        TLOGNFI(WmsLogTag::DMS, "notify agent pid: %{public}d, isAvailable: %{public}d", pid, isAvailable);
        agent->NotifySecondaryDisplayAvailable(isAvailable);
    }
}

void ScreenSessionManager::NotifyRSCoordination(bool isEnterCoordination) const
{
    NotifyRSCoordination(SCREEN_ID_FULL, isEnterCoordination);
}

void ScreenSessionManager::NotifyRSCoordination(ScreenId id, bool isEnterCoordination) const
{
    TLOGNFI(WmsLogTag::DMS, "ScreenId:%{public}" PRIu64 " isEnterCoordination:%{public}d", id, isEnterCoordination);
    auto ret = rsInterface_.SetDualScreenState(
        id, isEnterCoordination ? DualScreenStatus::DUAL_SCREEN_ENTER : DualScreenStatus::DUAL_SCREEN_EXIT);
    if (ret != 0) {
        TLOGNFE(WmsLogTag::DMS, "rsInterface failed! ret:%{public}d", ret);
    }
}

DMError ScreenSessionManager::SetVirtualScreenMaxRefreshRate(ScreenId id, uint32_t refreshRate,
    uint32_t& actualRefreshRate)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! clientName: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    TLOGNFI(WmsLogTag::DMS, "ID:%{public}" PRIu64", refreshRate:%{public}u, actualRefreshRate:%{public}u",
        id, refreshRate, actualRefreshRate);
    if (id == GetDefaultScreenId()) {
        TLOGNFE(WmsLogTag::DMS, "cannot set refresh main screen id: %{public}" PRIu64".", GetDefaultScreenId());
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    auto screenSession = GetScreenSession(id);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is null.");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    ScreenId rsScreenId = SCREEN_ID_INVALID;
    if (!screenIdManager_.ConvertToRsScreenId(id, rsScreenId)) {
        TLOGNFE(WmsLogTag::DMS, "No corresponding rsId.");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    int32_t res = rsInterface_.SetVirtualScreenRefreshRate(rsScreenId, refreshRate, actualRefreshRate);
    TLOGNFI(WmsLogTag::DMS, "refreshRate:%{public}u, actualRefreshRate:%{public}u", refreshRate, actualRefreshRate);
    if (res != StatusCode::SUCCESS) {
        TLOGNFE(WmsLogTag::DMS, "rsInterface error: %{public}d", res);
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    screenSession->UpdateRefreshRate(actualRefreshRate);
    screenSession->SetSupportedRefreshRate({actualRefreshRate});
    NotifyDisplayChanged(screenSession->ConvertToDisplayInfo(), DisplayChangeEvent::UPDATE_REFRESHRATE);
    return DMError::DM_OK;
}

void ScreenSessionManager::OnScreenCaptureNotify(ScreenId mainScreenId, int32_t uid, const std::string& clientName,
    uint32_t tokenId, const std::vector<std::string>& permissions)
{
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFI(WmsLogTag::DMS, "clientProxy_ is null");
        return;
    }
    clientProxy->ScreenCaptureNotify(mainScreenId, uid, clientName, tokenId, permissions);
}

void ScreenSessionManager::AddPermissionUsedRecord(const std::string& permission, int32_t successCount,
    int32_t failCount)
{
    int32_t ret = Security::AccessToken::PrivacyKit::AddPermissionUsedRecord(IPCSkeleton::GetCallingTokenID(),
        permission, successCount, failCount);
    if (ret != 0) {
        TLOGNFW(WmsLogTag::DMS, "permission:%{public}s, successCount %{public}d, failedCount %{public}d",
            permission.c_str(), successCount, failCount);
    }
}

std::shared_ptr<Media::PixelMap> ScreenSessionManager::GetScreenCapture(const CaptureOption& captureOption,
    DmErrorCode* errorCode)
{
    TLOGNFI(WmsLogTag::DMS, "enter!");
    if (!checkCaptureParam(captureOption, errorCode)) {
        return nullptr;
    }

    HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "ssm:GetScreenCapture(%" PRIu64")", captureOption.displayId_);
    std::vector<uint64_t> surfaceNodesList;
    ConvertWindowIdsToSurfaceNodeList(captureOption.blackWindowIdList_, surfaceNodesList, errorCode);
    if (*errorCode != DmErrorCode::DM_OK) {
        return nullptr;
    }
    auto res = GetScreenSnapshot(captureOption.displayId_, false, false, surfaceNodesList);
    AddPermissionUsedRecord(CUSTOM_SCREEN_CAPTURE_PERMISSION,
        static_cast<int32_t>(res != nullptr), static_cast<int32_t>(res == nullptr));
    if (res == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "get capture null.");
        *errorCode = DmErrorCode::DM_ERROR_SYSTEM_INNORMAL;
        return nullptr;
    }
    NotifyScreenshot(captureOption.displayId_);
    if (SessionPermission::IsBetaVersion()) {
        CheckAndSendHiSysEvent("GET_DISPLAY_SNAPSHOT", "hmos.screenshot");
    }
    *errorCode = DmErrorCode::DM_OK;
    isScreenShot_ = true;
    /* notify scb to do toast */
    OnScreenCaptureNotify(GetDefaultScreenId(), IPCSkeleton::GetCallingUid(), SysCapUtil::GetClientName(),
        IPCSkeleton::GetCallingTokenID(), {CUSTOM_SCREEN_CAPTURE_PERMISSION, CUSTOM_SCREEN_RECORDING_PERMISSION});
    /* notify application capture happend */
    NotifyCaptureStatusChanged();
    return res;
}

bool ScreenSessionManager::checkCaptureParam(const CaptureOption& captureOption, DmErrorCode* errorCode)
{
    if (errorCode == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "param is null.");
        return false;
    }
    if (system::GetBoolParameter("persist.edm.disallow_screenshot", false)) {
        TLOGNFW(WmsLogTag::DMS, "capture disabled by edm!");
        *errorCode = DmErrorCode::DM_ERROR_NO_PERMISSION;
        return false;
    }
    if (!isSupportCapture_) {
        TLOGNFW(WmsLogTag::DMS, "device not support capture.");
        *errorCode = DmErrorCode::DM_ERROR_DEVICE_NOT_SUPPORT;
        return false;
    }
    if (!Permission::CheckCallingPermission(CUSTOM_SCREEN_CAPTURE_PERMISSION) &&
        !Permission::CheckCallingPermission(CUSTOM_SCREEN_RECORDING_PERMISSION) && !SessionPermission::IsShellCall()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! clientName: %{public}s, pid: %{public}d.",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingRealPid());
        *errorCode = DmErrorCode::DM_ERROR_NO_PERMISSION;
        return false;
    }
    if (captureOption.displayId_ == DISPLAY_ID_INVALID ||
        (captureOption.displayId_ == DISPLAY_ID_FAKE && !IsFakeDisplayExist())) {
        TLOGNFE(WmsLogTag::DMS, "display id invalid.");
        *errorCode = DmErrorCode::DM_ERROR_INVALID_PARAM;
        return false;
    }
    if (GetUserIdByCallingUid() != currentUserId_) {
        TLOGNFE(WmsLogTag::DMS, "not currentuser, callingUid:%{public}d, currentUserId:%{public}d",
            GetUserIdByCallingUid(), currentUserId_);
        *errorCode = DmErrorCode::DM_ERROR_NO_PERMISSION;
        return false;
    }
    return true;
}

void ScreenSessionManager::ConvertWindowIdsToSurfaceNodeList(std::vector<uint64_t> windowIdList,
    std::vector<uint64_t>& surfaceNodesList, DmErrorCode* errorCode)
{
    if (windowIdList.empty()) {
        return;
    }
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFE(WmsLogTag::DMS, "clientProxy_ is nullptr");
        return;
    }
    // Only the floating control ball window type is exposed to apps for exclusion.
    // For callers holding CUSTOM_SCREEN_CAPTURE permission, allow excluding windows of any
    // type on top of the floating ball.
    bool isAllowedExcludeAnyWindow = Permission::CheckCallingPermission(CUSTOM_SCREEN_CAPTURE_PERMISSION);
    std::vector<uint32_t> needWindowTypeList = isAllowedExcludeAnyWindow ? std::vector<uint32_t>{} :
        std::vector<uint32_t>{ static_cast<uint32_t>(WindowType::WINDOW_TYPE_FB),
                               static_cast<uint32_t>(WindowType::WINDOW_TYPE_FV) };
    clientProxy->OnGetSurfaceNodeIdsFromMissionIdsChanged(windowIdList, surfaceNodesList, needWindowTypeList, true);
    if (surfaceNodesList.empty()) {
        *errorCode = DmErrorCode::DM_ERROR_INVALID_PARAM;
        TLOGNFE(WmsLogTag::DMS, "has invalid windowId. cannot trans surfaceNodeId.");
        return;
    }
    std::ostringstream oss;
    for (size_t i = 0; i < surfaceNodesList.size(); ++i) {
        oss << surfaceNodesList[i] << ", ";
    }
    TLOGD(WmsLogTag::DMS, "capture option surfaceNodesList=%{public}s", oss.str().c_str());
}

bool ScreenSessionManager::IsSupportCapture()
{
    std::string tmp = DEVICE_TYPE;
    std::transform(tmp.begin(), tmp.end(), tmp.begin(), ::tolower);
    return std::find(CAPTURE_DEVICE.begin(), CAPTURE_DEVICE.end(), tmp) != CAPTURE_DEVICE.end();
}

sptr<DisplayInfo> ScreenSessionManager::GetPrimaryDisplayInfo()
{
    if (IsConcurrentUser()) {
        int32_t userId = GetUserIdByCallingUid();
        DisplayId userDisplayId = GetUserDefaultDisplayIdForConcurrentUser(userId);
        if (userDisplayId != DISPLAY_ID_INVALID) {
            TLOGD(WmsLogTag::DMS, "concurrent user:%{public}d, displayId:%{public}" PRIu64, userId, userDisplayId);
            return GetDisplayInfoById(userDisplayId);
        } else {
            TLOGNFW(WmsLogTag::DMS, "user:%{public}d has no display, fallback to default", userId);
        }
    }
    sptr<ScreenSession> screenSession = nullptr;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        for (auto sessionIt : screenSessionMap_) {
            sptr<ScreenSession> session = sessionIt.second;
            if (session == nullptr) {
                TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr!");
                continue;
            }
            if (!session->GetIsExtend()) {
                TLOGD(WmsLogTag::DMS, "find primary %{public}" PRIu64, session->screenId_);
                screenSession = session;
                break;
            }
        }
    }
    if (FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
        auto displayMode = GetFoldDisplayMode();
        if (displayMode == FoldDisplayMode::MAIN) {
            screenSession = GetScreenSession(SCREEN_ID_MAIN);
        }
    }
    if (screenSession == nullptr) {
        TLOGNFW(WmsLogTag::DMS, "get extend screen faild use default!");
        screenSession = GetScreenSession(GetDefaultScreenId());
    }
    if (screenSession) {
        std::lock_guard<std::recursive_mutex> lock_info(displayInfoMutex_);
        sptr<DisplayInfo> displayInfo = screenSession->ConvertToDisplayInfo();
        if (displayInfo == nullptr) {
            TLOGNFI(WmsLogTag::DMS, "convert display error.");
            return nullptr;
        }
        HandleRotationCorrectionExemption(displayInfo);
        displayInfo = HookDisplayInfoByUid(displayInfo, screenSession);
        return displayInfo;
    } else {
        TLOGNFE(WmsLogTag::DMS, "failed");
        return nullptr;
    }
}

DisplayId ScreenSessionManager::GetPrimaryDisplayId()
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(),IPCSkeleton::GetCallingPid());
        return SCREEN_ID_INVALID;
    }
    sptr<ScreenSession> screenSession = nullptr;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        for (auto sessionIt : screenSessionMap_) {
            sptr<ScreenSession> session = sessionIt.second;
            if (session == nullptr) {
                TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr!");
                continue;
            }
            if (!session->GetIsExtend()) {
                TLOGD(WmsLogTag::DMS, "find primary %{public}" PRIu64, session->screenId_);
                screenSession = session;
                break;
            }
        }
    }
    if (screenSession == nullptr) {
        TLOGNFW(WmsLogTag::DMS, "get extend screen faild use default!");
        screenSession = GetScreenSession(GetDefaultScreenId());
    }
    if (screenSession && screenSession->isInUse()) {
        return screenSession->GetDisplayId();
    } else {
        TLOGNFE(WmsLogTag::DMS, "failed");
        return SCREEN_ID_INVALID;
    }
}

void ScreenSessionManager::OnSuperFoldStatusChange(ScreenId screenId, SuperFoldStatus superFoldStatus)
{
    TLOGNFI(WmsLogTag::DMS, "screenId: %{public}" PRIu64 ", superFoldStatus: %{public}d", screenId,
        static_cast<uint32_t>(superFoldStatus));
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFE(WmsLogTag::DMS, "clientProxy_ is null");
        return;
    }
    clientProxy->OnSuperFoldStatusChanged(screenId, superFoldStatus);
}

void ScreenSessionManager::OnExtendScreenConnectStatusChange(ScreenId screenId,
    ExtendScreenConnectStatus extendScreenConnectStatus)
{
    TLOGNFI(WmsLogTag::DMS, "screenId: %{public}" PRIu64 ", extendScreenConnectStatus: %{public}d", screenId,
        static_cast<uint32_t>(extendScreenConnectStatus));
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFE(WmsLogTag::DMS, "clientProxy_ is null");
        return;
    }
    clientProxy->OnExtendScreenConnectStatusChanged(screenId, extendScreenConnectStatus);
}

void ScreenSessionManager::OnSecondaryReflexionChange(ScreenId screenId, bool isSecondaryReflexion)
{
    TLOGNFI(WmsLogTag::DMS, "screenId: %{public}" PRIu64 ", isSecondaryReflexion: %{public}d", screenId,
        isSecondaryReflexion);
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFE(WmsLogTag::DMS, "clientProxy_ is null");
        return;
    }
    clientProxy->OnSecondaryReflexionChanged(screenId, isSecondaryReflexion);
}

void ScreenSessionManager::OnBeforeScreenPropertyChange(FoldStatus foldStatus)
{
    TLOGNFI(WmsLogTag::DMS, "foldstatus: %{public}d", foldStatus);
    if (!FoldScreenStateInternel::IsSingleDisplayPocketFoldDevice()) {
        return;
    }
    if (!clientProxy_) {
        TLOGNFE(WmsLogTag::DMS, "clientProxy_ is null");
        return;
    }
    clientProxy_->OnBeforeScreenPropertyChanged(foldStatus);
}

int32_t ScreenSessionManager::GetCameraStatus()
{
    return cameraStatus_;
}

int32_t ScreenSessionManager::GetCameraPosition()
{
    return cameraPosition_;
}

DMError ScreenSessionManager::CanEnterCoordination()
{
    if (hdmiScreenCount_ > 0) {
        TLOGNFW(WmsLogTag::DMS, "hdmiScreenCount_: %{public}d cannot enter coordination", hdmiScreenCount_);
        return DMError::DM_ERROR_NOT_SUPPORT_COOR_WHEN_WIRED_CASTING;
    }

    if (virtualScreenCount_ == 0) {
        return DMError::DM_OK;
    }
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (const auto& pair : screenSessionMap_) {
        sptr<ScreenSession> session = pair.second;
        if (!session) {
            TLOGNFW(WmsLogTag::DMS, "screenId=%{public}" PRIu64", session is null", pair.first);
            continue;
        }
        if (session->GetIsRealScreen()) {
            continue;
        }
        if (session->GetVirtualScreenType() != VirtualScreenType::SCREEN_RECORDING) {
            TLOGNFW(WmsLogTag::DMS, "wireless casting: %{public}u cannot enter coordination", session->GetVirtualScreenType());
            return DMError::DM_ERROR_NOT_SUPPORT_COOR_WHEN_WIRLESS_CASTING;
        } else {
            TLOGNFW(WmsLogTag::DMS, "screen recording cannot enter coordination");
            return DMError::DM_ERROR_NOT_SUPPORT_COOR_WHEN_RECORDING;
        }
    }
    return DMError::DM_OK;
}

SessionOption ScreenSessionManager::GetSessionOption(sptr<ScreenSession> screenSession)
{
    SessionOption option = {
        .rsId_ = screenSession->GetRSScreenId(),
        .serialNumber_ = screenSession->GetSerialNumber(),
        .name_ = screenSession->GetName(),
        .isExtend_ = screenSession->GetIsExtend(),
        .innerName_ = screenSession->GetInnerName(),
        .screenId_ = screenSession->GetScreenId(),
        .rotationCorrectionMap_ = screenSession->GetRotationCorrectionMap(),
        .supportsFocus_ = screenSession->GetSupportsFocus(),
        .isBooting_ = IsOnBootAnimation(),
        .renderSession_ = screenSession->GetRenderSession(),
    };
    return option;
}

SessionOption ScreenSessionManager::GetSessionOption(sptr<ScreenSession> screenSession, ScreenId screenId,
    const UniqueScreenRotationOptions& rotationOptions)
{
    SessionOption option = {
        .rsId_ = screenSession->GetRSScreenId(),
        .serialNumber_ = screenSession->GetSerialNumber(),
        .name_ = screenSession->GetName(),
        .isExtend_ = screenSession->GetIsExtend(),
        .innerName_ = screenSession->GetInnerName(),
        .screenId_ = screenId,
        .rotationCorrectionMap_ = screenSession->GetRotationCorrectionMap(),
        .supportsFocus_ = screenSession->GetSupportsFocus(),
        .isRotationLocked_ = rotationOptions.isRotationLocked_,
        .rotation_ = rotationOptions.rotation_,
        .rotationOrientationMap_ = rotationOptions.rotationOrientationMap_,
        .isBooting_ = IsOnBootAnimation(),
        .renderSession_ = screenSession->GetRenderSession(),
    };
    return option;
}

SessionOption ScreenSessionManager::GetSessionOption(sptr<ScreenSession> screenSession, ScreenId screenId)
{
    return GetSessionOption(screenSession, screenId, UniqueScreenRotationOptions());
}

DMError ScreenSessionManager::SetScreenSkipProtectedWindow(const std::vector<ScreenId>& screenIds, bool isEnable)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    std::ostringstream oss;
    for (ScreenId screenId : screenIds) {
        oss << screenId << " ";
    }
    TLOGNFI(WmsLogTag::DMS, "screenIds:%{public}s, isEnable:%{public}d", oss.str().c_str(), isEnable);
    {
        std::lock_guard<std::mutex> lock(shareProtectMutex_);
        for (ScreenId screenId : screenIds) {
            sptr<ScreenSession> screenSession = GetScreenSession(screenId);
            if (screenSession == nullptr) {
                continue;
            }
            if (screenSession->GetScreenProperty().GetScreenType() == ScreenType::VIRTUAL) {
                ScreenId rsScreenId = INVALID_SCREEN_ID;
                if (!screenIdManager_.ConvertToRsScreenId(screenSession->GetScreenId(), rsScreenId) ||
                    rsScreenId == INVALID_SCREEN_ID) {
                    TLOGNFE(WmsLogTag::DMS, "No corresponding rsId:%{public}" PRIu64 "", rsScreenId);
                    continue;
                }
                TLOGNFI(WmsLogTag::DMS, "virtualScreenId:%{public}" PRIu64 "", screenId);
                HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER,
                    "SetCastScreenEnableSkipWindow(%" PRIu64")", screenId);
                rsInterface_.SetCastScreenEnableSkipWindow(rsScreenId, isEnable);
                SetScreenPrivacyWindowTagSwitch(screenId, { "SCB_KEYBOARD_FLOATING" }, isEnable);
            }
        }
    }
    return DMError::DM_OK;
}

void ScreenSessionManager::UpdateValidArea(ScreenId screenId, uint32_t validWidth, uint32_t validHeight)
{
    auto screenSession = GetScreenSession(screenId);
    if (!screenSession) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    screenSession->SetValidWidth(validWidth);
    screenSession->SetValidHeight(validHeight);
}

bool ScreenSessionManager::GetIsRealScreen(ScreenId screenId)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied.calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return false;
    }
    auto screenSession = GetScreenSession(screenId);
    if (!screenSession) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return false;
    }
    return screenSession->GetIsRealScreen();
}

DMError ScreenSessionManager::SetSystemKeyboardStatus(bool isTpKeyboardOn)
{
    if (!SessionPermission::IsSACalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
#ifdef FOLD_ABILITY_ENABLE
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        SuperFoldStateManager::GetInstance().SetSystemKeyboardStatus(isTpKeyboardOn);
        return DMError::DM_OK;
    }
#endif // FOLD_ABILITY_ENABLE
    return DMError::DM_ERROR_DEVICE_NOT_SUPPORT;
}

bool ScreenSessionManager::IsSpecialApp()
{
    if (!FoldScreenStateInternel::IsSingleDisplayPocketFoldDevice()) {
        return false;
    }
    static std::chrono::steady_clock::time_point lastRequestTime = std::chrono::steady_clock::now();
    auto currentTime = std::chrono::steady_clock::now();
    auto interval = std::chrono::duration_cast<std::chrono::microseconds>(currentTime - lastRequestTime).count();
    std::string bundleName = NO_EXIST_BUNDLE_NAME;
    int32_t currentPid = IPCSkeleton::GetCallingPid();
    if (interval < MAX_INTERVAL_US) {
        bundleName = g_uidVersionMap.Get(currentPid);
    }
    if (bundleName == NO_EXIST_BUNDLE_NAME) {
        bundleName = SysCapUtil::GetBundleName();
        TLOGNFI(WmsLogTag::DMS, "Get BundleName from IPC pid: %{public}d name: %{public}s",
            currentPid, bundleName.c_str());
        g_uidVersionMap.Set(currentPid, bundleName);
    }
    lastRequestTime = currentTime;
    TLOGD(WmsLogTag::DMS, "bundleName: %{public}s", bundleName.c_str());
    std::lock_guard<std::mutex> lock(packageNamesMutex_);
    auto it = g_packageNames_.find(bundleName);
    if (it != g_packageNames_.end()) {
        TLOGNFI(WmsLogTag::DMS, "bundleName: %{public}s is Special App", bundleName.c_str());
        return true;
    }
    return false;
}

void ScreenSessionManager::WakeUpPictureFrameBlock(DisplayEvent event)
{
    std::unique_lock <std::mutex> lock(screenWaitPictureFrameMutex_);
    if (event == DisplayEvent::SCREEN_LOCK_START_DREAM) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]get pictureFrameReady");
        pictureFrameReady_ = true;
    } else if (event == DisplayEvent::SCREEN_LOCK_END_DREAM) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]get pictureFrameBreak");
        pictureFrameBreak_ = true;
    } else {
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER]notify block");
    screenWaitPictureFrameCV_.notify_all();
}

bool ScreenSessionManager::BlockScreenWaitPictureFrameByCV(bool isStartDream)
{
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER]enter");
    std::unique_lock <std::mutex> lock(screenWaitPictureFrameMutex_);
    pictureFrameReady_ = false;
    pictureFrameBreak_ = false;
    if (DmUtils::safe_wait_for(screenWaitPictureFrameCV_, lock, std::chrono::milliseconds(SCREEN_WAIT_PICTURE_FRAME_TIME))
        == std::cv_status::timeout) {
        TLOGNFI(WmsLogTag::DMS, "[UL_POWER]wait picture frame timeout");
        return true;
    }
    bool pictureFrameIsOk = isStartDream ? pictureFrameReady_ : pictureFrameBreak_;
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER]pictureFrameIsOk:%{public}d", pictureFrameIsOk);
    return pictureFrameIsOk;
}

void ScreenSessionManager::SetForceCloseHdr(ScreenId screenId, bool isForceCloseHdr)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return;
    }
    auto screenSession = GetScreenSession(screenId);
    if (!screenSession) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER]screenId:%{public}" PRIu64 "isForceCloseHdr:%{public}d",
        screenId, isForceCloseHdr);
    screenSession->SetForceCloseHdr(isForceCloseHdr);
}

void ScreenSessionManager::UpdateParam(std::set<std::string> packageNames)
{
    std::lock_guard<std::mutex> lock(packageNamesMutex_);
    TLOGNFI(WmsLogTag::DMS, "mutex acquired, pkg size before: %{public}zu, after: %{public}zu",
        g_packageNames_.size(), packageNames.size());
    for (std::string packageName : g_packageNames_) {
        TLOGNFI(WmsLogTag::DMS, "whitelist pkgs before: %{public}s", packageName.c_str());
    }
    for (std::string packageName : packageNames) {
        TLOGNFI(WmsLogTag::DMS, "whitelist pkgs updated: %{public}s", packageName.c_str());
        std::ostringstream oss;
        oss << "whitelist pkgs updated:" << packageName;
        screenEventTracker_.RecordEvent(oss.str());
    }
    g_packageNames_ = packageNames;
}

void ScreenSessionManager::RegisterSettingWiredScreenGamutObserver() 
{
    TLOGNFI(WmsLogTag::DMS, "Register Setting wired screen gamut Observer"); 
    SettingObserver::UpdateFunc updateFunc = [&](const std::string& key) { SetWiredScreenGamut(); }; 
    ScreenSettingHelper::RegisterSettingWiredScreenGamutObserver(DmUtils::wrap_callback(updateFunc)); 
}

void ScreenSessionManager::SetWiredScreenGamut()
{
    std::string gamut = ScreenSettingHelper::GetWiredScreenGamut();
    TLOGI(WmsLogTag::DMS, "wired screen gamut=%{public}s", gamut.c_str());
    auto iter = GRAPHIC_COLOR_SPACE_MAP.find(gamut);
    if (iter == GRAPHIC_COLOR_SPACE_MAP.end()) {
        TLOGNFE(WmsLogTag::DMS, "wired screen gamut is error");
        return;
    }
    GraphicCM_ColorSpaceType colorSpace = iter->second;
    HandlePhysicalMirrorColorSpace(colorSpace);
}

void ScreenSessionManager::RegisterSettingExtendScreenDpiObserver()
{
    TLOGNFI(WmsLogTag::DMS, "Register Setting Extend Dpi Observer");
    SettingObserver::UpdateFunc updateFunc = [&](const std::string& key) { SetExtendScreenDpi(); };
    ScreenSettingHelper::RegisterSettingExtendScreenDpiObserver(DmUtils::wrap_callback(updateFunc));
}

void ScreenSessionManager::RegisterSettingExtendScreenIndepDpiObserver()
{
    TLOGNFI(WmsLogTag::DMS, "Register Setting Extend independent Dpi Observer");
    SettingObserver::UpdateFunc updateFunc = [&](const std::string& key) { SetExtendScreenIndepDpi(); };
    ScreenSettingHelper::RegisterSettingExtendScreenIndepDpiObserver(DmUtils::wrap_callback(updateFunc));
}

void ScreenSessionManager::SetExtendScreenDpi()
{
    if (!g_offScreenRenderValue) {
        TLOGNFI(WmsLogTag::DMS, "current is independent dpi mode.");
        return;
    }
    float extendScreenDpiCoef = EXTEND_SCREEN_DPI_DEFAULT_PARAMETER;
    bool ret = ScreenSettingHelper::GetSettingExtendScreenDpi(extendScreenDpiCoef);
    if (!ret) {
        TLOGNFE(WmsLogTag::DMS, "get setting extend screen dpi failed");
        g_extendScreenDpiCoef = EXTEND_SCREEN_DPI_DEFAULT_PARAMETER;
    } else {
        g_extendScreenDpiCoef = extendScreenDpiCoef;
    }
    if (FoldScreenStateInternel::IsSecondaryDisplaySuperFoldDevice()) {
        TLOGNFI(WmsLogTag::DMS, "in phone extend coef");
        g_extendScreenDpiCoef -= EXTEND_SCREEN_DPI_FOR_PHONE_GAP;
    }
    float dpi = static_cast<float>(cachedSettingDpi_) / BASELINE_DENSITY;
    SetExtendPixelRatio(dpi * g_extendScreenDpiCoef);
    TLOGNFI(WmsLogTag::DMS, "get setting extend screen dpi is : %{public}f, "
        "g_extendScreenDpiCoef is : %{public}f", dpi, g_extendScreenDpiCoef);
}

void ScreenSessionManager::SetExtendScreenIndepDpi()
{
    if (g_offScreenRenderValue) {
        TLOGNFI(WmsLogTag::DMS, "current is not independent dpi mode.");
        return;
    }
    sptr<ScreenSession> externalSession = GetExternalSession();
    if (!externalSession) {
        TLOGNFE(WmsLogTag::DMS, "extend screen session is null.");
        return;
    }
    std::map<std::string, std::string> dpiMap = ScreenSettingHelper::GetDpiMode();
    std::string serialNumber = externalSession->GetSerialNumber();
    ScreenId screenId = externalSession->GetScreenId();
    auto it = dpiMap.find(serialNumber);
    if (it == dpiMap.end() || !WindowHelper::IsFloatingNumber(it->second)) {
        TLOGNFW(WmsLogTag::DMS, "get setting extend screen density fail,"
            "use default density: %{public}f", extendDefaultDensity_);
        SetVirtualPixelRatio(screenId, extendDefaultDensity_);
    } else {
        float density_ = std::stof(it->second) / EXTEND_SCREEN_DPI_BASELINE;
        SetVirtualPixelRatio(screenId, density_);
        TLOGNFI(WmsLogTag::DMS, "get setting extend screen density: %{public}f", density_);
    }
}

void ScreenSessionManager::RegisterSettingBorderingAreaPercentObserver()
{
    TLOGI(WmsLogTag::DMS, "Register Setting border area percent observer");
    SettingObserver::UpdateFunc updateFunc = [&](const std::string& key) { SetBorderingAreaPercent(); };
    ScreenSettingHelper::RegisterSettingBorderingAreaPercentObserver(DmUtils::wrap_callback(updateFunc));
}

void ScreenSessionManager::SetBorderingAreaPercent()
{
    TLOGI(WmsLogTag::DMS, "enter");
    std::map<std::string, uint32_t> borderingAreaPercentMap = ScreenSettingHelper::GetBorderingAreaPercent();
    std::map<ScreenId, sptr<ScreenSession>> screenSessionMapCopy;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMapCopy = screenSessionMap_;
    }
    for (const auto& sessionIt : screenSessionMapCopy) {
        sptr<ScreenSession> screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGE(WmsLogTag::DMS, "screenSession is nullptr!");
            continue;
        }
        if (screenSession->GetIsExtendVirtual() == false) {
            TLOGE(WmsLogTag::DMS, "is not extend virtual!");
            continue;
        }
        std::string serialNumber = screenSession->GetSerialNumber();
        if (CheckPercent(borderingAreaPercentMap, serialNumber)) {
            uint32_t borderingAreaPercent = borderingAreaPercentMap[serialNumber];
            screenSession->SetBorderingAreaPercent(borderingAreaPercent);
            TLOGI(WmsLogTag::DMS, "get setting bordering area percent is : %{public}u", borderingAreaPercent);
        }
    }
}

sptr<ScreenSession> ScreenSessionManager::GetFakePhysicalScreenSession(ScreenId screenId, ScreenId defScreenId,
    ScreenProperty property, sptr<IRemoteObject> connectToRenderToken)
{
    sptr<ScreenSession> screenSession = nullptr;
    ScreenSessionConfig config;
    if (g_isPcDevice) {
        config = {
            .screenId = screenId,
            .rsId = screenId,
            .defaultScreenId = defScreenId,
            .property = property,
            .renderSession = connectToRenderToken,
        };
        screenSession = new ScreenSession(config, ScreenSessionReason::CREATE_SESSION_WITHOUT_DISPLAY_NODE);
    }
    return screenSession;
}

sptr<ScreenSession> ScreenSessionManager::CreateFakePhysicalMirrorSessionInner(ScreenId screenId, ScreenId defScreenId,
    ScreenProperty property, sptr<IRemoteObject> connectToRenderToken)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    sptr<ScreenSession> screenSession = nullptr;
    if (system::GetBoolParameter("persist.edm.disallow_mirror", false)) {
        TLOGNFW(WmsLogTag::DMS, "mirror disabled by edm!");
        return screenSession;
    }
    screenSession = GetFakePhysicalScreenSession(screenId, defScreenId, property);
    if (!screenSession) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is null");
        return nullptr;
    }
    if (g_isPcDevice) {
        InitExtendScreenProperty(screenId, screenSession, property);
        screenSession->SetName(SCREEN_NAME_EXTEND);
        screenSession->SetIsExtend(true);
        screenSession->SetScreenCombination(ScreenCombination::SCREEN_EXTEND);
    } else {
        screenSession->SetIsExtend(true);
        screenSession->SetName("CastEngine");
        screenSession->SetScreenCombination(ScreenCombination::SCREEN_MIRROR);
        screenSession->SetVirtualScreenFlag(VirtualScreenFlag::CAST);
    }
    GetAndMergeEdidInfo(screenSession);
    screenSession->SetMirrorScreenType(MirrorScreenType::PHYSICAL_MIRROR);
    screenSession->SetIsPcUse(g_isPcDevice ? true : false);
    screenSession->SetIsInternal(false);
    screenSession->SetIsRealScreen(true);
    screenSession->SetIsCurrentInUse(true);
    return screenSession;
#else
    return nullptr;
#endif
}

sptr<ScreenSession> ScreenSessionManager::GetPhysicalScreenSessionInner(ScreenId screenId, ScreenProperty property,
    sptr<IRemoteObject> connectToRenderToken)
{
    ScreenId defScreenId = GetDefaultScreenId();
    TLOGNFW(WmsLogTag::DMS, "screenId:%{public}" PRIu64, screenId);
    if (IsDefaultMirrorMode(screenId) || !HasInternalScreen()) {
#ifdef WM_MULTI_SCREEN_ENABLE
        return CreateFakePhysicalMirrorSessionInner(screenId, defScreenId, property, connectToRenderToken);
#else
        return nullptr;
#endif
    }
    std::string screenName = "UNKNOWN";
    if (screenId == SCREEN_ID_MAIN) {
        screenName = "SubScreen";
    }
    ScreenId smsId = screenId;
    if (IsConcurrentUser()) {
        if (!screenIdManager_.ConvertToSmsScreenId(screenId, smsId)) {
            smsId = screenId;
        }
    }
    ScreenSessionConfig config = {
        .screenId = smsId,
        .rsId = screenId,
        .defaultScreenId = defScreenId,
        .name = screenName,
        .property = property,
        .renderSession = connectToRenderToken,
    };
    sptr<ScreenSession> screenSession = nullptr;
    screenSession = new ScreenSession(config, ScreenSessionReason::CREATE_SESSION_WITHOUT_DISPLAY_NODE);
    screenSession->SetIsExtend(false);
    screenSession->SetScreenCombination(ScreenCombination::SCREEN_MAIN);
    screenSession->SetIsInternal(true);
    screenSession->SetIsRealScreen(true);
    screenSession->SetIsCurrentInUse(true);
    screenSession->SetIsPcUse(g_isPcDevice ? true : false);
    return screenSession;
}

sptr<ScreenSession> ScreenSessionManager::GetOrCreatePhysicalScreenSession(ScreenId screenId,
    sptr<IRemoteObject> connectToRenderToken)
{
    TLOGNFW(WmsLogTag::DMS, "ENTER. ScreenId: %{public}" PRIu64, screenId);
    sptr<ScreenSession> screenSession = GetPhysicalScreenSession(screenId);
    if (screenSession) {
        TLOGNFW(WmsLogTag::DMS, "physical screen Exist ScreenId: %{public}" PRIu64, screenId);
        return screenSession;
    }

    ScreenProperty property;
    CreateScreenProperty(screenId, property);
    TLOGNFW(WmsLogTag::DMS, "create screen property end");

    sptr<ScreenSession> session = GetPhysicalScreenSessionInner(screenId, property, connectToRenderToken);
    if (session == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "get physical screen fail ScreenId: %{public}" PRIu64, screenId);
        return session;
    }
    InitExtendScreenDensity(session, property);
    InitAbstractScreenModesInfo(session);
    session->groupSmsId_ = 1;
    {
        std::lock_guard<std::recursive_mutex> lock(physicalScreenSessionMapMutex_);
        physicalScreenSessionMap_[screenId] = session;
    }
    SetHdrFormats(screenId, session);
    SetColorSpaces(screenId, session);
    SetSupportedRefreshRate(session);
    TLOGNFW(WmsLogTag::DMS, "Create success. ScreenId: %{public}" PRIu64, screenId);
    return session;
}

sptr<ScreenSession> ScreenSessionManager::GetScreenSessionByRsId(ScreenId rsScreenId)
{
    std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
    for (auto sessionIt : screenSessionMap_) {
        sptr<ScreenSession> screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr!");
            continue;
        }
        if (screenSession->GetRSScreenId() == rsScreenId) {
            TLOGNFI(WmsLogTag::DMS, "found rsScreenId = %{public}" PRIu64, rsScreenId);
            return screenSession;
        }
    }
    return nullptr;
}

sptr<ScreenSession> ScreenSessionManager::GetPhysicalScreenSession(ScreenId screenId) const
{
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        if (screenSessionMap_.empty()) {
            screenEventTracker_.LogWarningAllInfos();
        }
    }

    std::lock_guard<std::recursive_mutex> lock(physicalScreenSessionMapMutex_);
    auto iter = physicalScreenSessionMap_.find(screenId);
    if (iter == physicalScreenSessionMap_.end()) {
        TLOGNFW(WmsLogTag::DMS, "not found screen id: %{public}" PRIu64, screenId);
        return nullptr;
    }
    return iter->second;
}

void ScreenSessionManager::NotifyExtendScreenCreateFinish()
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return;
    }
    if (!g_isPcDevice) {
        TLOGNFW(WmsLogTag::DMS, "not pc device.");
        return;
    }
    sptr<ScreenSession> mainScreen = nullptr;
    sptr<ScreenSession> extendScreen = nullptr;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        for (auto sessionIt : screenSessionMap_) {
            auto screenSession = sessionIt.second;
            if (screenSession == nullptr) {
                TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr.");
                continue;
            }
            if (!screenSession->GetIsCurrentInUse()) {
                continue;
            }
            if (screenSession->GetScreenCombination() == ScreenCombination::SCREEN_MAIN) {
                mainScreen = screenSession;
            } else {
                extendScreen = screenSession;
            }
        }
    }
    if (mainScreen == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "main screen is null");
        return;
    }
    if (!FoldScreenStateInternel::IsSecondaryDisplaySuperFoldDevice()){
        NotifyCreatedScreen(mainScreen);
    }

    if (extendScreen == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "extend screen is null");
        return;
    }
    NotifyCreatedScreen(extendScreen);
}

void ScreenSessionManager::NotifyCreatedScreen(sptr<ScreenSession> screenSession)
{
    if (!g_isPcDevice) {
        TLOGNFW(WmsLogTag::DMS, "not pc device.");
        return;
    }
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is null");
        return;
    }
    std::ostringstream oss;
    oss << "screenId: " << screenSession->GetScreenId()
        << ", rsId: " << screenSession->GetRSScreenId();
    oss << std::endl;
    TLOGNFW(WmsLogTag::DMS, "%{public}s", oss.str().c_str());
    if (screenSession->GetScreenCombination() == ScreenCombination::SCREEN_MIRROR) {
        TLOGNFW(WmsLogTag::DMS, "mirror, no need to notify.");
        return;
    }
    ScreenProperty property = screenSession->GetScreenProperty();
    screenSession->PropertyChange(screenSession->GetScreenProperty(), ScreenPropertyChangeReason::UNDEFINED);
    NotifyScreenChanged(screenSession->ConvertToScreenInfo(), ScreenChangeEvent::CHANGE_MODE);
    NotifyDisplayChanged(screenSession->ConvertToDisplayInfo(), DisplayChangeEvent::DISPLAY_SIZE_CHANGED);
}

void ScreenSessionManager::UpdateScreenIdManager(sptr<ScreenSession>& innerScreen,
    sptr<ScreenSession>& externalScreen)
{
    ScreenId innerScreenId = innerScreen->GetRSScreenId();
    ScreenId externalScreenId = externalScreen->GetRSScreenId();
    screenIdManager_.UpdateScreenId(externalScreenId, innerScreen->GetScreenId());
    screenIdManager_.UpdateScreenId(innerScreenId, externalScreen->GetScreenId());
}

std::string ScreenSessionManager::DumperClientScreenSessions()
{
    std::string clientSessions = "";
    if (clientProxy_) {
        clientSessions = clientProxy_->OnDumperClientScreenSessions();
    }
    return clientSessions;
}

void ScreenSessionManager::SetMultiScreenModeChangeTracker(std::string changeProc)
{
    screenEventTracker_.RecordEvent(changeProc);
}

void ScreenSessionManager::NotifyExtendScreenDestroyFinish()
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return;
    }
    if (!g_isPcDevice) {
        TLOGNFW(WmsLogTag::DMS, "not pc device.");
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "destory finish, notify block");
    switchUserCV_.notify_all();
    {
        std::unique_lock<std::mutex> lock(switchUserMutex_);
        userSwitching_ = false;
    }
}

void ScreenSessionManager::SetRSScreenPowerStatus(ScreenId screenId, ScreenPowerStatus status, ScreenPowerEvent event)
{
    ScreenId rsScreenId = screenId;
    if (IsConcurrentUser()) {
        if (!screenIdManager_.ConvertToRsScreenId(screenId, rsScreenId)) {
            rsScreenId = screenId;
       }
    }
    ScreenPowerInfoType type = std::make_pair(rsScreenId, status);
    ScreenStateMachine::GetInstance().HandlePowerStateChange(event, type);
}

bool ScreenSessionManager::SetRSScreenPowerStatusExt(ScreenId screenId, ScreenPowerStatus status,
    ScreenPowerOnReason reason)
{
#ifdef FOLD_ABILITY_ENABLE
    if (foldScreenController_ != nullptr || FoldScreenStateInternel::IsSuperFoldMultiDisplayDevice()) {
        bool isNeedToCancelSetScreenStatus = false;
        CheckAnotherScreenStatus(screenId, status, isNeedToCancelSetScreenStatus);
        if (isNeedToCancelSetScreenStatus) {
            TLOGNFW(WmsLogTag::DMS, "Cancel set screen:%{public}" PRIu64 "status:%{public}u", screenId,
                static_cast<uint32_t>(status));
            return false;
        }
    }
#endif
    ScreenId rsScreenId = screenId;
    if (IsConcurrentUser()) {
        if (!screenIdManager_.ConvertToRsScreenId(screenId, rsScreenId)) {
            rsScreenId = screenId;
       }
    }
    DMS::ScreenPowerMgr::GetInstance().DoSetScreenPowerStatus(rsScreenId, status);
    if (status == ScreenPowerStatus::POWER_STATUS_ON) {
#ifdef POWERMGR_DISPLAY_MANAGER_ENABLE
        int32_t ret = DisplayPowerMgr::DisplayPowerMgrClient::GetInstance().NotifyBrightnessManagerScreenPowerStatus(
            static_cast<uint32_t>(screenId), static_cast<uint32_t>(status));
        TLOGNFI(WmsLogTag::DMS, "screenId:%{public}" PRIu64 ", status:%{public}u, "\
            "reason:%{public}u, ret = %{public}d",
            screenId, static_cast<uint32_t>(status), static_cast<uint32_t>(reason), ret);
#endif
    }
    return true;
}

#ifdef FOLD_ABILITY_ENABLE
void ScreenSessionManager::CheckAnotherScreenStatus(ScreenId screenId, ScreenPowerStatus status,
    bool& isNeedToCancelSetScreenStatus) {
    if (IsDefaultMirrorMode(screenId)) {
        TLOGNFI(WmsLogTag::DMS, "Current screen: %{public}" PRIu64 " is not need to check", screenId);
        return;
    }
    if (!isCoordinationFlag_ && status == ScreenPowerStatus::POWER_STATUS_ON) {
        TLOGNFI(WmsLogTag::DMS, "Set screenId: %{public}" PRIu64 " on, check another screen status", screenId);
        WaitAodOpNotify();
        ScreenId secondScreenId = screenId == SCREEN_ID_MAIN ? SCREEN_ID_FULL : SCREEN_ID_MAIN;
        PanelPowerStatus secondScreenStatus = PanelPowerStatus::INVALID_PANEL_POWER_STATUS;
        GetScreenLcdStatus(secondScreenId, secondScreenStatus);
        if (secondScreenStatus == PanelPowerStatus::PANEL_POWER_STATUS_ON) {
            if (GetNeedAnotherScreenKeepOffFake()) {
                TLOGNFI(WmsLogTag::DMS, "keep another screen fake off!");
                SetNeedAnotherScreenKeepOffFake(false);
                return;
            }
            TLOGNFI(WmsLogTag::DMS, "Another screen status is on, do on and off");
            DMS::ScreenPowerMgr::GetInstance().DoSetScreenPowerStatus(secondScreenId, ScreenPowerStatus::POWER_STATUS_ON);
            DMS::ScreenPowerMgr::GetInstance().DoSetScreenPowerStatus(secondScreenId, ScreenPowerStatus::POWER_STATUS_OFF);
        } else {
            TLOGNFI(WmsLogTag::DMS, "Another screen status is not on, set screen power status directly");
        }
    } else if (!isCoordinationFlag_ && status == ScreenPowerStatus::POWER_STATUS_ON_ADVANCED) {
        TLOGNFI(WmsLogTag::DMS, "Set screenId: %{public}" PRIu64 " on advance, check another screen status", screenId);
        WaitAodOpNotify();
        ScreenId secondScreenId = screenId == SCREEN_ID_MAIN ? SCREEN_ID_FULL : SCREEN_ID_MAIN;
        PanelPowerStatus secondScreenStatus = PanelPowerStatus::INVALID_PANEL_POWER_STATUS;
        GetScreenLcdStatus(secondScreenId, secondScreenStatus);
        if (secondScreenStatus == PanelPowerStatus::PANEL_POWER_STATUS_ON) {
            TLOGNFI(WmsLogTag::DMS, "Another screen status is on, cancel on advance");
            isNeedToCancelSetScreenStatus = true;
            return;
        } else {
            TLOGNFI(WmsLogTag::DMS, "Another screen status is not on, set screen power status directly");
        }
    }
}
#endif

void ScreenSessionManager::OnScreenModeChange(ScreenModeChangeEvent screenModeChangeEvent)
{
    TLOGNFI(WmsLogTag::DMS, "screenModeChangeEvent: %{public}d", static_cast<uint32_t>(screenModeChangeEvent));
    if (HasExtendVirtualScreen()) {
        TLOGNFI(WmsLogTag::DMS, "has extend virtual screen");
        return;
    }
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFE(WmsLogTag::DMS, "clientProxy_ is null");
        return;
    }
    clientProxy->OnScreenModeChanged(screenModeChangeEvent);
}

void ScreenSessionManager::NotifyScreenMaskAppear()
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        std::string clientName = SysCapUtil::GetClientName();
        TLOGNFE(WmsLogTag::DMS, "Permission Denied.calling: %{public}s, pid: %{public}d",
            clientName.c_str(), IPCSkeleton::GetCallingPid());
        return;
    }
    if (!g_isPcDevice) {
        TLOGNFW(WmsLogTag::DMS, "not pc device.");
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "screen mask appeared, notify block");
    screenMaskCV_.notify_all();
}

bool ScreenSessionManager::GetKeyboardState()
{
#ifdef FOLD_ABILITY_ENABLE
    return SuperFoldStateManager::GetInstance().GetKeyboardState();
#endif
    return false;
}

DMError ScreenSessionManager::GetScreenAreaOfDisplayArea(DisplayId displayId, const DMRect& displayArea,
    ScreenId& screenId, DMRect& screenArea)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        std::string clientName = SysCapUtil::GetClientName();
        TLOGNFE(WmsLogTag::DMS, "Permission denied! calling: %{public}s, pid: %{public}d",
            clientName.c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    TLOGNFI(WmsLogTag::DMS, "displayId:%{public}" PRIu64 ",displayArea:%{public}d,%{public}d,%{public}d,%{public}d",
        displayId, displayArea.posX_, displayArea.posY_, displayArea.width_, displayArea.height_);
    auto displayInfo = GetDisplayInfoById(displayId);
    if (displayInfo == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "can not get displayInfo");
        return DMError::DM_ERROR_NULLPTR;
    }
    DMRect displayRegion = {
        displayInfo->GetOffsetX(), displayInfo->GetOffsetY(), displayInfo->GetWidth(), displayInfo->GetHeight() };
    if (!displayArea.IsInsideOf(displayRegion)) {
        TLOGNFE(WmsLogTag::DMS, "displayArea is outSide of displayRegion");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    screenId = displayInfo->GetScreenId();
    auto screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    RRect bounds = screenSession->GetScreenProperty().GetPhyBounds();
    DMRect screenRegion = {
        bounds.rect_.GetLeft(), bounds.rect_.GetTop(), bounds.rect_.GetWidth(), bounds.rect_.GetHeight() };
    DMRect displayAreaFixed = displayArea;
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice() && GetFoldStatus() == FoldStatus::HALF_FOLD
        && screenSession->GetIsInternal()) {
        if (displayId == DISPLAY_ID_FAKE) {
            displayAreaFixed.posY_ += static_cast<int32_t>(screenRegion.height_) -
                static_cast<int32_t>(displayRegion.height_);
        }
        displayRegion.height_ = screenRegion.height_;
    } else if ((FoldScreenStateInternel::IsSecondaryDisplayFoldDevice() ||
        FoldScreenStateInternel::IsSecondaryDisplaySuperFoldDevice()) &&
        GetFoldDisplayMode() == FoldDisplayMode::FULL) {
        SetDisplayRegionAndAreaFixed(displayInfo->GetRotation(), displayRegion, displayAreaFixed);
    }
    CalculateRotatedDisplay(displayInfo->GetRotation(), screenRegion, displayRegion, displayAreaFixed);
    CalculateScreenArea(displayRegion, displayAreaFixed, screenRegion, screenArea);
    TLOGNFI(WmsLogTag::DMS, "screenId:%{public}" PRIu64 ",screenArea:%{public}d,%{public}d,%{public}d,%{public}d",
        screenId, screenArea.posX_, screenArea.posY_, screenArea.width_, screenArea.height_);
    return DMError::DM_OK;
}
void ScreenSessionManager::SetDisplayRegionAndAreaFixed(Rotation rotation, DMRect& displayRegion,
    DMRect& displayAreaFixed)
{
    int32_t offsetX = 0;
    auto screenActiveModeRectMap = GetScreenActiveModeRectMap();
    auto screenActiveModeRectIter = screenActiveModeRectMap.find(FoldDisplayMode::FULL);
    if (FoldScreenStateInternel::IsSecondaryDisplaySuperFoldDevice() &&
        screenActiveModeRectIter != screenActiveModeRectMap.end()) {
        RRect bounds = screenActiveModeRectIter->second;
        offsetX = bounds.rect_.GetTop();
    } else if (screenParams_.size() > FULL_STATUS_OFFSET_X) {
        offsetX = static_cast<int32_t>(screenParams_[FULL_STATUS_OFFSET_X]);
    }
    switch (rotation) {
        case Rotation::ROTATION_0:
            displayRegion.posX_ = offsetX;
            displayAreaFixed.posX_ += offsetX;
            break;
        case Rotation::ROTATION_90:
            displayRegion.posY_ = offsetX;
            displayAreaFixed.posY_ += offsetX;
            break;
        default:
            break;
    }
}

void ScreenSessionManager::CalculateRotatedDisplay(Rotation rotation, const DMRect& screenRegion,
    DMRect& displayRegion, DMRect& displayArea)
{
    std::vector<std::string> phyOffsets = FoldScreenStateInternel::GetPhyRotationOffset();
    int32_t phyOffset = 0;
    if (phyOffsets.size() > 1 && !FoldScreenStateInternel::IsOuterScreen(GetFoldDisplayMode())) {
        if (!ScreenSettingHelper::ConvertStrToInt32(phyOffsets[1], phyOffset)) {
            TLOGNFE(WmsLogTag::DMS, "transfer PhyRotationOffset[1] failed: %{public}s", phyOffsets[1].c_str());
            return;
        }
    } else if (phyOffsets.size() > 0) {
        if (!ScreenSettingHelper::ConvertStrToInt32(phyOffsets[0], phyOffset)) {
            TLOGNFE(WmsLogTag::DMS, "transfer PhyRotationOffset[0] failed: %{public}s", phyOffsets[1].c_str());
            return;
        }
    }
    Rotation phyOffsetRotation = ConvertIntToRotation(phyOffset);
    auto rotaionOffset = GetCurrentConfigCorrection();
    uint32_t correctedRotation = (static_cast<uint32_t>(rotation) + static_cast<uint32_t>(phyOffsetRotation)
        - static_cast<uint32_t>(rotaionOffset)) % ROTATION_MOD;
    DMRect displayRegionCopy = displayRegion;
    DMRect displayAreaCopy = displayArea;
    switch (static_cast<Rotation>(correctedRotation)) {
        case Rotation::ROTATION_90:
            displayRegion.width_ = displayRegionCopy.height_;
            displayRegion.height_ = displayRegionCopy.width_;
            displayArea.width_ = displayAreaCopy.height_;
            displayArea.height_ = displayAreaCopy.width_;
            displayRegion.posX_ = displayRegionCopy.posY_;
            displayRegion.posY_ = static_cast<int32_t>(screenRegion.height_) -
                (displayRegionCopy.posX_ + static_cast<int32_t>(displayRegionCopy.width_));
            displayArea.posX_ = displayAreaCopy.posY_;
            displayArea.posY_ = static_cast<int32_t>(screenRegion.height_) -
                (displayAreaCopy.posX_ + static_cast<int32_t>(displayAreaCopy.width_));
            break;
        case Rotation::ROTATION_180:
            displayRegion.posX_ = static_cast<int32_t>(screenRegion.width_) -
                (displayRegionCopy.posX_ + static_cast<int32_t>(displayRegionCopy.width_));
            displayRegion.posY_ = static_cast<int32_t>(screenRegion.height_) -
                (displayRegionCopy.posY_ + static_cast<int32_t>(displayRegionCopy.height_));
            displayArea.posX_ = static_cast<int32_t>(screenRegion.width_) -
                (displayAreaCopy.posX_ + static_cast<int32_t>(displayAreaCopy.width_));
            displayArea.posY_ = static_cast<int32_t>(screenRegion.height_) -
                (displayAreaCopy.posY_ + static_cast<int32_t>(displayAreaCopy.height_));
            break;
        case Rotation::ROTATION_270:
            displayRegion.width_ = displayRegionCopy.height_;
            displayRegion.height_ = displayRegionCopy.width_;
            displayArea.width_ = displayAreaCopy.height_;
            displayArea.height_ = displayAreaCopy.width_;
            displayRegion.posX_ = static_cast<int32_t>(screenRegion.width_) -
                (displayRegionCopy.posY_ + static_cast<int32_t>(displayRegionCopy.height_));
            displayRegion.posY_ = displayRegionCopy.posX_;
            displayArea.posX_ = static_cast<int32_t>(screenRegion.width_) -
                (displayAreaCopy.posY_ + static_cast<int32_t>(displayAreaCopy.height_));
            displayArea.posY_ = displayAreaCopy.posX_;
            break;
        default:
            break;
    }
}

void ScreenSessionManager::CalculateScreenArea(const DMRect& displayRegion, const DMRect& displayArea,
    const DMRect& screenRegion, DMRect& screenArea)
{
    if (FoldScreenStateInternel::IsSecondaryDisplayFoldDevice() ||
        FoldScreenStateInternel::IsSecondaryDisplaySuperFoldDevice()) {
       screenArea = displayArea;
       return;
    }
    if (displayRegion == screenRegion) {
        screenArea = displayArea;
        return;
    }
    float ratioX = static_cast<float>(displayArea.posX_ - displayRegion.posX_) /
        static_cast<float>(displayRegion.width_);
    float ratioY = static_cast<float>(displayArea.posY_ - displayRegion.posY_) /
        static_cast<float>(displayRegion.height_);
    float ratioWidth = static_cast<float>(displayArea.width_) / static_cast<float>(displayRegion.width_);
    float ratioHeight = static_cast<float>(displayArea.height_) / static_cast<float>(displayRegion.height_);
    screenArea.posX_ = screenRegion.posX_ + static_cast<int32_t>(ratioX * screenRegion.width_);
    screenArea.posY_ = screenRegion.posY_ + static_cast<int32_t>(ratioY * screenRegion.height_);
    screenArea.width_ = static_cast<uint32_t>(ratioWidth * screenRegion.width_);
    screenArea.height_ = static_cast<uint32_t>(ratioHeight * screenRegion.height_);
}

DMError ScreenSessionManager::SetPrimaryDisplaySystemDpi(float virtualPixelRatio)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    sptr<DisplayInfo> displayInfo = GetPrimaryDisplayInfo();
    if (displayInfo == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "displayInfo is null.");
        return DMError::DM_ERROR_NULLPTR;
    }
    return SetPrimaryDisplaySystemDpi(virtualPixelRatio, displayInfo->GetScreenId());
}

DMError ScreenSessionManager::SetPrimaryDisplaySystemDpi(float virtualPixelRatio, ScreenId screenId)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is null.");
        return DMError::DM_ERROR_NULLPTR;
    }
    screenSession->SetDensityInCurResolution(virtualPixelRatio);
    screenSession->SetDefaultDensity(virtualPixelRatio);
    screenSession->SetVirtualPixelRatio(virtualPixelRatio);
    NotifyDisplayStateChange(screenId, screenSession->ConvertToDisplayInfo(),
        {}, DisplayStateChangeType::VIRTUAL_PIXEL_RATIO_CHANGE);
    TLOGNFI(WmsLogTag::DMS, "displayId: %{public}" PRIu64 " densityInCurResolution: %{public}f",
        screenId, screenSession->GetDensityInCurResolution());
    return DMError::DM_OK;
}

DMError ScreenSessionManager::SetVirtualScreenAutoRotation(ScreenId screenId, bool enable)
{
    TLOGNFI(WmsLogTag::DMS, "enter");
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return DMError::DM_ERROR_INVALID_PERMISSION;
    }

    ScreenId rsScreenId = SCREEN_ID_INVALID;
    bool res = ConvertScreenIdToRsScreenId(screenId, rsScreenId);
    if (!res) {
        TLOGNFE(WmsLogTag::DMS, "convert screenId to rsScreenId failed");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    TLOGNFI(WmsLogTag::DMS, "unique screenId: %{public}" PRIu64 " rsScreenId: %{public}" PRIu64, screenId, rsScreenId);

    auto ret = rsInterface_.SetVirtualScreenAutoRotation(rsScreenId, enable);
    if (ret != StatusCode::SUCCESS) {
        TLOGNFE(WmsLogTag::DMS, "rsInterface error: %{public}d", ret);
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    return DMError::DM_OK;
}

DMError ScreenSessionManager::SetVirtualScreenCursorMode(ScreenId screenId, RSVirtualScreenCursorMode mode)
{
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr || screenSession->GetScreenProperty().GetScreenType() != ScreenType::VIRTUAL) {
        TLOGNFE(WmsLogTag::DMS, "No such screen or not virtual screen.");
        return DMError::DM_ERROR_NULLPTR;
    }

    ScreenId rsScreenId = SCREEN_ID_INVALID;
    bool res = ConvertScreenIdToRsScreenId(screenId, rsScreenId);
    if (!res) {
        TLOGNFE(WmsLogTag::DMS, "convert screenId to rsScreenId failed");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    TLOGNFI(WmsLogTag::DMS, "rsScreenId: %{public}" PRIu64 " mode: %{public}d", rsScreenId, static_cast<int>(mode));

    auto ret = rsInterface_.SetVirtualScreenCursorMode(rsScreenId, mode);
    if (ret != StatusCode::SUCCESS) {
        TLOGNFE(WmsLogTag::DMS, "rsInterface error: %{public}d", ret);
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    return DMError::DM_OK;
}

void ScreenSessionManager::CheckPidAndClearModifiers(int32_t userId, std::shared_ptr<RSDisplayNode>& displayNode)
{
    if (displayNode == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "display node is nullptr");
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "userId: %{public}d, displayNodeId: %{public}" PRIu64 "", userId, displayNode->GetId());
    int32_t newScbPid = -1;
    {
        std::lock_guard<std::recursive_mutex> lock(userPidMapMutex_);
        auto pidIter = userPidMap_.find(userId);
        if (pidIter == userPidMap_.end()) {
            TLOGNFE(WmsLogTag::DMS, "user not found in userPidMap");
            return;
        }
        newScbPid = pidIter->second;
    }
    int32_t currentNodePid = -1;
    {
        std::lock_guard<std::recursive_mutex> lock(userDisplayNodeMapMutex_);
        auto nodeIter = displayNodePidMap_.find(displayNode->GetId());
        if (nodeIter == displayNodePidMap_.end()) {
            TLOGNFE(WmsLogTag::DMS, "display node not found in nodePidMap");
            return;
        }
        currentNodePid = nodeIter->second;
        TLOGNFI(WmsLogTag::DMS, "displayNode's old pid: %{public}d, newScbPid: %{public}d", nodeIter->second, newScbPid);
        if (currentNodePid == newScbPid) {
            return;
        }
        nodeIter->second = newScbPid;
    }
    TLOGNFI(WmsLogTag::DMS, "pid changed, clear modifiers");
    displayNode->ClearModifierByPid(currentNodePid);
}

void ScreenSessionManager::AddOrUpdateUserDisplayNode(int32_t userId, ScreenId screenId,
    const std::shared_ptr<RSDisplayNode>& displayNode)
{
    TLOGNFI(WmsLogTag::DMS, "userId: %{public}d, screenId: %{public}" PRIu64 "", userId, screenId);
    if (userId <= 0) {
        TLOGNFE(WmsLogTag::DMS, "invalid userId: %{public}d", userId);
        return;
    }
    if (displayNode == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "display node is nullptr");
        return;
    }
    {
        std::lock_guard<std::recursive_mutex> lock(userPidMapMutex_);
        auto pidIter = userPidMap_.find(userId);
        if (pidIter != userPidMap_.end()) {
            displayNodePidMap_[displayNode->GetId()] = pidIter->second;
        }
    }
    std::lock_guard<std::recursive_mutex> lock(userDisplayNodeMapMutex_);
    auto& nodeMap = userDisplayNodeMap_[userId];
    auto it = nodeMap.find(screenId);
    if (it != nodeMap.end() && it->second != nullptr && it->second != displayNode) {
        TLOGW(WmsLogTag::DMS, "Remove stale displayNode: %{public}" PRIu64 " from tree.", it->second->GetId());
        it->second->RemoveDisplayNodeFromTree();
        displayNodePidMap_.erase(it->second->GetId());
        RSTransactionAdapter::FlushImplicitTransaction(it->second);
    }
    nodeMap.insert_or_assign(screenId, displayNode);
    TLOGNFI(WmsLogTag::DMS, "success");
}

void ScreenSessionManager::RemoveUserDisplayNode(int32_t userId, ScreenId screenId)
{
    std::lock_guard<std::recursive_mutex> lock(userDisplayNodeMapMutex_);
    auto iter = userDisplayNodeMap_.find(userId);
    if (iter == userDisplayNodeMap_.end()) {
        TLOGNFE(WmsLogTag::DMS, "userId: %{public}d not found", userId);
        return;
    }
    if (userDisplayNodeMap_[userId].find(screenId) == userDisplayNodeMap_[userId].end()) {
        TLOGNFE(WmsLogTag::DMS, "displayNode not exist, userId: %{public}d, screenId %{public}" PRIu64 "",
            userId, screenId);
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "remove displayNode, userId: %{public}d, screenId %{public}" PRIu64 "",
        userId, screenId);
    auto displayNode = userDisplayNodeMap_[userId][screenId];
    if (displayNode != nullptr) {
        displayNodePidMap_.erase(displayNode->GetId());
    }
    userDisplayNodeMap_[userId].erase(screenId);
    if (userDisplayNodeMap_[userId].size() <= 0) {
        userDisplayNodeMap_.erase(userId);
    }
}

std::map<ScreenId, std::shared_ptr<RSDisplayNode>> ScreenSessionManager::GetUserDisplayNodeMap(int32_t userId)
{
    std::lock_guard<std::recursive_mutex> lock(userDisplayNodeMapMutex_);
    auto iter = userDisplayNodeMap_.find(userId);
    if (iter == userDisplayNodeMap_.end()) {
        TLOGNFE(WmsLogTag::DMS, "userId: %{public}d not found", userId);
        return {};
    }
    return iter->second;
}

void ScreenSessionManager::SwitchUserDealUserDisplayNode(int32_t newUserId, int32_t oldUserId)
{
    TLOGNFI(WmsLogTag::DMS, "oldUserId: %{public}d, newUserId: %{public}d", oldUserId, newUserId);
    if (newUserId != oldUserId) {
        SetUserDisplayNodePositionZ(currentUserId_, POSITION_Z_DEFAULT);
    }
    auto newUserDisplayNodeMap = GetUserDisplayNodeMap(newUserId);
    auto oldUserDisplayNodeMap = GetUserDisplayNodeMap(oldUserId);
    std::vector<ScreenId> phyScreenIds;
    std::map<ScreenId, sptr<ScreenSession>> screenSessionMapCopy;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMapCopy = screenSessionMap_;
    }
    std::vector<DisplayId> targetDisplays = GetUserDisplayIds(newUserId);
    for (auto sessionIt : screenSessionMapCopy) {
        auto screenSession = sessionIt.second;
        if (screenSession == nullptr) {
            TLOGNFI(WmsLogTag::DMS, "screenSession is nullptr, screenId: %{public}" PRIu64 "", sessionIt.first);
            continue;
        }
        if (!screenSession->GetIsRealScreen()) {
            continue;
        }
        if (IsConcurrentUser()) {
            if (std::find(targetDisplays.begin(), targetDisplays.end(), sessionIt.first) == targetDisplays.end()) {
                continue;
            }
        }
        TLOGNFI(WmsLogTag::DMS, "start set new user displayNode, newUserId: %{public}d", newUserId);
        auto screenId = screenSession->GetScreenId();
        if (oldUserId > 0 && oldUserDisplayNodeMap.find(screenId) == oldUserDisplayNodeMap.end()) {
            AddOrUpdateUserDisplayNode(oldUserId, screenId, screenSession->GetDisplayNode());
        }
        phyScreenIds.emplace_back(screenId);
        if (oldUserId <= 0) {
            AddOrUpdateUserDisplayNode(newUserId, screenId, screenSession->GetDisplayNode());
            continue;
        }
        auto it = newUserDisplayNodeMap.find(screenId);
        if (it == newUserDisplayNodeMap.end() || it->second == nullptr) {
            CreateDisplayNodeForScreen(screenSession, newUserId);
        } else {
            std::shared_ptr<RSDisplayNode> oldDisplayNode = newUserDisplayNodeMap[screenId];
            if (oldUserId == newUserId) {
                CreateDisplayNodeForScreen(screenSession, newUserId);
                std::lock_guard<std::recursive_mutex> lock(userDisplayNodeMapMutex_);
                TLOGI(WmsLogTag::DMS, "add to removeList:%{public}" PRIu64, oldDisplayNode->GetId());
                removeFromTreeDisplayNodeList_.emplace_back(oldDisplayNode);
            } else {
                CheckPidAndClearModifiers(newUserId, oldDisplayNode);
                screenSession->SetDisplayNode(oldDisplayNode);
                RSTransactionAdapter::FlushImplicitTransaction(screenSession->GetRSUIContext());
            }
        }
    }
    for (auto newUserMapIt : newUserDisplayNodeMap) {
        auto screenId = newUserMapIt.first;
        if (std::find(phyScreenIds.begin(), phyScreenIds.end(), screenId) == phyScreenIds.end()) {
            RemoveUserDisplayNode(newUserId, screenId);
        }
    }
    SetUserDisplayNodePositionZ(newUserId, POSITION_Z_LOW);
    MakeMirrorAfterSwitchUser();
}

void ScreenSessionManager::CreateDisplayNodeForScreen(const sptr<ScreenSession>& screenSession, int32_t newUserId)
{
    Rosen::RSDisplayNodeConfig rsConfig;
    rsConfig.screenId = screenSession->GetRSScreenId();
    auto screenId = screenSession->GetScreenId();
    screenSession->CreateDisplayNode(rsConfig);
    std::shared_ptr<RSDisplayNode> displayNode = screenSession->GetDisplayNode();
    if (displayNode == nullptr) {
        TLOGI(WmsLogTag::DMS, "displayNode is null");
        return;
    }
    TLOGI(WmsLogTag::DMS, "screenId:%{public}" PRIu64 ",nodeId:%{public}" PRIu64 "", screenId, displayNode->GetId());
    AddOrUpdateUserDisplayNode(newUserId, screenId, displayNode);
    if (!IsDefaultMirrorMode(screenId)) {
        displayNode->SetScreenRotation(static_cast<uint32_t>(screenSession->GetScreenProperty().GetDeviceRotation()));
        RSTransactionAdapter::FlushImplicitTransaction(screenSession->GetRSUIContext());
    }
}

void ScreenSessionManager::AddUserDisplayNodeOnTree(int32_t userId)
{
    TLOGNFI(WmsLogTag::DMS, "userId: %{public}d", userId);
    if (!CheckUserIsForeground(userId)) {
        TLOGNFI(WmsLogTag::DMS, "user: %{public}d is background not on tree", userId);
        return;
    }
    auto userDisplayNodeMap = GetUserDisplayNodeMap(userId);
    std::unordered_set<std::shared_ptr<RSUIContext>> rsUIContexts;
    for (auto userDisplayNodeIt : userDisplayNodeMap) {
        auto displayNode = userDisplayNodeIt.second;
        if (displayNode == nullptr) {
            continue;
        }
        displayNode->AddDisplayNodeToTree();
        TLOGNFI(WmsLogTag::DMS, "displayNode: %{public}" PRIu64, displayNode->GetId());
        auto screenId = userDisplayNodeIt.first;
        auto screenSession = GetScreenSession(screenId);
        if (!screenSession) {
            TLOGNFW(WmsLogTag::DMS, "screen Session is null");
            continue;
        }
        rsUIContexts.insert(screenSession->GetRSUIContext());
    }
    RSTransactionAdapter::FlushImplicitTransaction(rsUIContexts);
}

void ScreenSessionManager::RemoveUserDisplayNodeFromTree(int32_t newUserId, int32_t oldUserId)
{
    TLOGNFI(WmsLogTag::DMS, "userId: %{public}d", oldUserId);
    if (CheckUserIsForeground(oldUserId) && newUserId != oldUserId) {
        TLOGNFI(WmsLogTag::DMS, "user: %{public}d is foreground, skip removal from tree", oldUserId);
        return;
    }
    auto userDisplayNodeMap = GetUserDisplayNodeMap(oldUserId);
    std::unordered_set<std::shared_ptr<RSUIContext>> rsUIContexts;
    for (auto userDisplayNodeIt : userDisplayNodeMap) {
        auto displayNode = userDisplayNodeIt.second;
        if (displayNode == nullptr) {
            continue;
        }
        auto screenId = userDisplayNodeIt.first;
        auto screenSession = GetScreenSession(screenId);
        if (!screenSession) {
            TLOGNFW(WmsLogTag::DMS, "screen Session is null");
            continue;
        }
        auto currentDisplayNode = screenSession->GetDisplayNode();
        if (currentDisplayNode == nullptr) {
            continue;
        }
        auto currentDisplayNodeId = currentDisplayNode->GetId();
        auto displayNodeId = displayNode->GetId();
        TLOGI(WmsLogTag::DMS, "currentDisplayNodeId: %{public}" PRIu64 ", displayNode: %{public}" PRIu64,
            currentDisplayNodeId, displayNodeId);
        if (currentDisplayNodeId == displayNodeId) {
            continue;
        }
        displayNode->RemoveDisplayNodeFromTree();
        rsUIContexts.insert(screenSession->GetRSUIContext());
    }
    std::vector<std::shared_ptr<RSDisplayNode>> displayNodeListCopy;
    {
        std::lock_guard<std::recursive_mutex> lock(userDisplayNodeMapMutex_);
        displayNodeListCopy = removeFromTreeDisplayNodeList_;
        removeFromTreeDisplayNodeList_.clear();
    }
    for (auto displayNodeNeedRemoveFromTree : displayNodeListCopy) {
        if (displayNodeNeedRemoveFromTree != nullptr) {
            TLOGI(WmsLogTag::DMS, "remove list:currentDisplayNodeId: %{public}" PRIu64, displayNodeNeedRemoveFromTree->GetId());
            displayNodeNeedRemoveFromTree->RemoveDisplayNodeFromTree();
        }
    }
    RSTransactionAdapter::FlushImplicitTransaction(rsUIContexts);
}

bool ScreenSessionManager::CheckUserIsForeground(int32_t userId)
{
    bool isForeground = false;
    ErrCode err = AccountSA::OsAccountManager::IsOsAccountForeground(userId, isForeground);
    if (err != ERR_OK) {
        TLOGNFE(WmsLogTag::DMS, "errorCode: %{public}d, user: %{public}d", err, userId);
    }
    return isForeground;
}

void ScreenSessionManager::SetUserDisplayNodePositionZ(int32_t userId, float positionZ)
{
    TLOGNFI(WmsLogTag::DMS, "userId: %{public}d, positionZ: %{public}f", userId, positionZ);
    auto userDisplayNodeMap = GetUserDisplayNodeMap(userId);
    std::unordered_set<std::shared_ptr<RSUIContext>> rsUIContexts;
    for (auto userDisplayNodeIt : userDisplayNodeMap) {
        auto displayNode = userDisplayNodeIt.second;
        if (displayNode == nullptr) {
            continue;
        }
        displayNode->SetPositionZ(positionZ);
        auto screenId = userDisplayNodeIt.first;
        auto screenSession = GetScreenSession(screenId);
        if (!screenSession) {
            TLOGNFW(WmsLogTag::DMS, "screen Session is null");
            continue;
        }
        rsUIContexts.insert(screenSession->GetRSUIContext());
    }
    RSTransactionAdapter::FlushImplicitTransaction(rsUIContexts);
}

void ScreenSessionManager::HandleNewUserDisplayNode(int32_t newUserId, int32_t oldUserId, bool coldBoot)
{
    TLOGNFI(WmsLogTag::DMS, "newUserId: %{public}d, coldBoot: %{public}d", newUserId, coldBoot);
    if (!coldBoot) {
        TLOGNFI(WmsLogTag::DMS, "deal with userDisplayNode");
        SwitchUserDealUserDisplayNode(newUserId, oldUserId);
    }
    AddUserDisplayNodeOnTree(newUserId);
}

void ScreenSessionManager::DownwardDisplayNodeAfterSwitchUser(int32_t newUserId)
{
    int32_t oldUserId;
    {
        std::lock_guard<std::mutex> lock(switchUserCallbackMapMutex_);
        auto it = switchUserCallbackMap_.find(newUserId);
        if (it == switchUserCallbackMap_.end() || it->first != newUserId) {
            TLOGNFI(WmsLogTag::DMS, "no corresponding userId found in switchUserCallbackMap");
            return;
        }
        oldUserId = it->second;
        TLOGNFI(WmsLogTag::DMS, "enter, newUserId: %{public}d, oldUserId: %{public}d", newUserId, oldUserId);
        switchUserCallbackMap_.erase(it);
    }
    sptr<IScreenSessionManagerClient> clientProxy = nullptr;
    {
        std::lock_guard<std::mutex> lock(multiClientProxyMapMutex_);
        clientProxy = multiClientProxyMap_[newUserId];
    }
    if (!clientProxy) {
        TLOGNFE(WmsLogTag::DMS, "clientProxy is null");
        return;
    }
    clientProxy->OnAnimationFinish();
    if (newUserId != oldUserId) {
        SetUserDisplayNodePositionZ(newUserId, POSITION_Z_HIGH);
    }
    RemoveUserDisplayNodeFromTree(newUserId, oldUserId);
    if (newUserId == oldUserId) {
        SetUserDisplayNodePositionZ(newUserId, POSITION_Z_DEFAULT);
    }
    TLOGNFI(WmsLogTag::DMS, "success");
}

void ScreenSessionManager::MakeMirrorAfterSwitchUser()
{
    TLOGNFI(WmsLogTag::DMS, "start to make mirror");
    sptr<ScreenSession> mainSession = nullptr;
    std::vector<sptr<ScreenSession>> mirrorScreenSessions;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        for (auto it : screenSessionMap_) {
            auto screenSession = it.second;
            if (!screenSession) {
                TLOGNFW(WmsLogTag::DMS, "screen session is null");
                continue;
            }
            if (screenSession->GetScreenCombination() == ScreenCombination::SCREEN_MIRROR) {
                mirrorScreenSessions.emplace_back(screenSession);
                continue;
            }
            if (screenSession->GetScreenCombination() == ScreenCombination::SCREEN_MAIN) {
                mainSession = (mainSession == nullptr ? screenSession : mainSession);
            }
        }
        if (mirrorScreenSessions.empty()) {
            TLOGNFI(WmsLogTag::DMS, "no mirror screens, no need to make mirror");
            return;
        }
        if (mainSession == nullptr || mainSession->GetDisplayNode() == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "make mirror error, no main screen");
            return;
        }
    }
    for (auto session : mirrorScreenSessions) {
        session->ReuseDisplayNode({ session->rsId_, DisplayMode::MIRROR, mainSession->GetDisplayNode()->GetId() });
    }
}

void ScreenSessionManager::WaitSwitchUserAnimationFinishTask(int32_t newUserId, int32_t oldUserId, bool isNeedSwitchWait, bool coldBoot)
{
    auto task = [this, newUserId] {
        TLOGNI(WmsLogTag::DMS, "switch user animation timeout");
        DownwardDisplayNodeAfterSwitchUser(newUserId);
    };
    taskScheduler_->RemoveTask(GetDownwardDisplayNodeTaskNameByUserId(newUserId));
    {
        std::lock_guard<std::mutex> lock(switchUserCallbackMapMutex_);
        switchUserCallbackMap_[newUserId] = oldUserId;
    }
    uint32_t timeout = HOT_SWITCH_ANIMATE_TIMEOUT_MILLISECONDS;
    if (isNeedSwitchWait) {
        timeout = HOT_SWITCH_ANIMATE_MODECHANGE_TIMEOUT_MILLISECONDS;
    }
    uint32_t waitTimes = coldBoot ? COLD_SWITCH_ANIMATE_TIMEOUT_MILLISECONDS : timeout;
    TLOGNFI(WmsLogTag::DMS, "wait %{public}d ms to downward displayNode", waitTimes);
    taskScheduler_->PostAsyncTask(task, GetDownwardDisplayNodeTaskNameByUserId(newUserId), waitTimes);
}

std::string ScreenSessionManager::GetDownwardDisplayNodeTaskNameByUserId(int32_t userId)
{
    return "waitAnimationFinishToDownwardDisplayNode" + std::to_string(userId);
}

void ScreenSessionManager::NotifySwitchUserAnimationFinish()
{
    auto userId = GetUserIdByCallingUid();
    TLOGNFI(WmsLogTag::DMS, "userId: %{public}d, lastUserId: %{public}d", userId, lastUserId_);
    taskScheduler_->RemoveTask(GetDownwardDisplayNodeTaskNameByUserId(userId));
    DownwardDisplayNodeAfterSwitchUser(userId);
}

bool ScreenSessionManager::SetScreenOffset(ScreenId screenId, float offsetX, float offsetY)
{
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is null.");
        return false;
    }
    TLOGNFI(WmsLogTag::DMS, "screenId:%{public}" PRIu64 " rsId_:%{public}" PRIu64 \
        " GetRSScreenId:%{public}" PRIu64 " offsetX:%{public}f, offsetY:%{public}f",
        screenId, screenSession->rsId_, screenSession->GetRSScreenId(), offsetX, offsetY);
    RSInterfaces::GetInstance().SetScreenOffset(screenSession->rsId_, offsetX, offsetY);
    return true;
}
// LCOV_EXCL_STOP

ScreenId ScreenSessionManager::GetPhyScreenId(ScreenId screenId)
{
    if (FoldScreenStateInternel::IsSecondaryDisplayFoldDevice() &&
        GetCoordinationFlag() && screenId == SCREEN_ID_MAIN) {
        TLOGNFW(WmsLogTag::DMS, "GetPhyScreenId, coordination phyScreen SCREEN_ID_FULL");
        return SCREEN_ID_FULL;
    }
    return screenId;
}

void ScreenSessionManager::UpdateCoordinationRefreshRate(uint32_t refreshRate)
{
    if (!FoldScreenStateInternel::IsSecondaryDisplayFoldDevice() || !GetCoordinationFlag()) {
        return;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(SCREEN_ID_MAIN);
    if (!screenSession) {
        TLOGNFE(WmsLogTag::DMS, "screenSession SCREEN_ID_MAIN is null");
        return;
    }
    screenSession->UpdateRefreshRate(refreshRate);
    NotifyDisplayChanged(screenSession->ConvertToDisplayInfo(), DisplayChangeEvent::UPDATE_REFRESHRATE);
}

// LCOV_EXCL_START
bool ScreenSessionManager::SynchronizePowerStatus(ScreenPowerState state)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return false;
    }
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER] Synchronize power state: %{public}u", static_cast<uint32_t>(state));
#ifdef FOLD_ABILITY_ENABLE
    ScreenPowerStatus status = ScreenPowerStatus::INVALID_POWER_STATUS;
    if (!GetPowerStatus(state, PowerStateChangeReason::STATE_CHANGE_REASON_SYNCHRONIZE_POWER_STATE, status)) {
        TLOGNFE(WmsLogTag::DMS, "GetPowerStatus failed");
        return false;
    }
    if (foldScreenController_ == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "foldScreenController_ is null");
        return false;
    }
    ScreenId screenId = foldScreenController_->GetCurrentScreenId();
    auto rsSetScreenPowerStatusTask = [this, screenId, status] {
        auto event = ConvertScreenStateEvent(status);
        SetRSScreenPowerStatus(screenId, status, event);
    };
    screenPowerTaskScheduler_->PostVoidSyncTask(rsSetScreenPowerStatusTask, "rsInterface_.SetScreenPowerStatus task");
#endif
    return true;
}

DMError ScreenSessionManager::SetScreenPrivacyWindowTagSwitch(ScreenId screenId,
    const std::vector<std::string>& privacyWindowTag, bool enable)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    auto screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "cannot find screenInfo: %{public}" PRIu64, screenId);
        return DMError::DM_ERROR_NULLPTR;
    }
    MockSessionManagerService::GetInstance().SetScreenPrivacyWindowTagSwitch(
        screenIdManager_.ConvertToRsScreenId(screenId), privacyWindowTag, enable);
    std::ostringstream oss;
    for (const auto& tag : privacyWindowTag) {
        oss << tag << ",";
    }
    TLOGNFI(WmsLogTag::DMS, "screenId:%{public}" PRIu64 " privacyWindowTag:%{public}s, enable:%{public}d", screenId,
        oss.str().c_str(), enable);
    return DMError::DM_OK;
}

Rotation ScreenSessionManager::RemoveRotationCorrection(Rotation rotation)
{
    return RemoveRotationCorrection(rotation, GetFoldDisplayMode());
}

Rotation ScreenSessionManager::RemoveRotationCorrection(Rotation rotation, FoldDisplayMode foldDisplayMode)
{
    auto correctionRotation = GetConfigCorrectionByDisplayMode(foldDisplayMode);
    return static_cast<Rotation>((static_cast<uint32_t>(rotation) -
        static_cast<uint32_t>(correctionRotation) + ROTATION_MOD) % ROTATION_MOD);
}

Rotation ScreenSessionManager::CorrectionRotationByWhiteConfig(const RotationCorrectionWhiteConfig& config,
    Rotation rotation, FoldDisplayMode foldDisplayMode)
{
    auto correctionRotation = GetCorrectionInWhiteConfigByDisplayMode(config, foldDisplayMode);
    return static_cast<Rotation>((static_cast<uint32_t>(rotation) -
        static_cast<uint32_t>(correctionRotation) + ROTATION_MOD) % ROTATION_MOD);
}

Rotation ScreenSessionManager::GetCorrectionInWhiteConfigByDisplayMode(const RotationCorrectionWhiteConfig& config,
    FoldDisplayMode displayMode)
{
    if (!CORRECTION_ENABLE) {
        return Rotation::ROTATION_0;
    }
    int32_t useLogicCamera = config.GetUseLogicCamera(displayMode);
    if (useLogicCamera == 0) {
        return Rotation::ROTATION_0;
    }
    int32_t customLogicDirection = config.GetCustomLogicDirection(displayMode);
    if (customLogicDirection < static_cast<int32_t>(Rotation::ROTATION_0) ||
        customLogicDirection > static_cast<int32_t>(Rotation::ROTATION_270)) {
        return Rotation::ROTATION_0;
    }
    TLOGD(WmsLogTag::DMS, "offset:%{public}d", customLogicDirection);
    return static_cast<Rotation>(customLogicDirection);
}

FoldDisplayMode ScreenSessionManager::GetFoldDisplayModeAfterRotation() const
{
    return foldDisplayModeAfterRotation_.load();
}

void ScreenSessionManager::SetFoldDisplayModeAfterRotation(FoldDisplayMode foldDisplayMode)
{
    foldDisplayModeAfterRotation_.store(foldDisplayMode);
    TLOGNFI(WmsLogTag::DMS, "foldDisplayModeAfterRotation: %{public}d", foldDisplayMode);
}

Rotation ScreenSessionManager::GetCurrentConfigCorrection()
{
    if (!CORRECTION_ENABLE) {
        return Rotation::ROTATION_0;
    }
    return GetConfigCorrectionByDisplayMode(GetFoldDisplayMode());
}

Rotation ScreenSessionManager::GetConfigCorrectionByDisplayMode(FoldDisplayMode displayMode)
{
    if (!CORRECTION_ENABLE) {
        return Rotation::ROTATION_0;
    }
    InitRotationCorrectionMap(DISPLAYMODE_CORRECTION);
    std::shared_lock<std::shared_mutex> lock(ssmRotationCorrectionMutex_);
    auto iter = rotationCorrectionMap_.find(displayMode);
    if (iter == rotationCorrectionMap_.end()) {
        return Rotation::ROTATION_0;
    }
    TLOGNFI(WmsLogTag::DMS, "offset:%{public}d", iter->second);
    return static_cast<Rotation>(iter->second);
}
 
void ScreenSessionManager::InitRotationCorrectionMap(std::string displayModeCorrectionConfig)
{
    std::unique_lock<std::shared_mutex> lock(ssmRotationCorrectionMutex_);
    if (!CORRECTION_ENABLE || !rotationCorrectionMap_.empty()) {
        return;
    }
    rotationCorrectionMap_.clear();
    std::vector<std::string> displayModeCorrections = {};
    bool splitSuccess = ScreenSettingHelper::SplitString(displayModeCorrections, displayModeCorrectionConfig, ';');
    if (!splitSuccess) {
        TLOGNFE(WmsLogTag::DMS, "invalid config");
        return;
    }
    for (const std::string& displayModeCorrection : displayModeCorrections) {
        std::vector<std::string> corrections = {};
        splitSuccess = ScreenSettingHelper::SplitString(corrections, displayModeCorrection, ',');
        uint32_t dataSize = corrections.size();
        if (!splitSuccess || dataSize != EXPECT_DISPLAY_MODE_CORRECTION_SIZE) {
            TLOGNFE(WmsLogTag::DMS, "invalid mode config");
            continue;
        }
        if (!ScreenSettingHelper::IsNumber(corrections[0]) ||
            !ScreenSettingHelper::IsNumber(corrections[1])) {
            TLOGNFE(WmsLogTag::DMS, "config not int:%{public}s,%{public}s",
                corrections[0].c_str(), corrections[1].c_str());
            continue;
        }
        auto displayModeValue =
            static_cast<uint32_t>(strtoll(corrections[0].c_str(), nullptr, PARAM_NUM_TEN));
        auto offset = static_cast<uint32_t>(strtoll(corrections[1].c_str(), nullptr, PARAM_NUM_TEN));
        FoldDisplayMode displayMode = static_cast<FoldDisplayMode>(displayModeValue);
        rotationCorrectionMap_.insert({displayMode, offset});
        TLOGNFI(WmsLogTag::DMS, "rotationCorrectionMap add:%{public}d-%{public}d", displayMode, offset);
    }
}

std::shared_ptr<TaskScheduler> ScreenSessionManager::GetPowerTaskScheduler() const
{
    return screenPowerTaskScheduler_;
}

std::shared_ptr<FfrtQueueHelper> ScreenSessionManager::GetFfrtQueueHelper() const
{
    return ffrtQueueHelper_;
}

/**
 * @breif: This is used to obtain whether the current screen-off was successfully interrupted.
 */
bool ScreenSessionManager::GetCancelSuspendStatus() const
{
    if (!sessionDisplayPowerController_) {
        TLOGNFE(WmsLogTag::DMS, "sessionDisplayPowerController_ is null");
        return false;
    }
    std::lock_guard<std::mutex> notifyLock(sessionDisplayPowerController_->notifyMutex_);
    return sessionDisplayPowerController_->needCancelNotify_ ||
            sessionDisplayPowerController_->canceledSuspend_;
}

void ScreenSessionManager::RegisterSettingDuringCallStateObserver()
{
    TLOGNFI(WmsLogTag::DMS, "Register Setting During Call State Observer");
    SettingObserver::UpdateFunc updateFunc = [&](const std::string& key) { UpdateDuringCallState(); };
    ScreenSettingHelper::RegisterSettingDuringCallStateObserver(updateFunc);
}

void ScreenSessionManager::UpdateDuringCallState()
{
    TLOGNFI(WmsLogTag::DMS, "update during call state, current state: %{public}d", duringCallState_);
    bool ret = ScreenSettingHelper::GetSettingDuringCallState(duringCallState_);
    if (!ret) {
        TLOGNFE(WmsLogTag::DMS, "get setting during call state failed");
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "get setting during call state: %{public}d", duringCallState_);
#ifdef FOLD_ABILITY_ENABLE
    if (ScreenSceneConfig::IsSupportDuringCall() && !duringCallState_ && foldScreenController_ != nullptr &&
        foldScreenController_->GetDisplayMode() == FoldDisplayMode::SUB) {
        TLOGNFI(WmsLogTag::DMS, "duringcallstate exit, recover displaymode");
        foldScreenController_->RecoverDisplayMode();
    }
#endif
}

void ScreenSessionManager::SetDuringCallState(bool value)
{
    bool ret = ScreenSettingHelper::SetSettingDuringCallState("during_call_state", value);
    TLOGNFI(WmsLogTag::DMS, "set during call state to %{public}d, ret:%{public}d", value, ret);
}

bool ScreenSessionManager::IsFirstSCBConnect() const
{
    return firstSCBConnect_.load();
}

void ScreenSessionManager::SetFirstSCBConnect(bool firstSCBConnect)
{
    firstSCBConnect_.store(firstSCBConnect);
}

const std::map<DisplayId, std::map<int32_t, ScreenSessionManager::UserInfo>>
    ScreenSessionManager::GetDisplayConcurrentUserMap() const
{
    std::lock_guard<std::mutex> lock(displayConcurrentUserMapMutex_);
    return displayConcurrentUserMap_;
}

void ScreenSessionManager::GetForegroundConcurrentUser(int32_t uid, std::shared_ptr<UserInfo>& uInfo) const 
{ 
    std::lock_guard<std::mutex> lock(displayConcurrentUserMapMutex_);
    for (const auto& [_, userInfoMap] : displayConcurrentUserMap_) {
        auto it = userInfoMap.find(uid);
        if (it != userInfoMap.end()) {
            auto userInfo = it->second;
            uInfo = std::make_shared<UserInfo>( UserInfo{userInfo.isForeground, userInfo.pid} );
            return;
        }
    }
}

int32_t ScreenSessionManager::GetForegroundConcurrentUser(DisplayId displayId)
{
    int32_t foregroundUserId = INVALID_USER_ID;
    {
        std::lock_guard<std::mutex> lock(displayConcurrentUserMapMutex_);
        auto displayIt = displayConcurrentUserMap_.find(displayId);
        if (displayIt == displayConcurrentUserMap_.end()) {
            TLOGNFI(WmsLogTag::DMS, "Can't find screen in screenConcurrentUsersMap,"
                "invalid displayId: %{public}" PRIu64, displayId);
        } else {
            const auto& userMap = displayIt->second;
            for (const auto& it : userMap) {
                if (it.second.isForeground && !CheckPidInDeathPidVector(it.second.pid)) {
                    foregroundUserId = it.first;
                    TLOGNFI(WmsLogTag::DMS, "Get foreground userId: %{public}d on displayId: %{public}" PRIu64,
                        foregroundUserId, displayId);
                    break;
                }
            }
            return foregroundUserId;
        }
    }

    ErrCode err = AccountSA::OsAccountManager::GetForegroundOsAccountLocalId(displayId, foregroundUserId);
    if (err != ERR_OK) {
        TLOGNFE(WmsLogTag::DMS, "errorCode: %{public}d, user: %{public}d", err, foregroundUserId);
        return foregroundUserId;
    }
    int32_t pid = INVALID_PID;
    {
        std::lock_guard<std::recursive_mutex> pidLock(userPidMapMutex_);
        auto pidIter = userPidMap_.find(foregroundUserId);
        if (pidIter == userPidMap_.end()) {
            return foregroundUserId;
        }
        pid = pidIter->second;
    }
    TLOGNFI(WmsLogTag::DMS, "Insert foreground userId: %{public}d for displayId: %{public}" PRIu64
        " into displayConcurrentUserMap", foregroundUserId, displayId);
    if (displayId != DISPLAY_ID_INVALID) {
        std::lock_guard<std::mutex> lock(displayConcurrentUserMapMutex_);
        TLOGD(WmsLogTag::DMS, "Update display concurrent user");
        displayConcurrentUserMap_[displayId][foregroundUserId] = { true, pid };
    }
    return foregroundUserId;
}

void ScreenSessionManager::SetDisplayConcurrentUserMap(DisplayId displayId, int32_t userId,
                                                       bool isForeground, int32_t pid)
{
    std::lock_guard<std::mutex> lock(displayConcurrentUserMapMutex_);
    if (displayId == DISPLAY_ID_INVALID) {
        TLOGNFI(WmsLogTag::DMS, "Can't add displayId: %{public}" PRIu64 " into displayConcurrentUserMap", displayId);
        return;
    }
    displayConcurrentUserMap_[displayId][userId] = {isForeground, pid};
}

int32_t ScreenSessionManager::GetForegroundConcurrentUserWithVirtualScreen(DisplayId displayId)
{
    auto foregroundUserId = GetForegroundConcurrentUser(displayId);
    if (foregroundUserId != INVALID_USER_ID) {
        return foregroundUserId;
    }
    {
        std::lock_guard<std::mutex> lock(saUserVirtualScreensMutex_);
        auto displayIt = std::find(SAUserVirtualScreens_.begin(), SAUserVirtualScreens_.end(), displayId);
        int32_t foregroundUserId = INVALID_USER_ID;
        if (displayIt != SAUserVirtualScreens_.end()) {
            return USER_ID_DEFAULT;
        }
    }
    std::lock_guard<std::mutex> lock(concurrentUserVirtualScreenMapMutex_);
    for (auto [userId, displayIds] : concurrentUserVirtualScreenMap_) {
        auto displayItForVirtual = std::find(displayIds.begin(), displayIds.end(), displayId);
        if (displayItForVirtual != displayIds.end()) {
            return userId;
        }
    }
    return INVALID_USER_ID;
}

void ScreenSessionManager::RemoveUserByPid(int32_t deathpid)
{
    std::lock_guard<std::mutex> lock(displayConcurrentUserMapMutex_);
    for (auto displayIt = displayConcurrentUserMap_.begin(); displayIt != displayConcurrentUserMap_.end();
        displayIt++) {
        auto& userMap = displayIt->second;
        for (auto it = userMap.begin(); it != userMap.end();) {
            if (it->second.pid == deathpid) {
                TLOGNFI(WmsLogTag::DMS, "Remove user: %{public}d by pid: %{public}d", it->first, it->second.pid);
                it = userMap.erase(it);
                break;
            } else {
                it++;
            }
        }
    }
}

bool ScreenSessionManager::CheckPidInDeathPidVector(int32_t pid) const
{
    auto iter = std::find(deathPidVector_.begin(), deathPidVector_.end(), pid);
    if (iter != deathPidVector_.end()) {
        TLOGNFI(WmsLogTag::DMS, "Pid: %{public}d already been killed", pid);
        return true;
    } else {
        return false;
    }
}

bool ScreenSessionManager::GetStoredPidFromUid(int32_t uid, int32_t& agentPid)
{
    std::shared_lock<std::shared_mutex> lock(uidAndPidMapMutex_);
    auto iter = uidAndPidMap_.find(uid);
    if (iter == uidAndPidMap_.end() ||
    std::find(iter->second.begin(), iter->second.end(), agentPid) == iter->second.end()) {
        TLOGNI(WmsLogTag::DMS, "no notify");
        return true;
    }
    return false;
}

DMError ScreenSessionManager::SyncScreenPropertyChangedToServer(ScreenId screenId, const ScreenProperty& screenProperty)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "SetResolution permission denied! calling pid: %{public}d", IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    auto bounds = screenProperty.GetBounds();
    TLOGNFI(WmsLogTag::DMS, "SyncScreenPropertyChangedToServer screenId: %{public}" PRIu64
        ", rotation:%{public}f, width:%{public}f, height:%{public}f", screenId,
        screenProperty.GetRotation(), bounds.rect_.GetWidth(), bounds.rect_.GetHeight());

    auto serverScreenSession = GetScreenSession(screenId);
    if (serverScreenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "cannot get screenInfo: %{public}" PRIu64, screenId);
        return DMError::DM_ERROR_NULLPTR;
    }
    serverScreenSession->UpdateScbScreenPropertyToServer(screenProperty);
    std::lock_guard<std::mutex> lock(callbackMutex_);
    if (propertyChangedCallback_) {
        TLOGNFI(WmsLogTag::DMS, "screensessionmanager callback propertychanged");
        // only super fold device enter, so the second parameter is super fold change event
        propertyChangedCallback_(serverScreenSession, screenProperty.GetSuperFoldStatusChangeEvent());
    }
    if (FoldScreenStateInternel::IsSingleDisplayPocketFoldDevice() ||
        FoldScreenStateInternel::IsSingleDisplayFoldDevice()) {
        NotifyDisplayChanged(serverScreenSession->ConvertToDisplayInfo(), DisplayChangeEvent::DISPLAY_SIZE_CHANGED);
    }
    if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        GetStaticAndDynamicSession();
    }
    return DMError::DM_OK;
}

void ScreenSessionManager::SetPropertyChangedCallback(
    std::function<void(sptr<ScreenSession>& screenSession, SuperFoldStatusChangeEvents changeEvent)> callback)
{
    TLOGNFI(WmsLogTag::DMS, "set callback is valid: %{public}s",callback ? "true" : "false");
    std::lock_guard<std::mutex> lock(callbackMutex_);
    propertyChangedCallback_ = callback;
}

void ScreenSessionManager::NotifyAodOpCompletion(AodOP operation, int32_t result)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "Permission Denied! clientName: %{public}s, pid: %{public}d",
            SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "AOD operation completed, operation: %{public}d, result: %{public}d", operation, result);
    ScreenPowerInfoType params;
    if (operation == AodOP::ENTER_FINISH) {
        isInAodOperation_ = false;
        aodOpCompleteCV_.notify_all();
        if (ScreenStateMachine::GetInstance().GetTransitionState() == ScreenTransitionState::WAIT_LOCK_SCREEN_IND) {
            aodNotifyFlag_ = (result == 0) ? AodStatus::SUCCESS : AodStatus::FAILURE;
        } else {
            ScreenStateMachine::GetInstance().HandlePowerStateChange(result == 0 ?
                ScreenPowerEvent::AOD_ENTER_SUCCESS : ScreenPowerEvent::AOD_ENTER_FAIL, params);
        }
    } else if (operation == AodOP::ENTER_START) {
        isInAodOperation_ = true;
    } else if (operation == AodOP::EXIT_START) {
        isInAodOperation_ = true;
    } else if (operation == AodOP::EXIT_FINISH) {
        isInAodOperation_ = false;
        aodOpCompleteCV_.notify_all();
    }
}

void ScreenSessionManager::SetPowerStateForAod(ScreenPowerState state)
{
    if (!SessionPermission::IsSystemCalling()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "[UL_POWER]state: %{public}u", state);
    ScreenPowerInfoType curType;
    ScreenPowerEvent event;
    if (state == ScreenPowerState::POWER_DOZE) {
        event = ScreenPowerEvent::SET_SCREEN_POWER_FOR_ALL_DOZE;
        curType = std::make_tuple(state, PowerStateChangeReason::STATE_CHANGE_REASON_AOD_SET_DOZE, true);
    } else if (state == ScreenPowerState::POWER_DOZE_SUSPEND) {
        event = ScreenPowerEvent::SET_SCREEN_POWER_FOR_ALL_DOZE_SUSPEND;
        curType = std::make_tuple(state, PowerStateChangeReason::STATE_CHANGE_REASON_AOD_SET_DOZE_SUSPEND, true);
    } else if (state == ScreenPowerState::POWER_OFF) {
        event = ScreenPowerEvent::SET_SCREEN_POWER_FOR_ALL_POWER_OFF;
        curType = std::make_tuple(state, PowerStateChangeReason::STATE_CHANGE_REASON_AOD_SET_OFF, true);
    } else {
        TLOGNFE(WmsLogTag::DMS, "[UL_POWER]invalid state: %{public}u", state);
        return;
    }
    bool isSuccess = ScreenStateMachine::GetInstance().HandlePowerStateChange(event, curType);
    if (!isSuccess) {
        TLOGNFE(WmsLogTag::DMS, "[UL_POWER]set false, state: %{public}u", state);
        if (state == ScreenPowerState::POWER_OFF) {
            // try deal false screen off state, ap need to set force power screen off again
            event = ScreenPowerEvent::SET_SCREEN_POWER_FOR_ALL_FORCE_POWER_OFF;
            curType = std::make_tuple(state, PowerStateChangeReason::STATE_CHANGE_REASON_AOD_SET_FORCE_OFF, true);
            isSuccess = ScreenStateMachine::GetInstance().HandlePowerStateChange(event, curType);
            TLOGNFI(WmsLogTag::DMS, "[UL_POWER]set force power off %{public}d", isSuccess);
        }
        return;
    }
    TLOGD(WmsLogTag::DMS, "[UL_POWER]set state success: %{public}u", state);
}

#ifdef FOLD_ABILITY_ENABLE
bool ScreenSessionManager::WaitAodOpNotify()
{
    if (isInAodOperation_) {
        TLOGNFI(WmsLogTag::DMS, "Start wait aod op notify");
        std::unique_lock<std::mutex> lock(aodOpCompleteMutex_);
        if (DmUtils::safe_wait_for(aodOpCompleteCV_, lock,
            std::chrono::milliseconds(SCREEN_STATE_AOD_OP_TIMEOUT_MS)) == std::cv_status::timeout) {
            TLOGNFW(WmsLogTag::DMS, "AOD operation timeout");
            isInAodOperation_ = false;
            return false;
        }
        TLOGNFI(WmsLogTag::DMS, "Aod operation completion has notified");
    }
    return true;
}
#endif

void ScreenSessionManager::DoAodExitAndSetPower(ScreenId screenId, ScreenPowerStatus status)
{
    TLOGNFI(WmsLogTag::DMS, "Enter, screenId: %{public}" PRIu64 ", status: %{public}d", screenId, status);
    int32_t screenStatus = (status == ScreenPowerStatus::POWER_STATUS_ON) ? AOD_POWER_ON : AOD_POWER_OFF;
    if (IsInAod()) {
        StopAod(screenStatus);
    }
    if (status == ScreenPowerStatus::POWER_STATUS_ON) {
        SetRSScreenPowerStatusExt(screenId, ScreenPowerStatus::POWER_STATUS_ON);
        if (!PowerMgr::PowerMgrClient::GetInstance().IsScreenOn()) {
            PowerMgr::PowerMgrClient::GetInstance().WakeupDeviceAsync();
        }
    } else if (status == ScreenPowerStatus::POWER_STATUS_OFF) {
        SetRSScreenPowerStatusExt(screenId, ScreenPowerStatus::POWER_STATUS_ON);
        SetRSScreenPowerStatusExt(screenId, ScreenPowerStatus::POWER_STATUS_OFF);
    }
}

void ScreenSessionManager::DoAodExitAndSetPowerAllOff()
{
    TLOGNFI(WmsLogTag::DMS, "Enter");
    if (IsInAod()) {
        StopAod(AOD_POWER_OFF);
    }
#ifdef FOLD_ABILITY_ENABLE
    if (foldScreenController_) {
        ScreenId screenId = foldScreenController_->GetCurrentScreenId();
        SetRSScreenPowerStatusExt(screenId, ScreenPowerStatus::POWER_STATUS_ON);
        SetRSScreenPowerStatusExt(screenId, ScreenPowerStatus::POWER_STATUS_OFF);
    }
#endif
}

void ScreenSessionManager::SetScreenPowerWhenFoldOrExpand(ScreenId screenId, ScreenPowerStatus status)
{
    if (ScreenStateMachine::GetInstance().GetTransitionState() == ScreenTransitionState::WAIT_SCREEN_CTRL_RSP) {
        DoAodExitAndSetPower(screenId, status);
    } else {
        SetRSScreenPowerStatusExt(screenId, status);
    }
}

void ScreenSessionManager::SetOptionConfig(ScreenId screenId, VirtualScreenOption option)
{
    auto screenSession = GetScreenSession(screenId);
    TLOGD(WmsLogTag::DMS, "screenId:%{public}" PRIu64", focus:%{public}d, input:%{public}d, bundleName:%{public}s",
        screenId, option.supportsFocus_, option.supportsInput_, option.bundleName_.c_str());
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    screenSession->SetSupportsFocus(option.supportsFocus_);
    if (option.supportsFocus_) {
        screenSession->SetSupportsInput(option.supportsInput_);
    } else {
        screenSession->SetSupportsInput(false);
    }

    if (option.caller_ != VirtualScreenCaller::NATIVE_SCREEN_MANAGER) {
        option.bundleName_ = SysCapUtil::GetBundleName();
    }
    TLOGNFI(WmsLogTag::DMS, "The caller : %{public}u, the bundleName of option: %{public}s",
        option.caller_, option.bundleName_.c_str());
    screenSession->SetBundleName(option.bundleName_);
}

void ScreenSessionManager::BootFinishedUnfreezeCallback(const char *key, const char *value, void *context)
{
    if (strcmp(key, BOOTEVENT_BOOT_COMPLETED.c_str()) == 0 && strcmp(value, "true") == 0) {
        TLOGNFI(WmsLogTag::DMS, "boot finished to unfreeze");
        auto &that = *reinterpret_cast<ScreenSessionManager *>(context);
        auto screenSession = that.GetDefaultScreenSession();
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
            return;
        }
        screenSession->PropertyChange(screenSession->GetScreenProperty(), ScreenPropertyChangeReason::CHANGE_MODE);
        screenSession->FreezeScreen(false);
        that.rsInterface_.ForceRefreshOneFrameWithNextVSync();
    }
}

void ScreenSessionManager::AddScreenUnfreezeTask(const sptr<ScreenSession>& screenSession, uint32_t freezeCount)
{
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is nullptr");
        return;
    }
    // maximum boot time can reach 5 minutes, 300s = 150 * 2s
    if (freezeCount >= FREEZE_SCREEN_MAX_COUNT) {
        TLOGNFE(WmsLogTag::DMS, "boot error and freeze screen over 5 minutes");
        screenSession->FreezeScreen(false);
        rsInterface_.ForceRefreshOneFrameWithNextVSync();
        return;
    }
    if (system::GetBoolParameter(BOOTEVENT_BOOT_COMPLETED, false)) {
        auto unfreezeTask = [this, screenSession]() {
            screenSession->FreezeScreen(false);
            rsInterface_.ForceRefreshOneFrameWithNextVSync();
        };
        // delay 2000ms to wait app layout and send to display completed
        taskScheduler_->PostAsyncTask(unfreezeTask, "unfreezeTask", UNFREEZE_SCREEN_DELAY_MS);
        return;
    }
    freezeCount++;
    screenSession->FreezeScreen(true);
    auto task = [this, screenSession, freezeCount]() {
        AddScreenUnfreezeTask(screenSession, freezeCount);
    };
    // delay 2000ms to freeze again if not boot completed, avoid rs unfreeze after 3000ms
    taskScheduler_->PostAsyncTask(task, "AddScreenUnfreezeTask", FREEZE_SCREEN_RETRY_DELAY_MS);
}

DMError ScreenSessionManager::CheckSetResolutionIsValid(ScreenId screenId, uint32_t width, uint32_t height,
    float virtualPixelRatio)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "SetResolution permission denied! calling pid: %{public}d", IPCSkeleton::GetCallingPid());
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    if (screenId == SCREEN_ID_INVALID) {
        TLOGNFE(WmsLogTag::DMS, "invalid screenId");
        return DMError::DM_ERROR_NULLPTR;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "Get ScreenSession failed");
        return DMError::DM_ERROR_NULLPTR;
    }
    sptr<SupportedScreenModes> screenSessionModes = screenSession->GetActiveScreenMode();
    if (screenSessionModes == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "SetResolution: Get active screenMode failed");
        return DMError::DM_ERROR_NULLPTR;
    }
    if (width <= 0 || height <= 0 ||
        virtualPixelRatio < (static_cast<float>(DOT_PER_INCH_MINIMUM_VALUE) / DOT_PER_INCH) ||
        virtualPixelRatio > (static_cast<float>(DOT_PER_INCH_MAXIMUM_VALUE) / DOT_PER_INCH)) {
        TLOGNFE(WmsLogTag::DMS, "invalid param! w:%{public}u h:%{public}u min:%{public}f max:%{public}f",
            screenSessionModes->width_, screenSessionModes->height_,
            static_cast<float>(DOT_PER_INCH_MINIMUM_VALUE) / DOT_PER_INCH,
            static_cast<float>(DOT_PER_INCH_MAXIMUM_VALUE) / DOT_PER_INCH);
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    return DMError::DM_OK;
}

std::shared_ptr<TaskScheduler> ScreenSessionManager::GetScreenPowerTaskScheduler()
{
    return screenPowerTaskScheduler_;
}

bool ScreenSessionManager::GetScreenLcdStatus(ScreenId screenId, PanelPowerStatus& status)
{
    TLOGNFI(WmsLogTag::DMS, "Enter, screenId: %{public}" PRIu64, screenId);
    ScreenId rsScreenId = INVALID_SCREEN_ID;
    if (!screenIdManager_.ConvertToRsScreenId(screenId, rsScreenId)) {
        TLOGNFE(WmsLogTag::DMS, "No corresponding rsId");
        return false;
    }
    status = rsInterface_.GetPanelPowerStatus(rsScreenId);
    return true;
}

void ScreenSessionManager::UpdateSwitchUser(bool userSwitching)
{
    std::unique_lock<std::mutex> lock(switchUserMutex_);
    userSwitching_ = userSwitching;
}

void ScreenSessionManager::SetOnBootAnimation(const bool onBootAnimation)
{
    onBootAnimation_.store(onBootAnimation);
}

bool ScreenSessionManager::IsOnBootAnimation() const
{
    return onBootAnimation_.load();
}

DMError ScreenSessionManager::CheckDestroyVirtualScreenPermission(bool isCallingByThirdParty)
{
    if (isCallingByThirdParty) {
        if (!Permission::CheckCallingPermission(ACCESS_VIRTUAL_SCREEN_PERMISSION)) {
            TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
                SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
            return DMError::DM_ERROR_INVALID_PERMISSION;
        }
    } else {
        if (!SessionPermission::IsSystemCalling()) {
            TLOGNFE(WmsLogTag::DMS, "Permission Denied! calling: %{public}s, pid: %{public}d",
                SysCapUtil::GetClientName().c_str(), IPCSkeleton::GetCallingPid());
            return DMError::DM_ERROR_NOT_SYSTEM_APP;
        }
    }
    return DMError::DM_OK;
}

DMError ScreenSessionManager::ValidateVirtualScreenId(ScreenId screenId)
{
    uint64_t curScreenId = static_cast<uint64_t>(screenId);
    if (curScreenId < MIN_SET_VIRTUAL_SCREEN_ID ||
        (curScreenId > MAX_SET_VIRTUAL_SCREEN_ID && curScreenId < MINIMUM_VIRTUAL_SCREEN_ID)) {
        TLOGNFE(WmsLogTag::DMS, "virtual screenId is invalid, id: %{public}" PRIu64"", static_cast<uint64_t>(screenId));
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    return DMError::DM_OK;
}

void ScreenSessionManager::RemoveScreenFromAgentMap(ScreenId screenId)
{
    std::lock_guard<std::mutex> lock(screenAgentMapMutex_);
    for (auto &agentIter : screenAgentMap_) {
        auto iter = std::find(agentIter.second.begin(), agentIter.second.end(), screenId);
        if (iter != agentIter.second.end()) {
            iter = agentIter.second.erase(iter);
            if (agentIter.first != nullptr && agentIter.second.empty()) {
                screenAgentMap_.erase(agentIter.first);
            }
            break;
        }
    }
}

void ScreenSessionManager::ProcessVirtualScreenDestroy(ScreenId screenId, ScreenId rsScreenId, sptr<ScreenSession> screen)
{
    if (rsScreenId != SCREEN_ID_INVALID && screen != nullptr) {
        {
            std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
            auto screenGroup = RemoveFromGroupLocked(screen);
            if (screenGroup != nullptr) {
                NotifyScreenGroupChanged(screen->ConvertToScreenInfo(), ScreenGroupChangeEvent::REMOVE_FROM_GROUP);
            }
            screenSessionMap_.erase(screenId);
        }
        VirtualScreenDestroyForConcurrentUser(screenId);
        RemoveScreenCastInfo(screenId);
        NotifyScreenDisconnected(screenId);
        NotifyDisplayDestroy(screenId);
        if (screen->GetIsExtendVirtual()) {
            if (FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
                SetIsExtendModeLocked(false);
                SetExpandAndHorizontalLocked(false);
            }
            MultiScreenPositionOptions defaultOptions = { GetDefaultScreenId(), 0, 0 };
            SetRelativePositionForDisconnect(defaultOptions);
        }
        if (auto clientProxy = GetClientProxy()) {
            clientProxy->OnVirtualScreenDisconnected(rsScreenId);
        }
        TLOGNFW(WmsLogTag::DMS, "destroy success, sid: %{public}" PRIu64 ", rsId: %{public}" PRIu64, screenId, rsScreenId);
    }
}

void ScreenSessionManager::VirtualScreenDestroyForConcurrentUser(ScreenId screenId)
{
    if (IsConcurrentUser()) {
        std::lock_guard<std::mutex> lock(concurrentUserVirtualScreenMapMutex_);
        for (auto& [_, screenIds] : concurrentUserVirtualScreenMap_) {
            auto iter = std::find(screenIds.begin(), screenIds.end(), screenId);
            if (iter != screenIds.end()) {
                screenIds.erase(iter);
            }
        }
    }
}

std::shared_ptr<RSUIContext> ScreenSessionManager::GetRsUIContextByScreenId(ScreenId screenId)
{
    auto screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screenSession is null, screenId: %{public}" PRIu64, screenId);
        return nullptr;
    }
    return screenSession->GetRSUIContext();
}

DMError ScreenSessionManager::GetScreenCapability(ScreenId screenId, ScreenCapability& capability)
{
#ifdef WM_MULTI_SCREEN_ENABLE
    TLOGNFI(WmsLogTag::DMS, "ScreenId: %{public}" PRIu64, screenId);
    if (screenId == SCREEN_ID_INVALID) {
        TLOGNFE(WmsLogTag::DMS, "screenId invalid");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    sptr<ScreenSession> screenSession = GetScreenSession(screenId);
    if (screenSession == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "screensession is null");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
 
    BaseEdid edid;
    ScreenId rsScreenId = screenIdManager_.ConvertToRsScreenId(screenSession->GetScreenId());
    if (GetEdid(rsScreenId, edid)) {
        capability.colorBitDepth_ = edid.bitsPerPrimaryColor;
    } else {
        TLOGW(WmsLogTag::DMS, "GetEdid failed, bpc remains 0.");
    }
    screenSession->GetScreenCapability(capability);
    TLOGI(WmsLogTag::DMS, "GetScreenCapability success. screenId %{public}" PRIu64 ", "
        "width %{public}u, height %{public}u, interfaceType %{public}u, colorBitDepth %{public}u",
        screenId, capability.phyWidth_, capability.phyHeight_, 
        static_cast<uint32_t>(capability.interfaceType_), capability.colorBitDepth_);
#endif
    return DMError::DM_OK;
}

void ScreenSessionManager::SaveScreenCapabilityToDB()
{
    if (!g_isPcDevice) {
        return;
    }
    TLOGNFI(WmsLogTag::DMS, "save capability");
    nlohmann::json jsonArray = nlohmann::json::array();
    std::map<ScreenId, sptr<ScreenSession>> screenSessionMapCopy;
    {
        std::lock_guard<std::recursive_mutex> lock(screenSessionMapMutex_);
        screenSessionMapCopy = screenSessionMap_;
    }
    for (const auto& [screenId, session] : screenSessionMapCopy) {
        if (session == nullptr || session->GetScreenProperty().GetScreenType() != ScreenType::REAL) {
            continue;
        }
        ScreenCapability capability;
        if (GetScreenCapability(screenId, capability) != DMError::DM_OK) {
            TLOGNFW(WmsLogTag::DMS, "get capability failed for screen:%{public}" PRIu64, screenId);
            continue;
        }
        ScreenId rsId = screenIdManager_.ConvertToRsScreenId(screenId);
        nlohmann::json item;
        item["bpc"] = capability.colorBitDepth_;
        item["interfaceType"] = static_cast<uint32_t>(capability.interfaceType_);
        item["phyHeight"] = capability.phyHeight_;
        item["phyWidth"] = capability.phyWidth_;
        item["rsId"] = rsId;
        jsonArray.push_back(item);
        TLOGNFI(WmsLogTag::DMS, "Save capability for screen:%{public}" PRIu64", rsId: %{public}" PRIu64", "
        "phyWidth: %{public}u, phyHeight: %{public}u, interfaceType: %{public}u, bpc: %{public}u",
            screenId, rsId, capability.phyWidth_, capability.phyHeight_,
            static_cast<uint32_t>(capability.interfaceType_), static_cast<uint32_t>(capability.colorBitDepth_));
    }
    ScreenSettingHelper::SaveScreenCapability(jsonArray.dump());
}

void ScreenSessionManager::SetHoverBlockList(const std::vector<std::string>& hoverBlockList)
{
#ifdef FOLD_ABILITY_ENABLE
    if (foldScreenController_ == nullptr) {
        return;
    }
    foldScreenController_->SetHoverBlockList(hoverBlockList);
#endif
}

bool ScreenSessionManager::IsHoverBlockPid(const int32_t agentPid)
{
#ifdef FOLD_ABILITY_ENABLE
    if (foldScreenController_ == nullptr) {
        return false;
    }
    return foldScreenController_->IsHoverBlockPid(agentPid);
#else
    return false;
#endif
}

DMError ScreenSessionManager::CheckWindowMirrorParams(const std::vector<ScreenId>& screenIds,
    const WindowMirrorOption& option) const
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    const auto& windowIds = option.windowIds_;
    if (screenIds.empty() || windowIds.empty() || windowIds.size() > MAX_WINDOW_MIRROR_WINDOW_NUM) {
        TLOGNFE(WmsLogTag::DMS, "invalid screenIds size: %{public}zu, windowIds size: %{public}zu",
            screenIds.size(), windowIds.size());
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    for (uint64_t windowId : windowIds) {
        if (windowId > static_cast<uint64_t>(INT32_MAX)) {
            TLOGNFE(WmsLogTag::DMS, "windowId out of int32 range: %{public}" PRIu64, windowId);
            return DMError::DM_ERROR_INVALID_PARAM;
        }
    }
    return DMError::DM_OK;
}

void ScreenSessionManager::LogWindowMirrorStart(ScreenId mainId, const std::vector<ScreenId>& screenIds,
    const WindowMirrorOption& option) const
{
    TLOGNFI(WmsLogTag::DMS, "MakeWindowMirror start, mainId: %{public}" PRIu64 ", screens:[%{public}s], "
        "windowIds:[%{public}s], renderFit: %{public}d", mainId, JoinIds(screenIds).c_str(),
        JoinIds(option.windowIds_).c_str(), static_cast<int32_t>(option.renderFit_));
}

DMError ScreenSessionManager::GetWindowMirrorScreenSessions(const std::vector<ScreenId>& screenIds,
    std::vector<sptr<ScreenSession>>& screenSessions)
{
    screenSessions.reserve(screenIds.size());
    for (ScreenId screenId : screenIds) {
        sptr<ScreenSession> screenSession = GetScreenSession(screenId);
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "No such screen: %{public}" PRIu64, screenId);
            return DMError::DM_ERROR_NULLPTR;
        }
        screenSessions.emplace_back(screenSession);
    }
    return DMError::DM_OK;
}

DMError ScreenSessionManager::ConvertWindowIdsToSurfaceNodeIds(const std::vector<uint64_t>& windowIds,
    std::vector<uint64_t>& surfaceNodeIds, std::vector<uint64_t>& mainSurfaceNodeIds)
{
    // Convert window ids (persistentId/missionId space) to surfaceNodeIds via WMS.
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFE(WmsLogTag::DMS, "clientProxy_ is nullptr");
        return DMError::DM_ERROR_NULLPTR;
    }
    std::vector<uint64_t> mainSurfaceIds;
    std::vector<uint64_t> mainPersistentIds;
    for (uint64_t windowId : windowIds) {
        std::vector<uint64_t> missionIds{windowId};
        std::vector<uint64_t> convertedIds;
        clientProxy->OnGetSurfaceNodeIdsFromMissionIdsChanged(missionIds, convertedIds);
        if (convertedIds.empty()) {
            continue;
        }
        mainSurfaceIds.push_back(convertedIds.front());
        mainPersistentIds.push_back(windowId);
        surfaceNodeIds.insert(surfaceNodeIds.end(), convertedIds.begin(), convertedIds.end());
    }
    mainSurfaceNodeIds.clear();
    mainSurfaceNodeIds.insert(mainSurfaceNodeIds.end(), mainSurfaceIds.begin(), mainSurfaceIds.end());
    mainSurfaceNodeIds.insert(mainSurfaceNodeIds.end(), mainPersistentIds.begin(), mainPersistentIds.end());
    TLOGNFI(WmsLogTag::DMS, "MakeWindowMirror convert result, windowIds:[%{public}s], "
        "surfaceNodeIds:[%{public}s], mainSurfaceNodeIds:[%{public}s]",
        JoinIds(windowIds).c_str(), JoinIds(surfaceNodeIds).c_str(), JoinIds(mainSurfaceNodeIds).c_str());
    if (surfaceNodeIds.empty() || mainSurfaceNodeIds.empty()) {
        TLOGNFE(WmsLogTag::DMS, "no valid surfaceNodeIds, convert failed");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    TLOGNFI(WmsLogTag::DMS, "MakeWindowMirror record ids:[%{public}s]", JoinIds(surfaceNodeIds).c_str());
    return DMError::DM_OK;
}

std::vector<uint64_t> ScreenSessionManager::FilterSubWindowSurfaceNodeIds(
    const std::vector<uint64_t>& surfaceNodeIds, const std::vector<uint64_t>& mainSurfaceNodeIds) const
{
    // mainSurfaceNodeIds is [main surface ids..., main persistent ids...]; both id spaces of every
    // main window are removed so only sub window surfaces (and their leash ids) stay as content.
    std::unordered_set<uint64_t> mainIds(mainSurfaceNodeIds.begin(), mainSurfaceNodeIds.end());
    std::vector<uint64_t> subSurfaceNodeIds;
    subSurfaceNodeIds.reserve(surfaceNodeIds.size());
    for (uint64_t id : surfaceNodeIds) {
        if (mainIds.find(id) == mainIds.end()) {
            subSurfaceNodeIds.push_back(id);
        }
    }
    return subSurfaceNodeIds;
}

DMError ScreenSessionManager::ResolveWindowMirrorRecordScreenId(ScreenId mainId, size_t windowCount,
    uint64_t& recordScreenId)
{
    // Single-window record does not need a physical screen id; multi-window record uses the
    // render service id of the physical screen the windows belong to (cross-screen scenario).
    recordScreenId = SCREEN_ID_INVALID;
    if (windowCount <= 1) {
        return DMError::DM_OK;
    }
    ScreenId rsMainId = SCREEN_ID_INVALID;
    if (!ConvertScreenIdToRsScreenId(mainId, rsMainId)) {
        TLOGNFE(WmsLogTag::DMS, "No corresponding rsId for mainId: %{public}" PRIu64, mainId);
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    recordScreenId = static_cast<uint64_t>(rsMainId);
    return DMError::DM_OK;
}

void ScreenSessionManager::ApplyWindowRecordConfigToScreens(
    const std::vector<sptr<ScreenSession>>& screenSessions, const RSWindowRecordConfig& recordConfig)
{
    for (const auto& screenSession : screenSessions) {
        screenSession->SetWindowRecordConfig(recordConfig);
        auto displayNode = screenSession->GetDisplayNode();
        if (displayNode == nullptr) {
            RSDisplayNodeConfig config;
            config.screenId = screenSession->GetRSScreenId();
            config.displayMode = DisplayMode::MIRROR;
            screenSession->CreateDisplayNode(config);
            displayNode = screenSession->GetDisplayNode();
        }
        if (displayNode == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "displayNode is null, screenId: %{public}" PRIu64,
                screenSession->GetScreenId());
            continue;
        }
        // The recording display must carry the screen's security attribute, otherwise secure
        // layers are not handled per spec.
        screenSession->SetDisplayNodeSecurity();
        displayNode->SetWindowRecordConfig(recordConfig);
        RSTransactionAdapter::FlushImplicitTransaction(displayNode);
    }
}

void ScreenSessionManager::RemoveWindowFromOldSessionLocked(int32_t persistentId)
{
    auto idIter = windowMirrorPersistentIdToSessionMap_.find(persistentId);
    if (idIter == windowMirrorPersistentIdToSessionMap_.end()) {
        return;
    }
    auto sessionIter = windowMirrorSessionMap_.find(idIter->second);
    if (sessionIter == windowMirrorSessionMap_.end()) {
        return;
    }
    auto& orderedIds = sessionIter->second.orderedPersistentIds_;
    orderedIds.erase(std::remove(orderedIds.begin(), orderedIds.end(), persistentId), orderedIds.end());
    if (orderedIds.empty()) {
        windowMirrorSessionMap_.erase(sessionIter);
    }
}

void ScreenSessionManager::AddWindowMirrorSession(const std::vector<ScreenId>& screenIds,
    const std::vector<uint64_t>& windowIds, std::vector<int32_t>& newPersistentIds)
{
    std::lock_guard<std::mutex> lock(windowMirrorMutex_);
    if (windowMirrorListener_ == nullptr) {
        windowMirrorListener_ = sptr<WindowMirrorListener>::MakeSptr(*this);
    }
    WindowMirrorSessionInfo session;
    session.screenIds_ = screenIds;
    session.orderedPersistentIds_.reserve(windowIds.size());
    for (uint64_t windowId : windowIds) {
        int32_t persistentId = static_cast<int32_t>(windowId);
        if (windowMirrorPersistentIdToSessionMap_.find(persistentId) !=
            windowMirrorPersistentIdToSessionMap_.end()) {
            // The window is already recorded: move it out of its old session.
            RemoveWindowFromOldSessionLocked(persistentId);
        } else {
            // WMS already has the listener for this window; registering twice would deliver
            // duplicate events.
            newPersistentIds.push_back(persistentId);
        }
        session.orderedPersistentIds_.push_back(persistentId);
    }
    int32_t sessionId = nextWindowMirrorSessionId_++;
    for (int32_t persistentId : session.orderedPersistentIds_) {
        windowMirrorPersistentIdToSessionMap_[persistentId] = sessionId;
    }
    windowMirrorSessionMap_[sessionId] = std::move(session);
}

void ScreenSessionManager::ReplaceWindowMirrorSessions(const std::vector<ScreenId>& screenIds,
    const std::vector<uint64_t>& windowIds)
{
    {
        std::lock_guard<std::mutex> lock(windowMirrorMutex_);
        // A window mirror session owns the full window set of its screens. Drop every session that
        // targets any of the given screens so windows removed from the new set are not left behind
        // and cannot write a stale window list back through surface change events.
        for (auto iter = windowMirrorSessionMap_.begin(); iter != windowMirrorSessionMap_.end();) {
            bool hit = false;
            for (ScreenId sessionScreenId : iter->second.screenIds_) {
                if (std::find(screenIds.begin(), screenIds.end(), sessionScreenId) != screenIds.end()) {
                    hit = true;
                    break;
                }
            }
            if (!hit) {
                ++iter;
                continue;
            }
            for (int32_t persistentId : iter->second.orderedPersistentIds_) {
                windowMirrorPersistentIdToSessionMap_.erase(persistentId);
            }
            iter = windowMirrorSessionMap_.erase(iter);
        }
    }
    std::vector<int32_t> newPersistentIds;
    AddWindowMirrorSession(screenIds, windowIds, newPersistentIds);
}

DMError ScreenSessionManager::MakeWindowMirror(ScreenId mainId, const std::vector<ScreenId>& screenIds,
    const WindowMirrorOption& option)
{
    DMError ret = CheckWindowMirrorParams(screenIds, option);
    if (ret != DMError::DM_OK) {
        return ret;
    }
    LogWindowMirrorStart(mainId, screenIds, option);
    std::vector<sptr<ScreenSession>> screenSessions;
    ret = GetWindowMirrorScreenSessions(screenIds, screenSessions);
    if (ret != DMError::DM_OK) {
        return ret;
    }
    std::vector<uint64_t> surfaceNodeIds;
    std::vector<uint64_t> mainSurfaceNodeIds;
    ret = ConvertWindowIdsToSurfaceNodeIds(option.windowIds_, surfaceNodeIds, mainSurfaceNodeIds);
    if (ret != DMError::DM_OK) {
        return ret;
    }
    uint64_t recordScreenId = SCREEN_ID_INVALID;
    ret = ResolveWindowMirrorRecordScreenId(mainId, option.windowIds_.size(), recordScreenId);
    if (ret != DMError::DM_OK) {
        return ret;
    }
    RSWindowRecordConfig recordConfig;
    recordConfig.renderFit = option.renderFit_;
    // Main windows define the recording region, sub windows are the recording content.
    recordConfig.surfaceNodeIds = mainSurfaceNodeIds;
    recordConfig.nonBboxSurfaceNodeIds = FilterSubWindowSurfaceNodeIds(surfaceNodeIds, mainSurfaceNodeIds);
    // only multi windows: recordConfig.screenId = recordScreenId;
    ApplyWindowRecordConfigToScreens(screenSessions, recordConfig);

    // Register the DMS-side surface listener against WMS for each main window so that
    // later sub-window create/destroy refreshes the record config (full-list rebuild).
    std::vector<int32_t> newPersistentIds;
    AddWindowMirrorSession(screenIds, option.windowIds_, newPersistentIds);
    if (!newPersistentIds.empty()) {
        DMError regRet = RegisterWindowMirrorListenerLocked();
        if (regRet != DMError::DM_OK) {
            TLOGNFW(WmsLogTag::DMS, "register listener failed, new windows: %{public}zu, ret: %{public}d",
                newPersistentIds.size(), static_cast<int32_t>(regRet));
        }
    }
    TLOGNFI(WmsLogTag::DMS, "MakeWindowMirror ok, mainId: %{public}" PRIu64 ", screens: %{public}zu, "
        "windows: %{public}zu, surfaces: %{public}zu, renderFit: %{public}d", mainId, screenIds.size(),
        option.windowIds_.size(), surfaceNodeIds.size(), static_cast<int32_t>(option.renderFit_));
    return DMError::DM_OK;
}

DMError ScreenSessionManager::UpdateWindowMirror(ScreenId mainId, const std::vector<ScreenId>& screenIds,
    const WindowMirrorOption& option)
{
    DMError ret = CheckWindowMirrorParams(screenIds, option);
    if (ret != DMError::DM_OK) {
        return ret;
    }
    TLOGNFI(WmsLogTag::DMS, "UpdateWindowMirror start, mainId: %{public}" PRIu64 ", screens:[%{public}s], "
        "windowIds:[%{public}s], renderFit: %{public}d", mainId, JoinIds(screenIds).c_str(),
        JoinIds(option.windowIds_).c_str(), static_cast<int32_t>(option.renderFit_));
    std::vector<sptr<ScreenSession>> screenSessions;
    ret = GetWindowMirrorScreenSessions(screenIds, screenSessions);
    if (ret != DMError::DM_OK) {
        return ret;
    }
    std::vector<uint64_t> surfaceNodeIds;
    std::vector<uint64_t> mainSurfaceNodeIds;
    ret = ConvertWindowIdsToSurfaceNodeIds(option.windowIds_, surfaceNodeIds, mainSurfaceNodeIds);
    if (ret != DMError::DM_OK) {
        return ret;
    }
    RSWindowRecordConfig recordConfig;
    recordConfig.renderFit = option.renderFit_;
    recordConfig.surfaceNodeIds = mainSurfaceNodeIds;
    recordConfig.nonBboxSurfaceNodeIds = FilterSubWindowSurfaceNodeIds(surfaceNodeIds, mainSurfaceNodeIds);
    ApplyWindowRecordConfigToScreens(screenSessions, recordConfig);

    // Replace the sessions bound to these screens so added/removed windows are reflected in the
    // session bookkeeping as well, then refresh the shared listener with the full window union.
    ReplaceWindowMirrorSessions(screenIds, option.windowIds_);
    DMError regRet = RegisterWindowMirrorListenerLocked();
    if (regRet != DMError::DM_OK) {
        TLOGNFW(WmsLogTag::DMS, "update register listener failed, windows: %{public}zu, ret: %{public}d",
            option.windowIds_.size(), static_cast<int32_t>(regRet));
    }
    TLOGNFI(WmsLogTag::DMS, "UpdateWindowMirror ok, mainId: %{public}" PRIu64 ", screens: %{public}zu, "
        "windows: %{public}zu, surfaces: %{public}zu", mainId, screenIds.size(), option.windowIds_.size(),
        surfaceNodeIds.size());
    return DMError::DM_OK;
}

DMError ScreenSessionManager::StopWindowMirror(const std::vector<ScreenId>& mirrorScreenIds)
{
    if (!SessionPermission::IsSystemCalling() && !SessionPermission::IsStartByHdcd()) {
        TLOGNFE(WmsLogTag::DMS, "permission denied!");
        return DMError::DM_ERROR_NOT_SYSTEM_APP;
    }
    if (mirrorScreenIds.empty()) {
        TLOGNFE(WmsLogTag::DMS, "empty mirrorScreenIds");
        return DMError::DM_ERROR_INVALID_PARAM;
    }
    ClearWindowMirrorScreenConfig(mirrorScreenIds);
    sptr<ISessionSurfaceListener> listener;
    bool hasRemainingSession = false;
    RemoveWindowMirrorSessions(mirrorScreenIds, listener, hasRemainingSession);
    RefreshWindowMirrorListener(listener, hasRemainingSession);
    LogWindowMirrorState(__func__);
    TLOGNFI(WmsLogTag::DMS, "StopWindowMirror ok, screens: %{public}zu", mirrorScreenIds.size());
    return DMError::DM_OK;
}

void ScreenSessionManager::ClearWindowMirrorScreenConfig(const std::vector<ScreenId>& mirrorScreenIds)
{
    for (ScreenId screenId : mirrorScreenIds) {
        sptr<ScreenSession> screenSession = GetScreenSession(screenId);
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "No such screen: %{public}" PRIu64, screenId);
            continue;
        }
        if (!screenSession->HasWindowRecordConfig()) {
            TLOGNFI(WmsLogTag::DMS, "no active window mirror, screenId: %{public}" PRIu64, screenId);
            continue;
        }
        screenSession->ClearWindowRecordConfig();
        auto displayNode = screenSession->GetDisplayNode();
        if (displayNode == nullptr) {
            continue;
        }
        Rosen::RSWindowRecordConfig emptyConfig;
        displayNode->SetWindowRecordConfig(emptyConfig);
        RSTransactionAdapter::FlushImplicitTransaction(displayNode);
    }
}

void ScreenSessionManager::RemoveWindowMirrorSessions(const std::vector<ScreenId>& mirrorScreenIds,
    sptr<ISessionSurfaceListener>& listener, bool& hasRemainingSession)
{
    std::lock_guard<std::mutex> lock(windowMirrorMutex_);
    bool windowRemoved = false;
    for (auto iter = windowMirrorSessionMap_.begin(); iter != windowMirrorSessionMap_.end();) {
        auto& sessionScreenIds = iter->second.screenIds_;
        sessionScreenIds.erase(std::remove_if(sessionScreenIds.begin(), sessionScreenIds.end(),
            [&mirrorScreenIds](ScreenId id) {
                return std::find(mirrorScreenIds.begin(), mirrorScreenIds.end(), id) !=
                    mirrorScreenIds.end();
            }), sessionScreenIds.end());
        if (!sessionScreenIds.empty()) {
            ++iter;
            continue;
        }
        for (int32_t persistentId : iter->second.orderedPersistentIds_) {
            windowMirrorPersistentIdToSessionMap_.erase(persistentId);
        }
        windowRemoved = true;
        iter = windowMirrorSessionMap_.erase(iter);
    }
    if (!windowRemoved || windowMirrorListener_ == nullptr) {
        return;
    }
    listener = windowMirrorListener_;
    if (windowMirrorSessionMap_.empty()) {
        // No session left, release the shared listener.
        windowMirrorListener_ = nullptr;
    } else {
        // The shared listener is registered on window (persistentId) granularity, and the
        // unregister below removes it from every window in WMS. Other sessions still need
        // window events, so re-register with their full window set afterwards.
        hasRemainingSession = true;
    }
}

void ScreenSessionManager::RefreshWindowMirrorListener(const sptr<ISessionSurfaceListener>& listener,
    bool hasRemainingSession)
{
    if (listener == nullptr) {
        return;
    }
    DMError ret = UnregisterWindowMirrorListener(listener);
    if (ret != DMError::DM_OK) {
        TLOGNFE(WmsLogTag::DMS, "unregister window mirror listener failed, ret: %{public}d",
            static_cast<int32_t>(ret));
        return;
    }
    if (!hasRemainingSession) {
        return;
    }
    ret = RegisterWindowMirrorListenerLocked();
    if (ret != DMError::DM_OK) {
        TLOGNFE(WmsLogTag::DMS, "re-register window mirror listener failed, ret: %{public}d",
            static_cast<int32_t>(ret));
    }
}

DMError ScreenSessionManager::RegisterWindowMirrorListenerLocked()
{
    DmsXcollie dmsXcollie("DMS:RegisterWindowMirrorListener", XCOLLIE_TIMEOUT_10S);
    auto clientProxy = GetClientProxy();
    if (clientProxy == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "clientProxy_ is nullptr");
        return DMError::DM_ERROR_NULLPTR;
    }
    // WMS unregisters the shared listener from ALL windows before registering it for the passed
    // list, so the list must be the full window set of all live sessions.
    std::lock_guard<std::mutex> registerLock(windowMirrorRegisterMutex_);
    sptr<ISessionSurfaceListener> listener;
    std::vector<int32_t> persistentIdList;
    {
        std::lock_guard<std::mutex> lock(windowMirrorMutex_);
        listener = windowMirrorListener_;
        for (auto iter = windowMirrorSessionMap_.begin(); iter != windowMirrorSessionMap_.end();
            ++iter) {
            persistentIdList.insert(persistentIdList.end(),
                iter->second.orderedPersistentIds_.begin(), iter->second.orderedPersistentIds_.end());
        }
    }
    if (listener == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "windowMirrorListener_ is nullptr");
        return DMError::DM_ERROR_NULLPTR;
    }
    if (persistentIdList.empty()) {
        TLOGNFW(WmsLogTag::DMS, "no window mirror window to register");
        return DMError::DM_OK;
    }
    TLOGNFI(WmsLogTag::DMS, "register window mirror listener, listener: %{public}" PRIu64
        ", windows:[%{public}s]", static_cast<uint64_t>(reinterpret_cast<uintptr_t>(listener.GetRefPtr())),
        JoinIds(persistentIdList).c_str());
    WSError ret = clientProxy->OnRegisterSessionSurfaceListenerChanged(listener, persistentIdList);
    if (ret != WSError::WS_OK) {
        TLOGNFE(WmsLogTag::DMS, "register listener failed, ret: %{public}d, windows: %{public}zu",
            static_cast<int32_t>(ret), persistentIdList.size());
        LogWindowMirrorState(__func__);
        return DMError::DM_ERROR_DEVICE_NOT_SUPPORT;
    }
    LogWindowMirrorState(__func__);
    return DMError::DM_OK;
}

DMError ScreenSessionManager::UnregisterWindowMirrorListener(const sptr<ISessionSurfaceListener>& listener)
{
    if (listener == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "listener is nullptr");
        return DMError::DM_ERROR_NULLPTR;
    }
    DmsXcollie dmsXcollie("DMS:UnregisterWindowMirrorListener", XCOLLIE_TIMEOUT_10S);
    auto clientProxy = GetClientProxy();
    if (clientProxy == nullptr) {
        TLOGNFE(WmsLogTag::DMS, "clientProxy_ is nullptr");
        return DMError::DM_ERROR_NULLPTR;
    }
    TLOGNFI(WmsLogTag::DMS, "unregister window mirror listener, listener: %{public}" PRIu64,
        static_cast<uint64_t>(reinterpret_cast<uintptr_t>(listener.GetRefPtr())));
    WSError ret = clientProxy->OnUnregisterSessionSurfaceListenerChanged(listener);
    if (ret != WSError::WS_OK) {
        TLOGNFE(WmsLogTag::DMS, "unregister listener failed, ret: %{public}d", static_cast<int32_t>(ret));
        LogWindowMirrorState(__func__);
        return DMError::DM_ERROR_DEVICE_NOT_SUPPORT;
    }
    LogWindowMirrorState(__func__);
    return DMError::DM_OK;
}

void ScreenSessionManager::LogWindowMirrorState(const char* where)
{
    std::lock_guard<std::mutex> lock(windowMirrorMutex_);
    std::ostringstream sessionsLog;
    for (auto iter = windowMirrorSessionMap_.begin(); iter != windowMirrorSessionMap_.end(); ++iter) {
        sessionsLog << "{session:" << iter->first << " screens:[";
        for (ScreenId screenId : iter->second.screenIds_) {
            sessionsLog << screenId << " ";
        }
        sessionsLog << "] windows:[";
        for (int32_t persistentId : iter->second.orderedPersistentIds_) {
            sessionsLog << persistentId << " ";
        }
        sessionsLog << "]} ";
    }
    std::ostringstream idToSessionLog;
    for (auto iter = windowMirrorPersistentIdToSessionMap_.begin();
        iter != windowMirrorPersistentIdToSessionMap_.end(); ++iter) {
        idToSessionLog << iter->first << "->" << iter->second << " ";
    }
    TLOGNFI(WmsLogTag::DMS, "%{public}s, listener: %{public}" PRIu64 ", sessionMapSize: %{public}zu"
        ", sessions:[%{public}s], persistentIdToSession:[%{public}s]", where,
        static_cast<uint64_t>(reinterpret_cast<uintptr_t>(windowMirrorListener_.GetRefPtr())),
        windowMirrorSessionMap_.size(), sessionsLog.str().c_str(), idToSessionLog.str().c_str());
}

void ScreenSessionManager::OnWindowMirrorSurfaceChanged(int32_t targetPersistentId,
    const std::vector<uint64_t>& surfaceNodeIds)
{
    std::vector<ScreenId> screenIds;
    std::vector<uint64_t> recordWindowIds;
    bool sessionEmpty = false;
    if (!PrepareWindowMirrorUpdate(targetPersistentId, surfaceNodeIds, screenIds, recordWindowIds, sessionEmpty)) {
        return;
    }
    if (sessionEmpty) {
        ClearWindowMirrorConfig(screenIds);
        return;
    }
    LogWindowMirrorSurfaceChanged(targetPersistentId, surfaceNodeIds);
    UpdateWindowMirrorConfig(screenIds, recordWindowIds, targetPersistentId);
}

bool ScreenSessionManager::PrepareWindowMirrorUpdate(int32_t targetPersistentId,
    const std::vector<uint64_t>& surfaceNodeIds, std::vector<ScreenId>& screenIds,
    std::vector<uint64_t>& recordWindowIds, bool& sessionEmpty)
{
    std::lock_guard<std::mutex> lock(windowMirrorMutex_);
    auto idIter = windowMirrorPersistentIdToSessionMap_.find(targetPersistentId);
    if (idIter == windowMirrorPersistentIdToSessionMap_.end()) {
        TLOGNFW(WmsLogTag::DMS, "no window mirror for persistentId: %{public}d", targetPersistentId);
        return false;
    }
    auto sessionIter = windowMirrorSessionMap_.find(idIter->second);
    if (sessionIter == windowMirrorSessionMap_.end()) {
        TLOGNFW(WmsLogTag::DMS, "no window mirror session for persistentId: %{public}d", targetPersistentId);
        return false;
    }
    screenIds = sessionIter->second.screenIds_;
    auto& orderedIds = sessionIter->second.orderedPersistentIds_;
    if (surfaceNodeIds.empty()) {
        // An empty list means the window has no surface anymore (e.g. it is being destroyed).
        // Drop it from the session and notify RS with the remaining windows, or clear the
        // record session when no window is left.
        TLOGNFI(WmsLogTag::DMS, "empty surfaceNodeIds, drop window, persistentId: %{public}d", targetPersistentId);
        windowMirrorPersistentIdToSessionMap_.erase(idIter);
        orderedIds.erase(std::remove(orderedIds.begin(), orderedIds.end(), targetPersistentId),
            orderedIds.end());
        if (orderedIds.empty()) {
            sessionEmpty = true;
            windowMirrorSessionMap_.erase(sessionIter);
            return true;
        }
    }
    if (orderedIds.size() > MAX_WINDOW_MIRROR_WINDOW_NUM) {
        TLOGNFW(WmsLogTag::DMS, "invalid session window size: %{public}zu", orderedIds.size());
        return false;
    }
    for (int32_t persistentId : orderedIds) {
        recordWindowIds.push_back(static_cast<uint64_t>(persistentId));
    }
    return true;
}

void ScreenSessionManager::LogWindowMirrorSurfaceChanged(int32_t targetPersistentId,
    const std::vector<uint64_t>& surfaceNodeIds)
{
    std::ostringstream surfaceIdsLog;
    for (uint64_t id : surfaceNodeIds) {
        surfaceIdsLog << id << " ";
    }
    TLOGNFI(WmsLogTag::DMS, "OnWindowMirrorSurfaceChanged received, persistentId: %{public}d, "
        "surfaceNodeIds:[%{public}s]", targetPersistentId, surfaceIdsLog.str().c_str());
}

void ScreenSessionManager::UpdateWindowMirrorConfig(const std::vector<ScreenId>& screenIds,
    const std::vector<uint64_t>& recordWindowIds, int32_t logPersistentId)
{
    // Re-convert ALL recorded windows via WMS, same as MakeWindowMirror: the converted list only
    // contains live windows, so a destroyed sub window is never delivered to RS as a stale id.
    auto clientProxy = GetClientProxy();
    if (!clientProxy) {
        TLOGNFE(WmsLogTag::DMS, "clientProxy_ is nullptr");
        return;
    }
    std::vector<uint64_t> surfaceNodeIds;
    std::vector<uint64_t> mainSurfaceNodeIds;
    DMError convertRet = ConvertWindowIdsToSurfaceNodeIds(recordWindowIds, surfaceNodeIds,
        mainSurfaceNodeIds);
    if (convertRet != DMError::DM_OK) {
        TLOGNFW(WmsLogTag::DMS, "no valid surfaceNodeIds, clear record config, persistentId: %{public}d",
            logPersistentId);
        HandleWindowMirrorConvertEmpty(screenIds, recordWindowIds);
        return;
    }
    if (surfaceNodeIds.size() > MAX_WINDOW_MIRROR_WINDOW_NUM) {
        TLOGNFW(WmsLogTag::DMS, "invalid surfaceNodeIds size: %{public}zu", surfaceNodeIds.size());
        return;
    }
    std::vector<uint64_t> subSurfaceNodeIds = FilterSubWindowSurfaceNodeIds(surfaceNodeIds,
        mainSurfaceNodeIds);
    LogWindowMirrorConfigUpdate(screenIds, subSurfaceNodeIds, mainSurfaceNodeIds, logPersistentId);
    ApplyWindowMirrorSurfaceNodeIds(screenIds, subSurfaceNodeIds, mainSurfaceNodeIds, logPersistentId);
}

void ScreenSessionManager::HandleWindowMirrorConvertEmpty(const std::vector<ScreenId>& screenIds,
    const std::vector<uint64_t>& recordWindowIds)
{
    ClearWindowMirrorConfig(screenIds);
    std::lock_guard<std::mutex> lock(windowMirrorMutex_);
    for (uint64_t windowId : recordWindowIds) {
        int32_t persistentId = static_cast<int32_t>(windowId);
        auto idIter = windowMirrorPersistentIdToSessionMap_.find(persistentId);
        if (idIter == windowMirrorPersistentIdToSessionMap_.end()) {
            continue;
        }
        auto sessionIter = windowMirrorSessionMap_.find(idIter->second);
        windowMirrorPersistentIdToSessionMap_.erase(idIter);
        if (sessionIter == windowMirrorSessionMap_.end()) {
            continue;
        }
        auto& orderedIds = sessionIter->second.orderedPersistentIds_;
        orderedIds.erase(std::remove(orderedIds.begin(), orderedIds.end(), persistentId), orderedIds.end());
        if (orderedIds.empty()) {
            windowMirrorSessionMap_.erase(sessionIter);
        }
    }
}

void ScreenSessionManager::LogWindowMirrorConfigUpdate(const std::vector<ScreenId>& screenIds,
    const std::vector<uint64_t>& subSurfaceNodeIds, const std::vector<uint64_t>& mainSurfaceNodeIds,
    int32_t logPersistentId)
{
    std::ostringstream screenIdsLog;
    for (ScreenId id : screenIds) {
        screenIdsLog << id << " ";
    }
    std::ostringstream subIdsLog;
    for (uint64_t id : subSurfaceNodeIds) {
        subIdsLog << id << " ";
    }
    std::ostringstream mainIdsLog;
    for (uint64_t id : mainSurfaceNodeIds) {
        mainIdsLog << id << " ";
    }
    TLOGNFI(WmsLogTag::DMS, "update window mirror config, persistentId: %{public}d, "
        "screens:[%{public}s], nonBboxSurfaceNodeIds(sub):[%{public}s], surfaceNodeIds(bbox main):[%{public}s]",
        logPersistentId, screenIdsLog.str().c_str(), subIdsLog.str().c_str(), mainIdsLog.str().c_str());
}

void ScreenSessionManager::ApplyWindowMirrorSurfaceNodeIds(const std::vector<ScreenId>& screenIds,
    const std::vector<uint64_t>& subSurfaceNodeIds, const std::vector<uint64_t>& mainSurfaceNodeIds,
    int32_t logPersistentId)
{
    for (ScreenId screenId : screenIds) {
        sptr<ScreenSession> screenSession = GetScreenSession(screenId);
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "No such screen: %{public}" PRIu64, screenId);
            continue;
        }
        Rosen::RSWindowRecordConfig recordConfig = screenSession->GetWindowRecordConfig();
        if (recordConfig.surfaceNodeIds.empty() && recordConfig.nonBboxSurfaceNodeIds.empty()) {
            TLOGNFI(WmsLogTag::DMS, "record config already cleared, skip update");
            continue;
        }
        recordConfig.surfaceNodeIds = mainSurfaceNodeIds;
        recordConfig.nonBboxSurfaceNodeIds = subSurfaceNodeIds;
        screenSession->SetWindowRecordConfig(recordConfig);

        auto displayNode = screenSession->GetDisplayNode();
        if (displayNode == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "displayNode is null, screenId: %{public}" PRIu64, screenId);
            continue;
        }
        displayNode->SetWindowRecordConfig(recordConfig);
        RSTransactionAdapter::FlushImplicitTransaction(displayNode);
    }
    TLOGNFI(WmsLogTag::DMS, "window mirror config updated, persistentId: %{public}d, "
        "screens: %{public}zu, sub ids: %{public}zu, main ids: %{public}zu", logPersistentId,
        screenIds.size(), subSurfaceNodeIds.size(), mainSurfaceNodeIds.size());
}

void ScreenSessionManager::ClearWindowMirrorConfig(const std::vector<ScreenId>& screenIds)
{
    for (ScreenId screenId : screenIds) {
        sptr<ScreenSession> screenSession = GetScreenSession(screenId);
        if (screenSession == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "No such screen: %{public}" PRIu64, screenId);
            continue;
        }
        Rosen::RSWindowRecordConfig recordConfig = screenSession->GetWindowRecordConfig();
        if (recordConfig.surfaceNodeIds.empty() && recordConfig.nonBboxSurfaceNodeIds.empty()) {
            continue;
        }
        recordConfig.surfaceNodeIds.clear();
        recordConfig.nonBboxSurfaceNodeIds.clear();
        screenSession->SetWindowRecordConfig(recordConfig);

        auto displayNode = screenSession->GetDisplayNode();
        if (displayNode == nullptr) {
            TLOGNFE(WmsLogTag::DMS, "displayNode is null, screenId: %{public}" PRIu64, screenId);
            continue;
        }
        displayNode->SetWindowRecordConfig(recordConfig);
        RSTransactionAdapter::FlushImplicitTransaction(displayNode);
    }
    TLOGNFI(WmsLogTag::DMS, "window mirror config cleared, screens: %{public}zu", screenIds.size());
}
// LCOV_EXCL_STOP

bool ScreenSessionManager::GetSecondaryDisplayAvailable(int32_t pid)
{
    if (!isSupportSecondaryDisplay_) {
        return false;
    }

    bool ret = false;
    {
        std::lock_guard<std::mutex> lock(secondaryDisplayStateMutex_);
        ret = (pid == candidatePid_) && isScreenOn_.load() && isFoldAngleSupported_.load();
        TLOGD(WmsLogTag::DMS, "pid: %{public}d, candidatePid_: %{public}d, isScreenOn_: %{public}d"
            ", foldAngleSupport: %{public}d", pid, candidatePid_, isScreenOn_.load(), isFoldAngleSupported_.load());
    }
    return ret;
}

bool ScreenSessionManager::GetSecondaryDisplayAvailable()
{
    return GetSecondaryDisplayAvailable(static_cast<int32_t>(IPCSkeleton::GetCallingPid()));
}

DMError ScreenSessionManager::StartSecondaryDisplay()
{
    TLOGI(WmsLogTag::DMS, "[StartSecondaryDisplay] called");
    return DMError::DM_OK;
}

DMError ScreenSessionManager::StopSecondaryDisplay()
{
    TLOGI(WmsLogTag::DMS, "[StopSecondaryDisplay] called");
    return DMError::DM_OK;
}
} // namespace OHOS::Rosen
