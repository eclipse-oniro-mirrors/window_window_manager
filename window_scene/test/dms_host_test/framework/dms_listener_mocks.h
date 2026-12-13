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
 * The listeners of DMS as gmock objects.
 *
 * DMS reports to two kinds of listeners, which live in other processes on a device: the client of
 * the SceneBoard (IScreenSessionManagerClient) and the agent of the display manager clients
 * (IDisplayManagerAgent). The test base registers one object of each kind with DMS, so a test
 * states what DMS must report as an expectation on the object:
 *
 *     EXPECT_CALL(SceneBoardClient(), OnScreenConnectionChanged(_, ScreenEvent::CONNECTED)).Times(1);
 *
 * The methods are the ones of the product interfaces. The list is the one of the unit test
 * framework of the device (window_scene/test/dms_unittest/dms_test_framework/dms_test_base.h).
 */

#ifndef DMS_HOST_TEST_FRAMEWORK_DMS_LISTENER_MOCKS_H
#define DMS_HOST_TEST_FRAMEWORK_DMS_LISTENER_MOCKS_H

#include <gmock/gmock.h>

#include <cstdint>
#include <initializer_list>
#include <ostream>
#include <utility>

#include "iremote_stub.h"
#include "screen_property.h"
#include "zidl/idisplay_manager_agent.h"
#include "zidl/screen_session_manager_client_interface.h"

namespace OHOS {
namespace Rosen {

class ScreenSessionManagerClientMock : public IRemoteStub<IScreenSessionManagerClient> {
public:
    MOCK_METHOD(void, SwitchUserCallback, (std::vector<int32_t> oldScbPids, int32_t currentScbPid), (override));
    MOCK_METHOD(void, OnScreenConnectionChanged, (SessionOption option, ScreenEvent screenEvent), (override));
    MOCK_METHOD(void, OnPropertyChanged,
                (ScreenId screenId, const ScreenProperty& property, ScreenPropertyChangeReason reason), (override));
    MOCK_METHOD(bool, OnFoldPropertyChange,
                (ScreenId screenId, const ScreenProperty& property, ScreenPropertyChangeReason reason,
                 FoldDisplayMode displayMode, ScreenProperty& midProperty),
                (override));
    MOCK_METHOD(void, OnPowerStatusChanged,
                (DisplayPowerEvent event, EventStatus status, PowerStateChangeReason reason), (override));
    MOCK_METHOD(void, OnSensorRotationChanged, (ScreenId screenId, float sensorRotation, bool isSwitchUser),
                (override));
    MOCK_METHOD(void, OnHoverStatusChanged, (ScreenId screenId, int32_t hoverStatus, bool needRotate), (override));
    MOCK_METHOD(void, OnScreenOrientationChanged, (ScreenId screenId, float screenOrientation), (override));
    MOCK_METHOD(void, OnScreenOrientationChangedWithOptions, (ScreenId screenId,
        float screenOrientation, const OrientationOptions& options), (override));
    MOCK_METHOD(void, OnScreenRotationLockedChanged, (ScreenId screenId, bool isLocked), (override));
    MOCK_METHOD(void, OnScreenExtendChanged, (ScreenId mainScreenId, ScreenId extendScreenId), (override));
    MOCK_METHOD(void, OnSuperFoldStatusChanged, (ScreenId screenId, SuperFoldStatus superFoldStatus), (override));
    MOCK_METHOD(void, OnSecondaryReflexionChanged, (ScreenId screenId, bool isSecondaryReflexion), (override));
    MOCK_METHOD(void, OnBeforeScreenPropertyChanged, (FoldStatus foldStatus), (override));
    MOCK_METHOD(void, OnDisplayStateChanged,
                (DisplayId defaultDisplayId, sptr<DisplayInfo> displayInfo,
                 (const std::map<DisplayId, sptr<DisplayInfo>>&)displayInfoMap, DisplayStateChangeType type),
                (override));
    MOCK_METHOD(void, OnScreenshot, (DisplayId displayId), (override));
    MOCK_METHOD(void, OnImmersiveStateChanged, (ScreenId screenId, bool& immersive), (override));
    MOCK_METHOD(void, SetDisplayNodeScreenId, (ScreenId screenId, ScreenId displayNodeScreenId), (override));
    MOCK_METHOD(void, OnGetSurfaceNodeIdsFromMissionIdsChanged,
                (std::vector<uint64_t> & missionIds, std::vector<uint64_t>& surfaceNodeIds,
                 const std::vector<uint32_t>& needWindowTypeList, bool isNeedForceCheck),
                (override));
    MOCK_METHOD(void, OnSetSurfaceNodeIdsChanged, (DisplayId displayId, const std::vector<uint64_t>& surfaceNodeIds),
                (override));
    MOCK_METHOD(void, OnVirtualScreenDisconnected, (DisplayId displayId), (override));
    MOCK_METHOD(void, OnUpdateFoldDisplayMode, (FoldDisplayMode displayMode), (override));
    MOCK_METHOD(void, SetVirtualPixelRatioSystem, (ScreenId screenId, float virtualPixelRatio), (override));
    MOCK_METHOD(void, OnFoldStatusChangedReportUE, (const std::vector<std::string>& screenFoldInfo), (override));
    MOCK_METHOD(void, ScreenCaptureNotify, (ScreenId mainScreenId, int32_t uid, const std::string& clientName,
        uint32_t tokenId, const std::vector<std::string>& permissions), (override));
    MOCK_METHOD(void, OnCameraBackSelfieChanged, (ScreenId screenId, bool isCameraBackSelfie), (override));
    MOCK_METHOD(void, OnExtendScreenConnectStatusChanged,
                (ScreenId screenId, ExtendScreenConnectStatus extendScreenConnectStatus), (override));
    MOCK_METHOD(bool, OnExtendDisplayNodeChange, (ScreenId mainScreenId, ScreenId extendScreenId), (override));
    MOCK_METHOD(bool, OnCreateScreenSessionOnly,
                (ScreenId screenId, ScreenId rsId, const std::string& name, sptr<IRemoteObject> renderSession,
                bool isExtend), (override));
    MOCK_METHOD(bool, OnMainDisplayNodeChange, (ScreenId mainScreenId, ScreenId extendScreenId, ScreenId extendRSId),
                (override));
    MOCK_METHOD(void, SetScreenCombination,
                (ScreenId mainScreenId, ScreenId extendScreenId, ScreenCombination extendCombination), (override));
    MOCK_METHOD(std::string, OnDumperClientScreenSessions, (), (override));
    MOCK_METHOD(void, OnScreenModeChanged, (ScreenModeChangeEvent screenModeChangeEvent), (override));
    MOCK_METHOD(void, OnAnimationFinish, (), (override));
    MOCK_METHOD(void, SetInternalClipToBounds, (ScreenId screenId, bool clipToBounds), (override));
    MOCK_METHOD(void, OnTentModeChange, (TentMode tentMode), (override));
    MOCK_METHOD(void, OnTransRSEvent, (const sptr<RSEventDataBase>& param), (override));
    MOCK_METHOD(void, SetDisplayNodeRSScreenId, (ScreenId screenId, ScreenId rsScreenId), (override));
    MOCK_METHOD(void, OnScreenClosedStateChange, (ScreenClosedState screenClosedState), (override));
    MOCK_METHOD(WSError, OnRegisterSessionSurfaceListenerChanged,
                (const sptr<ISessionSurfaceListener>& listener, const std::vector<int32_t>& persistentIdList),
                (override));
    MOCK_METHOD(WSError, OnUnregisterSessionSurfaceListenerChanged,
                (const sptr<ISessionSurfaceListener>& listener), (override));
};

class DisplayManagerAgentMock : public IRemoteStub<IDisplayManagerAgent> {
public:
    MOCK_METHOD(void, NotifyDisplayPowerEvent, (DisplayPowerEvent event, EventStatus status), (override));
    MOCK_METHOD(void, NotifySpecifiedDisplayPowerEvent,
        (DisplayId displayId, DisplayPowerEvent event, EventStatus status), (override));
    MOCK_METHOD(void, NotifyDisplayStateChanged, (DisplayId id, DisplayState state), (override));
    MOCK_METHOD(void, NotifyDisplayStateChangedById, (DisplayId displayId, DisplayState state), (override));
    MOCK_METHOD(void, OnScreenConnect, (sptr<ScreenInfo> screenInfo), (override));
    MOCK_METHOD(void, OnScreenDisconnect, (ScreenId screenId), (override));
    MOCK_METHOD(void, OnScreenChange, (const sptr<ScreenInfo>& screenInfo, ScreenChangeEvent event), (override));
    MOCK_METHOD(void, OnScreenGroupChange,
                (const std::string& trigger, const std::vector<sptr<ScreenInfo>>& info, ScreenGroupChangeEvent event),
                (override));
    MOCK_METHOD(void, OnDisplayCreate, (sptr<DisplayInfo> info), (override));
    MOCK_METHOD(void, OnDisplayDestroy, (DisplayId displayId), (override));
    MOCK_METHOD(void, OnDisplayChange, (sptr<DisplayInfo> info, DisplayChangeEvent event), (override));
    MOCK_METHOD(void, OnScreenshot, (sptr<ScreenshotInfo> info), (override));
    MOCK_METHOD(void, NotifyPrivateWindowStateChanged, (bool hasPrivate), (override));
    MOCK_METHOD(void, NotifyPrivateStateWindowListChanged, (DisplayId id, std::vector<std::string> privacyWindowList),
                (override));
    MOCK_METHOD(void, NotifyFoldStatusChanged, (FoldStatus status), (override));
    MOCK_METHOD(void, NotifyFoldAngleChanged, (std::vector<float> foldAngles), (override));
    MOCK_METHOD(void, NotifyCaptureStatusChanged, (bool isCapture), (override));
    MOCK_METHOD(void, NotifyDisplayChangeInfoChanged, (const sptr<DisplayChangeInfo>& info), (override));
    MOCK_METHOD(void, NotifyDisplayModeChanged, (FoldDisplayMode mode), (override));
    MOCK_METHOD(void, NotifyAvailableAreaChanged, (DMRect rect, DisplayId displayId), (override));
    MOCK_METHOD(void, NotifyScreenMagneticStateChanged, (bool isMagneticState), (override));
    MOCK_METHOD(void, NotifyScreenModeChange, (const std::vector<sptr<ScreenInfo>>& screenInfos), (override));
    MOCK_METHOD(void, NotifyAbnormalScreenConnectChange, (ScreenId screenId), (override));
    MOCK_METHOD(void, NotifyBrightnessInfoChanged, (ScreenId screenId, const ScreenBrightnessInfo& info), (override));
    MOCK_METHOD(void, OnDisplayAttributeChange,
                (sptr<DisplayInfo> displayInfo, const std::vector<std::string>& attributes), (override));
    MOCK_METHOD(void, NotifyRecordingDisplayChanged, (const std::vector<DisplayId>& displayIds), (override));
    MOCK_METHOD(void, NotifyTentModeChanged, (TentMode tentMode), (override));
};

// Shows the value by name in the message of a failed expectation, instead of the bytes of a value
// of a type that GoogleTest does not know.
inline void PrintTo(ScreenEvent event, std::ostream* os)
{
    *os << "ScreenEvent(" << static_cast<int>(event) << ")";
}

// Shows a value of an enumeration of the fold device by the name of its enumerator, for example
// "FoldDisplayMode::MAIN". A value that has no name in the list shows its number.
template <typename T>
void PrintEnumValue(const char* type, const std::initializer_list<std::pair<T, const char*>>& names, T value,
    std::ostream* os)
{
    *os << type;
    for (const auto& name : names) {
        if (name.first == value) {
            *os << "::" << name.second;
            return;
        }
    }
    *os << '(' << static_cast<uint64_t>(value) << ')';
}

inline void PrintTo(FoldStatus status, std::ostream* os)
{
    PrintEnumValue("FoldStatus",
        { { FoldStatus::UNKNOWN, "UNKNOWN" }, { FoldStatus::EXPAND, "EXPAND" }, { FoldStatus::FOLDED, "FOLDED" },
            { FoldStatus::HALF_FOLD, "HALF_FOLD" },
            { FoldStatus::FOLD_STATE_EXPAND_WITH_SECOND_EXPAND, "FOLD_STATE_EXPAND_WITH_SECOND_EXPAND" },
            { FoldStatus::FOLD_STATE_EXPAND_WITH_SECOND_HALF_FOLDED, "FOLD_STATE_EXPAND_WITH_SECOND_HALF_FOLDED" },
            { FoldStatus::FOLD_STATE_FOLDED_WITH_SECOND_EXPAND, "FOLD_STATE_FOLDED_WITH_SECOND_EXPAND" },
            { FoldStatus::FOLD_STATE_FOLDED_WITH_SECOND_HALF_FOLDED, "FOLD_STATE_FOLDED_WITH_SECOND_HALF_FOLDED" },
            { FoldStatus::FOLD_STATE_HALF_FOLDED_WITH_SECOND_EXPAND, "FOLD_STATE_HALF_FOLDED_WITH_SECOND_EXPAND" },
            { FoldStatus::FOLD_STATE_HALF_FOLDED_WITH_SECOND_HALF_FOLDED,
                "FOLD_STATE_HALF_FOLDED_WITH_SECOND_HALF_FOLDED" } },
        status, os);
}

inline void PrintTo(FoldDisplayMode mode, std::ostream* os)
{
    PrintEnumValue("FoldDisplayMode",
        { { FoldDisplayMode::UNKNOWN, "UNKNOWN" }, { FoldDisplayMode::FULL, "FULL" },
            { FoldDisplayMode::MAIN, "MAIN" }, { FoldDisplayMode::SUB, "SUB" },
            { FoldDisplayMode::COORDINATION, "COORDINATION" }, { FoldDisplayMode::GLOBAL_FULL, "GLOBAL_FULL" },
            { FoldDisplayMode::V_MAIN, "V_MAIN" }, { FoldDisplayMode::N_MAIN, "N_MAIN" },
            { FoldDisplayMode::L_FULL, "L_FULL" } },
        mode, os);
}

inline void PrintTo(SuperFoldStatus status, std::ostream* os)
{
    PrintEnumValue("SuperFoldStatus",
        { { SuperFoldStatus::UNKNOWN, "UNKNOWN" }, { SuperFoldStatus::FOLDED, "FOLDED" },
            { SuperFoldStatus::HALF_FOLDED, "HALF_FOLDED" }, { SuperFoldStatus::EXPANDED, "EXPANDED" },
            { SuperFoldStatus::KEYBOARD, "KEYBOARD" } },
        status, os);
}

inline void PrintTo(TentMode mode, std::ostream* os)
{
    PrintEnumValue("TentMode",
        { { TentMode::UNKNOWN, "UNKNOWN" }, { TentMode::TENT_MODE, "TENT_MODE" }, { TentMode::HOVER, "HOVER" },
            { TentMode::TENT_MODE_MAX, "TENT_MODE_MAX" } },
        mode, os);
}

inline void PrintTo(ScreenPropertyChangeReason reason, std::ostream* os)
{
    PrintEnumValue("ScreenPropertyChangeReason",
        { { ScreenPropertyChangeReason::UNDEFINED, "UNDEFINED" },
            { ScreenPropertyChangeReason::ROTATION, "ROTATION" },
            { ScreenPropertyChangeReason::CHANGE_MODE, "CHANGE_MODE" },
            { ScreenPropertyChangeReason::FOLD_SCREEN_EXPAND, "FOLD_SCREEN_EXPAND" },
            { ScreenPropertyChangeReason::SCREEN_CONNECT, "SCREEN_CONNECT" },
            { ScreenPropertyChangeReason::SCREEN_DISCONNECT, "SCREEN_DISCONNECT" },
            { ScreenPropertyChangeReason::FOLD_SCREEN_FOLDING, "FOLD_SCREEN_FOLDING" },
            { ScreenPropertyChangeReason::VIRTUAL_SCREEN_RESIZE, "VIRTUAL_SCREEN_RESIZE" },
            { ScreenPropertyChangeReason::RELATIVE_POSITION_CHANGE, "RELATIVE_POSITION_CHANGE" },
            { ScreenPropertyChangeReason::SUPER_FOLD_STATUS_CHANGE, "SUPER_FOLD_STATUS_CHANGE" },
            { ScreenPropertyChangeReason::VIRTUAL_PIXEL_RATIO_CHANGE, "VIRTUAL_PIXEL_RATIO_CHANGE" },
            { ScreenPropertyChangeReason::ACCESS_INFO_CHANGE, "ACCESS_INFO_CHANGE" },
            { ScreenPropertyChangeReason::FOLD_SCREEN_EXPAND_SWITCH_USER, "FOLD_SCREEN_EXPAND_SWITCH_USER" },
            { ScreenPropertyChangeReason::FOLD_SCREEN_FOLDING_SWITCH_USER, "FOLD_SCREEN_FOLDING_SWITCH_USER" },
            { ScreenPropertyChangeReason::SCREEN_MODE_CHANGE, "SCREEN_MODE_CHANGE" },
            { ScreenPropertyChangeReason::ACTIVE_MODE_CHANGE, "ACTIVE_MODE_CHANGE" },
            { ScreenPropertyChangeReason::RESOLUTION_EFFECT_CHANGE, "RESOLUTION_EFFECT_CHANGE" },
            { ScreenPropertyChangeReason::SYNC_ClIENT_SCREEN_PROPERTY_ONLY, "SYNC_ClIENT_SCREEN_PROPERTY_ONLY" },
            { ScreenPropertyChangeReason::SUPER_OUTER_ONLY, "SUPER_OUTER_ONLY" } },
        reason, os);
}

} // namespace Rosen
} // namespace OHOS

#endif // DMS_HOST_TEST_FRAMEWORK_DMS_LISTENER_MOCKS_H
