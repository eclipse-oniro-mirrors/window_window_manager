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
 
#ifndef FOLD_SCREEN_ANIMATION_H
#define FOLD_SCREEN_ANIMATION_H
 
#include "fold_screen_common.h"
#include "session/screen/include/screen_property.h"
#include "session/screen/include/screen_session.h"
 
namespace OHOS::Rosen::DMS {
class FoldScreenAnimation {
public:
    static FoldScreenAnimation &GetInstance();
 
    virtual void NotifyFoldAngleChanged(const std::vector<float>& foldAngles) {}
    virtual void NotifyFoldStatusChanged(FoldStatus foldStatus) {}
    virtual void NotifyScreenPowerOnForExpand() {}
    virtual void ForceStopAnimation() {}
    virtual void NotifyFirstFrameCommit(uint64_t screenId, int64_t rsFirstFrameTime) {}
    bool IsAnimationRunning();
    sptr<ScreenSession> GetScreenSession(DisplayId displayId);
 
protected:
    FoldScreenAnimation() {}
    virtual ~FoldScreenAnimation() {}
 
    bool IsAnimationAllowed();
    bool ChangeDisplayMode();
    std::shared_ptr<RSDisplayNode> CreateDisplayNode();
    void RecoverDisplayMode();
    FoldDisplayMode GetCurrentDisplayMode();
    FoldDisplayMode GetDisplayModeByCurrentFoldStatus();
 
    std::mutex animationMutex_;
    bool isAnimationRunning_ = false;
    sptr<ScreenSession> animScreenSession_ = nullptr;
};
 
}
 
#endif