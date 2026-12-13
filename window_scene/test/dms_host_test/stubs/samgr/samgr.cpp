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

// Host-side implementation of the samgr replacements.

#include "system_ability.h"

#include <algorithm>

#include "iservice_registry.h"
#include "samgr_registry.h"
#include "samgr_stub.h"

namespace OHOS::DmsHostTest {
SystemAbilityRegistry& SystemAbilityRegistry::Instance()
{
    static SystemAbilityRegistry* instance = new SystemAbilityRegistry();
    return *instance;
}

void SystemAbilityRegistry::AddAbility(SystemAbility* ability)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (std::find(abilities_.begin(), abilities_.end(), ability) == abilities_.end()) {
        abilities_.push_back(ability);
    }
}

void SystemAbilityRegistry::RemoveAbility(SystemAbility* ability)
{
    std::lock_guard<std::mutex> lock(mutex_);
    abilities_.erase(std::remove(abilities_.begin(), abilities_.end(), ability), abilities_.end());
    listeners_.erase(std::remove_if(listeners_.begin(), listeners_.end(),
        [ability](const Listener& item) { return item.ability == ability; }), listeners_.end());
}

void SystemAbilityRegistry::Clear()
{
    std::lock_guard<std::mutex> lock(mutex_);
    abilities_.clear();
    listeners_.clear();
}

void SystemAbilityRegistry::Start()
{
    std::vector<SystemAbility*> targets;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        targets = abilities_;
    }
    // The calls run without the lock, because they may register another ability or a listener.
    for (auto* ability : targets) {
        ability->OnStart();
    }
}

void SystemAbilityRegistry::Stop()
{
    std::vector<SystemAbility*> targets;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        targets = abilities_;
    }
    for (auto* ability : targets) {
        ability->OnStop();
    }
}

void SystemAbilityRegistry::AddListener(SystemAbility* ability, int32_t systemAbilityId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    listeners_.push_back({ ability, systemAbilityId });
}

void SystemAbilityRegistry::RemoveListener(SystemAbility* ability, int32_t systemAbilityId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    listeners_.erase(std::remove_if(listeners_.begin(), listeners_.end(),
        [ability, systemAbilityId](const Listener& item) {
            return item.ability == ability && item.systemAbilityId == systemAbilityId;
        }), listeners_.end());
}

void SystemAbilityRegistry::NotifyAdded(int32_t systemAbilityId, const std::string& deviceId)
{
    std::vector<SystemAbility*> targets;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (const auto& item : listeners_) {
            if (item.systemAbilityId == systemAbilityId && item.ability != nullptr) {
                targets.push_back(item.ability);
            }
        }
    }
    // The callbacks run without the lock, because they may register or remove a listener.
    for (auto* ability : targets) {
        ability->OnAddSystemAbility(systemAbilityId, deviceId);
    }
}

void SystemAbilityRegistry::NotifyRemoved(int32_t systemAbilityId, const std::string& deviceId)
{
    std::vector<SystemAbility*> targets;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (const auto& item : listeners_) {
            if (item.systemAbilityId == systemAbilityId && item.ability != nullptr) {
                targets.push_back(item.ability);
            }
        }
    }
    for (auto* ability : targets) {
        ability->OnRemoveSystemAbility(systemAbilityId, deviceId);
    }
}

SamgrStub& SamgrStub::Instance()
{
    // The product code may use samgr while its static objects are destroyed, after main() has
    // returned. The stub must still exist then.
    static SamgrStub* instance = new SamgrStub();
    return *instance;
}

void SamgrStub::Reset()
{
    addedListeners.clear();
    publishResult = true;
    publishedObjects.clear();
    abilities_.clear();
    // The abilities of the earlier test are gone, or stop being used right after the reset.
    SystemAbilityRegistry::Instance().Clear();
}

void SamgrStub::StartAbilities()
{
    SystemAbilityRegistry::Instance().Start();
}

void SamgrStub::StopAbilities()
{
    SystemAbilityRegistry::Instance().Stop();
}

void SamgrStub::Register(int32_t abilityId, const sptr<IRemoteObject>& object)
{
    abilities_[abilityId] = object;
}

void SamgrStub::Unregister(int32_t abilityId)
{
    abilities_.erase(abilityId);
}

sptr<IRemoteObject> SamgrStub::Get(int32_t abilityId) const
{
    auto it = abilities_.find(abilityId);
    return it != abilities_.end() ? it->second : nullptr;
}

void SamgrStub::NotifyAbilityAdded(int32_t abilityId, const std::string& deviceId)
{
    SystemAbilityRegistry::Instance().NotifyAdded(abilityId, deviceId);
}

void SamgrStub::NotifyAbilityRemoved(int32_t abilityId, const std::string& deviceId)
{
    SystemAbilityRegistry::Instance().NotifyRemoved(abilityId, deviceId);
}
} // namespace OHOS::DmsHostTest

namespace OHOS {
namespace {
class SystemAbilityManagerStub : public ISystemAbilityManager {
public:
    sptr<IRemoteObject> GetSystemAbility(int32_t systemAbilityId) override
    {
        return DmsHostTest::SamgrStub::Instance().Get(systemAbilityId);
    }

    sptr<IRemoteObject> CheckSystemAbility(int32_t systemAbilityId) override
    {
        return DmsHostTest::SamgrStub::Instance().Get(systemAbilityId);
    }

    sptr<IRemoteObject> CheckSystemAbility(int32_t systemAbilityId, bool& isExist) override
    {
        sptr<IRemoteObject> object = DmsHostTest::SamgrStub::Instance().Get(systemAbilityId);
        isExist = object != nullptr;
        return object;
    }

    int32_t RemoveSystemAbility(int32_t systemAbilityId) override
    {
        DmsHostTest::SamgrStub::Instance().Unregister(systemAbilityId);
        return 0;
    }

    sptr<IRemoteObject> AsObject() override
    {
        return nullptr;
    }
};
} // namespace

bool SystemAbility::MakeAndRegisterAbility(SystemAbility* systemAbility)
{
    if (systemAbility == nullptr) {
        return false;
    }
    DmsHostTest::SystemAbilityRegistry::Instance().AddAbility(systemAbility);
    return true;
}

bool SystemAbility::AddSystemAbilityListener(int32_t systemAbilityId)
{
    DmsHostTest::SystemAbilityRegistry::Instance().AddListener(this, systemAbilityId);
    DmsHostTest::SamgrStub::Instance().addedListeners.push_back(systemAbilityId);
    return true;
}

bool SystemAbility::RemoveSystemAbilityListener(int32_t systemAbilityId)
{
    DmsHostTest::SystemAbilityRegistry::Instance().RemoveListener(this, systemAbilityId);
    return true;
}

void SystemAbility::OnDump() {}

void SystemAbility::OnStart() {}

void SystemAbility::OnStart(const SystemAbilityOnDemandReason& startReason)
{
    (void)startReason;
}

int32_t SystemAbility::OnIdle(const SystemAbilityOnDemandReason& idleReason)
{
    (void)idleReason;
    return 0;
}

void SystemAbility::OnActive(const SystemAbilityOnDemandReason& activeReason)
{
    (void)activeReason;
}

void SystemAbility::OnStop() {}

void SystemAbility::OnStop(const SystemAbilityOnDemandReason& stopReason)
{
    (void)stopReason;
}

void SystemAbility::OnAddSystemAbility(int32_t systemAbilityId, const std::string& deviceId)
{
    (void)systemAbilityId;
    (void)deviceId;
}

void SystemAbility::OnRemoveSystemAbility(int32_t systemAbilityId, const std::string& deviceId)
{
    (void)systemAbilityId;
    (void)deviceId;
}

int32_t SystemAbility::OnSvcCmd(int32_t fd, const std::vector<std::u16string>& args)
{
    (void)fd;
    (void)args;
    return 0;
}

sptr<IRemoteObject> SystemAbility::GetSystemAbility(int32_t systemAbilityId)
{
    return DmsHostTest::SamgrStub::Instance().Get(systemAbilityId);
}

bool SystemAbility::Publish(sptr<IRemoteObject> systemAbility)
{
    DmsHostTest::SamgrStub& stub = DmsHostTest::SamgrStub::Instance();
    if (stub.publishResult && systemAbility != nullptr) {
        stub.publishedObjects.push_back(systemAbility);
    }
    return stub.publishResult;
}

bool SystemAbility::OnStartFail(int32_t errCode)
{
    (void)errCode;
    return true;
}

bool SystemAbility::CancelIdle()
{
    return true;
}

void SystemAbility::StopAbility(int32_t systemAbilityId)
{
    (void)systemAbilityId;
}

SystemAbility::SystemAbility(bool runOnCreate) : systemAbilityId_(-1), isRunning_(!runOnCreate),
    abilityState_(SystemAbilityState::IDLE)
{
    DmsHostTest::SystemAbilityRegistry::Instance().AddAbility(this);
}

SystemAbility::SystemAbility(int32_t systemAbilityId, bool runOnCreate) : SystemAbility(runOnCreate)
{
    systemAbilityId_ = systemAbilityId;
}

SystemAbility::~SystemAbility()
{
    DmsHostTest::SystemAbilityRegistry::Instance().RemoveAbility(this);
}

SystemAbilityState SystemAbility::GetAbilityState()
{
    return abilityState_;
}

void SystemAbility::OnDeviceLevelChanged(int32_t type, int32_t level, std::string& action)
{
    (void)type;
    (void)level;
    (void)action;
}

int32_t SystemAbility::OnExtension(const std::string& extension, MessageParcel& data, MessageParcel& reply)
{
    (void)extension;
    (void)data;
    (void)reply;
    return 0;
}

sptr<ISystemAbilityManager> SystemAbilityManagerClient::GetSystemAbilityManager()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (systemAbilityManager_ == nullptr) {
        systemAbilityManager_ = sptr<ISystemAbilityManager>(new SystemAbilityManagerStub());
    }
    return systemAbilityManager_;
}
} // namespace OHOS
