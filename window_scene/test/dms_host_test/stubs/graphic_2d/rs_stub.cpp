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

#include "rs_stub.h"

#include <algorithm>

#include "ui/rs_node.h"

namespace OHOS::DmsHostTest {
using Rosen::ScreenChangeReason;
using Rosen::ScreenEvent;
using Rosen::ScreenId;
using Rosen::StatusCode;

RsStub& RsStub::Instance()
{
    // The product code may call RSInterfaces while its static objects are destroyed, after
    // main() has returned. The stub must still exist then.
    static RsStub* instance = new RsStub();
    return *instance;
}

void RsStub::Reset()
{
    screenChangeCallback = nullptr;
    screenSwitchingNotifyCallback = nullptr;
    brightnessInfoChangeCallback = nullptr;
    hgmRefreshRateUpdateCallback = nullptr;
    firstFrameCommitCallback = nullptr;
    exposedEventCallback = nullptr;
    defaultScreenId = 0;
    mainScreenId = 0;
    nextVirtualScreenId = FIRST_VIRTUAL_SCREEN_ID;
    capabilities.clear();
    supportedModes.clear();
    activeModes.clear();
    powerStatus.clear();
    screenTypes.clear();
    backlights.clear();
    setScreenChangeCallbackResult = StatusCode::SUCCESS;
    supportedColorGamuts.clear();
    colorGamuts.clear();
    gamutMaps.clear();
    pixelFormats.clear();
    brightnessInfo = Rosen::BrightnessInfo();
    hdrStatus = Rosen::HdrStatus::NO_HDR;
    supportedHdrFormats.clear();
    hdrFormats.clear();
    supportedColorSpaces.clear();
    colorSpaces.clear();
    failures_.clear();
    calls.clear();
}

void RsStub::SetResult(const std::string& name, int32_t result)
{
    failures_[name] = result;
}

int32_t RsStub::Result(const char* name, int32_t success)
{
    auto it = failures_.find(name);
    return it != failures_.end() ? it->second : success;
}

bool RsStub::Result(const char* name, bool success)
{
    auto it = failures_.find(name);
    return it != failures_.end() ? it->second != 0 : success;
}

RsStub::Call& RsStub::Record(const char* name, ScreenId screenId, int64_t arg0, int64_t arg1)
{
    Call call;
    call.name = name;
    call.screenId = screenId;
    call.arg0 = arg0;
    call.arg1 = arg1;
    calls.push_back(call);
    return calls.back();
}

size_t RsStub::CountCalls(const std::string& name) const
{
    return Calls(name).size();
}

std::vector<RsStub::Call> RsStub::Calls(const std::string& name) const
{
    std::vector<Call> found;
    for (const Call& call : calls) {
        if (call.name == name) {
            found.push_back(call);
        }
    }
    return found;
}

bool RsStub::HasCall(const std::string& name, ScreenId screenId) const
{
    return std::any_of(calls.begin(), calls.end(),
        [&name, screenId](const Call& call) { return call.name == name && call.screenId == screenId; });
}

const RsStub::Call* RsStub::LastCall(const std::string& name, ScreenId screenId) const
{
    for (auto it = calls.rbegin(); it != calls.rend(); ++it) {
        if (it->name == name && it->screenId == screenId) {
            return &*it;
        }
    }
    return nullptr;
}

void RsStub::TriggerScreenChange(ScreenId screenId, ScreenEvent event, ScreenChangeReason reason,
    const sptr<IRemoteObject>& connectToRenderToken)
{
    if (screenChangeCallback != nullptr) {
        screenChangeCallback(screenId, event, reason, connectToRenderToken);
    }
}

ScreenId RsStub::CreateVirtualScreenId()
{
    return nextVirtualScreenId++;
}

} // namespace OHOS::DmsHostTest

namespace OHOS::Rosen {
// The two timing curves that the product code names. They carry no data.
const RSAnimationTimingCurve RSAnimationTimingCurve::DEFAULT;
const RSAnimationTimingCurve RSAnimationTimingCurve::LINEAR;
} // namespace OHOS::Rosen
