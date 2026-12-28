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

// Host-side implementation of the input method replacement.

#include "input_method_controller.h"
#include "input_method_stub.h"

namespace OHOS::MiscServices {
sptr<InputMethodController> InputMethodController::GetInstance()
{
    // The product code may ask while its static objects are destroyed, after main() has
    // returned. The instance must still exist then.
    static sptr<InputMethodController> instance = new InputMethodController();
    return OHOS::DmsHostTest::InputMethodStub::Instance().available ? instance : nullptr;
}

bool InputMethodController::IsCurrentImeByPid(int32_t pid, int32_t userId)
{
    (void)userId;
    const auto& pids = OHOS::DmsHostTest::InputMethodStub::Instance().imePids_;
    return pids.find(pid) != pids.end();
}

bool InputMethodController::IsKeyboardCallingProcess(int32_t pid, uint32_t windowId)
{
    const auto& processes = OHOS::DmsHostTest::InputMethodStub::Instance().keyboardCallingProcesses_;
    return processes.find(std::make_pair(pid, windowId)) != processes.end();
}
} // namespace OHOS::MiscServices

namespace OHOS::DmsHostTest {
InputMethodStub& InputMethodStub::Instance()
{
    static InputMethodStub* instance = new InputMethodStub();
    return *instance;
}

void InputMethodStub::Reset()
{
    available = true;
    imePids_.clear();
    keyboardCallingProcesses_.clear();
}

void InputMethodStub::AddImePid(int32_t pid)
{
    imePids_.insert(pid);
}

void InputMethodStub::AddKeyboardCallingProcess(int32_t pid, uint32_t windowId)
{
    keyboardCallingProcesses_.insert(std::make_pair(pid, windowId));
}
} // namespace OHOS::DmsHostTest
