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

// Host-side implementation of the input manager and the interaction manager replacements.

#include "input_manager.h"
#include "interaction_manager.h"

#include <algorithm>

#include "input_stub.h"

namespace OHOS::DmsHostTest {
InputStub& InputStub::Instance()
{
    // The product code may use the stub while its static objects are destroyed, after main() has
    // returned. The stub must still exist then.
    static InputStub* instance = new InputStub();
    return *instance;
}

void InputStub::Reset()
{
    calls.clear();
}

size_t InputStub::CountCalls(const std::string& name) const
{
    return static_cast<size_t>(std::count_if(calls.begin(), calls.end(), [&name](const std::string& call) {
        return call.compare(0, name.size(), name) == 0 && call.size() > name.size() && call[name.size()] == ':';
    }));
}
} // namespace OHOS::DmsHostTest

namespace OHOS {
namespace MMI {
InputManager* InputManager::GetInstance()
{
    // Never destroyed: the product code may call this while its static objects are destroyed,
    // after main() has returned.
    static InputManager* manager = new InputManager();
    return manager;
}

void InputManager::SetMultiWindowScreenId(uint64_t screenId, uint64_t displayNodeScreenId)
{
    DmsHostTest::InputStub::Instance().calls.push_back("SetMultiWindowScreenId:" + std::to_string(screenId) +
        ":" + std::to_string(displayNodeScreenId));
}
} // namespace MMI

namespace Msdp {
namespace DeviceStatus {
std::shared_ptr<InteractionManager> InteractionManager::GetInstance()
{
    // Never destroyed: the product code may call this while its static objects are destroyed,
    // after main() has returned. The manager is kept for the whole run, and the deleter of the
    // shared pointers does nothing, so that the copies of the answer do not destroy it either.
    static InteractionManager* manager = new InteractionManager();
    return std::shared_ptr<InteractionManager>(manager, [](InteractionManager*) {});
}

int32_t InteractionManager::SetDragWindowScreenId(uint64_t displayId, uint64_t screenId)
{
    DmsHostTest::InputStub::Instance().calls.push_back("SetDragWindowScreenId:" + std::to_string(displayId) +
        ":" + std::to_string(screenId));
    return 0;
}
} // namespace DeviceStatus
} // namespace Msdp
} // namespace OHOS
