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

/*
 * Host-side replacement for ability_runtime "ability_connection.h". Only the class is kept.
 */
#ifndef DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_ABILITY_CONNECTION_H
#define DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_ABILITY_CONNECTION_H

#include <atomic>
#include <mutex>
#include <vector>

#include "ability_connect_callback.h"
#include "ability_connect_callback_stub.h"
#include "errors.h"

namespace OHOS {
namespace AbilityRuntime {
enum {
    CONNECTION_STATE_DISCONNECTED = -1,
    CONNECTION_STATE_CONNECTED = 0,
    CONNECTION_STATE_CONNECTING = 1
};

class AbilityConnection : public AAFwk::AbilityConnectionStub {
public:
    AbilityConnection() = default;
    ~AbilityConnection() override = default;

    void OnAbilityConnectDone(const AppExecFwk::ElementName& element, const sptr<IRemoteObject>& remoteObject,
        int resultCode) override;
    void OnAbilityDisconnectDone(const AppExecFwk::ElementName& element, int resultCode) override;

    void AddConnectCallback(const sptr<AbilityConnectCallback>& abilityConnectCallback);
    void RemoveConnectCallback(const sptr<AbilityConnectCallback>& abilityConnectCallback);
    void SetRemoteObject(const sptr<IRemoteObject>& remoteObject);
    void SetResultCode(int resultCode);
    void SetConnectionState(int connectionState);
    sptr<IRemoteObject> GetRemoteObject() const;
    int GetResultCode() const;
    int GetConnectionState() const;
    std::vector<sptr<AbilityConnectCallback>> GetCallbackList();

private:
    std::vector<sptr<AbilityConnectCallback>> abilityConnectCallbackList_;
    sptr<IRemoteObject> remoteObject_ = nullptr;
    std::atomic<int> resultCode_ = -1;
    std::atomic<int> connectionState_ = CONNECTION_STATE_DISCONNECTED;
    std::mutex mutex_;
    mutable std::mutex remoteObjectMutex_;
};
} // namespace AbilityRuntime
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_ABILITY_CONNECTION_H
