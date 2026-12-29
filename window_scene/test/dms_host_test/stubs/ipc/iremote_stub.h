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
 * Host-side replacement for IPC "iremote_stub.h".
 * There is no IPCObjectStub on the host, so SendRequest checks the interface token and then
 * calls OnRemoteRequest directly.
 */

#ifndef DMS_HOST_TEST_STUBS_IREMOTE_STUB_H
#define DMS_HOST_TEST_STUBS_IREMOTE_STUB_H

#include "ipc_object_stub.h"
#include "iremote_broker.h"
#include "iremote_object.h"

namespace OHOS {
template <typename INTERFACE>
class IRemoteStub : public INTERFACE, public IPCObjectStub {
public:
    int SendRequest(uint32_t code, MessageParcel& data, MessageParcel& reply, MessageOption& option) override
    {
        // The token stays in the parcel: the handwritten stubs read it again in OnRemoteRequest.
        std::u16string descriptor = data.ReadInterfaceToken();
        if (!data.RewindRead(sizeof(int32_t) + descriptor.size() * sizeof(char16_t))) {
            return IPC_STUB_INVALID_DATA_ERR;
        }
        if (descriptor != INTERFACE::GetDescriptor()) {
            return IPC_STUB_INVALID_DATA_ERR;
        }
        return OnRemoteRequest(code, data, reply, option);
    }

    bool IsProxyObject() const override
    {
        return false;
    }

    sptr<IRemoteBroker> AsInterface() override
    {
        return sptr<IRemoteBroker>(static_cast<IRemoteBroker*>(static_cast<INTERFACE*>(this)));
    }

    sptr<IRemoteObject> AsObject() override
    {
        return sptr<IRemoteObject>(static_cast<IPCObjectStub*>(this));
    }
};
} // namespace OHOS

#endif // DMS_HOST_TEST_STUBS_IREMOTE_STUB_H
