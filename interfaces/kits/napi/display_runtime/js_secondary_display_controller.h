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

#ifndef OHOS_JS_SECONDARY_DISPLAY_CONTROLLER_H
#define OHOS_JS_SECONDARY_DISPLAY_CONTROLLER_H

#include <map>
#include <mutex>

#include "native_engine/native_engine.h"
#include "native_engine/native_value.h"
#include "native_engine/native_reference.h"
#include "display_manager.h"

namespace OHOS {
namespace Rosen {
class JsSecondaryDisplayAvailableListener : public DisplayManager::ISecondaryDisplayAvailableListener {
public:
    explicit JsSecondaryDisplayAvailableListener(napi_env env)
    {
        env_ = env;
    }

    ~JsSecondaryDisplayAvailableListener() override = default;

    void AddCallback(napi_value callback);
    void RemoveCallback(napi_value callback);
    bool IsEmpty();
    void RemoveAllCallbacks();
    void OnSecondaryDisplayAvailable(bool isAvailable) override;

private:
    bool IsCallbackRegistered(napi_value callback);
    std::mutex mtx_;
    napi_env env_ = nullptr;
    std::vector<std::unique_ptr<NativeReference>> callbacks_;
    wptr<JsSecondaryDisplayAvailableListener> weakRef_ = this;
};

class JsSecondaryDisplayController {
public:
    explicit JsSecondaryDisplayController(const sptr<DisplayManager::SecondaryDisplayController>& controller);
    ~JsSecondaryDisplayController();
    sptr<DisplayManager::SecondaryDisplayController> GetController() const;

    static void Finalizer(napi_env env, void* data, void* hint);
    static napi_value IsSecondaryDisplayAvailable(napi_env env, napi_callback_info info);
    static napi_value OnSecondaryDisplayAvailable(napi_env env, napi_callback_info info);
    static napi_value OffSecondaryDisplayAvailable(napi_env env, napi_callback_info info);
    static napi_value Start(napi_env env, napi_callback_info info);
    static napi_value Stop(napi_env env, napi_callback_info info);
private:
    napi_value OnIsSecondaryDisplayAvailable(napi_env env, napi_callback_info info);
    napi_value OnRegisterSecondaryDisplayAvailable(napi_env env, napi_callback_info info);
    napi_value OnUnregisterSecondaryDisplayAvailable(napi_env env, napi_callback_info info);
    napi_value OnStart(napi_env env, napi_callback_info info);
    napi_value OnStop(napi_env env, napi_callback_info info);

    sptr<DisplayManager::SecondaryDisplayController> controller_ = nullptr;
    sptr<DisplayManager::ISecondaryDisplayAvailableListener> jsListener_ = nullptr;
    std::mutex jsListenerMutex_;
};

napi_value CreateJsSecondaryDisplayControllerObject(napi_env env,
    const sptr<DisplayManager::SecondaryDisplayController>& controller);
}  // namespace Rosen
}  // namespace OHOS

#endif
