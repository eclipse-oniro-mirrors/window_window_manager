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

// Host-side implementation of the access token replacements.

#include "accesstoken_kit.h"
#include "privacy_kit.h"
#include "tokenid_kit.h"

#include <algorithm>

#include "access_token_stub.h"

namespace OHOS::DmsHostTest {
AccessTokenStub& AccessTokenStub::Instance()
{
    // The product code may use the stub while its static objects are destroyed, after main() has
    // returned. The stub must still exist then.
    static AccessTokenStub* instance = new AccessTokenStub();
    return *instance;
}

void AccessTokenStub::Reset()
{
    defaultTokenType = Security::AccessToken::TOKEN_HAP;
    getNativeTokenInfoResult = 0;
    verifyAccessTokenResult = 0;
    addPermissionUsedRecordResult = 0;
    calls.clear();
    tokens_.clear();
    permissions_.clear();
}

void AccessTokenStub::AddToken(Security::AccessToken::AccessTokenID tokenId, const TokenInfo& info)
{
    tokens_[tokenId] = info;
}

void AccessTokenStub::GrantPermission(Security::AccessToken::AccessTokenID tokenId,
    const std::string& permission)
{
    permissions_.insert({ tokenId, permission });
}

bool AccessTokenStub::HasToken(Security::AccessToken::AccessTokenID tokenId) const
{
    return tokens_.count(tokenId) != 0;
}

Security::AccessToken::ATokenTypeEnum AccessTokenStub::TypeOf(
    Security::AccessToken::AccessTokenID tokenId) const
{
    auto it = tokens_.find(tokenId);
    return it != tokens_.end() ? it->second.type : defaultTokenType;
}

bool AccessTokenStub::IsSystemApp(Security::AccessToken::AccessTokenID tokenId) const
{
    auto it = tokens_.find(tokenId);
    return it != tokens_.end() ? it->second.isSystemApp : false;
}

bool AccessTokenStub::IsGranted(Security::AccessToken::AccessTokenID tokenId,
    const std::string& permission) const
{
    return permissions_.count({ tokenId, permission }) != 0;
}

size_t AccessTokenStub::CountCalls(const std::string& name) const
{
    return static_cast<size_t>(std::count_if(calls.begin(), calls.end(), [&name](const std::string& call) {
        return call.compare(0, name.size(), name) == 0 && call.size() > name.size() && call[name.size()] == ':';
    }));
}
} // namespace OHOS::DmsHostTest

namespace OHOS {
namespace Security {
namespace AccessToken {
ATokenTypeEnum AccessTokenKit::GetTokenTypeFlag(AccessTokenID tokenID)
{
    DmsHostTest::AccessTokenStub& stub = DmsHostTest::AccessTokenStub::Instance();
    stub.calls.push_back("GetTokenTypeFlag:" + std::to_string(tokenID));
    return stub.TypeOf(tokenID);
}

int AccessTokenKit::GetNativeTokenInfo(AccessTokenID tokenID, NativeTokenInfo& nativeTokenInfoRes)
{
    DmsHostTest::AccessTokenStub& stub = DmsHostTest::AccessTokenStub::Instance();
    stub.calls.push_back("GetNativeTokenInfo:" + std::to_string(tokenID));
    if (stub.getNativeTokenInfoResult != 0) {
        return stub.getNativeTokenInfoResult;
    }
    nativeTokenInfoRes.processName.clear();
    return 0;
}

int AccessTokenKit::VerifyAccessToken(AccessTokenID tokenID, const std::string& permissionName)
{
    DmsHostTest::AccessTokenStub& stub = DmsHostTest::AccessTokenStub::Instance();
    stub.calls.push_back("VerifyAccessToken:" + std::to_string(tokenID) + ":" + permissionName);
    if (stub.verifyAccessTokenResult != 0) {
        return stub.verifyAccessTokenResult;
    }
    return stub.IsGranted(tokenID, permissionName) ? PERMISSION_GRANTED : PERMISSION_DENIED;
}

bool TokenIdKit::IsSystemAppByFullTokenID(uint64_t tokenId)
{
    DmsHostTest::AccessTokenStub& stub = DmsHostTest::AccessTokenStub::Instance();
    stub.calls.push_back("IsSystemAppByFullTokenID:" + std::to_string(tokenId));
    return stub.IsSystemApp(static_cast<AccessTokenID>(tokenId));
}

int32_t PrivacyKit::AddPermissionUsedRecord(AccessTokenID tokenID, const std::string& permissionName,
    int32_t successCount, int32_t failCount, bool asyncMode)
{
    (void)successCount;
    (void)failCount;
    (void)asyncMode;
    DmsHostTest::AccessTokenStub& stub = DmsHostTest::AccessTokenStub::Instance();
    stub.calls.push_back("AddPermissionUsedRecord:" + std::to_string(tokenID) + ":" + permissionName);
    return stub.addPermissionUsedRecordResult;
}
} // namespace AccessToken
} // namespace Security
} // namespace OHOS
