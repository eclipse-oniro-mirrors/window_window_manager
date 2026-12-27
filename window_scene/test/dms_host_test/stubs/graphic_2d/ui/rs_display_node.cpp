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
 * The part of the "ui/rs_display_node.h" replacement that records a call for a test. The header
 * cannot include "graphic_2d/rs_stub.h", which includes this header.
 */

#include "ui/rs_display_node.h"

#include "graphic_2d/rs_stub.h"

namespace OHOS::Rosen {
void RSDisplayNode::SetWindowRecordConfig(const RSWindowRecordConfig& config)
{
    // The screen is the one of the display, by the id of RenderService. arg0 is the way the
    // recorded windows fit into the display. The ids are the surfaces of the main windows, and
    // after them the ids of these windows.
    DmsHostTest::RsStub::Instance().Record("SetWindowRecordConfig", displayNodeConfig_.screenId,
        static_cast<int64_t>(config.renderFit)).ids = config.surfaceNodeIds;
    // The ids are the surfaces of the other windows of the recorded windows, which stay inside
    // the area of their main window.
    DmsHostTest::RsStub::Instance().Record("SetWindowRecordConfigInnerWindows",
        displayNodeConfig_.screenId).ids = config.nonBboxSurfaceNodeIds;
}

void RSDisplayNode::SetVirtualScreenMuteStatus(bool virtualScreenMuteStatus)
{
    // arg0 is 1 when the sound of the virtual screen is off.
    DmsHostTest::RsStub::Instance().Record("SetVirtualScreenMuteStatus", displayNodeConfig_.screenId,
        virtualScreenMuteStatus);
}

void RSDisplayNode::SetHDRBrightnessFactor(float factor)
{
    // arg0 is the brightness factor as a percentage: 0 turns HDR off.
    constexpr float PERCENT = 100.0F;
    DmsHostTest::RsStub::Instance().Record("SetHDRBrightnessFactor", displayNodeConfig_.screenId,
        static_cast<int64_t>(factor * PERCENT));
}
} // namespace OHOS::Rosen
