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
 * Host-side replacement for ability_runtime "extension_manager_client.h".
 * Only the methods that the product code use. The extension manager is replaced by
 * AbilityRuntimeStub, see "ability_runtime_stub.h".
 */
#ifndef DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_EXTENSION_MANAGER_CLIENT_H
#define DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_EXTENSION_MANAGER_CLIENT_H

#include "errors.h"
#include "iremote_object.h"
#include "want.h"

namespace OHOS {
namespace AAFwk {
constexpr int32_t DEFAULT_INVALID_USER_ID = -1;

class ExtensionManagerClient {
public:
    ExtensionManagerClient() = default;
    virtual ~ExtensionManagerClient() = default;

    static ExtensionManagerClient& GetInstance();

    ErrCode ConnectServiceExtensionAbility(const Want& want, const sptr<IRemoteObject>& connect, int32_t userId);
    ErrCode ConnectServiceExtensionAbility(const Want& want, const sptr<IRemoteObject>& connect,
        const sptr<IRemoteObject>& callerToken, int32_t userId);
    ErrCode DisconnectAbility(const sptr<IRemoteObject>& connect);
};
} // namespace AAFwk
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_EXTENSION_MANAGER_CLIENT_H
