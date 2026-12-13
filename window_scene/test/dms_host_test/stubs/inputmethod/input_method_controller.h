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
 * Host-side replacement for "input_method_controller.h" of the input method framework.
 *
 * DMS asks whether a process is the input method, in SessionPermission::IsStartedByInputMethod().
 * The input method service does not run on the host: the processes that are the input method are
 * the ones that the test names, see InputMethodStub in "input_method_stub.h".
 */

#ifndef DMS_HOST_TEST_STUBS_INPUTMETHOD_INPUT_METHOD_CONTROLLER_H
#define DMS_HOST_TEST_STUBS_INPUTMETHOD_INPUT_METHOD_CONTROLLER_H

#include <cstdint>

#include "refbase.h"

namespace OHOS::MiscServices {
class InputMethodController : public OHOS::RefBase {
public:
    // Returns nullptr when the test made the service unavailable, see InputMethodStub.
    static sptr<InputMethodController> GetInstance();

    // Whether the process with the pid is the input method. The user has no meaning on the host.
    bool IsCurrentImeByPid(int32_t pid, int32_t userId = -1);

    // Whether the process with the pid shows the keyboard in the window.
    bool IsKeyboardCallingProcess(int32_t pid, uint32_t windowId);
};
} // namespace OHOS::MiscServices

#endif // DMS_HOST_TEST_STUBS_INPUTMETHOD_INPUT_METHOD_CONTROLLER_H
