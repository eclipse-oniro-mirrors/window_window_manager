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

#ifndef ANI_SECONDARY_DISPLAY_CONTROLLER_H
#define ANI_SECONDARY_DISPLAY_CONTROLLER_H

#include <mutex>
#include <vector>

#include "display_manager.h"

#include "ani.h"
#include "event_handler.h"

namespace OHOS {
namespace Rosen {
ani_status ANI_SecondaryDisplayController_Constructor(ani_vm *vm, uint32_t *result);
ani_ref CreateAniSecondaryDisplayControllerObject(ani_env* env,
    const sptr<DisplayManager::SecondaryDisplayController>& controller);

class AniSecondaryDisplayAvailableListener : public DisplayManager::ISecondaryDisplayAvailableListener {
public:
    AniSecondaryDisplayAvailableListener(ani_env* env, ani_vm* vm)
        : env_(env), vm_(vm), weakRef_(this) {}
    ~AniSecondaryDisplayAvailableListener() override = default;

    void SetMainEventHandler();
    void AddCallback(ani_ref callback);
    void RemoveCallback(ani_ref callback);
    void RemoveAllCallbacks();
    bool IsEmpty();
    void OnSecondaryDisplayAvailable(bool isAvailable) override;
private:
    void DispatchCallbackAsync(ani_vm* vm, ani_ref callback, bool isAvailable, ani_env* binderEnv);
    static void DeleteCallbackRef(ani_vm* vm, ani_ref callback);
    bool IsCallbackEquals(ani_ref a, ani_ref b);
    ani_env* GetBinderThreadEnv();
    ani_env* env_ = nullptr;
    ani_vm* vm_ = nullptr;
    std::mutex mtx_;
    std::vector<ani_ref> callbacks_;
    std::shared_ptr<AppExecFwk::EventHandler> eventHandler_ = nullptr;
    wptr<AniSecondaryDisplayAvailableListener> weakRef_;
};

class AniSecondaryDisplayController {
public:
    explicit AniSecondaryDisplayController(const sptr<DisplayManager::SecondaryDisplayController>& controller);
    ~AniSecondaryDisplayController();

    static void Finalizer(ani_env* env, ani_long nativeObj);
    sptr<DisplayManager::SecondaryDisplayController> GetController() const;

    static ani_boolean IsSecondaryDisplayAvailableAni(ani_env* env, ani_object obj, ani_long nativeObj);
    static void OnSecondaryDisplayAvailableAni(ani_env* env, ani_object obj, ani_long nativeObj,
        ani_ref callback);
    static void OffSecondaryDisplayAvailableAni(ani_env* env, ani_object obj, ani_long nativeObj,
        ani_ref callback);
    static void StartAni(ani_env* env, ani_object obj, ani_long nativeObj);
    static void StopAni(ani_env* env, ani_object obj, ani_long nativeObj);

private:
    sptr<DisplayManager::SecondaryDisplayController> controller_ = nullptr;
    sptr<AniSecondaryDisplayAvailableListener> sharedListener_ = nullptr;
    std::mutex listenerMutex_;
};
}
}
#endif // ANI_SECONDARY_DISPLAY_CONTROLLER_H
