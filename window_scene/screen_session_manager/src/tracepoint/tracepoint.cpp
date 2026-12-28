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

#include "tracepoint/tracepoint.h"

#include <cstdarg>
#include <chrono>
#include <cstdlib>
#include <sstream>
#include <thread>

#include "window_manager_hilog.h"

namespace OHOS {
namespace Rosen {
namespace {

constexpr int32_t K_TP_OK = 0;
constexpr int32_t K_TP_ERROR = -1;
constexpr uint64_t K_DEFAULT_PAUSE_MS = 1000;

std::string BuildTpResult(const std::string& op, const std::string& point, bool ok, const std::string& message = "")
{
    std::string result = "{\"status\":\"";
    result += ok ? "ok" : "error";
    result += "\",\"op\":\"";
    result += op;
    result += "\"";
    if (!point.empty()) {
        result += ",\"point\":\"";
        result += point;
        result += "\"";
    }
    if (!message.empty()) {
        result += ",\"message\":\"";
        result += message;
        result += "\"";
    }
    result += "}";
    return result;
}

WmTracePointType ParseTypeString(const std::string& typeStr)
{
    if (typeStr == "pause") {
        return WmTracePointType::PAUSE;
    }
    if (typeStr == "abort") {
        return WmTracePointType::ABORT;
    }
    if (typeStr == "reset") {
        return WmTracePointType::RESET;
    }
    return WmTracePointType::CALLBACK;
}

int64_t ParseFirstInt64(const std::string& text, int64_t fallback)
{
    std::istringstream iss(text);
    int64_t value = 0;
    if (iss >> value) {
        return value;
    }
    return fallback;
}
} // namespace

WmTracePoint& WmTracePoint::GetInstance()
{
    static WmTracePoint instance;
    return instance;
}

WmTracePoint::WmTracePoint()
{
    (void)WM_TP_REG(DMS_CREATE_VIRTUAL_SCREEN_RS_CREATE,
                    "CreateVirtualScreen RenderService call",
                    &WmTracePoint::WriteUint64Hook);
    (void)WM_TP_REG(DMS_RESIZE_VIRTUAL_SCREEN_RS_RESIZE,
                    "ResizeVirtualScreen RenderService call",
                    &WmTracePoint::WriteInt32Hook);
}

int32_t WmTracePoint::RegisterTracePoint(WmTracePointId id, const char* name,
    const char* description, WmTracePointHook hook)
{
    auto idx = static_cast<size_t>(id);
    if (idx >= static_cast<size_t>(WmTracePointId::COUNT) ||
        name == nullptr || description == nullptr || hook == nullptr) {
        return K_TP_ERROR;
    }
    auto& tp = tracePoints_[idx];
    if (tp.name != nullptr) {
        return K_TP_ERROR;
    }
    tp.id = id;
    tp.name = name;
    tp.description = description;
    tp.fnHook = hook;
    tp.param.tracePoint = &tp;
    return K_TP_OK;
}

WmTracePointId WmTracePoint::NameToId(const std::string& name) const
{
    for (const auto& tp : tracePoints_) {
        if (name == tp.name) {
            return tp.id;
        }
    }
    return WmTracePointId::COUNT;
}

WmTracePointInfo* WmTracePoint::GetTracePoint(WmTracePointId id)
{
    auto idx = static_cast<size_t>(id);
    if (idx >= static_cast<size_t>(WmTracePointId::COUNT)) {
        return nullptr;
    }
    return &GetInstance().tracePoints_[idx];
}

bool WmTracePoint::IsTracePointActive(WmTracePointInfo* tracePoint)
{
    if (tracePoint == nullptr) {
        return false;
    }
    std::lock_guard<std::mutex> lock(tracePoint->mutex);
    return tracePoint->state.load() == WmTracePointState::ACTIVE;
}

void WmTracePoint::PauseTracePoint(const WmTracePointInfo* tracePoint)
{
    if (tracePoint == nullptr) {
        return;
    }
    uint64_t pauseMs = 0;
    {
        std::lock_guard<std::mutex> lock(tracePoint->mutex);
        pauseMs = tracePoint->param.pauseMs;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(pauseMs));
}

void WmTracePoint::CompleteTracePoint(WmTracePointInfo* tracePoint)
{
    if (tracePoint == nullptr) {
        return;
    }
    tracePoint->timeCalled.fetch_add(1);
    uint64_t remaining = tracePoint->timeAlive.load();
    while (remaining > 0) {
        if (tracePoint->timeAlive.compare_exchange_weak(remaining, remaining - 1)) {
            if (remaining == 1) {
                tracePoint->state.store(WmTracePointState::INACTIVE);
            }
            return;
        }
    }
}

void WmTracePoint::WriteUint64Hook(WmTracePointParam* param, ...)
{
    if (param == nullptr || param->tracePoint == nullptr) {
        return;
    }
    va_list args;
    va_start(args, param);
    uint64_t* result = va_arg(args, uint64_t*);
    va_end(args);
    if (result == nullptr) {
        return;
    }
    uint64_t value = static_cast<uint64_t>(ParseFirstInt64(param->userParam, 0));
    std::lock_guard<std::mutex> lock(param->tracePoint->mutex);
    *result = value;
}

void WmTracePoint::WriteInt32Hook(WmTracePointParam* param, ...)
{
    if (param == nullptr || param->tracePoint == nullptr) {
        return;
    }
    va_list args;
    va_start(args, param);
    int32_t* result = va_arg(args, int32_t*);
    va_end(args);
    if (result == nullptr) {
        return;
    }
    int32_t value = static_cast<int32_t>(ParseFirstInt64(param->userParam, 0));
    std::lock_guard<std::mutex> lock(param->tracePoint->mutex);
    *result = value;
}

std::string WmTracePoint::ActivateTracePoint(const std::string& name, const std::string& typeStr,
    uint64_t aliveNum, const std::string& userParam)
{
    WmTracePointId id = NameToId(name);
    if (id == WmTracePointId::COUNT) {
        return BuildTpResult("activatetp", name, false, "trace point is not registered");
    }
    if (aliveNum == 0) {
        aliveNum = 1;
    }
    WmTracePointType type = ParseTypeString(typeStr);
    uint64_t pauseMs = K_DEFAULT_PAUSE_MS;
    if (type == WmTracePointType::PAUSE) {
        pauseMs = static_cast<uint64_t>(ParseFirstInt64(userParam, static_cast<int64_t>(K_DEFAULT_PAUSE_MS)));
        if (pauseMs == 0) {
            pauseMs = K_DEFAULT_PAUSE_MS;
        }
    }
    WmTracePointInfo* tracePoint = &tracePoints_[static_cast<size_t>(id)];
    std::lock_guard<std::mutex> lock(tracePoint->mutex);
    tracePoint->param.userParam = userParam;
    tracePoint->param.pauseMs = pauseMs;
    tracePoint->configuredHits = aliveNum;
    tracePoint->timeCalled.store(0);
    tracePoint->timeAlive.store(aliveNum);
    tracePoint->type.store(type);
    tracePoint->state.store(WmTracePointState::ACTIVE);
    return BuildTpResult("activatetp", name, true);
}

std::string WmTracePoint::DeactivateTracePoint(const std::string& name)
{
    WmTracePointId id = NameToId(name);
    if (id == WmTracePointId::COUNT) {
        return BuildTpResult("deactivatetp", name, false, "trace point is not registered");
    }
    WmTracePointInfo* tracePoint = &tracePoints_[static_cast<size_t>(id)];
    std::lock_guard<std::mutex> lock(tracePoint->mutex);
    tracePoint->state.store(WmTracePointState::INACTIVE);
    tracePoint->type.store(WmTracePointType::CALLBACK);
    tracePoint->param.userParam.clear();
    tracePoint->param.pauseMs = 0;
    tracePoint->timeCalled.store(0);
    tracePoint->timeAlive.store(0);
    tracePoint->configuredHits = 0;
    return BuildTpResult("deactivatetp", name, true);
}

std::string WmTracePoint::DeactivateAllTracePoints()
{
    size_t cleared = 0;
    for (auto& tp : tracePoints_) {
        std::lock_guard<std::mutex> lock(tp.mutex);
        tp.state.store(WmTracePointState::INACTIVE);
        tp.type.store(WmTracePointType::CALLBACK);
        tp.param.userParam.clear();
        tp.param.pauseMs = 0;
        tp.timeCalled.store(0);
        tp.timeAlive.store(0);
        tp.configuredHits = 0;
        ++cleared;
    }
    return BuildTpResult("deactivatetp", "", true, "cleared " + std::to_string(cleared) + " trace points");
}

std::string WmTracePoint::QueryTracePoint(const std::string& name)
{
    WmTracePointId id = NameToId(name);
    if (id == WmTracePointId::COUNT) {
        return BuildTpResult("showtp", name, false, "trace point is not registered");
    }
    WmTracePointInfo* tracePoint = &tracePoints_[static_cast<size_t>(id)];
    std::lock_guard<std::mutex> lock(tracePoint->mutex);
    bool active = tracePoint->state.load() == WmTracePointState::ACTIVE;
    std::string result = "{\"name\":\"";
    result += tracePoint->name;
    result += "\",\"description\":\"";
    result += tracePoint->description;
    result += "\",\"active\":";
    result += (active ? "true" : "false");
    result += ",\"type\":";
    result += std::to_string(static_cast<uint32_t>(tracePoint->type.load()));
    result += ",\"hits\":";
    result += std::to_string(tracePoint->configuredHits);
    result += ",\"hitsRemaining\":";
    result += std::to_string(tracePoint->timeAlive.load());
    result += ",\"timeCalled\":";
    result += std::to_string(tracePoint->timeCalled.load());
    result += "}";
    return result;
}

std::string WmTracePoint::QueryAllTracePoints()
{
    std::string result = "";
    bool first = true;
    for (const auto& tp : tracePoints_) {
        if (!first) {
            result += "\n";
        }
        first = false;
        result += "{\"name\":\"";
        result += tp.name;
        result += "\",\"description\":\"";
        result += tp.description;
        result += "\"}";
    }
    return result;
}

} // namespace Rosen
} // namespace OHOS
