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
 * Host-side replacement for "ffrt.h".
 *
 * A queue owns a fake queue instead of worker threads. submit() puts the task into that queue,
 * where the test runs it with FakeTaskScheduler::RunPendingTasks(). wait() runs the task at once,
 * because the caller blocks until the task has finished.
 *
 * Tasks submitted to the default queue with ffrt::submit() are dropped: the default queue has no
 * owner who could run it. The product code in scope does not use ffrt::submit().
 */

#ifndef DMS_HOST_TEST_STUBS_FFRT_H
#define DMS_HOST_TEST_STUBS_FFRT_H

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdlib> // ENOMEM and the other values of ffrt_error_t
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "../fake_queue/fake_task_queue.h"

// C interface, with global names as on the device.
// The values of ffrt_error_t follow the device header.
typedef enum {
    ffrt_error = -1,
    ffrt_success = 0,
    ffrt_error_nomem = ENOMEM,
    ffrt_error_timedout = ETIMEDOUT,
    ffrt_error_busy = EBUSY,
    ffrt_error_inval = EINVAL
} ffrt_error_t;

typedef int ffrt_qos_t;
typedef int ffrt_timer_t;
typedef void (*ffrt_timer_cb)(void* data);
typedef enum {
    ffrt_qos_inherit = -1,
    ffrt_qos_background,
    ffrt_qos_utility,
    ffrt_qos_default,
    ffrt_qos_user_initiated,
    ffrt_qos_deadline_request,
    ffrt_qos_user_interactive,
    ffrt_qos_max = ffrt_qos_user_interactive,
} ffrt_qos_default_t;

// A timer becomes due through AdvanceTime(), like every delayed task.
inline ffrt_timer_t ffrt_timer_start(ffrt_qos_t qos, uint64_t timeout, void* data, ffrt_timer_cb cb, bool repeat)
{
    (void)qos;
    if (cb == nullptr) {
        return ffrt_error;
    }
    uint64_t id = OHOS::DmsHostTest::FakeTaskScheduler::Instance().StartTimer(
        static_cast<int64_t>(timeout), repeat, [data, cb] { cb(data); });
    return id != 0 ? static_cast<ffrt_timer_t>(id) : ffrt_error;
}

inline int ffrt_timer_stop(ffrt_qos_t qos, ffrt_timer_t handle)
{
    (void)qos;
    if (handle == ffrt_error) {
        return ffrt_error;
    }
    return OHOS::DmsHostTest::FakeTaskScheduler::Instance().CancelById(static_cast<uint64_t>(handle)) ? ffrt_success
                                                                                                         : ffrt_error;
}

// The mutexes of FFRT have the interface of the standard ones.
namespace ffrt {

enum queue_type {
    queue_serial,
    queue_concurrent,
};

enum qos_default {
    qos_inherit = ffrt_qos_inherit,
    qos_background = ffrt_qos_background,
    qos_utility = ffrt_qos_utility,
    qos_default = ffrt_qos_default,
    qos_user_initiated = ffrt_qos_user_initiated,
    qos_deadline_request = ffrt_qos_deadline_request,
    qos_user_interactive = ffrt_qos_user_interactive,
    qos_max = ffrt_qos_user_interactive,
};
using qos = int;

class queue_attr {
public:
    queue_attr() = default;
    ~queue_attr() = default;
    queue_attr(const queue_attr&) = delete;
    queue_attr& operator=(const queue_attr&) = delete;

    queue_attr& qos(ffrt::qos value)
    {
        qos_ = value;
        return *this;
    }

    ffrt::qos qos() const
    {
        return qos_;
    }

    queue_attr& max_concurrency(int value)
    {
        maxConcurrency_ = value;
        return *this;
    }

    int max_concurrency() const
    {
        return maxConcurrency_;
    }

private:
    ffrt::qos qos_ = qos_inherit;
    int maxConcurrency_ = 0;
};

class task_attr {
public:
    // As on the device, a task attribute that is created without a name takes the name of the
    // function that creates it.
    task_attr(const char* func = __builtin_FUNCTION()) : name_(func != nullptr ? func : "")
    {
    }

    ~task_attr() = default;
    task_attr(const task_attr&) = delete;
    task_attr& operator=(const task_attr&) = delete;

    task_attr& name(const char* name)
    {
        name_ = name != nullptr ? name : "";
        return *this;
    }

    const char* name() const
    {
        return name_.c_str();
    }

    task_attr& qos(ffrt::qos value)
    {
        qos_ = value;
        return *this;
    }

    ffrt::qos qos() const
    {
        return qos_;
    }

    // The delay is in microseconds, as on the device.
    task_attr& delay(uint64_t delayUs)
    {
        delayUs_ = delayUs;
        return *this;
    }

    uint64_t delay() const
    {
        return delayUs_;
    }

private:
    std::string name_;
    ffrt::qos qos_ = qos_inherit;
    uint64_t delayUs_ = 0;
};

class task_handle {
public:
    task_handle() = default;

    explicit task_handle(uint64_t id) : id_(id)
    {
    }

    uint64_t Id() const
    {
        return id_;
    }

    explicit operator bool() const
    {
        return id_ != 0;
    }

private:
    uint64_t id_ = 0;
};

class queue {
public:
    queue(const queue_type type, const char* name, const queue_attr& attr = {})
        : queue_(std::make_unique<OHOS::DmsHostTest::FakeTaskQueue>(QueueName(type, name)))
    {
        (void)attr;
    }

    queue(const char* name, const queue_attr& attr = {})
        : queue_(std::make_unique<OHOS::DmsHostTest::FakeTaskQueue>(QueueName(queue_serial, name)))
    {
        (void)attr;
    }

    ~queue() = default;

    queue(const queue&) = delete;
    queue& operator=(const queue&) = delete;

    void submit(const std::function<void()>& func, const task_attr& attr = {})
    {
        Submit(std::function<void()>(func), attr, false);
    }

    void submit(std::function<void()>&& func, const task_attr& attr = {})
    {
        Submit(std::move(func), attr, false);
    }

    task_handle submit_h(const std::function<void()>& func, const task_attr& attr = {})
    {
        return task_handle(Submit(std::function<void()>(func), attr, false));
    }

    task_handle submit_h(std::function<void()>&& func, const task_attr& attr = {})
    {
        return task_handle(Submit(std::move(func), attr, false));
    }

    void submit_head(const std::function<void()>& func, const task_attr& attr = {})
    {
        Submit(std::function<void()>(func), attr, true);
    }

    void submit_head(std::function<void()>&& func, const task_attr& attr = {})
    {
        Submit(std::move(func), attr, true);
    }

    task_handle submit_head_h(const std::function<void()>& func, const task_attr& attr = {})
    {
        return task_handle(Submit(std::function<void()>(func), attr, true));
    }

    task_handle submit_head_h(std::function<void()>&& func, const task_attr& attr = {})
    {
        return task_handle(Submit(std::move(func), attr, true));
    }

    int cancel(const task_handle& handle)
    {
        return OHOS::DmsHostTest::FakeTaskScheduler::Instance().CancelById(handle.Id()) ? 0 : -1;
    }

    // The caller blocks until the task has finished, so the task runs at once.
    void wait(const task_handle& handle)
    {
        OHOS::DmsHostTest::FakeTaskScheduler::Instance().RunTaskById(handle.Id());
    }

    uint64_t get_task_cnt()
    {
        return queue_->IsEmpty() ? 0 : 1;
    }

    // The fake queue of this queue. Used by the test framework.
    OHOS::DmsHostTest::FakeTaskQueue& FakeQueue()
    {
        return *queue_;
    }

private:
    static std::string QueueName(queue_type type, const char* name)
    {
        std::string prefix = type == queue_concurrent ? "ffrt_concurrent:" : "ffrt_serial:";
        return prefix + (name != nullptr ? name : "");
    }

    uint64_t Submit(std::function<void()>&& func, const task_attr& attr, bool toHead)
    {
        int64_t delayMs = static_cast<int64_t>(attr.delay() / 1000); // microseconds to milliseconds
        return queue_->Post(std::move(func), attr.name(), delayMs, toHead);
    }

    std::unique_ptr<OHOS::DmsHostTest::FakeTaskQueue> queue_;
};

class mutex : public std::mutex {};
class recursive_mutex : public std::recursive_mutex {};
class condition_variable : public std::condition_variable_any {};

namespace this_task {
// Moves the fake clock instead of sleeping.
template <typename Rep, typename Period>
void sleep_for(const std::chrono::duration<Rep, Period>& sleepTime)
{
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(sleepTime).count();
    OHOS::DmsHostTest::FakeTaskScheduler::Instance().AdvanceTime(static_cast<int64_t>(ms));
}
} // namespace this_task

struct dependence {};

// Tasks for the default queue are dropped, see the comment at the top of this file.
inline void submit(std::function<void()>&& func, const task_attr& attr = {})
{
    (void)func;
    (void)attr;
}

inline void submit(std::function<void()>&& func, std::initializer_list<dependence> inDeps,
    std::initializer_list<dependence> outDeps, const task_attr& attr = {})
{
    (void)func;
    (void)inDeps;
    (void)outDeps;
    (void)attr;
}

inline void submit(const std::function<void()>& func, const task_attr& attr = {})
{
    (void)func;
    (void)attr;
}

} // namespace ffrt
#endif // DMS_HOST_TEST_STUBS_FFRT_H
