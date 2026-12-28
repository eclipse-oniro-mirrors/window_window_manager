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
 * State behind the access token replacements "accesstoken_kit.h", "tokenid_kit.h" and
 * "privacy_kit.h". This file does not exist on the device.
 *
 * - What the service reports about a token comes from the fields below, which the test sets.
 * - Every call that the product code makes is recorded in "calls".
 */

#ifndef DMS_HOST_TEST_STUBS_ACCESS_TOKEN_STUB_H
#define DMS_HOST_TEST_STUBS_ACCESS_TOKEN_STUB_H

#include <map>
#include <set>
#include <string>
#include <vector>

#include "accesstoken_kit.h"
#include "tokenid_kit.h"

namespace OHOS::DmsHostTest {

class AccessTokenStub {
public:
    static AccessTokenStub& Instance();

    // Clears the state and the calls.
    void Reset();

    // Test entry: describes a token. The type defaults to TOKEN_HAP, the process name is empty and
    // the token is not a system application.
    struct TokenInfo {
        Security::AccessToken::ATokenTypeEnum type = Security::AccessToken::TOKEN_HAP;
        std::string processName;
        bool isSystemApp = false;
    };
    void AddToken(Security::AccessToken::AccessTokenID tokenId, const TokenInfo& info);

    // Test entry: grants a permission to a token.
    void GrantPermission(Security::AccessToken::AccessTokenID tokenId, const std::string& permission);

    // Whether the token is known: it was added with AddToken.
    bool HasToken(Security::AccessToken::AccessTokenID tokenId) const;

    // The answers that the service gives: the type of the token, whether it is a system
    // application and whether a permission is granted to it.
    Security::AccessToken::ATokenTypeEnum TypeOf(Security::AccessToken::AccessTokenID tokenId) const;
    bool IsSystemApp(Security::AccessToken::AccessTokenID tokenId) const;
    bool IsGranted(Security::AccessToken::AccessTokenID tokenId, const std::string& permission) const;

    // What a token type lookup returns for a token that the test did not describe.
    Security::AccessToken::ATokenTypeEnum defaultTokenType = Security::AccessToken::TOKEN_HAP;

    // What the calls of the product code return when they fail. Zero is the success code.
    int getNativeTokenInfoResult = 0;
    int verifyAccessTokenResult = 0;
    int32_t addPermissionUsedRecordResult = 0;

    // The calls that the product code has made, in order: "GetTokenTypeFlag:<tokenId>",
    // "GetNativeTokenInfo:<tokenId>", "VerifyAccessToken:<tokenId>:<permission>",
    // "IsSystemAppByFullTokenID:<tokenId>" and
    // "AddPermissionUsedRecord:<tokenId>:<permission>".
    std::vector<std::string> calls;

    // How many recorded calls have the given name, which is the text before the first colon.
    size_t CountCalls(const std::string& name) const;

private:
    AccessTokenStub() = default;

    std::map<Security::AccessToken::AccessTokenID, TokenInfo> tokens_;
    std::set<std::pair<Security::AccessToken::AccessTokenID, std::string>> permissions_;
};

} // namespace OHOS::DmsHostTest

#endif // DMS_HOST_TEST_STUBS_ACCESS_TOKEN_STUB_H
