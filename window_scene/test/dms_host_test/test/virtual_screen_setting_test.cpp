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
 * The settings of a virtual screen: what it may show, how it shows it and how often it shows a
 * new frame. The tests check what DMS passes to RenderService (RsStub), to the window manager
 * service (WmsStub) and to the client of the SceneBoard, and what it answers when one of them
 * cannot do what was asked.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>

#include "caller_identity.h"
#include "graphic_2d/rs_stub.h"
#include "virtual_screen_fixture.h"
#include "wms/wms_stub.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DmsHostTestBase;
using DmsHostTest::CURRENT_USER_ID;
using DmsHostTest::FIRST_RS_VIRTUAL_SCREEN_ID;
using DmsHostTest::FIRST_VIRTUAL_SCREEN_ID;
using DmsHostTest::MirroredVirtualScreenTestBase;
using DmsHostTest::RsStub;
using DmsHostTest::VirtualScreenTestBase;
using DmsHostTest::WmsStub;

namespace {
// A screen that does not exist.
constexpr ScreenId UNKNOWN_SCREEN_ID = 7;
// What RenderService answers when it cannot do what DMS asked for.
constexpr int32_t RENDER_SERVICE_ERROR = static_cast<int32_t>(StatusCode::RS_CONNECTION_ERROR);
// What the test sets for a method of RenderService that answers a boolean when RenderService
// answers false.
constexpr int32_t RENDER_SERVICE_REFUSES = 0;

// The calls that DMS made to the window manager service with the given name.
std::vector<std::string> WindowManagerCalls(const char* name)
{
    return WmsStub::Instance().Calls(name);
}

// What DMS passed to RenderService in the last call with the given name for the first virtual
// screen, which RenderService knows by FIRST_RS_VIRTUAL_SCREEN_ID. The test fails when DMS made
// no such call.
const RsStub::Call* LastRenderServiceCall(const char* name)
{
    const RsStub::Call* call = RsStub::Instance().LastCall(name, FIRST_RS_VIRTUAL_SCREEN_ID);
    EXPECT_NE(call, nullptr) << "DMS did not call RenderService." << name << " for the virtual screen";
    return call;
}
} // namespace

// A phone with a virtual screen.
using VirtualScreenSettingTest = VirtualScreenTestBase;

/**
 * @tc.name: PassesTheBlockedWindowsToTheWindowManagerService
 * @tc.desc: A client names the windows that a virtual screen must not show. DMS passes their
 *           persistent ids to the window manager service, with the user of the caller
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, PassesTheBlockedWindowsToTheWindowManagerService, TestSize.Level1)
{
    EXPECT_EQ(Dms().AddVirtualScreenBlockList({ 3, 4 }), DMError::DM_OK);

    EXPECT_THAT(WindowManagerCalls("AddSkipSelfWhenShowOnVirtualScreenList"),
        ElementsAre("AddSkipSelfWhenShowOnVirtualScreenList:" + std::to_string(CURRENT_USER_ID) + ":3,4"));
}

/**
 * @tc.name: PassesTheReleaseOfTheBlockedWindowsToTheWindowManagerService
 * @tc.desc: A client names the windows that a virtual screen may show again. DMS passes their
 *           persistent ids to the window manager service, with the user of the caller
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, PassesTheReleaseOfTheBlockedWindowsToTheWindowManagerService, TestSize.Level1)
{
    EXPECT_EQ(Dms().RemoveVirtualScreenBlockList({ 3, 4 }), DMError::DM_OK);

    EXPECT_THAT(WindowManagerCalls("RemoveSkipSelfWhenShowOnVirtualScreenList"),
        ElementsAre("RemoveSkipSelfWhenShowOnVirtualScreenList:" + std::to_string(CURRENT_USER_ID) + ":3,4"));
}

/**
 * @tc.name: AnswersErrorToACallerThatIsNotASystemApplicationForTheBlockedWindows
 * @tc.desc: An application that is not a system application names the windows that a virtual
 *           screen must not show or may show again. DMS answers an error and tells the window
 *           manager service nothing
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersErrorToACallerThatIsNotASystemApplicationForTheBlockedWindows,
    TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().AddVirtualScreenBlockList({ 3, 4 }), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_EQ(Dms().RemoveVirtualScreenBlockList({ 3, 4 }), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_TRUE(WindowManagerCalls("AddSkipSelfWhenShowOnVirtualScreenList").empty());
    EXPECT_TRUE(WindowManagerCalls("RemoveSkipSelfWhenShowOnVirtualScreenList").empty());
}

/**
 * @tc.name: ReportsTheSurfacesThatAVirtualScreenMustNotShowToTheSceneBoard
 * @tc.desc: A client names the surfaces that a virtual screen must not show. DMS reports them to
 *           the client of the SceneBoard, for the id that RenderService knows the screen by
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, ReportsTheSurfacesThatAVirtualScreenMustNotShowToTheSceneBoard, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    RunPendingTasks();
    EXPECT_CALL(SceneBoardClient(), OnSetSurfaceNodeIdsChanged(FIRST_RS_VIRTUAL_SCREEN_ID, ElementsAre(5, 6)))
        .Times(1);
    std::vector<uint64_t> noWindows;

    Dms().SetVirtualScreenBlackList(screenId, noWindows, { 5, 6 }, {});
}

/**
 * @tc.name: AsksTheSceneBoardForTheSurfacesOfTheWindowsThatAVirtualScreenMustNotShow
 * @tc.desc: A client names windows that a virtual screen must not show. DMS asks the client of
 *           the SceneBoard for their surfaces and reports the surfaces together with the ones the
 *           client named
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AsksTheSceneBoardForTheSurfacesOfTheWindowsThatAVirtualScreenMustNotShow,
    TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    RunPendingTasks();
    // The client of the SceneBoard answers with the surfaces of two of the windows.
    EXPECT_CALL(SceneBoardClient(), OnGetSurfaceNodeIdsFromMissionIdsChanged(ElementsAre(7, 8), _, _, _))
        .WillOnce(WithArg<1>([](std::vector<uint64_t>& surfaceNodeIds) {
            surfaceNodeIds = { 70, 71 };
        }));
    EXPECT_CALL(SceneBoardClient(), OnSetSurfaceNodeIdsChanged(FIRST_RS_VIRTUAL_SCREEN_ID, ElementsAre(70, 71, 5)))
        .Times(1);
    std::vector<uint64_t> windowIds{ 7, 8 };

    Dms().SetVirtualScreenBlackList(screenId, windowIds, { 5 }, {});
}

/**
 * @tc.name: PassesTheKindsOfWindowsThatAVirtualScreenMustNotShowToRenderService
 * @tc.desc: A client names the kinds of windows that a virtual screen must not show. DMS passes
 *           them to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, PassesTheKindsOfWindowsThatAVirtualScreenMustNotShowToRenderService, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    RunPendingTasks();
    std::vector<uint64_t> noWindows;

    Dms().SetVirtualScreenBlackList(screenId, noWindows, {}, { 3, 4 });

    const RsStub::Call* call = LastRenderServiceCall("SetVirtualScreenTypeBlackList");
    ASSERT_NE(call, nullptr);
    EXPECT_THAT(call->ids, ElementsAre(3, 4));
}

/**
 * @tc.name: ReportsNothingAboutBlockedWindowsToTheSceneBoardForACallerThatIsNotASystemApplication
 * @tc.desc: An application that is not a system application names what a virtual screen must not
 *           show. DMS reports nothing to the client of the SceneBoard
 * @tc.type: FUNC
 */
HWTEST_F(
    VirtualScreenSettingTest,
    ReportsNothingAboutBlockedWindowsToTheSceneBoardForACallerThatIsNotASystemApplication,
    TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    RunPendingTasks();
    EXPECT_CALL(SceneBoardClient(), OnSetSurfaceNodeIdsChanged(_, _)).Times(0);
    EXPECT_CALL(SceneBoardClient(), OnGetSurfaceNodeIdsFromMissionIdsChanged(_, _, _, _)).Times(0);
    std::vector<uint64_t> windowIds{ 7, 8 };
    {
        const CallerScope caller(CallerKind::NON_SYSTEM_APP);
        Dms().SetVirtualScreenBlackList(screenId, windowIds, { 5 }, { 3 });
    }

    EXPECT_FALSE(RsStub::Instance().HasCall("SetVirtualScreenTypeBlackList", FIRST_RS_VIRTUAL_SCREEN_ID));
}

/**
 * @tc.name: PassesTheWindowsThatASecureVirtualScreenMayShowToRenderService
 * @tc.desc: A client names the windows that a virtual screen may show although they are secure,
 *           with the process that owns them. DMS asks the window manager service for the surfaces
 *           of the windows and passes its answers to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, PassesTheWindowsThatASecureVirtualScreenMayShowToRenderService, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    std::vector<uint64_t> windowIds{ 7, 8 };

    EXPECT_EQ(Dms().SetVirtualScreenSecurityExemption(screenId, 10, windowIds, false), DMError::DM_OK);

    EXPECT_THAT(WindowManagerCalls("GetProcessSurfaceNodeIdByPersistentId"),
        ElementsAre("GetProcessSurfaceNodeIdByPersistentId:10:7,8"));
    const RsStub::Call* call = LastRenderServiceCall("SetVirtualScreenSecurityExemptionList");
    ASSERT_NE(call, nullptr);
    // One answer of the window manager service for each window, and not every window is exempt.
    EXPECT_THAT(call->ids, SizeIs(2));
    EXPECT_EQ(call->arg0, 0);
}

/**
 * @tc.name: ExemptsAllWindowsWithoutAskingForSurfacesWhenTheClientNamesNoWindow
 * @tc.desc: A client says that a virtual screen may show every window and names no window. DMS
 *           passes it to RenderService without asking the window manager service for surfaces
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, ExemptsAllWindowsWithoutAskingForSurfacesWhenTheClientNamesNoWindow, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    std::vector<uint64_t> noWindows;

    EXPECT_EQ(Dms().SetVirtualScreenSecurityExemption(screenId, 10, noWindows, true), DMError::DM_OK);

    EXPECT_TRUE(WindowManagerCalls("GetProcessSurfaceNodeIdByPersistentId").empty());
    const RsStub::Call* call = LastRenderServiceCall("SetVirtualScreenSecurityExemptionList");
    ASSERT_NE(call, nullptr);
    EXPECT_EQ(call->arg0, 1);
}

/**
 * @tc.name: AnswersErrorWhenRenderServiceRejectsTheExemptedWindows
 * @tc.desc: RenderService cannot take the windows that a virtual screen may show. DMS answers an
 *           error
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersErrorWhenRenderServiceRejectsTheExemptedWindows, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    std::vector<uint64_t> windowIds{ 7 };
    RsStub::Instance().SetResult("SetVirtualScreenSecurityExemptionList", RENDER_SERVICE_ERROR);

    EXPECT_EQ(Dms().SetVirtualScreenSecurityExemption(screenId, 10, windowIds, false), DMError::DM_ERROR_UNKNOWN);
}

// A phone. The caller is a process of the system that may not capture the screen.
class VirtualScreenSecurityExemptionCallerTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersErrorToACallerWithoutThePermissionToCaptureTheScreen
 * @tc.desc: A process of the system that may not capture the screen names the windows that a
 *           virtual screen may show. DMS answers an error and asks the window manager service
 *           for nothing
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSecurityExemptionCallerTest, AnswersErrorToACallerWithoutThePermissionToCaptureTheScreen,
    TestSize.Level1)
{
    const CallerScope caller(CallerKind::NATIVE_PROCESS);
    std::vector<uint64_t> windowIds{ 7 };

    EXPECT_EQ(Dms().SetVirtualScreenSecurityExemption(FIRST_VIRTUAL_SCREEN_ID, 10, windowIds, false),
        DMError::DM_ERROR_INVALID_CALLING);
    EXPECT_TRUE(WindowManagerCalls("GetProcessSurfaceNodeIdByPersistentId").empty());
}

/**
 * @tc.name: PassesTheRotationOfTheCanvasToRenderService
 * @tc.desc: A client says whether the canvas of a virtual screen turns with what it shows. DMS
 *           passes it to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, PassesTheRotationOfTheCanvasToRenderService, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();

    EXPECT_EQ(Dms().SetVirtualMirrorScreenCanvasRotation(screenId, true), DMError::DM_OK);

    const RsStub::Call* call = LastRenderServiceCall("SetVirtualMirrorScreenCanvasRotation");
    ASSERT_NE(call, nullptr);
    EXPECT_EQ(call->arg0, 1);
}

/**
 * @tc.name: AnswersErrorWhenRenderServiceRejectsTheRotationOfTheCanvas
 * @tc.desc: RenderService cannot turn the canvas of a virtual screen. DMS answers an error
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersErrorWhenRenderServiceRejectsTheRotationOfTheCanvas, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    RsStub::Instance().SetResult("SetVirtualMirrorScreenCanvasRotation", RENDER_SERVICE_REFUSES);

    EXPECT_EQ(Dms().SetVirtualMirrorScreenCanvasRotation(screenId, true), DMError::DM_ERROR_RENDER_SERVICE_FAILED);
}

/**
 * @tc.name: AnswersErrorForTheRotationOfTheCanvasOfAScreenThatDoesNotExist
 * @tc.desc: A client sets the rotation of the canvas for a screen that does not exist. DMS
 *           answers an error and passes nothing to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersErrorForTheRotationOfTheCanvasOfAScreenThatDoesNotExist, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetVirtualMirrorScreenCanvasRotation(UNKNOWN_SCREEN_ID, true), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_FALSE(RsStub::Instance().HasCall("SetVirtualMirrorScreenCanvasRotation", UNKNOWN_SCREEN_ID));
}

/**
 * @tc.name: AnswersErrorToACallerThatIsNotASystemApplicationForTheRotationOfTheCanvas
 * @tc.desc: An application that is not a system application sets the rotation of the canvas of a
 *           virtual screen. DMS answers an error and passes nothing to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersErrorToACallerThatIsNotASystemApplicationForTheRotationOfTheCanvas,
    TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().SetVirtualMirrorScreenCanvasRotation(screenId, true), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_FALSE(RsStub::Instance().HasCall("SetVirtualMirrorScreenCanvasRotation", FIRST_RS_VIRTUAL_SCREEN_ID));
}

/**
 * @tc.name: PassesTheWayAVirtualScreenScalesWhatItShowsToRenderService
 * @tc.desc: A client says how a virtual screen scales what it shows. DMS passes it to
 *           RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, PassesTheWayAVirtualScreenScalesWhatItShowsToRenderService, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();

    EXPECT_EQ(Dms().SetVirtualMirrorScreenScaleMode(screenId, ScreenScaleMode::UNISCALE_MODE), DMError::DM_OK);

    const RsStub::Call* call = LastRenderServiceCall("SetVirtualMirrorScreenScaleMode");
    ASSERT_NE(call, nullptr);
    EXPECT_EQ(call->arg0, static_cast<int64_t>(ScreenScaleMode::UNISCALE_MODE));
}

/**
 * @tc.name: AnswersErrorWhenRenderServiceRejectsTheWayAVirtualScreenScales
 * @tc.desc: RenderService cannot scale what a virtual screen shows the way the client named. DMS
 *           answers an error
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersErrorWhenRenderServiceRejectsTheWayAVirtualScreenScales, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    RsStub::Instance().SetResult("SetVirtualMirrorScreenScaleMode", RENDER_SERVICE_REFUSES);

    EXPECT_EQ(Dms().SetVirtualMirrorScreenScaleMode(screenId, ScreenScaleMode::UNISCALE_MODE),
        DMError::DM_ERROR_RENDER_SERVICE_FAILED);
}

/**
 * @tc.name: AnswersErrorForTheScalingOfAScreenThatDoesNotExist
 * @tc.desc: A client says how a screen that does not exist scales what it shows. DMS answers an
 *           error and passes nothing to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersErrorForTheScalingOfAScreenThatDoesNotExist, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetVirtualMirrorScreenScaleMode(UNKNOWN_SCREEN_ID, ScreenScaleMode::UNISCALE_MODE),
        DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_FALSE(RsStub::Instance().HasCall("SetVirtualMirrorScreenScaleMode", UNKNOWN_SCREEN_ID));
}

/**
 * @tc.name: PassesTheRefreshIntervalToRenderService
 * @tc.desc: A client sets how often a virtual screen shows a new frame. DMS passes the interval
 *           to RenderService and reports a new refresh rate of the display to the display manager
 *           clients
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, PassesTheRefreshIntervalToRenderService, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    RunPendingTasks();
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, DisplayChangeEvent::UPDATE_REFRESHRATE)).Times(1);

    EXPECT_EQ(Dms().SetVirtualScreenRefreshRate(screenId, 30), DMError::DM_OK);
    RunPendingTasks();

    const RsStub::Call* call = LastRenderServiceCall("SetScreenSkipFrameInterval");
    ASSERT_NE(call, nullptr);
    EXPECT_EQ(call->arg0, 30);
}

/**
 * @tc.name: AnswersErrorForARefreshIntervalOfZero
 * @tc.desc: A client sets no interval between the frames of a virtual screen. DMS answers an
 *           error and passes nothing to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersErrorForARefreshIntervalOfZero, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();

    EXPECT_EQ(Dms().SetVirtualScreenRefreshRate(screenId, 0), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_FALSE(RsStub::Instance().HasCall("SetScreenSkipFrameInterval", FIRST_RS_VIRTUAL_SCREEN_ID));
}

/**
 * @tc.name: AnswersErrorForTheRefreshIntervalOfTheBuiltInScreen
 * @tc.desc: A client sets the interval between the frames of the built-in screen as if it was a
 *           virtual screen. DMS answers an error
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersErrorForTheRefreshIntervalOfTheBuiltInScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetVirtualScreenRefreshRate(DmsHostTest::BUILT_IN_SCREEN_ID, 30), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersErrorWhenRenderServiceRejectsTheRefreshInterval
 * @tc.desc: RenderService cannot set the interval between the frames of a virtual screen. DMS
 *           answers an error and reports no new refresh rate
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersErrorWhenRenderServiceRejectsTheRefreshInterval, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    RunPendingTasks();
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, DisplayChangeEvent::UPDATE_REFRESHRATE)).Times(0);
    RsStub::Instance().SetResult("SetScreenSkipFrameInterval", RENDER_SERVICE_ERROR);

    EXPECT_EQ(Dms().SetVirtualScreenRefreshRate(screenId, 30), DMError::DM_ERROR_INVALID_PARAM);
    RunPendingTasks();
}

/**
 * @tc.name: AnswersErrorToACallerThatIsNotASystemApplicationForTheRefreshInterval
 * @tc.desc: An application that is not a system application sets the interval between the frames
 *           of a virtual screen. DMS answers an error and passes nothing to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersErrorToACallerThatIsNotASystemApplicationForTheRefreshInterval,
    TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().SetVirtualScreenRefreshRate(screenId, 30), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_FALSE(RsStub::Instance().HasCall("SetScreenSkipFrameInterval", FIRST_RS_VIRTUAL_SCREEN_ID));
}

/**
 * @tc.name: AnswersTheRefreshRateThatRenderServiceApplied
 * @tc.desc: A client sets the highest refresh rate of a virtual screen. DMS passes it to
 *           RenderService, answers the rate that RenderService applied and reports the new
 *           refresh rate of the display to the display manager clients
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersTheRefreshRateThatRenderServiceApplied, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    RunPendingTasks();
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, DisplayChangeEvent::UPDATE_REFRESHRATE)).Times(1);
    uint32_t actualRefreshRate = 0;

    ASSERT_EQ(Dms().SetVirtualScreenMaxRefreshRate(screenId, 30, actualRefreshRate), DMError::DM_OK);
    RunPendingTasks();

    EXPECT_EQ(actualRefreshRate, 30u);
    const RsStub::Call* call = LastRenderServiceCall("SetVirtualScreenRefreshRate");
    ASSERT_NE(call, nullptr);
    EXPECT_EQ(call->arg0, 30);
}

/**
 * @tc.name: AnswersErrorForTheHighestRefreshRateOfTheBuiltInScreen
 * @tc.desc: A client sets the highest refresh rate of the built-in screen as if it was a virtual
 *           screen. DMS answers an error and no rate
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersErrorForTheHighestRefreshRateOfTheBuiltInScreen, TestSize.Level1)
{
    uint32_t actualRefreshRate = 0;

    EXPECT_EQ(Dms().SetVirtualScreenMaxRefreshRate(DmsHostTest::BUILT_IN_SCREEN_ID, 30, actualRefreshRate),
        DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(actualRefreshRate, 0u);
}

/**
 * @tc.name: AnswersErrorWhenRenderServiceRejectsTheHighestRefreshRate
 * @tc.desc: RenderService cannot set the highest refresh rate of a virtual screen. DMS answers an
 *           error, answers no rate and reports no new refresh rate
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersErrorWhenRenderServiceRejectsTheHighestRefreshRate, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    RunPendingTasks();
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, DisplayChangeEvent::UPDATE_REFRESHRATE)).Times(0);
    RsStub::Instance().SetResult("SetVirtualScreenRefreshRate", RENDER_SERVICE_ERROR);
    uint32_t actualRefreshRate = 0;

    EXPECT_EQ(Dms().SetVirtualScreenMaxRefreshRate(screenId, 30, actualRefreshRate), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(actualRefreshRate, 0u);
    RunPendingTasks();
}

/**
 * @tc.name: AnswersErrorToACallerThatIsNotASystemApplicationForTheHighestRefreshRate
 * @tc.desc: An application that is not a system application sets the highest refresh rate of a
 *           virtual screen. DMS answers an error and passes nothing to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersErrorToACallerThatIsNotASystemApplicationForTheHighestRefreshRate,
    TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    uint32_t actualRefreshRate = 0;

    EXPECT_EQ(Dms().SetVirtualScreenMaxRefreshRate(screenId, 30, actualRefreshRate), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_FALSE(RsStub::Instance().HasCall("SetVirtualScreenRefreshRate", FIRST_RS_VIRTUAL_SCREEN_ID));
}

/**
 * @tc.name: PassesTheStatusOfAVirtualScreenToRenderService
 * @tc.desc: A client says whether a virtual screen plays what it shows. DMS passes it to
 *           RenderService and answers what RenderService answered
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, PassesTheStatusOfAVirtualScreenToRenderService, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();

    EXPECT_TRUE(Dms().SetVirtualScreenStatus(screenId, VIRTUAL_SCREEN_PLAY));

    const RsStub::Call* call = LastRenderServiceCall("SetVirtualScreenStatus");
    ASSERT_NE(call, nullptr);
    EXPECT_EQ(call->arg0, static_cast<int64_t>(VIRTUAL_SCREEN_PLAY));
}

/**
 * @tc.name: LetsTheDaemonOfTheDebuggingConnectionSetTheStatusOfAVirtualScreen
 * @tc.desc: The daemon of the debugging connection says whether a virtual screen plays what it
 *           shows. DMS passes it to RenderService, which is not the case for an application that
 *           is not a system application
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, LetsTheDaemonOfTheDebuggingConnectionSetTheStatusOfAVirtualScreen, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    const CallerScope caller(CallerKind::HDCD);

    EXPECT_TRUE(Dms().SetVirtualScreenStatus(screenId, VIRTUAL_SCREEN_PLAY));
}

/**
 * @tc.name: AnswersFalseWhenRenderServiceRejectsTheStatusOfAVirtualScreen
 * @tc.desc: RenderService cannot set the status of a virtual screen. DMS answers false
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersFalseWhenRenderServiceRejectsTheStatusOfAVirtualScreen, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    RsStub::Instance().SetResult("SetVirtualScreenStatus", RENDER_SERVICE_REFUSES);

    EXPECT_FALSE(Dms().SetVirtualScreenStatus(screenId, VIRTUAL_SCREEN_PLAY));
}

/**
 * @tc.name: AnswersFalseForTheStatusOfAScreenThatDoesNotExist
 * @tc.desc: A client sets the status of a screen that does not exist. DMS answers false and
 *           passes nothing to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersFalseForTheStatusOfAScreenThatDoesNotExist, TestSize.Level1)
{
    EXPECT_FALSE(Dms().SetVirtualScreenStatus(UNKNOWN_SCREEN_ID, VIRTUAL_SCREEN_PLAY));
    EXPECT_FALSE(RsStub::Instance().HasCall("SetVirtualScreenStatus", UNKNOWN_SCREEN_ID));
}

/**
 * @tc.name: AnswersFalseToACallerThatIsNotASystemApplicationForTheStatus
 * @tc.desc: An application that is not a system application sets the status of a virtual screen.
 *           DMS answers false and passes nothing to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersFalseToACallerThatIsNotASystemApplicationForTheStatus, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_FALSE(Dms().SetVirtualScreenStatus(screenId, VIRTUAL_SCREEN_PLAY));
    EXPECT_FALSE(RsStub::Instance().HasCall("SetVirtualScreenStatus", FIRST_RS_VIRTUAL_SCREEN_ID));
}

/**
 * @tc.name: PassesTheAutoRotationOfAVirtualScreenToRenderService
 * @tc.desc: A client says whether a virtual screen turns with the sensor of the device. DMS
 *           passes it to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, PassesTheAutoRotationOfAVirtualScreenToRenderService, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();

    EXPECT_EQ(Dms().SetVirtualScreenAutoRotation(screenId, true), DMError::DM_OK);

    const RsStub::Call* call = LastRenderServiceCall("SetVirtualScreenAutoRotation");
    ASSERT_NE(call, nullptr);
    EXPECT_EQ(call->arg0, 1);
}

/**
 * @tc.name: AnswersErrorForTheAutoRotationOfAScreenThatDoesNotExist
 * @tc.desc: A client sets the auto rotation of a screen that does not exist. DMS answers an
 *           error and passes nothing to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersErrorForTheAutoRotationOfAScreenThatDoesNotExist, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetVirtualScreenAutoRotation(UNKNOWN_SCREEN_ID, true), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_FALSE(RsStub::Instance().HasCall("SetVirtualScreenAutoRotation", UNKNOWN_SCREEN_ID));
}

/**
 * @tc.name: AnswersErrorWhenRenderServiceRejectsTheAutoRotation
 * @tc.desc: RenderService cannot set the auto rotation of a virtual screen. DMS answers an error
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersErrorWhenRenderServiceRejectsTheAutoRotation, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    RsStub::Instance().SetResult("SetVirtualScreenAutoRotation", RENDER_SERVICE_ERROR);

    EXPECT_EQ(Dms().SetVirtualScreenAutoRotation(screenId, true), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersErrorToACallerThatIsNotASystemApplicationForTheAutoRotation
 * @tc.desc: An application that is not a system application sets the auto rotation of a virtual
 *           screen. DMS answers that it has no permission and passes nothing to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersErrorToACallerThatIsNotASystemApplicationForTheAutoRotation, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().SetVirtualScreenAutoRotation(screenId, true), DMError::DM_ERROR_INVALID_PERMISSION);
    EXPECT_FALSE(RsStub::Instance().HasCall("SetVirtualScreenAutoRotation", FIRST_RS_VIRTUAL_SCREEN_ID));
}

/**
 * @tc.name: PassesTheCursorModeOfAVirtualScreenToRenderService
 * @tc.desc: A client says how the cursor appears on a virtual screen. DMS passes it to
 *           RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, PassesTheCursorModeOfAVirtualScreenToRenderService, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();

    EXPECT_EQ(Dms().SetVirtualScreenCursorMode(screenId, RSVirtualScreenCursorMode::HIDE), DMError::DM_OK);

    const RsStub::Call* call = LastRenderServiceCall("SetVirtualScreenCursorMode");
    ASSERT_NE(call, nullptr);
    EXPECT_EQ(call->arg0, static_cast<int64_t>(RSVirtualScreenCursorMode::HIDE));
}

/**
 * @tc.name: AnswersErrorForTheCursorModeOfTheBuiltInScreen
 * @tc.desc: A client sets the cursor mode of the built-in screen as if it was a virtual screen.
 *           DMS answers an error and passes nothing to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersErrorForTheCursorModeOfTheBuiltInScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetVirtualScreenCursorMode(DmsHostTest::BUILT_IN_SCREEN_ID, RSVirtualScreenCursorMode::HIDE),
        DMError::DM_ERROR_NULLPTR);
    EXPECT_FALSE(RsStub::Instance().HasCall("SetVirtualScreenCursorMode", DmsHostTest::BUILT_IN_SCREEN_ID));
}

/**
 * @tc.name: AnswersErrorWhenRenderServiceRejectsTheCursorMode
 * @tc.desc: RenderService cannot set the cursor mode of a virtual screen. DMS answers an error
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersErrorWhenRenderServiceRejectsTheCursorMode, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    RsStub::Instance().SetResult("SetVirtualScreenCursorMode", RENDER_SERVICE_ERROR);

    EXPECT_EQ(Dms().SetVirtualScreenCursorMode(screenId, RSVirtualScreenCursorMode::HIDE),
        DMError::DM_ERROR_INVALID_PARAM);
}

// A phone whose built-in screen is shown on a virtual screen.
using MirroredVirtualScreenSettingTest = MirroredVirtualScreenTestBase;

/**
 * @tc.name: PassesTheWhiteListOfAMirroredScreenToRenderService
 * @tc.desc: A client names the windows that a mirrored virtual screen may show. DMS passes them
 *           to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(MirroredVirtualScreenSettingTest, PassesTheWhiteListOfAMirroredScreenToRenderService, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateMirroredVirtualScreen();

    EXPECT_EQ(Dms().AddVirtualScreenWhiteList(virtualScreenId, { 11, 12 }), DMError::DM_OK);

    const RsStub::Call* call = LastRenderServiceCall("AddVirtualScreenWhiteList");
    ASSERT_NE(call, nullptr);
    EXPECT_THAT(call->ids, ElementsAre(11, 12));
}

/**
 * @tc.name: PassesTheEndOfTheWhiteListOfAMirroredScreenToRenderService
 * @tc.desc: A client says that a mirrored virtual screen need not show the windows of its white
 *           list any more. DMS passes the windows to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(MirroredVirtualScreenSettingTest, PassesTheEndOfTheWhiteListOfAMirroredScreenToRenderService, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateMirroredVirtualScreen();

    EXPECT_EQ(Dms().RemoveVirtualScreenWhiteList(virtualScreenId, { 11, 12 }), DMError::DM_OK);

    const RsStub::Call* call = LastRenderServiceCall("RemoveVirtualScreenWhiteList");
    ASSERT_NE(call, nullptr);
    EXPECT_THAT(call->ids, ElementsAre(11, 12));
}

/**
 * @tc.name: AnswersErrorForTheWhiteListOfAScreenThatIsNotMirrored
 * @tc.desc: A client names the windows that a virtual screen may show while the screen does not
 *           show another screen. DMS answers an error and passes nothing to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenSettingTest, AnswersErrorForTheWhiteListOfAScreenThatIsNotMirrored, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();

    EXPECT_EQ(Dms().AddVirtualScreenWhiteList(screenId, { 11 }), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().RemoveVirtualScreenWhiteList(screenId, { 11 }), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_FALSE(RsStub::Instance().HasCall("AddVirtualScreenWhiteList", FIRST_RS_VIRTUAL_SCREEN_ID));
    EXPECT_FALSE(RsStub::Instance().HasCall("RemoveVirtualScreenWhiteList", FIRST_RS_VIRTUAL_SCREEN_ID));
}

/**
 * @tc.name: AnswersErrorForAnEmptyWhiteList
 * @tc.desc: A client names no window for the white list of a mirrored virtual screen. DMS answers
 *           an error and passes nothing to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(MirroredVirtualScreenSettingTest, AnswersErrorForAnEmptyWhiteList, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateMirroredVirtualScreen();

    EXPECT_EQ(Dms().AddVirtualScreenWhiteList(virtualScreenId, {}), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().RemoveVirtualScreenWhiteList(virtualScreenId, {}), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_FALSE(RsStub::Instance().HasCall("AddVirtualScreenWhiteList", FIRST_RS_VIRTUAL_SCREEN_ID));
    EXPECT_FALSE(RsStub::Instance().HasCall("RemoveVirtualScreenWhiteList", FIRST_RS_VIRTUAL_SCREEN_ID));
}

/**
 * @tc.name: AnswersErrorWhenRenderServiceRejectsTheWhiteList
 * @tc.desc: RenderService cannot take the white list of a mirrored virtual screen, or its end.
 *           DMS answers an error
 * @tc.type: FUNC
 */
HWTEST_F(MirroredVirtualScreenSettingTest, AnswersErrorWhenRenderServiceRejectsTheWhiteList, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateMirroredVirtualScreen();
    RsStub::Instance().SetResult("AddVirtualScreenWhiteList", RENDER_SERVICE_ERROR);
    RsStub::Instance().SetResult("RemoveVirtualScreenWhiteList", RENDER_SERVICE_ERROR);

    EXPECT_EQ(Dms().AddVirtualScreenWhiteList(virtualScreenId, { 11 }), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().RemoveVirtualScreenWhiteList(virtualScreenId, { 11 }), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersErrorToACallerThatIsNotASystemApplicationForTheWhiteList
 * @tc.desc: An application that is not a system application names the windows that a mirrored
 *           virtual screen may show. DMS answers an error and passes nothing to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(MirroredVirtualScreenSettingTest, AnswersErrorToACallerThatIsNotASystemApplicationForTheWhiteList,
    TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateMirroredVirtualScreen();
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().AddVirtualScreenWhiteList(virtualScreenId, { 11 }), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_EQ(Dms().RemoveVirtualScreenWhiteList(virtualScreenId, { 11 }), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_FALSE(RsStub::Instance().HasCall("AddVirtualScreenWhiteList", FIRST_RS_VIRTUAL_SCREEN_ID));
    EXPECT_FALSE(RsStub::Instance().HasCall("RemoveVirtualScreenWhiteList", FIRST_RS_VIRTUAL_SCREEN_ID));
}
} // namespace OHOS::Rosen
