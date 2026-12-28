/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for access_token "accesstoken_kit.h" and "native_token_info.h". Only the
 * methods that the product code uses. The access token service is replaced by AccessTokenStub, see
 * "access_token_stub.h".
 */
#ifndef DMS_HOST_TEST_STUBS_ACCESS_TOKEN_ACCESSTOKEN_KIT_H
#define DMS_HOST_TEST_STUBS_ACCESS_TOKEN_ACCESSTOKEN_KIT_H

#include <string>

#include "access_token_basic_type.h"

namespace OHOS {
namespace Security {
namespace AccessToken {
enum ATokenAplEnum {
    APL_INVALID = 0,
    APL_NORMAL = 1,
    APL_SYSTEM_BASIC = 2,
    APL_SYSTEM_CORE = 3,
    APL_ENUM_BUTT,
};

class NativeTokenInfo final {
public:
    ATokenAplEnum apl = APL_INVALID;
    std::string processName;
};

class AccessTokenKit {
public:
    static ATokenTypeEnum GetTokenTypeFlag(AccessTokenID tokenID);
    static int GetNativeTokenInfo(AccessTokenID tokenID, NativeTokenInfo& nativeTokenInfoRes);
    static int VerifyAccessToken(AccessTokenID tokenID, const std::string& permissionName);
};
} // namespace AccessToken
} // namespace Security
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_ACCESS_TOKEN_ACCESSTOKEN_KIT_H
