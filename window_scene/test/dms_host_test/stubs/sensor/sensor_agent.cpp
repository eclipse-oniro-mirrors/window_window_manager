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

// Host-side implementation of the "sensor_agent.h" replacement.

#include "sensor_agent.h"

#include <algorithm>

#include "sensor_stub.h"

namespace OHOS::DmsHostTest {
SensorStub& SensorStub::Instance()
{
    // The product code may use the stub while its static objects are destroyed, after main() has
    // returned. The stub must still exist then.
    static SensorStub* instance = new SensorStub();
    return *instance;
}

void SensorStub::Reset()
{
    results.clear();
    calls.clear();
    subscriptions_.clear();
}

size_t SensorStub::CountCalls(const std::string& name) const
{
    return static_cast<size_t>(std::count_if(calls.begin(), calls.end(),
        [&name](const Call& call) { return call.name == name; }));
}

bool SensorStub::HasCall(const std::string& name, int32_t sensorTypeId) const
{
    return std::any_of(calls.begin(), calls.end(), [&name, sensorTypeId](const Call& call) {
        return call.name == name && call.sensorTypeId == sensorTypeId;
    });
}

bool SensorStub::IsSubscribed(int32_t sensorTypeId, const std::string& userName) const
{
    auto it = subscriptions_.find(sensorTypeId);
    if (it == subscriptions_.end()) {
        return false;
    }
    return std::any_of(it->second.begin(), it->second.end(), [&userName](const Subscription& item) {
        return userName.empty() || (item.user != nullptr && item.user->name == userName);
    });
}

bool SensorStub::IsActivated(int32_t sensorTypeId, const std::string& userName) const
{
    auto it = subscriptions_.find(sensorTypeId);
    if (it == subscriptions_.end()) {
        return false;
    }
    return std::any_of(it->second.begin(), it->second.end(), [&userName](const Subscription& item) {
        return item.activated && (userName.empty() || (item.user != nullptr && item.user->name == userName));
    });
}

void SensorStub::PostEvent(SensorEvent& event)
{
    auto it = subscriptions_.find(event.sensorTypeId);
    if (it == subscriptions_.end()) {
        return;
    }
    // The callbacks may subscribe or unsubscribe. Iterate over a copy of the list.
    std::vector<Subscription> subscriptions = it->second;
    for (const auto& item : subscriptions) {
        if (item.activated && item.user != nullptr && item.user->callback != nullptr) {
            item.user->callback(&event);
        }
    }
}

namespace {
int32_t Result(const std::string& name)
{
    auto& results = SensorStub::Instance().results;
    auto it = results.find(name);
    return it != results.end() ? it->second : 0;
}
} // namespace

int32_t SensorStub::RecordCall(const std::string& name, int32_t sensorTypeId, const SensorUser* user)
{
    calls.push_back({ name, sensorTypeId, user != nullptr ? user->name : "" });
    return Result(name);
}

int32_t SensorStub::Subscribe(int32_t sensorTypeId, const SensorUser* user)
{
    int32_t result = RecordCall("SubscribeSensor", sensorTypeId, user);
    if (result != 0 || user == nullptr) {
        return result;
    }
    auto& subscriptions = subscriptions_[sensorTypeId];
    if (std::none_of(subscriptions.begin(), subscriptions.end(), [user](const Subscription& item) {
            return item.user == user;
        })) {
        subscriptions.push_back({ user, false });
    }
    return result;
}

int32_t SensorStub::Unsubscribe(int32_t sensorTypeId, const SensorUser* user)
{
    int32_t result = RecordCall("UnsubscribeSensor", sensorTypeId, user);
    if (result != 0) {
        return result;
    }
    auto& subscriptions = subscriptions_[sensorTypeId];
    const auto subscribedBy = [user](const Subscription& item) {
        return item.user == user;
    };
    subscriptions.erase(
        std::remove_if(subscriptions.begin(), subscriptions.end(), subscribedBy), subscriptions.end());
    return result;
}

namespace {
using OHOS::DmsHostTest::SensorStub;
}

int32_t SensorStub::Activate(int32_t sensorTypeId, const SensorUser* user)
{
    int32_t result = RecordCall("ActivateSensor", sensorTypeId, user);
    if (result != 0) {
        return result;
    }
    SetActivated(sensorTypeId, user, true);
    return result;
}

int32_t SensorStub::Deactivate(int32_t sensorTypeId, const SensorUser* user)
{
    int32_t result = RecordCall("DeactivateSensor", sensorTypeId, user);
    if (result != 0) {
        return result;
    }
    SetActivated(sensorTypeId, user, false);
    return result;
}

void SensorStub::SetActivated(int32_t sensorTypeId, const SensorUser* user, bool activated)
{
    auto it = subscriptions_.find(sensorTypeId);
    if (it == subscriptions_.end()) {
        return;
    }
    for (auto& item : it->second) {
        if (item.user == user) {
            item.activated = activated;
        }
    }
}
} // namespace OHOS::DmsHostTest

int32_t GetAllSensors(SensorInfo** sensorInfo, int32_t* count)
{
    if (sensorInfo != nullptr) {
        *sensorInfo = nullptr;
    }
    if (count != nullptr) {
        *count = 0;
    }
    return 0;
}

int32_t SubscribeSensor(int32_t sensorTypeId, const SensorUser* user)
{
    return OHOS::DmsHostTest::SensorStub::Instance().Subscribe(sensorTypeId, user);
}

int32_t UnsubscribeSensor(int32_t sensorTypeId, const SensorUser* user)
{
    return OHOS::DmsHostTest::SensorStub::Instance().Unsubscribe(sensorTypeId, user);
}

int32_t SetBatch(int32_t sensorTypeId, const SensorUser* user, int64_t samplingInterval, int64_t reportInterval)
{
    (void)samplingInterval;
    (void)reportInterval;
    return OHOS::DmsHostTest::SensorStub::Instance().RecordCall("SetBatch", sensorTypeId, user);
}

int32_t ActivateSensor(int32_t sensorTypeId, const SensorUser* user)
{
    return OHOS::DmsHostTest::SensorStub::Instance().Activate(sensorTypeId, user);
}

int32_t DeactivateSensor(int32_t sensorTypeId, const SensorUser* user)
{
    return OHOS::DmsHostTest::SensorStub::Instance().Deactivate(sensorTypeId, user);
}

int32_t SetMode(int32_t sensorTypeId, const SensorUser* user, int32_t mode)
{
    (void)mode;
    return OHOS::DmsHostTest::SensorStub::Instance().RecordCall("SetMode", sensorTypeId, user);
}

int32_t SuspendSensors(int32_t pid)
{
    (void)pid;
    return 0;
}

int32_t ResumeSensors(int32_t pid)
{
    (void)pid;
    return 0;
}

void SetDeviceStatus(uint32_t deviceStatus)
{
    (void)deviceStatus;
}
