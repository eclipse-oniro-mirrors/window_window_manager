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

// Host-side implementation of the "securec.h" replacement.

#include "securec.h"

#include <algorithm>
#include <cerrno>
#include <cstdarg>

namespace OHOS::DmsHostTest {
int SecureCopy(char* dst, size_t dstSize, const char* src)
{
    if (dst == nullptr || src == nullptr || dstSize == 0) {
        return EINVAL;
    }
    size_t length = std::strlen(src);
    if (length >= dstSize) {
        dst[0] = '\0';
        return ERANGE;
    }
    std::memcpy(dst, src, length + 1);
    return EOK;
}
} // namespace OHOS::DmsHostTest

namespace OHOS::DmsHostTest {
int SecurePrintf(char* dst, size_t dstSize, size_t count, const char* format, ...)
{
    if (dst == nullptr || dstSize == 0) {
        return EINVAL;
    }
    dst[0] = '\0';
    va_list args;
    va_start(args, format);
    // securec writes at most count characters and always terminates the text.
    int written = vsnprintf(dst, std::min(dstSize, count + 1), format, args);
    va_end(args);
    return written;
}
} // namespace OHOS::DmsHostTest
