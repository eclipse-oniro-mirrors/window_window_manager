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
 * State behind the "transaction/rs_interfaces.h" replacement.
 *
 * RSInterfaces has no behaviour of its own on the host:
 * - The values it returns come from the tables below, which the test fills in.
 * - The callbacks that the product code registers are stored here, and the test calls them.
 * - Every call that the product code makes is recorded in "calls".
 *
 * This file does not exist on the device.
 */

#ifndef DMS_HOST_TEST_STUBS_RS_STUB_H
#define DMS_HOST_TEST_STUBS_RS_STUB_H

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "rs_screen_capability.h"
#include "screen_manager/rs_screen_mode_info.h"
#include "screen_manager/screen_types.h"
#include "transaction/rs_interfaces.h"

namespace OHOS::DmsHostTest {
using Rosen::BrightnessInfoChangeCallback;
using Rosen::GraphicCM_ColorSpaceType;
using Rosen::GraphicPixelFormat;
using Rosen::FirstFrameCommitCallback;
using Rosen::HgmRefreshRateUpdateCallback;
using Rosen::RSExposedEventCallback;
using Rosen::RSScreenCapability;
using Rosen::RSScreenModeInfo;
using Rosen::RSScreenType;
using Rosen::ScreenColorGamut;
using Rosen::ScreenChangeCallback;
using Rosen::ScreenChangeReason;
using Rosen::ScreenEvent;
using Rosen::ScreenGamutMap;
using Rosen::ScreenHDRFormat;
using Rosen::ScreenPowerStatus;
using Rosen::ScreenSwitchingNotifyCallback;
using Rosen::StatusCode;
using Rosen::ScreenId;
using Rosen::INVALID_SCREEN_ID;

// The id of the first virtual screen that the replacement of RenderService creates.
constexpr ScreenId RS_FIRST_VIRTUAL_SCREEN_ID = 100;

class RsStub {
public:
    // One call that the product code has made. screenId is INVALID_SCREEN_ID when the method
    // does not take a screen id.
    struct Call {
        std::string name;
        ScreenId screenId = INVALID_SCREEN_ID;
        // What the product code passed after the screen id, for the methods that take these:
        // the first two arguments when they are integers, enumerations or boolean values, a list
        // of ids, and a text.
        int64_t arg0 = 0;
        int64_t arg1 = 0;
        std::vector<uint64_t> ids;
        std::string text;
    };

    static RsStub& Instance();

    // Clears the callbacks, the tables and the calls.
    void Reset();

    // Callbacks that the product code has registered.
    ScreenChangeCallback screenChangeCallback;
    ScreenSwitchingNotifyCallback screenSwitchingNotifyCallback;
    BrightnessInfoChangeCallback brightnessInfoChangeCallback;
    HgmRefreshRateUpdateCallback hgmRefreshRateUpdateCallback;
    FirstFrameCommitCallback firstFrameCommitCallback;
    RSExposedEventCallback exposedEventCallback;

    // Values returned to the product code. A screen that is missing from a table gets the
    // default value of the method.
    ScreenId defaultScreenId = 0;
    ScreenId mainScreenId = 0;
    // The id that the next CreateVirtualScreen call returns. The first one is
    // RS_FIRST_VIRTUAL_SCREEN_ID.
    ScreenId nextVirtualScreenId = RS_FIRST_VIRTUAL_SCREEN_ID;
    std::map<ScreenId, RSScreenCapability> capabilities;
    std::map<ScreenId, std::vector<RSScreenModeInfo>> supportedModes;
    std::map<ScreenId, RSScreenModeInfo> activeModes;
    std::map<ScreenId, ScreenPowerStatus> powerStatus;
    std::map<ScreenId, RSScreenType> screenTypes;
    std::map<ScreenId, int32_t> backlights;
    // The result of SetScreenChangeCallback. A test sets it to another value to reach the retry
    // path of the product code.
    StatusCode setScreenChangeCallbackResult = StatusCode::SUCCESS;
    // What RenderService answers about the colour settings of a screen. A test fills in what a
    // screen supports. What the screen uses is what the test filled in, or what the product code
    // set last with a call that RenderService answers with success.
    std::map<ScreenId, std::vector<ScreenColorGamut>> supportedColorGamuts;
    std::map<ScreenId, ScreenColorGamut> colorGamuts;
    std::map<ScreenId, ScreenGamutMap> gamutMaps;
    std::map<ScreenId, GraphicPixelFormat> pixelFormats;
    std::map<ScreenId, std::vector<ScreenHDRFormat>> supportedHdrFormats;
    std::map<ScreenId, ScreenHDRFormat> hdrFormats;
    std::map<ScreenId, std::vector<GraphicCM_ColorSpaceType>> supportedColorSpaces;
    std::map<ScreenId, GraphicCM_ColorSpaceType> colorSpaces;

    // What RenderService answers about a screen to the render interface of a context: the
    // brightness information of the screen and whether the screen shows HDR content. It is the
    // same for every screen. The result of the two calls is what a test sets with
    // SetResult("GetBrightnessInfo", code) and SetResult("GetScreenHDRStatus", code).
    Rosen::BrightnessInfo brightnessInfo;
    Rosen::HdrStatus hdrStatus = Rosen::HdrStatus::NO_HDR;

    // The calls that the product code has made, in order.
    std::vector<Call> calls;

    // Records the call and returns it, so that the replacement can fill in what the product code
    // passed as a list of ids or as a text.
    Call& Record(const char* name, ScreenId screenId = INVALID_SCREEN_ID, int64_t arg0 = 0, int64_t arg1 = 0);

    // Test entry: makes RenderService fail the calls with the given name, which is the name of
    // the method of RSInterfaces, for example "SetScreenColorGamut". RenderService answers every
    // other call with success. See Result().
    void SetResult(const std::string& name, int32_t result);

    // The result of a call: what the test set with SetResult(), otherwise "success". The methods
    // of RSInterfaces that a failure can make fail return it.
    int32_t Result(const char* name, int32_t success);
    bool Result(const char* name, bool success);
    template <typename Enum>
    Enum Result(const char* name, Enum success)
    {
        return static_cast<Enum>(Result(name, static_cast<int32_t>(success)));
    }

    ScreenId CreateVirtualScreenId();

    // How many recorded calls have the given name.
    size_t CountCalls(const std::string& name) const;

    // The recorded calls that have the given name, in order.
    std::vector<Call> Calls(const std::string& name) const;

    // Whether the product code has made a call with the given name for the given screen.
    bool HasCall(const std::string& name, ScreenId screenId) const;

    // The last call with the given name for the given screen, or nullptr when there is none. What
    // the product code passed is in the fields of the call.
    const Call* LastCall(const std::string& name, ScreenId screenId) const;

    // Test entry: reports a screen event to the callback that the product code registered.
    // Nothing happens when no callback is registered.
    void TriggerScreenChange(ScreenId screenId, ScreenEvent event, ScreenChangeReason reason,
        const sptr<IRemoteObject>& connectToRenderToken = nullptr);

private:
    RsStub() = default;

    // What RenderService answers instead of success, by method name. See SetResult().
    std::map<std::string, int32_t> failures_;
};

} // namespace OHOS::DmsHostTest
#endif // DMS_HOST_TEST_STUBS_RS_STUB_H
