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

#include <sstream>
#include "window_mirror_listener.h"
#include "screen_session_manager.h"
#include "window_manager_hilog.h"

namespace OHOS::Rosen {
void WindowMirrorListener::OnSessionSurfaceEvent(SessionSurfaceEvent event,
    const SurfaceEventPayload& payload)
{
    {
        std::ostringstream surfaceIdsLog;
        for (uint64_t id : payload.surfaceNodeIds_) {
            surfaceIdsLog << id << " ";
        }
        TLOGNFI(WmsLogTag::DMS, "WindowMirrorListener event: %{public}u, targetPersistentId: %{public}d, "
            "surfaceNodeIds:[%{public}s]", static_cast<uint32_t>(event), payload.targetPersistentId_,
            surfaceIdsLog.str().c_str());
    }
    // Only list-changing events refresh the window mirror config. The payload carries the
    // full surface id list of the target main window (parent + children), so the manager
    // rebuilds the record config in full; RS re-resolves the ids every frame.
    switch (event) {
        case SessionSurfaceEvent::SUB_CREATE:
        case SessionSurfaceEvent::SUB_DESTROY:
        case SessionSurfaceEvent::CONTROL_CREATE:
        case SessionSurfaceEvent::CONTROL_DESTROY:
            break;
        case SessionSurfaceEvent::LAYER_CHANGE:
        default:
            return;
    }
    manager_.OnWindowMirrorSurfaceChanged(payload.targetPersistentId_, payload.surfaceNodeIds_);
}
} // namespace OHOS::Rosen
