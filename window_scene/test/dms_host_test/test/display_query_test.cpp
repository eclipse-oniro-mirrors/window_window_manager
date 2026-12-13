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
 * The requests that ask DMS about a display in another way than by its id: the display that is not
 * an extension, the area of the display that is left for a part of the screen, the cutout and the
 * rounded corners of the screen, and the density and the brightness.
 *
 * The requests that ask for the display by its id, GetDisplayInfoById() and its neighbours, have
 * their cases in display_info_test.cpp.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "caller_identity.h"
#include "dms_host_test_base.h"
#include "graphic_2d/rs_stub.h"
#include "stub_reset.h"
#include "virtual_screen_fixture.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::BUILT_IN_SCREEN_ID;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DEFAULT_CALLER_UID;
using DmsHostTest::DmsHostTestBase;
using DmsHostTest::FIRST_VIRTUAL_SCREEN_ID;
using DmsHostTest::RsStub;
using DmsHostTest::VirtualScreenTestBase;

namespace {
// A display that does not exist on the device.
constexpr DisplayId UNKNOWN_DISPLAY = 50;
// A screen that does not exist on the device.
constexpr ScreenId UNKNOWN_SCREEN = 50;

// The size of the built-in display, see DescribeScreen() in dms_host_test_base.cpp.
constexpr int32_t DISPLAY_WIDTH = 1316;
constexpr int32_t DISPLAY_HEIGHT = 2832;

// The size of the display that a client with a display hook sees.
constexpr int32_t HOOKED_WIDTH = 720;
constexpr int32_t HOOKED_HEIGHT = 1560;

// A display hook with values that differ from every value of the built-in display. The parts that
// change the rotation are off.
// The calls that DMS made to RenderService with the given method name, in order. Each call is
// "<screenId>:<arg0>", where the meaning of arg0 is that of the method.
std::vector<std::string> RenderServiceCalls(const char* method)
{
    std::vector<std::string> calls;
    for (const RsStub::Call& call : RsStub::Instance().calls) {
        if (call.name == method) {
            calls.push_back(std::to_string(call.screenId) + ":" + std::to_string(call.arg0));
        }
    }
    return calls;
}

DMHookInfo HookOfDisplay0()
{
    DMHookInfo hook;
    hook.displayId_ = BUILT_IN_SCREEN_ID;
    hook.width_ = HOOKED_WIDTH;
    hook.height_ = HOOKED_HEIGHT;
    hook.density_ = 2.0f;
    hook.rotation_ = 0;
    hook.enableHookRotation_ = false;
    hook.displayOrientation_ = 0;
    hook.enableHookDisplayOrientation_ = false;
    return hook;
}
} // namespace

// GetVisibleAreaDisplayInfoById(): the display as its visible area shows it.
class VisibleAreaDisplayInfoTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersTheDisplay
 * @tc.desc: DMS answers the information of the display that the client names.
 * @tc.type: FUNC
 */
HWTEST_F(VisibleAreaDisplayInfoTest, AnswersTheDisplay, TestSize.Level1)
{
    const sptr<DisplayInfo> info = Dms().GetVisibleAreaDisplayInfoById(BUILT_IN_SCREEN_ID);

    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->GetDisplayId(), BUILT_IN_SCREEN_ID);
    EXPECT_EQ(info->GetWidth(), DISPLAY_WIDTH);
    EXPECT_EQ(info->GetHeight(), DISPLAY_HEIGHT);
}

/**
 * @tc.name: AnswersNothingForADisplayThatDoesNotExist
 * @tc.desc: DMS answers no display for an id that does not exist.
 * @tc.type: FUNC
 */
HWTEST_F(VisibleAreaDisplayInfoTest, AnswersNothingForADisplayThatDoesNotExist, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetVisibleAreaDisplayInfoById(UNKNOWN_DISPLAY), nullptr);
}

/**
 * @tc.name: AnswersTheDisplayWithTheHookOfTheClient
 * @tc.desc: A client that set a display hook for the display sees the display as the hook says.
 *           DMS answers the values of the hook.
 * @tc.type: FUNC
 */
HWTEST_F(VisibleAreaDisplayInfoTest, AnswersTheDisplayWithTheHookOfTheClient, TestSize.Level1)
{
    Dms().UpdateDisplayHookInfo(DEFAULT_CALLER_UID, true, HookOfDisplay0());

    const sptr<DisplayInfo> info = Dms().GetVisibleAreaDisplayInfoById(BUILT_IN_SCREEN_ID);

    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->GetWidth(), HOOKED_WIDTH);
    EXPECT_EQ(info->GetHeight(), HOOKED_HEIGHT);
}

// GetPrimaryDisplayInfo(): the display that the applications use by default.
class PrimaryDisplayInfoTest : public VirtualScreenTestBase {};

/**
 * @tc.name: AnswersTheBuiltInDisplay
 * @tc.desc: The display that is built into the phone is its primary display. DMS answers its
 *           information.
 * @tc.type: FUNC
 */
HWTEST_F(PrimaryDisplayInfoTest, AnswersTheBuiltInDisplay, TestSize.Level1)
{
    const sptr<DisplayInfo> info = Dms().GetPrimaryDisplayInfo();

    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->GetDisplayId(), BUILT_IN_SCREEN_ID);
    EXPECT_EQ(info->GetWidth(), DISPLAY_WIDTH);
    EXPECT_EQ(info->GetHeight(), DISPLAY_HEIGHT);
}

/**
 * @tc.name: StaysTheBuiltInDisplayWhenAVirtualScreenExists
 * @tc.desc: A virtual screen does not change which display is the primary one. DMS still answers
 *           the display that is built into the phone.
 * @tc.type: FUNC
 */
HWTEST_F(PrimaryDisplayInfoTest, StaysTheBuiltInDisplayWhenAVirtualScreenExists, TestSize.Level1)
{
    ASSERT_EQ(CreateVirtualScreen(), FIRST_VIRTUAL_SCREEN_ID);

    const sptr<DisplayInfo> info = Dms().GetPrimaryDisplayInfo();

    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->GetDisplayId(), BUILT_IN_SCREEN_ID);
}

/**
 * @tc.name: AnswersTheDisplayWithTheHookOfTheClient
 * @tc.desc: A client that set a display hook for the primary display sees it as the hook says. DMS
 *           answers the values of the hook.
 * @tc.type: FUNC
 */
HWTEST_F(PrimaryDisplayInfoTest, AnswersTheDisplayWithTheHookOfTheClient, TestSize.Level1)
{
    Dms().UpdateDisplayHookInfo(DEFAULT_CALLER_UID, true, HookOfDisplay0());

    const sptr<DisplayInfo> info = Dms().GetPrimaryDisplayInfo();

    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->GetWidth(), HOOKED_WIDTH);
    EXPECT_EQ(info->GetHeight(), HOOKED_HEIGHT);
}

// GetPrimaryDisplayId(): the id of the display that the applications use by default.
class PrimaryDisplayIdTest : public VirtualScreenTestBase {};

/**
 * @tc.name: AnswersTheBuiltInDisplay
 * @tc.desc: The display that is built into the phone is its primary display. DMS answers its id.
 * @tc.type: FUNC
 */
HWTEST_F(PrimaryDisplayIdTest, AnswersTheBuiltInDisplay, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetPrimaryDisplayId(), BUILT_IN_SCREEN_ID);
}

/**
 * @tc.name: StaysTheBuiltInDisplayWhenAVirtualScreenExists
 * @tc.desc: A virtual screen does not change which display is the primary one. DMS still answers
 *           the display that is built into the phone.
 * @tc.type: FUNC
 */
HWTEST_F(PrimaryDisplayIdTest, StaysTheBuiltInDisplayWhenAVirtualScreenExists, TestSize.Level1)
{
    ASSERT_EQ(CreateVirtualScreen(), FIRST_VIRTUAL_SCREEN_ID);

    EXPECT_EQ(Dms().GetPrimaryDisplayId(), BUILT_IN_SCREEN_ID);
}

/**
 * @tc.name: AnswersNoDisplayToAClientThatIsNotASystemApplication
 * @tc.desc: Only a system application or the shell tool may ask which display is the primary one.
 *           DMS answers no display to another client.
 * @tc.type: FUNC
 */
HWTEST_F(PrimaryDisplayIdTest, AnswersNoDisplayToAClientThatIsNotASystemApplication, TestSize.Level1)
{
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    EXPECT_EQ(Dms().GetPrimaryDisplayId(), SCREEN_ID_INVALID);
}

// GetAllDisplayPhysicalResolution(): the physical size of each way to show the display.
class PhysicalResolutionTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersThePhysicalSizeOfTheBuiltInScreen
 * @tc.desc: A phone shows its display in one way. DMS answers the physical size of the screen that
 *           is built into the phone, for no fold display mode in particular.
 * @tc.type: FUNC
 */
HWTEST_F(PhysicalResolutionTest, AnswersThePhysicalSizeOfTheBuiltInScreen, TestSize.Level1)
{
    const std::vector<DisplayPhysicalResolution> resolutions = Dms().GetAllDisplayPhysicalResolution();

    ASSERT_EQ(resolutions.size(), 1u);
    EXPECT_EQ(resolutions[0].physicalWidth_, DISPLAY_WIDTH);
    EXPECT_EQ(resolutions[0].physicalHeight_, DISPLAY_HEIGHT);
    EXPECT_EQ(resolutions[0].foldDisplayMode_, FoldDisplayMode::UNKNOWN);
}

// GetDisplayCapability(): what the displays of the device can do, as text in the JSON format.
class DisplayCapabilityTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersTheCapabilityOfAPhone
 * @tc.desc: DMS answers the capability of the displays of the device as text in the JSON format: a
 *           list with one entry for the device, which tells the rotations and the orientations that
 *           its displays can have, and the type of the fold screen, which is none for a phone.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayCapabilityTest, AnswersTheCapabilityOfAPhone, TestSize.Level1)
{
    std::string capability;

    EXPECT_EQ(Dms().GetDisplayCapability(capability), DMError::DM_OK);
    EXPECT_EQ(capability,
        "{\"capability\":[{\"foldStatus\":\"0\",\"foldDisplayMode\":\"0\",\"rotation\":[\"0\",\"1\",\"2\",\"3\"],"
        "\"orientation\":[\"0\",\"1\",\"2\",\"3\"]}],\"foldScreenType\":\"0,0,0,0\"}");
}

// GetScreenAreaOfDisplayArea(): the part of the screen that an area of a display covers.
class ScreenAreaOfDisplayAreaTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersTheSameAreaForAScreenThatShowsTheDisplayAsItIs
 * @tc.desc: The screen of the phone shows the display as it is: an area of the display covers the
 *           same area of the screen. DMS answers the screen and the area on it.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenAreaOfDisplayAreaTest, AnswersTheSameAreaForAScreenThatShowsTheDisplayAsItIs, TestSize.Level1)
{
    const DMRect displayArea{ 10, 20, 100, 200 };
    ScreenId screenId = SCREEN_ID_INVALID;
    DMRect screenArea;

    EXPECT_EQ(Dms().GetScreenAreaOfDisplayArea(BUILT_IN_SCREEN_ID, displayArea, screenId, screenArea), DMError::DM_OK);

    EXPECT_EQ(screenId, BUILT_IN_SCREEN_ID);
    EXPECT_EQ(screenArea, displayArea);
}

/**
 * @tc.name: MapsTheAreaByItsPlaceInTheDisplay
 * @tc.desc: A display that is turned takes another part of the screen than before. DMS maps an area
 *           of the display onto the screen by the part of the display that it covers: the area
 *           keeps its place relative to the edges of the display.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenAreaOfDisplayAreaTest, MapsTheAreaByItsPlaceInTheDisplay, TestSize.Level1)
{
    // Turns the display by 90 degrees, as the SceneBoard does. The screen keeps its size.
    ScreenDirectionInfo direction;
    direction.notifyRotation_ = 90;
    direction.screenRotation_ = 90;
    direction.rotation_ = 90;
    direction.phyRotation_ = 90;
    Dms().UpdateScreenDirectionInfo(BUILT_IN_SCREEN_ID, direction, ScreenPropertyChangeType::ROTATION_BEGIN, RRect{});
    ASSERT_EQ(Dms().GetDisplayInfoById(BUILT_IN_SCREEN_ID)->GetRotation(), Rotation::ROTATION_90);

    ScreenId screenId = SCREEN_ID_INVALID;
    DMRect screenArea;
    EXPECT_EQ(Dms().GetScreenAreaOfDisplayArea(BUILT_IN_SCREEN_ID, DMRect{ 10, 20, 100, 200 }, screenId, screenArea),
        DMError::DM_OK);

    // The display is 2832 wide and 1316 high while it is turned, and the screen is 1316 wide and
    // 2832 high. The area starts at the left edge of the display and covers a strip of its height.
    EXPECT_EQ(screenId, BUILT_IN_SCREEN_ID);
    EXPECT_NEAR(screenArea.posX_, 9, 1);
    EXPECT_NEAR(screenArea.posY_, 2595, 1);
    EXPECT_NEAR(screenArea.width_, 92, 1);
    EXPECT_NEAR(screenArea.height_, 215, 1);
}

/**
 * @tc.name: AnswersAnErrorForAnAreaOutsideOfTheDisplay
 * @tc.desc: DMS answers DM_ERROR_INVALID_PARAM when the area is not inside the display.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenAreaOfDisplayAreaTest, AnswersAnErrorForAnAreaOutsideOfTheDisplay, TestSize.Level1)
{
    ScreenId screenId = SCREEN_ID_INVALID;
    DMRect screenArea;

    EXPECT_EQ(Dms().GetScreenAreaOfDisplayArea(BUILT_IN_SCREEN_ID, DMRect{ DISPLAY_WIDTH, 0, 100, 200 }, screenId,
        screenArea), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(screenId, SCREEN_ID_INVALID);
}

/**
 * @tc.name: AnswersAnErrorForADisplayThatDoesNotExist
 * @tc.desc: DMS answers DM_ERROR_NULLPTR for a display that does not exist.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenAreaOfDisplayAreaTest, AnswersAnErrorForADisplayThatDoesNotExist, TestSize.Level1)
{
    ScreenId screenId = BUILT_IN_SCREEN_ID;
    DMRect screenArea{ 10, 20, 100, 200 };

    EXPECT_EQ(Dms().GetScreenAreaOfDisplayArea(UNKNOWN_DISPLAY, DMRect{ 10, 20, 100, 200 }, screenId, screenArea),
        DMError::DM_ERROR_NULLPTR);
    EXPECT_EQ(screenId, BUILT_IN_SCREEN_ID);
    EXPECT_EQ(screenArea, DMRect({ 10, 20, 100, 200 }));
}

/**
 * @tc.name: AnswersNotSystemAppToAClientThatIsNotASystemApplication
 * @tc.desc: Only a system application or the shell tool may ask for the part of the screen that an
 *           area of a display covers. DMS answers DM_ERROR_NOT_SYSTEM_APP to another client.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenAreaOfDisplayAreaTest, AnswersNotSystemAppToAClientThatIsNotASystemApplication, TestSize.Level1)
{
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    ScreenId screenId = SCREEN_ID_INVALID;
    DMRect screenArea;
    EXPECT_EQ(Dms().GetScreenAreaOfDisplayArea(BUILT_IN_SCREEN_ID, DMRect{ 10, 20, 100, 200 }, screenId, screenArea),
        DMError::DM_ERROR_NOT_SYSTEM_APP);
}

// GetAvailableArea(): the area of a display that is left for the windows.
class AvailableAreaQueryTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersTheWholeDisplayWhileTheSceneBoardReportedNoArea
 * @tc.desc: The SceneBoard told DMS no area for the windows. DMS answers the whole display.
 * @tc.type: FUNC
 */
HWTEST_F(AvailableAreaQueryTest, AnswersTheWholeDisplayWhileTheSceneBoardReportedNoArea, TestSize.Level1)
{
    DMRect area;

    EXPECT_EQ(Dms().GetAvailableArea(BUILT_IN_SCREEN_ID, area), DMError::DM_OK);
    EXPECT_EQ(area, DMRect({ 0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT }));
}

/**
 * @tc.name: AnswersTheAreaThatTheSceneBoardReported
 * @tc.desc: DMS answers the area that the SceneBoard reported for the display.
 * @tc.type: FUNC
 */
HWTEST_F(AvailableAreaQueryTest, AnswersTheAreaThatTheSceneBoardReported, TestSize.Level1)
{
    const DMRect reportedArea{ 0, 10, 1200, 2000 };
    Dms().UpdateAvailableArea(BUILT_IN_SCREEN_ID, reportedArea);
    DMRect area;

    EXPECT_EQ(Dms().GetAvailableArea(BUILT_IN_SCREEN_ID, area), DMError::DM_OK);
    EXPECT_EQ(area, reportedArea);
}

/**
 * @tc.name: AnswersAnErrorForADisplayThatDoesNotExist
 * @tc.desc: DMS answers DM_ERROR_NULLPTR for a display that does not exist.
 * @tc.type: FUNC
 */
HWTEST_F(AvailableAreaQueryTest, AnswersAnErrorForADisplayThatDoesNotExist, TestSize.Level1)
{
    DMRect area;
    EXPECT_EQ(Dms().GetAvailableArea(UNKNOWN_DISPLAY, area), DMError::DM_ERROR_NULLPTR);
}

// GetCutoutInfo(): the cutouts of the screen, such as the hole for the camera.
class CutoutInfoTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersACutoutInformationWithNoCutout
 * @tc.desc: The screen of the phone of these tests has no cutout. DMS answers an information that
 *           names no cutout.
 * @tc.type: FUNC
 */
HWTEST_F(CutoutInfoTest, AnswersACutoutInformationWithNoCutout, TestSize.Level1)
{
    const sptr<CutoutInfo> cutout = Dms().GetCutoutInfo(BUILT_IN_SCREEN_ID);

    ASSERT_NE(cutout, nullptr);
    EXPECT_TRUE(cutout->GetBoundingRects().empty());
}

/**
 * @tc.name: AnswersNothingForADisplayThatDoesNotExist
 * @tc.desc: DMS answers no cutout information for a display that does not exist.
 * @tc.type: FUNC
 */
HWTEST_F(CutoutInfoTest, AnswersNothingForADisplayThatDoesNotExist, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetCutoutInfo(UNKNOWN_DISPLAY), nullptr);
}

/**
 * @tc.name: AnswersACutoutInformationForASizeAndARotation
 * @tc.desc: A client can ask for the cutouts for the size and the rotation of a display of its
 *           own. DMS answers an information.
 * @tc.type: FUNC
 */
HWTEST_F(CutoutInfoTest, AnswersACutoutInformationForASizeAndARotation, TestSize.Level1)
{
    const sptr<CutoutInfo> cutout =
        Dms().GetCutoutInfo(BUILT_IN_SCREEN_ID, DISPLAY_WIDTH, DISPLAY_HEIGHT, Rotation::ROTATION_0);

    ASSERT_NE(cutout, nullptr);
    EXPECT_TRUE(cutout->GetBoundingRects().empty());
}

/**
 * @tc.name: AnswersNothingForASizeAndARotationOfADisplayThatDoesNotExist
 * @tc.desc: DMS answers no cutout information for a display that does not exist, also when the
 *           client names the size and the rotation of the display.
 * @tc.type: FUNC
 */
HWTEST_F(CutoutInfoTest, AnswersNothingForASizeAndARotationOfADisplayThatDoesNotExist, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetCutoutInfo(UNKNOWN_DISPLAY, DISPLAY_WIDTH, DISPLAY_HEIGHT, Rotation::ROTATION_0), nullptr);
}

// GetRoundedCorner(): the radius of the rounded corners of the screen.
class RoundedCornerTest : public DmsHostTestBase {};

/**
 * @tc.name: LeavesTheRadiusAsItIsForAScreenWithoutRoundedCorners
 * @tc.desc: The device of these tests has no radius for the corners of its screens in its
 *           configuration. DMS answers DM_OK and leaves the radius as the client passed it.
 * @tc.type: FUNC
 */
HWTEST_F(RoundedCornerTest, LeavesTheRadiusAsItIsForAScreenWithoutRoundedCorners, TestSize.Level1)
{
    int radius = 0;
    EXPECT_EQ(Dms().GetRoundedCorner(BUILT_IN_SCREEN_ID, radius), DMError::DM_OK);
    EXPECT_EQ(radius, 0);

    radius = 30;
    EXPECT_EQ(Dms().GetRoundedCorner(BUILT_IN_SCREEN_ID, radius), DMError::DM_OK);
    EXPECT_EQ(radius, 30);
}

/**
 * @tc.name: AnswersAnErrorForADisplayThatDoesNotExist
 * @tc.desc: DMS answers DM_ERROR_DEVICE_NOT_SUPPORT for a display that does not exist.
 * @tc.type: FUNC
 */
HWTEST_F(RoundedCornerTest, AnswersAnErrorForADisplayThatDoesNotExist, TestSize.Level1)
{
    int radius = 0;
    EXPECT_EQ(Dms().GetRoundedCorner(UNKNOWN_DISPLAY, radius), DMError::DM_ERROR_DEVICE_NOT_SUPPORT);
}

// GetDensityInCurResolution(): the density that a screen has in its current resolution.
class DensityInResolutionTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersTheDensityThatTheDisplayInformationNames
 * @tc.desc: DMS answers the same density for the screen as the information of its display names.
 * @tc.type: FUNC
 */
HWTEST_F(DensityInResolutionTest, AnswersTheDensityThatTheDisplayInformationNames, TestSize.Level1)
{
    const float densityOfTheDisplay = Dms().GetDisplayInfoById(BUILT_IN_SCREEN_ID)->GetDensityInCurResolution();
    float density = -1.0f;

    EXPECT_EQ(Dms().GetDensityInCurResolution(BUILT_IN_SCREEN_ID, density), DMError::DM_OK);
    EXPECT_EQ(density, densityOfTheDisplay);
}

/**
 * @tc.name: AnswersAnErrorForAScreenThatDoesNotExist
 * @tc.desc: DMS answers DM_ERROR_NULLPTR for a screen that does not exist, and leaves the density
 *           as the client passed it.
 * @tc.type: FUNC
 */
HWTEST_F(DensityInResolutionTest, AnswersAnErrorForAScreenThatDoesNotExist, TestSize.Level1)
{
    float density = -1.0f;
    EXPECT_EQ(Dms().GetDensityInCurResolution(UNKNOWN_SCREEN, density), DMError::DM_ERROR_NULLPTR);
    EXPECT_EQ(density, -1.0f);
}
// GetBrightnessInfo(): how bright the bright parts of a display can be in HDR, and how bright the
// display is.
class BrightnessInfoTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersWhatRenderServiceSaysAboutTheScreen
 * @tc.desc: DMS asks RenderService about the screen of the display and answers what RenderService
 *           says.
 * @tc.type: FUNC
 */
HWTEST_F(BrightnessInfoTest, AnswersWhatRenderServiceSaysAboutTheScreen, TestSize.Level1)
{
    RsStub::Instance().brightnessInfo = { 2.5f, 4.0f, 800.0f, 0.75f };
    ScreenBrightnessInfo info;

    EXPECT_EQ(Dms().GetBrightnessInfo(BUILT_IN_SCREEN_ID, info), DMError::DM_OK);

    EXPECT_FLOAT_EQ(info.currentHeadroom, 2.5f);
    EXPECT_FLOAT_EQ(info.maxHeadroom, 4.0f);
    EXPECT_FLOAT_EQ(info.sdrNits, 800.0f);
    EXPECT_FLOAT_EQ(info.brightnessPosition, 0.75f);
    EXPECT_THAT(RenderServiceCalls("GetBrightnessInfo"), ElementsAre("0:0"));
}

/**
 * @tc.name: AnswersAnErrorWhenRenderServiceFails
 * @tc.desc: DMS answers DM_ERROR_ILLEGAL_PARAM when RenderService fails to answer.
 * @tc.type: FUNC
 */
HWTEST_F(BrightnessInfoTest, AnswersAnErrorWhenRenderServiceFails, TestSize.Level1)
{
    RsStub::Instance().SetResult("GetBrightnessInfo", 1);
    ScreenBrightnessInfo info;

    EXPECT_EQ(Dms().GetBrightnessInfo(BUILT_IN_SCREEN_ID, info), DMError::DM_ERROR_ILLEGAL_PARAM);
}

/**
 * @tc.name: AnswersAnErrorForADisplayThatDoesNotExist
 * @tc.desc: DMS answers DM_ERROR_ILLEGAL_PARAM for a display that does not exist, and asks
 *           RenderService nothing.
 * @tc.type: FUNC
 */
HWTEST_F(BrightnessInfoTest, AnswersAnErrorForADisplayThatDoesNotExist, TestSize.Level1)
{
    ScreenBrightnessInfo info;

    EXPECT_EQ(Dms().GetBrightnessInfo(UNKNOWN_DISPLAY, info), DMError::DM_ERROR_ILLEGAL_PARAM);
    EXPECT_TRUE(RenderServiceCalls("GetBrightnessInfo").empty());
}
} // namespace OHOS::Rosen
