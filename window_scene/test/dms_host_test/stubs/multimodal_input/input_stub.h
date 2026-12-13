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
 * State behind the replacements "input_manager.h" and "interaction_manager.h".
 * This file does not exist on the device.
 *
 * - Every call that the product code makes is recorded in "calls".
 * - The input manager reports nothing back to the product code, so there is nothing else to
 *   configure.
 */

#ifndef DMS_HOST_TEST_STUBS_INPUT_STUB_H
#define DMS_HOST_TEST_STUBS_INPUT_STUB_H

#include <string>
#include <vector>

namespace OHOS::DmsHostTest {

class InputStub {
public:
    static InputStub& Instance();

    // Clears the calls.
    void Reset();

    // The calls that the product code has made, in order: "SetMultiWindowScreenId:<screenId>:<id>"
    // and "SetDragWindowScreenId:<displayId>:<screenId>".
    std::vector<std::string> calls;

    // How many recorded calls have the given name, which is the text before the first colon.
    size_t CountCalls(const std::string& name) const;
};

} // namespace OHOS::DmsHostTest

#endif // DMS_HOST_TEST_STUBS_INPUT_STUB_H
