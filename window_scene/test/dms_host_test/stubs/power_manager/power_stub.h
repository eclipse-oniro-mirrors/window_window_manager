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
 * State behind the replacements "power_mgr_client.h", "display_power_mgr_client.h" and
 * "screenlock_manager.h". This file does not exist on the device.
 *
 * - The values that the product code reads come from the fields below, which the test sets.
 * - Every call that the product code makes is recorded in "calls".
 */

#ifndef DMS_HOST_TEST_STUBS_POWER_STUB_H
#define DMS_HOST_TEST_STUBS_POWER_STUB_H

#include <string>
#include <vector>

#include "power_mgr_client.h"
#include "screenlock_manager.h"

namespace OHOS::DmsHostTest {

class PowerStub {
public:
    static PowerStub& Instance();

    // Clears the state and the calls.
    void Reset();

    // The state of the device that the product code reads.
    bool screenOn = true;
    bool foldScreenOn = true;
    bool screenLocked = false;

    // What the calls of the product code return.
    PowerMgr::PowerErrors suspendResult = PowerMgr::PowerErrors::ERR_OK;
    PowerMgr::PowerErrors wakeupResult = PowerMgr::PowerErrors::ERR_OK;
    PowerMgr::PowerErrors refreshActivityResult = PowerMgr::PowerErrors::ERR_OK;
    int32_t notifyBrightnessResult = 0;
    int32_t lockResult = 0;
    int32_t unlockResult = 0;
    PowerMgr::PowerErrors forceTimingOutResult = PowerMgr::PowerErrors::ERR_OK;
    PowerMgr::PowerErrors lockScreenResult = PowerMgr::PowerErrors::ERR_OK;

    // The names of the calls that the product code has made, in order:
    // SuspendDevice, WakeupDevice, WakeupDeviceAsync, RefreshActivity, IsScreenOn, IsFoldScreenOn,
    // SetForceTimingOut, LockScreenAfterTimingOut, UpdateScreenPowerState,
    // NotifyBrightnessManagerScreenPowerStatus, IsScreenLocked, Lock and Unlock.
    //
    // A wakeup call carries its reason after a colon, for example "WakeupDevice:2".
    std::vector<std::string> calls;

    // How many recorded calls have the given name. With "WakeupDevice", the calls of
    // WakeupDeviceAsync count as well, because both report a wakeup to the product code in the
    // same way. Pass "WakeupDeviceAsync" or "WakeupDevice:" to tell them apart.
    size_t CountCalls(const std::string& name) const;
};

} // namespace OHOS::DmsHostTest

#endif // DMS_HOST_TEST_STUBS_POWER_STUB_H
