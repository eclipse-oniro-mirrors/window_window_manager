/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for msdp device_status "interaction_manager.h". Only the methods that the
 * product code uses. The interaction manager is replaced by InputStub, see "input_stub.h".
 */
#ifndef DMS_HOST_TEST_STUBS_MULTIMODAL_INPUT_INTERACTION_MANAGER_H
#define DMS_HOST_TEST_STUBS_MULTIMODAL_INPUT_INTERACTION_MANAGER_H

#include <cstdint>
#include <memory>

namespace OHOS {
namespace Msdp {
namespace DeviceStatus {
class InteractionManager {
public:
    static std::shared_ptr<InteractionManager> GetInstance();

    int32_t SetDragWindowScreenId(uint64_t displayId, uint64_t screenId);
};
} // namespace DeviceStatus
} // namespace Msdp
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_MULTIMODAL_INPUT_INTERACTION_MANAGER_H
