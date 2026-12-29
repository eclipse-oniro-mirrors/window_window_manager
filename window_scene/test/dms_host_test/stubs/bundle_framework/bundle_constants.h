/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for bundle_framework "bundle_constants.h". Only the constants that the
 * host build names. The values are the ones of the device.
 */
#ifndef DMS_HOST_TEST_STUBS_BUNDLE_FRAMEWORK_BUNDLE_CONSTANTS_H
#define DMS_HOST_TEST_STUBS_BUNDLE_FRAMEWORK_BUNDLE_CONSTANTS_H

namespace OHOS {
namespace AppExecFwk {
namespace Constants {
constexpr int PERMISSION_DENIED = -1;
constexpr int PERMISSION_GRANTED = 0;
} // namespace Constants
} // namespace AppExecFwk
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_BUNDLE_FRAMEWORK_BUNDLE_CONSTANTS_H
