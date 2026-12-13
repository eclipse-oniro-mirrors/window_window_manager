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
 * Host implementation of the product unit "window_scene/screen_session_manager/src/
 * screen_scene_config.cpp". The declarations come from the product header.
 *
 * The product unit reads "display_manager_config.xml" with libxml2 and computes the boundary of a
 * cutout from its SVG path with Skia. The host has neither library. Here the configuration is what
 * the test puts into DmsHostTest::SceneConfigStub, and the boundary of a cutout is what the test
 * registers for its SVG path. Every function keeps the behaviour of the product unit, and the
 * functions that combine configuration values are the same as in the product unit. The elements of
 * the configuration have the names that the product unit maps in its xmlNodeMap_.
 */

#include "screen_scene_config.h"

#include <map>
#include <string>
#include <vector>

#include "fold_screen_state_internel.h"
#include "parameters.h"

#include "../fake_queue/fake_task_queue.h"
#include "replaced_stubs.h"

namespace OHOS::Rosen {
namespace {
constexpr uint32_t NO_WATERFALL_DISPLAY_COMPRESSION_SIZE = 0;
constexpr int32_t DEFAULT_BOOT_TIME_THRESHOLD = 60; // seconds
constexpr const char* FOUNDATION_CRASH_REBOOT_KEY = "dms.foundation.restart";
constexpr const char* FOUNDATION_CRASH_REBOOT_FLAG = "1";

DmsHostTest::SceneConfigStub& Config()
{
    return DmsHostTest::SceneConfigStub::Instance();
}

} // namespace

// The product header sets this member through the inline SetConcurrentUserState().
bool ScreenSceneConfig::isConcurrentUser_ = false;

bool ScreenSceneConfig::LoadConfigXml()
{
    // The device reads the configuration file here. The host takes the configuration from
    // DmsHostTest::SceneConfigStub, so there is nothing to read.
    return true;
}

const std::map<std::string, bool>& ScreenSceneConfig::GetEnableConfig()
{
    return Config().enableConfig_;
}

const std::map<std::string, std::vector<int>>& ScreenSceneConfig::GetIntNumbersConfig()
{
    return Config().intNumbersConfig_;
}

const std::map<std::string, std::string>& ScreenSceneConfig::GetStringConfig()
{
    return Config().stringConfig_;
}

const std::map<std::string, std::vector<std::string>>& ScreenSceneConfig::GetStringListConfig()
{
    return Config().stringListConfig_;
}

const std::vector<DisplayConfig>& ScreenSceneConfig::GetDisplaysConfigs()
{
    return Config().displaysConfigs_;
}

void ScreenSceneConfig::DumpConfig()
{
    // The product unit writes the configuration to the log.
}

void ScreenSceneConfig::DumpDisplaysConfigs()
{
    // The product unit writes the display configurations to the log.
}

std::vector<DMRect> ScreenSceneConfig::GetCutoutBoundaryRect(uint64_t displayId)
{
    if (Config().cutoutBoundaryRectMap_.count(displayId) == 0) {
        return {};
    }
    return Config().cutoutBoundaryRectMap_[displayId];
}

std::vector<DMRect> ScreenSceneConfig::GetSubCutoutBoundaryRect()
{
    return Config().subCutoutBoundaryRect_;
}

void ScreenSceneConfig::SetCutoutSvgPath(uint64_t displayId, const std::string& svgPath)
{
    if (svgPath.empty()) {
        return;
    }
    Config().defaultCutoutBoundaryRectMap_.clear();
    Config().defaultCutoutBoundaryRectMap_[displayId].emplace_back(DmsHostTest::SceneConfigStub::BoundaryOf(svgPath));
    Config().cutoutBoundaryRectMap_.clear();
    Config().cutoutBoundaryRectMap_[displayId].emplace_back(DmsHostTest::SceneConfigStub::BoundaryOf(svgPath));
}

void ScreenSceneConfig::SetSubCutoutSvgPath(const std::string& svgPath)
{
    if (svgPath.empty()) {
        return;
    }
    Config().subCutoutBoundaryRect_.clear();
    Config().subCutoutBoundaryRect_.emplace_back(DmsHostTest::SceneConfigStub::BoundaryOf(svgPath));
}

bool ScreenSceneConfig::IsWaterfallDisplay()
{
    return Config().isWaterfallDisplay_;
}

bool ScreenSceneConfig::IsSupportCapture()
{
    return Config().isSupportCapture_;
}

void ScreenSceneConfig::SetCurvedCompressionAreaInLandscape()
{
    const std::vector<int>* numbers = DmsHostTest::SceneConfigStub::NumbersOf("waterfallAreaCompressionSizeWhenHorzontal");
    if (numbers != nullptr && !numbers->empty()) {
        Config().curvedAreaInLandscape_ = static_cast<uint32_t>((*numbers)[0]);
    }
}

std::vector<int> ScreenSceneConfig::GetCurvedScreenBoundaryConfig()
{
    return Config().intNumbersConfig_["curvedScreenBoundary"];
}

uint32_t ScreenSceneConfig::GetCurvedCompressionAreaInLandscape()
{
    if (!Config().isWaterfallDisplay_ || !Config().isScreenCompressionEnableInLandscape_) {
        return NO_WATERFALL_DISPLAY_COMPRESSION_SIZE;
    }
    return Config().curvedAreaInLandscape_;
}

bool ScreenSceneConfig::IsSupportRotateWithSensor()
{
    const auto& enableConfig = Config().enableConfig_;
    if (enableConfig.count("supportRotateWithSensor") != 0) {
        return enableConfig.at("supportRotateWithSensor");
    }
    return false;
}

bool ScreenSceneConfig::IsSupportTentMode()
{
    const auto& enableConfig = Config().enableConfig_;
    if (enableConfig.count("supportTentMode") != 0) {
        return enableConfig.at("supportTentMode");
    }
    return false;
}

std::string ScreenSceneConfig::GetExternalScreenDefaultMode()
{
    const auto& stringConfig = Config().stringConfig_;
    if (stringConfig.count("externalScreenDefaultMode") != 0) {
        return stringConfig.at("externalScreenDefaultMode");
    }
    return "";
}

std::vector<DisplayPhysicalResolution> ScreenSceneConfig::GetAllDisplayPhysicalConfig()
{
    return Config().displayPhysicalResolution_;
}

FoldDisplayMode ScreenSceneConfig::GetFoldDisplayMode(uint32_t width, uint32_t height)
{
    // Due to incorrect configuration files, custom processing is required. This is the rule of the
    // product unit.
    if (FoldScreenStateInternel::IsSingleDisplayPocketFoldDevice()) {
        return (width == height) ? FoldDisplayMode::MAIN : FoldDisplayMode::FULL;
    }
    for (const DisplayPhysicalResolution& resolution : Config().displayPhysicalResolution_) {
        if ((resolution.physicalWidth_ == width && resolution.physicalHeight_ == height) ||
            (resolution.physicalWidth_ == height && resolution.physicalHeight_ == width)) {
            return resolution.foldDisplayMode_;
        }
    }
    return FoldDisplayMode::UNKNOWN;
}

std::map<FoldDisplayMode, ScrollableParam> ScreenSceneConfig::GetAllScrollableParam()
{
    return Config().scrollableParams_;
}

bool ScreenSceneConfig::IsSupportOffScreenRendering()
{
    const auto& enableConfig = Config().enableConfig_;
    if (enableConfig.count("isSupportOffScreenRendering") != 0) {
        return enableConfig.at("isSupportOffScreenRendering");
    }
    return false;
}

uint32_t ScreenSceneConfig::GetOffScreenPPIThreshold()
{
    const std::vector<int>* numbers = DmsHostTest::SceneConfigStub::NumbersOf("offScreenPPIThreshold");
    if (numbers != nullptr && !numbers->empty()) {
        return static_cast<uint32_t>((*numbers)[0]);
    }
    return 0;
}

bool ScreenSceneConfig::IsSupportDuringCall()
{
    const auto& enableConfig = Config().enableConfig_;
    if (enableConfig.count("supportDuringCall") != 0) {
        return enableConfig.at("supportDuringCall");
    }
    return false;
}

uint32_t ScreenSceneConfig::GetNumberConfigValue(const std::string& name, const uint32_t& default_value)
{
    const std::vector<int>* numbers = DmsHostTest::SceneConfigStub::NumbersOf(name);
    if (numbers != nullptr && !numbers->empty()) {
        return static_cast<uint32_t>((*numbers)[0]);
    }
    return default_value;
}

bool ScreenSceneConfig::IsConcurrentUser()
{
    return isConcurrentUser_;
}

void ScreenSceneConfig::UpdateCutoutBoundRect(uint64_t displayId, float rogRatio)
{
    if (Config().defaultCutoutBoundaryRectMap_.count(displayId) == 0 ||
        Config().cutoutBoundaryRectMap_.count(displayId) == 0) {
        return;
    }
    const std::vector<DMRect>& defaults = Config().defaultCutoutBoundaryRectMap_[displayId];
    std::vector<DMRect>& current = Config().cutoutBoundaryRectMap_[displayId];
    for (size_t i = 0; i < current.size(); i++) {
        current[i].posX_ = defaults[i].posX_ * rogRatio;
        current[i].posY_ = defaults[i].posY_ * rogRatio;
        current[i].width_ = defaults[i].width_ * rogRatio;
        current[i].height_ = defaults[i].height_ * rogRatio;
    }
}

int32_t ScreenSceneConfig::GetRogDpi()
{
    const std::vector<int>* numbers = DmsHostTest::SceneConfigStub::NumbersOf("rogDpi");
    if (Config().enableRog_ && numbers != nullptr && !numbers->empty()) {
        Config().rogDpi_ = (*numbers)[0];
    }
    return Config().rogDpi_;
}

uint32_t ScreenSceneConfig::GetRogMode()
{
    const std::vector<int>* numbers = DmsHostTest::SceneConfigStub::NumbersOf("rogMode");
    if (Config().enableRog_ && numbers != nullptr && !numbers->empty()) {
        Config().rogMode_ = static_cast<uint32_t>((*numbers)[0]);
    }
    return Config().rogMode_;
}

RogResolution ScreenSceneConfig::GetRogResolution(uint32_t width, uint32_t height)
{
    if (Config().rogResolution_.notInit) {
        Config().rogMode_ = GetRogMode();
        if (GetIsBoot()) {
            bool apsUserset = (system::GetIntParameter<int32_t>("persist.aps.rog.userset", 0) > 0);
            bool apsSupport = (system::GetIntParameter<int32_t>("persist.aps.rog.support", 0) > 0);
            uint32_t apsWidth = system::GetIntParameter<int32_t>("persist.aps.rog.width", 0);
            uint32_t apsHeight = system::GetIntParameter<int32_t>("persist.aps.rog.height", 0);
            float apsDpi = static_cast<float>(system::GetIntParameter<int32_t>("persist.aps.rog.density", 0));
            if (apsUserset && apsSupport && apsWidth > 0 && apsHeight > 0 && apsDpi > 0) {
                SetRogResolution(RogResolution{ true, false, Config().rogMode_, apsDpi, apsWidth, apsHeight });
            } else if (!apsUserset && Config().enableRog_ && Config().rogResolution_.width > 0 &&
                       Config().rogResolution_.height > 0 && GetRogDpi() > 0) {
                SetRogResolution(RogResolution{ true, false, Config().rogMode_, Config().rogDpi_,
                    Config().rogResolution_.width, Config().rogResolution_.height });
            } else {
                int32_t densityDpi = 0;
                const std::vector<int>* numbers = DmsHostTest::SceneConfigStub::NumbersOf("dpi");
                if (numbers != nullptr && !numbers->empty()) {
                    densityDpi = (*numbers)[0];
                }
                SetRogResolution(RogResolution{ false, false, Config().rogMode_, static_cast<float>(densityDpi),
                    width, height });
            }
        } else {
            bool dmsSupport = (system::GetIntParameter<int32_t>("persist.window.screen.isSupportRog", 0) > 0);
            uint32_t dmsWidth = system::GetIntParameter<int32_t>("persist.window.screen.width", width);
            uint32_t dmsHeight = system::GetIntParameter<int32_t>("persist.window.screen.height", height);
            int32_t densityDpi = 0;
            const std::vector<int>* numbers = DmsHostTest::SceneConfigStub::NumbersOf("dpi");
            if (numbers != nullptr && !numbers->empty()) {
                densityDpi = (*numbers)[0];
            }
            float dmsDpi =
                static_cast<float>(system::GetIntParameter<int32_t>("persist.window.screen.dpi", densityDpi));
            SetRogResolution(RogResolution{ dmsSupport, false, Config().rogMode_, dmsDpi, dmsWidth, dmsHeight });
        }
    }
    return Config().rogResolution_;
}

void ScreenSceneConfig::SetRogResolution(const RogResolution& rogResolution)
{
    Config().rogResolution_ = rogResolution;
}

uint64_t ScreenSceneConfig::GetUptimeSeconds()
{
    // The host process starts at the time 0 of the fake clock, as a device starts at the time 0 of
    // its clock. A test moves the uptime with FakeTaskScheduler::AdvanceTime().
    return static_cast<uint64_t>(DmsHostTest::FakeTaskScheduler::Instance().NowMs() / 1000); // 1000 ms per second
}

uint64_t ScreenSceneConfig::GetBootTimeThreshold()
{
    return static_cast<uint64_t>(
        system::GetIntParameter<int32_t>("persist.window.boot.threshold", DEFAULT_BOOT_TIME_THRESHOLD));
}

bool ScreenSceneConfig::GetIsBoot()
{
    return (OHOS::system::GetParameter(FOUNDATION_CRASH_REBOOT_KEY, "0") != FOUNDATION_CRASH_REBOOT_FLAG);
}
} // namespace OHOS::Rosen

namespace OHOS::DmsHostTest {
// The boundary that the test registered for the SVG path. The product unit gives the same empty
// rectangle for a path that Skia cannot parse.
Rosen::DMRect SceneConfigStub::BoundaryOf(const std::string& svgPath)
{
    static const Rosen::DMRect emptyRect = { 0, 0, 0, 0 };
    const auto& boundaries = Instance().cutoutBoundaries_;
    auto it = boundaries.find(svgPath);
    return it != boundaries.end() ? it->second : emptyRect;
}

// The numbers of an element of the configuration, or nullptr when the element is absent.
const std::vector<int>* SceneConfigStub::NumbersOf(const std::string& element)
{
    const auto& numbers = Instance().intNumbersConfig_;
    auto it = numbers.find(element);
    return it != numbers.end() ? &it->second : nullptr;
}

SceneConfigStub& SceneConfigStub::Instance()
{
    // Never destroyed: the product code may read the configuration while its static objects are
    // destroyed, after main() has returned.
    static SceneConfigStub* instance = new SceneConfigStub();
    return *instance;
}

void SceneConfigStub::Reset()
{
    enableConfig_.clear();
    intNumbersConfig_ = { { "dpi", { 0 } } };
    stringConfig_.clear();
    stringListConfig_.clear();
    displaysConfigs_.clear();
    displayPhysicalResolution_.clear();
    scrollableParams_.clear();
    cutoutBoundaries_.clear();
    isWaterfallDisplay_ = false;
    isScreenCompressionEnableInLandscape_ = false;
    isSupportCapture_ = false;
    isSupportOffScreenRendering_ = false;
    enableRog_ = false;
    curvedAreaInLandscape_ = 0;
    defaultCutoutBoundaryRectMap_.clear();
    cutoutBoundaryRectMap_.clear();
    subCutoutBoundaryRect_.clear();
    rogDpi_ = 0;
    rogMode_ = 0;
    rogResolution_ = { false, true, 0, 0, 0, 0 };
    Rosen::ScreenSceneConfig::SetConcurrentUserState(false);
}

void SceneConfigStub::SetEnable(const std::string& element, bool enabled)
{
    enableConfig_[element] = enabled;
    // An enabled element sets its property. A disabled element leaves the property as it is,
    // which is the behaviour of the product unit.
    if (!enabled) {
        return;
    }
    if (element == "isWaterfallDisplay") {
        isWaterfallDisplay_ = true;
    } else if (element == "isWaterfallAreaCompressionEnableWhenHorizontal") {
        isScreenCompressionEnableInLandscape_ = true;
    } else if (element == "isSupportCapture") {
        isSupportCapture_ = true;
    } else if (element == "isSupportOffScreenRendering") {
        isSupportOffScreenRendering_ = true;
    } else if (element == "concurrentUser") {
        Rosen::ScreenSceneConfig::SetConcurrentUserState(true);
        OHOS::system::SetParameter("persist.dms.concurrentuser", "true");
    } else if (element == "enableRog") {
        enableRog_ = true;
    }
}

void SceneConfigStub::SetNumbers(const std::string& element, const std::vector<int>& numbers)
{
    intNumbersConfig_[element] = numbers;
}

void SceneConfigStub::SetString(const std::string& element, const std::string& text)
{
    stringConfig_[element] = text;
}

void SceneConfigStub::SetStringList(const std::string& element, const std::vector<std::string>& texts)
{
    stringListConfig_[element] = texts;
}

void SceneConfigStub::AddDisplay(const Rosen::DisplayConfig& display)
{
    displaysConfigs_.push_back(display);
}

void SceneConfigStub::AddPhysicalResolution(Rosen::FoldDisplayMode mode, uint32_t width, uint32_t height)
{
    Rosen::DisplayPhysicalResolution resolution;
    resolution.foldDisplayMode_ = mode;
    resolution.physicalWidth_ = width;
    resolution.physicalHeight_ = height;
    displayPhysicalResolution_.push_back(resolution);
}

void SceneConfigStub::SetRogResolutionSize(uint32_t width, uint32_t height)
{
    rogResolution_.width = width;
    rogResolution_.height = height;
}

void SceneConfigStub::SetScrollableParam(Rosen::FoldDisplayMode mode, const std::string& velocityScale,
    const std::string& friction)
{
    Rosen::ScrollableParam param;
    param.velocityScale_ = velocityScale;
    param.friction_ = friction;
    scrollableParams_[mode] = param;
}

void SceneConfigStub::SetCutoutBoundary(const std::string& svgPath, const Rosen::DMRect& boundary)
{
    cutoutBoundaries_[svgPath] = boundary;
}

const std::map<std::string, bool>& SceneConfigStub::EnableConfig() const
{
    return enableConfig_;
}

const std::map<std::string, std::vector<int>>& SceneConfigStub::IntNumbersConfig() const
{
    return intNumbersConfig_;
}

const std::map<std::string, std::string>& SceneConfigStub::StringConfig() const
{
    return stringConfig_;
}

const std::map<std::string, std::vector<std::string>>& SceneConfigStub::StringListConfig() const
{
    return stringListConfig_;
}

const std::vector<Rosen::DisplayConfig>& SceneConfigStub::DisplaysConfigs() const
{
    return displaysConfigs_;
}
} // namespace OHOS::DmsHostTest
