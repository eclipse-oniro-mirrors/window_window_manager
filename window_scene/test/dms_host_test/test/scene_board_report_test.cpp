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
 * What DMS does with the states that the SceneBoard reports to it.
 *
 * The SceneBoard turns the screens, lays out the windows on them and knows when the user of the
 * device changes. It tells DMS what it did, and DMS keeps the screens as the SceneBoard says:
 *
 * - the direction of a screen while it turns: UpdateScreenDirectionInfo(), UpdateScreenRotationProperty()
 * - the area of a display that is left for the windows: UpdateAvailableArea(), and the whole property
 *   of a screen: SyncScreenPropertyChangedToServer()
 * - what the SceneBoard is doing with the displays of the device: NotifyDisplayChangeInfoChanged()
 * - the end of a step: NotifySwitchUserAnimationFinish() and NotifyScreenConnectCompletion()
 * - the end of the boot animation: NotifyBootAnimationFinished()
 *
 * Some of the requests have no result that a client can see on the device of these tests, a phone
 * with one display. Their cases check that the display stays as it was, so that a change in the
 * product code that makes one of them act on a phone is noticed. The cases say so in their
 * description.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "caller_identity.h"
#include "dms_host_test_base.h"
#include "dms_listener_mocks.h"
#include "graphic_2d/rs_stub.h"
#include "ipc/ipc_object_stub.h"
#include "stub_reset.h"
#include "wms/wms_stub.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DEFAULT_CALLER_UID;
using DmsHostTest::DmsHostTestBase;
using DmsHostTest::RsStub;
using ChangeType = ScreenPropertyChangeType;

namespace {
using AgentType = DisplayManagerAgentType;

// A screen id that does not exist on the device.
constexpr ScreenId UNKNOWN_SCREEN = 20;
constexpr ScreenId BUILT_IN_SCREEN_ID = 0;

// What DMS answers about the display. The cases compare it before and after a request, to see
// whether the request changed the display.
struct DisplayFacts {
    int32_t width = 0;
    int32_t height = 0;
    Rotation rotation = Rotation::ROTATION_0;
    DisplayOrientation orientation = DisplayOrientation::UNKNOWN;
    uint32_t availableWidth = 0;
    uint32_t availableHeight = 0;
    DisplayState state = DisplayState::UNKNOWN;

    bool operator==(const DisplayFacts& other) const
    {
        return width == other.width && height == other.height && rotation == other.rotation &&
            orientation == other.orientation && availableWidth == other.availableWidth &&
            availableHeight == other.availableHeight && state == other.state;
    }
};

void PrintTo(const DisplayFacts& facts, std::ostream* os)
{
    *os << facts.width << " x " << facts.height << ", rotation " <<
        static_cast<int>(facts.rotation) << ", orientation " << static_cast<int>(facts.orientation)
        << ", available " << facts.availableWidth << " x " << facts.availableHeight << ", state " <<
        static_cast<int>(facts.state);
}

DisplayFacts FactsOfDisplay0(IScreenSessionManager& dms)
{
    const sptr<DisplayInfo> info = dms.GetDisplayInfoById(0);
    if (info == nullptr) {
        return DisplayFacts{};
    }
    DisplayFacts facts;
    facts.width = info->GetWidth();
    facts.height = info->GetHeight();
    facts.rotation = info->GetRotation();
    facts.orientation = info->GetDisplayOrientation();
    facts.availableWidth = info->GetAvailableWidth();
    facts.availableHeight = info->GetAvailableHeight();
    facts.state = dms.GetDisplayState(0);
    return facts;
}

// The screen information is the one of the given screen.
MATCHER_P(IsInfoOf, screenId, "is the information of the screen " + std::to_string(screenId))
{
    return arg != nullptr && arg->GetScreenId() == screenId;
}

// The area is the given one.
MATCHER_P(IsArea, area, "is the area of the display")
{
    return arg == area;
}

// The bounds of a screen: x, y, width and height.
template<typename T>
RRectT<T> Bounds(T x, T y, T width, T height)
{
    return RRectT<T>({ x, y, width, height }, 0, 0);
}

// The direction of a screen that is turned by the given number of degrees.
ScreenDirectionInfo Turned(int32_t degrees)
{
    ScreenDirectionInfo direction;
    direction.notifyRotation_ = degrees;
    direction.screenRotation_ = degrees;
    direction.rotation_ = degrees;
    direction.phyRotation_ = degrees;
    return direction;
}
} // namespace

// UpdateScreenDirectionInfo(): the direction of a screen while the SceneBoard turns it.
class ScreenDirectionTest : public DmsHostTestBase {};

/**
 * @tc.name: TurnsTheDisplayWithTheScreen
 * @tc.desc: The SceneBoard tells DMS that it turns the screen by 90 degrees. DMS answers the
 *           display as turned from then on.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDirectionTest, TurnsTheDisplayWithTheScreen, TestSize.Level1)
{
    ASSERT_EQ(FactsOfDisplay0(Dms()).rotation, Rotation::ROTATION_0);

    Dms().UpdateScreenDirectionInfo(0, Turned(90), ChangeType::ROTATION_BEGIN, Bounds(0.0f, 0.0f, 2832.0f, 1316.0f));

    EXPECT_EQ(FactsOfDisplay0(Dms()).rotation, Rotation::ROTATION_90);
}

/**
 * @tc.name: TurnsTheDisplayBackWithTheScreen
 * @tc.desc: DMS follows the screen each time that the SceneBoard reports a direction: after the
 *           screen turned by 90 degrees and then back, the display is as it was.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDirectionTest, TurnsTheDisplayBackWithTheScreen, TestSize.Level1)
{
    const DisplayFacts before = FactsOfDisplay0(Dms());
    Dms().UpdateScreenDirectionInfo(0, Turned(90), ChangeType::ROTATION_BEGIN, Bounds(0.0f, 0.0f, 2832.0f, 1316.0f));
    Dms().UpdateScreenDirectionInfo(0, Turned(0), ChangeType::ROTATION_BEGIN, Bounds(0.0f, 0.0f, 1316.0f, 2832.0f));

    EXPECT_EQ(FactsOfDisplay0(Dms()), before);
}

/**
 * @tc.name: IgnoresTheDirectionAtTheEndOfTheRotation
 * @tc.desc: DMS takes the direction of the screen only while it turns. The report that marks the
 *           end of the rotation changes nothing: the display stays turned.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDirectionTest, IgnoresTheDirectionAtTheEndOfTheRotation, TestSize.Level1)
{
    Dms().UpdateScreenDirectionInfo(0, Turned(90), ChangeType::ROTATION_BEGIN, Bounds(0.0f, 0.0f, 2832.0f, 1316.0f));
    const DisplayFacts turned = FactsOfDisplay0(Dms());
    ASSERT_EQ(turned.rotation, Rotation::ROTATION_90);

    Dms().UpdateScreenDirectionInfo(0, Turned(0), ChangeType::ROTATION_END, Bounds(0.0f, 0.0f, 1316.0f, 2832.0f));

    EXPECT_EQ(FactsOfDisplay0(Dms()), turned);
}

/**
 * @tc.name: TakesNoDirectionFromAClientThatIsNotASystemApplication
 * @tc.desc: Only the SceneBoard, which is a system application, turns the screens. DMS changes
 *           nothing for another client.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDirectionTest, TakesNoDirectionFromAClientThatIsNotASystemApplication, TestSize.Level1)
{
    const DisplayFacts before = FactsOfDisplay0(Dms());
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    Dms().UpdateScreenDirectionInfo(0, Turned(90), ChangeType::ROTATION_BEGIN, Bounds(0.0f, 0.0f, 2832.0f, 1316.0f));

    EXPECT_EQ(FactsOfDisplay0(Dms()), before);
}

/**
 * @tc.name: TakesNoDirectionForAScreenThatDoesNotExist
 * @tc.desc: DMS changes nothing when the SceneBoard reports the direction of a screen that it
 *           does not know.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDirectionTest, TakesNoDirectionForAScreenThatDoesNotExist, TestSize.Level1)
{
    const DisplayFacts before = FactsOfDisplay0(Dms());
    Dms().UpdateScreenDirectionInfo(UNKNOWN_SCREEN, Turned(90), ChangeType::ROTATION_BEGIN,
        Bounds(0.0f, 0.0f, 2832.0f, 1316.0f));

    EXPECT_EQ(FactsOfDisplay0(Dms()), before);
}

// UpdateScreenRotationProperty(): the bounds and the rotation of a screen after the SceneBoard
// turned it.
class ScreenRotationPropertyTest : public DmsHostTestBase {};

/**
 * @tc.name: TakesTheBoundsOfTheScreenAfterTheRotation
 * @tc.desc: The SceneBoard tells DMS the bounds of the screen after it turned it. DMS answers the
 *           display with these bounds and reports the rotation to the listeners of the display and
 *           of the screens.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenRotationPropertyTest, TakesTheBoundsOfTheScreenAfterTheRotation, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, DisplayChangeEvent::UPDATE_ROTATION)).Times(1);
    EXPECT_CALL(DisplayAgent(), OnScreenChange(IsInfoOf(0), ScreenChangeEvent::UPDATE_ROTATION)).Times(1);

    Dms().UpdateScreenRotationProperty(0, Bounds(0.0f, 0.0f, 2832.0f, 1316.0f), 90.0f, ChangeType::UNSPECIFIED,
        false);
    RunPendingTasks();

    EXPECT_EQ(FactsOfDisplay0(Dms()).width, 2832);
    EXPECT_EQ(FactsOfDisplay0(Dms()).height, 1316);
}

/**
 * @tc.name: ReportsTheRotationWhenOnlyThePropertyChanges
 * @tc.desc: The SceneBoard can ask DMS to take the bounds and the rotation of the screen without
 *           ending the rotation. DMS answers the display with them and reports the rotation.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenRotationPropertyTest, ReportsTheRotationWhenOnlyThePropertyChanges, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, DisplayChangeEvent::UPDATE_ROTATION)).Times(1);
    EXPECT_CALL(DisplayAgent(), OnScreenChange(IsInfoOf(0), ScreenChangeEvent::UPDATE_ROTATION)).Times(1);

    Dms().UpdateScreenRotationProperty(0, Bounds(0.0f, 0.0f, 2832.0f, 1316.0f), 90.0f,
        ChangeType::ROTATION_UPDATE_PROPERTY_ONLY, false);
    RunPendingTasks();

    EXPECT_EQ(FactsOfDisplay0(Dms()).width, 2832);
    EXPECT_EQ(FactsOfDisplay0(Dms()).height, 1316);
}

/**
 * @tc.name: ReportsNothingWhenTheSceneBoardAsksForNoReport
 * @tc.desc: The SceneBoard can ask DMS to take the bounds and the rotation of the screen and to
 *           report nothing. DMS answers the display with them and reports no rotation, neither now
 *           nor later.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenRotationPropertyTest, ReportsNothingWhenTheSceneBoardAsksForNoReport, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, _)).Times(0);
    EXPECT_CALL(DisplayAgent(), OnScreenChange(_, _)).Times(0);

    Dms().UpdateScreenRotationProperty(0, Bounds(0.0f, 0.0f, 2832.0f, 1316.0f), 90.0f,
        ChangeType::ROTATION_UPDATE_PROPERTY_ONLY_NOT_NOTIFY, false);
    RunPendingTasks();

    EXPECT_EQ(FactsOfDisplay0(Dms()).width, 2832);
    EXPECT_EQ(FactsOfDisplay0(Dms()).height, 1316);
}

/**
 * @tc.name: TellsRenderServiceWhenTheRotationBegins
 * @tc.desc: RenderService keeps the frame of the screen unchanged while the screen turns, from the
 *           moment that DMS tells it. DMS does so when the SceneBoard reports the start of the
 *           rotation. The bounds that come with the report are the bounds of the screen before it
 *           turns: DMS takes them as it takes any bounds.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenRotationPropertyTest, TellsRenderServiceWhenTheRotationBegins, TestSize.Level1)
{
    Dms().UpdateScreenRotationProperty(0, Bounds(0.0f, 0.0f, 2832.0f, 1316.0f), 90.0f, ChangeType::ROTATION_BEGIN,
        false);

    EXPECT_EQ(RsStub::Instance().CountCalls("EnableCacheForRotation"), 1u);
    EXPECT_EQ(RsStub::Instance().CountCalls("DisableCacheForRotation"), 0u);
    EXPECT_EQ(FactsOfDisplay0(Dms()).width, 2832);
}

/**
 * @tc.name: TellsRenderServiceWhenTheRotationEnds
 * @tc.desc: DMS tells RenderService that the rotation ended when the SceneBoard reports the end.
 *           DMS takes no bounds then: the bounds of the screen stay as they were.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenRotationPropertyTest, TellsRenderServiceWhenTheRotationEnds, TestSize.Level1)
{
    const DisplayFacts before = FactsOfDisplay0(Dms());

    Dms().UpdateScreenRotationProperty(0, Bounds(0.0f, 0.0f, 2832.0f, 1316.0f), 90.0f, ChangeType::ROTATION_END,
        false);

    EXPECT_EQ(RsStub::Instance().CountCalls("EnableCacheForRotation"), 0u);
    EXPECT_EQ(RsStub::Instance().CountCalls("DisableCacheForRotation"), 1u);
    EXPECT_EQ(FactsOfDisplay0(Dms()), before);
}

/**
 * @tc.name: TakesNoBoundsFromAClientThatIsNotASystemApplication
 * @tc.desc: Only the SceneBoard and the shell tool lay out the screens. DMS changes nothing for
 *           another client, and tells RenderService nothing.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenRotationPropertyTest, TakesNoBoundsFromAClientThatIsNotASystemApplication, TestSize.Level1)
{
    const DisplayFacts before = FactsOfDisplay0(Dms());
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, _)).Times(0);
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    Dms().UpdateScreenRotationProperty(0, Bounds(0.0f, 0.0f, 2832.0f, 1316.0f), 90.0f,
        ChangeType::ROTATION_UPDATE_PROPERTY_ONLY, false);
    RunPendingTasks();

    EXPECT_EQ(FactsOfDisplay0(Dms()), before);
    EXPECT_EQ(RsStub::Instance().CountCalls("EnableCacheForRotation"), 0u);
}

/**
 * @tc.name: TakesNoBoundsForAScreenThatDoesNotExist
 * @tc.desc: DMS changes nothing when the SceneBoard reports the bounds of a screen that it does
 *           not know.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenRotationPropertyTest, TakesNoBoundsForAScreenThatDoesNotExist, TestSize.Level1)
{
    const DisplayFacts before = FactsOfDisplay0(Dms());
    Dms().UpdateScreenRotationProperty(UNKNOWN_SCREEN, Bounds(0.0f, 0.0f, 2832.0f, 1316.0f), 90.0f,
        ChangeType::ROTATION_UPDATE_PROPERTY_ONLY, false);

    EXPECT_EQ(FactsOfDisplay0(Dms()), before);
}

// UpdateAvailableArea(): the area of a display that is left for the windows.
class AvailableAreaTest : public DmsHostTestBase {
protected:
    // An area that differs from the area that DMS answers for the display at the start.
    const DMRect newArea{ 0, 10, 1200, 2000 };
};

/**
 * @tc.name: TakesTheAreaForTheDisplay
 * @tc.desc: After the SceneBoard tells DMS which area of the display is left for the windows, DMS
 *           answers this area for the display.
 * @tc.type: FUNC
 */
HWTEST_F(AvailableAreaTest, TakesTheAreaForTheDisplay, TestSize.Level1)
{
    Dms().UpdateAvailableArea(0, newArea);

    DMRect area;
    ASSERT_EQ(Dms().GetAvailableArea(0, area), DMError::DM_OK);
    EXPECT_EQ(area, newArea);
    EXPECT_EQ(FactsOfDisplay0(Dms()).availableWidth, newArea.width_);
    EXPECT_EQ(FactsOfDisplay0(Dms()).availableHeight, newArea.height_);
}

/**
 * @tc.name: ReportsTheAreaToTheListeners
 * @tc.desc: DMS reports the new area of a display to the clients that registered a listener for
 *           it.
 * @tc.type: FUNC
 */
HWTEST_F(AvailableAreaTest, ReportsTheAreaToTheListeners, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyAvailableAreaChanged(IsArea(newArea), 0)).Times(1);

    Dms().UpdateAvailableArea(0, newArea);
}

/**
 * @tc.name: ReportsNothingForTheAreaThatTheDisplayAlreadyHas
 * @tc.desc: DMS reports the area only when it changes. The second report of the same area changes
 *           nothing.
 * @tc.type: FUNC
 */
HWTEST_F(AvailableAreaTest, ReportsNothingForTheAreaThatTheDisplayAlreadyHas, TestSize.Level1)
{
    Dms().UpdateAvailableArea(0, newArea);
    testing::Mock::VerifyAndClearExpectations(&DisplayAgent());

    EXPECT_CALL(DisplayAgent(), NotifyAvailableAreaChanged(_, _)).Times(0);
    Dms().UpdateAvailableArea(0, newArea);
}

/**
 * @tc.name: TakesNoAreaFromAClientThatIsNotASystemApplication
 * @tc.desc: Only the SceneBoard and the shell tool lay out the windows. DMS changes nothing for
 *           another client.
 * @tc.type: FUNC
 */
HWTEST_F(AvailableAreaTest, TakesNoAreaFromAClientThatIsNotASystemApplication, TestSize.Level1)
{
    const DisplayFacts before = FactsOfDisplay0(Dms());
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    Dms().UpdateAvailableArea(0, newArea);

    EXPECT_EQ(FactsOfDisplay0(Dms()), before);
}

/**
 * @tc.name: TakesNoAreaFromTheSceneBoardOfAnotherUser
 * @tc.desc: The SceneBoard of the user that is using the device lays out the windows. DMS changes
 *           nothing for the SceneBoard of another user of the device.
 * @tc.type: FUNC
 */
HWTEST_F(AvailableAreaTest, TakesNoAreaFromTheSceneBoardOfAnotherUser, TestSize.Level1)
{
    const DisplayFacts before = FactsOfDisplay0(Dms());
    const CallerScope sceneBoardOfAnotherUser(CallerKind::SYSTEM_APP_OF_ANOTHER_USER);
    Dms().UpdateAvailableArea(0, newArea);

    EXPECT_EQ(FactsOfDisplay0(Dms()), before);
}

/**
 * @tc.name: TakesNoAreaForAScreenThatDoesNotExist
 * @tc.desc: DMS changes nothing when the SceneBoard reports the area of a screen that it does not
 *           know.
 * @tc.type: FUNC
 */
HWTEST_F(AvailableAreaTest, TakesNoAreaForAScreenThatDoesNotExist, TestSize.Level1)
{
    const DisplayFacts before = FactsOfDisplay0(Dms());
    Dms().UpdateAvailableArea(UNKNOWN_SCREEN, newArea);

    EXPECT_EQ(FactsOfDisplay0(Dms()), before);
}

// SyncScreenPropertyChangedToServer(): the property of a screen as the SceneBoard holds it.
class ScreenPropertySyncTest : public DmsHostTestBase {};

/**
 * @tc.name: TakesTheBoundsOfTheProperty
 * @tc.desc: DMS takes the bounds of the property that the SceneBoard sends, and answers the
 *           display with them.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenPropertySyncTest, TakesTheBoundsOfTheProperty, TestSize.Level1)
{
    ScreenProperty property;
    property.SetBounds(Bounds(0.0f, 0.0f, 2832.0f, 1316.0f));

    EXPECT_EQ(Dms().SyncScreenPropertyChangedToServer(0, property), DMError::DM_OK);

    EXPECT_EQ(FactsOfDisplay0(Dms()).width, 2832);
    EXPECT_EQ(FactsOfDisplay0(Dms()).height, 1316);
}

/**
 * @tc.name: AnswersNotSystemAppForAClientThatIsNotASystemApplication
 * @tc.desc: Only a system application sends the property of a screen. DMS answers
 *           DM_ERROR_NOT_SYSTEM_APP to another client and keeps the display as it is.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenPropertySyncTest, AnswersNotSystemAppForAClientThatIsNotASystemApplication, TestSize.Level1)
{
    const DisplayFacts before = FactsOfDisplay0(Dms());
    ScreenProperty property;
    property.SetBounds(Bounds(0.0f, 0.0f, 2832.0f, 1316.0f));
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().SyncScreenPropertyChangedToServer(0, property), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_EQ(FactsOfDisplay0(Dms()), before);
}

/**
 * @tc.name: AnswersAnErrorForAScreenThatDoesNotExist
 * @tc.desc: DMS answers DM_ERROR_NULLPTR when the SceneBoard sends the property of a screen that it
 *           does not know.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenPropertySyncTest, AnswersAnErrorForAScreenThatDoesNotExist, TestSize.Level1)
{
    ScreenProperty property;
    EXPECT_EQ(Dms().SyncScreenPropertyChangedToServer(UNKNOWN_SCREEN, property), DMError::DM_ERROR_NULLPTR);
}

// NotifyDisplayChangeInfoChanged(): what the SceneBoard is doing with the displays.
class DisplayChangeInfoTest : public DmsHostTestBase {};

/**
 * @tc.name: ReportsTheInformationToTheListeners
 * @tc.desc: DMS passes the information that the SceneBoard reports to the clients that registered
 *           a listener for it. The listeners get the object that the SceneBoard sent.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayChangeInfoTest, ReportsTheInformationToTheListeners, TestSize.Level1)
{
    const sptr<DisplayChangeInfo> info = new DisplayChangeInfo();
    info->action_ = static_cast<ActionType>(1);
    info->toScreenId_ = 3;
    EXPECT_CALL(DisplayAgent(), NotifyDisplayChangeInfoChanged(info)).Times(1);

    Dms().NotifyDisplayChangeInfoChanged(info);
}

// NotifySwitchUserAnimationFinish(): the end of the animation with which the user of the device
// changes.
class SwitchUserAnimationTest : public DmsHostTestBase {
protected:
    // The SceneBoard of another user registers itself and tells DMS that the user changed. From
    // then on DMS waits for the end of the animation of the change.
    void ChangeToAnotherUser()
    {
        const sptr<ScreenSessionManagerClientMock> client = &SceneBoardClient();
        const CallerScope sceneBoardOfTheOtherUser(CallerKind::SYSTEM_APP_OF_ANOTHER_USER);
        Dms().SetClient(client);
        Dms().SwitchUser();
        RunPendingTasks();
    }
};

/**
 * @tc.name: TellsTheSceneBoardThatTheAnimationEnded
 * @tc.desc: After the user of the device changed, the SceneBoard of the new user tells DMS that
 *           the animation of the change ended. DMS passes it to the SceneBoard.
 * @tc.type: FUNC
 */
HWTEST_F(SwitchUserAnimationTest, TellsTheSceneBoardThatTheAnimationEnded, TestSize.Level1)
{
    ChangeToAnotherUser();
    testing::Mock::VerifyAndClearExpectations(&SceneBoardClient());
    EXPECT_CALL(SceneBoardClient(), OnAnimationFinish()).Times(1);

    const CallerScope sceneBoardOfTheOtherUser(CallerKind::SYSTEM_APP_OF_ANOTHER_USER);
    Dms().NotifySwitchUserAnimationFinish();
}

/**
 * @tc.name: TellsTheSceneBoardAtBootWhenTheAnimationEnded
 * @tc.desc: The first connection of the SceneBoard starts the animation of the boot as a change
 *           of the user does. When the SceneBoard reports that the animation ended, DMS passes it
 *           to the SceneBoard.
 * @tc.type: FUNC
 */
HWTEST_F(SwitchUserAnimationTest, TellsTheSceneBoardAtBootWhenTheAnimationEnded, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnAnimationFinish()).Times(1);

    Dms().NotifySwitchUserAnimationFinish();
    RunPendingTasks();
}

/**
 * @tc.name: TellsTheSceneBoardWhenTheSceneBoardDidNotReportTheEnd
 * @tc.desc: The SceneBoard has 18 seconds to report that the animation of the boot ended. When it
 *           does not, DMS tells the SceneBoard that the animation ended when the time is over.
 * @tc.type: FUNC
 */
HWTEST_F(SwitchUserAnimationTest, TellsTheSceneBoardWhenTheSceneBoardDidNotReportTheEnd, TestSize.Level1)
{
    AdvanceTime(17999);
    RunPendingTasks();
    testing::Mock::VerifyAndClearExpectations(&SceneBoardClient());
    EXPECT_CALL(SceneBoardClient(), OnAnimationFinish()).Times(1);

    AdvanceTime(1);
    RunPendingTasks();
}

/**
 * @tc.name: TellsTheSceneBoardTheEndOnlyOnce
 * @tc.desc: DMS waits for the end of the animation of a change once. A second report of the end
 *           changes nothing.
 * @tc.type: FUNC
 */
HWTEST_F(SwitchUserAnimationTest, TellsTheSceneBoardTheEndOnlyOnce, TestSize.Level1)
{
    Dms().NotifySwitchUserAnimationFinish();
    testing::Mock::VerifyAndClearExpectations(&SceneBoardClient());
    EXPECT_CALL(SceneBoardClient(), OnAnimationFinish()).Times(0);

    Dms().NotifySwitchUserAnimationFinish();
    AdvanceTime(20000);
    RunPendingTasks();
}

// SetClient(): the SceneBoard of the user hands DMS the object through which DMS reports to it.
// The base hands over its client when DMS starts; these cases change the client afterwards.
class SetClientTest : public DmsHostTestBase {
protected:
    // What DMS told the window manager service about the screens of the user, as
    // "NotifyWMSConnected:<userId>:<screenId>:<coldStart>".
    std::vector<std::string> ReportsToTheWindowManager() const
    {
        return DmsHostTest::WmsStub::Instance().Calls("NotifyWMSConnected");
    }

    // Makes DMS report to its client. DMS tells the change of the rotation lock to the client only.
    void ChangeTheRotationLock()
    {
        EXPECT_EQ(Dms().SetScreenRotationLocked(false), DMError::DM_OK);
    }
};

/**
 * @tc.name: TakesTheReportsOfANewClientOfTheUser
 * @tc.desc: SetClient(): When the SceneBoard of the user hands DMS a new client, DMS reports to
 *           the new client from then on. The client that DMS had before gets nothing.
 * @tc.type: FUNC
 */
HWTEST_F(SetClientTest, TakesTheReportsOfANewClientOfTheUser, TestSize.Level1)
{
    const sptr<ScreenSessionManagerClientMock> newClient = new ScreenSessionManagerClientMock();
    EXPECT_CALL(*newClient, OnScreenRotationLockedChanged(_, _)).Times(AnyNumber());
    EXPECT_CALL(*newClient, OnScreenRotationLockedChanged(BUILT_IN_SCREEN_ID, false)).Times(1);
    EXPECT_CALL(SceneBoardClient(), OnScreenRotationLockedChanged(_, _)).Times(0);

    Dms().SetClient(newClient);
    ChangeTheRotationLock();
}

/**
 * @tc.name: TellsTheWindowManagerAgainThatTheScreenIsConnected
 * @tc.desc: SetClient(): Each time the SceneBoard of the user hands over its client, DMS tells
 *           the window manager service that the screen of the user is connected, as it does when
 *           DMS starts: the window manager service takes this as a cold start.
 * @tc.type: FUNC
 */
HWTEST_F(SetClientTest, TellsTheWindowManagerAgainThatTheScreenIsConnected, TestSize.Level1)
{
    // The report that DMS made when the base handed over its client.
    ASSERT_THAT(ReportsToTheWindowManager(), ElementsAre("NotifyWMSConnected:100:0:1"));

    Dms().SetClient(&SceneBoardClient());

    EXPECT_THAT(ReportsToTheWindowManager(), ElementsAre("NotifyWMSConnected:100:0:1", "NotifyWMSConnected:100:0:1"));
}

/**
 * @tc.name: IgnoresNoClient
 * @tc.desc: SetClient(): DMS keeps the client that it has when the SceneBoard hands over none. It
 *           tells the window manager service nothing, and the client still gets the reports.
 * @tc.type: FUNC
 */
HWTEST_F(SetClientTest, IgnoresNoClient, TestSize.Level1)
{
    const sptr<IScreenSessionManagerClient> noClient;
    EXPECT_CALL(SceneBoardClient(), OnScreenRotationLockedChanged(BUILT_IN_SCREEN_ID, false)).Times(1);

    Dms().SetClient(noClient);
    ChangeTheRotationLock();

    EXPECT_THAT(ReportsToTheWindowManager(), ElementsAre("NotifyWMSConnected:100:0:1"));
}

/**
 * @tc.name: IgnoresAClientThatIsNotASystemApplication
 * @tc.desc: SetClient(): Only the SceneBoard, a system application, hands over its client. DMS
 *           keeps the client that it has for another caller: it tells the window manager service
 *           nothing, and the client still gets the reports.
 * @tc.type: FUNC
 */
HWTEST_F(SetClientTest, IgnoresAClientThatIsNotASystemApplication, TestSize.Level1)
{
    const sptr<ScreenSessionManagerClientMock> clientOfAnotherCaller = new ScreenSessionManagerClientMock();
    EXPECT_CALL(*clientOfAnotherCaller, OnScreenRotationLockedChanged(_, _)).Times(0);
    EXPECT_CALL(SceneBoardClient(), OnScreenRotationLockedChanged(BUILT_IN_SCREEN_ID, false)).Times(1);
    {
        const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
        Dms().SetClient(clientOfAnotherCaller);
    }
    ChangeTheRotationLock();

    EXPECT_THAT(ReportsToTheWindowManager(), ElementsAre("NotifyWMSConnected:100:0:1"));
}

// NotifyIsFullScreenInForceSplitMode(): whether the application that hooked the display shows a
// window over the whole display while another application takes part of it.
class FullScreenInForceSplitTest : public DmsHostTestBase {
protected:
    // A display hook for the display 0. DMS answers the client that set it a smaller display.
    // DMHookInfo leaves most of its parts without a value: {} gives them one.
    static DMHookInfo HookOfDisplay0()
    {
        // The size of the display that the hook makes of the display 0.
        constexpr uint32_t HOOK_WIDTH = 720;
        constexpr uint32_t HOOK_HEIGHT = 1560;
        DMHookInfo hook {};
        hook.displayId_ = 0;
        hook.width_ = HOOK_WIDTH;
        hook.height_ = HOOK_HEIGHT;
        return hook;
    }

    // The part of the hook that says whether the client shows a window over the whole display.
    bool ClientShowsFullScreen()
    {
        DMHookInfo hook = HookOfDisplay0();
        Dms().GetDisplayHookInfo(DEFAULT_CALLER_UID, hook);
        return hook.isFullScreenInForceSplit_;
    }

    // A listener of a client other than the one that has the hook. The adapter of DMS keeps the
    // listener after the test, which is what the test base allows for its own listener too.
    sptr<DisplayManagerAgentMock> NewListenerOfAnotherClient()
    {
        const sptr<DisplayManagerAgentMock> listener = new DisplayManagerAgentMock();
        testing::Mock::AllowLeak(listener.GetRefPtr());
        const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
        Dms().RegisterDisplayManagerAgent(listener, AgentType::DISPLAY_EVENT_LISTENER);
        return listener;
    }
};

/**
 * @tc.name: StoresTheStateInTheHookOfTheClient
 * @tc.desc: The SceneBoard tells DMS whether the client that hooked the display shows a window
 *           over the whole display. DMS answers the state when the client asks for its hook.
 * @tc.type: FUNC
 */
HWTEST_F(FullScreenInForceSplitTest, StoresTheStateInTheHookOfTheClient, TestSize.Level1)
{
    Dms().UpdateDisplayHookInfo(DEFAULT_CALLER_UID, true, HookOfDisplay0());
    ASSERT_FALSE(ClientShowsFullScreen());

    Dms().NotifyIsFullScreenInForceSplitMode(DEFAULT_CALLER_UID, true);
    EXPECT_TRUE(ClientShowsFullScreen());

    Dms().NotifyIsFullScreenInForceSplitMode(DEFAULT_CALLER_UID, false);
    EXPECT_FALSE(ClientShowsFullScreen());
}

/**
 * @tc.name: TakesNoStateFromAClientThatIsNotASystemApplication
 * @tc.desc: Only the SceneBoard tells DMS how the client shows its window. DMS changes nothing in
 *           the hook of a client for another caller.
 * @tc.type: FUNC
 */
HWTEST_F(FullScreenInForceSplitTest, TakesNoStateFromAClientThatIsNotASystemApplication, TestSize.Level1)
{
    Dms().UpdateDisplayHookInfo(DEFAULT_CALLER_UID, true, HookOfDisplay0());

    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    Dms().NotifyIsFullScreenInForceSplitMode(DEFAULT_CALLER_UID, true);

    EXPECT_FALSE(ClientShowsFullScreen());
}

/**
 * @tc.name: TakesNoStateForAClientThatHasNoHook
 * @tc.desc: The state is part of the display hook of a client. A client that has no hook gets
 *           none when the SceneBoard reports a state for it: DMS still answers that the client has
 *           no hook.
 * @tc.type: FUNC
 */
HWTEST_F(FullScreenInForceSplitTest, TakesNoStateForAClientThatHasNoHook, TestSize.Level1)
{
    constexpr int32_t uidWithoutHook = DEFAULT_CALLER_UID + 1;

    Dms().NotifyIsFullScreenInForceSplitMode(uidWithoutHook, true);

    EXPECT_FALSE(Dms().IsDisplayHookedByUid(uidWithoutHook));
}

/**
 * @tc.name: ReportsTheChangeToTheClientWithTheHook
 * @tc.desc: The state changes what the client that hooked the display sees, so DMS reports the
 *           display to it as changed in size. Setting the hook itself makes DMS report the display
 *           once; the state makes it report the display once more.
 * @tc.type: FUNC
 */
HWTEST_F(FullScreenInForceSplitTest, ReportsTheChangeToTheClientWithTheHook, TestSize.Level1)
{
    Dms().UpdateDisplayHookInfo(DEFAULT_CALLER_UID, true, HookOfDisplay0());
    RunPendingTasks();
    testing::Mock::VerifyAndClearExpectations(&DisplayAgent());
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, DisplayChangeEvent::DISPLAY_SIZE_CHANGED)).Times(1);

    Dms().NotifyIsFullScreenInForceSplitMode(DEFAULT_CALLER_UID, true);
    RunPendingTasks();
}

/**
 * @tc.name: ReportsNoChangeToTheListenersOfOtherClients
 * @tc.desc: The other clients of DMS did not hook the display, so the state changes nothing for
 *           them: DMS reports no change to their listeners.
 * @tc.type: FUNC
 */
HWTEST_F(FullScreenInForceSplitTest, ReportsNoChangeToTheListenersOfOtherClients, TestSize.Level1)
{
    const sptr<DisplayManagerAgentMock> listener = NewListenerOfAnotherClient();
    Dms().UpdateDisplayHookInfo(DEFAULT_CALLER_UID, true, HookOfDisplay0());
    testing::Mock::VerifyAndClearExpectations(listener.GetRefPtr());
    testing::Mock::VerifyAndClearExpectations(&DisplayAgent());
    EXPECT_CALL(*listener, OnDisplayChange(_, _)).Times(0);

    Dms().NotifyIsFullScreenInForceSplitMode(DEFAULT_CALLER_UID, true);
    RunPendingTasks();

    testing::Mock::VerifyAndClearExpectations(listener.GetRefPtr());
}

// The requests of the SceneBoard that change nothing on a phone. Each case calls one of them and
// checks that the display is as it was.
class ReportWithoutEffectOnAPhoneTest : public DmsHostTestBase {};

/**
 * @tc.name: ChangesNothingWhenTheBootAnimationEnded
 * @tc.desc: NotifyBootAnimationFinished(): DMS turns the display on with the boot animation on a
 *           phone. After the boot animation it has nothing left to do: the display is as it was.
 * @tc.type: FUNC
 */
HWTEST_F(ReportWithoutEffectOnAPhoneTest, ChangesNothingWhenTheBootAnimationEnded, TestSize.Level1)
{
    const DisplayFacts before = FactsOfDisplay0(Dms());
    const size_t renderServiceCalls = RsStub::Instance().calls.size();

    Dms().NotifyBootAnimationFinished();
    RunPendingTasks();

    EXPECT_EQ(FactsOfDisplay0(Dms()), before);
    EXPECT_EQ(RsStub::Instance().calls.size(), renderServiceCalls);
}

/**
 * @tc.name: ChangesNothingWhenAScreenFinishedConnecting
 * @tc.desc: NotifyScreenConnectCompletion(): DMS waits on a device for the SceneBoard to say that
 *           a screen of another device finished connecting while DMS makes it the only screen. On
 *           the phone of these tests DMS makes no screen the only screen, so the report changes
 *           nothing.
 * @tc.type: FUNC
 */
HWTEST_F(ReportWithoutEffectOnAPhoneTest, ChangesNothingWhenAScreenFinishedConnecting, TestSize.Level1)
{
    const DisplayFacts before = FactsOfDisplay0(Dms());

    Dms().NotifyScreenConnectCompletion(0);

    EXPECT_EQ(FactsOfDisplay0(Dms()), before);
}

/**
 * @tc.name: ChangesNothingWhenTheSceneBoardRecordsAnEvent
 * @tc.desc: RecordEventFromScb(): DMS writes the event into the list of the key events of the
 *           screens, which the dump of the service prints. The list is not part of the answers of
 *           DMS to its clients: the display is as it was.
 * @tc.type: FUNC
 */
HWTEST_F(ReportWithoutEffectOnAPhoneTest, ChangesNothingWhenTheSceneBoardRecordsAnEvent, TestSize.Level1)
{
    const DisplayFacts before = FactsOfDisplay0(Dms());

    Dms().RecordEventFromScb("dms_host_test: an event of the SceneBoard", true);
    Dms().RecordEventFromScb("dms_host_test: an event that is not recorded", false);

    EXPECT_EQ(FactsOfDisplay0(Dms()), before);
}

/**
 * @tc.name: ChangesNothingWhenTheCameraStatusChanged
 * @tc.desc: SetCameraStatus(): DMS stores the status of the camera only on the devices that are
 *           compiled to react to it, and the display does not depend on it. The display is as it
 *           was.
 * @tc.type: FUNC
 */
HWTEST_F(ReportWithoutEffectOnAPhoneTest, ChangesNothingWhenTheCameraStatusChanged, TestSize.Level1)
{
    const DisplayFacts before = FactsOfDisplay0(Dms());

    Dms().SetCameraStatus(1, 2);

    EXPECT_EQ(FactsOfDisplay0(Dms()), before);
}

/**
 * @tc.name: ChangesNothingWhenTheHoverBlockListChanges
 * @tc.desc: SetHoverBlockList(): DMS keeps the list of the applications that are not to hear of
 *           the half-folded state only on a device that folds. On a phone the list changes nothing.
 * @tc.type: FUNC
 */
HWTEST_F(ReportWithoutEffectOnAPhoneTest, ChangesNothingWhenTheHoverBlockListChanges, TestSize.Level1)
{
    const DisplayFacts before = FactsOfDisplay0(Dms());

    Dms().SetHoverBlockList({ "dms_host_test.blocked" });

    EXPECT_EQ(FactsOfDisplay0(Dms()), before);
}

/**
 * @tc.name: ChangesNothingWhenTheMaskOfAScreenAppeared
 * @tc.desc: NotifyScreenMaskAppear(): DMS waits on a computer for the mask that covers a screen
 *           to appear. On a phone DMS does not wait for it, so the report changes nothing.
 * @tc.type: FUNC
 */
HWTEST_F(ReportWithoutEffectOnAPhoneTest, ChangesNothingWhenTheMaskOfAScreenAppeared, TestSize.Level1)
{
    const DisplayFacts before = FactsOfDisplay0(Dms());

    Dms().NotifyScreenMaskAppear();

    EXPECT_EQ(FactsOfDisplay0(Dms()), before);
}

// SetSystemKeyboardStatus(): whether the keyboard that is attached to the device is on.
class KeyboardStatusTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersDeviceNotSupportToASystemAbility
 * @tc.desc: DMS reacts to the keyboard only on a device that is made for it. On a phone it answers
 *           DM_ERROR_DEVICE_NOT_SUPPORT.
 * @tc.type: FUNC
 */
HWTEST_F(KeyboardStatusTest, AnswersDeviceNotSupportToASystemAbility, TestSize.Level1)
{
    const CallerScope systemAbility(CallerKind::NATIVE_PROCESS);
    EXPECT_EQ(Dms().SetSystemKeyboardStatus(true), DMError::DM_ERROR_DEVICE_NOT_SUPPORT);
}

/**
 * @tc.name: AnswersNotSystemAppToAClientThatIsNotASystemAbility
 * @tc.desc: Only a system ability reports the keyboard. DMS answers DM_ERROR_NOT_SYSTEM_APP to a
 *           system application.
 * @tc.type: FUNC
 */
HWTEST_F(KeyboardStatusTest, AnswersNotSystemAppToAClientThatIsNotASystemAbility, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetSystemKeyboardStatus(true), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

// SetScreenSwitchState(): the state of the switch that closes the screen of a device with several
// displays.
class ScreenSwitchStateTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersDeviceNotSupportOnAPhone
 * @tc.desc: DMS reads the switch only on a device that folds into several displays. On a phone it
 *           answers DM_ERROR_DEVICE_NOT_SUPPORT.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSwitchStateTest, AnswersDeviceNotSupportOnAPhone, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetScreenSwitchState(ScreenClosedState::CLOSE, true), DMError::DM_ERROR_DEVICE_NOT_SUPPORT);
}

/**
 * @tc.name: AnswersInvalidPermissionToAClientThatIsNotAllowed
 * @tc.desc: Only the SceneBoard and the shell tool report the switch. DMS answers
 *           DM_ERROR_INVALID_PERMISSION to another client.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSwitchStateTest, AnswersInvalidPermissionToAClientThatIsNotAllowed, TestSize.Level1)
{
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    EXPECT_EQ(Dms().SetScreenSwitchState(ScreenClosedState::CLOSE, true), DMError::DM_ERROR_INVALID_PERMISSION);
}
} // namespace OHOS::Rosen
