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

#include "session_helper.h"
#include "session_listener_controller.h"
#include "scene_session_manager.h"
#include "window_helper.h"
#include "window_manager_hilog.h"

namespace OHOS {
namespace Rosen {
namespace {
constexpr HiviewDFX::HiLogLabel LABEL = {LOG_CORE, HILOG_DOMAIN_WINDOW, "SessionListenerController"};
}
constexpr int32_t MAX_LIFECYCLE_LISTENER_LIMIT = 32;
constexpr int32_t MAX_LISTEN_TARGET_LIMIT = 512;
constexpr int32_t MAX_BUNDLE_NAME_LEN = 128;

SessionListenerController::SessionListenerController(const std::shared_ptr<TaskScheduler>& taskScheduler)
{
    taskScheduler_ = taskScheduler;
}

WSError SessionListenerController::AddSessionListener(const sptr<ISessionListener>& listener)
{
    if (!listener) {
        WLOGFE("listener is invalid");
        return WSError::WS_ERROR_INVALID_PARAM;
    }

    std::lock_guard guard(listenerLock_);
    auto it = std::find_if(sessionListeners_.begin(), sessionListeners_.end(),
                           [&listener](const sptr<ISessionListener>& item) {
                               return item && item->AsObject() == listener->AsObject();
                           });
    if (it != sessionListeners_.end()) {
        WLOGFW("listener was already added");
        return WSError::WS_OK;
    }

    if (!listenerDeathRecipient_) {
        auto task = [weakThis = weak_from_this()](const wptr<IRemoteObject>& remote) {
            if (auto controller = weakThis.lock()) {
                controller->OnListenerDied(remote);
            }
        };
        listenerDeathRecipient_ = sptr<ListenerDeathRecipient>::MakeSptr(task);
    }
    if (auto listenerObject = listener->AsObject(); listenerObject && listenerObject->IsProxyObject()) {
        listenerObject->AddDeathRecipient(listenerDeathRecipient_);
    }
    sessionListeners_.emplace_back(listener);
    WLOGFI("success");
    return WSError::WS_OK;
}

void SessionListenerController::DelSessionListener(const sptr<ISessionListener>& listener)
{
    if (!listener) {
        WLOGFE("listener is invalid");
        return;
    }

    std::lock_guard guard(listenerLock_);
    auto it = std::find_if(sessionListeners_.begin(), sessionListeners_.end(),
                           [&listener](const sptr<ISessionListener>& item) {
                               return item && item->AsObject() == listener->AsObject();
                           });
    if (it != sessionListeners_.end()) {
        WLOGFI("success");
        if (auto listenerObject = listener->AsObject(); listenerObject && listenerObject->IsProxyObject()) {
            listenerObject->RemoveDeathRecipient(listenerDeathRecipient_);
        }
        sessionListeners_.erase(it);
    }
}

void SessionListenerController::NotifySessionCreated(int32_t persistentId)
{
    if (persistentId == -1) {
        return;
    }
    WLOGFI("Id:%{public}d", persistentId);
    CallListeners(&ISessionListener::OnMissionCreated, persistentId);
}

void SessionListenerController::NotifySessionDestroyed(int32_t persistentId)
{
    if (persistentId == -1) {
        return;
    }
    WLOGFI("Id:%{public}d", persistentId);
    CallListeners(&ISessionListener::OnMissionDestroyed, persistentId);
}

void SessionListenerController::NotifySessionBackground(int32_t persistentId)
{
    if (persistentId <= INVALID_SESSION_ID) {
        TLOGE(WmsLogTag::WMS_LIFE, "invalid persistentId!");
        return;
    }
    TLOGI(WmsLogTag::WMS_LIFE, "Id:%{public}d", persistentId);
    const std::shared_ptr<FfrtQueueHelper>& ffrtQueue = SceneSessionManager::GetInstance().GetFfrtQueueHelper();
    if (ffrtQueue != nullptr) {
        ffrtQueue->SubmitTask([ weakThis = weak_from_this(), persistentId ]() {
            auto controller = weakThis.lock();
            if (controller == nullptr) {
                TLOGNE(WmsLogTag::WMS_LIFE, "NotifySessionBackground controller is null.");
                return;
            }
            controller->CallListeners(&ISessionListener::OnMissionMovedToBackground, persistentId);
        });
    } else {
        CallListeners(&ISessionListener::OnMissionMovedToBackground, persistentId);
    }
}

void SessionListenerController::HandleUnInstallApp(const std::list<int32_t>& sessions)
{
    for (auto id : sessions) {
        CallListeners(&ISessionListener::OnMissionDestroyed, id);
    }
}

void SessionListenerController::NotifySessionSnapshotChanged(int32_t persistentId)
{
    if (persistentId == -1) {
        return;
    }
    WLOGFI("Id:%{public}d", persistentId);
    CallListeners(&ISessionListener::OnMissionSnapshotChanged, persistentId);
}

void SessionListenerController::NotifySessionMovedToFront(int32_t persistentId)
{
    if (persistentId == -1) {
        return;
    }
    WLOGFI("Id:%{public}d", persistentId);
    CallListeners(&ISessionListener::OnMissionMovedToFront, persistentId);
}

void SessionListenerController::NotifySessionFocused(int32_t persistentId)
{
    if (persistentId == -1) {
        return;
    }

    TLOGI(WmsLogTag::WMS_FOCUS, "Id:%{public}d", persistentId);
    CallListeners(&ISessionListener::OnMissionFocused, persistentId);
}

void SessionListenerController::NotifySessionUnfocused(int32_t persistentId)
{
    if (persistentId == -1) {
        return;
    }

    TLOGI(WmsLogTag::WMS_FOCUS, "Id:%{public}d", persistentId);
    CallListeners(&ISessionListener::OnMissionUnfocused, persistentId);
}

void SessionListenerController::NotifySessionIconChanged(int32_t persistentId,
                                                         const std::shared_ptr<OHOS::Media::PixelMap>& icon)
{
    if (persistentId == -1) {
        return;
    }
    WLOGFI("Id:%{public}d", persistentId);
    CallListeners(&ISessionListener::OnMissionIconUpdated, persistentId, icon);
}

void SessionListenerController::NotifySessionClosed(const SessionInfo& sessionInfo, LifeCycleChangeReason reason)
{
    int32_t persistentId = sessionInfo.persistentId_;
    if (persistentId == -1) {
        return;
    }

    WLOGFI("Id:%{public}d", persistentId);
    CallListeners(&ISessionListener::OnMissionClosed, persistentId);
    NotifySessionLifecycleEvent(ISessionLifecycleListener::SessionLifecycleEvent::DESTROYED, sessionInfo, reason);
}

void SessionListenerController::NotifySessionLabelUpdated(int32_t persistentId)
{
    if (persistentId == -1) {
        return;
    }

    WLOGFI("Id:%{public}d", persistentId);
    CallListeners(&ISessionListener::OnMissionLabelUpdated, persistentId);
}

void SessionListenerController::OnListenerDied(const wptr<IRemoteObject>& remote)
{
    WLOGFD("in");
    auto remoteObj = remote.promote();
    if (!remoteObj) {
        WLOGFD("invalid remote object");
        return;
    }
    remoteObj->RemoveDeathRecipient(listenerDeathRecipient_);

    std::lock_guard guard(listenerLock_);
    auto it = std::find_if(sessionListeners_.begin(), sessionListeners_.end(),
                           [&remoteObj](const sptr<ISessionListener>& item) {
                               return item && item->AsObject() == remoteObj;
                           });
    if (it != sessionListeners_.end()) {
        WLOGFI("SessionListener removed on died");
        sessionListeners_.erase(it);
    }
}

void SessionListenerController::OnSessionLifecycleListenerDied(const wptr<IRemoteObject>& remote)
{
    TLOGD(WmsLogTag::WMS_LIFE, "in");
    taskScheduler_->PostAsyncTask([weakThis = weak_from_this(), remote, where = __func__] {
        auto controller = weakThis.lock();
        if (controller == nullptr) {
            TLOGNE(WmsLogTag::WMS_LIFE, "controller is null");
            return;
        }
        auto remoteObj = remote.promote();
        if (!remoteObj) {
            TLOGND(WmsLogTag::WMS_LIFE, "invalid remote object");
            return;
        }
        remoteObj->RemoveDeathRecipient(controller->lifecycleListenerDeathRecipient_);
        TLOGNI(WmsLogTag::WMS_LIFE, "SessionLifecycleListener removed on died.");
        controller->RemoveSessionLifecycleListener(remoteObj);
    }, __func__);
}

template<typename F, typename... Args>
void SessionListenerController::CallListeners(F func, Args&& ... args)
{
    std::vector<sptr<ISessionListener>> sessionListenersTemp;
    {
        std::lock_guard guard(listenerLock_);
        WLOGFD("size:%{public}d", static_cast<int32_t>(sessionListeners_.size()));
        sessionListenersTemp = sessionListeners_;
    }
    for (auto listener : sessionListenersTemp) {
        if (listener) {
            (listener->*func)(std::forward<Args>(args)...);
        }
    }
}

SessionListenerController::AppInstanceFilterKey SessionListenerController::ResolveAppInstanceFilterKey(
    const sptr<SceneSession>& session) const
{
    const auto& sessionInfo = session->GetSessionInfo();
    int32_t appIndex = sessionInfo.appIndex_;
    std::string appInstanceKey = sessionInfo.appInstanceKey_;
    if (!SessionHelper::IsMainWindow(session->GetWindowType())) {
        auto mainSession = session->GetMainSession();
        if (mainSession) {
            appInstanceKey = mainSession->GetSessionInfo().appInstanceKey_;
            appIndex = mainSession->GetSessionInfo().appIndex_;
        }
    }
    return AppInstanceFilterKey{ sessionInfo.bundleName_, appIndex, appInstanceKey };
}

ISessionLifecycleListener::LifecycleEventPayload SessionListenerController::ConstructAppInstancePayload(
    const sptr<SceneSession>& session, SessionState state, LifeCycleChangeReason reason) const
{
    const auto& sessionInfo = session->GetSessionInfo();
    ISessionLifecycleListener::LifecycleEventPayload payload;
    ConstructPayload(payload, sessionInfo, 0, 0, 0, reason);
    payload.sessionState_ = state;
    payload.windowName_ = session->GetWindowName();
    return payload;
}

void SessionListenerController::ConstructPayload(ISessionLifecycleListener::LifecycleEventPayload& payload,
    const SessionInfo& sessionInfo, const uint32_t resultCode, const uint64_t fromScreenId, const uint64_t toScreenId,
    LifeCycleChangeReason reason) const
{
    payload.bundleName_ = sessionInfo.bundleName_;
    payload.moduleName_ = sessionInfo.moduleName_;
    payload.abilityName_ = sessionInfo.abilityName_;
    payload.appIndex_ = sessionInfo.appIndex_;
    payload.persistentId_ = sessionInfo.persistentId_;
    payload.appInstanceKey_ = sessionInfo.appInstanceKey_;
    payload.resultCode_ = resultCode;
    payload.fromScreenId_ = fromScreenId;
    payload.toScreenId_ = toScreenId;
    payload.screenId_ = sessionInfo.screenId_;
    payload.lifeCycleChangeReason_ = reason;
}

void SessionListenerController::ConstructBatchPayload(
    std::vector<ISessionLifecycleListener::LifecycleEventPayload>& payloads,
    const std::vector<sptr<SceneSession>>& sessions)
{
    for (const auto& session : sessions) {
        ISessionLifecycleListener::LifecycleEventPayload payload;
        ConstructPayload(payload, session->GetSessionInfo());
        payload.sessionState_ = session->GetSessionState();
        payloads.emplace_back(std::move(payload));
    }
}

WMError SessionListenerController::PrepareListenerRegistration(const sptr<ISessionLifecycleListener>& listener)
{
    if (!listener) {
        TLOGE(WmsLogTag::WMS_LIFE, "listener is invalid.");
        return WMError::WM_ERROR_INVALID_PARAM;
    }
    if (UnregisterSessionLifecycleListener(listener) != WMError::WM_OK) {
        TLOGE(WmsLogTag::WMS_LIFE, "failed to unregister listener");
        return WMError::WM_ERROR_INVALID_PARAM;
    }
    if (!lifecycleListenerDeathRecipient_) {
        auto task = [weakThis = weak_from_this()](const wptr<IRemoteObject>& remote) {
            if (auto controller = weakThis.lock()) {
                controller->OnSessionLifecycleListenerDied(remote);
            }
        };
        lifecycleListenerDeathRecipient_ = sptr<ListenerDeathRecipient>::MakeSptr(task);
    }
    auto listenerObject = listener->AsObject();
    if (listenerObject) {
        listenerObject->AddDeathRecipient(lifecycleListenerDeathRecipient_);
    }
    return WMError::WM_OK;
}

WMError SessionListenerController::RegisterSessionLifecycleListener(const sptr<ISessionLifecycleListener>& listener,
    const std::vector<int32_t>& persistentIdList)
{
    auto prepareRet = PrepareListenerRegistration(listener);
    if (prepareRet != WMError::WM_OK) {
        return prepareRet;
    }
    bool hasValidId = false;
    for (const int32_t id : persistentIdList) {
        if (!SceneSessionManager::GetInstance().IsMainWindowByPersistentId(id)) {
            TLOGW(WmsLogTag::WMS_LIFE, "invalid persistentId");
            continue;
        }
        hasValidId = true;
        auto it = listenerMapById_.find(id);
        if (it != listenerMapById_.end()) {
            if (it->second.size() >= MAX_LIFECYCLE_LISTENER_LIMIT) {
                TLOGE(WmsLogTag::WMS_LIFE, "The number of listen target has reached the upper limit.");
                return WMError::WM_ERROR_INVALID_OPERATION;
            }
            it->second.emplace_back(listener);
        } else {
            std::vector<sptr<ISessionLifecycleListener>> newListenerList;
            newListenerList.emplace_back(listener);
            listenerMapById_.emplace(id, newListenerList);
        }
        TLOGI(WmsLogTag::WMS_LIFE, "id:%{public}d", id);
    }
    return hasValidId ? WMError::WM_OK : WMError::WM_ERROR_INVALID_PARAM;
}

WMError SessionListenerController::RegisterSessionLifecycleListener(const sptr<ISessionLifecycleListener>& listener,
    const std::vector<std::string>& bundleNameList)
{
    auto prepareRet = PrepareListenerRegistration(listener);
    if (prepareRet != WMError::WM_OK) {
        return prepareRet;
    }
    if (bundleNameList.empty()) {
        listenersOfAllBundles_.emplace_back(listener);
        TLOGNI(WmsLogTag::WMS_LIFE, "register by all bundles");
        return WMError::WM_OK;
    }
    for (const std::string& bundleName : bundleNameList) {
        if (bundleName.empty() || bundleName.size() > MAX_BUNDLE_NAME_LEN) {
            TLOGW(WmsLogTag::WMS_LIFE, "invalid bundleName");
            continue;
        }
        auto it = listenerMapByBundle_.find(bundleName);
        if (it != listenerMapByBundle_.end()) {
            if (it->second.size() >= MAX_LIFECYCLE_LISTENER_LIMIT) {
                TLOGE(WmsLogTag::WMS_LIFE, "The number of listeners has reached the upper limit.");
                return WMError::WM_ERROR_INVALID_OPERATION;
            }
            it->second.emplace_back(listener);
        } else {
            std::vector<sptr<ISessionLifecycleListener>> newListenerList;
            newListenerList.emplace_back(listener);
            listenerMapByBundle_.emplace(bundleName, newListenerList);
        }
    }
    TLOGNI(WmsLogTag::WMS_LIFE, "register by bundle");
    return WMError::WM_OK;
}

WMError SessionListenerController::RegisterSessionLifecycleListener(const sptr<ISessionLifecycleListener>& listener,
    const std::string& bundleName, int32_t appIndex, const std::string& appInstanceKey)
{
    auto prepareRet = PrepareListenerRegistration(listener);
    if (prepareRet != WMError::WM_OK) {
        return prepareRet;
    }
    if (bundleName.empty() || bundleName.size() > MAX_BUNDLE_NAME_LEN) {
        TLOGW(WmsLogTag::WMS_LIFE, "invalid bundleName");
        return WMError::WM_ERROR_INVALID_PARAM;
    }
    if (appIndex < 0) {
        TLOGW(WmsLogTag::WMS_LIFE, "invalid appIndex");
        return WMError::WM_ERROR_INVALID_PARAM;
    }
    AppInstanceFilterKey key = { bundleName, appIndex, appInstanceKey };
    auto it = listenerMapByAppInstance_.find(key);
    if (it != listenerMapByAppInstance_.end()) {
        if (it->second.size() >= MAX_LIFECYCLE_LISTENER_LIMIT) {
            TLOGE(WmsLogTag::WMS_LIFE, "The number of listen target has reached the upper limit.");
            return WMError::WM_ERROR_INVALID_OPERATION;
        }
        it->second.emplace_back(listener);
    } else {
        std::vector<sptr<ISessionLifecycleListener>> newListenerList;
        newListenerList.emplace_back(listener);
        listenerMapByAppInstance_.emplace(key, newListenerList);
    }
    TLOGNI(WmsLogTag::WMS_LIFE, "register lifecycleListener by bundle+appIndex+appInstanceKey.");
    return WMError::WM_OK;
}

WMError SessionListenerController::UnregisterSessionLifecycleListener(const sptr<ISessionLifecycleListener>& listener)
{
    if (!listener) {
        TLOGE(WmsLogTag::WMS_LIFE, "listener is invalid.");
        return WMError::WM_ERROR_INVALID_PARAM;
    }
    const sptr<IRemoteObject> target = listener->AsObject();
    if (!target) {
        TLOGE(WmsLogTag::WMS_LIFE, "remote listener is invalid.");
        return WMError::WM_ERROR_INVALID_PARAM;
    }
    RemoveSessionLifecycleListener(target);
    TLOGNI(WmsLogTag::WMS_LIFE, "unregLifeLsnr");
    return WMError::WM_OK;
}

template <typename MapType>
void SessionListenerController::RemoveListenersFromMap(MapType& listenerMap,
    const std::function<bool(const sptr<ISessionLifecycleListener>&)>& predicate)
{
    for (auto it = listenerMap.begin(); it != listenerMap.end();) {
        auto& listeners = it->second;
        listeners.erase(std::remove_if(listeners.begin(), listeners.end(), predicate), listeners.end());
        if (listeners.empty()) {
            it = listenerMap.erase(it);
        } else {
            ++it;
        }
    }
}

void SessionListenerController::RemoveSessionLifecycleListener(const sptr<IRemoteObject>& target)
{
    auto compareByAsObject = [&target](const sptr<ISessionLifecycleListener>& item) {
        return (item != nullptr) && (item->AsObject() == target);
    };

    RemoveListenersFromMap(listenerMapById_, compareByAsObject);
    RemoveListenersFromMap(listenerMapByBundle_, compareByAsObject);
    RemoveListenersFromMap(listenerMapByAppInstance_, compareByAsObject);

    auto iter = std::remove_if(listenersOfAllBundles_.begin(), listenersOfAllBundles_.end(), compareByAsObject);
    listenersOfAllBundles_.erase(iter, listenersOfAllBundles_.end());
    TLOGND(WmsLogTag::WMS_LIFE, "Remove listeners successfully");
}

void SessionListenerController::NotifySessionLifecycleEvent(ISessionLifecycleListener::SessionLifecycleEvent event,
    const SessionInfo& sessionInfo, LifeCycleChangeReason reason)
{
    std::string bundleName = sessionInfo.bundleName_;
    int32_t persistentId = sessionInfo.persistentId_;
    if (persistentId <= INVALID_SESSION_ID) {
        TLOGE(WmsLogTag::WMS_LIFE, "invalid persistentId!");
        return;
    }
    ISessionLifecycleListener::LifecycleEventPayload payload;
    ConstructPayload(payload, sessionInfo, 0, 0, 0, reason);
    NotifyMissionEvent(event, persistentId);
    taskScheduler_->PostAsyncTask(
        [weakThis = weak_from_this(), event, payload, bundleName, persistentId, where = __func__] {
            auto controller = weakThis.lock();
            if (controller == nullptr) {
                TLOGNE(WmsLogTag::WMS_LIFE, "controller is null.");
                return;
            }
            TLOGNI(WmsLogTag::WMS_LIFE, "notify listeners, bundleName:%{public}s, Id:%{public}d, event:%{public}d"
                ", reason: %{public}u", bundleName.c_str(), persistentId, event, payload.lifeCycleChangeReason_);
            controller->NotifyListeners(controller->listenerMapById_, persistentId, event, payload);
            controller->NotifyListeners(controller->listenerMapByBundle_, bundleName, event, payload);
            for (const auto& listener : controller->listenersOfAllBundles_) {
                if (listener != nullptr) {
                    listener->OnLifecycleEvent(event, payload);
                }
            }
        }, __func__);
}

void SessionListenerController::NotifyAppInstanceLifecycleEvent(SessionState state,
    const sptr<SceneSession>& session, LifeCycleChangeReason reason)
{
    if (!session) {
        TLOGE(WmsLogTag::WMS_LIFE, "session is nullptr!");
        return;
    }
    int32_t persistentId = session->GetPersistentId();
    if (persistentId <= INVALID_SESSION_ID) {
        TLOGE(WmsLogTag::WMS_LIFE, "invalid persistentId!");
        return;
    }
    taskScheduler_->PostAsyncTask(
        [weakThis = weak_from_this(), state, weakSession = wptr<SceneSession>(session), reason,
            persistentId, where = __func__] {
            auto controller = weakThis.lock();
            if (controller == nullptr) {
                TLOGNE(WmsLogTag::WMS_LIFE, "controller is null.");
                return;
            }
            auto session = weakSession.promote();
            if (session == nullptr) {
                TLOGNE(WmsLogTag::WMS_LIFE, "session is null, persistentId:%{public}d", persistentId);
                return;
            }
            auto filterKey = controller->ResolveAppInstanceFilterKey(session);
            auto payload = controller->ConstructAppInstancePayload(session, state, reason);
            TLOGNI(WmsLogTag::WMS_LIFE,
                "start notify listeners, bundleName:%{public}s, Id:%{public}d, state:%{public}d, reason: %{public}u",
                filterKey.bundleName_.c_str(), persistentId, payload.sessionState_, payload.lifeCycleChangeReason_);
            controller->NotifyAppInstanceListeners(filterKey, payload);
        }, __func__);
}

template <typename KeyType, typename MapType>
void SessionListenerController::NotifyListeners(const MapType& listenerMap, const KeyType& key,
    const ISessionLifecycleListener::SessionLifecycleEvent event,
    const ISessionLifecycleListener::LifecycleEventPayload& payload)
{
    auto it = listenerMap.find(key);
    if (it != listenerMap.end()) {
        const auto& listeners = it->second;
        for (const auto& listener : listeners) {
            if (listener != nullptr) {
                listener->OnLifecycleEvent(event, payload);
            }
        }
    }
}

void SessionListenerController::NotifyAppInstanceListeners(const AppInstanceFilterKey& key,
    const ISessionLifecycleListener::LifecycleEventPayload& payload)
{
    NotifyAppInstanceListenersByKey(key, payload);
    if (!key.appInstanceKey_.empty()) {
        // Empty appInstanceKey is a wildcard, notify regardless of the appInstanceKey.
        NotifyAppInstanceListenersByKey(AppInstanceFilterKey{ key.bundleName_, key.appIndex_, "" }, payload);
    }
}

void SessionListenerController::NotifyAppInstanceListenersByKey(const AppInstanceFilterKey& filterKey,
    const ISessionLifecycleListener::LifecycleEventPayload& payload)
{
    auto it = listenerMapByAppInstance_.find(filterKey);
    if (it != listenerMapByAppInstance_.end()) {
        const auto& listeners = it->second;
        for (const auto& listener : listeners) {
            if (listener != nullptr) {
                listener->OnAppInstanceLifecycleEvent(payload);
            }
        }
    }
}

void SessionListenerController::NotifyMissionEvent(
    ISessionLifecycleListener::SessionLifecycleEvent event, int32_t persistentId)
{
    switch (event) {
        case ISessionLifecycleListener::SessionLifecycleEvent::CREATED:
            NotifySessionCreated(persistentId);
            break;
        case ISessionLifecycleListener::SessionLifecycleEvent::DESTROYED:
            NotifySessionDestroyed(persistentId);
            break;
        case ISessionLifecycleListener::SessionLifecycleEvent::BACKGROUND:
            NotifySessionBackground(persistentId);
            break;
        default:
            break;
    }
}

void SessionListenerController::NotifySessionTransferToTargetScreenEvent(const SessionInfo& sessionInfo,
    const uint32_t resultCode, const uint64_t fromScreenId, const uint64_t toScreenId,
    LifeCycleChangeReason reason)
{
    int32_t persistentId = sessionInfo.persistentId_;
    if (persistentId <= INVALID_SESSION_ID) {
        TLOGE(WmsLogTag::WMS_LIFE, "invalid persistentId!");
        return;
    }
    std::string bundleName = sessionInfo.bundleName_;
    auto event = ISessionLifecycleListener::SessionLifecycleEvent::TRANSFER_TO_TARGET_SCREEN;
    ISessionLifecycleListener::LifecycleEventPayload payload;
    ConstructPayload(payload, sessionInfo, resultCode, fromScreenId, toScreenId, reason);
    taskScheduler_->PostAsyncTask(
        [weakThis = weak_from_this(), event, payload, bundleName, persistentId, where = __func__] {
            auto controller = weakThis.lock();
            if (controller == nullptr) {
                TLOGNE(WmsLogTag::WMS_LIFE, "controller is null.");
                return;
            }
            TLOGNI(WmsLogTag::WMS_LIFE,
                "start notify listeners, bundleName:%{public}s, id:%{public}d, event:%{public}d, "
                "reason: %{public}u",
                bundleName.c_str(), persistentId, event, payload.lifeCycleChangeReason_);
            controller->NotifyListeners(controller->listenerMapById_, persistentId, event, payload);
            controller->NotifyListeners(controller->listenerMapByBundle_, bundleName, event, payload);
            for (const auto& listener : controller->listenersOfAllBundles_) {
                if (listener != nullptr) {
                    listener->OnLifecycleEvent(event, payload);
                }
            }
        }, __func__);
}

bool SessionListenerController::IsListenerMapByIdSizeReachLimit() const
{
    return taskScheduler_->PostSyncTask([this] {
        return listenerMapById_.size() >= MAX_LISTEN_TARGET_LIMIT;
    }, __func__);
}

bool SessionListenerController::IsListenerMapByBundleSizeReachLimit(bool isBundleNameListEmpty) const
{
    return taskScheduler_->PostSyncTask([this, isBundleNameListEmpty] {
        if (isBundleNameListEmpty) {
            return listenersOfAllBundles_.size() >= MAX_LIFECYCLE_LISTENER_LIMIT;
        }
        return listenerMapByBundle_.size() >= MAX_LISTEN_TARGET_LIMIT;
    }, __func__);
}

bool SessionListenerController::IsListenerMapByAppInstanceSizeReachLimit() const
{
    return taskScheduler_->PostSyncTask([this] {
        return listenerMapByAppInstance_.size() >= MAX_LISTEN_TARGET_LIMIT;
        }, __func__);
}

WMError SessionListenerController::RegisterSessionSurfaceListener(const sptr<ISessionSurfaceListener>& listener,
    const std::vector<int32_t>& persistentIdList)
{
    auto prepareRet = PrepareListenerRegistration(listener);
    if (prepareRet != WMError::WM_OK) {
        return prepareRet;
    }
    bool hasValidId = false;
    for (const int32_t id : persistentIdList) {
        if (!SceneSessionManager::GetInstance().IsMainWindowByPersistentId(id)) {
            TLOGW(WmsLogTag::WMS_LIFE, "invalid persistentId %{public}d", id);
            continue;
        }
        hasValidId = true;
        auto it = surfaceListenerMapById_.find(id);
        if (it != surfaceListenerMapById_.end()) {
            if (it->second.size() >= MAX_LIFECYCLE_LISTENER_LIMIT) {
                TLOGE(WmsLogTag::WMS_LIFE, "The number of listen target has reached the upper limit.");
                return WMError::WM_ERROR_INVALID_OPERATION;
            }
            it->second.emplace_back(listener);
        } else {
            std::vector<sptr<ISessionSurfaceListener>> newListenerList;
            newListenerList.emplace_back(listener);
            surfaceListenerMapById_.emplace(id, newListenerList);
        }
        TLOGI(WmsLogTag::WMS_LIFE, "id:%{public}d", id);
    }
    return hasValidId ? WMError::WM_OK : WMError::WM_ERROR_INVALID_PARAM;
}

WMError SessionListenerController::UnregisterSessionSurfaceListener(const sptr<ISessionSurfaceListener>& listener)
{
    if (!listener) {
        TLOGE(WmsLogTag::WMS_LIFE, "listener is invalid.");
        return WMError::WM_ERROR_INVALID_PARAM;
    }
    const sptr<IRemoteObject> target = listener->AsObject();
    if (!target) {
        TLOGE(WmsLogTag::WMS_LIFE, "remote listener is invalid.");
        return WMError::WM_ERROR_INVALID_PARAM;
    }
    auto compareByAsObject = [&target](const sptr<ISessionSurfaceListener>& item) {
        return (item != nullptr) && (item->AsObject() == target);
    };

    for (auto it = surfaceListenerMapById_.begin(); it != surfaceListenerMapById_.end();) {
        auto& listeners = it->second;
        listeners.erase(std::remove_if(listeners.begin(), listeners.end(), compareByAsObject), listeners.end());
        if (listeners.empty()) {
            it = surfaceListenerMapById_.erase(it);
        } else {
            ++it;
        }
    }
    TLOGI(WmsLogTag::WMS_LIFE, "session lifecycle listener unregister finished.");
    return WMError::WM_OK;
}

WMError SessionListenerController::PrepareListenerRegistration(const sptr<ISessionSurfaceListener>& listener)
{
    if (!listener) {
        TLOGE(WmsLogTag::WMS_LIFE, "listener is invalid.");
        return WMError::WM_ERROR_INVALID_PARAM;
    }
    if (UnregisterSessionSurfaceListener(listener) != WMError::WM_OK) {
        TLOGE(WmsLogTag::WMS_LIFE, "failed to unregister listener");
        return WMError::WM_ERROR_INVALID_PARAM;
    }
    if (!surfaceListenerDeathRecipient_) {
        auto task = [weakThis = weak_from_this()](const wptr<IRemoteObject>& remote) {
            if (auto controller = weakThis.lock()) {
                controller->OnSessionSurfaceListenerDied(remote);
            }
        };
        surfaceListenerDeathRecipient_ = sptr<ListenerDeathRecipient>::MakeSptr(task);
    }
    auto listenerObject = listener->AsObject();
    if (listenerObject) {
        listenerObject->AddDeathRecipient(surfaceListenerDeathRecipient_);
    }
    return WMError::WM_OK;
}

void SessionListenerController::OnSessionSurfaceListenerDied(const wptr<IRemoteObject>& remote)
{
    TLOGD(WmsLogTag::WMS_LIFE, "OnSessionSurfaceListenerDied start.");
    taskScheduler_->PostAsyncTask(
        [weakThis = weak_from_this(), remote, where = __func__] {
            auto controller = weakThis.lock();
            if (controller == nullptr) {
                TLOGNE(WmsLogTag::WMS_LIFE, "controller is null");
                return;
            }
            auto remoteObj = remote.promote();
            if (!remoteObj) {
                TLOGND(WmsLogTag::WMS_LIFE, "invalid remote object");
                return;
            }
            remoteObj->RemoveDeathRecipient(controller->surfaceListenerDeathRecipient_);
            TLOGNI(WmsLogTag::WMS_LIFE, "SessionSurfaceListener removed on died.");
            auto compareByAsObject = [&remoteObj](const sptr<ISessionSurfaceListener>& item) {
                return (item != nullptr) && (item->AsObject() == remoteObj);
            };

            for (auto it = controller->surfaceListenerMapById_.begin();
                it != controller->surfaceListenerMapById_.end();) {
                auto& listeners = it->second;
                listeners.erase(std::remove_if(listeners.begin(), listeners.end(), compareByAsObject), listeners.end());
                if (listeners.empty()) {
                    it = controller->surfaceListenerMapById_.erase(it);
                } else {
                    ++it;
                }
            }
        }, __func__);
}

void GetSurfaceNodeIds(const sptr<SceneSession>& sceneSession,
    std::vector<uint64_t>& surfaceNodeIds, bool sortByZOrder = false)
{
    if (sceneSession == nullptr) {
        return;
    }
    auto parentSurfaceNode = sceneSession->GetSurfaceNode();
    if (parentSurfaceNode != nullptr) {
        surfaceNodeIds.push_back(parentSurfaceNode->GetId());
    }

    std::vector<std::pair<uint32_t, uint64_t>> zOrderToNodeId;
    for (const auto& subSession : sceneSession->GetSubSession()) {
        if (subSession == nullptr) {
            continue;
        }
        auto surfaceNode = subSession->GetSurfaceNode();
        if (surfaceNode != nullptr) {
            zOrderToNodeId.emplace_back( subSession->GetZOrder(), surfaceNode->GetId());
        }
    }

    if (sortByZOrder) {
        std::sort(zOrderToNodeId.begin(), zOrderToNodeId.end(),
            [](const std::pair<uint32_t, uint64_t>& left, const std::pair<uint32_t, uint64_t>& right) {
                return left.first < right.first;
            })
    }
    surfaceNodeIds.reserve(zOrderToNodeId.size() + 1);
    for (const auto& item : zOrderToNodeId) {
        surfaceNodeIds.push_back(item.second);
    }
}

bool ConstructSurfacePayload (SessionSurfaceEvent event, const sptr<SceneSession>& sceneSession,
    ISessionSurfaceListener::SurfaceEventPayload& payload)
{
    auto sessionInfo = sceneSession->GetSessionInfo();
    std::vector<uint64_t> surfaceNodeIds;
    int32_t targetPersistentId = 0;
    if ((event == SessionSurfaceEvent::CONTROL_CREATE || event == SessionSurfaceEvent::CONTROL_DESTROY)) {
        targetPersistentId = sessionInfo.mainWindowPersistentId_;
        auto mainWindowSession = SceneSessionManager::GetInstance().GetSceneSession(targetPersistentId);
        GetSurfaceNodeIds(mainWindowSession, surfaceNodeIds);
        if (event == SessionSurfaceEvent::CONTROL_CREATE) {
            auto surfaceNode = sceneSession->GetSurfaceNode();
            if (surfaceNode != nullptr) {
                surfaceNodeIds.push_back(surfaceNode->GetId());
            }
        }
    } else if ((event == SessionSurfaceEvent::SUB_CREATE || event == SessionSurfaceEvent::SUB_DESTROY)) {
        targetPersistentId = sceneSession->GetParentPersistentId();
        auto parentSession = SceneSessionManager::GetInstance().GetSceneSession(targetPersistentId);
        GetSurfaceNodeIds(parentSession, surfaceNodeIds);
    } else {
        TLOGE(WmsLogTag::WMS_LIFE, "invalid event type!");
        return false;
    }
    payload.targetPersistentId_ = targetPersistentId;
    payload.surfaceNodeIds_ = surfaceNodeIds;
    return true;
}

void SessionListenerController::NotifySessionSurfaceEvent(SessionSurfaceEvent event,
    const sptr<SceneSession>& sceneSession)
{
    if (surfaceListenerMapById_.empty()) {
        return;
    }
    if (sceneSession == nullptr) {
        TLOGE(WmsLogTag::WMS_LIFE, "sceneSession is nullptr");
        return;
    }
    ISessionSurfaceListener::SurfaceEventPayload payload;
    if (event == SessionSurfaceEvent::LAYER_CHANGE) {
        payload.targetPersistentId_ = sceneSession->GetPersistentId();
        std::vector<uint64_t> surfaceNodeIds;
        GetSurfaceNodeIds(sceneSession, surfaceNodeIds, true);
        payload.surfaceNodeIds_ = surfaceNodeIds;
    } else if (!ConstructSurfacePayload(event, sceneSession, payload)) {
        TLOGE(WmsLogTag::WMS_LIFE, "Construct surfacePayload fail!");
        return;
    }
    TLOGD(WmsLogTag::WMS_LIFE, "event:%{public}d, mainWindowId: %{public}d, currentWindowId: %{public}d.",
        event, payload.targetPersistentId_, sceneSession->GetWindowId());
    taskScheduler_->PostAsyncTask(
        [weakThis = weak_from_this(), event, payload, where = __func__] {
            auto controller = weakThis.lock();
            if (controller == nullptr) {
                TLOGNE(WmsLogTag::WMS_LIFE, "controller is null.");
                return;
            }
            auto& listenerMap = controller->surfaceListenerMapById_;
            auto it = listenerMap.find(payload.targetPersistentId_);
            if (it == listenerMap.end()) {
                TLOGNE(WmsLogTag::WMS_LIFE, "listener is empty.");
                return;
            }
            const auto& listeners = it->second;
            for (const auto& listener : listeners) {
                if (listener != nullptr) {
                    listener->OnSessionSurfaceEvent(event, payload);
                }
            }
        }, __func__);
}
} // namespace Rosen
} // namespace OHOS
