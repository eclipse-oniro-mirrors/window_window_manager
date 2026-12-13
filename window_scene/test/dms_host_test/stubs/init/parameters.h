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
 * Host-side replacement for init "parameters.h" and "parameter.h".
 *
 * The interface of the device headers is kept. A parameter that was neither set by the test nor
 * a boot parameter of the device returns the default value. Setting a parameter notifies the
 * registered watchers.
 * The functions and types with "HostTest" in their name do not exist on the device.
 */

#ifndef DMS_HOST_TEST_STUBS_PARAMETERS_H
#define DMS_HOST_TEST_STUBS_PARAMETERS_H

#include <cstdint>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#define PARAM_CONST_VALUE_LEN_MAX 4096
#define PARAM_VALUE_LEN_MAX 96
#define PARAM_NAME_LEN_MAX 96
#define PARAM_BUFFER_MAX (0x01 << 16)

typedef void (*ParameterChgPtr)(const char* key, const char* value, void* context);

// C interface.
int GetParameter(const char* key, const char* def, char* value, uint32_t len);
int SetParameter(const char* key, const char* value);
int WaitParameter(const char* key, const char* value, int timeout);
int WatchParameter(const char* keyPrefix, ParameterChgPtr callback, void* context);

namespace OHOS::DmsHostTest {
// Returns nullptr when the parameter is not set.
const std::string* FindHostTestParameter(const std::string& key);

template <typename T>
T ReadHostTestInt(const std::string& key, T def, T min, T max)
{
    T result = def;
    const std::string* data = FindHostTestParameter(key);
    if (data != nullptr) {
        std::istringstream stream(*data);
        stream >> result;
    }
    return result < min || result > max ? def : result;
}
} // namespace OHOS::DmsHostTest

namespace OHOS {
namespace system {
std::string GetParameter(const std::string& key, const std::string& def);
bool GetBoolParameter(const std::string& key, bool def);

template <typename T>
T GetIntParameter(const std::string& key, T def, T min = std::numeric_limits<T>::min(),
    T max = std::numeric_limits<T>::max())
{
    return DmsHostTest::ReadHostTestInt(key, def, min, max);
}

template <typename T>
T GetUintParameter(const std::string& key, T def, T max = std::numeric_limits<T>::max())
{
    return DmsHostTest::ReadHostTestInt(key, def, static_cast<T>(0), max);
}

bool SetParameter(const std::string& key, const std::string& value);
std::string GetDeviceType();
} // namespace system
} // namespace OHOS

namespace OHOS::DmsHostTest {
// Test entry: sets a parameter and notifies the watchers registered for a matching prefix.
void SetHostTestParameter(const std::string& key, const std::string& value);

// Test entry: notifies the watchers of a change without changing the value of the parameter.
void NotifyHostTestParameterChange(const std::string& key, const std::string& value);

// Test entry: removes every parameter that was set and every watcher. The boot parameters of
// the device stay, see DMS_HOST_TEST_PARAMETERS in "parameters.cpp".
void ResetHostTestParameters();

// Test entry: the parameters that the product code has set, oldest first, as "<key>=<value>".
std::vector<std::string> GetHostTestSetParameters();

// Test entry: the parameter watchers that the product code has registered, as "<prefix>".
std::vector<std::string> GetHostTestParameterWatchers();
} // namespace OHOS::DmsHostTest

#endif // DMS_HOST_TEST_STUBS_PARAMETERS_H
