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
 * Host-side replacement for IPC "ipc_object_stub.h".
 * The base class of every stub on the device. A request is delivered by a direct call to
 * OnRemoteRequest. The transactions that the device handles here, such as the dump transaction,
 * are not supported: they end in OnRemoteRequest, which rejects unknown codes.
 */

#ifndef DMS_HOST_TEST_STUBS_IPC_OBJECT_STUB_H
#define DMS_HOST_TEST_STUBS_IPC_OBJECT_STUB_H

#include "iremote_object.h"

namespace OHOS {
class IPCObjectStub : public IRemoteObject {
public:
    explicit IPCObjectStub(std::u16string descriptor = {}) : IRemoteObject(std::move(descriptor)) {}
    ~IPCObjectStub() override = default;

    virtual int32_t OnRemoteRequest(uint32_t code, MessageParcel& data, MessageParcel& reply, MessageOption& option)
    {
        (void)code;
        (void)data;
        (void)reply;
        (void)option;
        return IPC_STUB_UNKNOW_TRANS_ERR;
    }

    int SendRequest(uint32_t code, MessageParcel& data, MessageParcel& reply, MessageOption& option) override
    {
        return OnRemoteRequest(code, data, reply, option);
    }

    sptr<IRemoteBroker> AsInterface() override
    {
        return nullptr;
    }

    // Not virtual on the device either: IPCObjectStub is not an IRemoteBroker.
    sptr<IRemoteObject> AsObject()
    {
        return sptr<IRemoteObject>(this);
    }
};
} // namespace OHOS

#endif // DMS_HOST_TEST_STUBS_IPC_OBJECT_STUB_H
