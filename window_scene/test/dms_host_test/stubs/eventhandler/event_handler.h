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
 * Host-side replacement for "event_handler.h".
 * Only the task interface that the product code uses is provided:
 * - PostTask puts the task into the queue of the runner.
 * - PostSyncTask runs the task at once on the calling thread.
 * - RemoveTask removes the waiting tasks that have the given name.
 */
#ifndef DMS_HOST_TEST_STUBS_EVENT_HANDLER_H
#define DMS_HOST_TEST_STUBS_EVENT_HANDLER_H

#include <functional>
#include <memory>
#include <string>
#include <utility>

#include "event_queue.h"
#include "event_runner.h"

namespace OHOS::AppExecFwk {
class EventHandler {
public:
    using Callback = std::function<void()>;
    using Priority = EventQueue::Priority;

    explicit EventHandler(const std::shared_ptr<EventRunner>& runner = nullptr)
    {
        eventRunner_ = runner != nullptr ? runner : EventRunner::Create("EventHandler");
    }

    virtual ~EventHandler() = default;

    const std::shared_ptr<EventRunner>& GetEventRunner() const
    {
        return eventRunner_;
    }

    bool PostTask(const Callback& callback, const std::string& name = std::string(), int64_t delayTime = 0,
        Priority priority = Priority::LOW)
    {
        (void)priority;
        eventRunner_->Queue().Post(Callback(callback), name, delayTime);
        return true;
    }

    bool PostTask(const Callback& callback, Priority priority)
    {
        return PostTask(callback, std::string(), 0, priority);
    }

    bool PostTask(const Callback& callback, int64_t delayTime, Priority priority = Priority::LOW)
    {
        return PostTask(callback, std::string(), delayTime, priority);
    }

    bool PostTaskAtFront(const Callback& callback, const std::string& name = std::string(),
        Priority priority = Priority::LOW)
    {
        (void)priority;
        eventRunner_->Queue().Post(Callback(callback), name, 0, true);
        return true;
    }

    bool PostTaskAtTail(const Callback& callback, const std::string& name = std::string(),
        Priority priority = Priority::LOW)
    {
        return PostTask(callback, name, 0, priority);
    }

    bool PostSyncTask(const Callback& callback, const std::string& name = std::string(),
        Priority priority = Priority::LOW)
    {
        (void)priority;
        DmsHostTest::FakeTaskScheduler::Instance().RunTask(&eventRunner_->Queue(), callback, name);
        return true;
    }

    bool PostSyncTask(const Callback& callback, Priority priority)
    {
        return PostSyncTask(callback, std::string(), priority);
    }

    void RemoveTask(const std::string& name)
    {
        eventRunner_->Queue().RemoveTask(name);
    }

    void RemoveAllEvents()
    {
        eventRunner_->Queue().Clear();
    }

    bool IsIdle()
    {
        return eventRunner_->Queue().IsEmpty();
    }

    static std::shared_ptr<EventHandler> Current()
    {
        return nullptr;
    }

private:
    std::shared_ptr<EventRunner> eventRunner_;
};
} // namespace OHOS::AppExecFwk
#endif