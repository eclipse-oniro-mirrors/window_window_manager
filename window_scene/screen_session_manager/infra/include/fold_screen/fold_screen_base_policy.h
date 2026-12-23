/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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

#ifndef OHOS_ROSEN_WINDOW_SCENE_FOLD_SCREEN_BASE_POLICY_H
#define OHOS_ROSEN_WINDOW_SCENE_FOLD_SCREEN_BASE_POLICY_H

#include <atomic>
#include <mutex>

#include "dm_common.h"
#include "session/screen/include/screen_property.h"
#include "common/include/task_scheduler.h"
#include "session/screen/include/screen_session.h"
#include "fold_screen_controller/fold_screen_policy.h"
#include "fold_screen_info.h"

namespace OHOS::Rosen::DMS {
namespace {
    static const uint32_t FOLD_TASK_NUM = 4;
    static const uint32_t FOLD_TASK_NUM_ONBOOTANIMATION = 1;
}
class FoldScreenBasePolicy {
public:
    static FoldScreenBasePolicy& GetInstance();
    virtual ScreenId GetCurrentScreenId();
    virtual Drawing::Rect GetScreenSnapshotRect();
    // closed source not depend on open source
    void NotifyDisplayModeChanged(FoldDisplayMode displayMode);
    void SwitchScrollParam(FoldDisplayMode displayMode);
    bool IsInRecoveryProcess();
    void HandlePowerStateChange(ScreenPowerEvent event, const std::function<void()>& func);
    std::shared_ptr<TaskScheduler> GetScreenPowerTaskScheduler();
    std::vector<DisplayPhysicalResolution> GetAllDisplayPhysicalConfig();
    ScreenProperty GetPhyScreenProperty(ScreenId screenId);
    void SetTpFeatureConfig(int32_t tpType, const std::string& tpConfig, bool isDefaultConfigType = true);
    bool TryToCancelScreenOff();
    bool IsFoldScreenOn();
    void NotifyScreenSwitched();
    sptr<ScreenSession> GetScreenSession(ScreenId screenId) const;
    uint32_t SetScreenActiveRect(ScreenId id, const Rect& activeRect);
    void WakeupDeviceAsync();
    void NotifyDisplayChanged(const sptr<DisplayInfo>& displayInfo, DisplayChangeEvent event);
    // end

    void ClearState();
    FoldDisplayMode GetScreenDisplayMode();
    FoldDisplayMode GetCurrentDisplayMode() const;
    virtual FoldStatus GetFoldStatus();
    void SetFoldStatus(FoldStatus foldStatus);
    std::chrono::steady_clock::time_point GetStartTimePoint();
    bool GetIsFirstFrameCommitReported();
    void SetIsFirstFrameCommitReported(bool isFirstFrameCommitReported);

    // Avoid fold to expand process queues public interface
    virtual bool GetModeChangeRunningStatus();
    virtual void SetSecondaryDisplayModeChangeStatus(bool status){};
    bool GetdisplayModeRunningStatus();
    FoldDisplayMode GetLastCacheDisplayMode();
    virtual const std::map<FoldDisplayMode, RRect>& GetScreenActiveModeRectMap()
    {
        return screenActiveModeRectMap_;
    };

    // tentMode
    void ChangeOnTentMode(FoldStatus currentState);
    void ChangeOffTentMode();
    // coordinationMode
    void ChangeScreenDisplayModeToCoordination();
    void CloseCoordinationScreen();
    void ExitCoordination();
    void NotifyRefreshRateEvent(bool isEventStatus);
    void AddOrRemoveDisplayNodeToTree(ScreenId screenId, int32_t command);
    // report
    void ReportFoldDisplayModeChange(FoldDisplayMode displayMode);
    void ReportFoldStatusChangeBegin(int32_t offScreen, int32_t onScreen);
    // bootAnimation
    void SetOnBootAnimation(bool onBootAnimation);
    void RecoverWhenBootAnimationExit();
    void UpdateForPhyScreenPropertyChange();
    void ChangeScreenDisplayModeToMainOnBootAnimation(sptr<ScreenSession> screenSession);
    void ChangeScreenDisplayModeToFullOnBootAnimation(sptr<ScreenSession> screenSession);
    virtual void SetIsClearingBootAnimation(bool isClearingBootAnimation);
    virtual void BootAnimationFinishPowerInit() {};
    //fold or expand
    bool CheckDisplayModeChange(FoldDisplayMode& displayMode,
        DisplayModeChangeReason reason = DisplayModeChangeReason::DEFAULT, bool isForce = false);
    virtual void ChangeScreenDisplayMode(FoldDisplayMode displayMode,
        DisplayModeChangeReason reason = DisplayModeChangeReason::DEFAULT, bool isForce = false);
    void SendSensorResult(FoldStatus foldStatus);
    void UpdateDeviceStatus(FoldDisplayMode displayMode);
    virtual void ChangeScreenDisplayModeInner(FoldDisplayMode displayMode, DisplayModeChangeReason reason);
    void ChangeScreenDisplayModeToMain(sptr<ScreenSession> screenSession,
        DisplayModeChangeReason reason = DisplayModeChangeReason::DEFAULT);
    void ChangeScreenDisplayModeToFull(sptr<ScreenSession> screenSession,
        DisplayModeChangeReason reason = DisplayModeChangeReason::DEFAULT);
    void ChangeScreenDisplayModeToMainWhenFoldScreenOn(sptr<ScreenSession> screenSession);
    void ChangeScreenDisplayModeToMainWhenFoldScreenOff(sptr<ScreenSession> screenSession);
    void ChangeScreenDisplayModeToFullWhenFoldScreenOn(sptr<ScreenSession> screenSession);
    void ChangeScreenDisplayModeToFullWhenFoldScreenOff(sptr<ScreenSession> screenSession,
        DisplayModeChangeReason reason);
    void ChangeScreenDisplayModePower(ScreenId screenId, ScreenPowerStatus screenPowerStatus);
    void SendPropertyChangeResult(sptr<ScreenSession> screenSession, ScreenId screenId,
        ScreenPropertyChangeReason reason);
    void SendPropertyChangeResult(sptr<ScreenSession> screenSession, ScreenId screenId,
        ScreenPropertyChangeReason reason, ScreenProperty& screenProperty);
    void SetdisplayModeChangeStatus(bool status, bool isOnBootAnimation = false);
    void SetdisplayModeChangeStatusCount(bool status, uint32_t count);
    // common
    void LockDisplayStatus(bool locked);
    virtual FoldDisplayMode GetModeMatchStatus();
    // FoldCreaseRegion
    sptr<FoldCreaseRegion> GetCurrentFoldCreaseRegion();
    FoldCreaseRegion GetLiveCreaseRegion() const;
    void GetAllCreaseRegion(std::vector<FoldCreaseRegionItem>& foldCreaseRegionItems) const;
    // Lock target fold status
    // Declare as virtual only for use in MockFoldScreenPolicy class
    virtual FoldDisplayMode GetModeMatchStatus(FoldStatus targetFoldStatus);
    virtual const std::unordered_set<FoldStatus>& GetSupportedFoldStates() const;
    virtual bool GetPhysicalFoldLockFlag() const;
    virtual FoldStatus GetForcedFoldStatus() const;
    virtual DMError SetFoldStatusAndLockControl(bool isLocked, FoldStatus targetFoldStatus = FoldStatus::UNKNOWN);
    virtual void SetFoldLockFlagAndFoldStatus(bool physicalFoldLockFlag, FoldStatus targetFoldStatus);
    virtual FoldStatus GetPhysicalFoldStatus();
    virtual bool IsFoldStatusSupported(const std::unordered_set<FoldStatus>& supportedFoldStates,
        FoldStatus targetFoldStatus) const;
    virtual void SetMainScreenRegion(DMRect& mainScreenRegion) {};
    void SetCurrentDisplayMode(FoldDisplayMode mode);
    virtual void ChangeScreenPowerOnFold(const std::vector<std::pair<ScreenId,
        ScreenPowerStatus>>& screenPowerTaskList);
    virtual float GetSpecialVirtualPixelRatio();
    void SetHoverBlockList(const std::vector<std::string>& hoverBlockList);
    bool IsHoverBlockApp();
    bool IsHoverBlockPid(const int32_t agentPid);
    bool GetLockDisplayStatus() const;
    virtual void PowerkeySetScreenActiveRect() {};
    virtual bool CheckBackSelfNeedChange(FoldDisplayMode displayMode) {return true;};
    void SetBackSelf(bool isBackSelf);
    bool GetBackSelf();
    const std::map<FoldDisplayMode, RRect>& GetScreenActiveModeRectMap() const;
    void SetDeviceStatusAndParam(uint32_t deviceStatus);
    bool ChangeDisplayModeForAnimation(FoldDisplayMode targetDisplayMode);
    void ExitAnimDualDisplay();
    bool EnableDualDisplayAnim();
    void RecoverDisplayModeForAnim();
    void NotifyFirstFrameCommit(uint64_t screenId, int64_t rsFirstFrameTime);

protected:
    FoldScreenBasePolicy();
    virtual ~FoldScreenBasePolicy();

    virtual void PreProcessTP() {};
    void SwitchToAnimDualDisplay(FoldDisplayMode targetDisplayMode);
    void AnimDualDisplayToMain();
    void AnimDualDisplayToFull();
    void FullToAnimDualDisplay(const sptr<ScreenSession>& screenSession,
        FoldDisplayMode targetDisplayMode);
    void MainToAnimDualDisplay(const sptr<ScreenSession>& screenSession,
        FoldDisplayMode targetDisplayMode);

    // Avoid fold to expand process queues private variable
    std::atomic<int> pendingTask_{FOLD_TASK_NUM};
    std::atomic<bool> displayModeChangeRunning_ = false;
    std::atomic<FoldDisplayMode> lastCachedisplayMode_ = FoldDisplayMode::UNKNOWN;
    std::atomic<std::chrono::steady_clock::time_point> startTimePoint_ { std::chrono::steady_clock::now() };
    std::atomic<std::chrono::steady_clock::time_point> endTimePoint_ { std::chrono::steady_clock::now() };
    void SetLastCacheDisplayMode(FoldDisplayMode mode);
    int64_t getFoldingElapsedMs();

    std::atomic<bool> physicalFoldLockFlag_ = false;
    std::atomic<FoldStatus> forcedFoldStatus_ = FoldStatus::UNKNOWN;

    std::mutex coordinationMutex_;
    std::shared_ptr<TaskScheduler> screenPowerTaskScheduler_;

    ScreenId screenId_ { SCREEN_ID_INVALID };
    ScreenProperty screenProperty_;
    mutable std::recursive_mutex displayModeMutex_;
    mutable std::mutex liveCreaseRegionMutex_;
    mutable std::mutex hoverBlockListMutex_;
    mutable std::mutex displayBackSelfMutex_;
    FoldDisplayMode currentDisplayMode_ = FoldDisplayMode::UNKNOWN;
    FoldStatus currentFoldStatus_ = FoldStatus::UNKNOWN;
    FoldDisplayMode lastDisplayMode_ = FoldDisplayMode::UNKNOWN;
    FoldStatus lastFoldStatus_ = FoldStatus::UNKNOWN;
    sptr<FoldCreaseRegion> currentFoldCreaseRegion_ = nullptr;
    FoldCreaseRegion liveCreaseRegion_ = FoldCreaseRegion(0, {});
    bool lockDisplayStatus_ = false;
    bool onBootAnimation_ = false;
    std::atomic<bool> isClearingBootAnimation_ = false;
    bool isFirstFrameCommitReported_ = false;
    std::map<FoldDisplayMode, RRect> screenActiveModeRectMap_ = {};
    std::vector<uint32_t> screenParams_ = {};
    std::vector<std::string> hoverBlockList_ = {};
    bool isBackSelf_ = false;
    std::mutex dualDisplayMtx_;
    std::mutex waitDualDisplayReadyMtx_;
    bool enableDualDisplayAnim_ = false;

private:
    // Atomically claim the displayModeChangeRunning_ flag to close the TOCTOU window between
    // CheckDisplayModeChange and the actual dispatch. isForce takes over a running change.
    bool ClaimModeChangeRunning(bool isForce);
    // Releases the claimed running flag for paths that did not arm the async count-based lifecycle
    // (CLAIM hit but dispatch returned false: null screenSession, COORDINATION, invalid mode, or an
    // already-matched coordination exit). Symmetric counterpart to ClaimModeChangeRunning.
    void ReleaseModeChangeRunning();
    // Dispatches the per-mode work and reports whether it armed the async running-flag lifecycle
    // (i.e. reached a Set(true) via ToMain/ToFull). Returns false for COORDINATION, invalid mode,
    // or an already-matched coordination exit, so the caller can release the claimed running flag.
    bool DispatchDisplayMode(FoldDisplayMode displayMode, DisplayModeChangeReason reason,
        const sptr<ScreenSession>& screenSession, FoldDisplayMode currentMode);

    // Serializes the claim gate so the staleness check and takeover are atomic w.r.t. concurrent
    // claims; without it a force takeover can rip (or lose to) a fresh claim made mid-takeover.
    std::mutex modeChangeClaimMutex_;
};
} // namespace OHOS::Rosen
#endif //OHOS_ROSEN_WINDOW_SCENE_FOLD_SCREEN_BASE_POLICY_H