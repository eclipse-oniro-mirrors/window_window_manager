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

// Host-side implementation of the power manager replacements.

#include "display_power_mgr_client.h"
#include "power_mgr_client.h"
#include "power_stub.h"
#include "screenlock_manager.h"

#include <algorithm>

namespace OHOS::DmsHostTest {
PowerStub& PowerStub::Instance()
{
    // The product code may use the stub while its static objects are destroyed, after main() has
    // returned. The stub must still exist then.
    static PowerStub* instance = new PowerStub();
    return *instance;
}

void PowerStub::Reset()
{
    screenOn = true;
    foldScreenOn = true;
    screenLocked = false;
    suspendResult = PowerMgr::PowerErrors::ERR_OK;
    wakeupResult = PowerMgr::PowerErrors::ERR_OK;
    refreshActivityResult = PowerMgr::PowerErrors::ERR_OK;
    notifyBrightnessResult = 0;
    lockResult = 0;
    unlockResult = 0;
    forceTimingOutResult = PowerMgr::PowerErrors::ERR_OK;
    lockScreenResult = PowerMgr::PowerErrors::ERR_OK;
    calls.clear();
}

size_t PowerStub::CountCalls(const std::string& name) const
{
    return static_cast<size_t>(std::count_if(calls.begin(), calls.end(), [&name](const std::string& call) {
        if (name == "WakeupDevice") {
            return call.compare(0, 12, "WakeupDevice") == 0;
        }
        // A name that ends with a colon is a prefix, such as "WakeupDevice:".
        if (!name.empty() && name.back() == ':') {
            return call.compare(0, name.size(), name) == 0;
        }
        return call == name;
    }));
}
} // namespace OHOS::DmsHostTest

namespace OHOS {
namespace PowerMgr {
PowerMgrClient& PowerMgrClient::GetInstance()
{
    // Never destroyed: the product code may call this while its static objects are destroyed,
    // after main() has returned.
    static PowerMgrClient* client = new PowerMgrClient();
    return *client;
}

PowerErrors PowerMgrClient::SuspendDevice(SuspendDeviceType reason, bool suspendImmed, const std::string& apiVersion)
{
    (void)suspendImmed;
    (void)apiVersion;
    DmsHostTest::PowerStub& stub = DmsHostTest::PowerStub::Instance();
    stub.calls.push_back("SuspendDevice:" + std::to_string(static_cast<uint32_t>(reason)));
    if (stub.suspendResult == PowerErrors::ERR_OK) {
        stub.screenOn = false;
    }
    return stub.suspendResult;
}

PowerErrors PowerMgrClient::WakeupDevice(WakeupDeviceType reason, const std::string& detail,
    const std::string& apiVersion)
{
    (void)detail;
    (void)apiVersion;
    DmsHostTest::PowerStub& stub = DmsHostTest::PowerStub::Instance();
    stub.calls.push_back("WakeupDevice:" + std::to_string(static_cast<uint32_t>(reason)));
    if (stub.wakeupResult == PowerErrors::ERR_OK) {
        stub.screenOn = true;
    }
    return stub.wakeupResult;
}

void PowerMgrClient::WakeupDeviceAsync(WakeupDeviceType reason, const std::string& detail)
{
    (void)detail;
    DmsHostTest::PowerStub& stub = DmsHostTest::PowerStub::Instance();
    stub.calls.push_back("WakeupDeviceAsync:" + std::to_string(static_cast<uint32_t>(reason)));
    stub.screenOn = true;
}

bool PowerMgrClient::RefreshActivity(UserActivityType type)
{
    DmsHostTest::PowerStub& stub = DmsHostTest::PowerStub::Instance();
    stub.calls.push_back("RefreshActivity");
    return stub.refreshActivityResult == PowerErrors::ERR_OK;
}

PowerErrors PowerMgrClient::RefreshActivity(UserActivityType type, const std::string& refreshReason)
{
    (void)refreshReason;
    RefreshActivity(type);
    return DmsHostTest::PowerStub::Instance().refreshActivityResult;
}

PowerErrors PowerMgrClient::OverrideScreenOffTime(int64_t timeout)
{
    (void)timeout;
    DmsHostTest::PowerStub::Instance().calls.push_back("OverrideScreenOffTime");
    return PowerErrors::ERR_OK;
}

PowerErrors PowerMgrClient::RestoreScreenOffTime()
{
    DmsHostTest::PowerStub::Instance().calls.push_back("RestoreScreenOffTime");
    return PowerErrors::ERR_OK;
}

bool PowerMgrClient::IsScreenOn(bool needPrintLog)
{
    (void)needPrintLog;
    DmsHostTest::PowerStub& stub = DmsHostTest::PowerStub::Instance();
    stub.calls.push_back("IsScreenOn");
    return stub.screenOn;
}

PowerErrors PowerMgrClient::SetForceTimingOut(bool enabled)
{
    DmsHostTest::PowerStub::Instance().calls.push_back(std::string("SetForceTimingOut:") +
        (enabled ? "on" : "off"));
    return DmsHostTest::PowerStub::Instance().forceTimingOutResult;
}

PowerErrors PowerMgrClient::LockScreenAfterTimingOut(bool enabledLockScreen, bool checkLock,
    bool sendScreenOffEvent)
{
    (void)checkLock;
    (void)sendScreenOffEvent;
    DmsHostTest::PowerStub::Instance().calls.push_back(std::string("LockScreenAfterTimingOut:") +
        (enabledLockScreen ? "on" : "off"));
    return DmsHostTest::PowerStub::Instance().lockScreenResult;
}

bool PowerMgrClient::IsFoldScreenOn()
{
    DmsHostTest::PowerStub& stub = DmsHostTest::PowerStub::Instance();
    stub.calls.push_back("IsFoldScreenOn");
    return stub.foldScreenOn;
}
} // namespace PowerMgr

namespace DisplayPowerMgr {
bool DisplayPowerMgrClient::UpdateScreenPowerState(bool isScreenOn)
{
    DmsHostTest::PowerStub& stub = DmsHostTest::PowerStub::Instance();
    stub.calls.push_back(std::string("UpdateScreenPowerState:") + (isScreenOn ? "on" : "off"));
    return true;
}

int DisplayPowerMgrClient::NotifyBrightnessManagerScreenPowerStatus(uint32_t displayId, uint32_t status)
{
    DmsHostTest::PowerStub& stub = DmsHostTest::PowerStub::Instance();
    stub.calls.push_back("NotifyBrightnessManagerScreenPowerStatus");
    (void)displayId;
    (void)status;
    return stub.notifyBrightnessResult;
}
} // namespace DisplayPowerMgr

namespace ScreenLock {
sptr<ScreenLockManager> ScreenLockManager::GetInstance()
{
    static sptr<ScreenLockManager>* manager = new sptr<ScreenLockManager>(new ScreenLockManager());
    return *manager;
}

bool ScreenLockManager::IsScreenLocked()
{
    DmsHostTest::PowerStub& stub = DmsHostTest::PowerStub::Instance();
    stub.calls.push_back("IsScreenLocked");
    return stub.screenLocked;
}

int32_t ScreenLockManager::Lock(int32_t userId)
{
    (void)userId;
    DmsHostTest::PowerStub& stub = DmsHostTest::PowerStub::Instance();
    stub.calls.push_back("Lock");
    if (stub.lockResult == 0) {
        stub.screenLocked = true;
    }
    return stub.lockResult;
}

int32_t ScreenLockManager::Unlock(int32_t userId)
{
    (void)userId;
    DmsHostTest::PowerStub& stub = DmsHostTest::PowerStub::Instance();
    stub.calls.push_back("Unlock");
    if (stub.unlockResult == 0) {
        stub.screenLocked = false;
    }
    return stub.unlockResult;
}
} // namespace ScreenLock
} // namespace OHOS
