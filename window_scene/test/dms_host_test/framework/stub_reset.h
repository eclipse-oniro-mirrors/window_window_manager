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
 * The initial state of the host test.
 *
 * The product code runs against the replacements in "stubs/" (see docs/dms/dms_host_test/dms_host_test.md). A
 * test must not depend on what an earlier test left in them, so the test base restores this state
 * before every test.
 */

#ifndef DMS_HOST_TEST_FRAMEWORK_STUB_RESET_H
#define DMS_HOST_TEST_FRAMEWORK_STUB_RESET_H

#include <sys/types.h>
#include <cstdint>

namespace OHOS::DmsHostTest {

// The current user of the device: the first user, which has the id 100 on a device.
constexpr int32_t CURRENT_USER_ID = 100;

// The caller that the host tests act as by default: an application of the current user that has
// the access token of a system application. That is what the SceneBoard is, which registers its
// client with DMS. DMS tells the users of its callers apart by the uid: the user is the uid
// divided by the range of a user (BASE_USER_RANGE in wm_common.h, 200000). The access token
// service knows the token of the caller.
//
// A test that needs another caller changes the identity with
// IPCSkeleton::SetCallingIdentityInfo() and describes the token with AccessTokenStub::AddToken().
constexpr pid_t DEFAULT_CALLER_PID = 1000;
constexpr pid_t DEFAULT_CALLER_UID = CURRENT_USER_ID * 200000 + 10000;
constexpr uint32_t DEFAULT_CALLER_TOKEN_ID = 1;

// Restores the initial state of every replacement:
// - the results that the calls of the product code get, and the calls that they recorded;
// - the system parameters, the access tokens, the bundles, the settings and the system abilities;
// - the product configuration, which DmsHostTest::SceneConfigStub holds;
// - the fake clock, which goes back to 0, and the waiting tasks and timers;
// - the caller identity, which becomes the default caller above.
void ResetStubs();

} // namespace OHOS::DmsHostTest

#endif // DMS_HOST_TEST_FRAMEWORK_STUB_RESET_H
