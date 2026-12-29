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

#include "fake_task_queue.h"

#include <algorithm>
#include <utility>

namespace OHOS::DmsHostTest {
struct FakeTaskScheduler::TimerState {
    uint64_t seq = 0;
    int64_t periodMs = 0;
    int64_t dueTimeMs = 0;
    bool repeat = false;
    std::function<void()> callback;
};

FakeTaskQueue::FakeTaskQueue(std::string name) : name_(std::move(name))
{
    FakeTaskScheduler::Instance().Register(this);
}

FakeTaskQueue::~FakeTaskQueue()
{
    FakeTaskScheduler::Instance().Unregister(this);
}

uint64_t FakeTaskQueue::Post(Task&& task, const std::string& name, int64_t delayMs, bool toHead)
{
    return FakeTaskScheduler::Instance().Post(this, std::move(task), name, delayMs, toHead);
}

size_t FakeTaskQueue::RemoveTask(const std::string& name)
{
    return FakeTaskScheduler::Instance().RemoveTask(this, name);
}

void FakeTaskQueue::Clear()
{
    FakeTaskScheduler::Instance().Clear(*this);
}

bool FakeTaskQueue::IsEmpty() const
{
    return FakeTaskScheduler::Instance().IsEmpty(*this);
}

FakeTaskScheduler& FakeTaskScheduler::Instance()
{
    // Queues owned by static objects of the product code may be destroyed after main() has
    // returned. They unregister themselves here, so the scheduler must live as long.
    static FakeTaskScheduler* instance = new FakeTaskScheduler();
    return *instance;
}

void FakeTaskScheduler::Register(FakeTaskQueue* queue)
{
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    queues_.push_back(queue);
}

void FakeTaskScheduler::Unregister(FakeTaskQueue* queue)
{
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    queues_.erase(std::remove(queues_.begin(), queues_.end(), queue), queues_.end());
}

uint64_t FakeTaskScheduler::Post(FakeTaskQueue* queue, Task&& task, const std::string& name, int64_t delayMs,
    bool toHead)
{
    if (!task) {
        return 0;
    }
    if (delayMs <= 0 && queue->running_) {
        RunTask(queue, task, name);
        return 0;
    }
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    FakeTask item;
    item.id = nextTaskId_++;
    item.seq = nextSeq_++;
    item.queueName = queue->Name();
    item.name = name;
    item.dueTimeMs = nowMs_ + (delayMs > 0 ? delayMs : 0);
    item.func = std::move(task);
    uint64_t id = item.id;
    if (toHead) {
        queue->tasks_.push_front(std::move(item));
    } else {
        queue->tasks_.push_back(std::move(item));
    }
    return id;
}

size_t FakeTaskScheduler::RemoveTask(FakeTaskQueue* queue, const std::string& name)
{
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    size_t before = queue->tasks_.size();
    queue->tasks_.erase(std::remove_if(queue->tasks_.begin(), queue->tasks_.end(),
        [&name](const FakeTask& task) { return task.name == name; }), queue->tasks_.end());
    return before - queue->tasks_.size();
}

void FakeTaskScheduler::Clear(FakeTaskQueue& queue)
{
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    queue.tasks_.clear();
}

bool FakeTaskScheduler::IsEmpty(const FakeTaskQueue& queue) const
{
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    return queue.tasks_.empty();
}

void FakeTaskScheduler::RunTask(FakeTaskQueue* queue, const Task& task, const std::string& name)
{
    {
        std::lock_guard<std::recursive_mutex> lock(mutex_);
        queue->running_ = true;
        fired_.push_back(queue->Name() + "/" + name);
    }
    try {
        task();
    } catch (...) {
        std::lock_guard<std::recursive_mutex> lock(mutex_);
        queue->running_ = false;
        throw;
    }
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    queue->running_ = false;
}

void FakeTaskScheduler::RunTimer(const std::function<void()>& callback)
{
    {
        std::lock_guard<std::recursive_mutex> lock(mutex_);
        fired_.push_back("timer");
    }
    callback();
}

bool FakeTaskScheduler::RunTaskById(uint64_t id)
{
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    for (auto* queue : queues_) {
        for (auto it = queue->tasks_.begin(); it != queue->tasks_.end(); ++it) {
            if (it->id == id) {
                Task task = std::move(it->func);
                std::string name = it->name;
                queue->tasks_.erase(it);
                mutex_.unlock();
                RunTask(queue, task, name);
                mutex_.lock();
                return true;
            }
        }
    }
    return false;
}

// The caller holds the lock. Returns the queue and the index of the due task with the smallest
// post order, or a null queue when no task is due.
std::pair<FakeTaskQueue*, size_t> FakeTaskScheduler::PickNextTask()
{
    FakeTaskQueue* foundQueue = nullptr;
    size_t foundIndex = 0;
    uint64_t foundSeq = 0;
    for (auto* queue : queues_) {
        auto& tasks = queue->tasks_;
        for (size_t i = 0; i < tasks.size(); i++) {
            if (tasks[i].dueTimeMs <= nowMs_ && (foundQueue == nullptr || tasks[i].seq < foundSeq)) {
                foundQueue = queue;
                foundIndex = i;
                foundSeq = tasks[i].seq;
                break;
            }
        }
    }
    return { foundQueue, foundIndex };
}

// The caller holds the lock. Returns the due timer with the smallest post order.
std::map<uint64_t, FakeTaskScheduler::TimerState>::iterator FakeTaskScheduler::PickNextTimer()
{
    auto found = timers_.end();
    for (auto it = timers_.begin(); it != timers_.end(); ++it) {
        if (it->second.dueTimeMs <= nowMs_ && (found == timers_.end() || it->second.seq < found->second.seq)) {
            found = it;
        }
    }
    return found;
}

bool FakeTaskScheduler::TakeDueWork(FakeTaskQueue*& queue, Task& task, std::string& name,
    std::function<void()>& timerCallback)
{
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    queue = nullptr;
    task = nullptr;
    name.clear();
    timerCallback = nullptr;
    auto nextTask = PickNextTask();
    auto nextTimer = PickNextTimer();
    const bool hasTimer = nextTimer != timers_.end();
    const bool hasTask = nextTask.first != nullptr;
    // A timer and a task that are both due fire in the order they were registered.
    const uint64_t taskSeq = hasTask ? nextTask.first->tasks_[nextTask.second].seq : 0;
    if (hasTimer && (!hasTask || nextTimer->second.seq < taskSeq)) {
        timerCallback = nextTimer->second.callback;
        if (nextTimer->second.repeat) {
            nextTimer->second.dueTimeMs = nowMs_ + nextTimer->second.periodMs;
            nextTimer->second.seq = nextSeq_++;
        } else {
            timers_.erase(nextTimer);
        }
        return true;
    }
    if (hasTask) {
        queue = nextTask.first;
        name = queue->tasks_[nextTask.second].name;
        task = std::move(queue->tasks_[nextTask.second].func);
        queue->tasks_.erase(queue->tasks_.begin() + static_cast<std::ptrdiff_t>(nextTask.second));
        return true;
    }
    return false;
}

void FakeTaskScheduler::RunPendingTasks()
{
    // Runs what is due until nothing is left, including what the tasks register while they run.
    FakeTaskQueue* queue = nullptr;
    Task task;
    std::string name;
    std::function<void()> timerCallback;
    while (TakeDueWork(queue, task, name, timerCallback)) {
        if (timerCallback) {
            RunTimer(timerCallback);
        } else {
            RunTask(queue, task, name);
        }
    }
}

void FakeTaskScheduler::AdvanceTime(int64_t ms)
{
    if (ms <= 0) {
        return;
    }
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    nowMs_ += ms;
}

int64_t FakeTaskScheduler::NowMs() const
{
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    return nowMs_;
}

// What the next wait of the product code runs, see WhileWaitingForAConditionVariable(). It is
// never destroyed: the product code may wait while its static objects are destroyed, after
// main() has returned.
std::function<void()>& ActionOfTheNextWait()
{
    static std::function<void()>* action = new std::function<void()>();
    return *action;
}

void WhileWaitingForAConditionVariable(std::function<void()> action)
{
    ActionOfTheNextWait() = std::move(action);
}

// Whether the next wait of the product code ends as it does when its time limit passes, see
// LetTheNextWaitReachItsTimeLimit(). It is never destroyed, like the action of the next wait.
bool& TimeLimitOfTheNextWaitPasses()
{
    static bool* passes = new bool(false);
    return *passes;
}

void LetTheNextWaitReachItsTimeLimit()
{
    TimeLimitOfTheNextWaitPasses() = true;
}

void FakeTaskScheduler::ClearAll()
{
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    for (auto* queue : queues_) {
        queue->tasks_.clear();
    }
    timers_.clear();
    fired_.clear();
    ActionOfTheNextWait() = nullptr;
    TimeLimitOfTheNextWaitPasses() = false;
}

void FakeTaskScheduler::Reset()
{
    ClearAll();
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    nowMs_ = 0;
    fired_.clear();
}

void PostDetachedTask(std::function<void()> task)
{
    // Never destroyed: the product code may post while its static objects are destroyed, after
    // main() has returned.
    static FakeTaskQueue* queue = new FakeTaskQueue("DetachedThread");
    queue->Post(std::move(task), "DetachedThread", 0);
}

std::cv_status WaitForConditionVariable(std::condition_variable& conditionVariable,
    std::unique_lock<std::mutex>& lock, int64_t delayMs)
{
    (void)conditionVariable;
    (void)delayMs;
    std::function<void()> action;
    action.swap(ActionOfTheNextWait());
    if (action) {
        // A real wait releases the lock while the thread waits, so that the thread which notifies
        // it can take the lock.
        lock.unlock();
        action();
        lock.lock();
    }
    const bool timeLimitPasses = TimeLimitOfTheNextWaitPasses();
    TimeLimitOfTheNextWaitPasses() = false;
    return timeLimitPasses ? std::cv_status::timeout : std::cv_status::no_timeout;
}

size_t FakeTaskScheduler::PendingCount() const
{
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    size_t count = timers_.size();
    for (auto* queue : queues_) {
        count += queue->tasks_.size();
    }
    return count;
}

std::vector<std::string> FakeTaskScheduler::PendingNames() const
{
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    std::vector<FakeTask*> tasks;
    for (auto* queue : queues_) {
        for (auto& task : queue->tasks_) {
            tasks.push_back(&task);
        }
    }
    std::sort(tasks.begin(), tasks.end(), [](const FakeTask* a, const FakeTask* b) { return a->seq < b->seq; });
    std::vector<std::string> names;
    for (auto* task : tasks) {
        names.push_back(task->queueName + "/" + task->name + "@" + std::to_string(task->dueTimeMs));
    }
    for (const auto& [id, timer] : timers_) {
        names.push_back("timer#" + std::to_string(id) + "@" + std::to_string(timer.dueTimeMs));
    }
    return names;
}

std::vector<std::string> FakeTaskScheduler::FiredNames() const
{
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    return fired_;
}

std::vector<std::string> FakeTaskScheduler::QueueNames() const
{
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    std::vector<std::string> names;
    for (auto* queue : queues_) {
        names.push_back(queue->Name());
    }
    return names;
}

uint64_t FakeTaskScheduler::StartTimer(int64_t delayMs, bool repeat, const std::function<void()>& callback)
{
    if (!callback) {
        return 0;
    }
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    uint64_t id = nextTaskId_++;
    TimerState timer;
    timer.seq = nextSeq_++;
    timer.periodMs = delayMs > 0 ? delayMs : 1;
    timer.dueTimeMs = nowMs_ + (delayMs > 0 ? delayMs : 0);
    timer.repeat = repeat;
    timer.callback = callback;
    timers_[id] = std::move(timer);
    return id;
}

bool FakeTaskScheduler::CancelById(uint64_t id)
{
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    if (timers_.erase(id) > 0) {
        return true;
    }
    for (auto* queue : queues_) {
        for (auto it = queue->tasks_.begin(); it != queue->tasks_.end(); ++it) {
            if (it->id == id) {
                queue->tasks_.erase(it);
                return true;
            }
        }
    }
    return false;
}

} // namespace OHOS::DmsHostTest
