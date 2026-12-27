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
 * What DMS does when a client sets a parameter of a screen: the resolution, the density, the
 * orientation, the scale that zooms the display and whether the display takes input. A client sees
 * whether DMS accepted the request, what DMS asked RenderService for, what DMS reported to the
 * SceneBoard and to the display manager clients, and what DMS answers for the display from then
 * on.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <ostream>

#include "caller_identity.h"
#include "dms_host_test_base.h"
#include "graphic_2d/rs_stub.h"
#include "init/parameters.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DmsHostTestBase;
using DmsHostTest::RsStub;

namespace {
// A screen or a display that does not exist.
constexpr ScreenId UNKNOWN_SCREEN_ID = 7;
constexpr DisplayId UNKNOWN_DISPLAY_ID = 7;

// The resolution and the density that the tests set.
constexpr uint32_t NEW_WIDTH = 1080;
constexpr uint32_t NEW_HEIGHT = 2340;
constexpr float NEW_DENSITY = 2.0f;

// What DMS answers for the size and the density of a display.
struct DisplayParameters {
    int32_t width = 0;
    int32_t height = 0;
    float density = 0.0f;

    bool operator==(const DisplayParameters& other) const
    {
        return width == other.width && height == other.height && density == other.density;
    }
};

void PrintTo(const DisplayParameters& parameters, std::ostream* os)
{
    *os << parameters.width << " x " << parameters.height << ", density " << parameters.density;
}

DisplayParameters ParametersOf(const sptr<DisplayInfo>& info)
{
    if (info == nullptr) {
        return DisplayParameters{};
    }
    return DisplayParameters{ info->GetWidth(), info->GetHeight(), info->GetVirtualPixelRatio() };
}

// How many calls of the given name the product code has made to RenderService.
size_t RenderServiceCalls(const std::string& name)
{
    return RsStub::Instance().CountCalls(name);
}
} // namespace

// A phone with its built-in screen. The tests read what DMS answers for the display of the screen.
class ScreenParameterTest : public DmsHostTestBase {
protected:
    // What DMS answers for the size and the density of the built-in display.
    DisplayParameters AnsweredDisplay() const
    {
        return ParametersOf(Dms().GetDisplayInfoById(0));
    }

    // What DMS answers as the orientation of the built-in display.
    Orientation AnsweredOrientation() const
    {
        sptr<DisplayInfo> info = Dms().GetDisplayInfoById(0);
        return info == nullptr ? Orientation::UNSPECIFIED : info->GetOrientation();
    }
};

// The resolution of a screen: the size that RenderService renders the screen at. DMS scales the
// density of the display with the resolution, so that what the display shows keeps its size.
class ScreenResolutionTest : public ScreenParameterTest {};

/**
 * @tc.name: ChangesSizeAndDensityOfDisplay
 * @tc.desc: When a client sets the resolution of the built-in screen, DMS accepts the request,
 *           asks RenderService for the resolution, answers the new size and density for the
 *           display and reports the change to its listeners
 * @tc.type: FUNC
 */
HWTEST_F(ScreenResolutionTest, ChangesSizeAndDensityOfDisplay, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnDisplayStateChanged(0, _, _, DisplayStateChangeType::RESOLUTION_CHANGE))
        .Times(1);
    EXPECT_CALL(SceneBoardClient(), OnPropertyChanged(0, _, ScreenPropertyChangeReason::CHANGE_MODE)).Times(1);
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, DisplayChangeEvent::DISPLAY_SIZE_CHANGED)).Times(1);
    EXPECT_CALL(DisplayAgent(), OnScreenChange(_, ScreenChangeEvent::CHANGE_MODE)).Times(1);

    EXPECT_EQ(Dms().SetResolution(0, NEW_WIDTH, NEW_HEIGHT, NEW_DENSITY), DMError::DM_OK);
    RunPendingTasks();

    EXPECT_TRUE(RsStub::Instance().HasCall("SetRogScreenResolution", 0));
    EXPECT_EQ(AnsweredDisplay(), (DisplayParameters{ NEW_WIDTH, NEW_HEIGHT, NEW_DENSITY }));
}

/**
 * @tc.name: WritesResolutionToSystemParameters
 * @tc.desc: After a client set the resolution of a screen, the system parameters hold the new
 *           size and density of the screen, and that the screen now lowers its resolution
 * @tc.type: FUNC
 */
HWTEST_F(ScreenResolutionTest, WritesResolutionToSystemParameters, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetResolution(0, NEW_WIDTH, NEW_HEIGHT, NEW_DENSITY), DMError::DM_OK);
    RunPendingTasks();

    EXPECT_THAT(DmsHostTest::GetHostTestSetParameters(), IsSupersetOf({
        "persist.window.screen.width=1080",
        "persist.window.screen.height=2340",
        "persist.window.screen.dpi=320",
        "persist.window.screen.isSupportRog=1",
    }));
}

/**
 * @tc.name: AnswersErrorForSizeOfZero
 * @tc.desc: DMS answers an error when a client sets a resolution whose width or height is 0, and
 *           does not ask RenderService
 * @tc.type: FUNC
 */
HWTEST_F(ScreenResolutionTest, AnswersErrorForSizeOfZero, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetResolution(0, 0, NEW_HEIGHT, NEW_DENSITY), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().SetResolution(0, NEW_WIDTH, 0, NEW_DENSITY), DMError::DM_ERROR_INVALID_PARAM);

    EXPECT_EQ(RenderServiceCalls("SetRogScreenResolution"), 0u);
}

/**
 * @tc.name: AnswersErrorForDensityOutOfRange
 * @tc.desc: DMS answers an error when the density that comes with a resolution is outside of the
 *           range that a display can have, and does not ask RenderService
 * @tc.type: FUNC
 */
HWTEST_F(ScreenResolutionTest, AnswersErrorForDensityOutOfRange, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetResolution(0, NEW_WIDTH, NEW_HEIGHT, 0.0f), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().SetResolution(0, NEW_WIDTH, NEW_HEIGHT, 10.0f), DMError::DM_ERROR_INVALID_PARAM);

    EXPECT_EQ(RenderServiceCalls("SetRogScreenResolution"), 0u);
}

/**
 * @tc.name: AnswersErrorForUnknownScreen
 * @tc.desc: DMS answers an error when a client sets the resolution of a screen that is not
 *           connected, and does not ask RenderService
 * @tc.type: FUNC
 */
HWTEST_F(ScreenResolutionTest, AnswersErrorForUnknownScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetResolution(UNKNOWN_SCREEN_ID, NEW_WIDTH, NEW_HEIGHT, NEW_DENSITY),
        DMError::DM_ERROR_NULLPTR);

    EXPECT_EQ(RenderServiceCalls("SetRogScreenResolution"), 0u);
}

/**
 * @tc.name: AnswersErrorForInvalidScreenId
 * @tc.desc: DMS answers an error when a client sets the resolution for an invalid id of a screen,
 *           and does not ask RenderService
 * @tc.type: FUNC
 */
HWTEST_F(ScreenResolutionTest, AnswersErrorForInvalidScreenId, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetResolution(SCREEN_ID_INVALID, NEW_WIDTH, NEW_HEIGHT, NEW_DENSITY),
        DMError::DM_ERROR_NULLPTR);

    EXPECT_EQ(RenderServiceCalls("SetRogScreenResolution"), 0u);
}

/**
 * @tc.name: ChangesNothingWhenRenderServiceFails
 * @tc.desc: When RenderService fails to set the resolution of a screen, DMS answers an error and
 *           goes on answering the size and the density that the display had
 * @tc.type: FUNC
 */
HWTEST_F(ScreenResolutionTest, ChangesNothingWhenRenderServiceFails, TestSize.Level1)
{
    const DisplayParameters before = AnsweredDisplay();
    RsStub::Instance().SetResult("SetRogScreenResolution", static_cast<int32_t>(StatusCode::RS_CONNECTION_ERROR));
    EXPECT_CALL(SceneBoardClient(), OnDisplayStateChanged(_, _, _, _)).Times(0);

    EXPECT_EQ(Dms().SetResolution(0, NEW_WIDTH, NEW_HEIGHT, NEW_DENSITY), DMError::DM_ERROR_IPC_FAILED);
    RunPendingTasks();

    EXPECT_EQ(RenderServiceCalls("SetRogScreenResolution"), 1u);
    EXPECT_EQ(AnsweredDisplay(), before);
}

/**
 * @tc.name: DoesNotAskRenderServiceAgainForTheSameResolution
 * @tc.desc: When a client sets the resolution of a screen to what it already is, DMS accepts the
 *           request without asking RenderService again
 * @tc.type: FUNC
 */
HWTEST_F(ScreenResolutionTest, DoesNotAskRenderServiceAgainForTheSameResolution, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetResolution(0, NEW_WIDTH, NEW_HEIGHT, NEW_DENSITY), DMError::DM_OK);
    RunPendingTasks();
    ASSERT_EQ(RenderServiceCalls("SetRogScreenResolution"), 1u);

    EXPECT_EQ(Dms().SetResolution(0, NEW_WIDTH, NEW_HEIGHT, NEW_DENSITY), DMError::DM_OK);

    EXPECT_EQ(RenderServiceCalls("SetRogScreenResolution"), 1u);
    EXPECT_EQ(AnsweredDisplay(), (DisplayParameters{ NEW_WIDTH, NEW_HEIGHT, NEW_DENSITY }));
}

/**
 * @tc.name: AnswersErrorToNonSystemCaller
 * @tc.desc: DMS answers an error and does not ask RenderService when a caller that is not a
 *           system application sets the resolution of a screen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenResolutionTest, AnswersErrorToNonSystemCaller, TestSize.Level1)
{
    const DisplayParameters before = AnsweredDisplay();
    {
        const CallerScope caller(CallerKind::NON_SYSTEM_APP);

        EXPECT_EQ(Dms().SetResolution(0, NEW_WIDTH, NEW_HEIGHT, NEW_DENSITY), DMError::DM_ERROR_NOT_SYSTEM_APP);
    }

    EXPECT_EQ(RenderServiceCalls("SetRogScreenResolution"), 0u);
    EXPECT_EQ(AnsweredDisplay(), before);
}

// The density of a screen: how many pixels a display has for each unit that an application draws.
class ScreenDensityTest : public ScreenParameterTest {};

/**
 * @tc.name: ChangesDensityOfDisplay
 * @tc.desc: When a client sets the density of the built-in screen, DMS accepts the request,
 *           answers the new density for the display and reports the change to its listeners
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDensityTest, ChangesDensityOfDisplay, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnPropertyChanged(0, _, ScreenPropertyChangeReason::VIRTUAL_PIXEL_RATIO_CHANGE))
        .Times(1);
    EXPECT_CALL(SceneBoardClient(), OnDisplayStateChanged(0, _, _, DisplayStateChangeType::VIRTUAL_PIXEL_RATIO_CHANGE))
        .Times(1);
    EXPECT_CALL(DisplayAgent(), OnScreenChange(_, ScreenChangeEvent::VIRTUAL_PIXEL_RATIO_CHANGED)).Times(1);

    EXPECT_EQ(Dms().SetVirtualPixelRatio(0, NEW_DENSITY), DMError::DM_OK);
    RunPendingTasks();

    EXPECT_EQ(AnsweredDisplay().density, NEW_DENSITY);
}

/**
 * @tc.name: ReportsNothingWhenTheDensityIsTheSame
 * @tc.desc: When a client sets the density of a screen to what it already is, DMS accepts the
 *           request and reports nothing
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDensityTest, ReportsNothingWhenTheDensityIsTheSame, TestSize.Level1)
{
    const float density = AnsweredDisplay().density;
    EXPECT_CALL(SceneBoardClient(), OnPropertyChanged(_, _, _)).Times(0);
    EXPECT_CALL(DisplayAgent(), OnScreenChange(_, _)).Times(0);

    EXPECT_EQ(Dms().SetVirtualPixelRatio(0, density), DMError::DM_OK);
    RunPendingTasks();

    EXPECT_EQ(AnsweredDisplay().density, density);
}

/**
 * @tc.name: AnswersErrorForUnknownScreen
 * @tc.desc: DMS answers an error when a client sets the density of a screen that is not connected
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDensityTest, AnswersErrorForUnknownScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetVirtualPixelRatio(UNKNOWN_SCREEN_ID, NEW_DENSITY), DMError::DM_ERROR_UNKNOWN);
}

/**
 * @tc.name: AnswersErrorToNonSystemCaller
 * @tc.desc: DMS answers an error when a caller that is not a system application sets the density
 *           of a screen, and the display keeps its density
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDensityTest, AnswersErrorToNonSystemCaller, TestSize.Level1)
{
    const float density = AnsweredDisplay().density;
    {
        const CallerScope caller(CallerKind::NON_SYSTEM_APP);

        EXPECT_EQ(Dms().SetVirtualPixelRatio(0, NEW_DENSITY), DMError::DM_ERROR_NOT_SYSTEM_APP);
    }

    EXPECT_EQ(AnsweredDisplay().density, density);
}

/**
 * @tc.name: TellsTheSceneBoardTheDensityOfScreen
 * @tc.desc: When a client asks DMS to set the density of a screen for the whole system, DMS
 *           passes the screen and the density on to the SceneBoard
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDensityTest, TellsTheSceneBoardTheDensityOfScreen, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), SetVirtualPixelRatioSystem(0, NEW_DENSITY)).Times(1);

    EXPECT_EQ(Dms().SetVirtualPixelRatioSystem(0, NEW_DENSITY), DMError::DM_OK);
}

/**
 * @tc.name: TellsTheSceneBoardNothingForNonSystemCaller
 * @tc.desc: DMS answers an error and tells the SceneBoard nothing when a caller that is not a
 *           system application asks DMS to set the density of a screen for the whole system
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDensityTest, TellsTheSceneBoardNothingForNonSystemCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    EXPECT_CALL(SceneBoardClient(), SetVirtualPixelRatioSystem(_, _)).Times(0);

    EXPECT_EQ(Dms().SetVirtualPixelRatioSystem(0, NEW_DENSITY), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: ScalesTheDensityOfANewResolutionByTheDefaultDensity
 * @tc.desc: The density that a new resolution results in is scaled by the default density of the
 *           screen: with a default density twice as large as the density of the display, a new
 *           resolution results in half of the density that the client asked for
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDensityTest, ScalesTheDensityOfANewResolutionByTheDefaultDensity, TestSize.Level1)
{
    const float density = AnsweredDisplay().density;
    const float defaultDensityTwiceTheDensity = density * 2.0f;

    EXPECT_EQ(Dms().SetDefaultDensityDpi(0, defaultDensityTwiceTheDensity), DMError::DM_OK);
    EXPECT_EQ(Dms().SetResolution(0, NEW_WIDTH, NEW_HEIGHT, NEW_DENSITY), DMError::DM_OK);
    RunPendingTasks();

    EXPECT_THAT(AnsweredDisplay().density, FloatEq(NEW_DENSITY / 2.0f));
}

/**
 * @tc.name: AnswersErrorForDefaultDensityOfUnknownScreen
 * @tc.desc: DMS answers an error when a client sets the default density of a screen that is not
 *           connected
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDensityTest, AnswersErrorForDefaultDensityOfUnknownScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetDefaultDensityDpi(UNKNOWN_SCREEN_ID, NEW_DENSITY), DMError::DM_ERROR_UNKNOWN);
}

/**
 * @tc.name: AnswersErrorForDefaultDensityToNonSystemCaller
 * @tc.desc: DMS answers an error when a caller that is not a system application sets the default
 *           density of a screen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDensityTest, AnswersErrorForDefaultDensityToNonSystemCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().SetDefaultDensityDpi(0, NEW_DENSITY), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: ChangesDensityOfPrimaryDisplay
 * @tc.desc: When a client sets the density of the primary display, DMS accepts the request,
 *           answers the new density for the display and reports the change to the SceneBoard
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDensityTest, ChangesDensityOfPrimaryDisplay, TestSize.Level1)
{
    constexpr float PRIMARY_DENSITY = 2.5F;
    EXPECT_CALL(SceneBoardClient(), OnDisplayStateChanged(0, _, _, DisplayStateChangeType::VIRTUAL_PIXEL_RATIO_CHANGE))
        .Times(1);

    EXPECT_EQ(Dms().SetPrimaryDisplaySystemDpi(PRIMARY_DENSITY), DMError::DM_OK);
    RunPendingTasks();

    EXPECT_EQ(AnsweredDisplay().density, PRIMARY_DENSITY);
}

/**
 * @tc.name: AnswersErrorForPrimaryDensityToNonSystemCaller
 * @tc.desc: DMS answers an error when a caller that is not a system application sets the density
 *           of the primary display
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDensityTest, AnswersErrorForPrimaryDensityToNonSystemCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().SetPrimaryDisplaySystemDpi(NEW_DENSITY), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

// A device without a screen that is built in, such as a TV box: no display exists.
class ScreenDensityWithoutScreenTest : public ScreenParameterTest {
protected:
    bool HasBuiltInScreen() override
    {
        return false;
    }
};

/**
 * @tc.name: AnswersErrorForPrimaryDensityWithoutDisplay
 * @tc.desc: DMS answers an error when a client sets the density of the primary display while the
 *           device has no display
 * @tc.type: FUNC
 */
HWTEST_F(ScreenDensityWithoutScreenTest, AnswersErrorForPrimaryDensityWithoutDisplay, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetPrimaryDisplaySystemDpi(NEW_DENSITY), DMError::DM_ERROR_NULLPTR);
}

// The orientation of a screen: the way that applications have to draw for the screen.
class ScreenOrientationTest : public ScreenParameterTest {};

/**
 * @tc.name: SetsOrientationOfDisplay
 * @tc.desc: When a client sets the orientation of the built-in screen, DMS accepts the request,
 *           answers the new orientation for the display and reports the rotation that comes with
 *           it to the SceneBoard
 * @tc.type: FUNC
 */
HWTEST_F(ScreenOrientationTest, SetsOrientationOfDisplay, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnScreenOrientationChanged(0, 90.0f)).Times(1);

    EXPECT_EQ(Dms().SetOrientation(0, Orientation::HORIZONTAL, true), DMError::DM_OK);

    EXPECT_EQ(AnsweredOrientation(), Orientation::HORIZONTAL);
}

/**
 * @tc.name: ReportsTheRotationThatComesWithEachOrientation
 * @tc.desc: For each way to draw that fixes the rotation, DMS reports the rotation that comes with
 *           it to the SceneBoard. The rotation is the same whether the request comes through the
 *           JS interface or from within the system
 * @tc.type: FUNC
 */
HWTEST_F(ScreenOrientationTest, ReportsTheRotationThatComesWithEachOrientation, TestSize.Level1)
{
    // The built-in screen is upright: drawing vertically needs no rotation.
    const struct {
        Orientation orientation;
        float rotation;
    } rotationsOfOrientations[] = {
        { Orientation::UNSPECIFIED, 0.0f },
        { Orientation::VERTICAL, 0.0f },
        { Orientation::HORIZONTAL, 90.0f },
        { Orientation::REVERSE_VERTICAL, 180.0f },
        { Orientation::REVERSE_HORIZONTAL, 270.0f },
    };

    for (const auto& [orientation, rotation] : rotationsOfOrientations) {
        for (bool isFromNapi : { true, false }) {
            EXPECT_CALL(SceneBoardClient(), OnScreenOrientationChanged(0, rotation)).Times(1);

            EXPECT_EQ(Dms().SetOrientation(0, orientation, isFromNapi), DMError::DM_OK);
            EXPECT_EQ(AnsweredOrientation(), orientation);
        }
    }
}

/**
 * @tc.name: AnswersErrorForOrientationThatIsNotFixed
 * @tc.desc: DMS answers an error when a client sets an orientation that follows the sensor of the
 *           device instead of fixing the way to draw
 * @tc.type: FUNC
 */
HWTEST_F(ScreenOrientationTest, AnswersErrorForOrientationThatIsNotFixed, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetOrientation(0, Orientation::SENSOR, true), DMError::DM_ERROR_INVALID_PARAM);

    EXPECT_EQ(AnsweredOrientation(), Orientation::UNSPECIFIED);
}

/**
 * @tc.name: AnswersErrorForUnknownScreen
 * @tc.desc: DMS answers an error when a client sets the orientation of a screen that is not
 *           connected
 * @tc.type: FUNC
 */
HWTEST_F(ScreenOrientationTest, AnswersErrorForUnknownScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetOrientation(UNKNOWN_SCREEN_ID, Orientation::HORIZONTAL, true), DMError::DM_ERROR_NULLPTR);
    OrientationOptions options;

    EXPECT_EQ(Dms().SetOrientation(UNKNOWN_SCREEN_ID, Orientation::HORIZONTAL, options, true),
        DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: AnswersErrorToNonSystemCaller
 * @tc.desc: DMS answers an error when a caller that is not a system application sets the
 *           orientation of a screen, and the display keeps its orientation
 * @tc.type: FUNC
 */
HWTEST_F(ScreenOrientationTest, AnswersErrorToNonSystemCaller, TestSize.Level1)
{
    {
        const CallerScope caller(CallerKind::NON_SYSTEM_APP);
        OrientationOptions options;

        EXPECT_EQ(Dms().SetOrientation(0, Orientation::HORIZONTAL, true), DMError::DM_ERROR_NOT_SYSTEM_APP);
        EXPECT_EQ(Dms().SetOrientation(0, Orientation::HORIZONTAL, options, true), DMError::DM_ERROR_NOT_SYSTEM_APP);
    }

    EXPECT_EQ(AnsweredOrientation(), Orientation::UNSPECIFIED);
}

/**
 * @tc.name: RefusesOrientationWithOptionsForBuiltInScreen
 * @tc.desc: The orientation with options, such as whether the change is animated, is for external
 *           screens only: DMS answers an error for the built-in screen and reports nothing
 * @tc.type: FUNC
 */
HWTEST_F(ScreenOrientationTest, RefusesOrientationWithOptionsForBuiltInScreen, TestSize.Level1)
{
    OrientationOptions options;
    EXPECT_CALL(SceneBoardClient(), OnScreenOrientationChangedWithOptions(_, _, _)).Times(0);

    EXPECT_EQ(Dms().SetOrientation(0, Orientation::HORIZONTAL, options, true), DMError::DM_ERROR_NULLPTR);
}

// A phone with a second screen, which RenderService reports while DMS is running.
class ScreenOrientationOfExternalScreenTest : public ScreenParameterTest {
protected:
    void ConfigureDms() override
    {
        DmsHostTestBase::ConfigureDms();
        DescribeScreen(1, DmsHostTest::ScreenDescription{ 1920, 1080, { 60 }, 60 });
    }
};

/**
 * @tc.name: SetsOrientationWithOptionsOfExternalScreen
 * @tc.desc: When a client sets the orientation of an external screen with options, DMS accepts
 *           the request and reports the change to the SceneBoard with the same options
 * @tc.type: FUNC
 */
HWTEST_F(ScreenOrientationOfExternalScreenTest, SetsOrientationWithOptionsOfExternalScreen, TestSize.Level1)
{
    ConnectScreen(1);
    OrientationOptions options;
    options.needAnimation = false;
    options.ignoreRotationLock = true;
    EXPECT_CALL(SceneBoardClient(), OnScreenOrientationChangedWithOptions(1, _,
        AllOf(Field(&OrientationOptions::needAnimation, false), Field(&OrientationOptions::ignoreRotationLock, true))))
        .Times(1);

    EXPECT_EQ(Dms().SetOrientation(1, Orientation::HORIZONTAL, options, true), DMError::DM_OK);
}

// The scale of a display: how much DMS zooms the display, which is for the zoom that a user gets
// by tapping the screen three times. Only a system ability sets it.
class ScreenScaleTest : public ScreenParameterTest {
protected:
    // Sets the scale of a screen as a system ability asks DMS for it, and does the work that DMS
    // posts for it.
    void SetScaleAsSystemAbility(ScreenId screenId, float scaleX, float scaleY, float pivotX, float pivotY)
    {
        const CallerScope caller(CallerKind::NATIVE_PROCESS);
        Dms().SetDisplayScale(screenId, scaleX, scaleY, pivotX, pivotY);
        RunPendingTasks();
    }
};

/**
 * @tc.name: ReportsScaledDisplayToSceneBoard
 * @tc.desc: When a system ability sets the scale of the built-in screen, DMS reports the change
 *           of the scale to the SceneBoard
 * @tc.type: FUNC
 */
HWTEST_F(ScreenScaleTest, ReportsScaledDisplayToSceneBoard, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnDisplayStateChanged(0, _, _, DisplayStateChangeType::UPDATE_SCALE)).Times(1);

    SetScaleAsSystemAbility(0, 1.5f, 1.5f, 0.5f, 0.5f);
}

/**
 * @tc.name: ReportsNothingForAPivotOutsideOfTheDisplay
 * @tc.desc: The scale zooms the display around a pivot, which must be on the display. DMS reports
 *           nothing when a system ability sets a scale with a pivot outside of the display
 * @tc.type: FUNC
 */
HWTEST_F(ScreenScaleTest, ReportsNothingForAPivotOutsideOfTheDisplay, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnDisplayStateChanged(_, _, _, DisplayStateChangeType::UPDATE_SCALE)).Times(0);

    SetScaleAsSystemAbility(0, 1.5f, 1.5f, 1.5f, 0.5f);
}

/**
 * @tc.name: ReportsNothingForUnknownScreen
 * @tc.desc: DMS reports nothing when a system ability sets the scale of a screen that is not
 *           connected
 * @tc.type: FUNC
 */
HWTEST_F(ScreenScaleTest, ReportsNothingForUnknownScreen, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnDisplayStateChanged(_, _, _, DisplayStateChangeType::UPDATE_SCALE)).Times(0);

    SetScaleAsSystemAbility(UNKNOWN_SCREEN_ID, 1.5f, 1.5f, 0.5f, 0.5f);
}

/**
 * @tc.name: ReportsScaledDisplayToNoApplication
 * @tc.desc: A system application may not set the scale of a display: DMS reports nothing when it
 *           tries
 * @tc.type: FUNC
 */
HWTEST_F(ScreenParameterTest, ReportsScaledDisplayToNoApplication, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnDisplayStateChanged(_, _, _, DisplayStateChangeType::UPDATE_SCALE)).Times(0);

    Dms().SetDisplayScale(0, 1.5f, 1.5f, 0.5f, 0.5f);
    RunPendingTasks();
}

// Whether a display takes input from a user, such as touches.
class ScreenInputTest : public ScreenParameterTest {};

/**
 * @tc.name: AnswersThatADisplaySupportsInput
 * @tc.desc: DMS answers that a display supports input as long as nobody turned the input of the
 *           display off
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInputTest, AnswersThatADisplaySupportsInput, TestSize.Level1)
{
    bool supportsInput = false;

    EXPECT_EQ(Dms().GetSupportsInput(0, supportsInput), DMError::DM_OK);
    EXPECT_TRUE(supportsInput);
}

/**
 * @tc.name: AnswersErrorForInputOfUnknownDisplay
 * @tc.desc: DMS answers an error when a client asks whether a display that does not exist
 *           supports input
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInputTest, AnswersErrorForInputOfUnknownDisplay, TestSize.Level1)
{
    bool supportsInput = false;

    EXPECT_EQ(Dms().GetSupportsInput(UNKNOWN_DISPLAY_ID, supportsInput), DMError::DM_ERROR_ILLEGAL_PARAM);
}

/**
 * @tc.name: AnswersErrorForInputToNonSystemCaller
 * @tc.desc: DMS answers an error when a caller that is not a system application asks whether a
 *           display supports input
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInputTest, AnswersErrorForInputToNonSystemCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    bool supportsInput = false;

    EXPECT_EQ(Dms().GetSupportsInput(0, supportsInput), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: MakesADisplayStopSupportingInput
 * @tc.desc: After a client turned the input of a display off, DMS answers that the display does
 *           not support input, both to clients that ask and in the information of the display
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInputTest, MakesADisplayStopSupportingInput, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetSupportsInput(0, false), DMError::DM_OK);

    bool supportsInput = true;
    EXPECT_EQ(Dms().GetSupportsInput(0, supportsInput), DMError::DM_OK);
    EXPECT_FALSE(supportsInput);
    EXPECT_FALSE(Dms().GetDisplayInfoById(0)->GetSupportsInput());
}

/**
 * @tc.name: AnswersErrorForTurningInputOffOfUnknownDisplay
 * @tc.desc: DMS answers an error when a client turns the input of a display that does not exist
 *           on or off
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInputTest, AnswersErrorForTurningInputOffOfUnknownDisplay, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetSupportsInput(UNKNOWN_DISPLAY_ID, false), DMError::DM_ERROR_ILLEGAL_PARAM);
}

/**
 * @tc.name: AnswersErrorForTurningInputOffToNonSystemCaller
 * @tc.desc: DMS answers an error when a caller that is not a system application turns the input
 *           of a display on or off
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInputTest, AnswersErrorForTurningInputOffToNonSystemCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().SetSupportsInput(0, false), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

// The parameters that the plugin of RenderService needs to render a display.
class ScreenRenderParamTest : public ScreenParameterTest {};

/**
 * @tc.name: PassesParametersToRenderService
 * @tc.desc: When a client sends the parameters for the display plugin of RenderService, DMS
 *           accepts them and passes them on to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(ScreenRenderParamTest, PassesParametersToRenderService, TestSize.Level1)
{
    const std::vector<uint8_t> params{ 1, 2, 3 };

    EXPECT_EQ(Dms().RSIOPluginRenderParamUpdate(0, params), DMError::DM_OK);

    EXPECT_TRUE(RsStub::Instance().HasCall("SetPostProcessingShader", 0));
}

/**
 * @tc.name: AnswersErrorForInvalidDisplayId
 * @tc.desc: DMS answers an error when a client sends the parameters for an invalid id of a
 *           display, and does not ask RenderService
 * @tc.type: FUNC
 */
HWTEST_F(ScreenRenderParamTest, AnswersErrorForInvalidDisplayId, TestSize.Level1)
{
    EXPECT_EQ(Dms().RSIOPluginRenderParamUpdate(DISPLAY_ID_INVALID, { 1, 2, 3 }), DMError::DM_ERROR_INVALID_PARAM);

    EXPECT_EQ(RenderServiceCalls("SetPostProcessingShader"), 0u);
}

/**
 * @tc.name: AnswersErrorForUnknownDisplay
 * @tc.desc: DMS answers an error when a client sends the parameters for a display that does not
 *           exist, and does not ask RenderService
 * @tc.type: FUNC
 */
HWTEST_F(ScreenRenderParamTest, AnswersErrorForUnknownDisplay, TestSize.Level1)
{
    EXPECT_EQ(Dms().RSIOPluginRenderParamUpdate(UNKNOWN_DISPLAY_ID, { 1, 2, 3 }), DMError::DM_ERROR_INVALID_PARAM);

    EXPECT_EQ(RenderServiceCalls("SetPostProcessingShader"), 0u);
}

/**
 * @tc.name: AnswersErrorForNoParameters
 * @tc.desc: DMS answers an error when a client sends no parameters at all, and does not ask
 *           RenderService
 * @tc.type: FUNC
 */
HWTEST_F(ScreenRenderParamTest, AnswersErrorForNoParameters, TestSize.Level1)
{
    EXPECT_EQ(Dms().RSIOPluginRenderParamUpdate(0, {}), DMError::DM_ERROR_INVALID_PARAM);

    EXPECT_EQ(RenderServiceCalls("SetPostProcessingShader"), 0u);
}

/**
 * @tc.name: AnswersErrorForTooManyParameters
 * @tc.desc: DMS answers an error when a client sends more parameters than fit into one message,
 *           and does not ask RenderService
 * @tc.type: FUNC
 */
HWTEST_F(ScreenRenderParamTest, AnswersErrorForTooManyParameters, TestSize.Level1)
{
    // One byte more than the limit, which is 64 KB.
    const std::vector<uint8_t> params(65537, 1);

    EXPECT_EQ(Dms().RSIOPluginRenderParamUpdate(0, params), DMError::DM_ERROR_INVALID_PARAM);

    EXPECT_EQ(RenderServiceCalls("SetPostProcessingShader"), 0u);
}

/**
 * @tc.name: AnswersErrorWhenRenderServiceFails
 * @tc.desc: When RenderService fails to take the parameters, DMS answers an error
 * @tc.type: FUNC
 */
HWTEST_F(ScreenRenderParamTest, AnswersErrorWhenRenderServiceFails, TestSize.Level1)
{
    RsStub::Instance().SetResult("SetPostProcessingShader", 1);

    EXPECT_EQ(Dms().RSIOPluginRenderParamUpdate(0, { 1, 2, 3 }), DMError::DM_ERROR_RENDER_SERVICE_FAILED);
}

/**
 * @tc.name: AnswersErrorToNonSystemCaller
 * @tc.desc: DMS answers an error and does not ask RenderService when a caller that is not a
 *           system application sends the parameters for the display plugin
 * @tc.type: FUNC
 */
HWTEST_F(ScreenRenderParamTest, AnswersErrorToNonSystemCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().RSIOPluginRenderParamUpdate(0, { 1, 2, 3 }), DMError::DM_ERROR_NOT_SYSTEM_APP);

    EXPECT_EQ(RenderServiceCalls("SetPostProcessingShader"), 0u);
}
} // namespace OHOS::Rosen
