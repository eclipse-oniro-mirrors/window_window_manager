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
 * Host-side replacement for c_utils "singleton.h".
 * Only DelayedSingleton and DelayedRefSingleton are kept, the two that the replaced headers use.
 * An instance created here is never destroyed, as on the device: the product code may call
 * GetInstance() while its static objects are destroyed, after main() has returned.
 */

#ifndef DMS_HOST_TEST_STUBS_SINGLETON_H
#define DMS_HOST_TEST_STUBS_SINGLETON_H

#include <mutex>

#include "nocopyable.h"
#include "refbase.h"

namespace OHOS {
template <typename T>
class DelayedSingleton : public NoCopyable {
public:
    static std::shared_ptr<T> GetInstance()
    {
        std::lock_guard<std::mutex> lock(*Mutex());
        if (Instance() == nullptr) {
            Instance().reset(new T());
        }
        return Instance();
    }

    static void DestroyInstance()
    {
        std::lock_guard<std::mutex> lock(*Mutex());
        Instance() = nullptr;
    }

protected:
    DelayedSingleton() = default;
    ~DelayedSingleton() override = default;

private:
    static std::mutex* Mutex()
    {
        static std::mutex* mutex = new std::mutex();
        return mutex;
    }

    static std::shared_ptr<T>& Instance()
    {
        // Never destroyed: the product code may call GetInstance() while its static objects are
        // destroyed, after main() has returned.
        struct Holder {
            std::shared_ptr<T> instance;
        };
        static Holder* holder = new Holder();
        return holder->instance;
    }
};

template <typename T>
class DelayedRefSingleton : public NoCopyable {
public:
    static T& GetInstance()
    {
        std::lock_guard<std::mutex> lock(*Mutex());
        if (Instance() == nullptr) {
            Instance() = new T();
        }
        return *Instance();
    }

    static void DestroyInstance()
    {
        std::lock_guard<std::mutex> lock(*Mutex());
        Instance() = nullptr;
    }

protected:
    DelayedRefSingleton() = default;
    ~DelayedRefSingleton() override = default;

private:
    static std::mutex* Mutex()
    {
        static std::mutex* mutex = new std::mutex();
        return mutex;
    }

    static T*& Instance()
    {
        static T** instance = new T*(nullptr);
        return *instance;
    }
};
} // namespace OHOS

#endif // DMS_HOST_TEST_STUBS_SINGLETON_H
