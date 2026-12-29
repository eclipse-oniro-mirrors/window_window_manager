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

/* Host-side replacement for "hisysevent.h". Events are counted and dropped. */
#ifndef DMS_HOST_TEST_STUBS_HISYSEVENT_H
#define DMS_HOST_TEST_STUBS_HISYSEVENT_H

#include <cstdint>
#include <string>

namespace OHOS::HiviewDFX::HiSysEvent {
enum EventType {
    FAULT = 1,
    STATISTIC = 2,
    SECURITY = 3,
    BEHAVIOR = 4,
};

enum Flag {
    FLAG_FAULT = 0x0001,
    FLAG_STATISTIC = 0x0002,
    FLAG_SECURITY = 0x0004,
    FLAG_BEHAVIOR = 0x0008,
};

namespace Domain {
constexpr const char* WINDOW_MANAGER = "WINDOW_MANAGER";
}
} // namespace OHOS::HiviewDFX::HiSysEvent

namespace OHOS {
template <typename... Types>
inline int HiSysEventWrite(const std::string& domain, const std::string& eventName,
    OHOS::HiviewDFX::HiSysEvent::EventType type, Types... args)
{
    (void)domain;
    (void)eventName;
    (void)type;
    (void)sizeof...(args);
    return 0;
}
} // namespace OHOS
#endif