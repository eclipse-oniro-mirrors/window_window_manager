/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for resource_schedule_service "res_type.h". Only the types that the host
 * build names. The values are the ones of the device.
 */
#ifndef DMS_HOST_TEST_STUBS_RES_SCHED_RES_TYPE_H
#define DMS_HOST_TEST_STUBS_RES_SCHED_RES_TYPE_H

namespace OHOS {
namespace ResourceSchedule {
enum ResType : uint32_t {
    RES_TYPE_WINDOW_FOCUS = 5,
    RES_TYPE_WINDOW_VISIBILITY_CHANGE = 12,
    RES_TYPE_WINDOW_DRAWING_CONTENT_CHANGE = 69,
    RES_TYPE_DISPLAY_MULTI_SCREEN = 125,
    RES_TYPE_WINDOW_PANEL = 160,
    RES_TYPE_WINDOW_SPLIT_SCREEN = 162,
};
} // namespace ResourceSchedule
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_RES_SCHED_RES_TYPE_H
