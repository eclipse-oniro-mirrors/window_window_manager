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
 * Host-side replacement for ability_runtime "ability_state_data.h". The data members of the device are kept.
 */
#ifndef DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_ABILITY_STATE_DATA_H
#define DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_ABILITY_STATE_DATA_H

#include <cstdint>
#include <string>

#include "iremote_object.h"
#include "parcel.h"

namespace OHOS {
namespace AppExecFwk {
struct AbilityStateData : public Parcelable {
    bool Marshalling(Parcel& parcel) const override
    {
        (void)parcel;
        return true;
    }

    bool isFocused = false;
    bool isAtomicService = false;
    int32_t uid = 0;
    int32_t callerUid = -1;
    int32_t callerPid = 0;
    int32_t abilityRecordId = 0;
    int32_t appCloneIndex = -1;
    int32_t extensionAbilityType = -1;
    int32_t processType = 0;
    int32_t abilityType = 0;
    int32_t abilityState = 0;
    pid_t pid = 0;
    sptr<IRemoteObject> token;
    std::string moduleName;
    std::string bundleName;
    std::string abilityName;
    std::string callerBundleName;
    std::string callerAbilityName;
    bool isInnerNotify = false;
    int32_t preloadMode = -1;
    int32_t lastUIAbilityCallerUid = -1;
    std::string lastUIAbilityCallerName;
};
} // namespace AppExecFwk
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_ABILITY_STATE_DATA_H
