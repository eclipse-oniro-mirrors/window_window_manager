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

#ifndef OHOS_ROSEN_SESSION_SURFACE_LISTENER_INTERFACE_H
#define OHOS_ROSEN_SESSION_SURFACE_LISTENER_INTERFACE_H

#include <iremote_broker.h>
#include <iremote_object.h>
#include "ws_common.h"

namespace OHOS::Rosen {

enum class SessionSurfaceEvent : uint32_t {
    SUB_CREATE = 0,
    SUB_DESTROY,
    LAYER_CHANGE,
    CONTROL_CREATE,
    CONTROL_DESTROY,
    EVENT_END,
};

class ISessionSurfaceListener : public IRemoteBroker {
public:
    DECLARE_INTERFACE_DESCRIPTOR(u"OHOS.ISessionSurfaceListener");

    enum class ISessionSurfaceListenerMessage : uint32_t {
        TRANS_ON_SESSION_SURFACE_EVENT = 0,
    };

    struct SurfaceEventPayload : public Parcelable {
        bool Marshalling(Parcel& parcel) const override
        {
            return parcel.WriteInt32(targetPersistentId_) &&
                parcel.WriteUInt64Vector(surfaceNodeIds_);
        }

        static SurfaceEventPayload* Unmarshalling(Parcel& parcel)
        {
            auto payload = std::make_unique<SurfaceEventPayload>();
            if (!parcel.ReadInt32(payload->targetPersistentId_) ||
                !parcel.ReadUInt64Vector(&payload->surfaceNodeIds_)) {
                return nullptr;
            }
            return payload.release();
        }

        int32_t targetPersistentId_ = 0;
        std::vector<uint64_t> surfaceNodeIds_;
    };

    virtual void OnSessionSurfaceEvent(SessionSurfaceEvent event, const SurfaceEventPayload& payload) {};
};
} // namespace OHOS
#endif // OHOS_ROSEN_SESSION_SURFACE_LISTENER_INTERFACE_H