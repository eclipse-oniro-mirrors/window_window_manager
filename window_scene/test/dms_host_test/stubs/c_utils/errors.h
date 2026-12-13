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
 * Host-side replacement for c_utils "errors.h". Only the common codes that the host build names.
 */
#ifndef DMS_HOST_TEST_STUBS_C_UTILS_ERRORS_H
#define DMS_HOST_TEST_STUBS_C_UTILS_ERRORS_H

#include <cerrno>

namespace OHOS {
using ErrCode = int;

enum {
    SUBSYS_COMMON = 0,
};

// Offset of the common errors: ErrCodeOffset(SUBSYS_COMMON) in the device header.
constexpr ErrCode BASE_ERR_OFFSET = 0;

enum {
    ERR_OK = 0,
    ERR_NO_MEMORY = BASE_ERR_OFFSET + ENOMEM,
    ERR_INVALID_OPERATION = BASE_ERR_OFFSET + ENOSYS,
    ERR_INVALID_VALUE = BASE_ERR_OFFSET + EINVAL,
    ERR_NAME_NOT_FOUND = BASE_ERR_OFFSET + ENOENT,
    ERR_PERMISSION_DENIED = BASE_ERR_OFFSET + EPERM,
    ERR_NO_INIT = BASE_ERR_OFFSET + ENODEV,
    ERR_ALREADY_EXISTS = BASE_ERR_OFFSET + EEXIST,
    ERR_DEAD_OBJECT = BASE_ERR_OFFSET + EPIPE,
    ERR_OVERFLOW = BASE_ERR_OFFSET + EOVERFLOW,
    ERR_ENOUGH_DATA = BASE_ERR_OFFSET + ENODATA,
    ERR_WOULD_BLOCK = BASE_ERR_OFFSET + EWOULDBLOCK,
    ERR_TIMED_OUT = BASE_ERR_OFFSET + ETIMEDOUT
};
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_C_UTILS_ERRORS_H
