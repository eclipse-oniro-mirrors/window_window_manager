/*
 * Copyright (c) 2023 Huawei Device Co., Ltd.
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

#include "interfaces/include/ws_common.h"
#include "session/container/include/zidl/session_stage_interface.h"
#include "session/host/include/session.h"
#include <gmock/gmock.h>

namespace OHOS {
namespace Rosen {
class SessionMocker : public Session {
public:
    SessionMocker(const SessionInfo& info) : Session(info) {}
    ~SessionMocker() {}
    MOCK_METHOD9(Connect, WSError(const sptr<ISessionStage>& sessionStage,
        const sptr<IWindowEventChannel>& eventChannel, uint64_t nodeId,
        SystemSessionConfig& systemConfig, sptr<IRemoteObject>& renderSession,
        std::shared_ptr<RSSurfaceNode>& surfaceNode, sptr<WindowSessionProperty> property,
        sptr<IRemoteObject> token, const std::string& identityToken));
    MOCK_METHOD10(CreateAndConnectSpecificSession, WSErrorResult(const sptr<ISessionStage>& sessionStage,
        const sptr<IWindowEventChannel>& eventChannel, uint64_t nodeId,
        sptr<WindowSessionProperty> property, int32_t& persistentId, sptr<ISession>& session,
        SystemSessionConfig& systemConfig, sptr<IRemoteObject>& renderSession,
        std::shared_ptr<RSSurfaceNode>& surfaceNode, sptr<IRemoteObject> token));

    MOCK_METHOD4(
        Foreground, WSError(sptr<WindowSessionProperty> property, bool isFromClient, const std::string& identityToken,
        bool isAlreadyShown));
    MOCK_METHOD3(Background, WSError(bool isFromClient, const std::string& identityToken, bool isFromInnerkits));
    MOCK_METHOD3(Disconnect, WSError(bool isFromClient, const std::string& identityToken, bool isFromInnerkits));

    MOCK_METHOD5(UpdateSessionRect, WSError(const WSRect& rect, SizeChangeReason reason,
        bool isGlobal, bool isFromMoveToGlobal, MoveConfiguration moveConfiguration));
    MOCK_METHOD1(UpdateClientRect, WSError(const WSRect& rect));
    MOCK_METHOD(WSError, UpdateGlobalDisplayRectFromClient, (const WSRect& rect, SizeChangeReason reason), (override));

    MOCK_METHOD0(Recover, WSError(void));
    MOCK_METHOD0(Maximize, WSError(void));
    MOCK_METHOD1(PendingSessionActivation, WSError(const sptr<AAFwk::SessionInfo> info));
    MOCK_METHOD1(UpdateActiveStatus, WSError(bool isActive));
    MOCK_METHOD(WSError, OnSessionEvent, (SessionEvent event, const SessionEventParam& param), (override));
    MOCK_METHOD1(RequestSessionBack, WSError(bool needMoveToBackground));
    MOCK_METHOD0(RaiseToAppTop, WSError(void));
    MOCK_METHOD3(GetAvoidAreaByType, AvoidArea(AvoidAreaType type, const WSRect& rect, int32_t apiVersion));
    MOCK_METHOD1(GetAllAvoidAreas, WSError(std::map<AvoidAreaType, AvoidArea>& avoidAreas));
    MOCK_METHOD1(SetAspectRatio, WSError(float ratio));
    MOCK_METHOD1(ResetAspectRatio, WSError(float ratio));
    MOCK_METHOD1(OnNeedAvoid, WSError(bool status));
    MOCK_METHOD1(SetGlobalMaximizeMode, WSError(MaximizeMode mode));
    MOCK_METHOD1(NotifyExtensionTimeout, void(int32_t errorCode));
    MOCK_METHOD1(NotifyAttachedWindowsLimitsChanged, WSError(const WindowLimits& limits));
    MOCK_METHOD1(GetAppForceLandscapeConfig, WMError(AppForceLandscapeConfig& config));
    MOCK_METHOD1(SetDialogSessionBackGestureEnabled, WSError(bool isEnabled));
    MOCK_METHOD1(SetActive, WSError(bool active));
    MOCK_METHOD1(SyncSessionEvent, WSError(SessionEvent event));
    MOCK_METHOD(WSError, StartMoveWindow, (), (override));
    MOCK_METHOD(WMError, StartMovingWithOptions, (const StartMovingOptions& options), (override));
    MOCK_METHOD0(RemoveStartingWindow, WSError(void));
    MOCK_METHOD1(RemoveStartingWindow, WSError(std::string& errMsg));
    MOCK_METHOD1(GetGlobalMaximizeMode, WSError(MaximizeMode& mode));
    MOCK_METHOD2(UpdateSessionPropertyByAction, WMError(const sptr<WindowSessionProperty>& property,
        WSPropertyChangeAction action));
    MOCK_METHOD1(TransferExtensionData, int32_t(const AAFwk::WantParams& wantParams));
    MOCK_METHOD1(RaiseMainWindowAboveTarget, WSError(int32_t targetId));
    MOCK_METHOD(WSError, ProcessPointDownSession, (int32_t x, int32_t y), (override));
    MOCK_METHOD1(UpdateFloatingBall, WMError(const FloatingBallTemplateInfo& fbTemplateInfo));
    MOCK_CONST_METHOD2(ConvertGlobalRectToRelative, WSRect(const WSRect& globalRect, DisplayId targetDisplayId));
    void SetMockLayoutController(const sptr<LayoutController>& layoutController) { layoutController_ = layoutController; }
    MOCK_METHOD1(SetIsShowDecorInFreeMultiWindow, WSError(bool isShow));
    MOCK_METHOD(WSError, SetContentAspectRatio, (float ratio, bool isPersistent, bool needUpdateRect), (override));
    MOCK_METHOD1(GetGlobalScaledRect, WMError(Rect& globalScaledRect));
    MOCK_METHOD2(NotifyPageEnable, WSError(const std::string& action, const std::string& message));
    MOCK_METHOD0(NotifyFloatViewPrepareClose, void(void));
    MOCK_METHOD1(UpdateFloatView, WMError(const FloatViewTemplateInfo& fvTemplateInfo));
    MOCK_METHOD1(RestoreFloatViewMainWindow, WMError(const std::shared_ptr<AAFwk::WantParams>& wantParams));
    MOCK_METHOD1(GetSelectMode, WMError(SelectMode& selectMode));
    MOCK_METHOD1(NotifySplitRatioChanged, WMError(float newRatio));
    MOCK_METHOD(WSError, NotifyClientToUpdateRect,
        (const std::string& updateReason, std::optional<WSRect> updateRect,
         std::shared_ptr<RSTransaction> rsTransaction), (override));
    MOCK_METHOD(PreWindowProperty, PreCalcWindowProperty, (), (override));
};
} // namespace Rosen
} // namespace OHOS
