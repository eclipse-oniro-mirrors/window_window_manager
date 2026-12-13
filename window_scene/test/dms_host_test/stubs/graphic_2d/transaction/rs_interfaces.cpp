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

// Host-side implementation of the "transaction/rs_interfaces.h" replacement. See rs_stub.h.

#include "transaction/rs_interfaces.h"

#include "rs_stub.h"

namespace OHOS::Rosen {
namespace {
template <typename T>
T FindOrDefault(const std::map<ScreenId, T>& table, ScreenId id, const T& value)
{
    auto it = table.find(id);
    return it != table.end() ? it->second : value;
}
} // namespace

// Records the call and returns the value.
#define DMS_HOST_TEST_RS_RETURN(method, screenId, value)                              \
    do {                                                                              \
        DmsHostTest::RsStub::Instance().Record(method, screenId);                     \
        return value;                                                                 \
    } while (false)

// The same for a call that RenderService fails when the test says so, see RsStub::SetResult().
// The call takes a screen id and up to two arguments that are integers, enumerations or boolean
// values; pass 0 for an argument that the call does not have.
#define DMS_HOST_TEST_RS_ANSWER(method, screenId, success, arg0, arg1)                 \
    do {                                                                              \
        DmsHostTest::RsStub::Instance().Record(method, screenId, (arg0), (arg1));     \
        return DmsHostTest::RsStub::Instance().Result(method, (success));              \
    } while (false)

ScreenId RSInterfaces::GetDefaultScreenId()
{
    DMS_HOST_TEST_RS_RETURN("GetDefaultScreenId", INVALID_SCREEN_ID, DmsHostTest::RsStub::Instance().defaultScreenId);
}

ScreenId RSInterfaces::CreateVirtualScreen(const std::string& name, uint32_t width, uint32_t height,
    sptr<Surface> surface, ScreenId associatedScreenId, int flags, std::vector<NodeId> whiteList)
{
    (void)name;
    (void)width;
    (void)height;
    (void)surface;
    (void)flags;
    (void)whiteList;
    DMS_HOST_TEST_RS_RETURN("CreateVirtualScreen", associatedScreenId,
        DmsHostTest::RsStub::Instance().CreateVirtualScreenId());
}

ScreenId RSInterfaces::CreateVirtualScreen(const RSVirtualScreenOption& option, int32_t* errorCode)
{
    DmsHostTest::RsStub& stub = DmsHostTest::RsStub::Instance();
    stub.Record("CreateVirtualScreen", option.associatedScreenId, option.width, option.height).text = option.name;
    const int32_t failure = stub.Result("CreateVirtualScreen", 0);
    if (failure != 0) {
        // The value that the test set is the code that RenderService reports for the failure.
        if (errorCode != nullptr) {
            *errorCode = failure;
        }
        return SCREEN_ID_INVALID;
    }
    return stub.CreateVirtualScreenId();
}

int32_t RSInterfaces::SetVirtualScreenTypeBlackList(ScreenId id, std::vector<NodeType>& typeBlackListVector)
{
    std::vector<uint64_t> types;
    for (NodeType type : typeBlackListVector) {
        types.push_back(static_cast<uint64_t>(type));
    }
    DmsHostTest::RsStub::Instance().Record("SetVirtualScreenTypeBlackList", id).ids = types;
    return 0;
}

int32_t RSInterfaces::SetVirtualScreenSecurityExemptionList(ScreenId id,
    const std::vector<NodeId>& securityExemptionList, bool exemptAll)
{
    DmsHostTest::RsStub& stub = DmsHostTest::RsStub::Instance();
    stub.Record("SetVirtualScreenSecurityExemptionList", id, exemptAll).ids = securityExemptionList;
    return stub.Result("SetVirtualScreenSecurityExemptionList", 0);
}

int32_t RSInterfaces::SetScreenSecurityMask(ScreenId id, std::shared_ptr<Media::PixelMap> securityMask)
{
    // arg0 says whether a mask was passed: 1 for a mask, 0 to remove the mask.
    DMS_HOST_TEST_RS_ANSWER("SetScreenSecurityMask", id, 0, securityMask != nullptr, 0);
}

int32_t RSInterfaces::SetMirrorScreenVisibleRect(ScreenId id, const Rect& mainScreenRect, bool supportRotation)
{
    (void)supportRotation;
    // arg0 and arg1 are the width and the height of the part of the main screen that is shown.
    DMS_HOST_TEST_RS_ANSWER("SetMirrorScreenVisibleRect", id, 0, mainScreenRect.w, mainScreenRect.h);
}

int32_t RSInterfaces::SetCastScreenEnableSkipWindow(ScreenId id, bool enable)
{
    // arg0 is 1 when the windows that protect their content are skipped, and 0 otherwise.
    DMS_HOST_TEST_RS_ANSWER("SetCastScreenEnableSkipWindow", id, 0, enable, 0);
}

int32_t RSInterfaces::SetVirtualScreenSurface(ScreenId id, sptr<Surface> surface)
{
    (void)surface;
    DMS_HOST_TEST_RS_ANSWER("SetVirtualScreenSurface", id, 0, 0, 0);
}

int32_t RSInterfaces::AddVirtualScreenSurface(ScreenId id, const std::vector<SurfaceRegionConfig> surfaceRegionConfigs)
{
    DmsHostTest::RsStub& stub = DmsHostTest::RsStub::Instance();
    // arg0 is the number of surfaces. ids is where the first surface is shown on the screen: its
    // left, its top, its width and its height.
    DmsHostTest::RsStub::Call& call = stub.Record("AddVirtualScreenSurface", id,
        static_cast<int64_t>(surfaceRegionConfigs.size()));
    if (!surfaceRegionConfigs.empty()) {
        const RectI& region = surfaceRegionConfigs.front().region;
        call.ids = { static_cast<uint64_t>(region.GetLeft()), static_cast<uint64_t>(region.GetTop()),
            static_cast<uint64_t>(region.GetWidth()), static_cast<uint64_t>(region.GetHeight()) };
    }
    return stub.Result("AddVirtualScreenSurface", 0);
}

int32_t RSInterfaces::RemoveVirtualScreenSurface(ScreenId id, const std::vector<sptr<Surface>> surfaces)
{
    DMS_HOST_TEST_RS_ANSWER("RemoveVirtualScreenSurface", id, 0, static_cast<int64_t>(surfaces.size()), 0);
}

void RSInterfaces::RemoveVirtualScreen(ScreenId id)
{
    DmsHostTest::RsStub::Instance().Record("RemoveVirtualScreen", id);
}

int32_t RSInterfaces::SetScreenChangeCallback(const ScreenChangeCallback& callback)
{
    DmsHostTest::RsStub& stub = DmsHostTest::RsStub::Instance();
    stub.Record("SetScreenChangeCallback");
    stub.screenChangeCallback = callback;
    return static_cast<int32_t>(stub.setScreenChangeCallbackResult);
}

int32_t RSInterfaces::SetScreenSwitchingNotifyCallback(const ScreenSwitchingNotifyCallback& callback)
{
    DmsHostTest::RsStub::Instance().Record("SetScreenSwitchingNotifyCallback");
    DmsHostTest::RsStub::Instance().screenSwitchingNotifyCallback = callback;
    return 0;
}

int32_t RSInterfaces::SetBrightnessInfoChangeCallback(const BrightnessInfoChangeCallback& callback)
{
    DmsHostTest::RsStub::Instance().Record("SetBrightnessInfoChangeCallback");
    DmsHostTest::RsStub::Instance().brightnessInfoChangeCallback = callback;
    return 0;
}

int32_t RSInterfaces::GetBrightnessInfo(ScreenId screenId, BrightnessInfo& brightnessInfo)
{
    brightnessInfo = BrightnessInfo();
    DMS_HOST_TEST_RS_RETURN("GetBrightnessInfo", screenId, 0);
}

bool RSInterfaces::TakeSurfaceCapture(std::shared_ptr<RSDisplayNode> node,
    std::shared_ptr<SurfaceCaptureCallback> callback, RSSurfaceCaptureConfig captureConfig)
{
    (void)node;
    (void)callback;
    (void)captureConfig;
    DMS_HOST_TEST_RS_RETURN("TakeSurfaceCapture", INVALID_SCREEN_ID, true);
}

bool RSInterfaces::FreezeScreen(std::shared_ptr<RSDisplayNode> node, bool isFreeze, bool needSync)
{
    (void)node;
    (void)isFreeze;
    (void)needSync;
    DMS_HOST_TEST_RS_RETURN("FreezeScreen", INVALID_SCREEN_ID, true);
}

uint32_t RSInterfaces::SetScreenActiveMode(ScreenId id, uint32_t modeId)
{
    DmsHostTest::RsStub& stub = DmsHostTest::RsStub::Instance();
    stub.Record("SetScreenActiveMode", id, modeId);
    const int32_t result = stub.Result("SetScreenActiveMode", 0);
    if (result != 0) {
        return static_cast<uint32_t>(result);
    }
    for (const auto& mode : stub.supportedModes[id]) {
        if (mode.GetScreenModeId() == static_cast<int32_t>(modeId)) {
            stub.activeModes[id] = mode;
        }
    }
    return 0;
}

int32_t RSInterfaces::SetRogScreenResolution(ScreenId id, uint32_t width, uint32_t height,
    ScreenSamplingMode samplingMode)
{
    (void)width;
    (void)height;
    (void)samplingMode;
    DMS_HOST_TEST_RS_ANSWER("SetRogScreenResolution", id, 0, width, height);
}

int32_t RSInterfaces::SetPhysicalScreenResolution(ScreenId id, uint32_t width, uint32_t height)
{
    (void)width;
    (void)height;
    DMS_HOST_TEST_RS_RETURN("SetPhysicalScreenResolution", id, 0);
}

bool RSInterfaces::SetVirtualMirrorScreenCanvasRotation(ScreenId id, bool canvasRotation)
{
    DMS_HOST_TEST_RS_ANSWER("SetVirtualMirrorScreenCanvasRotation", id, true, canvasRotation, 0);
}

int32_t RSInterfaces::SetVirtualScreenAutoRotation(ScreenId id, bool isAutoRotation)
{
    DMS_HOST_TEST_RS_ANSWER("SetVirtualScreenAutoRotation", id, 0, isAutoRotation, 0);
}

int32_t RSInterfaces::SetVirtualScreenCursorMode(ScreenId id, RSVirtualScreenCursorMode mode)
{
    DMS_HOST_TEST_RS_ANSWER("SetVirtualScreenCursorMode", id, 0, static_cast<int64_t>(mode), 0);
}

bool RSInterfaces::SetVirtualMirrorScreenScaleMode(ScreenId id, ScreenScaleMode scaleMode)
{
    DMS_HOST_TEST_RS_ANSWER("SetVirtualMirrorScreenScaleMode", id, true, static_cast<int64_t>(scaleMode), 0);
}

void RSInterfaces::MarkPowerOffNeedProcessOneFrame()
{
    DmsHostTest::RsStub::Instance().Record("MarkPowerOffNeedProcessOneFrame");
}

void RSInterfaces::DisablePowerOffRenderControl(ScreenId id)
{
    DmsHostTest::RsStub::Instance().Record("DisablePowerOffRenderControl", id);
}

void RSInterfaces::SetScreenPowerStatus(ScreenId id, ScreenPowerStatus status)
{
    DmsHostTest::RsStub& stub = DmsHostTest::RsStub::Instance();
    // arg0 is the status.
    stub.Record("SetScreenPowerStatus", id, static_cast<int64_t>(status));
    stub.powerStatus[id] = status;
}

int32_t RSInterfaces::SetDualScreenState(ScreenId id, DualScreenStatus status)
{
    (void)status;
    DMS_HOST_TEST_RS_RETURN("SetDualScreenState", id, 0);
}

RSScreenModeInfo RSInterfaces::GetScreenActiveMode(ScreenId id)
{
    DmsHostTest::RsStub::Instance().Record("GetScreenActiveMode", id);
    return FindOrDefault(DmsHostTest::RsStub::Instance().activeModes, id, RSScreenModeInfo());
}

std::vector<RSScreenModeInfo> RSInterfaces::GetScreenSupportedModes(ScreenId id)
{
    DmsHostTest::RsStub::Instance().Record("GetScreenSupportedModes", id);
    return FindOrDefault(DmsHostTest::RsStub::Instance().supportedModes, id, std::vector<RSScreenModeInfo>());
}

RSScreenCapability RSInterfaces::GetScreenCapability(ScreenId id)
{
    DmsHostTest::RsStub::Instance().Record("GetScreenCapability", id);
    return FindOrDefault(DmsHostTest::RsStub::Instance().capabilities, id, RSScreenCapability());
}

ScreenPowerStatus RSInterfaces::GetScreenPowerStatus(ScreenId id)
{
    DmsHostTest::RsStub::Instance().Record("GetScreenPowerStatus", id);
    return FindOrDefault(DmsHostTest::RsStub::Instance().powerStatus, id, POWER_STATUS_ON);
}

PanelPowerStatus RSInterfaces::GetPanelPowerStatus(ScreenId id)
{
    DMS_HOST_TEST_RS_RETURN("GetPanelPowerStatus", id, PanelPowerStatus::PANEL_POWER_STATUS_ON);
}

int32_t RSInterfaces::GetScreenBacklight(ScreenId id)
{
    DMS_HOST_TEST_RS_RETURN("GetScreenBacklight", id, FindOrDefault(DmsHostTest::RsStub::Instance().backlights, id, 0));
}

void RSInterfaces::SetScreenBacklight(const RsScreenBrightnessData& brightnessData)
{
    DmsHostTest::RsStub& stub = DmsHostTest::RsStub::Instance();
    // arg0 is the level of the brightness.
    stub.Record("SetScreenBacklight", brightnessData.screenId, brightnessData.level);
    stub.backlights[brightnessData.screenId] = static_cast<int32_t>(brightnessData.level);
}

int32_t RSInterfaces::GetScreenSupportedColorGamuts(ScreenId id, std::vector<ScreenColorGamut>& mode)
{
    mode = FindOrDefault(DmsHostTest::RsStub::Instance().supportedColorGamuts, id, std::vector<ScreenColorGamut>());
    DMS_HOST_TEST_RS_ANSWER("GetScreenSupportedColorGamuts", id, 0, 0, 0);
}

int32_t RSInterfaces::GetScreenColorGamut(ScreenId id, ScreenColorGamut& mode)
{
    mode = FindOrDefault(DmsHostTest::RsStub::Instance().colorGamuts, id, COLOR_GAMUT_NATIVE);
    DMS_HOST_TEST_RS_ANSWER("GetScreenColorGamut", id, 0, 0, 0);
}

int32_t RSInterfaces::SetScreenColorGamut(ScreenId id, int32_t modeIdx)
{
    DmsHostTest::RsStub& stub = DmsHostTest::RsStub::Instance();
    stub.Record("SetScreenColorGamut", id, modeIdx);
    const int32_t result = stub.Result("SetScreenColorGamut", 0);
    if (result == 0) {
        const auto supported = stub.supportedColorGamuts[id];
        if (modeIdx >= 0 && static_cast<size_t>(modeIdx) < supported.size()) {
            stub.colorGamuts[id] = supported[static_cast<size_t>(modeIdx)];
        }
    }
    return result;
}

int32_t RSInterfaces::SetScreenGamutMap(ScreenId id, ScreenGamutMap mode)
{
    DmsHostTest::RsStub& stub = DmsHostTest::RsStub::Instance();
    stub.Record("SetScreenGamutMap", id, static_cast<int64_t>(mode));
    const int32_t result = stub.Result("SetScreenGamutMap", 0);
    if (result == 0) {
        stub.gamutMaps[id] = mode;
    }
    return result;
}

int32_t RSInterfaces::SetPostProcessingShader(ScreenId id, const std::vector<uint8_t>& params)
{
    (void)params;
    DMS_HOST_TEST_RS_ANSWER("SetPostProcessingShader", id, 0, 0, 0);
}

int32_t RSInterfaces::SetScreenCorrection(ScreenId id, ScreenRotation screenRotation)
{
    (void)screenRotation;
    DMS_HOST_TEST_RS_RETURN("SetScreenCorrection", id, 0);
}

int32_t RSInterfaces::GetScreenGamutMap(ScreenId id, ScreenGamutMap& mode)
{
    mode = FindOrDefault(DmsHostTest::RsStub::Instance().gamutMaps, id, GAMUT_MAP_CONSTANT);
    DMS_HOST_TEST_RS_ANSWER("GetScreenGamutMap", id, 0, 0, 0);
}

int32_t RSInterfaces::GetPixelFormat(ScreenId id, GraphicPixelFormat& pixelFormat)
{
    pixelFormat = FindOrDefault(DmsHostTest::RsStub::Instance().pixelFormats, id, GraphicPixelFormat{});
    DMS_HOST_TEST_RS_ANSWER("GetPixelFormat", id, 0, 0, 0);
}

int32_t RSInterfaces::SetPixelFormat(ScreenId id, GraphicPixelFormat pixelFormat)
{
    DmsHostTest::RsStub& stub = DmsHostTest::RsStub::Instance();
    stub.Record("SetPixelFormat", id, static_cast<int64_t>(pixelFormat));
    const int32_t result = stub.Result("SetPixelFormat", 0);
    if (result == 0) {
        stub.pixelFormats[id] = pixelFormat;
    }
    return result;
}

int32_t RSInterfaces::GetScreenSupportedHDRFormats(ScreenId id, std::vector<ScreenHDRFormat>& hdrFormats,
    const ScreenSupportedHDRFormatsCallback& callback)
{
    (void)callback;
    hdrFormats = FindOrDefault(DmsHostTest::RsStub::Instance().supportedHdrFormats, id,
        std::vector<ScreenHDRFormat>());
    DMS_HOST_TEST_RS_ANSWER("GetScreenSupportedHDRFormats", id, 0, 0, 0);
}

int32_t RSInterfaces::GetScreenHDRFormat(ScreenId id, ScreenHDRFormat& hdrFormat)
{
    hdrFormat = FindOrDefault(DmsHostTest::RsStub::Instance().hdrFormats, id, NOT_SUPPORT_HDR);
    DMS_HOST_TEST_RS_ANSWER("GetScreenHDRFormat", id, 0, 0, 0);
}

int32_t RSInterfaces::GetScreenHDRStatus(ScreenId id, HdrStatus& hdrStatus)
{
    hdrStatus = HdrStatus{};
    DMS_HOST_TEST_RS_RETURN("GetScreenHDRStatus", id, 0);
}

int32_t RSInterfaces::SetScreenHDRFormat(ScreenId id, int32_t modeIdx)
{
    DmsHostTest::RsStub& stub = DmsHostTest::RsStub::Instance();
    stub.Record("SetScreenHDRFormat", id, modeIdx);
    const int32_t result = stub.Result("SetScreenHDRFormat", 0);
    if (result == 0) {
        const auto supported = stub.supportedHdrFormats[id];
        if (modeIdx >= 0 && static_cast<size_t>(modeIdx) < supported.size()) {
            stub.hdrFormats[id] = supported[static_cast<size_t>(modeIdx)];
        }
    }
    return result;
}

int32_t RSInterfaces::GetScreenSupportedColorSpaces(ScreenId id, std::vector<GraphicCM_ColorSpaceType>& colorSpaces)
{
    colorSpaces = FindOrDefault(DmsHostTest::RsStub::Instance().supportedColorSpaces, id,
        std::vector<GraphicCM_ColorSpaceType>());
    DMS_HOST_TEST_RS_ANSWER("GetScreenSupportedColorSpaces", id, 0, 0, 0);
}

int32_t RSInterfaces::GetScreenColorSpace(ScreenId id, GraphicCM_ColorSpaceType& colorSpace)
{
    colorSpace = FindOrDefault(DmsHostTest::RsStub::Instance().colorSpaces, id, GraphicCM_ColorSpaceType{});
    DMS_HOST_TEST_RS_ANSWER("GetScreenColorSpace", id, 0, 0, 0);
}

int32_t RSInterfaces::SetScreenColorSpace(ScreenId id, GraphicCM_ColorSpaceType colorSpace)
{
    DmsHostTest::RsStub& stub = DmsHostTest::RsStub::Instance();
    stub.Record("SetScreenColorSpace", id, static_cast<int64_t>(colorSpace));
    const int32_t result = stub.Result("SetScreenColorSpace", 0);
    if (result == 0) {
        stub.colorSpaces[id] = colorSpace;
    }
    return result;
}

int32_t RSInterfaces::GetScreenType(ScreenId id, RSScreenType& screenType)
{
    DmsHostTest::RsStub::Instance().Record("GetScreenType", id);
    screenType = FindOrDefault(DmsHostTest::RsStub::Instance().screenTypes, id, UNKNOWN_TYPE_SCREEN);
    return 0;
}

int32_t RSInterfaces::GetDisplayIdentificationData(ScreenId id, uint8_t& outPort, std::vector<uint8_t>& edidData)
{
    outPort = 0;
    edidData.clear();
    DMS_HOST_TEST_RS_RETURN("GetDisplayIdentificationData", id, 0);
}

int32_t RSInterfaces::SetScreenSkipFrameInterval(ScreenId id, uint32_t skipFrameInterval)
{
    DMS_HOST_TEST_RS_ANSWER("SetScreenSkipFrameInterval", id, 0, skipFrameInterval, 0);
}

int32_t RSInterfaces::SetVirtualScreenRefreshRate(ScreenId id, uint32_t maxRefreshRate, uint32_t& actualRefreshRate)
{
    DmsHostTest::RsStub& stub = DmsHostTest::RsStub::Instance();
    stub.Record("SetVirtualScreenRefreshRate", id, maxRefreshRate);
    const int32_t result = stub.Result("SetVirtualScreenRefreshRate", 0);
    if (result == 0) {
        actualRefreshRate = maxRefreshRate;
    }
    return result;
}

uint32_t RSInterfaces::SetScreenActiveRect(ScreenId id, const Rect& activeRect)
{
    (void)activeRect;
    DMS_HOST_TEST_RS_RETURN("SetScreenActiveRect", id, 0);
}

void RSInterfaces::SetScreenOffset(ScreenId id, int32_t offsetX, int32_t offsetY)
{
    DmsHostTest::RsStub::Instance().Record("SetScreenOffset", id, offsetX, offsetY);
}

void RSInterfaces::SetScreenFrameGravity(ScreenId id, const int32_t gravity)
{
    (void)gravity;
    DmsHostTest::RsStub::Instance().Record("SetScreenFrameGravity", id);
}

int32_t RSInterfaces::RegisterHgmRefreshRateUpdateCallback(const HgmRefreshRateUpdateCallback& callback)
{
    DmsHostTest::RsStub::Instance().Record("RegisterHgmRefreshRateUpdateCallback");
    DmsHostTest::RsStub::Instance().hgmRefreshRateUpdateCallback = callback;
    return 0;
}

int32_t RSInterfaces::RegisterFirstFrameCommitCallback(const FirstFrameCommitCallback& callback)
{
    DmsHostTest::RsStub::Instance().Record("RegisterFirstFrameCommitCallback");
    DmsHostTest::RsStub::Instance().firstFrameCommitCallback = callback;
    return 0;
}

int32_t RSInterfaces::ResizeVirtualScreen(ScreenId id, uint32_t width, uint32_t height)
{
    DMS_HOST_TEST_RS_ANSWER("ResizeVirtualScreen", id, 0, width, height);
}

void RSInterfaces::NotifyRefreshRateEvent(const EventInfo& eventInfo)
{
    (void)eventInfo;
    DmsHostTest::RsStub::Instance().Record("NotifyRefreshRateEvent");
}

void RSInterfaces::EnableCacheForRotation()
{
    DmsHostTest::RsStub::Instance().Record("EnableCacheForRotation");
}

void RSInterfaces::DisableCacheForRotation()
{
    DmsHostTest::RsStub::Instance().Record("DisableCacheForRotation");
}

void RSInterfaces::SetTpFeatureConfig(int32_t feature, const char* config, TpFeatureConfigType tpFeatureConfigType)
{
    (void)feature;
    (void)config;
    (void)tpFeatureConfigType;
    DmsHostTest::RsStub::Instance().Record("SetTpFeatureConfig");
}

bool RSInterfaces::SetVirtualScreenStatus(ScreenId id, VirtualScreenStatus screenStatus)
{
    DMS_HOST_TEST_RS_ANSWER("SetVirtualScreenStatus", id, true, static_cast<int64_t>(screenStatus), 0);
}

void RSInterfaces::ForceRefreshOneFrameWithNextVSync()
{
    DmsHostTest::RsStub::Instance().Record("ForceRefreshOneFrameWithNextVSync");
}

void RSInterfaces::NotifyScreenSwitched()
{
    DmsHostTest::RsStub::Instance().Record("NotifyScreenSwitched");
}

bool RSInterfaces::TakeSurfaceCaptureWithAllWindows(std::shared_ptr<RSDisplayNode> node,
    std::shared_ptr<SurfaceCaptureCallback> callback, RSSurfaceCaptureConfig captureConfig,
    bool checkDrmAndSurfaceLock)
{
    (void)node;
    (void)callback;
    (void)captureConfig;
    (void)checkDrmAndSurfaceLock;
    DMS_HOST_TEST_RS_RETURN("TakeSurfaceCaptureWithAllWindows", INVALID_SCREEN_ID, true);
}

int32_t RSInterfaces::AddVirtualScreenWhiteList(ScreenId id, const std::vector<NodeId>& whiteList)
{
    DmsHostTest::RsStub& stub = DmsHostTest::RsStub::Instance();
    stub.Record("AddVirtualScreenWhiteList", id).ids = whiteList;
    return stub.Result("AddVirtualScreenWhiteList", 0);
}

int32_t RSInterfaces::RemoveVirtualScreenWhiteList(ScreenId id, const std::vector<NodeId>& whiteList)
{
    DmsHostTest::RsStub& stub = DmsHostTest::RsStub::Instance();
    stub.Record("RemoveVirtualScreenWhiteList", id).ids = whiteList;
    return stub.Result("RemoveVirtualScreenWhiteList", 0);
}

int32_t RSInterfaces::SetLogicalCameraRotationCorrection(ScreenId id, ScreenRotation screenRotation)
{
    (void)screenRotation;
    DMS_HOST_TEST_RS_RETURN("SetLogicalCameraRotationCorrection", id, 0);
}

ScreenId RSInterfaces::GetActiveScreenId()
{
    DMS_HOST_TEST_RS_RETURN("GetActiveScreenId", INVALID_SCREEN_ID, DmsHostTest::RsStub::Instance().defaultScreenId);
}

int32_t RSInterfaces::RegisterExposedEventCallback(const RSExposedEventType type,
    const RSExposedEventCallback& callback)
{
    (void)type;
    DmsHostTest::RsStub::Instance().Record("RegisterExposedEventCallback");
    DmsHostTest::RsStub::Instance().exposedEventCallback = callback;
    return 0;
}

ScreenId RSInterfaces::GetMainScreenId()
{
    DMS_HOST_TEST_RS_RETURN("GetMainScreenId", INVALID_SCREEN_ID, DmsHostTest::RsStub::Instance().mainScreenId);
}

int32_t RSInterfaces::SetAsMainScreen(ScreenId id, bool isMainScreen)
{
    (void)isMainScreen;
    DMS_HOST_TEST_RS_RETURN("SetAsMainScreen", id, 0);
}

int32_t RSInterfaces::UnRegisterExposedEventCallback(const RSExposedEventType type)
{
    (void)type;
    DMS_HOST_TEST_RS_RETURN("UnRegisterExposedEventCallback", INVALID_SCREEN_ID, 0);
}

int32_t RSInterfaces::SetVirtualScreenHDRMode(ScreenId id, HDRMode mode)
{
    (void)mode;
    DMS_HOST_TEST_RS_RETURN("SetVirtualScreenHDRMode", id, 0);
}

void RSInterfaces::SetSkipColorSpaceConversion(ScreenId id, bool isSkipColorSpaceConversion)
{
    DmsHostTest::RsStub::Instance().Record("SetSkipColorSpaceConversion", id, isSkipColorSpaceConversion);
}
} // namespace OHOS::Rosen
