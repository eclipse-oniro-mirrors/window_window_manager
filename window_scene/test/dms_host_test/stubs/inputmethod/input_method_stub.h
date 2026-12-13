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
 * State behind the input method replacement "input_method_controller.h". This file does not exist
 * on the device.
 *
 * The input method service does not run on the host. Which processes are the input method comes
 * from AddImePid(), which the test calls.
 */

#ifndef DMS_HOST_TEST_STUBS_INPUTMETHOD_INPUT_METHOD_STUB_H
#define DMS_HOST_TEST_STUBS_INPUTMETHOD_INPUT_METHOD_STUB_H

#include <cstdint>
#include <set>
#include <utility>

namespace OHOS::MiscServices {
class InputMethodController;
}

namespace OHOS::DmsHostTest {

class InputMethodStub {
public:
    static InputMethodStub& Instance();

    // There is no input method process, and the service answers again.
    void Reset();

    // Test entry: the process with the pid is the input method, so IsCurrentImeByPid() reports
    // it for the pid.
    void AddImePid(int32_t pid);

    // Test entry: the process with the pid shows the keyboard in the window, so
    // IsKeyboardCallingProcess() reports it for the two.
    void AddKeyboardCallingProcess(int32_t pid, uint32_t windowId);

    // Whether the input method service is running. When it is not, InputMethodController::
    // GetInstance() returns nullptr.
    bool available = true;

private:
    InputMethodStub() = default;
    friend class OHOS::MiscServices::InputMethodController;
    std::set<int32_t> imePids_;
    std::set<std::pair<int32_t, uint32_t>> keyboardCallingProcesses_;
};

} // namespace OHOS::DmsHostTest

#endif // DMS_HOST_TEST_STUBS_INPUTMETHOD_INPUT_METHOD_STUB_H
