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
 * State behind the ability_runtime replacements "app_mgr_client.h" and
 * "extension_manager_client.h". This file does not exist on the device.
 *
 * - The values that the product code receives come from the fields below, which the test fills in.
 * - The observers and the connections that the product code registers are stored here, and the
 *   test reports events to them.
 * - Every call that the product code makes is recorded in "calls".
 */

#ifndef DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_STUB_H
#define DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_STUB_H

#include <string>
#include <vector>

#include "ability_connect_callback_interface.h"
#include "app_mgr_client.h"
#include "errors.h"
#include "element_name.h"
#include "iapplication_state_observer.h"
#include "want.h"

namespace OHOS::DmsHostTest {

class AbilityRuntimeStub {
public:
    static AbilityRuntimeStub& Instance();

    // Clears the results, the calls, the observers and the connections.
    void Reset();

    // What the calls of the product code return.
    int32_t connectResult = ERR_OK;
    int32_t disconnectResult = ERR_OK;
    int32_t registerObserverResult = ERR_OK;
    int32_t unregisterObserverResult = ERR_OK;
    // The result and the answer of CheckCallingIsUserTestMode.
    int32_t userTestModeResult = ERR_OK;
    bool isUserTestMode = false;

    // One ConnectServiceExtensionAbility call of the product code.
    struct ConnectCall {
        AAFwk::Want want;
        sptr<IRemoteObject> connect;
        sptr<IRemoteObject> callerToken;
        int32_t userId = -1;
    };

    // An application state observer that the product code has registered, with the bundle names
    // that it asked for.
    struct Observer {
        sptr<AppExecFwk::IApplicationStateObserver> observer;
        std::vector<std::string> bundleNameList;
    };

    std::vector<ConnectCall> connectCalls;
    std::vector<sptr<IRemoteObject>> disconnectCalls;
    std::vector<Observer> observers;

    // The names of the calls that the product code has made, in order:
    // ConnectServiceExtensionAbility, DisconnectAbility, RegisterApplicationStateObserver and
    // UnregisterApplicationStateObserver.
    std::vector<std::string> calls;

    // How many recorded calls have the given name.
    size_t CountCalls(const std::string& name) const;

    // Reports to the connection object that an ability extension was connected or disconnected.
    // The object is the one that the product code passed to ConnectServiceExtensionAbility.
    // Nothing happens when the object is not an IAbilityConnection.
    void NotifyAbilityConnectDone(const sptr<IRemoteObject>& connect, const AppExecFwk::ElementName& element,
        int resultCode);
    void NotifyAbilityDisconnectDone(const sptr<IRemoteObject>& connect, const AppExecFwk::ElementName& element,
        int resultCode);

    // Reports an application state to every observer that the product code has registered.
    void NotifyForegroundApplicationChanged(const AppExecFwk::AppStateData& appStateData);
    void NotifyApplicationStateChanged(const AppExecFwk::AppStateData& appStateData);
    void NotifyAbilityStateChanged(const AppExecFwk::AbilityStateData& abilityStateData);
    void NotifyProcessCreated(const AppExecFwk::ProcessData& processData);
    void NotifyProcessDied(const AppExecFwk::ProcessData& processData);

private:
    AbilityRuntimeStub() = default;
};

} // namespace OHOS::DmsHostTest

#endif // DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_STUB_H
