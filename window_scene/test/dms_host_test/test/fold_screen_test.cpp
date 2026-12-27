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
 * What a client can ask about a device that folds, and what it can do with the display of such a
 * device. The tests of a phone check what DMS answers when the device does not fold. The tests of
 * the fold device run in a process that started as the device, see fold_device_fixture.h. They
 * move the device with the sensors, check the fold status and the display mode that DMS answers,
 * what it reports to the two listeners, and when it accepts a change of the display mode.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "caller_identity.h"
#include "dms_host_test_base.h"
#include "fold_device_fixture.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DmsHostTestBase;
using DmsHostTest::FOLDED_SCREEN_ID;
using DmsHostTest::FoldDeviceTestBase;
using DmsHostTest::OPEN_SCREEN_ID;
using DmsHostTest::OpenFoldDeviceTestBase;

namespace {
// The screen that is built into the phone.
constexpr ScreenId PHONE_SCREEN_ID = 0;

// The crease of the fold device while it is open and upright: what the boot parameter
// const.display.foldscreen.crease_region names for the device, see FOLD in framework/device.cpp.
const DMRect CREASE_WHILE_OPEN{ 0, 1064, 2496, 171 };

// The crease region has the given display and the given rectangles.
MATCHER_P2(IsCreaseRegion, displayId, rects, "is the crease region of display " + std::to_string(displayId))
{
    return arg.GetDisplayId() == displayId && arg.GetCreaseRects() == rects;
}

// The rectangle has the given position and size.
MATCHER_P4(IsRect, x, y, width, height, "is the rectangle (" + std::to_string(x) + ", " + std::to_string(y) + ", " +
    std::to_string(width) + ", " + std::to_string(height) + ")")
{
    return arg.posX_ == x && arg.posY_ == y && arg.width_ == static_cast<uint32_t>(width) &&
           arg.height_ == static_cast<uint32_t>(height);
}

// A rectangle with other values than the ones that the tests pass.
DMRect OtherRect()
{
    return DMRect{ 7, 8, 9, 10 };
}

UniqueScreenRotationOptions NoRotationOption()
{
    return UniqueScreenRotationOptions();
}

// The option of the report of the fold status names the status that the device had and the one that
// it has.
MATCHER_P2(ReportsFoldStatusChange, from, to,
    "reports the change of the fold status from " + std::to_string(static_cast<int>(from)) + " to " +
        std::to_string(static_cast<int>(to)))
{
    return arg.size() >= 2 && arg[0] == std::to_string(static_cast<int>(from)) &&
           arg[1] == std::to_string(static_cast<int>(to));
}
} // namespace

// A phone: the device does not fold, so DMS has no fold status and no display mode to change.
class FoldStatusOnPhoneTest : public DmsHostTestBase {};

HWTEST_F(FoldStatusOnPhoneTest, AnswersThatTheDeviceDoesNotFold, TestSize.Level1)
{
    EXPECT_FALSE(Dms().IsFoldable());
    EXPECT_EQ(Dms().GetSuperFoldStatus(), SuperFoldStatus::UNKNOWN);
    EXPECT_EQ(Dms().GetTentModeStatus(), TentMode::UNKNOWN);
}

HWTEST_F(FoldStatusOnPhoneTest, AnswersNoCreaseRegion, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetCurrentFoldCreaseRegion(), nullptr);

    FoldCreaseRegion region(3, { OtherRect() });
    EXPECT_EQ(Dms().GetLiveCreaseRegion(region), DMError::DM_OK);
    EXPECT_THAT(region, IsCreaseRegion(0, std::vector<DMRect>{}));
}

HWTEST_F(FoldStatusOnPhoneTest, IgnoresSetFoldDisplayMode, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayModeChanged(_)).Times(0);
    EXPECT_CALL(SceneBoardClient(), OnUpdateFoldDisplayMode(_)).Times(0);
    Dms().SetFoldDisplayMode(FoldDisplayMode::FULL);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::UNKNOWN);
}

HWTEST_F(FoldStatusOnPhoneTest, IgnoresTheLocksOfTheFoldStatus, TestSize.Level1)
{
    Dms().SetFoldStatusLocked(true);
    Dms().SetFoldStatusExpandAndLocked(true);
    Dms().SetLandscapeLockStatus(true);
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::UNKNOWN);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::UNKNOWN);
}

// The method checks who calls and nothing else: the device does not fold, so there is nothing to
// lock.
HWTEST_F(FoldStatusOnPhoneTest, SetFoldStatusLockedFromJsAnswersOk, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetFoldStatusLockedFromJs(true), DMError::DM_OK);
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::UNKNOWN);
}

HWTEST_F(FoldStatusOnPhoneTest, SetFoldDisplayModeFromJsAnswersInvalidModeId, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetFoldDisplayModeFromJs(FoldDisplayMode::FULL, "test"), DMError::DM_ERROR_INVALID_MODE_ID);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::UNKNOWN);
}

HWTEST_F(FoldStatusOnPhoneTest, ForceSetFoldStatusAndLockAnswersNullptr, TestSize.Level1)
{
    EXPECT_EQ(Dms().ForceSetFoldStatusAndLock(FoldStatus::FOLDED), DMError::DM_ERROR_NULLPTR);
}

HWTEST_F(FoldStatusOnPhoneTest, RestorePhysicalFoldStatusAnswersNullptr, TestSize.Level1)
{
    EXPECT_EQ(Dms().RestorePhysicalFoldStatus(), DMError::DM_ERROR_NULLPTR);
}

HWTEST_F(FoldStatusOnPhoneTest, RequestsAnswerNotSystemAppToACallerThatIsNotASystemApplication, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    EXPECT_EQ(Dms().SetFoldDisplayModeFromJs(FoldDisplayMode::FULL, "test"), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_EQ(Dms().SetFoldStatusLockedFromJs(true), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_EQ(Dms().ForceSetFoldStatusAndLock(FoldStatus::FOLDED), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_EQ(Dms().RestorePhysicalFoldStatus(), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

// While the boot animation folds the device open, the SceneBoard tells DMS that it has ended. DMS
// tells the SceneBoard which screen the display shows from then on: the screen of the open device
// or the screen of the folded one.
HWTEST_F(FoldStatusOnPhoneTest, NotifyFoldToExpandCompletionTellsTheSceneBoardWhichScreenIsShown, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), SetDisplayNodeScreenId(PHONE_SCREEN_ID, OPEN_SCREEN_ID)).Times(1);
    Dms().NotifyFoldToExpandCompletion(true);
    EXPECT_CALL(SceneBoardClient(), SetDisplayNodeScreenId(PHONE_SCREEN_ID, FOLDED_SCREEN_ID)).Times(1);
    Dms().NotifyFoldToExpandCompletion(false);
}

HWTEST_F(FoldStatusOnPhoneTest, NotifyFoldToExpandCompletionIgnoresACallerThatIsNotASystemApplication, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    EXPECT_CALL(SceneBoardClient(), SetDisplayNodeScreenId(_, _)).Times(0);
    Dms().NotifyFoldToExpandCompletion(true);
    Dms().NotifyFoldToExpandCompletion(false);
}

HWTEST_F(FoldStatusOnPhoneTest, NotifyFoldToExpandCompletionAcceptsHdcd, TestSize.Level1)
{
    const CallerScope caller(CallerKind::HDCD);
    EXPECT_CALL(SceneBoardClient(), SetDisplayNodeScreenId(PHONE_SCREEN_ID, OPEN_SCREEN_ID)).Times(1);
    Dms().NotifyFoldToExpandCompletion(true);
}

// The area of a screen that an application may use. The second rectangle is the area of a screen
// that shows what the screen shows while the device is folded in a particular way; a phone has no
// such screen.
HWTEST_F(FoldStatusOnPhoneTest, UpdateSuperFoldAvailableAreaTellsTheClientsTheArea, TestSize.Level1)
{
    const DMRect area{ 0, 0, 10, 20 };
    EXPECT_CALL(DisplayAgent(), NotifyAvailableAreaChanged(IsRect(0, 0, 10, 20), PHONE_SCREEN_ID)).Times(1);
    Dms().UpdateSuperFoldAvailableArea(PHONE_SCREEN_ID, area, OtherRect());
    // An area that did not change is not news.
    Dms().UpdateSuperFoldAvailableArea(PHONE_SCREEN_ID, area, OtherRect());
}

HWTEST_F(FoldStatusOnPhoneTest, UpdateSuperFoldAvailableAreaIgnoresAnUnknownScreen, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyAvailableAreaChanged(_, _)).Times(0);
    Dms().UpdateSuperFoldAvailableArea(FOLDED_SCREEN_ID, DMRect{ 0, 0, 10, 20 }, OtherRect());
}

HWTEST_F(FoldStatusOnPhoneTest, UpdateSuperFoldAvailableAreaIgnoresACallerThatIsNotASystemApplication, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    EXPECT_CALL(DisplayAgent(), NotifyAvailableAreaChanged(_, _)).Times(0);
    Dms().UpdateSuperFoldAvailableArea(PHONE_SCREEN_ID, DMRect{ 0, 0, 10, 20 }, OtherRect());
}

HWTEST_F(FoldStatusOnPhoneTest, UpdateSuperFoldAvailableAreaAcceptsHdcd, TestSize.Level1)
{
    const CallerScope caller(CallerKind::HDCD);
    EXPECT_CALL(DisplayAgent(), NotifyAvailableAreaChanged(IsRect(0, 0, 10, 20), PHONE_SCREEN_ID)).Times(1);
    Dms().UpdateSuperFoldAvailableArea(PHONE_SCREEN_ID, DMRect{ 0, 0, 10, 20 }, OtherRect());
}

// The area of a screen that is shown while a device is expanded in a particular way.
HWTEST_F(FoldStatusOnPhoneTest, UpdateSuperFoldExpandAvailableAreaSetsTheAreaThatGetExpandAvailableAreaAnswers,
    TestSize.Level1)
{
    Dms().UpdateSuperFoldExpandAvailableArea(PHONE_SCREEN_ID, DMRect{ 10, 20, 30, 40 });
    DMRect area;
    ASSERT_EQ(Dms().GetExpandAvailableArea(PHONE_SCREEN_ID, area), DMError::DM_OK);
    EXPECT_THAT(area, IsRect(10, 20, 30, 40));

    Dms().UpdateSuperFoldExpandAvailableArea(PHONE_SCREEN_ID, DMRect{ 1, 2, 3, 4 });
    ASSERT_EQ(Dms().GetExpandAvailableArea(PHONE_SCREEN_ID, area), DMError::DM_OK);
    EXPECT_THAT(area, IsRect(1, 2, 3, 4));
}

HWTEST_F(FoldStatusOnPhoneTest, UpdateSuperFoldExpandAvailableAreaIgnoresACallerThatIsNotASystemApplication,
    TestSize.Level1)
{
    Dms().UpdateSuperFoldExpandAvailableArea(PHONE_SCREEN_ID, DMRect{ 10, 20, 30, 40 });
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    Dms().UpdateSuperFoldExpandAvailableArea(PHONE_SCREEN_ID, DMRect{ 1, 2, 3, 4 });
    DMRect area;
    ASSERT_EQ(Dms().GetExpandAvailableArea(PHONE_SCREEN_ID, area), DMError::DM_OK);
    EXPECT_THAT(area, IsRect(10, 20, 30, 40));
}

// A unique screen is a screen that shows an area of its own while other screens mirror it. The
// screen of a phone shows no other screen, so there is nothing to make unique.
HWTEST_F(FoldStatusOnPhoneTest, MakeUniqueScreenAnswersNullptrForAScreenThatIsNotAMirror, TestSize.Level1)
{
    std::vector<DisplayId> displayIds;
    EXPECT_EQ(Dms().MakeUniqueScreen({ PHONE_SCREEN_ID }, displayIds, NoRotationOption()),
        DMError::DM_ERROR_NULLPTR);
    EXPECT_TRUE(displayIds.empty());
}

HWTEST_F(FoldStatusOnPhoneTest, MakeUniqueScreenAnswersInvalidParamWhenNoScreenIsNamed, TestSize.Level1)
{
    std::vector<DisplayId> displayIds;
    EXPECT_EQ(Dms().MakeUniqueScreen({}, displayIds, NoRotationOption()), DMError::DM_ERROR_INVALID_PARAM);
}

HWTEST_F(FoldStatusOnPhoneTest, MakeUniqueScreenAnswersNotSystemAppToACallerThatIsNotASystemApplication,
    TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    std::vector<DisplayId> displayIds;
    EXPECT_EQ(Dms().MakeUniqueScreen({ PHONE_SCREEN_ID }, displayIds, NoRotationOption()),
        DMError::DM_ERROR_NOT_SYSTEM_APP);
}

// The fold device right after the boot: nobody has moved it, so DMS does not know whether it is
// open or folded.
class FoldStatusOnFoldDeviceTest : public FoldDeviceTestBase {};

HWTEST_F(FoldStatusOnFoldDeviceTest, AnswersThatTheDeviceFolds, TestSize.Level1)
{
    EXPECT_TRUE(Dms().IsFoldable());
    EXPECT_EQ(Dms().GetSuperFoldStatus(), SuperFoldStatus::UNKNOWN);
    EXPECT_EQ(Dms().GetTentModeStatus(), TentMode::UNKNOWN);
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::UNKNOWN);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::UNKNOWN);
}

// The SceneBoard gets the status that the device had and the one that it has, the display and the
// angle. The display manager clients get the status and the angle.
HWTEST_F(FoldStatusOnFoldDeviceTest, ReportsTheFoldStatusWhenTheDeviceMoves, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(),
        OnFoldStatusChangedReportUE(ReportsFoldStatusChange(FoldStatus::UNKNOWN, FoldStatus::EXPAND))).Times(1);
    EXPECT_CALL(DisplayAgent(), NotifyFoldStatusChanged(FoldStatus::EXPAND)).Times(1);
    EXPECT_CALL(DisplayAgent(), NotifyFoldAngleChanged(ElementsAre(FloatEq(180)))).Times(1);
    HoldOpen();
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::EXPAND);

    EXPECT_CALL(SceneBoardClient(),
        OnFoldStatusChangedReportUE(ReportsFoldStatusChange(FoldStatus::EXPAND, FoldStatus::FOLDED))).Times(1);
    EXPECT_CALL(DisplayAgent(), NotifyFoldStatusChanged(FoldStatus::FOLDED)).Times(1);
    EXPECT_CALL(DisplayAgent(), NotifyFoldAngleChanged(ElementsAre(FloatEq(10)))).Times(1);
    Fold();
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::FOLDED);

    EXPECT_CALL(SceneBoardClient(),
        OnFoldStatusChangedReportUE(ReportsFoldStatusChange(FoldStatus::FOLDED, FoldStatus::HALF_FOLD))).Times(1);
    EXPECT_CALL(DisplayAgent(), NotifyFoldStatusChanged(FoldStatus::HALF_FOLD)).Times(1);
    EXPECT_CALL(DisplayAgent(), NotifyFoldAngleChanged(ElementsAre(FloatEq(90)))).Times(1);
    HalfFold();
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::HALF_FOLD);
}

// A position that is not new: the angle changes, the fold status does not.
HWTEST_F(FoldStatusOnFoldDeviceTest, ReportsTheAngleWhenTheDeviceMovesWithinAFoldStatus, TestSize.Level1)
{
    HoldOpen();
    EXPECT_CALL(SceneBoardClient(), OnFoldStatusChangedReportUE(_)).Times(0);
    EXPECT_CALL(DisplayAgent(), NotifyFoldStatusChanged(_)).Times(0);
    EXPECT_CALL(DisplayAgent(), NotifyFoldAngleChanged(ElementsAre(FloatEq(170)))).Times(1);
    ReportAngle(170);
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::EXPAND);
}

// The crease region that DMS answers for the device is the one that the product code has built in
// for a device that folds with one display. The crease region that the boot parameter of the device
// names is the one of the live crease region, see
// FoldDisplayModeOnFoldDeviceTest.AnswersTheLiveCreaseRegionWhileTheDeviceIsOpen.
HWTEST_F(FoldStatusOnFoldDeviceTest, AnswersTheCreaseRegionOfTheDevice, TestSize.Level1)
{
    const sptr<FoldCreaseRegion> region = Dms().GetCurrentFoldCreaseRegion();
    ASSERT_NE(region, nullptr);
    EXPECT_THAT(*region, IsCreaseRegion(0, std::vector<DMRect>{ DMRect{ 0, 1194, 1828, 196 } }));
}

HWTEST_F(FoldStatusOnFoldDeviceTest, MakeUniqueScreenAnswersNullptrForAScreenThatIsNotAMirror, TestSize.Level1)
{
    std::vector<DisplayId> displayIds;
    EXPECT_EQ(Dms().MakeUniqueScreen({ OPEN_SCREEN_ID, FOLDED_SCREEN_ID }, displayIds, NoRotationOption()),
        DMError::DM_ERROR_NULLPTR);
    EXPECT_TRUE(displayIds.empty());
}

// The display mode of the fold device, and what the client can do with it.
class FoldDisplayModeOnFoldDeviceTest : public OpenFoldDeviceTestBase {};

// To show the display of the folded device instead of the display of the open one, the SceneBoard
// has to change the properties of the screen: DMS asks it to, and it tells the display manager
// clients the mode.
HWTEST_F(FoldDisplayModeOnFoldDeviceTest, SetFoldDisplayModeChangesTheDisplayMode, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(),
        OnFoldPropertyChange(OPEN_SCREEN_ID, _, ScreenPropertyChangeReason::FOLD_SCREEN_FOLDING, _, _)).Times(1);
    EXPECT_CALL(SceneBoardClient(), OnUpdateFoldDisplayMode(FoldDisplayMode::MAIN)).Times(AtLeast(1));
    EXPECT_CALL(DisplayAgent(), NotifyDisplayModeChanged(FoldDisplayMode::MAIN)).Times(AtLeast(1));
    Dms().SetFoldDisplayMode(FoldDisplayMode::MAIN);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::MAIN);

    FinishDisplayModeChange();
    EXPECT_CALL(SceneBoardClient(),
        OnFoldPropertyChange(OPEN_SCREEN_ID, _, ScreenPropertyChangeReason::FOLD_SCREEN_EXPAND, _, _)).Times(1);
    Dms().SetFoldDisplayMode(FoldDisplayMode::FULL);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::FULL);
}

HWTEST_F(FoldDisplayModeOnFoldDeviceTest, SetFoldDisplayModeIsRefusedWhileTheScreenSwitches, TestSize.Level1)
{
    Dms().SetFoldDisplayMode(FoldDisplayMode::MAIN);
    EXPECT_CALL(SceneBoardClient(), OnFoldPropertyChange(_, _, _, _, _)).Times(0);
    Dms().SetFoldDisplayMode(FoldDisplayMode::FULL);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::MAIN);
}

HWTEST_F(FoldDisplayModeOnFoldDeviceTest, TheDisplayModeAskedForDuringASwitchIsSetWhenTheSwitchEnds, TestSize.Level1)
{
    Dms().SetFoldDisplayMode(FoldDisplayMode::MAIN);
    Dms().SetFoldDisplayMode(FoldDisplayMode::FULL);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::MAIN);

    EXPECT_CALL(SceneBoardClient(),
        OnFoldPropertyChange(OPEN_SCREEN_ID, _, ScreenPropertyChangeReason::FOLD_SCREEN_EXPAND, _, _)).Times(1);
    FinishDisplayModeChange();
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::FULL);
}

HWTEST_F(FoldDisplayModeOnFoldDeviceTest, SetFoldDisplayModeToTheRunningModeDoesNotSwitchTheScreen, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnFoldPropertyChange(_, _, _, _, _)).Times(0);
    Dms().SetFoldDisplayMode(FoldDisplayMode::FULL);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::FULL);

    // No switch runs, so DMS makes the next change at once.
    EXPECT_CALL(SceneBoardClient(),
        OnFoldPropertyChange(OPEN_SCREEN_ID, _, ScreenPropertyChangeReason::FOLD_SCREEN_FOLDING, _, _)).Times(1);
    Dms().SetFoldDisplayMode(FoldDisplayMode::MAIN);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::MAIN);
}

// The device has one display, which has two sizes: the size of the open device and the size of the
// folded one. DMS does not check whether a display mode fits the device: it answers every mode that
// a client sets and tells its listeners, although only MAIN and FULL make the SceneBoard change
// the properties of the screen.
HWTEST_F(FoldDisplayModeOnFoldDeviceTest, SetFoldDisplayModeAnswersAModeThatTheDeviceHasNoDisplayFor, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnFoldPropertyChange(_, _, _, _, _)).Times(0);
    for (FoldDisplayMode mode : { FoldDisplayMode::SUB, FoldDisplayMode::COORDINATION, FoldDisplayMode::GLOBAL_FULL }) {
        EXPECT_CALL(SceneBoardClient(), OnUpdateFoldDisplayMode(mode)).Times(AtLeast(1));
        EXPECT_CALL(DisplayAgent(), NotifyDisplayModeChanged(mode)).Times(AtLeast(1));
        Dms().SetFoldDisplayMode(mode);
        EXPECT_EQ(Dms().GetFoldDisplayMode(), mode);
    }
}

HWTEST_F(FoldDisplayModeOnFoldDeviceTest, SetFoldDisplayModeFromJsChangesTheDisplayMode, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(),
        OnFoldPropertyChange(OPEN_SCREEN_ID, _, ScreenPropertyChangeReason::FOLD_SCREEN_FOLDING, _, _)).Times(1);
    EXPECT_CALL(DisplayAgent(), NotifyDisplayModeChanged(FoldDisplayMode::MAIN)).Times(AtLeast(1));
    EXPECT_EQ(Dms().SetFoldDisplayModeFromJs(FoldDisplayMode::MAIN, "test"), DMError::DM_OK);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::MAIN);
}

// The reason tells DMS why the display mode changes. With the reason "backSelfie", the display
// shows what the camera on the back of the device sees, so that the user can take a photo of
// themself with it: DMS tells the SceneBoard.
HWTEST_F(FoldDisplayModeOnFoldDeviceTest, SetFoldDisplayModeFromJsWithTheReasonBackSelfieTellsTheSceneBoard,
    TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnCameraBackSelfieChanged(OPEN_SCREEN_ID, true)).Times(AtLeast(1));
    EXPECT_EQ(Dms().SetFoldDisplayModeFromJs(FoldDisplayMode::FULL, "backSelfie"), DMError::DM_OK);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::FULL);
}

HWTEST_F(FoldDisplayModeOnFoldDeviceTest, SetFoldDisplayModeFromJsAcceptsAnUnknownMode, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetFoldDisplayModeFromJs(FoldDisplayMode::UNKNOWN, "test"), DMError::DM_OK);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::UNKNOWN);
}

HWTEST_F(FoldDisplayModeOnFoldDeviceTest, SetFoldDisplayModeFromJsAcceptsHdcd, TestSize.Level1)
{
    const CallerScope caller(CallerKind::HDCD);
    EXPECT_EQ(Dms().SetFoldDisplayModeFromJs(FoldDisplayMode::MAIN, "test"), DMError::DM_OK);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::MAIN);
}

HWTEST_F(FoldDisplayModeOnFoldDeviceTest, RequestsAnswerNotSystemAppToACallerThatIsNotASystemApplication,
    TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    EXPECT_EQ(Dms().SetFoldDisplayModeFromJs(FoldDisplayMode::MAIN, "test"), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_EQ(Dms().SetFoldStatusLockedFromJs(true), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_EQ(Dms().ForceSetFoldStatusAndLock(FoldStatus::FOLDED), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_EQ(Dms().RestorePhysicalFoldStatus(), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

// The crease of the device is where the display bends: it is in the way while the device is open,
// and it is not shown while the device is folded.
HWTEST_F(FoldDisplayModeOnFoldDeviceTest, AnswersTheLiveCreaseRegionWhileTheDeviceIsOpen, TestSize.Level1)
{
    FoldCreaseRegion region(9, { OtherRect() });
    ASSERT_EQ(Dms().GetLiveCreaseRegion(region), DMError::DM_OK);
    EXPECT_THAT(region, IsCreaseRegion(OPEN_SCREEN_ID, std::vector<DMRect>{ CREASE_WHILE_OPEN }));

    Dms().SetFoldDisplayMode(FoldDisplayMode::MAIN);
    ASSERT_EQ(Dms().GetLiveCreaseRegion(region), DMError::DM_OK);
    EXPECT_THAT(region, IsCreaseRegion(OPEN_SCREEN_ID, std::vector<DMRect>{}));
}

// The display mode follows the fold status while the device moves.
HWTEST_F(FoldDisplayModeOnFoldDeviceTest, TheDisplayModeFollowsTheFoldStatus, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyDisplayModeChanged(FoldDisplayMode::MAIN)).Times(AtLeast(1));
    Fold();
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::FOLDED);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::MAIN);

    FinishDisplayModeChange();
    EXPECT_CALL(DisplayAgent(), NotifyDisplayModeChanged(FoldDisplayMode::FULL)).Times(AtLeast(1));
    HoldOpen();
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::FULL);
}

// While the screen switches, the device reports the end of the switch in two ways: RenderService
// reports it, and the SceneBoard reports the completion of the unfold with
// NotifyFoldToExpandCompletion(). DMS accepts the next change when it got both.
HWTEST_F(FoldDisplayModeOnFoldDeviceTest, NotifyFoldToExpandCompletionEndsTheSwitchOfTheScreen, TestSize.Level1)
{
    Dms().SetFoldDisplayMode(FoldDisplayMode::MAIN);
    RunPendingTasks();
    ReportScreenSwitching(false);

    EXPECT_CALL(SceneBoardClient(), OnFoldPropertyChange(_, _, _, _, _)).Times(0);
    Dms().SetFoldDisplayMode(FoldDisplayMode::FULL);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::MAIN);

    EXPECT_CALL(SceneBoardClient(), OnFoldPropertyChange(_, _, _, _, _)).Times(1);
    Dms().NotifyFoldToExpandCompletion(true);
    RunPendingTasks();
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::FULL);
}

// The lock of the fold status: the display mode does not follow the fold status while the lock is
// on.
class FoldStatusLockOnFoldDeviceTest : public OpenFoldDeviceTestBase {};

HWTEST_F(FoldStatusLockOnFoldDeviceTest, SetFoldStatusLockedKeepsTheDisplayModeWhenTheDeviceFolds, TestSize.Level1)
{
    Dms().SetFoldStatusLocked(true);
    EXPECT_CALL(SceneBoardClient(), OnFoldPropertyChange(_, _, _, _, _)).Times(0);
    EXPECT_CALL(DisplayAgent(), NotifyFoldStatusChanged(FoldStatus::FOLDED)).Times(1);
    Fold();
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::FOLDED);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::FULL);
}

HWTEST_F(FoldStatusLockOnFoldDeviceTest, SetFoldStatusLockedFromJsLocksTheFoldStatus, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetFoldStatusLockedFromJs(true), DMError::DM_OK);
    EXPECT_CALL(SceneBoardClient(), OnFoldPropertyChange(_, _, _, _, _)).Times(0);
    Fold();
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::FOLDED);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::FULL);
}

// After the unlock, the display mode follows the next change of the fold status.
HWTEST_F(FoldStatusLockOnFoldDeviceTest, TheDisplayModeFollowsTheFoldStatusAgainAfterTheUnlock, TestSize.Level1)
{
    Dms().SetFoldStatusLocked(true);
    Fold();
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::FULL);

    Dms().SetFoldStatusLocked(false);
    EXPECT_CALL(SceneBoardClient(), OnFoldPropertyChange(_, _, _, _, _)).Times(1);
    HoldOpen();
    Fold();
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::MAIN);
}

// SetFoldStatusLocked() answers nothing, so the test checks whether the lock closed: while it is
// closed, the display mode does not follow the fold status.
HWTEST_F(FoldStatusLockOnFoldDeviceTest, SetFoldStatusLockedIgnoresACallerThatIsNotASystemApplication, TestSize.Level1)
{
    {
        const CallerScope caller(CallerKind::NON_SYSTEM_APP);
        Dms().SetFoldStatusLocked(true);
    }
    EXPECT_CALL(SceneBoardClient(),
        OnFoldPropertyChange(OPEN_SCREEN_ID, _, ScreenPropertyChangeReason::FOLD_SCREEN_FOLDING, _, _)).Times(1);
    Fold();
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::FOLDED);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::MAIN);
}

HWTEST_F(FoldStatusLockOnFoldDeviceTest, SetFoldStatusLockedAcceptsHdcd, TestSize.Level1)
{
    {
        const CallerScope caller(CallerKind::HDCD);
        Dms().SetFoldStatusLocked(true);
    }
    EXPECT_CALL(SceneBoardClient(), OnFoldPropertyChange(_, _, _, _, _)).Times(0);
    Fold();
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::FOLDED);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::FULL);
}

// The display mode does not catch up with the position that the device has when the lock opens: it
// follows the next change of the fold status.
HWTEST_F(FoldStatusLockOnFoldDeviceTest, TheDisplayModeWaitsForTheNextChangeOfTheFoldStatusAfterTheUnlock,
    TestSize.Level1)
{
    Dms().SetFoldStatusLocked(true);
    Fold();
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::FULL);

    Dms().SetFoldStatusLocked(false);
    EXPECT_CALL(SceneBoardClient(), OnFoldPropertyChange(_, _, _, _, _)).Times(0);
    EXPECT_CALL(DisplayAgent(), NotifyFoldAngleChanged(ElementsAre(FloatEq(5)))).Times(1);
    ReportAngle(5);
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::FOLDED);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::FULL);
}

// A forced fold status stays until the client restores the status of the device.
class FoldStatusForceOnFoldDeviceTest : public OpenFoldDeviceTestBase {};

HWTEST_F(FoldStatusForceOnFoldDeviceTest, ForceSetFoldStatusAndLockAnswersOkAndSetsTheFoldStatus, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyFoldStatusChanged(FoldStatus::FOLDED)).Times(1);
    EXPECT_CALL(DisplayAgent(), NotifyDisplayModeChanged(FoldDisplayMode::MAIN)).Times(AtLeast(1));
    EXPECT_EQ(Dms().ForceSetFoldStatusAndLock(FoldStatus::FOLDED), DMError::DM_OK);
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::FOLDED);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::MAIN);
}

HWTEST_F(FoldStatusForceOnFoldDeviceTest, TheForcedFoldStatusStaysWhileTheDeviceMoves, TestSize.Level1)
{
    Dms().ForceSetFoldStatusAndLock(FoldStatus::FOLDED);
    EXPECT_CALL(DisplayAgent(), NotifyFoldStatusChanged(_)).Times(0);
    EXPECT_CALL(SceneBoardClient(), OnFoldPropertyChange(_, _, _, _, _)).Times(0);
    HoldOpen();
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::FOLDED);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::MAIN);
}

HWTEST_F(FoldStatusForceOnFoldDeviceTest, RestorePhysicalFoldStatusAnswersTheFoldStatusOfTheDevice, TestSize.Level1)
{
    Dms().ForceSetFoldStatusAndLock(FoldStatus::FOLDED);
    FinishDisplayModeChange();

    EXPECT_CALL(DisplayAgent(), NotifyFoldStatusChanged(FoldStatus::EXPAND)).Times(1);
    EXPECT_EQ(Dms().RestorePhysicalFoldStatus(), DMError::DM_OK);
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::EXPAND);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::FULL);
}

HWTEST_F(FoldStatusForceOnFoldDeviceTest, RestorePhysicalFoldStatusAnswersOkWhenNoStatusIsForced, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyFoldStatusChanged(_)).Times(0);
    EXPECT_EQ(Dms().RestorePhysicalFoldStatus(), DMError::DM_OK);
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::EXPAND);
}

HWTEST_F(FoldStatusForceOnFoldDeviceTest, TheForcedFoldStatusIsForgottenWhenTheDeviceIsRestored, TestSize.Level1)
{
    Dms().ForceSetFoldStatusAndLock(FoldStatus::FOLDED);
    FinishDisplayModeChange();
    EXPECT_EQ(Dms().RestorePhysicalFoldStatus(), DMError::DM_OK);

    // The device moves: the fold status follows again.
    EXPECT_CALL(DisplayAgent(), NotifyFoldStatusChanged(FoldStatus::FOLDED)).Times(1);
    Fold();
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::FOLDED);
}

HWTEST_F(FoldStatusForceOnFoldDeviceTest, ForceSetFoldStatusAndLockIsRefusedWhileTheScreenSwitches, TestSize.Level1)
{
    Dms().SetFoldDisplayMode(FoldDisplayMode::MAIN);
    EXPECT_EQ(Dms().ForceSetFoldStatusAndLock(FoldStatus::EXPAND), DMError::DM_ERROR_DISPLAY_MODE_SWITCH_PENDING);
    EXPECT_EQ(Dms().RestorePhysicalFoldStatus(), DMError::DM_ERROR_DISPLAY_MODE_SWITCH_PENDING);
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::EXPAND);
}

HWTEST_F(FoldStatusForceOnFoldDeviceTest, ForceSetFoldStatusAndLockRefusesAStatusThatIsNoFoldStatus, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyFoldStatusChanged(_)).Times(0);
    EXPECT_EQ(Dms().ForceSetFoldStatusAndLock(FoldStatus::UNKNOWN), DMError::DM_ERROR_DEVICE_NOT_SUPPORT);
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::EXPAND);
}

HWTEST_F(FoldStatusForceOnFoldDeviceTest, ForceSetFoldStatusAndLockAcceptsHalfFolded, TestSize.Level1)
{
    EXPECT_EQ(Dms().ForceSetFoldStatusAndLock(FoldStatus::HALF_FOLD), DMError::DM_OK);
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::HALF_FOLD);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::FULL);
}
} // namespace OHOS::Rosen
