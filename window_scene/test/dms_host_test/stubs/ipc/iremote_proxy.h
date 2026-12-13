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

/* Host-side replacement for IPC "iremote_proxy.h". */
#ifndef DMS_HOST_TEST_STUBS_IREMOTE_PROXY_H
#define DMS_HOST_TEST_STUBS_IREMOTE_PROXY_H

#include "iremote_broker.h"
#include "iremote_object.h"

namespace OHOS {
template <typename INTERFACE>
class IRemoteProxy : public INTERFACE, public PeerHolder, public virtual RefBase {
public:
    explicit IRemoteProxy(const sptr<IRemoteObject>& object) : PeerHolder(object) {}
    ~IRemoteProxy() override = default;

    sptr<IRemoteObject> AsObject() override
    {
        return Remote();
    }
};
} // namespace OHOS
#endif