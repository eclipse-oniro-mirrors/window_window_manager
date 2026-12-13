/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for bundle_framework "bundle_info.h". Only the definitions that the host
 * build names. The values are the ones of the device.
 */
#ifndef DMS_HOST_TEST_STUBS_BUNDLE_FRAMEWORK_BUNDLE_INFO_H
#define DMS_HOST_TEST_STUBS_BUNDLE_FRAMEWORK_BUNDLE_INFO_H

#include <cstdint>
#include <string>
#include <vector>

#include "ability_info.h"

namespace OHOS {
namespace AppExecFwk {
enum BundleFlag {
    GET_BUNDLE_DEFAULT = 0x00000000,
    GET_BUNDLE_WITH_ABILITIES = 0x00000001,
    GET_BUNDLE_WITH_REQUESTED_PERMISSION = 0x00000010,
    GET_BUNDLE_WITH_EXTENSION_INFO = 0x00000020,
    GET_BUNDLE_WITH_HAP_MODULE = 0x00000040,
    GET_BUNDLE_WITH_SIGNATURE_INFO = 0x00000080,
};

enum class GetBundleInfoFlag : uint32_t {
    GET_BUNDLE_INFO_DEFAULT = 0x00000000,
    GET_BUNDLE_INFO_WITH_SIGNATURE_INFO = 0x00000080,
};

struct SignatureInfo {
    std::string appId;
    std::string appIdentifier;
};

struct ApplicationInfo {
    uint32_t accessTokenId = 0;
};

struct ExtensionAbilityInfo {
    ExtensionAbilityType type = ExtensionAbilityType::UNSPECIFIED;
};

struct BundleInfo {
    std::string name;
    std::string appIdentifier;
    uint32_t targetVersion = 0;
    SignatureInfo signatureInfo;
    ApplicationInfo applicationInfo;
    std::vector<ExtensionAbilityInfo> extensionInfos;
};
} // namespace AppExecFwk
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_BUNDLE_FRAMEWORK_BUNDLE_INFO_H
