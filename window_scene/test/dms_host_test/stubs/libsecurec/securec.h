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
 * Host-side replacement for "securec.h" from bounds_checking_function. The host build uses the standard
 * functions behind the same names.
 */
#ifndef DMS_HOST_TEST_STUBS_LIBSECUREC_SECUREC_H
#define DMS_HOST_TEST_STUBS_LIBSECUREC_SECUREC_H

#include <cstdio>
#include <cstring>

#ifndef EOK
#define EOK 0
#endif

namespace OHOS::DmsHostTest {
int SecureCopy(char* dst, size_t dstSize, const char* src);
int SecurePrintf(char* dst, size_t dstSize, size_t count, const char* format, ...)
    __attribute__((format(printf, 4, 5)));
} // namespace OHOS::DmsHostTest

inline int strcpy_s(char* dst, size_t dstSize, const char* src)
{
    return OHOS::DmsHostTest::SecureCopy(dst, dstSize, src);
}

template <size_t N>
inline int strcpy_s(char (&dst)[N], const char* src)
{
    return OHOS::DmsHostTest::SecureCopy(dst, N, src);
}

// Writes at most min(dstSize, count) - 1 characters. Returns the number of the characters that
// were written, or a negative value when "dst" is too small for the complete text.
template <typename... Args>
inline int snprintf_s(char* dst, size_t dstSize, size_t count, const char* format, Args... args)
{
    return OHOS::DmsHostTest::SecurePrintf(dst, dstSize, count, format, args...);
}
#endif // DMS_HOST_TEST_STUBS_LIBSECUREC_SECUREC_H
