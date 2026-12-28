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
 * Host-side replacement for internal use of the samgr replacements: the live abilities and their listeners.
 * This file does not exist on the device.
 */
#ifndef DMS_HOST_TEST_STUBS_SAMGR_SAMGR_REGISTRY_H
#define DMS_HOST_TEST_STUBS_SAMGR_SAMGR_REGISTRY_H

#include <mutex>
#include <string>
#include <vector>

#include "system_ability.h"

namespace OHOS::DmsHostTest {

// The live SystemAbility objects and the listeners that they registered.
class SystemAbilityRegistry {
public:
    static SystemAbilityRegistry& Instance();

    void AddAbility(SystemAbility* ability);
    // The ability is destroyed after this call: forget it and its listeners without calling it.
    void RemoveAbility(SystemAbility* ability);
    // Forgets every ability and listener without calling them.
    void Clear();

    // Calls OnStart() on the registered abilities, in the order of their registration. samgr does
    // this for an ability right after MakeAndRegisterAbility().
    void Start();
    // Calls OnStop() on the registered abilities.
    void Stop();
    void AddListener(SystemAbility* ability, int32_t systemAbilityId);
    void RemoveListener(SystemAbility* ability, int32_t systemAbilityId);

    // Calls OnAddSystemAbility / OnRemoveSystemAbility on the abilities that listen for the id.
    void NotifyAdded(int32_t systemAbilityId, const std::string& deviceId);
    void NotifyRemoved(int32_t systemAbilityId, const std::string& deviceId);

private:
    SystemAbilityRegistry() = default;
    struct Listener {
        SystemAbility* ability = nullptr;
        int32_t systemAbilityId = -1;
    };
    std::mutex mutex_;
    std::vector<SystemAbility*> abilities_;
    std::vector<Listener> listeners_;
};

} // namespace OHOS::DmsHostTest
#endif // DMS_HOST_TEST_STUBS_SAMGR_SAMGR_REGISTRY_H
