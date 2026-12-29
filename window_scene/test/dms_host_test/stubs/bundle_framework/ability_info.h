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
 * Host-side replacement for bundle_framework "ability_info.h".
 * Only the enumerations and the class name that the product code uses.
 */
#ifndef DMS_HOST_TEST_STUBS_BUNDLE_FRAMEWORK_ABILITY_INFO_H
#define DMS_HOST_TEST_STUBS_BUNDLE_FRAMEWORK_ABILITY_INFO_H

#include <string>

namespace OHOS {
namespace AppExecFwk {
enum class SupportWindowMode {
    FULLSCREEN = 0,
    SPLIT,
    FLOATING,
};

enum class DisplayOrientation : uint32_t {
    UNSPECIFIED = 0,
    LANDSCAPE,
    PORTRAIT,
    FOLLOWRECENT,
    LANDSCAPE_INVERTED,
    PORTRAIT_INVERTED,
    AUTO_ROTATION,
    AUTO_ROTATION_LANDSCAPE,
    AUTO_ROTATION_PORTRAIT,
    AUTO_ROTATION_RESTRICTED,
    AUTO_ROTATION_LANDSCAPE_RESTRICTED,
    AUTO_ROTATION_PORTRAIT_RESTRICTED,
    LOCKED,
    AUTO_ROTATION_UNSPECIFIED,
    FOLLOW_DESKTOP,
};

enum class ExtensionAbilityType {
    FORM = 0,
    WORK_SCHEDULER = 1,
    INPUTMETHOD = 2,
    SERVICE = 3,
    WALLPAPER = 8,
    WINDOW = 10,
    UNSPECIFIED = 255,
    UI = 256,
    SYS_COMMON_UI = 500,
};

enum class AbilityType : uint32_t {
    UNKNOWN = 0,
    PAGE,
};

struct AbilityInfo {
    std::string name;
    std::string bundleName;
    AbilityType type = AbilityType::UNKNOWN;
};
} // namespace AppExecFwk
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_BUNDLE_FRAMEWORK_ABILITY_INFO_H
