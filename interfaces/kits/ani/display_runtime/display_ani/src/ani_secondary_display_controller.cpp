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

#include "ani_secondary_display_controller.h"

#include "ani_err_utils.h"
#include "display_ani_utils.h"
#include "singleton_container.h"
#include "window_manager_hilog.h"

namespace OHOS {
namespace Rosen {
AniSecondaryDisplayController::AniSecondaryDisplayController(
    const sptr<DisplayManager::SecondaryDisplayController>& controller)
    : controller_(controller)
{
}

AniSecondaryDisplayController::~AniSecondaryDisplayController()
{
    TLOGI(WmsLogTag::DMS, "[ANI] AniSecondaryDisplayController release");
    std::lock_guard<std::mutex> lock(listenerMutex_);
    if (controller_ != nullptr && sharedListener_ != nullptr) {
        controller_->UnregisterSecondaryDisplayAvailableListener(sharedListener_);
        sharedListener_->RemoveAllCallbacks();
        sharedListener_ = nullptr;
    }
}

void AniSecondaryDisplayController::Finalizer(ani_env* env, ani_long nativeObj)
{
    TLOGD(WmsLogTag::DMS, "[ANI] Finalizer is called");
    std::unique_ptr<AniSecondaryDisplayController>(reinterpret_cast<AniSecondaryDisplayController*>(nativeObj));
}

sptr<DisplayManager::SecondaryDisplayController> AniSecondaryDisplayController::GetController() const
{
    return controller_;
}

ani_ref CreateAniSecondaryDisplayControllerObject(ani_env* env,
    const sptr<DisplayManager::SecondaryDisplayController>& controller)
{
    TLOGI(WmsLogTag::DMS, "[ANI] CreateAniSecondaryDisplayControllerObject");
    ani_status ret;
    ani_class cls = nullptr;
    if ((ret = env->FindClass("@ohos.display.display.SecondaryDisplayControllerImpl", &cls)) != ANI_OK) {
        TLOGE(WmsLogTag::DMS, "[ANI] find class SecondaryDisplayControllerImpl failed, ret: %{public}u", ret);
        return nullptr;
    }
    ani_method ctor = nullptr;
    if ((ret = env->Class_FindMethod(cls, "<ctor>", ":", &ctor)) != ANI_OK) {
        TLOGE(WmsLogTag::DMS, "[ANI] find ctor failed, ret: %{public}u", ret);
        return nullptr;
    }
    ani_object obj = nullptr;
    if ((ret = env->Object_New(cls, ctor, &obj)) != ANI_OK) {
        TLOGE(WmsLogTag::DMS, "[ANI] create object failed, ret: %{public}u", ret);
        return nullptr;
    }
    ani_method setObjFunc = nullptr;
    if ((ret = env->Class_FindMethod(cls, "setNativeObj", "l:", &setObjFunc)) != ANI_OK) {
        TLOGE(WmsLogTag::DMS, "[ANI] find setNativeObj failed, ret: %{public}u", ret);
        return nullptr;
    }
    std::unique_ptr<AniSecondaryDisplayController> aniController =
        std::make_unique<AniSecondaryDisplayController>(controller);
    ret = env->Object_CallMethod_Void(obj, setObjFunc,
        reinterpret_cast<ani_long>(aniController.get()));
    if (ret != ANI_OK) {
        TLOGE(WmsLogTag::DMS, "[ANI] set nativeObj failed, ret: %{public}u", ret);
        return nullptr;
    }
    aniController.release();
    return obj;
}

ani_boolean AniSecondaryDisplayController::IsSecondaryDisplayAvailableAni(
    ani_env* env, ani_object obj, ani_long nativeObj)
{
    auto aniController = reinterpret_cast<AniSecondaryDisplayController*>(nativeObj);
    if (aniController == nullptr || aniController->GetController() == nullptr) {
        AniErrUtils::ThrowBusinessError(env, DmErrorCode::DM_ERROR_SYSTEM_INNORMAL, "");
        return false;
    }
    bool available = aniController->GetController()->IsSecondaryDisplayAvailable();
    return static_cast<ani_boolean>(available);
}

void AniSecondaryDisplayController::StartAni(ani_env* env, ani_object obj, ani_long nativeObj)
{
    auto aniController = reinterpret_cast<AniSecondaryDisplayController*>(nativeObj);
    if (aniController == nullptr || aniController->GetController() == nullptr) {
        AniErrUtils::ThrowBusinessError(env, DmErrorCode::DM_ERROR_SYSTEM_INNORMAL, "");
        return;
    }
    DMError ret = aniController->GetController()->StartSecondaryDisplay();
    if (ret != DMError::DM_OK) {
        TLOGE(WmsLogTag::DMS, "[ANI] StartSecondaryDisplay failed, ret: %{public}u", ret);
        AniErrUtils::ThrowBusinessError(env, ret, "StartSecondaryDisplay failed");
    }
}

void AniSecondaryDisplayController::StopAni(ani_env* env, ani_object obj, ani_long nativeObj)
{
    auto aniController = reinterpret_cast<AniSecondaryDisplayController*>(nativeObj);
    if (aniController == nullptr || aniController->GetController() == nullptr) {
        AniErrUtils::ThrowBusinessError(env, DmErrorCode::DM_ERROR_SYSTEM_INNORMAL, "");
        return;
    }
    DMError ret = aniController->GetController()->StopSecondaryDisplay();
    if (ret != DMError::DM_OK) {
        TLOGE(WmsLogTag::DMS, "[ANI] StopSecondaryDisplay failed, ret: %{public}u", ret);
        AniErrUtils::ThrowBusinessError(env, ret, "StopSecondaryDisplay failed");
    }
}

void AniSecondaryDisplayController::OnSecondaryDisplayAvailableAni(
    ani_env* env, ani_object obj, ani_long nativeObj, ani_ref callback)
{
    auto aniController = reinterpret_cast<AniSecondaryDisplayController*>(nativeObj);
    if (aniController == nullptr || aniController->GetController() == nullptr) {
        AniErrUtils::ThrowBusinessError(env, DmErrorCode::DM_ERROR_SYSTEM_INNORMAL, "");
        return;
    }
    if (callback == nullptr) {
        AniErrUtils::ThrowBusinessError(env, DmErrorCode::DM_ERROR_INVALID_PARAM,
            "callback is invalid");
        return;
    }
    {
        std::lock_guard<std::mutex> lock(aniController->listenerMutex_);
        if (aniController->sharedListener_ == nullptr) {
            ani_vm* vm = nullptr;
            if (env->GetVM(&vm) != ANI_OK || vm == nullptr) {
                AniErrUtils::ThrowBusinessError(env, DmErrorCode::DM_ERROR_SYSTEM_INNORMAL, "");
                return;
            }
            aniController->sharedListener_ = new AniSecondaryDisplayAvailableListener(env, vm);
            aniController->sharedListener_->SetMainEventHandler();
        }
        if (aniController->sharedListener_->IsEmpty()) {
            DMError ret = aniController->GetController()->RegisterSecondaryDisplayAvailableListener(
                aniController->sharedListener_);
            if (ret != DMError::DM_OK) {
                TLOGE(WmsLogTag::DMS, "[ANI] RegisterSecondaryDisplayAvailableListener failed, ret: %{public}u", ret);
                aniController->sharedListener_ = nullptr;
                AniErrUtils::ThrowBusinessError(env, DmErrorCode::DM_ERROR_SYSTEM_INNORMAL, "");
                return;
            }
        }
        aniController->sharedListener_->AddCallback(callback);
    }
    bool available = aniController->GetController()->IsSecondaryDisplayAvailable();
    DisplayAniUtils::CallAniFunctionVoid(env, "@ohos.display.display",
        "secondaryDisplayEventCallBack", nullptr, callback, static_cast<ani_boolean>(available));
    TLOGI(WmsLogTag::DMS, "[ANI] OnSecondaryDisplayAvailable registered, replay available: %{public}d", available);
}

void AniSecondaryDisplayController::OffSecondaryDisplayAvailableAni(
    ani_env* env, ani_object obj, ani_long nativeObj, ani_ref callback)
{
    auto aniController = reinterpret_cast<AniSecondaryDisplayController*>(nativeObj);
    if (aniController == nullptr || aniController->GetController() == nullptr) {
        AniErrUtils::ThrowBusinessError(env, DmErrorCode::DM_ERROR_SYSTEM_INNORMAL, "");
        return;
    }
    std::lock_guard<std::mutex> lock(aniController->listenerMutex_);
    if (aniController->sharedListener_ == nullptr) {
        return;
    }
    if (callback == nullptr) {
        aniController->sharedListener_->RemoveAllCallbacks();
    } else {
        aniController->sharedListener_->RemoveCallback(callback);
    }
    if (!aniController->sharedListener_->IsEmpty()) {
        return;
    }
    DMError ret = aniController->GetController()->UnregisterSecondaryDisplayAvailableListener(
        aniController->sharedListener_);
    if (ret != DMError::DM_OK) {
        TLOGE(WmsLogTag::DMS,
            "[ANI] UnregisterSecondaryDisplayAvailableListener failed, ret: %{public}u", ret);
    }
    aniController->sharedListener_ = nullptr;
    TLOGI(WmsLogTag::DMS, "[ANI] OffSecondaryDisplayAvailable unregistered");
}

bool AniSecondaryDisplayAvailableListener::IsCallbackEquals(ani_ref a, ani_ref b)
{
    if (env_ == nullptr) {
        return false;
    }
    ani_boolean isEquals = 0;
    env_->Reference_StrictEquals(a, b, &isEquals);
    return isEquals != 0;
}

void AniSecondaryDisplayAvailableListener::AddCallback(ani_ref callback)
{
    if (env_ == nullptr) {
        return;
    }
    std::lock_guard<std::mutex> lock(mtx_);
    for (auto& cb : callbacks_) {
        if (IsCallbackEquals(cb, callback)) {
            return;
        }
    }
    ani_ref globalRef = nullptr;
    if (env_->GlobalReference_Create(callback, &globalRef) != ANI_OK) {
        TLOGE(WmsLogTag::DMS, "[ANI] GlobalReference_Create failed");
        return;
    }
    callbacks_.push_back(globalRef);
}

void AniSecondaryDisplayAvailableListener::RemoveCallback(ani_ref callback)
{
    if (env_ == nullptr) {
        return;
    }
    std::lock_guard<std::mutex> lock(mtx_);
    for (auto iter = callbacks_.begin(); iter != callbacks_.end(); ++iter) {
        if (IsCallbackEquals(*iter, callback)) {
            env_->GlobalReference_Delete(*iter);
            callbacks_.erase(iter);
            return;
        }
    }
}

void AniSecondaryDisplayAvailableListener::RemoveAllCallbacks()
{
    if (vm_ == nullptr) {
        return;
    }
    ani_env* env = nullptr;
    if (vm_->GetEnv(ANI_VERSION_1, &env) != ANI_OK || env == nullptr) {
        return;
    }
    std::lock_guard<std::mutex> lock(mtx_);
    for (auto& cb : callbacks_) {
        env->GlobalReference_Delete(cb);
    }
    callbacks_.clear();
}

bool AniSecondaryDisplayAvailableListener::IsEmpty()
{
    std::lock_guard<std::mutex> lock(mtx_);
    return callbacks_.empty();
}

void AniSecondaryDisplayAvailableListener::SetMainEventHandler()
{
    auto mainRunner = AppExecFwk::EventRunner::GetMainEventRunner();
    if (mainRunner == nullptr) {
        return;
    }
    eventHandler_ = std::make_shared<AppExecFwk::EventHandler>(mainRunner);
}

ani_env* AniSecondaryDisplayAvailableListener::GetBinderThreadEnv()
{
    if (vm_ == nullptr) {
        return nullptr;
    }
    ani_env* env = nullptr;
    if (vm_->GetEnv(ANI_VERSION_1, &env) != ANI_OK || env == nullptr) {
        return nullptr;
    }
    return env;
}

void AniSecondaryDisplayAvailableListener::DispatchCallbackAsync(
    ani_vm* vm, ani_ref callback, bool isAvailable, ani_env* binderEnv)
{
    ani_env* taskEnv = nullptr;
    if (vm == nullptr || vm->GetEnv(ANI_VERSION_1, &taskEnv) != ANI_OK || taskEnv == nullptr) {
        if (binderEnv != nullptr) {
            binderEnv->GlobalReference_Delete(callback);
        }
        return;
    }
    DisplayAniUtils::CallAniFunctionVoid(taskEnv, "@ohos.display.display",
        "secondaryDisplayEventCallBack", nullptr, callback,
        static_cast<ani_boolean>(isAvailable));
    taskEnv->GlobalReference_Delete(callback);
}

void AniSecondaryDisplayAvailableListener::DeleteCallbackRef(ani_vm* vm, ani_ref callback)
{
    ani_env* env = nullptr;
    if (vm == nullptr || vm->GetEnv(ANI_VERSION_1, &env) != ANI_OK || env == nullptr) {
        return;
    }
    env->GlobalReference_Delete(callback);
}

void AniSecondaryDisplayAvailableListener::OnSecondaryDisplayAvailable(bool isAvailable)
{
    TLOGI(WmsLogTag::DMS, "[ANI] OnSecondaryDisplayAvailable, isAvailable: %{public}d", isAvailable);
    ani_env* binderEnv = GetBinderThreadEnv();
    if (!eventHandler_ || binderEnv == nullptr) {
        TLOGE(WmsLogTag::DMS, "[ANI] eventHandler or env is null");
        return;
    }
    std::vector<ani_ref> tempRefs;
    {
        std::lock_guard<std::mutex> lock(mtx_);
        for (auto& callback : callbacks_) {
            ani_ref tempRef = nullptr;
            if (binderEnv->GlobalReference_Create(callback, &tempRef) == ANI_OK) {
                tempRefs.push_back(tempRef);
            }
        }
    }
    for (ani_ref tempRef : tempRefs) {
        auto task = [self = weakRef_, vm = vm_, callback = tempRef, isAvailable, binderEnv]() {
            auto thisListener = self.promote();
            if (thisListener == nullptr) {
                DeleteCallbackRef(vm, callback);
                return;
            }
            thisListener->DispatchCallbackAsync(vm, callback, isAvailable, binderEnv);
        };
        eventHandler_->PostTask(std::move(task), "dms:AniSecondaryDisplayAvailable", 0,
            AppExecFwk::EventQueue::Priority::IMMEDIATE);
    }
}

ani_status ANI_SecondaryDisplayController_Constructor(ani_vm *vm, uint32_t *result)
{
    TLOGI(WmsLogTag::DMS, "[ANI] ANI_SecondaryDisplayController_Constructor start");
    ani_status ret;
    ani_env* env;
    if ((ret = vm->GetEnv(ANI_VERSION_1, &env)) != ANI_OK) {
        TLOGE(WmsLogTag::DMS, "[ANI] null env");
        return ANI_NOT_FOUND;
    }
    ani_class cls = nullptr;
    if ((ret = env->FindClass("@ohos.display.display.SecondaryDisplayControllerImpl", &cls)) != ANI_OK) {
        TLOGE(WmsLogTag::DMS, "[ANI] find SecondaryDisplayControllerImpl failed, ret: %{public}u", ret);
        return ANI_NOT_FOUND;
    }
    std::array funcs = {
        ani_native_function {"isSecondaryDisplayAvailableNative", "l:z",
            reinterpret_cast<void *>(AniSecondaryDisplayController::IsSecondaryDisplayAvailableAni)},
        ani_native_function {"startSecondaryDisplayNative", "l:",
            reinterpret_cast<void *>(AniSecondaryDisplayController::StartAni)},
        ani_native_function {"stopSecondaryDisplayNative", "l:",
            reinterpret_cast<void *>(AniSecondaryDisplayController::StopAni)},
        ani_native_function {"onSecondaryDisplayAvailableNative", nullptr,
            reinterpret_cast<void *>(AniSecondaryDisplayController::OnSecondaryDisplayAvailableAni)},
        ani_native_function {"offSecondaryDisplayAvailableNative", nullptr,
            reinterpret_cast<void *>(AniSecondaryDisplayController::OffSecondaryDisplayAvailableAni)},
    };
    for (const auto& func : funcs) {
        if ((ret = env->Class_BindNativeMethods(cls, &func, 1u)) != ANI_OK) {
            TLOGE(WmsLogTag::DMS, "[ANI] bind class method fail, ret: %{public}u, name: %{public}s",
                ret, func.name);
            return ANI_NOT_FOUND;
        }
    }
    *result = ANI_VERSION_1;
    TLOGI(WmsLogTag::DMS, "[ANI] ANI_SecondaryDisplayController_Constructor finish");
    return ANI_OK;
}
}
}
