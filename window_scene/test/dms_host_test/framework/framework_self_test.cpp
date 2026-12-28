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
 * Tests of the framework itself: the reference counting of "refbase.h", the rules of the fake
 * queues and the boot parameters of a device. The DMS tests rely on them.
 */

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "c_utils/refbase.h"
#include "dms_global_mutex.h"
#include "device.h"
#include "fake_queue/fake_task_queue.h"
#include "init/parameters.h"

namespace OHOS::DmsHostTest {
using testing::ext::TestSize;

namespace {
class Counted : public RefBase {
public:
    static inline int alive = 0;

    Counted()
    {
        ++alive;
    }

    ~Counted()
    {
        --alive;
    }
};
} // namespace

class FakeSptrTest : public testing::Test {};

// The product code holds its sessions, its displays and its listeners through sptr, and relies on
// the object being deleted when the last reference is gone.
HWTEST_F(FakeSptrTest, LastStrongReferenceDeletesTheObject, TestSize.Level1)
{
    {
        sptr<Counted> first = new Counted();
        EXPECT_EQ(first->GetSptrRefCount(), 1);
        {
            sptr<Counted> second = first;
            EXPECT_EQ(first->GetSptrRefCount(), 2);
        }
        EXPECT_EQ(first->GetSptrRefCount(), 1);
        EXPECT_EQ(Counted::alive, 1);
    }
    EXPECT_EQ(Counted::alive, 0);
}

HWTEST_F(FakeSptrTest, MoveLeavesTheSourceEmpty, TestSize.Level1)
{
    sptr<Counted> first = new Counted();
    Counted* pointer = first.GetRefPtr();
    sptr<Counted> second = std::move(first);
    EXPECT_EQ(first.GetRefPtr(), nullptr);
    EXPECT_EQ(second.GetRefPtr(), pointer);
    EXPECT_EQ(pointer->GetSptrRefCount(), 1);
}

// The product code keeps weak references to objects that others own, and must get nullptr when
// the object is gone.
HWTEST_F(FakeSptrTest, WeakReferenceDoesNotKeepTheObjectAlive, TestSize.Level1)
{
    wptr<Counted> weak;
    {
        sptr<Counted> strong = new Counted();
        weak = strong;
        EXPECT_NE(weak.promote(), nullptr);
    }
    EXPECT_EQ(Counted::alive, 0);
    EXPECT_EQ(weak.promote(), nullptr);
}

class FakeTaskQueueTest : public testing::Test {
protected:
    void TearDown() override
    {
        FakeTaskScheduler::Instance().Reset();
    }
};

// The rule 1 of the fake queues: a delayed task waits for the clock.
HWTEST_F(FakeTaskQueueTest, DelayedTaskRunsWhenTheClockReachesItsTime, TestSize.Level1)
{
    FakeTaskQueue queue("Test");
    std::vector<std::string> runs;
    queue.Post([&runs] { runs.push_back("delayed"); }, "delayed", 100);
    FakeTaskScheduler::Instance().RunPendingTasks();
    EXPECT_TRUE(runs.empty());

    FakeTaskScheduler::Instance().AdvanceTime(99);
    FakeTaskScheduler::Instance().RunPendingTasks();
    EXPECT_TRUE(runs.empty());

    FakeTaskScheduler::Instance().AdvanceTime(1);
    FakeTaskScheduler::Instance().RunPendingTasks();
    EXPECT_EQ(runs, std::vector<std::string>({ "delayed" }));
}

// The rule 4 of the fake queues, for a synchronous call: the task runs at once on the thread that
// calls, the queue counts as running while it does, and nothing of it stays in the queues.
HWTEST_F(FakeTaskQueueTest, SyncTaskRunsAtOnceOnTheCallingThread, TestSize.Level1)
{
    FakeTaskQueue queue("Test");
    FakeTaskQueue other("Other");
    std::vector<std::string> runs;
    // While the task runs, it posts to its own queue without a delay, which runs at once, and to
    // another queue, which waits.
    FakeTaskScheduler::Instance().RunTask(&queue, [&] {
        runs.push_back("sync");
        queue.Post([&runs] { runs.push_back("nested"); }, "nested", 0);
        other.Post([&runs] { runs.push_back("other"); }, "other", 0);
    }, "sync");

    EXPECT_EQ(runs, std::vector<std::string>({ "sync", "nested" }));
    EXPECT_FALSE(queue.IsRunning());
    EXPECT_EQ(FakeTaskScheduler::Instance().PendingCount(), 1);

    FakeTaskScheduler::Instance().RunPendingTasks();
    EXPECT_EQ(runs, std::vector<std::string>({ "sync", "nested", "other" }));
}

// The rule 2: what is due runs in the order of the registration, across the queues, and what is
// registered while it runs runs too.
HWTEST_F(FakeTaskQueueTest, DueTasksRunInRegistrationOrderAcrossQueues, TestSize.Level1)
{
    FakeTaskQueue first("first");
    FakeTaskQueue second("second");
    std::vector<std::string> runs;
    first.Post([&runs] { runs.push_back("1"); }, "1", 0);
    second.Post([&runs] { runs.push_back("2"); }, "2", 0);
    first.Post(
        [&runs, &second] {
            runs.push_back("3");
            // Registered while a task runs.
            second.Post([&runs] { runs.push_back("4"); }, "4", 0);
        },
        "3", 0);
    FakeTaskScheduler::Instance().RunPendingTasks();
    EXPECT_EQ(runs, std::vector<std::string>({ "1", "2", "3", "4" }));
}

// The rule 3: a task of the running queue posted without delay runs at once. The product code
// relies on it when it checks that it is on the thread of its handler.
HWTEST_F(FakeTaskQueueTest, TaskOfTheRunningQueuePostedWithoutDelayRunsAtOnce, TestSize.Level1)
{
    FakeTaskQueue queue("Test");
    std::vector<std::string> runs;
    bool ranAtOnce = false;
    queue.Post(
        [&runs, &ranAtOnce, &queue] {
            runs.push_back("outer");
            queue.Post(
                [&runs, &ranAtOnce] {
                    runs.push_back("inner");
                    ranAtOnce = true;
                },
                "inner", 0);
            // The inner task has run before this line.
            EXPECT_EQ(runs, std::vector<std::string>({ "outer", "inner" }));
        },
        "outer", 0);
    FakeTaskScheduler::Instance().RunPendingTasks();
    EXPECT_TRUE(ranAtOnce);
    EXPECT_EQ(runs, std::vector<std::string>({ "outer", "inner" }));
}

// A task of another queue posted while a task runs waits like every other task.
HWTEST_F(FakeTaskQueueTest, TaskOfAnotherQueuePostedWhileATaskRunsWaits, TestSize.Level1)
{
    FakeTaskQueue running("running");
    FakeTaskQueue other("other");
    std::vector<std::string> runs;
    running.Post(
        [&runs, &other] {
            runs.push_back("outer");
            other.Post([&runs] { runs.push_back("inner"); }, "inner", 0);
            EXPECT_EQ(runs, std::vector<std::string>({ "outer" }));
        },
        "outer", 0);
    FakeTaskScheduler::Instance().RunPendingTasks();
    EXPECT_EQ(runs, std::vector<std::string>({ "outer", "inner" }));
}

// A timer fires when the clock reaches its time, and a timer that repeats fires again after
// every period.
HWTEST_F(FakeTaskQueueTest, RepeatingTimerFiresAfterEveryPeriod, TestSize.Level1)
{
    int fired = 0;
    FakeTaskScheduler::Instance().StartTimer(50, true, [&fired] { ++fired; });
    FakeTaskScheduler::Instance().RunPendingTasks();
    EXPECT_EQ(fired, 0);

    FakeTaskScheduler::Instance().AdvanceTime(50);
    FakeTaskScheduler::Instance().RunPendingTasks();
    EXPECT_EQ(fired, 1);

    FakeTaskScheduler::Instance().AdvanceTime(50);
    FakeTaskScheduler::Instance().RunPendingTasks();
    EXPECT_EQ(fired, 2);
}

HWTEST_F(FakeTaskQueueTest, CancelledTimerDoesNotFire, TestSize.Level1)
{
    int fired = 0;
    uint64_t id = FakeTaskScheduler::Instance().StartTimer(50, false, [&fired] { ++fired; });
    EXPECT_TRUE(FakeTaskScheduler::Instance().CancelById(id));
    FakeTaskScheduler::Instance().AdvanceTime(100);
    FakeTaskScheduler::Instance().RunPendingTasks();
    EXPECT_EQ(fired, 0);
}

HWTEST_F(FakeTaskQueueTest, RemoveTaskRemovesTheWaitingTasksOfTheName, TestSize.Level1)
{
    FakeTaskQueue queue("Test");
    int runs = 0;
    queue.Post([&runs] { ++runs; }, "wait", 0);
    queue.Post([&runs] { ++runs; }, "wait", 0);
    queue.Post([&runs] { ++runs; }, "keep", 0);
    EXPECT_EQ(queue.RemoveTask("wait"), 2u);
    FakeTaskScheduler::Instance().RunPendingTasks();
    EXPECT_EQ(runs, 1);
}

// The product code waits for a condition variable with a time limit where another process answers. A test
// must not wait for that time: the wait of the copy that the host build compiles ends at once.
HWTEST_F(FakeTaskQueueTest, WaitOfTheProductCodeWithATimeLimitEndsAtOnce, TestSize.Level1)
{
    std::mutex mutex;
    std::condition_variable conditionVariable;
    std::unique_lock<std::mutex> lock(mutex);

    auto status = Rosen::DmUtils::safe_wait_for(conditionVariable, lock, std::chrono::hours(24));

    EXPECT_EQ(status, std::cv_status::no_timeout);
    EXPECT_TRUE(lock.owns_lock());
}

// On the device another thread acts while the product code waits, for example when the SceneBoard
// reports an event that ends the wait. A test names what happens during the wait: the product code
// runs it with the lock of the wait released, and the lock is with the product code again after it.
HWTEST_F(FakeTaskQueueTest, WhatATestDoesWhileTheProductCodeWaitsRunsWithoutTheLock, TestSize.Level1)
{
    std::mutex mutex;
    std::condition_variable conditionVariable;
    std::unique_lock<std::mutex> lock(mutex);
    bool ranWithoutLock = false;
    bool ranAgain = false;
    WhileWaitingForAConditionVariable([&] {
        ranWithoutLock = mutex.try_lock();
        if (ranWithoutLock) {
            mutex.unlock();
        }
    });

    auto status = Rosen::DmUtils::safe_wait_for(conditionVariable, lock, std::chrono::hours(24));

    EXPECT_EQ(status, std::cv_status::no_timeout);
    EXPECT_TRUE(ranWithoutLock);
    EXPECT_TRUE(lock.owns_lock());

    // The entry was for one wait.
    WhileWaitingForAConditionVariable([&] { ranAgain = true; });
    Rosen::DmUtils::safe_wait_for(conditionVariable, lock, std::chrono::hours(24));
    EXPECT_TRUE(ranAgain);
    ranAgain = false;
    Rosen::DmUtils::safe_wait_for(conditionVariable, lock, std::chrono::hours(24));
    EXPECT_FALSE(ranAgain);
    EXPECT_TRUE(lock.owns_lock());
}

// The product code also waits with a predicate, which says whether what it waits for happened, for
// example when the helper of the FFRT queue waits for the task that it gave to a worker thread. The
// wait answers as the real one does: true when the predicate became true, and when the time limit
// passes it answers what the predicate says.
HWTEST_F(FakeTaskQueueTest, AWaitWithAPredicateAnswersAsTheRealOne, TestSize.Level1)
{
    std::mutex mutex;
    std::condition_variable conditionVariable;
    std::unique_lock<std::mutex> lock(mutex);
    bool ready = false;
    auto isReady = [&ready] { return ready; };
    constexpr auto LONG_TIME = std::chrono::hours(24);

    // What the product code waits for happens while it waits.
    WhileWaitingForAConditionVariable([&] { ready = true; });
    EXPECT_TRUE(Rosen::DmUtils::safe_wait_for(conditionVariable, lock, LONG_TIME, isReady));
    EXPECT_TRUE(lock.owns_lock());

    // The time limit passes and what the product code waits for did not happen.
    ready = false;
    LetTheNextWaitReachItsTimeLimit();
    EXPECT_FALSE(Rosen::DmUtils::safe_wait_for(conditionVariable, lock, LONG_TIME, isReady));

    // The time limit passes, but what the product code waits for happened just before.
    WhileWaitingForAConditionVariable([&] { ready = true; });
    LetTheNextWaitReachItsTimeLimit();
    EXPECT_TRUE(Rosen::DmUtils::safe_wait_for(conditionVariable, lock, LONG_TIME, isReady));
    EXPECT_TRUE(lock.owns_lock());
}

// The answer of the product code can depend on whether the time limit of its wait passed. A test
// says that it passed: the wait ends as it does on the device then, and at once.
HWTEST_F(FakeTaskQueueTest, AWaitEndsAsAtTheTimeLimitWhenATestSaysSo, TestSize.Level1)
{
    std::mutex mutex;
    std::condition_variable conditionVariable;
    std::unique_lock<std::mutex> lock(mutex);

    LetTheNextWaitReachItsTimeLimit();
    EXPECT_EQ(Rosen::DmUtils::safe_wait_for(conditionVariable, lock, std::chrono::hours(24)),
        std::cv_status::timeout);
    EXPECT_TRUE(lock.owns_lock());

    // The entry was for one wait.
    EXPECT_EQ(Rosen::DmUtils::safe_wait_for(conditionVariable, lock, std::chrono::hours(24)),
        std::cv_status::no_timeout);
}

// The clock of a test starts at 0 and nothing of an earlier test is waiting.
HWTEST_F(FakeTaskQueueTest, ResetGivesTheNextTestACleanScheduler, TestSize.Level1)
{
    FakeTaskQueue queue("Test");
    int runs = 0;
    queue.Post([&runs] { ++runs; }, "waiting", 0);
    FakeTaskScheduler::Instance().AdvanceTime(1000);
    FakeTaskScheduler::Instance().StartTimer(10, false, [] {});

    FakeTaskScheduler::Instance().Reset();
    EXPECT_EQ(FakeTaskScheduler::Instance().NowMs(), 0);
    EXPECT_EQ(FakeTaskScheduler::Instance().PendingCount(), 0u);
    FakeTaskScheduler::Instance().RunPendingTasks();
    EXPECT_EQ(runs, 0);
}

// The product code reads what kind of device it runs on from boot parameters, once per process. The
// test program starts a process of the fold device with the boot parameters of the device, see
// device.h, and the parameter stub answers them from then on. A parameter that a test sets comes
// before them, and the reset before a test removes what was set but keeps the boot parameters.
// The name of the test suite makes the test program start the process of the device for this test.
class BootParametersOnFoldDeviceTest : public testing::Test {};

HWTEST_F(BootParametersOnFoldDeviceTest, AnswersTheBootParametersOfTheDevice, TestSize.Level1)
{
    RequireDevice(FOLD);
    const std::string type = "const.window.foldscreen.type";
    EXPECT_EQ(OHOS::system::GetParameter(type, ""), "1,1,3,0");

    SetHostTestParameter(type, "0,0,0,0");
    EXPECT_EQ(OHOS::system::GetParameter(type, ""), "0,0,0,0");

    ResetHostTestParameters();
    EXPECT_EQ(OHOS::system::GetParameter(type, ""), "1,1,3,0");
}
} // namespace OHOS::DmsHostTest
