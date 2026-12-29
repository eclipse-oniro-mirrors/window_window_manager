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

// Host-side implementation of the account "os_account_manager.h" replacement.

#include "os_account_manager.h"

#include <algorithm>

#include "account_stub.h"

namespace OHOS::DmsHostTest {
AccountStub& AccountStub::Instance()
{
    // The product code may use the stub while its static objects are destroyed, after main() has
    // returned. The stub must still exist then.
    static AccountStub* instance = new AccountStub();
    return *instance;
}

void AccountStub::Reset()
{
    users_.clear();
    result = ERR_OK;
}

void AccountStub::SetUserForeground(int32_t userId, const std::vector<uint64_t>& displayIds)
{
    if (displayIds.empty()) {
        users_.erase(userId);
        return;
    }
    users_[userId] = displayIds;
}

std::vector<uint64_t> AccountStub::DisplaysOfUser(int32_t userId) const
{
    auto it = users_.find(userId);
    return it != users_.end() ? it->second : std::vector<uint64_t>();
}

int32_t AccountStub::UserOnDisplay(uint64_t displayId) const
{
    for (const auto& entry : users_) {
        if (std::find(entry.second.begin(), entry.second.end(), displayId) != entry.second.end()) {
            return entry.first;
        }
    }
    return -1;
}
} // namespace OHOS::DmsHostTest

namespace OHOS {
namespace AccountSA {
ErrCode OsAccountManager::IsOsAccountForeground(const int32_t localId, bool& isForeground)
{
    DmsHostTest::AccountStub& stub = DmsHostTest::AccountStub::Instance();
    isForeground = stub.result == ERR_OK && !stub.DisplaysOfUser(localId).empty();
    return stub.result;
}

ErrCode OsAccountManager::GetForegroundOsAccountLocalId(const uint64_t displayId, int32_t& localId)
{
    DmsHostTest::AccountStub& stub = DmsHostTest::AccountStub::Instance();
    if (stub.result != ERR_OK) {
        return stub.result;
    }
    int32_t userId = stub.UserOnDisplay(displayId);
    if (userId < 0) {
        return ERR_NAME_NOT_FOUND;
    }
    localId = userId;
    return ERR_OK;
}

ErrCode OsAccountManager::GetForegroundOsAccountDisplayId(const int32_t localId, uint64_t& displayId)
{
    DmsHostTest::AccountStub& stub = DmsHostTest::AccountStub::Instance();
    if (stub.result != ERR_OK) {
        return stub.result;
    }
    std::vector<uint64_t> displayIds = stub.DisplaysOfUser(localId);
    if (displayIds.empty()) {
        return ERR_NAME_NOT_FOUND;
    }
    displayId = displayIds.front();
    return ERR_OK;
}

ErrCode OsAccountManager::GetForegroundOsAccountDisplayIds(const int32_t localId, std::vector<uint64_t>& displayIds)
{
    DmsHostTest::AccountStub& stub = DmsHostTest::AccountStub::Instance();
    if (stub.result != ERR_OK) {
        return stub.result;
    }
    displayIds = stub.DisplaysOfUser(localId);
    return ERR_OK;
}
} // namespace AccountSA
} // namespace OHOS
