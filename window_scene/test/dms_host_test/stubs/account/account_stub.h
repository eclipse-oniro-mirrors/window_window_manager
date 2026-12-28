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
 * State behind the account "os_account_manager.h" replacement. This file does not exist on the
 * device.
 *
 * - The account service does not run on the host. Which user is in the foreground on which
 *   display comes from SetUserForeground, which the test calls.
 * - What the calls return to the product code comes from "result".
 */

#ifndef DMS_HOST_TEST_STUBS_ACCOUNT_STUB_H
#define DMS_HOST_TEST_STUBS_ACCOUNT_STUB_H

#include <cstdint>
#include <map>
#include <vector>

#include "errors.h"

namespace OHOS::DmsHostTest {

class AccountStub {
public:
    static AccountStub& Instance();

    // Clears the users and the result.
    void Reset();

    // Test entry: makes the user be in the foreground on exactly the given displays. An empty
    // list puts the user in the background.
    void SetUserForeground(int32_t userId, const std::vector<uint64_t>& displayIds);

    // The displays on which the user is in the foreground, in the order of SetUserForeground.
    std::vector<uint64_t> DisplaysOfUser(int32_t userId) const;

    // The user that is in the foreground on the display, or -1 when there is none.
    int32_t UserOnDisplay(uint64_t displayId) const;

    // What a call returns to the product code. ERR_OK unless the test changes it.
    ErrCode result = ERR_OK;

private:
    AccountStub() = default;

    std::map<int32_t, std::vector<uint64_t>> users_;
};

} // namespace OHOS::DmsHostTest

#endif // DMS_HOST_TEST_STUBS_ACCOUNT_STUB_H
