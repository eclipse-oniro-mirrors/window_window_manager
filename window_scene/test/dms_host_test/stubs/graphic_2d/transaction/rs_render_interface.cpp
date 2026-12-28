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
 * The part of the "transaction/rs_render_interface.h" replacement that answers the calls of DMS
 * from the state of RsStub. The header cannot include "graphic_2d/rs_stub.h".
 */

#include "transaction/rs_render_interface.h"

#include "graphic_2d/pixel_map.h"
#include "graphic_2d/rs_stub.h"

namespace OHOS::Rosen {
int32_t RSRenderInterface::GetBrightnessInfo(ScreenId screenId, BrightnessInfo& brightnessInfo)
{
    DmsHostTest::RsStub::Instance().Record("GetBrightnessInfo", screenId);
    const int32_t result = DmsHostTest::RsStub::Instance().Result("GetBrightnessInfo", 0);
    if (result == 0) {
        brightnessInfo = DmsHostTest::RsStub::Instance().brightnessInfo;
    }
    return result;
}

int32_t RSRenderInterface::GetScreenHDRStatus(ScreenId screenId, HdrStatus& hdrStatus)
{
    DmsHostTest::RsStub::Instance().Record("GetScreenHDRStatus", screenId);
    const int32_t result = DmsHostTest::RsStub::Instance().Result("GetScreenHDRStatus", 0);
    if (result == 0) {
        hdrStatus = DmsHostTest::RsStub::Instance().hdrStatus;
    }
    return result;
}

bool RSRenderInterface::TakeSurfaceCapture(std::shared_ptr<RSDisplayNode> node,
    std::shared_ptr<SurfaceCaptureCallback> callback, RSSurfaceCaptureConfig captureConfig)
{
    // The screen is the one of the display, by the id of RenderService. arg0 is 1 for a capture
    // with HDR and arg1 is 1 for a capture that is to use DMA. The ids are the surfaces that the
    // capture leaves out. The text is the scale of the picture and the part of the screen to take,
    // as "<scaleX>,<scaleY>,<left>,<top>,<right>,<bottom>".
    const ScreenId screenId = node ? node->GetScreenId() : INVALID_SCREEN_ID;
    const Drawing::Rect& rect = captureConfig.mainScreenRect;
    DmsHostTest::RsStub::Instance().Record("TakeSurfaceCapture", screenId, captureConfig.isHdrCapture,
        captureConfig.useDma).text = std::to_string(captureConfig.scaleX) + "," + std::to_string(captureConfig.scaleY) +
        "," + std::to_string(rect.left_) + "," + std::to_string(rect.top_) + "," + std::to_string(rect.right_) + "," +
        std::to_string(rect.bottom_);
    DmsHostTest::RsStub::Instance().calls.back().ids = captureConfig.blackList;
    if (!DmsHostTest::RsStub::Instance().Result("TakeSurfaceCapture", true) || callback == nullptr) {
        return false;
    }
    // RenderService answers in the call. On the device it answers later, from another thread, and
    // DMS waits for the answer for a time that does not pass on the host.
    if (captureConfig.isHdrCapture) {
        callback->OnSurfaceCaptureHDR(std::make_shared<Media::PixelMap>(), std::make_shared<Media::PixelMap>());
    } else {
        callback->OnSurfaceCapture(std::make_shared<Media::PixelMap>());
    }
    return true;
}
} // namespace OHOS::Rosen
