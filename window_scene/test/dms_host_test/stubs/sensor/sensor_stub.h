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
 * State behind the "sensor_agent.h" replacement. This file does not exist on the device.
 *
 * - The sensor service does not run on the host. A sensor reports an event only when the test
 *   posts one with PostEvent or PostData.
 * - What the functions return to the product code comes from "results".
 * - Every call that the product code makes is recorded in "calls".
 */

#ifndef DMS_HOST_TEST_STUBS_SENSOR_STUB_H
#define DMS_HOST_TEST_STUBS_SENSOR_STUB_H

#include <algorithm>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "sensor_agent.h"

namespace OHOS::DmsHostTest {

class SensorStub {
public:
    static SensorStub& Instance();

    // One call that the product code has made.
    struct Call {
        std::string name;
        int32_t sensorTypeId = -1;
        std::string userName;
    };

    // Clears the results, the calls and the subscriptions.
    void Reset();

    // What a function returns to the product code, by name (SubscribeSensor, UnsubscribeSensor,
    // SetBatch, ActivateSensor, DeactivateSensor, SetMode). A name that is not in the map
    // returns 0, which is the success code.
    std::map<std::string, int32_t> results;

    // The calls that the product code has made, in order.
    std::vector<Call> calls;

    // How many recorded calls have the given name.
    size_t CountCalls(const std::string& name) const;

    // Whether the product code has made a call with the given name for the given sensor type.
    bool HasCall(const std::string& name, int32_t sensorTypeId) const;

    // Whether a user with the given name has subscribed to the sensor type. Every user matches
    // when userName is empty.
    bool IsSubscribed(int32_t sensorTypeId, const std::string& userName = "") const;

    // Whether a subscribed user with the given name has activated the sensor type.
    bool IsActivated(int32_t sensorTypeId, const std::string& userName = "") const;

    // Test entry: reports a sensor event to the callbacks of the product code, as the sensor
    // service does for the activated subscribers of the sensor type. The buffer that "event"
    // points to must live during the call.
    void PostEvent(SensorEvent& event);

    // Test entry: reports one record of type T for the sensor type. T is one of the data
    // structures of sensor_agent_type.h, such as PostureData or HallData.
    template <typename T>
    void PostData(int32_t sensorTypeId, const T& data, int64_t timestamp = 0)
    {
        static_assert(std::is_trivially_copyable<T>::value, "sensor data must be copyable as bytes");
        uint8_t buffer[sizeof(T)];
        std::copy_n(reinterpret_cast<const uint8_t*>(&data), sizeof(T), buffer);
        SensorEvent event;
        event.sensorTypeId = sensorTypeId;
        event.timestamp = timestamp;
        event.mode = SENSOR_ON_CHANGE;
        event.data = buffer;
        event.dataLen = sizeof(T);
        PostEvent(event);
    }

    // The behaviour of the functions of sensor_agent.h: record the call, return the configured
    // result and, when the result is the success code, change the subscription.
    int32_t Subscribe(int32_t sensorTypeId, const SensorUser* user);
    int32_t Unsubscribe(int32_t sensorTypeId, const SensorUser* user);
    int32_t Activate(int32_t sensorTypeId, const SensorUser* user);
    int32_t Deactivate(int32_t sensorTypeId, const SensorUser* user);
    int32_t RecordCall(const std::string& name, int32_t sensorTypeId, const SensorUser* user);

private:
    SensorStub() = default;

    void SetActivated(int32_t sensorTypeId, const SensorUser* user, bool activated);

    struct Subscription {
        const SensorUser* user = nullptr;
        bool activated = false;
    };

    std::map<int32_t, std::vector<Subscription>> subscriptions_;
};

} // namespace OHOS::DmsHostTest

#endif // DMS_HOST_TEST_STUBS_SENSOR_STUB_H
