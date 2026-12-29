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
 * State behind the host implementations of the product units in this directory.
 *
 * A product unit comes here when its device implementation is a wrapper around something that does
 * not exist on the host: a library that is loaded with dlopen(), or libxml2 and Skia. The host
 * implementation keeps the functions and the semantics of the product unit, and what comes from
 * the outside is in the classes below, which the test fills. This file does not exist on the
 * device.
 */

#ifndef DMS_HOST_TEST_STUBS_REPLACED_REPLACED_STUBS_H
#define DMS_HOST_TEST_STUBS_REPLACED_REPLACED_STUBS_H

#include <map>
#include <string>
#include <utility>
#include <vector>

#include "cutout_info.h"
#include "dm_common.h"
#include "screen_edid_parse.h"
#include "screen_aod_plugin.h"
#include "screen_scene_config.h"
#include "screen_sensor_plugin.h"

namespace OHOS::DmsHostTest {

// State behind "screen_sensor_plugin.cpp". On the device the plugin loads libmotion_agent.z.so
// and forwards the subscribe calls to it. Here the callbacks stay in this class.
class MotionPluginStub {
public:
    static MotionPluginStub& Instance();

    // The plugin is loaded and every call succeeds, as at the start of a test.
    void Reset();

    // Whether the library exists. LoadMotionSensor() reports false while it does not.
    bool available = true;
    // What SubscribeCallback() and UnsubscribeCallback() report.
    bool subscribeResult = true;
    bool unsubscribeResult = true;

    // Test entry: reports a motion event to the callbacks that the product code has registered
    // for the motion type, in the order of their registration. Reports to a copy of each callback
    // so that a callback that unsubscribes itself is safe.
    void PostMotionEvent(int32_t motionType, const Rosen::MotionSensorEvent& event);

    // Test entry: reports a motion event that carries a status only, which is what the product
    // code reads.
    void PostMotionStatus(int32_t motionType, int32_t status);

    // How many callbacks the product code has registered for the motion type.
    size_t SubscriberCount(int32_t motionType) const;

    // The functions of the product unit that this class is the state of.
    friend bool ::OHOS::Rosen::LoadMotionSensor();
    friend void ::OHOS::Rosen::UnloadMotionSensor();
    friend bool ::OHOS::Rosen::SubscribeCallback(int32_t, Rosen::OnMotionChangedPtr);
    friend bool ::OHOS::Rosen::UnsubscribeCallback(int32_t, Rosen::OnMotionChangedPtr);

private:
    MotionPluginStub() = default;

    // Whether the library is loaded, which is what LoadMotionSensor() and UnloadMotionSensor() manage.
    bool loaded_ = false;

    std::multimap<int32_t, Rosen::OnMotionChangedPtr> subscribers_;
};

// State behind "screen_aod_plugin.cpp". On the device the plugin loads libaod_native.z.so.
class AodPluginStub {
public:
    static AodPluginStub& Instance();

    // The library is loaded, the screen is not in always-on display mode and no stop was requested.
    void Reset();

    // Whether the library exists. LoadAodLib() reports false while it does not.
    bool available = true;
    // Whether the screen is in always-on display mode. IsInAod() reports it while the library is
    // loaded.
    bool isInAod = false;

    // The status argument of every StopAod() call of the product code, in order.
    std::vector<int32_t> stopRequests;

    // The functions of the product unit that this class is the state of.
    friend bool ::OHOS::Rosen::LoadAodLib();
    friend void ::OHOS::Rosen::UnloadAodLib();
    friend bool ::OHOS::Rosen::IsInAod();
    friend bool ::OHOS::Rosen::StopAod(int32_t);

private:
    AodPluginStub() = default;

    // Whether the library is loaded, which is what LoadAodLib() and UnloadAodLib() manage.
    bool loaded_ = false;
};

// State behind "screen_edid_parse.cpp". On the device the unit asks RenderService for the EDID of
// a screen and libedid_parse.z.so extracts the fields of the EDID from the bytes.
class EdidPluginStub {
public:
    static EdidPluginStub& Instance();

    // The library exists and is not loaded, and no screen has an EDID, so GetEdid() reports false
    // for every screen until the product code loads the library.
    void Reset();

    // Whether the library exists. LoadEdidPlugin() reports false while it does not.
    bool available = true;

    // Test entry: what the EDID of a screen holds. The screen is the one that RenderService
    // knows by the id. GetEdid() reports these fields for the screen.
    void SetEdid(Rosen::ScreenId screenId, const Rosen::BaseEdid& edid);

    // The EDID of a screen, or nullptr when the screen has none.
    const Rosen::BaseEdid* EdidOf(Rosen::ScreenId screenId) const;

    // The functions of the product unit that this class is the state of.
    friend bool ::OHOS::Rosen::LoadEdidPlugin();
    friend void ::OHOS::Rosen::UnloadEdidPlugin();
    friend bool ::OHOS::Rosen::GetEdid(Rosen::ScreenId, Rosen::BaseEdid&);

private:
    EdidPluginStub() = default;

    std::map<Rosen::ScreenId, Rosen::BaseEdid> edids_;

    // Whether the library is loaded, which is what LoadEdidPlugin() and UnloadEdidPlugin() manage.
    bool loaded_ = false;
};

// State behind "screen_scene_config.cpp". On the device the unit reads the product configuration
// "display_manager_config.xml". Here the configuration is what the test puts into this class. The
// entry points take the name of the XML element, so a test reads like the configuration file:
// it calls `SetEnable("isWaterfallDisplay", true)` and `SetNumbers("dpi", { 480 })` on the
// instance of this class, as the configuration lists the element "isWaterfallDisplay" and the
// numbers of the element "dpi".
//
// An element that the test does not set is absent, which is what an element that the product
// configuration does not list means on the device.
class SceneConfigStub {
public:
    static SceneConfigStub& Instance();

    // The elements of the configuration that this repository ships for every product
    // ("resources/config/other/display_manager_config.xml"): dpi is 0. Nothing else is set.
    void Reset();

    // <element enable="true"/> or <element enable="false"/>. As on the device, the element decides
    // a property only when it is enabled:
    //   isWaterfallDisplay, isWaterfallAreaCompressionEnableWhenHorizontal, isSupportCapture,
    //   isSupportOffScreenRendering, concurrentUser, enableRog
    void SetEnable(const std::string& element, bool enabled);

    // <element>12 34 56</element>
    void SetNumbers(const std::string& element, const std::vector<int>& numbers);

    // <element>text</element>
    void SetString(const std::string& element, const std::string& text);

    // <element>text1 text2</element>. The attribute "packageName" of the element is not evaluated.
    void SetStringList(const std::string& element, const std::vector<std::string>& texts);

    // One <display> of <displays>.
    void AddDisplay(const Rosen::DisplayConfig& display);

    // One <physicalDisplayResolution displayMode="FOLD_DISPLAY_MODE_MAIN">1080:2340</...>
    void AddPhysicalResolution(Rosen::FoldDisplayMode mode, uint32_t width, uint32_t height);

    // <rogResolution>1080:2340</rogResolution>, the resolution that the product code offers for
    // resolution switching when RoG is enabled.
    void SetRogResolutionSize(uint32_t width, uint32_t height);

    // One <scrollableParam displayMode="FOLD_DISPLAY_MODE_FULL">0.25:0.003</...>
    void SetScrollableParam(Rosen::FoldDisplayMode mode, const std::string& velocityScale,
        const std::string& friction);

    // Test entry: the boundary of a cutout, for the SVG path that names it. The product
    // configuration gives the path of a cutout as an SVG path string, and the device computes the
    // boundary of the path with Skia. A path without a boundary computes to an empty rectangle,
    // which is what a path that Skia cannot parse gives on the device.
    void SetCutoutBoundary(const std::string& svgPath, const Rosen::DMRect& boundary);

    // The element values, as the product code reads them.
    const std::map<std::string, bool>& EnableConfig() const;
    const std::map<std::string, std::vector<int>>& IntNumbersConfig() const;
    const std::map<std::string, std::string>& StringConfig() const;
    const std::map<std::string, std::vector<std::string>>& StringListConfig() const;
    const std::vector<Rosen::DisplayConfig>& DisplaysConfigs() const;

private:
    SceneConfigStub() = default;

    // Used by the host implementation of the product unit, which is a friend of this class.
    static Rosen::DMRect BoundaryOf(const std::string& svgPath);
    static const std::vector<int>* NumbersOf(const std::string& element);

    std::map<std::string, bool> enableConfig_;
    std::map<std::string, std::vector<int>> intNumbersConfig_;
    std::map<std::string, std::string> stringConfig_;
    std::map<std::string, std::vector<std::string>> stringListConfig_;
    std::vector<Rosen::DisplayConfig> displaysConfigs_;
    std::vector<Rosen::DisplayPhysicalResolution> displayPhysicalResolution_;
    std::map<Rosen::FoldDisplayMode, Rosen::ScrollableParam> scrollableParams_;
    std::map<std::string, Rosen::DMRect> cutoutBoundaries_;

    // The properties that an enabled element sets. They keep the names of the product unit.
    bool isWaterfallDisplay_ = false;
    bool isScreenCompressionEnableInLandscape_ = false;
    bool isSupportCapture_ = false;
    bool isSupportOffScreenRendering_ = false;
    bool enableRog_ = false;
    uint32_t curvedAreaInLandscape_ = 0;

    // The state that the product unit keeps between its calls.
    std::map<uint64_t, std::vector<Rosen::DMRect>> defaultCutoutBoundaryRectMap_;
    std::map<uint64_t, std::vector<Rosen::DMRect>> cutoutBoundaryRectMap_;
    std::vector<Rosen::DMRect> subCutoutBoundaryRect_;
    int32_t rogDpi_ = 0;
    uint32_t rogMode_ = 0;
    Rosen::RogResolution rogResolution_ = { false, true, 0, 0, 0, 0 };

    friend class ::OHOS::Rosen::ScreenSceneConfig;
};

} // namespace OHOS::DmsHostTest

#endif // DMS_HOST_TEST_STUBS_REPLACED_REPLACED_STUBS_H
