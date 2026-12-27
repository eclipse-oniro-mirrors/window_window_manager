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
 * Host-side replacement for "system_ability.h".
 * The framework part is kept: the virtual methods, Publish and the listener registration.
 * samgr itself is replaced by SamgrStub, see "samgr_stub.h". The macros have the same effect
 * as on the device.
 */
#ifndef DMS_HOST_TEST_STUBS_SAMGR_SYSTEM_ABILITY_H
#define DMS_HOST_TEST_STUBS_SAMGR_SYSTEM_ABILITY_H

#include <cstdint>
#include <string>
#include <vector>

#include "iremote_object.h"
#include "message_parcel.h"
#include "refbase.h"
#include "system_ability_on_demand_reason.h"

namespace OHOS::DmsHostTest {
class SystemAbilityRegistry;
}

namespace OHOS {

#define DECLEAR_SYSTEM_ABILITY(className) \
public: \
    virtual std::string GetClassName() override \
    { \
        return #className; \
    }
#define DECLEAR_BASE_SYSTEM_ABILITY(className) \
public: \
    virtual std::string GetClassName() = 0
#define DECLARE_SYSTEM_ABILITY(className) \
public: \
    virtual std::string GetClassName() override \
    { \
        return #className; \
    }
#define DECLARE_BASE_SYSTEM_ABILITY(className) \
public: \
    virtual std::string GetClassName() = 0

enum class SystemAbilityState {
    NOT_LOADED = 0,
    ACTIVE,
    IDLE,
};

class SystemAbility {
    DECLARE_BASE_SYSTEM_ABILITY(SystemAbility);
public:
    static bool MakeAndRegisterAbility(SystemAbility* systemAbility);
    bool AddSystemAbilityListener(int32_t systemAbilityId);
    bool RemoveSystemAbilityListener(int32_t systemAbilityId);
protected:
    virtual void OnDump();
    virtual void OnStart();
    virtual void OnStart(const SystemAbilityOnDemandReason& startReason);
    virtual int32_t OnIdle(const SystemAbilityOnDemandReason& idleReason);
    virtual void OnActive(const SystemAbilityOnDemandReason& activeReason);
    virtual void OnStop();
    virtual void OnStop(const SystemAbilityOnDemandReason& stopReason);
    virtual void OnAddSystemAbility(int32_t systemAbilityId, const std::string& deviceId);
    virtual void OnRemoveSystemAbility(int32_t systemAbilityId, const std::string& deviceId);
    virtual int32_t OnSvcCmd(int32_t fd, const std::vector<std::u16string>& args);
    sptr<IRemoteObject> GetSystemAbility(int32_t systemAbilityId);
    bool Publish(sptr<IRemoteObject> systemAbility);
    bool OnStartFail(int32_t errCode);
    bool CancelIdle();
    static void StopAbility(int32_t systemAbilityId);
    explicit SystemAbility(bool runOnCreate = false);
    explicit SystemAbility(int32_t systemAbilityId, bool runOnCreate = false);
    virtual ~SystemAbility();
    SystemAbilityState GetAbilityState();
    virtual void OnDeviceLevelChanged(int32_t type, int32_t level, std::string& action);
    virtual int32_t OnExtension(const std::string& extension, MessageParcel& data, MessageParcel& reply);
private:
    friend class DmsHostTest::SystemAbilityRegistry;
    int32_t systemAbilityId_;
    bool isRunning_;
    SystemAbilityState abilityState_;
};

} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_SAMGR_SYSTEM_ABILITY_H
