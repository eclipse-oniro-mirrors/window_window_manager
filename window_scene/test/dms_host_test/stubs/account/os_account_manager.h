/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for account "os_account_manager.h". Only the methods that the product code
 * uses. The account service is replaced by AccountStub, see "account_stub.h".
 */
#ifndef DMS_HOST_TEST_STUBS_ACCOUNT_OS_ACCOUNT_MANAGER_H
#define DMS_HOST_TEST_STUBS_ACCOUNT_OS_ACCOUNT_MANAGER_H

#include <cstdint>
#include <vector>

#include "errors.h"

namespace OHOS {
namespace AccountSA {
class OsAccountManager {
public:
    static ErrCode IsOsAccountForeground(const int32_t localId, bool& isForeground);
    static ErrCode GetForegroundOsAccountLocalId(const uint64_t displayId, int32_t& localId);
    static ErrCode GetForegroundOsAccountDisplayId(const int32_t localId, uint64_t& displayId);
    static ErrCode GetForegroundOsAccountDisplayIds(const int32_t localId, std::vector<uint64_t>& displayIds);
};
} // namespace AccountSA
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_ACCOUNT_OS_ACCOUNT_MANAGER_H
