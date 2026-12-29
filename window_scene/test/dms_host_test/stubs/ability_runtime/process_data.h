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
 * Host-side replacement for ability_runtime "process_data.h". Only the data members that the host build needs.
 */
#ifndef DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_PROCESS_DATA_H
#define DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_PROCESS_DATA_H

#include <cstdint>
#include <string>

#include "parcel.h"

namespace OHOS {
namespace AppExecFwk {
enum class AppProcessState {
    STATE_FRONT_END = 0,
};

struct ProcessData : public Parcelable {
    bool Marshalling(Parcel& parcel) const override
    {
        (void)parcel;
        return true;
    }

    std::string bundleName;
    int32_t pid = 0;
    int32_t uid = 0;
    int32_t hostPid = 0;
    int32_t gpuPid = 0;
    int32_t renderUid = -1;
    AppProcessState state = AppProcessState::STATE_FRONT_END;
};
} // namespace AppExecFwk
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_PROCESS_DATA_H
