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

/* Host-side replacement for "xcollie/xcollie.h". Timers are accepted and never fire. */
#ifndef DMS_HOST_TEST_STUBS_XCOLLIE_XCOLLIE_H
#define DMS_HOST_TEST_STUBS_XCOLLIE_XCOLLIE_H

#include <functional>
#include <string>

#include "xcollie/xcollie_define.h"

namespace OHOS::HiviewDFX {
class XCollie {
public:
    static XCollie& GetInstance()
    {
        static XCollie instance;
        return instance;
    }

    int SetTimer(const std::string& name, unsigned int timeout, std::function<void(void*)> func, void* arg,
        unsigned int flag)
    {
        (void)name;
        (void)timeout;
        (void)func;
        (void)arg;
        (void)flag;
        return nextId_++;
    }

    int StartTimer(const std::string& name, unsigned int timeout, std::function<void(void*)> func, void* arg)
    {
        return SetTimer(name, timeout, func, arg, XCOLLIE_FLAG_DEFAULT);
    }

    void CancelTimer(int id)
    {
        (void)id;
    }

    void SetServiceTimeoutFlag(bool flag)
    {
        (void)flag;
    }

private:
    int nextId_ = 1;
};
} // namespace OHOS::HiviewDFX
#endif