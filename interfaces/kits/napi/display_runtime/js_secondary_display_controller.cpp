/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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

#include "js_secondary_display_controller.h"

#include <new>
#include <map>
#include <mutex>

#include "js_err_utils.h"
#include "js_runtime_utils.h"
#include "native_engine/native_reference.h"
#include "js_display.h"
#include "window_manager_hilog.h"
#include "singleton_container.h"
#include "display_histogram_management.h"

namespace OHOS {
namespace Rosen {
using namespace AbilityRuntime;
namespace {
constexpr int32_t HISTOGRAM_BOOLEAN_COUNTS = 1;
constexpr size_t ARGC_ONE = 1;
}  // namespace

static bool NapiIsCallable(napi_env env, napi_value value)
{
    bool result = false;
    napi_is_callable(env, value, &result);
    return result;
}

static DmErrorCode GetJsDmErrorCode(DMError error)
{
    auto iter = DM_JS_TO_ERROR_CODE_MAP.find(error);
    if (iter != DM_JS_TO_ERROR_CODE_MAP.end()) {
        return iter->second;
    }
    return DmErrorCode::DM_ERROR_SYSTEM_INNORMAL;
}

bool JsSecondaryDisplayAvailableListener::IsCallbackRegistered(napi_value callback)
{
    for (auto& ref : callbacks_) {
        if (ref == nullptr) {
            continue;
        }
        napi_value value = ref->Get();
        bool isEquals = false;
        napi_strict_equals(env_, value, callback, &isEquals);
        if (isEquals) {
            return true;
        }
    }
    return false;
}

void JsSecondaryDisplayAvailableListener::AddCallback(napi_value callback)
{
    std::lock_guard<std::mutex> lock(mtx_);
    if (IsCallbackRegistered(callback)) {
        return;
    }
    napi_ref result = nullptr;
    napi_create_reference(env_, callback, 1, &result);
    auto callbackRef = std::unique_ptr<NativeReference>(
        reinterpret_cast<NativeReference*>(result));
    callbacks_.push_back(std::move(callbackRef));
}

void JsSecondaryDisplayAvailableListener::RemoveCallback(napi_value callback)
{
    std::lock_guard<std::mutex> lock(mtx_);
    for (auto iter = callbacks_.begin(); iter != callbacks_.end(); ++iter) {
        if (*iter == nullptr) {
            continue;
        }
        napi_value value = (*iter)->Get();
        bool isEquals = false;
        napi_strict_equals(env_, value, callback, &isEquals);
        if (isEquals) {
            callbacks_.erase(iter);
            return;
        }
    }
}

bool JsSecondaryDisplayAvailableListener::IsEmpty()
{
    std::lock_guard<std::mutex> lock(mtx_);
    return callbacks_.empty();
}

void JsSecondaryDisplayAvailableListener::RemoveAllCallbacks()
{
    std::lock_guard<std::mutex> lock(mtx_);
    callbacks_.clear();
}

void JsSecondaryDisplayAvailableListener::OnSecondaryDisplayAvailable(bool isAvailable)
{
    auto napiTask = [self = weakRef_, isAvailable, env = env_]() {
        auto thisListener = self.promote();
        if (thisListener == nullptr || env == nullptr) {
            return;
        }
        std::vector<napi_value> callbackList;
        {
            std::lock_guard<std::mutex> lock(thisListener->mtx_);
            for (auto& ref : thisListener->callbacks_) {
                if (ref == nullptr) {
                    continue;
                }
                napi_value callback = ref->Get();
                if (callback != nullptr) {
                    callbackList.push_back(callback);
                }
            }
        }
        for (auto& callback : callbackList) {
            napi_value event = nullptr;
            napi_value value = nullptr;
            if (napi_create_object(env, &event) != napi_ok ||
                napi_get_boolean(env, isAvailable, &value) != napi_ok ||
                napi_set_named_property(env, event, "isAvailable", value) != napi_ok) {
                TLOGE(WmsLogTag::DMS, "notify failed: create event object error");
                continue;
            }
            napi_call_function(env, nullptr, callback, ARGC_ONE, &event, nullptr);
        }
    };
    if (env_ != nullptr) {
        napi_status ret = napi_send_event(env_, napiTask, napi_eprio_immediate,
            "OnSecondaryDisplayAvailable");
        if (ret != napi_status::napi_ok) {
            TLOGE(WmsLogTag::DMS, "[controller] napi_send_event failed");
        }
    } else {
        TLOGE(WmsLogTag::DMS, "[controller] env is nullptr");
    }
}

void BindControllerFunctions(napi_env env, napi_value object)
{
    const char* moduleName = "JsSecondaryDisplayController";
    BindNativeFunction(env, object, "isSecondaryDisplayAvailable", moduleName,
        JsSecondaryDisplayController::IsSecondaryDisplayAvailable);
    BindNativeFunction(env, object, "onSecondaryDisplayAvailable", moduleName,
        JsSecondaryDisplayController::OnSecondaryDisplayAvailable);
    BindNativeFunction(env, object, "offSecondaryDisplayAvailable", moduleName,
        JsSecondaryDisplayController::OffSecondaryDisplayAvailable);
    BindNativeFunction(env, object, "startSecondaryDisplay", moduleName,
        JsSecondaryDisplayController::Start);
    BindNativeFunction(env, object, "stopSecondaryDisplay", moduleName,
        JsSecondaryDisplayController::Stop);
}

napi_value CreateJsSecondaryDisplayControllerObject(napi_env env,
    const sptr<DisplayManager::SecondaryDisplayController>& controller)
{
    TLOGI(WmsLogTag::DMS, "CreateJsSecondaryDisplayControllerObject");
    napi_value objValue = nullptr;
    napi_status status = napi_create_object(env, &objValue);
    if (status != napi_ok || objValue == nullptr) {
        TLOGE(WmsLogTag::DMS, "failed to create js obj, error:%{public}d", status);
        return NapiGetUndefined(env);
    }
    std::unique_ptr<JsSecondaryDisplayController> jsController =
        std::make_unique<JsSecondaryDisplayController>(controller);
    napi_wrap(env, objValue, jsController.release(), JsSecondaryDisplayController::Finalizer, nullptr, nullptr);
    BindControllerFunctions(env, objValue);
    return objValue;
}

JsSecondaryDisplayController::JsSecondaryDisplayController(
    const sptr<DisplayManager::SecondaryDisplayController>& controller)
    : controller_(controller)
{
}

JsSecondaryDisplayController::~JsSecondaryDisplayController()
{
    TLOGI(WmsLogTag::DMS, "JsSecondaryDisplayController release");
    if (controller_ != nullptr && jsListener_ != nullptr) {
        controller_->UnregisterSecondaryDisplayAvailableListener(jsListener_);
        jsListener_ = nullptr;
    }
}

sptr<DisplayManager::SecondaryDisplayController> JsSecondaryDisplayController::GetController() const
{
    return controller_;
}

void JsSecondaryDisplayController::Finalizer(napi_env env, void* data, void* hint)
{
    TLOGD(WmsLogTag::DMS, "Finalizer is called");
    std::unique_ptr<JsSecondaryDisplayController>(static_cast<JsSecondaryDisplayController*>(data));
}

napi_value JsSecondaryDisplayController::IsSecondaryDisplayAvailable(napi_env env, napi_callback_info info)
{
    JsSecondaryDisplayController* me = CheckParamsAndGetThis<JsSecondaryDisplayController>(env, info);
    return (me != nullptr) ? me->OnIsSecondaryDisplayAvailable(env, info) : nullptr;
}

napi_value JsSecondaryDisplayController::OnIsSecondaryDisplayAvailable(napi_env env, napi_callback_info info)
{
    HISTOGRAM_BOOLEAN("ArkUI.display.isSecondaryDisplayAvailable.Count", HISTOGRAM_BOOLEAN_COUNTS);
    size_t argc = 0;
    napi_get_cb_info(env, info, &argc, nullptr, nullptr, nullptr);
    if (argc != 0) {
        napi_throw(env, JsErrUtils::CreateJsError(env, DmErrorCode::DM_ERROR_INVALID_PARAM,
            "[controller][isSecondaryDisplayAvailable] no parameter is expected"));
        return NapiGetUndefined(env);
    }
    if (controller_ == nullptr) {
        napi_throw(env, JsErrUtils::CreateJsError(env, DmErrorCode::DM_ERROR_SYSTEM_INNORMAL,
            "[controller][isSecondaryDisplayAvailable] controller is invalid"));
        return NapiGetUndefined(env);
    }
    bool available = controller_->IsSecondaryDisplayAvailable();
    napi_value result = nullptr;
    napi_get_boolean(env, available, &result);
    return result;
}

napi_value JsSecondaryDisplayController::OnSecondaryDisplayAvailable(napi_env env, napi_callback_info info)
{
    JsSecondaryDisplayController* me = CheckParamsAndGetThis<JsSecondaryDisplayController>(env, info);
    return (me != nullptr) ? me->OnRegisterSecondaryDisplayAvailable(env, info) : nullptr;
}

napi_value JsSecondaryDisplayController::OnRegisterSecondaryDisplayAvailable(napi_env env,
    napi_callback_info info)
{
    size_t argc = 1;
    napi_value argv[1] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    HISTOGRAM_BOOLEAN("ArkUI.display.onSecondaryDisplayAvailable.Count", HISTOGRAM_BOOLEAN_COUNTS);
    if (controller_ == nullptr) {
        napi_throw(env, JsErrUtils::CreateJsError(env, DmErrorCode::DM_ERROR_SYSTEM_INNORMAL,
            "[controller][onSecondaryDisplayAvailable] controller is invalid"));
        return NapiGetUndefined(env);
    }
    if (argc < ARGC_ONE || argv[0] == nullptr || !NapiIsCallable(env, argv[0])) {
        napi_throw(env, JsErrUtils::CreateJsError(env, DmErrorCode::DM_ERROR_INVALID_PARAM,
            "[controller][onSecondaryDisplayAvailable] callback is invalid"));
        return NapiGetUndefined(env);
    }
    {
        std::lock_guard<std::mutex> lock(jsListenerMutex_);
        if (jsListener_ == nullptr) {
            jsListener_ = new(std::nothrow) JsSecondaryDisplayAvailableListener(env);
        }
        if (jsListener_ == nullptr) {
            napi_throw(env, JsErrUtils::CreateJsError(env, DmErrorCode::DM_ERROR_SYSTEM_INNORMAL,
                "[controller][onSecondaryDisplayAvailable] listener is nullptr"));
            return NapiGetUndefined(env);
        }
        auto* listener = static_cast<JsSecondaryDisplayAvailableListener*>(jsListener_.GetRefPtr());
        if (listener->IsEmpty()) {
            DMError ret = controller_->RegisterSecondaryDisplayAvailableListener(jsListener_);
            if (ret != DMError::DM_OK) {
                TLOGE(WmsLogTag::DMS, "RegisterSecondaryDisplayAvailableListener failed, ret: %{public}u", ret);
                jsListener_ = nullptr;
                napi_throw(env, JsErrUtils::CreateJsError(env, DmErrorCode::DM_ERROR_SYSTEM_INNORMAL,
                    "[controller][onSecondaryDisplayAvailable] register failed"));
                return NapiGetUndefined(env);
            }
        }
        listener->AddCallback(argv[0]);
    }
    bool available = controller_->IsSecondaryDisplayAvailable();
    napi_value event = nullptr;
    napi_value value = nullptr;
    if (napi_create_object(env, &event) != napi_ok ||
        napi_get_boolean(env, available, &value) != napi_ok ||
        napi_set_named_property(env, event, "isAvailable", value) != napi_ok) {
        TLOGE(WmsLogTag::DMS, "replay failed: create event object error");
    } else {
        napi_call_function(env, nullptr, argv[0], ARGC_ONE, &event, nullptr);
    }
    return NapiGetUndefined(env);
}

napi_value JsSecondaryDisplayController::OffSecondaryDisplayAvailable(napi_env env, napi_callback_info info)
{
    JsSecondaryDisplayController* me = CheckParamsAndGetThis<JsSecondaryDisplayController>(env, info);
    return (me != nullptr) ? me->OnUnregisterSecondaryDisplayAvailable(env, info) : nullptr;
}

napi_value JsSecondaryDisplayController::OnUnregisterSecondaryDisplayAvailable(napi_env env,
    napi_callback_info info)
{
    size_t argc = 1;
    napi_value argv[1] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    HISTOGRAM_BOOLEAN("ArkUI.display.offSecondaryDisplayAvailable.Count", HISTOGRAM_BOOLEAN_COUNTS);
    std::lock_guard<std::mutex> lock(jsListenerMutex_);
    if (jsListener_ == nullptr) {
        return NapiGetUndefined(env);
    }
    auto* listener = static_cast<JsSecondaryDisplayAvailableListener*>(jsListener_.GetRefPtr());
    if (argc < ARGC_ONE || argv[0] == nullptr || !NapiIsCallable(env, argv[0])) {
        listener->RemoveAllCallbacks();
    } else {
        listener->RemoveCallback(argv[0]);
    }
    if (!listener->IsEmpty()) {
        return NapiGetUndefined(env);
    }
    if (controller_ != nullptr) {
        DMError ret = controller_->UnregisterSecondaryDisplayAvailableListener(jsListener_);
        if (ret != DMError::DM_OK) {
            TLOGE(WmsLogTag::DMS, "UnregisterSecondaryDisplayAvailableListener failed, ret: %{public}u", ret);
        }
    }
    jsListener_ = nullptr;
    return NapiGetUndefined(env);
}

napi_value JsSecondaryDisplayController::Start(napi_env env, napi_callback_info info)
{
    JsSecondaryDisplayController* me = CheckParamsAndGetThis<JsSecondaryDisplayController>(env, info);
    return (me != nullptr) ? me->OnStart(env, info) : nullptr;
}

napi_value JsSecondaryDisplayController::OnStart(napi_env env, napi_callback_info info)
{
    HISTOGRAM_BOOLEAN("ArkUI.display.startSecondaryDisplay.Count", HISTOGRAM_BOOLEAN_COUNTS);
    wptr<DisplayManager::SecondaryDisplayController> weakController(controller_);
    std::shared_ptr<DMError> errCodePtr = std::make_shared<DMError>(DMError::DM_OK);
    NapiAsyncTask::ExecuteCallback execute = [weakController, errCodePtr] {
        auto controller = weakController.promote();
        if (controller == nullptr) {
            *errCodePtr = DMError::DM_ERROR_NULLPTR;
            return;
        }
        *errCodePtr = controller->StartSecondaryDisplay();
    };
    NapiAsyncTask::CompleteCallback complete =
        [errCodePtr](napi_env env, NapiAsyncTask& task, int32_t status) {
            if (*errCodePtr != DMError::DM_OK) {
                TLOGE(WmsLogTag::DMS, "[controller][startSecondaryDisplay] failed, ret: %{public}u", *errCodePtr);
                task.Reject(env, JsErrUtils::CreateJsError(env,
                    GetJsDmErrorCode(*errCodePtr), "[controller][startSecondaryDisplay] start failed"));
                return;
            }
            task.Resolve(env, NapiGetUndefined(env));
        };
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsSecondaryDisplayController::OnStart", env,
        CreateAsyncTaskWithLastParam(env, nullptr, std::move(execute), std::move(complete), &result));
    return result;
}

napi_value JsSecondaryDisplayController::Stop(napi_env env, napi_callback_info info)
{
    JsSecondaryDisplayController* me = CheckParamsAndGetThis<JsSecondaryDisplayController>(env, info);
    return (me != nullptr) ? me->OnStop(env, info) : nullptr;
}

napi_value JsSecondaryDisplayController::OnStop(napi_env env, napi_callback_info info)
{
    HISTOGRAM_BOOLEAN("ArkUI.display.stopSecondaryDisplay.Count", HISTOGRAM_BOOLEAN_COUNTS);
    wptr<DisplayManager::SecondaryDisplayController> weakController(controller_);
    std::shared_ptr<DMError> errCodePtr = std::make_shared<DMError>(DMError::DM_OK);
    NapiAsyncTask::ExecuteCallback execute = [weakController, errCodePtr] {
        auto controller = weakController.promote();
        if (controller == nullptr) {
            *errCodePtr = DMError::DM_ERROR_NULLPTR;
            return;
        }
        *errCodePtr = controller->StopSecondaryDisplay();
    };
    NapiAsyncTask::CompleteCallback complete =
        [errCodePtr](napi_env env, NapiAsyncTask& task, int32_t status) {
            if (*errCodePtr != DMError::DM_OK) {
                TLOGE(WmsLogTag::DMS, "[controller][stopSecondaryDisplay] failed, ret: %{public}u", *errCodePtr);
                task.Reject(env, JsErrUtils::CreateJsError(env,
                    GetJsDmErrorCode(*errCodePtr), "[controller][stopSecondaryDisplay] stop failed"));
                return;
            }
            task.Resolve(env, NapiGetUndefined(env));
        };
    napi_value result = nullptr;
    NapiAsyncTask::Schedule("JsSecondaryDisplayController::OnStop", env,
        CreateAsyncTaskWithLastParam(env, nullptr, std::move(execute), std::move(complete), &result));
    return result;
}
}  // namespace Rosen
}  // namespace OHOS
