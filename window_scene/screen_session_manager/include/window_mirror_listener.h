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

#ifndef OHOS_ROSEN_WINDOW_MIRROR_LISTENER_H
#define OHOS_ROSEN_WINDOW_MIRROR_LISTENER_H

#include "session_manager/include/zidl/session_surface_listener_stub.h"

namespace OHOS::Rosen {
class ScreenSessionManager;

/**
 * @brief DMS-side consumer of WMS window-surface events for window-level mirror.
 *
 * Registered per mirrored main-window persistentId against WMS when
 * MakeWindowMirror starts. On SUB_CREATE/SUB_DESTROY/CONTROL_CREATE/CONTROL_DESTROY the
 * payload carries the full surface node id list of that main window (parent + children),
 * so the handler rebuilds the record config in full and re-delivers it to RS.
 */
class WindowMirrorListener : public SessionSurfaceListenerStub {
public:
    explicit WindowMirrorListener(ScreenSessionManager& manager) : manager_(manager) {}
    ~WindowMirrorListener() override = default;

    void OnSessionSurfaceEvent(SessionSurfaceEvent event, const SurfaceEventPayload& payload) override;

private:
    ScreenSessionManager& manager_;
};
} // namespace OHOS::Rosen
#endif // OHOS_ROSEN_WINDOW_MIRROR_LISTENER_H