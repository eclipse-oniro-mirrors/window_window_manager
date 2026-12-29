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
 * Host-side replacement for "event_runner.h".
 * A runner owns a fake queue instead of a thread. Tasks are run by the test through
 * FakeTaskScheduler, see "fake_queue/fake_task_queue.h".
 */
#ifndef DMS_HOST_TEST_STUBS_EVENT_RUNNER_H
#define DMS_HOST_TEST_STUBS_EVENT_RUNNER_H

#include <memory>
#include <string>

#include "../fake_queue/fake_task_queue.h"

namespace OHOS::AppExecFwk {
class EventRunner {
private:
    // The key of the constructor: only Create() makes it. The constructor takes the key and is
    // public, so that std::make_shared, which constructs the runner from outside this class, can
    // call it.
    struct Key {};

public:
    static std::shared_ptr<EventRunner> Create(const std::string& threadName)
    {
        return std::make_shared<EventRunner>(Key {}, threadName);
    }

    static std::shared_ptr<EventRunner> Create(const char* threadName)
    {
        return Create(std::string(threadName != nullptr ? threadName : ""));
    }

    static std::shared_ptr<EventRunner> Create(bool inNewThread = true)
    {
        (void)inNewThread;
        return Create(std::string("EventRunner"));
    }

    // There is no thread on the host, so the current runner is unknown.
    static std::shared_ptr<EventRunner> Current()
    {
        return nullptr;
    }

    // True while a task of this runner is running, which is when the product code treats the
    // caller as the runner thread.
    bool IsCurrentRunnerThread()
    {
        return queue_->IsRunning();
    }

    // The queue of this runner. Used by the EventHandler replacement and by the test framework.
    DmsHostTest::FakeTaskQueue& Queue()
    {
        return *queue_;
    }

    EventRunner(Key, const std::string& threadName)
        : queue_(std::make_shared<DmsHostTest::FakeTaskQueue>(threadName))
    {
    }

private:
    std::shared_ptr<DmsHostTest::FakeTaskQueue> queue_;
};
} // namespace OHOS::AppExecFwk
#endif