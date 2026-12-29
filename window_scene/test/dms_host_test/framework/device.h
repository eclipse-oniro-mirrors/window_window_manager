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
 * The devices that the tests run DMS on.
 *
 * DMS behaves differently on a fold device, a tablet and so on. The product code reads what kind
 * of device it runs on from boot parameters, and it reads most of them once per process, while its
 * static objects are created. A test therefore cannot change the kind of device: the process must
 * start as the device.
 *
 * The test program does that by itself, see test_main.cpp. It runs the tests of another device in
 * a process that it starts with the boot parameters of the device. A test belongs to a device when
 * the name of its test suite contains the part of the name of the device, for example
 * "FoldDisplayModeOnFoldDeviceTest" for the fold device. The fixture base of the device verifies
 * that a test of such a test suite runs on the device, see RequireDevice().
 *
 * A device that tests need next gets an entry in Devices() and a fixture base. Nothing else
 * changes: the test program finds the tests of the device by the name of their test suites.
 */

#ifndef DMS_HOST_TEST_FRAMEWORK_DEVICE_H
#define DMS_HOST_TEST_FRAMEWORK_DEVICE_H

#include <string>
#include <vector>

namespace OHOS::DmsHostTest {

struct DeviceProfile {
    // The name of the device, for example "fold".
    const char* name;
    // What the name of every test suite of the device contains, for example "OnFoldDevice".
    const char* suiteNamePart;
    // The boot parameters of the device, in the form that the environment variable
    // DMS_HOST_TEST_PARAMETERS takes, see "init/parameters.cpp".
    const char* bootParameters;
};

// A phone that folds and has one display. DMS answers that the device folds.
extern const DeviceProfile FOLD;

// The devices other than the phone. A process that starts without boot parameters is a phone.
const std::vector<const DeviceProfile*>& Devices();

// The device of this process: the one whose boot parameters the process started with, or nullptr
// when the process is a phone. More boot parameters may follow the ones of the device.
const DeviceProfile* DeviceOfThisProcess();

// The device of the test suite with the given name, or nullptr when the test suite runs on a
// phone.
const DeviceProfile* DeviceOfSuite(const std::string& suiteName);

// The device of a test, which is named "TestSuiteName.TestName", or nullptr when the test runs on
// a phone.
const DeviceProfile* DeviceOfTest(const std::string& test);

// Verifies that this process is the given device. A test fails at the start when it does not, which
// is the case when the name of its test suite does not contain the part of the name of the device:
// the test program did not put the test in a process of the device. A fixture base of a device
// calls this before it sets DMS up.
void RequireDevice(const DeviceProfile& device);
} // namespace OHOS::DmsHostTest

#endif // DMS_HOST_TEST_FRAMEWORK_DEVICE_H
