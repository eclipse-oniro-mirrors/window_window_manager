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
 * Host-side replacement for sensors "sensor_agent.h".
 * The declarations are the ones of the device header. The sensor service is replaced by
 * SensorStub, see "sensor_stub.h".
 */
#ifndef DMS_HOST_TEST_STUBS_SENSOR_SENSOR_AGENT_H
#define DMS_HOST_TEST_STUBS_SENSOR_SENSOR_AGENT_H

#include "sensor_agent_type.h"

#ifdef __cplusplus
extern "C" {
#endif

int32_t GetAllSensors(SensorInfo** sensorInfo, int32_t* count);
int32_t SubscribeSensor(int32_t sensorTypeId, const SensorUser* user);
int32_t UnsubscribeSensor(int32_t sensorTypeId, const SensorUser* user);
int32_t SetBatch(int32_t sensorTypeId, const SensorUser* user, int64_t samplingInterval, int64_t reportInterval);
int32_t ActivateSensor(int32_t sensorTypeId, const SensorUser* user);
int32_t DeactivateSensor(int32_t sensorTypeId, const SensorUser* user);
int32_t SetMode(int32_t sensorTypeId, const SensorUser* user, int32_t mode);
int32_t SuspendSensors(int32_t pid);
int32_t ResumeSensors(int32_t pid);
void SetDeviceStatus(uint32_t deviceStatus);

#ifdef __cplusplus
}
#endif
#endif // DMS_HOST_TEST_STUBS_SENSOR_SENSOR_AGENT_H
