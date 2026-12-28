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
 * Host-side replacement for ability_runtime "app_mgr_client.h".
 * Only the methods that the product code uses. AppMgrClient looks up the state registered in
 * AbilityRuntimeStub, see "ability_runtime_stub.h".
 */
#ifndef DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_APP_MGR_CLIENT_H
#define DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_APP_MGR_CLIENT_H

#include <string>
#include <sys/types.h>
#include <vector>

#include "app_mgr_constants.h"
#include "singleton.h"
#include "iapplication_state_observer.h"

namespace OHOS::DmsHostTest {
class AppMgrStub;
}

namespace OHOS {
namespace AppExecFwk {
class AppMgrClient {
public:
    static AppMgrClient& GetInstance();

    int32_t RegisterApplicationStateObserver(const sptr<IApplicationStateObserver>& observer,
        const std::vector<std::string>& bundleNameList = {});
    int32_t UnregisterApplicationStateObserver(const sptr<IApplicationStateObserver>& observer);
    int32_t CheckCallingIsUserTestMode(const pid_t pid, bool& isUserTest);

    // Public as on the device: the product code creates the client through DelayedSingleton,
    // which destroys it through std::shared_ptr.
    AppMgrClient();
    virtual ~AppMgrClient();

private:
    friend class OHOS::DmsHostTest::AppMgrStub;
};
} // namespace AppExecFwk
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_APP_MGR_CLIENT_H
