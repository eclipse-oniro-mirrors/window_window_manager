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
 * The life of a virtual screen: a client creates it, gives it a surface to render into, changes
 * its size, takes it out of the screen group that it shows something in and removes it. The tests
 * check what DMS answers, what it reports to the two listeners, and what it passes to
 * RenderService (RsStub).
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "caller_identity.h"
#include "graphic_2d/rs_stub.h"
#include "graphic_2d/surface.h"
#include "virtual_screen_fixture.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::ACCESS_VIRTUAL_SCREEN_PERMISSION;
using DmsHostTest::BUILT_IN_SCREEN_ID;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DmsHostTestBase;
using DmsHostTest::FIRST_GROUP_ID;
using DmsHostTest::FIRST_RS_VIRTUAL_SCREEN_ID;
using DmsHostTest::FIRST_VIRTUAL_SCREEN_ID;
using DmsHostTest::MirroredVirtualScreenTestBase;
using DmsHostTest::RsStub;
using DmsHostTest::VIRTUAL_SCREEN_HEIGHT;
using DmsHostTest::VIRTUAL_SCREEN_WIDTH;
using DmsHostTest::VirtualScreenOptionOf;
using DmsHostTest::VirtualScreenTestBase;

namespace {
// A screen that does not exist.
constexpr ScreenId UNKNOWN_SCREEN_ID = 7;
// An id that a client chose for its virtual screen. Clients choose ids from 500 to 900.
constexpr int32_t CHOSEN_SCREEN_ID = 501;
// The size that the tests resize a virtual screen to.
constexpr uint32_t NEW_WIDTH = 640;
constexpr uint32_t NEW_HEIGHT = 480;
// What RenderService answers when it cannot reach the screen.
constexpr int32_t RENDER_SERVICE_ERROR = static_cast<int32_t>(StatusCode::RS_CONNECTION_ERROR);

// What RenderService passed to the last call with the given name for the first virtual screen,
// which RenderService knows by FIRST_RS_VIRTUAL_SCREEN_ID. The test fails when DMS made no such
// call.
const RsStub::Call* LastRenderServiceCall(const char* name)
{
    const RsStub::Call* call = RsStub::Instance().LastCall(name, FIRST_RS_VIRTUAL_SCREEN_ID);
    EXPECT_NE(call, nullptr) << "DMS did not call RenderService." << name << " for the virtual screen";
    return call;
}

// Whether DMS made a call with the given name for the first virtual screen.
bool RenderServiceWasCalled(const char* name)
{
    return RsStub::Instance().HasCall(name, FIRST_RS_VIRTUAL_SCREEN_ID);
}

// The size that DMS answers for a display.
struct DisplaySize {
    int32_t width = 0;
    int32_t height = 0;
};

bool operator==(const DisplaySize& a, const DisplaySize& b)
{
    return a.width == b.width && a.height == b.height;
}

void PrintTo(const DisplaySize& size, std::ostream* os)
{
    *os << "DisplaySize(" << size.width << ", " << size.height << ")";
}

// The size of the display of a screen. The test fails when DMS answers no display.
DisplaySize SizeOfDisplay(IScreenSessionManager& dms, ScreenId screenId)
{
    const sptr<DisplayInfo> display = dms.GetDisplayInfoById(screenId);
    EXPECT_NE(display, nullptr) << "DMS answered no display for screen " << screenId;
    return display == nullptr ? DisplaySize{} : DisplaySize{ display->GetWidth(), display->GetHeight() };
}
} // namespace

// What a client renders into: the producer end of a buffer queue. The host has no buffer queue,
// so the producer only has to exist.
class BufferProducer : public IBufferProducer {
public:
    sptr<IRemoteObject> AsObject() override
    {
        return nullptr;
    }
};

// A phone. A client asks DMS for a virtual screen.
using VirtualScreenTest = VirtualScreenTestBase;

/**
 * @tc.name: AnswersTheIdOfANewVirtualScreen
 * @tc.desc: A client that may capture the screen asks DMS for a virtual screen. DMS answers the id
 *           of the new screen and answers the screen from then on
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersTheIdOfANewVirtualScreen, TestSize.Level1)
{
    const ScreenId screenId = Dms().CreateVirtualScreen(VirtualScreenOptionOf(), nullptr, nullptr);

    EXPECT_EQ(screenId, FIRST_VIRTUAL_SCREEN_ID);
    EXPECT_NE(Dms().GetScreenInfoById(screenId).GetRefPtr(), nullptr);
}

/**
 * @tc.name: AnswersIdsInSequenceForNewVirtualScreens
 * @tc.desc: DMS numbers the virtual screens that a client does not give an id, starting with the
 *           first id that is reserved for virtual screens
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersIdsInSequenceForNewVirtualScreens, TestSize.Level1)
{
    EXPECT_EQ(CreateVirtualScreen(), FIRST_VIRTUAL_SCREEN_ID);
    EXPECT_EQ(CreateVirtualScreen(), FIRST_VIRTUAL_SCREEN_ID + 1);
    EXPECT_EQ(CreateVirtualScreen(), FIRST_VIRTUAL_SCREEN_ID + 2);
}

/**
 * @tc.name: AnswersTheNewScreenAsAVirtualScreen
 * @tc.desc: DMS answers the new screen as a virtual screen that is not one of the physical
 *           screens of the device
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersTheNewScreenAsAVirtualScreen, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    std::vector<ScreenId> physicalScreenIds;
    ASSERT_EQ(Dms().GetPhysicalScreenIds(physicalScreenIds), DMError::DM_OK);

    const sptr<ScreenInfo> info = Dms().GetScreenInfoById(screenId);
    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->GetType(), ScreenType::VIRTUAL);
    EXPECT_FALSE(Dms().GetIsRealScreen(screenId));
    EXPECT_THAT(physicalScreenIds, ElementsAre(BUILT_IN_SCREEN_ID));
}

/**
 * @tc.name: AnswersTheSizeThatTheClientAskedFor
 * @tc.desc: DMS answers a display for the new screen whose size is the size that the client named
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersTheSizeThatTheClientAskedFor, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();

    EXPECT_EQ(SizeOfDisplay(Dms(), screenId), (DisplaySize{ VIRTUAL_SCREEN_WIDTH, VIRTUAL_SCREEN_HEIGHT }));
}

/**
 * @tc.name: ReportsTheNewScreenToTheDisplayManagerClients
 * @tc.desc: DMS reports the new screen to the display manager clients and tells them that
 *           something captures the screen. It does not report the screen to the client of the
 *           SceneBoard yet: the client learns of a virtual screen when the screen shows something
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, ReportsTheNewScreenToTheDisplayManagerClients, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), OnScreenConnect(_)).Times(1);
    EXPECT_CALL(DisplayAgent(), NotifyCaptureStatusChanged(true)).Times(1);
    EXPECT_CALL(SceneBoardClient(), OnScreenConnectionChanged(_, _)).Times(0);

    const ScreenId screenId = CreateVirtualScreen();
    RunPendingTasks();

    EXPECT_NE(Dms().GetScreenInfoById(screenId).GetRefPtr(), nullptr);
}

/**
 * @tc.name: PassesTheSizeAndTheNameToRenderService
 * @tc.desc: DMS passes the size and the name that the client named to RenderService, which knows
 *           the new screen by an id of its own
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, PassesTheSizeAndTheNameToRenderService, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen(VirtualScreenOptionOf("recorder"));

    const RsStub::Call* call = RsStub::Instance().LastCall("CreateVirtualScreen", BUILT_IN_SCREEN_ID);
    ASSERT_NE(call, nullptr) << "DMS did not tell RenderService to create the screen for the built-in screen";
    EXPECT_EQ(call->arg0, VIRTUAL_SCREEN_WIDTH);
    EXPECT_EQ(call->arg1, VIRTUAL_SCREEN_HEIGHT);
    EXPECT_EQ(call->text, "recorder");
    ScreenId rsScreenId = SCREEN_ID_INVALID;
    ASSERT_TRUE(Dms().ConvertScreenIdToRsScreenId(screenId, rsScreenId));
    EXPECT_EQ(rsScreenId, FIRST_RS_VIRTUAL_SCREEN_ID);
}

/**
 * @tc.name: PassesTheRenderSizeToRenderServiceWhenTheClientNamesOne
 * @tc.desc: A client names a size for what it renders into the screen besides the size of the
 *           screen. DMS passes the render size to RenderService and answers the size of the screen
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, PassesTheRenderSizeToRenderServiceWhenTheClientNamesOne, TestSize.Level1)
{
    VirtualScreenOption option = VirtualScreenOptionOf();
    option.renderWidth_ = 1920;
    option.renderHeight_ = 1080;

    const ScreenId screenId = CreateVirtualScreen(option);

    const RsStub::Call* call = RsStub::Instance().LastCall("CreateVirtualScreen", BUILT_IN_SCREEN_ID);
    ASSERT_NE(call, nullptr);
    EXPECT_EQ(call->arg0, 1920);
    EXPECT_EQ(call->arg1, 1080);
    EXPECT_EQ(SizeOfDisplay(Dms(), screenId), (DisplaySize{ VIRTUAL_SCREEN_WIDTH, VIRTUAL_SCREEN_HEIGHT }));
}

/**
 * @tc.name: CreatesAVirtualScreenForAnApplicationWithThePermissionForIt
 * @tc.desc: An application that is not a system application may create a virtual screen with the
 *           permission that is made for it
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, CreatesAVirtualScreenForAnApplicationWithThePermissionForIt, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP, { ACCESS_VIRTUAL_SCREEN_PERMISSION });

    EXPECT_EQ(CreateVirtualScreen(), FIRST_VIRTUAL_SCREEN_ID);
}

/**
 * @tc.name: UsesTheIdThatTheClientChose
 * @tc.desc: A client gives an id for its virtual screen. DMS answers that id and answers the
 *           screen by it
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, UsesTheIdThatTheClientChose, TestSize.Level1)
{
    VirtualScreenOption option = VirtualScreenOptionOf();
    option.screenId_ = CHOSEN_SCREEN_ID;

    EXPECT_EQ(CreateVirtualScreen(option), CHOSEN_SCREEN_ID);
    EXPECT_NE(Dms().GetScreenInfoById(CHOSEN_SCREEN_ID).GetRefPtr(), nullptr);
}

/**
 * @tc.name: AnswersErrorWhenTheIdThatTheClientChoseIsInUse
 * @tc.desc: A client gives the id of a virtual screen that exists. DMS answers no screen and an
 *           error
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersErrorWhenTheIdThatTheClientChoseIsInUse, TestSize.Level1)
{
    VirtualScreenOption option = VirtualScreenOptionOf();
    option.screenId_ = CHOSEN_SCREEN_ID;
    ASSERT_EQ(CreateVirtualScreen(option), CHOSEN_SCREEN_ID);

    DMError errorCode = DMError::DM_OK;
    EXPECT_EQ(Dms().CreateVirtualScreen(option, nullptr, &errorCode), SCREEN_ID_INVALID);
    EXPECT_EQ(errorCode, DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersNoScreenWhenRenderServiceDoesNotSupportTheHdrMode
 * @tc.desc: RenderService does not support the HDR mode that the client named. DMS answers no
 *           screen and the error that says so
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersNoScreenWhenRenderServiceDoesNotSupportTheHdrMode, TestSize.Level1)
{
    RsStub::Instance().SetResult("CreateVirtualScreen", static_cast<int32_t>(StatusCode::HDR_NOT_SUPPORT));

    DMError errorCode = DMError::DM_OK;
    EXPECT_EQ(Dms().CreateVirtualScreen(VirtualScreenOptionOf(), nullptr, &errorCode), SCREEN_ID_INVALID);
    EXPECT_EQ(errorCode, DMError::DM_ERROR_HDR_NOT_SUPPORT);
}

/**
 * @tc.name: AnswersNoScreenWhenRenderServiceCannotCreateTheScreen
 * @tc.desc: RenderService cannot create the screen. DMS answers no screen, an error and no screen
 *           from then on
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersNoScreenWhenRenderServiceCannotCreateTheScreen, TestSize.Level1)
{
    RsStub::Instance().SetResult("CreateVirtualScreen", RENDER_SERVICE_ERROR);

    DMError errorCode = DMError::DM_OK;
    EXPECT_EQ(Dms().CreateVirtualScreen(VirtualScreenOptionOf(), nullptr, &errorCode), SCREEN_ID_INVALID);
    EXPECT_EQ(errorCode, DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().GetScreenInfoById(FIRST_VIRTUAL_SCREEN_ID).GetRefPtr(), nullptr);
}

// A phone. The caller is a system application that may not capture the screen.
class VirtualScreenCallerTest : public DmsHostTestBase {
protected:
    // Asks DMS for a virtual screen and answers what it answered, with the error code.
    ScreenId AskForVirtualScreen(DMError& errorCode)
    {
        return Dms().CreateVirtualScreen(VirtualScreenOptionOf(), nullptr, &errorCode);
    }
};

/**
 * @tc.name: AnswersNoScreenToASystemApplicationWithoutThePermissionToCapture
 * @tc.desc: A system application that may not capture the screen asks DMS for a virtual screen.
 *           DMS answers that it has no permission and creates no screen
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenCallerTest, AnswersNoScreenToASystemApplicationWithoutThePermissionToCapture, TestSize.Level1)
{
    DMError errorCode = DMError::DM_OK;

    const ScreenId screenId = AskForVirtualScreen(errorCode);

    EXPECT_EQ(screenId, ERROR_ID_NO_PERMISSION);
    EXPECT_EQ(errorCode, DMError::DM_ERROR_INVALID_PERMISSION);
    std::vector<sptr<ScreenInfo>> screenInfos;
    ASSERT_EQ(Dms().GetAllScreenInfos(screenInfos), DMError::DM_OK);
    EXPECT_THAT(screenInfos, SizeIs(1));
}

/**
 * @tc.name: AnswersNoScreenToAnApplicationThatIsNotASystemApplication
 * @tc.desc: An application that is not a system application and has no permission for virtual
 *           screens asks DMS for one. DMS answers an error and creates no screen
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenCallerTest, AnswersNoScreenToAnApplicationThatIsNotASystemApplication, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    DMError errorCode = DMError::DM_OK;

    EXPECT_EQ(AskForVirtualScreen(errorCode), ERROR_ID_NOT_SYSTEM_APP);
    EXPECT_EQ(errorCode, DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: AnswersNoScreenToTheDaemonOfTheDebuggingConnection
 * @tc.desc: The daemon of the debugging connection may not capture the screen, so DMS answers it
 *           as it answers a system application without the permission
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenCallerTest, AnswersNoScreenToTheDaemonOfTheDebuggingConnection, TestSize.Level1)
{
    const CallerScope caller(CallerKind::HDCD);
    DMError errorCode = DMError::DM_OK;

    EXPECT_EQ(AskForVirtualScreen(errorCode), ERROR_ID_NO_PERMISSION);
    EXPECT_EQ(errorCode, DMError::DM_ERROR_INVALID_PERMISSION);
}

/**
 * @tc.name: RemovesTheVirtualScreen
 * @tc.desc: A client removes a virtual screen. DMS answers success and answers neither the screen
 *           nor its display from then on
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, RemovesTheVirtualScreen, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();

    EXPECT_EQ(Dms().DestroyVirtualScreen(screenId, false), DMError::DM_OK);

    EXPECT_EQ(Dms().GetScreenInfoById(screenId).GetRefPtr(), nullptr);
    EXPECT_EQ(Dms().GetDisplayInfoById(screenId).GetRefPtr(), nullptr);
}

/**
 * @tc.name: ReportsTheRemovalOfTheVirtualScreen
 * @tc.desc: DMS reports to the display manager clients that the display and the screen are gone,
 *           to the client of the SceneBoard which virtual screen of RenderService went, and to
 *           the display manager clients that nothing captures the screen any more
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, ReportsTheRemovalOfTheVirtualScreen, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    RunPendingTasks();
    EXPECT_CALL(DisplayAgent(), OnDisplayDestroy(screenId)).Times(1);
    EXPECT_CALL(DisplayAgent(), OnScreenDisconnect(screenId)).Times(1);
    EXPECT_CALL(SceneBoardClient(), OnVirtualScreenDisconnected(FIRST_RS_VIRTUAL_SCREEN_ID)).Times(1);
    EXPECT_CALL(DisplayAgent(), NotifyCaptureStatusChanged(false)).Times(1);

    ASSERT_EQ(Dms().DestroyVirtualScreen(screenId, false), DMError::DM_OK);
    RunPendingTasks();
}

/**
 * @tc.name: GoesOnTellingThatSomethingCapturesTheScreenWhileAVirtualScreenRemains
 * @tc.desc: A client removes one of two virtual screens. DMS tells the display manager clients
 *           that something still captures the screen
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, GoesOnTellingThatSomethingCapturesTheScreenWhileAVirtualScreenRemains, TestSize.Level1)
{
    ASSERT_EQ(CreateVirtualScreen(), FIRST_VIRTUAL_SCREEN_ID);
    const ScreenId secondScreenId = CreateVirtualScreen();
    RunPendingTasks();
    EXPECT_CALL(DisplayAgent(), NotifyCaptureStatusChanged(true)).Times(1);
    EXPECT_CALL(DisplayAgent(), NotifyCaptureStatusChanged(false)).Times(0);

    ASSERT_EQ(Dms().DestroyVirtualScreen(secondScreenId, false), DMError::DM_OK);
    RunPendingTasks();

    EXPECT_NE(Dms().GetScreenInfoById(FIRST_VIRTUAL_SCREEN_ID).GetRefPtr(), nullptr);
}

/**
 * @tc.name: AnswersErrorWhenAClientRemovesAScreenThatIsNotAVirtualScreen
 * @tc.desc: A client removes the built-in screen or a screen that does not exist. DMS answers an
 *           error, and the built-in screen remains
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersErrorWhenAClientRemovesAScreenThatIsNotAVirtualScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().DestroyVirtualScreen(BUILT_IN_SCREEN_ID, false), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().DestroyVirtualScreen(UNKNOWN_SCREEN_ID, false), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_NE(Dms().GetScreenInfoById(BUILT_IN_SCREEN_ID).GetRefPtr(), nullptr);
}

/**
 * @tc.name: AnswersErrorToACallerThatIsNotASystemApplication
 * @tc.desc: An application that is not a system application removes a virtual screen as a system
 *           application would. DMS answers an error and the screen remains
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersErrorToACallerThatIsNotASystemApplication, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    {
        const CallerScope caller(CallerKind::NON_SYSTEM_APP);
        EXPECT_EQ(Dms().DestroyVirtualScreen(screenId, false), DMError::DM_ERROR_NOT_SYSTEM_APP);
    }

    EXPECT_NE(Dms().GetScreenInfoById(screenId).GetRefPtr(), nullptr);
}

/**
 * @tc.name: LetsAnApplicationWithThePermissionRemoveAVirtualScreen
 * @tc.desc: An application that is not a system application removes a virtual screen as such an
 *           application, with the permission that is made for it. DMS removes the screen
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, LetsAnApplicationWithThePermissionRemoveAVirtualScreen, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    const CallerScope caller(CallerKind::NON_SYSTEM_APP, { ACCESS_VIRTUAL_SCREEN_PERMISSION });

    EXPECT_EQ(Dms().DestroyVirtualScreen(screenId, true), DMError::DM_OK);
}

/**
 * @tc.name: AnswersErrorToAnApplicationWithoutThePermissionWhenItRemovesAVirtualScreen
 * @tc.desc: An application that is not a system application removes a virtual screen as such an
 *           application without the permission that is made for it. DMS answers an error
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersErrorToAnApplicationWithoutThePermissionWhenItRemovesAVirtualScreen,
    TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().DestroyVirtualScreen(screenId, true), DMError::DM_ERROR_INVALID_PERMISSION);
}

/**
 * @tc.name: PassesTheSurfaceOfAVirtualScreenToRenderService
 * @tc.desc: A client gives DMS the surface that it renders into. DMS passes the surface to
 *           RenderService for the virtual screen that RenderService knows
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, PassesTheSurfaceOfAVirtualScreenToRenderService, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    const sptr<BufferProducer> producer = new BufferProducer();

    EXPECT_EQ(Dms().SetVirtualScreenSurface(screenId, producer), DMError::DM_OK);

    EXPECT_TRUE(RenderServiceWasCalled("SetVirtualScreenSurface"));
}

/**
 * @tc.name: PassesAnAddedSurfaceAndWhereItIsShownToRenderService
 * @tc.desc: A client adds a surface to a virtual screen together with the area of the screen that
 *           the surface is shown in. DMS passes both to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, PassesAnAddedSurfaceAndWhereItIsShownToRenderService, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    const sptr<BufferProducer> producer = new BufferProducer();

    EXPECT_EQ(Dms().AddVirtualScreenSurface(screenId, producer, DMRect{ 10, 20, 100, 200 }), DMError::DM_OK);

    const RsStub::Call* call = LastRenderServiceCall("AddVirtualScreenSurface");
    ASSERT_NE(call, nullptr);
    EXPECT_EQ(call->arg0, 1);
    // The area of the first surface: its left, its top, its width and its height.
    EXPECT_THAT(call->ids, ElementsAre(10, 20, 100, 200));
}

/**
 * @tc.name: PassesARemovedSurfaceToRenderService
 * @tc.desc: A client takes a surface away from a virtual screen. DMS passes the surface to
 *           RenderService as the one to take away
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, PassesARemovedSurfaceToRenderService, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    const sptr<BufferProducer> producer = new BufferProducer();

    EXPECT_EQ(Dms().RemoveVirtualScreenSurface(screenId, producer), DMError::DM_OK);

    const RsStub::Call* call = LastRenderServiceCall("RemoveVirtualScreenSurface");
    ASSERT_NE(call, nullptr);
    EXPECT_EQ(call->arg0, 1);
}

/**
 * @tc.name: AnswersErrorForNoSurface
 * @tc.desc: A client passes no surface. DMS answers an error and passes nothing to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersErrorForNoSurface, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();

    EXPECT_EQ(Dms().SetVirtualScreenSurface(screenId, nullptr), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().AddVirtualScreenSurface(screenId, nullptr, DMRect{}), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().RemoveVirtualScreenSurface(screenId, nullptr), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_FALSE(RenderServiceWasCalled("SetVirtualScreenSurface"));
    EXPECT_FALSE(RenderServiceWasCalled("AddVirtualScreenSurface"));
    EXPECT_FALSE(RenderServiceWasCalled("RemoveVirtualScreenSurface"));
}

/**
 * @tc.name: AnswersErrorForASurfaceOfAScreenThatDoesNotExist
 * @tc.desc: A client passes a surface for a screen that does not exist. DMS answers an error and
 *           passes nothing to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersErrorForASurfaceOfAScreenThatDoesNotExist, TestSize.Level1)
{
    const sptr<BufferProducer> producer = new BufferProducer();

    EXPECT_EQ(Dms().SetVirtualScreenSurface(UNKNOWN_SCREEN_ID, producer), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().AddVirtualScreenSurface(UNKNOWN_SCREEN_ID, producer, DMRect{}), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().RemoveVirtualScreenSurface(UNKNOWN_SCREEN_ID, producer), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_FALSE(RenderServiceWasCalled("SetVirtualScreenSurface"));
    EXPECT_FALSE(RenderServiceWasCalled("AddVirtualScreenSurface"));
    EXPECT_FALSE(RenderServiceWasCalled("RemoveVirtualScreenSurface"));
}

/**
 * @tc.name: AnswersErrorWhenRenderServiceRejectsTheSurface
 * @tc.desc: RenderService cannot take the surface of a virtual screen. DMS answers an error for
 *           setting, adding and removing a surface
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersErrorWhenRenderServiceRejectsTheSurface, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    const sptr<BufferProducer> producer = new BufferProducer();
    RsStub::Instance().SetResult("SetVirtualScreenSurface", RENDER_SERVICE_ERROR);
    RsStub::Instance().SetResult("AddVirtualScreenSurface", RENDER_SERVICE_ERROR);
    RsStub::Instance().SetResult("RemoveVirtualScreenSurface", RENDER_SERVICE_ERROR);

    EXPECT_EQ(Dms().SetVirtualScreenSurface(screenId, producer), DMError::DM_ERROR_RENDER_SERVICE_FAILED);
    EXPECT_EQ(Dms().AddVirtualScreenSurface(screenId, producer, DMRect{}), DMError::DM_ERROR_RENDER_SERVICE_FAILED);
    EXPECT_EQ(Dms().RemoveVirtualScreenSurface(screenId, producer), DMError::DM_ERROR_RENDER_SERVICE_FAILED);
}

/**
 * @tc.name: AnswersTheNewSizeAfterTheClientResizedTheScreen
 * @tc.desc: A client resizes a virtual screen. DMS passes the new size to RenderService and
 *           answers it as the size of the display from then on
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersTheNewSizeAfterTheClientResizedTheScreen, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();

    ASSERT_EQ(Dms().ResizeVirtualScreen(screenId, NEW_WIDTH, NEW_HEIGHT, 0, 0), DMError::DM_OK);

    const RsStub::Call* call = LastRenderServiceCall("ResizeVirtualScreen");
    ASSERT_NE(call, nullptr);
    EXPECT_EQ(call->arg0, NEW_WIDTH);
    EXPECT_EQ(call->arg1, NEW_HEIGHT);
    EXPECT_EQ(SizeOfDisplay(Dms(), screenId), (DisplaySize{ NEW_WIDTH, NEW_HEIGHT }));
}

/**
 * @tc.name: PassesTheRenderSizeToRenderServiceWhenTheClientResizesTheScreen
 * @tc.desc: A client resizes a virtual screen and names the size of what it renders into it.
 *           DMS passes the render size to RenderService and answers the other size for the display
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, PassesTheRenderSizeToRenderServiceWhenTheClientResizesTheScreen, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();

    ASSERT_EQ(Dms().ResizeVirtualScreen(screenId, NEW_WIDTH, NEW_HEIGHT, 320, 240), DMError::DM_OK);

    const RsStub::Call* call = LastRenderServiceCall("ResizeVirtualScreen");
    ASSERT_NE(call, nullptr);
    EXPECT_EQ(call->arg0, 320);
    EXPECT_EQ(call->arg1, 240);
    EXPECT_EQ(SizeOfDisplay(Dms(), screenId), (DisplaySize{ NEW_WIDTH, NEW_HEIGHT }));
}

/**
 * @tc.name: AnswersErrorForTheSizeThatTheScreenHas
 * @tc.desc: A client resizes a virtual screen to the size that it has. DMS answers an error and
 *           passes nothing to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersErrorForTheSizeThatTheScreenHas, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();

    EXPECT_EQ(Dms().ResizeVirtualScreen(screenId, VIRTUAL_SCREEN_WIDTH, VIRTUAL_SCREEN_HEIGHT, 0, 0),
        DMError::DM_ERROR_NULLPTR);
    EXPECT_FALSE(RenderServiceWasCalled("ResizeVirtualScreen"));
}

/**
 * @tc.name: AnswersErrorWhenAClientResizesAScreenThatIsNotAVirtualScreen
 * @tc.desc: A client resizes the built-in screen or a screen that does not exist as if it was a
 *           virtual screen. DMS answers an error and passes nothing to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersErrorWhenAClientResizesAScreenThatIsNotAVirtualScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().ResizeVirtualScreen(BUILT_IN_SCREEN_ID, NEW_WIDTH, NEW_HEIGHT, 0, 0), DMError::DM_ERROR_NULLPTR);
    EXPECT_EQ(Dms().ResizeVirtualScreen(UNKNOWN_SCREEN_ID, NEW_WIDTH, NEW_HEIGHT, 0, 0), DMError::DM_ERROR_NULLPTR);
    EXPECT_FALSE(RenderServiceWasCalled("ResizeVirtualScreen"));
}

/**
 * @tc.name: AnswersErrorWhenRenderServiceCannotResizeTheScreen
 * @tc.desc: RenderService cannot resize a virtual screen. DMS answers an error and goes on
 *           answering the size that the display had
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersErrorWhenRenderServiceCannotResizeTheScreen, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    RsStub::Instance().SetResult("ResizeVirtualScreen", RENDER_SERVICE_ERROR);

    EXPECT_EQ(Dms().ResizeVirtualScreen(screenId, NEW_WIDTH, NEW_HEIGHT, 0, 0),
        DMError::DM_ERROR_RENDER_SERVICE_FAILED);
    EXPECT_EQ(SizeOfDisplay(Dms(), screenId), (DisplaySize{ VIRTUAL_SCREEN_WIDTH, VIRTUAL_SCREEN_HEIGHT }));
}

/**
 * @tc.name: AnswersTheDefaultFlagOfANewVirtualScreen
 * @tc.desc: A virtual screen is neither the screen of a cast nor one that was set apart. DMS
 *           answers the default flag for a new virtual screen
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersTheDefaultFlagOfANewVirtualScreen, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();

    EXPECT_EQ(Dms().GetVirtualScreenFlag(screenId), VirtualScreenFlag::DEFAULT);
}

/**
 * @tc.name: AnswersTheFlagThatTheClientNamedWhenItCreatedTheScreen
 * @tc.desc: A client creates a virtual screen as the screen of a cast. DMS answers the flag of a
 *           cast for the screen
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersTheFlagThatTheClientNamedWhenItCreatedTheScreen, TestSize.Level1)
{
    VirtualScreenOption option = VirtualScreenOptionOf();
    option.virtualScreenFlag_ = VirtualScreenFlag::CAST;

    const ScreenId screenId = CreateVirtualScreen(option);

    EXPECT_EQ(Dms().GetVirtualScreenFlag(screenId), VirtualScreenFlag::CAST);
}

/**
 * @tc.name: AnswersTheFlagThatAClientSet
 * @tc.desc: A client sets the flag of a virtual screen. DMS answers the flag from then on
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersTheFlagThatAClientSet, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();

    ASSERT_EQ(Dms().SetVirtualScreenFlag(screenId, VirtualScreenFlag::CAST), DMError::DM_OK);

    EXPECT_EQ(Dms().GetVirtualScreenFlag(screenId), VirtualScreenFlag::CAST);
}

/**
 * @tc.name: AnswersErrorForAFlagThatDoesNotExist
 * @tc.desc: A client sets a flag that is not one of the flags of a virtual screen. DMS answers an
 *           error and goes on answering the flag that the screen had
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersErrorForAFlagThatDoesNotExist, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();

    EXPECT_EQ(Dms().SetVirtualScreenFlag(screenId, VirtualScreenFlag::MAX), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().GetVirtualScreenFlag(screenId), VirtualScreenFlag::DEFAULT);
}

/**
 * @tc.name: AnswersTheDefaultFlagForAScreenThatDoesNotExist
 * @tc.desc: A client asks for the flag of a screen that does not exist. DMS answers the default
 *           flag, and answers an error when the client sets a flag for the screen
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersTheDefaultFlagForAScreenThatDoesNotExist, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetVirtualScreenFlag(UNKNOWN_SCREEN_ID), VirtualScreenFlag::DEFAULT);
    EXPECT_EQ(Dms().SetVirtualScreenFlag(UNKNOWN_SCREEN_ID, VirtualScreenFlag::CAST), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersErrorToACallerThatIsNotASystemApplicationForTheFlag
 * @tc.desc: An application that is not a system application sets the flag of a virtual screen.
 *           DMS answers an error, answers the default flag when asked, and leaves the flag as it
 *           was
 * @tc.type: FUNC
 */
HWTEST_F(VirtualScreenTest, AnswersErrorToACallerThatIsNotASystemApplicationForTheFlag, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    {
        const CallerScope caller(CallerKind::NON_SYSTEM_APP);
        EXPECT_EQ(Dms().SetVirtualScreenFlag(screenId, VirtualScreenFlag::CAST), DMError::DM_ERROR_NOT_SYSTEM_APP);
        EXPECT_EQ(Dms().GetVirtualScreenFlag(screenId), VirtualScreenFlag::DEFAULT);
    }

    EXPECT_EQ(Dms().GetVirtualScreenFlag(screenId), VirtualScreenFlag::DEFAULT);
}

// A phone whose built-in screen is shown on a virtual screen.
using MirroredVirtualScreenGroupTest = MirroredVirtualScreenTestBase;

/**
 * @tc.name: TakesAVirtualScreenOutOfTheScreenGroup
 * @tc.desc: The built-in screen is shown on a virtual screen. A client takes the virtual screen
 *           out of the screen group. DMS answers the group with the built-in screen only from
 *           then on, answers the virtual screen without a group and reports the change to the
 *           display manager clients
 * @tc.type: FUNC
 */
HWTEST_F(MirroredVirtualScreenGroupTest, TakesAVirtualScreenOutOfTheScreenGroup, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateMirroredVirtualScreen();
    EXPECT_CALL(DisplayAgent(), OnScreenGroupChange(_, _, ScreenGroupChangeEvent::REMOVE_FROM_GROUP)).Times(1);

    Dms().RemoveVirtualScreenFromGroup({ virtualScreenId });
    RunPendingTasks();

    const sptr<ScreenGroupInfo> group = Dms().GetScreenGroupInfoById(FIRST_GROUP_ID);
    ASSERT_NE(group, nullptr);
    EXPECT_THAT(group->GetChildren(), ElementsAre(BUILT_IN_SCREEN_ID));
    const sptr<ScreenInfo> info = Dms().GetScreenInfoById(virtualScreenId);
    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->GetParentId(), SCREEN_ID_INVALID);
}

/**
 * @tc.name: LeavesTheBuiltInScreenInTheScreenGroup
 * @tc.desc: A client asks DMS to take the built-in screen out of the screen group as if it was a
 *           virtual screen. DMS leaves the group as it was and reports no change
 * @tc.type: FUNC
 */
HWTEST_F(MirroredVirtualScreenGroupTest, LeavesTheBuiltInScreenInTheScreenGroup, TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateMirroredVirtualScreen();
    EXPECT_CALL(DisplayAgent(), OnScreenGroupChange(_, _, ScreenGroupChangeEvent::REMOVE_FROM_GROUP)).Times(0);

    Dms().RemoveVirtualScreenFromGroup({ BUILT_IN_SCREEN_ID });
    RunPendingTasks();

    const sptr<ScreenGroupInfo> group = Dms().GetScreenGroupInfoById(FIRST_GROUP_ID);
    ASSERT_NE(group, nullptr);
    EXPECT_THAT(group->GetChildren(), UnorderedElementsAre(BUILT_IN_SCREEN_ID, virtualScreenId));
}

/**
 * @tc.name: DoesNotChangeTheScreenGroupForACallerThatIsNotASystemApplication
 * @tc.desc: An application that is not a system application asks DMS to take a virtual screen out
 *           of the screen group. DMS leaves the group as it was and reports no change
 * @tc.type: FUNC
 */
HWTEST_F(MirroredVirtualScreenGroupTest, DoesNotChangeTheScreenGroupForACallerThatIsNotASystemApplication,
    TestSize.Level1)
{
    const ScreenId virtualScreenId = CreateMirroredVirtualScreen();
    EXPECT_CALL(DisplayAgent(), OnScreenGroupChange(_, _, ScreenGroupChangeEvent::REMOVE_FROM_GROUP)).Times(0);
    {
        const CallerScope caller(CallerKind::NON_SYSTEM_APP);
        Dms().RemoveVirtualScreenFromGroup({ virtualScreenId });
    }
    RunPendingTasks();

    const sptr<ScreenGroupInfo> group = Dms().GetScreenGroupInfoById(FIRST_GROUP_ID);
    ASSERT_NE(group, nullptr);
    EXPECT_THAT(group->GetChildren(), UnorderedElementsAre(BUILT_IN_SCREEN_ID, virtualScreenId));
}
} // namespace OHOS::Rosen
