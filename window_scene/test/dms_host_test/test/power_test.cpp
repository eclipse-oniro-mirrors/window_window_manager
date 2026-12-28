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
 * The requests about the power of the displays. The power manager service makes most of them; the
 * SceneBoard and the service of the always-on display make the others.
 *
 * DMS keeps the power state of the device in a state machine that lives as long as the process.
 * Every test gets a new DMS, and a new DMS puts the machine back into the state it has after DMS
 * started, so no test sees what an earlier test did to the machine. A request can move the machine
 * during a test: a case that makes several requests says what the earlier ones did.
 *
 * The cases look at four things:
 * - what DMS answers;
 * - what DMS tells the clients, which are the listeners of the display manager (DisplayAgent())
 *   and the SceneBoard (SceneBoardClient());
 * - what DMS tells RenderService (RsStub);
 * - what DMS answers to a later request that asks for the state.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "caller_identity.h"
#include "dms_host_test_base.h"
#include "fake_queue/fake_task_queue.h"
#include "graphic_2d/rs_stub.h"
#include "stub_reset.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DmsHostTestBase;
using DmsHostTest::FakeTaskScheduler;
using DmsHostTest::LetTheNextWaitReachItsTimeLimit;
using DmsHostTest::RsStub;
using DmsHostTest::WhileWaitingForAConditionVariable;

namespace {
// The reason that the power manager service names when the user presses the power key.
constexpr PowerStateChangeReason POWER_KEY = PowerStateChangeReason::STATE_CHANGE_REASON_POWER_KEY;
// The reason that DMS names when it has no reason.
constexpr PowerStateChangeReason NO_REASON = PowerStateChangeReason::STATE_CHANGE_REASON_INIT;
// The reason that the power manager service names when the screen of the phone is turned off
// because another device shows it.
constexpr PowerStateChangeReason COLLABORATION = PowerStateChangeReason::STATE_CHANGE_REASON_COLLABORATION;
constexpr PowerStateChangeReason START_DREAM = PowerStateChangeReason::STATE_CHANGE_REASON_START_DREAM;
constexpr PowerStateChangeReason END_DREAM = PowerStateChangeReason::STATE_CHANGE_REASON_END_DREAM;

// The built-in screen of the phone.
constexpr ScreenId BUILT_IN_SCREEN_ID = 0;
// A display that does not exist on the device.
constexpr DisplayId UNKNOWN_DISPLAY = 50;

// The statuses that DMS gave RenderService for the built-in screen, in order.
std::vector<ScreenPowerStatus> PowerStatusesGivenToRenderService()
{
    std::vector<ScreenPowerStatus> statuses;
    for (const RsStub::Call& call : RsStub::Instance().Calls("SetScreenPowerStatus")) {
        if (call.screenId == BUILT_IN_SCREEN_ID) {
            statuses.push_back(static_cast<ScreenPowerStatus>(call.arg0));
        }
    }
    return statuses;
}

// How many times DMS called RenderService to change something. The requests that ask what
// RenderService has count for nothing: a test compares what DMS told RenderService to do.
size_t CallsThatChangeSomethingInRenderService()
{
    size_t count = 0;
    for (const RsStub::Call& call : RsStub::Instance().calls) {
        const bool asksRenderService = call.name == "GetScreenPowerStatus" ||
            call.name == "GetScreenBacklight" || call.name == "GetDefaultScreenId";
        if (!asksRenderService) {
            ++count;
        }
    }
    return count;
}

// On the device a worker thread of DMS does some work while DMS waits for it, for example passing
// the power of a screen to RenderService. Here the work is a task of a fake queue: a test calls
// this before the request, and the task runs while DMS waits.
void LetAWorkerThreadRunWhileDmsWaits()
{
    WhileWaitingForAConditionVariable([] { FakeTaskScheduler::Instance().RunPendingTasks(); });
}

// What a later request can see of the power state of the built-in display.
struct PowerFacts {
    DisplayState displayState = DisplayState::UNKNOWN;
    ScreenPowerState screenPower = ScreenPowerState::INVALID_STATE;
    uint32_t brightness = 0;

    bool operator==(const PowerFacts& other) const
    {
        return displayState == other.displayState && screenPower == other.screenPower &&
            brightness == other.brightness;
    }
};

void PrintTo(const PowerFacts& facts, std::ostream* os)
{
    *os << "display state " << static_cast<int>(facts.displayState) << ", screen power " <<
        static_cast<int>(facts.screenPower) << ", brightness " << facts.brightness;
}
} // namespace

// A phone whose requests about power report nothing that a test did not expect.
class PowerTestBase : public DmsHostTestBase {
protected:
    void SetUp() override
    {
        DmsHostTestBase::SetUp();
        EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(_, _)).Times(AnyNumber());
        EXPECT_CALL(DisplayAgent(), NotifySpecifiedDisplayPowerEvent(_, _, _)).Times(AnyNumber());
        EXPECT_CALL(DisplayAgent(), NotifyDisplayStateChanged(_, _)).Times(AnyNumber());
        EXPECT_CALL(DisplayAgent(), NotifyDisplayStateChangedById(_, _)).Times(AnyNumber());
        EXPECT_CALL(SceneBoardClient(), OnPowerStatusChanged(_, _, _)).Times(AnyNumber());
    }

    // What DMS answers about the power of the built-in display. The answer of a caller that is
    // not a system application differs, see PowerPermissionTest: a test asks outside such a scope.
    PowerFacts Facts()
    {
        PowerFacts facts;
        facts.displayState = Dms().GetDisplayState(BUILT_IN_SCREEN_ID);
        facts.screenPower = Dms().GetScreenPower(BUILT_IN_SCREEN_ID);
        facts.brightness = Dms().GetScreenBrightness(BUILT_IN_SCREEN_ID);
        return facts;
    }

    // The case fails when DMS reports a power event from now on.
    void ExpectNoReport()
    {
        EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(_, _)).Times(0);
        EXPECT_CALL(DisplayAgent(), NotifySpecifiedDisplayPowerEvent(_, _, _)).Times(0);
        EXPECT_CALL(DisplayAgent(), NotifyDisplayStateChanged(_, _)).Times(0);
        EXPECT_CALL(DisplayAgent(), NotifyDisplayStateChangedById(_, _)).Times(0);
        EXPECT_CALL(SceneBoardClient(), OnPowerStatusChanged(_, _, _)).Times(0);
    }
};

// WakeUpBegin() and WakeUpEnd(): the device wakes up.
class WakeUpTest : public PowerTestBase {};

/**
 * @tc.name: ReportsTheStartOfTheWakeUp
 * @tc.desc: The power manager service says that the device is waking up because the user pressed
 *           the power key. DMS answers true and reports the start of the wake-up to the display
 *           manager client and to the SceneBoard, with the reason.
 * @tc.type: FUNC
 */
HWTEST_F(WakeUpTest, ReportsTheStartOfTheWakeUp, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(DisplayPowerEvent::WAKE_UP, EventStatus::BEGIN)).Times(1);
    EXPECT_CALL(SceneBoardClient(),
        OnPowerStatusChanged(DisplayPowerEvent::WAKE_UP, EventStatus::BEGIN, POWER_KEY)).Times(1);

    EXPECT_TRUE(Dms().WakeUpBegin(POWER_KEY));
}

/**
 * @tc.name: ReportsTheEndOfTheWakeUp
 * @tc.desc: The power manager service says that the device woke up. DMS answers true and reports
 *           the end of the wake-up to the display manager client and to the SceneBoard.
 * @tc.type: FUNC
 */
HWTEST_F(WakeUpTest, ReportsTheEndOfTheWakeUp, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(DisplayPowerEvent::WAKE_UP, EventStatus::END)).Times(1);
    EXPECT_CALL(SceneBoardClient(),
        OnPowerStatusChanged(DisplayPowerEvent::WAKE_UP, EventStatus::END, NO_REASON)).Times(1);

    EXPECT_TRUE(Dms().WakeUpEnd());
}

/**
 * @tc.name: ReportsNothingWhileACollaboratingDeviceShowsTheScreen
 * @tc.desc: The screen was turned off because another device shows it, and the device wakes up.
 *           The SceneBoard shows no lock screen then: DMS answers true for the start and for the
 *           end of the wake-up, and reports nothing.
 * @tc.type: FUNC
 */
HWTEST_F(WakeUpTest, ReportsNothingWhileACollaboratingDeviceShowsTheScreen, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(_, _)).Times(0);
    EXPECT_CALL(SceneBoardClient(), OnPowerStatusChanged(_, _, _)).Times(0);

    EXPECT_TRUE(Dms().WakeUpBegin(COLLABORATION));
    EXPECT_TRUE(Dms().WakeUpEnd());
}

/**
 * @tc.name: AnswersNoToARequestToWakeUpForADream
 * @tc.desc: A dream is what the device shows while it rests with the screen on. The device leaves
 *           a dream by waking up, and does not wake up to show one: DMS answers false to a request
 *           to wake up for a dream, and reports nothing.
 * @tc.type: FUNC
 */
HWTEST_F(WakeUpTest, AnswersNoToARequestToWakeUpForADream, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(_, _)).Times(0);
    EXPECT_CALL(SceneBoardClient(), OnPowerStatusChanged(_, _, _)).Times(0);

    EXPECT_FALSE(Dms().WakeUpBegin(START_DREAM));
}

/**
 * @tc.name: EndsTheDreamWhenTheSceneBoardSaysThatThePictureIsReady
 * @tc.desc: The device is to leave a dream. DMS reports that the dream ends and waits for the
 *           SceneBoard to say that its picture is ready. When the SceneBoard does so while DMS
 *           waits, DMS answers true.
 * @tc.type: FUNC
 */
HWTEST_F(WakeUpTest, EndsTheDreamWhenTheSceneBoardSaysThatThePictureIsReady, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(DisplayPowerEvent::DISPLAY_END_DREAM,
        EventStatus::BEGIN)).Times(1);
    EXPECT_CALL(SceneBoardClient(),
        OnPowerStatusChanged(DisplayPowerEvent::DISPLAY_END_DREAM, EventStatus::BEGIN, END_DREAM)).Times(1);
    // What the SceneBoard does while DMS waits: it says that it stopped showing the dream.
    WhileWaitingForAConditionVariable([this] {
        Dms().NotifyDisplayEvent(DisplayEvent::SCREEN_LOCK_END_DREAM);
    });

    EXPECT_TRUE(Dms().WakeUpBegin(END_DREAM));
}

/**
 * @tc.name: EndsTheDreamWhenTheTimeLimitOfTheWaitPasses
 * @tc.desc: The device is to leave a dream and the SceneBoard says nothing about its picture.
 *           DMS waits for a moment and then answers true.
 * @tc.type: FUNC
 */
HWTEST_F(WakeUpTest, EndsTheDreamWhenTheTimeLimitOfTheWaitPasses, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(DisplayPowerEvent::DISPLAY_END_DREAM,
        EventStatus::BEGIN)).Times(1);
    LetTheNextWaitReachItsTimeLimit();

    EXPECT_TRUE(Dms().WakeUpBegin(END_DREAM));
}

/**
 * @tc.name: AnswersNoWhenTheSceneBoardSaysThatADreamStartsWhileTheDeviceLeavesIt
 * @tc.desc: The device is to leave a dream, and the SceneBoard reports that a dream starts while
 *           DMS waits for the picture of the lock screen. That is not the picture DMS waits for:
 *           DMS answers false.
 * @tc.type: FUNC
 */
HWTEST_F(WakeUpTest, AnswersNoWhenTheSceneBoardSaysThatADreamStartsWhileTheDeviceLeavesIt, TestSize.Level1)
{
    WhileWaitingForAConditionVariable([this] {
        Dms().NotifyDisplayEvent(DisplayEvent::SCREEN_LOCK_START_DREAM);
    });

    EXPECT_FALSE(Dms().WakeUpBegin(END_DREAM));
}

/**
 * @tc.name: TakesTheRequestFromTheShellTool
 * @tc.desc: The shell tool may wake the device up, like the power manager service: DMS answers
 *           true and reports the start of the wake-up.
 * @tc.type: FUNC
 */
HWTEST_F(WakeUpTest, TakesTheRequestFromTheShellTool, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(DisplayPowerEvent::WAKE_UP, EventStatus::BEGIN)).Times(1);
    const CallerScope shellTool(CallerKind::HDCD);

    EXPECT_TRUE(Dms().WakeUpBegin(POWER_KEY));
}

// SuspendBegin() and SuspendEnd(): the device goes to sleep.
class SuspendTest : public PowerTestBase {};

/**
 * @tc.name: ReportsTheStartOfTheSleep
 * @tc.desc: The power manager service says that the device is going to sleep because the user
 *           pressed the power key. DMS answers true and reports the start of the sleep to the
 *           display manager client and to the SceneBoard, with the reason.
 * @tc.type: FUNC
 */
HWTEST_F(SuspendTest, ReportsTheStartOfTheSleep, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(DisplayPowerEvent::SLEEP, EventStatus::BEGIN)).Times(1);
    EXPECT_CALL(SceneBoardClient(),
        OnPowerStatusChanged(DisplayPowerEvent::SLEEP, EventStatus::BEGIN, POWER_KEY)).Times(1);

    EXPECT_TRUE(Dms().SuspendBegin(POWER_KEY));
}

/**
 * @tc.name: ReportsTheEndOfTheSleep
 * @tc.desc: The power manager service says that the device sleeps. DMS answers true and reports
 *           the end of the sleep to the display manager client and to the SceneBoard.
 * @tc.type: FUNC
 */
HWTEST_F(SuspendTest, ReportsTheEndOfTheSleep, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(DisplayPowerEvent::SLEEP, EventStatus::END)).Times(1);
    EXPECT_CALL(SceneBoardClient(),
        OnPowerStatusChanged(DisplayPowerEvent::SLEEP, EventStatus::END, NO_REASON)).Times(1);

    EXPECT_TRUE(Dms().SuspendEnd());
}

/**
 * @tc.name: ReportsNothingWhileACollaboratingDeviceShowsTheScreen
 * @tc.desc: The screen is turned off because another device shows it. The SceneBoard shows no
 *           lock screen then: DMS answers true for the start and for the end of the sleep, and
 *           reports nothing.
 * @tc.type: FUNC
 */
HWTEST_F(SuspendTest, ReportsNothingWhileACollaboratingDeviceShowsTheScreen, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(_, _)).Times(0);
    EXPECT_CALL(SceneBoardClient(), OnPowerStatusChanged(_, _, _)).Times(0);

    EXPECT_TRUE(Dms().SuspendBegin(COLLABORATION));
    EXPECT_TRUE(Dms().SuspendEnd());
}

/**
 * @tc.name: AnswersNoToARequestToSleepToLeaveADream
 * @tc.desc: The device leaves a dream by waking up, not by going to sleep. DMS answers false to a
 *           request to sleep in order to leave a dream, and reports nothing.
 * @tc.type: FUNC
 */
HWTEST_F(SuspendTest, AnswersNoToARequestToSleepToLeaveADream, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(_, _)).Times(0);
    EXPECT_CALL(SceneBoardClient(), OnPowerStatusChanged(_, _, _)).Times(0);

    EXPECT_FALSE(Dms().SuspendBegin(END_DREAM));
}

/**
 * @tc.name: StartsTheDreamWhenTheSceneBoardSaysThatThePictureIsReady
 * @tc.desc: The device is to show a dream. DMS reports that the dream starts and waits for the
 *           SceneBoard to say that its picture is ready. When the SceneBoard does so while DMS
 *           waits, DMS answers true.
 * @tc.type: FUNC
 */
HWTEST_F(SuspendTest, StartsTheDreamWhenTheSceneBoardSaysThatThePictureIsReady, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(DisplayPowerEvent::DISPLAY_START_DREAM,
        EventStatus::BEGIN)).Times(1);
    EXPECT_CALL(SceneBoardClient(),
        OnPowerStatusChanged(DisplayPowerEvent::DISPLAY_START_DREAM, EventStatus::BEGIN, START_DREAM)).Times(1);
    // What the SceneBoard does while DMS waits: it says that it shows the dream.
    WhileWaitingForAConditionVariable([this] {
        Dms().NotifyDisplayEvent(DisplayEvent::SCREEN_LOCK_START_DREAM);
    });

    EXPECT_TRUE(Dms().SuspendBegin(START_DREAM));
}

/**
 * @tc.name: StartsTheDreamWhenTheTimeLimitOfTheWaitPasses
 * @tc.desc: The device is to show a dream and the SceneBoard says nothing about its picture. DMS
 *           waits for a moment and then answers true.
 * @tc.type: FUNC
 */
HWTEST_F(SuspendTest, StartsTheDreamWhenTheTimeLimitOfTheWaitPasses, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(DisplayPowerEvent::DISPLAY_START_DREAM,
        EventStatus::BEGIN)).Times(1);
    LetTheNextWaitReachItsTimeLimit();

    EXPECT_TRUE(Dms().SuspendBegin(START_DREAM));
}

/**
 * @tc.name: AnswersNoWhenTheSceneBoardSaysThatADreamEndsWhileTheDeviceShowsIt
 * @tc.desc: The device is to show a dream, and the SceneBoard reports that a dream ends while DMS
 *           waits for the picture of the dream. That is not the picture DMS waits for: DMS answers
 *           false.
 * @tc.type: FUNC
 */
HWTEST_F(SuspendTest, AnswersNoWhenTheSceneBoardSaysThatADreamEndsWhileTheDeviceShowsIt, TestSize.Level1)
{
    WhileWaitingForAConditionVariable([this] {
        Dms().NotifyDisplayEvent(DisplayEvent::SCREEN_LOCK_END_DREAM);
    });

    EXPECT_FALSE(Dms().SuspendBegin(START_DREAM));
}

// TryToCancelScreenOff(): the power manager service stops the sleep that began.
class CancelScreenOffTest : public PowerTestBase {};

/**
 * @tc.name: AnswersNoWhileTheScreenIsNotBeingTurnedOff
 * @tc.desc: Nothing is turning the screen off, so there is nothing to cancel. DMS answers false
 *           and reports nothing.
 * @tc.type: FUNC
 */
HWTEST_F(CancelScreenOffTest, AnswersNoWhileTheScreenIsNotBeingTurnedOff, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(_, _)).Times(0);

    EXPECT_FALSE(Dms().TryToCancelScreenOff());
}

/**
 * @tc.name: CancelsTheSleepThatBegan
 * @tc.desc: The power manager service said that the device is going to sleep because the user
 *           pressed the power key. Before the screen is turned off, the service changes its mind:
 *           DMS answers true and reports that the screen will not be turned off.
 * @tc.type: FUNC
 */
HWTEST_F(CancelScreenOffTest, CancelsTheSleepThatBegan, TestSize.Level1)
{
    ASSERT_TRUE(Dms().SuspendBegin(POWER_KEY));
    testing::Mock::VerifyAndClearExpectations(&DisplayAgent());
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(DisplayPowerEvent::DISPLAY_OFF_CANCELED,
        EventStatus::BEGIN)).Times(1);

    EXPECT_TRUE(Dms().TryToCancelScreenOff());
}

/**
 * @tc.name: AnswersNoToACancellationThatFollowsACollaboratingScreenOff
 * @tc.desc: The screen is turned off because another device shows it. The lock screen is not told
 *           about that sleep, so DMS answers false when the power manager service wants to cancel
 *           it, and reports nothing.
 * @tc.type: FUNC
 */
HWTEST_F(CancelScreenOffTest, AnswersNoToACancellationThatFollowsACollaboratingScreenOff, TestSize.Level1)
{
    ASSERT_TRUE(Dms().SuspendBegin(COLLABORATION));
    testing::Mock::VerifyAndClearExpectations(&DisplayAgent());
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(_, _)).Times(0);

    EXPECT_FALSE(Dms().TryToCancelScreenOff());
}

// SetScreenPowerById(): the power of one screen.
class ScreenPowerByIdTest : public PowerTestBase {};

/**
 * @tc.name: TurnsTheScreenOffAndOn
 * @tc.desc: DMS passes the state of the screen to RenderService. A client that asks for the power
 *           of the screen gets what DMS set.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenPowerByIdTest, TurnsTheScreenOffAndOn, TestSize.Level1)
{
    EXPECT_TRUE(Dms().SetScreenPowerById(BUILT_IN_SCREEN_ID, ScreenPowerState::POWER_OFF, POWER_KEY));
    EXPECT_EQ(Dms().GetScreenPower(BUILT_IN_SCREEN_ID), ScreenPowerState::POWER_OFF);

    EXPECT_TRUE(Dms().SetScreenPowerById(BUILT_IN_SCREEN_ID, ScreenPowerState::POWER_ON, POWER_KEY));
    EXPECT_EQ(Dms().GetScreenPower(BUILT_IN_SCREEN_ID), ScreenPowerState::POWER_ON);

    EXPECT_THAT(PowerStatusesGivenToRenderService(),
        ElementsAre(ScreenPowerStatus::POWER_STATUS_OFF, ScreenPowerStatus::POWER_STATUS_ON));
}

/**
 * @tc.name: ReportsNothingAboutThePowerOfAScreen
 * @tc.desc: DMS sets the power of the screen without reporting it to the display manager client or
 *           to the SceneBoard.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenPowerByIdTest, ReportsNothingAboutThePowerOfAScreen, TestSize.Level1)
{
    ExpectNoReport();

    EXPECT_TRUE(Dms().SetScreenPowerById(BUILT_IN_SCREEN_ID, ScreenPowerState::POWER_OFF, POWER_KEY));
}

/**
 * @tc.name: AnswersNoForAStateThatIsNeitherOnNorOff
 * @tc.desc: The request knows only the states on and off. DMS answers false for another state and
 *           tells RenderService nothing.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenPowerByIdTest, AnswersNoForAStateThatIsNeitherOnNorOff, TestSize.Level1)
{
    EXPECT_FALSE(Dms().SetScreenPowerById(BUILT_IN_SCREEN_ID, ScreenPowerState::POWER_DOZE, POWER_KEY));
    EXPECT_FALSE(Dms().SetScreenPowerById(BUILT_IN_SCREEN_ID, ScreenPowerState::INVALID_STATE, POWER_KEY));

    EXPECT_TRUE(PowerStatusesGivenToRenderService().empty());
}

// SetSpecifiedScreenPower(): the power of one screen. The request is for a device with several
// users, where the power manager service sets the power of the screen of the user that it names
// by the id; on the phone of these tests the id is the one of the built-in screen.
class SpecifiedScreenPowerTest : public PowerTestBase {};

/**
 * @tc.name: TurnsTheScreenOffAndReportsIt
 * @tc.desc: DMS passes the state of the screen to RenderService and reports to the display manager
 *           client and to the SceneBoard that the screen is off.
 * @tc.type: FUNC
 */
HWTEST_F(SpecifiedScreenPowerTest, TurnsTheScreenOffAndReportsIt, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(DisplayPowerEvent::DISPLAY_OFF, EventStatus::END)).Times(1);
    EXPECT_CALL(SceneBoardClient(),
        OnPowerStatusChanged(DisplayPowerEvent::DISPLAY_OFF, EventStatus::END, POWER_KEY)).Times(1);

    EXPECT_TRUE(Dms().SetSpecifiedScreenPower(BUILT_IN_SCREEN_ID, ScreenPowerState::POWER_OFF, POWER_KEY));
    EXPECT_THAT(PowerStatusesGivenToRenderService(), ElementsAre(ScreenPowerStatus::POWER_STATUS_OFF));
}

/**
 * @tc.name: TurnsTheScreenOnAndReportsIt
 * @tc.desc: DMS passes the state of the screen to RenderService and reports that the screen is on.
 * @tc.type: FUNC
 */
HWTEST_F(SpecifiedScreenPowerTest, TurnsTheScreenOnAndReportsIt, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(DisplayPowerEvent::DISPLAY_ON, EventStatus::END)).Times(1);
    EXPECT_CALL(SceneBoardClient(),
        OnPowerStatusChanged(DisplayPowerEvent::DISPLAY_ON, EventStatus::END, POWER_KEY)).Times(1);

    EXPECT_TRUE(Dms().SetSpecifiedScreenPower(BUILT_IN_SCREEN_ID, ScreenPowerState::POWER_ON, POWER_KEY));
    EXPECT_THAT(PowerStatusesGivenToRenderService(), ElementsAre(ScreenPowerStatus::POWER_STATUS_ON));
}

/**
 * @tc.name: SetsTheScreenWithoutReportingItWhileACollaboratingDeviceShowsTheScreen
 * @tc.desc: When another device shows the screen, the SceneBoard shows no lock screen: DMS sets
 *           the power of the screen and reports nothing.
 * @tc.type: FUNC
 */
HWTEST_F(SpecifiedScreenPowerTest, SetsTheScreenWithoutReportingItWhileACollaboratingDeviceShowsTheScreen,
    TestSize.Level1)
{
    ExpectNoReport();

    EXPECT_TRUE(Dms().SetSpecifiedScreenPower(BUILT_IN_SCREEN_ID, ScreenPowerState::POWER_OFF, COLLABORATION));
    EXPECT_THAT(PowerStatusesGivenToRenderService(), ElementsAre(ScreenPowerStatus::POWER_STATUS_OFF));
}

/**
 * @tc.name: AnswersNoForAStateThatIsNeitherOnNorOff
 * @tc.desc: The request knows only the states on and off. DMS answers false for another state and
 *           tells RenderService nothing.
 * @tc.type: FUNC
 */
HWTEST_F(SpecifiedScreenPowerTest, AnswersNoForAStateThatIsNeitherOnNorOff, TestSize.Level1)
{
    EXPECT_FALSE(Dms().SetSpecifiedScreenPower(BUILT_IN_SCREEN_ID, ScreenPowerState::POWER_DOZE, POWER_KEY));

    EXPECT_TRUE(PowerStatusesGivenToRenderService().empty());
}

// SetScreenPowerForAll(): the power of every screen.
class ScreenPowerForAllTest : public PowerTestBase {};

/**
 * @tc.name: TurnsEveryScreenOffAndReportsIt
 * @tc.desc: The user pressed the power key. DMS tells RenderService that the screen is off and
 *           that it is to render one more frame, and reports to the display manager client and to
 *           the SceneBoard that the screen is off. A client that asks for the power of the screen
 *           gets what DMS set.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenPowerForAllTest, TurnsEveryScreenOffAndReportsIt, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(DisplayPowerEvent::DISPLAY_OFF, EventStatus::END)).Times(1);
    EXPECT_CALL(SceneBoardClient(),
        OnPowerStatusChanged(DisplayPowerEvent::DISPLAY_OFF, EventStatus::END, POWER_KEY)).Times(1);

    EXPECT_TRUE(Dms().SetScreenPowerForAll(ScreenPowerState::POWER_OFF, POWER_KEY));
    RunPendingTasks();

    EXPECT_EQ(Dms().GetScreenPower(), ScreenPowerState::POWER_OFF);
    EXPECT_THAT(PowerStatusesGivenToRenderService(), ElementsAre(ScreenPowerStatus::POWER_STATUS_OFF));
    EXPECT_EQ(RsStub::Instance().CountCalls("MarkPowerOffNeedProcessOneFrame"), 1u);
}

/**
 * @tc.name: TurnsEveryScreenOnAndReportsIt
 * @tc.desc: DMS tells RenderService that the screen is on and reports to the display manager client
 *           and to the SceneBoard that the screen is on. A client that asks for the power of the
 *           screen gets what DMS set.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenPowerForAllTest, TurnsEveryScreenOnAndReportsIt, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(DisplayPowerEvent::DISPLAY_ON, EventStatus::END)).Times(1);
    EXPECT_CALL(SceneBoardClient(),
        OnPowerStatusChanged(DisplayPowerEvent::DISPLAY_ON, EventStatus::END, POWER_KEY)).Times(1);

    EXPECT_TRUE(Dms().SetScreenPowerForAll(ScreenPowerState::POWER_ON, POWER_KEY));
    RunPendingTasks();

    EXPECT_EQ(Dms().GetScreenPower(), ScreenPowerState::POWER_ON);
    EXPECT_THAT(PowerStatusesGivenToRenderService(), ElementsAre(ScreenPowerStatus::POWER_STATUS_ON));
    EXPECT_EQ(RsStub::Instance().CountCalls("MarkPowerOffNeedProcessOneFrame"), 0u);
}

/**
 * @tc.name: PutsEveryScreenIntoDozeAndReportsIt
 * @tc.desc: The service of the always-on display asks for the low-power state. DMS tells RenderService
 *           and reports to the display manager client and to the SceneBoard that the screen is in
 *           that state, with the reason.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenPowerForAllTest, PutsEveryScreenIntoDozeAndReportsIt, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(DisplayPowerEvent::DISPLAY_DOZE, EventStatus::END)).Times(1);
    EXPECT_CALL(SceneBoardClient(), OnPowerStatusChanged(DisplayPowerEvent::DISPLAY_DOZE, EventStatus::END,
        PowerStateChangeReason::STATE_CHANGE_REASON_AOD_SET_DOZE)).Times(1);

    EXPECT_TRUE(Dms().SetScreenPowerForAll(ScreenPowerState::POWER_DOZE,
        PowerStateChangeReason::STATE_CHANGE_REASON_AOD_SET_DOZE));
    RunPendingTasks();

    EXPECT_THAT(PowerStatusesGivenToRenderService(), ElementsAre(ScreenPowerStatus::POWER_STATUS_DOZE));
}

/**
 * @tc.name: AnswersNoForAStateThatIsNoPowerState
 * @tc.desc: DMS answers false for a value that is no power state, and tells RenderService and the
 *           clients nothing.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenPowerForAllTest, AnswersNoForAStateThatIsNoPowerState, TestSize.Level1)
{
    ExpectNoReport();

    EXPECT_FALSE(Dms().SetScreenPowerForAll(ScreenPowerState::INVALID_STATE, POWER_KEY));

    EXPECT_TRUE(PowerStatusesGivenToRenderService().empty());
}

// SetScreenPowerForSpecifiedId(): the power of the screen of one display. The request is for a
// device with several users, where the power manager service names the display.
class ScreenPowerOfADisplayTest : public PowerTestBase {};

/**
 * @tc.name: TurnsTheScreenOfTheDisplayOffAndReportsIt
 * @tc.desc: A worker thread of DMS tells RenderService that the screen is off, and DMS reports to
 *           the display manager client and to the SceneBoard that the screen of the display is off.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenPowerOfADisplayTest, TurnsTheScreenOfTheDisplayOffAndReportsIt, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifySpecifiedDisplayPowerEvent(BUILT_IN_SCREEN_ID,
        DisplayPowerEvent::DISPLAY_OFF, EventStatus::END)).Times(1);
    EXPECT_CALL(SceneBoardClient(),
        OnPowerStatusChanged(DisplayPowerEvent::DISPLAY_OFF, EventStatus::END, POWER_KEY)).Times(1);
    LetAWorkerThreadRunWhileDmsWaits();

    EXPECT_TRUE(Dms().SetScreenPowerForSpecifiedId(BUILT_IN_SCREEN_ID, ScreenPowerState::POWER_OFF, POWER_KEY));

    EXPECT_THAT(PowerStatusesGivenToRenderService(), ElementsAre(ScreenPowerStatus::POWER_STATUS_OFF));
}

/**
 * @tc.name: ReportsTheScreenAsOffAlsoWhenNoWorkerThreadPassedTheStateToRenderServiceInTime
 * @tc.desc: No worker thread of DMS passes the state of the screen to RenderService while DMS
 *           waits for it. DMS stops waiting when the time limit passes and reports to the display
 *           manager client and to the SceneBoard that the screen of the display is off; a client
 *           that asks for the power of the screen gets what RenderService knew before.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenPowerOfADisplayTest, ReportsTheScreenAsOffAlsoWhenNoWorkerThreadPassedTheStateToRenderServiceInTime,
    TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifySpecifiedDisplayPowerEvent(BUILT_IN_SCREEN_ID,
        DisplayPowerEvent::DISPLAY_OFF, EventStatus::END)).Times(1);

    EXPECT_TRUE(Dms().SetScreenPowerForSpecifiedId(BUILT_IN_SCREEN_ID, ScreenPowerState::POWER_OFF, POWER_KEY));
    EXPECT_EQ(Dms().GetScreenPower(BUILT_IN_SCREEN_ID), ScreenPowerState::POWER_ON);

    // The worker thread runs late: RenderService gets the state after the report.
    RunPendingTasks();
    EXPECT_EQ(Dms().GetScreenPower(BUILT_IN_SCREEN_ID), ScreenPowerState::POWER_OFF);
}

/**
 * @tc.name: AnswersNoForADisplayThatDoesNotExistButReportsItsScreenAsOff
 * @tc.desc: The power manager service names a display that does not exist. DMS answers false and
 *           tells RenderService nothing, but reports to the display manager client that the screen
 *           of that display is off. The case pins what DMS does today, see the open issues of the
 *           design, docs/dms/dms_host_test/dms_host_test.md.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenPowerOfADisplayTest, AnswersNoForADisplayThatDoesNotExistButReportsItsScreenAsOff, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifySpecifiedDisplayPowerEvent(UNKNOWN_DISPLAY,
        DisplayPowerEvent::DISPLAY_OFF, EventStatus::END)).Times(1);
    EXPECT_CALL(SceneBoardClient(), OnPowerStatusChanged(_, _, _)).Times(0);

    EXPECT_FALSE(Dms().SetScreenPowerForSpecifiedId(UNKNOWN_DISPLAY, ScreenPowerState::POWER_OFF, POWER_KEY));

    RunPendingTasks();
    EXPECT_TRUE(RsStub::Instance().Calls("SetScreenPowerStatus").empty());
}

/**
 * @tc.name: AnswersNoForAStateThatIsNeitherOnNorOff
 * @tc.desc: The request knows only the states on and off. DMS answers false for another state.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenPowerOfADisplayTest, AnswersNoForAStateThatIsNeitherOnNorOff, TestSize.Level1)
{
    ExpectNoReport();

    EXPECT_FALSE(Dms().SetScreenPowerForSpecifiedId(BUILT_IN_SCREEN_ID, ScreenPowerState::POWER_DOZE, POWER_KEY));
    EXPECT_TRUE(PowerStatusesGivenToRenderService().empty());
}

// GetScreenPower(): the power of a screen, which RenderService knows.
class ScreenPowerQueryTest : public PowerTestBase {};

/**
 * @tc.name: AnswersWhatRenderServiceSaysAboutTheScreen
 * @tc.desc: DMS asks RenderService for the power of the screen and answers the state for the states
 *           on and off. For the request without a screen it asks for the power of the default
 *           screen, which is the built-in screen. The other states are the subject of an open issue
 *           of the design, see docs/dms/dms_host_test/dms_host_test.md.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenPowerQueryTest, AnswersWhatRenderServiceSaysAboutTheScreen, TestSize.Level1)
{
    RsStub::Instance().powerStatus[BUILT_IN_SCREEN_ID] = ScreenPowerStatus::POWER_STATUS_OFF;

    EXPECT_EQ(Dms().GetScreenPower(BUILT_IN_SCREEN_ID), ScreenPowerState::POWER_OFF);
    EXPECT_EQ(Dms().GetScreenPower(), ScreenPowerState::POWER_OFF);

    RsStub::Instance().powerStatus[BUILT_IN_SCREEN_ID] = ScreenPowerStatus::POWER_STATUS_ON;

    EXPECT_EQ(Dms().GetScreenPower(BUILT_IN_SCREEN_ID), ScreenPowerState::POWER_ON);
    EXPECT_EQ(Dms().GetScreenPower(), ScreenPowerState::POWER_ON);
}

// SetDisplayState() and GetDisplayState(): the state of the display as the power manager service
// sees it.
class DisplayStateTest : public PowerTestBase {};

/**
 * @tc.name: IsUnknownAtTheStart
 * @tc.desc: The power manager service has not told DMS the state of the display. DMS answers
 *           DisplayState::UNKNOWN.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayStateTest, IsUnknownAtTheStart, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetDisplayState(BUILT_IN_SCREEN_ID), DisplayState::UNKNOWN);
}

/**
 * @tc.name: TurnsOnAndReportsIt
 * @tc.desc: The power manager service says that the display is on. DMS answers true, reports the
 *           state to the display manager client and to the SceneBoard, and answers the state to a
 *           later request.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayStateTest, TurnsOnAndReportsIt, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(DisplayPowerEvent::DISPLAY_ON, EventStatus::BEGIN)).Times(1);
    EXPECT_CALL(SceneBoardClient(),
        OnPowerStatusChanged(DisplayPowerEvent::DISPLAY_ON, EventStatus::BEGIN, NO_REASON)).Times(1);
    EXPECT_CALL(DisplayAgent(), NotifyDisplayStateChanged(DISPLAY_ID_INVALID, DisplayState::ON)).Times(1);

    EXPECT_TRUE(Dms().SetDisplayState(DisplayState::ON));

    EXPECT_EQ(Dms().GetDisplayState(BUILT_IN_SCREEN_ID), DisplayState::ON);
}

/**
 * @tc.name: TurnsOffAndReportsIt
 * @tc.desc: The power manager service says that the display is off. DMS answers true, reports the
 *           state to the display manager client and to the SceneBoard, and answers the state to a
 *           later request.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayStateTest, TurnsOffAndReportsIt, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(DisplayPowerEvent::DISPLAY_OFF, EventStatus::BEGIN)).Times(1);
    EXPECT_CALL(SceneBoardClient(),
        OnPowerStatusChanged(DisplayPowerEvent::DISPLAY_OFF, EventStatus::BEGIN, NO_REASON)).Times(1);
    EXPECT_CALL(DisplayAgent(), NotifyDisplayStateChanged(DISPLAY_ID_INVALID, DisplayState::OFF)).Times(1);

    EXPECT_TRUE(Dms().SetDisplayState(DisplayState::OFF));

    EXPECT_EQ(Dms().GetDisplayState(BUILT_IN_SCREEN_ID), DisplayState::OFF);
}

/**
 * @tc.name: AnswersNoToTheNextRequestWhateverStateItNames
 * @tc.desc: The power manager service said once that the display is on. DMS then waits for the
 *           service to turn the screen on or off, and answers false to every request that sets
 *           the state of the display again, whatever state the request names. DMS reports nothing
 *           and keeps the state.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayStateTest, AnswersNoToTheNextRequestWhateverStateItNames, TestSize.Level1)
{
    ASSERT_TRUE(Dms().SetDisplayState(DisplayState::ON));
    ExpectNoReport();

    EXPECT_FALSE(Dms().SetDisplayState(DisplayState::ON));
    EXPECT_FALSE(Dms().SetDisplayState(DisplayState::OFF));
    EXPECT_FALSE(Dms().SetDisplayState(DisplayState::DOZE));
    EXPECT_FALSE(Dms().SetDisplayState(DisplayState::DOZE_SUSPEND));
    EXPECT_FALSE(Dms().SetDisplayState(DisplayState::VR));

    EXPECT_EQ(Dms().GetDisplayState(BUILT_IN_SCREEN_ID), DisplayState::ON);
}

/**
 * @tc.name: AnswersTheStateOfADisplayThatWasNamed
 * @tc.desc: The power manager service of a device with several users names the display whose state
 *           it sets. DMS answers true, reports the display and its state to the display manager
 *           client, and answers false for a display that does not exist.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayStateTest, AnswersTheStateOfADisplayThatWasNamed, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayStateChangedById(BUILT_IN_SCREEN_ID, DisplayState::OFF)).Times(1);

    EXPECT_TRUE(Dms().SetDisplayState(BUILT_IN_SCREEN_ID, DisplayState::OFF));
    EXPECT_FALSE(Dms().SetDisplayState(UNKNOWN_DISPLAY, DisplayState::OFF));
}

/**
 * @tc.name: AnswersNoToARequestForAStateThatIsNoStateOfADisplay
 * @tc.desc: The request without a display knows the four states that a display can be in. DMS
 *           answers false to a request for another state, and reports nothing.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayStateTest, AnswersNoToARequestForAStateThatIsNoStateOfADisplay, TestSize.Level1)
{
    ExpectNoReport();

    EXPECT_FALSE(Dms().SetDisplayState(DisplayState::UNKNOWN));

    EXPECT_EQ(Dms().GetDisplayState(BUILT_IN_SCREEN_ID), DisplayState::UNKNOWN);
}

// The requests about the wake-up and the sleep of one display: the power manager service of a
// device with several users makes them.
class PowerOfADisplayTest : public PowerTestBase {};

/**
 * @tc.name: ReportsTheWakeUpOfADisplay
 * @tc.desc: DMS reports the start of the wake-up of the display to the display manager client and
 *           to the SceneBoard.
 * @tc.type: FUNC
 */
HWTEST_F(PowerOfADisplayTest, ReportsTheWakeUpOfADisplay, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifySpecifiedDisplayPowerEvent(BUILT_IN_SCREEN_ID,
        DisplayPowerEvent::WAKE_UP, EventStatus::BEGIN)).Times(1);
    EXPECT_CALL(SceneBoardClient(),
        OnPowerStatusChanged(DisplayPowerEvent::WAKE_UP, EventStatus::BEGIN, POWER_KEY)).Times(1);

    EXPECT_TRUE(Dms().WakeUpBegin(BUILT_IN_SCREEN_ID, POWER_KEY));
}

/**
 * @tc.name: ReportsTheEndOfTheWakeUpOfADisplay
 * @tc.desc: DMS reports the end of the wake-up of the display to the display manager client and to
 *           the SceneBoard.
 * @tc.type: FUNC
 */
HWTEST_F(PowerOfADisplayTest, ReportsTheEndOfTheWakeUpOfADisplay, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifySpecifiedDisplayPowerEvent(BUILT_IN_SCREEN_ID,
        DisplayPowerEvent::WAKE_UP, EventStatus::END)).Times(1);
    EXPECT_CALL(SceneBoardClient(),
        OnPowerStatusChanged(DisplayPowerEvent::WAKE_UP, EventStatus::END, NO_REASON)).Times(1);

    EXPECT_TRUE(Dms().WakeUpEnd(BUILT_IN_SCREEN_ID));
}

/**
 * @tc.name: ReportsTheSleepOfADisplay
 * @tc.desc: DMS reports the start of the sleep of the display to the display manager client and to
 *           the SceneBoard.
 * @tc.type: FUNC
 */
HWTEST_F(PowerOfADisplayTest, ReportsTheSleepOfADisplay, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifySpecifiedDisplayPowerEvent(BUILT_IN_SCREEN_ID,
        DisplayPowerEvent::SLEEP, EventStatus::BEGIN)).Times(1);
    EXPECT_CALL(SceneBoardClient(),
        OnPowerStatusChanged(DisplayPowerEvent::SLEEP, EventStatus::BEGIN, POWER_KEY)).Times(1);

    EXPECT_TRUE(Dms().SuspendBegin(BUILT_IN_SCREEN_ID, POWER_KEY));
}

/**
 * @tc.name: ReportsTheEndOfTheSleepOfADisplay
 * @tc.desc: DMS reports the end of the sleep of the display to the display manager client and to
 *           the SceneBoard.
 * @tc.type: FUNC
 */
HWTEST_F(PowerOfADisplayTest, ReportsTheEndOfTheSleepOfADisplay, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifySpecifiedDisplayPowerEvent(BUILT_IN_SCREEN_ID,
        DisplayPowerEvent::SLEEP, EventStatus::END)).Times(1);
    EXPECT_CALL(SceneBoardClient(),
        OnPowerStatusChanged(DisplayPowerEvent::SLEEP, EventStatus::END, NO_REASON)).Times(1);

    EXPECT_TRUE(Dms().SuspendEnd(BUILT_IN_SCREEN_ID));
}

/**
 * @tc.name: AnswersNoForADisplayThatDoesNotExist
 * @tc.desc: The power manager service names a display that does not exist. DMS answers false for
 *           each request and reports nothing.
 * @tc.type: FUNC
 */
HWTEST_F(PowerOfADisplayTest, AnswersNoForADisplayThatDoesNotExist, TestSize.Level1)
{
    ExpectNoReport();

    EXPECT_FALSE(Dms().WakeUpBegin(UNKNOWN_DISPLAY, POWER_KEY));
    EXPECT_FALSE(Dms().WakeUpEnd(UNKNOWN_DISPLAY));
    EXPECT_FALSE(Dms().SuspendBegin(UNKNOWN_DISPLAY, POWER_KEY));
    EXPECT_FALSE(Dms().SuspendEnd(UNKNOWN_DISPLAY));
}

// SetScreenBrightness() and GetScreenBrightness(): the brightness of a screen.
class BrightnessTest : public PowerTestBase {};

/**
 * @tc.name: SetsTheBrightnessOfAScreen
 * @tc.desc: DMS passes the level of the brightness to RenderService. A client that asks for the
 *           brightness of the screen gets the level.
 * @tc.type: FUNC
 */
HWTEST_F(BrightnessTest, SetsTheBrightnessOfAScreen, TestSize.Level1)
{
    const DmsScreenBrightnessData brightness(BUILT_IN_SCREEN_ID, 120);

    EXPECT_TRUE(Dms().SetScreenBrightness(brightness));
    EXPECT_EQ(Dms().GetScreenBrightness(BUILT_IN_SCREEN_ID), 120u);

    const RsStub::Call* call = RsStub::Instance().LastCall("SetScreenBacklight", BUILT_IN_SCREEN_ID);
    ASSERT_NE(call, nullptr);
    EXPECT_EQ(call->arg0, 120);
}

/**
 * @tc.name: AnswersZeroForAScreenWhoseBrightnessWasNotSet
 * @tc.desc: RenderService knows no brightness for the screen and answers none. DMS answers 0.
 * @tc.type: FUNC
 */
HWTEST_F(BrightnessTest, AnswersZeroForAScreenWhoseBrightnessWasNotSet, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetScreenBrightness(UNKNOWN_DISPLAY), 0u);
}

// SetScreenOffDelayTime() and SetScreenOnDelayTime(): how long DMS waits for the screen to be off
// or on. The power manager service names the delay and DMS answers the delay it took.
class ScreenDelayTest : public PowerTestBase {};

/**
 * @tc.name: TakesAShortDelayForTurningTheScreenOff
 * @tc.desc: A delay of at most 300 ms is taken as it is.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDelayTest, TakesAShortDelayForTurningTheScreenOff, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetScreenOffDelayTime(10), 10);
    EXPECT_EQ(Dms().SetScreenOffDelayTime(300), 300);
}

/**
 * @tc.name: RaisesADelayForTurningTheScreenOffThatIsLongerThanAShortOne
 * @tc.desc: A delay between 300 ms and 1500 ms is raised to 1500 ms: DMS waits that long for the
 *           screen to be off at least.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDelayTest, RaisesADelayForTurningTheScreenOffThatIsLongerThanAShortOne, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetScreenOffDelayTime(301), 1500);
    EXPECT_EQ(Dms().SetScreenOffDelayTime(500), 1500);
}

/**
 * @tc.name: LimitsTheDelayForTurningTheScreenOff
 * @tc.desc: DMS limits the delay for turning the screen off to three and a half seconds.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDelayTest, LimitsTheDelayForTurningTheScreenOff, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetScreenOffDelayTime(1500), 1500);
    EXPECT_EQ(Dms().SetScreenOffDelayTime(3500), 3500);
    EXPECT_EQ(Dms().SetScreenOffDelayTime(5000), 3500);
}

/**
 * @tc.name: TakesTheDelayForTurningTheScreenOn
 * @tc.desc: A delay of at most 300 ms is taken as it is.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDelayTest, TakesTheDelayForTurningTheScreenOn, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetScreenOnDelayTime(10), 10);
    EXPECT_EQ(Dms().SetScreenOnDelayTime(300), 300);
}

/**
 * @tc.name: LimitsTheDelayForTurningTheScreenOn
 * @tc.desc: DMS limits the delay for turning the screen on to three tenths of a second.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDelayTest, LimitsTheDelayForTurningTheScreenOn, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetScreenOnDelayTime(301), 300);
    EXPECT_EQ(Dms().SetScreenOnDelayTime(99999), 300);
}

// SynchronizePowerStatus(): the service of the always-on display asks DMS to pass the power state
// of the device to RenderService.
class SynchronizePowerTest : public PowerTestBase {};

/**
 * @tc.name: AnswersNoOnAPhone
 * @tc.desc: DMS synchronizes the power state only on a fold device, whose screens it controls. On
 *           the phone of these tests it answers false and tells RenderService nothing.
 * @tc.type: FUNC
 */
HWTEST_F(SynchronizePowerTest, AnswersNoOnAPhone, TestSize.Level1)
{
    EXPECT_FALSE(Dms().SynchronizePowerStatus(ScreenPowerState::POWER_ON));

    EXPECT_TRUE(RsStub::Instance().Calls("SetScreenPowerStatus").empty());
}

// DisablePowerOffRenderControl(): the screen is to keep rendering while it is off.
class PowerOffRenderControlTest : public PowerTestBase {};

/**
 * @tc.name: TellsRenderServiceToKeepRenderingWhileTheScreenIsOff
 * @tc.desc: DMS tells RenderService not to control the rendering while the screen is off.
 * @tc.type: FUNC
 */
HWTEST_F(PowerOffRenderControlTest, TellsRenderServiceToKeepRenderingWhileTheScreenIsOff, TestSize.Level1)
{
    Dms().DisablePowerOffRenderControl(BUILT_IN_SCREEN_ID);

    EXPECT_THAT(RsStub::Instance().Calls("DisablePowerOffRenderControl"),
        ElementsAre(Field(&RsStub::Call::screenId, BUILT_IN_SCREEN_ID)));
}

/**
 * @tc.name: TellsRenderServiceNothingForAScreenThatDoesNotExist
 * @tc.desc: DMS tells RenderService nothing for a screen that it does not know.
 * @tc.type: FUNC
 */
HWTEST_F(PowerOffRenderControlTest, TellsRenderServiceNothingForAScreenThatDoesNotExist, TestSize.Level1)
{
    Dms().DisablePowerOffRenderControl(50);

    EXPECT_TRUE(RsStub::Instance().Calls("DisablePowerOffRenderControl").empty());
}

// NotifyDisplayEvent(): the SceneBoard reports an event of the lock screen.
class DisplayEventTest : public PowerTestBase {};

/**
 * @tc.name: ReportsThatTheDesktopIsReadyWhenTheUserUnlocked
 * @tc.desc: The SceneBoard says that the user unlocked the device. DMS tells the SceneBoard that
 *           the display is about to unlock, and reports to the display manager client and to the
 *           SceneBoard that the desktop is ready.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayEventTest, ReportsThatTheDesktopIsReadyWhenTheUserUnlocked, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnDisplayStateChanged(DISPLAY_ID_INVALID, _, _,
        DisplayStateChangeType::BEFORE_UNLOCK)).Times(1);
    EXPECT_CALL(DisplayAgent(), NotifyDisplayPowerEvent(DisplayPowerEvent::DESKTOP_READY, EventStatus::BEGIN)).Times(1);
    EXPECT_CALL(SceneBoardClient(),
        OnPowerStatusChanged(DisplayPowerEvent::DESKTOP_READY, EventStatus::BEGIN, NO_REASON)).Times(1);

    Dms().NotifyDisplayEvent(DisplayEvent::UNLOCK);
}

/**
 * @tc.name: ReportsNothingForTheOtherEventsOfTheLockScreen
 * @tc.desc: The SceneBoard reports that the lock screen was drawn, that it is going to sleep, that
 *           it is off, that it recognized a fingerprint or that it finished dozing, or that a dream
 *           starts or ends. Nothing is waking up or going to sleep on the phone at rest: DMS reports
 *           nothing, tells RenderService nothing and answers the power state as before.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayEventTest, ReportsNothingForTheOtherEventsOfTheLockScreen, TestSize.Level1)
{
    const PowerFacts before = Facts();
    const size_t callsToRenderService = CallsThatChangeSomethingInRenderService();
    ExpectNoReport();

    Dms().NotifyDisplayEvent(DisplayEvent::KEYGUARD_DRAWN);
    Dms().NotifyDisplayEvent(DisplayEvent::SCREEN_LOCK_SUSPEND);
    Dms().NotifyDisplayEvent(DisplayEvent::SCREEN_LOCK_OFF);
    Dms().NotifyDisplayEvent(DisplayEvent::SCREEN_LOCK_FINGERPRINT);
    Dms().NotifyDisplayEvent(DisplayEvent::SCREEN_LOCK_DOZE_FINISH);
    Dms().NotifyDisplayEvent(DisplayEvent::SCREEN_LOCK_START_DREAM);
    Dms().NotifyDisplayEvent(DisplayEvent::SCREEN_LOCK_END_DREAM);
    RunPendingTasks();

    EXPECT_EQ(Facts(), before);
    EXPECT_EQ(CallsThatChangeSomethingInRenderService(), callsToRenderService);
}

// The requests of the service of the always-on display that change nothing on a phone at rest:
// nothing is waking up or going to sleep. Each case calls one of them and checks that DMS reports
// nothing, tells RenderService nothing and answers the power state as before.
class PowerReportWithoutEffectOnAPhoneTest : public PowerTestBase {};

/**
 * @tc.name: ChangesNothingWhenTheServiceOfTheAlwaysOnDisplaySetsTheState
 * @tc.desc: SetPowerStateForAod(): the service of the always-on display sets the power state of
 *           the device while it wakes up or goes to sleep. On the phone at rest DMS changes
 *           nothing: it reports nothing, tells RenderService nothing and answers the power state as
 *           before.
 * @tc.type: FUNC
 */
HWTEST_F(PowerReportWithoutEffectOnAPhoneTest, ChangesNothingWhenTheServiceOfTheAlwaysOnDisplaySetsTheState,
    TestSize.Level1)
{
    const PowerFacts before = Facts();
    const size_t callsToRenderService = CallsThatChangeSomethingInRenderService();
    ExpectNoReport();

    Dms().SetPowerStateForAod(ScreenPowerState::POWER_DOZE);
    Dms().SetPowerStateForAod(ScreenPowerState::POWER_DOZE_SUSPEND);
    Dms().SetPowerStateForAod(ScreenPowerState::POWER_OFF);
    Dms().SetPowerStateForAod(ScreenPowerState::POWER_ON);
    RunPendingTasks();

    EXPECT_EQ(Facts(), before);
    EXPECT_EQ(CallsThatChangeSomethingInRenderService(), callsToRenderService);
}

/**
 * @tc.name: ChangesNothingWhenTheServiceOfTheAlwaysOnDisplayReportsAnOperation
 * @tc.desc: NotifyAodOpCompletion(): the service of the always-on display says that it entered or
 *           left. On the phone at rest DMS changes nothing: it reports nothing, tells
 *           RenderService nothing and answers the power state as before.
 * @tc.type: FUNC
 */
HWTEST_F(PowerReportWithoutEffectOnAPhoneTest, ChangesNothingWhenTheServiceOfTheAlwaysOnDisplayReportsAnOperation,
    TestSize.Level1)
{
    const PowerFacts before = Facts();
    const size_t callsToRenderService = CallsThatChangeSomethingInRenderService();
    ExpectNoReport();

    Dms().NotifyAodOpCompletion(AodOP::ENTER_START, 0);
    Dms().NotifyAodOpCompletion(AodOP::ENTER_FINISH, 0);
    Dms().NotifyAodOpCompletion(AodOP::EXIT_START, 0);
    Dms().NotifyAodOpCompletion(AodOP::EXIT_FINISH, 0);
    RunPendingTasks();

    EXPECT_EQ(Facts(), before);
    EXPECT_EQ(CallsThatChangeSomethingInRenderService(), callsToRenderService);
}

/**
 * @tc.name: ChangesNothingWhenTheServiceOfTheAlwaysOnDisplaySynchronizesTheState
 * @tc.desc: SyncScreenPowerState(): the service of the always-on display asks DMS to take the
 *           power state that RenderService has. On the phone at rest DMS changes nothing: it
 *           reports nothing, tells RenderService nothing and answers the power state as before.
 * @tc.type: FUNC
 */
HWTEST_F(PowerReportWithoutEffectOnAPhoneTest, ChangesNothingWhenTheServiceOfTheAlwaysOnDisplaySynchronizesTheState,
    TestSize.Level1)
{
    const PowerFacts before = Facts();
    const size_t callsToRenderService = CallsThatChangeSomethingInRenderService();
    ExpectNoReport();

    Dms().SyncScreenPowerState(ScreenPowerState::POWER_ON);
    RunPendingTasks();

    EXPECT_EQ(Facts(), before);
    EXPECT_EQ(CallsThatChangeSomethingInRenderService(), callsToRenderService);
}

// The requests about power that a client that is not a system application may not make. The power
// manager service, the shell tool and the service of the always-on display make them.
class PowerPermissionTest : public PowerTestBase {};

/**
 * @tc.name: RefusesTheWakeUp
 * @tc.desc: DMS answers false to the requests about the wake-up, and reports nothing.
 * @tc.type: FUNC
 */
HWTEST_F(PowerPermissionTest, RefusesTheWakeUp, TestSize.Level1)
{
    ExpectNoReport();
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);

    EXPECT_FALSE(Dms().WakeUpBegin(POWER_KEY));
    EXPECT_FALSE(Dms().WakeUpBegin(BUILT_IN_SCREEN_ID, POWER_KEY));
    EXPECT_FALSE(Dms().WakeUpEnd());
    EXPECT_FALSE(Dms().WakeUpEnd(BUILT_IN_SCREEN_ID));
}

/**
 * @tc.name: RefusesTheSleep
 * @tc.desc: DMS answers false to the requests about the sleep and about cancelling it, and reports
 *           nothing.
 * @tc.type: FUNC
 */
HWTEST_F(PowerPermissionTest, RefusesTheSleep, TestSize.Level1)
{
    ExpectNoReport();
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);

    EXPECT_FALSE(Dms().SuspendBegin(POWER_KEY));
    EXPECT_FALSE(Dms().SuspendBegin(BUILT_IN_SCREEN_ID, POWER_KEY));
    EXPECT_FALSE(Dms().SuspendEnd());
    EXPECT_FALSE(Dms().SuspendEnd(BUILT_IN_SCREEN_ID));
    EXPECT_FALSE(Dms().TryToCancelScreenOff());
}

/**
 * @tc.name: RefusesToSetThePowerOfAScreen
 * @tc.desc: DMS answers false to the requests that set the power of a screen, tells RenderService
 *           nothing, and reports nothing.
 * @tc.type: FUNC
 */
HWTEST_F(PowerPermissionTest, RefusesToSetThePowerOfAScreen, TestSize.Level1)
{
    ExpectNoReport();
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);

    EXPECT_FALSE(Dms().SetScreenPowerById(BUILT_IN_SCREEN_ID, ScreenPowerState::POWER_OFF, POWER_KEY));
    EXPECT_FALSE(Dms().SetSpecifiedScreenPower(BUILT_IN_SCREEN_ID, ScreenPowerState::POWER_OFF, POWER_KEY));
    EXPECT_FALSE(Dms().SetScreenPowerForAll(ScreenPowerState::POWER_OFF, POWER_KEY));
    EXPECT_FALSE(Dms().SetScreenPowerForSpecifiedId(BUILT_IN_SCREEN_ID, ScreenPowerState::POWER_OFF, POWER_KEY));
    EXPECT_FALSE(Dms().SynchronizePowerStatus(ScreenPowerState::POWER_OFF));

    EXPECT_TRUE(RsStub::Instance().Calls("SetScreenPowerStatus").empty());
}

/**
 * @tc.name: RefusesToAnswerThePowerOfAScreen
 * @tc.desc: DMS answers ScreenPowerState::INVALID_STATE to the requests that ask for the power of a
 *           screen.
 * @tc.type: FUNC
 */
HWTEST_F(PowerPermissionTest, RefusesToAnswerThePowerOfAScreen, TestSize.Level1)
{
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().GetScreenPower(BUILT_IN_SCREEN_ID), ScreenPowerState::INVALID_STATE);
    EXPECT_EQ(Dms().GetScreenPower(), ScreenPowerState::INVALID_STATE);
}

/**
 * @tc.name: RefusesToSetTheStateOfTheDisplay
 * @tc.desc: DMS answers false to the requests that set the state of the display, and reports
 *           nothing.
 * @tc.type: FUNC
 */
HWTEST_F(PowerPermissionTest, RefusesToSetTheStateOfTheDisplay, TestSize.Level1)
{
    ExpectNoReport();
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);

    EXPECT_FALSE(Dms().SetDisplayState(DisplayState::OFF));
    EXPECT_FALSE(Dms().SetDisplayState(BUILT_IN_SCREEN_ID, DisplayState::OFF));
}

/**
 * @tc.name: RefusesToSetTheBrightnessAndTheDelays
 * @tc.desc: DMS answers false and 0 to the requests that set the brightness and the delays, and
 *           tells RenderService nothing.
 * @tc.type: FUNC
 */
HWTEST_F(PowerPermissionTest, RefusesToSetTheBrightnessAndTheDelays, TestSize.Level1)
{
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);

    EXPECT_FALSE(Dms().SetScreenBrightness(DmsScreenBrightnessData(BUILT_IN_SCREEN_ID, 120)));
    EXPECT_EQ(Dms().SetScreenOffDelayTime(10), 0);
    EXPECT_EQ(Dms().SetScreenOnDelayTime(10), 0);
    Dms().SyncScreenPowerState(ScreenPowerState::POWER_ON);
    Dms().DisablePowerOffRenderControl(BUILT_IN_SCREEN_ID);

    EXPECT_TRUE(RsStub::Instance().Calls("SetScreenBacklight").empty());
    EXPECT_TRUE(RsStub::Instance().Calls("DisablePowerOffRenderControl").empty());
}

/**
 * @tc.name: ChangesNothingForTheEventsAndTheReportsOfAClientThatIsNotASystemApplication
 * @tc.desc: A client that is not a system application sends the events of the lock screen and the
 *           requests of the service of the always-on display. On the phone at rest DMS reports
 *           nothing, tells RenderService nothing and answers the power state as before.
 * @tc.type: FUNC
 */
HWTEST_F(PowerPermissionTest, ChangesNothingForTheEventsAndTheReportsOfAClientThatIsNotASystemApplication,
    TestSize.Level1)
{
    const PowerFacts before = Facts();
    const size_t callsToRenderService = CallsThatChangeSomethingInRenderService();
    ExpectNoReport();
    {
        const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
        Dms().NotifyDisplayEvent(DisplayEvent::KEYGUARD_DRAWN);
        Dms().NotifyDisplayEvent(DisplayEvent::SCREEN_LOCK_SUSPEND);
        Dms().SetPowerStateForAod(ScreenPowerState::POWER_DOZE);
        Dms().SetPowerStateForAod(ScreenPowerState::POWER_OFF);
        Dms().NotifyAodOpCompletion(AodOP::ENTER_FINISH, 0);
        Dms().SyncScreenPowerState(ScreenPowerState::POWER_ON);
        RunPendingTasks();
    }

    EXPECT_EQ(Facts(), before);
    EXPECT_EQ(CallsThatChangeSomethingInRenderService(), callsToRenderService);
}
} // namespace OHOS::Rosen
