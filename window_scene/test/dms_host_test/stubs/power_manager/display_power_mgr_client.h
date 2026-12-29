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
 * Host-side replacement for display_manager "display_power_mgr_client.h".
 * Only the methods that the product code uses. The display power manager is replaced by
 * PowerStub, see "power_stub.h".
 */
#ifndef DMS_HOST_TEST_STUBS_POWER_MANAGER_DISPLAY_POWER_MGR_CLIENT_H
#define DMS_HOST_TEST_STUBS_POWER_MANAGER_DISPLAY_POWER_MGR_CLIENT_H

#include "singleton.h"

namespace OHOS {
namespace DisplayPowerMgr {
class DisplayPowerMgrClient : public OHOS::DelayedRefSingleton<DisplayPowerMgrClient> {
public:
    bool UpdateScreenPowerState(bool isScreenOn);
    int NotifyBrightnessManagerScreenPowerStatus(uint32_t displayId, uint32_t status);
};
} // namespace DisplayPowerMgr
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_POWER_MANAGER_DISPLAY_POWER_MGR_CLIENT_H
