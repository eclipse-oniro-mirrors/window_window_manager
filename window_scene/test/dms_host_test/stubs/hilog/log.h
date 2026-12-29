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
 * Host-side replacement for the hilog headers "log_c.h" and "log_cpp.h".
 * The names are the ones of the device: the enumerations and the functions of the C interface are
 * global, HiLogLabel and HiLog are in OHOS::HiviewDFX.
 *
 * Logs go to stderr. The lowest level that is printed is taken from the environment variable
 * DMS_LL (DEBUG, INFO, WARN, ERROR, FATAL or NONE). Without the variable nothing
 * is printed, so that the output of a test run shows the test results only; an unknown value
 * prints WARN and above.
 * A callback registered from the test framework receives every record, whatever the level.
 */

#ifndef DMS_HOST_TEST_STUBS_HILOG_LOG_H
#define DMS_HOST_TEST_STUBS_HILOG_LOG_H

#include <cstdarg>
#include <cstdint>

enum LogType {
    LOG_TYPE_MIN = 0,
    LOG_APP = 0,
    LOG_INIT = 1,
    LOG_CORE = 3,
    LOG_KMSG = 4,
    LOG_ONLY_PRERELEASE = 5,
    LOG_TYPE_MAX
};

enum LogLevel {
    LOG_LEVEL_MIN = 0,
    LOG_DEBUG = 3,
    LOG_INFO = 4,
    LOG_WARN = 5,
    LOG_ERROR = 6,
    LOG_FATAL = 7,
    LOG_LEVEL_MAX
};

#ifdef __cplusplus
extern "C" {
#endif

int HiLogPrint(LogType type, LogLevel level, unsigned int domain, const char* tag, const char* fmt, ...);
int HiLogVPrint(LogType type, LogLevel level, unsigned int domain, const char* tag, const char* fmt, va_list args);
bool HiLogIsLoggable(unsigned int domain, const char* tag, LogLevel level);

// Same definition as in the device header: the check of the level happens inside HiLogPrint.
#define HILOG_IMPL(type, level, domain, tag, fmt, ...) HiLogPrint(type, level, domain, tag, fmt, ##__VA_ARGS__)

#define HILOG_DEBUG(type, ...) ((void)HiLogPrint((type), LOG_DEBUG, LOG_DOMAIN, LOG_TAG, ##__VA_ARGS__))
#define HILOG_INFO(type, ...) ((void)HiLogPrint((type), LOG_INFO, LOG_DOMAIN, LOG_TAG, ##__VA_ARGS__))
#define HILOG_WARN(type, ...) ((void)HiLogPrint((type), LOG_WARN, LOG_DOMAIN, LOG_TAG, ##__VA_ARGS__))
#define HILOG_ERROR(type, ...) ((void)HiLogPrint((type), LOG_ERROR, LOG_DOMAIN, LOG_TAG, ##__VA_ARGS__))
#define HILOG_FATAL(type, ...) ((void)HiLogPrint((type), LOG_FATAL, LOG_DOMAIN, LOG_TAG, ##__VA_ARGS__))

#ifdef __cplusplus
}

namespace OHOS::HiviewDFX {
using HiLogLabel = struct {
    LogType type;
    unsigned int domain;
    const char* tag;
};

class HiLog final {
public:
    static int Debug(const HiLogLabel& label, const char* fmt, ...);
    static int Info(const HiLogLabel& label, const char* fmt, ...);
    static int Warn(const HiLogLabel& label, const char* fmt, ...);
    static int Error(const HiLogLabel& label, const char* fmt, ...);
    static int Fatal(const HiLogLabel& label, const char* fmt, ...);
};
} // namespace OHOS::HiviewDFX

#define HiLogDebug(label, fmt, ...) HILOG_IMPL(label.type, LOG_DEBUG, label.domain, label.tag, fmt, ##__VA_ARGS__)
#define HiLogInfo(label, fmt, ...) HILOG_IMPL(label.type, LOG_INFO, label.domain, label.tag, fmt, ##__VA_ARGS__)
#define HiLogWarn(label, fmt, ...) HILOG_IMPL(label.type, LOG_WARN, label.domain, label.tag, fmt, ##__VA_ARGS__)
#define HiLogError(label, fmt, ...) HILOG_IMPL(label.type, LOG_ERROR, label.domain, label.tag, fmt, ##__VA_ARGS__)
#define HiLogFatal(label, fmt, ...) HILOG_IMPL(label.type, LOG_FATAL, label.domain, label.tag, fmt, ##__VA_ARGS__)

// Test entries, not part of the device interface.
namespace OHOS::DmsHostTest {
// Receives level, domain, tag and the formatted message of every record.
using HostTestLogCallback = void (*)(LogLevel, unsigned int, const char*, const char*);
void SetHostTestLogCallback(HostTestLogCallback callback);
// Sets the lowest level that is printed to stderr. The argument LOG_LEVEL_MIN switches the output off.
void SetHostTestLogOutputLevel(LogLevel level);
} // namespace OHOS::DmsHostTest
#endif

#endif // DMS_HOST_TEST_STUBS_HILOG_LOG_H
