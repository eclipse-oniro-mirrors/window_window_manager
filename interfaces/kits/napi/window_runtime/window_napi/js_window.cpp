/*
 * Copyright (c) 2021-2023 Huawei Device Co., Ltd.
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

#include "js_window.h"
#include <memory>
#include <new>
#include <optional>

#ifndef WINDOW_PREVIEW
#include "js_transition_controller.h"
#else
#include "mock/js_transition_controller.h"
#endif

#include "js_err_utils.h"
#include "js_window_animation_utils.h"
#include "js_window_utils.h"
#include "window.h"
#include "window_focus_error_msg_helper.h"
#include "window_helper.h"
#include "window_histogram_management.h"
#include "window_manager_hilog.h"
#include "window_option.h"
#include "wm_math.h"
#include "pixel_map.h"
#include "pixel_map_napi.h"
#include "napi_remote_object.h"
#include "napi_common_want.h"
#include "permission.h"
#include "request_info.h"
#include "ui_content.h"
#include "window_histogram_management.h"

namespace OHOS {
namespace Rosen {
using namespace AbilityRuntime;
namespace {
constexpr HiviewDFX::HiLogLabel LABEL = {LOG_CORE, HILOG_DOMAIN_WINDOW, "JsWindow"};
constexpr Rect g_emptyRect = {0, 0, 0, 0};
constexpr int32_t MIN_DECOR_HEIGHT = 37;
constexpr int32_t MAX_DECOR_HEIGHT = 112;
constexpr size_t INDEX_ZERO = 0;
constexpr size_t INDEX_ONE = 1;
constexpr size_t INDEX_TWO = 2;
constexpr size_t INDEX_THREE = 3;
constexpr size_t ONE_PARAMS_SIZE = 1;
constexpr size_t TWO_PARAMS_SIZE = 2;
constexpr size_t THREE_PARAMS_SIZE = 3;
constexpr size_t FOUR_PARAMS_SIZE = 4;
constexpr size_t ARG_COUNT_ZERO = 0;
constexpr size_t ARG_COUNT_ONE = 1;
constexpr size_t ARG_COUNT_TWO = 2;
constexpr double MIN_GRAY_SCALE = 0.0;
constexpr double MAX_GRAY_SCALE = 1.0;
constexpr uint32_t DEFAULT_WINDOW_MAX_WIDTH = 3840;
constexpr int32_t HISTOGRAM_BOOLEAN_COUNTS = 1;
constexpr DisplayId VIRTUAL_DISPLAY_ID_MIN = 500;
constexpr DisplayId VIRTUAL_DISPLAY_ID_MAX = 900;
constexpr DisplayId VIRTUAL_DISPLAY_ID_EXT_MIN = 1000;

#define APPEND_ERROR_MESSAGE(errorMsg, errMsg)    \
    do {                                          \
        if (!(errMsg).empty()) {                  \
            (errorMsg) += ": " + (errMsg);        \
        }                                         \
    } while (0)

#define APPEND_ERROR_MESSAGE_PTR(errorMsg, errMsgPtr)    \
    do {                                                 \
        if ((errMsgPtr) && !(errMsgPtr)->empty()) {      \
            (errorMsg) += ": " + *(errMsgPtr);           \
        }                                                \
    } while (0)

static bool IsVirtualDisplay(DisplayId displayId)
{
    return (displayId >= VIRTUAL_DISPLAY_ID_MIN && displayId <= VIRTUAL_DISPLAY_ID_MAX) ||
           (displayId >= VIRTUAL_DISPLAY_ID_EXT_MIN);
}
}

static thread_local std::map<std::string, std::shared_ptr<NativeReference>> g_jsWindowMap;
static std::mutex g_mutex;

static void RemoveJsWindowRef(const std::string& windowName)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    g_jsWindowMap.erase(windowName);
    TLOGNI(WmsLogTag::WMS_LIFE, "Remove window %{public}s", windowName.c_str());
}

void JsWindow::NotifyJsWindowDestroyed(napi_env env, const std::string& windowName,
    std::shared_ptr<NativeReference> jsWindowRef, bool isOwnerThread)
{
    auto task = [env, windowName, jsWindowRef, isOwnerThread]() mutable {
        if (jsWindowRef == nullptr) {
            jsWindowRef = FindJsWindowObject(windowName);
            if (jsWindowRef == nullptr) {
                TLOGE(WmsLogTag::WMS_LIFE, "Can not find window %{public}s ", windowName.c_str());
                return;
            }
        }
        napi_value obj = jsWindowRef->GetNapiValue();
        if (obj == nullptr) {
            return;
        }
        if (!isOwnerThread) {
            // Do not let an old task destroy a new window with the same name.
            JsWindow* jsWindow = nullptr;
            if (napi_unwrap(env, obj, reinterpret_cast<void**>(&jsWindow)) != napi_ok ||
                jsWindow == nullptr || !jsWindow->isDestroyed_) {
                return;
            }
            RemoveJsWindowRef(windowName);
        }
        napi_value jsIsDestroyed = nullptr;
        if (napi_get_boolean(env, true, &jsIsDestroyed) != napi_ok) {
            TLOGE(WmsLogTag::WMS_LIFE, "Failed to create destroyed flag");
            return;
        }
        napi_status status = napi_set_named_property(env, obj, "isDestroyed", jsIsDestroyed);
        if (status != napi_ok) {
            TLOGE(WmsLogTag::WMS_LIFE, "Failed to set isDestroyed, status=%{public}d", status);
        }
    };
    if (napi_send_event(env, task, napi_eprio_high, "NotifyWindowDestroyed") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_LIFE, "napi send event failed when notify destroyed");
    }
}

static int g_ctorCnt = 0;
static int g_dtorCnt = 0;
static int g_finalizerCnt = 0;
std::atomic<uint32_t> JsWindow::orientationExecutionResultPromiseIdGenerator_ = 0;
std::unordered_map<uint32_t, std::shared_ptr<AbilityRuntime::NapiAsyncTask>> JsWindow::orientationExecutionResultPromiseMap_;
std::mutex JsWindow::orientationExecutionResultMapMutex_;
JsWindow::JsWindow(const sptr<Window>& window, napi_env env)
    : windowToken_(window), registerManager_(std::make_unique<JsWindowRegisterManager>()), env_(env)
{
    NotifyNativeWinDestroyFunc func = [this](const std::string& windowName) {
        SetWindowToken(nullptr);
        isDestroyed_ = true;

        napi_env env = env_;
        if (env == nullptr || windowName.empty()) {
            return;
        }
        auto engine = reinterpret_cast<NativeEngine*>(env);
        bool isOwnerThread = engine->GetSysTid() == NativeEngine::GetCurSysTid();
        std::shared_ptr<NativeReference> jsWindowRef;
        if (isOwnerThread) {
            jsWindowRef = FindJsWindowObject(windowName);
            if (jsWindowRef == nullptr) {
                TLOGE(WmsLogTag::WMS_LIFE, "Can not find window %{public}s ", windowName.c_str());
                return;
            }
            RemoveJsWindowRef(windowName);
        }
        NotifyJsWindowDestroyed(env, windowName, jsWindowRef, isOwnerThread);
        TLOGNI(WmsLogTag::WMS_LIFE, "Destroy window %{public}s in js window", windowName.c_str());
    };
    NotifyOrientationExecutionResultFunc orientationExecutionResultFunc = [this](
        uint32_t promiseId, OrientationExecutionResult result) {
        TLOGND(WmsLogTag::WMS_ROTATION, "Notify orientation result [%{public}u, %{public}u]", promiseId, result);
        this->NotifyOrientationExecutionResult(promiseId, result);
    };
    windowToken_->RegisterWindowDestroyedListener(func);
    windowToken_->RegisterNotifyOrientationExecutionResultFunc(orientationExecutionResultFunc);
    windowName_ = windowToken_->GetWindowName();
    TLOGI(WmsLogTag::WMS_LIFE, "window: %{public}s, ctorCnt: %{public}d", windowName_.c_str(), ++g_ctorCnt);
}

JsWindow::~JsWindow()
{
    TLOGI(WmsLogTag::WMS_LIFE, "window: %{public}s, dtorCnt: %{public}d", windowName_.c_str(), ++g_dtorCnt);
    if (windowToken_ != nullptr) {
        windowToken_->UnregisterWindowDestroyedListener();
        windowToken_->UnregisterNotifyOrientationExecutionResultFunc();
    }
    windowToken_ = nullptr;
}

const std::string& JsWindow::GetWindowName() const
{
    return windowName_;
}

void JsWindow::Finalizer(napi_env env, void* data, void* hint)
{
    WLOGI("g_finalizerCnt:%{public}d", ++g_finalizerCnt);
    auto jsWin = std::unique_ptr<JsWindow>(static_cast<JsWindow*>(data));
    if (jsWin == nullptr) {
        WLOGFE("jsWin is nullptr");
        return;
    }
    std::string windowName = jsWin->GetWindowName();
    std::lock_guard<std::mutex> lock(g_mutex);
    g_jsWindowMap.erase(windowName);
    TLOGI(WmsLogTag::WMS_LIFE, "Remove window %{public}s", windowName.c_str());
}

napi_value JsWindow::Show(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "Show");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnShow(env, info) : nullptr;
}

napi_value JsWindow::ShowWindow(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "Show");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnShowWindow(env, info) : nullptr;
}

napi_value JsWindow::ShowWithAnimation(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "ShowWithAnimation");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnShowWithAnimation(env, info) : nullptr;
}

napi_value JsWindow::Destroy(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "Destroy");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnDestroy(env, info) : nullptr;
}

napi_value JsWindow::DestroyWindow(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "Destroy");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnDestroyWindow(env, info) : nullptr;
}

napi_value JsWindow::Hide(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "Hide");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnHide(env, info) : nullptr;
}

napi_value JsWindow::HideWithAnimation(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "HideWithAnimation");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnHideWithAnimation(env, info) : nullptr;
}

napi_value JsWindow::Recover(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT_PC, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnRecover(env, info);
    }
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][recover]msg: Window is nullptr.");
}

napi_value JsWindow::Restore(napi_env env, napi_callback_info info)
{
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnRestore(env, info) : nullptr;
}

/** @note @window.layout */
napi_value JsWindow::MoveTo(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "MoveTo");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnMoveTo(env, info) : nullptr;
}

/** @note @window.layout */
napi_value JsWindow::MoveWindowTo(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "MoveTo");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnMoveWindowTo(env, info) : nullptr;
}

/** @note @window.layout */
napi_value JsWindow::MoveWindowToAsync(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT, "MoveToAsync");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnMoveWindowToAsync(env, info) : nullptr;
}

/** @note @window.layout */
napi_value JsWindow::MoveWindowToGlobal(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT, "MoveWindowToGlobal");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnMoveWindowToGlobal(env, info) : nullptr;
}

/** @note @window.layout */
napi_value JsWindow::MoveWindowToGlobalDisplay(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnMoveWindowToGlobalDisplay(env, info) : nullptr;
}

/** @note @window.layout */
napi_value JsWindow::GetGlobalScaledRect(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGetGlobalScaledRect(env, info) : nullptr;
}

/** @note @window.layout */
napi_value JsWindow::Resize(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "Resize");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnResize(env, info) : nullptr;
}

/** @note @window.layout */
napi_value JsWindow::ResizeWindow(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "Resize");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnResizeWindow(env, info) : nullptr;
}

/** @note @window.layout */
napi_value JsWindow::ResizeWindowAsync(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT, "ResizeAsync");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnResizeWindowAsync(env, info) : nullptr;
}

/** @note @window.layout */
napi_value JsWindow::ClientToGlobalDisplay(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnClientToGlobalDisplay(env, info) : nullptr;
}

/** @note @window.layout */
napi_value JsWindow::GlobalDisplayToClient(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGlobalDisplayToClient(env, info) : nullptr;
}

napi_value JsWindow::SetWindowType(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetWindowType");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWindowType(env, info) : nullptr;
}

/** @note @window.layout */
napi_value JsWindow::SetWindowMode(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetWindowMode");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWindowMode(env, info) : nullptr;
}

napi_value JsWindow::GetProperties(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "GetProperties");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGetProperties(env, info) : nullptr;
}

napi_value JsWindow::GetWindowPropertiesSync(napi_env env, napi_callback_info info)
{
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGetWindowPropertiesSync(env, info) : nullptr;
}

napi_value JsWindow::RegisterWindowCallback(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ATTRIBUTE, "Enter");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnRegisterWindowCallback(env, info) : nullptr;
}

napi_value JsWindow::UnregisterWindowCallback(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ATTRIBUTE, "Enter");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnUnregisterWindowCallback(env, info) : nullptr;
}

napi_value JsWindow::BindDialogTarget(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "BindDialogTarget");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnBindDialogTarget(env, info) : nullptr;
}

napi_value JsWindow::SetDialogBackGestureEnabled(napi_env env, napi_callback_info info)
{
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetDialogBackGestureEnabled(env, info) : nullptr;
}

napi_value JsWindow::LoadContent(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnLoadContent(env, info, false) : nullptr;
}

napi_value JsWindow::LoadContentByName(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnLoadContent(env, info, true) : nullptr;
}

napi_value JsWindow::GetUIContext(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "GetUIContext");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGetUIContext(env, info) : nullptr;
}

napi_value JsWindow::SetUIContent(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetUIContent(env, info) : nullptr;
}

napi_value JsWindow::SetFullScreen(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetFullScreen(env, info) : nullptr;
}

napi_value JsWindow::SetLayoutFullScreen(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetLayoutFullScreen(env, info) : nullptr;
}

napi_value JsWindow::SetTitleAndDockHoverShown(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT_PC, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetTitleAndDockHoverShown(env, info) : nullptr;
}

napi_value JsWindow::SetWindowLayoutFullScreen(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWindowLayoutFullScreen(env, info) : nullptr;
}

napi_value JsWindow::SetSystemBarEnable(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetSystemBarEnable(env, info) : nullptr;
}

napi_value JsWindow::SetWindowSystemBarEnable(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWindowSystemBarEnable(env, info) : nullptr;
}

napi_value JsWindow::SetSpecificSystemBarEnabled(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetSpecificSystemBarEnabled(env, info) : nullptr;
}

napi_value JsWindow::EnableLandscapeMultiWindow(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_MULTI_WINDOW, "EnableLandscapeMultiWindow");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnEnableLandscapeMultiWindow(env, info) : nullptr;
}

napi_value JsWindow::DisableLandscapeMultiWindow(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_MULTI_WINDOW, "DisableLandscapeMultiWindow");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnDisableLandscapeMultiWindow(env, info) : nullptr;
}

napi_value JsWindow::SetSystemBarProperties(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetSystemBarProperties(env, info) : nullptr;
}

napi_value JsWindow::GetWindowSystemBarPropertiesSync(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGetWindowSystemBarPropertiesSync(env, info) : nullptr;
}

napi_value JsWindow::SetWindowSystemBarProperties(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWindowSystemBarProperties(env, info) : nullptr;
}

napi_value JsWindow::SetStatusBarColor(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetStatusBarColor(env, info) : nullptr;
}

napi_value JsWindow::GetStatusBarProperty(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGetStatusBarPropertySync(env, info) : nullptr;
}

napi_value JsWindow::GetWindowStateSnapshot(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGetWindowStateSnapshot(env, info) : nullptr;
}

napi_value JsWindow::GetAvoidArea(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGetAvoidArea(env, info) : nullptr;
}

napi_value JsWindow::GetWindowAvoidAreaSync(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGetWindowAvoidAreaSync(env, info) : nullptr;
}

napi_value JsWindow::GetWindowAvoidAreaIgnoringVisibilitySync(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGetWindowAvoidAreaIgnoringVisibilitySync(env, info) : nullptr;
}

napi_value JsWindow::GetAvoidAreaInsets(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGetAvoidAreaInsets(env, info) : nullptr;
}

napi_value JsWindow::OnAvoidAreaInsetsChange(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnRegisterAvoidAreaInsetsChange(env, info) : nullptr;
}

napi_value JsWindow::OffAvoidAreaInsetsChange(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnUnregisterAvoidAreaInsetsChange(env, info) : nullptr;
}

napi_value JsWindow::IsShowing(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "IsShowing");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnIsShowing(env, info) : nullptr;
}

napi_value JsWindow::IsWindowShowingSync(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LIFE, "IsShowing");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnIsWindowShowingSync(env, info) : nullptr;
}

napi_value JsWindow::IsSupportWideGamut(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "IsSupportWideGamut");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnIsSupportWideGamut(env, info) : nullptr;
}

napi_value JsWindow::IsWindowSupportWideGamut(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "IsSupportWideGamut");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnIsWindowSupportWideGamut(env, info) : nullptr;
}

napi_value JsWindow::SetBackgroundColor(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetBackgroundColor");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetBackgroundColor(env, info) : nullptr;
}

napi_value JsWindow::SetWindowBackgroundColorSync(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetBackgroundColor");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWindowBackgroundColorSync(env, info) : nullptr;
}

napi_value JsWindow::SetBrightness(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetBrightness");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetBrightness(env, info) : nullptr;
}

napi_value JsWindow::SetWindowBrightness(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetBrightness");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWindowBrightness(env, info) : nullptr;
}

napi_value JsWindow::SetDimBehind(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetDimBehind");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetDimBehind(env, info) : nullptr;
}

napi_value JsWindow::SetFocusable(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_FOCUS, "SetFocusable");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetFocusable(env, info) : nullptr;
}

napi_value JsWindow::SetWindowFocusable(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetFocusable");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWindowFocusable(env, info) : nullptr;
}

/** @note @window.hierarchy */
napi_value JsWindow::SetTopmost(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_HIERARCHY, "SetTopmost");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetTopmost(env, info) : nullptr;
}

/** @note @window.hierarchy */
napi_value JsWindow::SetWindowTopmost(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_HIERARCHY, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWindowTopmost(env, info) : nullptr;
}

/** @note @window.hierarchy */
napi_value JsWindow::SetSubWindowZLevel(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_HIERARCHY, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetSubWindowZLevel(env, info) : nullptr;
}

/** @note @window.hierarchy */
napi_value JsWindow::GetSubWindowZLevel(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_HIERARCHY, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGetSubWindowZLevel(env, info) : nullptr;
}

napi_value JsWindow::SetWindowDelayRaiseOnDrag(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_FOCUS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWindowDelayRaiseOnDrag(env, info) : nullptr;
}

napi_value JsWindow::SetKeepScreenOn(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetKeepScreenOn");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetKeepScreenOn(env, info) : nullptr;
}

napi_value JsWindow::SetWindowKeepScreenOn(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetKeepScreenOn");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWindowKeepScreenOn(env, info) : nullptr;
}

napi_value JsWindow::SetWakeUpScreen(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetWakeUpScreen");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWakeUpScreen(env, info) : nullptr;
}

napi_value JsWindow::SetOutsideTouchable(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetOutsideTouchable");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetOutsideTouchable(env, info) : nullptr;
}

napi_value JsWindow::SetPrivacyMode(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetPrivacyMode");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetPrivacyMode(env, info) : nullptr;
}

napi_value JsWindow::SetWindowPrivacyMode(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetPrivacyMode");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWindowPrivacyMode(env, info) : nullptr;
}

napi_value JsWindow::SetTouchable(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "Enter");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetTouchable(env, info) : nullptr;
}

napi_value JsWindow::SetTouchableAreas(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_EVENT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetTouchableAreas(env, info) : nullptr;
}

napi_value JsWindow::SetResizeByDragEnabled(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetResizeByDragEnabled(env, info) : nullptr;
}

/** @note @window.hierarchy */
napi_value JsWindow::SetRaiseByClickEnabled(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetRaiseByClickEnabled");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetRaiseByClickEnabled(env, info) : nullptr;
}

napi_value JsWindow::SetMainWindowRaiseByClickEnabled(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetMainWindowRaiseByClickEnabled");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetMainWindowRaiseByClickEnabled(env, info) : nullptr;
}

napi_value JsWindow::HideNonSystemFloatingWindows(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ATTRIBUTE, "in");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnHideNonSystemFloatingWindows(env, info) : nullptr;
}

napi_value JsWindow::SetWindowTouchable(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "Enter");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWindowTouchable(env, info) : nullptr;
}

napi_value JsWindow::SetTransparent(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetTransparent");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetTransparent(env, info) : nullptr;
}

napi_value JsWindow::ChangeCallingWindowId(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "ChangeCallingWindowId");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnChangeCallingWindowId(env, info) : nullptr;
}

napi_value JsWindow::SetPreferredOrientation(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetPreferredOrientation");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnSetPreferredOrientation(env, info);
    }
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][setPreferredOrientation]msg: The window is not created or destroyed.");
}

napi_value JsWindow::SetPreferredOrientationWithResult(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetPreferredOrientationWithResult");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnSetPreferredOrientationWithResult(env, info);
    }
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][setPreferredOrientationWithResult]msg: The window is not created or destroyed.");
}

napi_value JsWindow::GetPreferredOrientation(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ROTATION, "GetPreferredOrientation");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnGetPreferredOrientation(env, info);
    }
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][getPreferredOrientation]msg: The window is not created or destroyed.");
}

napi_value JsWindow::ConvertOrientationAndRotation(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ROTATION, "ConvertOrientationAndRotation");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnConvertOrientationAndRotation(env, info) : nullptr;
}

napi_value JsWindow::SetSnapshotSkip(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetSnapshotSkip");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetSnapshotSkip(env, info) : nullptr;
}

napi_value JsWindow::SetSingleFrameComposerEnabled(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetSingleFrameComposerEnabled");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetSingleFrameComposerEnabled(env, info) : nullptr;
}

/** @note @window.hierarchy */
napi_value JsWindow::RaiseToAppTop(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "RaiseToAppTop");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnRaiseToAppTop(env, info) : nullptr;
}

napi_value JsWindow::DisableWindowDecor(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_DECOR, "[NAPI]");
    HISTOGRAM_BOOLEAN("ArkUI.window.disableWindowDecor", HISTOGRAM_BOOLEAN_COUNTS);
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnDisableWindowDecor(env, info) : nullptr;
}

napi_value JsWindow::SetColorSpace(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetColorSpace");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetColorSpace(env, info) : nullptr;
}

napi_value JsWindow::SetWindowColorSpace(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetColorSpace");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWindowColorSpace(env, info) : nullptr;
}

napi_value JsWindow::GetColorSpace(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "GetColorSpace");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGetColorSpace(env, info) : nullptr;
}

napi_value JsWindow::GetWindowColorSpaceSync(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "GetColorSpace");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGetWindowColorSpaceSync(env, info) : nullptr;
}

napi_value JsWindow::Dump(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "Dump");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnDump(env, info) : nullptr;
}

napi_value JsWindow::SetForbidSplitMove(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetForbidSplitMove");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetForbidSplitMove(env, info) : nullptr;
}

napi_value JsWindow::Opacity(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "Opacity");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnOpacity(env, info) : nullptr;
}

napi_value JsWindow::Scale(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "Scale");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnScale(env, info) : nullptr;
}

napi_value JsWindow::Rotate(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "Rotate");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnRotate(env, info) : nullptr;
}

napi_value JsWindow::Translate(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "Translate");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnTranslate(env, info) : nullptr;
}

napi_value JsWindow::GetTransitionController(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "GetTransitionController");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGetTransitionController(env, info) : nullptr;
}

napi_value JsWindow::SetCornerRadius(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetCornerRadius");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetCornerRadius(env, info) : nullptr;
}

napi_value JsWindow::SetWindowCornerRadius(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ATTRIBUTE, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnSetWindowCornerRadius(env, info);
    }
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][setWindowCornerRadius]msg: The window is not created or destroyed.");
}

napi_value JsWindow::GetWindowCornerRadius(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ATTRIBUTE, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnGetWindowCornerRadius(env, info);
    }
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][getWindowCornerRadius]msg: The window is not created or destroyed.");
}

napi_value JsWindow::SetShadow(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetShadow");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetShadow(env, info) : nullptr;
}

napi_value JsWindow::SetWindowShadowRadius(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ATTRIBUTE, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnSetWindowShadowRadius(env, info);
    }
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][setWindowShadowRadius]msg: The window is not created or destroyed.");
}

napi_value JsWindow::SetBlur(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetBlur");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetBlur(env, info) : nullptr;
}

napi_value JsWindow::SetBackdropBlur(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetBackdropBlur");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetBackdropBlur(env, info) : nullptr;
}

napi_value JsWindow::SetBackdropBlurStyle(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetBackdropBlurStyle");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetBackdropBlurStyle(env, info) : nullptr;
}

napi_value JsWindow::SetWaterMarkFlag(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "SetWaterMarkFlag");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWaterMarkFlag(env, info) : nullptr;
}

napi_value JsWindow::SetHandwritingFlag(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "[NAPI]");
    HISTOGRAM_BOOLEAN("ArkUI.window.setHandwritingFlag", HISTOGRAM_BOOLEAN_COUNTS);
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetHandwritingFlag(env, info) : nullptr;
}

napi_value JsWindow::SetAspectRatio(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetAspectRatio(env, info) : nullptr;
}

napi_value JsWindow::SetContentAspectRatio(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetContentAspectRatio(env, info) : nullptr;
}

napi_value JsWindow::ResetAspectRatio(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnResetAspectRatio(env, info) : nullptr;
}

napi_value JsWindow::Minimize(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnMinimize(env, info) : nullptr;
}

napi_value JsWindow::Maximize(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT_PC, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnMaximize(env, info) : nullptr;
}

napi_value JsWindow::MaximizeWithOptions(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnMaximizeWithOptions(env, info) : nullptr;
}

/** @note @window.hierarchy */
napi_value JsWindow::RaiseAboveTarget(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnRaiseAboveTarget(env, info) : nullptr;
}

/** @note @window.hierarchy */
napi_value JsWindow::RaiseMainWindowAboveTarget(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_HIERARCHY, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnRaiseMainWindowAboveTarget(env, info) : nullptr;
}

napi_value JsWindow::KeepKeyboardOnFocus(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnKeepKeyboardOnFocus(env, info) : nullptr;
}

napi_value JsWindow::EnableDrag(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnEnableDrag(env, info) : nullptr;
}

/** @note @window.layout */
napi_value JsWindow::GetWindowLimits(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnGetWindowLimits(env, info);
    }
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][getWindowLimits]msg: Window is nullptr.");
}

/** @note @window.layout */
napi_value JsWindow::GetWindowLimitsVP(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnGetWindowLimitsVP(env, info);
    }
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][getWindowLimitsVP]msg: Window is nullptr.");
}

/** @note @window.layout */
napi_value JsWindow::AttachLayoutToParentWindow(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnAttachToParentWindow(env, info);
    }
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][attachLayoutToParentWindow]msg: Window is nullptr.");
}

/** @note @window.layout */
napi_value JsWindow::DetachLayoutToParentWindow(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnDetachLayoutToParentWindow(env, info);
    }
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][detachLayoutToParentWindow]msg: Window is nullptr.");
}

/** @note @window.layout */
napi_value JsWindow::SetWindowLimits(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnSetWindowLimits(env, info);
    }
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][setWindowLimits]msg: Window is nullptr.");
}

napi_value JsWindow::SetWindowDecorVisible(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_DECOR, "[NAPI]");
    HISTOGRAM_BOOLEAN("ArkUI.window.setWindowDecorVisible", HISTOGRAM_BOOLEAN_COUNTS);
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnSetWindowDecorVisible(env, info);
    }
    HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowDecorVisible.error",
        WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][setWindowDecorVisible]msg: Window is nullptr.");
}

napi_value JsWindow::GetWindowDecorVisible(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_DECOR, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnGetWindowDecorVisible(env, info);
    }
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][getWindowDecorVisible]msg: Window is nullptr.");
}

napi_value JsWindow::SetWindowTitleMoveEnabled(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_DECOR, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnSetWindowTitleMoveEnabled(env, info);
    }
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][setWindowTitleMoveEnabled]msg: Window is nullptr.");
}

napi_value JsWindow::SetSubWindowModal(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_SUB, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetSubWindowModal(env, info) : nullptr;
}

napi_value JsWindow::SetFollowParentMultiScreenPolicy(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_MAIN, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetFollowParentMultiScreenPolicy(env, info) : nullptr;
}

napi_value JsWindow::SetWindowTransitionAnimation(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ANIMATION, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnSetWindowTransitionAnimation(env, info);
    }
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][setWindowTransitionAnimation]msg: The window is not created or destroyed.");
}

napi_value JsWindow::GetWindowTransitionAnimation(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ANIMATION, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnGetWindowTransitionAnimation(env, info);
    }
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][getWindowTransitionAnimation]msg: The window is not created or destroyed.");
}

napi_value JsWindow::SetWindowDecorHeight(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_DECOR, "[NAPI]");
    HISTOGRAM_BOOLEAN("ArkUI.window.setWindowDecorHeight", HISTOGRAM_BOOLEAN_COUNTS);
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnSetWindowDecorHeight(env, info);
    }
    HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowDecorHeight.error",
        WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][setWindowDecorHeight]msg: Window is nullptr.");
}

napi_value JsWindow::GetWindowDecorHeight(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_DECOR, "[NAPI]");
    HISTOGRAM_BOOLEAN("ArkUI.window.getWindowDecorHeight", HISTOGRAM_BOOLEAN_COUNTS);
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnGetWindowDecorHeight(env, info);
    }
    HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowDecorHeight.error",
        WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][getWindowDecorHeight]msg: Window is nullptr.");
}

napi_value JsWindow::SetDecorButtonStyle(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_DECOR, "[NAPI]");
    HISTOGRAM_BOOLEAN("ArkUI.window.setDecorButtonStyle", HISTOGRAM_BOOLEAN_COUNTS);
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnSetDecorButtonStyle(env, info);
    }
    HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDecorButtonStyle.error",
        WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][setDecorButtonStyle]msg: Window is nullptr.");
}

napi_value JsWindow::GetDecorButtonStyle(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_DECOR, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnGetDecorButtonStyle(env, info);
    }
    HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getDecorButtonStyle.error",
        WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][getDecorButtonStyle]msg: Window is nullptr.");
}

napi_value JsWindow::GetTitleButtonRect(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_DECOR, "[NAPI]");
    HISTOGRAM_BOOLEAN("ArkUI.window.getTitleButtonRect", HISTOGRAM_BOOLEAN_COUNTS);
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnGetTitleButtonRect(env, info);
    }
    HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getTitleButtonRect.error",
        WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][getTitleButtonRect]msg: Window is nullptr.");
}

napi_value JsWindow::SetWindowContainerColor(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_DECOR, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWindowContainerColor(env, info) : nullptr;
}

napi_value JsWindow::SetWindowContainerModalColor(napi_env env, napi_callback_info info)
{
    TLOGI(WmsLogTag::WMS_DECOR, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWindowContainerModalColor(env, info) : nullptr;
}

napi_value JsWindow::SetWindowMask(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_PC, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWindowMask(env, info) : nullptr;
}

napi_value JsWindow::SetWindowMaskWithAlpha(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_EVENT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWindowMaskWithAlpha(env, info) : nullptr;
}

napi_value JsWindow::ClearWindowMask(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_PC, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnClearWindowMask(env, info) : nullptr;
}

napi_value JsWindow::SetTitleButtonVisible(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_DECOR, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetTitleButtonVisible(env, info) : nullptr;
}

napi_value JsWindow::SetWindowTitleButtonVisible(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_DECOR, "[NAPI]");
    HISTOGRAM_BOOLEAN("ArkUI.window.setWindowTitleButtonVisible", HISTOGRAM_BOOLEAN_COUNTS);
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnSetWindowTitleButtonVisible(env, info);
    }
    HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTitleButtonVisible.error",
        WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][setWindowTitleButtonVisible]msg: Window is nullptr.");
}

napi_value JsWindow::SetWindowTitle(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_DECOR, "[NAPI]");
    HISTOGRAM_BOOLEAN("ArkUI.window.setWindowTitle", HISTOGRAM_BOOLEAN_COUNTS);
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnSetWindowTitle(env, info);
    }
    HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTitle.error",
        WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][setWindowTitle]msg: Window is nullptr.");
}

napi_value JsWindow::SetWindowGrayScale(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::DEFAULT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWindowGrayScale(env, info) : nullptr;
}

napi_value JsWindow::SetImmersiveModeEnabledState(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetImmersiveModeEnabledState(env, info) : nullptr;
}

napi_value JsWindow::GetImmersiveModeEnabledState(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGetImmersiveModeEnabledState(env, info) : nullptr;
}

napi_value JsWindow::IsImmersiveLayout(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnIsImmersiveLayout(env, info) : nullptr;
}

napi_value JsWindow::IsInFreeWindowMode(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    HISTOGRAM_BOOLEAN("ArkUI.window.isInFreeWindowMode", HISTOGRAM_BOOLEAN_COUNTS);
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnIsInFreeWindowMode(env, info) : nullptr;
}

napi_value JsWindow::GetWindowStatus(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_PC, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGetWindowStatus(env, info) : nullptr;
}

napi_value JsWindow::IsFocused(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_FOCUS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnIsFocused(env, info) : nullptr;
}

napi_value JsWindow::RequestFocus(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_FOCUS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnRequestFocus(env, info) : nullptr;
}

napi_value JsWindow::StartMoving(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnStartMoving(env, info) : nullptr;
}

napi_value JsWindow::StartMovingWithOptions(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnStartMovingWithOptions(env, info) : nullptr;
}

napi_value JsWindow::StopMoving(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT_PC, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnStopMoving(env, info) : nullptr;
}

napi_value JsWindow::CreateSubWindowWithOptions(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_SUB, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnCreateSubWindowWithOptions(env, info) : nullptr;
}

napi_value JsWindow::SetParentWindow(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_SUB, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetParentWindow(env, info) : nullptr;
}

napi_value JsWindow::BindWindowCrossProcess(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_SUB, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnBindWindowCrossProcess(env, info) : nullptr;
}

napi_value JsWindow::GetParentWindow(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_SUB, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGetParentWindow(env, info) : nullptr;
}

napi_value JsWindow::SetGestureBackEnabled(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetGestureBackEnabled(env, info) : nullptr;
}

napi_value JsWindow::GetGestureBackEnabled(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGetGestureBackEnabled(env, info) : nullptr;
}

napi_value JsWindow::SetFloatNavigationAvoidAreaEnabled(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetFloatNavigationAvoidAreaEnabled(env, info) : nullptr;
}

napi_value JsWindow::IsFloatNavigationAvoidAreaEnabled(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnIsFloatNavigationAvoidAreaEnabled(env, info) : nullptr;
}

napi_value JsWindow::GetWindowDensityInfo(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ATTRIBUTE, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGetWindowDensityInfo(env, info) : nullptr;
}

napi_value JsWindow::SetDefaultDensityEnabled(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ATTRIBUTE, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetDefaultDensityEnabled(env, info) : nullptr;
}

napi_value JsWindow::IsMainWindowFullScreenAcrossDisplays(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ATTRIBUTE, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnIsMainWindowFullScreenAcrossDisplays(env, info) : nullptr;
}

napi_value JsWindow::SetSystemAvoidAreaEnabled(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetSystemAvoidAreaEnabled(env, info) : nullptr;
}

napi_value JsWindow::IsSystemAvoidAreaEnabled(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_IMMS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnIsSystemAvoidAreaEnabled(env, info) : nullptr;
}

napi_value JsWindow::SetExclusivelyHighlighted(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_FOCUS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetExclusivelyHighlighted(env, info) : nullptr;
}

napi_value JsWindow::IsWindowHighlighted(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_FOCUS, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnIsWindowHighlighted(env, info) : nullptr;
}

napi_value JsWindow::SetDragKeyFramePolicy(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT_PC, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetDragKeyFramePolicy(env, info) : nullptr;
}

napi_value JsWindow::SetSupportedWindowModes(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_LAYOUT_PC, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetSupportedWindowModes(env, info) : nullptr;
}

napi_value JsWindow::SetRelativePositionToParentWindowEnabled(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_SUB, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    if (me != nullptr) {
        return me->OnSetRelativePositionToParentWindowEnabled(env, info);
    }
    return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
        "[window][setRelativePositionToParentWindowEnabled]msg: Window is nullptr.");
}

napi_value JsWindow::SetFollowParentWindowLayoutEnabled(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_SUB, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetFollowParentWindowLayoutEnabled(env, info) : nullptr;
}

napi_value JsWindow::SetReceiveDragEventEnabled(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_EVENT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetReceiveDragEventEnabled(env, info) : nullptr;
}

napi_value JsWindow::IsReceiveDragEventEnabled(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_EVENT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnIsReceiveDragEventEnabled(env, info) : nullptr;
}

napi_value JsWindow::SetSeparationTouchEnabled(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_EVENT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetSeparationTouchEnabled(env, info) : nullptr;
}

napi_value JsWindow::IsSeparationTouchEnabled(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_EVENT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnIsSeparationTouchEnabled(env, info) : nullptr;
}

napi_value JsWindow::SetPointerInterceptable(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_EVENT, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetPointerInterceptable(env, info) : nullptr;
}

napi_value JsWindow::SetWindowShadowEnabled(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ATTRIBUTE, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetWindowShadowEnabled(env, info) : nullptr;
}

napi_value JsWindow::RestoreMainWindow(napi_env env, napi_callback_info info)
{
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnRestoreMainWindow(env, info) : nullptr;
}

WMError UpdateStatusBarProperty(const sptr<Window>& window, const uint32_t contentColor)
{
    if (window == nullptr) {
        TLOGNE(WmsLogTag::WMS_IMMS, "window is nullptr");
        return WMError::WM_ERROR_INVALID_WINDOW;
    }
    auto property = window->GetSystemBarPropertyByType(WindowType::WINDOW_TYPE_STATUS_BAR);
    property.contentColor_ = contentColor;
    property.settingFlag_ = static_cast<SystemBarSettingFlag>(static_cast<uint32_t>(property.settingFlag_) |
        static_cast<uint32_t>(SystemBarSettingFlag::COLOR_SETTING));
    SystemBarPropertyFlag flag = { false, false, true, false };
    return window->UpdateSystemBarPropertyForPage(WindowType::WINDOW_TYPE_STATUS_BAR, property, flag);
}

napi_value NapiGetUndefined(napi_env env)
{
    napi_value result = nullptr;
    napi_get_undefined(env, &result);
    return result;
}

napi_value NapiThrowError(napi_env env, WmErrorCode errCode)
{
    napi_throw(env, JsErrUtils::CreateJsError(env, errCode));
    return NapiGetUndefined(env);
}

napi_value NapiThrowError(napi_env env, WmErrorCode errCode, const std::string& msg)
{
    napi_throw(env, JsErrUtils::CreateJsError(env, errCode, msg));
    return NapiGetUndefined(env);
}

napi_valuetype GetType(napi_env env, napi_value value)
{
    napi_valuetype res = napi_undefined;
    napi_typeof(env, value, &res);
    return res;
}

template <typename T>
bool ConvertFromOptionalJsValue(napi_env env, napi_value jsValue, T& value, const T& defaultValue)
{
    if (GetType(env, jsValue) == napi_undefined) {
        value = defaultValue;
        return true;
    }
    return ConvertFromJsValue(env, jsValue, value);
}

napi_value JsWindow::OnShow(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc > 1) {
        TLOGE(WmsLogTag::WMS_LIFE, "Argc is invalid: %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    wptr<Window> weakToken(windowToken_);
    napi_value result = nullptr;
    napi_value lastParam = (argc == 0) ? nullptr : (GetType(env, argv[0]) == napi_function ? argv[0] : nullptr);
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken, errCode, env, task = napiAsyncTask, windowName = windowName_] {
        auto startTime = std::chrono::steady_clock::now();
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            TLOGNE(WmsLogTag::WMS_LIFE, "window is nullptr");
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR,
                "[window][show]msg: The window is not created or destroyed, window name='" + windowName + "'."));
            return;
        }
        if (errCode != WMError::WM_OK) {
            WmErrorCode errorCode = WM_JS_TO_ERROR_CODE_MAP.at(errCode);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.showErr", errorCode);
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode,
                "[window][show]msg: Invalid parameter, window name='" + weakWindow->GetWindowName() + "'."));
            TLOGNE(WmsLogTag::WMS_LIFE, "window is nullptr or get invalid param");
            return;
        }
        if (WindowHelper::IsMainWindowAndNotShown(weakWindow->GetType(), weakWindow->GetWindowState())) {
            TLOGNW(WmsLogTag::WMS_LIFE,
                "window Type %{public}u and window state %{public}u is not supported, [%{public}u, %{public}s]",
                static_cast<uint32_t>(weakWindow->GetType()), static_cast<uint32_t>(weakWindow->GetWindowState()),
                weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str());
            task->Resolve(env, NapiGetUndefined(env));
            return;
        }
        std::string errMsg;
        WMError ret = weakWindow->Show(0, false, true, false, INVALID_REQUEST_ID, INVALID_REQUEST_ID, errMsg);
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            std::string errorMsg = "[window][show]msg: " +
                (errMsg.empty() ? "Window show failed" : errMsg);
            if (!errorMsg.empty() && errorMsg.back() == '.') {
                errorMsg.pop_back();
            }
            errorMsg += ", window name='" + weakWindow->GetWindowName() + "'.";
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, errorMsg));
        }
        auto endTime = std::chrono::steady_clock::now();
        auto duration = static_cast<int32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
            endTime - startTime).count());
        HISTOGRAM_TIMES("ArkUI.window.showTime", duration);
        TLOGNI(WmsLogTag::WMS_LIFE, "Window [%{public}u] show end, ret=%{public}d", weakWindow->GetWindowId(), ret);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnShow") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_LIFE, "napi send event failed, window state is abnormal");
    }
    return result;
}

napi_value JsWindow::OnShowWindow(napi_env env, napi_callback_info info)
{
    wptr<Window> weakToken(windowToken_);
    napi_value result = nullptr;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_value lastParam = (argc == 0) ? nullptr :
        ((argv[0] != nullptr && GetType(env, argv[0]) == napi_function) ? argv[0] : nullptr);
    napi_value showWindowOptions = (argc == 0) ? nullptr :
        ((argv[0] != nullptr && GetType(env, argv[0]) == napi_object) ? argv[0] : nullptr);
    bool focusOnShow = true;
    bool isShowWithOptions = false;
    if (showWindowOptions != nullptr) {
        isShowWithOptions = true;
        WmErrorCode parseRet = ParseShowWindowOptions(env, showWindowOptions, focusOnShow);
        if (parseRet != WmErrorCode::WM_OK) {
            return NapiThrowError(env, parseRet,
                "[window][showWindow]msg: Parse showWindowOptions failed, window name='" + windowName_ + "'.");
        }
    }
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken, env, task = napiAsyncTask, focusOnShow, isShowWithOptions,
        windowName = windowName_] {
        auto startTime = std::chrono::steady_clock::now();
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][showWindow]msg: The window is not created or destroyed, window name='" +
                windowName + "'."));
            TLOGNE(WmsLogTag::WMS_LIFE, "window is nullptr or get invalid param");
            return;
        }
        if (WindowHelper::IsMainWindowAndNotShown(weakWindow->GetType(), weakWindow->GetWindowState())) {
            TLOGNW(WmsLogTag::WMS_LIFE,
                "window Type %{public}u and window state %{public}u is not supported, [%{public}u, %{public}s]",
                static_cast<uint32_t>(weakWindow->GetType()), static_cast<uint32_t>(weakWindow->GetWindowState()),
                weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str());
            task->Resolve(env, NapiGetUndefined(env));
            return;
        }
        if (isShowWithOptions && (WindowHelper::IsModalSubWindow(weakWindow->GetType(), weakWindow->GetWindowFlags()) ||
            WindowHelper::IsDialogWindow(weakWindow->GetType()))) {
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
                "[window][showWindow]msg: Modal subWindow and dialog can not set focusOnShow, window name='" +
                weakWindow->GetWindowName() + "'."));
            TLOGNE(WmsLogTag::WMS_FOCUS, "Modal subWindow and dialog can not set focusOnShow.");
            return;
        }
        weakWindow->SetShowWithOptions(isShowWithOptions);
        std::string errMsg;
        WMError ret = weakWindow->Show(0, false, focusOnShow, true, INVALID_REQUEST_ID, INVALID_REQUEST_ID, errMsg);
        TLOGNI(WmsLogTag::WMS_LIFE, "Window [%{public}u, %{public}s] show with ret=%{public}d",
            weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str(), ret);
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            WmErrorCode errorCode = WM_JS_TO_ERROR_CODE_MAP.at(ret);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.showWindowErr", errorCode);
            std::string errorMsg = "[window][showWindow]msg: " +
                (errMsg.empty() ? "Window show failed" : errMsg);
            if (!errorMsg.empty() && errorMsg.back() == '.') {
                errorMsg.pop_back();
            }
            errorMsg += ", window name='" + weakWindow->GetWindowName() + "'.";
            task->Reject(env, JsErrUtils::CreateJsError(env, errorCode, errorMsg));
        }
        auto endTime = std::chrono::steady_clock::now();
        auto duration = static_cast<int32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
            endTime - startTime).count());
        HISTOGRAM_TIMES("ArkUI.window.showWindowTime", duration);
        TLOGNI(WmsLogTag::WMS_LIFE, "Window [%{public}u, %{public}s] show end, ret=%{public}d",
            weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str(), ret);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnShowWindow") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.showWindowErr", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        TLOGE(WmsLogTag::WMS_LIFE, "napi send event failed, window state is abnormal");
    }
    return result;
}

napi_value JsWindow::OnShowWithAnimation(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = Permission::IsSystemCallingOrStartByHdcd(true) ?
        WmErrorCode::WM_OK : WmErrorCode::WM_ERROR_NOT_SYSTEM_APP;
    if (errCode == WmErrorCode::WM_OK) {
        if (windowToken_ == nullptr) {
            errCode = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
        } else {
            auto winType = windowToken_->GetType();
            if (!WindowHelper::IsSystemWindow(winType)) {
                TLOGE(WmsLogTag::WMS_LIFE,
                    "Window Type %{public}u is not supported", static_cast<uint32_t>(winType));
                errCode = WmErrorCode::WM_ERROR_INVALID_CALLING;
            }
        }
    }
    wptr<Window> weakToken(windowToken_);
    const char* const where = __func__;
    napi_value result = nullptr;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_value lastParam = (argc == 0) ? nullptr :
        ((argv[0] != nullptr && GetType(env, argv[0]) == napi_function) ? argv[0] : nullptr);
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken, errCode, where, env, task = napiAsyncTask] {
        if (errCode != WmErrorCode::WM_OK) {
            std::string errorMsg;
            if (errCode == WmErrorCode::WM_ERROR_STATE_ABNORMALLY) {
                errorMsg = "[window][showWithAnimation]msg: The window is not created or destroyed.";
            } else if (errCode == WmErrorCode::WM_ERROR_INVALID_CALLING) {
                errorMsg = "[window][showWithAnimation]msg: Only system windows, "
                    "global floating windows, and modal windows are supported.";
            } else if (errCode == WmErrorCode::WM_ERROR_NOT_SYSTEM_APP) {
                errorMsg = "[window][showWithAnimation]msg: Permission verification failed. "
                "A non-system application calls a system API.";
            }
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode, errorMsg));
            return;
        }
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            TLOGNE(WmsLogTag::WMS_LIFE, "window is nullptr");
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][showWithAnimation]msg: The window is not created or destroyed."));
            return;
        }
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(weakWindow->Show(0, true, true));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, "Window show failed"));
        }
        TLOGNI(WmsLogTag::WMS_LIFE, "%{public}s Window [%{public}u, %{public}s] end, ret=%{public}d",
            where, weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str(), ret);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnShowWithAnimation") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_LIFE, "napi send event failed, window state is abnormal");
        napiAsyncTask->Reject(env, CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
            "[window][showWithAnimation]msg: Napi send event failed"));
    }
    return result;
}

napi_value JsWindow::OnDestroy(napi_env env, napi_callback_info info)
{
    DestroyWindowContext context;
    context.weakToken = windowToken_;
    context.where = __func__;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc > 1) {
        TLOGE(WmsLogTag::WMS_LIFE, "Argc is invalid: %{public}zu", argc);
        context.errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    napi_value lastParam = (argc == 0) ? nullptr : (GetType(env, argv[0]) == napi_function ? argv[0] : nullptr);
    napi_value result = nullptr;
    context.task = CreateEmptyAsyncTask(env, lastParam, &result);
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        auto it = g_jsWindowMap.find(windowName_);
        if (it != g_jsWindowMap.end() && it->second != nullptr) {
            context.jsWindowRef = it->second;
        }
    }
    auto asyncTask = [this, env, context] {
        DestroyAsyncTask(env, context);
    };
    return result;
}

void JsWindow::DestroyAsyncTask(napi_env env, const DestroyWindowContext& context)
{
    auto startTime = std::chrono::steady_clock::now();
    auto weakWindow = context.weakToken.promote();
    if (weakWindow == nullptr) {
        TLOGNE(WmsLogTag::WMS_LIFE, "window is nullptr");
        WmErrorCode errorCode = WM_JS_TO_ERROR_CODE_MAP.at(WMError::WM_ERROR_NULLPTR);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.destroyErr", errorCode);
        context.task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR));
        return;
    }
    if (context.errCode != WMError::WM_OK) {
        WmErrorCode errorCode = WM_JS_TO_ERROR_CODE_MAP.at(context.errCode);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.destroyErr", errorCode);
        context.task->Reject(env, JsErrUtils::CreateJsError(env, context.errCode));
        TLOGNE(WmsLogTag::WMS_LIFE, "window is nullptr or get invalid param");
        return;
    }
    if (WindowHelper::IsMainWindow(weakWindow->GetType())) {
        TLOGNW(WmsLogTag::WMS_LIFE, "window Type %{public}u is not supported, [%{public}u, %{public}s]",
            static_cast<uint32_t>(weakWindow->GetType()),
            weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str());
        context.task->Resolve(env, NapiGetUndefined(env));
        return;
    }
    WMError ret = weakWindow->Destroy();
    TLOGNI(WmsLogTag::WMS_LIFE, "%{public}s Window [%{public}u, %{public}s] end, ret=%{public}d",
        context.where, weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str(), ret);
    if (ret != WMError::WM_OK) {
        WmErrorCode errorCode = WM_JS_TO_ERROR_CODE_MAP.at(ret);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.destroyErr", errorCode);
        context.task->Reject(env, JsErrUtils::CreateJsError(env, ret, "Window destroy failed"));
        return;
    }
    auto endTime = std::chrono::steady_clock::now();
    auto duration = static_cast<int32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        endTime - startTime).count());
    HISTOGRAM_TIMES("ArkUI.window.destroyTime", duration);
    ResolveDestroyedWindow(env, context);
}

napi_value JsWindow::OnDestroyWindow(napi_env env, napi_callback_info info)
{
    DestroyWindowContext context;
    context.weakToken = windowToken_;
    context.where = __func__;
    context.windowName = windowName_;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_value lastParam = (argc == 0) ? nullptr :
        ((argv[0] != nullptr && GetType(env, argv[0]) == napi_function) ? argv[0] : nullptr);
    napi_value result = nullptr;
    context.task = CreateEmptyAsyncTask(env, lastParam, &result);
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        auto it = g_jsWindowMap.find(windowName_);
        if (it != g_jsWindowMap.end() && it->second != nullptr) {
            context.jsWindowRef = it->second;
        }
    }
    auto asyncTask = [this, env, context] {
        DestroyWindowAsyncTask(env, context);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnDestroyWindow") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_LIFE, "napi send event failed, window state is abnormal");
    }
    return result;
}

void JsWindow::DestroyWindowAsyncTask(napi_env env, const DestroyWindowContext& context)
{
    auto startTime = std::chrono::steady_clock::now();
    auto weakWindow = context.weakToken.promote();
    if (weakWindow == nullptr) {
        TLOGNE(WmsLogTag::WMS_LIFE, "window is nullptr or get invalid param");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.destroyWindowErr", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        context.task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][destroyWindow]msg: The window is not created or destroyed, window name='" +
            context.windowName + "'."));
        return;
    }
    if (WindowHelper::IsMainWindow(weakWindow->GetType())) {
        TLOGNW(WmsLogTag::WMS_LIFE, "window Type %{public}u is not supported, [%{public}u, %{public}s]",
            static_cast<uint32_t>(weakWindow->GetType()),
            weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str());
        context.task->Resolve(env, NapiGetUndefined(env));
        return;
    }
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(weakWindow->Destroy());
    TLOGNI(WmsLogTag::WMS_LIFE, "%{public}s end, window [%{public}u, %{public}s] ret=%{public}d",
        context.where, weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str(), ret);
    if (ret != WmErrorCode::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.destroyWindowErr", ret);
        context.task->Reject(env, JsErrUtils::CreateJsError(env, ret,
            "[window][destroyWindow]msg: Window destroy failed, window name='" + weakWindow->GetWindowName() +
            "'."));
        return;
    }
    auto endTime = std::chrono::steady_clock::now();
    auto duration = static_cast<int32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        endTime - startTime).count());
    HISTOGRAM_TIMES("ArkUI.window.destroyWindowTime", duration);
    ResolveDestroyedWindow(env, context);
}
 
void JsWindow::ResolveDestroyedWindow(napi_env env, const DestroyWindowContext& context)
{
    if (context.jsWindowRef != nullptr) {
        napi_value obj = context.jsWindowRef->GetNapiValue();
        if (obj != nullptr) {
            napi_value jsIsDestroyed = nullptr;
            if (napi_get_boolean(env, true, &jsIsDestroyed) == napi_ok) {
                napi_set_named_property(env, obj, "isDestroyed", jsIsDestroyed);
            }
        }
    }
    SetWindowToken(nullptr); // ensure window dtor when finalizer invalid
    context.task->Resolve(env, NapiGetUndefined(env));
}

napi_value JsWindow::OnHide(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = Permission::IsSystemCallingOrStartByHdcd(true) ?
        WmErrorCode::WM_OK : WmErrorCode::WM_ERROR_NOT_SYSTEM_APP;
    return HideWindowFunction(env, info, errCode);
}

napi_value JsWindow::HideWindowFunction(napi_env env, napi_callback_info info, WmErrorCode errCode)
{
    wptr<Window> weakToken(windowToken_);
    const char* const where = __func__;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_value lastParam = (argc == 0) ? nullptr :
        (argv[0] != nullptr && GetType(env, argv[0]) == napi_function ? argv[0] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken, errCode, where, env, task = napiAsyncTask] {
        if (errCode != WmErrorCode::WM_OK) {
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode));
            return;
        }
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            TLOGNE(WmsLogTag::WMS_LIFE, "window is nullptr or get invalid param");
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][hide]msg: Window is nullptr."));
            return;
        }
        if (WindowHelper::IsMainWindow(weakWindow->GetType())) {
            TLOGNW(WmsLogTag::WMS_LIFE, "window Type %{public}u is not supported, [%{public}u, %{public}s]",
                static_cast<uint32_t>(weakWindow->GetType()),
                weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str());
            task->Resolve(env, NapiGetUndefined(env));
            return;
        }
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(weakWindow->Hide(0, false, false, true));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            task->Reject(env, JsErrUtils::CreateJsError(env, ret,
                "[window][hide]msg: Window hide failed."));
        }
        TLOGNI(WmsLogTag::WMS_LIFE, "%{public}s|id:%{public}u|ret:%{public}d",
            where, weakWindow->GetWindowId(), static_cast<int32_t>(ret));
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "HideWindowFunction") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_LIFE, "napi send event failed, window state is abnormal");
    }
    return result;
}

napi_value JsWindow::OnHideWithAnimation(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = Permission::IsSystemCallingOrStartByHdcd(true) ?
        WmErrorCode::WM_OK : WmErrorCode::WM_ERROR_NOT_SYSTEM_APP;
    if (errCode == WmErrorCode::WM_OK) {
        if (windowToken_) {
            auto winType = windowToken_->GetType();
            if (!WindowHelper::IsSystemWindow(winType)) {
                TLOGE(WmsLogTag::WMS_LIFE,
                    "window Type %{public}u is not supported", static_cast<uint32_t>(winType));
                errCode = WmErrorCode::WM_ERROR_INVALID_CALLING;
            }
        } else {
            errCode = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
        }
    }
    wptr<Window> weakToken(windowToken_);
    const char* const where = __func__;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_value lastParam = (argc == 0) ? nullptr :
        ((argv[0] != nullptr && GetType(env, argv[0]) == napi_function) ? argv[0] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken, errCode, where, env, task = napiAsyncTask] {
        if (errCode != WmErrorCode::WM_OK) {
            std::string errorMsg;
            if (errCode == WmErrorCode::WM_ERROR_STATE_ABNORMALLY) {
                errorMsg = "[window][hideWithAnimation]msg: The window is not created or destroyed.";
            } else if (errCode == WmErrorCode::WM_ERROR_INVALID_CALLING) {
                errorMsg = "[window][hideWithAnimation]msg: Only system windows, "
                    "global floating windows and dialog windows are supported.";
            } else if (errCode == WmErrorCode::WM_ERROR_NOT_SYSTEM_APP) {
                errorMsg = "[window][hideWithAnimation]msg: Permission verification failed. "
                "A non-system application calls a system API.";
            }
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode, errorMsg));
            return;
        }
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            TLOGNE(WmsLogTag::WMS_LIFE, "window is nullptr");
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][hideWithAnimation]msg: The window is not created or destroyed."));
            return;
        }
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(weakWindow->Hide(0, true, false));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, "Window hide failed"));
        }
        TLOGNI(WmsLogTag::WMS_LIFE, "%{public}s end, window [%{public}u, %{public}s] ret=%{public}d",
            where, weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str(), ret);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnHideWithAnimation") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_LIFE, "napi send event failed, window state is abnormal");
    }
    return result;
}

/**
 * @brief Parse SnapshotAnimationConfig from JS object.
 *
 * Duration and delay are optional. If omitted, the struct defaults to -1 (system default).
 * If the user explicitly provides a negative value, parsing fails and returns std::nullopt,
 * which causes the caller to throw a 401 (WM_ERROR_INVALID_PARAM) error.
 *
 * @param env NAPI environment.
 * @param jsConfig JS object containing optional "duration" and "delay" properties.
 * @return Parsed config, or std::nullopt on error.
 */
std::optional<SnapshotAnimationConfig> ParseSnapshotAnimationConfig(napi_env env, napi_value jsConfig)
{
    if (env == nullptr) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "env is nullptr");
        return std::nullopt;
    }
    if (jsConfig == nullptr || GetType(env, jsConfig) == napi_undefined) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "jsConfig is null or undefined");
        return std::nullopt;
    }

    SnapshotAnimationConfig config;
    napi_value jsDuration = nullptr;
    napi_value jsDelay = nullptr;

    // Get duration (optional, default: -1)
    if (napi_get_named_property(env, jsConfig, "duration", &jsDuration) == napi_ok &&
        jsDuration != nullptr && GetType(env, jsDuration) != napi_undefined) {
        int64_t duration = SnapshotAnimationConfig::UNSET;
        if (!ConvertFromJsValue(env, jsDuration, duration)) {
            TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert duration");
            return std::nullopt;
        }
        if (duration < 0) {
            TLOGE(WmsLogTag::WMS_LAYOUT, "duration must not be negative, got: %{public}" PRId64, duration);
            return std::nullopt;
        }
        config.duration = duration;
    }

    // Get delay (optional, default: -1)
    if (napi_get_named_property(env, jsConfig, "delay", &jsDelay) == napi_ok &&
        jsDelay != nullptr && GetType(env, jsDelay) != napi_undefined) {
        int64_t delay = SnapshotAnimationConfig::UNSET;
        if (!ConvertFromJsValue(env, jsDelay, delay)) {
            TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert delay");
            return std::nullopt;
        }
        if (delay < 0) {
            TLOGE(WmsLogTag::WMS_LAYOUT, "delay must not be negative, got: %{public}" PRId64, delay);
            return std::nullopt;
        }
        config.delay = delay;
    }

    return config;
}

napi_value JsWindow::OnRecover(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_value lastParam = (argc == 0) ? nullptr :
        (GetType(env, argv[INDEX_ZERO]) == napi_function ? argv[INDEX_ZERO] : nullptr);
    std::optional<SnapshotAnimationConfig> configOpt;
    bool parseFailed = false;
    if (argc > 0 && argv[INDEX_ZERO] != nullptr && GetType(env, argv[INDEX_ZERO]) == napi_object) {
        configOpt = ParseSnapshotAnimationConfig(env, argv[INDEX_ZERO]);
        parseFailed = !configOpt.has_value();
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    const char* const where = __func__;
    auto asyncTask = [windowToken = wptr<Window>(windowToken_),
                      configOpt, parseFailed,
                      env, task = napiAsyncTask, where] {
        auto window = windowToken.promote();
        if (window == nullptr) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.recover",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            TLOGNE(WmsLogTag::WMS_LAYOUT, "%{public}s window is nullptr", where);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                 "[window][recover]msg: Window is nullptr"));
            return;
        }
        if (parseFailed) {
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
                "[window][recover]msg: Failed to parse SnapshotAnimationConfig"));
            return;
        }
        std::string errMsg;
        WMError ret = configOpt.has_value() ? window->Recover(1, *configOpt, errMsg) : window->Recover(1, errMsg);
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            WmErrorCode wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(ret);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.recover", wmErrorCode);
            std::string errorMsg = "[window][recover]msg: Failed";
            APPEND_ERROR_MESSAGE(errorMsg, errMsg);
            task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode, errorMsg));
        }
        TLOGNI(WmsLogTag::WMS_LAYOUT, "%{public}s end, window [%{public}u] ret=%{public}d",
            where, window->GetWindowId(), static_cast<int32_t>(ret));
    };
    if (napi_send_event(env, asyncTask, napi_eprio_immediate, "OnRecover") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.recover",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, CreateJsError(env,
            static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
            "[window][recover]msg: Failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnRestore(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_value lastParam = (argc == 0) ? nullptr :
        (GetType(env, argv[INDEX_ZERO]) == napi_function ? argv[INDEX_ZERO] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    const char* const where = __func__;
    auto asyncTask = [windowToken = wptr<Window>(windowToken_), env, task = napiAsyncTask, where,
        windowName = windowName_] {
        auto window = windowToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_LAYOUT_PC, "%{public}s window is nullptr", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.restoreErr", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][restore]msg: The window is not created or destroyed, window name='" +
                windowName + "'."));
            return;
        }
        if (!WindowHelper::IsMainWindow(window->GetType())) {
            TLOGNE(WmsLogTag::WMS_LAYOUT_PC, "%{public}s Restore fail, not main window", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.restoreErr", WmErrorCode::WM_ERROR_INVALID_CALLING);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
                "[window][restore]msg: Only the mainWindow is supported, window name='" +
                window->GetWindowName() + "'."));
            return;
        }
        std::string errMsg;
        WMError wmRet = window->Restore(errMsg);
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(wmRet);
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            std::string errorMsg = "[window][restore]msg: " + (errMsg.empty() ? "Window restore failed" : errMsg);
            if (!errorMsg.empty() && errorMsg.back() == '.') {
                errorMsg.pop_back();
            }
            errorMsg += ", window name='" + window->GetWindowName() + "'.";
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.restoreErr", ret);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, errorMsg));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_immediate, "OnRestore") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.restoreErr", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
            "[window][restore]msg: Internal system error, unable to process the request, window name='" +
            windowName_ + "'."));
    }
    return result;
}

/** @note @window.layout */
napi_value JsWindow::OnMoveTo(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 2 || argc > 3) { // 2:minimum param num, 3: maximum param num
        TLOGE(WmsLogTag::WMS_LAYOUT, "Argc is invalid: %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    int32_t x = 0;
    if (errCode == WMError::WM_OK && !ConvertFromJsValue(env, argv[0], x)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to x");
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }

    int32_t y = 0;
    if (errCode == WMError::WM_OK && !ConvertFromJsValue(env, argv[1], y)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to y");
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    // 2: params num; 2: index of callback
    napi_value lastParam = (argc <= 2) ? nullptr : (GetType(env, argv[2]) == napi_function ? argv[2] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [windowToken = wptr<Window>(windowToken_), errCode, x, y,
                      env, task = napiAsyncTask, where = __func__] {
        if (errCode != WMError::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveTo", WmErrorCode::WM_ERROR_INVALID_PARAM);
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode));
            TLOGNE(WmsLogTag::WMS_LAYOUT, "%{public}s: invalid param", where);
            return;
        }
        auto window = windowToken.promote();
        if (window == nullptr) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveTo", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            TLOGNE(WmsLogTag::WMS_LAYOUT, "%{public}s: window is nullptr", where);
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR));
            return;
        }
        WMError ret = window->MoveTo(x, y);
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveTo", WM_JS_TO_ERROR_CODE_MAP.at(ret));
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, "Window move failed"));
        }
        TLOGND(WmsLogTag::WMS_LAYOUT, "%{public}s: end, window [%{public}u, %{public}s] ret=%{public}d",
               where, window->GetWindowId(), window->GetWindowName().c_str(), ret);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnMoveTo") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveTo", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY, "failed to send event"));
    }
    return result;
}

/** @note @window.layout */
napi_value JsWindow::OnMoveWindowTo(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 2) { // 2:minimum param num
        TLOGE(WmsLogTag::WMS_LAYOUT, "Argc is invalid: %{public}zu", argc);
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    }
    int32_t x = 0;
    if (errCode == WmErrorCode::WM_OK && !ConvertFromJsValue(env, argv[0], x)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to x");
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    }
    int32_t y = 0;
    if (errCode == WmErrorCode::WM_OK && !ConvertFromJsValue(env, argv[1], y)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to y");
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    }
    if (errCode == WmErrorCode::WM_ERROR_INVALID_PARAM) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowTo",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][moveWindowTo]msg: Invalid param");
    }
    // 2: params num; 2: index of callback
    napi_value lastParam = (argc <= 2) ? nullptr :
        ((argv[2] != nullptr && GetType(env, argv[2]) == napi_function) ? argv[2] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [windowToken = wptr<Window>(windowToken_), x, y,
                      env, task = napiAsyncTask, where = __func__] {
        auto window = windowToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_LAYOUT, "%{public}s: window is nullptr", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowTo",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                 "[window][moveWindowTo]msg: Window is nullptr"));
            return;
        }
        std::string errMsg;
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(window->MoveTo(x, y, false, {}, errMsg));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowTo", ret);
            std::string errorMsg = "[window][moveWindowTo]msg: failed";
            APPEND_ERROR_MESSAGE(errorMsg, errMsg);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, errorMsg));
        }
        TLOGND(WmsLogTag::WMS_LAYOUT, "%{public}s: window [%{public}u, %{public}s] ret=%{public}d",
               where, window->GetWindowId(), window->GetWindowName().c_str(), ret);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnMoveWindowTo") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowTo",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][moveWindowTo]msg: Failed to send event"));
    }
    return result;
}

static void SetMoveWindowToAsyncTask(NapiAsyncTask::ExecuteCallback& execute, NapiAsyncTask::CompleteCallback& complete,
    const wptr<Window>& weakToken, int32_t x, int32_t y, MoveConfiguration moveConfiguration)
{
    std::shared_ptr<WmErrorCode> errCodePtr = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    std::shared_ptr<std::string> errMsgPtr = std::make_shared<std::string>();
    const char* const where = __func__;
    execute = [weakToken, errCodePtr, errMsgPtr, x, y, moveConfiguration, where] {
        if (errCodePtr == nullptr) {
            return;
        }
        if (*errCodePtr != WmErrorCode::WM_OK) {
            return;
        }
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_LAYOUT, "%{public}s window is nullptr", where);
            *errCodePtr = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            return;
        }
        *errCodePtr = WM_JS_TO_ERROR_CODE_MAP.at(window->MoveToAsync(x, y, moveConfiguration, *errMsgPtr));
        TLOGND(WmsLogTag::WMS_LAYOUT, "%{public}s end, window [%{public}u, %{public}s] err=%{public}d",
            where, window->GetWindowId(), window->GetWindowName().c_str(), *errCodePtr);
    };
    complete = [weakToken, errCodePtr, errMsgPtr](napi_env env, NapiAsyncTask& task, int32_t status) {
        if (errCodePtr == nullptr) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowToAsync",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY));
            return;
        }
        if (*errCodePtr == WmErrorCode::WM_OK) {
            task.Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowToAsync", *errCodePtr);
            std::string errorMsg = "[window][moveWindowToAsync]msg: OnMoveWindowToAsync failed";
            APPEND_ERROR_MESSAGE_PTR(errorMsg, errMsgPtr);
            task.Reject(env, JsErrUtils::CreateJsError(env, *errCodePtr, errorMsg));
        }
    };
}

/** @note @window.layout */
napi_value JsWindow::OnMoveWindowToAsync(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 2) { // 2: minimum param num
        TLOGE(WmsLogTag::WMS_LAYOUT, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowToAsync",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][moveWindowToAsync]msg: The number of parameters is invalid");
    }
    int32_t x = 0;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], x)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to x");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowToAsync",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][moveWindowToAsync]msg: Failed to convert parameter to x");
    }
    int32_t y = 0;
    if (!ConvertFromJsValue(env, argv[INDEX_ONE], y)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to y");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowToAsync",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][moveWindowToAsync]msg: Failed to convert parameter to y");
    }
    MoveConfiguration moveConfiguration;
    size_t lastParamIndex = INDEX_TWO;
    if (argc > 2 && argv[INDEX_TWO] != nullptr && GetType(env, argv[INDEX_TWO]) == napi_object) { // 2: x/y params num
        lastParamIndex = INDEX_THREE; // MoveConfiguration is optional param
        if (!GetMoveConfigurationFromJsValue(env, argv[INDEX_TWO], moveConfiguration)) {
            TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to moveConfiguration");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowToAsync",
                WmErrorCode::WM_ERROR_INVALID_PARAM);
            return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
                "[window][moveWindowToAsync]msg: Failed to convert parameter to moveConfiguration");
        }
        if (IsVirtualDisplay(moveConfiguration.displayId)) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowToAsync", WmErrorCode::WM_OK);
        }
    }
    NapiAsyncTask::ExecuteCallback execute;
    NapiAsyncTask::CompleteCallback complete;
    SetMoveWindowToAsyncTask(execute, complete, wptr<Window>(windowToken_), x, y, moveConfiguration);

    napi_value lastParam = (argc <= lastParamIndex) ? nullptr :
        ((argv[lastParamIndex] != nullptr && GetType(env, argv[lastParamIndex]) == napi_function) ?
         argv[lastParamIndex] : nullptr);
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnMoveWindowToAsync",
        env, CreateAsyncTaskWithLastParam(env, lastParam, std::move(execute), std::move(complete), &result));
    return result;
}

static void SetMoveWindowToGlobalAsyncTask(NapiAsyncTask::ExecuteCallback& execute,
    NapiAsyncTask::CompleteCallback& complete, const wptr<Window>& weakToken,
    int32_t x, int32_t y, MoveConfiguration moveConfiguration)
{
    std::shared_ptr<WmErrorCode> errCodePtr = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    const char* const where = __func__;
    execute = [weakToken, errCodePtr, x, y, moveConfiguration, where] {
        if (errCodePtr == nullptr) {
            return;
        }
        if (*errCodePtr != WmErrorCode::WM_OK) {
            return;
        }
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_LAYOUT, "%{public}s window is nullptr", where);
            *errCodePtr = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            return;
        }
        *errCodePtr = WM_JS_TO_ERROR_CODE_MAP.at(window->MoveWindowToGlobal(x, y, moveConfiguration));
        TLOGND(WmsLogTag::WMS_LAYOUT, "%{public}s end, window [%{public}u, %{public}s] err=%{public}d",
            where, window->GetWindowId(), window->GetWindowName().c_str(), *errCodePtr);
    };
    complete = [weakToken, errCodePtr](napi_env env, NapiAsyncTask& task, int32_t status) {
        if (errCodePtr == nullptr) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowToGlobal",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY));
            return;
        }
        if (*errCodePtr == WmErrorCode::WM_OK) {
            task.Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowToGlobal", *errCodePtr);
            task.Reject(env, JsErrUtils::CreateJsError(
                env, *errCodePtr, "[window][moveWindowToGlobal]msg: OnMoveWindowToGlobal failed"));
        }
    };
}

/** @note @window.layout */
napi_value JsWindow::OnMoveWindowToGlobal(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 2) { // 2:minimum param num
        TLOGE(WmsLogTag::WMS_LAYOUT, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowToGlobal",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][moveWindowToGlobal]msg: The number of parameters is invalid");
    }
    int32_t x = 0;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], x)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to x");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowToGlobal",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][moveWindowToGlobal]msg: Failed to convert parameter to x");
    }
    int32_t y = 0;
    if (!ConvertFromJsValue(env, argv[INDEX_ONE], y)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to y");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowToGlobal",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][moveWindowToGlobal]msg: Failed to convert parameter to y");
    }
    MoveConfiguration moveConfiguration;
    size_t lastParamIndex = INDEX_TWO;
    if (argc > 2 && argv[INDEX_TWO] != nullptr && GetType(env, argv[INDEX_TWO]) == napi_object) { // 2: x/y params num
        lastParamIndex = INDEX_THREE; // MoveConfiguration is optional param
        if (!GetMoveConfigurationFromJsValue(env, argv[INDEX_TWO], moveConfiguration)) {
            TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to moveConfiguration");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowToGlobal",
                WmErrorCode::WM_ERROR_INVALID_PARAM);
            return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
                "[window][moveWindowToGlobal]msg: Failed to convert parameter to moveConfiguration");
        }
        if (IsVirtualDisplay(moveConfiguration.displayId)) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowToGlobal", WmErrorCode::WM_OK);
        }
    }
    NapiAsyncTask::ExecuteCallback execute;
    NapiAsyncTask::CompleteCallback complete;
    SetMoveWindowToGlobalAsyncTask(execute, complete, wptr<Window>(windowToken_), x, y, moveConfiguration);

    napi_value lastParam = (argc <= lastParamIndex) ? nullptr :
        ((argv[lastParamIndex] != nullptr && GetType(env, argv[lastParamIndex]) == napi_function) ?
         argv[lastParamIndex] : nullptr);
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnMoveWindowToGlobal",
        env, CreateAsyncTaskWithLastParam(env, lastParam, std::move(execute), std::move(complete), &result));
    return result;
}

/** @note @window.layout */
napi_value JsWindow::OnMoveWindowToGlobalDisplay(napi_env env, napi_callback_info info)
{
    size_t argc = TWO_PARAMS_SIZE;
    napi_value argv[TWO_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != TWO_PARAMS_SIZE) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Invalid argc: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowToGlobalDisplay",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][moveWindowToGlobalDisplay]msg: The number of parameters is invalid");
    }

    int32_t x = 0;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], x)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to x");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowToGlobalDisplay",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][moveWindowToGlobalDisplay]msg: Failed to convert parameter to x");
    }
    int32_t y = 0;
    if (!ConvertFromJsValue(env, argv[INDEX_ONE], y)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to y");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowToGlobalDisplay",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][moveWindowToGlobalDisplay]msg: Failed to convert parameter to y");
    }

    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [windowToken = wptr<Window>(windowToken_), x, y, env, napiAsyncTask, where = __func__] {
        auto window = windowToken.promote();
        if (!window) {
            TLOGNE(WmsLogTag::WMS_LAYOUT, "%{public}s: window is nullptr", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowToGlobalDisplay",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][moveWindowToGlobalDisplay]msg: Window is nullptr"));
            return;
        }
        auto moveResult = window->MoveWindowToGlobalDisplay(x, y);
        auto it = WM_JS_TO_ERROR_CODE_MAP.find(moveResult);
        WmErrorCode ret = (it != WM_JS_TO_ERROR_CODE_MAP.end()) ? it->second : WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
        if (ret == WmErrorCode::WM_OK) {
            napiAsyncTask->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowToGlobalDisplay", ret);
            napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, ret,
                "[window][moveWindowToGlobalDisplay]msg: Failed"));
        }
        TLOGNI(WmsLogTag::WMS_LAYOUT,
            "%{public}s: window: [%{public}u, %{public}s], x: %{public}d, y: %{public}d, ret: %{public}d",
            where, window->GetWindowId(), window->GetWindowName().c_str(), x, y, static_cast<int32_t>(ret));
    };
    if (napi_status::napi_ok != napi_send_event(env, asyncTask, napi_eprio_high)) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.moveWindowToGlobalDisplay",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][moveWindowToGlobalDisplay]msg: Failed to send event"));
    }
    return result;
}

/** @note @window.layout */
napi_value JsWindow::OnGetGlobalScaledRect(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "window is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getGlobalRect",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getGlobalScaledRect]msg: Window is nullptr");
    }
    Rect globalScaledRect;
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->GetGlobalScaledRect(globalScaledRect));
    if (ret != WmErrorCode::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getGlobalRect", ret);
        return NapiThrowError(env, ret, "[window][getGlobalScaledRect]");
    }
    napi_value globalScaledRectObj = GetRectAndConvertToJsValue(env, globalScaledRect);
    if (globalScaledRectObj == nullptr) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "globalScaledRectObj is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getGlobalRect",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getGlobalScaledRect]msg: Failed to convert result into JS value object.");
    }
    return globalScaledRectObj;
}

/** @note @window.layout */
napi_value JsWindow::OnResize(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 2 || argc > 3) { // 2: minimum param num, 3: maximum param num
        TLOGE(WmsLogTag::WMS_LAYOUT, "Argc is invalid: %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    int32_t width = 0;
    if (errCode == WMError::WM_OK && !ConvertFromJsValue(env, argv[0], width)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to width");
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    int32_t height = 0;
    if (errCode == WMError::WM_OK && !ConvertFromJsValue(env, argv[1], height)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to height");
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    if (width <= 0 || height <= 0) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "width or height should greater than 0!");
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    // 2: params num; 2: index of callback
    napi_value lastParam = (argc <= 2) ? nullptr : (GetType(env, argv[2]) == napi_function ? argv[2] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [windowToken = wptr<Window>(windowToken_), errCode, width, height,
                      env, task = napiAsyncTask, where = __func__] {
        if (errCode != WMError::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.resetSize",
                WmErrorCode::WM_ERROR_INVALID_PARAM);
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode, "[window][resize]msg: Invalid param"));
            TLOGNE(WmsLogTag::WMS_LAYOUT, "%{public}s: invalid param", where);
            return;
        }
        auto window = windowToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_LAYOUT, "%{public}s: window is nullptr", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.resetSize",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR,
                "[window][resize]msg: Window is nullptr"));
            return;
        }
        std::string errMsg;
        WMError ret = window->Resize(static_cast<uint32_t>(width), static_cast<uint32_t>(height), errMsg);
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.resetSize",
                WM_JS_TO_ERROR_CODE_MAP.at(ret));
            std::string errorMsg = "[window][resize]msg: Failed";
            APPEND_ERROR_MESSAGE(errorMsg, errMsg);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, errorMsg));
        }
        TLOGND(WmsLogTag::WMS_LAYOUT, "%{public}s: end, window [%{public}u, %{public}s] ret=%{public}d",
               where, window->GetWindowId(), window->GetWindowName().c_str(), ret);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnResize") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.resetSize",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][resize]msg: Failed to send event"));
    }
    return result;
}

/** @note @window.layout */
napi_value JsWindow::OnResizeWindow(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 2) { // 2: minimum param num
        TLOGE(WmsLogTag::WMS_LAYOUT, "Argc is invalid: %{public}zu", argc);
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    }
    int32_t width = 0;
    if (errCode == WmErrorCode::WM_OK && !ConvertFromJsValue(env, argv[0], width)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to width");
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    }
    int32_t height = 0;
    if (errCode == WmErrorCode::WM_OK && !ConvertFromJsValue(env, argv[1], height)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to height");
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    }
    if (width <= 0 || height <= 0) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "width or height should greater than 0!");
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    }
    if (errCode == WmErrorCode::WM_ERROR_INVALID_PARAM) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.resize",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    // 2: params num; 2: index of callback
    napi_value lastParam = (argc <= 2) ? nullptr :
        ((argv[2] != nullptr && GetType(env, argv[2]) == napi_function) ? argv[2] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [windowToken = wptr<Window>(windowToken_), width, height,
                      env, task = napiAsyncTask, where = __func__] {
        auto window = windowToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_LAYOUT, "%{public}s: window is nullptr", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.resize",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY));
            return;
        }
        std::string errMsg;
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(
            window->Resize(static_cast<uint32_t>(width), static_cast<uint32_t>(height), errMsg));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.resize", ret);
            std::string errorMsg = "Window resize failed";
            APPEND_ERROR_MESSAGE(errorMsg, errMsg);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, errorMsg));
        }
        TLOGND(WmsLogTag::WMS_LAYOUT, "%{public}s: window [%{public}u, %{public}s] ret=%{public}d",
               where, window->GetWindowId(), window->GetWindowName().c_str(), ret);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnResizeWindow") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.resize",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY, "failed to send event"));
    }
    return result;
}

static void SetResizeWindowAsyncTask(NapiAsyncTask::ExecuteCallback& execute, NapiAsyncTask::CompleteCallback& complete,
    wptr<Window> weakToken, int32_t width, int32_t height)
{
    std::shared_ptr<WmErrorCode> errCodePtr = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    const char* const where = __func__;
    execute = [weakToken, errCodePtr, width, height, where] {
        if (errCodePtr == nullptr) {
            return;
        }
        if (*errCodePtr != WmErrorCode::WM_OK) {
            return;
        }
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            TLOGE(WmsLogTag::WMS_LAYOUT, "window is nullptr");
            *errCodePtr = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            return;
        }
        *errCodePtr = WM_JS_TO_ERROR_CODE_MAP.at(
            weakWindow->ResizeAsync(static_cast<uint32_t>(width), static_cast<uint32_t>(height)));
        TLOGND(WmsLogTag::WMS_LAYOUT, "%{public}s end, window [%{public}u, %{public}s] err=%{public}d",
            where, weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str(), *errCodePtr);
    };
    complete = [weakToken, errCodePtr](napi_env env, NapiAsyncTask& task, int32_t status) {
        if (errCodePtr == nullptr) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.resizeAsync",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY));
            return;
        }
        if (*errCodePtr == WmErrorCode::WM_OK) {
            task.Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.resizeAsync", *errCodePtr);
            task.Reject(env, JsErrUtils::CreateJsError(env, *errCodePtr, "[window][resizeWindowAsync]"));
        }
    };
}

/** @note @window.layout */
napi_value JsWindow::OnResizeWindowAsync(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    size_t argc = 4; // 4: number of arg
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    std::string errorMsg;
    if (argc < 2) { // 2: minimum param num
        TLOGE(WmsLogTag::WMS_LAYOUT, "Argc is invalid: %{public}zu", argc);
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
        errorMsg = "The number of parameters is invalid";
    }
    int32_t width = 0;
    if (errCode == WmErrorCode::WM_OK && !ConvertFromJsValue(env, argv[0], width)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to width");
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
        errorMsg = "Failed to convert parameter to width";
    }
    int32_t height = 0;
    if (errCode == WmErrorCode::WM_OK && !ConvertFromJsValue(env, argv[1], height)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to height");
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
        errorMsg = "Failed to convert parameter to height";
    }
    if (width <= 0 || height <= 0) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "width or height should greater than 0!");
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
        errorMsg = "width or height should greater than 0!";
    }
    if (errCode == WmErrorCode::WM_ERROR_INVALID_PARAM) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.resizeAsync",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][resizeWindowAsync]msg: " + errorMsg);
    }

    wptr<Window> weakToken(windowToken_);
    NapiAsyncTask::ExecuteCallback execute;
    NapiAsyncTask::CompleteCallback complete;
    SetResizeWindowAsyncTask(execute, complete, weakToken, width, height);

    // 2: params num; 2: index of callback
    napi_value lastParam = (argc <= 2) ? nullptr :
        ((argv[2] != nullptr && GetType(env, argv[2]) == napi_function) ? argv[2] : nullptr);
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnResizeWindowAsync",
        env, CreateAsyncTaskWithLastParam(env, lastParam, std::move(execute), std::move(complete), &result));
    return result;
}

/** @note @window.layout */
template <typename PositionTransformFunc>
napi_value JsWindow::HandlePositionTransform(
    napi_env env, napi_callback_info info, PositionTransformFunc transformFunc, const char* caller)
{
    const std::string histogramName = (std::string(caller) == "OnClientToGlobalDisplay")
        ? "ArkUI.window.clientToGlobalDisplay" : "ArkUI.window.globalDisplayToClient";
    size_t argc = TWO_PARAMS_SIZE;
    napi_value argv[TWO_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != TWO_PARAMS_SIZE) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "%{public}s: Invalid argc: %{public}zu", caller, argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE(histogramName.c_str(),
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }

    int32_t x = 0;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], x)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "%{public}s: Failed to convert parameter to x", caller);
        HISTOGRAM_ENUMERATION_ERROR_CODE(histogramName.c_str(),
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    int32_t y = 0;
    if (!ConvertFromJsValue(env, argv[INDEX_ONE], y)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "%{public}s: Failed to convert parameter to y", caller);
        HISTOGRAM_ENUMERATION_ERROR_CODE(histogramName.c_str(),
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }

    if (!windowToken_) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "%{public}s: window is nullptr", caller);
        HISTOGRAM_ENUMERATION_ERROR_CODE(histogramName.c_str(),
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
    }

    Position inPosition { x, y };
    Position outPosition;
    auto transformRet = transformFunc(windowToken_, inPosition, outPosition);
    auto it = WM_JS_TO_ERROR_CODE_MAP.find(transformRet);
    WmErrorCode errCode = (it != WM_JS_TO_ERROR_CODE_MAP.end()) ? it->second : WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
    if (errCode != WmErrorCode::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE(histogramName.c_str(), errCode);
        return NapiThrowError(env, errCode);
    }
    TLOGI(WmsLogTag::WMS_LAYOUT, "%{public}s: windowId: %{public}u, inPosition: %{public}s, outPosition: %{public}s",
        caller, windowToken_->GetWindowId(), inPosition.ToString().c_str(), outPosition.ToString().c_str());

    auto jsOutPosition = BuildJsPosition(env, outPosition);
    if (!jsOutPosition) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "%{public}s: Failed to build JS position object", caller);
        HISTOGRAM_ENUMERATION_ERROR_CODE(histogramName.c_str(),
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
    }
    return jsOutPosition;
}

/** @note @window.layout */
napi_value JsWindow::OnClientToGlobalDisplay(napi_env env, napi_callback_info info)
{
    std::string errMsg;
    return HandlePositionTransform(
        env, info,
        [&errMsg](const sptr<Window>& window, const Position& inPosition, Position& outPosition) {
            return window->ClientToGlobalDisplay(inPosition, outPosition, errMsg);
        },
        __func__);
}

/** @note @window.layout */
napi_value JsWindow::OnGlobalDisplayToClient(napi_env env, napi_callback_info info)
{
    std::string errMsg;
    return HandlePositionTransform(
        env, info,
        [&errMsg](const sptr<Window>& window, const Position& inPosition, Position& outPosition) {
            return window->GlobalDisplayToClient(inPosition, outPosition, errMsg);
        },
        __func__);
}

napi_value JsWindow::OnSetWindowType(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argc > 2) { // 2 is max num of argc
        WLOGFE("Argc is invalid: %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    WindowType winType = WindowType::SYSTEM_WINDOW_BASE;
    uint32_t resultValue = 0;
    if (errCode == WMError::WM_OK && !ConvertFromJsValue(env, argv[0], resultValue)) {
        WLOGFE("Failed to convert parameter to windowType");
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    if (resultValue >= static_cast<uint32_t>(WindowType::SYSTEM_WINDOW_BASE) &&
        resultValue <= static_cast<uint32_t>(WindowType::SYSTEM_WINDOW_END)) {
        winType = static_cast<WindowType>(resultValue); // adapt to the old version
    } else if (JS_TO_NATIVE_WINDOW_TYPE_MAP.count(static_cast<ApiWindowType>(resultValue)) != 0) {
        winType = JS_TO_NATIVE_WINDOW_TYPE_MAP.at(static_cast<ApiWindowType>(resultValue));
    } else {
        WLOGFE("Do not support this type: %{public}u", resultValue);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }

    wptr<Window> weakToken(windowToken_);
    const char* const where = __func__;
    NapiAsyncTask::CompleteCallback complete =
        [weakToken, winType, errCode, where, windowName = windowName_](napi_env env, NapiAsyncTask& task,
            int32_t status) {
            auto startTime = std::chrono::steady_clock::now();
            auto weakWindow = weakToken.promote();
            if (weakWindow == nullptr) {
                WLOGFE("window is nullptr");
                task.Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR,
                    "[window][setWindowType]msg: The window is not created or destroyed, window name='" +
                    windowName + "'."));
                return;
            }
            if (errCode != WMError::WM_OK) {
                task.Reject(env, JsErrUtils::CreateJsError(env, errCode,
                    "[window][setWindowType]msg: Invalid parameter, window name='" +
                    weakWindow->GetWindowName() + "'."));
                WLOGFE("get invalid param");
                return;
            }
            std::string errMsg;
            WMError ret = weakWindow->SetWindowType(winType, errMsg);
            if (ret == WMError::WM_OK) {
                task.Resolve(env, NapiGetUndefined(env));
            } else {
                std::string errorMsg = "[window][setWindowType]msg: " +
                    (errMsg.empty() ? "Window set type failed" : errMsg);
                if (!errorMsg.empty() && errorMsg.back() == '.') {
                    errorMsg.pop_back();
                }
                errorMsg += ", window name='" + weakWindow->GetWindowName() + "'.";
                task.Reject(env, JsErrUtils::CreateJsError(env, ret, errorMsg));
            }
            auto endTime = std::chrono::steady_clock::now();
            auto duration = static_cast<int32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                endTime - startTime).count());
            HISTOGRAM_TIMES("ArkUI.window.setWindowTypeTime", duration);
            WLOGI("%{public}s end, window [%{public}u, %{public}s] ret=%{public}d",
                where, weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str(), ret);
        };
    napi_value lastParam = (argc <= 1) ? nullptr :
        (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnSetWindowType",
        env, CreateAsyncTaskWithLastParam(env, lastParam, nullptr, std::move(complete), &result));
    return result;
}

/** @note @window.layout */
napi_value JsWindow::OnSetWindowMode(napi_env env, napi_callback_info info)
{
    if (!Permission::IsSystemCalling() && !Permission::IsStartByHdcd()) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "permission denied!");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowMode",
            WmErrorCode::WM_ERROR_NOT_SYSTEM_APP);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP,
            "[window][setwindowMode]msg: Permission denied!");
    }
    WmErrorCode errCode = WmErrorCode::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) {
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    }
    WindowMode winMode = WindowMode::WINDOW_MODE_FULLSCREEN;
    if (errCode == WmErrorCode::WM_OK) {
        napi_value nativeMode = argv[0];
        if (nativeMode == nullptr) {
            errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
        } else {
            uint32_t resultValue = 0;
            napi_get_value_uint32(env, nativeMode, &resultValue);
            if (resultValue >= static_cast<uint32_t>(WindowMode::WINDOW_MODE_SPLIT_PRIMARY)) {
                winMode = static_cast<WindowMode>(resultValue);
            } else if (resultValue >= static_cast<uint32_t>(ApiWindowMode::UNDEFINED) &&
                resultValue <= static_cast<uint32_t>(ApiWindowMode::MODE_END)) {
                winMode = JS_TO_NATIVE_WINDOW_MODE_MAP.at(
                    static_cast<ApiWindowMode>(resultValue));
            } else {
                errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
            }
        }
    }
    if (errCode == WmErrorCode::WM_ERROR_INVALID_PARAM) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowMode",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM, "[window][setwindowMode]msg: Invalid param");
    }
    napi_value lastParam = (argc == 1) ? nullptr :
        ((argv[1] != nullptr && GetType(env, argv[1]) == napi_function) ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [windowToken = wptr<Window>(windowToken_), winMode,
                      env, task = napiAsyncTask, where = __func__] {
        auto window = windowToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_LAYOUT, "%{public}s: window is nullptr", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowMode",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setWindowMode]msg: Window is nullptr"));
            return;
        }
        std::string errMsg;
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(window->SetWindowMode(winMode, errMsg));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowMode", ret);
            std::string errorMsg = "[window][setwindowMode]msg: Failed";
            APPEND_ERROR_MESSAGE(errorMsg, errMsg);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, errorMsg));
        }
        TLOGNI(WmsLogTag::WMS_LAYOUT, "%{public}s: end, window [%{public}u, %{public}s] ret=%{public}d",
               where, window->GetWindowId(), window->GetWindowName().c_str(), ret);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetWindowMode") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowMode",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setWindowMode]msg: Failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnGetProperties(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc > 1) {
        WLOGFE("Argc is invalid: %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    napi_value lastParam = (argc == 0) ? nullptr : (GetType(env, argv[0]) == napi_function ? argv[0] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), errCode, env, task = napiAsyncTask] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            WLOGFE("window is nullptr");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getProperties",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR,
                "[window][getProperties]msg: The window is not created or destroyed"));
            return;
        }
        if (errCode != WMError::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getProperties",
                WM_JS_TO_ERROR_CODE_MAP.at(errCode));
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode,
                "[window][getProperties]msg: Parameter error: at most one parameter is expected"));
            WLOGFE("window is nullptr or get invalid param");
            return;
        }
        WindowPropertyInfo windowPropertyInfo;
        WMError ret = window->GetWindowPropertyInfo(windowPropertyInfo);
        if (ret != WMError::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getProperties", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][getProperties]msg: Failed to get the window properties, window name='" +
                window->GetWindowName() + "'."));
            return;
        }
        auto objValue = CreateJsWindowPropertiesObject(env, windowPropertyInfo);
        if (objValue != nullptr) {
            task->Resolve(env, objValue);
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getProperties",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR,
                "[window][getProperties]msg: Failed to convert the window properties to a JS object, window name='" +
                window->GetWindowName() + "'."));
        }
        WLOGFD("Window [%{public}u, %{public}s] get properties end",
            window->GetWindowId(), window->GetWindowName().c_str());
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnGetProperties") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getProperties", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][getProperties]msg: Internal system error, unable to process the request, window name='" +
                windowName_ + "'."));
    }
    return result;
}

napi_value JsWindow::OnGetWindowPropertiesSync(napi_env env, napi_callback_info info)
{
    auto windowToken = GetWindowToken();
    if (windowToken == nullptr) {
        WLOGFW("window is nullptr or get invalid param");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowProperties", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowProperties]msg: The window is not created or destroyed");
    }
    WindowPropertyInfo windowPropertyInfo;
    WMError ret = windowToken->GetWindowPropertyInfo(windowPropertyInfo);
    TLOGD(WmsLogTag::WMS_ATTRIBUTE, "id=%{public}u, ret=%{public}d", windowPropertyInfo.id, ret);
    if (ret != WMError::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowProperties", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowProperties]msg: The window is not created or destroyed");
    }
    auto objValue = CreateJsWindowPropertiesObject(env, windowPropertyInfo);
    if (objValue != nullptr) {
        return objValue;
    } else {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowProperties", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowProperties]msg: Internal task error");
    }
}

bool NapiIsCallable(napi_env env, napi_value value)
{
    bool result = false;
    napi_is_callable(env, value, &result);
    return result;
}

napi_value JsWindow::OnRegisterWindowCallback(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        WLOGFE("Window %{public}s is nullptr", GetWindowName().c_str());
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.on",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][on]msg: The window is not created or destroyed, window name='" + windowName_ + "'.");
    }
    sptr<Window> windowToken = windowToken_;
    constexpr size_t argcMin = 2;
    constexpr size_t argcMax = 3;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < argcMin || argc > argcMax) {
        WLOGFE("Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.on",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][on]msg: Incorrect number of parameters, window name='" + windowName_ + "'.");
    }
    std::string cbType;
    if (!ConvertFromJsValue(env, argv[0], cbType)) {
        WLOGFE("Failed to convert parameter to callbackType");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][on]msg: Incorrect parameter types, window name='" + windowName_ + "'.");
    }
    size_t cbIndex = argc - 1;
    napi_value callback = argv[cbIndex];
    std::string errMsgPrefix = "[window][on('" + cbType + "')]msg: ";
    if (!NapiIsCallable(env, callback)) {
        WLOGI("Callback(info->argv[%{public}zu]) is not callable", cbIndex);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            errMsgPrefix + "Callback is not callable, window name='" + windowName_ + "'.");
    }

    napi_value parameter = nullptr;
    if (argc > argcMin) {
        parameter = argv[cbIndex - 1];
    }

    std::string errMsg;
    WmErrorCode ret = registerManager_->RegisterListener(windowToken, cbType, CaseType::CASE_WINDOW,
        env, callback, errMsg, parameter);
    if (ret != WmErrorCode::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.on", ret);
        return NapiThrowError(env, ret, errMsgPrefix + (errMsg.empty()? "Register listener failed." : errMsg));
    }
    TLOGI(WmsLogTag::DEFAULT, "Id=%{public}u, type=%{public}s", windowToken->GetWindowId(), cbType.c_str());
    // if comptible mode app adpt to immersive, avoid area change will be called when regist
    if (cbType == AVOID_AREA_CHANGE_CB && windowToken->IsAdaptToCompatibleImmersive()) {
        TLOGI(WmsLogTag::WMS_COMPAT, "notify avoid area change for compatible mode app when regist callback");
        windowToken->HookCompatibleModeAvoidAreaNotify();
    }
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnUnregisterWindowCallback(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        if (isDestroyed_) {
            TLOGI(WmsLogTag::WMS_LIFE, "window is already destroy, ignore.");
            return NapiGetUndefined(env);
        } else {
            TLOGI(WmsLogTag::WMS_LIFE, "Window is nullptr");
            return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][off]msg: The window is not created or destroyed, window name='" + windowName_ + "'.");
        }
    }
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) { // 2: maximum params nums
        WLOGFE("Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.off",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][off]msg: Incorrect number of parameters, window name='" + windowName_ + "'.");
    }
    std::string cbType;
    if (!ConvertFromJsValue(env, argv[0], cbType)) {
        WLOGFE("Failed to convert parameter to callbackType");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.off",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][off]msg: Incorrect parameter types, window name='" + windowName_ + "'.");
    }

    napi_value value = nullptr;
    WmErrorCode ret = WmErrorCode::WM_OK;
    std::string errMsgPrefix = "[window][off('" + cbType + "')]msg: ";
    std::string errMsg;
    if (argc == 1) {
        ret = registerManager_->UnregisterListener(windowToken_, cbType, CaseType::CASE_WINDOW, env, value, errMsg);
    } else {
        value = argv[1];
        if (value == nullptr || !NapiIsCallable(env, value)) {
            ret = registerManager_->UnregisterListener(windowToken_, cbType, CaseType::CASE_WINDOW, env, nullptr, errMsg);
        } else {
            ret = registerManager_->UnregisterListener(windowToken_, cbType, CaseType::CASE_WINDOW, env, value, errMsg);
        }
    }

    if (ret != WmErrorCode::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.off", ret);
        return NapiThrowError(env, ret, errMsgPrefix + (errMsg.empty()? "Unregister listener failed." : errMsg));
    }
    WLOGFI("Unregister end, window [%{public}u, %{public}s], type=%{public}s",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(), cbType.c_str());
    return NapiGetUndefined(env);
}

static sptr<IRemoteObject> GetBindDialogToken(napi_env env, napi_value argv0)
{
    sptr<IRemoteObject> token = NAPI_ohos_rpc_getNativeRemoteObject(env, argv0);
    if (token != nullptr) {
        return token;
    }
    std::shared_ptr<AbilityRuntime::RequestInfo> requestInfo =
        AbilityRuntime::RequestInfo::UnwrapRequestInfo(env, argv0);
    return (requestInfo != nullptr) ? requestInfo->GetToken() : nullptr;
}

napi_value JsWindow::OnBindDialogTarget(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_DIALOG, "window is nullptr!");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.bindDialogTarget",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][bindDialogTarget]msg: Window is nullptr.");
    }
    if (!Permission::IsSystemCalling()) {
        TLOGE(WmsLogTag::WMS_DIALOG, "permission denied, require system application!");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.bindDialogTarget",
            WmErrorCode::WM_ERROR_NOT_SYSTEM_APP);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP);
    }

    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);

    if (argc < 2) { // at least 2 params
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.bindDialogTarget",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    sptr<IRemoteObject> token = GetBindDialogToken(env, argv[0]);
    if (token == nullptr) {
        TLOGE(WmsLogTag::WMS_DIALOG, "token is null!");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.bindDialogTarget",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    napi_value value = argv[1];
    std::string errMsg;
    if (value == nullptr || !NapiIsCallable(env, value)) {
        registerManager_->RegisterListener(windowToken_,
            "dialogDeathRecipient", CaseType::CASE_WINDOW, env, nullptr, errMsg);
    } else {
        registerManager_->RegisterListener(windowToken_, "dialogDeathRecipient", CaseType::CASE_WINDOW, env, value, errMsg);
    }

    napi_value result = nullptr;
    const int lastParamIdx = 2;
    napi_value lastParam = (argc == lastParamIdx) ? nullptr :
        (GetType(env, argv[lastParamIdx]) == napi_function ? argv[lastParamIdx] : nullptr);
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    wptr<Window> weakToken(windowToken_);
    auto asyncTask = [weakToken, env, task = napiAsyncTask, token]() {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.bindDialogTarget",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][bindDialogTarget]msg: Weak window is nullptr."));
            return;
        }
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(weakWindow->BindDialogTarget(token));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.bindDialogTarget", ret);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret,
                "[window][bindDialogTarget]msg: Bind dialog target failed."));
        }

        TLOGI(WmsLogTag::WMS_SYSTEM, "BindDialogTarget end, window [%{public}u, %{public}s]",
            weakToken->GetWindowId(), weakToken->GetWindowName().c_str());
    };
    if (napi_send_event(env, asyncTask, napi_eprio_immediate, "OnBindDialogTarget") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.bindDialogTarget", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
            "[window][bindDialogTarget]msg: Send event failed."));
    }
    return result;
}

napi_value JsWindow::OnSetDialogBackGestureEnabled(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) { // at least 1 params
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDialogBackGestureEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setDialogBackGestureEnabled]msg: Mandatory parameters are left unspecified");
    }

    napi_value nativeVal = argv[0];
    if (nativeVal == nullptr) {
        TLOGE(WmsLogTag::WMS_DIALOG, "Failed to convert parameter to enable");
    }
    bool isEnabled = false;
    napi_status retCode = napi_get_value_bool(env, nativeVal, &isEnabled);
    if (retCode != napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDialogBackGestureEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setDialogBackGestureEnabled]msg: Incorrect parameter types");
    }

    wptr<Window> weakToken(windowToken_);
    std::shared_ptr<WmErrorCode> errCodePtr = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    NapiAsyncTask::ExecuteCallback execute = [weakToken, isEnabled, errCodePtr] {
        if (errCodePtr == nullptr) {
            return;
        }
        auto window = weakToken.promote();
        if (window == nullptr) {
            *errCodePtr = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            return;
        }
        *errCodePtr = ConvertErrorToCode(window->SetDialogBackGestureEnabled(isEnabled));
        TLOGI(WmsLogTag::WMS_DIALOG, "Window [%{public}u, %{public}s] set dialog window end",
            window->GetWindowId(), window->GetWindowName().c_str());
    };
    NapiAsyncTask::CompleteCallback complete =
        [weakToken, errCodePtr](napi_env env, NapiAsyncTask& task, int32_t status) {
            if (errCodePtr == nullptr) {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDialogBackGestureEnabled",
                    WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
                task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    "[window][setDialogBackGestureEnabled]"));
                return;
            }
            if (*errCodePtr == WmErrorCode::WM_OK) {
                task.Resolve(env, NapiGetUndefined(env));
            } else {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDialogBackGestureEnabled", *errCodePtr);
                task.Reject(env, JsErrUtils::CreateJsError(env, *errCodePtr, "[window][setDialogBackGestureEnabled]"));
            }
        };
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnSetTopmost",
        env, CreateAsyncTaskWithLastParam(env, nullptr, std::move(execute), std::move(complete), &result));
    return result;
}

static void LoadContentTask(std::shared_ptr<NativeReference> contentStorage, std::string contextUrl,
    sptr<Window> weakWindow, napi_env env, NapiAsyncTask& task, bool isLoadedByName)
{
    napi_value nativeStorage =  (contentStorage == nullptr) ? nullptr : contentStorage->GetNapiValue();
    AppExecFwk::Ability* ability = nullptr;
    GetAPI7Ability(env, ability);
    WmErrorCode ret;
    if (isLoadedByName) {
        ret = WM_JS_TO_ERROR_CODE_MAP.at(weakWindow->SetUIContentByName(contextUrl, env, nativeStorage, ability));
    } else {
        ret = WM_JS_TO_ERROR_CODE_MAP.at(
            weakWindow->NapiSetUIContent(contextUrl, env, nativeStorage, BackupAndRestoreType::NONE, nullptr, ability));
    }
    if (ret == WmErrorCode::WM_OK) {
        task.Resolve(env, NapiGetUndefined(env));
    } else {
        std::string errorMsg = isLoadedByName ?
            "[window][loadContentByName]msg: Window load content failed" :
            "[window][loadContent]msg: Window load content failed";
        errorMsg += ", window name='" + weakWindow->GetWindowName() + "'.";
        task.Reject(env, JsErrUtils::CreateJsError(env, ret, errorMsg));
    }
    WLOGFI("end, window [%{public}u, %{public}s] ret=%{public}d",
        weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str(), ret);
    return;
}

napi_value JsWindow::LoadContentScheduleOld(napi_env env, napi_callback_info info, bool isLoadedByName)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argc > 2) { // 2 maximum param num
        TLOGE(WmsLogTag::WMS_LIFE, "Argc is invalid: %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    std::string contextUrl;
    if (errCode == WMError::WM_OK && !ConvertFromJsValue(env, argv[0], contextUrl)) {
        TLOGE(WmsLogTag::WMS_LIFE, "Failed to convert parameter to context url");
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    napi_value callBack = nullptr;
    if (argc == 2) { // 2 param num
        callBack = argv[1];
    }
    std::shared_ptr<NativeReference> contentStorage = nullptr;
    wptr<Window> weakToken(windowToken_);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, callBack, &result);
    auto asyncTask = [weakToken, contentStorage, contextUrl, errCode, isLoadedByName, env,
        task = napiAsyncTask, windowName = windowName_] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            TLOGNE(WmsLogTag::WMS_LIFE, "window is nullptr");
            std::string errorMsg = isLoadedByName ?
                "[window][loadContentByName]msg: Window is nullptr" :
                "[window][loadContent]msg: Window is nullptr";
            errorMsg += ", window name='" + windowName + "'.";
            task->Reject(env, JsErrUtils::CreateJsError(env, WM_JS_TO_ERROR_CODE_MAP.at(WMError::WM_ERROR_NULLPTR),
                errorMsg));
            return;
        }
        if (errCode != WMError::WM_OK) {
            std::string errorMsg = isLoadedByName ?
                "[window][loadContentByName]msg: Parameter verification failed" :
                "[window][loadContent]msg: Parameter verification failed";
            errorMsg += ", window name='" + weakWindow->GetWindowName() + "'.";
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode, errorMsg));
            TLOGNE(WmsLogTag::WMS_LIFE, "Window is nullptr or get invalid param");
            return;
        }
        LoadContentTask(contentStorage, contextUrl, weakWindow, env, *task, isLoadedByName);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "LoadContentScheduleOld") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_LIFE, "napi send event failed, window state is abnormal");
    }
    return result;
}

napi_value JsWindow::LoadContentScheduleNew(napi_env env, napi_callback_info info, bool isLoadedByName)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 2) { // 2 param num
        TLOGE(WmsLogTag::WMS_LIFE, "Argc is invalid: %{public}zu", argc);
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    }
    std::string contextUrl;
    if (errCode == WmErrorCode::WM_OK && !ConvertFromJsValue(env, argv[0], contextUrl)) {
        TLOGE(WmsLogTag::WMS_LIFE, "Failed to convert parameter to context url");
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    }
    napi_value storage = nullptr;
    napi_value callBack = nullptr;
    if (argc == 2) { // 2: num of params
        storage = argv[1];
    } else if (argc >= 3) { // 3: num of params
        storage = argv[1];
        callBack = ((argv[2] != nullptr && GetType(env, argv[2]) == napi_function) ? // 2 param num
            argv[2] : nullptr); // 2 param num
    }
    if (errCode == WmErrorCode::WM_ERROR_INVALID_PARAM) {
        TLOGE(WmsLogTag::WMS_LIFE, "Window is nullptr or get invalid param");
        std::string errorMsg = isLoadedByName ?
            "[window][loadContentByName]msg: Parameter verification failed" :
            "[window][loadContent]msg: Parameter verification failed";
        errorMsg += ", window name='" + windowName_ + "'.";
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM, errorMsg);
    }
    std::shared_ptr<NativeReference> contentStorage = nullptr;
    if (storage != nullptr) {
        napi_ref result = nullptr;
        napi_create_reference(env, storage, 1, &result);
        contentStorage = std::shared_ptr<NativeReference>(reinterpret_cast<NativeReference*>(result));
    }
    wptr<Window> weakToken(windowToken_);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, callBack, &result);
    auto asyncTask = [weakToken, contentStorage, contextUrl, isLoadedByName, env,
        task = napiAsyncTask, windowName = windowName_] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            TLOGNE(WmsLogTag::WMS_LIFE, "Window is nullptr or get invalid param");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.loadContentErr", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            std::string errorMsg = isLoadedByName ?
                "[window][loadContentByName]msg: The window is not created or destroyed" :
                "[window][loadContent]msg: The window is not created or destroyed";
            errorMsg += ", window name='" + windowName + "'.";
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY, errorMsg));
            return;
        }
        LoadContentTask(contentStorage, contextUrl, weakWindow, env, *task, isLoadedByName);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "LoadContentScheduleNew") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.loadContentErr", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        TLOGE(WmsLogTag::WMS_LIFE, "napi send event failed, window state is abnormal");
    }
    return result;
}

napi_value JsWindow::OnLoadContent(napi_env env, napi_callback_info info, bool isLoadedByName)
{
    bool oldApi = false;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc == 1) {
        oldApi = true;
    } else if (argc == 2) { // 2 param num
        napi_value value = argv[1];
        if (value== nullptr || GetType(env, value) != napi_function) {
            oldApi = false;
        } else {
            oldApi = true;
        }
    }
    if (oldApi) {
        return LoadContentScheduleOld(env, info, isLoadedByName);
    } else {
        return LoadContentScheduleNew(env, info, isLoadedByName);
    }
}

napi_value JsWindow::OnGetUIContext(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc >= 1) {
        WLOGFE("Argc is invalid: %{public}zu, expect zero params", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }

    if (windowToken_ == nullptr) {
        WLOGFE("window is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getUIContext]msg: The window is not created or destroyed, window name='" +
            windowName_ + "'.");
    }

    auto uicontent = windowToken_->GetUIContent();
    if (uicontent == nullptr) {
        WLOGFW("uicontent is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getUIContext]msg: Uicontent is nullptr, window name='" + windowToken_->GetWindowName() +
            "'.");
    }

    napi_value uiContext = uicontent->GetUINapiContext();
    if (uiContext == nullptr) {
        WLOGFE("uiContext obtained from jsEngine is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getUIContext]msg: UiContext obtained from jsEngine is nullptr, window name='" +
            windowToken_->GetWindowName() + "'.");
    } else {
        return uiContext;
    }
}

napi_value JsWindow::OnSetUIContent(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) { // 2 maximum param num
        TLOGE(WmsLogTag::WMS_LIFE, "Argc is invalid: %{public}zu", argc);
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    }
    std::string contextUrl;
    if (errCode == WmErrorCode::WM_OK && !ConvertFromJsValue(env, argv[0], contextUrl)) {
        TLOGE(WmsLogTag::WMS_LIFE, "Failed to convert parameter to context url");
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    }
    napi_value callBack = nullptr;
    if (argc >= 2) { // 2 param num
        callBack = argv[1];
    }
    std::shared_ptr<NativeReference> contentStorage = nullptr;
    if (errCode == WmErrorCode::WM_ERROR_INVALID_PARAM) {
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setUIContent]msg: Parameter verification failed, window name='" + windowName_ + "'.");
    }

    wptr<Window> weakToken(windowToken_);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, callBack, &result);
    auto asyncTask = [weakToken, contentStorage, contextUrl, env, task = napiAsyncTask, windowName = windowName_] {
        auto startTime = std::chrono::steady_clock::now();
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            TLOGNE(WmsLogTag::WMS_LIFE, "Window is nullptr");
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setUIContent]msg: The window is not created or destroyed, window name='" +
                windowName + "'."));
            return;
        }
        LoadContentTask(contentStorage, contextUrl, weakWindow, env, *task, false);
        auto endTime = std::chrono::steady_clock::now();
        auto duration = static_cast<int32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
            endTime - startTime).count());
        HISTOGRAM_TIMES("ArkUI.window.setUIContentTime", duration);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetUIContent") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setUIContentErr", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        TLOGE(WmsLogTag::WMS_LIFE, "napi send event failed, window state is abnormal");
    }
    return result;
}

napi_value JsWindow::OnSetFullScreen(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argc > 2) { // 2: maximum params num
        TLOGE(WmsLogTag::WMS_IMMS, "Argc is invalid %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    bool isFullScreen = false;
    if (errCode == WMError::WM_OK) {
        napi_value nativeVal = argv[0];
        if (nativeVal == nullptr) {
            TLOGE(WmsLogTag::WMS_IMMS, "Failed to convert parameter to isFullScreen");
            errCode = WMError::WM_ERROR_INVALID_PARAM;
        } else {
            CHECK_NAPI_RETCODE(errCode, WMError::WM_ERROR_INVALID_PARAM,
                napi_get_value_bool(env, nativeVal, &isFullScreen));
        }
    }

    const char* const where = __func__;

    napi_value lastParam = (argc <= 1) ? nullptr : (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), isFullScreen, errCode, where,
                      env, task = napiAsyncTask] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            TLOGNE(WmsLogTag::WMS_IMMS, "window is nullptr");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setFullScreen",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR,
                "[window][setFullScreen]msg: The window is not created or destroyed"));
            return;
        }
        if (errCode != WMError::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setFullScreen",
                WM_JS_TO_ERROR_CODE_MAP.at(errCode));
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode,
                "[window][setFullScreen]msg: Failed to convert parameter to isFullScreen"));
            return;
        }
        WMError ret = weakWindow->SetFullScreen(isFullScreen);
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            TLOGNE(WmsLogTag::WMS_IMMS, "%{public}s failed, ret %{public}d", where, ret);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setFullScreen",
                WM_JS_TO_ERROR_CODE_MAP.at(ret));
            task->Reject(env, JsErrUtils::CreateJsError(env, ret,
                "[window][setFullScreen]msg: Failed to set full screen mode, window name='" +
                weakWindow->GetWindowName() + "'."));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetFullScreen") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setFullScreen", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setFullScreen]msg: Internal system error, unable to process the request, window name='" +
                windowName_ + "'."));
    }
    return result;
}

napi_value JsWindow::OnSetLayoutFullScreen(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argc > 2) { // 2: maximum params num
        TLOGE(WmsLogTag::WMS_IMMS, "Argc is invalid %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    bool isLayoutFullScreen = false;
    if (errCode == WMError::WM_OK) {
        napi_value nativeVal = argv[0];
        if (nativeVal == nullptr) {
            TLOGE(WmsLogTag::WMS_IMMS, "Failed to convert parameter to isLayoutFullScreen");
            errCode = WMError::WM_ERROR_INVALID_PARAM;
        } else {
            CHECK_NAPI_RETCODE(errCode, WMError::WM_ERROR_INVALID_PARAM,
                napi_get_value_bool(env, nativeVal, &isLayoutFullScreen));
        }
    }
    const char* const where = __func__;
    napi_value lastParam = (argc <= 1) ? nullptr : (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), isLayoutFullScreen, errCode, where,
                      env, task = napiAsyncTask] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            TLOGNE(WmsLogTag::WMS_IMMS, "window is nullptr");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setLayoutFullScreen",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR));
            return;
        }
        if (errCode != WMError::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setLayoutFullScreen",
                WM_JS_TO_ERROR_CODE_MAP.at(errCode));
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode, "Invalidate params."));
            return;
        }
        WMError ret = weakWindow->SetLayoutFullScreen(isLayoutFullScreen);
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            TLOGNE(WmsLogTag::WMS_IMMS, "%{public}s failed, ret %{public}d", where, ret);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setLayoutFullScreen",
                WM_JS_TO_ERROR_CODE_MAP.at(ret));
            task->Reject(env, JsErrUtils::CreateJsError(env,
                ret, "Window OnSetLayoutFullScreen failed."));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetLayoutFullScreen") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setLayoutFullScreen", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY, "failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnSetTitleAndDockHoverShown(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc > 2) { // 2: maximum params num
        TLOGE(WmsLogTag::WMS_LAYOUT_PC, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTitleAndDockHoverShown",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setTitleAndDockHoverShown]msg: Mandatory parameters are left unspecified");
    }
    bool isTitleHoverShown = true;
    if (argc > 0 && !ConvertFromJsValue(env, argv[INDEX_ZERO], isTitleHoverShown)) {
        TLOGE(WmsLogTag::WMS_LAYOUT_PC, "Failed to convert isTitleHoverShown parameter");
    }
    bool isDockHoverShown = true;
    if (argc > 1 && !ConvertFromJsValue(env, argv[INDEX_ONE], isDockHoverShown)) {
        TLOGE(WmsLogTag::WMS_LAYOUT_PC, "Failed to convert isDockHoverShown parameter");
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    const char* const where = __func__;
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), isTitleHoverShown,
        isDockHoverShown, env, task = napiAsyncTask, where] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_LAYOUT_PC, "%{public}s window is nullptr", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTitleAndDockHoverShown",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setTitleAndDockHoverShown]msg: The window is not created or destroyed"));
            return;
        }
        WMError errCode = window->SetTitleAndDockHoverShown(isTitleHoverShown, isDockHoverShown);
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(errCode);
        if (ret != WmErrorCode::WM_OK) {
            TLOGNE(WmsLogTag::WMS_LAYOUT_PC, "%{public}s set title and dock hover show failed, "
                "ret:%{public}d", where, ret);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTitleAndDockHoverShown", ret);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, "[window][setTitleAndDockHoverShown]"));
            return;
        }
        task->Resolve(env, NapiGetUndefined(env));
        TLOGNI(WmsLogTag::WMS_LAYOUT_PC, "%{public}s window [%{public}u, %{public}s] [%{public}d, %{public}d]",
            where, window->GetWindowId(), window->GetWindowName().c_str(),
            isTitleHoverShown, isDockHoverShown);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetTitleAndDockHoverShown") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTitleAndDockHoverShown",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, CreateJsError(env,
            static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
            "[window][setTitleAndDockHoverShown]msg: Internal task error"));
    }
    return result;
}

napi_value JsWindow::OnSetWindowLayoutFullScreen(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) { // 1: params num
        TLOGE(WmsLogTag::WMS_IMMS, "Argc is invalid %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowLayoutFullScreen",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowLayoutFullScreen]msg: Mandatory parameters are left unspecified");
    }
    bool isLayoutFullScreen = false;
    napi_value nativeVal = argv[0];
    if (nativeVal == nullptr) {
        TLOGE(WmsLogTag::WMS_IMMS, "Failed to convert parameter to isLayoutFullScreen");
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    } else {
        CHECK_NAPI_RETCODE(errCode, WmErrorCode::WM_ERROR_INVALID_PARAM,
            napi_get_value_bool(env, nativeVal, &isLayoutFullScreen));
    }
    if (errCode != WmErrorCode::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowLayoutFullScreen",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowLayoutFullScreen]msg: Incorrect parameter types");
    }
    const char* const where = __func__;
    const std::string windowName = windowName_;
    NapiAsyncTask::CompleteCallback complete =
        [weakToken = wptr<Window>(windowToken_), isLayoutFullScreen, windowName, where](napi_env env,
            NapiAsyncTask& task, int32_t status) {
            auto window = weakToken.promote();
            if (window == nullptr) {
                TLOGNE(WmsLogTag::WMS_IMMS, "%{public}s window is nullptr", where);
                task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    "[window][setWindowLayoutFullScreen]msg: The window " + windowName +
                    " is not created or destroyed"));
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowLayoutFullScreen",
                    WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
                return;
            }
            // compatibleMode app adapt to immersive need apply avoidArea method
            if (window->IsPcOrPadFreeMultiWindowMode() && !window->IsAdaptToCompatibleImmersive()) {
                TLOGNE(WmsLogTag::WMS_IMMS, "%{public}s device not support", where);
                window->SetIgnoreSafeArea(isLayoutFullScreen);
                task.Resolve(env, NapiGetUndefined(env));
                return;
            }
            WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(window->SetLayoutFullScreen(isLayoutFullScreen));
            if (ret == WmErrorCode::WM_OK) {
                task.Resolve(env, NapiGetUndefined(env));
            } else {
                TLOGNE(WmsLogTag::WMS_IMMS, "%{public}s failed, ret %{public}d", where, ret);
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowLayoutFullScreen", ret);
                task.Reject(env, JsErrUtils::CreateJsError(env, ret, "[window][setWindowLayoutFullScreen]"));
            }
        };

    napi_value lastParam = (argc <= 1) ? nullptr :
        ((argv[1] != nullptr && GetType(env, argv[1]) == napi_function) ? argv[1] : nullptr);
    napi_value result = nullptr;
    auto asyncTask = CreateAsyncTask(env, lastParam, nullptr,
        std::make_unique<NapiAsyncTask::CompleteCallback>(std::move(complete)), &result);
    NapiAsyncTask::Schedule("JsWindow::OnSetWindowLayoutFullScreen", env, std::move(asyncTask));
    return result;
}

napi_value JsWindow::OnSetSystemBarEnable(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_value lastParam = nullptr;
    if (argc > ARG_COUNT_ZERO && argv[INDEX_ZERO] != nullptr && GetType(env, argv[INDEX_ZERO]) == napi_function) {
        lastParam = argv[INDEX_ZERO];
    } else if (argc > ARG_COUNT_ONE && argv[INDEX_ONE] != nullptr && GetType(env, argv[INDEX_ONE]) == napi_function) {
        lastParam = argv[INDEX_ONE];
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    std::unordered_map<WindowType, SystemBarProperty> systemBarProperties;
    std::unordered_map<WindowType, SystemBarPropertyFlag> systemBarPropertyFlags;
    if (argc > ARG_COUNT_TWO || !GetSystemBarStatus(env, info, systemBarProperties, systemBarPropertyFlags)) {
        TLOGE(WmsLogTag::WMS_IMMS, "failed to convert parameter to systemBarProperties");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSystemBarEnable",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_INVALID_PARAM,
            "JsWindow::OnSetSystemBarEnable failed"));
        return result;
    }
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), env, task = napiAsyncTask,
        systemBarProperties = std::move(systemBarProperties),
        systemBarPropertyFlags = std::move(systemBarPropertyFlags)] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_IMMS, "window is nullptr");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSystemBarEnable",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR));
            return;
        }
        auto errCode = window->UpdateSystemBarProperties(systemBarProperties, systemBarPropertyFlags);
        if (errCode == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            TLOGNE(WmsLogTag::WMS_IMMS, "set system bar enable failed, errcode: %{public}d", errCode);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSystemBarEnable",
                WM_JS_TO_ERROR_CODE_MAP.at(errCode));
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode, "JsWindow::OnSetSystemBarEnable failed"));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetSystemBarEnable") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
    }
    return result;
}

napi_value JsWindow::OnSetWindowSystemBarEnable(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    std::unordered_map<WindowType, SystemBarProperty> systemBarProperties;
    std::unordered_map<WindowType, SystemBarPropertyFlag> systemBarPropertyFlags;
    if (argc < ARG_COUNT_ONE) {
        TLOGE(WmsLogTag::WMS_IMMS, "invalid argc");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowSystemBarEnable", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowSystemBarEnable]msg: Mandatory parameters are left unspecified");
    }
    if (!GetSystemBarStatus(env, info, systemBarProperties, systemBarPropertyFlags)) {
        TLOGE(WmsLogTag::WMS_IMMS, "failed to convert parameter to systemBarProperties");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowSystemBarEnable", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowSystemBarEnable]msg: Incorrect parameter types");
    }
    napi_value lastParam = nullptr;
    if (argc >= ARG_COUNT_ONE && argv[INDEX_ZERO] != nullptr && GetType(env, argv[INDEX_ZERO]) == napi_function) {
        lastParam = argv[INDEX_ZERO];
    } else if (argc >= ARG_COUNT_TWO && argv[INDEX_ONE] != nullptr && GetType(env, argv[INDEX_ONE]) == napi_function) {
        lastParam = argv[INDEX_ONE];
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), env, task = napiAsyncTask,
        systemBarProperties = std::move(systemBarProperties),
        systemBarPropertyFlags = std::move(systemBarPropertyFlags)] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_IMMS, "window is nullptr");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowSystemBarEnable",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setWindowSystemBarEnable]msg: The window is not created or destroyed"));
            return;
        }
        auto errCode = WM_JS_TO_ERROR_CODE_MAP.at(
            window->UpdateSystemBarProperties(systemBarProperties, systemBarPropertyFlags));
        if (errCode == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            TLOGNE(WmsLogTag::WMS_IMMS, "set system bar enable failed, errcode: %{public}d", errCode);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowSystemBarEnable", errCode);
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode,
                "[window][setWindowSystemBarEnable]"));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetWindowSystemBarEnable") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowSystemBarEnable",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setWindowSystemBarEnable]msg: Internal task error"));
    }
    return result;
}

napi_value JsWindow::OnSetSpecificSystemBarEnabled(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    std::string name;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], name) ||
        (name.compare("status") != 0 && name.compare("navigation") != 0 && name.compare("navigationIndicator") != 0)) {
        TLOGE(WmsLogTag::WMS_IMMS, "invalid systemBar name");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSpecificSystemBarEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setSpecificSystemBarEnabled]msg: Incorrect parameter types");
    }
    auto systemBarType = name.compare("status") == 0 ? WindowType::WINDOW_TYPE_STATUS_BAR :
                    (name.compare("navigation") == 0 ? WindowType::WINDOW_TYPE_NAVIGATION_BAR :
                                                       WindowType::WINDOW_TYPE_NAVIGATION_INDICATOR);
    bool systemBarEnable = false;
    bool systemBarEnableAnimation = false;
    if (!GetSpecificBarStatus(env, info, systemBarEnable, systemBarEnableAnimation)) {
        TLOGE(WmsLogTag::WMS_IMMS, "invalid param or argc:%{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSpecificSystemBarEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setSpecificSystemBarEnabled]msg: Mandatory parameters are left unspecified");
    }
    napi_value result = nullptr;
    const char* const where = __func__;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), env, task = napiAsyncTask,
        systemBarType, systemBarEnable, systemBarEnableAnimation, argc, where] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_IMMS, "%{public}s window is nullptr", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSpecificSystemBarEnabled",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setSpecificSystemBarEnabled]msg: The window is not created or destroyed"));
            return;
        }
        auto property = window->GetSystemBarPropertyByType(systemBarType);
        auto isSetAnimation = argc > ARG_COUNT_TWO;
        window->UpdateSpecificSystemBarEnabled(systemBarEnable,
            isSetAnimation ? systemBarEnableAnimation : property.enableAnimation_, property);
        SystemBarPropertyFlag propertyFlag = { true, false, false, isSetAnimation };
        auto errCode =
            WM_JS_TO_ERROR_CODE_MAP.at(window->UpdateSystemBarPropertyForPage(systemBarType, property, propertyFlag));
        if (errCode == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            TLOGNE(WmsLogTag::WMS_IMMS, "%{public}s failed, ret %{public}d", where, errCode);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSpecificSystemBarEnabled", errCode);
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode,
                "[window][setSpecificSystemBarEnabled]"));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetSpecificSystemBarEnabled") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSpecificSystemBarEnabled",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setSpecificSystemBarEnabled]msg: Internal task error"));
    }
    return result;
}

napi_value JsWindow::OnSetSystemBarProperties(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_value lastParam = (argc <= ARG_COUNT_ONE) ? nullptr :
        (GetType(env, argv[INDEX_ONE]) == napi_function ? argv[INDEX_ONE] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    std::unordered_map<WindowType, SystemBarProperty> systemBarProperties;
    std::unordered_map<WindowType, SystemBarPropertyFlag> systemBarPropertyFlags;
    if (argc < ARG_COUNT_ONE || argc > ARG_COUNT_TWO || argv[INDEX_ZERO] == nullptr ||
        !GetSystemBarPropertiesFromJs(env, argv[INDEX_ZERO], systemBarProperties, systemBarPropertyFlags)) {
        TLOGE(WmsLogTag::WMS_IMMS, "Failed to convert parameter to systemBarProperties");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSystemBarProperties",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_INVALID_PARAM));
        return result;
    }
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), env, task = napiAsyncTask,
        systemBarProperties = std::move(systemBarProperties),
        systemBarPropertyFlags = std::move(systemBarPropertyFlags)] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_IMMS, "window is nullptr");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSystemBarProperties",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR));
            return;
        }
        auto errCode = window->UpdateSystemBarProperties(systemBarProperties, systemBarPropertyFlags);
        if (errCode == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            TLOGNE(WmsLogTag::WMS_IMMS, "set system bar properties failed, errcode: %{public}d", errCode);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSystemBarProperties",
                WM_JS_TO_ERROR_CODE_MAP.at(errCode));
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode, "JsWindow::OnSetSystemBarProperties failed"));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetSystemBarProperties") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
    }
    return result;
}

napi_value JsWindow::OnSetWindowSystemBarProperties(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_value lastParam = (argc <= ARG_COUNT_ONE) ? nullptr :
        (GetType(env, argv[INDEX_ONE]) == napi_function ? argv[INDEX_ONE] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    std::unordered_map<WindowType, SystemBarProperty> systemBarProperties;
    std::unordered_map<WindowType, SystemBarPropertyFlag> systemBarPropertyFlags;
    if (argc < ARG_COUNT_ONE) {
        TLOGE(WmsLogTag::WMS_IMMS, "argc is invalid");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowSystemBarProperties",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowSystemBarProperties]msg: Mandatory parameters are left unspecified");
    }
    if (argv[INDEX_ZERO] == nullptr || !GetSystemBarPropertiesFromJs(env,
        argv[INDEX_ZERO], systemBarProperties, systemBarPropertyFlags)) {
        TLOGE(WmsLogTag::WMS_IMMS, "failed to convert parameter");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowSystemBarProperties",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowSystemBarProperties]msg: Incorrect parameter types");
    }
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), env, task = napiAsyncTask,
        systemBarProperties = std::move(systemBarProperties),
        systemBarPropertyFlags = std::move(systemBarPropertyFlags)] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_IMMS, "window is nullptr");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowSystemBarProperties",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setWindowSystemBarProperties]msg: The window is not created or destroyed"));
            return;
        }
        auto errCode = WM_JS_TO_ERROR_CODE_MAP.at(
            window->UpdateSystemBarProperties(systemBarProperties, systemBarPropertyFlags));
        if (errCode == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            TLOGNE(WmsLogTag::WMS_IMMS, "set system bar properties failed, errcode: %{public}d", errCode);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowSystemBarProperties", errCode);
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode,
                "[window][setWindowSystemBarProperties]"));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetWindowSystemBarProperties") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowSystemBarProperties",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setWindowSystemBarProperties]msg: Internal task error"));
    }
    return result;
}

napi_value JsWindow::OnGetWindowSystemBarPropertiesSync(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_IMMS, "window is null");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowSystemBarProperties",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowSystemBarProperties]msg: The window is not created or destroyed");
    }
    if (!WindowHelper::IsMainWindow(windowToken_->GetType())) {
        TLOGE(WmsLogTag::WMS_IMMS, "only main window is allowed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowSystemBarProperties",
            WmErrorCode::WM_ERROR_INVALID_CALLING);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][getWindowSystemBarProperties]msg: Invalid window type. Only main windows are supported");
    }
    auto objValue = CreateJsSystemBarPropertiesObject(env, windowToken_);
    if (objValue == nullptr) {
        TLOGE(WmsLogTag::WMS_IMMS, "get properties failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowSystemBarProperties",
            WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY,
            "[window][getWindowSystemBarProperties]msg: Create js object failed");
    }
    return objValue;
}

napi_value JsWindow::OnSetStatusBarColor(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < ARG_COUNT_ONE || argv[INDEX_ZERO] == nullptr) {
        TLOGE(WmsLogTag::WMS_IMMS, "no enough arguments");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setStatusBarColor", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setStatusBarColor]msg: Invalid parameters");
    }
    uint32_t contentColor = 0;
    if (!ParseColorMetrics(env, argv[INDEX_ZERO], contentColor)) {
        TLOGE(WmsLogTag::WMS_IMMS, "parse color failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setStatusBarColor", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setStatusBarColor]msg: parse color failed");
    }
    napi_value result = nullptr;
    napi_value lastParam = (argc <= ARG_COUNT_ONE) ? nullptr :
        (GetType(env, argv[INDEX_ONE]) == napi_function ? argv[INDEX_ONE] : nullptr);
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    TLOGI(WmsLogTag::WMS_IMMS, "target color: %{public}u", contentColor);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), env, contentColor, task = napiAsyncTask] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_IMMS, "window is null");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setStatusBarColor", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setStatusBarColor]msg: The window is not created or destroyed"));
            return;
        }
        auto errCode = UpdateStatusBarProperty(window, contentColor);
        if (errCode == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            TLOGNE(WmsLogTag::WMS_IMMS, "set status bar property error: %{public}d", errCode);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setStatusBarColor", WM_JS_TO_ERROR_CODE_MAP.at(errCode));
            task->Reject(env, JsErrUtils::CreateJsError(env, WM_JS_TO_ERROR_CODE_MAP.at(errCode),
                "[window][setStatusBarColor]"));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetStatusBarColor") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setStatusBarColor", WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY,
            "[window][setStatusBarColor]msg: Internal task error"));
    }
    return result;
}

napi_value JsWindow::OnGetStatusBarPropertySync(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_IMMS, "window is null");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getStatusBarProperty", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getStatusBarProperty]msg: The window is not created or destroyed");
    }
    if (!WindowHelper::IsMainWindow(windowToken_->GetType())) {
        TLOGE(WmsLogTag::WMS_IMMS, "only main window is allowed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getStatusBarProperty", WmErrorCode::WM_ERROR_INVALID_CALLING);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][getStatusBarProperty]msg: Invalid window type. Only main windows are supported");
    }
    auto objValue = GetStatusBarPropertyObject(env, windowToken_);
    if (objValue == nullptr) {
        TLOGE(WmsLogTag::WMS_IMMS, "get property failed");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getStatusBarProperty]msg: Internal task error");
    }
    return objValue;
}

static void ProcessWindowStateSnapshot(napi_env env, const wptr<Window>& weakToken,
    const std::shared_ptr<NapiAsyncTask>& task, const char* where)
{
    auto weakWindow = weakToken.promote();
    if (weakWindow == nullptr) {
        TLOGNE(WmsLogTag::WMS_ATTRIBUTE, "%{public}s: window is nullptr", where);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowStateSnapshot",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowStateSnapshot]msg: The window is not created or destroyed"));
        return;
    }
    std::string winStateSnapshot;
    WMError errCode = weakWindow->GetWindowStateSnapshot(winStateSnapshot);
    if (errCode != WMError::WM_OK) {
        TLOGNE(WmsLogTag::WMS_ATTRIBUTE, "%{public}s: get window state snapshot failed, errCode=%{public}d",
            where, static_cast<int32_t>(errCode));
        auto retErrCode = WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY;
        if (WM_JS_TO_ERROR_CODE_MAP.count(errCode) > 0) {
            retErrCode = WM_JS_TO_ERROR_CODE_MAP.at(errCode);
        }
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowStateSnapshot", retErrCode);
        task->Reject(env, JsErrUtils::CreateJsError(env, retErrCode,
            "[window][getWindowStateSnapshot]msg: Failed to get the window state snapshot, window name='" +
            weakWindow->GetWindowName() + "'."));
        return;
    }
    auto objValue = CreateJsValue(env, winStateSnapshot);
    if (objValue == nullptr) {
        TLOGNE(WmsLogTag::WMS_ATTRIBUTE, "%{public}s: create js object failed: winStateSnapshot=%{public}s",
            where, winStateSnapshot.c_str());
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowStateSnapshot",
            WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY);
        task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY,
            "[window][getWindowStateSnapshot]msg: Internal system error, unable to process the "
            "request, window name='" + weakWindow->GetWindowName() + "'."));
        return;
    }
    TLOGNI(WmsLogTag::WMS_ATTRIBUTE, "%{public}s: winStateSnapshot=%{public}s", where, winStateSnapshot.c_str());
    task->Resolve(env, objValue);
}

napi_value JsWindow::OnGetWindowStateSnapshot(napi_env env, napi_callback_info info)
{
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    const char* const where = __func__;
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), env, task = napiAsyncTask, where] {
        ProcessWindowStateSnapshot(env, weakToken, task, where);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnGetWindowStateSnapshot") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowStateSnapshot",
            WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY,
            "[window][getWindowStateSnapshot]msg: Internal system error, unable to process the request, window name='" +
            windowName_ + "'."));
    }
    return result;
}

napi_value JsWindow::OnEnableLandscapeMultiWindow(napi_env env, napi_callback_info info)
{
    TLOGI(WmsLogTag::WMS_MULTI_WINDOW, "In");
    WmErrorCode err = (windowToken_ == nullptr) ? WmErrorCode::WM_ERROR_STATE_ABNORMALLY : WmErrorCode::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), env, task = napiAsyncTask, err]() mutable {
        auto weakWindow = weakToken.promote();
        err = (weakWindow == nullptr) ? WmErrorCode::WM_ERROR_STATE_ABNORMALLY : err;
        if (err != WmErrorCode::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.enableLandscapeMultiWindow", err);
            task->Reject(env, JsErrUtils::CreateJsError(env, err));
            return;
        }
        WMError ret = weakWindow->SetLandscapeMultiWindow(true);
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.enableLandscapeMultiWindow",
                WM_JS_TO_ERROR_CODE_MAP.at(ret));
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY,
                "JsWindow::OnEnableLandscapeMultiWindow failed"));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnEnableLandscapeMultiWindow") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.enableLandscapeMultiWindow",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(
            env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY, "failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnDisableLandscapeMultiWindow(napi_env env, napi_callback_info info)
{
    TLOGI(WmsLogTag::WMS_MULTI_WINDOW, "In");
    WmErrorCode err = (windowToken_ == nullptr) ? WmErrorCode::WM_ERROR_STATE_ABNORMALLY : WmErrorCode::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);

    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), env, task = napiAsyncTask, err]() mutable {
        auto weakWindow = weakToken.promote();
        err = (weakWindow == nullptr) ? WmErrorCode::WM_ERROR_STATE_ABNORMALLY : err;
        if (err != WmErrorCode::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.disableLandscapeMultiWindow", err);
            task->Reject(env, JsErrUtils::CreateJsError(env, err));
            return;
        }
        WMError ret = weakWindow->SetLandscapeMultiWindow(false);
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.disableLandscapeMultiWindow",
                WM_JS_TO_ERROR_CODE_MAP.at(ret));
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY,
                "JsWindow::OnDisableLandscapeMultiWindow failed"));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnDisableLandscapeMultiWindow") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.disableLandscapeMultiWindow",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(
            env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY, "failed to send event"));
    }
    return result;
}

static void ParseAvoidAreaParam(napi_env env, napi_callback_info info, WMError& errCode, AvoidAreaType& avoidAreaType)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argc > 2) { // 2: maximum params num
        TLOGE(WmsLogTag::WMS_IMMS, "Argc is invalid %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    if (errCode == WMError::WM_OK) {
        napi_value nativeMode = argv[0];
        if (nativeMode == nullptr) {
            TLOGE(WmsLogTag::WMS_IMMS, "Failed to convert parameter to AvoidAreaType");
            errCode = WMError::WM_ERROR_INVALID_PARAM;
        } else {
            uint32_t resultValue = 0;
            CHECK_NAPI_RETCODE(errCode, WMError::WM_ERROR_INVALID_PARAM,
                napi_get_value_uint32(env, nativeMode, &resultValue));
            avoidAreaType = static_cast<AvoidAreaType>(resultValue);
            errCode = avoidAreaType > AvoidAreaType::TYPE_KEYBOARD ?
                WMError::WM_ERROR_INVALID_PARAM : WMError::WM_OK;
        }
    }
}

napi_value JsWindow::OnGetAvoidArea(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    AvoidAreaType avoidAreaType = AvoidAreaType::TYPE_SYSTEM;
    ParseAvoidAreaParam(env, info, errCode, avoidAreaType);
    const char* const where = __func__;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_value lastParam = (argc <= 1) ? nullptr :
        (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), errCode, avoidAreaType, where,
                      env, task = napiAsyncTask] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            TLOGNE(WmsLogTag::WMS_IMMS, "%{public}s window is nullptr", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getAvoidArea",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR));
            return;
        }
        if (errCode != WMError::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getAvoidArea",
                WM_JS_TO_ERROR_CODE_MAP.at(errCode));
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode));
            TLOGNE(WmsLogTag::WMS_IMMS, "%{public}s window is nullptr or get invalid param", where);
            return;
        }
        // getAvoidRect by avoidAreaType
        AvoidArea avoidArea;
        WMError ret = weakWindow->GetAvoidAreaByType(avoidAreaType, avoidArea);
        if (ret != WMError::WM_OK) {
            TLOGNE(WmsLogTag::WMS_IMMS, "%{public}s failed, ret %{public}d", where, ret);
            avoidArea.topRect_ = g_emptyRect;
            avoidArea.leftRect_ = g_emptyRect;
            avoidArea.rightRect_ = g_emptyRect;
            avoidArea.bottomRect_ = g_emptyRect;
        }
        napi_value avoidAreaObj = ConvertAvoidAreaToJsValue(env, avoidArea, avoidAreaType);
        if (avoidAreaObj != nullptr) {
            task->Resolve(env, avoidAreaObj);
        } else {
            TLOGNE(WmsLogTag::WMS_IMMS, "ConvertAvoidAreaToJsValue failed");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getAvoidArea",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR,
                "JsWindow::OnGetAvoidArea failed"));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnGetAvoidArea") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getAvoidArea", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY, "failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnGetWindowAvoidAreaSync(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) { // 1: params num
        TLOGE(WmsLogTag::WMS_IMMS, "invalid argc %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowAvoidArea", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getWindowAvoidArea]msg: Mandatory parameters are left unspecified");
    }
    AvoidAreaType avoidAreaType = AvoidAreaType::TYPE_SYSTEM;
    napi_value nativeMode = argv[0];
    if (nativeMode == nullptr) {
        TLOGE(WmsLogTag::WMS_IMMS, "invalid param");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowAvoidArea", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getWindowAvoidArea]msg: Incorrect parameter types");
    }
    uint32_t resultValue = 0;
    CHECK_NAPI_RETCODE(errCode, WmErrorCode::WM_ERROR_INVALID_PARAM,
        napi_get_value_uint32(env, nativeMode, &resultValue));
    avoidAreaType = static_cast<AvoidAreaType>(resultValue);
    errCode = avoidAreaType >= AvoidAreaType::TYPE_END ?
        WmErrorCode::WM_ERROR_INVALID_PARAM : WmErrorCode::WM_OK;
    if (errCode == WmErrorCode::WM_ERROR_INVALID_PARAM) {
        TLOGE(WmsLogTag::WMS_IMMS, "invalid param");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowAvoidArea", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getWindowAvoidArea]msg: Parameter verification failed");
    }

    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_IMMS, "window is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowAvoidArea", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowAvoidArea]msg: The window is not created or destroyed");
    }
    // getAvoidRect by avoidAreaType
    AvoidArea avoidArea;
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->GetAvoidAreaByType(avoidAreaType, avoidArea));
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_IMMS, "GetWindowAvoidAreaSync failed, ret %{public}d", ret);
        avoidArea.topRect_ = g_emptyRect;
        avoidArea.leftRect_ = g_emptyRect;
        avoidArea.rightRect_ = g_emptyRect;
        avoidArea.bottomRect_ = g_emptyRect;
    }
    napi_value avoidAreaObj = ConvertAvoidAreaToJsValue(env, avoidArea, avoidAreaType);
    if (avoidAreaObj != nullptr) {
        return avoidAreaObj;
    } else {
        TLOGE(WmsLogTag::WMS_IMMS, "ConvertAvoidAreaToJsValue failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowAvoidArea", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowAvoidArea]msg: Convert avoid area failed");
    }
}

napi_value JsWindow::OnGetWindowAvoidAreaIgnoringVisibilitySync(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) { // 1: params num
        TLOGE(WmsLogTag::WMS_IMMS, "invalid argc %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowAvoidAreaIgnoringVisibility",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getWindowAvoidAreaIgnoringVisibility]msg: Mandatory parameters are left unspecified");
    }
    AvoidAreaType avoidAreaType = AvoidAreaType::TYPE_SYSTEM;
    napi_value nativeType = argv[0];
    if (nativeType == nullptr) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowAvoidAreaIgnoringVisibility",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getWindowAvoidAreaIgnoringVisibility]msg: Incorrect parameter types");
    }
    uint32_t resultValue = 0;
    CHECK_NAPI_RETCODE(errCode, WmErrorCode::WM_ERROR_INVALID_PARAM,
        napi_get_value_uint32(env, nativeType, &resultValue));
    avoidAreaType = static_cast<AvoidAreaType>(resultValue);
    errCode = avoidAreaType >= AvoidAreaType::TYPE_END ?
        WmErrorCode::WM_ERROR_INVALID_PARAM : WmErrorCode::WM_OK;
    if (errCode == WmErrorCode::WM_ERROR_INVALID_PARAM) {
        TLOGE(WmsLogTag::WMS_IMMS, "invalid param");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowAvoidAreaIgnoringVisibility",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getWindowAvoidAreaIgnoringVisibility]msg: Parameter verification failed");
    }
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_IMMS, "window is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowAvoidAreaIgnoringVisibility",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowAvoidAreaIgnoringVisibility]msg: The window is not created or destroyed");
    }

    AvoidArea avoidArea;
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(
        windowToken_->GetAvoidAreaByTypeIgnoringVisibility(avoidAreaType, avoidArea));
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_IMMS, "failed, ret %{public}d", ret);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowAvoidAreaIgnoringVisibility", ret);
        return NapiThrowError(env, ret, "[window][getWindowAvoidAreaIgnoringVisibility]");
    }
    napi_value avoidAreaObj = ConvertAvoidAreaToJsValue(env, avoidArea, avoidAreaType, true);
    if (avoidAreaObj != nullptr) {
        return avoidAreaObj;
    } else {
        TLOGE(WmsLogTag::WMS_IMMS, "ConvertAvoidAreaToJsValue failed");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowAvoidAreaIgnoringVisibility]msg: Convert avoid area failed");
    }
}

napi_value JsWindow::OnGetAvoidAreaInsets(napi_env env, napi_callback_info info)
{
    if (!windowToken_) {
        TLOGE(WmsLogTag::WMS_IMMS, "window is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getAvoidAreaInsets]msg: The window is not created or destroyed");
    }
    AvoidAreaInsets insets;
    WmErrorCode errCode = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->GetAvoidAreaInsets(insets));
    if (errCode != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_IMMS, "GetAvoidAreaInsets failed, errCode %{public}d", errCode);
        return NapiThrowError(env, errCode,
            "[window][getAvoidAreaInsets]msg: Get insets failed");
    }
    napi_value insetsObj = ConvertAvoidAreaInsetsToJsValue(env, insets.left_, insets.top_,
        insets.right_, insets.bottom_);
    if (!insetsObj) {
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getAvoidAreaInsets]msg: Convert insets failed");
    }
    return insetsObj;
}

napi_value JsWindow::OnRegisterAvoidAreaInsetsChange(napi_env env, napi_callback_info info)
{
    size_t argc = TWO_PARAMS_SIZE;
    napi_value argv[TWO_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ONE_PARAMS_SIZE) {
        TLOGE(WmsLogTag::WMS_IMMS, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][onAvoidAreaInsetsChange]msg: Incorrect number of parameters.");
    }
    napi_value callback = argv[0];
    if (!NapiIsCallable(env, callback)) {
        TLOGE(WmsLogTag::WMS_IMMS, "Callback(argv[0]) is not callable");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][onAvoidAreaInsetsChange]msg: Callback is not callable.");
    }
    if (!windowToken_) {
        TLOGE(WmsLogTag::WMS_IMMS, "Window is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][onAvoidAreaInsetsChange]msg: The window is not created or destroyed.");
    }
    sptr<Window> windowToken = windowToken_;
    std::string errMsg;
    WmErrorCode errCode = registerManager_->RegisterListener(windowToken, AVOID_AREA_INSETS_CHANGE_CB,
        CaseType::CASE_WINDOW, env, callback, errMsg);
    if (errCode != WmErrorCode::WM_OK) {
        return NapiThrowError(env, errCode,
            "[window][onAvoidAreaInsetsChange]msg: " + (errMsg.empty() ? "Register listener failed." : errMsg));
    }
    TLOGI(WmsLogTag::WMS_IMMS, "Id=%{public}u", windowToken->GetWindowId());
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnUnregisterAvoidAreaInsetsChange(napi_env env, napi_callback_info info)
{
    size_t argc = TWO_PARAMS_SIZE;
    napi_value argv[TWO_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc > ONE_PARAMS_SIZE) {
        TLOGE(WmsLogTag::WMS_IMMS, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][offAvoidAreaInsetsChange]msg: Incorrect number of parameters.");
    }
    napi_value callback = nullptr;
    if (argc >= ONE_PARAMS_SIZE) {
        napi_valuetype callbackType = GetType(env, argv[0]);
        if (callbackType == napi_null) {
            TLOGE(WmsLogTag::WMS_IMMS, "Callback is null");
            return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
                "[window][offAvoidAreaInsetsChange]msg: Callback is null.");
        }
        if (callbackType != napi_undefined && NapiIsCallable(env, argv[0])) {
            callback = argv[0];
        }
    }
    if (!windowToken_) {
        TLOGE(WmsLogTag::WMS_IMMS, "Window is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][offAvoidAreaInsetsChange]msg: The window is not created or destroyed.");
    }
    sptr<Window> windowToken = windowToken_;
    std::string errMsg;
    WmErrorCode errCode = registerManager_->UnregisterListener(windowToken, AVOID_AREA_INSETS_CHANGE_CB,
        CaseType::CASE_WINDOW, env, callback, errMsg);
    if (errCode != WmErrorCode::WM_OK) {
        return NapiThrowError(env, errCode,
            "[window][offAvoidAreaInsetsChange]msg: " + (errMsg.empty() ? "Unregister listener failed." : errMsg));
    }
    TLOGI(WmsLogTag::WMS_IMMS, "Id=%{public}u", windowToken->GetWindowId());
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnIsShowing(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc > 1) {
        TLOGE(WmsLogTag::WMS_LIFE, "Argc is invalid: %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    wptr<Window> weakToken(windowToken_);
    const char* const where = __func__;
    napi_value lastParam = (argc == 0) ? nullptr : (GetType(env, argv[0]) == napi_function ? argv[0] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken, errCode, where, env, task = napiAsyncTask] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            TLOGNE(WmsLogTag::WMS_LIFE, "window is nullptr");
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR));
            return;
        }
        if (errCode != WMError::WM_OK) {
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode));
            TLOGNE(WmsLogTag::WMS_LIFE, "window is nullptr or get invalid param");
            return;
        }
        bool state = weakWindow->GetWindowState() == WindowState::STATE_SHOWN;
        task->Resolve(env, CreateJsValue(env, state));
        TLOGNI(WmsLogTag::WMS_LIFE, "%{public}s end, window [%{public}u, %{public}s] state=%{public}u",
            where, weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str(), state);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnIsShowing") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_LIFE, "napi send event failed, window state is abnormal");
    }
    return result;
}

napi_value JsWindow::OnIsWindowShowingSync(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_LIFE, "window is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][isWindowShowing]msg: The window is not created or destroyed.");
    }
    bool state = (windowToken_->GetWindowState() == WindowState::STATE_SHOWN);
    TLOGD(WmsLogTag::WMS_LIFE, "Id=%{public}u, state=%{public}u", windowToken_->GetWindowId(), state);
    return CreateJsValue(env, state);
}

OrientationParams JsWindow::ValidateOrientationParams(napi_env env, size_t argc, napi_value* argv, const std::string& funcName)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    Orientation requestedOrientation = Orientation::UNSPECIFIED;
    std::string errMsg = "[window][" + funcName + "]msg: ";
    if (argc < 1) { // 1: params num
        TLOGE(WmsLogTag::WMS_ROTATION, "Argc is invalid: %{public}zu", argc);
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
        errMsg = "Mandatory parameters are left unspecified.";
    } else {
        if (argv[0] == nullptr) {
            errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
            errMsg += "Failed to convert parameter to Orientation.";
            TLOGE(WmsLogTag::WMS_ROTATION, "Failed to convert parameter to Orientation");
        } else {
            uint32_t resultValue = 0;
            if (errCode == WmErrorCode::WM_OK && !ConvertFromJsValue(env, argv[0], resultValue)) {
                TLOGE(WmsLogTag::WMS_ROTATION, "Failed to convert parameter to orientation");
                errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
                errMsg += "Failed to convert parameter to orientation.";
            }
            auto apiOrientation = static_cast<ApiOrientation>(resultValue);
            if (apiOrientation < ApiOrientation::BEGIN ||
                apiOrientation > ApiOrientation::END) {
                TLOGE(WmsLogTag::WMS_ROTATION, "Orientation %{public}u invalid!",
                    static_cast<uint32_t>(apiOrientation));
                errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
                errMsg += "Invalid parameter value range.";
            } else {
                requestedOrientation = JS_TO_NATIVE_ORIENTATION_MAP.at(apiOrientation);
            }
        }
    }
    OrientationParams params;
    params.errCode = errCode;
    params.requestedOrientation = requestedOrientation;
    params.errMsg = errMsg;
    return params;
}

void JsWindow::RemoveOrientationPromiseFromMap(uint32_t promiseId)
{
    std::lock_guard<std::mutex> lock(orientationExecutionResultMapMutex_);
    orientationExecutionResultPromiseMap_.erase(promiseId);
}

napi_value JsWindow::OnSetPreferredOrientation(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    OrientationParams params = ValidateOrientationParams(env, argc, argv, "setPreferredOrientation");
    WmErrorCode errCode = params.errCode;
    Orientation requestedOrientation = params.requestedOrientation;
    if (errCode == WmErrorCode::WM_ERROR_INVALID_PARAM) {
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM, params.errMsg);
    }
    napi_value lastParam = (argc <= 1) ? nullptr :
        ((argv[1] != nullptr && GetType(env, argv[1]) == napi_function) ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [windowToken = wptr<Window>(windowToken_), errCode, requestedOrientation, env,
            task = napiAsyncTask, where = __func__] {
        if (errCode != WmErrorCode::WM_OK) {
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode));
            TLOGNE(WmsLogTag::WMS_ROTATION, "%{public}s: invalid param", where);
            return;
        }
        auto weakWindow = windowToken.promote();
        if (weakWindow == nullptr) {
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setPreferredOrientation]msg: The window is not created or destroyed."));
            return;
        }
        if (requestedOrientation == Orientation::INVALID) {
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
                    "[window][setPreferredOrientation]msg: Invalid parameter value range."));
            return;
        }
        weakWindow->SetRequestedOrientation(requestedOrientation);
        task->Resolve(env, NapiGetUndefined(env));
        TLOGND(WmsLogTag::WMS_ROTATION, "%{public}s end, window [%{public}u, %{public}s] orientation=%{public}u",
            where, weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str(),
            static_cast<uint32_t>(requestedOrientation));
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetPreferredOrientation") != napi_status::napi_ok) {
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setPreferredOrientation]msg: Send event failed."));
    }
    return result;
}

napi_value JsWindow::OnSetPreferredOrientationWithResult(napi_env env, napi_callback_info info)
{
    std::string errMsgPrefix = "[window][setPreferredOrientationWithResult]msg: ";
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    OrientationParams params = ValidateOrientationParams(env, argc, argv, "setPreferredOrientationWithResult");
    WmErrorCode errCode = params.errCode;
    Orientation requestedOrientation = params.requestedOrientation;
    if (errCode != WmErrorCode::WM_OK) {
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM, params.errMsg);
    }
    napi_value lastParam = nullptr;
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    uint32_t promiseId = ++orientationExecutionResultPromiseIdGenerator_;
    {
        std::lock_guard<std::mutex> lock(orientationExecutionResultMapMutex_);
        orientationExecutionResultPromiseMap_[promiseId] = napiAsyncTask;
    }
    auto asyncTask = [windowToken = wptr<Window>(windowToken_), errCode, errMsgPrefix, requestedOrientation, env,
            promiseId, task = napiAsyncTask, where = __func__] {
        auto weakWindow = windowToken.promote();
        if (weakWindow == nullptr) {
            task->Reject(env, JsErrUtils::CreateJsError(
                env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY, errMsgPrefix + "The window is not created or destroyed."));
            RemoveOrientationPromiseFromMap(promiseId);
            return;
        }
        if (requestedOrientation == Orientation::INVALID) {
            task->Reject(env, JsErrUtils::CreateJsError(
                env, WmErrorCode::WM_ERROR_INVALID_PARAM, errMsgPrefix + "Invalid parameter value range."));
            RemoveOrientationPromiseFromMap(promiseId);
            return;
        }
        WMError ret = weakWindow->SetPreferredOrientationWithResult(requestedOrientation, promiseId);
        TLOGND(WmsLogTag::WMS_ROTATION, "%{public}s end, window [%{public}u, %{public}s] orientation=%{public}u"
            " primiseId=%{public}d result=%{public}d", where, weakWindow->GetWindowId(),
            weakWindow->GetWindowName().c_str(), static_cast<uint32_t>(requestedOrientation), promiseId, ret);
        WmErrorCode errCode = WM_JS_TO_ERROR_CODE_MAP.at(ret);
        if (errCode != WmErrorCode::WM_OK) {
            task->Reject(env, JsErrUtils::CreateJsError( env, errCode));
            RemoveOrientationPromiseFromMap(promiseId);
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetPreferredOrientationWithResult") != napi_status::napi_ok) {
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            errMsgPrefix + "Send event failed."));
        RemoveOrientationPromiseFromMap(promiseId);
    }
    return result;
}

void JsWindow::NotifyOrientationExecutionResult(uint32_t promiseId, OrientationExecutionResult executionResult)
{
    std::shared_ptr<NapiAsyncTask> napiAsyncTask;
    {
        std::lock_guard<std::mutex> lock(orientationExecutionResultMapMutex_);
        auto it = orientationExecutionResultPromiseMap_.find(promiseId);
        if (it == orientationExecutionResultPromiseMap_.end()) {
            TLOGE(WmsLogTag::WMS_ROTATION, "promise not found for id: %{public}u", promiseId);
            return;
        }
        napiAsyncTask = it->second;
        orientationExecutionResultPromiseMap_.erase(it);
    }
    const char* const where = __func__;
    auto asyncTask = [task = napiAsyncTask, env = env_, executionResult, where] {
        TLOGND(WmsLogTag::WMS_ROTATION, "%{public}s result=%{public}u", where, executionResult);
        if (env == nullptr) {
            TLOGNE(WmsLogTag::WMS_ROTATION, "%{public}s env is null", where);
            return;
        }
        napi_value objValue = nullptr;
        napi_create_object(env, &objValue);
        if (objValue == nullptr) {
            TLOGNE(WmsLogTag::WMS_ROTATION, "%{public}s Failed to get object", where);
            return;
        }
        napi_set_named_property(env, objValue, "executionResult",
            CreateJsValue(env, static_cast<uint32_t>(executionResult)));
        task->Resolve(env, objValue);
    };
    if (napi_send_event(env_, asyncTask, napi_eprio_high, "NotifyOrientationExecutionResult") != napi_status::napi_ok) {
        napiAsyncTask->Reject(env_, JsErrUtils::CreateJsError(env_, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][NotifyOrientationExecutionResult]msg: Send event failed."));
    }
}

napi_value JsWindow::OnGetPreferredOrientation(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc >= 1) {
        TLOGE(WmsLogTag::WMS_ROTATION, "Argc is invalid: %{public}zu, expect zero params", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getPreferredOrientation]msg: Unexpected parameters.");
    }
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_ROTATION, "window is nullptr");
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getPreferredOrientation]msg: The window is not created or destroyed."));
        return NapiGetUndefined(env);
    }
    Orientation requestedOrientation = windowToken_->GetRequestedOrientation();
    ApiOrientation apiOrientation = ApiOrientation::UNSPECIFIED;
    if (requestedOrientation >= Orientation::BEGIN &&
        requestedOrientation <= Orientation::END) {
        apiOrientation = NATIVE_TO_JS_ORIENTATION_MAP.at(requestedOrientation);
    } else {
        TLOGE(WmsLogTag::WMS_ROTATION, "Orientation %{public}u invalid!", static_cast<uint32_t>(requestedOrientation));
    }
    TLOGD(WmsLogTag::WMS_ROTATION, "end, window [%{public}u, %{public}s] orientation=%{public}u",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(), static_cast<uint32_t>(apiOrientation));
    return CreateJsValue(env, static_cast<uint32_t>(apiOrientation));
}

napi_value JsWindow::OnConvertOrientationAndRotation(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != THREE_PARAMS_SIZE) {
        TLOGE(WmsLogTag::WMS_ROTATION, "Argc is invalid: %{public}zu, expect three params", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][convertOrientationAndRotation]msg: invalid argc");
    }
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_ROTATION, "The window is not created or destroyed.");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][convertOrientationAndRotation]msg: The window is not created or destroyed.");
    }
    int32_t from = 0;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], from)) {
        TLOGE(WmsLogTag::WMS_ROTATION, "Failed to convert parameter to RotationInfoType of from");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][convertOrientationAndRotation]msg: Failed to convert parameter to RotationInfoType of from");
    }
    RotationInfoType fromRotationInfoType = static_cast<RotationInfoType>(from);
    if (fromRotationInfoType < RotationInfoType::WINDOW_ORIENTATION ||
        fromRotationInfoType > RotationInfoType::DISPLAY_ROTATION) {
        TLOGE(WmsLogTag::WMS_ROTATION, "Invalid from RotationInfoType : %{public}d", from);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][convertOrientationAndRotation]msg: Invalid from RotationInfoType");
    }
    int32_t to = 0;
    if (!ConvertFromJsValue(env, argv[INDEX_ONE], to)) {
        TLOGE(WmsLogTag::WMS_ROTATION, "Failed to convert parameter to RotationInfoType of to");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][convertOrientationAndRotation]msg: Failed to convert parameter to RotationInfoType of to");
    }
    RotationInfoType toRotationInfoType = static_cast<RotationInfoType>(to);
    if (toRotationInfoType < RotationInfoType::WINDOW_ORIENTATION ||
        toRotationInfoType > RotationInfoType::DISPLAY_ROTATION) {
        TLOGE(WmsLogTag::WMS_ROTATION, "Invalid to RotationInfoType : %{public}d", to);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][convertOrientationAndRotation]msg: Invalid to RotationInfoType");
    }
    int32_t value = 0;
    if (!ConvertFromJsValue(env, argv[INDEX_TWO], value)) {
        TLOGE(WmsLogTag::WMS_ROTATION, "Failed to convert parameter to RotationInfoValue");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][convertOrientationAndRotation]msg: Failed to convert parameter to RotationInfoValue");
    }
    int32_t convertedValue = 0;
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(
        windowToken_->ConvertOrientationAndRotation(fromRotationInfoType, toRotationInfoType, value, convertedValue));
    if (ret != WmErrorCode::WM_OK) {
        return NapiThrowError(env, ret,
            "[window][convertOrientationAndRotation]msg: Failed to convert Orientation and Rotation");
    }
    TLOGD(WmsLogTag::WMS_ROTATION, "end, convertRotationValue : %{public}d", convertedValue);
    return CreateJsValue(env, convertedValue);
}

napi_value JsWindow::OnIsSupportWideGamut(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc > 1) {
        WLOGFE("Argc is invalid: %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    const char* const where = __func__;
    napi_value lastParam = (argc == 0) ? nullptr :
        (GetType(env, argv[0]) == napi_function ? argv[0] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), errCode, where, env, task = napiAsyncTask] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            WLOGFE("window is nullptr");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isSupportWideGamut",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR));
            return;
        }
        if (errCode != WMError::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isSupportWideGamut",
                WM_JS_TO_ERROR_CODE_MAP.at(errCode));
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode));
            WLOGFE("window is nullptr or get invalid param");
            return;
        }
        bool flag = weakWindow->IsSupportWideGamut();
        task->Resolve(env, CreateJsValue(env, flag));
        WLOGI("%{public}s end, window [%{public}u, %{public}s] ret=%{public}u",
            where, weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str(), flag);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnIsSupportWideGamut") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isSupportWideGamut", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY, "failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnIsWindowSupportWideGamut(napi_env env, napi_callback_info info)
{
    const char* const where = __func__;

    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_value lastParam = (argc == 0) ? nullptr :
        ((argv[0] != nullptr && GetType(env, argv[0]) == napi_function) ? argv[0] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), where, env, task = napiAsyncTask] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            WLOGFE("window is nullptr or get invalid param");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isWindowSupportWideGamut",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env,
                JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    "[window][isWindowSupportWideGamut]msg: The window is not created or destroyed"));
            return;
        }
        bool flag = weakWindow->IsSupportWideGamut();
        task->Resolve(env, CreateJsValue(env, flag));
        WLOGI("%{public}s end, window [%{public}u, %{public}s] ret=%{public}u",
            where, weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str(), flag);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnIsWindowSupportWideGamut") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isWindowSupportWideGamut",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][isWindowSupportWideGamut]msg: Internal task error"));
    }
    return result;
}

napi_value JsWindow::OnSetBackgroundColor(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argc > 2) { // 2: maximum params num
        WLOGFE("Argc is invalid: %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    std::string color;
    if (errCode == WMError::WM_OK && !ConvertFromJsValue(env, argv[0], color)) {
        WLOGFE("Failed to convert parameter to background color");
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }

    const char* const where = __func__;
    napi_value lastParam = (argc <= 1) ? nullptr :
        (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), color, errCode, where, env, task = napiAsyncTask] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            WLOGFE("window is nullptr");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setBackgroundColor",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR,
                "[window][setBackgroundColor]msg: The window is not created or destroyed"));
            return;
        }
        if (errCode != WMError::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setBackgroundColor",
                WM_JS_TO_ERROR_CODE_MAP.at(errCode));
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode,
                "[window][setBackgroundColor]msg: Failed to convert parameter to color"));
            return;
        }
        WMError ret = weakWindow->SetBackgroundColor(color);
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setBackgroundColor",
                WM_JS_TO_ERROR_CODE_MAP.at(ret));
            std::string reason = (ret == WMError::WM_ERROR_INVALID_OPERATION)
                ? "The operation is not allowed before the window content is loaded"
                : "Failed to set the background color";
            task->Reject(env, JsErrUtils::CreateJsError(env, ret,
                "[window][setBackgroundColor]msg: " + reason + ", window name='" +
                weakWindow->GetWindowName() + "'."));
        }
        WLOGD("%{public}s window [%{public}u, %{public}s] end",
            where, weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str());
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetBackgroundColor") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setBackgroundColor", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setBackgroundColor]msg: Internal system error, unable to process the request, window name='" +
                windowName_ + "'."));
    }
    return result;
}

napi_value JsWindow::OnSetWindowBackgroundColorSync(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) { // 1: params num
        WLOGFE("Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowBackgroundColor", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowBackgroundColor]msg: Mandatory parameters are left unspecified");
    }
    std::string color;
    if (errCode == WmErrorCode::WM_OK && !GetWindowBackgroundColorFromJs(env, argv[0], color)) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "parse js color failed");
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    }
    if (errCode == WmErrorCode::WM_ERROR_INVALID_PARAM) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowBackgroundColor", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowBackgroundColor]msg: Incorrect parameter types");
    }

    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "window is null");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowBackgroundColor",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setWindowBackgroundColor]msg: The window is not created or destroyed");
    }
    auto retErr = windowToken_->SetBackgroundColor(color);
    TLOGI(WmsLogTag::WMS_ATTRIBUTE, "win=%{public}u, color=%{public}s, retErr=%{public}d",
        windowToken_->GetWindowId(), color.c_str(), static_cast<int32_t>(retErr));
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(retErr);
    if (ret == WmErrorCode::WM_OK) {
        return NapiGetUndefined(env);
    } else {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowBackgroundColor", ret);
        return NapiThrowError(env, ret, "[window][setWindowBackgroundColor]");
    }
}

napi_value JsWindow::OnSetBrightness(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argc > 2) { // 2: maximum params num
        WLOGFE("Argc is invalid: %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    double brightness = UNDEFINED_BRIGHTNESS;
    if (errCode == WMError::WM_OK) {
        napi_value nativeVal = argv[0];
        if (nativeVal == nullptr) {
            WLOGFE("Failed to convert parameter to brightness");
            errCode = WMError::WM_ERROR_INVALID_PARAM;
        } else {
            CHECK_NAPI_RETCODE(errCode, WMError::WM_ERROR_INVALID_PARAM,
                napi_get_value_double(env, nativeVal, &brightness));
        }
    }

    napi_value lastParam = (argc <= 1) ? nullptr :
        (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), brightness, errCode, env, task = napiAsyncTask] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            WLOGFE("window is nullptr");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setBrightness",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR,
                "[window][setBrightness]msg: The window is not created or destroyed"));
            return;
        }
        if (errCode != WMError::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setBrightness",
                WM_JS_TO_ERROR_CODE_MAP.at(errCode));
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode,
                "[window][setBrightness]msg: Failed to convert parameter to brightness"));
            return;
        }
        WMError ret = weakWindow->SetBrightness(brightness);
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setBrightness",
                WM_JS_TO_ERROR_CODE_MAP.at(ret));
            task->Reject(env, JsErrUtils::CreateJsError(env, ret,
                "[window][setBrightness]msg: Failed to set the window brightness, window name='" +
                weakWindow->GetWindowName() + "'."));
        }
        TLOGNI(WmsLogTag::WMS_ATTRIBUTE, "set brightness end: win=%{public}u, brightness=%{public}f, ret: %{public}d",
            weakWindow->GetWindowId(), brightness, ret);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetBrightness") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setBrightness", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setBrightness]msg: Internal system error, unable to process the request, window name='" +
                windowName_ + "'."));
    }
    return result;
}

napi_value JsWindow::OnSetWindowBrightness(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) { // 1: params num
        TLOGE(WmsLogTag::WMS_IMMS, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowBrightness", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowBrightness]msg: Parameter error: the brightness parameter is required");
    }
    double brightness = UNDEFINED_BRIGHTNESS;
    napi_value nativeVal = argv[0];
    if (nativeVal == nullptr) {
        TLOGE(WmsLogTag::WMS_IMMS, "Failed to convert parameter to brightness");
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    } else {
        CHECK_NAPI_RETCODE(errCode, WmErrorCode::WM_ERROR_INVALID_PARAM,
            napi_get_value_double(env, nativeVal, &brightness));
    }
    if (errCode == WmErrorCode::WM_ERROR_INVALID_PARAM) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowBrightness", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowBrightness]msg: Failed to convert parameter to brightness");
    }
    napi_value lastParam = (argc <= 1) ? nullptr :
        ((argv[1] != nullptr && GetType(env, argv[1]) == napi_function) ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), brightness, env, task = napiAsyncTask, where = __func__] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowBrightness",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setWindowBrightness]msg: The window is not created or destroyed"));
            return;
        }
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(weakWindow->SetBrightness(brightness));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowBrightness", ret);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret,
                "[window][setWindowBrightness]msg: Failed to set the window brightness, window name='" +
                weakWindow->GetWindowName() + "'."));
        }
        TLOGNI(WmsLogTag::WMS_ATTRIBUTE, "%{public}s end. WinId=%{public}u, brightness=%{public}f, result: %{public}d",
            where, weakWindow->GetWindowId(), brightness, ret);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetWindowBrightness") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowBrightness", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setWindowBrightness]msg: Internal system error, unable to process the "
                "request, window name='" + windowName_ + "'."));
    }
    return result;
}

napi_value JsWindow::OnSetDimBehind(napi_env env, napi_callback_info info)
{
    HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDimBehind",
        WM_JS_TO_ERROR_CODE_MAP.at(WMError::WM_ERROR_DEVICE_NOT_SUPPORT));
    NapiAsyncTask::CompleteCallback complete =
        [](napi_env env, NapiAsyncTask& task, int32_t status) {
            task.Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_DEVICE_NOT_SUPPORT));
        };
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_value lastParam = (argc <= 1) ? nullptr : (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnSetDimBehind",
        env, CreateAsyncTaskWithLastParam(env, lastParam, nullptr, std::move(complete), &result));
    return result;
}

napi_value JsWindow::OnSetFocusable(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argc > 2) { // 2: maximum params num
        TLOGE(WmsLogTag::WMS_FOCUS, "Argc is invalid: %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    bool focusable = true;
    if (!ConvertFromJsValue(env, argv[0], focusable)) {
        TLOGE(WmsLogTag::WMS_FOCUS, "Failed to convert parameter to focusable");
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }

    napi_value lastParam = (argc <= 1) ? nullptr : (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask =
        [weakToken = wptr<Window>(windowToken_), focusable, errCode, env, task = napiAsyncTask, where = __func__] {
            auto window = weakToken.promote();
            if (window == nullptr) {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setFocusable", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
                TLOGNE(WmsLogTag::WMS_FOCUS, "%{public}s: window is nullptr", where);
                task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR));
                return;
            }
            if (errCode != WMError::WM_OK) {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setFocusable", WmErrorCode::WM_ERROR_INVALID_PARAM);
                task->Reject(env, JsErrUtils::CreateJsError(env, errCode, "Invalidate params."));
                return;
            }
            WMError ret = window->SetFocusable(focusable);
            if (ret == WMError::WM_OK) {
                task->Resolve(env, NapiGetUndefined(env));
            } else {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setFocusable", WM_JS_TO_ERROR_CODE_MAP.at(ret));
                task->Reject(env, JsErrUtils::CreateJsError(env, ret, "Window set focusable failed"));
            }
            TLOGNI(WmsLogTag::WMS_FOCUS, "%{public}s: Window [%{public}u, %{public}s] set focusable end",
                where, window->GetWindowId(), window->GetWindowName().c_str());
        };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetFocusable") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setFocusable", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        TLOGE(WmsLogTag::WMS_FOCUS, "window state is abnormal!");
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setFocusable]msg: Failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnSetWindowFocusable(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) { // 1: maximum params num
        TLOGE(WmsLogTag::WMS_FOCUS, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowFocusable", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowFocusable]msg: Argc is invalid");
    }
    bool focusable = true;
    if (!ConvertFromJsValue(env, argv[0], focusable)) {
        TLOGE(WmsLogTag::WMS_FOCUS, "Failed to convert parameter to focusable");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowFocusable", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowFocusable]msg: Failed to convert parameter to focusable");
    }

    napi_value lastParam = (argc <= 1) ? nullptr :
        ((argv[1] != nullptr && GetType(env, argv[1]) == napi_function) ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask =
        [weakToken = wptr<Window>(windowToken_), focusable, env, task = napiAsyncTask, where = __func__] {
            auto window = weakToken.promote();
            if (window == nullptr) {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowFocusable",
                    WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
                task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::SET_WINDOW_FOCUSABLE,
                        WMError::WM_ERROR_NULLPTR)));
                return;
            }
            WMError wmError = window->SetFocusable(focusable);
            if (wmError == WMError::WM_OK) {
                task->Resolve(env, NapiGetUndefined(env));
            } else {
                WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(wmError);
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowFocusable", ret);
                std::string errMsg = WindowFocusErrorMsgHelper::GetErrorMsg(
                    WindowFocusApiType::SET_WINDOW_FOCUSABLE, wmError);
                task->Reject(env, JsErrUtils::CreateJsError(env, ret, errMsg));
            }
            TLOGNI(WmsLogTag::WMS_FOCUS, "%{public}s: Window [%{public}u, %{public}s] set focusable end",
                where, window->GetWindowId(), window->GetWindowName().c_str());
        };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetWindowFocusable") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowFocusable",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setWindowFocusable]msg: Failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnSetTopmost(napi_env env, napi_callback_info info)
{
    if (!Permission::IsSystemCalling()) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "SetTopmost permission denied!");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTopmost", WmErrorCode::WM_ERROR_NOT_SYSTEM_APP);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP);
    }
    if (windowToken_ == nullptr) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTopmost", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
    }
    if (!WindowHelper::IsMainWindow(windowToken_->GetType())) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "SetTopmost is not allowed since window is not main window");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTopmost", WmErrorCode::WM_ERROR_INVALID_CALLING);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING);
    }

    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != 1 || argv[0] == nullptr) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "Argc is invalid: %{public}zu. Failed to convert parameter to topmost", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTopmost", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    bool topmost = false;
    napi_get_value_bool(env, argv[0], &topmost);

    wptr<Window> weakToken(windowToken_);
    std::shared_ptr<WmErrorCode> errCodePtr = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    NapiAsyncTask::ExecuteCallback execute = [weakToken, topmost, errCodePtr] {
        if (errCodePtr == nullptr) {
            return;
        }
        auto window = weakToken.promote();
        if (window == nullptr) {
            *errCodePtr = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            return;
        }
        *errCodePtr = WM_JS_TO_ERROR_CODE_MAP.at(window->SetTopmost(topmost));
        TLOGI(WmsLogTag::WMS_HIERARCHY, "Window [%{public}u, %{public}s] set topmost end",
            window->GetWindowId(), window->GetWindowName().c_str());
    };
    NapiAsyncTask::CompleteCallback complete =
        [weakToken, errCodePtr](napi_env env, NapiAsyncTask& task, int32_t status) {
            if (errCodePtr == nullptr) {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTopmost", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
                task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    "[window][setTopmost]msg: The window is not created or destroyed."));
                return;
            }
            if (*errCodePtr == WmErrorCode::WM_OK) {
                task.Resolve(env, NapiGetUndefined(env));
            } else {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTopmost", *errCodePtr);
                task.Reject(env, JsErrUtils::CreateJsError(env, *errCodePtr,
                    "[window][setTopmost]msg: Window set topmost failed"));
            }
        };
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnSetTopmost",
        env, CreateAsyncTaskWithLastParam(env, nullptr, std::move(execute), std::move(complete), &result));
    return result;
}

napi_value JsWindow::OnSetWindowTopmost(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "windowToken is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTopmost", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::SET_WINDOW_TOPMOST,
                WMError::WM_ERROR_INVALID_WINDOW));
    }
    if (windowToken_->IsPadAndNotFreeMultiWindowCompatibleMode()) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "This is PcAppInPad, not support");
        return NapiGetUndefined(env);
    }
    if (!windowToken_->IsPcOrPadFreeMultiWindowMode()) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "device not support");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTopmost", WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT,
            "[window][setWindowTopmost]msg: Device not support.");
    }
    if (!WindowHelper::IsMainWindow(windowToken_->GetType())) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "not allowed since window is not main window");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTopmost", WmErrorCode::WM_ERROR_INVALID_CALLING);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::SET_WINDOW_TOPMOST,
                WMError::WM_ERROR_INVALID_CALLING));
    }
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    bool isMainWindowTopmost = false;
    if (argc != 1 || !ConvertFromJsValue(env, argv[INDEX_ZERO], isMainWindowTopmost)) {
        TLOGE(WmsLogTag::WMS_HIERARCHY,
            "Argc is invalid: %{public}zu. Failed to convert parameter to topmost", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTopmost", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowTopmost]msg: Argc is invalid");
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    const char* const where = __func__;
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), isMainWindowTopmost, env,
        task = napiAsyncTask, where] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_HIERARCHY, "%{public}s window is nullptr", where);
            WmErrorCode wmErrorCode = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTopmost", wmErrorCode);
            task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode, 
                WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::SET_WINDOW_TOPMOST,
                    WMError::WM_ERROR_INVALID_WINDOW)));
            return;
        }
        WMError wmError = window->SetMainWindowTopmost(isMainWindowTopmost);
        if (wmError != WMError::WM_OK) {
            WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(wmError);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTopmost", ret);
            std::string errMsg = WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::SET_WINDOW_TOPMOST, wmError);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, errMsg));
            return;
        }
        task->Resolve(env, NapiGetUndefined(env));
        TLOGNI(WmsLogTag::WMS_HIERARCHY,
            "%{public}s id: %{public}u, name: %{public}s, isMainWindowTopmost: %{public}d",
            where, window->GetWindowId(), window->GetWindowName().c_str(), isMainWindowTopmost);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetWindowTopmost") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTopmost", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY), "send event failed"));
    }
    return result;
}

/** @note @window.hierarchy */
napi_value JsWindow::OnSetSubWindowZLevel(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSubWindowZLevel",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::SET_SUB_WINDOW_Z_LEVEL,
                    WMError::WM_ERROR_INVALID_WINDOW));
    }
    if (!WindowHelper::IsSubWindow(windowToken_->GetType())) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "not allowed since window is not sub window");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSubWindowZLevel", WmErrorCode::WM_ERROR_INVALID_CALLING);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::SET_SUB_WINDOW_Z_LEVEL,
                    WMError::WM_ERROR_INVALID_CALLING));
    }
    WmErrorCode errCode = WmErrorCode::WM_OK;
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != 1 || argv[0] == nullptr) { // 1: params num
        TLOGE(WmsLogTag::WMS_HIERARCHY, "argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSubWindowZLevel", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setSubWindowZLevel]msg: Argc is invalid");
    }
    int32_t zLevel = 0;
    if (errCode == WmErrorCode::WM_OK && !ConvertFromJsValue(env, argv[0], zLevel)) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "failed to convert paramter to zLevel");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSubWindowZLevel", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setSubWindowZLevel]msg: Failed to convert paramter to zLevel");
    }
    napi_value lastParam = nullptr;
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [windowToken = wptr<Window>(windowToken_), zLevel, env,
        task = napiAsyncTask, where = __func__] {
        auto window = windowToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_HIERARCHY, "%{public}s window is nullptr", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSubWindowZLevel",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::SET_SUB_WINDOW_Z_LEVEL,
                    WMError::WM_ERROR_NULLPTR)));
            return;
        }
        WMError wmError = window->SetSubWindowZLevel(zLevel);
        if (wmError == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(wmError);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSubWindowZLevel", ret);
            std::string errMsg = WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::SET_SUB_WINDOW_Z_LEVEL, wmError);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, errMsg));
        }
        TLOGNI(WmsLogTag::WMS_HIERARCHY, "window [%{public}u, %{public}s], zLevel = %{public}d, ret = %{public}d",
            window->GetWindowId(), window->GetWindowName().c_str(), zLevel, wmError);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetSubWindowZLevel") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSubWindowZLevel", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setSubWindowZLevel]msg: Failed to send event"));
    }
    return result;
}

/** @note @window.hierarchy */
napi_value JsWindow::OnGetSubWindowZLevel(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc > 1) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getSubWindowZLevel", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "window is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getSubWindowZLevel", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::GET_SUB_WINDOW_Z_LEVEL,
                WMError::WM_ERROR_NULLPTR));
    }
    int32_t zLevel = 0;
    WMError wmError = windowToken_->GetSubWindowZLevel(zLevel);
    if (wmError != WMError::WM_OK) {
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(wmError);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getSubWindowZLevel", ret);
        std::string errMsg = WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::GET_SUB_WINDOW_Z_LEVEL, wmError);
        return NapiThrowError(env, ret, errMsg);
    }
    return CreateJsValue(env, zLevel);
}

napi_value JsWindow::OnSetWindowDelayRaiseOnDrag(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_FOCUS, "windowToken is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowDelayRaiseOnDrag",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::SET_WINDOW_DELAY_RAISE_ENABLED,
                WMError::WM_ERROR_INVALID_WINDOW));
    }
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != 1 || argv[0] == nullptr) {
        TLOGE(WmsLogTag::WMS_FOCUS,
            "Argc is invalid: %{public}zu. Failed to convert parameter to delay raise", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowDelayRaiseOnDrag",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowDelayRaiseOnDrag]msg: Argc is invalid");
    }
    bool isDelayRaise = false;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], isDelayRaise)) {
        TLOGE(WmsLogTag::WMS_FOCUS, "Failed to convert parameter from jsValue");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowDelayRaiseOnDrag",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowDelayRaiseOnDrag]msg: Failed to convert parameter from jsValue");
    }
    WMError result = windowToken_->SetWindowDelayRaiseEnabled(isDelayRaise);
    if (result != WMError::WM_OK) {
        TLOGE(WmsLogTag::WMS_FOCUS, "failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowDelayRaiseOnDrag", WM_JS_TO_ERROR_CODE_MAP.at(result));
        return NapiThrowError(env, WM_JS_TO_ERROR_CODE_MAP.at(result),
            WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::SET_WINDOW_DELAY_RAISE_ENABLED, result));
    }
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnSetKeepScreenOn(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argc > 2) { // 2: maximum params num
        WLOGFE("Argc is invalid: %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    bool keepScreenOn = true;
    if (errCode == WMError::WM_OK) {
        napi_value nativeVal = argv[0];
        if (nativeVal == nullptr) {
            WLOGFE("Failed to convert parameter to keepScreenOn");
            errCode = WMError::WM_ERROR_INVALID_PARAM;
        } else {
            CHECK_NAPI_RETCODE(errCode, WMError::WM_ERROR_INVALID_PARAM,
                napi_get_value_bool(env, nativeVal, &keepScreenOn));
        }
    }

    napi_value lastParam = (argc <= 1) ? nullptr :
        (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), keepScreenOn, errCode,
                      env, task = napiAsyncTask] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            WLOGFE("window is nullptr");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setKeepScreenOn",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR,
                "[window][setKeepScreenOn]msg: The window is not created or destroyed"));
            return;
        }
        if (errCode != WMError::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setKeepScreenOn",
                WM_JS_TO_ERROR_CODE_MAP.at(errCode));
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode,
                "[window][setKeepScreenOn]msg: Failed to convert parameter to isKeepScreenOn"));
            return;
        }
        WMError ret = weakWindow->SetKeepScreenOn(keepScreenOn);
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setKeepScreenOn",
                WM_JS_TO_ERROR_CODE_MAP.at(ret));
            task->Reject(env, JsErrUtils::CreateJsError(env, ret,
                "[window][setKeepScreenOn]msg: Failed to set keep screen on, window name='" +
                weakWindow->GetWindowName() + "'."));
        }
        WLOGI("Window [%{public}u, %{public}s] set keep screen on end",
            weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str());
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetKeepScreenOn") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setKeepScreenOn",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setKeepScreenOn]msg: Internal system error, unable to process the request, window name='" +
                windowName_ + "'."));
    }
    return result;
}

napi_value JsWindow::OnSetWindowKeepScreenOn(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) { // 1: params num
        WLOGFE("Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowKeepScreenOn", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowKeepScreenOn]msg: Parameter error: the isKeepScreenOn parameter is required");
    }
    bool keepScreenOn = true;
    napi_value nativeVal = argv[0];
    if (nativeVal == nullptr) {
        WLOGFE("Failed to convert parameter to keepScreenOn");
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    } else {
        CHECK_NAPI_RETCODE(errCode, WmErrorCode::WM_ERROR_INVALID_PARAM,
            napi_get_value_bool(env, nativeVal, &keepScreenOn));
    }
    if (errCode == WmErrorCode::WM_ERROR_INVALID_PARAM) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowKeepScreenOn", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowKeepScreenOn]msg: Failed to convert parameter to isKeepScreenOn");
    }
    wptr<Window> weakToken(windowToken_);
    std::shared_ptr<WmErrorCode> errCodePtr = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    NapiAsyncTask::ExecuteCallback execute = [weakToken, keepScreenOn, errCodePtr, where = __func__] {
        if (errCodePtr == nullptr) {
            return;
        }
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            *errCodePtr = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            return;
        }
        *errCodePtr = WM_JS_TO_ERROR_CODE_MAP.at(weakWindow->SetKeepScreenOn(keepScreenOn));
        TLOGNI(WmsLogTag::WMS_ATTRIBUTE, "%{public}s end. Wid: %{public}u, isKeepScreenOn: %{public}d",
            where, weakWindow->GetWindowId(), keepScreenOn);
    };
    NapiAsyncTask::CompleteCallback complete =
        [weakToken, keepScreenOn, errCodePtr, windowName = windowName_](napi_env env, NapiAsyncTask& task,
            int32_t status) {
            if (errCodePtr == nullptr) {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowKeepScreenOn",
                    WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
                task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    "[window][setWindowKeepScreenOn]msg: The window is not created or destroyed"));
                return;
            }
            if (*errCodePtr == WmErrorCode::WM_OK) {
                task.Resolve(env, NapiGetUndefined(env));
            } else {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowKeepScreenOn", *errCodePtr);
                task.Reject(env, JsErrUtils::CreateJsError(env, *errCodePtr,
                    "[window][setWindowKeepScreenOn]msg: Failed to set keep screen on, window name='" +
                    windowName + "'."));
            }
        };

    napi_value lastParam = (argc <= 1) ? nullptr :
        ((argv[1] != nullptr && GetType(env, argv[1]) == napi_function) ? argv[1] : nullptr);
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnSetWindowKeepScreenOn",
        env, CreateAsyncTaskWithLastParam(env, lastParam, std::move(execute), std::move(complete), &result));
    return result;
}

napi_value JsWindow::OnSetWakeUpScreen(napi_env env, napi_callback_info info)
{
    if (!Permission::IsSystemCalling() && !Permission::IsStartByHdcd()) {
        WLOGFE("set wake up screen permission denied!");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWakeUpScreen", WmErrorCode::WM_ERROR_NOT_SYSTEM_APP);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP,
            "[window][setWakeUpScreen]msg: permission denied");
    }
    if (windowToken_ == nullptr) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWakeUpScreen", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setWakeUpScreen]msg: invalid window");
    }
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) {
        WLOGFE("Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWakeUpScreen", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    bool wakeUp = false;
    napi_value nativeVal = argv[0];
    if (nativeVal == nullptr) {
        WLOGFE("Failed to convert parameter to keepScreenOn");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWakeUpScreen", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    } else {
        napi_get_value_bool(env, nativeVal, &wakeUp);
    }
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SetTurnScreenOn(wakeUp));
    if (ret != WmErrorCode::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWakeUpScreen", ret);
        return NapiThrowError(env, ret, "[window][setWakeUpScreen]msg: turn screen on failed");
    }
    WLOGI("Window [%{public}u, %{public}s] set wake up screen %{public}d end",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(), wakeUp);
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnSetOutsideTouchable(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_value lastParam = (argc <= 1) ? nullptr :
        (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [env, task = napiAsyncTask] {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setOutsideTouchable",
            WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT);
        task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_DEVICE_NOT_SUPPORT));
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetOutsideTouchable") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_EVENT, "napi_send_event failed");
    }
    return result;
}

napi_value JsWindow::OnSetPrivacyMode(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argc > 2) { // 2: maximum params num
        WLOGFE("Argc is invalid: %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    bool isPrivacyMode = false;
    if (errCode == WMError::WM_OK) {
        napi_value nativeVal = argv[0];
        if (nativeVal == nullptr) {
            WLOGFE("Failed to convert parameter to isPrivacyMode");
            errCode = WMError::WM_ERROR_INVALID_PARAM;
        } else {
            CHECK_NAPI_RETCODE(errCode, WMError::WM_ERROR_INVALID_PARAM,
                napi_get_value_bool(env, nativeVal, &isPrivacyMode));
        }
    }

    napi_value lastParam = (argc <= 1) ? nullptr :
        (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), isPrivacyMode, errCode, env, task = napiAsyncTask] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            WLOGFE("window is nullptr");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setPrivacyMode",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR,
                "[window][setPrivacyMode]msg: The window is not created or destroyed"));
            return;
        }
        if (errCode != WMError::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setPrivacyMode",
                WM_JS_TO_ERROR_CODE_MAP.at(errCode));
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode,
                "[window][setPrivacyMode]msg: Failed to convert parameter to isPrivacyMode"));
            return;
        }
        weakWindow->SetPrivacyMode(isPrivacyMode);
        task->Resolve(env, NapiGetUndefined(env));
        WLOGI("Window [%{public}u, %{public}s] set privacy mode end, mode=%{public}u",
            weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str(), isPrivacyMode);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetPrivacyMode") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setPrivacyMode", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setPrivacyMode]msg: Internal system error, unable to process the request, window name='" +
                windowName_ + "'."));
    }
    return result;
}

napi_value JsWindow::OnSetWindowPrivacyMode(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) { // 1: params num
        WLOGFE("Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowPrivacyMode", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowPrivacyMode]msg: Parameter error: the isPrivacyMode parameter is required");
    }
    bool isPrivacyMode = false;
    napi_value nativeVal = argv[0];
    if (nativeVal == nullptr) {
        WLOGFE("Failed to convert parameter to isPrivacyMode");
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    } else {
        CHECK_NAPI_RETCODE(errCode, WmErrorCode::WM_ERROR_INVALID_PARAM,
            napi_get_value_bool(env, nativeVal, &isPrivacyMode));
    }
    if (errCode == WmErrorCode::WM_ERROR_INVALID_PARAM) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowPrivacyMode", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowPrivacyMode]msg: Failed to convert parameter to isPrivacyMode");
    }
    const char* const where = __func__;
    napi_value lastParam = (argc <= 1) ? nullptr :
        ((argv[1] != nullptr && GetType(env, argv[1]) == napi_function) ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), isPrivacyMode, where, env, task = napiAsyncTask] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowPrivacyMode",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env,
                JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    "[window][setWindowPrivacyMode]msg: The window is not created or destroyed"));
            return;
        }
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(weakWindow->SetPrivacyMode(isPrivacyMode));
        if (ret == WmErrorCode::WM_ERROR_NO_PERMISSION) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowPrivacyMode", ret);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret,
                "[window][setWindowPrivacyMode]msg: Need ohos.permission.PRIVACY_WINDOW permission, window name='" +
                weakWindow->GetWindowName() + "'."));
            WLOGI("%{public}s failed, window [%{public}u, %{public}s] mode=%{public}u",
                where, weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str(), isPrivacyMode);
            return;
        }
        task->Resolve(env, NapiGetUndefined(env));
        WLOGI("%{public}s succeed, window [%{public}u, %{public}s] mode=%{public}u",
            where, weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str(), isPrivacyMode);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetWindowPrivacyMode") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowPrivacyMode", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setWindowPrivacyMode]msg: Internal system error, unable to process the "
                "request, window name='" + windowName_ + "'."));
    }
    return result;
}

napi_value JsWindow::OnSetTouchable(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argc > 2) { // 2: maximum params num
        WLOGFE("Argc is invalid: %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    bool touchable = true;
    if (errCode == WMError::WM_OK) {
        napi_value nativeVal = argv[0];
        if (nativeVal == nullptr) {
            WLOGFE("Failed to convert parameter to touchable");
            errCode = WMError::WM_ERROR_INVALID_PARAM;
        } else {
            CHECK_NAPI_RETCODE(errCode, WMError::WM_ERROR_INVALID_PARAM,
                napi_get_value_bool(env, nativeVal, &touchable));
        }
    }

    wptr<Window> weakToken(windowToken_);
    const char* const where = __func__;
    napi_value lastParam = (argc <= 1) ? nullptr :
        (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken, touchable, errCode, where, env, task = napiAsyncTask] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            WLOGFE("window is nullptr");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTouchable",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR));
            return;
        }
        if (errCode != WMError::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTouchable",
                WmErrorCode::WM_ERROR_INVALID_PARAM);
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode, "Invalidate params."));
            return;
        }
        WMError ret = weakWindow->SetTouchable(touchable);
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            WmErrorCode wmErrorCode = ConvertErrorToCode(ret);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTouchable", wmErrorCode);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, "Window set touchable failed"));
        }
        WLOGI("%{public}s end, window [%{public}u, %{public}s]",
            where, weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str());
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetTouchable") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_EVENT, "napi_send_event failed");
    }
    return result;
}

napi_value JsWindow::OnSetTouchableAreas(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_EVENT, "WindowToken_ is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTouchableAreas",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setTouchableAreas]msg:window is null");
    }
    Rect windowRect = windowToken_->GetRect();
    std::vector<Rect> touchableAreas;
    WmErrorCode errCode = ParseTouchableAreas(env, info, windowRect, touchableAreas);
    if (errCode != WmErrorCode::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTouchableAreas", errCode);
        return NapiThrowError(env, errCode);
    }
    wptr<Window> weakToken(windowToken_);
    const char* const where = __func__;
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [weakToken, touchableAreas, where, env, task = napiAsyncTask] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            TLOGNE(WmsLogTag::WMS_EVENT, "%{public}s window is nullptr", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTouchableAreas",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setTouchableAreas]msg:window is null"));
            return;
        }
        WMError ret = weakWindow->SetTouchableAreas(touchableAreas);
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            WmErrorCode wmErrorCode = ConvertErrorToCode(ret);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTouchableAreas", wmErrorCode);
            task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode, "OnSetTouchableAreas failed"));
        }
        TLOGNI(WmsLogTag::WMS_EVENT, "%{public}s Window [%{public}u, %{public}s] end",
            where, weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str());
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetTouchableAreas") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTouchableAreas",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setTouchableAreas]msg:failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnSetResizeByDragEnabled(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argc > 2) { // 2: maximum params num
        TLOGE(WmsLogTag::WMS_LAYOUT, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setResizeByDragEnabled", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setResizeByDragEnabled]msg: The number of parameters is invalid");
    }
    bool dragEnabled = true;
    if (!ConvertFromJsValue(env, argv[0], dragEnabled)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to dragEnabled");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setResizeByDragEnabled", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setResizeByDragEnabled]msg: Failed to convert parameter to dragEnabled");
    }
    napi_value lastParam = (argc <= 1) ? nullptr : (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), dragEnabled,
                      env, task = napiAsyncTask, where = __func__] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_LAYOUT, "%{public}s: window is nullptr", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setResizeByDragEnabled",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setResizeByDragEnabled]msg: Window is nullptr"));
            return;
        }
        std::string errMsg;
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(window->SetResizeByDragEnabled(dragEnabled, errMsg));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setResizeByDragEnabled", ret);
            std::string errorMsg = "[window][setResizeByDragEnabled]msg: Failed";
            APPEND_ERROR_MESSAGE(errorMsg, errMsg);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, errorMsg));
        }
        TLOGNE(WmsLogTag::WMS_LAYOUT, "%{public}s: Window [%{public}u, %{public}s] set dragEnabled end",
               where, window->GetWindowId(), window->GetWindowName().c_str());
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetResizeByDragEnabled") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setResizeByDragEnabled",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setResizeByDragEnabled]msg: Failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnSetRaiseByClickEnabled(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argc > 2) { // 2: maximum params num
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    bool raiseEnabled = true;
    if (!ConvertFromJsValue(env, argv[0], raiseEnabled)) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "Failed to convert parameter to raiseEnabled");
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }

    napi_value lastParam = (argc <= 1) ? nullptr : (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask =
        [weakToken = wptr<Window>(windowToken_), raiseEnabled, env, errCode, task = napiAsyncTask, where = __func__] {
            auto window = weakToken.promote();
            if (window == nullptr) {
                task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::SET_RAISE_BY_CLICK_ENABLED,
                        WMError::WM_ERROR_INVALID_WINDOW)));
                return;
            }
            if (errCode != WMError::WM_OK) {
                WmErrorCode wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(errCode);
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setRaiseByClickEnabled", wmErrorCode);
                task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode, "Invalidate params."));
                return;
            }
            WMError ret = window->SetRaiseByClickEnabled(raiseEnabled);
            if (ret == WMError::WM_OK) {
                task->Resolve(env, NapiGetUndefined(env));
            } else {
                WmErrorCode wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(ret);
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setRaiseByClickEnabled", wmErrorCode);
                task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode,
                    WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::SET_RAISE_BY_CLICK_ENABLED, ret)));
            }
            TLOGNI(WmsLogTag::WMS_HIERARCHY, "%{public}s: Window [%{public}u, %{public}s] set raiseEnabled end",
                where, window->GetWindowId(), window->GetWindowName().c_str());
        };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetRaiseByClickEnabled") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setRaiseByClickEnable", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setRaiseByClickEnabled]msg: failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnSetMainWindowRaiseByClickEnabled(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = ONE_PARAMS_SIZE;
    napi_value argv[ONE_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARG_COUNT_ONE) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "Argc is invalid: %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    bool raiseEnabled = true;
    if (!ConvertFromJsValue(env, argv[0], raiseEnabled)) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "Failed to convert parameter to raiseEnabled");
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    if (!Permission::IsSystemCallingOrStartByHdcd(true)) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "permission denied, require system application");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setMainWindowRaiseByClickEnabled",
            WmErrorCode::WM_ERROR_NOT_SYSTEM_APP);
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP,
            "[window][setMainWindowRaiseByClickEnabled]msg: Permission denied."));
        return NapiGetUndefined(env);
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask =
        [weakToken = wptr<Window>(windowToken_), raiseEnabled, env, errCode, task = napiAsyncTask, where = __func__] {
            auto window = weakToken.promote();
            if (window == nullptr) {
                TLOGNE(WmsLogTag::WMS_HIERARCHY, "%{public}s: window is nullptr", where);
                task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::SET_MAIN_WINDOW_RAISE_BY_CLICK_ENABLED,
                        WMError::WM_ERROR_INVALID_WINDOW)));
                return;
            }
            if (errCode != WMError::WM_OK) {
                WmErrorCode wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(errCode);
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setMainWindowRaiseByClickEnabled", wmErrorCode);
                task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode,
                    "[window][setMainWindowRaiseByClickEnabled]msg: Invalidate params."));
                return;
            }
            WMError ret = window->SetMainWindowRaiseByClickEnabled(raiseEnabled);
            if (ret == WMError::WM_OK) {
                task->Resolve(env, NapiGetUndefined(env));
            } else {
                WmErrorCode wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(ret);
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setMainWindowRaiseByClickEnabled", wmErrorCode);
                task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode,
                    WindowFocusErrorMsgHelper::GetErrorMsg(
                        WindowFocusApiType::SET_MAIN_WINDOW_RAISE_BY_CLICK_ENABLED, ret)));
            }
            TLOGNI(WmsLogTag::WMS_HIERARCHY, "%{public}s: main window %{public}u set raiseEnabled : %{public}d",
                where, window->GetWindowId(), raiseEnabled);
        };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "SetMainWindowRaiseByClickEnabled") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setMainWindowRaiseByClickEnabled",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setMainWindowRaiseByClickEnabled]msg: failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnHideNonSystemFloatingWindows(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < ONE_PARAMS_SIZE || argc > TWO_PARAMS_SIZE) { // 2: maximum params num
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.hideNonSystemFloatingWindows",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][hideNonSystemFloatingWindows]msg: Parameter error: the shouldHide parameter is required");
    }
    bool shouldHide = false;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], shouldHide)) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Failed to convert parameter to shouldHide");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.hideNonSystemFloatingWindows",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][hideNonSystemFloatingWindows]msg: Failed to convert parameter to shouldHide");
    }
    napi_value lastParam = (argc <= ONE_PARAMS_SIZE) ? nullptr :
        (GetType(env, argv[INDEX_ONE]) == napi_function ? argv[INDEX_ONE] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), shouldHide, env,
        task = napiAsyncTask, where = __func__] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_ATTRIBUTE, "%{public}s window is nullptr", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.hideNonSystemFloatingWindows",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][hideNonSystemFloatingWindows]msg: The window is not created or destroyed"));
            return;
        }
        if (window->IsFloatingWindowAppType()) {
            TLOGNE(WmsLogTag::WMS_ATTRIBUTE, "%{public}s window is app floating window", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.hideNonSystemFloatingWindows",
                WmErrorCode::WM_ERROR_INVALID_CALLING);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
                "[window][hideNonSystemFloatingWindows]msg: Only system windows can hide non-system floating "
                "windows, window name='" + window->GetWindowName() + "'."));
            return;
        }
        WMError ret = window->HideNonSystemFloatingWindows(shouldHide);
        if (ret != WMError::WM_OK) {
            TLOGNE(WmsLogTag::WMS_ATTRIBUTE, "%{public}s failed", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.hideNonSystemFloatingWindows",
                WM_JS_TO_ERROR_CODE_MAP.at(ret));
            task->Reject(env, JsErrUtils::CreateJsError(env, WM_JS_TO_ERROR_CODE_MAP.at(ret),
                "[window][hideNonSystemFloatingWindows]msg: Failed to hide non-system floating windows, "
                "window name='" + window->GetWindowName() + "'."));
            return;
        }
        task->Resolve(env, NapiGetUndefined(env));
        TLOGNI(WmsLogTag::WMS_ATTRIBUTE,
            "%{public}s end. Wid: %{public}u, shouldHide: %{public}d",
            where, window->GetWindowId(), shouldHide);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnHideNonSystemFloatingWindows") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.hideNonSystemFloatingWindows",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][hideNonSystemFloatingWindows]msg: Internal system error, unable to process the request, "
            "window name='" + windowName_ + "'."));
    }
    return result;
}

napi_value JsWindow::OnSetSingleFrameComposerEnabled(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    if (!Permission::IsSystemCalling() && !Permission::IsStartByHdcd()) {
        WLOGFE("set single frame composer enabled permission denied!");
        errCode = WmErrorCode::WM_ERROR_NOT_SYSTEM_APP;
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSingleFrameComposerEnabled", errCode);
    }

    bool enabled = false;
    if (errCode == WmErrorCode::WM_OK) {
        size_t argc = 4;
        napi_value argv[4] = {nullptr};
        napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
        if (argc != 1) { // 1: the param num
            WLOGFE("Invalid parameter, argc is invalid: %{public}zu", argc);
            errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSingleFrameComposerEnabled", errCode);
        }
        if (errCode == WmErrorCode::WM_OK) {
            napi_value nativeVal = argv[0];
            if (nativeVal == nullptr) {
                WLOGFE("Invalid parameter, failed to convert parameter to enabled");
                errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSingleFrameComposerEnabled", errCode);
            } else {
                CHECK_NAPI_RETCODE(errCode, WmErrorCode::WM_ERROR_INVALID_PARAM,
                    napi_get_value_bool(env, nativeVal, &enabled));
            }
        }
    }

    const char* const where = __func__;
    napi_value lastParam = nullptr;
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), enabled, errCode, where, env, task = napiAsyncTask] {
        if (errCode != WmErrorCode::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSingleFrameComposerEnabled", errCode);
            std::string reason = (errCode == WmErrorCode::WM_ERROR_NOT_SYSTEM_APP)
                ? "Only system applications can call this API"
                : "Failed to convert parameter to enabled";
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode,
                "[window][setSingleFrameComposerEnabled]msg: " + reason));
            return;
        }

        auto weakWindow = weakToken.promote();
        WmErrorCode wmErrorCode;
        if (weakWindow == nullptr) {
            WLOGFE("window is nullptr");
            wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(WMError::WM_ERROR_NULLPTR);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSingleFrameComposerEnabled", wmErrorCode);
            task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode,
                "[window][setSingleFrameComposerEnabled]msg: The window is not created or destroyed"));
            return;
        }

        WMError ret = weakWindow->SetSingleFrameComposerEnabled(enabled);
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(ret);
            WLOGFE("Set single frame composer enabled failed, ret is %{public}d", wmErrorCode);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSingleFrameComposerEnabled", wmErrorCode);
            task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode,
                "[window][setSingleFrameComposerEnabled]msg: Failed to set the single frame composer enabled "
                "state, window name='" + weakWindow->GetWindowName() + "'."));
            return;
        }
        WLOGI("%{public}s end, window [%{public}u, %{public}s] enabled flag=%{public}d",
            where, weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str(), enabled);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetSingleFrameComposerEnabled") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSingleFrameComposerEnabled",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setSingleFrameComposerEnabled]msg: Internal system error, unable to process the "
                "request, window name='" + windowName_ + "'."));
    }
    return result;
}

void GetSubWindowId(napi_env env, napi_value nativeVal, WmErrorCode& errCode, int32_t& subWindowId)
{
    if (nativeVal == nullptr) {
        WLOGFE("Failed to get subWindowId");
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    } else {
        int32_t resultValue = 0;
        CHECK_NAPI_RETCODE(errCode, WmErrorCode::WM_ERROR_INVALID_PARAM,
            napi_get_value_int32(env, nativeVal, &resultValue));
        if (resultValue <= 0) {
            WLOGFE("Failed to get subWindowId due to resultValue less than or equal to 0");
            errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
        } else {
            subWindowId = resultValue;
        }
    }
    return;
}

napi_value JsWindow::OnRaiseAboveTarget(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argc > 2) { // 2: maximum params num
        TLOGE(WmsLogTag::WMS_HIERARCHY, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.raiseAboveTarget", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    int32_t subWindowId = -1;
    GetSubWindowId(env, argv[0], errCode, subWindowId);
    if (errCode == WmErrorCode::WM_ERROR_INVALID_PARAM) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.raiseAboveTarget", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }

    napi_value lastParam = (argc <= 1) ? nullptr : (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask =
        [weakToken = wptr<Window>(windowToken_), subWindowId, errCode, env, task = napiAsyncTask, where = __func__] {
            auto window = weakToken.promote();
            if (window == nullptr) {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.raiseAboveTarget",
                    WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
                task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::RAISE_ABOVE_TARGET,
                        WMError::WM_ERROR_NULLPTR)));
                return;
            }
            if (errCode != WmErrorCode::WM_OK) {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.raiseAboveTarget", errCode);
                task->Reject(env, JsErrUtils::CreateJsError(env, errCode,
                    "[window][raiseAboveTarget]msg: Invalidate params."));
                return;
            }
            WMError ret = window->RaiseAboveTarget(subWindowId);
            if (ret == WMError::WM_OK) {
                task->Resolve(env, NapiGetUndefined(env));
            } else {
                WmErrorCode wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(ret);
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.raiseAboveTarget", wmErrorCode);
                task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode,
                    WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::RAISE_ABOVE_TARGET, ret)));
            }
        };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnRaiseAboveTarget") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.raiseAboveTarget",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][raiseAboveTarget]msg: Failed to send event"));
    }
    return result;
}

WmErrorCode JsWindow::CheckRaiseMainWindowParams(napi_env env, size_t argc, napi_value argv[], int32_t& targetId)
{
    if (argc != ONE_PARAMS_SIZE || argv[0] == nullptr) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "argc is invalid: %{public}zu", argc);
        return WmErrorCode::WM_ERROR_ILLEGAL_PARAM;
    }
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], targetId)) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "failed to convert parameter to target window id");
        return WmErrorCode::WM_ERROR_ILLEGAL_PARAM;
    }
    if (targetId <= static_cast<int32_t>(INVALID_WINDOW_ID)) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "target window id is invalid");
        return WmErrorCode::WM_ERROR_ILLEGAL_PARAM;
    }
    return WmErrorCode::WM_OK;
}

napi_value JsWindow::OnRaiseMainWindowAboveTarget(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    if (!Permission::IsSystemCallingOrStartByHdcd(true)) {
        TLOGE(WmsLogTag::WMS_HIERARCHY, "permission denied, require system application");
        errCode = WmErrorCode::WM_ERROR_NOT_SYSTEM_APP;
    }
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    int32_t targetId = static_cast<int32_t>(INVALID_WINDOW_ID);
    errCode = (errCode == WmErrorCode::WM_OK ? CheckRaiseMainWindowParams(env, argc, argv, targetId) : errCode);
    napi_value lastParam = nullptr;
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [windowToken = wptr<Window>(windowToken_), targetId, env,
                      task = napiAsyncTask, errCode]() mutable {
        auto window = windowToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_HIERARCHY, "window is nullptr");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.raiseMainWindowAboveTarget",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::RAISE_MAIN_WINDOW_ABOVE_TARGET,
                    WMError::WM_ERROR_INVALID_WINDOW)));
            return;
        }
        if (targetId == static_cast<int32_t>(window->GetWindowId())) {
            TLOGNE(WmsLogTag::WMS_HIERARCHY, "target window id equals to source window id");
            errCode = WmErrorCode::WM_ERROR_ILLEGAL_PARAM;
        }
        if (errCode != WmErrorCode::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.raiseMainWindowAboveTarget", errCode);
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode,
                "[window][raiseMainWindowAboveTarget]msg: Invalidate params."));
            return;
        }
        WMError ret = window->RaiseMainWindowAboveTarget(targetId);
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            WmErrorCode wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(ret);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.raiseMainWindowAboveTarget", wmErrorCode);
            task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode,
                WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::RAISE_MAIN_WINDOW_ABOVE_TARGET, ret)));
        }
        TLOGNI(WmsLogTag::WMS_HIERARCHY, "source window: %{public}u, target window: %{public}u, ret = %{public}d",
            window->GetWindowId(), targetId, ret);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnRaiseMainWindowAboveTarget") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.raiseMainWindowAboveTarget",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(
            env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][raiseMainWindowAboveTarget]msg: Failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnKeepKeyboardOnFocus(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) {
        WLOGFE("Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.keepKeyboardOnFocus",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][OnKeepKeyboardOnFocus]msg:argc is invalid");
    }
    bool keepKeyboardFlag = false;
    napi_value nativeVal = argv[0];
    if (nativeVal == nullptr) {
        WLOGFE("Failed to get parameter keepKeyboardFlag");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.keepKeyboardOnFocus",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][OnKeepKeyboardOnFocus]msg:nativeVal is null");
    } else {
        WmErrorCode errCode = WmErrorCode::WM_OK;
        CHECK_NAPI_RETCODE(errCode, WmErrorCode::WM_ERROR_INVALID_PARAM,
            napi_get_value_bool(env, nativeVal, &keepKeyboardFlag));
        if (errCode == WmErrorCode::WM_ERROR_INVALID_PARAM) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.keepKeyboardOnFocus",
                WmErrorCode::WM_ERROR_INVALID_PARAM);
            return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
                "[window][OnKeepKeyboardOnFocus]msg:invalid nativeVal");
        }
    }

    if (windowToken_ == nullptr) {
        WLOGFE("WindowToken_ is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.keepKeyboardOnFocus",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][OnKeepKeyboardOnFocus]msg:windowToken_ is null");
    }
    if (!WindowHelper::IsSystemWindow(windowToken_->GetType()) &&
        !WindowHelper::IsSubWindow(windowToken_->GetType())) {
        WLOGFE("not allowed since window is not system window or app subwindow");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.keepKeyboardOnFocus",
            WmErrorCode::WM_ERROR_INVALID_CALLING);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][OnKeepKeyboardOnFocus]msg:windowType is invalid");
    }

    WmErrorCode ret = windowToken_->KeepKeyboardOnFocus(keepKeyboardFlag);
    if (ret != WmErrorCode::WM_OK) {
        WLOGFE("failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.keepKeyboardOnFocus", ret);
        return NapiThrowError(env, ret,
            "[window][OnKeepKeyboardOnFocus]msg:failed");
    }

    WLOGFI("end, window [%{public}u, %{public}s] keepKeyboardFlag=%{public}d",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(), keepKeyboardFlag);

    return NapiGetUndefined(env);
}

napi_value JsWindow::OnSetWindowTouchable(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) { // 1: params num
        WLOGFE("Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTouchable",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowTouchable]msg: Mandatory parameters are left unspecified");
    }
    bool touchable = true;
    napi_value nativeVal = argv[0];
    if (nativeVal == nullptr) {
        WLOGFE("Failed to convert parameter to touchable");
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    } else {
        CHECK_NAPI_RETCODE(errCode, WmErrorCode::WM_ERROR_INVALID_PARAM,
            napi_get_value_bool(env, nativeVal, &touchable));
    }
    if (errCode == WmErrorCode::WM_ERROR_INVALID_PARAM) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTouchable",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowTouchable]msg: Incorrect parameter types");
    }

    wptr<Window> weakToken(windowToken_);
    napi_value lastParam = (argc <= 1) ? nullptr :
        ((argv[1] != nullptr && GetType(env, argv[1]) == napi_function) ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken, touchable, env, task = napiAsyncTask] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTouchable",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env,
                JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    "[window][setWindowTouchable]msg: The window is not created or destroyed"));
            return;
        }
        WmErrorCode ret = ConvertErrorToCode(weakWindow->SetTouchable(touchable));
        if (ret != WmErrorCode::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTouchable", ret);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, "[window][setWindowTouchable]"));
        } else {
            task->Resolve(env, NapiGetUndefined(env));
        }
        WLOGI("Window [%{public}u, %{public}s] set touchable end",
            weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str());
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetWindowTouchable") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTouchable",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setWindowTouchable]msg: Internal task error"));
    }
    return result;
}

napi_value JsWindow::OnSetTransparent(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argc > 2) { // 2: maximum params num
        WLOGFE("Argc is invalid: %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    bool isTransparent = true;
    if (errCode == WMError::WM_OK) {
        napi_value nativeVal = argv[0];
        if (nativeVal == nullptr) {
            WLOGFE("Failed to convert parameter to isTransparent");
            errCode = WMError::WM_ERROR_INVALID_PARAM;
        } else {
            CHECK_NAPI_RETCODE(errCode, WMError::WM_ERROR_INVALID_PARAM,
                napi_get_value_bool(env, nativeVal, &isTransparent));
        }
    }

    napi_value lastParam = (argc <= 1) ? nullptr :
        (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [env, task = napiAsyncTask, weakToken = wptr<Window>(windowToken_), isTransparent, errCode] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            WLOGFE("window is nullptr");
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR));
            return;
        }
        if (errCode != WMError::WM_OK) {
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode, "Invalidate params."));
            return;
        }
        WMError ret = weakWindow->SetTransparent(isTransparent);
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, "Window set transparent failed"));
        }
        WLOGI("Window [%{public}u, %{public}s] set transparent end",
            weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str());
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetTransparent") != napi_status::napi_ok) {
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY, "failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnChangeCallingWindowId(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argc > 2) { // 2: maximum params num
        TLOGE(WmsLogTag::WMS_LIFE, "Argc is invalid: %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    uint32_t callingWindow = INVALID_WINDOW_ID;
    if (errCode == WMError::WM_OK) {
        napi_value nativeVal = argv[0];
        if (nativeVal == nullptr) {
            TLOGE(WmsLogTag::WMS_LIFE, "Failed to convert parameter to touchable");
            errCode = WMError::WM_ERROR_INVALID_PARAM;
        } else {
            napi_get_value_uint32(env, nativeVal, &callingWindow);
        }
    }

    wptr<Window> weakToken(windowToken_);
    napi_value lastParam = (argc <= 1) ? nullptr : (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken, callingWindow, errCode, env, task = napiAsyncTask] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            TLOGNE(WmsLogTag::WMS_LIFE, "window is nullptr");
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR));
            return;
        }
        if (errCode != WMError::WM_OK) {
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode, "Invalidate params."));
            return;
        }
        WMError ret = weakWindow->ChangeCallingWindowId(callingWindow);
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, "Window set calling window failed"));
        }
        TLOGNI(WmsLogTag::WMS_LIFE, "Window [%{public}u, %{public}s] set calling window end",
            weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str());
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnChangeCallingWindowId") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_LIFE, "napi send event failed, window state is abnormal");
    }
    return result;
}

napi_value JsWindow::OnDisableWindowDecor(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.disableWindowDecor.error",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][disableWindowDecor]msg: windowToken is nullptr");
    }
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->DisableAppWindowDecor());
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_DECOR, "Window DisableWindowDecor failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.disableWindowDecor.error", ret);
        return NapiThrowError(env, ret);
    }
    TLOGI(WmsLogTag::WMS_DECOR, "Window [%{public}u, %{public}s] end",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str());
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnSetColorSpace(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    ColorSpace colorSpace = ColorSpace::COLOR_SPACE_DEFAULT;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argc > 2) { // 2: maximum params num
        WLOGFE("Argc is invalid: %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    } else {
        napi_value nativeType = argv[0];
        if (nativeType == nullptr) {
            errCode = WMError::WM_ERROR_INVALID_PARAM;
            WLOGFE("Failed to convert parameter to ColorSpace");
        } else {
            uint32_t resultValue = 0;
            CHECK_NAPI_RETCODE(errCode, WMError::WM_ERROR_INVALID_PARAM,
                napi_get_value_uint32(env, nativeType, &resultValue));
            colorSpace = static_cast<ColorSpace>(resultValue);
            if (colorSpace > ColorSpace::COLOR_SPACE_WIDE_GAMUT || colorSpace < ColorSpace::COLOR_SPACE_DEFAULT) {
                WLOGFE("ColorSpace %{public}u invalid!", static_cast<uint32_t>(colorSpace));
                errCode = WMError::WM_ERROR_INVALID_PARAM;
            }
        }
    }

    napi_value lastParam = (argc <= 1) ? nullptr :
        (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), colorSpace, errCode, env, task = napiAsyncTask] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            WLOGFE("window is nullptr");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setColorSpace",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR,
                "[window][setColorSpace]msg: The window is not created or destroyed"));
            return;
        }
        if (errCode != WMError::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setColorSpace",
                WM_JS_TO_ERROR_CODE_MAP.at(errCode));
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode,
                "[window][setColorSpace]msg: Failed to convert parameter to colorSpace"));
            WLOGFE("window is nullptr or get invalid param");
            return;
        }
        weakWindow->SetColorSpace(colorSpace);
        task->Resolve(env, NapiGetUndefined(env));
        WLOGI("Window [%{public}u, %{public}s] OnSetColorSpace end, colorSpace=%{public}u",
            weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str(), static_cast<uint32_t>(colorSpace));
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetColorSpace") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setColorSpace", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setColorSpace]msg: Internal system error, unable to process the request, window name='" +
                windowName_ + "'."));
    }
    return result;
}

napi_value JsWindow::OnSetWindowColorSpace(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    ColorSpace colorSpace = ColorSpace::COLOR_SPACE_DEFAULT;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) { // 1: params num
        TLOGE(WmsLogTag::WMS_IMMS, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowColorSpace", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowColorSpace]msg: Mandatory parameters are left unspecified");
    }
    napi_value nativeType = argv[0];
    if (nativeType == nullptr) {
        TLOGE(WmsLogTag::WMS_IMMS, "Failed to convert parameter to ColorSpace");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowColorSpace", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowColorSpace]msg: Incorrect parameter types");
    }
    uint32_t resultValue = 0;
    CHECK_NAPI_RETCODE(errCode, WmErrorCode::WM_ERROR_INVALID_PARAM,
        napi_get_value_uint32(env, nativeType, &resultValue));
    colorSpace = static_cast<ColorSpace>(resultValue);
    if (colorSpace > ColorSpace::COLOR_SPACE_WIDE_GAMUT || colorSpace < ColorSpace::COLOR_SPACE_DEFAULT) {
        TLOGE(WmsLogTag::WMS_IMMS, "ColorSpace %{public}u invalid!", static_cast<uint32_t>(colorSpace));
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    }
    if (errCode == WmErrorCode::WM_ERROR_INVALID_PARAM) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowColorSpace", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowColorSpace]msg: Parameter verification failed");
    }
    napi_value lastParam = (argc <= 1) ? nullptr :
        ((argv[1] != nullptr && GetType(env, argv[1]) == napi_function) ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    const char* const where = __func__;
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), colorSpace, where, env, task = napiAsyncTask] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            TLOGE(WmsLogTag::WMS_IMMS, "window is nullptr");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowColorSpace",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setWindowColorSpace]msg: The window is not created or destroyed"));
            return;
        }
        weakWindow->SetColorSpace(colorSpace);
        task->Resolve(env, NapiGetUndefined(env));
        WLOGI("%{public}s end, window [%{public}u, %{public}s] colorSpace=%{public}u",
            where, weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str(),
            static_cast<uint32_t>(colorSpace));
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetWindowColorSpace") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowColorSpace", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setWindowColorSpace]msg: Internal task error"));
    }
    return result;
}

napi_value JsWindow::OnGetColorSpace(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc > 1) {
        WLOGFE("Argc is invalid: %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }
    const char* const where = __func__;

    napi_value lastParam = (argc == 0) ? nullptr :
        (GetType(env, argv[0]) == napi_function ? argv[0] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), errCode, where, env, task = napiAsyncTask] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            WLOGFE("window is nullptr");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getColorSpace",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WMError::WM_ERROR_NULLPTR,
                "[window][getColorSpace]msg: The window is not created or destroyed"));
            return;
        }
        if (errCode != WMError::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getColorSpace",
                WM_JS_TO_ERROR_CODE_MAP.at(errCode));
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode,
                "[window][getColorSpace]msg: Parameter error: at most one parameter is expected"));
            WLOGFE("window is nullptr or get invalid param");
            return;
        }
        ColorSpace colorSpace = weakWindow->GetColorSpace();
        task->Resolve(env, CreateJsValue(env, static_cast<uint32_t>(colorSpace)));
        WLOGI("%{public}s end, window [%{public}u, %{public}s] colorSpace=%{public}u",
            where, weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str(),
            static_cast<uint32_t>(colorSpace));
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnGetColorSpace") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getColorSpace", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][getColorSpace]msg: Internal system error, unable to process the request, window name='" +
                windowName_ + "'."));
    }
    return result;
}

napi_value JsWindow::OnGetWindowColorSpaceSync(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        WLOGFE("window is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowColorSpace", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowColorSpace]msg: The window is not created or destroyed");
    }
    ColorSpace colorSpace = windowToken_->GetColorSpace();
    WLOGFI("end, window [%{public}u, %{public}s] colorSpace=%{public}u",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(), static_cast<uint32_t>(colorSpace));

    return CreateJsValue(env, static_cast<uint32_t>(colorSpace));
}

napi_value JsWindow::OnDump(napi_env env, napi_callback_info info)
{
    WLOGFI("[NAPI]");
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argc > 2) { // 2: maximum params num
        WLOGFE("Argc is invalid: %{public}zu", argc);
        return nullptr;
    }
    if (windowToken_ == nullptr) {
        WLOGFE("window is nullptr or get invalid param");
        return nullptr;
    }
    std::vector<std::string> params;
    if (!ConvertNativeValueToVector(env, argv[0], params)) {
        WLOGFE("ConvertNativeValueToVector fail");
        return nullptr;
    }
    std::vector<std::string> dumpInfo;
    windowToken_->DumpInfo(params, dumpInfo);
    napi_value dumpInfoValue = CreateNativeArray(env, dumpInfo);
    WLOGI("Window [%{public}u, %{public}s] dump end",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str());
    return dumpInfoValue;
}

napi_value JsWindow::Snapshot(napi_env env, napi_callback_info info)
{
    WLOGI("Snapshot");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSnapshot(env, info) : nullptr;
}

napi_value JsWindow::SnapshotSync(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ATTRIBUTE, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSnapshotSync(env, info) : nullptr;
}

napi_value JsWindow::SnapshotIgnorePrivacy(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ATTRIBUTE, "SnapshotIgnorePrivacy");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSnapshotIgnorePrivacy(env, info) : nullptr;
}

napi_value JsWindow::OnSetForbidSplitMove(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) { // 1: params num
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    }
    bool isForbidSplitMove = false;
    if (errCode == WmErrorCode::WM_OK) {
        if (argv[0] == nullptr) {
            errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
        } else {
            CHECK_NAPI_RETCODE(errCode, WmErrorCode::WM_ERROR_INVALID_PARAM,
                napi_get_value_bool(env, argv[0], &isForbidSplitMove));
        }
    }
    if (errCode == WmErrorCode::WM_ERROR_INVALID_PARAM) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setForbidSplitMove", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setForbidSplitMove]msg: Invalid param");
    }
    napi_value lastParam = (argc <= 1) ? nullptr :
        ((argv[1] != nullptr && GetType(env, argv[1]) == napi_function) ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), task = napiAsyncTask, isForbidSplitMove, env] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setForbidSplitMove",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setForbidSplitMove]msg: Window is nullptr"));
            return;
        }
        WmErrorCode ret;
        if (isForbidSplitMove) {
            ret = WM_JS_TO_ERROR_CODE_MAP.at(
                window->AddWindowFlag(WindowFlag::WINDOW_FLAG_FORBID_SPLIT_MOVE));
        } else {
            ret = WM_JS_TO_ERROR_CODE_MAP.at(
                window->RemoveWindowFlag(WindowFlag::WINDOW_FLAG_FORBID_SPLIT_MOVE));
        }
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setForbidSplitMove", ret);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, "[window][setForbidSplitMove]msg: Failed"));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetForbidSplitMove") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setForbidSplitMove",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setForbidSplitMove]msg: Failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnSnapshot(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_value lastParam = (argc == 0) ? nullptr :
        ((argv[0] != nullptr && GetType(env, argv[0]) == napi_function) ? argv[0] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), env, task = napiAsyncTask] {
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            WLOGFE("window is nullptr");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.snapshot", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][snapshot]msg: The window is not created or destroyed"));
            return;
        }

        std::shared_ptr<Media::PixelMap> pixelMap = weakWindow->Snapshot();
        if (pixelMap == nullptr) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.snapshot", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][snapshot]msg: Failed to capture the window content, window name='" +
                weakWindow->GetWindowName() + "'."));
            WLOGFE("window snapshot get pixelmap is null");
            return;
        }

        auto nativePixelMap = Media::PixelMapNapi::CreatePixelMap(env, pixelMap);
        if (nativePixelMap == nullptr) {
            WLOGFE("window snapshot get nativePixelMap is null");
        }
        task->Resolve(env, nativePixelMap);
        WLOGI("Window [%{public}u, %{public}s] OnSnapshot, WxH=%{public}dx%{public}d",
            weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str(),
            pixelMap->GetWidth(), pixelMap->GetHeight());
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSnapshot") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.snapshot", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][snapshot]msg: Internal system error, unable to process the request, window name='" +
                windowName_ + "'."));
    }
    return result;
}

napi_value JsWindow::OnSnapshotSync(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "windowToken is null");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.snapshotSync", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][snapshotSync]msg: The window is not created or destroyed");
    }
    std::shared_ptr<Media::PixelMap> pixelMap = nullptr;
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->Snapshot(pixelMap));
    TLOGI(WmsLogTag::WMS_ATTRIBUTE, "winId: %{public}u snapshot end, result: %{public}d",
        windowToken_->GetWindowId(), ret);
    if (ret != WmErrorCode::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.snapshotSync", ret);
        return NapiThrowError(env, ret,
            "[window][snapshotSync]msg: Failed to capture the window content, window name='" +
            windowToken_->GetWindowName() + "'.");
    }
    auto nativePixelMap = Media::PixelMapNapi::CreatePixelMap(env, pixelMap);
    if (nativePixelMap == nullptr) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "winId: %{public}u get nativePixelMap is null",
            windowToken_->GetWindowId());
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.snapshotSync", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][snapshotSync]msg: Failed to convert the pixel map to a JS object, window name='" +
            windowToken_->GetWindowName() + "'.");
    }
    return nativePixelMap;
}

napi_value JsWindow::OnSnapshotIgnorePrivacy(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), env, task = napiAsyncTask] {
        auto weakWindow = weakToken.promote();
            if (weakWindow == nullptr) {
                TLOGNE(WmsLogTag::WMS_ATTRIBUTE, "window is nullptr");
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.snapshotIgnorePrivacy",
                    WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
                task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    "[window][snapshotIgnorePrivacy]msg: The window is not created or destroyed"));
                return;
            }

            std::shared_ptr<Media::PixelMap> pixelMap = nullptr;
            WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(weakWindow->SnapshotIgnorePrivacy(pixelMap));
            if (ret == WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT) {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.snapshotIgnorePrivacy", ret);
                task->Reject(env, JsErrUtils::CreateJsError(env, ret,
                    "[window][snapshotIgnorePrivacy]msg: Capability not supported on this device, window name='" +
                    weakWindow->GetWindowName() + "'."));
                TLOGNE(WmsLogTag::WMS_ATTRIBUTE, "device not support");
                return;
            } else if (ret != WmErrorCode::WM_OK) {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.snapshotIgnorePrivacy",
                    WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
                task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    "[window][snapshotIgnorePrivacy]msg: Failed to capture the window content, window name='" +
                    weakWindow->GetWindowName() + "'."));
                TLOGNE(WmsLogTag::WMS_ATTRIBUTE, "get pixelmap failed, code:%{public}d", ret);
                return;
            }

            auto nativePixelMap = Media::PixelMapNapi::CreatePixelMap(env, pixelMap);
            if (nativePixelMap == nullptr) {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.snapshotIgnorePrivacy",
                    WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
                task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    "[window][snapshotIgnorePrivacy]msg: Failed to convert the pixel map to a JS "
                    "object, window name='" + weakWindow->GetWindowName() + "'."));
                TLOGNE(WmsLogTag::WMS_ATTRIBUTE, "get nativePixelMap is null");
                return;
            }
            task->Resolve(env, nativePixelMap);
            TLOGNI(WmsLogTag::WMS_ATTRIBUTE, "windowId:%{public}u, WxH=%{public}dx%{public}d",
                weakWindow->GetWindowId(), pixelMap->GetWidth(), pixelMap->GetHeight());
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSnapshotIgnorePrivacy") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.snapshotIgnorePrivacy", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][snapshotIgnorePrivacy]msg: Internal system error, unable to process the "
                "request, window name='" + windowName_ + "'."));
    }
    return result;
}

napi_value JsWindow::OnSetSnapshotSkip(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) { // 1: params num
        WLOGFE("Invalid param");
        errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
    }
    bool isSkip = false;
    if (errCode == WmErrorCode::WM_OK) {
        napi_value nativeVal = argv[0];
        if (nativeVal == nullptr) {
            errCode = WmErrorCode::WM_ERROR_INVALID_PARAM;
        } else {
            CHECK_NAPI_RETCODE(errCode, WmErrorCode::WM_ERROR_INVALID_PARAM,
                napi_get_value_bool(env, nativeVal, &isSkip));
        }
    }
    if (errCode == WmErrorCode::WM_ERROR_INVALID_PARAM) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSnapshotSkip", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setSnapshotSkip]msg: Failed to convert parameter to isSkip");
    }

    if (windowToken_ == nullptr) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSnapshotSkip", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setSnapshotSkip]msg: The window is not created or destroyed");
    }

    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SetSnapshotSkip(isSkip));
    if (ret != WmErrorCode::WM_OK) {
        WLOGFE("Window SetSnapshotSkip failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSnapshotSkip", ret);
        return NapiThrowError(env, ret,
            "[window][setSnapshotSkip]msg: Failed to set snapshot skip, window name='" +
            windowToken_->GetWindowName() + "'.");
    }
    WLOGI("[%{public}u, %{public}s] set snapshotSkip end",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str());

    return NapiGetUndefined(env);
}

napi_value JsWindow::OnRaiseToAppTop(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    napi_value lastParam = (argc == 0) ? nullptr :
        ((argv[0] != nullptr && GetType(env, argv[0]) == napi_function) ? argv[0] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask =
        [weakToken = wptr<Window>(windowToken_), env, task = napiAsyncTask, where = __func__] {
            auto window = weakToken.promote();
            if (window == nullptr) {
                TLOGNE(WmsLogTag::WMS_HIERARCHY, "%{public}s: window is nullptr", where);
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.raiseToAppTop",
                    WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
                task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::RAISE_TO_APP_TOP,
                        WMError::WM_ERROR_NULLPTR)));
                return;
            }

            WMError wmError = window->RaiseToAppTop();
            if (wmError != WMError::WM_OK) {
                WmErrorCode errCode = WM_JS_TO_ERROR_CODE_MAP.at(wmError);
                TLOGNE(WmsLogTag::WMS_HIERARCHY, "raise window zorder failed");
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.raiseToAppTop", errCode);
                std::string errMsg = WindowFocusErrorMsgHelper::GetErrorMsg(
                    WindowFocusApiType::RAISE_TO_APP_TOP, wmError);
                task->Reject(env, JsErrUtils::CreateJsError(env, errCode, errMsg));
                return;
            }
            task->Resolve(env, NapiGetUndefined(env));
            TLOGNI(WmsLogTag::WMS_HIERARCHY, "%{public}s: Window [%{public}u, %{public}s] zorder raise success",
                where, window->GetWindowId(), window->GetWindowName().c_str());
        };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnRaiseToAppTop") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.raiseToAppTop",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][raiseToAppTop]msg: Failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnOpacity(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) {
        WLOGFE("Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    if (windowToken_ == nullptr) {
        WLOGFE("WindowToken_ is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][opacity]msg: The window is not created or destroyed.");
    }
    if (!WindowHelper::IsSystemWindow(windowToken_->GetType())) {
        WLOGFE("Opacity is not allowed since window is not system window");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][opacity]msg: Only system windows, global floating windows, "
            "and modal windows are supported, name='" + windowToken_->GetWindowName() + "'");
    }
    napi_value nativeVal = argv[0];
    if (nativeVal == nullptr) {
        WLOGFE("Failed to convert parameter to alpha");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    double alpha = 0.0;
    napi_status statusCode = napi_get_value_double(env, nativeVal, &alpha);
    if (statusCode != napi_ok) {
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    if (MathHelper::LessNotEqual(alpha, 0.0) || MathHelper::GreatNotEqual(alpha, 1.0)) {
        WLOGFE("alpha should greater than 0 or smaller than 1.0");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }

    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SetAlpha(alpha));
    if (ret != WmErrorCode::WM_OK) {
        WLOGFE("Window Opacity failed");
        return NapiThrowError(env, ret);
    }
    WLOGFI("end, window [%{public}u, %{public}s] alpha=%{public}f",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(), alpha);
    return NapiGetUndefined(env);
}

static bool IsPivotValid(double data)
{
    if (MathHelper::LessNotEqual(data, 0.0) || (MathHelper::GreatNotEqual(data, 1.0))) {
        return false;
    }
    return true;
}

static bool IsScaleValid(double data)
{
    if (!MathHelper::GreatNotEqual(data, 0.0)) {
        return false;
    }
    return true;
}

bool JsWindow::ParseScaleOption(napi_env env, napi_value jsObject, Transform& trans)
{
    double data = 0.0f;
    if (ParseJsValue(jsObject, env, "pivotX", data)) {
        if (!IsPivotValid(data)) {
            return false;
        }
        trans.pivotX_ = data;
    }
    if (ParseJsValue(jsObject, env, "pivotY", data)) {
        if (!IsPivotValid(data)) {
            return false;
        }
        trans.pivotY_ = data;
    }
    if (ParseJsValue(jsObject, env, "x", data)) {
        if (!IsScaleValid(data)) {
            return false;
        }
        trans.scaleX_ = data;
    }
    if (ParseJsValue(jsObject, env, "y", data)) {
        if (!IsScaleValid(data)) {
            return false;
        }
        trans.scaleY_ = data;
    }
    return true;
}

napi_value JsWindow::OnScale(napi_env env, napi_callback_info info)
{
    if (!Permission::IsSystemCalling()) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "not system app, permission denied!");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP);
    }

    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) {
        WLOGFE("Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    if (windowToken_ == nullptr) {
        WLOGFE("WindowToken_ is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][scale]msg: The window is not created or destroyed.");
    }
    if (!WindowHelper::IsSystemWindow(windowToken_->GetType())) {
        WLOGFE("Scale is not allowed since window is not system window");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][scale]msg: Only system windows, global floating windows, "
            "and modal windows are supported, name='" + windowToken_->GetWindowName() + "'");
    }
    napi_value nativeObj = argv[0];
    if (nativeObj == nullptr) {
        WLOGFE("Failed to convert object to ScaleOptions");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    auto trans = windowToken_->GetTransform();
    if (!ParseScaleOption(env, nativeObj, trans)) {
        WLOGFE(" PivotX or PivotY should between 0.0 ~ 1.0, scale should greater than 0.0");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SetTransform(trans));
    if (ret != WmErrorCode::WM_OK) {
        WLOGFE("Window Scale failed");
        return NapiThrowError(env, ret);
    }
    WLOGI("Window [%{public}u, %{public}s] Scale end",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str());
    WLOGI("scaleX=%{public}f, scaleY=%{public}f, pivotX=%{public}f pivotY=%{public}f",
        trans.scaleX_, trans.scaleY_, trans.pivotX_, trans.pivotY_);
    return NapiGetUndefined(env);
}

bool JsWindow::ParseRotateOption(napi_env env, napi_value jsObject, Transform& trans)
{
    double data = 0.0f;
    if (ParseJsValue(jsObject, env, "pivotX", data)) {
        if (!IsPivotValid(data)) {
            return false;
        }
        trans.pivotX_ = data;
    }
    if (ParseJsValue(jsObject, env, "pivotY", data)) {
        if (!IsPivotValid(data)) {
            return false;
        }
        trans.pivotY_ = data;
    }
    if (ParseJsValue(jsObject, env, "x", data)) {
        trans.rotationX_ = data;
    }
    if (ParseJsValue(jsObject, env, "y", data)) {
        trans.rotationY_ = data;
    }
    if (ParseJsValue(jsObject, env, "z", data)) {
        trans.rotationZ_ = data;
    }
    return true;
}

napi_value JsWindow::OnRotate(napi_env env, napi_callback_info info)
{
    if (!Permission::IsSystemCalling()) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "not system app, permission denied!");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP);
    }

    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) {
        WLOGFE("Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    if (windowToken_ == nullptr) {
        WLOGFE("WindowToken_ is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][rotate]msg: The window is not created or destroyed.");
    }
    if (!WindowHelper::IsSystemWindow(windowToken_->GetType())) {
        WLOGFE("Rotate is not allowed since window is not system window");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][rotate]msg: Only system windows, global floating windows, "
            "and modal windows are supported, name='" + windowToken_->GetWindowName() + "'");
    }
    napi_value nativeObj = argv[0];
    if (nativeObj == nullptr) {
        WLOGFE("Failed to convert object to RotateOptions");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    // cannot use sync task since next transform base on current transform
    auto trans = windowToken_->GetTransform();
    if (!ParseRotateOption(env, nativeObj, trans)) {
        WLOGFE(" PivotX or PivotY should between 0.0 ~ 1.0");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SetTransform(trans));
    if (ret != WmErrorCode::WM_OK) {
        WLOGFE("Window Rotate failed");
        return NapiThrowError(env, ret);
    }
    WLOGI("Window [%{public}u, %{public}s] Rotate end",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str());
    WLOGI("rotateX=%{public}f, rotateY=%{public}f, rotateZ=%{public}f pivotX=%{public}f pivotY=%{public}f",
        trans.rotationX_, trans.rotationY_, trans.rotationZ_, trans.pivotX_, trans.pivotY_);
    return NapiGetUndefined(env);
}

bool JsWindow::ParseTranslateOption(napi_env env, napi_value jsObject, Transform& trans)
{
    double data = 0.0f;
    if (ParseJsValue(jsObject, env, "x", data)) {
        trans.translateX_ = data;
    }
    if (ParseJsValue(jsObject, env, "y", data)) {
        trans.translateY_ = data;
    }
    if (ParseJsValue(jsObject, env, "z", data)) {
        trans.translateZ_ = data;
    }
    return true;
}

napi_value JsWindow::OnTranslate(napi_env env, napi_callback_info info)
{
    if (!Permission::IsSystemCalling()) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "not system app, permission denied!");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP);
    }
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) {
        WLOGFE("Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    if (windowToken_ == nullptr) {
        WLOGFE("WindowToken_ is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][translate]msg: The window is not created or destroyed.");
    }
    if (!WindowHelper::IsSystemWindow(windowToken_->GetType())) {
        WLOGFE("Translate is not allowed since window is not system window");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][translate]msg: Only system windows, global floating windows, "
            "and modal windows are supported, name='" + windowToken_->GetWindowName() + "'");
    }
    napi_value nativeObj = argv[0];
    if (nativeObj == nullptr) {
        WLOGFE("Failed to convert object to TranslateOptions");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    auto trans = windowToken_->GetTransform();
    if (!ParseTranslateOption(env, nativeObj, trans)) {
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SetTransform(trans));
    if (ret != WmErrorCode::WM_OK) {
        WLOGFE("Window Translate failed");
        return NapiThrowError(env, ret);
    }
    WLOGI("Window [%{public}u, %{public}s] Translate end, "
        "translateX=%{public}f, translateY=%{public}f, translateZ=%{public}f",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(),
        trans.translateX_, trans.translateY_, trans.translateZ_);
    return NapiGetUndefined(env);
}

WmErrorCode JsWindow::CreateTransitionController(napi_env env)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "windowToken is nullptr");
        return WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
    }
    if (!WindowHelper::IsSystemWindow(windowToken_->GetType())) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "Unexpected window type:%{public}d", windowToken_->GetType());
        return WmErrorCode::WM_ERROR_INVALID_CALLING;
    }
    napi_value objValue = nullptr;
    napi_create_object(env, &objValue);
    if (objValue == nullptr) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "Failed to convert to TransitionController Object");
        return WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
    }
    auto name = GetWindowName();
    std::shared_ptr<NativeReference> jsWindowObj = FindJsWindowObject(name);
    if (jsWindowObj == nullptr || jsWindowObj->GetNapiValue() == nullptr) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "FindJsWindowObject failed");
        return WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
    }
    sptr<JsTransitionController> nativeController = new JsTransitionController(
        env, jsWindowObj, windowToken_);
    auto nativeControllerVal = new wptr<JsTransitionController>(nativeController);
    auto finalizer = [](napi_env, void* data, void*) {
        TLOGNI(WmsLogTag::WMS_SYSTEM, "Finalizer for wptr JsTransitionController called");
        delete static_cast<wptr<JsTransitionController>*>(data);
    };
    if (napi_wrap(env, objValue, nativeControllerVal, finalizer, nullptr, nullptr) != napi_ok) {
        finalizer(env, nativeControllerVal, nullptr);
        TLOGE(WmsLogTag::WMS_SYSTEM, "Failed to wrap TransitionController Object");
        return WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
    };
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->RegisterAnimationTransitionController(nativeController));
    napi_ref result = nullptr;
    napi_create_reference(env, objValue, 1, &result);
    jsTransControllerObj_.reset(reinterpret_cast<NativeReference*>(result));
    nativeController->SetJsController(jsTransControllerObj_);
    TLOGE(WmsLogTag::WMS_SYSTEM, "Window [%{public}u, %{public}s] create success",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str());
    return ret;
}

napi_value JsWindow::OnGetTransitionController(napi_env env, napi_callback_info info)
{
    if (!Permission::IsSystemCalling()) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "not system app, permission denied!");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP);
    }

    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "windowToken is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getTransitionController]msg: The window is not created or destroyed.");
    }
    if (!WindowHelper::IsSystemWindow(windowToken_->GetType())) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "Unexpected window type:%{public}d", windowToken_->GetType());
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][getTransitionController]msg: Only system windows, global floating windows, "
            "and modal windows are supported, name='" + windowToken_->GetWindowName() + "'");
    }
    if (jsTransControllerObj_ == nullptr || jsTransControllerObj_->GetNapiValue() == nullptr) {
        WmErrorCode ret = CreateTransitionController(env);
        if (ret != WmErrorCode::WM_OK) {
            TLOGE(WmsLogTag::WMS_SYSTEM, "CreateTransitionController failed, error code:%{public}d", ret);
            napi_throw(env, JsErrUtils::CreateJsError(env, ret));
        }
    }
    return jsTransControllerObj_ == nullptr ? nullptr : jsTransControllerObj_->GetNapiValue();
}

napi_value JsWindow::OnSetCornerRadius(napi_env env, napi_callback_info info)
{
    if (!Permission::IsSystemCalling() && !Permission::IsStartByHdcd()) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "Permission denied!");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP);
    }

    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "windowToken is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
    }
    if (!WindowHelper::IsSystemWindow(windowToken_->GetType())) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "Unexpected window type:%{public}d", windowToken_->GetType());
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING);
    }
    napi_value nativeVal = argv[0];
    if (nativeVal == nullptr) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "Invalid radius due to nativeVal is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    double radius = 0.0;
    napi_status statusCode = napi_get_value_double(env, nativeVal, &radius);
    if (statusCode != napi_ok) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "napi get radius value failed");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    if (MathHelper::LessNotEqual(radius, 0.0)) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "Invalid radius:%{public}f", radius);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SetCornerRadius(radius));
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "SetCornerRadius failed:%{public}d", ret);
        return NapiThrowError(env, ret);
    }
    TLOGI(WmsLogTag::WMS_SYSTEM, "Window [%{public}u, %{public}s] set success, radius=%{public}f",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(), radius);
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnSetWindowCornerRadius(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARG_COUNT_ONE) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowCornerRadius]msg: Exactly one parameter is required.");
    }
    double radius = 0.0;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], radius)) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Failed to convert parameter to radius");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowCornerRadius]msg: Failed to convert parameter to radius.");
    }
    float cornerRadius = static_cast<float>(radius);
    if (MathHelper::LessNotEqual(cornerRadius, 0.0f)) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "The corner radius is less than zero.");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowCornerRadius]msg: The corner radius is less than zero.");
    }

    const char* const where = __func__;
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [weakWindow = wptr(windowToken_), where, env, task = napiAsyncTask, cornerRadius] {
        auto window = weakWindow.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_ATTRIBUTE, "%{public}s window is nullptr", where);
            WmErrorCode wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(WMError::WM_ERROR_NULLPTR);
            task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode,
                "[window][setWindowCornerRadius]msg: The window is not created or destroyed."));
            return;
        }
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(window->SetWindowCornerRadius(cornerRadius));
        if (ret != WmErrorCode::WM_OK) {
            TLOGNE(WmsLogTag::WMS_ATTRIBUTE, "Set failed!");
            task->Reject(env, JsErrUtils::CreateJsError(env, ret,
                "[window][setWindowCornerRadius]msg: Set window corner radius failed."));
        } else {
            TLOGNI(WmsLogTag::WMS_ATTRIBUTE, "Window [%{public}u, %{public}s] set success.",
                window->GetWindowId(), window->GetWindowName().c_str());
            task->Resolve(env, NapiGetUndefined(env));
        }
    };
    napi_status status = napi_send_event(env, std::move(asyncTask), napi_eprio_high, "OnSetWindowCornerRadius");
    if (status != napi_status::napi_ok) {
        napiAsyncTask->Reject(env,
            CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
                "[window][setWindowCornerRadius]msg: Send event failed."));
    }
    return result;
}

napi_value JsWindow::OnGetWindowCornerRadius(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc > ARG_COUNT_ZERO) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getWindowCornerRadius]msg: Unexpected parameters.");
    }
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "WindowToken is nullptr.");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowCornerRadius]msg: The window is not created or destroyed.");
    }
    if (!WindowHelper::IsFloatOrSubWindow(windowToken_->GetType())) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Only subwindows and float windows are supported.");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][getWindowCornerRadius]msg: Only subwindows and float windows are supported.");
    }

    float cornerRadius = 0.0f;
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->GetWindowCornerRadius(cornerRadius));
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Get failed, cornerRadius: %{public}f.", cornerRadius);
        return NapiThrowError(env, ret, "[window][getWindowCornerRadius]msg: Get window corner radius failed.");
    }
    napi_value jsCornerRadius = CreateJsValue(env, cornerRadius);
    if (jsCornerRadius == nullptr) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "jsCornerRadius is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowCornerRadius]msg: Convert corner radius to js value failed.");
    }
    TLOGI(WmsLogTag::WMS_ATTRIBUTE, "Window [%{public}u, %{public}s] Get success, cornerRadius=%{public}f.",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(), cornerRadius);
    return jsCornerRadius;
}

napi_value JsWindow::OnSetShadow(napi_env env, napi_callback_info info)
{
    WmErrorCode ret = WmErrorCode::WM_OK;
    double radius;
    std::shared_ptr<ShadowsInfo> shadowsInfo = std::make_shared<ShadowsInfo>();
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);

    if (argc < 1) { // 1: min param num
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    if (windowToken_ == nullptr) {
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setShadow]msg: The window is not created or destroyed.");
    }
    if (!WindowHelper::IsSystemWindow(windowToken_->GetType()) &&
        !WindowHelper::IsSubWindow(windowToken_->GetType())) {
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][setShadow]msg: Only system windows, "
            "global floating windows, modal windows and subwindows are supported.");
    }

    if (argv[0] == nullptr) {
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    napi_status statusCode = napi_get_value_double(env, argv[0], &radius);
    if (statusCode != napi_ok) {
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    if (MathHelper::LessNotEqual(radius, 0.0)) {
        return NapiThrowError(env,  WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SetShadowRadius(radius));
    shadowsInfo->radius_ = radius;
    shadowsInfo->hasRadiusValue_ = true;

    ParseShadowOptionalParameters(ret, shadowsInfo, env, argv, argc);
    if (ret != WmErrorCode::WM_OK) {
        napi_throw(env, JsErrUtils::CreateJsError(env, ret));
    }

    WmErrorCode syncShadowsRet = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SyncShadowsToComponent(*shadowsInfo));
    if (syncShadowsRet != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_ANIMATION, "Sync shadows to component failed! ret: %{public}u",
            static_cast<int32_t>(syncShadowsRet));
    }
    return NapiGetUndefined(env);
}

void JsWindow::ParseShadowOptionalParameters(WmErrorCode& ret, std::shared_ptr<ShadowsInfo>& shadowsInfo,
    napi_env env, const napi_value* argv, size_t argc)
{
    std::string color;
    double offsetX;
    double offsetY;
    if ((ret == WmErrorCode::WM_OK) && (argc >= 2)) { // parse the 2nd param: color
        if (ConvertFromJsValue(env, argv[1], color)) {
            ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SetShadowColor(color));
            shadowsInfo->color_ = color;
            shadowsInfo->hasColorValue_ = true;
        }
    }
    if ((ret == WmErrorCode::WM_OK) && argc >= 3) { // parse the 3rd param: offsetX
        if (argv[2] != nullptr) { // 2: the 3rd param
            napi_get_value_double(env, argv[2], &offsetX);
            ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SetShadowOffsetX(offsetX));
            shadowsInfo->offsetX_ = offsetX;
            shadowsInfo->hasOffsetXValue_ = true;
        }
    }
    if ((ret == WmErrorCode::WM_OK) && argc >= 4) { // parse the 4th param: offsetY
        if (argv[3] != nullptr) {  // 3: the 4th param
            napi_get_value_double(env, argv[3], &offsetY);
            ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SetShadowOffsetY(offsetY));
            shadowsInfo->offsetY_ = offsetY;
            shadowsInfo->hasOffsetYValue_ = true;
        }
    }
}

napi_value JsWindow::OnSetWindowShadowRadius(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARG_COUNT_ONE) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowShadowRadius]msg: Exactly one parameter is required.");
    }
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "WindowToken is nullptr.");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setWindowShadowRadius]msg: The window is not created or destroyed.");
    }
    if (!WindowHelper::IsFloatOrSubWindow(windowToken_->GetType())) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Only subwindows and float windows are supported.");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][setWindowShadowRadius]msg: Only subwindows and float windows are supported.");
    }

    double result = 0.0;
    std::shared_ptr<ShadowsInfo> shadowsInfo = std::make_shared<ShadowsInfo>();
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], result)) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Napi get radius value failed.");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowShadowRadius]msg: Napi get radius value failed.");
    }
    float radius = static_cast<float>(result);
    if (MathHelper::LessNotEqual(radius, 0.0f)) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "The shadow radius is less than zero.");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowShadowRadius]msg: The shadow radius is less than zero.");
    }
    shadowsInfo->radius_ = result;
    shadowsInfo->hasRadiusValue_ = true;
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SetWindowShadowRadius(radius));
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Set failed, radius: %{public}f.", radius);
        return NapiThrowError(env, ret, "[window][setWindowShadowRadius]msg: Set shadow radius failed.");
    }
    WmErrorCode syncShadowsRet = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SyncShadowsToComponent(*shadowsInfo));
    if (syncShadowsRet != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_ANIMATION, "Sync shadows to component fail! ret: %{public}u",
            static_cast<int32_t>(syncShadowsRet));
        return NapiThrowError(env, syncShadowsRet,
            "[window][setWindowShadowRadius]msg: Sync shadows to component failed.");
    }
    TLOGI(WmsLogTag::WMS_ATTRIBUTE, "Window [%{public}u, %{public}s] set success, radius=%{public}f.",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(), radius);
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnSetBlur(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "windowToken is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setBlur]msg: The window is not created or destroyed.");
    }
    if (!WindowHelper::IsSystemWindow(windowToken_->GetType())) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "Unexpected window type:%{public}d", windowToken_->GetType());
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][setBlur]msg: Only system windows, global floating windows, "
            "and modal windows are supported, name='" + windowToken_->GetWindowName() + "'");
    }
    napi_value nativeVal = argv[0];
    if (nativeVal == nullptr) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "nativeVal is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    double radius = 0.0;
    napi_status statusCode = napi_get_value_double(env, nativeVal, &radius);
    if (statusCode != napi_ok) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "napi get radius value failed");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    if (MathHelper::LessNotEqual(radius, 0.0)) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "Invalid radius:%{public}f", radius);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SetBlur(radius));
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "failed:%{public}d", ret);
        return NapiThrowError(env, ret);
    }
    TLOGI(WmsLogTag::WMS_SYSTEM, "end, window [%{public}u, %{public}s] radius=%{public}f",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(), radius);
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnSetBackdropBlur(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "windowToken is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setBackdropBlur]msg: The window is not created or destroyed.");
    }
    if (!WindowHelper::IsSystemWindow(windowToken_->GetType())) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "Unexpected window type:%{public}d", windowToken_->GetType());
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][setBackdropBlur]msg: Only system windows, global floating windows, "
            "and modal windows are supported, name='" + windowToken_->GetWindowName() + "'");
    }
    napi_value nativeVal = argv[0];
    if (nativeVal == nullptr) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "Invalid radius due to nativeVal is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    double radius = 0.0;
    napi_status statusCode = napi_get_value_double(env, nativeVal, &radius);
    if (statusCode != napi_ok) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "napi get radius value failed");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    if (MathHelper::LessNotEqual(radius, 0.0)) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "Invalid radius:%{public}f", radius);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SetBackdropBlur(radius));
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "failed:%{public}d", ret);
        return NapiThrowError(env, ret);
    }
    TLOGI(WmsLogTag::WMS_SYSTEM, "Window [%{public}u, %{public}s] set success, radius=%{public}f",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(), radius);
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnSetBackdropBlurStyle(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "windowToken is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setBackdropBlurStyle]msg: The window is not created or destroyed.");
    }
    if (!WindowHelper::IsSystemWindow(windowToken_->GetType())) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "Unexpected window type:%{public}d", windowToken_->GetType());
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][setBackdropBlurStyle]msg: Only system windows, global floating windows, "
            "and modal windows are supported, name='" + windowToken_->GetWindowName() + "'");
    }

    napi_value nativeMode = argv[0];
    if (nativeMode == nullptr) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "nativeMode is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    uint32_t resultValue = 0;
    napi_status statusCode = napi_get_value_uint32(env, nativeMode, &resultValue);
    if (statusCode != napi_ok) {
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    if (resultValue > static_cast<uint32_t>(WindowBlurStyle::WINDOW_BLUR_THICK)) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "Invalid window blur style:%{public}u", resultValue);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    WindowBlurStyle style = static_cast<WindowBlurStyle>(resultValue);
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SetBackdropBlurStyle(style));
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_SYSTEM, "set failed: %{public}d", ret);
        return NapiThrowError(env, ret);
    }

    TLOGI(WmsLogTag::WMS_SYSTEM, "Window [%{public}u, %{public}s] set success, style=%{public}u",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(), style);
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnSetWaterMarkFlag(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) {
        WLOGFE("Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWaterMarkFlag",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }

    napi_value nativeBool = argv[0];
    if (nativeBool == nullptr) {
        WLOGFE("Invalid window flag");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWaterMarkFlag",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }

    bool isAddSafetyLayer = false;
    napi_status statusCode = napi_get_value_bool(env, nativeBool, &isAddSafetyLayer);
    if (statusCode != napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWaterMarkFlag",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    const char* const where = __func__;
    napi_value lastParam = (argc == 1) ? nullptr :
        (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), isAddSafetyLayer, where, env, task = napiAsyncTask] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWaterMarkFlag",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env,
                JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setWaterMarkFlag]msg: invalid window"));
            return;
        }
        WMError ret = WMError::WM_OK;
        if (isAddSafetyLayer) {
            ret = window->AddWindowFlag(WindowFlag::WINDOW_FLAG_WATER_MARK);
        } else {
            ret = window->RemoveWindowFlag(WindowFlag::WINDOW_FLAG_WATER_MARK);
        }
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWaterMarkFlag",
                WM_JS_TO_ERROR_CODE_MAP.at(ret));
            task->Reject(env, JsErrUtils::CreateJsError(env, WM_JS_TO_ERROR_CODE_MAP.at(ret),
                "[window][setWaterMarkFlag]msg: set water mark flag failed"));
        }
        WLOGI("%{public}s end, window [%{public}u, %{public}s] ret=%{public}d",
            where, window->GetWindowId(), window->GetWindowName().c_str(), ret);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetWaterMarkFlag") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWaterMarkFlag",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setWaterMarkFlag]msg: failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnSetHandwritingFlag(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) {
        WLOGFE("Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setHandwritingFlag.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }

    napi_value nativeBool = argv[0];
    if (nativeBool == nullptr) {
        WLOGFE("SetHandwritingFlag Invalid window flag");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setHandwritingFlag.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    bool isAddFlag = false;
    napi_get_value_bool(env, nativeBool, &isAddFlag);
    wptr<Window> weakToken(windowToken_);
    std::shared_ptr<WmErrorCode> errCodePtr = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    NapiAsyncTask::ExecuteCallback execute = [weakToken, isAddFlag, errCodePtr] {
        if (errCodePtr == nullptr) {
            return;
        }
        auto weakWindow = weakToken.promote();
        if (weakWindow == nullptr) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setHandwritingFlag.error", 
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            *errCodePtr = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            return;
        }
        WMError ret = isAddFlag ? weakWindow->AddWindowFlag(WindowFlag::WINDOW_FLAG_HANDWRITING) :
            weakWindow->RemoveWindowFlag(WindowFlag::WINDOW_FLAG_HANDWRITING);
        *errCodePtr = WM_JS_TO_ERROR_CODE_MAP.at(ret);
        WLOGI("Window [%{public}u, %{public}s] set handwriting flag on end",
            weakWindow->GetWindowId(), weakWindow->GetWindowName().c_str());
    };
    NapiAsyncTask::CompleteCallback complete =
        [weakToken, isAddFlag, errCodePtr](napi_env env, NapiAsyncTask& task, int32_t status) {
            if (errCodePtr == nullptr) {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setHandwritingFlag.error", 
                    WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
                task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    "[window][setHandwritingFlag]msg:System abnormal."));
                return;
            }
            if (*errCodePtr == WmErrorCode::WM_OK) {
                task.Resolve(env, NapiGetUndefined(env));
            } else {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setHandwritingFlag.error", *errCodePtr);
                task.Reject(env, JsErrUtils::CreateJsError(env, *errCodePtr, "SetHandwritingFlag failed."));
            }
        };

    napi_value lastParam = (argc == 1) ? nullptr : (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnSetHandwritingFlag",
        env, CreateAsyncTaskWithLastParam(env, lastParam, std::move(execute), std::move(complete), &result));
    return result;
}

napi_value JsWindow::OnSetAspectRatio(napi_env env, napi_callback_info info)
{
    WMError errCode = WMError::WM_OK;
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argc > 2) { // 2: maximum params num
        TLOGE(WmsLogTag::WMS_LAYOUT, "Argc is invalid: %{public}zu", argc);
        errCode = WMError::WM_ERROR_INVALID_PARAM;
    }

    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "WindowToken is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setAspectRatio", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setAspectRatio]msg: Window is nullptr");
    }

    if (!WindowHelper::IsMainWindow(windowToken_->GetType())) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "SetAspectRatio is only allowed for the main window");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setAspectRatio", WmErrorCode::WM_ERROR_INVALID_CALLING);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][setAspectRatio]msg: SetAspectRatio is only allowed for the main window");
    }

    double aspectRatio = 0.0;
    if (errCode == WMError::WM_OK) {
        napi_value nativeVal = argv[0];
        if (nativeVal == nullptr) {
            errCode = WMError::WM_ERROR_INVALID_PARAM;
        } else {
            CHECK_NAPI_RETCODE(errCode, WMError::WM_ERROR_INVALID_PARAM,
                napi_get_value_double(env, nativeVal, &aspectRatio));
        }
    }

    if (errCode == WMError::WM_ERROR_INVALID_PARAM || aspectRatio <= 0.0) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setAspectRatio", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setAspectRatio]msg: Invalid param");
    }

    napi_value lastParam = (argc == 1) ? nullptr : (GetType(env, argv[1]) == napi_function ? argv[1] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask =
        [weakToken = wptr<Window>(windowToken_), task = napiAsyncTask, aspectRatio, where = __func__, env] {
            auto window = weakToken.promote();
            if (window == nullptr) {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setAspectRatio",
                    WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
                task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    "[window][setAspectRatio]msg: window is nullptr"));
                return;
            }
            std::string errMsg;
            WMError ret = window->SetAspectRatio(aspectRatio, errMsg);
            if (ret == WMError::WM_OK) {
                task->Resolve(env, NapiGetUndefined(env));
            } else {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setAspectRatio", WM_JS_TO_ERROR_CODE_MAP.at(ret));
                std::string errorMsg = "[window][setAspectRatio]msg: Failed";
                APPEND_ERROR_MESSAGE(errorMsg, errMsg);
                task->Reject(env, JsErrUtils::CreateJsError(env, WM_JS_TO_ERROR_CODE_MAP.at(ret), errorMsg));
            }
            TLOGNI(WmsLogTag::WMS_LAYOUT, "%{public}s: end, window [%{public}u, %{public}s] ret=%{public}d",
                where, window->GetWindowId(), window->GetWindowName().c_str(), ret);
        };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetAspectRatio") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setAspectRatio", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setAspectRatio]msg: Failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnResetAspectRatio(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc > 1) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.resetAspectRatio",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][resetAspectRatio]msg: The number of parameters is invalid");
    }

    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "WindowToken is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.resetAspectRatio",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][resetAspectRatio]msg: Window is nullptr");
    }

    if (!WindowHelper::IsMainWindow(windowToken_->GetType())) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "ResetAspectRatio is only allowed for the main window");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.resetAspectRatio",
            WmErrorCode::WM_ERROR_INVALID_CALLING);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][resetAspectRatio]msg: ResetAspectRatio is only allowed for the main window");
    }

    napi_value lastParam = (argc == 0) ? nullptr :
        (GetType(env, argv[0]) == napi_function ? argv[0] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), task = napiAsyncTask, where = __func__, env] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.resetAspectRatio",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env,
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY, "[window][resetAspectRatio]msg: Window is nullptr"));
            return;
        }
        std::string errMsg;
        WMError ret = window->ResetAspectRatio(errMsg);
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.resetAspectRatio",
                WM_JS_TO_ERROR_CODE_MAP.at(ret));
            std::string errorMsg = "[window][resetAspectRatio]msg: Failed.";
            APPEND_ERROR_MESSAGE(errorMsg, errMsg);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, errorMsg));
        }
        TLOGND(WmsLogTag::WMS_LAYOUT, "%{public}s end, window [%{public}u, %{public}s] ret=%{public}d",
            where, window->GetWindowId(), window->GetWindowName().c_str(), ret);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnResetAspectRatio") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.resetAspectRatio",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][resetAspectRatio]msg: Failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnSetContentAspectRatio(napi_env env, napi_callback_info info)
{
    const std::string errMsgPrefix = "[window][setContentAspectRatio]msg: ";
    auto logAndThrowError = [env, where = __func__, errMsgPrefix](WmErrorCode code, const std::string& msg) {
        TLOGNE(WmsLogTag::WMS_LAYOUT, "%{public}s: %{public}s", where, msg.c_str());
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setContentAspectRatio", code);
        return NapiThrowError(env, code, errMsgPrefix + msg);
    };

    size_t argc = THREE_PARAMS_SIZE;
    napi_value argv[THREE_PARAMS_SIZE] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < ONE_PARAMS_SIZE || argc > THREE_PARAMS_SIZE) {
        return logAndThrowError(WmErrorCode::WM_ERROR_INVALID_PARAM, "Number of parameters is invalid");
    }

    double aspectRatio = 0.0;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], aspectRatio)) {
        return logAndThrowError(WmErrorCode::WM_ERROR_INVALID_PARAM, "Failed to convert parameter to aspectRatio");
    }

    bool isPersistent = true;
    if (argc >= TWO_PARAMS_SIZE && !ConvertFromOptionalJsValue(env, argv[INDEX_ONE], isPersistent, true)) {
        return logAndThrowError(WmErrorCode::WM_ERROR_INVALID_PARAM, "Failed to convert parameter to isPersistent");
    }

    bool needUpdateRect = true;
    if (argc == THREE_PARAMS_SIZE && !ConvertFromOptionalJsValue(env, argv[INDEX_TWO], needUpdateRect, true)) {
        return logAndThrowError(WmErrorCode::WM_ERROR_INVALID_PARAM, "Failed to convert parameter to needUpdateRect");
    }

    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [windowToken = wptr<Window>(windowToken_), aspectRatio, isPersistent, needUpdateRect,
                      env, napiAsyncTask, where = __func__, errMsgPrefix] {
        auto window = windowToken.promote();
        if (!window) {
            TLOGNE(WmsLogTag::WMS_LAYOUT, "%{public}s: Window is nullptr", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setContentAspectRatio",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(
                env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY, errMsgPrefix + "Window is nullptr"));
            return;
        }
        std::string errMsg;
        WMError ret = window->SetContentAspectRatio(aspectRatio, isPersistent, needUpdateRect, errMsg);
        auto it = WM_JS_TO_ERROR_CODE_MAP.find(ret);
        WmErrorCode code = (it != WM_JS_TO_ERROR_CODE_MAP.end()) ? it->second : WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
        if (code == WmErrorCode::WM_OK) {
            napiAsyncTask->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setContentAspectRatio", code);
            std::string errorMsg = errMsgPrefix + "Failed";
            APPEND_ERROR_MESSAGE(errorMsg, errMsg);
            napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, code, errorMsg));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, __func__) != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setContentAspectRatio",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(
            env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY, errMsgPrefix + "Failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnMinimize(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc > 1) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][minimize]msg: Incorrect number of parameters, window name='" + windowName_ + "'.");
    }

    if (windowToken_ != nullptr && WindowHelper::IsFloatOrSubWindow(windowToken_->GetType())) {
        if (!windowToken_->IsSceneBoardEnabled()) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.minimizeErr", WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT);
            return NapiThrowError(env, WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT,
                "[window][minimize]msg: Device not support, window name='" + windowName_ + "'.");
        }
        TLOGI(WmsLogTag::WMS_LAYOUT, "subWindow or float window use hide");
        return HideWindowFunction(env, info, WmErrorCode::WM_OK);
    }

    napi_value lastParam = (argc == 0) ? nullptr :
        (GetType(env, argv[INDEX_ZERO]) == napi_function ? argv[INDEX_ZERO] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    const char* const where = __func__;
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), env, task = napiAsyncTask, where,
        windowName = windowName_] {
        auto startTime = std::chrono::steady_clock::now();
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_LAYOUT, "%{public}s window is nullptr", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.minimizeErr", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][minimize]msg: The window is not created or destroyed, window name='" + windowName + "'."));
            return;
        }
        std::string errMsg;
        WMError ret = window->Minimize(errMsg);
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            WmErrorCode wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(ret);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.minimizeErr", wmErrorCode);
            std::string jsErrMsg = "[window][minimize]msg: " + (errMsg.empty() ? "Minimize failed" : errMsg);
            if (!jsErrMsg.empty() && jsErrMsg.back() == '.') {
                jsErrMsg.pop_back();
            }
            jsErrMsg += ", window name='" + window->GetWindowName() + "'.";
            task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode, jsErrMsg));
        }
        TLOGNI(WmsLogTag::WMS_PC, "%{public}s Window [%{public}u, %{public}s] minimize end, ret=%{public}d",
            where, window->GetWindowId(), window->GetWindowName().c_str(), ret);
        auto endTime = std::chrono::steady_clock::now();
        auto duration = static_cast<int32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
            endTime - startTime).count());
        HISTOGRAM_TIMES("ArkUI.window.minimizeTime", duration);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_immediate, "OnMinimize") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.minimizeErr", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
            "[window][minimize]msg: Internal system error, unable to process the request, window name='" +
            windowName_ + "'."));
    }
    return result;
}

std::optional<MaximizePresentation> ParsePresentation(napi_env env, napi_value napiPresentation)
{
    if (env == nullptr) {
        TLOGE(WmsLogTag::WMS_LAYOUT_PC, "env is nullptr");
        return std::nullopt;
    }
    if (napiPresentation == nullptr || GetType(env, napiPresentation) == napi_undefined) {
        return MaximizePresentation::ENTER_IMMERSIVE;
    }
    using T = std::underlying_type_t<MaximizePresentation>;
    T value = static_cast<T>(MaximizePresentation::ENTER_IMMERSIVE);
    if (!ConvertFromJsValue(env, napiPresentation, value) ||
        value < static_cast<T>(MaximizePresentation::FOLLOW_APP_IMMERSIVE_SETTING) ||
        value > static_cast<T>(MaximizePresentation::ENTER_IMMERSIVE_DISABLE_TITLE_AND_DOCK_HOVER)) {
        TLOGE(WmsLogTag::WMS_LAYOUT_PC, "Invalid presentation param");
        return std::nullopt;
    }
    return static_cast<MaximizePresentation>(value);
}

std::optional<AcrossDisplayPresentation> ParseAcrossDisplayPresentationForMaximize(
    napi_env env, napi_value napiAcrossDisplay)
{
    if (env == nullptr) {
        TLOGE(WmsLogTag::WMS_LAYOUT_PC, "env is nullptr");
        return std::nullopt;
    }
    if (napiAcrossDisplay == nullptr || GetType(env, napiAcrossDisplay) == napi_undefined) {
        return AcrossDisplayPresentation::UNSPECIFIED;
    }
    bool acrossDisplay = false;
    if (!ConvertFromJsValue(env, napiAcrossDisplay, acrossDisplay)) {
        TLOGE(WmsLogTag::WMS_LAYOUT_PC, "Invalid acrossDisplay param");
        return std::nullopt;
    }
    return acrossDisplay ? AcrossDisplayPresentation::ENTER_ACROSS_DISPLAY_MODE
                         : AcrossDisplayPresentation::EXIT_ACROSS_DISPLAY_MODE;
}

napi_value JsWindow::OnMaximize(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_LAYOUT_PC, "window is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.maximize", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][maximize]msg: The window is not created or destroyed.");
    }
    if (!(WindowHelper::IsMainWindow(windowToken_->GetType()) || windowToken_->IsSubWindowMaximizeSupported())) {
        TLOGE(WmsLogTag::WMS_LAYOUT_PC, "only support main or sub Window");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.maximize", WmErrorCode::WM_ERROR_INVALID_CALLING);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][maximize]msg: Only support main or sub Window.");
    }
    size_t argc = TWO_PARAMS_SIZE;
    napi_value argv[TWO_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    auto presentationOpt = ParsePresentation(env, argv[INDEX_ZERO]);
    if (!presentationOpt) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.maximize", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
                              "[window][maximize]msg: Failed to convert parameter to presentation");
    }
    auto acrossDisplayOpt = ParseAcrossDisplayPresentationForMaximize(env, argv[INDEX_ONE]);
    if (!acrossDisplayOpt) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.maximize", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
                              "[window][maximize]msg: Failed to convert parameter to acrossDisplay");
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [windowToken = wptr<Window>(windowToken_),
                      presentation = *presentationOpt, acrossDisplay = *acrossDisplayOpt,
                      env, napiAsyncTask, where = __func__] {
        auto window = windowToken.promote();
        if (window == nullptr) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.maximize", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][maximize]msg: The window is not created or destroyed."));
            return;
        }
        std::string errMsg;
        WMError ret = window->MaximizeWithOptions(presentation, acrossDisplay,
            { SnapshotAnimationConfig::UNSET, SnapshotAnimationConfig::UNSET }, errMsg);
        if (ret == WMError::WM_OK) {
            napiAsyncTask->Resolve(env, NapiGetUndefined(env));
        } else {
            WmErrorCode wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(ret);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.maximize", wmErrorCode);
            std::string errorMsg = "[window][maximize]msg: Failed";
            APPEND_ERROR_MESSAGE(errorMsg, errMsg);
            napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode, errorMsg));
        }
        TLOGNI(WmsLogTag::WMS_LAYOUT_PC,
            "%{public}s: windowId: %{public}u, presentation: %{public}d, acrossDisplay: %{public}u",
            where, window->GetWindowId(), static_cast<int32_t>(presentation),
            static_cast<uint32_t>(acrossDisplay));
    };
    if (napi_send_event(env, asyncTask, napi_eprio_immediate, "OnMaximize") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.maximize", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(
                env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY, "[window][maximize]msg: Failed to send event"));
    }
    return result;
}

std::optional<MaximizeOptions> ParseMaximizeOptions(napi_env env, napi_value jsOptions)
{
    if (env == nullptr) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "env is nullptr");
        return std::nullopt;
    }
    if (jsOptions == nullptr || GetType(env, jsOptions) == napi_undefined) {
        return MaximizeOptions{}; // Return default options
    }

    MaximizeOptions options;
    napi_value jsMaximizePresentation = nullptr;
    napi_value jsAcrossDisplayPresentation = nullptr;
    napi_value jsSnapshotAnimationConfig = nullptr;

    // Get presentation
    if (napi_get_named_property(env, jsOptions, "maximizePresentation", &jsMaximizePresentation) == napi_ok &&
        jsMaximizePresentation != nullptr && GetType(env, jsMaximizePresentation) != napi_undefined) {
        auto presentationOpt = ParsePresentation(env, jsMaximizePresentation);
        if (!presentationOpt) {
            TLOGE(WmsLogTag::WMS_LAYOUT, "Invalid presentation in MaximizeOptions");
            return std::nullopt;
        }
        options.maximizePresentation = *presentationOpt;
    }

    // Get acrossDisplayPresentation
    if (napi_get_named_property(env, jsOptions, "acrossDisplayPresentation",
        &jsAcrossDisplayPresentation) == napi_ok &&
        jsAcrossDisplayPresentation != nullptr &&
        GetType(env, jsAcrossDisplayPresentation) != napi_undefined) {
        using T = std::underlying_type_t<AcrossDisplayPresentation>;
        T value = static_cast<T>(AcrossDisplayPresentation::FOLLOW_ACROSS_DISPLAY_SETTING);
        if (!ConvertFromJsValue(env, jsAcrossDisplayPresentation, value) ||
            value < static_cast<T>(AcrossDisplayPresentation::FOLLOW_ACROSS_DISPLAY_SETTING) ||
            value > static_cast<T>(AcrossDisplayPresentation::EXIT_ACROSS_DISPLAY_MODE)) {
            TLOGE(WmsLogTag::WMS_LAYOUT, "Invalid acrossDisplayPresentation in MaximizeOptions");
            return std::nullopt;
        }
        options.acrossDisplayPresentation = static_cast<AcrossDisplayPresentation>(value);
    }

    // Get snapshotAnimationConfig
    if (napi_get_named_property(env, jsOptions, "snapshotAnimationConfig", &jsSnapshotAnimationConfig) == napi_ok &&
        jsSnapshotAnimationConfig != nullptr && GetType(env, jsSnapshotAnimationConfig) != napi_undefined) {
        auto configOpt = ParseSnapshotAnimationConfig(env, jsSnapshotAnimationConfig);
        if (!configOpt) {
            TLOGE(WmsLogTag::WMS_LAYOUT, "Invalid snapshotAnimationConfig in MaximizeOptions");
            return std::nullopt;
        }
        options.snapshotAnimationConfig = *configOpt;
    }

    return options;
}

napi_value JsWindow::OnMaximizeWithOptions(napi_env env, napi_callback_info info)
{
    size_t argc = ONE_PARAMS_SIZE;
    napi_value argv[ONE_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    auto optionsOpt = ParseMaximizeOptions(env, argv[INDEX_ZERO]);
    bool parseFailed = !optionsOpt.has_value();
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [windowToken = wptr<Window>(windowToken_),
                      optionsOpt, parseFailed,
                      env, napiAsyncTask, where = __func__] {
        auto window = windowToken.promote();
        if (window == nullptr) {
            napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][maximizeWithOptions]msg: The window is not created or destroyed."));
            return;
        }
        if (parseFailed) {
            napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
                "[window][maximizeWithOptions]msg: Failed to parse MaximizeOptions"));
            return;
        }
        std::string errMsg;
        WMError ret = window->MaximizeWithOptions(
            optionsOpt->maximizePresentation,
            optionsOpt->acrossDisplayPresentation,
            optionsOpt->snapshotAnimationConfig, errMsg);
        if (ret == WMError::WM_OK) {
            napiAsyncTask->Resolve(env, NapiGetUndefined(env));
        } else {
            std::string errorMsg = "[window][maximizeWithOptions]msg: Failed";
            APPEND_ERROR_MESSAGE(errorMsg, errMsg);
            napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env,
                WM_JS_TO_ERROR_CODE_MAP.at(ret), errorMsg));
        }
        TLOGNI(WmsLogTag::WMS_LAYOUT,
            "%{public}s: windowId: %{public}u, present: %{public}d, acrossDisplayPresentation: %{public}u",
            where, window->GetWindowId(), static_cast<int32_t>(optionsOpt->maximizePresentation),
            static_cast<uint32_t>(optionsOpt->acrossDisplayPresentation));
    };
    if (napi_send_event(env, asyncTask, napi_eprio_immediate, "OnMaximizeWithOptions") != napi_status::napi_ok) {
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env,
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][maximizeWithOptions]msg: Failed to send event"));
    }
    return result;
}



std::shared_ptr<NativeReference> FindJsWindowObject(const std::string& windowName)
{
    WLOGFD("Try to find window %{public}s in g_jsWindowMap", windowName.c_str());
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_jsWindowMap.find(windowName) == g_jsWindowMap.end()) {
        WLOGFD("Can not find window %{public}s in g_jsWindowMap", windowName.c_str());
        return nullptr;
    }
    return g_jsWindowMap[windowName];
}

napi_value CreateJsWindowObject(napi_env env, sptr<Window>& window)
__attribute__((no_sanitize("cfi")))
{
    std::string windowName = window->GetWindowName();
    // avoid repeatedly create js window when getWindow
    std::shared_ptr<NativeReference> jsWindowObj = FindJsWindowObject(windowName);
    if (jsWindowObj != nullptr && jsWindowObj->GetNapiValue() != nullptr) {
        WLOGD("FindJsWindowObject %{public}s", windowName.c_str());
        return jsWindowObj->GetNapiValue();
    }
    napi_value objValue = nullptr;
    napi_create_object(env, &objValue);
    if (objValue == nullptr) {
        TLOGE(WmsLogTag::WMS_LIFE, "Failed to create napi object");
        return nullptr;
    }

    napi_value jsIsDestroyed = nullptr;
    if (napi_get_boolean(env, false, &jsIsDestroyed) == napi_ok) {
        napi_set_named_property(env, objValue, "isDestroyed", jsIsDestroyed);
    }

    WLOGI("CreateJsWindow %{public}s", windowName.c_str());
    std::unique_ptr<JsWindow> jsWindow = std::make_unique<JsWindow>(window, env);
    auto jsWindowPtr = jsWindow.release();
    if (napi_wrap(env, objValue, jsWindowPtr, JsWindow::Finalizer, nullptr, nullptr) != napi_ok) {
        TLOGE(WmsLogTag::WMS_LIFE, "Failed to wrap jsWindow");
        delete jsWindowPtr;
        return nullptr;
    }

    BindFunctions(env, objValue, "JsWindow");

    std::shared_ptr<NativeReference> jsWindowRef;
    napi_ref result = nullptr;
    napi_create_reference(env, objValue, 1, &result);
    jsWindowRef.reset(reinterpret_cast<NativeReference*>(result));
    std::lock_guard<std::mutex> lock(g_mutex);
    g_jsWindowMap[windowName] = jsWindowRef;
    TLOGI(WmsLogTag::WMS_LIFE, "Add window %{public}s", windowName.c_str());
    return objValue;
}

napi_value CreateJsWindowArrayObject(napi_env env, const std::vector<sptr<Window>>& windows)
{
    napi_value arrayValue = nullptr;
    napi_create_array_with_length(env, windows.size(), &arrayValue);
    if (arrayValue == nullptr) {
        TLOGE(WmsLogTag::DEFAULT, "Failed to create napi array");
        return nullptr;
    }
    uint32_t index = 0;
    for (size_t i = 0; i < windows.size(); i++) {
        auto window = windows[i];
        if (window == nullptr) {
            TLOGW(WmsLogTag::DEFAULT, "window is null");
        } else {
            napi_set_element(env, arrayValue, index++, CreateJsWindowObject(env, window));
        }
    }
    return arrayValue;
}

bool JsWindow::ParseWindowLimits(napi_env env, napi_value jsObject, WindowLimits& windowLimits)
{
    uint32_t data = 0;
    uint32_t defaultValue = 0;
    PixelUnit pixelUnit = PixelUnit::PX;
    if (GetType(env, jsObject) != napi_object) {
        return false;
    }
    auto parseField = [](napi_env env, napi_value jsObject, const char* fieldName, auto& field,
        const auto& defValue, uint32_t& data) -> bool {
        if (!ParseJsValueOrGetDefault(jsObject, env, fieldName, data, defValue)) {
            TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert object to %{public}s", fieldName);
            return false;
        }
        field = data;
        return true;
    };

    if (!parseField(env, jsObject, "maxWidth", windowLimits.maxWidth_, defaultValue, data)) {
        return false;
    }
    if (!parseField(env, jsObject, "minWidth", windowLimits.minWidth_, defaultValue, data)) {
        return false;
    }
    if (!parseField(env, jsObject, "maxHeight", windowLimits.maxHeight_, defaultValue, data)) {
        return false;
    }
    if (!parseField(env, jsObject, "minHeight", windowLimits.minHeight_, defaultValue, data)) {
        return false;
    }
    if (!ParseJsValueOrGetDefault(jsObject, env, "pixelUnit", pixelUnit, PixelUnit::PX)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert object to pixelUnit");
        return false;
    }
    windowLimits.pixelUnit_ = pixelUnit;
    return true;
}

bool JsWindow::ParseWindowAnchorInfo(napi_env env, napi_value jsObject, WindowAnchorInfo& windowAnchorInfo)
{
    int32_t data = 0;
    int32_t defaultValue = 0;
    WindowAnchor windowAnchor = WindowAnchor::TOP_START;
    if (GetType(env, jsObject) != napi_object) {
        return false;
    }
    if (!ParseJsValueOrGetDefault(jsObject, env, "anchorType", windowAnchor, WindowAnchor::TOP_START)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert object to anchorType");
        return false;
    }
    windowAnchorInfo.windowAnchor_ = windowAnchor;
    auto parseField = [](napi_env& env, const char* fieldName, int32_t& data, auto& field, auto& defValue,
        napi_value& jsObject) -> bool {
        if (!ParseJsValueOrGetDefault(jsObject, env, fieldName, data, defValue)) {
            TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert object to %{public}s", fieldName);
            return false;
        }
        field = data;
        return true;
    };

    if (!parseField(env, "offsetX", data, windowAnchorInfo.offsetX_, defaultValue, jsObject)) {
        return false;
    }
    if (!parseField(env, "offsetY", data, windowAnchorInfo.offsetY_, defaultValue, jsObject)) {
        return false;
    }
    return true;
}

bool JsWindow::ParseWindowAttachOptions(napi_env env, napi_value jsObject,
    WindowAnchorInfo::AttachOptions& subWindowAttachOptions)
{
    if (GetType(env, jsObject) != napi_object) {
        return false;
    }
    auto parseField = [](napi_env& env, const char* fieldName, auto& data, auto& field, const auto& defValue,
            napi_value& jsObject) -> bool {
        if (!ParseJsValueOrGetDefault(jsObject, env, fieldName, data, defValue)) {
            TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert object to %{public}s", fieldName);
            return false;
        }
        field = data;
        return true;
    };

    std::string data = "";
    std::string defaultValue = "";
    if (!parseField(env, "currentLayoutMode", data, subWindowAttachOptions.currentLayoutMode, defaultValue, jsObject)) {
        return false;
    }

    const bool defaultBoolValue = false;
    bool boolData = false;
    if (!parseField(env, "isIntersectedHeightLimit", boolData, subWindowAttachOptions.isIntersectedHeightLimit,
        defaultBoolValue, jsObject)) {
        return false;
    }

    boolData = defaultBoolValue;
    if (!parseField(env, "isIntersectedWidthLimit", boolData, subWindowAttachOptions.isIntersectedWidthLimit,
        defaultBoolValue, jsObject)) {
        return false;
    }

    return true;
}


static NapiAsyncTask::ExecuteCallback GetEnableDragExecuteCallback(bool enableDrag,
    const wptr<Window>& weakToken, const std::shared_ptr<WmErrorCode>& errCodePtr,
    const std::shared_ptr<std::string>& errMsgPtr)
{
    NapiAsyncTask::ExecuteCallback execute = [weakToken, enableDrag, errCodePtr, errMsgPtr] {
        if (errCodePtr == nullptr) {
            return;
        }
        auto window = weakToken.promote();
        if (window == nullptr) {
            *errCodePtr = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            return;
        }
        if (WindowHelper::IsInputWindow(window->GetType())) {
            TLOGE(WmsLogTag::WMS_LAYOUT, "is not allowed since input window");
            *errCodePtr = WmErrorCode::WM_ERROR_INVALID_CALLING;
            return;
        }
        std::string errMsg;
        *errCodePtr = WM_JS_TO_ERROR_CODE_MAP.at(window->EnableDrag(enableDrag, errMsg));
        if (errMsgPtr != nullptr) {
            *errMsgPtr = errMsg;
        }
        TLOGNI(WmsLogTag::WMS_LAYOUT, "Window [%{public}u, %{public}s] set enable drag end",
            window->GetWindowId(), window->GetWindowName().c_str());
    };
    return execute;
}

static NapiAsyncTask::CompleteCallback GetEnableDragCompleteCallback(
    const std::shared_ptr<WmErrorCode>& errCodePtr, const std::shared_ptr<std::string>& errMsgPtr)
{
    NapiAsyncTask::CompleteCallback complete = [errCodePtr, errMsgPtr](napi_env env, NapiAsyncTask& task, int32_t status) {
        if (errCodePtr == nullptr) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.enableDrag", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task.Reject(env,
                JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY, "Set enable drag failed."));
            return;
        }
        TLOGNI(WmsLogTag::WMS_LAYOUT, "OnEnableDrag: ret: %{public}u", *errCodePtr);
        if (*errCodePtr == WmErrorCode::WM_OK) {
            task.Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.enableDrag", *errCodePtr);
            std::string errorMsg = "[window][enableDrag]msg: Set enable drag failed.";
            if (errMsgPtr != nullptr && !errMsgPtr->empty()) {
                errorMsg += ": " + *errMsgPtr;
            }
            task.Reject(env, JsErrUtils::CreateJsError(env, *errCodePtr, errorMsg));
        }
    };
    return complete;
}

napi_value JsWindow::OnEnableDrag(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argv[INDEX_ZERO] == nullptr) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.enableDrag", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][enableDrag]msg: The number of parameters is invalid");
    }

    bool enableDrag = false;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], enableDrag)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to enableDrag");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.enableDrag", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][enableDrag]msg: Failed to convert parameter to enableDrag");
    }
    std::shared_ptr<WmErrorCode> errCodePtr = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    std::shared_ptr<std::string> errMsgPtr = std::make_shared<std::string>();
    NapiAsyncTask::ExecuteCallback execute =
        GetEnableDragExecuteCallback(enableDrag, wptr<Window>(windowToken_), errCodePtr, errMsgPtr);
    NapiAsyncTask::CompleteCallback complete = GetEnableDragCompleteCallback(errCodePtr, errMsgPtr);

    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnEnableDrag",
        env, CreateAsyncTaskWithLastParam(env, nullptr, std::move(execute), std::move(complete), &result));
    return result;
}

/** @note @window.layout */
napi_value JsWindow::OnSetWindowLimits(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argv[INDEX_ZERO] == nullptr) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowLimits",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowLimits]msg: The number of parameters is invalid");
    }
    WindowLimits windowLimits;
    if (!ParseWindowLimits(env, argv[INDEX_ZERO], windowLimits)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to windowLimits");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowLimits",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowLimits]msg: Failed to convert parameter to windowLimits");
    }
    if (windowLimits.maxWidth_ < 0 || windowLimits.maxHeight_ < 0 ||
        windowLimits.minWidth_ < 0 || windowLimits.minHeight_ < 0) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Width or height should be greater than or equal to 0");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowLimits",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowLimits]msg: Width or height should be greater than or equal to 0");
    }
    size_t lastParamIndex = INDEX_ONE;
    bool isForcible = false;
    if (argc >= 2 && argv[INDEX_ONE] != nullptr && GetType(env, argv[INDEX_ONE]) == napi_boolean) { // 2:params num
        lastParamIndex = INDEX_TWO;
        if (windowToken_ == nullptr) {
            TLOGE(WmsLogTag::WMS_LAYOUT, "window is nullptr");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowLimits",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setWindowLimits]msg: Window is nullptr");
        }
        if (!windowToken_->IsPhonePadOrPcWindow()) {
            TLOGE(WmsLogTag::WMS_LAYOUT, "device not support");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowLimits",
                WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT);
            return NapiThrowError(env, WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT,
                "[window][setWindowLimits]msg: Device not support");
        }
        if (!ConvertFromJsValue(env, argv[INDEX_ONE], isForcible)) {
            TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to isForcible");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowLimits",
                WmErrorCode::WM_ERROR_INVALID_PARAM);
            return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
                "[window][setWindowLimits]msg: Failed to convert parameter to isForcible");
        }
    }
    napi_value lastParam = (argc <= lastParamIndex) ? nullptr :
                            (GetType(env, argv[lastParamIndex]) == napi_function ? argv[lastParamIndex] : nullptr);
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, lastParam, &result);
    auto asyncTask = [windowToken = wptr<Window>(windowToken_), windowLimits, isForcible,
                      env, task = napiAsyncTask, where = __func__]() mutable {
        auto window = windowToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_LAYOUT, "%{public}s: window is nullptr", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowLimits",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setWindowLimits]msg: Window is nullptr"));
            return;
        }
        std::string errMsg;
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(window->SetWindowLimits(windowLimits, isForcible, errMsg));
        if (ret == WmErrorCode::WM_OK) {
            auto objValue = GetWindowLimitsAndConvertToJsValue(env, windowLimits);
            if (objValue == nullptr) {
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowLimits",
                    WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
                task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    "[window][setWindowLimits]msg: Failed"));
            } else {
                task->Resolve(env, objValue);
            }
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowLimits", ret);
            std::string errorMsg = "[window][setWindowLimits]msg: Failed";
            APPEND_ERROR_MESSAGE(errorMsg, errMsg);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, errorMsg));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetWindowLimits") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowLimits",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setWindowLimits]msg: Failed to send event"));
    }
    return result;
}

/** @note @window.layout */
napi_value JsWindow::OnGetWindowLimits(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc > 1) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowLimits", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getWindowLimits]msg: The number of parameters is invalid");
    }

    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "window is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowLimits", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowLimits]msg: Window is nullptr");
    }
    WindowLimits windowLimits;
    std::string errMsg;
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->GetWindowLimits(windowLimits, false, errMsg));
    if (ret != WmErrorCode::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowLimits", ret);
        std::string errorMsg = "[window][getWindowLimits]msg: Failed";
        APPEND_ERROR_MESSAGE(errorMsg, errMsg);
        return NapiThrowError(env, ret, errorMsg);
    }
    auto objValue = GetWindowLimitsAndConvertToJsValue(env, windowLimits);
    TLOGI(WmsLogTag::WMS_LAYOUT, "Window [%{public}u, %{public}s] get window limits end",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str());
    if (objValue != nullptr) {
        return objValue;
    } else {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowLimits", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY, "[window][getWindowLimits]msg: Failed");
    }
}

/** @note @window.layout */
napi_value JsWindow::OnGetWindowLimitsVP(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc > 1) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowLimitsVP", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getWindowLimitsVP]msg: Argc is invalid");
    }

    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "window is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowLimitsVP", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowLimitsVP]msg: Window is nullptr");
    }
    WindowLimits windowLimits;
    std::string errMsg;
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->GetWindowLimits(windowLimits, true, errMsg));
    if (ret != WmErrorCode::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowLimitsVP", ret);
        std::string errorMsg = "[window][getWindowLimitsVP]msg: Failed";
        APPEND_ERROR_MESSAGE(errorMsg, errMsg);
        return NapiThrowError(env, ret, errorMsg);
    }
    auto objValue = GetWindowLimitsAndConvertToJsValue(env, windowLimits);
    TLOGI(WmsLogTag::WMS_LAYOUT, "Id: %{public}u, name: %{public}s, getWindowLimitsVP end",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str());
    if (objValue != nullptr) {
        return objValue;
    } else {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowLimitsVP", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY, "[window][getWindowLimitsVP]msg: Nullptr");
    }
}

void JsWindow::CleanUpCallbackReferences(napi_env env, napi_ref sizeChangeCallbackRef,
    napi_ref statusChangeCallbackRef)
{
    if (sizeChangeCallbackRef) {
        napi_delete_reference(env, sizeChangeCallbackRef);
    }
    if (statusChangeCallbackRef) {
        napi_delete_reference(env, statusChangeCallbackRef);
    }
}

WmErrorCode JsWindow::RegisterParentWindowCallback(napi_env env, napi_ref callbackRef,
    const char* callbackName)
{
    if (callbackRef == nullptr) {
        return WmErrorCode::WM_OK; // No callback to register is not an error
    }

    napi_value callback = nullptr;
    napi_get_reference_value(env, callbackRef, &callback);
    if (callback == nullptr) {
        return WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
    }

    std::string errMsg;
    WmErrorCode ret = registerManager_->RegisterListener(windowToken_,
        callbackName, CaseType::CASE_WINDOW, env, callback, errMsg, nullptr);
    return ret;
}

/** @note @window.layout */
napi_value JsWindow::OnAttachToParentWindow(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (!Permission::IsSystemCalling()) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "permission denied!");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP,
            "[window][attachToParentWindow]msg: not system application");
    }
    WindowAnchorInfo acceptAnchorInfo = {true, true, WindowAnchor::TOP_START, 0, 0};
    if(argc > INDEX_ZERO && !ParseWindowAnchorInfo(env, argv[INDEX_ZERO], acceptAnchorInfo)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to anchorInfo");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.attachLayoutToParentWindow",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][attachLayoutToParentWindow]msg: Failed to convert parameter to anchorInfo");
    }
    WindowAnchorInfo::AttachOptions windowAttachOptions = {""};
    if (argc > INDEX_ONE && !ParseWindowAttachOptions(env, argv[INDEX_ONE], windowAttachOptions)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to windowAttachOptions");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.attachLayoutToParentWindow",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][attachLayoutToParentWindow]msg: Failed to convert parameter to attachOptions");
    }
    napi_value sizeChangeCallback = nullptr;
    napi_status sizeStatus = napi_get_named_property(env, argv[INDEX_ONE], "parentWindowSizeChangeCallback",
        &sizeChangeCallback);
    if (sizeStatus != napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.attachLayoutToParentWindow",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
                "[window][attachLayoutToParentWindow]msg: Failed to convert parameter to sizeChangeCallback");
    }
    napi_value statusChangeCallback = nullptr;
    napi_status statusChange = napi_get_named_property(env, argv[INDEX_ONE], "parentWindowStatusChangeCallback",
        &statusChangeCallback);
    if(statusChange != napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.attachLayoutToParentWindow",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
                "[window][attachLayoutToParentWindow]msg: Failed to convert parameter to statusChangeCallback");
    }
    const char* const where = __func__;
    napi_value result = nullptr;
    std::shared_ptr napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    acceptAnchorInfo.attachOptions.currentLayoutMode = windowAttachOptions.currentLayoutMode;
    acceptAnchorInfo.attachOptions.isIntersectedHeightLimit = windowAttachOptions.isIntersectedHeightLimit;
    acceptAnchorInfo.attachOptions.isIntersectedWidthLimit = windowAttachOptions.isIntersectedWidthLimit;
    acceptAnchorInfo.isFromAttachOrDetach_ = true;
    TLOGI(WmsLogTag::WMS_LAYOUT, "windowAnchorInfo %{public}d, offsetX:%{public}d, offsetY:%{public}d, "
        "currentLayoutMode:%{public}s, isIntersectedHeightLimit:%{public}d, isIntersectedWidthLimit:%{public}d",
        acceptAnchorInfo.windowAnchor_, acceptAnchorInfo.offsetX_, acceptAnchorInfo.offsetY_,
        acceptAnchorInfo.attachOptions.currentLayoutMode.c_str(),
        acceptAnchorInfo.attachOptions.isIntersectedHeightLimit,
        acceptAnchorInfo.attachOptions.isIntersectedWidthLimit);
    napi_ref sizeChangeCallbackRef = nullptr;
    if (sizeChangeCallback != nullptr) {
        napi_valuetype valueType;
        napi_typeof(env, sizeChangeCallback, &valueType);
        if (valueType == napi_function) {
            napi_create_reference(env, sizeChangeCallback, 1, &sizeChangeCallbackRef);
        }
    }
    napi_ref statusChangeCallbackRef = nullptr;
    if (statusChangeCallback != nullptr) {
        napi_valuetype valueType;
        napi_typeof(env, statusChangeCallback, &valueType);
        if (valueType == napi_function) {
            napi_create_reference(env, statusChangeCallback, 1, &statusChangeCallbackRef);
        }
    }
    auto asyncTask = [this, weakToken = wptr(windowToken_), task = napiAsyncTask, env, acceptAnchorInfo, where,
        sizeChangeCallbackRef, statusChangeCallbackRef]() {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGE(WmsLogTag::WMS_LAYOUT, "%{public}s window is nullptr", where);
            CleanUpCallbackReferences(env, sizeChangeCallbackRef, statusChangeCallbackRef);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.attachLayoutToParentWindow",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][attachLayoutToParentWindow]msg: Window is nullptr."));
            return;
        }
        WmErrorCode registerSizeChangeRet =
            RegisterParentWindowCallback(env, sizeChangeCallbackRef, "parentWindowSizeChange");
        if (registerSizeChangeRet != WmErrorCode::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.attachLayoutToParentWindow", registerSizeChangeRet);
            task->Reject(env,JsErrUtils::CreateJsError(env, registerSizeChangeRet,
                "[window][attachLayoutToParentWindow]msg: Failed to register size change callback listener."));
        }
        WmErrorCode registerStatusChangeRet =
            RegisterParentWindowCallback(env, statusChangeCallbackRef, "parentWindowStatusChange");
        if (registerStatusChangeRet != WmErrorCode::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.attachLayoutToParentWindow", registerStatusChangeRet);
            task->Reject(env,JsErrUtils::CreateJsError(env, registerStatusChangeRet,
                "[window][attachLayoutToParentWindow]msg: Failed to register status change callback listener."));
        }
        CleanUpCallbackReferences(env, sizeChangeCallbackRef, statusChangeCallbackRef);

        if (!WindowHelper::IsSubWindow(window->GetType())) {
            TLOGE(WmsLogTag::WMS_LAYOUT, "%{public}s only sub window is valid", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.attachLayoutToParentWindow",
                WmErrorCode::WM_ERROR_INVALID_CALLING);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
                "[window][attachLayoutToParentWindow]msg: Only sub window is valid."));
            return;
        }

        std::string errMsg;
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(window->SetWindowAnchorInfo(acceptAnchorInfo, errMsg));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            TLOGI(WmsLogTag::WMS_LAYOUT, "%{public}s failed, ret %{public}d", where, ret);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.attachLayoutToParentWindow", ret);
            std::string errorMsg = "[window][attachLayoutToParentWindow]msg: attach window anchor failed";
            APPEND_ERROR_MESSAGE(errorMsg, errMsg);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, errorMsg));
        }
    };
    napi_status status = napi_send_event(env, asyncTask, napi_eprio_high, "attachLayoutToParentWindow");
    if (status != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.attachLayoutToParentWindow",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        CleanUpCallbackReferences(env, sizeChangeCallbackRef, statusChangeCallbackRef);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][attachLayoutToParentWindow]msg: Send event failed."));
    }
    return result;
}


/** @note @window.layout */
napi_value JsWindow::OnDetachLayoutToParentWindow(napi_env env, napi_callback_info info)
{
    WindowAnchorInfo acceptAnchorInfo = {false, false, WindowAnchor::TOP_START, 0, 0};
    acceptAnchorInfo.attachOptions.currentLayoutMode = "";
    acceptAnchorInfo.isFromAttachOrDetach_ = true;
    const char* const where = __func__;
    napi_value result = nullptr;
    std::shared_ptr napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    std::string errMsg;
    registerManager_->UnregisterListener(windowToken_, "parentWindowSizeChange", CaseType::CASE_WINDOW, env,
            nullptr, errMsg);
    registerManager_->UnregisterListener(windowToken_, "parentWindowStatusChange", CaseType::CASE_WINDOW, env,
            nullptr, errMsg);
    auto asyncTask = [weakToken = wptr(windowToken_), task = napiAsyncTask, env, acceptAnchorInfo, where] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGI(WmsLogTag::WMS_LAYOUT, "%{public}s window is nullptr", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.detachLayoutToParentWindow",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][detachLayoutToParentWindow]msg: The window is not created or destroyed."));
            return;
        }
        if (!WindowHelper::IsSubWindow(window->GetType())) {
            TLOGI(WmsLogTag::WMS_LAYOUT, "%{public}s only sub window is valid", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.detachLayoutToParentWindow",
                WmErrorCode::WM_ERROR_INVALID_CALLING);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
                "[window][detachLayoutToParentWindow]msg: Only sub window is valid."));
            return;
        }
        std::string errMsg;
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(window->SetWindowAnchorInfo(acceptAnchorInfo, errMsg));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            TLOGI(WmsLogTag::WMS_LAYOUT, "%{public}s failed, ret %{public}d", where, ret);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.detachLayoutToParentWindow", ret);
            std::string errorMsg = "[window][detachLayoutToParentWindow]msg: attach window anchor failed";
            APPEND_ERROR_MESSAGE(errorMsg, errMsg);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, errorMsg));
        }
    };
    napi_status status = napi_send_event(env, asyncTask, napi_eprio_high, "detachLayoutToParentWindow");
    if (status != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.detachLayoutToParentWindow",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][detachLayoutToParentWindow]msg: Send event failed."));
    }
    return result;
}

napi_value JsWindow::OnSetWindowDecorVisible(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) {
        TLOGE(WmsLogTag::WMS_DECOR, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowDecorVisible.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowDecorVisible]msg: Mandatory parameters are left unspecified.");
    }
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_DECOR, "WindowToken is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowDecorVisible.error",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setWindowDecorVisible]msg: WindowToken is nullptr.");
    }
    bool isVisible = true;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], isVisible)) {
        TLOGE(WmsLogTag::WMS_DECOR, "Failed to convert parameter to isVisible");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowDecorVisible.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowDecorVisible]msg: Failed to convert parameter to isVisible.");
    }
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SetDecorVisible(isVisible));
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_DECOR, "Window decor set visible failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowDecorVisible.error", ret);
        return NapiThrowError(env, ret,
            "[window][setWindowDecorVisible]msg: Window decor set visible failed.");
    }
    TLOGI(WmsLogTag::WMS_DECOR, "Window [%{public}u, %{public}s] end",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str());
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnGetWindowDecorVisible(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_DECOR, "window is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowDecorVisible.error", 
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowDecorVisible]msg: WindowToken is nullptr.");
    }
    bool isVisible = false;
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->GetDecorVisible(isVisible));
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_DECOR, "Get window decor visibility failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowDecorVisible.error", ret);
        return NapiThrowError(env, ret,
            "[window][getWindowDecorVisible]msg: Get window decor visibility failed.");
    }
    TLOGI(WmsLogTag::WMS_DECOR, "end, window [%{public}u, %{public}s] isVisible=%{public}d",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(), isVisible);
    return CreateJsValue(env, isVisible);
}

napi_value JsWindow::OnSetWindowTitleMoveEnabled(napi_env env, napi_callback_info info)
{
    HISTOGRAM_BOOLEAN("ArkUI.window.setWindowTitleMoveEnabled", HISTOGRAM_BOOLEAN_COUNTS);
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != 1) {
        TLOGE(WmsLogTag::WMS_DECOR, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTitleMoveEnabled.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowTitleMoveEnabled]msg: Exactly one parameter is required.");
    }
    bool enable = true;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], enable)) {
        TLOGE(WmsLogTag::WMS_DECOR, "Failed to convert parameter to enable");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTitleMoveEnabled.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowTitleMoveEnabled]msg: Failed to convert parameter to enable.");
    }
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_DECOR, "windowToken is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTitleMoveEnabled.error",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setWindowTitleMoveEnabled]msg: WindowToken is nullptr. The window is not created or destroyed.");
    }
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SetWindowTitleMoveEnabled(enable));
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_DECOR, "Window set title move enable failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTitleMoveEnabled.error", ret);
        if (ret == WmErrorCode::WM_ERROR_INVALID_CALLING) {
            return NapiThrowError(env, ret,
                "[window][setWindowTitleMoveEnabled]msg: Invalid window type. "
                "Only main windows and subwindows are supported.");
        }
        return NapiThrowError(env, ret,
            "[window][setWindowTitleMoveEnabled]msg: Window set title move enable failed.");
    }
    TLOGI(WmsLogTag::WMS_DECOR, "Window [%{public}u, %{public}s] end",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str());
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnSetSubWindowModal(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1 || argc > 2) { // 1: the minimum param num  2: the maximum param num
        TLOGE(WmsLogTag::WMS_SUB, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSubWindowModal", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setSubWindowModal]msg: Argc is invalid");
    }
    bool isModal = false;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], isModal)) {
        TLOGE(WmsLogTag::WMS_SUB, "Failed to convert parameter to isModal");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSubWindowModal", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setSubWindowModal]msg: Failed to convert parameter to isModal");
    }
    ModalityType modalityType = ModalityType::WINDOW_MODALITY;
    ApiModalityType apiModalityType;
    if (argc == 2 && ConvertFromJsValue(env, argv[INDEX_ONE], apiModalityType)) { // 2: the param num
        if (!isModal) {
            TLOGE(WmsLogTag::WMS_SUB, "Normal subwindow not support modalityType");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSubWindowModal", WmErrorCode::WM_ERROR_INVALID_PARAM);
            return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
                "[window][setSubWindowModal]msg: Normal subwindow not support modalityType");
        }
        using T = std::underlying_type_t<ApiModalityType>;
        T type = static_cast<T>(apiModalityType);
        if (type >= static_cast<T>(ApiModalityType::BEGIN) &&
            type <= static_cast<T>(ApiModalityType::END)) {
            modalityType = JS_TO_NATIVE_MODALITY_TYPE_MAP.at(apiModalityType);
        } else {
            TLOGE(WmsLogTag::WMS_SUB, "Failed to convert parameter to modalityType");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSubWindowModal", WmErrorCode::WM_ERROR_INVALID_PARAM);
            return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
                "[window][setSubWindowModal]msg: Convert parameter to modality type failed");
        }
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    const char* const where = __func__;
    auto asyncTask = [where, weakToken = wptr<Window>(windowToken_), isModal, modalityType, env, task = napiAsyncTask] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_SUB, "%{public}s window is nullptr", where);
            WmErrorCode wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(WMError::WM_ERROR_NULLPTR);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSubWindowModal", wmErrorCode);
            task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode,
                WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::SET_SUB_WINDOW_MODAL,
                    WMError::WM_ERROR_NULLPTR)));
            return;
        }
        if (!WindowHelper::IsSubWindow(window->GetType())) {
            TLOGNE(WmsLogTag::WMS_SUB, "%{public}s invalid call, type:%{public}d",
                where, window->GetType());
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSubWindowModal",
                WmErrorCode::WM_ERROR_INVALID_CALLING);
            task->Reject(env, JsErrUtils::CreateJsError(env,
                WmErrorCode::WM_ERROR_INVALID_CALLING,
                WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::SET_SUB_WINDOW_MODAL,
                    WMError::WM_ERROR_INVALID_CALLING)));
            return;
        }
        WMError wmError = window->SetSubWindowModal(isModal, modalityType);
        if (wmError == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            WmErrorCode wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(wmError);
            TLOGNE(WmsLogTag::WMS_SUB, "%{public}s set failed, ret is %{public}d", where, wmErrorCode);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSubWindowModal", wmErrorCode);
            std::string errMsg = WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::SET_SUB_WINDOW_MODAL, wmError);
            task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode, errMsg));
            return;
        }
        TLOGNI(WmsLogTag::WMS_SUB,
            "%{public}s id:%{public}u, name:%{public}s, isModal:%{public}d, modalityType:%{public}hhu",
            where, window->GetWindowId(), window->GetWindowName().c_str(), isModal, modalityType);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetSubWindowModal") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSubWindowModal", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
                "[window][setSubWindowModal]msg: send event failed"));
    }
    return result;
}

static std::function<void()> GetFollowParentMultiScreenPolicyTask(const wptr<Window>& weakToken, bool enabled,
    napi_env env, std::shared_ptr<NapiAsyncTask>& napiAsyncTask)
{
    return [weakToken, enabled, env, task = napiAsyncTask] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_SUB, "OnSetFollowParentMultiScreenPolicy failed, window is null");
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setFollowParentMultiScreenPolicy",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env,
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY, "[window][setFollowParentMultiScreenPolicy]msg: Window is null"));
            return;
        }
        if (!WindowHelper::IsSubWindow(window->GetType())) {
            TLOGNE(WmsLogTag::WMS_SUB, "OnSetFollowParentMultiScreenPolicy invalid call, type:%{public}d",
                window->GetType());
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setFollowParentMultiScreenPolicy",
                WmErrorCode::WM_ERROR_INVALID_CALLING);
            task->Reject(env, JsErrUtils::CreateJsError(env,
                WmErrorCode::WM_ERROR_INVALID_CALLING,
                "[window][setFollowParentMultiScreenPolicy]msg: Invalid window type"));
            return;
        }
        std::string errMsg;
        WMError ret = window->SetFollowParentMultiScreenPolicy(enabled, errMsg);
        if (ret != WMError::WM_OK) {
            WmErrorCode wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(ret);
            TLOGNE(WmsLogTag::WMS_MAIN, "OnSetFollowParentMultiScreenPolicy failed, ret is %{public}d", wmErrorCode);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setFollowParentMultiScreenPolicy", wmErrorCode);
            std::string errorMsg = "[window][setFollowParentMultiScreenPolicy]msg: Set multi-screen simultaneous display failed.";
            APPEND_ERROR_MESSAGE(errorMsg, errMsg);
            task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode, errorMsg));
            return;
        }
        task->Resolve(env, NapiGetUndefined(env));
        TLOGNI(WmsLogTag::WMS_SUB, "OnSetFollowParentMultiScreenPolicy id:%{public}u, name:%{public}s, "
            "enabled:%{public}d", window->GetWindowId(), window->GetWindowName().c_str(), enabled);
    };
}

napi_value JsWindow::OnSetFollowParentMultiScreenPolicy(napi_env env, napi_callback_info info)
{
    size_t argc = ONE_PARAMS_SIZE;
    napi_value argv[ONE_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARG_COUNT_ONE) {
        TLOGE(WmsLogTag::WMS_SUB, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setFollowParentMultiScreenPolicy",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setFollowParentMultiScreenPolicy]msg: Thr number of parameters is invalid");
    }
    bool enabled = false;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], enabled)) {
        TLOGE(WmsLogTag::WMS_SUB, "Failed to convert parameter to enabled");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setFollowParentMultiScreenPolicy",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setFollowParentMultiScreenPolicy]msg: Failed to convert parameter to enabled");
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = GetFollowParentMultiScreenPolicyTask(wptr<Window>(windowToken_), enabled, env, napiAsyncTask);
    napi_status status = napi_send_event(env, asyncTask, napi_eprio_high, "OnSetFollowParentMultiScreenPolicy");
    if (status != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setFollowParentMultiScreenPolicy",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env,
            CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
            "[window][setFollowParentMultiScreenPolicy]msg: Failed send event"));
    }
    return result;
}

napi_value JsWindow::OnSetWindowTransitionAnimation(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_ANIMATION, "The window is not created or destroyed");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setWindowTransitionAnimation]msg: The window is not created or destroyed.");
    }
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->IsTransitionAnimationSupported());
    if (ret != WmErrorCode::WM_OK) {
        return NapiThrowError(env, ret);
    }
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARG_COUNT_TWO) {
        TLOGE(WmsLogTag::WMS_ANIMATION, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowTransitionAnimation]msg: Incorrect number of parameters. Expected 2.");
    }
    uint32_t type = 0;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], type) ||
        type >= static_cast<uint32_t>(WindowTransitionType::START)) {
        TLOGE(WmsLogTag::WMS_ANIMATION, "Failed to convert parameter to type");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
            "[window][setWindowTransitionAnimation]msg: Failed to convert parameter to type,");
    }
    TransitionAnimation animation;
    WmErrorCode convertResult = WmErrorCode::WM_OK;
    if (!ConvertTransitionAnimationFromJsValue(env, argv[INDEX_ONE], animation, convertResult)) {
        TLOGE(WmsLogTag::WMS_ANIMATION, "Failed to convert parameter to animation");
        return NapiThrowError(env, convertResult,
            "[window][setWindowTransitionAnimation]msg: Failed to convert parameter to animation,");
    }
    const char* const where = __func__;
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), task = napiAsyncTask, env, type, animation, where] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            task->Reject(env, CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
                "[window][setWindowTransitionAnimation]msg: The window is not created or destroyed."));
            return;
        }
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(window->SetWindowTransitionAnimation(
            static_cast<WindowTransitionType>(type), animation));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            TLOGNE(WmsLogTag::WMS_ANIMATION, "%{public}s set failed, ret is %{public}d", where, ret);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret,
                "[window][setWindowTransitionAnimation]msg: Set window transition animation failed."));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetWindowTransitionAnimation") != napi_status::napi_ok) {
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setWindowTransitionAnimation]msg: Send event failed."));
    }
    return result;
}

napi_value JsWindow::OnGetWindowTransitionAnimation(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ANIMATION, "[NAPI]");
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_ANIMATION, "The window is not created or destroyed");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowTransitionAnimation]msg: The window is not created or destroyed.");
    }
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->IsTransitionAnimationSupported());
    if (ret != WmErrorCode::WM_OK) {
        return NapiThrowError(env, ret,
            "[window][getWindowTransitionAnimation]msg: Transition animation is not enable.");
    }
    size_t argc = ONE_PARAMS_SIZE;
    napi_value argv[ONE_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARG_COUNT_ONE) {
        TLOGE(WmsLogTag::WMS_ANIMATION, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getWindowTransitionAnimation]msg: Exactly one parameter is required.");
    }
    WindowTransitionType type = WindowTransitionType::DESTROY;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], type) || type >= WindowTransitionType::START) {
        TLOGE(WmsLogTag::WMS_ANIMATION, "Failed to convert parameter to type");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][getWindowTransitionAnimation]msg: Failed to convert parameter to type.");
    }
    napi_value result = ConvertTransitionAnimationToJsValue(env, windowToken_->GetWindowTransitionAnimation(type));
    if (result != nullptr) {
        return result;
    }
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnSetWindowDecorHeight(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) {
        TLOGE(WmsLogTag::WMS_DECOR, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowDecorHeight.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowDecorHeight]msg: Mandatory parameters are left unspecified.");
    }
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_DECOR, "WindowToken is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowDecorHeight.error",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setWindowDecorHeight]msg: WindowToken is nullptr. The window is not created or destroyed.");
    }
    int32_t height = 0;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], height)) {
        TLOGE(WmsLogTag::WMS_DECOR, "Failed to convert parameter to height");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowDecorHeight.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowDecorHeight]msg: Failed to convert parameter to height.");
    }

    if (height < MIN_DECOR_HEIGHT || height > MAX_DECOR_HEIGHT) {
        TLOGE(WmsLogTag::WMS_DECOR, "height should greater than 37 or smaller than 112");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowDecorHeight.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowDecorHeight]msg: Height should greater than 37 or smaller than 112.");
    }

    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SetDecorHeight(height));
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_DECOR, "Set window decor height failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowDecorHeight.error", ret);
        return NapiThrowError(env, ret,
            "[window][setWindowDecorHeight]msg: Set window decor height failed.");
    }
    TLOGI(WmsLogTag::WMS_DECOR, "end, window [%{public}u, %{public}s] height=%{public}d",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(), height);
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnGetWindowDecorHeight(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_DECOR, "window is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowDecorHeight.error",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowDecorHeight]msg: Window is nullptr. The window is not created or destroyed.");
    }
    int32_t height = 0;
    WMError ret = windowToken_->GetDecorHeight(height);
    if (ret != WMError::WM_OK) {
        if (ret == WMError::WM_ERROR_DEVICE_NOT_SUPPORT) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowDecorHeight.error",
                WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT);
            return NapiThrowError(env, WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT,
                "[window][getWindowDecorHeight]msg: Device not support.");
        }
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowDecorHeight.error",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowDecorHeight]msg: Get window decor height failed.");
    }
    TLOGI(WmsLogTag::WMS_DECOR, "end, window [%{public}u, %{public}s] height=%{public}d",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(), height);
    return CreateJsValue(env, height);
}

napi_value JsWindow::OnSetDecorButtonStyle(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_DECOR, "window is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDecorButtonStyle.error",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setDecorButtonStyle]msg: Window is nullptr. The window is not created or destroyed.");
    }
    if (windowToken_->IsPadAndNotFreeMultiWindowCompatibleMode()) {
        TLOGE(WmsLogTag::WMS_DECOR, "This is PcAppInPad, not support");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDecorButtonStyle.error",
            WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT);
        return NapiGetUndefined(env);
    }
    if (!windowToken_->IsPcOrPadFreeMultiWindowMode()) {
        TLOGE(WmsLogTag::WMS_DECOR, "device not support");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDecorButtonStyle.error",
            WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT,
            "[window][setDecorButtonStyle]msg: Device not support.");
    }
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != 1) {
        TLOGE(WmsLogTag::WMS_DECOR, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDecorButtonStyle.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setDecorButtonStyle]msg: Exactly one parameter is required.");
    }
    DecorButtonStyle decorButtonStyle;
    WMError res = windowToken_->GetDecorButtonStyle(decorButtonStyle);
    if (res == WMError::WM_ERROR_DEVICE_NOT_SUPPORT) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDecorButtonStyle.error",
            WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT,
            "[window][setDecorButtonStyle]msg: Device not support.");
    }
    if (res != WMError::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDecorButtonStyle.error",
            WmErrorCode::WM_ERROR_INVALID_CALLING);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][setDecorButtonStyle]msg: Called by invalid window type.");
    }
    if (argv[INDEX_ZERO] == nullptr || !ConvertDecorButtonStyleFromJs(env, argv[INDEX_ZERO], decorButtonStyle)) {
        TLOGE(WmsLogTag::WMS_DECOR, "Argc is invalid");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDecorButtonStyle.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setDecorButtonStyle]msg: Argc is invalid.");
    }
    if (!WindowHelper::CheckButtonStyleValid(decorButtonStyle)) {
        TLOGE(WmsLogTag::WMS_DECOR, "out of range params");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDecorButtonStyle.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setDecorButtonStyle]msg: Out of range params.");
    }
    WMError errCode = windowToken_->SetDecorButtonStyle(decorButtonStyle);
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(errCode);
    if (ret != WmErrorCode::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDecorButtonStyle.error", ret);
        if (ret == WmErrorCode::WM_ERROR_INVALID_CALLING) {
            return NapiThrowError(env, ret, "[window][setWindowTitleMoveEnabled]msg: Invalid window type. "
                "Only main windows and subwindows are supported.");
        }
        return NapiThrowError(env, ret, "[window][setDecorButtonStyle]msg: Set decorButtonStyle failed.");
    }
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnGetDecorButtonStyle(napi_env env, napi_callback_info info)
{
    HISTOGRAM_BOOLEAN("ArkUI.window.getDecorButtonStyle", HISTOGRAM_BOOLEAN_COUNTS);
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_DECOR, "window is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getDecorButtonStyle.error",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getDecorButtonStyle]msg: Window is nullptr. The window is not created or destroyed.");
    }
    if (windowToken_->IsPadAndNotFreeMultiWindowCompatibleMode()) {
        TLOGE(WmsLogTag::WMS_DECOR, "This is PcAppInPad, not support");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getDecorButtonStyle.error",
            WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT);
        return NapiGetUndefined(env);
    }
    if (!windowToken_->IsPcOrPadFreeMultiWindowMode()) {
        TLOGE(WmsLogTag::WMS_DECOR, "device not support");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getDecorButtonStyle.error",
            WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT,
            "[window][setDecorButtonStyle]msg: Device not support.");
    }
    DecorButtonStyle decorButtonStyle;
    WMError errCode = windowToken_->GetDecorButtonStyle(decorButtonStyle);
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(errCode);
    if (ret != WmErrorCode::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getDecorButtonStyle.error", ret);
        if (ret == WmErrorCode::WM_ERROR_INVALID_CALLING) {
            return NapiThrowError(env, ret, "[window][getDecorButtonStyle]msg: Invalid window type. "
                "Only main windows and subwindows are supported.");
        }
        return NapiThrowError(env, ret);
    }
    auto jsDecorButtonStyle = CreateJsDecorButtonStyleObj(env, decorButtonStyle);
    if (jsDecorButtonStyle == nullptr) {
        TLOGE(WmsLogTag::WMS_DECOR, "decorButtonStyle format failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getDecorButtonStyle.error",
            WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY,
            "[window][getDecorButtonStyle]msg: DecorButtonStyle format failed.");
    }
    return jsDecorButtonStyle;
}

napi_value JsWindow::OnGetTitleButtonRect(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_DECOR, "window is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getTitleButtonRect.error",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getTitleButtonRect]msg: Window is nullptr. The window is not created or destroyed.");
    }
    TitleButtonRect titleButtonRect;
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->GetTitleButtonArea(titleButtonRect));
    if (ret != WmErrorCode::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getTitleButtonRect.error", ret);
        return NapiThrowError(env, ret, "[window][getTitleButtonRect]msg: Get titleButtonRect failed.");
    }
    TLOGI(WmsLogTag::WMS_DECOR, "Window [%{public}u, %{public}s] end",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str());
    napi_value TitleButtonAreaObj = ConvertTitleButtonAreaToJsValue(env, titleButtonRect);
    if (TitleButtonAreaObj == nullptr) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getTitleButtonRect.error",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getTitleButtonRect]msg: TitleButtonRect convert Failed.");
    }
    return TitleButtonAreaObj;
}

napi_value JsWindow::OnSetWindowContainerColor(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != 2) {  // 2: params num
        TLOGE(WmsLogTag::WMS_DECOR, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowContainerColor",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowContainerColor]msg: Mandatory parameters are left unspecified");
    }
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_DECOR, "WindowToken_ is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowContainerColor",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setWindowContainerColor]msg: The window is not created or destroyed");
    }
    std::string activeColor;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], activeColor)) {
        TLOGE(WmsLogTag::WMS_DECOR, "Failed to convert parameter to window container activeColor");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowContainerColor",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowContainerColor]msg: Failed to convert parameter to activeColor");
    }
    std::string inactiveColor;
    if (!ConvertFromJsValue(env, argv[INDEX_ONE], inactiveColor)) {
        TLOGE(WmsLogTag::WMS_DECOR, "Failed to convert parameter to window container inactiveColor");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowContainerColor",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowContainerColor]msg: Failed to convert parameter to inactiveColor");
    }
    WMError errCode = windowToken_->SetWindowContainerColor(activeColor, inactiveColor);
    TLOGI(WmsLogTag::WMS_DECOR, "winId: %{public}u set activeColor: %{public}s, inactiveColor: %{public}s"
        ", result: %{public}d", windowToken_->GetWindowId(), activeColor.c_str(), inactiveColor.c_str(), errCode);
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(errCode);
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_DECOR, "set window container color failed!");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowContainerColor", ret);
        return NapiThrowError(env, ret, "[window][setWindowContainerColor]");
    }
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnSetWindowContainerModalColor(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARG_COUNT_TWO) {
        TLOGE(WmsLogTag::WMS_DECOR, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowContainerModalColor",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_DECOR, "WindowToken_ is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowContainerModalColor",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setWindowContainerModalColor]msg: invalid window");
    }
    std::string activeColor;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], activeColor)) {
        TLOGE(WmsLogTag::WMS_DECOR, "Failed to convert parameter to window container activeColor");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowContainerModalColor",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    std::string inactiveColor;
    if (!ConvertFromJsValue(env, argv[INDEX_ONE], inactiveColor)) {
        TLOGE(WmsLogTag::WMS_DECOR, "Failed to convert parameter to window container inactiveColor");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowContainerModalColor",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    WMError errCode = windowToken_->SetWindowContainerModalColor(activeColor, inactiveColor);
    TLOGI(WmsLogTag::WMS_DECOR, "Window [%{public}u, %{public}s] set activeColor: %{public}s,"
        " inactiveColor: %{public}s, result: %{public}d", windowToken_->GetWindowId(),
        windowToken_->GetWindowName().c_str(), activeColor.c_str(), inactiveColor.c_str(), errCode);
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(errCode);
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_DECOR, "set window container color failed!");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowContainerModalColor", ret);
        return NapiThrowError(env, ret, "[window][setWindowContainerModalColor]msg: set container modal color failed");
    }
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnSetTitleButtonVisible(napi_env env, napi_callback_info info)
{
    HISTOGRAM_BOOLEAN("ArkUI.window.setTitleButtonVisible", HISTOGRAM_BOOLEAN_COUNTS);
    if (!Permission::IsSystemCalling()) {
        TLOGE(WmsLogTag::WMS_DECOR, "set title button visible permission denied!");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTitleButtonVisible.error",
            WmErrorCode::WM_ERROR_NOT_SYSTEM_APP);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP);
    }
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 3) { // 3: params num
        TLOGE(WmsLogTag::WMS_DECOR, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTitleButtonVisible.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    bool isMaximizeVisible = true;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], isMaximizeVisible)) {
        TLOGE(WmsLogTag::WMS_DECOR, "Failed to convert parameter to isMaximizeVisible");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTitleButtonVisible.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    bool isMinimizeVisible = true;
    if (!ConvertFromJsValue(env, argv[INDEX_ONE], isMinimizeVisible)) {
        TLOGE(WmsLogTag::WMS_DECOR, "Failed to convert parameter to isMinimizeVisible");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTitleButtonVisible.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    bool isSplitVisible = true;
    if (!ConvertFromJsValue(env, argv[INDEX_TWO], isSplitVisible)) {
        TLOGE(WmsLogTag::WMS_DECOR, "Failed to convert parameter to isSplitVisible");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTitleButtonVisible.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    bool isCloseVisible = true;
    if (argc >= FOUR_PARAMS_SIZE && !ConvertFromJsValue(env, argv[INDEX_THREE], isCloseVisible)) {
        TLOGE(WmsLogTag::WMS_DECOR, "Failed to convert parameter to isCloseVisible");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTitleButtonVisible.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_DECOR, "WindowToken is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTitleButtonVisible.error",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setTitleButtonVisible]msg: WindowToken is nullptr");
    }
    WMError errCode = windowToken_->SetTitleButtonVisible(isMaximizeVisible, isMinimizeVisible, isSplitVisible,
        isCloseVisible);
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(errCode);
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_DECOR, "set title button visible failed!");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setTitleButtonVisible.error", ret);
        return NapiThrowError(env, ret);
    }
    TLOGI(WmsLogTag::WMS_DECOR,
        "Window [%{public}u, %{public}s] end [%{public}d, %{public}d, %{public}d, %{public}d]",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(), isMaximizeVisible, isMinimizeVisible,
        isSplitVisible, isCloseVisible);
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnSetWindowTitleButtonVisible(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 2) { // 2: min params num
        TLOGE(WmsLogTag::WMS_DECOR, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTitleButtonVisible.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowTitleButtonVisible]msg: Mandatory parameters are left unspecified.");
    }
    bool isMaximizeVisible = true;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], isMaximizeVisible)) {
        TLOGE(WmsLogTag::WMS_DECOR, "Failed to convert parameter to isMaximizeVisible");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTitleButtonVisible.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowTitleButtonVisible]msg: Failed to convert parameter to isMaximizeVisible.");
    }
    bool isMinimizeVisible = true;
    if (!ConvertFromJsValue(env, argv[INDEX_ONE], isMinimizeVisible)) {
        TLOGE(WmsLogTag::WMS_DECOR, "Failed to convert parameter to isMinimizeVisible");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTitleButtonVisible.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowTitleButtonVisible]msg: Failed to convert parameter to isMinimizeVisible.");
    }
    bool isCloseVisible = true;
    if (argc > 2 && !ConvertFromJsValue(env, argv[INDEX_TWO], isCloseVisible)) { // 2: min params num
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to convert parameter to isCloseVisible");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTitleButtonVisible.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowTitleButtonVisible]msg: Failed to convert parameter to isCloseVisible.");
    }
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_DECOR, "WindowToken is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTitleButtonVisible.error",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setWindowTitleButtonVisible]msg: WindowToken is nullptr. "
            "The window is not created or destroyed.");
    }
    WMError errCode = windowToken_->SetTitleButtonVisible(isMaximizeVisible, isMinimizeVisible, isMaximizeVisible,
        isCloseVisible);
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(errCode);
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_DECOR, "set title button visible failed!");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTitleButtonVisible.error", ret);
        if (ret == WmErrorCode::WM_ERROR_INVALID_CALLING) {
            return NapiThrowError(env, ret, "[window][setWindowTitleButtonVisible]msg: Invalid window type. "
                "Only main windows and subwindows with subwindowoptions.zlevelaboveparentloosened set to true "
                "are supported.");
        }
        return NapiThrowError(env, ret, "[window][setWindowTitleButtonVisible]msg: Set title button visible failed.");
    }
    TLOGI(WmsLogTag::WMS_DECOR, "Window [%{public}u, %{public}s] [%{public}d, %{public}d, %{public}d]",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(),
        isMaximizeVisible, isMinimizeVisible, isCloseVisible);
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnSetWindowTitle(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != 1) {
        TLOGW(WmsLogTag::WMS_DECOR, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTitle.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowTitle]msg: Exactly one parameter is required.");
    }
    std::string title;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], title)) {
        TLOGE(WmsLogTag::WMS_DECOR, "Failed to convert parameter to title");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTitle.error",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowTitle]msg: Failed to convert parameter to title.");
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    const char* const where = __func__;
    auto asyncTask = [windowToken = wptr<Window>(windowToken_), title, env, task = napiAsyncTask, where] {
        auto window = windowToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_DECOR, "%{public}s window is nullptr", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTitle.error",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setWindowTitle]msg: Window is nullptr."));
            return;
        }
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(window->SetWindowTitle(title));
        if (ret == WmErrorCode::WM_OK) {
            TLOGNI(WmsLogTag::WMS_DECOR, "%{public}s Window [%{public}u] end", where, window->GetWindowId());
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTitle.error", ret);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret,
                "[window][setWindowTitle]msg: Window set title failed."));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetWindowTitle") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowTitle.error",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setWindowTitle]msg: Send event failed."));
    }
    return result;
}

napi_value JsWindow::OnSetWindowMask(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) {
        TLOGE(WmsLogTag::WMS_PC, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowMask",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowMask]msg: Mandatory parameters are left unspecified");
    }
    if (!CheckWindowMaskParams(env, argv[INDEX_ZERO])) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowMask",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowMask]msg: Incorrect parameter types");
    }
    std::vector<std::vector<uint32_t>> windowMask;
    if (!GetWindowMaskFromJsValue(env, argv[INDEX_ZERO], windowMask)) {
        TLOGE(WmsLogTag::WMS_PC, "GetWindowMaskFromJsValue failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowMask",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowMask]msg: Incorrect parameter types");
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    const char* const where = __func__;
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), windowMask = std::move(windowMask), env,
        task = napiAsyncTask, where] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_PC, "%{public}s window is nullptr", where);
            WmErrorCode wmErrorCode = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowMask", wmErrorCode);
            task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode,
                "[window][setWindowMask]msg: The window is not created or destroyed"));
            return;
        }
        if (!WindowHelper::IsSubWindow(window->GetType()) &&
            !WindowHelper::IsAppFloatingWindow(window->GetType())) {
            WmErrorCode wmErrorCode = WmErrorCode::WM_ERROR_INVALID_CALLING;
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowMask", wmErrorCode);
            task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode, "[window][setWindowMask]msg: "
                "Invalid window type. Only subwindows and float windows are supported"));
            return;
        }
        WmErrorCode ret = ConvertErrorToCode(window->SetWindowMask(windowMask));
        if (ret != WmErrorCode::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowMask", ret);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, "[window][setWindowMask]"));
            TLOGNE(WmsLogTag::WMS_PC, "%{public}s Window [%{public}u, %{public}s]",
                where, window->GetWindowId(), window->GetWindowName().c_str());
            return;
        }
        task->Resolve(env, NapiGetUndefined(env));
        TLOGNI(WmsLogTag::WMS_PC, "%{public}s Window [%{public}u, %{public}s] end",
            where, window->GetWindowId(), window->GetWindowName().c_str());
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetWindowMask") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowMask",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setWindowMask]msg: Internal task error"));
    }
    return result;
}

static void SetWindowMaskWithAlphaAsyncTask(wptr<Window> weakToken,
    std::shared_ptr<uint8_t[]> maskData, const WindowMaskWithAlphaParams& params,
    napi_env env, std::shared_ptr<NapiAsyncTask> task)
{
    auto window = weakToken.promote();
    if (window == nullptr) {
        TLOGE(WmsLogTag::WMS_EVENT, "window is nullptr");
        task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setWindowMaskWithAlpha]msg: The window is not created or destroyed"));
        return;
    }
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(
        window->SetWindowMaskWithAlpha(maskData.get(), params.maskWidth, params.maskHeight));
    if (ret != WmErrorCode::WM_OK) {
        task->Reject(env, JsErrUtils::CreateJsError(env, ret, "[window][setWindowMaskWithAlpha]"));
        TLOGE(WmsLogTag::WMS_EVENT, "Window [%{public}u, %{public}s]",
            window->GetWindowId(), window->GetWindowName().c_str());
        return;
    }
    task->Resolve(env, NapiGetUndefined(env));
    TLOGI(WmsLogTag::WMS_EVENT, "Window [%{public}u, %{public}s] end",
        window->GetWindowId(), window->GetWindowName().c_str());
}

napi_value JsWindow::OnSetWindowMaskWithAlpha(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_EVENT, "windowToken is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setWindowMaskWithAlpha]msg: The window is not created or destroyed");
    }
    size_t argc = THREE_PARAMS_SIZE;
    napi_value argv[THREE_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);

    if (!WindowHelper::IsSubWindow(windowToken_->GetType()) &&
        !WindowHelper::IsAppFloatingWindow(windowToken_->GetType())) {
        TLOGE(WmsLogTag::WMS_EVENT, "Invalid window type: %{public}u", windowToken_->GetType());
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][setWindowMaskWithAlpha]msg: Only subwindows and float windows are supported");
    }

    WindowMaskWithAlphaParams params;
    WmErrorCode parseRet = ParseWindowMaskWithAlphaParams(env, argv, argc, params, windowToken_);
    if (parseRet != WmErrorCode::WM_OK) {
        return NapiThrowError(env, parseRet, "[window][setWindowMaskWithAlpha]msg: Invalid parameters");
    }

    std::shared_ptr<uint8_t[]> maskData(new (std::nothrow) uint8_t[params.byteLength]);
    if (maskData == nullptr) {
        TLOGE(WmsLogTag::WMS_EVENT, "allocate memory failed");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setWindowMaskWithAlpha]msg: allocate memory failed");
    }
    errno_t ret = memcpy_s(maskData.get(), params.byteLength, params.maskData, params.byteLength);
    if (ret != EOK) {
        TLOGE(WmsLogTag::WMS_EVENT, "memcpy_s failed, ret: %{public}d", ret);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setWindowMaskWithAlpha]msg: memcpy_s failed");
    }

    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), maskData, params, env, task = napiAsyncTask] {
        SetWindowMaskWithAlphaAsyncTask(weakToken, maskData, params, env, task);
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, __func__) != napi_status::napi_ok) {
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setWindowMaskWithAlpha]msg: Internal task error"));
    }
    return result;
}

napi_value JsWindow::OnClearWindowMask(napi_env env, napi_callback_info info)
{
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    const char* const where = __func__;
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), env, task = napiAsyncTask, where] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_PC, "%{public}s window is nullptr", where);
            WmErrorCode wmErrorCode = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.clearWindowMask", wmErrorCode);
            task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode,
                "[window][clearWindowMask]msg:invalid window"));
            return;
        }
        if (!WindowHelper::IsSubWindow(window->GetType()) &&
            !WindowHelper::IsAppFloatingWindow(window->GetType())) {
            WmErrorCode wmErrorCode = WmErrorCode::WM_ERROR_INVALID_CALLING;
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.clearWindowMask", wmErrorCode);
            task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode, "[window][clearWindowMask]msg: "
                "Invalid window type. Only subwindows and float windows are supported"));
            return;
        }
        WmErrorCode ret = ConvertErrorToCode(window->ClearWindowMask());
        if (ret != WmErrorCode::WM_OK) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.clearWindowMask", ret);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, "[window][clearWindowMask]msg: clear mask failed"));
            TLOGNE(WmsLogTag::WMS_PC, "%{public}s Window [%{public}u, %{public}s] clear window mask failed",
                where, window->GetWindowId(), window->GetWindowName().c_str());
            return;
        }
        task->Resolve(env, NapiGetUndefined(env));
        TLOGNI(WmsLogTag::WMS_PC, "%{public}s Window [%{public}u, %{public}s] end",
            where, window->GetWindowId(), window->GetWindowName().c_str());
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnClearWindowMask") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.clearWindowMask",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][clearWindowMask]msg: send event failed"));
    }
    return result;
}

bool JsWindow::CheckWindowMaskParams(napi_env env, napi_value jsObject)
{
    if (env == nullptr || jsObject == nullptr) {
        TLOGE(WmsLogTag::WMS_PC, "Env is nullptr or jsObject is nullptr");
        return false;
    }
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_PC, "windowToken is nullptr");
        return false;
    }
    uint32_t size = 0;
    napi_get_array_length(env, jsObject, &size);
    WindowLimits windowLimits;
    std::string errMsg;
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->GetWindowLimits(windowLimits, false, errMsg));
    if (ret == WmErrorCode::WM_OK) {
        if (size == 0 || size > windowLimits.maxWidth_) {
            TLOGE(WmsLogTag::WMS_PC, "Invalid windowMask size:%{public}u, vpRatio:%{public}f, maxWidth:%{public}u",
                size, windowLimits.vpRatio_, windowLimits.maxWidth_);
            return false;
        }
    } else {
        TLOGW(WmsLogTag::WMS_PC, "Get windowLimits failed, error code is %{public}d", ret);
        if (size == 0 || size > DEFAULT_WINDOW_MAX_WIDTH) {
            TLOGE(WmsLogTag::WMS_PC, "Invalid windowMask size:%{public}u", size);
            return false;
        }
    }
    return true;
}

void SetWindowGrayScaleTask(const wptr<Window>& weakToken, double grayScale,
    NapiAsyncTask::ExecuteCallback& execute, NapiAsyncTask::CompleteCallback& complete)
{
    std::shared_ptr<WmErrorCode> err = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    execute = [weakToken, grayScale, err] {
        if (err == nullptr) {
            TLOGE(WmsLogTag::WMS_ATTRIBUTE, "wm error code is null");
            return;
        }
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGE(WmsLogTag::WMS_ATTRIBUTE, "window is null");
            *err = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            return;
        }
        *err = WM_JS_TO_ERROR_CODE_MAP.at(window->SetGrayScale(static_cast<float>(grayScale)));
        TLOGI(WmsLogTag::WMS_ATTRIBUTE, "end, window [%{public}u, %{public}s] grayScale=%{public}f",
            window->GetWindowId(), window->GetWindowName().c_str(), grayScale);
    };

    complete = [err](napi_env env, NapiAsyncTask& task, int32_t status) {
        if (err == nullptr) {
            task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setWindowGrayScale]msg: invalid error code"));
            return;
        }
        if (*err == WmErrorCode::WM_OK) {
            task.Resolve(env, NapiGetUndefined(env));
        } else {
            task.Reject(env, JsErrUtils::CreateJsError(env, *err,
                "[window][setWindowGrayScale]msg: set window gray scale failed"));
        }
    };
}

napi_value JsWindow::OnSetWindowGrayScale(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != 1) {    // 1: the param num
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowGrayScale",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    napi_value nativeVal = argv[0];
    if (nativeVal == nullptr) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Failed to convert parameter to grayScale");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowGrayScale",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    double grayScale = 0.0;
    napi_get_value_double(env, nativeVal, &grayScale);
    constexpr double eps = 1e-6;
    if (grayScale < (MIN_GRAY_SCALE - eps) || grayScale > (MAX_GRAY_SCALE + eps)) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE,
            "grayScale should be greater than or equal to 0.0, and should be smaller than or equal to 1.0");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowGrayScale",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }

    wptr<Window> weakToken(windowToken_);
    NapiAsyncTask::ExecuteCallback execute;
    NapiAsyncTask::CompleteCallback complete;
    SetWindowGrayScaleTask(weakToken, grayScale, execute, complete);

    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnSetWindowGrayScale",
        env, CreateAsyncTaskWithLastParam(env, nullptr, std::move(execute), std::move(complete), &result));
    return result;
}

napi_value JsWindow::OnSetImmersiveModeEnabledState(napi_env env, napi_callback_info info)
{
    size_t argc = 4;
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != 1) {
        TLOGW(WmsLogTag::WMS_IMMS, "Argc is invalid %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setImmersiveModeEnabledState",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setImmersiveModeEnabledState]msg: Mandatory parameters are left unspecified");
    }
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_IMMS, "windowToken_ is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setImmersiveModeEnabledState",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setImmersiveModeEnabledState]msg: The window is not created or destroyed");
    }
    if (!WindowHelper::IsMainWindow(windowToken_->GetType()) &&
        !WindowHelper::IsSubWindow(windowToken_->GetType())) {
        TLOGE(WmsLogTag::WMS_IMMS, "not allowed since invalid window type");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setImmersiveModeEnabledState",
            WmErrorCode::WM_ERROR_INVALID_CALLING);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][setImmersiveModeEnabledState]"
            "msg: Invalid window type. Only main windows and subwindows are supported");
    }
    WmErrorCode ret = WmErrorCode::WM_OK;
    napi_value nativeVal = argv[0];
    bool enable = true;
    if (nativeVal == nullptr) {
        TLOGE(WmsLogTag::WMS_IMMS, "Failed to convert parameter to enable");
        ret = WmErrorCode::WM_ERROR_INVALID_PARAM;
    } else {
        napi_get_value_bool(env, nativeVal, &enable);
    }
    TLOGI(WmsLogTag::WMS_IMMS, "enable %{public}d", static_cast<int32_t>(enable));
    if (windowToken_->IsPcOrPadFreeMultiWindowMode()) {
        TLOGE(WmsLogTag::WMS_IMMS, "id:%{public}u device not support", windowToken_->GetWindowId());
        windowToken_->SetIgnoreSafeArea(enable);
        return NapiGetUndefined(env);
    }
    if (ret != WmErrorCode::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setImmersiveModeEnabledState", ret);
        return NapiThrowError(env, ret,
            "[window][setImmersiveModeEnabledState]msg: Incorrect parameter types");
    }
    ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SetImmersiveModeEnabledState(enable));
    if (ret == WmErrorCode::WM_ERROR_STATE_ABNORMALLY) {
        TLOGE(WmsLogTag::WMS_IMMS, "set failed, ret %{public}d", ret);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setImmersiveModeEnabledState", ret);
        return NapiThrowError(env, ret,
            "[window][setImmersiveModeEnabledState]msg: The window is not created or destroyed");
    } else if (ret == WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY) {
        TLOGE(WmsLogTag::WMS_IMMS, "set failed, ret %{public}d", ret);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setImmersiveModeEnabledState", ret);
        return NapiThrowError(env, ret, "[window][setImmersiveModeEnabledState]msg: Internal IPC error");
    }
    TLOGI(WmsLogTag::WMS_IMMS, "win %{public}u set end", windowToken_->GetWindowId());
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnGetImmersiveModeEnabledState(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_IMMS, "windowToken_ is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getImmersiveModeEnabledState",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getImmersiveModeEnabledState]msg: The window is not created or destroyed");
    }
    if (!WindowHelper::IsMainWindow(windowToken_->GetType()) &&
        !WindowHelper::IsSubWindow(windowToken_->GetType())) {
        TLOGE(WmsLogTag::WMS_IMMS, "not allowed since invalid window type");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getImmersiveModeEnabledState",
            WmErrorCode::WM_ERROR_INVALID_CALLING);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][getImmersiveModeEnabledState]msg: "
            "Invalid window type. Only main windows and subwindows are supported");
    }

    bool isEnabled = windowToken_->GetImmersiveModeEnabledState();
    TLOGI(WmsLogTag::WMS_IMMS, "win %{public}u isEnabled %{public}u set end",
        windowToken_->GetWindowId(), isEnabled);
    return CreateJsValue(env, isEnabled);
}

napi_value JsWindow::OnIsImmersiveLayout(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_IMMS, "windowToken_ is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isImmersiveLayout",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][isImmersiveLayout]msg: The window is not created or destroyed");
    }
    bool isImmersiveLayout = false;
    auto ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->IsImmersiveLayout(isImmersiveLayout));
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_IMMS, "failed, ret %{public}d", ret);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isImmersiveLayout", ret);
        return NapiThrowError(env, ret, "[window][isImmersiveLayout]");
    }
    TLOGI(WmsLogTag::WMS_IMMS, "win %{public}u isImmersiveLayout %{public}u end",
        windowToken_->GetWindowId(), isImmersiveLayout);
    return CreateJsValue(env, isImmersiveLayout);
}

napi_value JsWindow::OnIsInFreeWindowMode(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_IMMS, "windowToken_ is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isInFreeWindowMode.error",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][OnIsInFreeWindowMode]msg: invalid window. The window is not created or destroyed.");
    }
    bool isInFreeWindowMode = windowToken_->IsPcOrPadFreeMultiWindowMode();
    TLOGI(WmsLogTag::WMS_IMMS, "win %{public}u isInFreeWindowMod %{public}u end",
        windowToken_->GetWindowId(), isInFreeWindowMode);
    return CreateJsValue(env, isInFreeWindowMode);
}

napi_value JsWindow::OnGetWindowStatus(napi_env env, napi_callback_info info)
{
    auto window = windowToken_;
    if (window == nullptr) {
        TLOGE(WmsLogTag::WMS_PC, "window is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowStatus", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowStatus]msg: Window is nullptr. The window is not created or destroyed.");
    }
    WindowStatus windowStatus;
    std::string errMsg;
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(window->GetWindowStatus(windowStatus, errMsg));
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_PC, "failed, ret=%{public}d", ret);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowStatus", ret);
        std::string errorMsg = "[window][getWindowStatus]msg: Failed";
        APPEND_ERROR_MESSAGE(errorMsg, errMsg);
        return NapiThrowError(env, ret, errorMsg);
    }
    auto objValue = CreateJsValue(env, windowStatus);
    if (objValue != nullptr) {
        TLOGI(WmsLogTag::WMS_PC, "id:[%{public}u] end", window->GetWindowId());
        return objValue;
    } else {
        TLOGE(WmsLogTag::WMS_PC, "Failed to create js value windowStatus");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowStatus", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowStatus]msg: Failed to create js value windowStatus");
    }
}

napi_value JsWindow::OnIsFocused(napi_env env, napi_callback_info info)
{
    auto window = windowToken_;
    if (window == nullptr) {
        TLOGE(WmsLogTag::WMS_FOCUS, "window is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isFocused", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][isFocused]msg: The window is not created or destroyed.");
    }

    bool isFocused = window->IsFocused();
    TLOGI(WmsLogTag::WMS_FOCUS, "end, window [%{public}u, %{public}s] isFocused=%{public}u",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(), isFocused);
    return CreateJsValue(env, isFocused);
}

static void SetRequestFocusTask(NapiAsyncTask::ExecuteCallback& execute, NapiAsyncTask::CompleteCallback& complete,
    wptr<Window> weakToken, bool isFocused)
{
    std::shared_ptr<WmErrorCode> errCodePtr = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    const char* const where = __func__;
    execute = [weakToken, errCodePtr, isFocused, where] {
        if (errCodePtr == nullptr) {
            return;
        }
        if (*errCodePtr != WmErrorCode::WM_OK) {
            return;
        }
        auto window = weakToken.promote();
        if (window == nullptr) {
            *errCodePtr = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            return;
        }
        *errCodePtr = WM_JS_TO_ERROR_CODE_MAP.at(window->RequestFocusByClient(isFocused));
        TLOGNI(WmsLogTag::WMS_FOCUS, "%{public}s end, window [%{public}u, %{public}s] err=%{public}d",
            where, window->GetWindowId(), window->GetWindowName().c_str(), *errCodePtr);
    };
    complete = [weakToken, errCodePtr](napi_env env, NapiAsyncTask& task, int32_t status) {
        if (errCodePtr == nullptr) {
            task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][requestFocus]msg: System abnormal"));
            return;
        }
        if (*errCodePtr == WmErrorCode::WM_OK) {
            task.Resolve(env, NapiGetUndefined(env));
        } else {
            task.Reject(env, JsErrUtils::CreateJsError(env, *errCodePtr,
                "[window][requestFocus]msg: Request focus failed"));
        }
    };
}

napi_value JsWindow::OnRequestFocus(napi_env env, napi_callback_info info)
{
    if (!Permission::IsSystemCalling()) {
        TLOGE(WmsLogTag::WMS_FOCUS, "permission denied!");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.requestFocus", WmErrorCode::WM_ERROR_NOT_SYSTEM_APP);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP);
    }
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_FOCUS, "window is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.requestFocus", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
    }

    size_t argc = 4; // number of arg
    napi_value argv[4] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != 1 || argv[0] == nullptr) { // 1: maximum params num
        TLOGE(WmsLogTag::WMS_FOCUS, "Argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.requestFocus", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }

    bool isFocused = false;
    napi_status retCode = napi_get_value_bool(env, argv[0], &isFocused);
    if (retCode != napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.requestFocus", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    wptr<Window> weakToken(windowToken_);
    NapiAsyncTask::ExecuteCallback execute;
    NapiAsyncTask::CompleteCallback complete;
    SetRequestFocusTask(execute, complete, weakToken, isFocused);
    // only return promise<void>
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnRequestFocus",
        env, CreateAsyncTaskWithLastParam(env, nullptr, std::move(execute), std::move(complete), &result));
    return result;
}

napi_value JsWindow::OnStartMoving(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Window is nullptr.");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.startMoving",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][startMoving]msg: Window is nullptr");
    }
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc > ARG_COUNT_ZERO) {
        return OnStartMoveWindowWithCoordinate(env, argc, argv);
    }
    if (WindowHelper::IsInputWindow(windowToken_->GetType())) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "is not allowed since input window");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.startMoving", WmErrorCode::WM_ERROR_INVALID_CALLING);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][startMoving]msg: Not allowed since input window");
    }
    std::shared_ptr<WmErrorCode> err = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    std::shared_ptr<std::string> errMsgPtr = std::make_shared<std::string>();
    const char* const funcName = __func__;
    NapiAsyncTask::ExecuteCallback execute = [this, weakToken = wptr<Window>(windowToken_), err, errMsgPtr, funcName] {
        if (err == nullptr) {
            TLOGNE(WmsLogTag::WMS_LAYOUT, "%{public}s: wm error code is null.", funcName);
            return;
        }
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_LAYOUT, "%{public}s: This window is nullptr.", funcName);
            *err = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            return;
        }
        *err = window->StartMoveWindow(*errMsgPtr);
    };

    NapiAsyncTask::CompleteCallback complete = [err, errMsgPtr](napi_env env, NapiAsyncTask& task, int32_t status) {
        if (err == nullptr) {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.startMoving",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task.Reject(env, CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
                "[window][startMoving]msg: Failed"));
            return;
        }
        if (*err == WmErrorCode::WM_OK) {
            task.Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.startMoving", *err);
            std::string errorMsg = "[window][startMoving]msg: Failed";
            APPEND_ERROR_MESSAGE_PTR(errorMsg, errMsgPtr);
            task.Reject(env, CreateJsError(env, static_cast<int32_t>(*err), errorMsg));
        }
    };
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnStartMoving",
        env, CreateAsyncTaskWithLastParam(env, nullptr, std::move(execute), std::move(complete), &result));
    return result;
}

std::pair<WmErrorCode, StartMovingOptions> GetStartMovingOptionsFromArgv(napi_env env, napi_callback_info info)
{
    size_t argc = ARG_COUNT_ONE;
    napi_value argv[ARG_COUNT_ONE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);

    if (argc > ARG_COUNT_ONE) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Invalid argc: %{public}zu", argc);
        return { WmErrorCode::WM_ERROR_INVALID_PARAM, {} };
    }

    auto [parseRet, optionsOpt] = ParseStartMovingOptions(env, argv[INDEX_ZERO]);
    if (parseRet != napi_ok) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Failed to parse options, ret: %{public}d", static_cast<int32_t>(parseRet));
        return { WmErrorCode::WM_ERROR_ILLEGAL_PARAM, {} };
    }

    return { WmErrorCode::WM_OK, optionsOpt.value_or(StartMovingOptions{ true, Rect::EMPTY_RECT }) };
}

napi_value JsWindow::OnStartMovingWithOptions(napi_env env, napi_callback_info info)
{
    if (!Permission::IsSystemCalling()) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "permission denied, require system application");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP,
                              "[window][startMovingWithOptions]msg: Permission denied");
    }

    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "window is nullptr.");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                              "[window][startMovingWithOptions]msg: window is nullptr");
    }

    auto optionsRes = GetStartMovingOptionsFromArgv(env, info);
    if (optionsRes.first != WmErrorCode::WM_OK) {
        return NapiThrowError(env, optionsRes.first, "[window][startMovingWithOptions]msg: Invalid options");
    }

    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [windowToken = wptr<Window>(windowToken_), options = optionsRes.second,
                      env, napiAsyncTask, where = __func__] {
        auto window = windowToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_LAYOUT, "%{public}s: window is nullptr.", where);
            napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY));
            return;
        }
        std::string errMsg;
        auto ret = window->StartMovingWithOptions(options, errMsg);
        if (ret == WMError::WM_OK) {
            napiAsyncTask->Resolve(env, NapiGetUndefined(env));
            TLOGND(WmsLogTag::WMS_LAYOUT, "%{public}s: Success, windowId: %{public}u, options: %{public}s",
                   where, window->GetWindowId(), options.ToString().c_str());
        } else {
            auto errCode = MappingWmErrorCodeSafely(ret);
            std::string errorMsg = "Failed to start moving with options";
            APPEND_ERROR_MESSAGE(errorMsg, errMsg);
            napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, errCode, errorMsg));
            TLOGE(WmsLogTag::WMS_LAYOUT, "%{public}s: Failed, windowId: %{public}u, ret: %{public}d",
                  where, window->GetWindowId(), static_cast<int32_t>(errCode));
        }
    };
    napi_status status = napi_send_event(env, std::move(asyncTask), napi_eprio_high, "OnStartMovingWithOptions");
    if (status != napi_status::napi_ok) {
        napiAsyncTask->Reject(env, CreateJsError(env,
            static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY), "Failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnStartMoveWindowWithCoordinate(napi_env env, size_t argc, napi_value* argv)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_LAYOUT_PC, "Window is nullptr.");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
    }
    if (argc != ARG_COUNT_TWO) {
        TLOGE(WmsLogTag::WMS_LAYOUT_PC, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    int32_t offsetX;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], offsetX)) {
        TLOGE(WmsLogTag::WMS_LAYOUT_PC, "failed to convert parameter to offsetX");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    int32_t offsetY;
    if (!ConvertFromJsValue(env, argv[INDEX_ONE], offsetY)) {
        TLOGE(WmsLogTag::WMS_LAYOUT_PC, "failed to convert parameter to offsetY");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [windowToken = wptr<Window>(windowToken_), offsetX, offsetY,
                       env, task = napiAsyncTask, where = __func__] {
        auto window = windowToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_LAYOUT_PC, "%{public}s window is nullptr.", where);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY));
            return;
        }
        std::string errMsg;
        WmErrorCode ret = window->StartMoveWindowWithCoordinate(offsetX, offsetY, errMsg);
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            std::string errorMsg = "move window failed";
            APPEND_ERROR_MESSAGE(errorMsg, errMsg);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, errorMsg));
        }
    };
    napi_status status = napi_send_event(env, std::move(asyncTask),
                                         napi_eprio_high, "OnStartMoveWindowWithCoordinate");
    if (status != napi_status::napi_ok) {
        napiAsyncTask->Reject(env, CreateJsError(env,
            static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY), "send event failed"));
    }
    return result;
}

napi_value JsWindow::OnStopMoving(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_LAYOUT_PC, "windowToken is nullptr.");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.stopMoving",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][stopMoving]msg: WindowToken is nullptr");
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    const char* const where = __func__;
    auto asyncTask = [windowToken = wptr<Window>(windowToken_), env, task = napiAsyncTask, where] {
        auto window = windowToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_LAYOUT_PC, "%{public}s window is nullptr.", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.stopMoving",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][stopMoving]msg: Window is nullptr"));
            return;
        }
        std::string errMsg;
        WmErrorCode ret = window->StopMoveWindow(errMsg);
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.stopMoving", ret);
            std::string errorMsg = "[window][stopMoving]msg: Failed";
            APPEND_ERROR_MESSAGE(errorMsg, errMsg);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, errorMsg));
        }
    };
    if (napi_send_event(env, std::move(asyncTask), napi_eprio_high, "OnStopMoving") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.stopMoving",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, CreateJsError(env,
            static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
            "[window][stopMoving]msg: Failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnSetGestureBackEnabled(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < INDEX_ONE) {
        TLOGE(WmsLogTag::WMS_IMMS, "argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setGestureBackEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setGestureBackEnabled]msg: Mandatory parameters are left unspecified");
    }
    bool enabled = true;
    if (argv[INDEX_ZERO] == nullptr || napi_get_value_bool(env, argv[INDEX_ZERO], &enabled) != napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "failed to convert parameter to enabled");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setGestureBackEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setGestureBackEnabled]msg: Incorrect parameter types");
    }
    std::shared_ptr<WmErrorCode> errCodePtr = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    const char* const where = __func__;
    auto execute = [weakToken = wptr<Window>(windowToken_), errCodePtr, enabled, where] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_IMMS, "%{public}s window is nullptr", where);
            *errCodePtr = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            return;
        }
        if (!WindowHelper::IsMainWindow(window->GetType())) {
            TLOGNE(WmsLogTag::WMS_IMMS, "%{public}s invalid window type", where);
            *errCodePtr = WmErrorCode::WM_ERROR_INVALID_CALLING;
            return;
        }
        *errCodePtr = WM_JS_TO_ERROR_CODE_MAP.at(window->SetGestureBackEnabled(enabled));
    };
    auto complete = [errCodePtr, where](napi_env env, NapiAsyncTask& task, int32_t status) {
        if (*errCodePtr == WmErrorCode::WM_OK) {
            task.Resolve(env, NapiGetUndefined(env));
        } else {
            TLOGNE(WmsLogTag::WMS_IMMS, "%{public}s set failed, ret %{public}d", where, *errCodePtr);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setGestureBackEnabled", *errCodePtr);
            task.Reject(env, JsErrUtils::CreateJsError(env, *errCodePtr,
                "[window][setGestureBackEnabled]"));
        }
    };
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnSetGestureBackEnabled",
        env, CreateAsyncTaskWithLastParam(env, nullptr, std::move(execute), std::move(complete), &result));
    return result;
}

napi_value JsWindow::OnGetGestureBackEnabled(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_IMMS, "windowToken is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isGestureBackEnabled",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][isGestureBackEnabled]msg: The window is not created or destroyed");
    }
    if (!WindowHelper::IsMainWindow(windowToken_->GetType())) {
        TLOGE(WmsLogTag::WMS_IMMS, "get failed since invalid window type");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isGestureBackEnabled",
            WmErrorCode::WM_ERROR_INVALID_CALLING);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][isGestureBackEnabled]msg: Invalid window type. Only main windows are supported.");
    }
    bool enable = true;
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->GetGestureBackEnabled(enable));
    if (ret == WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT) {
        TLOGE(WmsLogTag::WMS_IMMS, "device is not support");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isGestureBackEnabled",
            WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT,
            "[window][isGestureBackEnabled]");
    } else if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_IMMS, "get failed, ret %{public}d", ret);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isGestureBackEnabled",
            WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_SYSTEM_ABNORMALLY,
            "[window][isGestureBackEnabled]");
    }
    TLOGI(WmsLogTag::WMS_IMMS, "win [%{public}u, %{public}s] enable %{public}u",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(), enable);
    return CreateJsValue(env, enable);
}

napi_value JsWindow::OnSetFloatNavigationAvoidAreaEnabled(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < INDEX_ONE) {
        TLOGE(WmsLogTag::WMS_IMMS, "argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setFloatNavigationAvoidAreaEnabled]msg: Mandatory parameters are left unspecified");
    }
    bool enabled = false;
    if (argv[INDEX_ZERO] == nullptr || napi_get_value_bool(env, argv[INDEX_ZERO], &enabled) != napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "failed to convert parameter to enabled");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setFloatNavigationAvoidanceEnabled]msg: Incorrect parameter types");
    }
    napi_value result = nullptr;
    const char* const where = __func__;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), env, task = napiAsyncTask, enabled, argc, where] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_IMMS, "%{public}s window is nullptr", where);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setFloatNavigationAvoidAreaEnabled]msg: The window is not created or destroyed"));
            return;
        }
        auto errCode = WM_JS_TO_ERROR_CODE_MAP.at(window->SetFloatNavigationAvoidAreaEnabled(enabled));
        if (errCode == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            TLOGNE(WmsLogTag::WMS_IMMS, "%{public}s failed, ret %{public}d", where, errCode);
            task->Reject(env, JsErrUtils::CreateJsError(env, errCode,
                "[window][setFloatNavigationAvoidAreaEnabled]"));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high,
        "OnSetFloatNavigationAvoidAreaEnabled") != napi_status::napi_ok) {
        TLOGE(WmsLogTag::WMS_IMMS, "napi_send_event failed");
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setFloatNavigationAvoidAreaEnabled]msg: Internal task error"));
    }
    return result;
}

napi_value JsWindow::OnIsFloatNavigationAvoidAreaEnabled(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_IMMS, "windowToken is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][isFloatNavigationAvoidAreaEnabled]msg: The window is not created or destroyed");
    }
    bool enable = false;
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->GetFloatNavigationAvoidAreaEnabled(enable));
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_IMMS, "get failed, ret %{public}d", ret);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][isFloatNavigationAvoidAreaEnabled]");
    }
    TLOGI(WmsLogTag::WMS_IMMS, "win [%{public}u, %{public}s] enable %{public}u",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(), enable);
    return CreateJsValue(env, enable);
}

napi_value JsWindow::OnCreateSubWindowWithOptions(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_SUB, "window is null");
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][createSubWindowWithOptions]msg: The window is not created or destroyed, window name='" +
            windowName_ + "'."));
        return NapiGetUndefined(env);
    }
    if (!windowToken_->IsPcOrFreeMultiWindowCapabilityEnabled()) {
        TLOGE(WmsLogTag::WMS_SUB, "device not support");
        return NapiGetUndefined(env);
    }
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 2) { // 2: minimum params num
        TLOGE(WmsLogTag::WMS_SUB, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][createSubWindowWithOptions]msg: Incorrect number of parameters, window name='" +
            windowName_ + "'.");
    }
    std::string windowName;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], windowName)) {
        TLOGE(WmsLogTag::WMS_SUB, "Failed to convert parameter to windowName");
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][createSubWindowWithOptions]msg: Failed to convert parameter to windowName, window name='" +
            windowName_ + "'."));
        return NapiGetUndefined(env);
    }
    sptr<WindowOption> windowOption = new WindowOption();
    if (!ParseSubWindowOptions(env, argv[INDEX_ONE], windowOption)) {
        TLOGE(WmsLogTag::WMS_SUB, "Failed to convert parameter to options");
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][createSubWindowWithOptions]msg: Failed to convert parameter to options, window name='" +
            windowName_ + "'."));
        return NapiGetUndefined(env);
    }
    if ((windowOption->GetWindowFlags() & static_cast<uint32_t>(WindowFlag::WINDOW_FLAG_IS_APPLICATION_MODAL)) &&
        !windowToken_->IsPcOrPadFreeMultiWindowMode()) {
        TLOGE(WmsLogTag::WMS_SUB, "device not support");
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_DEVICE_NOT_SUPPORT,
            "[window][createSubWindowWithOptions]msg: Device not support, window name='" +
            windowName_ + "'."));
        return NapiGetUndefined(env);
    }
    if (windowOption->GetWindowTopmost() && !Permission::IsSystemCalling() && !Permission::IsStartByHdcd()) {
        TLOGE(WmsLogTag::WMS_SUB, "Modal subwindow has topmost, but no system permission");
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP,
            "[window][createSubWindowWithOptions]msg: Insufficient system permissions, window name='" +
            windowName_ + "'."));
        return NapiGetUndefined(env);
    }
    napi_value callback = (argc > 2 && argv[2] != nullptr && GetType(env, argv[2]) == napi_function) ?
        argv[2] : nullptr;
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, callback, &result);
    const char* const where = __func__;
    auto asyncTask = [windowToken = wptr<Window>(windowToken_), windowName = std::move(windowName),
        windowOption, env, task = napiAsyncTask, where, parentWindowName = windowName_]() mutable {
        auto startTime = std::chrono::steady_clock::now();
        auto window = windowToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_SUB, "%{public}s window is nullptr", where);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][createSubWindowWithOptions]msg: The window is not created or destroyed, window name='" +
                parentWindowName + "'."));
            return;
        }
        if (!WindowHelper::IsFloatOrSubWindow(window->GetType()) &&
            !WindowHelper::IsMainWindow(window->GetType())) {
            TLOGNE(WmsLogTag::WMS_SUB, "%{public}s invalid window type: %{public}d", where, window->GetType());
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
                "[window][createSubWindowWithOptions]msg: "
                "Invalid window type: " + std::to_string(static_cast<uint32_t>(window->GetType())) + ". "
                "Only main windows, subwindows, and floating windows are supported, "
                "window name='" + window->GetWindowName() + "'."));
            return;
        }
        if (windowOption->IsSubWindowZLevelAboveParentLoosened() &&
            !WindowHelper::IsMainWindow(window->GetType())) {
            TLOGE(WmsLogTag::WMS_SUB, "Only the main window supports creating subwindow"
                " with the parameter zLevelAboveParentLoosened set to true.");
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
                "[window][createSubWindowWithOptions]msg: Only the main window supports creating subwindow"
                " with the parameter zLevelAboveParentLoosened set to true, window name='" +
                window->GetWindowName() + "'."));
            return;
        }
        windowOption->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
        windowOption->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
        windowOption->SetOnlySupportSceneBoard(true);
        windowOption->SetParentId(windowToken->GetWindowId());
        windowOption->SetWindowTag(WindowTag::SUB_WINDOW);
        std::string errMsg;
        auto subWindow = Window::Create(windowName, windowOption, errMsg, window->GetContext());
        if (subWindow == nullptr) {
            TLOGNE(WmsLogTag::WMS_SUB, "%{public}s create sub window failed.", where);
            std::string jsErrMsg = "[window][createSubWindowWithOptions]msg: " +
                (errMsg.empty() ? "Create sub window failed" : errMsg);
            if (!jsErrMsg.empty() && jsErrMsg.back() == '.') {
                jsErrMsg.pop_back();
            }
            jsErrMsg += ", window name='" + windowName + "'.";
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY, jsErrMsg));
            return;
        }
        auto endTime = std::chrono::steady_clock::now();
        auto duration = static_cast<int32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
            endTime - startTime).count());
        HISTOGRAM_TIMES("ArkUI.window.createSubWindowWithOptionsTime", duration);
        task->Resolve(env, CreateJsWindowObject(env, subWindow));
        TLOGNI(WmsLogTag::WMS_SUB, "%{public}s create sub window %{public}s end", where, windowName.c_str());
    };
    if (napi_send_event(env, asyncTask, napi_eprio_vip, "OnCreateSubWindowWithOptions") != napi_status::napi_ok) {
        napiAsyncTask->Reject(env, CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
            "[window][createSubWindowWithOptions]msg: Internal system error, unable to process the request, "
            "window name='" + windowName_ + "'."));
    }
    return result;
}

napi_value JsWindow::OnSetParentWindow(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARG_COUNT_ONE) {
        TLOGE(WmsLogTag::WMS_SUB, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setParentWindow]msg: Incorrect number of parameters, window name='" + windowName_ + "'.");
    }
    int32_t newParentWindowId = INVALID_WINDOW_ID;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], newParentWindowId)) {
        TLOGE(WmsLogTag::WMS_SUB, "Failed to convert parameter to newParentWindowId");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setParentWindow]msg: Failed to convert parameter to newParentWindowId, window name='" +
            windowName_ + "'.");
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), newParentWindowId, env,
        task = napiAsyncTask, where = __func__, windowName = windowName_] {
        auto startTime = std::chrono::steady_clock::now();
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_SUB, "%{public}s: window is nullptr", where);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setParentWindow]msg: The window is not created or destroyed, window name='" +
                windowName + "'."));
            return;
        }
        std::string errMsg;
        WMError ret = window->SetParentWindow(newParentWindowId, errMsg);
        if (ret != WMError::WM_OK) {
            WmErrorCode wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(ret);
            std::string jsErrMsg = "[window][setParentWindow]msg: " +
                (errMsg.empty() ? "Set parent window failed" : errMsg);
            if (!jsErrMsg.empty() && jsErrMsg.back() == '.') {
                jsErrMsg.pop_back();
            }
            jsErrMsg += ", window name='" + window->GetWindowName() + "'.";
            task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode, jsErrMsg));
            return;
        }
        auto endTime = std::chrono::steady_clock::now();
        auto duration = static_cast<int32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
            endTime - startTime).count());
        HISTOGRAM_TIMES("ArkUI.window.setParentWindowTime", duration);
        task->Resolve(env, NapiGetUndefined(env));
        TLOGNI(WmsLogTag::WMS_SUB, "%{public}s window id: %{public}u set parent window id: %{public}u end",
            where, window->GetWindowId(), newParentWindowId);
    };
    if (napi_send_event(env, std::move(asyncTask), napi_eprio_high, "OnSetParentWindow") != napi_status::napi_ok) {
        napiAsyncTask->Reject(env, CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
            "[window][setParentWindow]msg: Internal system error, unable to process the request, window name='" +
            windowName_ + "'."));
    }
    return result;
}

napi_value JsWindow::OnBindWindowCrossProcess(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARG_COUNT_ONE) {
        TLOGE(WmsLogTag::WMS_SUB, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][bindWindowCrossProcess]msg: Incorrect number of parameters.");
    }
    int32_t newParentWindowId = INVALID_WINDOW_ID;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], newParentWindowId)) {
        TLOGE(WmsLogTag::WMS_SUB, "Failed to convert parameter to newParentWindowId");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][bindWindowCrossProcess]msg: Failed to convert parameter to newParentWindowId.");
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [this, weakToken = wptr<Window>(windowToken_), newParentWindowId, env,
                      task = napiAsyncTask, where = __func__] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_SUB, "%{public}s: window is nullptr", where);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][bindWindowCrossProcess]msg: The window is not created or destroyed."));
            return;
        }
        std::string errMsg;
        WMError ret = window->BindWindowCrossProcess(newParentWindowId, errMsg);
        if (ret != WMError::WM_OK) {
            TLOGNE(WmsLogTag::WMS_SUB, "%{public}s bind cross process parent window failed, err: %{public}d",
                where, static_cast<int32_t>(ret));
            WmErrorCode wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(ret);
            std::string jsErrMsg = "[window][bindWindowCrossProcess]msg: " +
                (errMsg.empty() ? "Bind parent window failed." : errMsg);
            task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode, jsErrMsg));
            return;
        }
        task->Resolve(env, NapiGetUndefined(env));
        TLOGNI(WmsLogTag::WMS_SUB, "%{public}s window id: %{public}u bind cross process parent window "
            "id: %{public}u end", where, window->GetWindowId(), newParentWindowId);
    };
    if (napi_send_event(env, std::move(asyncTask), napi_eprio_high, "OnBindWindowCrossProcess") !=
        napi_status::napi_ok) {
        napiAsyncTask->Reject(env, CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
            "[window][bindWindowCrossProcess]msg: Send event failed."));
    }
    return result;
}

napi_value JsWindow::OnGetParentWindow(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_SUB, "windowToken is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getParentWindow]msg: The window is not created or destroyed, window name='" +
            windowName_ + "'.");
    }
    sptr<Window> parentWindow = nullptr;
    std::string errMsg;
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->GetParentWindow(parentWindow, errMsg));
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_SUB, "get failed, result=%{public}d", ret);
        std::string jsErrMsg = "[window][getParentWindow]msg: " +
            (errMsg.empty() ? "Get parent window failed" : errMsg);
        if (!jsErrMsg.empty() && jsErrMsg.back() == '.') {
            jsErrMsg.pop_back();
        }
        jsErrMsg += ", window name='" + windowName_ + "'.";
        return NapiThrowError(env, ret, jsErrMsg);
    }
    if (parentWindow == nullptr) {
        TLOGE(WmsLogTag::WMS_SUB, "parentWindow is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARENT,
            "[window][getParentWindow]msg: ParentWindow is nullptr, window name='" + windowName_ + "'.");
    }
    auto objValue = CreateJsWindowObject(env, parentWindow);
    if (objValue == nullptr) {
        TLOGE(WmsLogTag::WMS_SUB, "create js window failed");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getParentWindow]msg: Create js window object failed, window name='" + windowName_
            + "'.");
    }
    TLOGI(WmsLogTag::WMS_SUB, "window id: %{public}u set parent window id: %{public}u end",
        windowToken_->GetWindowId(), parentWindow->GetWindowId());
    return objValue;
}

napi_value JsWindow::OnGetWindowDensityInfo(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "windowToken is null");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowDensityInfo",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowDensityInfo]msg: The window is not created or destroyed");
    }
    WindowDensityInfo densityInfo;
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->GetWindowDensityInfo(densityInfo));
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "get failed, result=%{public}d", ret);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowDensityInfo", ret);
        return NapiThrowError(env, ret, "[window][getWindowDensityInfo]");
    }
    auto objValue = ConvertWindowDensityInfoToJsValue(env, densityInfo);
    if (objValue != nullptr) {
        TLOGD(WmsLogTag::WMS_ATTRIBUTE, "win [%{public}u, %{public}s] get density: %{public}s",
            windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(), densityInfo.ToString().c_str());
        return objValue;
    } else {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "create js windowDensityInfo failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.getWindowDensityInfo",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][getWindowDensityInfo]msg: Internal task error");
    }
}

napi_value JsWindow::OnSetDefaultDensityEnabled(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != INDEX_ONE) {
        TLOGW(WmsLogTag::WMS_ATTRIBUTE, "Argc is invalid %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDefaultDensityEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setDefaultDensityEnabled]msg: Parameter error: the enabled parameter is required");
    }
    bool enabled = false;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], enabled)) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Failed to convert parameter to enable");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDefaultDensityEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setDefaultDensityEnabled]msg: Failed to convert parameter to enabled");
    }
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "windowToken is null");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDefaultDensityEnabled",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setDefaultDensityEnabled]msg: The window is not created or destroyed");
    }
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->SetWindowDefaultDensityEnabled(enabled));
    TLOGI(WmsLogTag::WMS_ATTRIBUTE, "winId: %{public}u set enabled=%{public}u result=%{public}d",
        windowToken_->GetWindowId(), enabled, ret);
    if (ret != WmErrorCode::WM_OK) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDefaultDensityEnabled", ret);
        return NapiThrowError(env, ret,
            "[window][setDefaultDensityEnabled]msg: Failed to set the default density enabled state, window name='" +
            windowToken_->GetWindowName() + "'.");
    }
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnIsMainWindowFullScreenAcrossDisplays(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "windowToken is null");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isMainWindowFullScreenAcrossDisplays",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][isMainWindowFullScreenAcrossDisplays]msg: invalid window");
    }
    std::shared_ptr<bool> isAcrossDisplaysPtr = std::make_shared<bool>(false);
    std::shared_ptr<WmErrorCode> errCodePtr = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    const char* const where = __func__;
    auto execute = [weakToken = wptr<Window>(windowToken_), isAcrossDisplaysPtr, errCodePtr, where] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_ATTRIBUTE, "%{public}s window is null", where);
            *errCodePtr = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            return;
        }
        *errCodePtr =
            WM_JS_TO_ERROR_CODE_MAP.at(window->IsMainWindowFullScreenAcrossDisplays(*isAcrossDisplaysPtr));
        TLOGNI(WmsLogTag::WMS_ATTRIBUTE, "%{public}s winId: %{public}u, isAcrossDisplays: %{public}u, "
            "result: %{public}d", where, window->GetWindowId(), *isAcrossDisplaysPtr, *errCodePtr);
    };
    auto complete = [isAcrossDisplaysPtr, errCodePtr, where](napi_env env, NapiAsyncTask& task, int32_t status) {
        if (*errCodePtr == WmErrorCode::WM_OK) {
            auto objValue = CreateJsValue(env, *isAcrossDisplaysPtr);
            if (objValue != nullptr) {
                task.Resolve(env, objValue);
            } else {
                TLOGNE(WmsLogTag::WMS_ATTRIBUTE, "%{public}s convert to js value failed", where);
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isMainWindowFullScreenAcrossDisplays",
                    WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
                task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                    "[window][isMainWindowFullScreenAcrossDisplays]msg: create js value failed"));
            }
        } else {
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isMainWindowFullScreenAcrossDisplays", *errCodePtr);
            task.Reject(env, JsErrUtils::CreateJsError(env, *errCodePtr,
                "[window][isMainWindowFullScreenAcrossDisplays]msg: query failed"));
        }
    };
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnIsMainWindowFullScreenAcrossDisplays",
        env, CreateAsyncTaskWithLastParam(env, nullptr, std::move(execute), std::move(complete), &result));
    return result;
}

napi_value JsWindow::OnSetSystemAvoidAreaEnabled(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < INDEX_ONE) {
        TLOGE(WmsLogTag::WMS_IMMS, "argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSystemAvoidAreaEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setSystemAvoidAreaEnabled]msg: Mandatory parameters are left unspecified");
    }
    bool enable = false;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], enable)) {
        TLOGE(WmsLogTag::WMS_IMMS, "Failed to convert parameter to enable");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSystemAvoidAreaEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setSystemAvoidAreaEnabled]msg: Incorrect parameter types");
    }
    std::shared_ptr<WmErrorCode> errCodePtr = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    const char* const where = __func__;
    auto execute = [weakToken = wptr<Window>(windowToken_), errCodePtr, enable, where] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_IMMS, "%{public}s window is nullptr", where);
            *errCodePtr = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            return;
        }
        if (!WindowHelper::IsSystemWindow(window->GetType())) {
            TLOGNE(WmsLogTag::WMS_IMMS, "%{public}s only system window is valid", where);
            *errCodePtr = WmErrorCode::WM_ERROR_INVALID_CALLING;
            return;
        }
        uint32_t option = 0;
        *errCodePtr = WM_JS_TO_ERROR_CODE_MAP.at(window->GetAvoidAreaOption(option));
        if (*errCodePtr != WmErrorCode::WM_OK) {
            return;
        }
        if (enable) {
            option |= static_cast<uint32_t>(AvoidAreaOption::ENABLE_SYSTEM_WINDOW);
        } else {
            option &= ~static_cast<uint32_t>(AvoidAreaOption::ENABLE_SYSTEM_WINDOW);
        }
        *errCodePtr = WM_JS_TO_ERROR_CODE_MAP.at(window->SetAvoidAreaOption(option));
    };
    auto complete = [errCodePtr, where](napi_env env, NapiAsyncTask& task, int32_t status) {
        if (*errCodePtr == WmErrorCode::WM_OK) {
            task.Resolve(env, NapiGetUndefined(env));
        } else {
            TLOGNE(WmsLogTag::WMS_IMMS, "%{public}s failed, ret %{public}d", where, *errCodePtr);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSystemAvoidAreaEnabled", *errCodePtr);
            task.Reject(env, JsErrUtils::CreateJsError(env, *errCodePtr, "[window][setSystemAvoidAreaEnabled]"));
        }
    };
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnSetSystemAvoidAreaEnabled",
        env, CreateAsyncTaskWithLastParam(env, nullptr, std::move(execute), std::move(complete), &result));
    return result;
}

napi_value JsWindow::OnIsSystemAvoidAreaEnabled(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_IMMS, "windowToken is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isSystemAvoidAreaEnabled",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][isSystemAvoidAreaEnabled]msg: The window is not created or destroyed");
    }
    if (!WindowHelper::IsSystemWindow(windowToken_->GetType())) {
        TLOGE(WmsLogTag::WMS_IMMS, "only system window is valid");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isSystemAvoidAreaEnabled",
            WmErrorCode::WM_ERROR_INVALID_CALLING);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
            "[window][isSystemAvoidAreaEnabled]msg: Invalid window type.");
    }
    uint32_t avoidAreaOption = 0;
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->GetAvoidAreaOption(avoidAreaOption));
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_IMMS, "get failed, ret %{public}d", ret);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isSystemAvoidAreaEnabled", ret);
        return NapiThrowError(env, ret, "[window][isSystemAvoidAreaEnabled]");
    }
    bool enabled = avoidAreaOption & static_cast<uint32_t>(AvoidAreaOption::ENABLE_SYSTEM_WINDOW);
    if (auto objValue = CreateJsValue(env, enabled)) {
        TLOGI(WmsLogTag::WMS_IMMS, "win %{public}u enabled %{public}u", windowToken_->GetWindowId(), enabled);
        return objValue;
    } else {
        TLOGE(WmsLogTag::WMS_IMMS, "create js object failed");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isSystemAvoidAreaEnabled",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][isSystemAvoidAreaEnabled]msg: Create js value failed");
    }
}

napi_value JsWindow::OnSetExclusivelyHighlighted(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARG_COUNT_ONE) {
        TLOGE(WmsLogTag::WMS_FOCUS, "argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setExclusivelyHighlighted",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setExclusivelyHighlighted]msg: Argc is invalid");
    }
    bool exclusivelyHighlighted = true;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], exclusivelyHighlighted)) {
        TLOGE(WmsLogTag::WMS_FOCUS, "Failed to convert parameter to exclusivelyHighlighted");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setExclusivelyHighlighted",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setExclusivelyHighlighted]msg: Failed to convert parameter to exclusivelyHighlighted");
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), exclusivelyHighlighted, env,
                      task = napiAsyncTask, where = __func__] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_FOCUS, "%{public}s: window is nullptr", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setExclusivelyHighlighted",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::SET_EXCLUSIVELY_HIGHLIGHTED,
                    WMError::WM_ERROR_INVALID_WINDOW)));
            return;
        }
        WMError ret = window->SetExclusivelyHighlighted(exclusivelyHighlighted);
        if (ret == WMError::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            WmErrorCode wmErrorCode = WM_JS_TO_ERROR_CODE_MAP.at(ret);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setExclusivelyHighlighted", wmErrorCode);
            task->Reject(env, JsErrUtils::CreateJsError(env, wmErrorCode,
                WindowFocusErrorMsgHelper::GetErrorMsg(WindowFocusApiType::SET_EXCLUSIVELY_HIGHLIGHTED, ret)));
        }
        TLOGNI(WmsLogTag::WMS_FOCUS, "%{public}s: end, window: [%{public}u, %{public}s]",
            where, window->GetWindowId(), window->GetWindowName().c_str());
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetExclusivelyHighlighted") != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setExclusivelyHighlighted",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, CreateJsError(env,
            static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
                "[window][setExclusivelyHighlighted]msg: Failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnIsWindowHighlighted(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_FOCUS, "windowToken is nullptr");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isWindowHighlighted", WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][isWindowHighlighted]msg: The window is not created or destroyed.");
    }
    bool isHighlighted = false;
    WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->IsWindowHighlighted(isHighlighted));
    if (ret != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_FOCUS, "get window highlight failed, ret: %{public}d", ret);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isWindowHighlighted", ret);
        return NapiThrowError(env, ret, "[window][isWindowHighlighted]");
    }
    TLOGI(WmsLogTag::WMS_FOCUS, "get window highlight end, isHighlighted: %{public}u", isHighlighted);
    return CreateJsValue(env, isHighlighted);
}

static void SetDragKeyFramePolicyTask(NapiAsyncTask::ExecuteCallback& execute,
    NapiAsyncTask::CompleteCallback& complete, const wptr<Window>& weakToken, const KeyFramePolicy& keyFramePolicy)
{
    std::shared_ptr<WmErrorCode> errCodePtr = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    const char* const where = __func__;
    execute = [weakToken, keyFramePolicy, errCodePtr, where] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_LAYOUT_PC, "%{public}s window is nullptr", where);
            *errCodePtr = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            return;
        }
        std::string errMsg;
        auto result = window->SetDragKeyFramePolicy(keyFramePolicy, errMsg);
        auto iter = WM_JS_TO_ERROR_CODE_MAP.find(result);
        if (iter == WM_JS_TO_ERROR_CODE_MAP.end()) {
            TLOGNE(WmsLogTag::WMS_LAYOUT_PC, "%{public}s convert to WmErrorCode failed: %{public}d", where, result);
            *errCodePtr = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
        } else {
            *errCodePtr = iter->second;
        }
    };
    complete = [keyFramePolicy, errCodePtr, where](napi_env env, NapiAsyncTask& task, int32_t status) {
        if (errCodePtr == nullptr) {
            task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY));
            return;
        }
        if (*errCodePtr == WmErrorCode::WM_OK) {
            auto objValue = ConvertKeyFramePolicyToJsValue(env, keyFramePolicy);
            if (objValue != nullptr) {
                task.Resolve(env, objValue);
            } else {
                TLOGNE(WmsLogTag::WMS_LAYOUT_PC, "%{public}s convert to js value failed", where);
                HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDragKeyFramePolicy",
                    WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
                task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY));
            }
        } else {
            TLOGNE(WmsLogTag::WMS_LAYOUT_PC, "%{public}s failed, ret %{public}d", where, *errCodePtr);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDragKeyFramePolicy", *errCodePtr);
            task.Reject(env, JsErrUtils::CreateJsError(env, *errCodePtr,
                "[window][setDragKeyFramePolicy]msg: set key frame policy failed"));
        }
    };
}

napi_value JsWindow::OnSetDragKeyFramePolicy(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != INDEX_ONE || argv[INDEX_ZERO] == nullptr) {
        TLOGE(WmsLogTag::WMS_LAYOUT_PC, "argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDragKeyFramePolicy", WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setDragKeyFramePolicy]msg: The number of parameters is invalid");
    }
    KeyFramePolicy keyFramePolicy;
    if (!ParseKeyFramePolicy(env, argv[INDEX_ZERO], keyFramePolicy)) {
        TLOGE(WmsLogTag::WMS_LAYOUT_PC, "Failed to convert parameter to keyFramePolicy");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setDragKeyFramePolicy", WmErrorCode::WM_ERROR_ILLEGAL_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
            "[window][setDragKeyFramePolicy]msg: Failed to convert parameter to keyFramePolicy");
    }
    wptr<Window> weakToken(windowToken_);
    NapiAsyncTask::ExecuteCallback execute;
    NapiAsyncTask::CompleteCallback complete;
    SetDragKeyFramePolicyTask(execute, complete, weakToken, keyFramePolicy);
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnSetDragKeyFramePolicy",
        env, CreateAsyncTaskWithLastParam(env, nullptr, std::move(execute), std::move(complete), &result));
    return result;
}

napi_value JsWindow::OnSetSupportedWindowModes(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != ARG_COUNT_ONE || GetType(env, argv[INDEX_ZERO]) != napi_object) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "Argc or type is invalid");
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setSupportedWindowModes]msg: Invalid parameters"));
        return NapiGetUndefined(env);
    }
    std::vector<AppExecFwk::SupportWindowMode> supportedWindowModes;
    if (!ConvertNativeValueToVector(env, argv[INDEX_ZERO], supportedWindowModes)) {
        TLOGE(WmsLogTag::WMS_LAYOUT, "ConvertNativeValueToVector failed");
        napi_throw(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setSupportedWindowModes]msg: Failed to convert parameter"));
        return NapiGetUndefined(env);
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [weakWindow = wptr(windowToken_), supportedWindowModes = std::move(supportedWindowModes),
        grayOutMaximizeButton = false, env, task = napiAsyncTask] {
        auto window = weakWindow.promote();
        if (window == nullptr) {
            task->Reject(env, JsErrUtils::CreateJsError(env, WM_JS_TO_ERROR_CODE_MAP.at(WMError::WM_ERROR_NULLPTR),
                "[window][setSupportedWindowModes]msg: The window is not created or destroyed."));
            return;
        }
        std::string errMsg;
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(window->SetSupportedWindowModes(
            supportedWindowModes, grayOutMaximizeButton, errMsg));
        if (ret != WmErrorCode::WM_OK) {
            std::string errorMsg = "[window][setSupportedWindowModes]";
            APPEND_ERROR_MESSAGE(errorMsg, errMsg);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, errorMsg));
        } else {
            task->Resolve(env, NapiGetUndefined(env));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, "OnSetSupportedWindowModes") != napi_status::napi_ok) {
        napiAsyncTask->Reject(env, CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
            "[window][setSupportedWindowModes]msg: Failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnSetRelativePositionToParentWindowEnabled(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < INDEX_ONE) {
        TLOGE(WmsLogTag::WMS_SUB, "argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setRelativePositionToParentWindowEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setRelativePositionToParentWindowEnabled]msg: Mandatory parameters are left unspecified.");
    }
    bool enabled = false;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], enabled)) {
        TLOGE(WmsLogTag::WMS_SUB, "Failed to convert parameter to enable");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setRelativePositionToParentWindowEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setRelativePositionToParentWindowEnabled]msg: Failed to convert parameter to enable.");
    }
    WindowAnchor anchor = WindowAnchor::TOP_START;
    if (argc > INDEX_ONE && !ConvertFromJsValue(env, argv[INDEX_ONE], anchor)) {
        TLOGE(WmsLogTag::WMS_SUB, "Failed to convert parameter to anchor");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setRelativePositionToParentWindowEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setRelativePositionToParentWindowEnabled]msg: Failed to convert parameter to anchor.");
    }
    int32_t offsetX = 0;
    if (argc > INDEX_TWO && !ConvertFromJsValue(env, argv[INDEX_TWO], offsetX)) {
        TLOGE(WmsLogTag::WMS_SUB, "Failed to convert parameter to offsetX");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setRelativePositionToParentWindowEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setRelativePositionToParentWindowEnabled]msg: Failed to convert parameter to offsetX.");
    }
    int32_t offsetY = 0;
    if (argc > INDEX_THREE && !ConvertFromJsValue(env, argv[INDEX_THREE], offsetY)) {
        TLOGE(WmsLogTag::WMS_SUB, "Failed to convert parameter to offsetY");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setRelativePositionToParentWindowEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setRelativePositionToParentWindowEnabled]msg: Failed to convert parameter to offsetY.");
    }
    const char* const where = __func__;
    napi_value result = nullptr;
    std::shared_ptr napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    WindowAnchorInfo windowAnchorInfo = { enabled, anchor, offsetX, offsetY };
    auto asyncTask = [weakToken = wptr(windowToken_), task = napiAsyncTask, env, windowAnchorInfo, where] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_SUB, "%{public}s window is nullptr", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setRelativePositionToParentWindowEnabled",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                "[window][setRelativePositionToParentWindowEnabled]msg: Window is nullptr."));
            return;
        }
        if (!WindowHelper::IsSubWindow(window->GetType())) {
            TLOGNE(WmsLogTag::WMS_SUB, "%{public}s only sub window is valid", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setRelativePositionToParentWindowEnabled",
                WmErrorCode::WM_ERROR_INVALID_CALLING);
            task->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_INVALID_CALLING,
                "[window][setRelativePositionToParentWindowEnabled]msg: Only sub window is valid."));
            return;
        }
        std::string errMsg;
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(window->SetWindowAnchorInfo(windowAnchorInfo, errMsg));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            TLOGNE(WmsLogTag::WMS_SUB, "%{public}s failed, ret %{public}d", where, ret);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setRelativePositionToParentWindowEnabled", ret);
            std::string errorMsg = "[window][setRelativePositionToParentWindowEnabled]msg: Set window anchor info failed";
            APPEND_ERROR_MESSAGE(errorMsg, errMsg);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, errorMsg));
        }
    };
    napi_status status = napi_send_event(env, asyncTask, napi_eprio_high, "OnSetRelativePositionToParentWindowEnabled");
    if (status != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setRelativePositionToParentWindowEnabled",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            "[window][setRelativePositionToParentWindowEnabled]msg: Send event failed."));
    }
    return result;
}

napi_value JsWindow::OnSetFollowParentWindowLayoutEnabled(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != INDEX_ONE) {
        TLOGE(WmsLogTag::WMS_SUB, "argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setFollowParentWindowLayoutEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setFollowParentWindowLayoutEnabled]msg: The number of parameters is invalid");
    }
    bool isFollow = false;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], isFollow)) {
        TLOGE(WmsLogTag::WMS_SUB, "Failed to convert parameter to enable");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setFollowParentWindowLayoutEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setFollowParentWindowLayoutEnabled]msg: Failed to convert parameter to enable");
    }
    std::shared_ptr<WmErrorCode> errCodePtr = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    const char* const where = __func__;
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [weakToken = wptr<Window>(windowToken_), task = napiAsyncTask, env, isFollow, where] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_SUB, "%{public}s window is nullptr", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setFollowParentWindowLayoutEnabled",
                WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
            task->Reject(env, CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
            "[window][setFollowParentWindowLayoutEnabled]msg: Window is nullptr"));
            return;
        }
        if (!WindowHelper::IsSubWindow(window->GetType()) && !WindowHelper::IsDialogWindow(window->GetType())) {
            TLOGNE(WmsLogTag::WMS_SUB, "%{public}s only sub window and dialog is valid", where);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setFollowParentWindowLayoutEnabled",
                WmErrorCode::WM_ERROR_INVALID_CALLING);
            task->Reject(env, CreateJsError(env, static_cast<int32_t>(WmErrorCode::WM_ERROR_INVALID_CALLING),
            "[window][setFollowParentWindowLayoutEnabled]msg: Only support sub window or dialog only"));
            return;
        }
        std::string errMsg;
        WmErrorCode ret = WM_JS_TO_ERROR_CODE_MAP.at(window->SetFollowParentWindowLayoutEnabled(isFollow, errMsg));
        if (ret == WmErrorCode::WM_OK) {
            task->Resolve(env, NapiGetUndefined(env));
        } else {
            TLOGNE(WmsLogTag::WMS_SUB, "%{public}s failed, ret %{public}d", where, ret);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setFollowParentWindowLayoutEnabled", ret);
            std::string errorMsg = "[window][setFollowParentWindowLayoutEnabled]msg: Failed";
            APPEND_ERROR_MESSAGE(errorMsg, errMsg);
            task->Reject(env, JsErrUtils::CreateJsError(env, ret, errorMsg));
        }
    };
    napi_status status = napi_send_event(env, asyncTask, napi_eprio_high, "SetFollowParentWindowLayoutEnabled");
    if (status != napi_status::napi_ok) {
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setFollowParentWindowLayoutEnabled",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        napiAsyncTask->Reject(env, CreateJsError(env,
            static_cast<int32_t>(WmErrorCode::WM_ERROR_STATE_ABNORMALLY),
            "[window][setFollowParentWindowLayoutEnabled]msg: Failed to send event"));
    }
    return result;
}

napi_value JsWindow::OnSetReceiveDragEventEnabled(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != INDEX_ONE) {
        TLOGE(WmsLogTag::WMS_EVENT, "argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setReceiveDragEventEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    bool enabled = true;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], enabled)) {
        TLOGE(WmsLogTag::WMS_EVENT, "Failed to convert parameter to enable");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setReceiveDragEventEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    std::shared_ptr<WmErrorCode> errCodePtr = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    const char* const where = __func__;
    auto execute = [weakToken = wptr<Window>(windowToken_), errCodePtr, enabled, where] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_EVENT, "%{public}s window is null", where);
            *errCodePtr = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            return;
        }
        *errCodePtr = ConvertErrorToCode(window->SetReceiveDragEventEnabled(enabled));
        TLOGNI(WmsLogTag::WMS_EVENT, "%{public}s winId: %{public}u, set enable: %{public}u",
            where, window->GetWindowId(), enabled);
    };
    auto complete = [errCodePtr, where](napi_env env, NapiAsyncTask& task, int32_t status) {
        if (*errCodePtr == WmErrorCode::WM_OK) {
            task.Resolve(env, NapiGetUndefined(env));
        } else {
            TLOGNE(WmsLogTag::WMS_EVENT, "%{public}s set failed, result: %{public}d", where, *errCodePtr);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setReceiveDragEventEnabled", *errCodePtr);
            task.Reject(env, JsErrUtils::CreateJsError(env, *errCodePtr,
                "[window][setReceiveDragEventEnabled]msg: set window receive drag failed"));
        }
    };
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnSetReceiveDragEventEnabled",
        env, CreateAsyncTaskWithLastParam(env, nullptr, std::move(execute), std::move(complete), &result));
    return result;
}

napi_value JsWindow::OnIsReceiveDragEventEnabled(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr){
        TLOGE(WmsLogTag::WMS_EVENT, "IsReceiveDragEventEnabled");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isReceiveDragEventEnabled",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY, 
            "[window][isReceiveDragEventEnabled]msg: IsReceiveDragEventEnabled");
    }

    bool isReceiveDragEventEnabled = windowToken_->IsReceiveDragEventEnabled();
    TLOGD(WmsLogTag::WMS_EVENT, "Id=%{public}u, state=%{public}u", windowToken_->GetWindowId(),
        isReceiveDragEventEnabled);
    return CreateJsValue(env, isReceiveDragEventEnabled);
}

napi_value JsWindow::OnSetSeparationTouchEnabled(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != INDEX_ONE) {
        TLOGE(WmsLogTag::WMS_EVENT, "argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSeparationTouchEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    bool enabled = true;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], enabled)) {
        TLOGE(WmsLogTag::WMS_EVENT, "Failed to convert parameter to enable");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSeparationTouchEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    std::shared_ptr<WmErrorCode> errCodePtr = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    const char* const where = __func__;
    auto execute = [weakToken = wptr<Window>(windowToken_), errCodePtr, enabled, where] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_EVENT, "%{public}s window is null", where);
            *errCodePtr = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            return;
        }
        *errCodePtr = ConvertErrorToCode(window->SetSeparationTouchEnabled(enabled));
        TLOGNI(WmsLogTag::WMS_EVENT, "%{public}s winId: %{public}u, set enable: %{public}u",
            where, window->GetWindowId(), enabled);
    };
    auto complete = [errCodePtr, where](napi_env env, NapiAsyncTask& task, int32_t status) {
        if (*errCodePtr == WmErrorCode::WM_OK) {
            task.Resolve(env, NapiGetUndefined(env));
        } else {
            TLOGNE(WmsLogTag::WMS_EVENT, "%{public}s set failed, result: %{public}d", where, *errCodePtr);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setSeparationTouchEnabled", *errCodePtr);
            task.Reject(env, JsErrUtils::CreateJsError(env, *errCodePtr,
                "[window][setSeparationTouchEnabled]msg: set separation touch failed"));
        }
    };
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnSetSeparationTouchEnabled",
        env, CreateAsyncTaskWithLastParam(env, nullptr, std::move(execute), std::move(complete), &result));
    return result;
}

napi_value JsWindow::OnIsSeparationTouchEnabled(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr){
        TLOGE(WmsLogTag::WMS_EVENT, "IsSeparationTouchEnabled");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.isSeparationTouchEnabled",
            WmErrorCode::WM_ERROR_STATE_ABNORMALLY);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY, 
            "[window][isSeparationTouchEnabled]msg: isSeparationTouchEnabled");
    }

    bool isSeparationTouchEnabled = windowToken_->IsSeparationTouchEnabled();
    TLOGD(WmsLogTag::WMS_EVENT, "Id=%{public}u, state=%{public}u", windowToken_->GetWindowId(),
        isSeparationTouchEnabled);
    return CreateJsValue(env, isSeparationTouchEnabled);
}

napi_value JsWindow::OnSetPointerInterceptable(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != INDEX_ONE) {
        TLOGE(WmsLogTag::WMS_EVENT, "argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setPointerInterceptable",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }

    bool isInterceptable = true;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], isInterceptable)) {
        TLOGE(WmsLogTag::WMS_EVENT, "Failed to convert parameter to isInterceptable");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setPointerInterceptable",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM);
    }
    std::shared_ptr<WmErrorCode> errCodePtr = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    const char* const where = __func__;
    auto execute = [weakToken = wptr<Window>(windowToken_), errCodePtr, isInterceptable, where] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_EVENT, "%{public}s window is null", where);
            *errCodePtr = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            return;
        }
        *errCodePtr = ConvertErrorToCode(window->SetPointerInterceptable(isInterceptable));
        TLOGNI(WmsLogTag::WMS_EVENT, "%{public}s winId: %{public}u, set isInterceptable: %{public}u",
            where, window->GetWindowId(), isInterceptable);
    };
    auto complete = [errCodePtr, where](napi_env env, NapiAsyncTask& task, int32_t status) {
        if (*errCodePtr == WmErrorCode::WM_OK) {
            task.Resolve(env, NapiGetUndefined(env));
        } else {
            TLOGNE(WmsLogTag::WMS_EVENT, "%{public}s set failed, result: %{public}d", where, *errCodePtr);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setPointerInterceptable", *errCodePtr);
            task.Reject(env, JsErrUtils::CreateJsError(env, *errCodePtr,
                "[window][setPointerInterceptable]msg: set pointer interceptable failed"));
        }
    };
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnSetPointerInterceptable",
        env, CreateAsyncTaskWithLastParam(env, nullptr, std::move(execute), std::move(complete), &result));
    return result;
}

napi_value JsWindow::OnSetWindowShadowEnabled(napi_env env, napi_callback_info info)
{
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != INDEX_ONE) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "argc is invalid: %{public}zu", argc);
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowShadowEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowShadowEnabled]msg: Mandatory parameters are left unspecified");
    }
    bool enabled = true;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], enabled)) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Failed to convert parameter to enable");
        HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowShadowEnabled",
            WmErrorCode::WM_ERROR_INVALID_PARAM);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            "[window][setWindowShadowEnabled]msg: Convert enable failed");
    }
    std::shared_ptr<WmErrorCode> errCodePtr = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    const char* const where = __func__;
    auto execute = [weakToken = wptr<Window>(windowToken_), errCodePtr, enabled, where] {
        auto window = weakToken.promote();
        if (window == nullptr) {
            TLOGNE(WmsLogTag::WMS_ATTRIBUTE, "%{public}s window is null", where);
            *errCodePtr = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowShadowEnabled", *errCodePtr);
            return;
        }
        *errCodePtr = WM_JS_TO_ERROR_CODE_MAP.at(window->SetWindowShadowEnabled(enabled));
        TLOGNI(WmsLogTag::WMS_ATTRIBUTE, "%{public}s winId: %{public}u, set enable: %{public}u",
            where, window->GetWindowId(), enabled);
    };
    auto complete = [errCodePtr, where](napi_env env, NapiAsyncTask& task, int32_t status) {
        if (*errCodePtr == WmErrorCode::WM_OK) {
            task.Resolve(env, NapiGetUndefined(env));
        } else {
            TLOGNE(WmsLogTag::WMS_ATTRIBUTE, "%{public}s set failed, result: %{public}d", where, *errCodePtr);
            HISTOGRAM_ENUMERATION_ERROR_CODE("ArkUI.window.setWindowShadowEnabled", *errCodePtr);
            task.Reject(env, JsErrUtils::CreateJsError(env, *errCodePtr,
                "[window][setWindowShadowEnabled]"));
        }
    };
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnSetWindowShadowEnabled",
        env, CreateAsyncTaskWithLastParam(env, nullptr, std::move(execute), std::move(complete), &result));
    return result;
}

napi_value JsWindow::OnRestoreMainWindow(napi_env env, napi_callback_info info)
{
    size_t argc = ARG_COUNT_ONE;
    napi_value argv[ONE_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);

    AAFwk::WantParams wantParams;
    if (argc > ARG_COUNT_ZERO) {
        napi_value wantValue = argv[INDEX_ZERO];
        if (wantValue != nullptr && !AppExecFwk::UnwrapWantParams(env, wantValue, wantParams)) {
            TLOGE(WmsLogTag::WMS_LIFE, "Failed to convert parameters to wantParameters");
            return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
                "[window][restoreMainWindow]msg: Failed to convert parameters to wantParameters.");
        }
    }

    std::shared_ptr<WmErrorCode> errCodePtr = std::make_shared<WmErrorCode>(WmErrorCode::WM_OK);
    wptr<Window> windowToken(windowToken_);
    std::shared_ptr<AAFwk::WantParams> parameters = std::make_shared<AAFwk::WantParams>(wantParams);
    NapiAsyncTask::ExecuteCallback execute = [windowToken, errCodePtr, parameters] {
        if (errCodePtr == nullptr || parameters == nullptr) {
            return;
        }
        auto window = windowToken.promote();
        if (window == nullptr) {
            *errCodePtr = WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
            return;
        }
        *errCodePtr = WM_JS_TO_ERROR_CODE_MAP.at(window->RestoreMainWindow(parameters));
    };
    NapiAsyncTask::CompleteCallback complete =
        [errCodePtr, parameters](napi_env env, NapiAsyncTask& task, int32_t status) {
            if (errCodePtr == nullptr || parameters == nullptr) {
                task.Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY));
                return;
            }
            if (*errCodePtr == WmErrorCode::WM_OK) {
                task.Resolve(env, NapiGetUndefined(env));
            } else {
                task.Reject(env, JsErrUtils::CreateJsError(env, *errCodePtr, "Window restore failed."));
            }
        };
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsWindow::OnRestoreMainWindow",
        env, CreateAsyncTaskWithLastParam(env, nullptr, std::move(execute), std::move(complete), &result));
    return result;
}

napi_value JsWindow::SetRotationLocked(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ROTATION, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnSetRotationLocked(env, info) : nullptr;
}
 
napi_value JsWindow::OnSetRotationLocked(napi_env env, napi_callback_info info)
{
    const std::string errMsgPrefix = "[window][setRotationLocked]msg: ";
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_ROTATION, "windowToken is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            errMsgPrefix + "The window is not created or destroyed.");
    }
    if (!Permission::IsSystemCalling()) {
        TLOGE(WmsLogTag::WMS_ROTATION, "permission denied, require system application!");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP, errMsgPrefix + "not system application");
    }
    size_t argc = FOUR_PARAMS_SIZE;
    napi_value argv[FOUR_PARAMS_SIZE] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != 1 || argv[0] == nullptr) {
        TLOGE(WmsLogTag::WMS_ROTATION, "Argc is invalid: %{public}zu.", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM, errMsgPrefix + "parameter is invalid");
    }
    bool locked = false;
    if (!ConvertFromJsValue(env, argv[INDEX_ZERO], locked)) {
        TLOGE(WmsLogTag::WMS_ROTATION, "Failed to convert parameter from jsValue");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_INVALID_PARAM,
            errMsgPrefix + "fail to convert parameter to locked");
    }
    napi_value result = nullptr;
    std::shared_ptr<NapiAsyncTask> napiAsyncTask = CreateEmptyAsyncTask(env, nullptr, &result);
    auto asyncTask = [windowToken = wptr<Window>(windowToken_), locked, env, napiAsyncTask, errMsgPrefix] {
        auto window = windowToken.promote();
        if (!window) {
            TLOGNE(WmsLogTag::WMS_ROTATION, "window is nullptr");
            napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                errMsgPrefix + "The window is not created or destroyed."));
            return;
        }
        auto ret = window->SetRotationLocked(locked);
        auto it = WM_JS_TO_ERROR_CODE_MAP.find(ret);
        WmErrorCode code = (it != WM_JS_TO_ERROR_CODE_MAP.end()) ? it->second : WmErrorCode::WM_ERROR_STATE_ABNORMALLY;
        if (code == WmErrorCode::WM_OK) {
            napiAsyncTask->Resolve(env, NapiGetUndefined(env));
        } else {
            napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, code,
                errMsgPrefix + "set rotation locked failed"));
        }
    };
    if (napi_send_event(env, asyncTask, napi_eprio_high, __func__) != napi_status::napi_ok) {
        napiAsyncTask->Reject(env, JsErrUtils::CreateJsError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            errMsgPrefix + "failed to send event"));
    }
    return result;
}
 
napi_value JsWindow::GetRotationLocked(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ROTATION, "[NAPI]");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnGetRotationLocked(env, info) : nullptr;
}
 
napi_value JsWindow::OnGetRotationLocked(napi_env env, napi_callback_info info)
{
    const std::string errMsgPrefix = "[window][getRotationLocked]msg: ";
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_ROTATION, "window is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
            errMsgPrefix + "The window is not created or destroyed.");
    }
    if (!Permission::IsSystemCalling()) {
        TLOGE(WmsLogTag::WMS_ROTATION, "permission denied, require system application!");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_NOT_SYSTEM_APP, errMsgPrefix + "not system application");
    }
    bool locked = false;
    WmErrorCode code = WM_JS_TO_ERROR_CODE_MAP.at(windowToken_->GetRotationLocked(locked));
    if (code != WmErrorCode::WM_OK) {
        TLOGE(WmsLogTag::WMS_ROTATION, "Get rotation locked failed");
        return NapiThrowError(env, code, errMsgPrefix + "get rotation locked failed");
    }
    TLOGD(WmsLogTag::WMS_ROTATION, "window [%{public}u, %{public}s] locked = %{public}d",
        windowToken_->GetWindowId(), windowToken_->GetWindowName().c_str(), locked);
    return CreateJsValue(env, locked);
}

napi_value JsWindow::IsInWindowPostureMode(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ATTRIBUTE, "IsInWindowPostureMode");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnIsInWindowPostureMode(env, info) : nullptr;
}

napi_value JsWindow::OnWindowPostureModeChange(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ATTRIBUTE, "OnWindowPostureModeChange");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnRegisterWindowPostureModeChange(env, info) : nullptr;
}

napi_value JsWindow::OffWindowPostureModeChange(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_ATTRIBUTE, "OffWindowPostureModeChange");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnUnregisterWindowPostureModeChange(env, info) : nullptr;
}

napi_value JsWindow::OnWindowFocusStateChange(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_FOCUS, "OnWindowFocusStateChange");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnRegisterWindowFocusStateChange(env, info) : nullptr;
}

napi_value JsWindow::OffWindowFocusStateChange(napi_env env, napi_callback_info info)
{
    TLOGD(WmsLogTag::WMS_FOCUS, "OffWindowFocusStateChange");
    JsWindow* me = CheckParamsAndGetThis<JsWindow>(env, info);
    return (me != nullptr) ? me->OnUnregisterWindowFocusStateChange(env, info) : nullptr;
}

napi_value JsWindow::OnIsInWindowPostureMode(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "window is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                              "[window][isInWindowPostureMode]msg: The window is not created or destroyed");
    }
    constexpr size_t argcSize = 1;
    size_t argc = 4;
    napi_value argv[4] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != argcSize) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
                              "[window][isInWindowPostureMode]msg: Incorrect number of parameters.");
    }
    WindowPostureMode postureMode = WindowPostureMode::END;
    WmErrorCode errCode = ParseWindowPostureMode(env, argv[0], postureMode);
    if (errCode != WmErrorCode::WM_OK) {
        return NapiThrowError(env, errCode,
                              "[window][isInWindowPostureMode]msg: parse window posture mode failed.");
    }
    bool result = false;
    if (postureMode == WindowPostureMode::DESKTOP_MODE) {
        result = windowToken_->GetWindowHoverState();
    } else if (postureMode == WindowPostureMode::TENT_MODE) {
        result = windowToken_->GetWindowTentState();
    } else {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "invalid posture mode: %{public}u", static_cast<uint32_t>(postureMode));
        return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
                              "[window][isInWindowPostureMode]msg: Invalid posture mode.");
    }
    auto objValue = CreateJsValue(env, result);
    if (objValue != nullptr) {
        return objValue;
    } else {
        std::string windowName = windowToken_->GetWindowName();
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY, 
            "[window][isInWindowPostureMode]msg: Internal task error, windowName='" + windowName + "'");
    }
}

WmErrorCode JsWindow::ParseWindowPostureMode(napi_env env, napi_value nativeMode, WindowPostureMode& postureMode)
{
    postureMode = WindowPostureMode::END;
    if (nativeMode == nullptr) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "invalid param");
        return WmErrorCode::WM_ERROR_ILLEGAL_PARAM;
    }
    uint32_t resultValue = 0;
    WmErrorCode errCode = WmErrorCode::WM_OK;
    CHECK_NAPI_RETCODE(
        errCode, WmErrorCode::WM_ERROR_ILLEGAL_PARAM, napi_get_value_uint32(env, nativeMode, &resultValue));
    if (errCode != WmErrorCode::WM_OK) {
        return errCode;
    }
    if (resultValue < static_cast<uint32_t>(WindowPostureMode::START) ||
            resultValue >= static_cast<uint32_t>(WindowPostureMode::END)) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "invalid posture mode: %{public}u", resultValue);
        return WmErrorCode::WM_ERROR_ILLEGAL_PARAM;
    }
    postureMode = static_cast<WindowPostureMode>(resultValue);
    return WmErrorCode::WM_OK;
}

napi_value JsWindow::OnRegisterWindowPostureModeChange(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Window is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                              "[window][onWindowPostureModeChange]msg: The window is not created or destroyed.");
    }
    sptr<Window> windowToken = windowToken_;
    constexpr size_t argcSize = 2;
    size_t argc = 4;
    napi_value argv[4] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != argcSize) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
                              "[window][onWindowPostureModeChange]msg: Incorrect number of parameters.");
    }
    WindowPostureMode postureMode = WindowPostureMode::END;
    errCode = ParseWindowPostureMode(env, argv[0], postureMode);
    if (errCode != WmErrorCode::WM_OK) {
        return NapiThrowError(env, errCode,
                              "[window][onWindowPostureModeChange]msg: parse window posture mode failed.");
    }
    size_t cbIndex = argc - 1;
    napi_value callback = argv[cbIndex];
    if (!NapiIsCallable(env, callback)) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Callback(info->argv[%{public}zu]) is not callable", cbIndex);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
                              "[window][onWindowPostureModeChange]msg: Callback is not callable.");
    }
    auto ret = registerManager_->RegisterWindowPostureModeListener(env, windowToken, callback, postureMode);
    if (ret != WmErrorCode::WM_OK) {
        return NapiThrowError(env, ret, "[window][onWindowPostureModeChange]msg: Register listener failed.");
    }
    TLOGI(WmsLogTag::WMS_ATTRIBUTE, "Id=%{public}u, mode=%{public}u", windowToken->GetWindowId(),
        static_cast<uint32_t>(postureMode));
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnUnregisterWindowPostureModeChange(napi_env env, napi_callback_info info)
{
    WmErrorCode errCode = WmErrorCode::WM_OK;
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Window is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                              "[window][offWindowPostureModeChange]msg: The window is not created or destroyed.");
    }
    sptr<Window> windowToken = windowToken_;
    constexpr size_t argcMin = 1;
    constexpr size_t argcMax = 2;
    size_t argc = 4;
    napi_value argv[4] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < argcMin || argc > argcMax) {
        TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
                              "[window][offWindowPostureModeChange]msg: Incorrect number of parameters.");
    }
    WindowPostureMode postureMode = WindowPostureMode::END;
    errCode = ParseWindowPostureMode(env, argv[0], postureMode);
    if (errCode != WmErrorCode::WM_OK) {
        return NapiThrowError(env, errCode,
                              "[window][offWindowPostureModeChange]msg: parse window posture mode failed.");
    }
    napi_value callback = nullptr;
    if(argc > 1) {
        size_t cbIndex = argc - 1;
        callback = argv[cbIndex];
        if (!NapiIsCallable(env, callback)) {
            TLOGE(WmsLogTag::WMS_ATTRIBUTE, "Callback(info->argv[%{public}zu]) is not callable", cbIndex);
            return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
                                "[window][offWindowPostureModeChange]msg: Callback is not callable.");
        }
    }
    auto ret = registerManager_->UnregisterWindowPostureModeListener(env, windowToken, callback, postureMode);
    if (ret != WmErrorCode::WM_OK) {
        return NapiThrowError(env, ret, "[window][offWindowPostureModeChange]msg: Unregister listener failed.");
    }
    TLOGI(WmsLogTag::WMS_ATTRIBUTE, "Id=%{public}u, mode=%{public}u", windowToken->GetWindowId(),
        static_cast<uint32_t>(postureMode));
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnRegisterWindowFocusStateChange(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        TLOGE(WmsLogTag::WMS_FOCUS, "Window is nullptr");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                              "[window][onWindowFocusStateChange]msg: The window is not created or destroyed.");
    }
    sptr<Window> windowToken = windowToken_;
    constexpr size_t argcSize = 1;
    size_t argc = 2;
    napi_value argv[2] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc != argcSize) {
        TLOGE(WmsLogTag::WMS_FOCUS, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
                              "[window][onWindowFocusStateChange]msg: Incorrect number of parameters.");
    }
    napi_value callback = argv[0];
    if (!NapiIsCallable(env, callback)) {
        TLOGE(WmsLogTag::WMS_FOCUS, "Callback(argv[0]) is not callable");
        return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
                              "[window][onWindowFocusStateChange]msg: Callback is not callable.");
    }
    WmErrorCode ret = WmErrorCode::WM_OK;
    std::string errMsgPrefix = "[window][onWindowFocusStateChange]msg: ";
    std::string errMsg;
    ret = registerManager_->RegisterListener(windowToken, WINDOW_FOCUS_STATE_CHANGE_CB,
        CaseType::CASE_WINDOW, env, callback, errMsg);
    if (ret != WmErrorCode::WM_OK) {
        return NapiThrowError(env, ret, errMsgPrefix + (errMsg.empty() ? "Register listener failed." : errMsg));
    }
    TLOGI(WmsLogTag::WMS_FOCUS, "Id=%{public}u", windowToken->GetWindowId());
    return NapiGetUndefined(env);
}

napi_value JsWindow::OnUnregisterWindowFocusStateChange(napi_env env, napi_callback_info info)
{
    if (windowToken_ == nullptr) {
        if (isDestroyed_) {
            TLOGI(WmsLogTag::WMS_LIFE, "window is already destroy, ignore.");
            return NapiGetUndefined(env);
        } else {
            TLOGE(WmsLogTag::WMS_FOCUS, "Window is nullptr");
            return NapiThrowError(env, WmErrorCode::WM_ERROR_STATE_ABNORMALLY,
                                  "[window][offWindowFocusStateChange]msg: The window is not created or destroyed.");
        }
    }
    sptr<Window> windowToken = windowToken_;
    constexpr size_t argcMax = 1;
    size_t argc = 2;
    napi_value argv[2] = { nullptr };
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc > argcMax) {
        TLOGE(WmsLogTag::WMS_FOCUS, "Argc is invalid: %{public}zu", argc);
        return NapiThrowError(env, WmErrorCode::WM_ERROR_ILLEGAL_PARAM,
                              "[window][offWindowFocusStateChange]msg: Incorrect number of parameters.");
    }
    napi_value callback = nullptr;
    if (argc > 0) {
        callback = argv[0];
        if (!NapiIsCallable(env, callback)) {
            callback = nullptr;
        }
    }
    WmErrorCode ret = WmErrorCode::WM_OK;
    std::string errMsgPrefix = "[window][offWindowFocusStateChange]msg: ";
    std::string errMsg;
    ret = registerManager_->UnregisterListener(windowToken, WINDOW_FOCUS_STATE_CHANGE_CB,
        CaseType::CASE_WINDOW, env, callback, errMsg);
    if (ret != WmErrorCode::WM_OK) {
        return NapiThrowError(env, ret, errMsgPrefix + (errMsg.empty() ? "Unregister listener failed." : errMsg));
    }
    TLOGI(WmsLogTag::WMS_FOCUS, "Id=%{public}u", windowToken->GetWindowId());
    return NapiGetUndefined(env);
}

void BindFunctions(napi_env env, napi_value object, const char* moduleName)
{
    BindNativeFunction(env, object, "startMoving", moduleName, JsWindow::StartMoving);
    BindNativeFunction(env, object, "startMovingWithOptions", moduleName, JsWindow::StartMovingWithOptions);
    BindNativeFunction(env, object, "stopMoving", moduleName, JsWindow::StopMoving);
    BindNativeFunction(env, object, "show", moduleName, JsWindow::Show);
    BindNativeFunction(env, object, "showWindow", moduleName, JsWindow::ShowWindow);
    BindNativeFunction(env, object, "showWithAnimation", moduleName, JsWindow::ShowWithAnimation);
    BindNativeFunction(env, object, "destroy", moduleName, JsWindow::Destroy);
    BindNativeFunction(env, object, "destroyWindow", moduleName, JsWindow::DestroyWindow);
    BindNativeFunction(env, object, "hide", moduleName, JsWindow::Hide);
    BindNativeFunction(env, object, "hideWithAnimation", moduleName, JsWindow::HideWithAnimation);
    BindNativeFunction(env, object, "recover", moduleName, JsWindow::Recover);
    BindNativeFunction(env, object, "restore", moduleName, JsWindow::Restore);
    BindNativeFunction(env, object, "restoreMainWindow", moduleName, JsWindow::RestoreMainWindow);
    BindNativeFunction(env, object, "moveTo", moduleName, JsWindow::MoveTo);
    BindNativeFunction(env, object, "moveWindowTo", moduleName, JsWindow::MoveWindowTo);
    BindNativeFunction(env, object, "moveWindowToAsync", moduleName, JsWindow::MoveWindowToAsync);
    BindNativeFunction(env, object, "moveWindowToGlobal", moduleName, JsWindow::MoveWindowToGlobal);
    BindNativeFunction(env, object, "attachLayoutToParentWindow", moduleName, JsWindow::AttachLayoutToParentWindow);
    BindNativeFunction(env, object, "detachLayoutToParentWindow", moduleName, JsWindow::DetachLayoutToParentWindow);
    BindNativeFunction(env, object, "moveWindowToGlobalDisplay", moduleName, JsWindow::MoveWindowToGlobalDisplay);
    BindNativeFunction(env, object, "getGlobalRect", moduleName, JsWindow::GetGlobalScaledRect);
    BindNativeFunction(env, object, "resetSize", moduleName, JsWindow::Resize);
    BindNativeFunction(env, object, "resize", moduleName, JsWindow::ResizeWindow);
    BindNativeFunction(env, object, "resizeAsync", moduleName, JsWindow::ResizeWindowAsync);
    BindNativeFunction(env, object, "clientToGlobalDisplay", moduleName, JsWindow::ClientToGlobalDisplay);
    BindNativeFunction(env, object, "globalDisplayToClient", moduleName, JsWindow::GlobalDisplayToClient);
    BindNativeFunction(env, object, "setWindowType", moduleName, JsWindow::SetWindowType);
    BindNativeFunction(env, object, "setWindowMode", moduleName, JsWindow::SetWindowMode);
    BindNativeFunction(env, object, "getProperties", moduleName, JsWindow::GetProperties);
    BindNativeFunction(env, object, "getWindowProperties", moduleName, JsWindow::GetWindowPropertiesSync);
    BindNativeFunction(env, object, "on", moduleName, JsWindow::RegisterWindowCallback);
    BindNativeFunction(env, object, "off", moduleName, JsWindow::UnregisterWindowCallback);
    BindNativeFunction(env, object, "bindDialogTarget", moduleName, JsWindow::BindDialogTarget);
    BindNativeFunction(env, object, "setDialogBackGestureEnabled", moduleName, JsWindow::SetDialogBackGestureEnabled);
    BindNativeFunction(env, object, "loadContent", moduleName, JsWindow::LoadContent);
    BindNativeFunction(env, object, "loadContentByName", moduleName, JsWindow::LoadContentByName);
    BindNativeFunction(env, object, "getUIContext", moduleName, JsWindow::GetUIContext);
    BindNativeFunction(env, object, "setUIContent", moduleName, JsWindow::SetUIContent);
    BindNativeFunction(env, object, "setFullScreen", moduleName, JsWindow::SetFullScreen);
    BindNativeFunction(env, object, "setLayoutFullScreen", moduleName, JsWindow::SetLayoutFullScreen);
    BindNativeFunction(env, object, "setTitleAndDockHoverShown",
        moduleName, JsWindow::SetTitleAndDockHoverShown);
    BindNativeFunction(env, object, "setWindowLayoutFullScreen", moduleName, JsWindow::SetWindowLayoutFullScreen);
    BindNativeFunction(env, object, "setSystemBarEnable", moduleName, JsWindow::SetSystemBarEnable);
    BindNativeFunction(env, object, "setWindowSystemBarEnable", moduleName, JsWindow::SetWindowSystemBarEnable);
    BindNativeFunction(env, object, "setSystemBarProperties", moduleName, JsWindow::SetSystemBarProperties);
    BindNativeFunction(env, object, "getWindowSystemBarProperties",
        moduleName, JsWindow::GetWindowSystemBarPropertiesSync);
    BindNativeFunction(env, object, "setWindowSystemBarProperties",
        moduleName, JsWindow::SetWindowSystemBarProperties);
    BindNativeFunction(env, object, "setStatusBarColor", moduleName, JsWindow::SetStatusBarColor);
    BindNativeFunction(env, object, "getStatusBarProperty", moduleName, JsWindow::GetStatusBarProperty);
    BindNativeFunction(env, object, "getWindowStateSnapshot", moduleName, JsWindow::GetWindowStateSnapshot);
    BindNativeFunction(env, object, "getAvoidArea", moduleName, JsWindow::GetAvoidArea);
    BindNativeFunction(env, object, "getWindowAvoidArea", moduleName, JsWindow::GetWindowAvoidAreaSync);
    BindNativeFunction(env, object, "getWindowAvoidAreaIgnoringVisibility",
        moduleName, JsWindow::GetWindowAvoidAreaIgnoringVisibilitySync);
    BindNativeFunction(env, object, "isShowing", moduleName, JsWindow::IsShowing);
    BindNativeFunction(env, object, "isWindowShowing", moduleName, JsWindow::IsWindowShowingSync);
    BindNativeFunction(env, object, "isSupportWideGamut", moduleName, JsWindow::IsSupportWideGamut);
    BindNativeFunction(env, object, "isWindowSupportWideGamut", moduleName, JsWindow::IsWindowSupportWideGamut);
    BindNativeFunction(env, object, "setColorSpace", moduleName, JsWindow::SetColorSpace);
    BindNativeFunction(env, object, "setWindowColorSpace", moduleName, JsWindow::SetWindowColorSpace);
    BindNativeFunction(env, object, "getColorSpace", moduleName, JsWindow::GetColorSpace);
    BindNativeFunction(env, object, "getWindowColorSpace", moduleName, JsWindow::GetWindowColorSpaceSync);
    BindNativeFunction(env, object, "setBackgroundColor", moduleName, JsWindow::SetBackgroundColor);
    BindNativeFunction(env, object, "setWindowBackgroundColor", moduleName, JsWindow::SetWindowBackgroundColorSync);
    BindNativeFunction(env, object, "setBrightness", moduleName, JsWindow::SetBrightness);
    BindNativeFunction(env, object, "setWindowBrightness", moduleName, JsWindow::SetWindowBrightness);
    BindNativeFunction(env, object, "setTopmost", moduleName, JsWindow::SetTopmost);
    BindNativeFunction(env, object, "setSubWindowZLevel", moduleName, JsWindow::SetSubWindowZLevel);
    BindNativeFunction(env, object, "getSubWindowZLevel", moduleName, JsWindow::GetSubWindowZLevel);
    BindNativeFunction(env, object, "setWindowTopmost", moduleName, JsWindow::SetWindowTopmost);
    BindNativeFunction(env, object, "setWindowDelayRaiseOnDrag", moduleName, JsWindow::SetWindowDelayRaiseOnDrag);
    BindNativeFunction(env, object, "setDimBehind", moduleName, JsWindow::SetDimBehind);
    BindNativeFunction(env, object, "setFocusable", moduleName, JsWindow::SetFocusable);
    BindNativeFunction(env, object, "setWindowFocusable", moduleName, JsWindow::SetWindowFocusable);
    BindNativeFunction(env, object, "setKeepScreenOn", moduleName, JsWindow::SetKeepScreenOn);
    BindNativeFunction(env, object, "setWindowKeepScreenOn", moduleName, JsWindow::SetWindowKeepScreenOn);
    BindNativeFunction(env, object, "setWakeUpScreen", moduleName, JsWindow::SetWakeUpScreen);
    BindNativeFunction(env, object, "setOutsideTouchable", moduleName, JsWindow::SetOutsideTouchable);
    BindNativeFunction(env, object, "setPrivacyMode", moduleName, JsWindow::SetPrivacyMode);
    BindNativeFunction(env, object, "setWindowPrivacyMode", moduleName, JsWindow::SetWindowPrivacyMode);
    BindNativeFunction(env, object, "setTouchable", moduleName, JsWindow::SetTouchable);
    BindNativeFunction(env, object, "setTouchableAreas", moduleName, JsWindow::SetTouchableAreas);
    BindNativeFunction(env, object, "setWindowTouchable", moduleName, JsWindow::SetWindowTouchable);
    BindNativeFunction(env, object, "setTransparent", moduleName, JsWindow::SetTransparent);
    BindNativeFunction(env, object, "changeCallingWindowId", moduleName, JsWindow::ChangeCallingWindowId);
    BindNativeFunction(env, object, "setSnapshotSkip", moduleName, JsWindow::SetSnapshotSkip);
    BindNativeFunction(env, object, "raiseToAppTop", moduleName, JsWindow::RaiseToAppTop);
    BindNativeFunction(env, object, "disableWindowDecor", moduleName, JsWindow::DisableWindowDecor);
    BindNativeFunction(env, object, "dump", moduleName, JsWindow::Dump);
    BindNativeFunction(env, object, "setForbidSplitMove", moduleName, JsWindow::SetForbidSplitMove);
    BindNativeFunction(env, object, "setPreferredOrientation", moduleName, JsWindow::SetPreferredOrientation);
    BindNativeFunction(env, object, "setPreferredOrientationWithResult", moduleName, JsWindow::SetPreferredOrientationWithResult);
    BindNativeFunction(env, object, "getPreferredOrientation", moduleName, JsWindow::GetPreferredOrientation);
    BindNativeFunction(env, object, "convertOrientationAndRotation",
        moduleName, JsWindow::ConvertOrientationAndRotation);
    BindNativeFunction(env, object, "opacity", moduleName, JsWindow::Opacity);
    BindNativeFunction(env, object, "scale", moduleName, JsWindow::Scale);
    BindNativeFunction(env, object, "rotate", moduleName, JsWindow::Rotate);
    BindNativeFunction(env, object, "translate", moduleName, JsWindow::Translate);
    BindNativeFunction(env, object, "getTransitionController", moduleName, JsWindow::GetTransitionController);
    BindNativeFunction(env, object, "snapshot", moduleName, JsWindow::Snapshot);
    BindNativeFunction(env, object, "snapshotSync", moduleName, JsWindow::SnapshotSync);
    BindNativeFunction(env, object, "snapshotIgnorePrivacy", moduleName, JsWindow::SnapshotIgnorePrivacy);
    BindNativeFunction(env, object, "setCornerRadius", moduleName, JsWindow::SetCornerRadius);
    BindNativeFunction(env, object, "setWindowCornerRadius", moduleName, JsWindow::SetWindowCornerRadius);
    BindNativeFunction(env, object, "getWindowCornerRadius", moduleName, JsWindow::GetWindowCornerRadius);
    BindNativeFunction(env, object, "setShadow", moduleName, JsWindow::SetShadow);
    BindNativeFunction(env, object, "setWindowShadowRadius", moduleName, JsWindow::SetWindowShadowRadius);
    BindNativeFunction(env, object, "setBlur", moduleName, JsWindow::SetBlur);
    BindNativeFunction(env, object, "setBackdropBlur", moduleName, JsWindow::SetBackdropBlur);
    BindNativeFunction(env, object, "setBackdropBlurStyle", moduleName, JsWindow::SetBackdropBlurStyle);
    BindNativeFunction(env, object, "setAspectRatio", moduleName, JsWindow::SetAspectRatio);
    BindNativeFunction(env, object, "setContentAspectRatio", moduleName, JsWindow::SetContentAspectRatio);
    BindNativeFunction(env, object, "resetAspectRatio", moduleName, JsWindow::ResetAspectRatio);
    BindNativeFunction(env, object, "setWaterMarkFlag", moduleName, JsWindow::SetWaterMarkFlag);
    BindNativeFunction(env, object, "setHandwritingFlag", moduleName, JsWindow::SetHandwritingFlag);
    BindNativeFunction(env, object, "minimize", moduleName, JsWindow::Minimize);
    BindNativeFunction(env, object, "maximize", moduleName, JsWindow::Maximize);
    BindNativeFunction(env, object, "maximizeWithOptions", moduleName, JsWindow::MaximizeWithOptions);
    BindNativeFunction(env, object, "setResizeByDragEnabled", moduleName, JsWindow::SetResizeByDragEnabled);
    BindNativeFunction(env, object, "setRaiseByClickEnabled", moduleName, JsWindow::SetRaiseByClickEnabled);
    BindNativeFunction(env, object, "setMainWindowRaiseByClickEnabled", moduleName,
        JsWindow::SetMainWindowRaiseByClickEnabled);
    BindNativeFunction(env, object, "raiseAboveTarget", moduleName, JsWindow::RaiseAboveTarget);
    BindNativeFunction(env, object, "raiseMainWindowAboveTarget", moduleName, JsWindow::RaiseMainWindowAboveTarget);
    BindNativeFunction(env, object, "hideNonSystemFloatingWindows", moduleName,
        JsWindow::HideNonSystemFloatingWindows);
    BindNativeFunction(env, object, "keepKeyboardOnFocus", moduleName, JsWindow::KeepKeyboardOnFocus);
    BindNativeFunction(env, object, "setWindowLimits", moduleName, JsWindow::SetWindowLimits);
    BindNativeFunction(env, object, "getWindowLimits", moduleName, JsWindow::GetWindowLimits);
    BindNativeFunction(env, object, "getWindowLimitsVP", moduleName, JsWindow::GetWindowLimitsVP);
    BindNativeFunction(env, object, "setSpecificSystemBarEnabled", moduleName, JsWindow::SetSpecificSystemBarEnabled);
    BindNativeFunction(env, object, "setSingleFrameComposerEnabled", moduleName,
        JsWindow::SetSingleFrameComposerEnabled);
    BindNativeFunction(env, object, "enableLandscapeMultiWindow", moduleName, JsWindow::EnableLandscapeMultiWindow);
    BindNativeFunction(env, object, "disableLandscapeMultiWindow", moduleName, JsWindow::DisableLandscapeMultiWindow);
    BindNativeFunction(env, object, "setWindowTitle", moduleName, JsWindow::SetWindowTitle);
    BindNativeFunction(env, object, "setWindowDecorVisible", moduleName, JsWindow::SetWindowDecorVisible);
    BindNativeFunction(env, object, "getWindowDecorVisible", moduleName, JsWindow::GetWindowDecorVisible);
    BindNativeFunction(env, object, "setWindowTitleMoveEnabled", moduleName, JsWindow::SetWindowTitleMoveEnabled);
    BindNativeFunction(env, object, "setSubWindowModal", moduleName, JsWindow::SetSubWindowModal);
    BindNativeFunction(env, object, "setFollowParentMultiScreenPolicy",
        moduleName, JsWindow::SetFollowParentMultiScreenPolicy);
    BindNativeFunction(env, object, "setWindowTransitionAnimation",
        moduleName, JsWindow::SetWindowTransitionAnimation);
    BindNativeFunction(env, object, "getWindowTransitionAnimation",
        moduleName, JsWindow::GetWindowTransitionAnimation);
    BindNativeFunction(env, object, "enableDrag", moduleName, JsWindow::EnableDrag);
    BindNativeFunction(env, object, "setWindowDecorHeight", moduleName, JsWindow::SetWindowDecorHeight);
    BindNativeFunction(env, object, "getWindowDecorHeight", moduleName, JsWindow::GetWindowDecorHeight);
    BindNativeFunction(env, object, "setDecorButtonStyle", moduleName, JsWindow::SetDecorButtonStyle);
    BindNativeFunction(env, object, "getDecorButtonStyle", moduleName, JsWindow::GetDecorButtonStyle);
    BindNativeFunction(env, object, "getTitleButtonRect", moduleName, JsWindow::GetTitleButtonRect);
    BindNativeFunction(env, object, "setWindowTitleButtonVisible", moduleName, JsWindow::SetWindowTitleButtonVisible);
    BindNativeFunction(env, object, "setWindowContainerColor", moduleName, JsWindow::SetWindowContainerColor);
    BindNativeFunction(env, object, "setWindowContainerModalColor", moduleName, JsWindow::SetWindowContainerModalColor);
    BindNativeFunction(env, object, "setWindowMask", moduleName, JsWindow::SetWindowMask);
    BindNativeFunction(env, object, "setWindowMaskWithAlpha", moduleName, JsWindow::SetWindowMaskWithAlpha);
    BindNativeFunction(env, object, "setTitleButtonVisible", moduleName, JsWindow::SetTitleButtonVisible);
    BindNativeFunction(env, object, "clearWindowMask", moduleName, JsWindow::ClearWindowMask);
    BindNativeFunction(env, object, "setWindowGrayScale", moduleName, JsWindow::SetWindowGrayScale);
    BindNativeFunction(env, object, "setImmersiveModeEnabledState", moduleName, JsWindow::SetImmersiveModeEnabledState);
    BindNativeFunction(env, object, "getImmersiveModeEnabledState", moduleName, JsWindow::GetImmersiveModeEnabledState);
    BindNativeFunction(env, object, "getWindowStatus", moduleName, JsWindow::GetWindowStatus);
    BindNativeFunction(env, object, "isFocused", moduleName, JsWindow::IsFocused);
    BindNativeFunction(env, object, "requestFocus", moduleName, JsWindow::RequestFocus);
    BindNativeFunction(env, object, "createSubWindowWithOptions", moduleName, JsWindow::CreateSubWindowWithOptions);
    BindNativeFunction(env, object, "setParentWindow", moduleName, JsWindow::SetParentWindow);
    BindNativeFunction(env, object, "bindWindowCrossProcess", moduleName,
        JsWindow::BindWindowCrossProcess);
    BindNativeFunction(env, object, "getParentWindow", moduleName, JsWindow::GetParentWindow);
    BindNativeFunction(env, object, "setGestureBackEnabled", moduleName, JsWindow::SetGestureBackEnabled);
    BindNativeFunction(env, object, "isGestureBackEnabled", moduleName, JsWindow::GetGestureBackEnabled);
    BindNativeFunction(env, object, "setFloatNavigationAvoidAreaEnabled", moduleName,
        JsWindow::SetFloatNavigationAvoidAreaEnabled);
    BindNativeFunction(env, object, "isFloatNavigationAvoidAreaEnabled", moduleName,
        JsWindow::IsFloatNavigationAvoidAreaEnabled);
    BindNativeFunction(env, object, "getWindowDensityInfo", moduleName, JsWindow::GetWindowDensityInfo);
    BindNativeFunction(env, object, "setDefaultDensityEnabled", moduleName, JsWindow::SetDefaultDensityEnabled);
    BindNativeFunction(env, object, "isMainWindowFullScreenAcrossDisplays", moduleName,
        JsWindow::IsMainWindowFullScreenAcrossDisplays);
    BindNativeFunction(env, object, "setSystemAvoidAreaEnabled", moduleName, JsWindow::SetSystemAvoidAreaEnabled);
    BindNativeFunction(env, object, "isSystemAvoidAreaEnabled", moduleName, JsWindow::IsSystemAvoidAreaEnabled);
    BindNativeFunction(env, object, "setExclusivelyHighlighted", moduleName, JsWindow::SetExclusivelyHighlighted);
    BindNativeFunction(env, object, "isWindowHighlighted", moduleName, JsWindow::IsWindowHighlighted);
    BindNativeFunction(env, object, "setDragKeyFramePolicy", moduleName, JsWindow::SetDragKeyFramePolicy);
    BindNativeFunction(env, object, "setSupportedWindowModes", moduleName, JsWindow::SetSupportedWindowModes);
    BindNativeFunction(env, object, "setRelativePositionToParentWindowEnabled", moduleName,
        JsWindow::SetRelativePositionToParentWindowEnabled);
    BindNativeFunction(env, object, "setFollowParentWindowLayoutEnabled", moduleName,
        JsWindow::SetFollowParentWindowLayoutEnabled);
    BindNativeFunction(env, object, "setReceiveDragEventEnabled", moduleName, JsWindow::SetReceiveDragEventEnabled);
    BindNativeFunction(env, object, "isReceiveDragEventEnabled", moduleName, JsWindow::IsReceiveDragEventEnabled);
    BindNativeFunction(env, object, "setSeparationTouchEnabled", moduleName, JsWindow::SetSeparationTouchEnabled);
    BindNativeFunction(env, object, "isSeparationTouchEnabled", moduleName, JsWindow::IsSeparationTouchEnabled);
    BindNativeFunction(env, object, "setPointerInterceptable", moduleName, JsWindow::SetPointerInterceptable);
    BindNativeFunction(env, object, "setWindowShadowEnabled", moduleName, JsWindow::SetWindowShadowEnabled);
    BindNativeFunction(env, object, "isImmersiveLayout", moduleName, JsWindow::IsImmersiveLayout);
    BindNativeFunction(env, object, "isInFreeWindowMode", moduleName, JsWindow::IsInFreeWindowMode);
    BindNativeFunction(env, object, "setRotationLocked", moduleName, JsWindow::SetRotationLocked);
    BindNativeFunction(env, object, "getRotationLocked", moduleName, JsWindow::GetRotationLocked);
    BindNativeFunction(env, object, "isInWindowPostureMode", moduleName, JsWindow::IsInWindowPostureMode);
    BindNativeFunction(env, object, "onWindowPostureModeChange", moduleName, JsWindow::OnWindowPostureModeChange);
    BindNativeFunction(env, object, "offWindowPostureModeChange", moduleName, JsWindow::OffWindowPostureModeChange);
    BindNativeFunction(env, object, "onWindowFocusStateChange", moduleName, JsWindow::OnWindowFocusStateChange);
    BindNativeFunction(env, object, "offWindowFocusStateChange", moduleName, JsWindow::OffWindowFocusStateChange);
    BindNativeFunction(env, object, "getAvoidAreaInsets", moduleName, JsWindow::GetAvoidAreaInsets);
    BindNativeFunction(env, object, "onAvoidAreaInsetsChange", moduleName, JsWindow::OnAvoidAreaInsetsChange);
    BindNativeFunction(env, object, "offAvoidAreaInsetsChange", moduleName, JsWindow::OffAvoidAreaInsetsChange);
}
}  // namespace Rosen
}  // namespace OHOS
