/*
 * Copyright (c) 2021-2022 Huawei Device Co., Ltd.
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

#include "js_err_utils.h"
#include "js_window_manager.h"
#include <ability.h>
#include <cinttypes>
#include <hitrace_meter.h>
#include <new>
#include <transaction/rs_interfaces.h>
#include "ability_context.h"
#include "common/include/session_permission.h"
#include "display_manager.h"
#include "dm_common.h"
#include "wm_common.h"
#include "js_ui_effect_controller.h"
#include "js_window.h"
#include "js_window_utils.h"
#include "window_helper.h"
#include "window_manager_hilog.h"
#include "window_option.h"
#include "pixel_map_napi.h"
#include "permission.h"
#include "scene_board_judgement.h"
#include "singleton_container.h"
#include "sys_cap_util.h"
#include "get_snapshot_callback.h"
#include "window_histogram_management.h"
#include "window_focus_error_msg_helper.h"

namespace OHOS {
namespace Rosen {
using namespace AbilityRuntime;
namespace {
constexpr HiviewDFX::HiLogLabel LABEL = {LOG_CORE, HILOG_DOMAIN_WINDOW, "JsWindowManager"};
const std::string PIP_WINDOW = "pip_window";

inline std::string ConcatErrorMsg(const char* apiName, const std::string& errMsg)
{
    return errMsg.empty() ? (std::string(apiName) + " failed")
                          : (std::string(apiName) + " failed: " + errMsg);
}
constexpr size_t INDEX_ZERO = 0;
constexpr size_t INDEX_ONE = 1;
constexpr size_t INDEX_TWO = 2;
constexpr size_t INDEX_THREE = 3;
constexpr size_t ARGC_ONE = 1;
constexpr size_t ARGC_TWO = 2;
constexpr size_t ARGC_THREE = 3;
constexpr size_t ARGC_FOUR = 4;
constexpr int32_t INVALID_COORDINATE = -1;
constexpr uint32_t API_VERSION_18 = 18;
constexpr int32_t HISTOGRAM_BOOLEAN_COUNTS = 1;
}

JsWindowManager::JsWindowManager() : registerManager_(std::make_unique<JsWindowRegisterManager>())
{
    const char* const where = __func__;
    GetJSWindowObjFunc func = [where](const std::string& windowName) {
        void* jsWindowNapiValue = nullptr;
        std::shared_ptr<NativeReference> jsWindowObj = FindJsWindowObject(windowName);
        if (jsWindowObj != nullptr) {
            TLOGNI(WmsLogTag::WMS_LIFE, "%{public}s find window, window name: %{public}s", where, windowName.c_str());
            jsWindowNapiValue = jsWindowObj->GetNapiValue();
        }
        return jsWindowNapiValue;
    };
    SingletonContainer::Get<WindowManager>().RegisterGetJSWindowCallback(std::move(func));
}

JsWindowManager::~JsWindowManager()
{
}

void JsWindowManager::Finalizer(napi_env env, void* data, void* hint)
{
    TLOGD(WmsLogTag::DEFAULT, "Finalizer");
    std::unique_ptr<JsWindowManager>(static_cast<JsWindowManager*>(data));
}

napi_value JsWindowManager::Create(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnCreate(env, info) : nullptr;
}

napi_value JsWindowManager::CreateWindow(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LIFE, "[NAPI]");
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnCreateWindow(env, info) : nullptr;
}

napi_value JsWindowManager::FindWindow(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnFindWindow(env, info) : nullptr;
}

napi_value JsWindowManager::FindWindowSync(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnFindWindowSync(env, info) : nullptr;
}

napi_value JsWindowManager::MinimizeAll(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnMinimizeAll(env, info) : nullptr;
}

napi_value JsWindowManager::MinimizeAllWithExclusion(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnMinimizeAllWithExclusion(env, info) : nullptr;
}

napi_value JsWindowManager::ToggleShownStateForAllAppWindows(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnToggleShownStateForAllAppWindows(env, info) : nullptr;
}

napi_value JsWindowManager::RegisterWindowManagerCallback(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnRegisterWindowManagerCallback(env, info) : nullptr;
}

napi_value JsWindowManager::UnregisterWindowMangerCallback(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnUnregisterWindowManagerCallback(env, info) : nullptr;
}

napi_value JsWindowManager::RegisterApplicationFocusStateChangeCallback(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnRegisterApplicationFocusStateChangeCallback(env, info) : nullptr;
}

napi_value JsWindowManager::UnregisterApplicationFocusStateChangeCallback(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnUnregisterApplicationFocusStateChangeCallback(env, info) : nullptr;
}

napi_value JsWindowManager::GetTopWindow(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnGetTopWindow(env, info) : nullptr;
}

/** @note @window.hierarchy */
napi_value JsWindowManager::GetLastWindow(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnGetLastWindow(env, info) : nullptr;
}

napi_value JsWindowManager::GetSnapshot(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnGetSnapshot(env, info) : nullptr;
}

/** @note @window.layout */
napi_value JsWindowManager::SetWindowLayoutMode(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnSetWindowLayoutMode(env, info) : nullptr;
}

napi_value JsWindowManager::SetGestureNavigationEnabled(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnSetGestureNavigationEnabled(env, info) : nullptr;
}

napi_value JsWindowManager::SetWaterMarkImage(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnSetWaterMarkImage(env, info) : nullptr;
}

napi_value JsWindowManager::SetWatermarkImageForApp(napi_env env, napi_callback_info info)
{
    TLOGI(WmsLogTag::WMS_ATTRIBUTE, "[NAPI]");
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnSetWatermarkImageForApp(env, info) : nullptr;
}

napi_value JsWindowManager::ShiftAppWindowFocus(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnShiftAppWindowFocus(env, info) : nullptr;
}

napi_value JsWindowManager::SetStartWindowBackgroundColor(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnSetStartWindowBackgroundColor(env, info) : nullptr;
}

napi_value JsWindowManager::GetAllWindowLayoutInfo(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnGetAllWindowLayoutInfo(env, info) : nullptr;
}

napi_value JsWindowManager::GetAllMainWindowInfo(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnGetAllMainWindowInfo(env, info) : nullptr;
}
 
napi_value JsWindowManager::GetMainWindowSnapshot(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnGetMainWindowSnapshot(env, info) : nullptr;
}

napi_value JsWindowManager::GetGlobalWindowMode(napi_env env, napi_callback_info info)
{
    TLOGI(WmsLogTag::WMS_ATTRIBUTE, "[NAPI]");
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnGetGlobalWindowMode(env, info) : nullptr;
}

napi_value JsWindowManager::GetTopNavDestinationName(napi_env env, napi_callback_info info)
{
    TLOGI(WmsLogTag::WMS_ATTRIBUTE, "[NAPI]");
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnGetTopNavDestinationName(env, info) : nullptr;
}

napi_value JsWindowManager::GetVisibleWindowInfo(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnGetVisibleWindowInfo(env, info) : nullptr;
}

napi_value JsWindowManager::GetWindowsByCoordinate(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnGetWindowsByCoordinate(env, info) : nullptr;
}

napi_value JsWindowManager::ShiftAppWindowPointerEvent(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnShiftAppWindowPointerEvent(env, info) : nullptr;
}

napi_value JsWindowManager::ShiftAppWindowTouchEvent(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnShiftAppWindowTouchEvent(env, info) : nullptr;
}

napi_value JsWindowManager::NotifyScreenshotEvent(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnNotifyScreenshotEvent(env, info) : nullptr;
}

napi_value JsWindowManager::CreateUIEffectController(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnCreateUIEffectController(env, info) : nullptr;
}

/** @note @window.hierarchy */
napi_value JsWindowManager::SetSpecificSystemWindowZIndex(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnSetSpecificSystemWindowZIndex(env, info) : nullptr;
}

/** @note @window.life */
napi_value JsWindowManager::MoveMainWindowToTargetDisplay(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnMoveMainWindowToTargetDisplay(env, info) : nullptr;
}

static void GetNativeContext(napi_env env, napi_value nativeContext, void*& contextPtr, WMError& errCode)
{
    AppExecFwk::Ability* ability = nullptr;
    bool isOldApi = GetAPI7Ability(env, ability);
    WLOGFD("FA mode:%{public}u", isOldApi);
    if (isOldApi) {
        return;
    }
    if (nativeContext != nullptr) {
        napi_unwrap(env, nativeContext, &contextPtr);
    }
}

static uint32_t GetParentId(napi_env env)
{
    AppExecFwk::Ability* ability = nullptr;
    uint32_t parentId = 0;
    bool isOldApi = GetAPI7Ability(env, ability);
    if (isOldApi) {
        if (ability == nullptr) {
            WLOGE("FA mode GetAPI7Ability failed");
            return parentId;
        }
        auto window = ability->GetWindow();
        if (window == nullptr) {
            WLOGE("Get mainWindow failed");
            return parentId;
        }
        parentId = window->GetWindowId();
    }
    return parentId;
}

static bool GetWindowTypeAndParentId(napi_env env, uint32_t& parentId, WindowType& winType,
    napi_value nativeString, napi_value nativeType)
{
    napi_value type = nativeType;
    if (type == nullptr) {
        WLOGFE("Failed to convert parameter to windowType");
        return false;
    }
    uint32_t resultValue = 0;
    napi_get_value_uint32(env, type, &resultValue);
    if (resultValue >= static_cast<uint32_t>(ApiWindowType::TYPE_BASE) &&
        resultValue < static_cast<uint32_t>(ApiWindowType::TYPE_END)) {
        winType = JS_TO_NATIVE_WINDOW_TYPE_MAP.at(static_cast<ApiWindowType>(resultValue));
    } else {
        WLOGFE("Type %{public}u is not supported", resultValue);
        return false;
    }

    AppExecFwk::Ability* ability = nullptr;
    bool isOldApi = GetAPI7Ability(env, ability);
    if (isOldApi) {
        if (ability == nullptr || !WindowHelper::IsSubWindow(winType)) {
            WLOGE("FA mode GetAPI7Ability failed or type %{public}u is not subWinodw", winType);
            return false;
        }
        auto window = ability->GetWindow();
        if (window == nullptr) {
            WLOGE("Get mainWindow failed");
            return false;
        }
        parentId = window->GetWindowId();
    } else {
        if (!WindowHelper::IsSystemWindow(winType)) {
            WLOGFE("Only SystemWindow support create in stage mode, type is %{public}u", winType);
            return false;
        }
    }
    return true;
}

static void CreateNewSystemWindowTask(void* contextPtr, sptr<WindowOption> windowOption,
    napi_env env, NapiAsyncTask& task)
{
    WLOGFI("[NAPI]");
    if (windowOption == nullptr) {
        task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY,
            "New window option failed"));
        WLOGFE("New window option failed");
        return;
    }
    auto context = static_cast<std::weak_ptr<AbilityRuntime::Context>*>(contextPtr);
    if (contextPtr == nullptr || context == nullptr) {
        task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_CONTEXT_ABNORMALLY,
            "[window][createWindow]msg: Context is nullptr, window name='" + windowOption->GetWindowName() + "'."));
        WLOGFE("Context is nullptr");
        return;
    }
    auto contextConvert = Context::ConvertTo<AbilityRuntime::Context>(context->lock());
    if (contextConvert == nullptr) {
        task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_CONTEXT_ABNORMALLY,
            "[window][createWindow]msg: Convert context is nullptr, window name='" + windowOption->GetWindowName() +
            "'."));
        TLOGE(WmsLogTag::WMS_LIFE, "Convert context is nullptr");
        return;
    }
    if (windowOption->GetWindowType() == WindowType::WINDOW_TYPE_FLOAT ||
        windowOption->GetWindowType() == WindowType::WINDOW_TYPE_FLOAT_CAMERA) {
        auto abilityContext = Context::ConvertTo<AbilityRuntime::AbilityContext>(context->lock());
        if (abilityContext != nullptr) {
            if (!CheckCallingPermission("ohos.permission.SYSTEM_FLOAT_WINDOW")) {
                task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_NO_PERMISSION,
                    "Need ohos.permission.SYSTEM_FLOAT_WINDOW permission, window name='" +
                    windowOption->GetWindowName() + "'."));
                return;
            }
        }
    }
    WMError wmError = WMError::WM_OK;
    std::string errMsg;
    sptr<Window> window = Window::Create(windowOption->GetWindowName(), windowOption, errMsg, context->lock(), wmError);
    WmErrorCode wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(wmError);
    if (window != nullptr && wmErrorCode == WmErrorCode::WM_OK) {
        task.Resolve(env, CreateJsWindowObject(env, window));
    } else {
        WLOGFE("Create window failed");
        std::string msg = "[window][createWindow]msg: " + (errMsg.empty() ? "Create window failed" : errMsg);
        if (!msg.empty() && msg.back() == '.') {
            msg.pop_back();
        }
        msg += ", window name='" + windowOption->GetWindowName() + "'.";
        task.Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode, msg));
    }
}

static void CreateSystemWindowTask(void* contextPtr, std::string windowName, WindowType winType,
    napi_env env, NapiAsyncTask& task)
{
    WLOGFD("[NAPI]");
    auto context = static_cast<std::weak_ptr<AbilityRuntime::Context>*>(contextPtr);
    if (contextPtr == nullptr || context == nullptr) {
        task.Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR, "Context is nullptr"));
        WLOGFE("Context is nullptr");
        return;
    }
    auto contextConvert = Context::ConvertTo<AbilityRuntime::Context>(context->lock());
    if (contextConvert == nullptr) {
        task.Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR, "Convert context is nullptr"));
        TLOGE(WmsLogTag::WMS_LIFE, "Convert Context is nullptr");
        return;
    }
    if (winType == WindowType::WINDOW_TYPE_FLOAT || winType == WindowType::WINDOW_TYPE_FLOAT_CAMERA) {
        auto abilityContext = Context::ConvertTo<AbilityRuntime::AbilityContext>(context->lock());
        if (abilityContext != nullptr) {
            if (!CheckCallingPermission("ohos.permission.SYSTEM_FLOAT_WINDOW")) {
                task.Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_INVALID_PERMISSION,
                    "TYPE_FLOAT CheckCallingPermission failed"));
                return;
            }
        }
    }
    sptr<WindowOption> windowOption = new(std::nothrow) WindowOption();
    if (windowOption == nullptr) {
        task.Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR, "New window option failed"));
        WLOGFE("New window option failed");
        return;
    }
    windowOption->SetWindowType(winType);
    WMError wmError = WMError::WM_OK;
    sptr<Window> window = Window::Create(windowName, windowOption, context->lock(), wmError);
    WmErrorCode wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(wmError);
    if (window != nullptr && wmErrorCode == WmErrorCode::WM_OK) {
        task.Resolve(env, CreateJsWindowObject(env, window));
    } else {
        WLOGFE("Create window failed");
        task.Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode, "Create window failed"));
    }
}

static void CreateNewSubWindowTask(sptr<WindowOption> windowOption, napi_env env, NapiAsyncTask& task)
{
    if (windowOption == nullptr) {
        task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY,
            "New window option failed"));
        WLOGFE("New window option failed");
        return;
    }
    windowOption->SetWindowMode(Rosen::WindowMode::WINDOW_MODE_FLOATING);
    if (windowOption->GetParentId() == INVALID_WINDOW_ID) {
        uint32_t parentId = GetParentId(env);
        if (!parentId) {
            task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][createWindow]msg: parent window missed, target window name='" +
                windowOption->GetWindowName() + "'."));
            WLOGFE("can not find parent window");
            return;
        }
        windowOption->SetParentId(parentId);
    }
    std::string errMsg;
    sptr<Window> window = Window::Create(windowOption->GetWindowName(), windowOption, errMsg);
    if (window != nullptr) {
        task.Resolve(env, CreateJsWindowObject(env, window));
    } else {
        WLOGFE("Create window failed");
        std::string msg = "[window][createWindow]msg: " + (errMsg.empty() ? "Create window failed" : errMsg);
        if (!msg.empty() && msg.back() == '.') {
            msg.pop_back();
        }
        msg += ", window name='" + windowOption->GetWindowName() + "'.";
        task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY, msg));
    }
}

static void CreateSubWindowTask(uint32_t parentWinId, std::string windowName, WindowType winType,
    napi_env env, NapiAsyncTask& task, bool newErrorCode = false)
{
    WLOGFI("parent id=%{public}u", parentWinId);
    sptr<WindowOption> windowOption = new(std::nothrow) WindowOption();
    if (windowOption == nullptr) {
        if (newErrorCode) {
            task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY,
                "New window option failed"));
        } else {
            task.Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR, "New window option failed"));
        }
        WLOGFE("New window option failed");
        return;
    }
    windowOption->SetWindowType(winType);
    windowOption->SetWindowMode(Rosen::WindowMode::WINDOW_MODE_FLOATING);
    windowOption->SetParentId(parentWinId);
    sptr<Window> window = Window::Create(windowName, windowOption);
    if (window != nullptr) {
        task.Resolve(env, CreateJsWindowObject(env, window));
    } else {
        WLOGFE("Create window failed");
        if (newErrorCode) {
            task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "Create window failed"));
        } else {
            task.Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR, "Create window failed"));
        }
    }
}

static bool isConfigOptionWindowTypeValid(napi_env env, WindowOption& option)
{
    WindowType type = option.GetWindowType();
    AppExecFwk::Ability* ability = nullptr;
    bool isOldApi = GetAPI7Ability(env, ability);
    if (isOldApi) {
        if (ability == nullptr || !WindowHelper::IsSubWindow(type)) {
            WLOGE("FA mode GetAPI7Ability failed or convert parameter to invalid winType %{public}u", type);
            return false;
        }
    } else {
        if (!WindowHelper::IsSystemWindow(type)) {
            WLOGFE("Stage mode convert parameter to invalid winType %{public}u", type);
            return false;
        }
    }

    return true;
}

napi_value JsWindowManager::OnCreate(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LIFE, "[NAPI]");
    napi_value nativeString = nullptr, nativeContext = nullptr, nativeType = nullptr, callback = nullptr;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc >= 2 && GetType(env, argv[0]) == napi_string) { // 2: minimum params num
        nativeString = argv[0];
        nativeType = argv[1];
        callback = (argc == 2) ? nullptr : (GetType(env, argv[2]) == napi_function ? argv[2] : nullptr); // 2: index
    } else if (argc >= 3) { // 3: minimum params num
        nativeContext = GetType(env, argv[0]) == napi_object ? argv[0] : nullptr;
        nativeString = argv[1];
        nativeType = argv[2]; // 2: index of type
        callback = (argc == 3) ? nullptr : (GetType(env, argv[3]) == napi_function ? argv[3] : nullptr); // 3: index
    }
    std::string windowName;
    WMError errCode = WMError::WM_OK;
    if (!ConvertFromJsValue(env, nativeString, windowName)) {
        TLOGE(WmsLogTag::WMS_LIFE, "Failed to convert parameter to windowName");
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    uint32_t parentId = INVALID_WINDOW_ID;
    WindowType winType = WindowType::SYSTEM_WINDOW_BASE;
    if (errCode == WMError::WM_OK &&
        !GetWindowTypeAndParentId(env, parentId, winType, nativeString, nativeType)) {
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    void* contextPtr = nullptr;
    GetNativeContext(env, nativeContext, contextPtr, errCode);

    TLOGD(WmsLogTag::WMS_LIFE, "Window name=%{public}s, type=%{public}u, err=%{public}d", windowName.c_str(), winType,
        errCode);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, callback, &result);
    auto asyncTask = [errCode, parentId, contextPtr, windowName, winType, env, task = napiAsyncTask] {
        if (errCode != WMError::WM_OK) {
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode, "Invalidate params"));
            return;
        }
        if (parentId == INVALID_WINDOW_ID) {
            return CreateSystemWindowTask(contextPtr, windowName, winType, env, *task);
        } else {
            return CreateSubWindowTask(parentId, windowName, winType, env, *task);
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnCreate") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_LIFE, "napi send event failed, window state is abnormal");
    }
    return result;
}

bool JsWindowManager::ParseWindowInfoOptions(napi_env env, napi_value jsObject, WindowInfoOptions& option)
{
    ParseJsValue(jsObject, env, "excludeSystemWindows", option.excludeSystemWindows);
    ParseJsValue(jsObject, env, "foregroundAboveWindow", option.foregroundAboveWindow);
    ParseJsValue(jsObject, env, "foregroundBelowWindow", option.foregroundBelowWindow);
    if (option.foregroundAboveWindow < 0) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "invalid foregroundAboveWindow=%{public}d", option.foregroundAboveWindow);
        return false;
    }
    if (option.foregroundBelowWindow < 0) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "invalid foregroundBelowWindow=%{public}d", option.foregroundBelowWindow);
        return false;
    }
    return true;
}

bool JsWindowManager::ParseWindowPositionInfo(napi_env env, napi_value jsObject,
    WindowPositionInfo& windowPositionInfo, WmErrorCode& errorCode)
{
    errorCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    uint32_t size = 0;
    if (GetType(env, jsObject) != napi_object || napi_get_array_length(env, jsObject, &size) != napi_ok) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "failed to convert parameter to windowPositions");
        return false;
    }
    if (size == 0) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "windowPositions is empty");
        return false;
    }
    for (uint32_t i = 0; i < size; i++) {
        if (i >= MAX_SIZE_WINDOW_POSITION) {
            TLOGE(WmsLogTag::WMS_HIERARCHY, "windowPositions size exceeds max, size: %{public}u", size);
            errorCode = WmErrorCode::WM_ERROR_ILLEGAL_PARAM;
            return false;
        }
        napi_value element = nullptr;
        napi_get_element(env, jsObject, i, &element);
        WindowPositionParams windowPosition;
        if (!ParseJsValue(element, env, "windowId", windowPosition.windowId) || windowPosition.windowId <= 0) {
            TLOGE(WmsLogTag::WMS_HIERARCHY, "failed to convert windowId");
            return false;
        }
        if (!ParseJsValue(element, env, "insertAfter", windowPosition.insertAfter) ||
            windowPosition.insertAfter < static_cast<int32_t>(WindowPosition::NOT_TOPMOST)) {
            TLOGE(WmsLogTag::WMS_HIERARCHY, "failed to convert insertAfter");
            return false;
        }
        windowPositionInfo.windowPositions.emplace_back(windowPosition);
    }
    return true;
}

bool JsWindowManager::ParseRequiredConfigOption(napi_env env, napi_value jsObject,
    WindowOption& option)
{
    std::string windowName;
    if (ParseJsValue(jsObject, env, "name", windowName)) {
        option.SetWindowName(windowName);
    } else {
        WLOGFE("Failed to convert parameter to windowName");
        return false;
    }

    uint32_t winType;
    if (ParseJsValue(jsObject, env, "windowType", winType)) {
        if (winType >= static_cast<uint32_t>(ApiWindowType::TYPE_BASE) &&
            winType < static_cast<uint32_t>(ApiWindowType::TYPE_END)) {
            option.SetWindowType(JS_TO_NATIVE_WINDOW_TYPE_MAP.at(static_cast<ApiWindowType>(winType)));
        } else {
            TLOGE(WmsLogTag::DEFAULT, "Invalid winType");
            return false;
        }
    } else {
        WLOGFE("Failed to convert parameter to winType");
        return false;
    }
    return true;
}

bool JsWindowManager::ParseConfigOption(napi_env env, napi_value jsObject,
    WindowOption& option, void*& contextPtr)
{
    if (!ParseRequiredConfigOption(env, jsObject, option)) {
        return false;
    }
    if (!isConfigOptionWindowTypeValid(env, option)) {
        return false;
    }
    if (!ParseZIndex(env, jsObject, option)) {
        return false;
    }
    napi_value value = nullptr;
    napi_get_named_property(env, jsObject, "ctx", &value);
    if (GetType(env, value) == napi_undefined) {
        return true;
    }
    WMError errCode = WMError::WM_OK;
    GetNativeContext(env, value, contextPtr, errCode);
    if (errCode != WMError::WM_OK) {
        return false;
    }

    bool dialogDecorEnable = false;
    if (ParseJsValue(jsObject, env, "decorEnabled", dialogDecorEnable)) {
        option.SetDialogDecorEnable(dialogDecorEnable);
    }

    std::string dialogTitle;
    if (ParseJsValue(jsObject, env, "title", dialogTitle)) {
        option.SetDialogTitle(dialogTitle);
    }

    bool defaultDensityEnabled = false;
    if (ParseJsValue(jsObject, env, "defaultDensityEnabled", defaultDensityEnabled)) {
        option.SetDefaultDensityEnabled(defaultDensityEnabled);
    }

    int64_t displayId = static_cast<int64_t>(DISPLAY_ID_INVALID);
    if (ParseJsValue(jsObject, env, "displayId", displayId)) {
        if (displayId < 0 ||
            SingletonContainer::Get<DisplayManager>().GetDisplayById(static_cast<uint64_t>(displayId)) == nullptr) {
            return false;
        }
        option.SetDisplayId(displayId);
    } else {
        return true;
    }

    int64_t parentId = -1;
    if (ParseJsValue(jsObject, env, "parentId", parentId)) {
        option.SetParentId(parentId);
    }

    return true;
}

bool JsWindowManager::ParseWindowSnapshotConfiguration(napi_env env, napi_value jsObject,
    WindowSnapshotConfiguration& config)
{
    bool useCache = true;

    if (!ParseJsValue(jsObject, env, "useCache", useCache)) {
        TLOGE(WmsLogTag::WMS_LIFE, "parse useCache failed");
        return false;
    }
    config.useCache = useCache;
    return true;
}

napi_value JsWindowManager::OnCreateWindow(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LIFE, "[NAPI]");
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) {
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][createWindow]msg: Incorrect number of parameters."));
        return NapiGetUndefined(env);
    }
    napi_value nativeObj = argv[0];
    if (nativeObj == nullptr) {
        TLOGE(WmsLogTag::WMS_LIFE, "Failed to convert object to CreateWindow");
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][createWindow]msg: Mandatory parameters are left unspecified."));
        return NapiGetUndefined(env);
    }
    WindowOption option;
    void* contextPtr = nullptr;
    if (!ParseConfigOption(env, nativeObj, option, contextPtr)) {
        TLOGE(WmsLogTag::WMS_LIFE, "Failed to parse config");
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][createWindow]msg: Failed to parse config."));
        return NapiGetUndefined(env);
    }
    napi_value callback = nullptr;
    if (argc > 1) {
        callback = GetType(env, argv[1]) == napi_function ? argv[1] : nullptr; // 1: index of callback
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, callback, &result);
    auto asyncTask = [option, contextPtr, env, task = napiAsyncTask, where = __func__] {
        sptr<WindowOption> windowOption = new WindowOption(option);
        TLOGND(WmsLogTag::WMS_LIFE, "%{public}s type=%{public}u, name=%{public}s, defaultDensity=%{public}d",
            where, static_cast<uint32_t>(option.GetWindowType()), option.GetWindowName().c_str(),
            option.IsDefaultDensityEnabled());
        if (WindowHelper::IsSystemWindow(option.GetWindowType())) {
            return CreateNewSystemWindowTask(contextPtr, windowOption, env, *task);
        }
        if (WindowHelper::IsSubWindow(option.GetWindowType())) {
            return CreateNewSubWindowTask(windowOption, env, *task);
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnCreateWindow") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.createWindowErr", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        TLOGE(WmsLogTag::WMS_LIFE, "napi send event failed, window state is abnormal");
    }
    return result;
}

napi_value JsWindowManager::OnGetSnapshot(napi_env env, napi_callback_info info)
{
    constexpr int maxArgumentsNum = 4;
    size_t argc = maxArgumentsNum;
    napi_value argv[maxArgumentsNum] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != 1) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "Argc is invalid:%{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getSnapshot",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getSnapshot]msg: Parameter error: the windowId parameter is required"));
        return NapiGetUndefined(env);
    }
    int32_t windowId = 0;
    if (!ConvertFromJsValue(env, argv[0], windowId)) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "Failed to convert parameter to integer");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getSnapshot",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getSnapshot]msg: Failed to convert parameter to windowId"));
        return NapiGetUndefined(env);
    }
    std::shared_ptr<WindowSnapshotDataPack> dataPack = std::make_shared<WindowSnapshotDataPack>();
    NapiAsyncTask::ExecuteCallback execute = [dataPack, windowId]() {
        dataPack->result = SingletonContainer::Get<WindowManager>()
            .GetSnapshotByWindowId(windowId, dataPack->pixelMap);
    };
    NapiAsyncTask::CompleteCallback complete =
        [=](napi_env env, NapiAsyncTask& task, int32_t status) {
            if (dataPack->result != WMError::WM_OK) {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getSnapshot",
                    WM_JS_TO_ERROR_CODE_MAP.at(dataPack->result));
                task.Reject(env, JsErrUtils::CreateJsError(env, WM_JS_TO_ERROR_CODE_MAP.at(dataPack->result),
                    "[window][getSnapshot]msg: Failed to get the snapshot of the window, windowId=" +
                    std::to_string(windowId) + "."));
                TLOGNW(WmsLogTag::WMS_SYSTEM, "Get snapshot not ok!");
                return;
            }
            if (dataPack->pixelMap == nullptr) {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getSnapshot",
                    WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
                task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    "[window][getSnapshot]msg: pixel map is invalid"));
                TLOGNE(WmsLogTag::WMS_SYSTEM, "Get snapshot is nullptr!");
                return;
            }
            auto nativePixelMap = Media::PixelMapNapi::CreatePixelMap(env, dataPack->pixelMap);
            if (nativePixelMap == nullptr) {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getSnapshot",
                    WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
                task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    "[window][getSnapshot]msg: Failed to convert the pixel map to a JS object, windowId=" +
                    std::to_string(windowId) + "."));
                TLOGNE(WmsLogTag::WMS_SYSTEM, "Create native pixelmap is nullptr!");
                return;
            }
            task.Resolve(env, nativePixelMap);
        };
    napi_value lastParam = (argc <= 1) ? nullptr : argv[0];
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindowManager::OnGetSnapshot",
        env, CreateAsyncTaskWithLastParam(env, lastParam, std::move(execute), std::move(complete), &result));
    return result;
}

napi_value JsWindowManager::OnFindWindow(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LIFE, "[NAPI]");
    std::string windowName;
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argc > 2) { // 2: maximum params num
        TLOGE(WmsLogTag::WMS_LIFE, "Argc is invalid: %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    } else {
        if (!ConvertFromJsValue(env, argv[0], windowName)) {
            TLOGE(WmsLogTag::WMS_LIFE, "Failed to convert parameter to windowName");
            errCode = WMError::WM_ERROR_INVALID_PARAM;
        }
    }
    if (windowName.compare(PIP_WINDOW) == 0) {
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    TLOGI(WmsLogTag::WMS_LIFE, "Window name=%{public}s, err=%{public}d", windowName.c_str(), errCode);
    napi_value lastParam = (argc <= 1) ? nullptr : (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [errCode, windowName, env, task = napiAsyncTask] {
        if (errCode != WMError::WM_OK) {
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode, "Invalidate params"));
            return;
        }
        HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "WM:Find %s", windowName.c_str());
        std::shared_ptr<NativeReference> jsWindowObj = FindJsWindowObject(windowName);
        if (jsWindowObj != nullptr && jsWindowObj->GetNapiValue() != nullptr) {
            TLOGNI(WmsLogTag::WMS_LIFE, "Find window: %{public}s, use exist js window", windowName.c_str());
            task->Resolve(env, jsWindowObj->GetNapiValue());
        } else {
            sptr<Window> window = Window::Find(windowName);
            if (window == nullptr) {
                TLOGNE(WmsLogTag::WMS_LIFE, "Cannot find window: %{public}s", windowName.c_str());
                task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR, "Cannot find window"));
            } else {
                task->Resolve(env, CreateJsWindowObject(env, window));
                TLOGNI(WmsLogTag::WMS_LIFE, "Find window: %{public}s, create js window", windowName.c_str());
            }
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnFindWindow") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_LIFE, "napi send event failed, window state is abnormal");
    }
    return result;
}

napi_value JsWindowManager::OnFindWindowSync(napi_env env, napi_callback_info info)
{
    WLOGFD("[NAPI]");
    std::string windowName;
    WmErrorCode errCode = WmErrorCode::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) { // 1: params num
        WLOGFE("Argc is invalid: %{public}zu", argc);
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    } else {
        if (!ConvertFromJsValue(env, argv[0], windowName)) {
            WLOGFE("Failed to convert parameter to windowName");
            errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
        }
    }
    if (windowName.compare(PIP_WINDOW) == 0) {
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    }
    if (errCode == WmErrorCode::WM_ERROR_INVALID_PARAM) {
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][findWindow]msg: Parameter verification failed."));
        return NapiGetUndefined(env);
    }

    WLOGD("Window name=%{public}s, err=%{public}d", windowName.c_str(), errCode);
    std::shared_ptr<NativeReference> jsWindowObj = FindJsWindowObject(windowName);
    if (jsWindowObj != nullptr && jsWindowObj->GetNapiValue() != nullptr) {
        WLOGD("Find window: %{public}s, use exist js window", windowName.c_str());
        return jsWindowObj->GetNapiValue();
    } else {
        sptr<Window> window = Window::Find(windowName);
        if (window == nullptr) {
            napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][findWindow]msg: The window is not created or destroyed, window name='" + windowName +
                "'."));
            return NapiGetUndefined(env);
        } else {
            return CreateJsWindowObject(env, window);
        }
    }
}

WmErrorCode JsWindowManager::MinimizeAllParamParse(
    napi_env env, size_t argc, napi_value* argv, int64_t& displayId, int32_t& excludeWindowId)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    if (argc < 1) {
        TLOGE(WmsLogTag::WMS_LIFE, "Argc is invalid: %{public}zu", argc);
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    }
    if (errCode == WmErrorCode::WM_OK && !ConvertFromJsValue(env, argv[0], displayId)) {
        TLOGE(WmsLogTag::WMS_LIFE, "Failed to convert parameter to displayId");
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    }
    if (displayId < 0 ||
        SingletonContainer::Get<DisplayManager>().GetDisplayById(static_cast<uint64_t>(displayId)) == nullptr) {
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    }
    if (argc > 1 && argv[1] != nullptr && GetType(env, argv[1]) == napi_number && errCode == WmErrorCode::WM_OK) {
        if (!ConvertFromJsValue(env, argv[1], excludeWindowId)) {
            TLOGE(WmsLogTag::WMS_LIFE, "Failed to convert parameter to excludeWindowId");
            return WmErrorCode::WM_ERROR_INVALID_PARAM;
        }
        if (excludeWindowId <= 0) {
            return WmErrorCode::WM_ERROR_INVALID_PARAM;
        }
    }
    return errCode;
}

napi_value JsWindowManager::OnMinimizeAll(napi_env env, napi_callback_info info)
{
    TLOGI(WmsLogTag::WMS_LIFE, "[NAPI]");
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    int64_t displayId = static_cast<int64_t>(DISPLAY_ID_INVALID);
    int32_t excludeWindowId = static_cast<int32_t>(INVALID_WINDOW_ID);
    WmErrorCode errCode = MinimizeAllParamParse(env, argc, argv, displayId, excludeWindowId);
    if (errCode == WmErrorCode::WM_ERROR_INVALID_PARAM) {
        TLOGE(WmsLogTag::WMS_LIFE, "JsWindowManager::OnMinimizeAll failed, Invalidate params.");
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][minimizeAll]msg: Parameter verification failed."));
        return NapiGetUndefined(env);
    }

    TLOGI(WmsLogTag::WMS_LIFE, "Display id=%{public}" PRIu64 ", excludeWindowId=%{public}d, err=%{public}d",
        static_cast<uint64_t>(displayId), static_cast<int32_t>(excludeWindowId), errCode);
    napi_value lastParam = (argc <= 1) ? nullptr :
        ((argv[1] != nullptr && GetType(env, argv[1]) == napi_function) ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [displayId, excludeWindowId, env, task = napiAsyncTask] {
        HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "WM:MinimizeAll: (%" PRIu64")",
            static_cast<uint64_t>(displayId));
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(
            SingletonContainer::Get<WindowManager>().MinimizeAllAppWindows(
                static_cast<uint64_t>(displayId), static_cast<int32_t>(excludeWindowId)));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
            TLOGNI(WmsLogTag::WMS_LIFE, "OnMinimizeAll success");
        } else {
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, "[window][minimizeAll]msg: Minimize all failed."));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnMinimizeAll") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_LIFE, "napi send event failed, window state is abnormal");
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY, "failed to send event"));
    }
    return result;
}

napi_value JsWindowManager::OnMinimizeAllWithExclusion(napi_env env, napi_callback_info info)
{
    TLOGI(WmsLogTag::WMS_LIFE, "[NAPI]");
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 2 || argv[1] == nullptr || GetType(env, argv[1]) != napi_number) {
        TLOGE(WmsLogTag::WMS_LIFE, "JsWindowManager::OnMinimizeAllWithExclusion failed, Invalidate params.");
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM));
        return NapiGetUndefined(env);
    }
    return OnMinimizeAll(env, info);
}

napi_value JsWindowManager::OnToggleShownStateForAllAppWindows(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LIFE, "[NAPI]");
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_value lastParam = (argc == 0) ? nullptr :
        (GetType(env, argv[0]) == napi_function ? argv[0] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [env, task = napiAsyncTask, where = __func__] {
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(
            SingletonContainer::Get<WindowManager>().ToggleShownStateForAllAppWindows());
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
            TLOGD(WmsLogTag::WMS_LIFE, "%{public}s success", where);
        } else {
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, "OnToggleShownStateForAllAppWindows failed"));
        }
    };
    napi_status status = napi_send_event(env, asyncTask, napi_eprio_high, "OnToggleShownStateForAllAppWindows");
    if (status != napi_status::napi_ok) {
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY, "failed to send event"));
    }
    return result;
}

napi_value JsWindowManager::OnRegisterWindowManagerCallback(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "[NAPI]");
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 2) { // 2: params num
        TLOGE(WmsLogTag::DEFAULT, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.on",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM));
        return NapiGetUndefined(env);
    }
    std::string cbType;
    if (!ConvertFromJsValue(env, argv[0], cbType)) {
        TLOGE(WmsLogTag::DEFAULT, "Failed to convert parameter to callbackType");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.on",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM));
        return NapiGetUndefined(env);
    }
    napi_value value = argv[1];
    if (!NapiIsCallable(env, value)) {
        TLOGE(WmsLogTag::DEFAULT, "Callback(argv[1]) is not callable");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.on",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM));
        return NapiGetUndefined(env);
    }

    std::string errMsg;
    WmErrorCode ret = registerManager_->RegisterListener(nullptr, cbType, CaseType::CASE_WINDOW_MANAGER, env, value,
        errMsg);
    if (ret != WmErrorCode::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.on", ret);
        std::string errMsgPrefix = "[window][on('" + cbType + "')]msg: ";
        napi_throw(env, JsErrUtils::CreateJsError(env, ret,
            errMsgPrefix + (errMsg.empty() ? "Register listener failed." : errMsg)));
        return NapiGetUndefined(env);
    }
    TLOGD(WmsLogTag::DEFAULT, "Register end, type=%{public}s", cbType.c_str());
    return NapiGetUndefined(env);
}

napi_value JsWindowManager::OnUnregisterWindowManagerCallback(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "[NAPI]");
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) {
        TLOGE(WmsLogTag::DEFAULT, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.off",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM));
        return NapiGetUndefined(env);
    }
    std::string cbType;
    if (!ConvertFromJsValue(env, argv[0], cbType)) {
        TLOGE(WmsLogTag::DEFAULT, "Failed to convert parameter to callbackType");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.off",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM));
        return NapiGetUndefined(env);
    }

    napi_value value = nullptr;
    WmErrorCode ret = WmErrorCode::WM_OK;
    std::string errMsg;
    if (argc == 1) {
        ret = registerManager_->UnregisterListener(nullptr, cbType, CaseType::CASE_WINDOW_MANAGER, env, value,
            errMsg);
    } else {
        value = argv[1];
        if ((value == nullptr) || (!NapiIsCallable(env, value))) {
            ret = registerManager_->UnregisterListener(nullptr, cbType, CaseType::CASE_WINDOW_MANAGER, env, nullptr,
                errMsg);
        } else {
            ret = registerManager_->UnregisterListener(nullptr, cbType, CaseType::CASE_WINDOW_MANAGER, env, value,
                errMsg);
        }
    }
    if (ret != WmErrorCode::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.off", ret);
        std::string errMsgPrefix = "[window][off('" + cbType + "')]msg: ";
        napi_throw(env, JsErrUtils::CreateJsError(env, ret,
            errMsgPrefix + (errMsg.empty() ? "Unregister listener failed." : errMsg)));
        return NapiGetUndefined(env);
    }
    TLOGD(WmsLogTag::DEFAULT, "Unregister end, type=%{public}s", cbType.c_str());
    return NapiGetUndefined(env);
}

napi_value JsWindowManager::OnRegisterApplicationFocusStateChangeCallback(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "[NAPI]");
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) { // 1: params num
        TLOGE(WmsLogTag::DEFAULT, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.onApplicationFocusStateChange",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][onApplicationFocusStateChange]msg: Argc is invalid"));
        return NapiGetUndefined(env);
    }
    std::string cbType = APPLICATION_FOCUS_STATE_CHANGE_CB;
    napi_value value = argv[0];
    if (!NapiIsCallable(env, value)) {
        TLOGE(WmsLogTag::DEFAULT, "Callback(argv[0]) is not callable");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.onApplicationFocusStateChange",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][onApplicationFocusStateChange]msg: Callback(argv[0]) is not callable"));
        return NapiGetUndefined(env);
    }

    std::string errMsg;
    WmErrorCode ret = registerManager_->RegisterListener(nullptr, cbType, CaseType::CASE_WINDOW_MANAGER, env, value,
        errMsg);
    if (ret != WmErrorCode::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.onApplicationFocusStateChange", ret);
        napi_throw(env, JsErrUtils::CreateJsError(env, ret,
            "[window][onApplicationFocusStateChange]msg: register " + cbType + " failed"));
        return NapiGetUndefined(env);
    }
    TLOGD(WmsLogTag::DEFAULT, "Register end, type=%{public}s", cbType.c_str());
    return NapiGetUndefined(env);
}

napi_value JsWindowManager::OnUnregisterApplicationFocusStateChangeCallback(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "[NAPI]");
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 0) {
        TLOGE(WmsLogTag::DEFAULT, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.offApplicationFocusStateChange",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][offApplicationFocusStateChange]msg: Argc is invalid"));
        return NapiGetUndefined(env);
    }
    std::string cbType = APPLICATION_FOCUS_STATE_CHANGE_CB;
    napi_value value = nullptr;
    WmErrorCode ret = WmErrorCode::WM_OK;
    std::string errMsg;
    if (argc == 0) {
        ret = registerManager_->UnregisterListener(nullptr, cbType, CaseType::CASE_WINDOW_MANAGER, env, value, errMsg);
    } else {
        value = argv[0];
        if ((value == nullptr) || (!NapiIsCallable(env, value))) {
            ret = registerManager_->UnregisterListener(nullptr, cbType, CaseType::CASE_WINDOW_MANAGER, env, nullptr,
                errMsg);
        } else {
            ret = registerManager_->UnregisterListener(nullptr, cbType, CaseType::CASE_WINDOW_MANAGER, env, value,
                errMsg);
        }
    }
    if (ret != WmErrorCode::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.offApplicationFocusStateChange", ret);
        napi_throw(env, JsErrUtils::CreateJsError(env, ret,
            "[window][offApplicationFocusStateChange]msg: unregister " + cbType + " failed"));
        return NapiGetUndefined(env);
    }
    TLOGD(WmsLogTag::DEFAULT, "Unregister end, type=%{public}s", cbType.c_str());
    return NapiGetUndefined(env);
}

static napi_value GetTopWindowTask(napi_value nativeContext, napi_env env, napi_value callback, bool newApi)
{
    struct TopWindowInfoList {
        sptr<Window> window = nullptr;
        AppExecFwk::Ability* ability = nullptr;
        int32_t errorCode = 0;
        std::string errMsg = "";
    };
    void* contextPtr = nullptr;
    std::shared_ptr<NativeReference> ctxRef = nullptr;
    std::shared_ptr<TopWindowInfoList> lists = std::make_shared<TopWindowInfoList>();
    bool isOldApi = GetAPI7Ability(env, lists->ability);

    if (nativeContext && !isOldApi) {
        // Note: Fix the stability problem, create context ref to ensure the lifecycle of the context.
        napi_ref tmp = nullptr;
        napi_create_reference(env, nativeContext, 1, &tmp);
        ctxRef.reset(reinterpret_cast<NativeReference*>(tmp));

        napi_unwrap(env, nativeContext, &contextPtr);
    }
    NapiAsyncTask::ExecuteCallback execute = [lists, isOldApi, newApi, contextPtr, ctxRef]() {
        if (isOldApi) {
            if (lists->ability == nullptr || lists->ability->GetWindow() == nullptr) {
                lists->errorCode = newApi ? static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY) :
                    static_cast<int32_t>(WMError::WM_ERROR_NULLPTR);
                lists->errMsg = "[window][getLastWindow]msg: FA mode can not get ability window";
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getLastWindow", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
                return;
            }
            lists->window = Window::GetTopWindowWithId(lists->ability->GetWindow()->GetWindowId());
        } else {
            auto contextTmp = static_cast<std::weak_ptr<AbilityRuntime::Context>*>(contextPtr);
            if (contextPtr == nullptr || contextTmp == nullptr) {
                lists->errorCode = newApi ? static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY) :
                    static_cast<int32_t>(WMError::WM_ERROR_NULLPTR);
                lists->errMsg = "[window][getLastWindow]msg: Stage mode without context";
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getLastWindow", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
                return;
            }
            auto context = AbilityRuntime::Context::ConvertTo<AbilityRuntime::Context>(contextTmp->lock());
            if (context == nullptr) {
                lists->errorCode = newApi ? static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY) :
                    static_cast<int32_t>(WMError::WM_ERROR_NULLPTR);
                lists->errMsg = "[window][getLastWindow]msg: Stage mode without context";
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getLastWindow", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
                return;
            }
            lists->window = Window::GetTopWindowWithContext(context);
        }
    };
    NapiAsyncTask::CompleteCallback complete = [lists, newApi](napi_env env, NapiAsyncTask& task, int32_t status) {
        if (lists->errorCode != 0) {
            if (newApi) {
                task.Reject(env, JsErrUtils::CreateJsError(env, static_cast<WmErrorCode>(lists->errorCode),
                    lists->errMsg));
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getLastWindow",
                    static_cast<WmErrorCode>(lists->errorCode));
            } else {
                task.Reject(env, JsErrUtils::CreateJsError(env, static_cast<WMError>(lists->errorCode),
                    lists->errMsg));
            }
            WLOGFE("%{public}s", lists->errMsg.c_str());
            return;
        }
        if (lists->window == nullptr || lists->window->GetWindowState() == WindowState::STATE_DESTROYED) {
            if (newApi) {
                task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    "[window][getLastWindow]msg: Top window or main window is not created or destroyed."));
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getLastWindow", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            } else {
                task.Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR,
                    "[window][getLastWindow]msg: Top window or main window is not created or destroyed."));
            }
            WLOGFE("Get top window failed, %{public}d", lists->window == nullptr);
            return;
        }
        task.Resolve(env, CreateJsWindowObject(env, lists->window));
        WLOGD("Get top window success");
    };
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindowManager::OnGetTopWindow",
        env, CreateAsyncTaskWithLastParam(env, callback, std::move(execute), std::move(complete), &result));
    return result;
}

napi_value JsWindowManager::OnGetTopWindow(napi_env env, napi_callback_info info)
{
    WLOGFD("[NAPI]");
    HISTOGRAM_BOOLEAN("ArkUI.window.getTopWindow", HISTOGRAM_BOOLEAN_COUNTS);
    napi_value nativeContext = nullptr;
    napi_value nativeCallback = nullptr;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc > 2) { // 2: maximum params num
        WLOGFE("Argc is invalid: %{public}zu", argc);
    } else {
        if (argc > 0 && GetType(env, argv[0]) == napi_object) { // (context, callback?)
            nativeContext = argv[0];
            nativeCallback = (argc == 1) ? nullptr :
                (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
        } else { // (callback?)
            nativeCallback = (argc == 0) ? nullptr :
                (GetType(env, argv[0]) == napi_function ? argv[0] : nullptr);
        }
    }
    return GetTopWindowTask(nativeContext, env, nativeCallback, false);
}

napi_value JsWindowManager::OnGetLastWindow(napi_env env, napi_callback_info info)
{
    WLOGFD("[NAPI]");
    napi_value nativeContext = nullptr;
    napi_value nativeCallback = nullptr;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) {
        WLOGFE("Argc is invalid: %{public}zu", argc);
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getLastWindow]msg: Argc is invalid"));
        return NapiGetUndefined(env);
    }
    nativeContext = argv[0];
    nativeCallback = (argc == 1) ? nullptr : argv[1];
    return GetTopWindowTask(nativeContext, env, nativeCallback, true);
}

/** @note @window.layout */
napi_value JsWindowManager::OnSetWindowLayoutMode(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT, "[NAPI]");
    if (!Permission::IsSystemCalling() && !Permission::IsStartByHdcd()) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "permission denied!");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowLayoutMode",
            WmErrorCode::WM_ERROR_NOT_SYSTEM_APP);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP);
    }
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) { // 1: minimum params num
        TLOGE(WmsLogTag::WMS_LAYOUT, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowLayoutMode",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    uint32_t winLayoutModeValue = 0;
    if (!ConvertFromJsValue(env, argv[0], winLayoutModeValue)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to winLayoutModeValue");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowLayoutMode",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    WindowLayoutMode winLayoutMode = static_cast<WindowLayoutMode>(winLayoutModeValue);
    if (winLayoutMode != WindowLayoutMode::CASCADE && winLayoutMode != WindowLayoutMode::TILE) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Invalid winLayoutMode: %{public}u", winLayoutMode);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowLayoutMode",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    TLOGI(WmsLogTag::WMS_LAYOUT, "winLayoutMode: %{public}u", winLayoutMode);
    // 1: maximum params num; 1: index of callback
    napi_value lastParam = (argc <= 1) ? nullptr :
        ((argv[1] != nullptr && GetType(env, argv[1]) == napi_function) ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [env, task = napiAsyncTask, winLayoutMode, where = __func__] {
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(
            SingletonContainer::Get<WindowManager>().SetWindowLayoutMode(winLayoutMode));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
            TLOGND(WmsLogTag::WMS_LAYOUT, "%{public}s: success", where);
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowLayoutMode", ret);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, "SetWindowLayoutMode failed"));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetWindowLayoutMode") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowLayoutMode",
            WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY, "failed to send event"));
    }
    return result;
}

napi_value JsWindowManager::OnSetGestureNavigationEnabled(napi_env env, napi_callback_info info)
{
    WLOGFD("[NAPI]");
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) { // 1: minimum params num
        WLOGFE("Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setGestureNavigationEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM));
        return NapiGetUndefined(env);
    }

    napi_value nativeBool = argv[0];
    if (nativeBool == nullptr) {
        WLOGFE("Failed to convert parameter to bool");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setGestureNavigationEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM));
        return NapiGetUndefined(env);
    }
    bool gestureNavigationEnable = false;
    napi_get_value_bool(env, nativeBool, &gestureNavigationEnable);

    WLOGI("Set gesture navigation enable as %{public}d", gestureNavigationEnable);
    // 1: maximum params num; 1: index of callback
    napi_value lastParam = (argc <= 1) ? nullptr :
        ((argv[1] != nullptr && GetType(env, argv[1]) == napi_function) ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [gestureNavigationEnable, env, task = napiAsyncTask] {
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(
            SingletonContainer::Get<WindowManager>().SetGestureNavigationEnabled(gestureNavigationEnable));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
            WLOGD("SetGestureNavigationEnabled success");
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setGestureNavigationEnabled", ret);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret,
                "[window][setGestureNavigationEnabled]msg: set gesture navigation failed"));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetGestureNavigationEnabled") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setGestureNavigationEnabled",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setGestureNavigationEnabled]msg: failed to send event"));
    }
    return result;
}

napi_value JsWindowManager::OnSetWaterMarkImage(napi_env env, napi_callback_info info)
{
    WLOGFD("[NAPI]");
    napi_value nativeObject = nullptr;
    napi_value nativeBoolean = nullptr;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 2) { // 2: params num
        WLOGFE("Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWaterMarkImage",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWaterMarkImage]msg: Parameter error: the pixelMap and isShow parameters are required"));
        return NapiGetUndefined(env);
    } else {
        if (argc > 0 && GetType(env, argv[0]) == napi_object) {
            nativeObject = argv[0];
            nativeBoolean = (GetType(env, argv[1]) == napi_boolean ? argv[1] : nullptr);
        }
    }

    int32_t priority = 0;
    if (argc > ARGC_TWO && ConvertFromJsValue(env, argv[ARGC_TWO], priority) && priority < 0) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "priority=%{public}d is less than 0", priority);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWaterMarkImage",
            WmErrorCode::WM_ERROR_ILLEGAL_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
            "[window][setWaterMarkImage]msg: Invalid priority value, priority must be a non-negative integer");
    }

    std::shared_ptr<Media::PixelMap> pixelMap;
    pixelMap = OHOS::Media::PixelMapNapi::GetPixelMap(env, nativeObject);
    if (pixelMap == nullptr) {
        WLOGFE("Failed to convert parameter to PixelMap");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWaterMarkImage",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWaterMarkImage]msg: Failed to convert parameter to pixelMap"));
        return NapiGetUndefined(env);
    }

    if (nativeBoolean == nullptr) {
        WLOGFE("Failed to convert parameter to bool");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWaterMarkImage",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWaterMarkImage]msg: Failed to convert parameter to isShow"));
        return NapiGetUndefined(env);
    }
    bool isShow = false;
    napi_get_value_bool(env, nativeBoolean, &isShow);
    if (!Permission::IsSystemCalling()) {
        WLOGFE("set watermark image permission denied!");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWaterMarkImage",
            WmErrorCode::WM_ERROR_NOT_SYSTEM_APP);
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP,
            "[window][setWaterMarkImage]msg: Only system applications can call this API"));
        return NapiGetUndefined(env);
    }

    // 2: maximum params num; 2: index of callback
    napi_value lastParam = (argc <= 2) ? nullptr :
        (GetType(env, argv[2]) == napi_function ? argv[2] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [env, pixelMap, isShow, priority, task = napiAsyncTask, where = __func__] {
        WMError errCode = WMError::WM_OK;
        if (isShow) {
            errCode = SingletonContainer::Get<WindowManager>().SetScreenWatermarkImage(pixelMap, priority);
        } else {
            errCode = SingletonContainer::Get<WindowManager>().CleanScreenWatermarkImage(pixelMap);
        }
        TLOGNI(WmsLogTag::WMS_ATTRIBUTE, "%{public}s: enable=%{public}d, priority=%{public}d, errCode=%{public}d",
            where, isShow, priority, static_cast<int32_t>(errCode));
        if (errCode == WMError::WM_OK || errCode == WMError::WM_DO_NOTHING) {
            task->Resolve(env, NapiGetUndefined(env));
            return;
        }
        auto ret = WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY;
        if (WM_JS_TO_ERROR_CODE_MAP.count(errCode) > 0) {
            ret = WM_JS_TO_ERROR_CODE_MAP.at(errCode);
        }
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWaterMarkImage", ret);
        task->Reject(env, JsErrUtils::CreateJsError(env, ret,
            "[window][setWaterMarkImage]msg: Failed to set the watermark image"));
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetWaterMarkImage") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWaterMarkImage",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setWaterMarkImage]msg: Internal system error, unable to process the request."));
    }
    return result;
}

napi_value JsWindowManager::OnSetWatermarkImageForApp(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_FOUR;
    napi_value argv[ARGC_FOUR] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARGC_ONE) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWatermarkImageForAppWindows",
            WmErrorCode::WM_ERROR_ILLEGAL_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM, "argc is mismatch");
    }
    std::shared_ptr<Media::PixelMap> pixelMap = nullptr;
    int32_t imgWidth = 0;
    int32_t imgHeight = 0;
    if (GetType(env, argv[0]) == napi_object) {
        pixelMap = OHOS::Media::PixelMapNapi::GetPixelMap(env, argv[0]);
        if (pixelMap == nullptr) {
            TLOGE(WmsLogTag::WMS_ATTRIBUTE, "parse image failed");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWatermarkImageForAppWindows",
                WmErrorCode::WM_ERROR_ILLEGAL_PARAM);
            return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM, "get image failed");
        }
        imgWidth = pixelMap->GetWidth();
        imgHeight = pixelMap->GetHeight();
    }
    TLOGI(WmsLogTag::WMS_ATTRIBUTE, "isSetWatermark=%{public}d, imgWidth=%{public}d, imgHeight=%{public}d",
        pixelMap != nullptr, imgWidth, imgHeight);
    std::shared_ptr<WMError> errCodePtr = std::make_shared<WMError>(WMError::WM_OK);
    const char* const where = __func__;
    NapiAsyncTask::ExecuteCallback execute = [pixelMap, errCodePtr, where]() {
        *errCodePtr = SingletonContainer::Get<WindowManager>().SetWatermarkImageForApp(pixelMap);
        TLOGND(WmsLogTag::WMS_ATTRIBUTE, "%{public}s: errCode: %{public}d", where, static_cast<int32_t>(*errCodePtr));
    };
    auto complete = [errCodePtr, where](napi_env env, NapiAsyncTask& task, int32_t status) {
        if (*errCodePtr != WMError::WM_OK) {
            TLOGNE(WmsLogTag::WMS_ATTRIBUTE, "%{public}s failed, errCode: %{public}d",
                where, static_cast<int32_t>(*errCodePtr));
            auto retErrCode = WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY;
            if (WM_JS_TO_ERROR_CODE_MAP.count(*errCodePtr) > 0) {
                retErrCode = WM_JS_TO_ERROR_CODE_MAP.at(*errCodePtr);
            }
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWatermarkImageForAppWindows", retErrCode);
            task.Reject(env, JsErrUtils::CreateJsError(env, retErrCode,
                "[window][setWatermarkImageForAppWindows]msg: set app watermark failed"));
            return;
        }
        TLOGNI(WmsLogTag::WMS_ATTRIBUTE, "%{public}s succeed", where);
        task.Resolve(env, NapiGetUndefined(env));
    };
    napi_value result = nullptr;
    auto asyncTask = CreateAsyncTask(env, nullptr,
        std::make_unique<NapiAsyncTask::ExecuteCallback>(std::move(execute)),
        std::make_unique<NapiAsyncTask::CompleteCallback>(std::move(complete)), &result);
    NapiAsyncTask::Schedule("JsWindowManager::OnSetWatermarkImageForApp", env, std::move(asyncTask));
    return result;
}

napi_value JsWindowManager::OnShiftAppWindowFocus(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_FOCUS, "OnShiftAppWindowFocus");
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != 2) { // 2: params num
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    int32_t sourcePersistentId = static_cast<int32_t>(INVALID_WINDOW_ID);
    int32_t targetPersistentId = static_cast<int32_t>(INVALID_WINDOW_ID);
    if (errCode == WMError::WM_OK && !ConvertFromJsValue(env, argv[0], sourcePersistentId)) {
        TLOGE(WmsLogTag::WMS_FOCUS, "Failed to convert parameter to source window Id");
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    if (errCode == WMError::WM_OK && !ConvertFromJsValue(env, argv[1], targetPersistentId)) {
        TLOGE(WmsLogTag::WMS_FOCUS, "Failed to convert parameter to target window Id");
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    if (errCode == WMError::WM_ERROR_INVALID_PARAM) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.shiftAppWindowFocus", WmErrorCode::WM_ERROR_INVALID_PARAM);
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][shiftAppWindowFocus]"));
        return NapiGetUndefined(env);
    }
    napi_value lastParam = nullptr;
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [env, task = napiAsyncTask, sourcePersistentId, targetPersistentId] {
            WMError ret = SingletonContainer::Get<WindowManager>().ShiftAppWindowFocus(
                sourcePersistentId, targetPersistentId);
            if (ret == WMError::WM_OK) {
                task->Resolve(env, NapiGetUndefined(env));
                TLOGND(WmsLogTag::WMS_FOCUS, "OnShiftAppWindowFocus success");
            } else {
                WmErrorCode wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(ret);
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.shiftAppWindowFocus", wmErrorCode);
                task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode,
                    WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::SHIFT_APP_WINDOW_FOCUS, ret)));
            }
        };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnShiftAppWindowFocus") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.shiftAppWindowFocus",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][shiftAppWindowFocus]msg: send event failed"));
    }
    return result;
}

napi_value JsWindowManager::OnSetStartWindowBackgroundColor(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_FOUR;
    napi_value argv[ARGC_FOUR] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARGC_THREE) {
        TLOGE(WmsLogTag::WMS_PATTERN, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setStartWindowBackgroundColor",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setStartWindowBackgroundColor]msg: Mandatory parameters are left unspecified");
    }
    constexpr uint32_t maxNameLength = 200;
    std::string moduleName;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], moduleName)) {
        TLOGE(WmsLogTag::WMS_PATTERN, "Failed to convert parameter to moduleName");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setStartWindowBackgroundColor",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setStartWindowBackgroundColor]msg: ModuleName has incorrect parameter types");
    }
    if (moduleName.length() > maxNameLength) {
        TLOGE(WmsLogTag::WMS_PATTERN, "moduleName length out of range");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setStartWindowBackgroundColor",
            WmErrorCode::WM_ERROR_ILLEGAL_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
            "[window][setStartWindowBackgroundColor]msg: Parameter moduleName exceeds the allowed length");
    }
    std::string abilityName;
    if (!ConvertFromJsValue(env, argv[INDEX_ONE], abilityName)) {
        TLOGE(WmsLogTag::WMS_PATTERN, "Failed to convert parameter to abilityName");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setStartWindowBackgroundColor",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setStartWindowBackgroundColor]msg: AbilityName has incorrect parameter types");
    }
    if (abilityName.length() > maxNameLength) {
        TLOGE(WmsLogTag::WMS_PATTERN, "abilityName length out of range");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setStartWindowBackgroundColor",
            WmErrorCode::WM_ERROR_ILLEGAL_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
            "[window][setStartWindowBackgroundColor]msg: Parameter abilityName exceeds the allowed length");
    }
    uint32_t color = 0;
    if (!ParseColorMetrics(env, argv[ARGC_TWO], color)) {
        TLOGE(WmsLogTag::WMS_PATTERN, "Failed to convert parameter to color");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setStartWindowBackgroundColor",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setStartWindowBackgroundColor]msg: Failed to convert parameter to color");
    }

    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [moduleName, abilityName, color, env, task = napiAsyncTask] {
        std::string errMsg;
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(SingletonContainer::Get<WindowManager>().
            SetStartWindowBackgroundColor(moduleName, abilityName, color, errMsg));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setStartWindowBackgroundColor", ret);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret,
                ConcatErrorMsg("[window][setStartWindowBackgroundColor]", errMsg)));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetStartWindowBackgroundColor") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setStartWindowBackgroundColor",
            WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY,
                "[window][setStartWindowBackgroundColor]msg: Internal task error"));
    }
    return result;
}

napi_value JsWindowManager::OnGetAllWindowLayoutInfo(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_FOUR;
    napi_value argv[ARGC_FOUR] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARGC_ONE && argc != ARGC_TWO) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getAllWindowLayoutInfo",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getAllWindowLayoutInfo]msg: Mandatory parameters are left unspecified");
    }
    int64_t displayId = static_cast<int64_t>(DISPLAY_ID_INVALID);
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], displayId)) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Failed to convert parameter to displayId");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getAllWindowLayoutInfo",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getAllWindowLayoutInfo]msg: Incorrect parameter types");
    }
    if (displayId < 0 ||
        SingletonContainer::Get<DisplayManager>().GetDisplayById(static_cast<uint64_t>(displayId)) == nullptr) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "invalid displayId");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getAllWindowLayoutInfo",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getAllWindowLayoutInfo]msg: Parameter verification failed");
    }
    WindowInfoOptions option;
    if (argc == ARGC_TWO && !ParseWindowInfoOptions(env, argv[1], option)) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getAllWindowLayoutInfo",
            WmErrorCode::WM_ERROR_ILLEGAL_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
            "[window][getAllWindowLayoutInfo]msg: Failed to parse the option");
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [env, task = napiAsyncTask, displayId, option, where = __func__] {
        std::vector<sptr<WindowLayoutInfo>> infos;
        auto errCode = SingletonContainer::Get<WindowManager>().GetAllWindowLayoutInfo(
            static_cast<uint64_t>(displayId), infos, option);
        TLOGI(WmsLogTag::WMS_ATTRIBUTE,
            "%{public}s: displayId=%{public}u, option=[%{public}d, %{public}d, %{public}d], errCode=%{public}d",
            where, static_cast<uint32_t>(displayId), option.excludeSystemWindows, option.foregroundAboveWindow,
            option.foregroundBelowWindow, errCode);
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(errCode);
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, CreateJsWindowLayoutInfoArrayObject(env, infos));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getAllWindowLayoutInfo", ret);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, "[window][getAllWindowLayoutInfo]"));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnGetAllWindowLayoutInfo") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getAllWindowLayoutInfo",
            WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY);
        napiAsyncTask->Reject(env, CreateJsError(env,
            static_cast<int32_t>(WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY),
            "[window][getAllWindowLayoutInfo]msg: Internal task error"));
    }
    return result;
}

napi_value JsWindowManager::OnGetAllMainWindowInfo(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_FOUR;
    napi_value argv[ARGC_FOUR] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc >= ARGC_ONE) {
        TLOGE(WmsLogTag::WMS_LIFE, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [env, task = napiAsyncTask, where = __func__] {
        std::vector<sptr<MainWindowInfo>> infos;
        std::string errMsg;
        auto retIt = WM_JS_TO_ERROR_CODE_MAP.find(
            SingletonContainer::Get<WindowManager>().GetAllMainWindowInfo(infos, errMsg));
        WmErrorCode ret = (retIt != WM_JS_TO_ERROR_CODE_MAP.end()) ?
            retIt->second : WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY;
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, CreateJsMainWindowInfoArrayObject(env, infos));
            TLOGNI(WmsLogTag::WMS_LIFE, "%{public}s success", where);
        } else {
            std::string jsErrMsg = "[window][getAllMainWindowInfo]msg: " +
                (errMsg.empty() ? "Get all main window info failed" : errMsg);
            if (!jsErrMsg.empty() && jsErrMsg.back() == '.') {
                jsErrMsg.pop_back();
            }
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, jsErrMsg));
            TLOGNE(WmsLogTag::WMS_LIFE, "%{public}s failed", where);
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnGetAllMainWindowInfo") != napi_status::napi_ok) {
        napiAsyncTask->Reject(env,
            CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY), "send event failed"));
    }
    return result;
}
 
napi_value JsWindowManager::OnGetMainWindowSnapshot(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_FOUR;
    napi_value argv[ARGC_FOUR] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
 
    if (argc != ARGC_TWO) {
        TLOGE(WmsLogTag::WMS_LIFE, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getMainWindowSnapshotErr", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getMainWindowSnapshot]msg: Parameter error: the number of parameters is incorrect");
    }
 
    std::vector<int32_t> windowIds;
    if (!GetWindowIdFromJsValue(env, argv[INDEX_ZERO], windowIds)) {
        TLOGE(WmsLogTag::WMS_LIFE, "GetWindowIdFromJsValue failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getMainWindowSnapshotErr", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getMainWindowSnapshot]msg: Failed to convert parameter to windowId");
    }
 
    WindowSnapshotConfiguration config;
    if (!ParseWindowSnapshotConfiguration(env, argv[INDEX_ONE], config)) {
        TLOGE(WmsLogTag::WMS_LIFE, "Failed to convert parameter to config");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getMainWindowSnapshotErr", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getMainWindowSnapshot]msg: Failed to convert parameter to config");
    }
    napi_value result = nullptr;
    napi_value callBackResult = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    std::shared_ptr<NapiAsyncTask> napiAsyncCallBackTask = CreateEmptyAsyncTask(env, nullptr, &callBackResult);
    auto asyncTask = [env, task = napiAsyncTask, napiAsyncCallBackTask, windowIds, config, where = __func__] {
        auto startTime = std::chrono::steady_clock::now();
        sptr<GetSnapshotCallback> getSnapshotCallback = sptr<GetSnapshotCallback>::MakeSptr();
        RegisterCallBackFunc(env, getSnapshotCallback, task, napiAsyncCallBackTask);
        std::string errMsg;
        WMError wmRet = SingletonContainer::Get<WindowManager>().
            GetMainWindowSnapshot(windowIds, config, getSnapshotCallback->AsObject(), errMsg);
        if (wmRet != WMError::WM_OK) {
            std::string errorMsg = "[window][getMainWindowSnapshot]msg: " +
                (errMsg.empty() ? "Internal system error" : errMsg);
            if (!errorMsg.empty() && errorMsg.back() == '.') {
                errorMsg.pop_back();
            }
            WmErrorCode wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(wmRet);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getMainWindowSnapshotErr", wmErrorCode);
            task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode, errorMsg));
            napiAsyncCallBackTask->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode, errorMsg));
            TLOGNE(WmsLogTag::WMS_LIFE, "%{public}s failed", where);
        }
        auto endTime = std::chrono::steady_clock::now();
        auto duration = static_cast<int32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
            endTime - startTime).count());
        HISTOGRAM_TIMES("ArkUI.window.getMainWindowSnapshotTime", duration);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnGetMainWindowSnapshot") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getMainWindowSnapshotErr",
            WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY);
        napiAsyncTask->Reject(env,
            CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY),
                "[window][getMainWindowSnapshot]msg: Internal system error, unable to process the request"));
        napiAsyncCallBackTask->Reject(env,
            CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY),
                "[window][getMainWindowSnapshot]msg: Internal system error, unable to process the request"));
    }
    return result;
}

void JsWindowManager::RegisterCallBackFunc(napi_env env, sptr<GetSnapshotCallback>& getSnapshotCallback,
    const std::shared_ptr<AbilityRuntime::NapiAsyncTask>& task,
    const std::shared_ptr<AbilityRuntime::NapiAsyncTask>& napiAsyncCallBackTask)
{
    getSnapshotCallback->RegisterFunc([env, task, napiAsyncCallBackTask, where = __func__]
        (WMError errCode, const std::vector<std::shared_ptr<Media::PixelMap>>& pixelMaps) {
            auto asyncCallBackTask = [env, task, napiAsyncCallBackTask, errCode, pixelMaps, where = __func__] {
                TLOGNI(WmsLogTag::WMS_LIFE, "pixelMaps size :%{public}zu", pixelMaps.size());
                if (errCode != WMError::WM_OK) {
                    std::string errorMsg = "[window][getMainWindowSnapshot]msg: ";
                    if (errCode == WMError::WM_ERROR_INVALID_PERMISSION) {
                        errorMsg += "Need ohos.permission.CUSTOM_SCREEN_CAPTURE permission";
                    } else if (errCode == WMError::WM_ERROR_INVALID_PARAM) {
                        errorMsg += "Invalid parameter";
                    } else if (errCode == WMError::WM_ERROR_DEVICE_NOT_SUPPORT) {
                        errorMsg += "Capability not supported on this device";
                    } else {
                        errorMsg += "Internal system error";
                    }
                    task->Reject(env, CreateJsError(
                        env, static_cast<int32_t>(WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY), errorMsg));
                    napiAsyncCallBackTask->Reject(env, CreateJsError(
                        env, static_cast<int32_t>(WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY), errorMsg));
                    TLOGNE(WmsLogTag::WMS_LIFE, "%{public}s failed", where);
                } else {
                    task->Resolve(env, CreateJsPixelMapArrayObject(env, pixelMaps));
                    napiAsyncCallBackTask->Resolve(env, NapiGetUndefined(env));
                    TLOGNI(WmsLogTag::WMS_LIFE, "%{public}s success", where);
                }
            };
            if (napi_send_event(env, asyncCallBackTask, napi_eprio_high, "GetMainWindowSnapshotFunc") !=
                napi_status::napi_ok) {
                task->Reject(env, CreateJsError(env, static_cast<int32_t>(
                    WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY),
                    "[window][getMainWindowSnapshot]msg: Internal system error, unable to process the request"));
                napiAsyncCallBackTask->Reject(env, CreateJsError(env, static_cast<int32_t>(
                    WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY),
                    "[window][getMainWindowSnapshot]msg: Internal system error, unable to process the request"));
                }
            });
}

napi_value JsWindowManager::OnGetGlobalWindowMode(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_FOUR;
    napi_value argv[ARGC_FOUR] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc > ARGC_ONE) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getGlobalWindowMode",
            WmErrorCode::WM_ERROR_ILLEGAL_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
            "[window][getGlobalWindowMode]Invalid parameter range");
    }
    DisplayId displayId = DISPLAY_ID_INVALID;
    if (argc == ARGC_ONE) {
        int64_t inputDisplayId = 0;
        if (!ConvertFromJsValue(env, argv[INDEX_ZERO], inputDisplayId)) {
            napi_valuetype paramType = napi_undefined;
            napi_typeof(env, argv[INDEX_ZERO], &paramType);
            if (paramType != napi_undefined && paramType != napi_null) {
                TLOGE(WmsLogTag::WMS_ATTRIBUTE, "failed to convert parameter to displayId");
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getGlobalWindowMode",
                    WmErrorCode::WM_ERROR_ILLEGAL_PARAM);
                return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
                    "[window][getGlobalWindowMode]msg: The parameter format is incorrect");
            }
            TLOGI(WmsLogTag::WMS_ATTRIBUTE, "explicit set undefined or null");
        } else if (inputDisplayId < 0) {
            TLOGE(WmsLogTag::WMS_ATTRIBUTE, "invalid displayId value: %{public}" PRId64, inputDisplayId);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getGlobalWindowMode",
                WmErrorCode::WM_ERROR_ILLEGAL_PARAM);
            return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
                "[window][getGlobalWindowMode]msg: Invalid parameter range");
        } else {
            displayId = static_cast<DisplayId>(inputDisplayId);
        }
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [env, task = napiAsyncTask, displayId, where = __func__] {
        GlobalWindowMode globalWinMode = GlobalWindowMode::UNKNOWN;
        WMError errCode = SingletonContainer::Get<WindowManager>().GetGlobalWindowMode(displayId, globalWinMode);
        if (errCode == WMError::WM_OK) {
            TLOGNI(WmsLogTag::WMS_ATTRIBUTE,
                "%{public}s ok, globalWinMode: %{public}u, displayId: %{public}" PRIu64,
                where, static_cast<uint32_t>(globalWinMode), displayId);
            task->Resolve(env, CreateJsValue(env, globalWinMode));
        } else {
            TLOGNE(WmsLogTag::WMS_ATTRIBUTE,
                "%{public}s failed, errCode: %{public}d, displayId: %{public}" PRIu64,
                where, static_cast<int32_t>(errCode), displayId);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getGlobalWindowMode",
                WM_JS_TO_ERROR_CODE_MAP.at(errCode));
            task->Reject(env, JsErrUtils::CreateJsError(env, WM_JS_TO_ERROR_CODE_MAP.at(errCode),
                "[window][getGlobalWindowMode]"));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnGetGlobalWindowMode") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "send event failed, displayId: %{public}" PRIu64, displayId);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getGlobalWindowMode",
            WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY);
        napiAsyncTask->Reject(env,
            CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY),
                "[window][getGlobalWindowMode]msg: Internal task error"));
    }
    return result;
}

napi_value JsWindowManager::OnGetTopNavDestinationName(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_FOUR;
    napi_value argv[ARGC_FOUR] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARGC_ONE) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getTopNavDestinationName", WmErrorCode::WM_ERROR_ILLEGAL_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
            "[window][getTopNavDestinationName]msg: Parameter error: the windowId parameter is required");
    }
    int32_t windowId = 0;
    if (!ConvertFromJsValue(env, argv[0], windowId) || windowId < 1) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "invalid windowId value: %{public}d", windowId);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getTopNavDestinationName", WmErrorCode::WM_ERROR_ILLEGAL_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
            "[window][getTopNavDestinationName]msg: Invalid windowId value, it must be a positive integer");
    }
    std::shared_ptr<std::string> topNavDestNamePtr = std::make_shared<std::string>();
    std::shared_ptr<WMError> errCodePtr = std::make_shared<WMError>(WMError::WM_OK);
    NapiAsyncTask::ExecuteCallback execute = [windowId, topNavDestNamePtr, errCodePtr, where = __func__]() {
        std::string topNavDestName;
        *errCodePtr = SingletonContainer::Get<WindowManager>().GetTopNavDestinationName(windowId, topNavDestName);
        *topNavDestNamePtr = topNavDestName;
        TLOGND(WmsLogTag::WMS_ATTRIBUTE,
            "%{public}s: topNavDestName: %{public}s, windowId: %{public}d, errCode: %{public}d",
            where, topNavDestNamePtr->c_str(), windowId, static_cast<int32_t>(*errCodePtr));
    };
    NapiAsyncTask::CompleteCallback complete = [windowId, topNavDestNamePtr, errCodePtr, where = __func__](
        napi_env env, NapiAsyncTask& task, int32_t status) {
            if (*errCodePtr != WMError::WM_OK) {
                TLOGNE(WmsLogTag::WMS_ATTRIBUTE, "%{public}s failed, errCode: %{public}d, windowId: %{public}d",
                    where, static_cast<int32_t>(*errCodePtr), windowId);
                auto retErrCode = WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY;
                if (WM_JS_TO_ERROR_CODE_MAP.count(*errCodePtr) > 0) {
                    retErrCode = WM_JS_TO_ERROR_CODE_MAP.at(*errCodePtr);
                }
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getTopNavDestinationName", retErrCode);
                task.Reject(env, JsErrUtils::CreateJsError(env, retErrCode,
                    "[window][getTopNavDestinationName]msg: Failed to get the top navigation destination name, "
                    "windowId=" + std::to_string(windowId) + "."));
                return;
            }
            TLOGNI(WmsLogTag::WMS_ATTRIBUTE, "%{public}s ok, topNavDestName: %{public}s, windowId: %{public}d",
                where, topNavDestNamePtr->c_str(), windowId);
            task.Resolve(env, CreateJsValue(env, *topNavDestNamePtr));
        };
    napi_value result = nullptr;
    auto asyncTask = CreateAsyncTask(env, nullptr, std::make_unique<NapiAsyncTask::ExecuteCallback>(std::move(execute)),
        std::make_unique<NapiAsyncTask::CompleteCallback>(std::move(complete)), &result);
    NapiAsyncTask::Schedule("JsWindowManager::OnGetTopNavDestinationName", env, std::move(asyncTask));
    return result;
}

napi_value JsWindowManager::OnGetVisibleWindowInfo(napi_env env, napi_callback_info info)
{
    if (!SceneBoardJudgement::IsSceneBoardEnabled()) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "device not support!");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getVisibleWindowInfo",
            WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT,
            "[window][getVisibleWindowInfo]msg: Capability not supported on this device");
    }
    uint32_t apiVersion = SysCapUtil::GetApiCompatibleVersion();
    if (apiVersion < API_VERSION_18 && !Permission::IsSystemCalling()) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "permission denied!, api%{public}u", apiVersion);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getVisibleWindowInfo",
            WmErrorCode::WM_ERROR_NOT_SYSTEM_APP);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP,
            "[window][getVisibleWindowInfo]msg: Only system applications can call this API");
    } else if (apiVersion >= API_VERSION_18 &&
               !CheckCallingPermission(PermissionConstants::PERMISSION_VISIBLE_WINDOW_INFO)) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "permission denied!, api%{public}u", apiVersion);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getVisibleWindowInfo",
            WmErrorCode::WM_ERROR_NO_PERMISSION);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_NO_PERMISSION,
            "[window][getVisibleWindowInfo]msg: Need ohos.permission.VISIBLE_WINDOW_INFO permission");
    }
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_value lastParam = argc <= 0 || GetType(env, argv[0]) != napi_function ? nullptr : argv[0];
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [env, apiVersion, task = napiAsyncTask, where = __func__]() {
        std::vector<sptr<WindowVisibilityInfo>> infos;
        WmErrorCode ret =
            WM_JS_TO_ERROR_CODE_MAP.at(SingletonContainer::Get<WindowManager>().GetVisibilityWindowInfo(infos));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, CreateJsWindowInfoArrayObject(env, infos));
            TLOGNI(WmsLogTag::WMS_ATTRIBUTE, "%{public}s success: api=%{public}u", where, apiVersion);
        } else {
            TLOGNE(WmsLogTag::WMS_ATTRIBUTE, "%{public}s failed: api=%{public}u", where, apiVersion);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getVisibleWindowInfo", ret);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret,
                "[window][getVisibleWindowInfo]msg: Failed to get the visible window information"));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnGetVisibleWindowInfo") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getVisibleWindowInfo",
            WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY,
                "[window][getVisibleWindowInfo]msg: Internal system error, unable to process the request."));
    }
    return result;
}

napi_value JsWindowManager::OnGetWindowsByCoordinate(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_FOUR;
    napi_value argv[ARGC_FOUR] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < ARGC_ONE || argc > ARGC_FOUR) { // min param num 1, max param num 4
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowsByCoordinate",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getWindowsByCoordinate]msg: Parameter error: the displayId parameter is required");
    }
    int64_t displayId = static_cast<int64_t>(DISPLAY_ID_INVALID);
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], displayId)) {
        TLOGE(WmsLogTag::WMS_PC, "Failed to convert parameter to displayId");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowsByCoordinate",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getWindowsByCoordinate]msg: Failed to convert parameter to displayId");
    }
    if (displayId < 0 ||
        SingletonContainer::Get<DisplayManager>().GetDisplayById(static_cast<uint64_t>(displayId)) == nullptr) {
        TLOGE(WmsLogTag::WMS_PC, "invalid displayId");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowsByCoordinate",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getWindowsByCoordinate]msg: Invalid displayId, the display does not exist, displayId=" +
            std::to_string(displayId));
    }
    int32_t windowNumber = 0;
    if (argc > ARGC_ONE && !ConvertFromJsValue(env, argv[ARGC_ONE], windowNumber)) {
        windowNumber = 0;
    }
    int32_t x = INVALID_COORDINATE;
    if (argc > ARGC_TWO && !ConvertFromJsValue(env, argv[ARGC_TWO], x)) {
        x = INVALID_COORDINATE;
    }
    int32_t y = INVALID_COORDINATE;
    if (argc > ARGC_THREE && !ConvertFromJsValue(env, argv[ARGC_THREE], y)) {
        y = INVALID_COORDINATE;
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [displayId, windowNumber, x, y, env, task = napiAsyncTask] {
        std::vector<int32_t> windowIds;
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(SingletonContainer::Get<WindowManager>().
            GetWindowIdsByCoordinate(static_cast<uint64_t>(displayId), windowNumber, x, y, windowIds));
        if (ret == WmErrorCode::WM_OK) {
            std::vector<sptr<Window>> windows(windowIds.size());
            for (size_t i = 0; i < windowIds.size(); i++) {
                windows[i] = Window::GetWindowWithId(windowIds[i]);
            }
            task->Resolve(env, CreateJsWindowArrayObject(env, windows));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowsByCoordinate", ret);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret,
                "[window][getWindowsByCoordinate]msg: Failed to get the windows by coordinate"));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnGetWindowsByCoordinate") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowsByCoordinate",
            WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY,
                "[window][getWindowsByCoordinate]msg: Internal system error, unable to process the request."));
    }
    return result;
}

napi_value JsWindowManager::OnShiftAppWindowPointerEvent(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_FOUR;
    napi_value argv[ARGC_FOUR] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARGC_TWO) {
        TLOGE(WmsLogTag::WMS_PC, "parameter number is illegal");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.shiftAppWindowPointerEvent",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][shiftAppWindowPointerEvent]msg: Mandatory parameters are left unspecified");
    }
    int32_t sourceWindowId;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], sourceWindowId)) {
        TLOGE(WmsLogTag::WMS_PC, "Failed to convert parameter to sourceWindowId");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.shiftAppWindowPointerEvent",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][shiftAppWindowPointerEvent]msg: Failed to convert parameter to sourceWindowId");
    }
    int32_t targetWindowId;
    if (!ConvertFromJsValue(env, argv[INDEX_ONE], targetWindowId)) {
        TLOGE(WmsLogTag::WMS_PC, "Failed to convert parameter to targetWindowId");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.shiftAppWindowPointerEvent",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][shiftAppWindowPointerEvent]msg: Failed to convert parameter to targetWindowId");
    }
    if (sourceWindowId == static_cast<int32_t>(INVALID_WINDOW_ID) ||
        targetWindowId == static_cast<int32_t>(INVALID_WINDOW_ID)) {
        TLOGE(WmsLogTag::WMS_PC, "invalid sourceWindowId or targetWindowId");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.shiftAppWindowPointerEvent",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][shiftAppWindowPointerEvent]msg: Invalid sourceWindowId or targetWindowId");
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [sourceWindowId, targetWindowId, env, task = napiAsyncTask] {
        WmErrorCode ret = ConvertErrorToCode(SingletonContainer::Get<WindowManager>().
            ShiftAppWindowPointerEvent(sourceWindowId, targetWindowId));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.shiftAppWindowPointerEvent", ret);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, "[window][shiftAppWindowPointerEvent]"));
        }
    };
    napi_status status = napi_send_event(env, std::move(asyncTask), napi_eprio_high, "OnShiftAppWindowPointerEvent");
    if (status != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.shiftAppWindowPointerEvent",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][shiftAppWindowPointerEvent]msg: Internal task error"));
    }
    return result;
}

napi_value JsWindowManager::OnShiftAppWindowTouchEvent(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_FOUR;
    napi_value argv[ARGC_FOUR] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARGC_THREE) {
        TLOGE(WmsLogTag::WMS_PC, "parameter number is illegal");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.shiftAppWindowTouchEvent",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][shiftAppWindowTouchEvent]msg: Mandatory parameters are left unspecified");
    }
    int32_t sourceWindowId = static_cast<int32_t>(INVALID_WINDOW_ID);
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], sourceWindowId)) {
        TLOGE(WmsLogTag::WMS_PC, "Failed to convert parameter to sourceWindowId");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.shiftAppWindowTouchEvent",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][shiftAppWindowTouchEvent]msg: Failed to convert parameter to sourceWindowId");
    }
    int32_t targetWindowId = static_cast<int32_t>(INVALID_WINDOW_ID);
    if (!ConvertFromJsValue(env, argv[INDEX_ONE], targetWindowId)) {
        TLOGE(WmsLogTag::WMS_PC, "Failed to convert parameter to targetWindowId");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.shiftAppWindowTouchEvent",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][shiftAppWindowTouchEvent]msg: Failed to convert parameter to targetWindowId");
    }
    int32_t fingerId = static_cast<int32_t>(INVALID_FINGER_ID);
    if (!ConvertFromJsValue(env, argv[INDEX_TWO], fingerId)) {
        TLOGE(WmsLogTag::WMS_PC, "Failed to convert parameter to fingerId");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.shiftAppWindowTouchEvent",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][shiftAppWindowTouchEvent]msg: Failed to convert parameter to fingerId");
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [sourceWindowId, targetWindowId, fingerId, env, task = napiAsyncTask] {
        if (sourceWindowId <= static_cast<int32_t>(INVALID_WINDOW_ID) ||
            targetWindowId <= static_cast<int32_t>(INVALID_WINDOW_ID) ||
            (fingerId <= static_cast<int32_t>(INVALID_FINGER_ID))) {
            TLOGE(WmsLogTag::WMS_PC, "invalid sourceWindowId or targetWindowId or fingerId");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.shiftAppWindowTouchEvent",
                WmErrorCode::WM_ERROR_ILLEGAL_PARAM);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
                        "[window][shiftAppWindowTouchEvent]msg: Invalid sourceWindowId or targetWindowId or fingerId"));
            return;
        }
        WmErrorCode ret = ConvertErrorToCode(SingletonContainer::Get<WindowManager>().
            ShiftAppWindowPointerEvent(sourceWindowId, targetWindowId, fingerId));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.shiftAppWindowTouchEvent", ret);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, "[window][shiftAppWindowTouchEvent]"));
        }
    };
    napi_status status = napi_send_event(env, std::move(asyncTask), napi_eprio_high, "OnShiftAppWindowTouchEvent");
    if (status != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.shiftAppWindowTouchEvent",
            WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY,
            "[window][shiftAppWindowTouchEvent]msg: Internal task error"));
    }
    return result;
}

napi_value JsWindowManager::OnNotifyScreenshotEvent(napi_env env, napi_callback_info info)
{
    TLOGI(WmsLogTag::WMS_ATTRIBUTE, "[NAPI]");
    size_t argc = ARGC_FOUR;
    napi_value argv[ARGC_FOUR] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARGC_ONE) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.notifyScreenshotEvent",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][notifyScreenshotEvent]msg: Parameter error: the type parameter is required");
    }
    int32_t type = static_cast<int32_t>(ScreenshotEventType::END);
    if (!ConvertFromJsValue(env, argv[0], type) ||
        type < static_cast<int32_t>(ScreenshotEventType::START) ||
        type >= static_cast<int32_t>(ScreenshotEventType::END)) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Failed to convert parameter to type");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.notifyScreenshotEvent",
            WmErrorCode::WM_ERROR_ILLEGAL_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
            "[window][notifyScreenshotEvent]msg: Invalid type value, it must be a valid ScreenshotEventType");
    }
    ScreenshotEventType screenshotEventType = static_cast<ScreenshotEventType>(type);
    std::shared_ptr<WmErrorCode> errCodePtr = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    const char* const where = __func__;
    auto execute = [errCodePtr, screenshotEventType, where] {
        *errCodePtr = WM_JS_TO_ERROR_CODE_MAP.at(
            SingletonContainer::Get<WindowManager>().NotifyScreenshotEvent(screenshotEventType));
        TLOGNI(WmsLogTag::WMS_ATTRIBUTE, "%{public}s end, event: %{public}d, result: %{public}d",
            where, screenshotEventType, *errCodePtr);
    };
    auto complete = [errCodePtr, where](napi_env env, NapiAsyncTask& task, int32_t status) {
        if (*errCodePtr == WmErrorCode::WM_OK) {
            task.Resolve(env, NapiGetUndefined(env));
        } else {
            TLOGNE(WmsLogTag::WMS_ATTRIBUTE, "%{public}s failed, result: %{public}d", where, *errCodePtr);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.notifyScreenshotEvent", *errCodePtr);
            task.Reject(env, JsErrUtils::CreateJsError(env, *errCodePtr,
                "[window][notifyScreenshotEvent]msg: Failed to notify the screenshot event"));
        }
    };
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnNotifyScreenshotEvent",
        env, CreateAsyncTaskWithLastParam(env, nullptr, std::move(execute), std::move(complete), &result));
    return result;
}

napi_value JsWindowManager::OnCreateUIEffectController(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_FOUR;
    napi_value argv[ARGC_FOUR] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc > 0) {
        TLOGE(WmsLogTag::WMS_ANIMATION, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    struct ControllerParam {
        std::unique_ptr<JsUIEffectController> controller;
        WMError errCode;
    };
    std::shared_ptr<ControllerParam> param = std::make_shared<ControllerParam>();
    NapiAsyncTask::ExecuteCallback execute = [param]() {
        if (param == nullptr) {
            return;
        }
        param->controller = std::make_unique<JsUIEffectController>();
        param->errCode = param->controller->Init();
    };
    NapiAsyncTask::CompleteCallback complete =
        [param](napi_env env, NapiAsyncTask& task, int32_t status) {
            if (param == nullptr) {
                task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY,
                    "param is nullptr, system abnormal"));
                return;
            }
            if (param->errCode != WMError::WM_OK) {
                task.Reject(env, JsErrUtils::CreateJsError(env, WM_JS_TO_ERROR_CODE_MAP.at(param->errCode)));
                return;
            }
            if (param->controller == nullptr) {
                task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    "get nullptr controller"));
                return;
            }
            napi_value object = nullptr;
            napi_status ret = JsUIEffectController::CreateJsObject(env, param->controller.release(), object);
            if (ret == napi_status::napi_ok) {
                task.Resolve(env, object);
            } else {
                task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY));
            }
        };
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindowManager::OnCreateUIEffectController",
        env, CreateAsyncTaskWithLastParam(env, nullptr, std::move(execute), std::move(complete), &result));
    return result;
}

/** @note @window.hierarchy */
napi_value JsWindowManager::OnSetSpecificSystemWindowZIndex(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    uint32_t windowTypeValue = 0;
    if (!ConvertFromJsValue(env, argv[0], windowTypeValue)) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "failed to convert paramter to windowType");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSpecificSystemWindowZIndex",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setSpecificSystemWindowZIndex]msg:failed to convert paramter to windowType");
    }
    WindowType windowType;
    if (windowTypeValue >= static_cast<uint32_t>(ApiWindowType::TYPE_BASE) &&
        windowTypeValue < static_cast<uint32_t>(ApiWindowType::TYPE_END)) {
        windowType = JS_TO_NATIVE_WINDOW_TYPE_MAP.at(static_cast<ApiWindowType>(windowTypeValue));
    } else {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "invalid windowType");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSpecificSystemWindowZIndex",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setSpecificSystemWindowZIndex]msg:failed to convert paramter to windowType");
    }
    if (!WindowHelper::IsSupportSetZIndexWindow(windowType)) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "windowType not support %{public}d", windowType);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSpecificSystemWindowZIndex",
            WmErrorCode::WM_ERROR_INVALID_CALLING);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][setSpecificSystemWindowZIndex]msg:windowType not support");
    }
    int32_t zIndex = 0;
    if (!ConvertFromJsValue(env, argv[1], zIndex)) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "failed to convert paramter to zIndex");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSpecificSystemWindowZIndex",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setSpecificSystemWindowZIndex]msg:failed to convert paramter to zIndex");
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [windowType, zIndex, env, task = napiAsyncTask] {
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(SingletonContainer::Get<WindowManager>().
            SetSpecificSystemWindowZIndex(windowType, zIndex));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSpecificSystemWindowZIndex", ret);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret,
                "[window][setSpecificSystemWindowZIndex]msg:set failed"));
        }
    };
    napi_status status = napi_send_event(env, std::move(asyncTask), napi_eprio_high, "OnSetSpecificSystemWindowZIndex");
    if (status != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSpecificSystemWindowZIndex",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
            "[window][setSpecificSystemWindowZIndex]msg:send event failed"));
    }
    return result;
}

napi_value JsWindowManager::CreateSubWindowAndBindParent(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LIFE, "[NAPI]");
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnCreateSubWindowAndBindParent(env, info) : nullptr;
}

napi_value JsWindowManager::OnCreateSubWindowAndBindParent(napi_env env, napi_callback_info info)
{
    TLOGI(WmsLogTag::WMS_LIFE, "[NAPI]");
    if (!Permission::IsSystemCalling()) {
        TLOGE(WmsLogTag::WMS_LIFE, "Permission denied!");
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP,
            "[window][OnCreateSubWindowAndBindParent]msg: Permission denied."));
        return NapiGetUndefined(env);
    }
    size_t argc = ARGC_FOUR;
    napi_value argv[ARGC_FOUR] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < ARGC_FOUR) {
        TLOGE(WmsLogTag::WMS_LIFE, "Argc is invalid: %{public}zu", argc);
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][OnCreateSubWindowAndBindParent]msg: Argc is invalid."));
        return NapiGetUndefined(env);
    }
    std::string windowName;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], windowName)) {
        TLOGE(WmsLogTag::WMS_LIFE, "Failed to convert parameter to windowName");
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][OnCreateSubWindowAndBindParent]msg: Failed to convert parameter to windowName."));
        return NapiGetUndefined(env);
    }
    int32_t parentId = INVALID_WINDOW_ID;
    if (!ConvertFromJsValue(env, argv[INDEX_ONE], parentId)) {
        TLOGE(WmsLogTag::WMS_LIFE, "Failed to convert parameter to parentId");
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][OnCreateSubWindowAndBindParent]msg: Failed to convert parameter to parentId."));
        return NapiGetUndefined(env);
    }
    napi_value ctx = GetType(env, argv[INDEX_TWO]) == napi_object ? argv[INDEX_TWO] : nullptr;
    void* contextPtr = nullptr;
    WMError errCode = WMError::WM_OK;
    GetNativeContext(env, ctx, contextPtr, errCode);
    if (errCode != WMError::WM_OK || contextPtr == nullptr) {
        TLOGE(WmsLogTag::WMS_LIFE, "Failed to convert parameter to contextPtr");
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][OnCreateSubWindowAndBindParent]msg: Failed to convert parameter to contextPtr."));
        return NapiGetUndefined(env);
    }
    napi_value callback = argv[INDEX_THREE];
    if (callback == nullptr || !NapiIsCallable(env, callback)) {
        TLOGE(WmsLogTag::WMS_LIFE, "Failed to parse window event listener.");
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][OnCreateSubWindowAndBindParent]msg: Failed to parse window event listener."));
        return NapiGetUndefined(env);
    }
    napi_ref callbackRef;
    napi_status status = napi_create_reference(env, callback, 1, &callbackRef);
    if (status != napi_ok) {
        TLOGE(WmsLogTag::WMS_LIFE, "Failed to napi create reference.");
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][OnCreateSubWindowAndBindParent]msg: Failed to parse window event listener."));
        return NapiGetUndefined(env);
    }

    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [this, windowName, parentId, contextPtr, callbackRef, env,
        task = napiAsyncTask, where = __func__] {
        auto context = static_cast<std::weak_ptr<AbilityRuntime::Context>*>(contextPtr);
        if (context == nullptr) {
            TLOGNE(WmsLogTag::WMS_LIFE, "%{public}s context is nullptr", where);
            napi_delete_reference(env, callbackRef);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY,
                "[window][CreateSubWindowAndBindParent]msg: Context is nullptr"));
            return;
        }
        sptr<WindowOption> windowOption = sptr<WindowOption>::MakeSptr();
        if (windowOption == nullptr) {
            TLOGNE(WmsLogTag::WMS_LIFE, "%{public}s new window option failed", where);
            napi_delete_reference(env, callbackRef);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY,
                "[window][CreateSubWindowAndBindParent]msg: New window option failed"));
            return;
        }
        windowOption->SetWindowName(windowName);
        windowOption->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
        windowOption->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
        windowOption->SetOnlySupportSceneBoard(true);
        windowOption->SetParentId(parentId);
        windowOption->SetWindowTag(WindowTag::SUB_WINDOW);
        windowOption->SetIsCrossProcessWindow(true);
        WMError wmError = WMError::WM_OK;
        sptr<Window> subWindow = Window::Create(windowName, windowOption, context->lock(), wmError);
        if (subWindow == nullptr || wmError != WMError::WM_OK) {
            TLOGNE(WmsLogTag::WMS_LIFE, "%{public}s create window failed", where);
            napi_delete_reference(env, callbackRef);
            auto retIt = WM_JS_TO_ERROR_CODE_MAP.find(wmError);
            WmErrorCode ret = (retIt != WM_JS_TO_ERROR_CODE_MAP.end()) ?
                retIt->second : WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY;
            task->Reject(env, JsErrUtils::CreateJsError(env, ret,
                "[window][CreateSubWindowAndBindParent]msg: Create window failed"));
            return;
        }

        napi_value callbackValue;
        napi_get_reference_value(env, callbackRef, &callbackValue);
        std::string errMsg;
        WmErrorCode registerResult = registerManager_->RegisterListener(subWindow, "parentLifecycleEvent",
            CaseType::CASE_WINDOW, env, callbackValue, errMsg);
        if (registerResult != WmErrorCode::WM_OK) {
            TLOGNE(WmsLogTag::WMS_LIFE, "%{public}s register listener failed", where);
            napi_delete_reference(env, callbackRef);
            auto destroyRet = subWindow->Destroy();
            if (destroyRet != WMError::WM_OK) {
                TLOGNE(WmsLogTag::WMS_LIFE, "%{public}s destroy window failed, ret=%{public}d", where, destroyRet);
            }
            task->Reject(env, JsErrUtils::CreateJsError(env, registerResult,
                "[window][CreateSubWindowAndBindParent]msg: " + (errMsg.empty()? "Create window failed" : errMsg)));
            return;
        }
        napi_delete_reference(env, callbackRef);

        task->Resolve(env, CreateJsWindowObject(env, subWindow));
        TLOGNI(WmsLogTag::WMS_LIFE, "%{public}s window created, name=%{public}s, id=%{public}u",
            where, windowName.c_str(), subWindow->GetWindowId());
    };
    if (napi_send_event(env, asyncTask, napi_eprio_vip, "OnCreateSubWindowAndBindParent") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_LIFE, "napi send event failed, window state is abnormal");
        napi_delete_reference(env, callbackRef);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][OnCreateSubWindowAndBindParent]msg: Send event failed."));
    }
    return result;
}

napi_value JsWindowManager::OnMoveMainWindowToTargetDisplay(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_THREE;
    napi_value argv[ARGC_THREE] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARGC_TWO && argc != ARGC_THREE) {
        TLOGE(WmsLogTag::WMS_LIFE, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    int64_t displayId = static_cast<int64_t>(DISPLAY_ID_INVALID);
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], displayId)) {
        TLOGE(WmsLogTag::WMS_LIFE, "failed to convert parameter to displayId");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][moveMainWindowToTargetDisplay]msg: failed to convert parameter to displayId");
    }
    if (displayId < 0) {
        TLOGE(WmsLogTag::WMS_LIFE, "invalid displayId");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_DISPLAY,
            "[window][moveMainWindowToTargetDisplay]msg: parameter verfication failed");
    }
    int32_t windowId = 0;
    if (!ConvertFromJsValue(env, argv[INDEX_ONE], windowId)) {
        TLOGE(WmsLogTag::WMS_LIFE, "failed to convert parameter to windowId");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][moveMainWindowToTargetDisplay]msg: failed to convert parameter to windowId");
    }
    int32_t userId = -1;
    if (argc == ARGC_THREE && argv[INDEX_TWO] != nullptr) {
        if (!ConvertFromJsValue(env, argv[INDEX_TWO], userId)) {
            TLOGE(WmsLogTag::WMS_LIFE, "failed to convert parameter to userId");
            return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
                "[window][moveMainWindowToTargetDisplay]msg: failed to convert parameter to userId");
        }
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [displayId, windowId, userId, env, task = napiAsyncTask] {
        WMError err = WindowManager::GetInstance(userId).
            MoveMainWindowToTargetDisplay(static_cast<DisplayId>(displayId), windowId);
        if (err == WMError::WM_DO_NOTHING) {
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
                "[window][moveMainWindowToTargetDisplay]msg: Parameter error. "
                "Possible cause: 1. The userId is not exist."));
        } else {
            WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(err);
            if (ret == WmErrorCode::WM_OK) {
                task->Resolve(env, NapiGetUndefined(env));
            } else {
                task->Reject(env, JsErrUtils::CreateJsError(env, ret,
                    "[window][moveMainWindowToTargetDisplay]msg: move failed"));
            }
        }
    };
    napi_status status = napi_send_event(env, std::move(asyncTask), napi_eprio_high, "OnMoveMainWindowToTargetDisplay");
    if (status != napi_status::napi_ok) {
        napiAsyncTask->Reject(env, CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
            "[window][moveMainWindowToTargetDisplay]msg: send event failed"));
    }
    return result;
}

napi_value JsWindowManager::SetWindowPosition(napi_env env, napi_callback_info info)
{
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnSetWindowPosition(env, info) : nullptr;
}

napi_value JsWindowManager::OnSetWindowPosition(napi_env env, napi_callback_info info)
{
    size_t argc = ARGC_ONE;
    napi_value argv[ARGC_ONE] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < ARGC_ONE) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "argc is invalid");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowPosition]msg: Mandatory parameters are left unspecified");
    }
    WindowPositionInfo windowPositionInfo;
    WmErrorCode errorCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    if (!ParseWindowPositionInfo(env, argv[INDEX_ZERO], windowPositionInfo, errorCode)) {
        if (errorCode == WmErrorCode::WM_ERROR_ILLEGAL_PARAM) {
            return NapiThrowError(env, errorCode,
                "[window][setWindowPosition]msg: The windowPositions list exceeds the maximum size of 50.");
        }
        return NapiThrowError(env, errorCode,
            "[window][setWindowPosition]msg: The windowPositions list is empty, the windowId is invalid, "
            "or the insertAfter value is invalid.");
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [windowPositionInfo, env, task = napiAsyncTask] {
        WMError wmError = SingletonContainer::Get<WindowManager>().SetWindowPosition(windowPositionInfo);
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(wmError);
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowPosition", ret);
            std::string errMsg = WindowFocusErrorMsgHelper::GetErrorMsg(
                WindowFocusApiType::SET_WINDOW_POSITION, wmError);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, errMsg));
        }
    };
    napi_status status = napi_send_event(env, std::move(asyncTask), napi_eprio_high, "OnSetWindowPosition");
    if (status != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowPosition",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
            "[window][setWindowPosition]msg: send event failed"));
    }
    return result;
}

napi_value JsWindowManager::OnMoveTargetWindow(napi_env env, napi_callback_info info)
{
    if (!Permission::IsSystemCalling()) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "move target window permission denied!");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP,
            "[window][moveTargetWindow]msg: not system application");
    }

    size_t argc = ARGC_THREE;
    napi_value argv[ARGC_THREE] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARGC_THREE) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }

    int32_t windowId = 0;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], windowId) || windowId <= 0) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "failed to convert parameter to windowId");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][moveTargetWindow]msg: failed to convert parameter to windowId");
    }
    int32_t posX = 0;
    if (!ConvertFromJsValue(env, argv[INDEX_ONE], posX)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "failed to convert parameter to x");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][moveTargetWindow]msg: failed to convert parameter to x");
    }
    int32_t posY = 0;
    if (!ConvertFromJsValue(env, argv[INDEX_TWO], posY)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "failed to convert parameter to y");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][moveTargetWindow]msg: failed to convert parameter to y");
    }

    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [windowId, posX, posY, env, task = napiAsyncTask] {
        WMError err = WindowManager::GetInstance().MoveTargetWindow(windowId, posX, posY);
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(err);
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            task->Reject(env, JsErrUtils::CreateJsError(env, ret,
                "[window][moveTargetWindow]msg: move target window failed"));
        }
    };
    napi_status status = napi_send_event(env, std::move(asyncTask), napi_eprio_high, "OnMoveTargetWindow");
    if (status != napi_status::napi_ok) {
        napiAsyncTask->Reject(env, CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
            "[window][moveTargetWindow]msg: send event failed"));
    }
    return result;
}

napi_value JsWindowManager::MoveTargetWindow(napi_env env, napi_callback_info info)
{
    TLOGI(WmsLogTag::WMS_LAYOUT, "[JsWindowManager][moveTargetWindow] is called");
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnMoveTargetWindow(env, info) : nullptr;
}

bool JsWindowManager::ParseResizeWindowParams(napi_env env, napi_callback_info info, int32_t& windowId,
    int32_t& width, int32_t& height)
{
    size_t argc = ARGC_THREE;
    napi_value argv[ARGC_THREE] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARGC_THREE) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Argc is invalid: %{public}zu", argc);
        NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
        return false;
    }

    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], windowId) || windowId <= 0) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "failed to convert parameter to windowId");
        NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][resizeWindow]msg: failed to convert parameter to windowId");
        return false;
    }
    if (!ConvertFromJsValue(env, argv[INDEX_ONE], width)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "failed to convert parameter to width");
        NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][resizeWindow]msg: failed to convert parameter to width");
        return false;
    }
    if (!ConvertFromJsValue(env, argv[INDEX_TWO], height)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "failed to convert parameter to height");
        NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][resizeWindow]msg: failed to convert parameter to height");
        return false;
    }
    if (width <= 0 || height <= 0) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "invalid size, width: %{public}d, height: %{public}d", width, height);
        NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][resizeWindow]msg: width and height must be positive integers");
        return false;
    }
    return true;
}

napi_value JsWindowManager::OnResizeWindow(napi_env env, napi_callback_info info)
{
    if (!Permission::IsSystemCalling()) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "resize target window permission denied!");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP,
            "[window][resizeWindow]msg: not system application");
    }

    int32_t windowId = 0;
    int32_t width = 0;
    int32_t height = 0;
    if (!ParseResizeWindowParams(env, info, windowId, width, height)) {
        return NapiGetUndefined(env);
    }

    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [windowId, width, height, env, task = napiAsyncTask] {
        WMError err = WindowManager::GetInstance().ResizeWindow(windowId, width, height);
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(err);
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            task->Reject(env, JsErrUtils::CreateJsError(env, ret,
                "[window][resizeWindow]msg: resize window failed"));
        }
    };
    napi_status status = napi_send_event(env, std::move(asyncTask), napi_eprio_high, "OnResizeWindow");
    if (status != napi_status::napi_ok) {
        napiAsyncTask->Reject(env, CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
            "[window][resizeWindow]msg: send event failed"));
    }
    return result;
}

napi_value JsWindowManager::ResizeWindow(napi_env env, napi_callback_info info)
{
    TLOGI(WmsLogTag::WMS_LAYOUT, "[JsWindowManager][resizeWindow] is called");
    JsWindowManager* me = CheckParamsAndGetThis<JsWindowManager>(env, info);
    return (me != nullptr) ? me->OnResizeWindow(env, info) : nullptr;
}

napi_value JsWindowManagerInit(napi_env env, napi_value exportObj)
{
    WLOGFD("JsWindowManagerInit");

    if (env == nullptr || exportObj == nullptr) {
        WLOGFE("JsWindowManagerInit env or exportObj is nullptr");
        return nullptr;
    }

    std::unique_ptr<JsWindowManager> jsWinManager = std::make_unique<JsWindowManager>();
    napi_wrap(env, exportObj, jsWinManager.release(), JsWindowManager::Finalizer, nullptr, nullptr);
    napi_set_named_property(env, exportObj, "WindowType", WindowTypeInit(env));
    napi_set_named_property(env, exportObj, "AvoidAreaType", AvoidAreaTypeInit(env));
    napi_set_named_property(env, exportObj, "WindowMode", WindowModeInit(env));
    napi_set_named_property(env, exportObj, "SplitRatioPreference", SplitRatioPreferenceInit(env));
    napi_set_named_property(env, exportObj, "GlobalWindowMode", GlobalWindowModeInit(env));
    napi_set_named_property(env, exportObj, "OcclusionState", WindowOcclusionStateInit(env));
    napi_set_named_property(env, exportObj, "ScreenshotEventType", ScreenshotEventTypeInit(env));
    napi_set_named_property(env, exportObj, "ColorSpace", ColorSpaceInit(env));
    napi_set_named_property(env, exportObj, "WindowStageEventType", WindowStageEventTypeInit(env));
    napi_set_named_property(env, exportObj, "WindowStageLifecycleEventType", WindowStageLifecycleEventTypeInit(env));
    napi_set_named_property(env, exportObj, "WindowAnchor", WindowAnchorInit(env));
    napi_set_named_property(env, exportObj, "PixelUnit", PixelUnitInit(env));
    napi_set_named_property(env, exportObj, "WindowEventType", WindowEventTypeInit(env));
    napi_set_named_property(env, exportObj, "FocusChangeReason", FocusChangeReasonInit(env));
    napi_set_named_property(env, exportObj, "WindowLayoutMode", WindowLayoutModeInit(env));
    napi_set_named_property(env, exportObj, "Orientation", OrientationInit(env));
    napi_set_named_property(env, exportObj, "OrientationExecutionResult", OrientationExecutionResultInit(env));
    napi_set_named_property(env, exportObj, "BlurStyle", BlurStyleInit(env));
    napi_set_named_property(env, exportObj, "WmErrorCode", WindowErrorCodeInit(env));
    napi_set_named_property(env, exportObj, "WMError", WindowErrorInit(env));
    napi_set_named_property(env, exportObj, "WindowStatusType", WindowStatusTypeInit(env));
    napi_set_named_property(env, exportObj, "RectChangeReason", RectChangeReasonInit(env));
    napi_set_named_property(env, exportObj, "MaximizePresentation", MaximizePresentationInit(env));
    napi_set_named_property(env, exportObj, "AcrossDisplayPresentation", AcrossDisplayPresentationInit(env));
    napi_set_named_property(env, exportObj, "ExtensionWindowAttribute", ExtensionWindowAttributeInit(env));
    napi_set_named_property(env, exportObj, "WindowPostureMode", WindowPostureModeInit(env));
    napi_set_named_property(env, exportObj, "ModalityType", ModalityTypeInit(env));
    napi_set_named_property(env, exportObj, "RotationChangeType", RotationChangeTypeInit(env));
    napi_set_named_property(env, exportObj, "RotationInfoType", RotationInfoTypeInit(env));
    napi_set_named_property(env, exportObj, "RectType", RectTypeInit(env));
    napi_set_named_property(env, exportObj, "AnimationType", AnimationTypeInit(env));
    napi_set_named_property(env, exportObj, "WindowTransitionType", WindowTransitionTypeInit(env));
    napi_set_named_property(env, exportObj, "WindowAnimationCurve", WindowAnimationCurveInit(env));
    napi_set_named_property(env, exportObj, "WindowPosition", WindowPositionInit(env));

    const char *moduleName = "JsWindowManager";
    BindNativeFunction(env, exportObj, "create", moduleName, JsWindowManager::Create);
    BindNativeFunction(env, exportObj, "createWindow", moduleName, JsWindowManager::CreateWindow);
    BindNativeFunction(env, exportObj, "find", moduleName, JsWindowManager::FindWindow);
    BindNativeFunction(env, exportObj, "findWindow", moduleName, JsWindowManager::FindWindowSync);
    BindNativeFunction(env, exportObj, "on", moduleName, JsWindowManager::RegisterWindowManagerCallback);
    BindNativeFunction(env, exportObj, "off", moduleName, JsWindowManager::UnregisterWindowMangerCallback);
    BindNativeFunction(env, exportObj, "onApplicationFocusStateChange", moduleName,
        JsWindowManager::RegisterApplicationFocusStateChangeCallback);
    BindNativeFunction(env, exportObj, "offApplicationFocusStateChange", moduleName,
        JsWindowManager::UnregisterApplicationFocusStateChangeCallback);
    BindNativeFunction(env, exportObj, "getTopWindow", moduleName, JsWindowManager::GetTopWindow);
    BindNativeFunction(env, exportObj, "getLastWindow", moduleName, JsWindowManager::GetLastWindow);
    BindNativeFunction(env, exportObj, "getSnapshot", moduleName, JsWindowManager::GetSnapshot);
    BindNativeFunction(env, exportObj, "minimizeAll", moduleName, JsWindowManager::MinimizeAll);
    BindNativeFunction(env, exportObj, "minimizeAllWithExclusion", moduleName,
        JsWindowManager::MinimizeAllWithExclusion);
    BindNativeFunction(env, exportObj, "toggleShownStateForAllAppWindows", moduleName,
        JsWindowManager::ToggleShownStateForAllAppWindows);
    BindNativeFunction(env, exportObj, "setWindowLayoutMode", moduleName, JsWindowManager::SetWindowLayoutMode);
    BindNativeFunction(env, exportObj, "setGestureNavigationEnabled", moduleName,
        JsWindowManager::SetGestureNavigationEnabled);
    BindNativeFunction(env, exportObj, "setWaterMarkImage", moduleName, JsWindowManager::SetWaterMarkImage);
    BindNativeFunction(env, exportObj, "setWatermarkImageForAppWindows", moduleName,
        JsWindowManager::SetWatermarkImageForApp);
    BindNativeFunction(env, exportObj, "shiftAppWindowFocus", moduleName, JsWindowManager::ShiftAppWindowFocus);
    BindNativeFunction(env, exportObj, "getAllWindowLayoutInfo", moduleName, JsWindowManager::GetAllWindowLayoutInfo);
    BindNativeFunction(env, exportObj, "getAllMainWindowInfo", moduleName, JsWindowManager::GetAllMainWindowInfo);
    BindNativeFunction(env, exportObj, "getMainWindowSnapshot", moduleName, JsWindowManager::GetMainWindowSnapshot);
    BindNativeFunction(env, exportObj, "getGlobalWindowMode", moduleName, JsWindowManager::GetGlobalWindowMode);
    BindNativeFunction(env, exportObj, "getTopNavDestinationName", moduleName,
        JsWindowManager::GetTopNavDestinationName);
    BindNativeFunction(env, exportObj, "getVisibleWindowInfo", moduleName, JsWindowManager::GetVisibleWindowInfo);
    BindNativeFunction(env, exportObj, "getWindowsByCoordinate", moduleName, JsWindowManager::GetWindowsByCoordinate);
    BindNativeFunction(env, exportObj, "shiftAppWindowPointerEvent", moduleName,
        JsWindowManager::ShiftAppWindowPointerEvent);
    BindNativeFunction(env, exportObj, "setStartWindowBackgroundColor", moduleName,
        JsWindowManager::SetStartWindowBackgroundColor);
    BindNativeFunction(env, exportObj, "shiftAppWindowTouchEvent", moduleName,
        JsWindowManager::ShiftAppWindowTouchEvent);
    BindNativeFunction(env, exportObj, "notifyScreenshotEvent", moduleName,
        JsWindowManager::NotifyScreenshotEvent);
    BindNativeFunction(env, exportObj, "createUIEffectController", moduleName,
        JsWindowManager::CreateUIEffectController);
    BindNativeFunction(env, exportObj, "setSpecificSystemWindowZIndex", moduleName,
        JsWindowManager::SetSpecificSystemWindowZIndex);
    BindNativeFunction(env, exportObj, "createSubWindowAndBindParent", moduleName,
        JsWindowManager::CreateSubWindowAndBindParent);
    BindNativeFunction(env, exportObj, "moveMainWindowToTargetDisplay", moduleName,
        JsWindowManager::MoveMainWindowToTargetDisplay);
    BindNativeFunction(env, exportObj, "setWindowPosition", moduleName,
        JsWindowManager::SetWindowPosition);
    BindNativeFunction(env, exportObj, "moveTargetWindow", moduleName, JsWindowManager::MoveTargetWindow);
    BindNativeFunction(env, exportObj, "resizeWindow", moduleName, JsWindowManager::ResizeWindow);
    return NapiGetUndefined(env);
}
}  // namespace Rosen
}  // namespace OHOS
