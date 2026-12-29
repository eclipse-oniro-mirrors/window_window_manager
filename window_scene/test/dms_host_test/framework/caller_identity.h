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
 * Another caller of DMS for a test.
 *
 * The product code learns who calls it from IPCSkeleton, see stub_reset.h. The tests act as a
 * system application of the current user, which is what the SceneBoard is. DMS refuses some
 * requests to callers that are not system applications, and answers some requests only to a system
 * ability. A test makes its calls as another caller while a CallerScope object lives:
 *
 *     const DmsHostTest::CallerScope caller(DmsHostTest::CallerKind::NON_SYSTEM_APP);
 *     EXPECT_EQ(Dms().SetVirtualPixelRatio(0, 2.0f), DMError::DM_ERROR_NOT_SYSTEM_APP);
 *
 * The object restores the default caller when it dies. That must be before the test ends, because
 * the test base stops DMS as the default caller: keep the object in the body of the test, not in
 * the fixture.
 */

#ifndef DMS_HOST_TEST_FRAMEWORK_CALLER_IDENTITY_H
#define DMS_HOST_TEST_FRAMEWORK_CALLER_IDENTITY_H

#include <cstdint>
#include <string>
#include <vector>

#include "access_token/access_token_stub.h"
#include "ipc/ipc_skeleton.h"
#include "stub_reset.h"

namespace OHOS::DmsHostTest {

// The kinds of caller that a test can act as, besides the default one.
enum class CallerKind {
    // An application of the current user that is not a system application.
    NON_SYSTEM_APP,
    // A native process, such as a system ability. DMS takes it for a system caller, and for the
    // kind of caller that may do what only system abilities do.
    NATIVE_PROCESS,
    // The daemon of the debugging connection (hdcd). It is not a system application, but DMS
    // accepts it as a system caller for the requests that a developer makes from a computer.
    HDCD,
    // A system application of another user, which is the next user. DMS tells the users apart by
    // the uid of the caller. The SceneBoard of that user makes its requests as this caller.
    SYSTEM_APP_OF_ANOTHER_USER,
};

class CallerScope {
public:
    // The caller holds the permissions that are named, for example
    // "ohos.permission.ACCESS_VIRTUAL_SCREEN".
    explicit CallerScope(CallerKind kind, const std::vector<std::string>& permissions = {});
    ~CallerScope();
    CallerScope(const CallerScope&) = delete;
    CallerScope& operator=(const CallerScope&) = delete;

    // The access token of the caller, for the entries of AccessTokenStub that take one.
    uint32_t TokenId() const;

private:
    uint32_t tokenId_ = 0;
};

} // namespace OHOS::DmsHostTest

#endif // DMS_HOST_TEST_FRAMEWORK_CALLER_IDENTITY_H
