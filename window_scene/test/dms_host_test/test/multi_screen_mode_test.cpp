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
 * What DMS answers about using several screens at once, and how it switches a PC between a second
 * screen that shows something of its own and a second screen that shows what the main screen
 * shows. The tests check what DMS answers, what it reports to the two listeners, and what it
 * passes to RenderService (RsStub).
 *
 * On a PC, DMS changes the mode of two screens together with the client of the SceneBoard: DMS
 * reports a step to the client and waits for the answer of the client. The client of a test is a
 * mock and answers nothing, so a test sees the steps of DMS itself, see WaitForConditionVariable()
 * in "fake_queue/fake_task_queue.h" for the one wait that is in the way.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "caller_identity.h"
#include "dms_host_test_base.h"
#include "graphic_2d/rs_stub.h"
#include "replaced/replaced_stubs.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DmsHostTestBase;
using DmsHostTest::RsStub;
using DmsHostTest::SceneConfigStub;

namespace {
// The two screens of a device that has two: the built-in screen and a screen that a user attached.
constexpr ScreenId BUILT_IN_SCREEN_ID = 0;
constexpr ScreenId SECOND_SCREEN_ID = 1;
// A screen that does not exist.
constexpr ScreenId UNKNOWN_SCREEN_ID = 7;
// The size of the built-in screen, see DmsHostTestBase::ConfigureDms().
constexpr int32_t BUILT_IN_WIDTH = 1316;
constexpr int32_t BUILT_IN_HEIGHT = 2832;
constexpr MultiScreenMode MIRROR = MultiScreenMode::SCREEN_MIRROR;
constexpr MultiScreenMode EXTEND = MultiScreenMode::SCREEN_EXTEND;

// The option of a report to the client of the SceneBoard names the given screen.
MATCHER_P(NamesScreen, screenId, "names the screen " + std::to_string(screenId))
{
    return arg.screenId_ == screenId;
}

// The screen information is the one of the given screen.
MATCHER_P(IsInfoOf, screenId, "is the information of the screen " + std::to_string(screenId))
{
    return arg != nullptr && arg->GetScreenId() == screenId;
}

// The display information is the one of the given display.
MATCHER_P(IsDisplayOf, displayId, "is the information of the display " + std::to_string(displayId))
{
    return arg != nullptr && arg->GetDisplayId() == displayId;
}

// What DMS passed to RenderService in the last call with the given name for the given screen. The
// test fails when DMS made no such call.
const RsStub::Call* LastRenderServiceCall(const char* name, ScreenId screenId)
{
    const RsStub::Call* call = RsStub::Instance().LastCall(name, screenId);
    EXPECT_NE(call, nullptr) << "DMS did not call RenderService." << name << " for screen " << screenId;
    return call;
}

// The place of a screen: its id, and where its left upper corner is.
MultiScreenPositionOptions PlaceOf(ScreenId screenId, int32_t x, int32_t y)
{
    return MultiScreenPositionOptions{ screenId, x, y };
}
} // namespace

// A phone with a second screen that a user attached. A client asks DMS about using several screens
// at once, which a phone does not support.
class MultiScreenModeOnPhoneTest : public DmsHostTestBase {
protected:
    void ConfigureDms() override
    {
        DmsHostTestBase::ConfigureDms();
        DescribeScreen(SECOND_SCREEN_ID, DmsHostTest::ScreenDescription{ 1920, 1080, { 60 }, 60 });
    }

    // Reports the second screen to DMS.
    void ConnectSecondScreen()
    {
        ConnectScreen(SECOND_SCREEN_ID);
    }
};

/**
 * @tc.name: AnswersErrorForTheModeOfTwoScreensOnAPhone
 * @tc.desc: A client sets whether the second screen shows what the built-in screen shows, or
 *           something of its own. A phone does not switch between the two, so DMS answers an error
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeOnPhoneTest, AnswersErrorForTheModeOfTwoScreensOnAPhone, TestSize.Level1)
{
    ConnectSecondScreen();

    EXPECT_EQ(Dms().SetMultiScreenMode(BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID, MIRROR),
        DMError::DM_ERROR_INVALID_MODE_ID);
    EXPECT_EQ(Dms().SetMultiScreenMode(BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID, EXTEND),
        DMError::DM_ERROR_INVALID_MODE_ID);
}

/**
 * @tc.name: AnswersErrorToACallerThatIsNotASystemApplicationForTheModeOfTwoScreens
 * @tc.desc: An application that is not a system application sets the mode of two screens. DMS
 *           answers an error
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeOnPhoneTest, AnswersErrorToACallerThatIsNotASystemApplicationForTheModeOfTwoScreens,
    TestSize.Level1)
{
    ConnectSecondScreen();
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().SetMultiScreenMode(BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID, MIRROR), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: LetsTheDaemonOfTheDebuggingConnectionSetTheModeOfTwoScreens
 * @tc.desc: The daemon of the debugging connection sets the mode of two screens. DMS answers the
 *           error of a phone, not the error for a caller that may not set the mode
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeOnPhoneTest, LetsTheDaemonOfTheDebuggingConnectionSetTheModeOfTwoScreens, TestSize.Level1)
{
    ConnectSecondScreen();
    const CallerScope caller(CallerKind::HDCD);

    EXPECT_EQ(Dms().SetMultiScreenMode(BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID, MIRROR),
        DMError::DM_ERROR_INVALID_MODE_ID);
}

/**
 * @tc.name: LaysTheSecondScreenOutWhereItTouchesTheBuiltInScreen
 * @tc.desc: A client says where the second screen is, at the right end of the built-in screen. DMS
 *           answers success and passes the positions of the two screens to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeOnPhoneTest, LaysTheSecondScreenOutWhereItTouchesTheBuiltInScreen, TestSize.Level1)
{
    ConnectSecondScreen();

    EXPECT_EQ(Dms().SetMultiScreenRelativePosition(PlaceOf(BUILT_IN_SCREEN_ID, 0, 0),
        PlaceOf(SECOND_SCREEN_ID, BUILT_IN_WIDTH, 0)), DMError::DM_OK);

    const RsStub::Call* builtInCall = LastRenderServiceCall("SetScreenOffset", BUILT_IN_SCREEN_ID);
    ASSERT_NE(builtInCall, nullptr);
    EXPECT_EQ(builtInCall->arg0, 0);
    EXPECT_EQ(builtInCall->arg1, 0);
    const RsStub::Call* secondCall = LastRenderServiceCall("SetScreenOffset", SECOND_SCREEN_ID);
    ASSERT_NE(secondCall, nullptr);
    EXPECT_EQ(secondCall->arg0, BUILT_IN_WIDTH);
    EXPECT_EQ(secondCall->arg1, 0);
}

/**
 * @tc.name: LaysTheSecondScreenOutBelowTheBuiltInScreen
 * @tc.desc: A client says where the second screen is, below the built-in screen. DMS answers
 *           success and passes the place of the second screen to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeOnPhoneTest, LaysTheSecondScreenOutBelowTheBuiltInScreen, TestSize.Level1)
{
    ConnectSecondScreen();

    EXPECT_EQ(Dms().SetMultiScreenRelativePosition(PlaceOf(BUILT_IN_SCREEN_ID, 0, 0),
        PlaceOf(SECOND_SCREEN_ID, 0, BUILT_IN_HEIGHT)), DMError::DM_OK);

    const RsStub::Call* secondCall = LastRenderServiceCall("SetScreenOffset", SECOND_SCREEN_ID);
    ASSERT_NE(secondCall, nullptr);
    EXPECT_EQ(secondCall->arg0, 0);
    EXPECT_EQ(secondCall->arg1, BUILT_IN_HEIGHT);
}

/**
 * @tc.name: AnswersErrorForPlacesWhereTheScreensDoNotTouch
 * @tc.desc: A client says where the second screen is, at a place where it does not touch the
 *           built-in screen, or where it touches it at a corner only. DMS answers an error and
 *           passes no place to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeOnPhoneTest, AnswersErrorForPlacesWhereTheScreensDoNotTouch, TestSize.Level1)
{
    ConnectSecondScreen();

    EXPECT_EQ(Dms().SetMultiScreenRelativePosition(PlaceOf(BUILT_IN_SCREEN_ID, 0, 0),
        PlaceOf(SECOND_SCREEN_ID, BUILT_IN_WIDTH + 5000, 0)), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().SetMultiScreenRelativePosition(PlaceOf(BUILT_IN_SCREEN_ID, 0, 0),
        PlaceOf(SECOND_SCREEN_ID, BUILT_IN_WIDTH, BUILT_IN_HEIGHT)), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_FALSE(RsStub::Instance().HasCall("SetScreenOffset", SECOND_SCREEN_ID));
}

/**
 * @tc.name: AnswersErrorForThePlaceOfAScreenThatDoesNotExist
 * @tc.desc: A client says where a screen is that does not exist. DMS answers an error and passes
 *           no place to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeOnPhoneTest, AnswersErrorForThePlaceOfAScreenThatDoesNotExist, TestSize.Level1)
{
    ConnectSecondScreen();

    EXPECT_EQ(Dms().SetMultiScreenRelativePosition(PlaceOf(BUILT_IN_SCREEN_ID, 0, 0),
        PlaceOf(UNKNOWN_SCREEN_ID, BUILT_IN_WIDTH, 0)), DMError::DM_ERROR_NULLPTR);
    EXPECT_FALSE(RsStub::Instance().HasCall("SetScreenOffset", BUILT_IN_SCREEN_ID));
}

/**
 * @tc.name: AnswersErrorToACallerThatIsNotASystemApplicationForThePlaceOfAScreen
 * @tc.desc: An application that is not a system application says where a screen is. DMS answers
 *           an error and passes no place to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeOnPhoneTest, AnswersErrorToACallerThatIsNotASystemApplicationForThePlaceOfAScreen,
    TestSize.Level1)
{
    ConnectSecondScreen();
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().SetMultiScreenRelativePosition(PlaceOf(BUILT_IN_SCREEN_ID, 0, 0),
        PlaceOf(SECOND_SCREEN_ID, BUILT_IN_WIDTH, 0)), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_FALSE(RsStub::Instance().HasCall("SetScreenOffset", SECOND_SCREEN_ID));
}

/**
 * @tc.name: AnswersThatAPhoneDoesNotCaptureSeveralScreensAtOnce
 * @tc.desc: A client asks where several screens are captured together. A phone does not capture
 *           several screens at once, so DMS answers an error and leaves what the client passed
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeOnPhoneTest, AnswersThatAPhoneDoesNotCaptureSeveralScreensAtOnce, TestSize.Level1)
{
    ConnectSecondScreen();
    DMRect rect{ 1, 2, 3, 4 };

    EXPECT_EQ(Dms().QueryMultiScreenCapture({ BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID }, rect),
        DMError::DM_ERROR_DEVICE_NOT_SUPPORT);
    EXPECT_EQ(rect, (DMRect{ 1, 2, 3, 4 }));
}

/**
 * @tc.name: AnswersErrorForCapturingAScreenThatDoesNotExist
 * @tc.desc: A client asks where several screens are captured together and names a screen that does
 *           not exist. DMS answers an error
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeOnPhoneTest, AnswersErrorForCapturingAScreenThatDoesNotExist, TestSize.Level1)
{
    ConnectSecondScreen();
    DMRect rect;

    EXPECT_EQ(Dms().QueryMultiScreenCapture({ BUILT_IN_SCREEN_ID, UNKNOWN_SCREEN_ID }, rect),
        DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersErrorToACallerThatIsNotASystemApplicationForCapturingSeveralScreens
 * @tc.desc: An application that is not a system application asks where several screens are
 *           captured together. DMS answers an error
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeOnPhoneTest, AnswersErrorToACallerThatIsNotASystemApplicationForCapturingSeveralScreens,
    TestSize.Level1)
{
    ConnectSecondScreen();
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    DMRect rect;

    EXPECT_EQ(Dms().QueryMultiScreenCapture({ BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID }, rect),
        DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: AnswersErrorForAMirrorForRecordingOfSeveralScreensOnAPhone
 * @tc.desc: A client makes several screens show what the built-in screen shows for a recording. A
 *           phone does not record several screens at once, so DMS answers an error
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeOnPhoneTest, AnswersErrorForAMirrorForRecordingOfSeveralScreensOnAPhone, TestSize.Level1)
{
    ConnectSecondScreen();
    ScreenId groupId = SCREEN_ID_INVALID;
    std::vector<ScreenId> mirrorScreenIds{ SECOND_SCREEN_ID };

    EXPECT_EQ(Dms().MakeMirrorForRecord({ BUILT_IN_SCREEN_ID }, mirrorScreenIds, groupId),
        DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: ChangesNothingWhenTheDefaultModeIsSetOnAPhone
 * @tc.desc: A client sets the mode of two screens to the mode a PC has after a user switch. A
 *           phone does not switch between the modes, so DMS reports no combination to the client
 *           of the SceneBoard
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeOnPhoneTest, ChangesNothingWhenTheDefaultModeIsSetOnAPhone, TestSize.Level1)
{
    ConnectSecondScreen();
    EXPECT_CALL(SceneBoardClient(), SetScreenCombination(_, _, _)).Times(0);

    Dms().SetDefaultMultiScreenModeWhenSwitchUser();
    RunPendingTasks();
}

/**
 * @tc.name: ReportsNothingToTheDisplayManagerClientsWhenACreatedScreenIsFinishedOnAPhone
 * @tc.desc: A client says that a screen of the device is created. A phone has no such screen, so
 *           DMS reports nothing to the display manager clients
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeOnPhoneTest, ReportsNothingToTheDisplayManagerClientsWhenACreatedScreenIsFinishedOnAPhone,
    TestSize.Level1)
{
    ConnectSecondScreen();
    RunPendingTasks();
    EXPECT_CALL(DisplayAgent(), OnScreenChange(_, _)).Times(0);
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, _)).Times(0);

    Dms().NotifyExtendScreenCreateFinish();
    RunPendingTasks();
}

// A PC with a second screen that a user attached. On a PC, the second screen shows something of
// its own from the moment it connects. A client switches between that and a mirror of the main
// screen.
class MultiScreenModeTest : public MultiScreenModeOnPhoneTest {
protected:
    void ConfigureDms() override
    {
        MultiScreenModeOnPhoneTest::ConfigureDms();
        // The product configuration of a PC: an attached screen is not a mirror of the main screen
        // by default. DMS takes a device with this configuration for a PC.
        SceneConfigStub::Instance().SetString("externalScreenDefaultMode", "none");
    }
};

/**
 * @tc.name: AnswersTheSecondScreenAsAScreenThatShowsSomethingOfItsOwn
 * @tc.desc: On a PC, the second screen shows something of its own from the moment it connects
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeTest, AnswersTheSecondScreenAsAScreenThatShowsSomethingOfItsOwn, TestSize.Level1)
{
    ConnectSecondScreen();

    EXPECT_EQ(Dms().GetScreenCombination(SECOND_SCREEN_ID), ScreenCombination::SCREEN_EXTEND);
}

/**
 * @tc.name: ShowsTheSecondScreenAsAMirrorOfTheMainScreen
 * @tc.desc: A client makes the second screen show what the main screen shows. DMS answers success,
 *           ends what the client of the SceneBoard showed on the second screen, tells the client
 *           that the two screens are a mirror and answers the second screen as a mirror from then on
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeTest, ShowsTheSecondScreenAsAMirrorOfTheMainScreen, TestSize.Level1)
{
    ConnectSecondScreen();
    RunPendingTasks();
    EXPECT_CALL(SceneBoardClient(),
        OnScreenConnectionChanged(NamesScreen(SECOND_SCREEN_ID), ScreenEvent::DISCONNECTED)).Times(1);
    EXPECT_CALL(SceneBoardClient(),
        SetScreenCombination(BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID, ScreenCombination::SCREEN_MIRROR)).Times(1);

    ASSERT_EQ(Dms().SetMultiScreenMode(BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID, MIRROR), DMError::DM_OK);
    RunPendingTasks();

    EXPECT_EQ(Dms().GetScreenCombination(SECOND_SCREEN_ID), ScreenCombination::SCREEN_MIRROR);
}

/**
 * @tc.name: ReportsThatTheSecondScreenShowsAnotherScreenNow
 * @tc.desc: A client makes the second screen show what the main screen shows. DMS reports to the
 *           display manager clients that the second screen shows another screen now
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeTest, ReportsThatTheSecondScreenShowsAnotherScreenNow, TestSize.Level1)
{
    ConnectSecondScreen();
    RunPendingTasks();
    // DMS reports other changes of the second screen too. They are not what this test is about.
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, _)).Times(AnyNumber());
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(IsDisplayOf(SECOND_SCREEN_ID),
        DisplayChangeEvent::SOURCE_MODE_CHANGED)).Times(1);

    ASSERT_EQ(Dms().SetMultiScreenMode(BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID, MIRROR), DMError::DM_OK);
    RunPendingTasks();
}

/**
 * @tc.name: AnswersErrorForTheModeOfAScreenThatDoesNotExist
 * @tc.desc: A client sets the mode of a screen that does not exist. DMS answers an error
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeTest, AnswersErrorForTheModeOfAScreenThatDoesNotExist, TestSize.Level1)
{
    ConnectSecondScreen();
    RunPendingTasks();
    EXPECT_CALL(SceneBoardClient(), SetScreenCombination(_, _, _)).Times(0);

    EXPECT_EQ(Dms().SetMultiScreenMode(BUILT_IN_SCREEN_ID, UNKNOWN_SCREEN_ID, MIRROR),
        DMError::DM_ERROR_INVALID_MODE_ID);
}

/**
 * @tc.name: LetsTheDaemonOfTheDebuggingConnectionSetTheModeOfTwoScreensOnAPC
 * @tc.desc: The daemon of the debugging connection makes the second screen show what the main
 *           screen shows. DMS answers success
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeTest, LetsTheDaemonOfTheDebuggingConnectionSetTheModeOfTwoScreensOnAPC, TestSize.Level1)
{
    ConnectSecondScreen();
    RunPendingTasks();
    const CallerScope caller(CallerKind::HDCD);

    EXPECT_EQ(Dms().SetMultiScreenMode(BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID, MIRROR), DMError::DM_OK);
    EXPECT_EQ(Dms().GetScreenCombination(SECOND_SCREEN_ID), ScreenCombination::SCREEN_MIRROR);
}

/**
 * @tc.name: AnswersSuccessWhenTheMainScreenIsUsedOnItsOwn
 * @tc.desc: A client says that the main screen is used on its own. DMS answers success and reports
 *           the state of both displays to the client of the SceneBoard
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeTest, AnswersSuccessWhenTheMainScreenIsUsedOnItsOwn, TestSize.Level1)
{
    ConnectSecondScreen();
    RunPendingTasks();
    EXPECT_CALL(SceneBoardClient(), OnDisplayStateChanged(BUILT_IN_SCREEN_ID, _, _, _)).Times(1);
    EXPECT_CALL(SceneBoardClient(), OnDisplayStateChanged(SECOND_SCREEN_ID, _, _, _)).Times(1);

    EXPECT_EQ(Dms().SetMultiScreenMode(BUILT_IN_SCREEN_ID, BUILT_IN_SCREEN_ID, EXTEND), DMError::DM_OK);
    RunPendingTasks();
}

/**
 * @tc.name: AnswersSuccessWhenAClientNamesTwoScreensAgain
 * @tc.desc: The main screen is used on its own. A client makes the second screen show something of
 *           its own again. DMS answers success and asks the client of the SceneBoard to create the
 *           session of the main screen
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeTest, AnswersSuccessWhenAClientNamesTwoScreensAgain, TestSize.Level1)
{
    ConnectSecondScreen();
    ASSERT_EQ(Dms().SetMultiScreenMode(BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID, MIRROR), DMError::DM_OK);
    ASSERT_EQ(Dms().SetMultiScreenMode(BUILT_IN_SCREEN_ID, BUILT_IN_SCREEN_ID, EXTEND), DMError::DM_OK);
    RunPendingTasks();
    EXPECT_CALL(SceneBoardClient(), OnCreateScreenSessionOnly(BUILT_IN_SCREEN_ID, _, _, _, _)).Times(1);

    EXPECT_EQ(Dms().SetMultiScreenMode(BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID, EXTEND), DMError::DM_OK);
    RunPendingTasks();
}

/**
 * @tc.name: AnswersSuccessWhenTheSecondScreenShowsItsOwnContentAgain
 * @tc.desc: The second screen shows what the main screen shows. A client makes it show something
 *           of its own again. DMS answers success and reports the change to the display manager
 *           clients
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeTest, AnswersSuccessWhenTheSecondScreenShowsItsOwnContentAgain, TestSize.Level1)
{
    ConnectSecondScreen();
    ASSERT_EQ(Dms().SetMultiScreenMode(BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID, MIRROR), DMError::DM_OK);
    RunPendingTasks();
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(IsDisplayOf(SECOND_SCREEN_ID),
        DisplayChangeEvent::SOURCE_MODE_CHANGED)).Times(1);

    EXPECT_EQ(Dms().SetMultiScreenMode(BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID, EXTEND), DMError::DM_OK);
    RunPendingTasks();
}

/**
 * @tc.name: AnswersSuccessWithoutANewReportForAMirrorOfAScreenThatShowsTheMainScreen
 * @tc.desc: The second screen shows what the main screen shows since a client set the mode of the
 *           two screens. A client asks for a mirror of the main screen on the second screen. DMS
 *           answers success and does not report again that the second screen shows another screen
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeTest, AnswersSuccessWithoutANewReportForAMirrorOfAScreenThatShowsTheMainScreen,
    TestSize.Level1)
{
    ConnectSecondScreen();
    ASSERT_EQ(Dms().SetMultiScreenMode(BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID, MIRROR), DMError::DM_OK);
    RunPendingTasks();
    // DMS still reports the end of what the client of the SceneBoard showed on the second screen,
    // so the other reports are allowed.
    EXPECT_CALL(DisplayAgent(), OnScreenChange(_, _)).Times(AnyNumber());
    EXPECT_CALL(DisplayAgent(), OnScreenChange(IsInfoOf(SECOND_SCREEN_ID),
        ScreenChangeEvent::SCREEN_SOURCE_MODE_CHANGE)).Times(0);
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, _)).Times(AnyNumber());
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(IsDisplayOf(SECOND_SCREEN_ID),
        DisplayChangeEvent::SOURCE_MODE_CHANGED)).Times(0);

    ScreenId screenGroupId = SCREEN_ID_INVALID;
    ASSERT_EQ(Dms().MakeMirror(BUILT_IN_SCREEN_ID, { SECOND_SCREEN_ID }, screenGroupId), DMError::DM_OK);
    RunPendingTasks();

    EXPECT_EQ(Dms().GetScreenCombination(SECOND_SCREEN_ID), ScreenCombination::SCREEN_MIRROR);
}

/**
 * @tc.name: ShowsTheSecondScreenAsAMirrorAfterAUserSwitch
 * @tc.desc: A client says that a user switched. DMS makes the second screen show what the main
 *           screen shows, as a PC does after a user switch, tells the client of the SceneBoard that
 *           the two screens are a mirror and answers the second screen as a mirror from then on
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeTest, ShowsTheSecondScreenAsAMirrorAfterAUserSwitch, TestSize.Level1)
{
    ConnectSecondScreen();
    RunPendingTasks();
    EXPECT_CALL(SceneBoardClient(),
        SetScreenCombination(BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID, ScreenCombination::SCREEN_MIRROR)).Times(1);

    Dms().SetDefaultMultiScreenModeWhenSwitchUser();
    RunPendingTasks();

    EXPECT_EQ(Dms().GetScreenCombination(SECOND_SCREEN_ID), ScreenCombination::SCREEN_MIRROR);
}

/**
 * @tc.name: ReportsTheScreensThatAreInUseWhenACreatedScreenIsFinished
 * @tc.desc: A client says that a screen of the device is created. DMS reports the screens that are
 *           in use to the display manager clients, as changed and with the size of their displays
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeTest, ReportsTheScreensThatAreInUseWhenACreatedScreenIsFinished, TestSize.Level1)
{
    ConnectSecondScreen();
    RunPendingTasks();
    EXPECT_CALL(DisplayAgent(), OnScreenChange(IsInfoOf(BUILT_IN_SCREEN_ID), ScreenChangeEvent::CHANGE_MODE))
        .Times(1);
    EXPECT_CALL(DisplayAgent(), OnScreenChange(IsInfoOf(SECOND_SCREEN_ID), ScreenChangeEvent::CHANGE_MODE)).Times(1);
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, DisplayChangeEvent::DISPLAY_SIZE_CHANGED)).Times(2);

    Dms().NotifyExtendScreenCreateFinish();
    RunPendingTasks();
}

/**
 * @tc.name: ReportsNoScreenThatShowsAnotherScreenWhenACreatedScreenIsFinished
 * @tc.desc: The second screen shows what the main screen shows. A client says that a screen of the
 *           device is created. DMS reports the main screen only to the display manager clients
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeTest, ReportsNoScreenThatShowsAnotherScreenWhenACreatedScreenIsFinished, TestSize.Level1)
{
    ConnectSecondScreen();
    ASSERT_EQ(Dms().SetMultiScreenMode(BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID, MIRROR), DMError::DM_OK);
    RunPendingTasks();
    EXPECT_CALL(DisplayAgent(), OnScreenChange(IsInfoOf(BUILT_IN_SCREEN_ID), ScreenChangeEvent::CHANGE_MODE))
        .Times(1);
    EXPECT_CALL(DisplayAgent(), OnScreenChange(IsInfoOf(SECOND_SCREEN_ID), _)).Times(0);

    Dms().NotifyExtendScreenCreateFinish();
    RunPendingTasks();
}

/**
 * @tc.name: AnswersThatAPCDoesNotCaptureSeveralScreensAtOnce
 * @tc.desc: A client asks where several screens are captured together. A PC does not capture
 *           several screens at once, so DMS answers an error
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeTest, AnswersThatAPCDoesNotCaptureSeveralScreensAtOnce, TestSize.Level1)
{
    ConnectSecondScreen();
    DMRect rect;

    EXPECT_EQ(Dms().QueryMultiScreenCapture({ BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID }, rect),
        DMError::DM_ERROR_DEVICE_NOT_SUPPORT);
}

/**
 * @tc.name: ReportsNothingAboutAScreenOfAPCToACallerThatIsNotASystemApplication
 * @tc.desc: An application that is not a system application sets the mode of a PC after a user
 *           switch, or says that a screen of the device is created. DMS reports nothing to its
 *           listeners
 * @tc.type: FUNC
 */
HWTEST_F(MultiScreenModeTest, ReportsNothingAboutAScreenOfAPCToACallerThatIsNotASystemApplication, TestSize.Level1)
{
    ConnectSecondScreen();
    RunPendingTasks();
    EXPECT_CALL(SceneBoardClient(), SetScreenCombination(_, _, _)).Times(0);
    EXPECT_CALL(DisplayAgent(), OnScreenChange(_, _)).Times(0);
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    Dms().SetDefaultMultiScreenModeWhenSwitchUser();
    Dms().NotifyExtendScreenCreateFinish();
    Dms().NotifyExtendScreenDestroyFinish();
    RunPendingTasks();
}
} // namespace OHOS::Rosen
