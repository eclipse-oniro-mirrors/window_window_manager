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

#ifndef OHOS_ROSEN_WINDOW_SCENE_EXTENSION_SESSION_H
#define OHOS_ROSEN_WINDOW_SCENE_EXTENSION_SESSION_H
#include <atomic>
#include <future>
#include <mutex>

#include "key_event.h"
#include "want.h"

#include "extension_data_handler.h"
#include "session/host/include/session.h"

namespace OHOS::Rosen {
class RSUIDirector;

    bool IsExtensionSessionInvalid(int32_t persistentId);

class WindowEventChannelListener : public IRemoteStub<IWindowEventChannelListener> {
public:
    explicit WindowEventChannelListener() = default;
    void SetTransferKeyEventForConsumedParams(int32_t keyEventId, bool isPreImeEvent,
        const std::shared_ptr<std::promise<bool>>& isConsumedPromise, const std::shared_ptr<WSError>& retCode);
    void ResetTransferKeyEventForConsumedParams();
    void ResetTransferKeyEventForConsumedParams(bool isConsumed, WSError retCode);
    void OnTransferKeyEventForConsumed(int32_t keyEventId, bool isPreImeEvent,
                                       bool isConsumed, WSError retCode) override;
    int32_t OnRemoteRequest(uint32_t code, MessageParcel& data, MessageParcel& reply, MessageOption& option) override;

private:
    std::mutex transferKeyEventForConsumedMutex_;
    int32_t keyEventId_ = 0;
    bool isPreImeEvent_ = false;
    std::shared_ptr<std::promise<bool>> isConsumedPromise_ = nullptr;
    std::shared_ptr<WSError> retCode_ = nullptr;
};

class ChannelDeathRecipient : public IRemoteObject::DeathRecipient {
public:
    explicit ChannelDeathRecipient(const sptr<WindowEventChannelListener>& listener): listener_(listener) {}
    virtual void OnRemoteDied(const wptr<IRemoteObject>& wptrDeath) override;
    
private:
    sptr<WindowEventChannelListener> listener_ = nullptr;
};

using NotifyTransferAbilityResultFunc = std::function<void(uint32_t resultCode, const AAFwk::Want& want)>;
using NotifyTransferExtensionDataFunc = std::function<void(const AAFwk::WantParams& wantParams)>;
using NotifyRemoteReadyFunc = std::function<void()>;
using NotifySyncOnFunc = std::function<void()>;
using NotifyAsyncOnFunc = std::function<void()>;
using NotifyGetAvoidAreaByTypeFunc = std::function<AvoidArea(AvoidAreaType type, int32_t apiVersion)>;
using NotifyBindModalFunc = std::function<void()>;
using NotifyExtensionEventFunc = std::function<void(uint32_t notifyEvent)>;
using GetStatusBarHeightFunc = std::function<int32_t()>;

class ExtensionSession : public Session {
public:
    struct ExtensionSessionEventCallback : public RefBase {
        NotifyTransferAbilityResultFunc transferAbilityResultFunc_;
        NotifyTransferExtensionDataFunc transferExtensionDataFunc_;
        NotifyRemoteReadyFunc notifyRemoteReadyFunc_;
        NotifySyncOnFunc notifySyncOnFunc_;
        NotifyAsyncOnFunc notifyAsyncOnFunc_;
        NotifyGetAvoidAreaByTypeFunc notifyGetAvoidAreaByTypeFunc_;
        NotifyBindModalFunc notifyBindModalFunc_;
        NotifyExtensionEventFunc notifyExtensionEventFunc_;
        GetStatusBarHeightFunc getStatusBarHeightFunc_;
    };

    explicit ExtensionSession(const SessionInfo& info);
    virtual ~ExtensionSession();
    std::shared_ptr<IDataHandler> GetExtensionDataHandler() const;
    void SetEventHandler(const std::shared_ptr<AppExecFwk::EventHandler>& handler,
        const std::shared_ptr<AppExecFwk::EventHandler>& exportHandler) override;
    WSError Connect(const sptr<ISessionStage>& sessionStage, const sptr<IWindowEventChannel>& eventChannel,
        uint64_t nodeId, SystemSessionConfig& systemConfig,
        sptr<IRemoteObject>& renderSession, std::shared_ptr<RSSurfaceNode>& surfaceNode,
        sptr<WindowSessionProperty> property, sptr<IRemoteObject> token,
        const std::string& identityToken = "") override;
    WSError ConnectInner(const sptr<ISessionStage>& sessionStage, const sptr<IWindowEventChannel>& eventChannel,
        uint64_t nodeId, SystemSessionConfig& systemConfig,
        sptr<IRemoteObject>& renderSession, std::shared_ptr<RSSurfaceNode>& surfaceNode,
        sptr<WindowSessionProperty> property, sptr<IRemoteObject> token, int32_t pid, int32_t uid,
        const std::string& identityToken = "") override;

    AvoidArea GetAvoidAreaByType(AvoidAreaType type, const WSRect& rect = WSRect::EMPTY_RECT,
        int32_t apiVersion = API_VERSION_INVALID) override;
    int32_t GetStatusBarHeight() override;

    WSError UpdateAvoidArea(const sptr<AvoidArea>& avoidArea, AvoidAreaType type) override;
    WSError TransferAbilityResult(uint32_t resultCode, const AAFwk::Want& want) override;
    int32_t TransferExtensionData(const AAFwk::WantParams& wantParams) override;
    WSError TransferComponentData(const AAFwk::WantParams& wantParams);
    WSErrorCode TransferComponentDataSync(const AAFwk::WantParams& wantParams,
                                          AAFwk::WantParams& reWantParams);
    WSError TransferAccessibilityEvent(const Accessibility::AccessibilityEventInfo& info,
        int64_t uiExtensionIdLevel) override;
    WSError TransferAccessibilityHoverEvent(float pointX, float pointY, int32_t sourceType, int32_t eventType,
        int64_t timeMs);
    WSError TransferAccessibilityChildTreeRegister(uint32_t windowId, int32_t treeId, int64_t accessibilityId);
    WSError TransferAccessibilityChildTreeUnregister();
    WSError TransferAccessibilityDumpChildInfo(const std::vector<std::string>& params, std::vector<std::string>& info);
    void NotifySyncOn() override;
    void NotifyAsyncOn() override;
    WSError NotifyDensityFollowHost(DpiFollowStrategy dpiFollowStrategy, float densityValue = 1.0f);
    WSError UpdateSessionViewportConfig(const SessionViewportConfig& config);
    void TriggerBindModalUIExtension() override;
    void RegisterExtensionSessionEventCallback(const sptr<ExtensionSessionEventCallback>& extSessionEventCallback);
    WSError TransferKeyEventForConsumed(const std::shared_ptr<MMI::KeyEvent>& keyEvent, bool& isConsumed,
        bool& isTimeOut, bool isPreImeEvent = false);
    WSError TransferKeyEventAsync(const std::shared_ptr<MMI::KeyEvent>& keyEvent, bool isPreImeEvent = false);
    sptr<ExtensionSessionEventCallback> GetExtensionSessionEventCallback();
    WSError Background(bool isFromClient = false, const std::string& identityToken = "",
        bool isFromInnerkits = false) override;
    void NotifyExtensionEventAsync(uint32_t notifyEvent) override;
    WSError NotifyDumpInfo(const std::vector<std::string>& params, std::vector<std::string>& info);
    WSError SendExtensionData(MessageParcel& data, MessageParcel& reply, MessageOption& option) override;
    void SetIsTransparentUIExtension(bool isTransparentUIExtension)
    {
        isTransparentUIExtension_ = isTransparentUIExtension;
    }
    bool IsTransparentUIExtension() const { return isTransparentUIExtension_; }
    std::shared_ptr<RSUIContext> GetRSUIContext(const char* caller = "") override;

private:
    enum class SyncIpcStatus {
        OK,
        ALREADY_PENDING,
        QUEUE_NULL,
        TIMEOUT,
    };

    template <typename Ret, typename Task>
    SyncIpcStatus SubmitExtensionSyncIpc(const char* taskName,
        std::atomic<bool> ExtensionSession::* transferringFlag, Ret& retCode, Task&& task);

    /**
     * @brief Gets a fallback RSUIContext when the host RSUIContext is unavailable.
     *
     * A fallback RSUIDirector is lazily created from an available render session
     * and reused for subsequent calls. In the SCB process, the render session of
     * the target screen is used. In a nested UEC scenario, a render session
     * available in the current process is used.
     *
     * @return The fallback RSUIContext if available; otherwise, nullptr.
     */
    std::shared_ptr<RSUIContext> GetFallbackRSUIContext();

    /**
     * @brief Reads window start density from the Want of sessionInfo.
     *
     * The value may be stored as Integer/Float/Double in WantParams; each
     * GetXxxParam only matches its own type, so try Integer -> Float -> Double
     * in turn. Returns the density as float, or -1.0f if not found.
     */
    static float GetWindowStartDensityFromWant(const AAFwk::Want& want);

    /**
     * @brief Sends window start density to the session stage after a successful
     *        ConnectInner, reading the density from sessionInfo.want.
     */
    void SendWindowStartDensity(const sptr<ISessionStage>& sessionStage);

    sptr<ExtensionSessionEventCallback> extSessionEventCallback_ = nullptr;
    bool isFirstTriggerBindModal_ = true;
    std::atomic<bool> isTransferringComponentDataSync_ { false };
    std::atomic<bool> isTransferringAccessibilityDumpChildInfo_ { false };
    std::atomic<bool> isTransferringDumpInfo_ { false };
    sptr<ChannelDeathRecipient> channelDeath_ = nullptr;
    sptr<WindowEventChannelListener> channelListener_ = nullptr;
    std::shared_ptr<Extension::DataHandler> dataHandler_;
    bool isTransparentUIExtension_ = false;

    std::mutex directorMutex_;

    /**
     * @brief Fallback RSUIDirector used when no suitable RSUIContext can be
     *        obtained through the normal lookup paths.
     *
     * It is created temporarily from an available fallback RSUIContext and may
     * not be used if a valid RSUIContext is obtained from another source.
     */
    std::shared_ptr<RSUIDirector> fallbackRSUIDirector_;
    // Above guarded by directorMutex_
};
} // namespace OHOS::Rosen

#endif // OHOS_ROSEN_WINDOW_SCENE_EXTENSION_SESSION_H
