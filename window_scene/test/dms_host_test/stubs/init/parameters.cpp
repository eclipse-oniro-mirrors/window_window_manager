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
#include "parameters.h"

#include <algorithm>
#include <cstdlib>
#include <mutex>

namespace OHOS::DmsHostTest {
namespace {
// The environment variable DMS_HOST_TEST_PARAMETERS has the boot parameters of a device that is
// not a phone, as "name=value" separated by semicolons. The product code reads a boot parameter
// once per process, while its static objects are created, so a test cannot set it: the process
// must start with it. The test program starts a process with the variable for the tests of such a
// device, see framework/test_main.cpp.
// The boot parameters that every device has. The product code reads the type of the device from
// const.product.devicetype, for example to know whether the device can capture its screen. The
// devices of the tests are phones, and a boot parameter of the environment variable replaces one
// of them. The table holds texts and no object that needs constructing: the product code reads a
// boot parameter while its own global objects are constructed, which may be before the objects of
// this file are.
struct BootParameter {
    const char* name;
    const char* value;
};
constexpr BootParameter BOOT_PARAMETERS_OF_EVERY_DEVICE[] = {
    { "const.product.devicetype", "phone" },
};

std::vector<std::pair<std::string, std::string>> BootParameters()
{
    std::vector<std::pair<std::string, std::string>> boot;
    for (const BootParameter& parameter : BOOT_PARAMETERS_OF_EVERY_DEVICE) {
        boot.emplace_back(parameter.name, parameter.value);
    }
    const char* variable = std::getenv("DMS_HOST_TEST_PARAMETERS");
    const std::string text = variable != nullptr ? variable : "";
    size_t start = 0;
    while (start < text.size()) {
        const size_t end = text.find(';', start);
        const std::string pair = text.substr(start, end == std::string::npos ? end : end - start);
        const size_t equal = pair.find('=');
        if (equal != std::string::npos) {
            const std::string name = pair.substr(0, equal);
            const auto known = std::find_if(boot.begin(), boot.end(),
                [&name](const std::pair<std::string, std::string>& entry) { return entry.first == name; });
            if (known != boot.end()) {
                known->second = pair.substr(equal + 1);
            } else {
                boot.emplace_back(name, pair.substr(equal + 1));
            }
        }
        start = end == std::string::npos ? text.size() : end + 1;
    }
    return boot;
}

struct ParameterStore {
    std::mutex mutex;
    // The boot parameters of the device: what the environment variable DMS_HOST_TEST_PARAMETERS
    // names, see BootParameters().
    std::vector<std::pair<std::string, std::string>> boot = BootParameters();
    std::vector<std::pair<std::string, std::string>> values;      // key, value
    std::vector<std::pair<std::string, std::string>> setByProduct; // key, value
    struct Watcher {
        std::string prefix;
        ParameterChgPtr callback = nullptr;
        void* context = nullptr;
    };
    std::vector<Watcher> watchers;
};

ParameterStore& Store()
{
    static ParameterStore* store = new ParameterStore();
    return *store;
}

bool HasPrefix(const std::string& key, const std::string& prefix)
{
    return prefix.empty() || key.compare(0, prefix.size(), prefix) == 0;
}
} // namespace

const std::string* FindHostTestParameter(const std::string& key)
{
    std::lock_guard<std::mutex> lock(Store().mutex);
    for (auto* list : { &Store().values, &Store().boot }) {
        for (auto& item : *list) {
            if (item.first == key) {
                return &item.second;
            }
        }
    }
    return nullptr;
}

void SetHostTestParameter(const std::string& key, const std::string& value)
{
    {
        std::lock_guard<std::mutex> lock(Store().mutex);
        auto& values = Store().values;
        auto it = std::find_if(values.begin(), values.end(), [&key](const auto& item) { return item.first == key; });
        if (it != values.end()) {
            it->second = value;
        } else {
            values.emplace_back(key, value);
        }
    }
    NotifyHostTestParameterChange(key, value);
}

void NotifyHostTestParameterChange(const std::string& key, const std::string& value)
{
    std::vector<ParameterStore::Watcher> watchers;
    {
        std::lock_guard<std::mutex> lock(Store().mutex);
        for (const auto& watcher : Store().watchers) {
            if (HasPrefix(key, watcher.prefix)) {
                watchers.push_back(watcher);
            }
        }
    }
    // The watchers run without the lock, because they may read or watch parameters themselves.
    for (const auto& watcher : watchers) {
        watcher.callback(key.c_str(), value.c_str(), watcher.context);
    }
}

void ResetHostTestParameters()
{
    std::lock_guard<std::mutex> lock(Store().mutex);
    Store().values.clear();
    Store().setByProduct.clear();
    Store().watchers.clear();
}

std::vector<std::string> GetHostTestSetParameters()
{
    std::lock_guard<std::mutex> lock(Store().mutex);
    std::vector<std::string> result;
    for (const auto& item : Store().setByProduct) {
        result.push_back(item.first + "=" + item.second);
    }
    return result;
}

std::vector<std::string> GetHostTestParameterWatchers()
{
    std::lock_guard<std::mutex> lock(Store().mutex);
    std::vector<std::string> result;
    for (const auto& watcher : Store().watchers) {
        result.push_back(watcher.prefix);
    }
    return result;
}
} // namespace OHOS::DmsHostTest

int GetParameter(const char* key, const char* def, char* value, uint32_t len)
{
    if (key == nullptr || value == nullptr || len == 0) {
        return -1;
    }
    const std::string* data = OHOS::DmsHostTest::FindHostTestParameter(key);
    std::string result = data != nullptr ? *data : (def != nullptr ? def : "");
    size_t copied = std::min(result.size(), static_cast<size_t>(len - 1));
    std::copy_n(result.begin(), copied, value);
    value[copied] = '\0';
    return static_cast<int>(copied);
}

int SetParameter(const char* key, const char* value)
{
    if (key == nullptr || value == nullptr) {
        return -1;
    }
    OHOS::system::SetParameter(key, value);
    return 0;
}

int WaitParameter(const char* key, const char* value, int timeout)
{
    (void)timeout;
    const std::string* data = OHOS::DmsHostTest::FindHostTestParameter(key != nullptr ? key : "");
    return data != nullptr && (value == nullptr || *data == value) ? 0 : -1;
}

int WatchParameter(const char* keyPrefix, ParameterChgPtr callback, void* context)
{
    if (callback == nullptr) {
        return -1;
    }
    std::lock_guard<std::mutex> lock(OHOS::DmsHostTest::Store().mutex);
    OHOS::DmsHostTest::Store().watchers.push_back({ keyPrefix != nullptr ? keyPrefix : "", callback, context });
    return 0;
}

namespace OHOS {
namespace system {
std::string GetParameter(const std::string& key, const std::string& def)
{
    const std::string* data = DmsHostTest::FindHostTestParameter(key);
    return data != nullptr ? *data : def;
}

bool GetBoolParameter(const std::string& key, bool def)
{
    const std::string* data = DmsHostTest::FindHostTestParameter(key);
    if (data == nullptr) {
        return def;
    }
    return *data == "1" || *data == "true" || *data == "y" || *data == "yes" || *data == "on";
}

bool SetParameter(const std::string& key, const std::string& value)
{
    std::lock_guard<std::mutex> lock(DmsHostTest::Store().mutex);
    auto& values = DmsHostTest::Store().values;
    auto it = std::find_if(values.begin(), values.end(), [&key](const auto& item) { return item.first == key; });
    if (it != values.end()) {
        it->second = value;
    } else {
        values.emplace_back(key, value);
    }
    DmsHostTest::Store().setByProduct.emplace_back(key, value);
    return true;
}

std::string GetDeviceType()
{
    return GetParameter("const.build.characteristics", "default");
}
} // namespace system
} // namespace OHOS