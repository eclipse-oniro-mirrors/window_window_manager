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
 * Host-side replacement for IPC "iremote_object.h".
 * There is no binder driver on the host. A parcel written with WriteRemoteObject carries the
 * object itself, so a proxy and its stub live in the same process and a request is delivered
 * by a direct call.
 */

#ifndef DMS_HOST_TEST_STUBS_IREMOTE_OBJECT_H
#define DMS_HOST_TEST_STUBS_IREMOTE_OBJECT_H

#include <string>
#include <vector>

#include "ipc_types.h"
#include "message_option.h"
#include "message_parcel.h"
#include "parcel.h"
#include "refbase.h"

namespace OHOS {

class IRemoteBroker;

class PeerHolder {
public:
    explicit PeerHolder(const sptr<IRemoteObject>& object) : remote_(object) {}
    ~PeerHolder() = default;

    const sptr<IRemoteObject>& Remote() const
    {
        return remote_;
    }

    bool IsProxyObject() const
    {
        return isProxy_;
    }

private:
    explicit PeerHolder(const PeerHolder& other) = default;
    PeerHolder& operator=(const PeerHolder&) = default;
    sptr<IRemoteObject> remote_;
    bool isProxy_ = true;
};

class IRemoteObject : public virtual Parcelable, public virtual RefBase {
public:
    class DeathRecipient : public virtual RefBase {
    public:
        enum {
            ADD_DEATH_RECIPIENT = 0,
            REMOVE_DEATH_RECIPIENT,
            NOTICE_DEATH_RECIPIENT,
            TEST_SERVICE_DEATH_RECIPIENT,
        };

        virtual ~DeathRecipient() override = default;
        virtual void OnRemoteDied(const wptr<IRemoteObject>& object) = 0;
    };

    enum {
        IF_PROT_DEFAULT = 0,
        IF_PROT_BINDER = IF_PROT_DEFAULT,
        IF_PROT_DATABUS,
        IF_PROT_ERROR,
        IF_PROT_COUNT,
    };

    enum {
        FIRST_CALL_TRANSACTION = 0x00000001,
        LAST_CALL_TRANSACTION = 0x00FFFFFF,
    };

    explicit IRemoteObject(std::u16string descriptor = {}) : descriptor_(std::move(descriptor))
    {
        asRemote_ = true;
    }

    ~IRemoteObject() override = default;

    virtual int32_t GetObjectRefCount()
    {
        return GetSptrRefCount();
    }

    // Returns a non-zero error code. IRemoteStub delivers the request to OnRemoteRequest.
    virtual int SendRequest(uint32_t code, MessageParcel& data, MessageParcel& reply, MessageOption& option)
    {
        (void)code;
        (void)data;
        (void)reply;
        (void)option;
        return IPC_PROXY_INVALID_DATA_ERR;
    }

    virtual bool IsProxyObject() const
    {
        return false;
    }

    virtual bool IsObjectDead() const
    {
        return false;
    }

    virtual std::u16string GetInterfaceDescriptor()
    {
        return descriptor_;
    }

    virtual bool CheckObjectLegality() const
    {
        return true;
    }

    virtual bool AddDeathRecipient(const sptr<DeathRecipient>& recipient)
    {
        if (recipient == nullptr) {
            return false;
        }
        recipients_.push_back(recipient);
        return true;
    }

    virtual bool RemoveDeathRecipient(const sptr<DeathRecipient>& recipient)
    {
        for (auto it = recipients_.begin(); it != recipients_.end(); ++it) {
            if (it->GetRefPtr() == recipient.GetRefPtr()) {
                recipients_.erase(it);
                return true;
            }
        }
        return false;
    }

    bool Marshalling(Parcel& parcel) const override
    {
        return parcel.WriteRemoteObject(sptr<IRemoteObject>(const_cast<IRemoteObject*>(this)));
    }

    static sptr<IRemoteObject> Unmarshalling(Parcel& parcel)
    {
        return parcel.ReadRemoteObject();
    }

    static bool Marshalling(Parcel& parcel, const sptr<IRemoteObject>& object)
    {
        return parcel.WriteRemoteObject(object);
    }

    virtual sptr<IRemoteBroker> AsInterface();

    virtual int Dump(int fd, const std::vector<std::u16string>& args)
    {
        (void)fd;
        (void)args;
        return 0;
    }

    std::u16string GetObjectDescriptor() const
    {
        return descriptor_;
    }

    // Called by the test framework only, to simulate the death of the process owning the object.
    // Every death recipient is told, as on a device. Then the object lets go of the recipients: a
    // recipient may hold the object, for example through what a lambda of the product code
    // captured, and the two would keep each other alive.
    void NotifyRemoteDied()
    {
        wptr<IRemoteObject> weak(this);
        const std::vector<sptr<DeathRecipient>> recipients = std::move(recipients_);
        for (const auto& recipient : recipients) {
            if (recipient != nullptr) {
                recipient->OnRemoteDied(weak);
            }
        }
    }

protected:
    std::u16string descriptor_;

private:
    std::vector<sptr<DeathRecipient>> recipients_;
};

} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_IREMOTE_OBJECT_H
