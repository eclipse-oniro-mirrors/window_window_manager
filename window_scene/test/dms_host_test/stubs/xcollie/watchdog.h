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

/* Host-side replacement for "xcollie/watchdog.h". No thread is supervised on the host. */
#ifndef DMS_HOST_TEST_STUBS_XCOLLIE_WATCHDOG_H
#define DMS_HOST_TEST_STUBS_XCOLLIE_WATCHDOG_H

#include <cstdint>
#include <memory>
#include <string>

#include "event_handler.h"

namespace OHOS::HiviewDFX {
class Watchdog {
public:
    static Watchdog& GetInstance()
    {
        static Watchdog instance;
        return instance;
    }

    // Returns 0 like the device when the thread is registered. The host never reports a hang.
    int AddThread(const std::string& name, std::shared_ptr<AppExecFwk::EventHandler> handler, uint64_t interval)
    {
        (void)name;
        (void)handler;
        (void)interval;
        return 0;
    }

    bool RemoveThread(const std::string& name)
    {
        (void)name;
        return false;
    }
};
} // namespace OHOS::HiviewDFX
#endif