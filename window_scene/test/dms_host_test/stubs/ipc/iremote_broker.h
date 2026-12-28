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
 * Host-side replacement for IPC "iremote_broker.h".
 * iface_cast resolves the interface through the object itself instead of the binder registry.
 */
#ifndef DMS_HOST_TEST_STUBS_IREMOTE_BROKER_H
#define DMS_HOST_TEST_STUBS_IREMOTE_BROKER_H

#include <atomic>
#include <mutex>
#include <string>

#include "iremote_object.h"
#include "refbase.h"

namespace OHOS {
class IRemoteBroker : public virtual RefBase {
public:
    IRemoteBroker() = default;
    ~IRemoteBroker() override = default;

    virtual sptr<IRemoteObject> AsObject() = 0;
};

// On the device these classes register the interface descriptor so that a proxy can be created
// for an object that arrives from another process. The host has no such registry.
class BrokerDelegatorBase {
public:
    BrokerDelegatorBase() = default;
    virtual ~BrokerDelegatorBase() = default;

    std::atomic<bool> isSoUnloaded { false };
    std::u16string descriptor_;
};

template <typename T>
class BrokerDelegator : public BrokerDelegatorBase {
public:
    BrokerDelegator() : BrokerDelegatorBase()
    {
        descriptor_ = T::GetDescriptor();
    }

    ~BrokerDelegator() override = default;

private:
    BrokerDelegator(const BrokerDelegator&) = delete;
    BrokerDelegator& operator=(const BrokerDelegator&) = delete;
};

#define DECLARE_INTERFACE_DESCRIPTOR(DESCRIPTOR)                         \
    static constexpr const char16_t *metaDescriptor_ = DESCRIPTOR;       \
    static inline const std::u16string GetDescriptor()                   \
    {                                                                     \
        return metaDescriptor_;                                           \
    }

template <typename T>
inline sptr<T> iface_cast(const sptr<IRemoteObject>& object)
{
    if (object == nullptr) {
        return nullptr;
    }
    sptr<IRemoteBroker> broker = object->AsInterface();
    if (broker == nullptr) {
        return nullptr;
    }
    return sptr<T>(static_cast<T*>(broker.GetRefPtr()));
}
} // namespace OHOS
#endif