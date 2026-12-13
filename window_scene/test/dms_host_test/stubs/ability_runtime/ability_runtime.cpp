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

// Host-side implementation of the ability_runtime replacements.

#include "ability_connection.h"
#include "ability_runtime_stub.h"
#include "app_mgr_client.h"
#include "extension_manager_client.h"

#include <algorithm>

namespace OHOS::DmsHostTest {
namespace {
std::vector<sptr<AppExecFwk::IApplicationStateObserver>> LiveObservers()
{
    std::vector<sptr<AppExecFwk::IApplicationStateObserver>> observers;
    for (const auto& item : AbilityRuntimeStub::Instance().observers) {
        if (item.observer != nullptr) {
            observers.push_back(item.observer);
        }
    }
    return observers;
}

template <typename Data>
void Notify(void (AppExecFwk::IApplicationStateObserver::*event)(const Data&), const Data& data)
{
    for (const auto& observer : LiveObservers()) {
        ((*observer).*event)(data);
    }
}
} // namespace

AbilityRuntimeStub& AbilityRuntimeStub::Instance()
{
    // The product code may use the stub while its static objects are destroyed, after main() has
    // returned. The stub must still exist then.
    static AbilityRuntimeStub* instance = new AbilityRuntimeStub();
    return *instance;
}

void AbilityRuntimeStub::Reset()
{
    connectResult = ERR_OK;
    disconnectResult = ERR_OK;
    registerObserverResult = ERR_OK;
    unregisterObserverResult = ERR_OK;
    connectCalls.clear();
    disconnectCalls.clear();
    observers.clear();
    calls.clear();
}

size_t AbilityRuntimeStub::CountCalls(const std::string& name) const
{
    return static_cast<size_t>(std::count(calls.begin(), calls.end(), name));
}

void AbilityRuntimeStub::NotifyAbilityConnectDone(const sptr<IRemoteObject>& connect,
    const AppExecFwk::ElementName& element, int resultCode)
{
    sptr<AAFwk::IAbilityConnection> connection = iface_cast<AAFwk::IAbilityConnection>(connect);
    if (connection != nullptr) {
        connection->OnAbilityConnectDone(element, connect, resultCode);
    }
}

void AbilityRuntimeStub::NotifyAbilityDisconnectDone(const sptr<IRemoteObject>& connect,
    const AppExecFwk::ElementName& element, int resultCode)
{
    sptr<AAFwk::IAbilityConnection> connection = iface_cast<AAFwk::IAbilityConnection>(connect);
    if (connection != nullptr) {
        connection->OnAbilityDisconnectDone(element, resultCode);
    }
}

void AbilityRuntimeStub::NotifyForegroundApplicationChanged(const AppExecFwk::AppStateData& appStateData)
{
    Notify(&AppExecFwk::IApplicationStateObserver::OnForegroundApplicationChanged, appStateData);
}

void AbilityRuntimeStub::NotifyApplicationStateChanged(const AppExecFwk::AppStateData& appStateData)
{
    Notify(&AppExecFwk::IApplicationStateObserver::OnApplicationStateChanged, appStateData);
}

void AbilityRuntimeStub::NotifyAbilityStateChanged(const AppExecFwk::AbilityStateData& abilityStateData)
{
    Notify(&AppExecFwk::IApplicationStateObserver::OnAbilityStateChanged, abilityStateData);
}

void AbilityRuntimeStub::NotifyProcessCreated(const AppExecFwk::ProcessData& processData)
{
    Notify(&AppExecFwk::IApplicationStateObserver::OnProcessCreated, processData);
}

void AbilityRuntimeStub::NotifyProcessDied(const AppExecFwk::ProcessData& processData)
{
    Notify(&AppExecFwk::IApplicationStateObserver::OnProcessDied, processData);
}
} // namespace OHOS::DmsHostTest

namespace OHOS {
namespace AAFwk {
AbilityConnectionStub::AbilityConnectionStub() = default;

AbilityConnectionStub::~AbilityConnectionStub() = default;

int32_t AbilityConnectionStub::OnRemoteRequest(uint32_t code, MessageParcel& data, MessageParcel& reply,
    MessageOption& option)
{
    if (data.ReadInterfaceToken() != GetDescriptor()) {
        return ERR_INVALID_VALUE;
    }
    // On the host the element name is written as two strings: the bundle name and the ability
    // name.
    if (code == IAbilityConnection::ON_ABILITY_CONNECT_DONE) {
        std::string bundleName = data.ReadString();
        std::string abilityName = data.ReadString();
        sptr<IRemoteObject> remoteObject = data.ReadRemoteObject();
        int32_t resultCode = data.ReadInt32();
        OnAbilityConnectDone(AppExecFwk::ElementName(bundleName, abilityName), remoteObject, resultCode);
        return ERR_OK;
    }
    if (code == IAbilityConnection::ON_ABILITY_DISCONNECT_DONE) {
        std::string bundleName = data.ReadString();
        std::string abilityName = data.ReadString();
        int32_t resultCode = data.ReadInt32();
        OnAbilityDisconnectDone(AppExecFwk::ElementName(bundleName, abilityName), resultCode);
        return ERR_OK;
    }
    (void)reply;
    (void)option;
    return IPC_STUB_UNKNOW_TRANS_ERR;
}

} // namespace AAFwk

namespace AbilityRuntime {
void AbilityConnection::OnAbilityConnectDone(const AppExecFwk::ElementName& element,
    const sptr<IRemoteObject>& remoteObject, int resultCode)
{
    (void)element;
    std::lock_guard<std::mutex> lock(mutex_);
    remoteObject_ = remoteObject;
    resultCode_ = resultCode;
    connectionState_ = resultCode == ERR_OK ? CONNECTION_STATE_CONNECTED : CONNECTION_STATE_DISCONNECTED;
    for (const auto& callback : abilityConnectCallbackList_) {
        if (callback != nullptr) {
            callback->OnAbilityConnectDone(element, remoteObject, resultCode);
        }
    }
}

void AbilityConnection::OnAbilityDisconnectDone(const AppExecFwk::ElementName& element, int resultCode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    remoteObject_ = nullptr;
    resultCode_ = resultCode;
    connectionState_ = CONNECTION_STATE_DISCONNECTED;
    for (const auto& callback : abilityConnectCallbackList_) {
        if (callback != nullptr) {
            callback->OnAbilityDisconnectDone(element, resultCode);
        }
    }
}

void AbilityConnection::AddConnectCallback(const sptr<AbilityConnectCallback>& abilityConnectCallback)
{
    std::lock_guard<std::mutex> lock(mutex_);
    abilityConnectCallbackList_.push_back(abilityConnectCallback);
}

void AbilityConnection::RemoveConnectCallback(const sptr<AbilityConnectCallback>& abilityConnectCallback)
{
    std::lock_guard<std::mutex> lock(mutex_);
    abilityConnectCallbackList_.erase(
        std::remove(abilityConnectCallbackList_.begin(), abilityConnectCallbackList_.end(), abilityConnectCallback),
        abilityConnectCallbackList_.end());
}

void AbilityConnection::SetRemoteObject(const sptr<IRemoteObject>& remoteObject)
{
    std::lock_guard<std::mutex> lock(remoteObjectMutex_);
    remoteObject_ = remoteObject;
}

void AbilityConnection::SetResultCode(int resultCode)
{
    resultCode_ = resultCode;
}

void AbilityConnection::SetConnectionState(int connectionState)
{
    connectionState_ = connectionState;
}

sptr<IRemoteObject> AbilityConnection::GetRemoteObject() const
{
    return remoteObject_;
}

int AbilityConnection::GetResultCode() const
{
    return resultCode_;
}

int AbilityConnection::GetConnectionState() const
{
    return connectionState_;
}

std::vector<sptr<AbilityConnectCallback>> AbilityConnection::GetCallbackList()
{
    std::lock_guard<std::mutex> lock(mutex_);
    return abilityConnectCallbackList_;
}
} // namespace AbilityRuntime

namespace AppExecFwk {
AppMgrClient::AppMgrClient() = default;

AppMgrClient::~AppMgrClient() = default;

AppMgrClient& AppMgrClient::GetInstance()
{
    // Never destroyed: the product code may call this while its static objects are destroyed,
    // after main() has returned.
    static AppMgrClient* client = new AppMgrClient();
    return *client;
}

int32_t AppMgrClient::CheckCallingIsUserTestMode(const pid_t pid, bool& isUserTest)
{
    (void)pid;
    DmsHostTest::AbilityRuntimeStub& stub = DmsHostTest::AbilityRuntimeStub::Instance();
    stub.calls.push_back("CheckCallingIsUserTestMode");
    if (stub.userTestModeResult != ERR_OK) {
        return stub.userTestModeResult;
    }
    isUserTest = stub.isUserTestMode;
    return ERR_OK;
}

int32_t AppMgrClient::RegisterApplicationStateObserver(const sptr<IApplicationStateObserver>& observer,
    const std::vector<std::string>& bundleNameList)
{
    DmsHostTest::AbilityRuntimeStub& stub = DmsHostTest::AbilityRuntimeStub::Instance();
    stub.calls.push_back("RegisterApplicationStateObserver");
    if (stub.registerObserverResult != ERR_OK) {
        return stub.registerObserverResult;
    }
    stub.observers.push_back({ observer, bundleNameList });
    return ERR_OK;
}

int32_t AppMgrClient::UnregisterApplicationStateObserver(const sptr<IApplicationStateObserver>& observer)
{
    DmsHostTest::AbilityRuntimeStub& stub = DmsHostTest::AbilityRuntimeStub::Instance();
    stub.calls.push_back("UnregisterApplicationStateObserver");
    if (stub.unregisterObserverResult != ERR_OK) {
        return stub.unregisterObserverResult;
    }
    stub.observers.erase(std::remove_if(stub.observers.begin(), stub.observers.end(),
        [&observer](const DmsHostTest::AbilityRuntimeStub::Observer& item) {
            return item.observer == observer;
        }), stub.observers.end());
    return ERR_OK;
}
} // namespace AppExecFwk

namespace AAFwk {
ExtensionManagerClient& ExtensionManagerClient::GetInstance()
{
    static ExtensionManagerClient* instance = new ExtensionManagerClient();
    return *instance;
}

ErrCode ExtensionManagerClient::ConnectServiceExtensionAbility(const Want& want, const sptr<IRemoteObject>& connect,
    int32_t userId)
{
    return ConnectServiceExtensionAbility(want, connect, nullptr, userId);
}

ErrCode ExtensionManagerClient::ConnectServiceExtensionAbility(const Want& want, const sptr<IRemoteObject>& connect,
    const sptr<IRemoteObject>& callerToken, int32_t userId)
{
    DmsHostTest::AbilityRuntimeStub& stub = DmsHostTest::AbilityRuntimeStub::Instance();
    stub.calls.push_back("ConnectServiceExtensionAbility");
    if (stub.connectResult != ERR_OK) {
        return stub.connectResult;
    }
    stub.connectCalls.push_back({ want, connect, callerToken, userId });
    return ERR_OK;
}

ErrCode ExtensionManagerClient::DisconnectAbility(const sptr<IRemoteObject>& connect)
{
    DmsHostTest::AbilityRuntimeStub& stub = DmsHostTest::AbilityRuntimeStub::Instance();
    stub.calls.push_back("DisconnectAbility");
    stub.disconnectCalls.push_back(connect);
    return stub.disconnectResult;
}
} // namespace AAFwk
} // namespace OHOS
