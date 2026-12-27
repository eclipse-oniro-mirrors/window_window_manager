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
 * What a client can make of the screens of a device: a screen can show what another screen shows,
 * which is a mirror, or the screens can be laid out side by side and form one display area, which
 * is an expand. The tests check what DMS answers, what it reports to the two listeners, and what
 * it passes to RenderService (RsStub).
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "caller_identity.h"
#include "dms_host_test_base.h"
#include "graphic_2d/rs_stub.h"
#include "init/parameters.h"
#include "replaced/replaced_stubs.h"
#include "virtual_screen_fixture.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::BUILT_IN_SCREEN_ID;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DmsHostTestBase;
using DmsHostTest::FIRST_GROUP_ID;
using DmsHostTest::MirroredVirtualScreenTestBase;
using DmsHostTest::RsStub;
using DmsHostTest::SceneConfigStub;
using DmsHostTest::SetHostTestParameter;

namespace {
// A phone that also has a virtual screen which shows the built-in screen, see
// MirroredVirtualScreenTestBase.
using MirrorOfVirtualScreenTest = MirroredVirtualScreenTestBase;

// The second screen of a device that has two: a screen that a user attached.
constexpr ScreenId SECOND_SCREEN_ID = 1;
// A screen that does not exist.
constexpr ScreenId UNKNOWN_SCREEN_ID = 7;
// The width of the built-in screen, see DmsHostTestBase::ConfigureDms(). The second screen is
// laid out to the right of the built-in screen.
constexpr int32_t BUILT_IN_WIDTH = 1316;
constexpr int32_t SECOND_SCREEN_WIDTH = 1920;
// The part of the built-in screen that a mirror shows in the tests that name one.
constexpr int32_t SHOWN_WIDTH = 1000;
constexpr int32_t SHOWN_HEIGHT = 800;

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

// What DMS passed to RenderService in the last call with the given name for the given screen. The
// test fails when DMS made no such call.
const RsStub::Call* LastRenderServiceCall(const char* name, ScreenId screenId)
{
    const RsStub::Call* call = RsStub::Instance().LastCall(name, screenId);
    EXPECT_NE(call, nullptr) << "DMS did not call RenderService." << name << " for screen " << screenId;
    return call;
}
} // namespace

// A phone with a second screen that a user attached.
class ScreenMirrorTest : public DmsHostTestBase {
protected:
    void ConfigureDms() override
    {
        DmsHostTestBase::ConfigureDms();
        DescribeScreen(SECOND_SCREEN_ID, DmsHostTest::ScreenDescription{ SECOND_SCREEN_WIDTH, 1080, { 60 }, 60 });
    }

    // Reports the second screen to DMS.
    void ConnectSecondScreen()
    {
        ConnectScreen(SECOND_SCREEN_ID);
    }
};

/**
 * @tc.name: AnswersTheIdOfTheScreenGroupOfTheMainScreenForAMirror
 * @tc.desc: A client makes the second screen show what the built-in screen shows. DMS answers
 *           success and the id of the screen group of the built-in screen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, AnswersTheIdOfTheScreenGroupOfTheMainScreenForAMirror, TestSize.Level1)
{
    ConnectSecondScreen();
    ScreenId groupId = SCREEN_ID_INVALID;

    EXPECT_EQ(Dms().MakeMirror(BUILT_IN_SCREEN_ID, { SECOND_SCREEN_ID }, groupId), DMError::DM_OK);

    EXPECT_EQ(groupId, FIRST_GROUP_ID);
}

/**
 * @tc.name: ReportsTheMirrorToTheSceneBoard
 * @tc.desc: A client makes the second screen show what the built-in screen shows. DMS reports the
 *           session of the second screen as disconnected to the client of the SceneBoard, which
 *           ends what the client showed on the screen before
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, ReportsTheMirrorToTheSceneBoard, TestSize.Level1)
{
    ConnectSecondScreen();
    EXPECT_CALL(SceneBoardClient(),
        OnScreenConnectionChanged(NamesScreen(SECOND_SCREEN_ID), ScreenEvent::DISCONNECTED)).Times(1);
    ScreenId groupId = SCREEN_ID_INVALID;

    ASSERT_EQ(Dms().MakeMirror(BUILT_IN_SCREEN_ID, { SECOND_SCREEN_ID }, groupId), DMError::DM_OK);
    RunPendingTasks();
}

/**
 * @tc.name: ReportsTheMirrorToTheDisplayManagerClients
 * @tc.desc: A client makes the second screen show what the built-in screen shows. DMS reports
 *           that the second screen shows another screen now and that it is part of a mirror
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, ReportsTheMirrorToTheDisplayManagerClients, TestSize.Level1)
{
    ConnectSecondScreen();
    EXPECT_CALL(DisplayAgent(),
        OnScreenChange(IsInfoOf(SECOND_SCREEN_ID), ScreenChangeEvent::SCREEN_SOURCE_MODE_CHANGE))
        .Times(1);
    EXPECT_CALL(DisplayAgent(), OnScreenChange(IsInfoOf(SECOND_SCREEN_ID), ScreenChangeEvent::SCREEN_SWITCH_CHANGE))
        .Times(1);
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, DisplayChangeEvent::SOURCE_MODE_CHANGED)).Times(1);
    ScreenId groupId = SCREEN_ID_INVALID;

    ASSERT_EQ(Dms().MakeMirror(BUILT_IN_SCREEN_ID, { SECOND_SCREEN_ID }, groupId), DMError::DM_OK);
    RunPendingTasks();
}

/**
 * @tc.name: PassesTheWholeBuiltInScreenToRenderServiceForAMirror
 * @tc.desc: A client makes the second screen show the whole built-in screen. DMS tells
 *           RenderService that the mirror has no smaller area to show
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, PassesTheWholeBuiltInScreenToRenderServiceForAMirror, TestSize.Level1)
{
    ConnectSecondScreen();
    ScreenId groupId = SCREEN_ID_INVALID;

    ASSERT_EQ(Dms().MakeMirror(BUILT_IN_SCREEN_ID, { SECOND_SCREEN_ID }, groupId), DMError::DM_OK);

    const RsStub::Call* call = LastRenderServiceCall("SetMirrorScreenVisibleRect", SECOND_SCREEN_ID);
    ASSERT_NE(call, nullptr);
    EXPECT_EQ(call->arg0, 0);
    EXPECT_EQ(call->arg1, 0);
}

/**
 * @tc.name: PassesTheAreaOfTheBuiltInScreenThatAMirrorShowsToRenderService
 * @tc.desc: A client makes the second screen show a part of the built-in screen. DMS passes the
 *           size of the part to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, PassesTheAreaOfTheBuiltInScreenThatAMirrorShowsToRenderService, TestSize.Level1)
{
    ConnectSecondScreen();
    ScreenId groupId = SCREEN_ID_INVALID;

    ASSERT_EQ(Dms().MakeMirror(BUILT_IN_SCREEN_ID, { SECOND_SCREEN_ID },
        DMRect{ 10, 20, SHOWN_WIDTH, SHOWN_HEIGHT }, groupId), DMError::DM_OK);

    const RsStub::Call* call = LastRenderServiceCall("SetMirrorScreenVisibleRect", SECOND_SCREEN_ID);
    ASSERT_NE(call, nullptr);
    EXPECT_EQ(call->arg0, SHOWN_WIDTH);
    EXPECT_EQ(call->arg1, SHOWN_HEIGHT);
}

/**
 * @tc.name: AnswersErrorWhenAMirrorIsNotAllowed
 * @tc.desc: The administrator of the device did not allow a screen to show what another screen
 *           shows. DMS answers an error for a mirror, whether a client names an area to show or
 *           not, and reports nothing
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, AnswersErrorWhenAMirrorIsNotAllowed, TestSize.Level1)
{
    ConnectSecondScreen();
    EXPECT_CALL(SceneBoardClient(), OnScreenConnectionChanged(_, _)).Times(0);
    SetHostTestParameter("persist.edm.disallow_mirror", "true");
    ScreenId groupId = SCREEN_ID_INVALID;

    EXPECT_EQ(Dms().MakeMirror(BUILT_IN_SCREEN_ID, { SECOND_SCREEN_ID }, groupId),
        DMError::DM_ERROR_INVALID_PERMISSION);
    EXPECT_EQ(Dms().MakeMirror(BUILT_IN_SCREEN_ID, { SECOND_SCREEN_ID }, DMRect{}, groupId),
        DMError::DM_ERROR_INVALID_PERMISSION);
}

/**
 * @tc.name: AnswersErrorWhenAMirrorHasNoMainScreenOrNoScreenThatShowsIt
 * @tc.desc: A client makes a screen show another screen, but names no screen that exists for one
 *           of the two. DMS answers an error and reports nothing
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, AnswersErrorWhenAMirrorHasNoMainScreenOrNoScreenThatShowsIt, TestSize.Level1)
{
    ConnectSecondScreen();
    EXPECT_CALL(SceneBoardClient(), OnScreenConnectionChanged(_, _)).Times(0);
    ScreenId groupId = SCREEN_ID_INVALID;

    EXPECT_EQ(Dms().MakeMirror(UNKNOWN_SCREEN_ID, { SECOND_SCREEN_ID }, groupId), DMError::DM_ERROR_NULLPTR);
    EXPECT_EQ(Dms().MakeMirror(BUILT_IN_SCREEN_ID, { UNKNOWN_SCREEN_ID }, groupId), DMError::DM_ERROR_NULLPTR);
    EXPECT_EQ(Dms().MakeMirror(BUILT_IN_SCREEN_ID, {}, groupId), DMError::DM_ERROR_NULLPTR);
    // A screen is not a mirror of itself.
    EXPECT_EQ(Dms().MakeMirror(BUILT_IN_SCREEN_ID, { BUILT_IN_SCREEN_ID }, groupId), DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: AnswersErrorToACallerThatIsNotASystemApplicationForAMirror
 * @tc.desc: An application that is not a system application makes a screen show what another
 *           screen shows. DMS answers an error and reports nothing
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, AnswersErrorToACallerThatIsNotASystemApplicationForAMirror, TestSize.Level1)
{
    ConnectSecondScreen();
    EXPECT_CALL(SceneBoardClient(), OnScreenConnectionChanged(_, _)).Times(0);
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    ScreenId groupId = SCREEN_ID_INVALID;

    EXPECT_EQ(Dms().MakeMirror(BUILT_IN_SCREEN_ID, { SECOND_SCREEN_ID }, groupId), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_EQ(Dms().MakeMirror(BUILT_IN_SCREEN_ID, { SECOND_SCREEN_ID }, DMRect{}, groupId),
        DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: LetsTheDaemonOfTheDebuggingConnectionMakeAMirror
 * @tc.desc: The daemon of the debugging connection makes a screen show what another screen shows.
 *           DMS answers success
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, LetsTheDaemonOfTheDebuggingConnectionMakeAMirror, TestSize.Level1)
{
    ConnectSecondScreen();
    const CallerScope caller(CallerKind::HDCD);
    ScreenId groupId = SCREEN_ID_INVALID;

    EXPECT_EQ(Dms().MakeMirror(BUILT_IN_SCREEN_ID, { SECOND_SCREEN_ID }, groupId), DMError::DM_OK);
}

/**
 * @tc.name: AnswersErrorForAMirrorForRecordingOnAPhone
 * @tc.desc: A client makes a screen show what the built-in screen shows for a recording, with the
 *           screens that a super fold device has. A phone has no such screens, so DMS answers an
 *           error
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, AnswersErrorForAMirrorForRecordingOnAPhone, TestSize.Level1)
{
    ConnectSecondScreen();
    EXPECT_CALL(SceneBoardClient(), OnScreenConnectionChanged(_, _)).Times(0);
    ScreenId groupId = SCREEN_ID_INVALID;
    std::vector<ScreenId> mirrorScreenIds{ SECOND_SCREEN_ID };

    EXPECT_EQ(Dms().MakeMirrorForRecord({ BUILT_IN_SCREEN_ID }, mirrorScreenIds, groupId),
        DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersErrorToACallerThatIsNotASystemApplicationForAMirrorForRecording
 * @tc.desc: An application that is not a system application makes a mirror for a recording. DMS
 *           answers an error
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, AnswersErrorToACallerThatIsNotASystemApplicationForAMirrorForRecording, TestSize.Level1)
{
    ConnectSecondScreen();
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    ScreenId groupId = SCREEN_ID_INVALID;
    std::vector<ScreenId> mirrorScreenIds{ SECOND_SCREEN_ID };

    EXPECT_EQ(Dms().MakeMirrorForRecord({ BUILT_IN_SCREEN_ID }, mirrorScreenIds, groupId),
        DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: AnswersSuccessWhenNoScreenShowsAnotherScreen
 * @tc.desc: A client ends a mirror and names no screen, or a screen that does not exist. DMS
 *           answers success and reports nothing
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, AnswersSuccessWhenNoScreenShowsAnotherScreen, TestSize.Level1)
{
    ConnectSecondScreen();
    EXPECT_CALL(DisplayAgent(), OnScreenGroupChange(_, _, _)).Times(0);

    EXPECT_EQ(Dms().StopMirror({}), DMError::DM_OK);
    EXPECT_EQ(Dms().StopMirror({ UNKNOWN_SCREEN_ID }), DMError::DM_OK);
}

/**
 * @tc.name: AnswersErrorToACallerThatIsNotASystemApplicationForTheEndOfAMirror
 * @tc.desc: An application that is not a system application ends a mirror. DMS answers an error
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, AnswersErrorToACallerThatIsNotASystemApplicationForTheEndOfAMirror, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().StopMirror({ SECOND_SCREEN_ID }), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: EndsTheMirrorOfAVirtualScreen
 * @tc.desc: The built-in screen is shown on a virtual screen. A client ends the mirror. DMS takes
 *           the virtual screen out of the screen group and reports the change to the display
 *           manager clients
 * @tc.type: FUNC
 */
HWTEST_F(MirrorOfVirtualScreenTest, EndsTheMirrorOfAVirtualScreen, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateMirroredVirtualScreen();
    EXPECT_CALL(DisplayAgent(), OnScreenGroupChange(_, _, ScreenGroupChangeEvent::REMOVE_FROM_GROUP)).Times(1);

    ASSERT_EQ(Dms().StopMirror({ virtualScreenId }), DMError::DM_OK);
    RunPendingTasks();

    const sptr<ScreenInfo> info = Dms().GetScreenInfoById(virtualScreenId);
    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->GetParentId(), SCREEN_ID_INVALID);
}

/**
 * @tc.name: EndsEveryMirrorOfAVirtualScreen
 * @tc.desc: The built-in screen is shown on a virtual screen. A client turns every mirror off.
 *           DMS takes the virtual screen out of the screen group and reports the change to the
 *           display manager clients
 * @tc.type: FUNC
 */
HWTEST_F(MirrorOfVirtualScreenTest, EndsEveryMirrorOfAVirtualScreen, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateMirroredVirtualScreen();
    EXPECT_CALL(DisplayAgent(), OnScreenGroupChange(_, _, ScreenGroupChangeEvent::REMOVE_FROM_GROUP)).Times(1);

    ASSERT_EQ(Dms().DisableMirror(true), DMError::DM_OK);
    RunPendingTasks();

    const sptr<ScreenInfo> info = Dms().GetScreenInfoById(virtualScreenId);
    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->GetParentId(), SCREEN_ID_INVALID);
}

/**
 * @tc.name: ChangesNothingWhenAMirrorIsAllowedAgain
 * @tc.desc: The built-in screen is shown on a virtual screen. A client says that a mirror is
 *           allowed again. DMS answers success and leaves the mirror as it was
 * @tc.type: FUNC
 */
HWTEST_F(MirrorOfVirtualScreenTest, ChangesNothingWhenAMirrorIsAllowedAgain, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateMirroredVirtualScreen();
    EXPECT_CALL(DisplayAgent(), OnScreenGroupChange(_, _, _)).Times(0);

    ASSERT_EQ(Dms().DisableMirror(false), DMError::DM_OK);
    RunPendingTasks();

    const sptr<ScreenInfo> info = Dms().GetScreenInfoById(virtualScreenId);
    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->GetParentId(), FIRST_GROUP_ID);
}

/**
 * @tc.name: AnswersErrorToACallerThatIsNotASystemApplicationForTurningMirrorsOff
 * @tc.desc: An application that is not a system application turns every mirror off. DMS answers
 *           an error and leaves the mirrors as they were
 * @tc.type: FUNC
 */
HWTEST_F(MirrorOfVirtualScreenTest, AnswersErrorToACallerThatIsNotASystemApplicationForTurningMirrorsOff,
    TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateMirroredVirtualScreen();
    EXPECT_CALL(DisplayAgent(), OnScreenGroupChange(_, _, _)).Times(0);
    {
        const CallerScope caller(CallerKind::NON_SYSTEM_APP);
        EXPECT_EQ(Dms().DisableMirror(true), DMError::DM_ERROR_NOT_SYSTEM_APP);
    }

    const sptr<ScreenInfo> info = Dms().GetScreenInfoById(virtualScreenId);
    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->GetParentId(), FIRST_GROUP_ID);
}

/**
 * @tc.name: LaysTheSecondScreenOutBesideTheBuiltInScreen
 * @tc.desc: A client lays the built-in screen and the second screen out side by side. DMS makes a
 *           screen group of the two screens, answers its id, tells RenderService where the second
 *           screen is and reports the group to the display manager clients
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, LaysTheSecondScreenOutBesideTheBuiltInScreen, TestSize.Level1)
{
    ConnectSecondScreen();
    EXPECT_CALL(DisplayAgent(), OnScreenGroupChange(_, _, ScreenGroupChangeEvent::ADD_TO_GROUP)).Times(2);
    ScreenId groupId = SCREEN_ID_INVALID;

    ASSERT_EQ(Dms().MakeExpand({ BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID }, { Point{ 0, 0 }, Point{ BUILT_IN_WIDTH, 0 } },
        groupId), DMError::DM_OK);
    RunPendingTasks();

    EXPECT_EQ(groupId, FIRST_GROUP_ID);
    const sptr<ScreenGroupInfo> group = Dms().GetScreenGroupInfoById(groupId);
    ASSERT_NE(group, nullptr);
    EXPECT_THAT(group->GetChildren(), UnorderedElementsAre(BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID));
    EXPECT_EQ(group->GetCombination(), ScreenCombination::SCREEN_EXPAND);
    const RsStub::Call* call = LastRenderServiceCall("SetScreenOffset", SECOND_SCREEN_ID);
    ASSERT_NE(call, nullptr);
    EXPECT_EQ(call->arg0, BUILT_IN_WIDTH);
    EXPECT_EQ(call->arg1, 0);
}

/**
 * @tc.name: AnswersTheScreensOfAGroupToTheScreensInIt
 * @tc.desc: After a client laid the screens out side by side, DMS answers the id of the screen
 *           group as the group of each of the two screens
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, AnswersTheScreensOfAGroupToTheScreensInIt, TestSize.Level1)
{
    ConnectSecondScreen();
    ScreenId groupId = SCREEN_ID_INVALID;
    ASSERT_EQ(Dms().MakeExpand({ BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID }, { Point{ 0, 0 }, Point{ BUILT_IN_WIDTH, 0 } },
        groupId), DMError::DM_OK);

    for (ScreenId screenId : { BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID }) {
        const sptr<ScreenInfo> info = Dms().GetScreenInfoById(screenId);
        ASSERT_NE(info, nullptr);
        EXPECT_EQ(info->GetParentId(), groupId);
    }
}

/**
 * @tc.name: PutsTheBuiltInScreenInTheGroupWhenAClientNamesTheSecondScreenOnly
 * @tc.desc: A client lays the second screen out and names no place for the built-in screen. DMS
 *           makes a screen group of the two screens anyway
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, PutsTheBuiltInScreenInTheGroupWhenAClientNamesTheSecondScreenOnly, TestSize.Level1)
{
    ConnectSecondScreen();
    ScreenId groupId = SCREEN_ID_INVALID;

    ASSERT_EQ(Dms().MakeExpand({ SECOND_SCREEN_ID }, { Point{ BUILT_IN_WIDTH, 0 } }, groupId), DMError::DM_OK);

    const sptr<ScreenGroupInfo> group = Dms().GetScreenGroupInfoById(groupId);
    ASSERT_NE(group, nullptr);
    EXPECT_THAT(group->GetChildren(), UnorderedElementsAre(BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID));
}

/**
 * @tc.name: AnswersErrorForALayoutWithoutAScreenOrWithoutAPlaceForAScreen
 * @tc.desc: A client lays screens out but names no screen, or a different number of screens and
 *           positions. DMS answers an error and makes no screen group
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, AnswersErrorForALayoutWithoutAScreenOrWithoutAPlaceForAScreen, TestSize.Level1)
{
    ConnectSecondScreen();
    EXPECT_CALL(DisplayAgent(), OnScreenGroupChange(_, _, _)).Times(0);
    ScreenId groupId = SCREEN_ID_INVALID;

    EXPECT_EQ(Dms().MakeExpand({}, {}, groupId), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().MakeExpand({ BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID }, { Point{ 0, 0 } }, groupId),
        DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().GetScreenGroupInfoById(FIRST_GROUP_ID).GetRefPtr(), nullptr);
}

/**
 * @tc.name: AnswersErrorForALayoutOfTheBuiltInScreenOnly
 * @tc.desc: A client lays the built-in screen out, with or without a screen that does not exist.
 *           DMS answers an error, because a screen is not laid out beside itself, and makes no
 *           screen group
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, AnswersErrorForALayoutOfTheBuiltInScreenOnly, TestSize.Level1)
{
    ConnectSecondScreen();
    EXPECT_CALL(DisplayAgent(), OnScreenGroupChange(_, _, _)).Times(0);
    ScreenId groupId = SCREEN_ID_INVALID;

    EXPECT_EQ(Dms().MakeExpand({ BUILT_IN_SCREEN_ID }, { Point{ 0, 0 } }, groupId), DMError::DM_ERROR_NULLPTR);
    EXPECT_EQ(Dms().MakeExpand({ BUILT_IN_SCREEN_ID, UNKNOWN_SCREEN_ID }, { Point{ 0, 0 }, Point{ 0, 0 } }, groupId),
        DMError::DM_ERROR_NULLPTR);
    EXPECT_EQ(Dms().GetScreenGroupInfoById(FIRST_GROUP_ID).GetRefPtr(), nullptr);
}

/**
 * @tc.name: AnswersErrorToACallerThatIsNotASystemApplicationForALayout
 * @tc.desc: An application that is not a system application lays screens out side by side. DMS
 *           answers an error and makes no screen group
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, AnswersErrorToACallerThatIsNotASystemApplicationForALayout, TestSize.Level1)
{
    ConnectSecondScreen();
    EXPECT_CALL(DisplayAgent(), OnScreenGroupChange(_, _, _)).Times(0);
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    ScreenId groupId = SCREEN_ID_INVALID;

    EXPECT_EQ(Dms().MakeExpand({ BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID }, { Point{ 0, 0 }, Point{ BUILT_IN_WIDTH, 0 } },
        groupId), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_EQ(Dms().GetScreenGroupInfoById(FIRST_GROUP_ID).GetRefPtr(), nullptr);
}

/**
 * @tc.name: LetsTheDaemonOfTheDebuggingConnectionLayScreensOut
 * @tc.desc: The daemon of the debugging connection lays the built-in screen and the second screen
 *           out side by side. DMS answers success
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, LetsTheDaemonOfTheDebuggingConnectionLayScreensOut, TestSize.Level1)
{
    ConnectSecondScreen();
    const CallerScope caller(CallerKind::HDCD);
    ScreenId groupId = SCREEN_ID_INVALID;

    EXPECT_EQ(Dms().MakeExpand({ BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID }, { Point{ 0, 0 }, Point{ BUILT_IN_WIDTH, 0 } },
        groupId), DMError::DM_OK);
}

/**
 * @tc.name: EndsTheLayoutOfTheSecondScreenBesideTheBuiltInScreen
 * @tc.desc: The built-in screen and the second screen are laid out side by side. A client ends the
 *           layout of the second screen. DMS answers success, answers the second screen without a
 *           group from then on and reports the change to the display manager clients
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, EndsTheLayoutOfTheSecondScreenBesideTheBuiltInScreen, TestSize.Level1)
{
    ConnectSecondScreen();
    ScreenId groupId = SCREEN_ID_INVALID;
    ASSERT_EQ(Dms().MakeExpand({ BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID }, { Point{ 0, 0 }, Point{ BUILT_IN_WIDTH, 0 } },
        groupId), DMError::DM_OK);
    RunPendingTasks();
    EXPECT_CALL(DisplayAgent(), OnScreenGroupChange(_, _, ScreenGroupChangeEvent::REMOVE_FROM_GROUP)).Times(1);

    ASSERT_EQ(Dms().StopExpand({ SECOND_SCREEN_ID }), DMError::DM_OK);
    RunPendingTasks();

    const sptr<ScreenInfo> info = Dms().GetScreenInfoById(SECOND_SCREEN_ID);
    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->GetParentId(), SCREEN_ID_INVALID);
    const RsStub::Call* call = LastRenderServiceCall("SetScreenOffset", SECOND_SCREEN_ID);
    ASSERT_NE(call, nullptr);
    EXPECT_EQ(call->arg0, 0);
}

/**
 * @tc.name: AnswersSuccessWhenNoScreenIsLaidOut
 * @tc.desc: A client ends the layout of no screen, or of a screen that does not exist. DMS answers
 *           success and reports nothing
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, AnswersSuccessWhenNoScreenIsLaidOut, TestSize.Level1)
{
    ConnectSecondScreen();
    EXPECT_CALL(DisplayAgent(), OnScreenGroupChange(_, _, _)).Times(0);

    EXPECT_EQ(Dms().StopExpand({}), DMError::DM_OK);
    EXPECT_EQ(Dms().StopExpand({ UNKNOWN_SCREEN_ID }), DMError::DM_OK);
}

/**
 * @tc.name: AnswersErrorToACallerThatIsNotASystemApplicationForTheEndOfALayout
 * @tc.desc: An application that is not a system application ends the layout of a screen. DMS
 *           answers an error
 * @tc.type: FUNC
 */
HWTEST_F(ScreenMirrorTest, AnswersErrorToACallerThatIsNotASystemApplicationForTheEndOfALayout, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().StopExpand({ SECOND_SCREEN_ID }), DMError::DM_ERROR_NOT_SYSTEM_APP);
}
} // namespace OHOS::Rosen
