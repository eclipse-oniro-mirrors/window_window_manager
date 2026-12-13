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
 * Host-side replacement for sensors "sensor_agent_type.h".
 * The enumerations and the structures have the layout of the device header. Only the ones that
 * the host build uses are kept.
 */

#ifndef DMS_HOST_TEST_STUBS_SENSOR_AGENT_TYPE_H
#define DMS_HOST_TEST_STUBS_SENSOR_AGENT_TYPE_H

#include <stdint.h>
#include <string>
#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif
#ifndef NAME_MAX_LEN
#define NAME_MAX_LEN 128
#endif
#ifndef SENSOR_USER_DATA_SIZE
#define SENSOR_USER_DATA_SIZE 104
#endif
#ifndef VERSION_MAX_LEN
#define VERSION_MAX_LEN 16
#endif
typedef enum SensorTypeId {
    SENSOR_TYPE_ID_NONE = 0,
    SENSOR_TYPE_ID_ACCELEROMETER = 1,
    SENSOR_TYPE_ID_GYROSCOPE = 2,
    SENSOR_TYPE_ID_AMBIENT_LIGHT = 5,
    SENSOR_TYPE_ID_MAGNETIC_FIELD = 6,
    SENSOR_TYPE_ID_CAPACITIVE = 7,
    SENSOR_TYPE_ID_BAROMETER = 8,
    SENSOR_TYPE_ID_TEMPERATURE = 9,
    SENSOR_TYPE_ID_HALL = 10,
    SENSOR_TYPE_ID_GESTURE = 11,
    SENSOR_TYPE_ID_PROXIMITY = 12,
    SENSOR_TYPE_ID_HUMIDITY = 13,
    SENSOR_TYPE_ID_COLOR = 14,
    SENSOR_TYPE_ID_SAR = 15,
    SENSOR_TYPE_ID_AMBIENT_LIGHT1 = 16,
    SENSOR_TYPE_ID_HALL_EXT = 17,
    SENSOR_TYPE_ID_PROXIMITY1 = 18,
    SENSOR_TYPE_ID_PHYSICAL_MAX = 0xFF,
    SENSOR_TYPE_ID_ORIENTATION = 256,
    SENSOR_TYPE_ID_GRAVITY = 257,
    SENSOR_TYPE_ID_LINEAR_ACCELERATION = 258,
    SENSOR_TYPE_ID_ROTATION_VECTOR = 259,
    SENSOR_TYPE_ID_AMBIENT_TEMPERATURE = 260,
    SENSOR_TYPE_ID_MAGNETIC_FIELD_UNCALIBRATED = 261,
    SENSOR_TYPE_ID_GAME_ROTATION_VECTOR = 262,
    SENSOR_TYPE_ID_GYROSCOPE_UNCALIBRATED = 263,
    SENSOR_TYPE_ID_SIGNIFICANT_MOTION = 264,
    SENSOR_TYPE_ID_PEDOMETER_DETECTION = 265,
    SENSOR_TYPE_ID_PEDOMETER = 266,
    SENSOR_TYPE_ID_POSTURE = 267,
    SENSOR_TYPE_ID_HEADPOSTURE = 268,
    SENSOR_TYPE_ID_DROP_DETECTION = 269,
    SENSOR_TYPE_ID_GEOMAGNETIC_ROTATION_VECTOR = 277,
    SENSOR_TYPE_ID_HEART_RATE = 278,
    SENSOR_TYPE_ID_DEVICE_ORIENTATION = 279,
    SENSOR_TYPE_ID_WEAR_DETECTION = 280,
    SENSOR_TYPE_ID_ACCELEROMETER_UNCALIBRATED = 281,
    SENSOR_TYPE_ID_RPC = 282,
    SENSOR_TYPE_ID_FUSION_PRESSURE = 283,
    SENSOR_TYPE_ID_MAX = 300,
} SensorTypeId;
typedef struct SensorInfo {
    char sensorName[NAME_MAX_LEN];
    char vendorName[NAME_MAX_LEN];
    char firmwareVersion[VERSION_MAX_LEN];
    char hardwareVersion[VERSION_MAX_LEN];
    int32_t sensorTypeId = -1;
    int32_t sensorId = -1;
    float maxRange = 0.0;
    float precision = 0.0;
    float power = 0.0;
    int64_t minSamplePeriod = -1;
    int64_t maxSamplePeriod = -1;
    int32_t deviceId = -1;
    int32_t location = -1;
    int32_t sensorIndex = -1;
    bool isMockSensor = false;
} SensorInfo;
typedef struct SensorEvent {
    int32_t sensorTypeId = -1;
    int32_t version = -1;
    int64_t timestamp = -1;
    int32_t option = -1;
    int32_t mode = -1;
    uint8_t *data = nullptr;
    uint32_t dataLen = 0;
    int32_t deviceId = -1;
    int32_t sensorId = -1;
    int32_t location = -1;
} SensorEvent;
typedef void (*RecordSensorCallback)(SensorEvent *event);
typedef struct SensorStatusEvent {
    int64_t timestamp = -1;
    int32_t sensorType = -1;
    int32_t sensorId = -1;
    bool isSensorOnline = false;
    int32_t deviceId = -1;
    std::string deviceName = "";
    int32_t location = -1;
} SensorStatusEvent;
typedef void (*SensorPlugCallback)(SensorStatusEvent *statusEvent);
typedef struct UserData {
    char userData[SENSOR_USER_DATA_SIZE];
} UserData;
typedef struct SensorUser {
    char name[NAME_MAX_LEN];
    RecordSensorCallback callback;
    SensorPlugCallback plugCallback;
    UserData *userData = nullptr;
} SensorUser;
typedef enum SensorMode {
    SENSOR_DEFAULT_MODE = 0,
    SENSOR_REALTIME_MODE = 1,
    SENSOR_ON_CHANGE = 2,
    SENSOR_ONE_SHOT = 3,
    SENSOR_FIFO_MODE = 4,
    SENSOR_MODE_MAX2,
} SensorMode;
typedef struct GravityData {
    float x = 0.0;
    float y = 0.0;
    float z = 0.0;
} GravityData;
typedef struct HallData {
    float status = 0.0;
} HallData;
typedef struct PostureData {
    float gxm = 0.0f;
    float gym = 0.0f;
    float gzm = 0.0f;
    float gxs = 0.0f;
    float gys = 0.0f;
    float gzs = 0.0f;
    float angle = 0.0f;
    float screenAndPostureStatus = 0.0f;
    float gxt = 0.0f;
    float gyt = 0.0f;
    float gzt = 0.0f;
    float abAngle = 0.0f;
    float abFoldedState = 0.0f;
} PostureData;
#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif

#endif // DMS_HOST_TEST_STUBS_SENSOR_AGENT_TYPE_H
