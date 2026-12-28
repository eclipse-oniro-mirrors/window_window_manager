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
 * Host-side replacement for ability_runtime "ability_connect_callback_stub.h".
 */
#ifndef DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_ABILITY_CONNECT_CALLBACK_STUB_H
#define DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_ABILITY_CONNECT_CALLBACK_STUB_H

#include <functional>

#include "ability_connect_callback_interface.h"
#include "iremote_stub.h"
#include "nocopyable.h"

namespace OHOS {
namespace AAFwk {
class AbilityConnectionStub : public IRemoteStub<IAbilityConnection> {
public:
    AbilityConnectionStub();
    virtual ~AbilityConnectionStub();

    int32_t OnRemoteRequest(uint32_t code, MessageParcel& data, MessageParcel& reply, MessageOption& option) override;

    virtual void OnRemoteStateChanged(const AppExecFwk::ElementName& element, int32_t abilityState)
    {
        (void)element;
        (void)abilityState;
    }

private:
    DISALLOW_COPY_AND_MOVE(AbilityConnectionStub);
};

// A DeathRecipient that calls a function. It has no effect on the host, because no object dies.
class AbilityConnectCallbackRecipient : public IRemoteObject::DeathRecipient {
public:
    using RemoteDiedHandler = std::function<void(const wptr<IRemoteObject>&)>;

    explicit AbilityConnectCallbackRecipient(RemoteDiedHandler handler) : handler_(std::move(handler)) {}
    virtual ~AbilityConnectCallbackRecipient() = default;

    void OnRemoteDied(const wptr<IRemoteObject>& remote) override
    {
        if (handler_ != nullptr) {
            handler_(remote);
        }
    }

private:
    RemoteDiedHandler handler_;
};
} // namespace AAFwk
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_ABILITY_CONNECT_CALLBACK_STUB_H
