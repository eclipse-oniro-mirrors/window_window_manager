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

// The main of the host test executable.
//
// The tests of a device other than a phone, such as a fold device, run in a process of their own:
// the product code reads the kind of the device from boot parameters once per process, see
// "device.h". When the selected tests include such tests, this process starts a process of the
// device for each of them, with the same options and the boot parameters of the device, and runs
// the other selected tests itself. The options of GoogleTest that the command line has go to the
// processes of the device too, except for the filter, which is the name of the test.

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cstdlib>
#include <cctype>
#include <deque>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "device.h"

namespace {
using OHOS::DmsHostTest::DeviceOfSuite;
using OHOS::DmsHostTest::DeviceOfTest;
using OHOS::DmsHostTest::DeviceOfThisProcess;
using OHOS::DmsHostTest::DeviceProfile;

constexpr const char* BOOT_PARAMETERS_VARIABLE = "DMS_HOST_TEST_PARAMETERS";
constexpr const char* FILTER_OPTION = "--gtest_filter=";
// The answer of a process of the test program that selected no test, see NothingSelected().
constexpr int NOTHING_SELECTED = 2;
// The answer of a child process that could not start the test program again: the value that the
// shell uses for a command that it cannot find.
constexpr int EXIT_CANNOT_START = 127;
// The end of the line that states the total time of a suite, such as "(6 ms total)".
constexpr std::string_view TOTAL_SUFFIX = " ms total)";
// The answer of the test program when it cannot run the tests for another reason: an unknown
// option, or a process of a device that cannot start. It has the value of NOTHING_SELECTED, so
// that a caller sees one value for "no test ran".
constexpr int EXIT_NO_TEST_RAN = NOTHING_SELECTED;

// The name of the program and the options of the command line. InitGoogleMock() removes the
// options that it knows from argv, and the processes that this process starts need them.
std::string g_programName;
std::vector<std::string> options;

// Whether the option of the command line selects the tests.
bool IsFilter(const std::string& option)
{
    return option.rfind(FILTER_OPTION, 0) == 0;
}

// The filter of the command line, as it was given, or "*" when the command line has none.
std::string SelectedFilter()
{
    for (const std::string& option : options) {
        if (IsFilter(option)) {
            return option.substr(std::string(FILTER_OPTION).size());
        }
    }
    return "*";
}

// The command line for a process that this process starts: the program, the options of the command
// line without the filter, the given filter, and what comes after it.
std::vector<char*> CommandLineOf(const std::string& filter, const std::string& afterFilter = "")
{
    // A deque keeps the strings that it holds where they are, so that the command line can point
    // into them while the process reads it.
    static std::deque<std::string> made;
    made.push_back(std::string(FILTER_OPTION) + filter);
    std::vector<char*> args;
    args.push_back(const_cast<char*>(g_programName.c_str()));
    for (const std::string& option : options) {
        if (!IsFilter(option)) {
            args.push_back(const_cast<char*>(option.c_str()));
        }
    }
    args.push_back(made.back().data());
    if (!afterFilter.empty()) {
        made.push_back(afterFilter);
        args.push_back(made.back().data());
    }
    args.push_back(nullptr);
    return args;
}

// Starts a process of the test program with the given command line and boot parameters, and answers
// what it answers. The output of the process goes to this process line by line. Everything else
// that the process writes, such as a warning of GoogleTest, goes to the output of this process.
int RunProcess(const std::vector<char*>& args, const char* bootParameters,
    const std::function<void(const std::string&)>& onLine)
{
    // The output goes through a pipe to this process.
    int fds[2];
    if (pipe(fds) != 0) {
        std::cerr << "dms_host_test: cannot create a pipe." << std::endl;
        return EXIT_NO_TEST_RAN;
    }
    std::cout.flush();
    const pid_t pid = fork();
    if (pid == 0) {
        close(fds[0]);
        dup2(fds[1], STDOUT_FILENO);
        close(fds[1]);
        setenv(BOOT_PARAMETERS_VARIABLE, bootParameters != nullptr ? bootParameters : "", 1);
        execv("/proc/self/exe", args.data());
        _exit(EXIT_CANNOT_START);
    }
    close(fds[1]);
    std::string rest;
    char buffer[4096];
    ssize_t count;
    while ((count = read(fds[0], buffer, sizeof(buffer))) > 0) {
        rest.append(buffer, static_cast<size_t>(count));
        size_t start = 0;
        size_t end = rest.find('\n');
        while (end != std::string::npos) {
            onLine(rest.substr(start, end - start));
            start = end + 1;
            end = rest.find('\n', start);
        }
        rest.erase(0, start);
    }
    close(fds[0]);
    if (!rest.empty()) {
        onLine(rest);
    }
    int status = 0;
    waitpid(pid, &status, 0);
    return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
}

// Whether the line ends with the text.
bool EndsWith(const std::string& line, const std::string& end)
{
    return line.size() >= end.size() && line.compare(line.size() - end.size(), end.size(), end) == 0;
}

// Whether the line is what GoogleTest prints around a test: the lines that count the tests of a
// process, and the lines that open and close a test suite and the run. The output of this process
// has such lines for the whole run. The lines that name a test and the time it took are not among
// them.
bool IsAroundTests(const std::string& line)
{
    static const std::string counted[] = { "[==========]", "[  PASSED  ]", "[  SKIPPED ]", "[  FAILED  ]" };
    for (const std::string& prefix : counted) {
        if (line.rfind(prefix, 0) == 0) {
            if (!testing::GTEST_FLAG(print_time)) {
                // Without the time, a line that names a test that failed reads like the lines that
                // list the failed tests at the end of the run. The list is printed twice then.
                return prefix != "[  FAILED  ]";
            }
            return !EndsWith(line, " ms)");
        }
    }
    if (line.rfind("[----------]", 0) != 0) {
        return false;
    }
    const size_t rest = line.find_first_not_of(' ', std::string("[----------]").size());
    return rest != std::string::npos &&
           (line.rfind("Global test environment", rest) == rest ||
            std::isdigit(static_cast<unsigned char>(line[rest])) ||
            (line.size() >= TOTAL_SUFFIX.size() &&
             line.compare(line.size() - TOTAL_SUFFIX.size(), TOTAL_SUFFIX.size(), TOTAL_SUFFIX) == 0));
}

// The tests that GoogleTest selects with the filter of the command line, as
// "TestSuiteName.TestName". A process of the test program lists them. The answer is empty when that
// process did not list them, because it selected no test or because it could not list them; it said
// which on the error output.
std::optional<std::vector<std::string>> ListSelectedTests()
{
    std::string output;
    const int result = RunProcess(CommandLineOf(SelectedFilter(), "--gtest_list_tests"), nullptr,
        [&output](const std::string& line) { output += line + '\n'; });
    if (result != 0) {
        if (result != NOTHING_SELECTED) {
            std::cerr << "dms_host_test: cannot list the tests." << std::endl;
        }
        return std::nullopt;
    }

    // The list names a test suite on a line of its own, and its tests on the lines after it:
    //   TestSuiteName.
    //     TestName
    std::vector<std::string> tests;
    std::string suite;
    size_t start = 0;
    while (start < output.size()) {
        const size_t end = output.find('\n', start);
        const std::string line = output.substr(start, end == std::string::npos ? end : end - start);
        start = end == std::string::npos ? output.size() : end + 1;
        if (line.empty() || line[0] == '#') {
            continue;
        }
        if (line[0] != ' ' && line[0] != '\t') {
            if (line.back() == '.') {
                suite = line;
            }
        } else if (!suite.empty()) {
            const size_t nameStart = line.find_first_not_of(" \t");
            const size_t nameEnd = line.find_first_of(" \t", nameStart);
            tests.push_back(suite +
                line.substr(nameStart, nameEnd == std::string::npos ? end - start : nameEnd - nameStart));
        }
    }
    return tests;
}

// The selected tests, by the process that runs them: this one, or a process of a device.
struct Partition {
    std::vector<std::string> here;
    std::map<const DeviceProfile*, std::vector<std::string>> onDevice;
};

Partition PartitionOf(const std::vector<std::string>& tests)
{
    Partition partition;
    for (const std::string& test : tests) {
        const DeviceProfile* device = DeviceOfTest(test);
        if (device == nullptr) {
            partition.here.push_back(test);
        } else {
            partition.onDevice[device].push_back(test);
        }
    }
    return partition;
}

std::string Join(const std::vector<std::string>& tests)
{
    std::string joined;
    for (const std::string& test : tests) {
        joined += joined.empty() ? "" : ":";
        joined += test;
    }
    return joined;
}

// The filter that selects what the command line selects without the tests of the devices.
// GoogleTest prints the filter at the start of a run, so the tests of a device are not listed one
// by one: the part that the names of their test suites share names them all.
std::string FilterWithoutDevices(const std::map<const DeviceProfile*, std::vector<std::string>>& onDevice)
{
    // A filter names what to run and, after ":-", what to leave out.
    std::string filter = SelectedFilter();
    std::string leftOut;
    const size_t dash = filter.find('-');
    if (dash != std::string::npos) {
        leftOut = filter.substr(dash + 1) + ":";
        filter = filter.substr(0, dash);
        filter.erase(filter.find_last_not_of(':') + 1);
    }
    for (const auto& entry : onDevice) {
        leftOut += std::string("*") + entry.first->suiteNamePart + "*.*:";
    }
    if (!leftOut.empty()) {
        leftOut.pop_back();
        filter += ":-" + leftOut;
    }
    return filter;
}

// Whether a test suite of the program runs on a device other than a phone.
bool HasTestSuitesOfOtherDevices()
{
    const testing::UnitTest* unitTest = testing::UnitTest::GetInstance();
    for (int i = 0; i < unitTest->total_test_suite_count(); ++i) {
        if (DeviceOfSuite(unitTest->GetTestSuite(i)->name()) != nullptr) {
            return true;
        }
    }
    return false;
}

// Runs the tests of a device, each in a process of the device, and answers how many of them
// failed. The product code keeps state that lives as long as the process, such as the state of the
// sensors of a device that folds, so every test gets a process of its own.
size_t RunOnDevice(const DeviceProfile& device, const std::vector<std::string>& tests)
{
    std::cout << "[----------] " << tests.size() << " test" << (tests.size() == 1 ? "" : "s") << " of the device \""
              << device.name << "\" run" << (tests.size() == 1 ? "s" : "") << " in a process of the device."
              << std::endl;
    size_t failed = 0;
    for (const std::string& test : tests) {
        if (RunProcess(CommandLineOf(test), device.bootParameters, [](const std::string& line) {
                // GoogleTest names the filter of the command line at the start of the output. The
                // run of this process says which tests are of the device, once.
                if (!IsAroundTests(line) && !line.empty() && line.rfind("Note: Google Test filter = ", 0) != 0) {
                    std::cout << line << '\n';
                }
            }) != 0) {
            ++failed;
        }
    }
    const char* plural = tests.size() == 1 ? "" : "s";
    if (failed == 0) {
        std::cout << "[  PASSED  ] " << tests.size() << " test" << plural << " of the device \"" << device.name
                  << "\"." << std::endl;
    } else {
        std::cout << "[  FAILED  ] " << failed << " of " << tests.size() << " test" << plural << " of the device \""
                  << device.name << "\"." << std::endl;
    }
    return failed;
}

// The answer for a run in which no test was selected. A filter that selects no test is usually a
// typo in its pattern: it must not look like a pass.
int NothingSelected()
{
    std::cerr << "dms_host_test: no test is selected." << std::endl;
    return NOTHING_SELECTED;
}
} // namespace

int main(int argc, char** argv)
{
    g_programName = argv[0];
    for (int i = 1; i < argc; ++i) {
        options.push_back(argv[i]);
    }
    // The command line takes the options of GoogleTest, for example --gtest_filter=<pattern> and
    // --gtest_repeat=<n>. Everything else is an unknown option.
    for (const std::string& argument : options) {
        if (argument.rfind("--gtest_", 0) != 0 && argument.rfind("--gtest-", 0) != 0) {
            std::cerr << "dms_host_test: unknown option \"" << argument
                      << "\". The options are the ones of GoogleTest, for example --gtest_filter=<pattern>."
                      << std::endl;
            return EXIT_NO_TEST_RAN;
        }
    }

    testing::InitGoogleMock(&argc, argv);

    // DMS reports to its listeners many events that a test does not state. With the verbosity
    // "error", a report that matches no expectation is not printed, and a report that fails an
    // expectation always is. The environment variable DMS_GV selects another
    // verbosity for a debugging run: "info" prints every report, which shows what DMS reports to
    // its listeners. The option of gmock itself cannot be used for it, see above.
    const char* verbosity = std::getenv("DMS_GV");
    if (verbosity != nullptr) {
        testing::FLAGS_gmock_verbose = verbosity;
    } else if (testing::FLAGS_gmock_verbose == "warning") {
        // "warning" is the value that gmock starts with, which means that nobody chose one.
        testing::FLAGS_gmock_verbose = "error";
    }

    // A process of a device runs the test that it got. So does this process when the command
    // line asks for the list of the tests, and when no test suite needs another device.
    if (testing::FLAGS_gtest_list_tests || DeviceOfThisProcess() != nullptr || !HasTestSuitesOfOtherDevices()) {
        const int result = RUN_ALL_TESTS();
        // GoogleTest selects the tests when the run starts, so their number is read after it.
        return result == 0 && testing::UnitTest::GetInstance()->test_to_run_count() == 0 ? NothingSelected() : result;
    }

    const std::optional<std::vector<std::string>> selected = ListSelectedTests();
    if (!selected) {
        // The process that listed the tests said why on the error output: no test is selected, or
        // it could not list them. Nothing runs then: without the list, the tests of a device would
        // run in this process.
        return NOTHING_SELECTED;
    }
    const Partition partition = PartitionOf(*selected);
    if (partition.onDevice.empty()) {
        const int result = RUN_ALL_TESTS();
        return result == 0 && selected->empty() ? NothingSelected() : result;
    }
    size_t failed = 0;
    for (const auto& entry : partition.onDevice) {
        failed += RunOnDevice(*entry.first, entry.second);
    }
    if (!partition.here.empty()) {
        testing::GTEST_FLAG(filter) = FilterWithoutDevices(partition.onDevice);
        if (RUN_ALL_TESTS() != 0) {
            ++failed;
        }
    }
    return failed == 0 ? 0 : 1;
}
