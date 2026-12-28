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
 * What a client can make of windows on a screen: a client names windows and a screen, and the
 * screen shows these windows only, which is a window mirror. A screen that shows windows is a
 * virtual screen here. The tests check what DMS answers, what it asks the client of the
 * SceneBoard, and what it passes to RenderService (RsStub).
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <map>
#include <vector>

#include "caller_identity.h"
#include "graphic_2d/rs_stub.h"
#include "virtual_screen_fixture.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::FIRST_RS_VIRTUAL_SCREEN_ID;
using DmsHostTest::RsStub;
using DmsHostTest::VirtualScreenTestBase;

namespace {
// Windows, by the id that the window manager knows them by, and the surfaces they have.
constexpr uint64_t FIRST_WINDOW_ID = 5;
constexpr uint64_t WINDOW_WITH_INNER_WINDOWS_ID = 6;
constexpr uint64_t THIRD_WINDOW_ID = 7;
constexpr uint64_t SURFACE_OF_FIRST_WINDOW = 50;
constexpr uint64_t SURFACE_OF_SECOND_WINDOW = 60;
// The surface of a window that belongs to the second window, such as a menu of it.
constexpr uint64_t INNER_SURFACE_OF_SECOND_WINDOW = 61;
constexpr uint64_t SURFACE_OF_THIRD_WINDOW = 70;
// A screen that does not exist.
constexpr ScreenId UNKNOWN_SCREEN_ID = 7;
// The most windows that a mirror may have, see MAX_WINDOW_MIRROR_WINDOW_NUM in the product code.
constexpr size_t MOST_WINDOWS_OF_A_MIRROR = 1000;

// The surfaces that the client of the SceneBoard answers for a window. A window that is missing
// has no surface.
const std::map<uint64_t, std::vector<uint64_t>> SURFACES_OF_WINDOWS{
    { FIRST_WINDOW_ID, { SURFACE_OF_FIRST_WINDOW } },
    { WINDOW_WITH_INNER_WINDOWS_ID, { SURFACE_OF_SECOND_WINDOW, INNER_SURFACE_OF_SECOND_WINDOW } },
    { THIRD_WINDOW_ID, { SURFACE_OF_THIRD_WINDOW } },
};

// What the client of the SceneBoard answers when DMS asks for the surfaces of the windows: the
// surfaces of the first window that DMS named.
void AnswerWithSurfaces(const std::vector<uint64_t>& windowIds, std::vector<uint64_t>& surfaceNodeIds,
    const std::vector<uint32_t>&, bool)
{
    const auto it = windowIds.empty() ? SURFACES_OF_WINDOWS.end() : SURFACES_OF_WINDOWS.find(windowIds.front());
    surfaceNodeIds = it == SURFACES_OF_WINDOWS.end() ? std::vector<uint64_t>{} : it->second;
}

WindowMirrorOption MirrorOf(const std::vector<uint64_t>& windowIds)
{
    WindowMirrorOption option;
    option.windowIds_ = windowIds;
    return option;
}

// The ids of a record come in two parts of the same number: the surfaces of the main windows,
// then the windows.
constexpr size_t PARTS_OF_A_RECORD = 2;

// The last record that DMS passed to RenderService for the display of the given screen, which is
// an id of RenderService. The test fails when DMS passed none.
const RsStub::Call* LastRecordOf(ScreenId rsScreenId)
{
    const RsStub::Call* call = RsStub::Instance().LastCall("SetWindowRecordConfig", rsScreenId);
    EXPECT_NE(call, nullptr) << "DMS passed no record to the display " << rsScreenId;
    if (call != nullptr) {
        // A record names the surfaces of the main windows first and the windows after them.
        EXPECT_EQ(call->ids.size() % PARTS_OF_A_RECORD, 0u) << "the record is "
            << testing::PrintToString(call->ids);
    }
    return call;
}

// The ids of the main windows of a record, which stand after their surfaces.
std::vector<uint64_t> MainWindowIdsOf(const RsStub::Call& record)
{
    const auto firstWindow =
        record.ids.begin() + static_cast<std::ptrdiff_t>(record.ids.size() / PARTS_OF_A_RECORD);
    return std::vector<uint64_t>(firstWindow, record.ids.end());
}

// The ids of the surfaces of the main windows of a record.
std::vector<uint64_t> MainSurfaceIdsOf(const RsStub::Call& record)
{
    const auto firstWindow =
        record.ids.begin() + static_cast<std::ptrdiff_t>(record.ids.size() / PARTS_OF_A_RECORD);
    return std::vector<uint64_t>(record.ids.begin(), firstWindow);
}
} // namespace

// A phone whose caller may create virtual screens. The client of the SceneBoard knows the windows
// and answers which surfaces a window has, see SURFACES_OF_WINDOWS.
class WindowMirrorTest : public VirtualScreenTestBase {
protected:
    void SetUp() override
    {
        VirtualScreenTestBase::SetUp();
        EXPECT_CALL(SceneBoardClient(), OnGetSurfaceNodeIdsFromMissionIdsChanged(_, _, _, _))
            .WillRepeatedly(AnswerWithSurfaces);
    }
};

/**
 * @tc.name: AnswersSuccessForAMirrorOfTwoWindows
 * @tc.desc: A client makes a virtual screen show two windows. DMS answers success
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, AnswersSuccessForAMirrorOfTwoWindows, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateVirtualScreen();

    EXPECT_EQ(Dms().MakeWindowMirror(0, { virtualScreenId },
                 MirrorOf({ FIRST_WINDOW_ID, WINDOW_WITH_INNER_WINDOWS_ID })),
        DMError::DM_OK);
}

/**
 * @tc.name: AsksTheSceneBoardForTheSurfacesOfEachWindow
 * @tc.desc: A client makes a virtual screen show two windows. DMS asks the client of the
 *           SceneBoard which surfaces each of the two windows has, one window per question
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, AsksTheSceneBoardForTheSurfacesOfEachWindow, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateVirtualScreen();
    EXPECT_CALL(SceneBoardClient(), OnGetSurfaceNodeIdsFromMissionIdsChanged(ElementsAre(FIRST_WINDOW_ID), _, _, _))
        .Times(1).WillRepeatedly(AnswerWithSurfaces);
    EXPECT_CALL(SceneBoardClient(),
        OnGetSurfaceNodeIdsFromMissionIdsChanged(ElementsAre(WINDOW_WITH_INNER_WINDOWS_ID), _, _, _))
        .Times(1).WillRepeatedly(AnswerWithSurfaces);

    ASSERT_EQ(Dms().MakeWindowMirror(0, { virtualScreenId },
        MirrorOf({ FIRST_WINDOW_ID, WINDOW_WITH_INNER_WINDOWS_ID })), DMError::DM_OK);
}

/**
 * @tc.name: PassesTheSurfacesAndTheIdsOfTheWindowsToRenderService
 * @tc.desc: A client makes a virtual screen show two windows. DMS passes to RenderService a
 *           record for the display of the virtual screen with the surfaces of the two windows and
 *           their ids
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, PassesTheSurfacesAndTheIdsOfTheWindowsToRenderService, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateVirtualScreen();
    ASSERT_EQ(Dms().MakeWindowMirror(0, { virtualScreenId },
        MirrorOf({ FIRST_WINDOW_ID, WINDOW_WITH_INNER_WINDOWS_ID })), DMError::DM_OK);

    const RsStub::Call* record = LastRecordOf(FIRST_RS_VIRTUAL_SCREEN_ID);
    ASSERT_NE(record, nullptr);
    EXPECT_THAT(MainSurfaceIdsOf(*record), ElementsAre(SURFACE_OF_FIRST_WINDOW, SURFACE_OF_SECOND_WINDOW));
    EXPECT_THAT(MainWindowIdsOf(*record), ElementsAre(FIRST_WINDOW_ID, WINDOW_WITH_INNER_WINDOWS_ID));
}

/**
 * @tc.name: PassesTheSurfacesOfTheInnerWindowsToRenderServiceApart
 * @tc.desc: A client makes a virtual screen show a window that has a window of its own. DMS
 *           passes the surface of that other window to RenderService apart from the main windows,
 *           so that it stays inside the area of its main window
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, PassesTheSurfacesOfTheInnerWindowsToRenderServiceApart, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateVirtualScreen();
    ASSERT_EQ(Dms().MakeWindowMirror(0, { virtualScreenId }, MirrorOf({ WINDOW_WITH_INNER_WINDOWS_ID })),
        DMError::DM_OK);

    const RsStub::Call* record = LastRecordOf(FIRST_RS_VIRTUAL_SCREEN_ID);
    ASSERT_NE(record, nullptr);
    EXPECT_THAT(record->ids, ElementsAre(SURFACE_OF_SECOND_WINDOW, WINDOW_WITH_INNER_WINDOWS_ID));
    const RsStub::Call* innerWindows = RsStub::Instance().LastCall("SetWindowRecordConfigInnerWindows",
        FIRST_RS_VIRTUAL_SCREEN_ID);
    ASSERT_NE(innerWindows, nullptr);
    EXPECT_THAT(innerWindows->ids, ElementsAre(INNER_SURFACE_OF_SECOND_WINDOW));
}

/**
 * @tc.name: RegistersAListenerForTheWindowsWithTheSceneBoard
 * @tc.desc: A client makes a virtual screen show two windows. DMS asks the client of the
 *           SceneBoard to report changes of the surfaces of these two windows to it
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, RegistersAListenerForTheWindowsWithTheSceneBoard, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateVirtualScreen();
    EXPECT_CALL(SceneBoardClient(), OnRegisterSessionSurfaceListenerChanged(_,
        ElementsAre(static_cast<int32_t>(FIRST_WINDOW_ID), static_cast<int32_t>(WINDOW_WITH_INNER_WINDOWS_ID))))
        .Times(1);

    ASSERT_EQ(Dms().MakeWindowMirror(0, { virtualScreenId },
        MirrorOf({ FIRST_WINDOW_ID, WINDOW_WITH_INNER_WINDOWS_ID })), DMError::DM_OK);
}

/**
 * @tc.name: AnswersErrorForAMirrorWithoutAWindowOrWithoutAScreen
 * @tc.desc: A client makes a screen show no window, or names no screen. DMS answers an error and
 *           asks the client of the SceneBoard nothing
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, AnswersErrorForAMirrorWithoutAWindowOrWithoutAScreen, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateVirtualScreen();
    EXPECT_CALL(SceneBoardClient(), OnGetSurfaceNodeIdsFromMissionIdsChanged(_, _, _, _)).Times(0);

    EXPECT_EQ(Dms().MakeWindowMirror(0, { virtualScreenId }, MirrorOf({})), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().MakeWindowMirror(0, {}, MirrorOf({ FIRST_WINDOW_ID })), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersErrorForAMirrorOnAScreenThatDoesNotExist
 * @tc.desc: A client makes a screen show a window, but the screen does not exist. DMS answers an
 *           error
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, AnswersErrorForAMirrorOnAScreenThatDoesNotExist, TestSize.Level1)
{
    EXPECT_EQ(Dms().MakeWindowMirror(0, { UNKNOWN_SCREEN_ID }, MirrorOf({ FIRST_WINDOW_ID })),
        DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: AnswersErrorForAWindowTheSceneBoardKnowsNoSurfaceOf
 * @tc.desc: A client makes a virtual screen show a window, but the client of the SceneBoard knows
 *           no surface of the window. DMS answers an error and registers no listener
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, AnswersErrorForAWindowTheSceneBoardKnowsNoSurfaceOf, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateVirtualScreen();
    EXPECT_CALL(SceneBoardClient(), OnRegisterSessionSurfaceListenerChanged(_, _)).Times(0);

    EXPECT_EQ(Dms().MakeWindowMirror(0, { virtualScreenId }, MirrorOf({ 99 })), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: MirrorsTheWindowsTheSceneBoardKnowsSurfacesOf
 * @tc.desc: A client makes a virtual screen show two windows, and the client of the SceneBoard
 *           knows a surface of one of them only. DMS answers success and passes that window to
 *           RenderService
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, MirrorsTheWindowsTheSceneBoardKnowsSurfacesOf, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateVirtualScreen();

    ASSERT_EQ(Dms().MakeWindowMirror(0, { virtualScreenId }, MirrorOf({ 99, FIRST_WINDOW_ID })), DMError::DM_OK);

    const RsStub::Call* record = LastRecordOf(FIRST_RS_VIRTUAL_SCREEN_ID);
    ASSERT_NE(record, nullptr);
    EXPECT_THAT(record->ids, ElementsAre(SURFACE_OF_FIRST_WINDOW, FIRST_WINDOW_ID));
}

/**
 * @tc.name: AnswersErrorForAWindowIdLargerThanAnIdOfTheWindowManager
 * @tc.desc: A client makes a virtual screen show a window with an id that is too large for the
 *           window manager. DMS answers an error
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, AnswersErrorForAWindowIdLargerThanAnIdOfTheWindowManager, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateVirtualScreen();

    EXPECT_EQ(Dms().MakeWindowMirror(0, { virtualScreenId }, MirrorOf({ 1ULL << 40 })),
        DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersErrorForMoreWindowsThanAMirrorMayHave
 * @tc.desc: A client makes a virtual screen show more windows than a mirror may have. DMS answers
 *           an error and asks the client of the SceneBoard nothing
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, AnswersErrorForMoreWindowsThanAMirrorMayHave, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateVirtualScreen();
    EXPECT_CALL(SceneBoardClient(), OnGetSurfaceNodeIdsFromMissionIdsChanged(_, _, _, _)).Times(0);

    EXPECT_EQ(Dms().MakeWindowMirror(0, { virtualScreenId }, MirrorOf(std::vector<uint64_t>(
        MOST_WINDOWS_OF_A_MIRROR + 1, FIRST_WINDOW_ID))), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersErrorForTwoWindowsWhoseMainScreenDoesNotExist
 * @tc.desc: A client makes a virtual screen show two windows and names a main screen that does not
 *           exist. DMS answers an error. With one window, DMS does not need the main screen and
 *           answers success
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, AnswersErrorForTwoWindowsWhoseMainScreenDoesNotExist, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateVirtualScreen();

    EXPECT_EQ(Dms().MakeWindowMirror(UNKNOWN_SCREEN_ID, { virtualScreenId },
        MirrorOf({ FIRST_WINDOW_ID, THIRD_WINDOW_ID })), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().MakeWindowMirror(UNKNOWN_SCREEN_ID, { virtualScreenId }, MirrorOf({ FIRST_WINDOW_ID })),
        DMError::DM_OK);
}

/**
 * @tc.name: AnswersErrorToACallerThatIsNotASystemApplication
 * @tc.desc: An application that is not a system application makes a mirror, updates one or ends
 *           one. DMS answers an error
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, AnswersErrorToACallerThatIsNotASystemApplication, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateVirtualScreen();
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().MakeWindowMirror(0, { virtualScreenId }, MirrorOf({ FIRST_WINDOW_ID })),
        DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_EQ(Dms().UpdateWindowMirror(0, { virtualScreenId }, MirrorOf({ FIRST_WINDOW_ID })),
        DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_EQ(Dms().StopWindowMirror({ virtualScreenId }), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: LetsTheDaemonOfTheDebuggingConnectionMakeAMirror
 * @tc.desc: The daemon of the debugging connection makes a virtual screen show a window. DMS
 *           answers success
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, LetsTheDaemonOfTheDebuggingConnectionMakeAMirror, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateVirtualScreen();
    const CallerScope caller(CallerKind::HDCD);

    EXPECT_EQ(Dms().MakeWindowMirror(0, { virtualScreenId }, MirrorOf({ FIRST_WINDOW_ID })), DMError::DM_OK);
}

/**
 * @tc.name: TakesTheRecordOffTheScreenWhenAMirrorEnds
 * @tc.desc: A virtual screen shows a window. A client ends the mirror. DMS answers success and
 *           passes a record without windows to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, TakesTheRecordOffTheScreenWhenAMirrorEnds, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateVirtualScreen();
    ASSERT_EQ(Dms().MakeWindowMirror(0, { virtualScreenId }, MirrorOf({ FIRST_WINDOW_ID })), DMError::DM_OK);

    ASSERT_EQ(Dms().StopWindowMirror({ virtualScreenId }), DMError::DM_OK);

    const RsStub::Call* record = LastRecordOf(FIRST_RS_VIRTUAL_SCREEN_ID);
    ASSERT_NE(record, nullptr);
    EXPECT_THAT(record->ids, IsEmpty());
}

/**
 * @tc.name: StopsListeningForTheWindowsWhenTheLastMirrorEnds
 * @tc.desc: A virtual screen shows a window. A client ends the mirror. DMS asks the client of the
 *           SceneBoard to stop reporting changes of the surfaces of windows
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, StopsListeningForTheWindowsWhenTheLastMirrorEnds, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateVirtualScreen();
    ASSERT_EQ(Dms().MakeWindowMirror(0, { virtualScreenId }, MirrorOf({ FIRST_WINDOW_ID })), DMError::DM_OK);
    EXPECT_CALL(SceneBoardClient(), OnUnregisterSessionSurfaceListenerChanged(_)).Times(1);

    ASSERT_EQ(Dms().StopWindowMirror({ virtualScreenId }), DMError::DM_OK);
}

/**
 * @tc.name: KeepsListeningForTheWindowsOfTheMirrorsThatRemain
 * @tc.desc: Two virtual screens show windows. A client ends the mirror on the first screen. DMS
 *           asks the client of the SceneBoard to report changes of the surfaces of the windows of
 *           the second screen only
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, KeepsListeningForTheWindowsOfTheMirrorsThatRemain, TestSize.Level1)
{
    const ScreenId firstVirtualScreenId = CreateVirtualScreen();
    const ScreenId secondVirtualScreenId = CreateVirtualScreen();
    ASSERT_EQ(Dms().MakeWindowMirror(0, { firstVirtualScreenId }, MirrorOf({ FIRST_WINDOW_ID })), DMError::DM_OK);
    ASSERT_EQ(Dms().MakeWindowMirror(0, { secondVirtualScreenId }, MirrorOf({ THIRD_WINDOW_ID })), DMError::DM_OK);
    InSequence order;
    EXPECT_CALL(SceneBoardClient(), OnUnregisterSessionSurfaceListenerChanged(_)).Times(1);
    EXPECT_CALL(SceneBoardClient(), OnRegisterSessionSurfaceListenerChanged(_,
        ElementsAre(static_cast<int32_t>(THIRD_WINDOW_ID)))).Times(1);

    ASSERT_EQ(Dms().StopWindowMirror({ firstVirtualScreenId }), DMError::DM_OK);
}

/**
 * @tc.name: PassesTheNewWindowsOfAMirrorToRenderService
 * @tc.desc: A client changes the windows that a virtual screen shows. DMS answers success and
 *           passes a record with the new windows to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, PassesTheNewWindowsOfAMirrorToRenderService, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateVirtualScreen();
    ASSERT_EQ(Dms().MakeWindowMirror(0, { virtualScreenId }, MirrorOf({ FIRST_WINDOW_ID })), DMError::DM_OK);

    ASSERT_EQ(Dms().UpdateWindowMirror(0, { virtualScreenId },
        MirrorOf({ WINDOW_WITH_INNER_WINDOWS_ID, THIRD_WINDOW_ID })), DMError::DM_OK);

    const RsStub::Call* record = LastRecordOf(FIRST_RS_VIRTUAL_SCREEN_ID);
    ASSERT_NE(record, nullptr);
    EXPECT_THAT(MainSurfaceIdsOf(*record), ElementsAre(SURFACE_OF_SECOND_WINDOW, SURFACE_OF_THIRD_WINDOW));
    EXPECT_THAT(MainWindowIdsOf(*record), ElementsAre(WINDOW_WITH_INNER_WINDOWS_ID, THIRD_WINDOW_ID));
}

/**
 * @tc.name: ListensForTheNewWindowsOfAMirror
 * @tc.desc: A client changes the windows that a virtual screen shows. DMS asks the client of the
 *           SceneBoard to report changes of the surfaces of the new windows
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, ListensForTheNewWindowsOfAMirror, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateVirtualScreen();
    ASSERT_EQ(Dms().MakeWindowMirror(0, { virtualScreenId }, MirrorOf({ FIRST_WINDOW_ID })), DMError::DM_OK);
    EXPECT_CALL(SceneBoardClient(), OnRegisterSessionSurfaceListenerChanged(_,
        ElementsAre(static_cast<int32_t>(THIRD_WINDOW_ID)))).Times(1);

    ASSERT_EQ(Dms().UpdateWindowMirror(0, { virtualScreenId }, MirrorOf({ THIRD_WINDOW_ID })), DMError::DM_OK);
}

/**
 * @tc.name: AnswersErrorForTheEndOfAMirrorThatNamesNoScreen
 * @tc.desc: A client ends a mirror and names no screen. DMS answers an error
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, AnswersErrorForTheEndOfAMirrorThatNamesNoScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().StopWindowMirror({}), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersSuccessForTheEndOfAMirrorOfAScreenThatShowsNoWindows
 * @tc.desc: A client ends a mirror of a screen that shows no windows, or that does not exist. DMS
 *           answers success and asks the client of the SceneBoard nothing
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, AnswersSuccessForTheEndOfAMirrorOfAScreenThatShowsNoWindows, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateVirtualScreen();
    EXPECT_CALL(SceneBoardClient(), OnUnregisterSessionSurfaceListenerChanged(_)).Times(0);

    EXPECT_EQ(Dms().StopWindowMirror({ virtualScreenId }), DMError::DM_OK);
    EXPECT_EQ(Dms().StopWindowMirror({ UNKNOWN_SCREEN_ID }), DMError::DM_OK);
}

/**
 * @tc.name: AnswersErrorForAnUpdateWithoutAWindowOrWithoutAScreen
 * @tc.desc: A client changes what a screen shows and names no window, no screen or a screen that
 *           does not exist. DMS answers an error
 * @tc.type: FUNC
 */
HWTEST_F(WindowMirrorTest, AnswersErrorForAnUpdateWithoutAWindowOrWithoutAScreen, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateVirtualScreen();

    EXPECT_EQ(Dms().UpdateWindowMirror(0, { virtualScreenId }, MirrorOf({})), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().UpdateWindowMirror(0, {}, MirrorOf({ FIRST_WINDOW_ID })), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().UpdateWindowMirror(0, { UNKNOWN_SCREEN_ID }, MirrorOf({ FIRST_WINDOW_ID })),
        DMError::DM_ERROR_NULLPTR);
}
} // namespace OHOS::Rosen
