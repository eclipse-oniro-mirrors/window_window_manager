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

#ifndef FOUNDATION_DM_WINDOW_MIRROR_OPTION_H
#define FOUNDATION_DM_WINDOW_MIRROR_OPTION_H

#include <cstdint>
#include <vector>

#include <common/rs_common_def.h>

#include "dm_common.h"

namespace OHOS::Rosen {
/**
 * @brief Mirror content and rendering option used to start or update a window mirror.
 *        The source physical screen id and the target virtual screen ids are passed
 *        directly to MakeWindowMirror, consistent with MakeMirror.
 */
struct WindowMirrorOption {
    // Window id list (persistentId or missionId from WMS), max 64 entries.
    std::vector<uint64_t> windowIds_;
    // Window scaling mode used when rendering the recorded frames.
    WindowRecordFit renderFit_ = WindowRecordFit::ASPECT_FIT_TOP_LEFT;
};
} // namespace OHOS::Rosen
#endif // FOUNDATION_DM_WINDOW_MIRROR_OPTION_H
