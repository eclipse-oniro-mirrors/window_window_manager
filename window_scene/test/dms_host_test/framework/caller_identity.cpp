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

#include "caller_identity.h"

namespace OHOS::DmsHostTest {
namespace {
// The other callers are not the default caller: another process, another application and another
// access token. They are of the current user, like the default caller, except for the system
// application of another user.
constexpr pid_t OTHER_CALLER_PID = DEFAULT_CALLER_PID + 1;
constexpr pid_t OTHER_CALLER_UID = DEFAULT_CALLER_UID + 1;
constexpr uint32_t TOKEN_ID_OF_NON_SYSTEM_APP = DEFAULT_CALLER_TOKEN_ID + 1;
constexpr uint32_t TOKEN_ID_OF_NATIVE_PROCESS = DEFAULT_CALLER_TOKEN_ID + 2;
constexpr uint32_t TOKEN_ID_OF_HDCD = DEFAULT_CALLER_TOKEN_ID + 3;
constexpr uint32_t TOKEN_ID_OF_SYSTEM_APP_OF_ANOTHER_USER = DEFAULT_CALLER_TOKEN_ID + 4;
constexpr int32_t ANOTHER_USER_ID = CURRENT_USER_ID + 1;
constexpr pid_t ANOTHER_USER_CALLER_PID = DEFAULT_CALLER_PID + 20;
// DMS gets the user of a caller by dividing its uid by the range of a user, see GetUserIdByUid()
// in wm_common.h. The application has the same index within its user as the default caller.
constexpr pid_t ANOTHER_USER_CALLER_UID = ANOTHER_USER_ID * 200000 + DEFAULT_CALLER_UID % 200000;
} // namespace

CallerScope::CallerScope(CallerKind kind, const std::vector<std::string>& permissions)
{
    AccessTokenStub::TokenInfo token;
    uint32_t tokenId = TOKEN_ID_OF_NON_SYSTEM_APP;
    pid_t pid = OTHER_CALLER_PID;
    pid_t uid = OTHER_CALLER_UID;
    uint64_t userId = CURRENT_USER_ID;
    if (kind == CallerKind::NATIVE_PROCESS || kind == CallerKind::HDCD) {
        token.type = Security::AccessToken::ATokenTypeEnum::TOKEN_NATIVE;
        token.processName = kind == CallerKind::HDCD ? "hdcd" : "dms_host_test_native";
        tokenId = kind == CallerKind::HDCD ? TOKEN_ID_OF_HDCD : TOKEN_ID_OF_NATIVE_PROCESS;
    } else if (kind == CallerKind::SYSTEM_APP_OF_ANOTHER_USER) {
        token.isSystemApp = true;
        token.processName = "dms_host_test_other_user";
        tokenId = TOKEN_ID_OF_SYSTEM_APP_OF_ANOTHER_USER;
        pid = ANOTHER_USER_CALLER_PID;
        uid = ANOTHER_USER_CALLER_UID;
        userId = ANOTHER_USER_ID;
    }
    AccessTokenStub::Instance().AddToken(tokenId, token);
    for (const std::string& permission : permissions) {
        AccessTokenStub::Instance().GrantPermission(tokenId, permission);
    }
    tokenId_ = tokenId;
    IPCSkeleton::SetCallingIdentityInfo(pid, uid, tokenId, static_cast<uint64_t>(userId));
}

uint32_t CallerScope::TokenId() const
{
    return tokenId_;
}

CallerScope::~CallerScope()
{
    IPCSkeleton::SetCallingIdentityInfo(DEFAULT_CALLER_PID, DEFAULT_CALLER_UID, DEFAULT_CALLER_TOKEN_ID,
        static_cast<uint64_t>(CURRENT_USER_ID));
}
} // namespace OHOS::DmsHostTest
