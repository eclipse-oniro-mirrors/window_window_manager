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

// Host-side implementation of the hilog replacement.

#include "log.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>

#include <securec.h>

namespace OHOS::DmsHostTest {
namespace {
LogLevel LevelFromName(const char* name)
{
    if (name == nullptr) {
        // The host did not set DMS_LL: nothing is printed.
        return LOG_LEVEL_MIN;
    }
    struct LevelName {
        const char* name;
        LogLevel level;
    };
    static const LevelName names[] = {
        { "NONE", LOG_LEVEL_MIN },
        { "DEBUG", LOG_DEBUG },
        { "INFO", LOG_INFO },
        { "WARN", LOG_WARN },
        { "ERROR", LOG_ERROR },
        { "FATAL", LOG_FATAL },
    };
    for (const auto& item : names) {
        if (std::strcmp(name, item.name) == 0) {
            return item.level;
        }
    }
    return LOG_WARN;
}

// Replaces the privacy markers of hilog, such as "%{private}s" or "%{public}d", by the plain
// conversion of printf.
std::string PlainFormat(const char* fmt)
{
    std::string result;
    if (fmt == nullptr) {
        return result;
    }
    for (const char* p = fmt; *p != '\0'; ++p) {
        result.push_back(*p);
        if (*p != '%' || p[1] != '{') {
            continue;
        }
        const char* end = std::strchr(p + 1, '}');
        if (end != nullptr) {
            p = end;
        }
    }
    return result;
}

class LogState {
public:
    static LogState& Instance()
    {
        // The product code may log while its static objects are destroyed, after main() has
        // returned. The state must still exist then.
        static LogState* instance = new LogState();
        return *instance;
    }

    LogState()
    {
        const char* level = std::getenv("DMS_LL");
        if (level != nullptr) {
            explicitlySet = true;
            outputLevel = LevelFromName(level);
        }
    }

    std::mutex mutex;
    HostTestLogCallback callback = nullptr;
    // LOG_LEVEL_MIN prints nothing: the log of the product code is off unless the host sets
    // DMS_LL, so that the output of a test run shows the test results only.
    LogLevel outputLevel = LOG_LEVEL_MIN;
    bool explicitlySet = false;
};

void Deliver(LogLevel level, unsigned int domain, const char* tag, const std::string& message)
{
    LogState& state = LogState::Instance();
    HostTestLogCallback callback = nullptr;
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        callback = state.callback;
    }
    if (callback != nullptr) {
        callback(level, domain, tag, message.c_str());
    }
}

void Write(LogLevel level, unsigned int domain, const char* tag, const std::string& message)
{
    LogState& state = LogState::Instance();
    LogLevel outputLevel;
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        if (!state.explicitlySet) {
            // Read late, so that a test main() can set the variable first.
            state.explicitlySet = true;
            state.outputLevel = LevelFromName(std::getenv("DMS_LL"));
        }
        outputLevel = state.outputLevel;
    }
    if (level >= outputLevel && outputLevel != LOG_LEVEL_MIN) {
        static const char* levelNames[] = { "MIN", "MIN", "MIN", "DEBUG", "INFO", "WARN", "ERROR", "FATAL" };
        const char* levelName = level <= LOG_FATAL ? levelNames[level] : "?";
        std::fprintf(stderr, "%s %06X %s: %s\n", levelName, domain, tag != nullptr ? tag : "", message.c_str());
    }
}
} // namespace

void SetHostTestLogCallback(HostTestLogCallback callback)
{
    LogState& state = LogState::Instance();
    std::lock_guard<std::mutex> lock(state.mutex);
    state.callback = callback;
}

void SetHostTestLogOutputLevel(LogLevel level)
{
    LogState& state = LogState::Instance();
    std::lock_guard<std::mutex> lock(state.mutex);
    state.outputLevel = level;
}
} // namespace OHOS::DmsHostTest

int HiLogVPrint(LogType type, LogLevel level, unsigned int domain, const char* tag, const char* fmt, va_list args)
{
    (void)type;
    std::string plainFormat = OHOS::DmsHostTest::PlainFormat(fmt);
    char buffer[2048];
    va_list copy;
    va_copy(copy, args);
    // The secure function answers -1 when the message does not fit into the buffer: the message
    // is dropped then, not cut.
    int length = vsnprintf_s(buffer, sizeof(buffer), sizeof(buffer) - 1, plainFormat.c_str(), copy);
    va_end(copy);
    std::string message = length > 0 ? std::string(buffer, static_cast<size_t>(length)) : "";
    OHOS::DmsHostTest::Deliver(level, domain, tag, message);
    OHOS::DmsHostTest::Write(level, domain, tag, message);
    return length;
}

int HiLogPrint(LogType type, LogLevel level, unsigned int domain, const char* tag, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    int result = HiLogVPrint(type, level, domain, tag, fmt, args);
    va_end(args);
    return result;
}

bool HiLogIsLoggable(unsigned int domain, const char* tag, LogLevel level)
{
    // Every record is delivered, because the callback of the framework may observe it.
    (void)domain;
    (void)tag;
    return level >= LOG_DEBUG && level <= LOG_FATAL;
}

namespace OHOS::HiviewDFX {
namespace {
int PrintLabel(LogLevel level, const HiLogLabel& label, const char* fmt, va_list args)
{
    return HiLogVPrint(label.type, level, label.domain, label.tag, fmt, args);
}
} // namespace

int HiLog::Debug(const HiLogLabel& label, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    int result = PrintLabel(LOG_DEBUG, label, fmt, args);
    va_end(args);
    return result;
}

int HiLog::Info(const HiLogLabel& label, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    int result = PrintLabel(LOG_INFO, label, fmt, args);
    va_end(args);
    return result;
}

int HiLog::Warn(const HiLogLabel& label, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    int result = PrintLabel(LOG_WARN, label, fmt, args);
    va_end(args);
    return result;
}

int HiLog::Error(const HiLogLabel& label, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    int result = PrintLabel(LOG_ERROR, label, fmt, args);
    va_end(args);
    return result;
}

int HiLog::Fatal(const HiLogLabel& label, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    int result = PrintLabel(LOG_FATAL, label, fmt, args);
    va_end(args);
    return result;
}
} // namespace OHOS::HiviewDFX
