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
 * Host-side replacement for ability_runtime "iapplication_state_observer.h".
 * The callbacks are declared as in the device header.
 */
#ifndef DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_IAPPLICATION_STATE_OBSERVER_H
#define DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_IAPPLICATION_STATE_OBSERVER_H

#include "errors.h"
#include "nocopyable.h"

#include "ability_state_data.h"
#include "app_state_data.h"
#include "iremote_broker.h"
#include "iremote_object.h"
#include "process_data.h"

namespace OHOS {
namespace AppExecFwk {
class IApplicationStateObserver : public IRemoteBroker {
public:
    DECLARE_INTERFACE_DESCRIPTOR(u"ohos.appexecfwk.IApplicationStateObserver");

    virtual void OnForegroundApplicationChanged(const AppStateData& appStateData) = 0;
    virtual void OnAbilityStateChanged(const AbilityStateData& abilityStateData) = 0;
    virtual void OnExtensionStateChanged(const AbilityStateData& abilityStateData) = 0;
    virtual void OnProcessCreated(const ProcessData& processData) = 0;
    virtual void OnProcessStateChanged(const ProcessData& processData)
    {
        (void)processData;
    }
    virtual void OnWindowShow(const ProcessData& processData)
    {
        (void)processData;
    }
    virtual void OnWindowHidden(const ProcessData& processData)
    {
        (void)processData;
    }
    virtual void OnProcessDied(const ProcessData& processData) = 0;
    virtual void OnApplicationStateChanged(const AppStateData& appStateData) = 0;
    virtual void OnAppStateChanged(const AppStateData& appStateData)
    {
        (void)appStateData;
    }
};
} // namespace AppExecFwk
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_IAPPLICATION_STATE_OBSERVER_H
