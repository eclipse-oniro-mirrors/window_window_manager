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
 * Host-side replacement for the service registry of samgr. This file does not exist on the device.
 */
#ifndef DMS_HOST_TEST_STUBS_SAMGR_SAMGR_STUB_H
#define DMS_HOST_TEST_STUBS_SAMGR_SAMGR_STUB_H

#include <map>
#include <string>
#include <vector>

#include "iremote_object.h"

namespace OHOS::DmsHostTest {

// The registry behind the "system_ability.h" and "iservice_registry.h" replacements.
// A system ability is present only after the test registers it.
class SamgrStub {
public:
    static SamgrStub& Instance();

    // Forgets the registered abilities and their listeners, the system abilities and the result
    // of the last Publish. It does not call the abilities.
    void Reset();

    // Test entry: starts the abilities that the product code registered with
    // MakeAndRegisterAbility(), as samgr does: OnStart() runs for each of them, in the order of
    // the registration.
    void StartAbilities();

    // Test entry: stops them with OnStop().
    void StopAbilities();

    // Test entry: registers the object of a system ability.
    void Register(int32_t abilityId, const sptr<IRemoteObject>& object);

    // Test entry: removes a system ability.
    void Unregister(int32_t abilityId);

    sptr<IRemoteObject> Get(int32_t abilityId) const;

    // Test entry: reports to the product code that a system ability was added or removed, as
    // samgr does for the abilities that called AddSystemAbilityListener for that id.
    void NotifyAbilityAdded(int32_t abilityId, const std::string& deviceId = "");
    void NotifyAbilityRemoved(int32_t abilityId, const std::string& deviceId = "");

    // The ids passed to AddSystemAbilityListener by the product code, in order.
    std::vector<int32_t> addedListeners;

    // What Publish() returns to the product code.
    bool publishResult = true;
    // The objects that the product code has published.
    std::vector<sptr<IRemoteObject>> publishedObjects;

private:
    SamgrStub() = default;
    std::map<int32_t, sptr<IRemoteObject>> abilities_;
};

} // namespace OHOS::DmsHostTest
#endif // DMS_HOST_TEST_STUBS_SAMGR_SAMGR_STUB_H
