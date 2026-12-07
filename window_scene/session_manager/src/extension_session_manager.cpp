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

#include "session_manager/include/extension_session_manager.h"

#include <ability_manager_client.h>
#include <hitrace_meter.h>

#include "display_info.h"
#include "display_manager.h"
#include "singleton_container.h"

#include "session/host/include/extension_session.h"
#include "transaction/rs_interfaces.h"
#include "perform_reporter.h"

namespace OHOS::Rosen {
namespace {
constexpr HiviewDFX::HiLogLabel LABEL = { LOG_CORE, HILOG_DOMAIN_WINDOW, "ExtensionSessionManager" };
const std::string EXTENSION_SESSION_MANAGER_THREAD = "OS_ExtensionSessionManager";
constexpr const char* SET_UIEXTENSION_TRANSPARENT = "ohos.extra.param.key.setUIExtensionTransparent";
} // namespace

ExtensionSessionManager::ExtensionSessionManager()
{
    taskScheduler_ = std::make_shared<TaskScheduler>(EXTENSION_SESSION_MANAGER_THREAD);
}

WM_IMPLEMENT_SINGLE_INSTANCE(ExtensionSessionManager)

sptr<AAFwk::SessionInfo> ExtensionSessionManager::SetAbilitySessionInfo(const sptr<ExtensionSession>& extensionSession)
{
    if (extensionSession == nullptr) {
        TLOGE(WmsLogTag::WMS_UIEXT, "session is nullptr");
        return nullptr;
    }
    const auto& sessionInfo = extensionSession->GetSessionInfo();
    sptr<AAFwk::SessionInfo> abilitySessionInfo = sptr<AAFwk::SessionInfo>::MakeSptr();
    abilitySessionInfo->sessionToken = sptr<ISession>(extensionSession)->AsObject();
    abilitySessionInfo->persistentId = extensionSession->GetPersistentId();
    ExtensionSessionManager::UpdateAbilitySessionInfo(abilitySessionInfo, sessionInfo);

    return abilitySessionInfo;
}

void ExtensionSessionManager::UpdateAbilitySessionInfo(sptr<AAFwk::SessionInfo> abilitySessionInfo,
    const SessionInfo& sessionInfo)
{
    if (abilitySessionInfo == nullptr) {
        TLOGE(WmsLogTag::WMS_UIEXT, "abilitySessionInfo is nullptr");
        return;
    }
    abilitySessionInfo->callerToken = sessionInfo.callerToken_;
    abilitySessionInfo->parentToken = sessionInfo.rootToken_;
    abilitySessionInfo->realHostWindowId = sessionInfo.realParentId_;
    abilitySessionInfo->isAsyncModalBinding = sessionInfo.isAsyncModalBinding_;
    abilitySessionInfo->uiExtensionUsage = static_cast<AAFwk::UIExtensionUsage>(sessionInfo.uiExtensionUsage_);
    abilitySessionInfo->parentWindowType = sessionInfo.parentWindowType_;
    abilitySessionInfo->displayId = sessionInfo.config_.displayId_;
    abilitySessionInfo->density = sessionInfo.config_.density_;
    abilitySessionInfo->orientation = sessionInfo.config_.orientation_;
    abilitySessionInfo->dpiFollowStrategy = static_cast<uint32_t>(sessionInfo.config_.dpiFollowStrategy_);
    abilitySessionInfo->brandColorStr = sessionInfo.brandColorStr_;
    abilitySessionInfo->callerPersistentId = sessionInfo.callerPersistentId_;
    abilitySessionInfo->windowSceneId = sessionInfo.windowSceneId_;
    if (sessionInfo.want != nullptr) {
        abilitySessionInfo->want = sessionInfo.GetWantSafely();
    }
}

void ExtensionSessionManager::UpdateSessionInfo(SessionInfo& editSessionInfo, const SessionInfo& newSessionInfo)
{
    editSessionInfo.callerToken_ = newSessionInfo.callerToken_;
    editSessionInfo.rootToken_ = newSessionInfo.rootToken_;
    editSessionInfo.realParentId_ = newSessionInfo.realParentId_;
    editSessionInfo.parentWindowType_ = newSessionInfo.parentWindowType_;
    editSessionInfo.brandColorStr_ = newSessionInfo.brandColorStr_;
    editSessionInfo.callerPersistentId_ = newSessionInfo.callerPersistentId_;
    editSessionInfo.windowSceneId_ = newSessionInfo.windowSceneId_;
    editSessionInfo.config_.displayId_ = newSessionInfo.config_.displayId_;
    editSessionInfo.config_.density_ = newSessionInfo.config_.density_;
    editSessionInfo.config_.orientation_ = newSessionInfo.config_.orientation_;
}

float ExtensionSessionManager::GetSystemDensity(uint64_t displayId)
{
    float vpr = 1.0f;
    auto display = SingletonContainer::Get<DisplayManager>().GetDisplayById(displayId);
    if (display == nullptr) {
        TLOGE(WmsLogTag::WMS_UIEXT, "display is null");
        return vpr;
    }
    auto displayInfo = display->GetDisplayInfo();
    if (displayInfo == nullptr) {
        TLOGE(WmsLogTag::WMS_UIEXT, "displayInfo is null");
        return vpr;
    }
    return displayInfo->GetVirtualPixelRatio();
}

sptr<ExtensionSession> ExtensionSessionManager::RequestExtensionSession(const SessionInfo& sessionInfo)
{
    auto task = [this, newSessionInfo = sessionInfo]() mutable -> sptr<ExtensionSession> {
        HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "RequestExtensionSession");
        TLOGNI(WmsLogTag::WMS_UIEXT, "in");
        if (newSessionInfo.config_.dpiFollowStrategy_ == DpiFollowStrategy::NONE) {
            newSessionInfo.config_.density_ = GetSystemDensity(newSessionInfo.config_.displayId_);
        }
        if (newSessionInfo.want && newSessionInfo.want->HasParameter(AAFwk::SCREEN_MODE_KEY)) {
            int32_t screenMode = newSessionInfo.want->GetIntParam(AAFwk::SCREEN_MODE_KEY, 0);
            newSessionInfo.isAtomicService_ = (screenMode == AAFwk::ScreenMode::EMBEDDED_FULL_SCREEN_MODE) ||
                (screenMode == AAFwk::ScreenMode::EMBEDDED_HALF_SCREEN_MODE);
        }
        bool isTransparentUIExtension = false;
        if (newSessionInfo.want && newSessionInfo.want->HasParameter(SET_UIEXTENSION_TRANSPARENT)) {
            isTransparentUIExtension = newSessionInfo.want->GetBoolParam(SET_UIEXTENSION_TRANSPARENT, false);
        }
        sptr<ExtensionSession> extensionSession = sptr<ExtensionSession>::MakeSptr(newSessionInfo);
        extensionSession->SetEventHandler(taskScheduler_->GetEventHandler(), nullptr);
        extensionSession->SetIsTransparentUIExtension(isTransparentUIExtension);
        auto persistentId = extensionSession->GetPersistentId();
        if (persistentId == INVALID_SESSION_ID) {
            return nullptr;
        }
        TLOGNI(WmsLogTag::WMS_UIEXT,
            "persistentId: %{public}d, bundleName: %{public}s, moduleName: %{public}s, abilityName: %{public}s, "
            "dpiFollowStrategy_: %{public}u, density_: %{public}f",
            persistentId, newSessionInfo.bundleName_.c_str(), newSessionInfo.moduleName_.c_str(),
            newSessionInfo.abilityName_.c_str(), newSessionInfo.config_.dpiFollowStrategy_,
            newSessionInfo.config_.density_);
        return extensionSession;
    };

    return taskScheduler_->PostSyncTask(task, "RequestExtensionSession");
}

WSError ExtensionSessionManager::RequestExtensionSessionActivation(const sptr<ExtensionSession>& extensionSession,
    uint32_t hostWindowId, std::function<void(WSError, int32_t)>&& resultCallback)
{
    auto abilitySessionInfo = SetAbilitySessionInfo(extensionSession);
    wptr<ExtensionSession> weakExtSession(extensionSession);
    auto task = [this, weakExtSession, hostWindowId, callback = std::move(resultCallback),
        extSessionInfo = std::move(abilitySessionInfo), where = __func__]() {
        auto extSession = weakExtSession.promote();
        if (extSession == nullptr) {
            TLOGNE(WmsLogTag::WMS_UIEXT, "session is nullptr");
            return WSError::WS_ERROR_NULLPTR;
        }
        auto persistentId = extSession->GetPersistentId();
        TLOGNI(WmsLogTag::WMS_UIEXT, "Activate session, id=%{public}d", persistentId);
        HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "esm:RequestExtensionSessionActivation");
        if (IsExtensionSessionInvalid(persistentId)) {
            TLOGNE(WmsLogTag::WMS_UIEXT, "%{public}s Session is invalid! persistentId:%{public}d",
                where, persistentId);
            return WSError::WS_ERROR_INVALID_SESSION;
        }
        extSessionInfo->hostWindowId = hostWindowId;
        auto errorCode = AAFwk::AbilityManagerClient::GetInstance()->StartUIExtensionAbility(extSessionInfo,
            AAFwk::DEFAULT_INVAL_VALUE);
        TLOGNI(WmsLogTag::WMS_UIEXT, "Activate ret:%{public}d, persistentId:%{public}d", errorCode, persistentId);
        if (errorCode != ERR_OK) {
            std::ostringstream oss;
            oss << "Start UIExtensionAbility failed" << ",";
            oss << " provider bundleName: " << extSession->GetSessionInfo().bundleName_ << ",";
            oss << " provider abilityName: " << extSession->GetSessionInfo().abilityName_ << ",";
            oss << " errorCode: " << errorCode << ";";
            int32_t ret = WindowInfoReporter::GetInstance().ReportUIExtensionException(
                static_cast<int32_t>(WindowDFXHelperType::WINDOW_UIEXTENSION_START_ABILITY_FAIL),
                getpid(), persistentId, oss.str()
            );
            if (ret != 0) {
                TLOGNE(WmsLogTag::WMS_UIEXT, "ReportUIExtensionException message failed, ret: %{public}d", ret);
            }
        }
        if (callback) {
            auto ret = errorCode == ERR_OK ? WSError::WS_OK : WSError::WS_ERROR_START_UI_EXTENSION_ABILITY_FAILED;
            callback(ret, errorCode);
            return ret;
        }
        return WSError::WS_OK;
    };
    taskScheduler_->PostAsyncTask(task, "RequestExtensionSessionActivation");
    return WSError::WS_OK;
}

WSError ExtensionSessionManager::RequestExtensionSessionBackground(const sptr<ExtensionSession>& extensionSession,
    std::function<void(WSError)>&& resultCallback)
{
    auto abilitySessionInfo = SetAbilitySessionInfo(extensionSession);
    wptr<ExtensionSession> weakExtSession(extensionSession);
    auto task = [this, weakExtSession, callback = std::move(resultCallback),
        extSessionInfo = std::move(abilitySessionInfo), where = __func__]() {
        auto extSession = weakExtSession.promote();
        if (extSession == nullptr) {
            TLOGNE(WmsLogTag::WMS_UIEXT, "session is nullptr");
            return WSError::WS_ERROR_NULLPTR;
        }
        auto persistentId = extSession->GetPersistentId();
        TLOGNI(WmsLogTag::WMS_UIEXT, "Background session, id=%{public}d", persistentId);
        HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "esm:RequestExtensionSessionBackground");
        extSession->SetActive(false);
        extSession->Background();
        if (IsExtensionSessionInvalid(persistentId)) {
            TLOGNE(WmsLogTag::WMS_UIEXT, "%{public}s Session is invalid! persistentId:%{public}d",
                where, persistentId);
            return WSError::WS_ERROR_INVALID_SESSION;
        }
        auto errorCode = AAFwk::AbilityManagerClient::GetInstance()->MinimizeUIExtensionAbility(extSessionInfo);
        if (callback) {
            auto ret = errorCode == ERR_OK ? WSError::WS_OK : WSError::WS_ERROR_MIN_UI_EXTENSION_ABILITY_FAILED;
            callback(ret);
            return ret;
        }
        return WSError::WS_OK;
    };
    taskScheduler_->PostAsyncTask(task, "RequestExtensionSessionBackground");
    return WSError::WS_OK;
}

WSError ExtensionSessionManager::RequestExtensionSessionDestruction(const sptr<ExtensionSession>& extensionSession,
    std::function<void(WSError)>&& resultCallback)
{
    auto abilitySessionInfo = SetAbilitySessionInfo(extensionSession);
    wptr<ExtensionSession> weakExtSession(extensionSession);
    auto task = [this, weakExtSession, callback = std::move(resultCallback),
        extSessionInfo = std::move(abilitySessionInfo), where = __func__]() NO_THREAD_SAFETY_ANALYSIS {
        auto extSession = weakExtSession.promote();
        if (extSession == nullptr) {
            TLOGNE(WmsLogTag::WMS_UIEXT, "session is nullptr");
            return WSError::WS_ERROR_NULLPTR;
        }
        auto persistentId = extSession->GetPersistentId();
        TLOGNI(WmsLogTag::WMS_UIEXT, "Destroy session with persistentId: %{public}d", persistentId);
        HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "esm:RequestExtensionSessionDestruction");
        extSession->Disconnect();
        if (IsExtensionSessionInvalid(persistentId)) {
            TLOGNE(WmsLogTag::WMS_UIEXT, "%{public}s Session is invalid! persistentId:%{public}d",
                where, persistentId);
            return WSError::WS_ERROR_INVALID_SESSION;
        }
        auto errorCode = AAFwk::AbilityManagerClient::GetInstance()->TerminateUIExtensionAbility(extSessionInfo);
        if (callback) {
            auto ret = errorCode == ERR_OK ? WSError::WS_OK : WSError::WS_ERROR_TERMINATE_UI_EXTENSION_ABILITY_FAILED;
            callback(ret);
            return ret;
        }
        return WSError::WS_OK;
    };
    taskScheduler_->PostAsyncTask(task, "RequestExtensionSessionDestruction");
    return WSError::WS_OK;
}

WSError ExtensionSessionManager::RequestExtensionSessionDestructionDone(const sptr<ExtensionSession>& extensionSession)
{
    const char* const where = __func__;
    auto abilitySessionInfo = SetAbilitySessionInfo(extensionSession);
    auto task = [this, where, weakExtSession = wptr<ExtensionSession>(extensionSession),
        extSessionInfo = std::move(abilitySessionInfo)] {
        auto extSession = weakExtSession.promote();
        if (extSession == nullptr) {
            TLOGNE(WmsLogTag::WMS_UIEXT, "%{public}s session is nullptr", where);
            return;
        }
        auto persistentId = extSession->GetPersistentId();
        TLOGNI(WmsLogTag::WMS_UIEXT, "Destroy session done with persistentId: %{public}d", persistentId);
        HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "esm:%{public}s", where);
        if (IsExtensionSessionInvalid(persistentId)) {
            TLOGNE(WmsLogTag::WMS_UIEXT, "%{public}s session is invalid! persistentId: %{public}d",
                where, persistentId);
            return;
        }
        AAFwk::AbilityManagerClient::GetInstance()->TerminateUIExtensionAbility(extSessionInfo);
    };
    taskScheduler_->PostAsyncTask(task, __func__);
    return WSError::WS_OK;
}

WSError ExtensionSessionManager::UpdateExtensionSessionParent(const sptr<ExtensionSession>& extensionSession,
    uint32_t newHostWindowId, const SessionInfo& sessionInfo)
{
    auto abilitySessionInfo = SetAbilitySessionInfo(extensionSession);
    ExtensionSessionManager::UpdateAbilitySessionInfo(abilitySessionInfo, sessionInfo);
    wptr<ExtensionSession> weakExtSession(extensionSession);
    auto task = [this, weakExtSession, newHostWindowId, extSessionInfo = std::move(abilitySessionInfo),
        newSessionInfo = sessionInfo, where = __func__]() {
        auto extSession = weakExtSession.promote();
        if (extSession == nullptr) {
            TLOGNE(WmsLogTag::WMS_UIEXT, "session is nullptr");
            return WSError::WS_ERROR_NULLPTR;
        }
        auto persistentId = extSession->GetPersistentId();
        TLOGNI(WmsLogTag::WMS_UIEXT, "Update session parent: %{public}d, newHostWindowId: %{public}d", persistentId,
            newHostWindowId);
        HITRACE_METER_FMT(HITRACE_TAG_WINDOW_MANAGER, "esm:UpdateExtensionSessionParent");
        if (IsExtensionSessionInvalid(persistentId)) {
            TLOGNE(WmsLogTag::WMS_UIEXT, "%{public}s Session is invalid! id:%{public}d",
                where, persistentId);
            return WSError::WS_ERROR_INVALID_SESSION;
        }
        const auto& sessionInfo = extSession->GetSessionInfo();
        extSessionInfo->originalCallerInfo.callerToken = sessionInfo.callerToken_;
        extSessionInfo->originalCallerInfo.persistentId = persistentId;
        extSessionInfo->hostWindowId = newHostWindowId;
        auto errorCode = AAFwk::AbilityManagerClient::GetInstance()->StartUIExtensionAbility(extSessionInfo,
            AAFwk::DEFAULT_INVAL_VALUE);
        TLOGNI(WmsLogTag::WMS_UIEXT, "Update session parent ret: %{public}d", errorCode);
        auto ret = errorCode == ERR_OK ? WSError::WS_OK : WSError::WS_ERROR_START_UI_EXTENSION_ABILITY_FAILED;
        if (errorCode == ERR_OK) {
            auto& editInfo = extSession->EditSessionInfo();
            ExtensionSessionManager::UpdateSessionInfo(editInfo, newSessionInfo);
        }
        return ret;
    };
    taskScheduler_->PostAsyncTask(task, "UpdateExtensionSessionParent");
    return WSError::WS_OK;
}
} // namespace OHOS::Rosen
