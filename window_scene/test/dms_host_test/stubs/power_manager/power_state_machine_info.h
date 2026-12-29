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
 * Host-side replacement for power_manager "power_state_machine_info.h".
 * Only the enumerators that the host build names. Their values are the ones of the device.
 */
#ifndef DMS_HOST_TEST_STUBS_POWER_MANAGER_POWER_STATE_MACHINE_INFO_H
#define DMS_HOST_TEST_STUBS_POWER_MANAGER_POWER_STATE_MACHINE_INFO_H

#include <cstdint>

namespace OHOS {
namespace PowerMgr {
enum class WakeupDeviceType : uint32_t {
    WAKEUP_DEVICE_APPLICATION = 2,
};

enum class SuspendDeviceType : uint32_t {
    SUSPEND_DEVICE_REASON_APPLICATION = 0,
};
} // namespace PowerMgr
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_POWER_MANAGER_POWER_STATE_MACHINE_INFO_H
