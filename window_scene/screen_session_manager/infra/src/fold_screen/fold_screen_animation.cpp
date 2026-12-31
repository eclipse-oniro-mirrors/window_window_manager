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
 
#include "fold_screen_animation.h"
#include "screen_session_manager.h"
#include "product_config.h"
#include "product_ext_wrapper.h"
#include "fold_screen_base_policy.h"
#ifdef POWER_MANAGER_ENABLE
#include <power_mgr_client.h>
#endif
 
namespace OHOS::Rosen::DMS {
namespace {
const ScreenId SCREEN_ID_FULL = 0;
const ScreenId SCREEN_ID_MAIN = 5;
}
FoldScreenAnimation &FoldScreenAnimation::GetInstance()
{
    static std::mutex singletonMutex_;
    static FoldScreenAnimation *instance_ = nullptr;
    if (instance_ == nullptr) {
        std::lock_guard<std::mutex> lock(singletonMutex_);
        if (instance_ == nullptr) {
            TLOGI(WmsLogTag::DMS, "[DMS_ANIM]init animation from ext");
            instance_ = ProductExtWrapper::GetExtInstance<FoldScreenAnimation>("GetFoldScreenAnimation");
        }
        if (instance_ == nullptr) {
            TLOGI(WmsLogTag::DMS, "[DMS_ANIM]init FoldScreenAnimation.");
            instance_ = new FoldScreenAnimation();
        }
    }
    return *instance_;
}
 
bool FoldScreenAnimation::IsAnimationRunning()
{
    return isAnimationRunning_;
}
 
bool FoldScreenAnimation::IsAnimationAllowed()
{
    if (!PowerMgr::PowerMgrClient::GetInstance().IsFoldScreenOn()) {
        TLOGI(WmsLogTag::DMS, "[DMS_ANIM]screen off, do not play animation.");
        return false;
    }

    DMError err = ScreenSessionManager::GetInstance().CanEnterCoordination();
    if (err != DMError::DM_OK) {
        TLOGW(WmsLogTag::DMS, "[DMS_ANIM]can not enter coordination :%{public}d.", err);
        return false;
    }
 
    if (FoldScreenBasePolicy::GetInstance().GetScreenDisplayMode() == FoldDisplayMode::COORDINATION) {
        TLOGW(WmsLogTag::DMS, "[DMS_ANIM]current display mode is coordination.");
        return false;
    }

    bool ret = ScreenSessionManager::GetInstance().CanAnimateScreenFold();
    TLOGI(WmsLogTag::DMS, "[DMS_ANIM]play animation:%{public}d.", ret);
    return ret;
}
sptr<ScreenSession> FoldScreenAnimation::GetScreenSession(DisplayId displayId)
{
    return ScreenSessionManager::GetInstance().GetScreenSession(displayId);
}
bool FoldScreenAnimation::ChangeDisplayMode()
{
    auto screenSession = ScreenSessionManager::GetInstance().GetScreenSession(SCREEN_ID_FULL);
    FoldDisplayMode displayMode = screenSession->GetRSScreenId() ==
        SCREEN_ID_FULL ? FoldDisplayMode::MAIN : FoldDisplayMode::FULL;
    TLOGI(WmsLogTag::DMS, "[DMS_ANIM]targetDisplayMode:%{public}d.", displayMode);
    return FoldScreenBasePolicy::GetInstance().ChangeDisplayModeForAnimation(displayMode);
}
std::shared_ptr<RSDisplayNode> FoldScreenAnimation::CreateDisplayNode()
{
    auto screenSession = ScreenSessionManager::GetInstance().GetScreenSession(SCREEN_ID_FULL);
    ScreenId screenId = screenSession->GetRSScreenId() == SCREEN_ID_FULL ? SCREEN_ID_MAIN : SCREEN_ID_FULL;
    animScreenSession_ = ScreenSessionManager::GetInstance().CreateScreenSessionForAnim(screenId);
    if (animScreenSession_ == nullptr) {
        TLOGE(WmsLogTag::DMS, "[DMS_ANIM]create screen session for anim failed, screenId: %{public}" PRIu64,
            screenId);
        return nullptr;
    }
    return animScreenSession_->GetDisplayNode();
}
 
void FoldScreenAnimation::RecoverDisplayMode()
{
    TLOGI(WmsLogTag::DMS, "[DMS_ANIM]Finish dual-display animation.");
    FoldScreenBasePolicy::GetInstance().RecoverDisplayModeForAnim();
    animScreenSession_ = nullptr;
}
 
FoldDisplayMode FoldScreenAnimation::GetCurrentDisplayMode()
{
    return FoldScreenBasePolicy::GetInstance().GetCurrentDisplayMode();
}
 
FoldDisplayMode FoldScreenAnimation::GetDisplayModeByCurrentFoldStatus()
{
    return FoldScreenBasePolicy::GetInstance().GetModeMatchStatus();
}
}