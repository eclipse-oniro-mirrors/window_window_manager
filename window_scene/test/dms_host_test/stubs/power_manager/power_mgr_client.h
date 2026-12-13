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
 * Host-side replacement for power_manager "power_mgr_client.h".
 * Only the methods that the product code uses. The power manager service is replaced by
 * PowerStub, see "power_stub.h".
 */
#ifndef DMS_HOST_TEST_STUBS_POWER_MANAGER_POWER_MGR_CLIENT_H
#define DMS_HOST_TEST_STUBS_POWER_MANAGER_POWER_MGR_CLIENT_H

#include <string>

#include "power_errors.h"
#include "power_state_machine_info.h"

namespace OHOS {
namespace PowerMgr {
class PowerMgrClient final {
public:
    static PowerMgrClient& GetInstance();

    PowerErrors SuspendDevice(SuspendDeviceType reason = SuspendDeviceType::SUSPEND_DEVICE_REASON_APPLICATION,
        bool suspendImmed = false, const std::string& apiVersion = "-1");
    PowerErrors WakeupDevice(WakeupDeviceType reason = WakeupDeviceType::WAKEUP_DEVICE_APPLICATION,
        const std::string& detail = std::string("app call"), const std::string& apiVersion = "-1");
    void WakeupDeviceAsync(WakeupDeviceType reason = WakeupDeviceType::WAKEUP_DEVICE_APPLICATION,
        const std::string& detail = std::string("app call"));
    bool RefreshActivity(UserActivityType type = UserActivityType::USER_ACTIVITY_TYPE_OTHER);
    PowerErrors RefreshActivity(UserActivityType type, const std::string& refreshReason);
    PowerErrors OverrideScreenOffTime(int64_t timeout);
    PowerErrors RestoreScreenOffTime();
    bool IsScreenOn(bool needPrintLog = false);
    bool IsFoldScreenOn();
    PowerErrors SetForceTimingOut(bool enabled);
    PowerErrors LockScreenAfterTimingOut(bool enabledLockScreen, bool checkLock, bool sendScreenOffEvent = true);

private:
    PowerMgrClient() = default;
};
} // namespace PowerMgr
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_POWER_MANAGER_POWER_MGR_CLIENT_H
