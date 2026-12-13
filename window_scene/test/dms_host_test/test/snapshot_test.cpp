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
 * The requests about taking a picture of what a display shows.
 *
 * A system application may take a picture when it holds the permission to capture the screen,
 * which is what the screen shot of a device and a screen recorder hold. An application that the
 * user allowed to take a picture of the screen may take one with the request for applications,
 * GetScreenCapture(), and names the windows that it leaves out.
 *
 * DMS asks RenderService for the picture. On the device RenderService answers later from another
 * thread; the replacement of RenderService answers in the call, so the tests do not wait.
 *
 * After a picture was taken DMS tells the SceneBoard, and tells the clients that registered a
 * listener for it. IsCaptured() answers whether a display is being shown to another device or
 * application continuously.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <vector>

#include "caller_identity.h"
#include "dms_host_test_base.h"
#include "graphic_2d/rs_stub.h"
#include "ipc/ipc_object_stub.h"
#include "stub_reset.h"
#include "virtual_screen_fixture.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::BUILT_IN_SCREEN_ID;
using DmsHostTest::CAPTURE_SCREEN_PERMISSION;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DEFAULT_CALLER_UID;
using DmsHostTest::DmsHostTestBase;
using DmsHostTest::FIRST_VIRTUAL_SCREEN_ID;
using DmsHostTest::RsStub;
using DmsHostTest::VirtualScreenOptionOf;
using DmsHostTest::VirtualScreenTestBase;

namespace {
// A display that does not exist on the device.
constexpr DisplayId UNKNOWN_DISPLAY = 50;

// The permission that the user gives an application to take a picture of the screen, and the one
// to record it.
const std::string CAPTURE_BY_USER_PERMISSION = "ohos.permission.CUSTOM_SCREEN_CAPTURE";
const std::string RECORD_BY_USER_PERMISSION = "ohos.permission.CUSTOM_SCREEN_RECORDING";

// The code with which the tests start when DMS may leave the code as the client passed it: a
// value that DMS never answers, so that a test sees whether DMS set the code.
constexpr DmErrorCode NO_ANSWER_YET = static_cast<DmErrorCode>(-1);

// What DMS last asked RenderService: the calls with the given name, each as
// "<screenId>:<arg0>:<arg1>".
std::vector<std::string> RenderServiceCalls(const char* method)
{
    std::vector<std::string> calls;
    for (const RsStub::Call& call : RsStub::Instance().Calls(method)) {
        calls.push_back(std::to_string(call.screenId) + ":" + std::to_string(call.arg0) + ":" +
            std::to_string(call.arg1));
    }
    return calls;
}

// The information about a picture that says which display it shows.
MATCHER_P(ShowsDisplay, displayId, "shows the display " + std::to_string(displayId))
{
    return arg != nullptr && arg->GetDisplayId() == displayId;
}

// A capture request for the given display, which tells the SceneBoard about the picture.
CaptureOption CaptureOf(DisplayId displayId)
{
    CaptureOption option;
    option.displayId_ = displayId;
    return option;
}
} // namespace

// GetDisplaySnapshot(): a picture of what a display shows, for a system application.
class DisplaySnapshotTest : public VirtualScreenTestBase {};

/**
 * @tc.name: AnswersAPictureOfTheDisplay
 * @tc.desc: DMS asks RenderService for a picture of the screen of the display, without HDR and
 *           without DMA, and answers the picture.
 * @tc.type: FUNC
 */
HWTEST_F(DisplaySnapshotTest, AnswersAPictureOfTheDisplay, TestSize.Level1)
{
    DmErrorCode errorCode = NO_ANSWER_YET;

    EXPECT_NE(Dms().GetDisplaySnapshot(BUILT_IN_SCREEN_ID, &errorCode), nullptr);

    EXPECT_THAT(RenderServiceCalls("TakeSurfaceCapture"), ElementsAre("0:0:0"));
}

/**
 * @tc.name: AnswersAPictureTakenWithDma
 * @tc.desc: A client can ask for a picture that RenderService takes with DMA. DMS passes it on.
 * @tc.type: FUNC
 */
HWTEST_F(DisplaySnapshotTest, AnswersAPictureTakenWithDma, TestSize.Level1)
{
    EXPECT_NE(Dms().GetDisplaySnapshot(BUILT_IN_SCREEN_ID, nullptr, true, false), nullptr);

    EXPECT_THAT(RenderServiceCalls("TakeSurfaceCapture"), ElementsAre("0:0:1"));
}

/**
 * @tc.name: AnswersNoPictureWhenRenderServiceDoesNotTakeIt
 * @tc.desc: When RenderService does not take the picture, DMS answers no picture.
 * @tc.type: FUNC
 */
HWTEST_F(DisplaySnapshotTest, AnswersNoPictureWhenRenderServiceDoesNotTakeIt, TestSize.Level1)
{
    RsStub::Instance().SetResult("TakeSurfaceCapture", 0);

    EXPECT_EQ(Dms().GetDisplaySnapshot(BUILT_IN_SCREEN_ID), nullptr);
}

/**
 * @tc.name: AnswersNoPictureForADisplayThatDoesNotExist
 * @tc.desc: DMS answers no picture for a display that does not exist, and asks RenderService
 *           nothing.
 * @tc.type: FUNC
 */
HWTEST_F(DisplaySnapshotTest, AnswersNoPictureForADisplayThatDoesNotExist, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetDisplaySnapshot(UNKNOWN_DISPLAY), nullptr);

    EXPECT_TRUE(RenderServiceCalls("TakeSurfaceCapture").empty());
}

/**
 * @tc.name: TellsTheSceneBoardAndTheListenersAboutThePicture
 * @tc.desc: After a picture was taken DMS tells the SceneBoard which display it shows, tells the
 *           clients that registered a listener for pictures, and tells the clients that registered
 *           a listener for captures that the screen is being captured.
 * @tc.type: FUNC
 */
HWTEST_F(DisplaySnapshotTest, TellsTheSceneBoardAndTheListenersAboutThePicture, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnScreenshot(BUILT_IN_SCREEN_ID)).Times(1);
    EXPECT_CALL(DisplayAgent(), OnScreenshot(ShowsDisplay(BUILT_IN_SCREEN_ID))).Times(1);
    EXPECT_CALL(DisplayAgent(), NotifyCaptureStatusChanged(true)).Times(1);

    EXPECT_NE(Dms().GetDisplaySnapshot(BUILT_IN_SCREEN_ID), nullptr);
}

// The requests about pictures from a client that may not take them.
class SnapshotWithoutPermissionTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersNoPermissionToASystemApplicationThatMayNotCaptureTheScreen
 * @tc.desc: A system application that does not hold the permission to capture the screen may not
 *           take a picture. DMS answers DM_ERROR_NO_PERMISSION and no picture.
 * @tc.type: FUNC
 */
HWTEST_F(SnapshotWithoutPermissionTest, AnswersNoPermissionToASystemApplicationThatMayNotCaptureTheScreen,
    TestSize.Level1)
{
    DmErrorCode errorCode = NO_ANSWER_YET;

    EXPECT_EQ(Dms().GetDisplaySnapshot(BUILT_IN_SCREEN_ID, &errorCode), nullptr);
    EXPECT_EQ(errorCode, DmErrorCode::DM_ERROR_NO_PERMISSION);
    EXPECT_TRUE(RenderServiceCalls("TakeSurfaceCapture").empty());
}

/**
 * @tc.name: AnswersNotSystemAppToAnApplicationThatIsNotASystemApplication
 * @tc.desc: An application that is not a system application and that the user did not allow to
 *           take pictures may not take one. DMS answers DM_ERROR_NOT_SYSTEM_APP.
 * @tc.type: FUNC
 */
HWTEST_F(SnapshotWithoutPermissionTest, AnswersNotSystemAppToAnApplicationThatIsNotASystemApplication,
    TestSize.Level1)
{
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    DmErrorCode errorCode = NO_ANSWER_YET;

    EXPECT_EQ(Dms().GetDisplaySnapshot(BUILT_IN_SCREEN_ID, &errorCode), nullptr);
    EXPECT_EQ(errorCode, DmErrorCode::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: TakesAPictureForAnApplicationThatTheUserAllowedToTakePictures
 * @tc.desc: An application that the user allowed to take pictures of the screen may take one,
 *           although it is not a system application.
 * @tc.type: FUNC
 */
HWTEST_F(SnapshotWithoutPermissionTest, TakesAPictureForAnApplicationThatTheUserAllowedToTakePictures,
    TestSize.Level1)
{
    const CallerScope appAllowedByUser(CallerKind::NON_SYSTEM_APP, { CAPTURE_BY_USER_PERMISSION });
    DmErrorCode errorCode = NO_ANSWER_YET;

    EXPECT_NE(Dms().GetDisplaySnapshot(BUILT_IN_SCREEN_ID, &errorCode), nullptr);
    EXPECT_THAT(RenderServiceCalls("TakeSurfaceCapture"), ElementsAre("0:0:0"));
}

// GetDisplayHDRSnapshot(): a picture of what a display shows with its very bright parts, as two
// pictures.
class DisplayHdrSnapshotTest : public VirtualScreenTestBase {};

/**
 * @tc.name: AnswersTwoPicturesOfTheDisplay
 * @tc.desc: DMS asks RenderService for a picture with HDR and answers two pictures: the one with
 *           the usual brightness and the one with the very bright parts.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayHdrSnapshotTest, AnswersTwoPicturesOfTheDisplay, TestSize.Level1)
{
    DmErrorCode errorCode = NO_ANSWER_YET;

    const std::vector<std::shared_ptr<Media::PixelMap>> pictures = Dms().GetDisplayHDRSnapshot(
        BUILT_IN_SCREEN_ID, errorCode);

    ASSERT_EQ(pictures.size(), 2u);
    EXPECT_NE(pictures[0], nullptr);
    EXPECT_NE(pictures[1], nullptr);
    EXPECT_THAT(RenderServiceCalls("TakeSurfaceCapture"), ElementsAre("0:1:0"));
}

/**
 * @tc.name: AnswersNoPicturesWhenRenderServiceDoesNotTakeThem
 * @tc.desc: When RenderService does not take the picture, DMS answers two empty pictures.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayHdrSnapshotTest, AnswersNoPicturesWhenRenderServiceDoesNotTakeThem, TestSize.Level1)
{
    RsStub::Instance().SetResult("TakeSurfaceCapture", 0);
    DmErrorCode errorCode = NO_ANSWER_YET;

    const std::vector<std::shared_ptr<Media::PixelMap>> pictures = Dms().GetDisplayHDRSnapshot(
        BUILT_IN_SCREEN_ID, errorCode);

    ASSERT_EQ(pictures.size(), 2u);
    EXPECT_EQ(pictures[0], nullptr);
    EXPECT_EQ(pictures[1], nullptr);
}

/**
 * @tc.name: AnswersNoPermissionToASystemApplicationThatMayNotCaptureTheScreen
 * @tc.desc: A system application that holds neither the permission to capture the screen nor the
 *           one to record it may not take a picture with HDR. DMS answers DM_ERROR_NO_PERMISSION
 *           and two empty pictures.
 * @tc.type: FUNC
 */
HWTEST_F(SnapshotWithoutPermissionTest, AnswersNoPermissionToASystemApplicationThatMayNotCaptureTheScreenForHdr,
    TestSize.Level1)
{
    DmErrorCode errorCode = NO_ANSWER_YET;

    const std::vector<std::shared_ptr<Media::PixelMap>> pictures = Dms().GetDisplayHDRSnapshot(
        BUILT_IN_SCREEN_ID, errorCode);

    EXPECT_EQ(errorCode, DmErrorCode::DM_ERROR_NO_PERMISSION);
    EXPECT_THAT(pictures, ElementsAre(IsNull(), IsNull()));
}

// GetDisplaySnapshotWithOption(): a picture of a display that the client describes.
class DisplaySnapshotWithOptionTest : public VirtualScreenTestBase {};

/**
 * @tc.name: TakesThePictureWithDmaAndTheScaleAndThePartOfTheScreenThatTheClientNamed
 * @tc.desc: The client names a part of the display and the scale of the picture. DMS maps the part
 *           onto the screen and asks RenderService for a picture of it with DMA.
 * @tc.type: FUNC
 */
HWTEST_F(DisplaySnapshotWithOptionTest, TakesThePictureWithDmaAndTheScaleAndThePartOfTheScreenThatTheClientNamed,
    TestSize.Level1)
{
    CaptureOption option = CaptureOf(BUILT_IN_SCREEN_ID);
    option.rect = DMRect{ 10, 20, 100, 200 };
    option.scaleX_ = 0.5f;
    option.scaleY_ = 0.25f;

    EXPECT_NE(Dms().GetDisplaySnapshotWithOption(option), nullptr);

    const std::vector<RsStub::Call> captures = RsStub::Instance().Calls("TakeSurfaceCapture");
    ASSERT_EQ(captures.size(), 1u);
    EXPECT_EQ(captures[0].screenId, BUILT_IN_SCREEN_ID);
    EXPECT_EQ(captures[0].arg1, 1);
    // The part of the screen is as large as the part of the display, which shows as it is.
    EXPECT_EQ(captures[0].text, "0.500000,0.250000,10.000000,20.000000,110.000000,220.000000");
}

/**
 * @tc.name: LeavesOutTheSurfacesThatTheClientNamed
 * @tc.desc: The client names the surfaces of the windows that the picture leaves out. DMS passes
 *           them to RenderService.
 * @tc.type: FUNC
 */
HWTEST_F(DisplaySnapshotWithOptionTest, LeavesOutTheSurfacesThatTheClientNamed, TestSize.Level1)
{
    CaptureOption option = CaptureOf(BUILT_IN_SCREEN_ID);
    option.surfaceNodesList_ = { 1001, 1002 };

    EXPECT_NE(Dms().GetDisplaySnapshotWithOption(option), nullptr);

    EXPECT_THAT(RsStub::Instance().Calls("TakeSurfaceCapture")[0].ids, ElementsAre(1001, 1002));
}

/**
 * @tc.name: TellsTheSceneBoardAndTheListenersAboutThePictureByDefault
 * @tc.desc: A capture request does not say that the client wants no report. DMS tells the
 *           SceneBoard and the listeners about the picture, as it does for GetDisplaySnapshot().
 * @tc.type: FUNC
 */
HWTEST_F(DisplaySnapshotWithOptionTest, TellsTheSceneBoardAndTheListenersAboutThePictureByDefault, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnScreenshot(BUILT_IN_SCREEN_ID)).Times(1);
    EXPECT_CALL(DisplayAgent(), NotifyCaptureStatusChanged(true)).Times(1);

    EXPECT_NE(Dms().GetDisplaySnapshotWithOption(CaptureOf(BUILT_IN_SCREEN_ID)), nullptr);
}

/**
 * @tc.name: TellsNobodyAboutThePictureWhenTheClientDoesNotWantIt
 * @tc.desc: A client can ask DMS not to report the picture. DMS takes the picture and tells the
 *           SceneBoard and the listeners nothing.
 * @tc.type: FUNC
 */
HWTEST_F(DisplaySnapshotWithOptionTest, TellsNobodyAboutThePictureWhenTheClientDoesNotWantIt, TestSize.Level1)
{
    CaptureOption option = CaptureOf(BUILT_IN_SCREEN_ID);
    option.isNeedNotify_ = false;
    EXPECT_CALL(SceneBoardClient(), OnScreenshot(_)).Times(0);
    EXPECT_CALL(DisplayAgent(), NotifyCaptureStatusChanged(_)).Times(0);

    EXPECT_NE(Dms().GetDisplaySnapshotWithOption(option), nullptr);
    EXPECT_THAT(RenderServiceCalls("TakeSurfaceCapture"), ElementsAre("0:0:1"));
}

/**
 * @tc.name: AnswersNoPermissionToASystemAbilityWithoutThePermissionToCaptureTheScreen
 * @tc.desc: A system ability may ask for a picture with an option, but it needs the permission to
 *           capture the screen like a system application. DMS answers DM_ERROR_NO_PERMISSION to one
 *           that does not hold it.
 * @tc.type: FUNC
 */
HWTEST_F(SnapshotWithoutPermissionTest, AnswersNoPermissionToASystemAbilityWithoutThePermissionToCaptureTheScreen,
    TestSize.Level1)
{
    const CallerScope systemAbility(CallerKind::NATIVE_PROCESS);
    DmErrorCode errorCode = NO_ANSWER_YET;

    EXPECT_EQ(Dms().GetDisplaySnapshotWithOption(CaptureOf(BUILT_IN_SCREEN_ID), &errorCode), nullptr);
    EXPECT_EQ(errorCode, DmErrorCode::DM_ERROR_NO_PERMISSION);
}

/**
 * @tc.name: AnswersNotSystemAppToAnApplicationThatIsNotASystemApplication
 * @tc.desc: An application that is not a system application may not ask for a picture with an
 *           option. DMS answers DM_ERROR_NOT_SYSTEM_APP.
 * @tc.type: FUNC
 */
HWTEST_F(SnapshotWithoutPermissionTest, AnswersNotSystemAppToAnApplicationThatIsNotASystemApplicationForAnOption,
    TestSize.Level1)
{
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    DmErrorCode errorCode = NO_ANSWER_YET;

    EXPECT_EQ(Dms().GetDisplaySnapshotWithOption(CaptureOf(BUILT_IN_SCREEN_ID), &errorCode), nullptr);
    EXPECT_EQ(errorCode, DmErrorCode::DM_ERROR_NOT_SYSTEM_APP);
}

// GetDisplayHDRSnapshotWithOption(): two pictures of a display that the client describes.
class DisplayHdrSnapshotWithOptionTest : public VirtualScreenTestBase {};

/**
 * @tc.name: AnswersTwoPicturesOfTheDisplay
 * @tc.desc: DMS asks RenderService for a picture with HDR and answers two pictures.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayHdrSnapshotWithOptionTest, AnswersTwoPicturesOfTheDisplay, TestSize.Level1)
{
    DmErrorCode errorCode = NO_ANSWER_YET;

    const std::vector<std::shared_ptr<Media::PixelMap>> pictures = Dms().GetDisplayHDRSnapshotWithOption(
        CaptureOf(BUILT_IN_SCREEN_ID), errorCode);

    ASSERT_EQ(pictures.size(), 2u);
    EXPECT_NE(pictures[0], nullptr);
    EXPECT_NE(pictures[1], nullptr);
    EXPECT_THAT(RenderServiceCalls("TakeSurfaceCapture"), ElementsAre("0:1:1"));
}

/**
 * @tc.name: TellsTheSceneBoardNothingWhenTheClientDoesNotWantIt
 * @tc.desc: A client can ask DMS not to report the pictures. DMS takes them and tells the
 *           SceneBoard nothing.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayHdrSnapshotWithOptionTest, TellsTheSceneBoardNothingWhenTheClientDoesNotWantIt, TestSize.Level1)
{
    CaptureOption option = CaptureOf(BUILT_IN_SCREEN_ID);
    option.isNeedNotify_ = false;
    EXPECT_CALL(SceneBoardClient(), OnScreenshot(_)).Times(0);
    DmErrorCode errorCode = NO_ANSWER_YET;

    const std::vector<std::shared_ptr<Media::PixelMap>> pictures = Dms().GetDisplayHDRSnapshotWithOption(
        option, errorCode);

    EXPECT_EQ(pictures.size(), 2u);
    EXPECT_NE(pictures[0], nullptr);
}

/**
 * @tc.name: AnswersNoPermissionToASystemApplicationThatMayNotCaptureTheScreen
 * @tc.desc: A system application that holds neither the permission to capture the screen nor the
 *           one to record it gets DM_ERROR_NO_PERMISSION and two empty pictures.
 * @tc.type: FUNC
 */
HWTEST_F(SnapshotWithoutPermissionTest, AnswersNoPermissionToASystemApplicationThatMayNotCaptureTheScreenForHdrOption,
    TestSize.Level1)
{
    DmErrorCode errorCode = NO_ANSWER_YET;

    const std::vector<std::shared_ptr<Media::PixelMap>> pictures = Dms().GetDisplayHDRSnapshotWithOption(
        CaptureOf(BUILT_IN_SCREEN_ID), errorCode);

    EXPECT_EQ(errorCode, DmErrorCode::DM_ERROR_NO_PERMISSION);
    EXPECT_THAT(pictures, ElementsAre(IsNull(), IsNull()));
}

// GetScreenCapture(): a picture of a display for an application that the user allowed to take
// pictures.
class ScreenCaptureTest : public DmsHostTestBase {
protected:
    // The application that the user allowed to take pictures of the screen.
    static CallerScope ApplicationAllowedByUser()
    {
        return CallerScope(CallerKind::NON_SYSTEM_APP, { CAPTURE_BY_USER_PERMISSION });
    }
};

/**
 * @tc.name: AnswersAPictureAndTellsTheSceneBoardWhoTookIt
 * @tc.desc: DMS answers the picture and DM_OK. It tells the SceneBoard which application took the
 *           picture, with the permissions that allowed it, so that the SceneBoard can show it.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenCaptureTest, AnswersAPictureAndTellsTheSceneBoardWhoTookIt, TestSize.Level1)
{
    const CallerScope appAllowedByUser = ApplicationAllowedByUser();
    const int32_t uidOfTheApplication = DEFAULT_CALLER_UID + 1;
    EXPECT_CALL(SceneBoardClient(), ScreenCaptureNotify(BUILT_IN_SCREEN_ID, uidOfTheApplication, _,
        appAllowedByUser.TokenId(), ElementsAre(CAPTURE_BY_USER_PERMISSION, RECORD_BY_USER_PERMISSION))).Times(1);
    EXPECT_CALL(DisplayAgent(), NotifyCaptureStatusChanged(true)).Times(1);
    // The request takes DM_OK on entry, which is what the stub of the interface passes.
    DmErrorCode errorCode = DmErrorCode::DM_OK;

    EXPECT_NE(Dms().GetScreenCapture(CaptureOf(BUILT_IN_SCREEN_ID), &errorCode), nullptr);
    EXPECT_EQ(errorCode, DmErrorCode::DM_OK);
}

/**
 * @tc.name: LeavesOutTheSurfacesOfTheWindowsThatTheClientNamed
 * @tc.desc: The client names the windows that the picture leaves out. DMS asks the SceneBoard for
 *           the surfaces of these windows and passes them to RenderService.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenCaptureTest, LeavesOutTheSurfacesOfTheWindowsThatTheClientNamed, TestSize.Level1)
{
    const CallerScope appAllowedByUser = ApplicationAllowedByUser();
    CaptureOption option = CaptureOf(BUILT_IN_SCREEN_ID);
    option.blackWindowIdList_ = { 77 };
    EXPECT_CALL(SceneBoardClient(), OnGetSurfaceNodeIdsFromMissionIdsChanged(ElementsAre(uint64_t{ 77 }), _, _, _))
        .WillOnce(SetArgReferee<1>(std::vector<uint64_t>{ 1001 }));
    DmErrorCode errorCode = DmErrorCode::DM_OK;

    EXPECT_NE(Dms().GetScreenCapture(option, &errorCode), nullptr);

    EXPECT_EQ(errorCode, DmErrorCode::DM_OK);
    EXPECT_THAT(RsStub::Instance().Calls("TakeSurfaceCapture")[0].ids, ElementsAre(1001));
}

/**
 * @tc.name: AnswersAnErrorWhenTheSceneBoardKnowsNoSurfaceForAWindow
 * @tc.desc: The SceneBoard finds no surface for a window that the client named. DMS answers
 *           DM_ERROR_INVALID_PARAM and takes no picture.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenCaptureTest, AnswersAnErrorWhenTheSceneBoardKnowsNoSurfaceForAWindow, TestSize.Level1)
{
    const CallerScope appAllowedByUser = ApplicationAllowedByUser();
    CaptureOption option = CaptureOf(BUILT_IN_SCREEN_ID);
    option.blackWindowIdList_ = { 77 };
    // The SceneBoard answers no surface, which is what it does when it does not know the window.
    EXPECT_CALL(SceneBoardClient(), OnGetSurfaceNodeIdsFromMissionIdsChanged(_, _, _, _)).Times(1);
    DmErrorCode errorCode = NO_ANSWER_YET;

    EXPECT_EQ(Dms().GetScreenCapture(option, &errorCode), nullptr);
    EXPECT_EQ(errorCode, DmErrorCode::DM_ERROR_INVALID_PARAM);
    EXPECT_TRUE(RenderServiceCalls("TakeSurfaceCapture").empty());
}

/**
 * @tc.name: AnswersNoPermissionToAClientThatTheUserDidNotAllowToTakePictures
 * @tc.desc: A system application that holds neither permission of an application that the user
 *           allowed may not take a picture with this request. DMS answers DM_ERROR_NO_PERMISSION.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenCaptureTest, AnswersNoPermissionToAClientThatTheUserDidNotAllowToTakePictures, TestSize.Level1)
{
    DmErrorCode errorCode = NO_ANSWER_YET;

    EXPECT_EQ(Dms().GetScreenCapture(CaptureOf(BUILT_IN_SCREEN_ID), &errorCode), nullptr);
    EXPECT_EQ(errorCode, DmErrorCode::DM_ERROR_NO_PERMISSION);
}

/**
 * @tc.name: AnswersInvalidParamWhenTheClientNamesNoDisplay
 * @tc.desc: DMS answers DM_ERROR_INVALID_PARAM when the client names no display.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenCaptureTest, AnswersInvalidParamWhenTheClientNamesNoDisplay, TestSize.Level1)
{
    const CallerScope appAllowedByUser = ApplicationAllowedByUser();
    DmErrorCode errorCode = NO_ANSWER_YET;

    EXPECT_EQ(Dms().GetScreenCapture(CaptureOf(DISPLAY_ID_INVALID), &errorCode), nullptr);
    EXPECT_EQ(errorCode, DmErrorCode::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersAnErrorWhenNoDisplayShowsWhatTheClientNamed
 * @tc.desc: The display that the client named does not exist, so no picture is taken. DMS answers
 *           DM_ERROR_SYSTEM_INNORMAL.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenCaptureTest, AnswersAnErrorWhenNoDisplayShowsWhatTheClientNamed, TestSize.Level1)
{
    const CallerScope appAllowedByUser = ApplicationAllowedByUser();
    DmErrorCode errorCode = DmErrorCode::DM_OK;

    EXPECT_EQ(Dms().GetScreenCapture(CaptureOf(UNKNOWN_DISPLAY), &errorCode), nullptr);
    EXPECT_EQ(errorCode, DmErrorCode::DM_ERROR_SYSTEM_INNORMAL);
}

// GetSnapshotByPicker(): a picture of the part of the screen that the user picked.
class SnapshotByPickerTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersDeviceNotSupportWhileThePickerIsNotThere
 * @tc.desc: The user picks the part of the screen in an extension of the system. The device of
 *           these tests has none, so DMS cannot ask for the part and answers
 *           DM_ERROR_DEVICE_NOT_SUPPORT.
 * @tc.type: FUNC
 */
HWTEST_F(SnapshotByPickerTest, AnswersDeviceNotSupportWhileThePickerIsNotThere, TestSize.Level1)
{
    Media::Rect rect;
    DmErrorCode errorCode = NO_ANSWER_YET;

    EXPECT_EQ(Dms().GetSnapshotByPicker(rect, &errorCode), nullptr);
    EXPECT_EQ(errorCode, DmErrorCode::DM_ERROR_DEVICE_NOT_SUPPORT);
}

/**
 * @tc.name: AnswersNotSystemAppToAClientThatIsNotASystemApplication
 * @tc.desc: Only a system application, a system ability or the shell tool may ask for a picture of
 *           the part that the user picked. DMS answers DM_ERROR_NOT_SYSTEM_APP to another client.
 * @tc.type: FUNC
 */
HWTEST_F(SnapshotByPickerTest, AnswersNotSystemAppToAClientThatIsNotASystemApplication, TestSize.Level1)
{
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    Media::Rect rect;
    DmErrorCode errorCode = NO_ANSWER_YET;

    EXPECT_EQ(Dms().GetSnapshotByPicker(rect, &errorCode), nullptr);
    EXPECT_EQ(errorCode, DmErrorCode::DM_ERROR_NOT_SYSTEM_APP);
}

// IsCaptured(): whether a screen is being shown to another device or to an application
// continuously.
class CapturedStateTest : public VirtualScreenTestBase {};

/**
 * @tc.name: AnswersNoAtTheStart
 * @tc.desc: Nothing shows the screen of the phone elsewhere. DMS answers no.
 * @tc.type: FUNC
 */
HWTEST_F(CapturedStateTest, AnswersNoAtTheStart, TestSize.Level1)
{
    EXPECT_FALSE(Dms().IsCaptured());
}

/**
 * @tc.name: AnswersYesWhileAVirtualScreenExists
 * @tc.desc: An application created a virtual screen, which shows the screen elsewhere. DMS answers
 *           yes while the screen exists, and no after it is gone.
 * @tc.type: FUNC
 */
HWTEST_F(CapturedStateTest, AnswersYesWhileAVirtualScreenExists, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    ASSERT_EQ(screenId, FIRST_VIRTUAL_SCREEN_ID);
    EXPECT_TRUE(Dms().IsCaptured());

    EXPECT_EQ(Dms().DestroyVirtualScreen(screenId), DMError::DM_OK);
    EXPECT_FALSE(Dms().IsCaptured());
}

/**
 * @tc.name: AnswersNoAfterAPictureWasTaken
 * @tc.desc: A picture is taken once; the screen is not shown elsewhere afterwards. DMS answers no
 *           after it told the listeners that a picture was taken.
 * @tc.type: FUNC
 */
HWTEST_F(CapturedStateTest, AnswersNoAfterAPictureWasTaken, TestSize.Level1)
{
    EXPECT_NE(Dms().GetDisplaySnapshot(BUILT_IN_SCREEN_ID), nullptr);

    EXPECT_FALSE(Dms().IsCaptured());
}

// IsCapturedByBundleNameList(): whether an application of a list shows a screen elsewhere.
class CapturedByApplicationTest : public VirtualScreenTestBase {
protected:
    // Creates a virtual screen that belongs to the application with the given name, as the screen
    // of a screen recorder does, and answers the id of the screen.
    ScreenId CreateVirtualScreenOf(const std::string& bundleName)
    {
        VirtualScreenOption option = VirtualScreenOptionOf();
        option.caller_ = VirtualScreenCaller::NATIVE_SCREEN_MANAGER;
        option.bundleName_ = bundleName;
        const sptr<IRemoteObject> client = new IPCObjectStub(u"dms_host_test.client");
        DMError errorCode = DMError::DM_ERROR_UNKNOWN;
        const ScreenId screenId = Dms().CreateVirtualScreen(option, client, &errorCode);
        EXPECT_EQ(screenId, FIRST_VIRTUAL_SCREEN_ID);
        return screenId;
    }
};

/**
 * @tc.name: AnswersNoForAnEmptyList
 * @tc.desc: The client names no application. DMS answers no.
 * @tc.type: FUNC
 */
HWTEST_F(CapturedByApplicationTest, AnswersNoForAnEmptyList, TestSize.Level1)
{
    EXPECT_FALSE(Dms().IsCapturedByBundleNameList({}));
}

/**
 * @tc.name: AnswersYesForAnApplicationThatAVirtualScreenBelongsTo
 * @tc.desc: A virtual screen belongs to an application. DMS answers yes when the list names that
 *           application, and no when it names another one.
 * @tc.type: FUNC
 */
HWTEST_F(CapturedByApplicationTest, AnswersYesForAnApplicationThatAVirtualScreenBelongsTo, TestSize.Level1)
{
    ASSERT_EQ(CreateVirtualScreenOf("dms_host_test.recorder"), FIRST_VIRTUAL_SCREEN_ID);

    EXPECT_TRUE(Dms().IsCapturedByBundleNameList({ "dms_host_test.recorder" }));
    EXPECT_TRUE(Dms().IsCapturedByBundleNameList({ "dms_host_test.other", "dms_host_test.recorder" }));
    EXPECT_FALSE(Dms().IsCapturedByBundleNameList({ "dms_host_test.other" }));
}

/**
 * @tc.name: AnswersNoWhenNoScreenBelongsToAnApplicationOfTheList
 * @tc.desc: No virtual screen exists, so no application shows the screen elsewhere. DMS answers no
 *           for any list.
 * @tc.type: FUNC
 */
HWTEST_F(CapturedByApplicationTest, AnswersNoWhenNoScreenBelongsToAnApplicationOfTheList, TestSize.Level1)
{
    EXPECT_FALSE(Dms().IsCapturedByBundleNameList({ "dms_host_test.recorder" }));
}
} // namespace OHOS::Rosen
