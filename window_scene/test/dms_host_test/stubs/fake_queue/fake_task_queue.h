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
 * Fake task queues and timers for the host.
 *
 * The "event_handler.h", "ffrt.h" and "ffrt_timer.h" replacements are built on this file. All
 * queues share one scheduler and one fake clock, and no thread is created. The rules are:
 *
 * 1. A task or a timer registered with a delay fires only after the fake clock reaches its due
 *    time. Call AdvanceTime() to move the clock, then RunPendingTasks() to fire what became due.
 * 2. RunPendingTasks() runs what is due in the order it was registered, across the queues, and
 *    keeps going until nothing is left. This includes what is registered while it runs.
 * 3. While a task of a queue is running, a task posted to that same queue without delay runs at
 *    once. This matches the product code, which calls IsCurrentRunnerThread() for that case.
 * 4. RunTask() runs one task at once on the calling thread. It is used for synchronous calls.
 */

#ifndef DMS_HOST_TEST_STUBS_FAKE_TASK_QUEUE_H
#define DMS_HOST_TEST_STUBS_FAKE_TASK_QUEUE_H

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace OHOS::DmsHostTest {

struct FakeTask {
    uint64_t id = 0;
    uint64_t seq = 0;
    std::string queueName;
    std::string name;
    int64_t dueTimeMs = 0;
    std::function<void()> func;
};

class FakeTaskQueue {
public:
    using Task = std::function<void()>;

    explicit FakeTaskQueue(std::string name);
    ~FakeTaskQueue();

    FakeTaskQueue(const FakeTaskQueue&) = delete;
    FakeTaskQueue& operator=(const FakeTaskQueue&) = delete;

    // Posts a task. toHead puts it in front of the other waiting tasks of this queue.
    // See rule 3 for the case where the queue is running a task.
    uint64_t Post(Task&& task, const std::string& name, int64_t delayMs, bool toHead = false);

    // Removes the waiting tasks that have the given name. Returns how many were removed.
    size_t RemoveTask(const std::string& name);

    // Discards every waiting task.
    void Clear();

    bool IsEmpty() const;

    // True while a task of this queue is being executed.
    bool IsRunning() const
    {
        return running_;
    }

    const std::string& Name() const
    {
        return name_;
    }

private:
    friend class FakeTaskScheduler;

    std::string name_;
    std::deque<FakeTask> tasks_;
    bool running_ = false;
};

class FakeTaskScheduler {
public:
    using Task = std::function<void()>;

    static FakeTaskScheduler& Instance();

    // Runs the due tasks and timers until none is left. See rule 2.
    void RunPendingTasks();

    // Moves the fake clock forward.
    void AdvanceTime(int64_t ms);

    int64_t NowMs() const;

    // Discards the waiting tasks of every live queue and every timer.
    void ClearAll();

    // Forgets every waiting task and timer, puts the clock back to 0 and forgets the names of the
    // tasks that have fired. The test base calls it before every test.
    void Reset();

    // Number of waiting tasks and timers.
    size_t PendingCount() const;

    // One entry per waiting task and timer, in registration order. For diagnostics.
    std::vector<std::string> PendingNames() const;

    // Names of the tasks and timers that have fired, oldest first, as "<queue>/<name>".
    std::vector<std::string> FiredNames() const;

    // Names of the queues that exist.
    std::vector<std::string> QueueNames() const;

    // The methods below are used by the replacements of the system interfaces.

    uint64_t Post(FakeTaskQueue* queue, Task&& task, const std::string& name, int64_t delayMs, bool toHead);
    size_t RemoveTask(FakeTaskQueue* queue, const std::string& name);
    void Clear(FakeTaskQueue& queue);
    bool IsEmpty(const FakeTaskQueue& queue) const;

    // Runs a task at once and marks the queue as running while it runs.
    void RunTask(FakeTaskQueue* queue, const Task& task, const std::string& name);

    // Runs a waiting task identified by the id returned by Post(). Returns false when there is no
    // such waiting task, for example because it has already run.
    bool RunTaskById(uint64_t id);

    // Registers a timer on the fake clock. Returns an id, or 0 when the callback is empty.
    uint64_t StartTimer(int64_t delayMs, bool repeat, const std::function<void()>& callback);

    // Cancels a timer, or a waiting task, identified by its id. Returns false when it has already
    // fired or run, or when the id is unknown.
    bool CancelById(uint64_t id);

private:
    struct TimerState;

    FakeTaskScheduler() = default;

    friend class FakeTaskQueue;
    void Register(FakeTaskQueue* queue);
    void Unregister(FakeTaskQueue* queue);

    // The two methods below are called with the lock held. They return what is due and was
    // registered first. PickNextTask() returns a null queue when no task is due, and
    // PickNextTimer() returns timers_.end() when no timer is due.
    std::pair<FakeTaskQueue*, size_t> PickNextTask();
    std::map<uint64_t, TimerState>::iterator PickNextTimer();

    // Takes what is due and was registered first out of the scheduler, under the lock: a timer,
    // which is answered by its callback, or a task, which is answered by its queue, its function
    // and its name. Answers whether there was one. The caller runs it without the lock.
    bool TakeDueWork(FakeTaskQueue*& queue, Task& task, std::string& name,
        std::function<void()>& timerCallback);

    void RunTimer(const std::function<void()>& callback);

    mutable std::recursive_mutex mutex_;
    std::vector<FakeTaskQueue*> queues_;
    std::map<uint64_t, TimerState> timers_;
    int64_t nowMs_ = 0;
    uint64_t nextSeq_ = 1;
    uint64_t nextTaskId_ = 1;
    std::vector<std::string> fired_;
};

// Product code that starts a detached thread calls this in the copy that the host build
// compiles, see tools/gen_replaced.py. No thread is created: the task is queued on the queue
// "DetachedThread" and runs in RunPendingTasks(), in the order of its registration.
void PostDetachedTask(std::function<void()> task);

// Product code that waits for a condition variable with a time limit calls this in the copy of
// "dms_global_mutex.h" that the host build compiles, see tools/gen_replaced.py. The wait ends at
// once and answers that the time limit did not pass, which is what the product code sees when
// another thread notifies the condition variable in time. Reason: a real wait takes the time of
// the device, up to seconds, and neither the fake clock nor a task of a test can end it early.
// The arguments are ignored, and the lock stays with the caller, unless a test said what is to
// happen while the product code waits, see WhileWaitingForAConditionVariable(), or that the time
// limit passes, see LetTheNextWaitReachItsTimeLimit().
std::cv_status WaitForConditionVariable(std::condition_variable& conditionVariable,
    std::unique_lock<std::mutex>& lock, int64_t delayMs);

// Test entry: what happens while the product code waits for a condition variable with a time
// limit. On the device another thread acts while the first thread waits, for example the
// SceneBoard reports an event; here the product code runs the action during the next wait, with
// the lock of the wait released as a real wait releases it. The wait ends after the action. The
// entry is for one wait: a wait for which a test set nothing ends at once.
void WhileWaitingForAConditionVariable(std::function<void()> action);

// Test entry: the next wait of the product code ends as it does on the device when the time limit
// passes and nothing notified the condition variable. The wait still ends at once here. A test
// uses the entry where the answer of the product code depends on whether the time limit passed.
// The entry is for one wait.
void LetTheNextWaitReachItsTimeLimit();

} // namespace OHOS::DmsHostTest
#endif // DMS_HOST_TEST_STUBS_FAKE_TASK_QUEUE_H
