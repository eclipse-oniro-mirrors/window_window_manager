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

#include "device.h"

#include <cstdlib>

#include <gtest/gtest.h>

namespace OHOS::DmsHostTest {
namespace {
// A process is a device when its boot parameters start with the boot parameters of the device.
// A boot parameter that a test adds for a debugging run may follow.
bool StartedWith(const char* bootParameters)
{
    const char* variable = std::getenv("DMS_HOST_TEST_PARAMETERS");
    return variable != nullptr && bootParameters != nullptr &&
           std::string(variable).rfind(bootParameters, 0) == 0;
}

bool Contains(const std::string& text, const char* part)
{
    return part != nullptr && text.find(part) != std::string::npos;
}
} // namespace

// A phone that folds and has one display. The type of the fold device has four numbers; the crease
// region is the rectangle of the crease while the device is open and upright.
const DeviceProfile FOLD{
    "fold",
    "OnFoldDevice",
    "const.window.foldscreen.type=1,1,3,0;const.display.foldscreen.crease_region=0,1064,2496,171",
};

const std::vector<const DeviceProfile*>& Devices()
{
    static const std::vector<const DeviceProfile*> devices{ &FOLD };
    return devices;
}

const DeviceProfile* DeviceOfThisProcess()
{
    for (const DeviceProfile* device : Devices()) {
        if (StartedWith(device->bootParameters)) {
            return device;
        }
    }
    return nullptr;
}

const DeviceProfile* DeviceOfSuite(const std::string& suiteName)
{
    for (const DeviceProfile* device : Devices()) {
        if (Contains(suiteName, device->suiteNamePart)) {
            return device;
        }
    }
    return nullptr;
}

const DeviceProfile* DeviceOfTest(const std::string& test)
{
    return DeviceOfSuite(test.substr(0, test.find('.')));
}

void RequireDevice(const DeviceProfile& device)
{
    if (DeviceOfThisProcess() != &device) {
        FAIL() << "This test does not run in a process that started as the device \"" << device.name
               << "\". The name of its test suite must contain \"" << device.suiteNamePart
               << "\": with such a name, the test program starts the process of the device for the test.";
    }
}
} // namespace OHOS::DmsHostTest
