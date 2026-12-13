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
 * Host-side replacement for "string_ex.h" from c_utils. Only the functions that the host build needs; the
 * ones that are not used only have to compile.
 */
#ifndef DMS_HOST_TEST_STUBS_C_UTILS_STRING_EX_H
#define DMS_HOST_TEST_STUBS_C_UTILS_STRING_EX_H

#include <cstdint>
#include <string>
#include <vector>

namespace OHOS {
// Implemented in string_ex.cpp.
std::string UpperStr(const std::string& str);
std::string LowerStr(const std::string& str);
std::string ReplaceStr(const std::string& str, const std::string& src, const std::string& dst);
std::string TrimStr(const std::string& str, const char cTrim = ' ');
bool StrToInt(const std::string& str, int& value);
bool IsNumericStr(const std::string& str);
bool StartWith(const std::string& str, const std::string& prefix);
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_C_UTILS_STRING_EX_H
