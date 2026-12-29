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
 * Host-side replacement for "iservice_registry.h".
 * SystemAbilityManagerClient returns a manager that looks up the abilities registered in
 * SamgrStub.
 */
#ifndef DMS_HOST_TEST_STUBS_SAMGR_ISERVICE_REGISTRY_H
#define DMS_HOST_TEST_STUBS_SAMGR_ISERVICE_REGISTRY_H

#include <memory>
#include <mutex>

#include "if_system_ability_manager.h"

namespace OHOS {
class SystemAbilityManagerClient {
public:
    static SystemAbilityManagerClient& GetInstance()
    {
        static SystemAbilityManagerClient* instance = new SystemAbilityManagerClient();
        return *instance;
    }

    sptr<ISystemAbilityManager> GetSystemAbilityManager();

private:
    SystemAbilityManagerClient() = default;
    ~SystemAbilityManagerClient() = default;
    std::mutex mutex_;
    sptr<ISystemAbilityManager> systemAbilityManager_;
};
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_SAMGR_ISERVICE_REGISTRY_H
