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

#ifndef OHOS_ROSEN_WM_TRACEPOINT_H
#define OHOS_ROSEN_WM_TRACEPOINT_H

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <mutex>
#include <string>

namespace OHOS {
namespace Rosen {

enum class WmTracePointState : uint8_t {
    INACTIVE = 0,
    ACTIVE,
};

enum class WmTracePointType : uint8_t {
    CALLBACK = 0,
    ABORT,
    RESET,
    PAUSE,
};

enum class WmTracePointId : uint32_t {
    DMS_CREATE_VIRTUAL_SCREEN_RS_CREATE = 0,
    DMS_RESIZE_VIRTUAL_SCREEN_RS_RESIZE,
    COUNT,
};

struct WmTracePointInfo;
struct WmTracePointParam;
using WmTracePointHook = void (*)(WmTracePointParam*, ...);

struct WmTracePointParam {
    WmTracePointInfo* tracePoint = nullptr;
    std::string userParam;
    uint64_t pauseMs = 0;
};

struct WmTracePointInfo {
    WmTracePointId id { WmTracePointId::COUNT };
    const char* name = nullptr;
    const char* description = nullptr;
    std::atomic<WmTracePointState> state { WmTracePointState::INACTIVE };
    std::atomic<WmTracePointType> type { WmTracePointType::CALLBACK };
    WmTracePointParam param;
    std::atomic<uint64_t> timeCalled { 0 };
    std::atomic<uint64_t> timeAlive { 0 };
    uint64_t configuredHits = 0;
    WmTracePointHook fnHook = nullptr;
    mutable std::mutex mutex;
};

class WmTracePoint final {
public:
    static WmTracePoint& GetInstance();

    int32_t RegisterTracePoint(WmTracePointId id, const char* name, const char* description,
        WmTracePointHook hook);
    static WmTracePointInfo* GetTracePoint(WmTracePointId id);
    static bool IsTracePointActive(WmTracePointInfo* tracePoint);
    static void PauseTracePoint(const WmTracePointInfo* tracePoint);
    static void CompleteTracePoint(WmTracePointInfo* tracePoint);

    std::string ActivateTracePoint(const std::string& name, const std::string& typeStr,
        uint64_t aliveNum, const std::string& userParam);
    std::string DeactivateTracePoint(const std::string& name);
    std::string DeactivateAllTracePoints();
    std::string QueryTracePoint(const std::string& name);
    std::string QueryAllTracePoints();

private:
    WmTracePoint();
    ~WmTracePoint() = default;
    WmTracePoint(const WmTracePoint&) = delete;
    WmTracePoint& operator=(const WmTracePoint&) = delete;

    static void WriteUint64Hook(WmTracePointParam* param, ...);
    static void WriteInt32Hook(WmTracePointParam* param, ...);
    WmTracePointId NameToId(const std::string& name) const;

    std::array<WmTracePointInfo, static_cast<size_t>(WmTracePointId::COUNT)> tracePoints_;
};

} // namespace Rosen
} // namespace OHOS

// clang-format off
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define WM_TP_REG(name, desc, hook) \
    RegisterTracePoint(WmTracePointId::name, #name, desc, hook)
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define WM_TP_INTERNAL_CALLBACK(...) \
    do { \
        wmTpInfo->fnHook(&wmTpInfo->param, __VA_ARGS__); \
        ::OHOS::Rosen::WmTracePoint::CompleteTracePoint(wmTpInfo); \
        wmTpRunOriginal = false; \
    } while (0)
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define WM_TP_INTERNAL_PAUSE \
    do { \
        ::OHOS::Rosen::WmTracePoint::PauseTracePoint(wmTpInfo); \
        ::OHOS::Rosen::WmTracePoint::CompleteTracePoint(wmTpInfo); \
    } while (0)
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define WM_TP_INTERNAL_DISPATCH(...) \
    switch (wmTpInfo->type.load()) { \
        case ::OHOS::Rosen::WmTracePointType::CALLBACK: WM_TP_INTERNAL_CALLBACK(__VA_ARGS__); break; \
        case ::OHOS::Rosen::WmTracePointType::ABORT: std::abort(); \
        case ::OHOS::Rosen::WmTracePointType::RESET: \
            static_cast<void>(std::system("reboot")); wmTpRunOriginal = false; break; \
        case ::OHOS::Rosen::WmTracePointType::PAUSE: WM_TP_INTERNAL_PAUSE; break; \
        default: break; \
    }
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define WM_TP_START(name, ...) \
    do { \
        static auto* wmTpInfo = ::OHOS::Rosen::WmTracePoint::GetTracePoint( \
            ::OHOS::Rosen::WmTracePointId::name); \
        bool wmTpRunOriginal = true; \
        if (wmTpInfo != nullptr && wmTpInfo->state.load() == ::OHOS::Rosen::WmTracePointState::ACTIVE && \
            ::OHOS::Rosen::WmTracePoint::IsTracePointActive(wmTpInfo)) { \
            WM_TP_INTERNAL_DISPATCH(__VA_ARGS__); \
        } \
        if (wmTpRunOriginal) { \
            static_cast<void>(0)
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define WM_TP_END \
        } \
    } while (0)
// clang-format on

#endif // OHOS_ROSEN_WM_TRACEPOINT_H
