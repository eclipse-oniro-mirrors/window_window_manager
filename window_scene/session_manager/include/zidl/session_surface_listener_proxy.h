/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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

#ifndef OHOS_SESSION_SURFACE_LISTENER_PROXY_H
#define OHOS_SESSION_SURFACE_LISTENER_PROXY_H

#include <iremote_proxy.h>
#include "session_surface_listener_interface.h"

namespace OHOS::Rosen {
class SessionSurfaceListenerProxy : public IRemoteProxy<ISessionSurfaceListener> {
public:
    explicit SessionSurfaceListenerProxy(const sptr<IRemoteObject>& impl)
        : IRemoteProxy<ISessionSurfaceListener>(impl) {}

    virtual ~SessionSurfaceListenerProxy() = default;

    void OnSessionSurfaceEvent(SessionSurfaceEvent event, const SurfaceEventPayload& payload) override;

private:
    static inline BrokerDelegator<SessionSurfaceListenerProxy> delegator_;
};
} // namespace OHOS
#endif //OHOS_SESSION_SURFACE_LISTENER_PROXY_H