/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for access_token "access_token_basic_type.h". Only the definitions that
 * the host build names. The values are the ones of the device.
 */
#ifndef DMS_HOST_TEST_STUBS_ACCESS_TOKEN_ACCESS_TOKEN_BASIC_TYPE_H
#define DMS_HOST_TEST_STUBS_ACCESS_TOKEN_ACCESS_TOKEN_BASIC_TYPE_H

#include <cstdint>

namespace OHOS {
namespace Security {
namespace AccessToken {
typedef unsigned int AccessTokenID;
typedef uint64_t FullTokenID;
constexpr const AccessTokenID INVALID_TOKENID = 0;

typedef enum TypeATokenTypeEnum {
    TOKEN_INVALID = -1,
    TOKEN_HAP = 0,
    TOKEN_NATIVE,
    TOKEN_SHELL,
    TOKEN_TYPE_BUTT,
} ATokenTypeEnum;

typedef enum TypePermissionState {
    PERMISSION_DENIED = -1,
    PERMISSION_GRANTED = 0,
} PermissionState;
} // namespace AccessToken
} // namespace Security
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_ACCESS_TOKEN_ACCESS_TOKEN_BASIC_TYPE_H
