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
 * Only the enumerations that the host build names. The values are the ones of the device.
 */
#ifndef DMS_HOST_TEST_STUBS_POWER_MANAGER_POWER_STATE_MACHINE_INFO_H
#define DMS_HOST_TEST_STUBS_POWER_MANAGER_POWER_STATE_MACHINE_INFO_H

#include <cstdint>

namespace OHOS {
namespace PowerMgr {
enum class UserActivityType : uint32_t {
    USER_ACTIVITY_TYPE_OTHER = 0,
    USER_ACTIVITY_TYPE_BUTTON = 1,
    USER_ACTIVITY_TYPE_TOUCH = 2,
    USER_ACTIVITY_TYPE_ACCESSIBILITY = 3,
    USER_ACTIVITY_TYPE_ATTENTION = 4,
    USER_ACTIVITY_TYPE_SOFTWARE = 5,
    USER_ACTIVITY_TYPE_SWITCH = 6,
    USER_ACTIVITY_TYPE_CABLE = 7,
    USER_ACTIVITY_TYPE_APPLICATION = 8,
    USER_ACTIVITY_TYPE_MAX = USER_ACTIVITY_TYPE_APPLICATION,
};

enum class WakeupDeviceType : uint32_t {
    WAKEUP_DEVICE_UNKNOWN = 0,
    WAKEUP_DEVICE_POWER_BUTTON = 1,
    WAKEUP_DEVICE_APPLICATION = 2,
    WAKEUP_DEVICE_PLUGGED_IN = 3,
    WAKEUP_DEVICE_LID = 9,
    WAKEUP_DEVICE_DOUBLE_CLICK = 10,
    WAKEUP_DEVICE_PRE_BRIGHT = 18,
    WAKEUP_DEVICE_INCOMING_CALL = 23,
    WAKEUP_DEVICE_SHELL = 24,
    WAKEUP_DEVICE_PICKUP = 25,
    WAKEUP_DEVICE_SCREEN_CONNECT = 27,
    WAKEUP_DEVICE_TENT_MODE_CHANGE = 32,
    WAKEUP_DEVICE_END_DREAM = 33,
    WAKEUP_DEVICE_MESSAGE_NOTIFICATION = 36,
    WAKEUP_DEVICE_MAX
};

enum class SuspendDeviceType : uint32_t {
    SUSPEND_DEVICE_REASON_MIN = 0,
    SUSPEND_DEVICE_REASON_APPLICATION = SUSPEND_DEVICE_REASON_MIN,
    SUSPEND_DEVICE_REASON_DEVICE_ADMIN = 1,
    SUSPEND_DEVICE_REASON_TIMEOUT = 2,
    SUSPEND_DEVICE_REASON_LID = 3,
    SUSPEND_DEVICE_REASON_POWER_KEY = 4,
    SUSPEND_DEVICE_REASON_SLEEP_KEY = 6,
    SUSPEND_DEVICE_REASON_ACCESSIBILITY = 7,
    SUSPEND_DEVICE_REASON_FORCE_SUSPEND = 8,
    SUSPEND_DEVICE_START_DREAM = 16,
    SUSPEND_DEVICE_REASON_MAX
};
} // namespace PowerMgr
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_POWER_MANAGER_POWER_STATE_MACHINE_INFO_H
