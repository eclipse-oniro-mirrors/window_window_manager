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
 * Host-side replacement for "hitrace_meter.h". Tracing is disabled on the host.
 * As in the device header, the functions have global names and C linkage.
 */

#ifndef DMS_HOST_TEST_STUBS_HITRACE_METER_H
#define DMS_HOST_TEST_STUBS_HITRACE_METER_H

#include <cstdarg>
#include <cstdint>

#ifdef __cplusplus
extern "C" {
#endif

enum HiTraceOutputLevel {
    HITRACE_LEVEL_INFO = 0,
    HITRACE_LEVEL_CRITICAL = 1,
    HITRACE_LEVEL_COMMERCIAL = 2,
    HITRACE_LEVEL_MAX = 3,
};

constexpr uint64_t HITRACE_TAG_NEVER = 0;
constexpr uint64_t HITRACE_TAG_ALWAYS = (1ULL << 0);
constexpr uint64_t HITRACE_TAG_WINDOW_MANAGER = (1ULL << 48);

inline void StartTrace(uint64_t tag, const char* value)
{
    (void)tag;
    (void)value;
}

inline void FinishTrace(uint64_t tag)
{
    (void)tag;
}

inline void StartTraceArgs(uint64_t tag, const char* fmt, ...)
{
    (void)tag;
    (void)fmt;
}

inline void StartTraceEx(HiTraceOutputLevel level, uint64_t tag, const char* value)
{
    (void)level;
    (void)tag;
    (void)value;
}

inline void FinishTraceEx(HiTraceOutputLevel level, uint64_t tag)
{
    (void)level;
    (void)tag;
}

class HiTraceMeterScope {
public:
    explicit HiTraceMeterScope(uint64_t tag, const char* name = nullptr)
    {
        (void)tag;
        (void)name;
    }
    ~HiTraceMeterScope() = default;
};

class HitraceMeterFmtScoped {
public:
    explicit HitraceMeterFmtScoped(uint64_t tag, const char* fmt, ...)
    {
        (void)tag;
        (void)fmt;
    }
    ~HitraceMeterFmtScoped() = default;
};

#ifdef __cplusplus
}
#endif

#define HITRACE_METER(tag, ...) ((void)0)
#define HITRACE_METER_NAME(name, ...) ((void)0)
#define HITRACE_METER_FMT(tag, fmt, ...) ((void)0)
#define HITRACE_METER_NAME_EXTEND(tag, name, ...) ((void)0)
#define HITRACE_START_TRACE(tag, value) ((void)0)
#define HITRACE_FINISH_TRACE(tag) ((void)0)
#define HITRACE_TIMESTAMP_METER(tag) ((void)0)

#endif // DMS_HOST_TEST_STUBS_HITRACE_METER_H
