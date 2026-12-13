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
 * Force-included before every translation unit (see CMakeLists.txt, flag "-include").
 *
 * The product code is written for clang with libc++. Some of its files use names that libc++
 * declares in a header that the file includes for another purpose, such as "float_t" from
 * <math.h> or "std::function" from <functional>. libstdc++, which the host build uses, does not
 * declare them in the same headers. This file includes the standard headers that are needed, so
 * that the product sources stay unchanged.
 */

#ifndef DMS_HOST_TEST_STUBS_HOST_COMPATIBILITY_H
#define DMS_HOST_TEST_STUBS_HOST_COMPATIBILITY_H

#include <algorithm>
#include <array>
#include <atomic>
#include <bitset>
#include <charconv>
#include <chrono>
#include <climits>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <iomanip>
#include <limits>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <numeric>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

#endif // DMS_HOST_TEST_STUBS_HOST_COMPATIBILITY_H
