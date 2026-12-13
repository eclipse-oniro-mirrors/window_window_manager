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
 * Host-side replacement for ability_runtime "ability_connect_callback.h".
 */
#ifndef DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_ABILITY_CONNECT_CALLBACK_H
#define DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_ABILITY_CONNECT_CALLBACK_H

#include "ability_connect_callback_interface.h"

namespace OHOS {
namespace AbilityRuntime {
class AbilityConnectCallback : public RefBase {
public:
    AbilityConnectCallback() = default;
    virtual ~AbilityConnectCallback() = default;

    virtual void OnAbilityConnectDone(const AppExecFwk::ElementName& element, const sptr<IRemoteObject>& remoteObject,
        int resultCode) = 0;
    virtual void OnAbilityDisconnectDone(const AppExecFwk::ElementName& element, int resultCode) = 0;
};
} // namespace AbilityRuntime
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_ABILITY_CONNECT_CALLBACK_H
