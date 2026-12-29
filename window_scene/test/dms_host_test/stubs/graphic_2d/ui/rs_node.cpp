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
 * The part of the "ui/rs_node.h" replacement that records a call for a test. The header cannot
 * include "graphic_2d/rs_stub.h", which includes this header.
 */

#include "ui/rs_node.h"

#include "graphic_2d/rs_stub.h"

namespace OHOS::Rosen {
void RSNode::OpenImplicitAnimation(const std::shared_ptr<RSUIContext> rsUIContext,
    const RSAnimationTimingProtocol& timingProtocol, const RSAnimationTimingCurve& timingCurve,
    const std::function<void()>& finishCallback)
{
    // The calls that follow until CloseImplicitAnimation() change the properties with an animation
    // of this length. arg0 is its duration in milliseconds.
    DmsHostTest::RsStub::Instance().Record("OpenImplicitAnimation", INVALID_SCREEN_ID,
        timingProtocol.GetDuration());
}
} // namespace OHOS::Rosen
