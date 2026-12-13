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
 * The requests about windows that protect their content and about windows that cover the display.
 *
 * A window protects its content when the application does not want it to be captured or cast, for
 * example a window for paying. The SceneBoard tells DMS which displays show such a window, with
 * SetScreenPrivacyState() and SetPrivacyStateByDisplayId(), and which windows of a display protect
 * their content, with SetScreenPrivacyWindowList(). The clients of DMS ask whether a display shows
 * such a window with HasPrivateWindow().
 *
 * A display that shows such a window can be covered by a mask wherever it is shown to another
 * device: SetScreenPrivacyMaskImage() gives RenderService the mask. A virtual screen that a device
 * adds must not show the windows that protect their content at all: SetScreenSkipProtectedWindow()
 * tells RenderService so.
 *
 * A window covers the display when the application draws behind the bars at its edges. DMS does
 * not know the windows: it asks the SceneBoard when a client asks with HasImmersiveWindow().
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "caller_identity.h"
#include "dms_host_test_base.h"
#include "graphic_2d/pixel_map.h"
#include "ipc/ipc_object_stub.h"
#include "graphic_2d/rs_stub.h"
#include "stub_reset.h"
#include "virtual_screen_fixture.h"
#include "wms/wms_stub.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::BUILT_IN_SCREEN_ID;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DmsHostTestBase;
using DmsHostTest::FIRST_RS_VIRTUAL_SCREEN_ID;
using DmsHostTest::FIRST_VIRTUAL_SCREEN_ID;
using DmsHostTest::RsStub;
using DmsHostTest::VirtualScreenOptionOf;
using DmsHostTest::VirtualScreenTestBase;
using DmsHostTest::WmsStub;

namespace {
// A display that does not exist on the device.
constexpr DisplayId UNKNOWN_DISPLAY = 50;

// The names of the windows of a display that protect their content.
const std::vector<std::string> PRIVATE_WINDOWS{ "dms_host_test.pay", "dms_host_test.chat" };

// What DMS told the window manager service about the tags of the windows of a screen, in order.
std::vector<std::string> ReportsOfTheTagsToTheWindowManager()
{
    return WmsStub::Instance().Calls("SetScreenPrivacyWindowTagSwitch");
}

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
} // namespace

// SetScreenPrivacyState() and HasPrivateWindow(): whether the default display shows a window that
// protects its content.
class PrivateWindowStateTest : public DmsHostTestBase {
protected:
    // Whether DMS answers that the display shows a window that protects its content.
    bool DisplayShowsPrivateWindow()
    {
        bool hasPrivateWindow = true;
        EXPECT_EQ(Dms().HasPrivateWindow(BUILT_IN_SCREEN_ID, hasPrivateWindow), DMError::DM_OK);
        return hasPrivateWindow;
    }
};

/**
 * @tc.name: AnswersNoProtectedWindowAtTheStart
 * @tc.desc: The SceneBoard told DMS nothing about windows that protect their content. DMS answers
 *           that the display shows none.
 * @tc.type: FUNC
 */
HWTEST_F(PrivateWindowStateTest, AnswersNoProtectedWindowAtTheStart, TestSize.Level1)
{
    EXPECT_FALSE(DisplayShowsPrivateWindow());
}

/**
 * @tc.name: AnswersTheStateThatTheSceneBoardReported
 * @tc.desc: DMS answers the state that the SceneBoard reported for the default display: that it
 *           shows a window that protects its content, and then that it shows none.
 * @tc.type: FUNC
 */
HWTEST_F(PrivateWindowStateTest, AnswersTheStateThatTheSceneBoardReported, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyPrivateWindowStateChanged(_)).Times(AnyNumber());

    Dms().SetScreenPrivacyState(true);
    EXPECT_TRUE(DisplayShowsPrivateWindow());

    Dms().SetScreenPrivacyState(false);
    EXPECT_FALSE(DisplayShowsPrivateWindow());
}

/**
 * @tc.name: ReportsTheStateToTheListeners
 * @tc.desc: DMS reports the state that the SceneBoard reported to the clients that registered a
 *           listener for it.
 * @tc.type: FUNC
 */
HWTEST_F(PrivateWindowStateTest, ReportsTheStateToTheListeners, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyPrivateWindowStateChanged(true)).Times(1);
    Dms().SetScreenPrivacyState(true);

    EXPECT_CALL(DisplayAgent(), NotifyPrivateWindowStateChanged(false)).Times(1);
    Dms().SetScreenPrivacyState(false);
}

/**
 * @tc.name: TakesNoStateFromAClientThatIsNotASystemApplication
 * @tc.desc: Only the SceneBoard and the shell tool know the windows of the displays. DMS reports
 *           nothing and keeps the state for another client.
 * @tc.type: FUNC
 */
HWTEST_F(PrivateWindowStateTest, TakesNoStateFromAClientThatIsNotASystemApplication, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyPrivateWindowStateChanged(_)).Times(0);
    {
        const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
        Dms().SetScreenPrivacyState(true);
    }

    EXPECT_FALSE(DisplayShowsPrivateWindow());
}

/**
 * @tc.name: AnswersNotSystemAppToAClientThatIsNotASystemApplication
 * @tc.desc: Only a system application or the shell tool may ask whether a display shows a window
 *           that protects its content. DMS answers DM_ERROR_NOT_SYSTEM_APP to another client.
 * @tc.type: FUNC
 */
HWTEST_F(PrivateWindowStateTest, AnswersNotSystemAppToAClientThatIsNotASystemApplication, TestSize.Level1)
{
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    bool hasPrivateWindow = false;
    EXPECT_EQ(Dms().HasPrivateWindow(BUILT_IN_SCREEN_ID, hasPrivateWindow), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: AnswersAnErrorForADisplayThatDoesNotExist
 * @tc.desc: DMS answers DM_ERROR_INVALID_PARAM when a client asks about a display that does not
 *           exist.
 * @tc.type: FUNC
 */
HWTEST_F(PrivateWindowStateTest, AnswersAnErrorForADisplayThatDoesNotExist, TestSize.Level1)
{
    bool hasPrivateWindow = false;
    EXPECT_EQ(Dms().HasPrivateWindow(UNKNOWN_DISPLAY, hasPrivateWindow), DMError::DM_ERROR_INVALID_PARAM);
}

// SetPrivacyStateByDisplayId(): the state of each display.
class PrivateStateOfDisplaysTest : public DmsHostTestBase {
protected:
    bool DisplayShowsPrivateWindow()
    {
        bool hasPrivateWindow = true;
        EXPECT_EQ(Dms().HasPrivateWindow(BUILT_IN_SCREEN_ID, hasPrivateWindow), DMError::DM_OK);
        return hasPrivateWindow;
    }
};

/**
 * @tc.name: TakesTheStateOfEachDisplay
 * @tc.desc: The SceneBoard reports the state of each display. DMS answers the state of the
 *           display, and reports the state to the listeners when it changes.
 * @tc.type: FUNC
 */
HWTEST_F(PrivateStateOfDisplaysTest, TakesTheStateOfEachDisplay, TestSize.Level1)
{
    std::unordered_map<DisplayId, bool> states = { { BUILT_IN_SCREEN_ID, true } };
    EXPECT_CALL(DisplayAgent(), NotifyPrivateWindowStateChanged(true)).Times(1);
    Dms().SetPrivacyStateByDisplayId(states);
    EXPECT_TRUE(DisplayShowsPrivateWindow());

    states = { { BUILT_IN_SCREEN_ID, false } };
    EXPECT_CALL(DisplayAgent(), NotifyPrivateWindowStateChanged(false)).Times(1);
    Dms().SetPrivacyStateByDisplayId(states);
    EXPECT_FALSE(DisplayShowsPrivateWindow());
}

/**
 * @tc.name: ReportsNothingWhenNoDisplayChanged
 * @tc.desc: DMS reports the state only when a display changes. A second report with the same
 *           states changes nothing.
 * @tc.type: FUNC
 */
HWTEST_F(PrivateStateOfDisplaysTest, ReportsNothingWhenNoDisplayChanged, TestSize.Level1)
{
    std::unordered_map<DisplayId, bool> states = { { BUILT_IN_SCREEN_ID, true } };
    Dms().SetPrivacyStateByDisplayId(states);
    testing::Mock::VerifyAndClearExpectations(&DisplayAgent());

    EXPECT_CALL(DisplayAgent(), NotifyPrivateWindowStateChanged(_)).Times(0);
    Dms().SetPrivacyStateByDisplayId(states);
    EXPECT_TRUE(DisplayShowsPrivateWindow());
}

/**
 * @tc.name: ReportsNothingForAnEmptyReport
 * @tc.desc: The SceneBoard reports the state of no display. DMS reports nothing and keeps the
 *           state of the display.
 * @tc.type: FUNC
 */
HWTEST_F(PrivateStateOfDisplaysTest, ReportsNothingForAnEmptyReport, TestSize.Level1)
{
    Dms().SetScreenPrivacyState(true);
    testing::Mock::VerifyAndClearExpectations(&DisplayAgent());

    std::unordered_map<DisplayId, bool> noStates;
    EXPECT_CALL(DisplayAgent(), NotifyPrivateWindowStateChanged(_)).Times(0);
    Dms().SetPrivacyStateByDisplayId(noStates);
    EXPECT_TRUE(DisplayShowsPrivateWindow());
}

/**
 * @tc.name: ReportsNothingForADisplayThatDoesNotExist
 * @tc.desc: DMS ignores a display that does not exist in the report of the SceneBoard: it reports
 *           nothing and keeps the state of the display.
 * @tc.type: FUNC
 */
HWTEST_F(PrivateStateOfDisplaysTest, ReportsNothingForADisplayThatDoesNotExist, TestSize.Level1)
{
    std::unordered_map<DisplayId, bool> states = { { UNKNOWN_DISPLAY, true } };
    EXPECT_CALL(DisplayAgent(), NotifyPrivateWindowStateChanged(_)).Times(0);
    Dms().SetPrivacyStateByDisplayId(states);

    EXPECT_FALSE(DisplayShowsPrivateWindow());
}

/**
 * @tc.name: TakesNoStateFromAClientThatIsNotASystemApplication
 * @tc.desc: Only the SceneBoard and the shell tool know the windows of the displays. DMS reports
 *           nothing and keeps the state for another client.
 * @tc.type: FUNC
 */
HWTEST_F(PrivateStateOfDisplaysTest, TakesNoStateFromAClientThatIsNotASystemApplication, TestSize.Level1)
{
    std::unordered_map<DisplayId, bool> states = { { BUILT_IN_SCREEN_ID, true } };
    EXPECT_CALL(DisplayAgent(), NotifyPrivateWindowStateChanged(_)).Times(0);
    {
        const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
        Dms().SetPrivacyStateByDisplayId(states);
    }

    EXPECT_FALSE(DisplayShowsPrivateWindow());
}

// SetScreenPrivacyWindowList(): the windows of a display that protect their content.
class ProtectedWindowListTest : public DmsHostTestBase {};

/**
 * @tc.name: ReportsTheWindowsOfADisplay
 * @tc.desc: DMS reports the windows of a display that protect their content to the clients that
 *           registered a listener for them.
 * @tc.type: FUNC
 */
HWTEST_F(ProtectedWindowListTest, ReportsTheWindowsOfADisplay, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyPrivateStateWindowListChanged(BUILT_IN_SCREEN_ID, PRIVATE_WINDOWS)).Times(1);

    Dms().SetScreenPrivacyWindowList(BUILT_IN_SCREEN_ID, PRIVATE_WINDOWS);
}

/**
 * @tc.name: ReportsNothingForADisplayThatDoesNotExist
 * @tc.desc: DMS reports nothing when the SceneBoard names a display that does not exist.
 * @tc.type: FUNC
 */
HWTEST_F(ProtectedWindowListTest, ReportsNothingForADisplayThatDoesNotExist, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyPrivateStateWindowListChanged(_, _)).Times(0);

    Dms().SetScreenPrivacyWindowList(UNKNOWN_DISPLAY, PRIVATE_WINDOWS);
}

/**
 * @tc.name: TakesNoWindowsFromAClientThatIsNotASystemApplication
 * @tc.desc: Only the SceneBoard and the shell tool know the windows of the displays. DMS reports
 *           nothing for another client.
 * @tc.type: FUNC
 */
HWTEST_F(ProtectedWindowListTest, TakesNoWindowsFromAClientThatIsNotASystemApplication, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyPrivateStateWindowListChanged(_, _)).Times(0);
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    Dms().SetScreenPrivacyWindowList(BUILT_IN_SCREEN_ID, PRIVATE_WINDOWS);
}

// HasImmersiveWindow(): whether a window covers the display.
class ImmersiveWindowTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersWhatTheSceneBoardSays
 * @tc.desc: DMS does not know the windows. It asks the SceneBoard whether a window covers the
 *           screen, and answers what the SceneBoard says.
 * @tc.type: FUNC
 */
HWTEST_F(ImmersiveWindowTest, AnswersWhatTheSceneBoardSays, TestSize.Level1)
{
    bool immersive = false;
    EXPECT_CALL(SceneBoardClient(), OnImmersiveStateChanged(BUILT_IN_SCREEN_ID, _))
        .WillOnce(SetArgReferee<1>(true));
    EXPECT_EQ(Dms().HasImmersiveWindow(BUILT_IN_SCREEN_ID, immersive), DMError::DM_OK);
    EXPECT_TRUE(immersive);

    EXPECT_CALL(SceneBoardClient(), OnImmersiveStateChanged(BUILT_IN_SCREEN_ID, _))
        .WillOnce(SetArgReferee<1>(false));
    EXPECT_EQ(Dms().HasImmersiveWindow(BUILT_IN_SCREEN_ID, immersive), DMError::DM_OK);
    EXPECT_FALSE(immersive);
}

/**
 * @tc.name: AnswersNotSystemAppToAClientThatIsNotASystemApplication
 * @tc.desc: Only a system application or the shell tool may ask whether a window covers the
 *           screen. DMS answers DM_ERROR_NOT_SYSTEM_APP to another client and does not ask the
 *           SceneBoard.
 * @tc.type: FUNC
 */
HWTEST_F(ImmersiveWindowTest, AnswersNotSystemAppToAClientThatIsNotASystemApplication, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnImmersiveStateChanged(_, _)).Times(0);
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    bool immersive = false;
    EXPECT_EQ(Dms().HasImmersiveWindow(BUILT_IN_SCREEN_ID, immersive), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

// GetBundleName(): the application that a screen belongs to.
class ScreenOwnerTest : public VirtualScreenTestBase {};

/**
 * @tc.name: AnswersTheApplicationThatTheScreenBelongsTo
 * @tc.desc: A virtual screen belongs to the application that asked for it. A client that uses
 *           the native screen manager names its application and gives DMS the object that tells DMS
 *           when the client is gone. DMS answers the name of the application for the display of the
 *           screen.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenOwnerTest, AnswersTheApplicationThatTheScreenBelongsTo, TestSize.Level1)
{
    VirtualScreenOption option = VirtualScreenOptionOf();
    option.caller_ = VirtualScreenCaller::NATIVE_SCREEN_MANAGER;
    option.bundleName_ = "dms_host_test.owner";
    const sptr<IRemoteObject> client = new IPCObjectStub(u"dms_host_test.client");
    DMError errorCode = DMError::DM_ERROR_UNKNOWN;
    const ScreenId screenId = Dms().CreateVirtualScreen(option, client, &errorCode);
    ASSERT_EQ(screenId, FIRST_VIRTUAL_SCREEN_ID);

    std::string bundleName;
    EXPECT_EQ(Dms().GetBundleName(screenId, bundleName), DMError::DM_OK);
    EXPECT_EQ(bundleName, "dms_host_test.owner");
}

/**
 * @tc.name: AnswersNotSystemAppToAClientThatIsNotASystemApplication
 * @tc.desc: Only a system application or the shell tool may ask which application a display
 *           belongs to. DMS answers DM_ERROR_NOT_SYSTEM_APP to another client.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenOwnerTest, AnswersNotSystemAppToAClientThatIsNotASystemApplication, TestSize.Level1)
{
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    std::string bundleName;
    EXPECT_EQ(Dms().GetBundleName(BUILT_IN_SCREEN_ID, bundleName), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: AnswersAnErrorForADisplayThatDoesNotExist
 * @tc.desc: DMS answers DM_ERROR_ILLEGAL_PARAM for a display that does not exist.
 * @tc.type: FUNC
 */
HWTEST_F(ScreenOwnerTest, AnswersAnErrorForADisplayThatDoesNotExist, TestSize.Level1)
{
    std::string bundleName;
    EXPECT_EQ(Dms().GetBundleName(UNKNOWN_DISPLAY, bundleName), DMError::DM_ERROR_ILLEGAL_PARAM);
}

// SetScreenPrivacyWindowTagSwitch(): whether the window manager hides the windows with the given
// tags on a screen.
class PrivacyWindowTagTest : public DmsHostTestBase {
protected:
    // The tag that DMS names when a screen is to skip the windows that protect their content.
    static constexpr char KEYBOARD_TAG[] = "SCB_KEYBOARD_FLOATING";
};

/**
 * @tc.name: TellsTheWindowManagerTheTagsOfTheScreen
 * @tc.desc: DMS passes the tags and the state to the window manager service, which hides the
 *           windows that carry one of the tags on the screen when the state is on. DMS names the
 *           screen to the window manager service by the id that RenderService knows it by, which
 *           is the id of the screen on the device.
 * @tc.type: FUNC
 */
HWTEST_F(PrivacyWindowTagTest, TellsTheWindowManagerTheTagsOfTheScreen, TestSize.Level1)
{
    const std::vector<std::string> tags = { "dms_host_test.tag", KEYBOARD_TAG };

    EXPECT_EQ(Dms().SetScreenPrivacyWindowTagSwitch(BUILT_IN_SCREEN_ID, tags, true), DMError::DM_OK);
    EXPECT_EQ(ReportsOfTheTagsToTheWindowManager(),
        std::vector<std::string>({ "SetScreenPrivacyWindowTagSwitch:0:1:dms_host_test.tag,SCB_KEYBOARD_FLOATING," }));

    EXPECT_EQ(Dms().SetScreenPrivacyWindowTagSwitch(BUILT_IN_SCREEN_ID, tags, false), DMError::DM_OK);
    EXPECT_EQ(ReportsOfTheTagsToTheWindowManager().back(),
        "SetScreenPrivacyWindowTagSwitch:0:0:dms_host_test.tag,SCB_KEYBOARD_FLOATING,");
}

/**
 * @tc.name: AnswersAnErrorForAScreenThatDoesNotExist
 * @tc.desc: DMS answers DM_ERROR_NULLPTR for a screen that does not exist, and tells the window
 *           manager service nothing.
 * @tc.type: FUNC
 */
HWTEST_F(PrivacyWindowTagTest, AnswersAnErrorForAScreenThatDoesNotExist, TestSize.Level1)
{
    const size_t reportsBefore = ReportsOfTheTagsToTheWindowManager().size();

    EXPECT_EQ(Dms().SetScreenPrivacyWindowTagSwitch(UNKNOWN_DISPLAY, { KEYBOARD_TAG }, true),
        DMError::DM_ERROR_NULLPTR);
    EXPECT_EQ(ReportsOfTheTagsToTheWindowManager().size(), reportsBefore);
}

/**
 * @tc.name: AnswersNotSystemAppToAClientThatIsNotASystemApplication
 * @tc.desc: Only a system application sets the tags. DMS answers DM_ERROR_NOT_SYSTEM_APP to
 *           another client and tells the window manager service nothing.
 * @tc.type: FUNC
 */
HWTEST_F(PrivacyWindowTagTest, AnswersNotSystemAppToAClientThatIsNotASystemApplication, TestSize.Level1)
{
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    EXPECT_EQ(Dms().SetScreenPrivacyWindowTagSwitch(BUILT_IN_SCREEN_ID, { KEYBOARD_TAG }, true),
        DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_TRUE(ReportsOfTheTagsToTheWindowManager().empty());
}

// SetScreenSkipProtectedWindow(): whether a virtual screen shows the windows that protect their
// content.
class SkipProtectedWindowTest : public VirtualScreenTestBase {};

/**
 * @tc.name: TellsRenderServiceAndTheWindowManagerAboutAVirtualScreen
 * @tc.desc: DMS tells RenderService whether a virtual screen is to skip the windows that protect
 *           their content. It tells the window manager service the same through the tag of the
 *           keyboard, which is a window that protects its content. Both know the screen by the id
 *           that RenderService gave it.
 * @tc.type: FUNC
 */
HWTEST_F(SkipProtectedWindowTest, TellsRenderServiceAndTheWindowManagerAboutAVirtualScreen, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    ASSERT_EQ(screenId, FIRST_VIRTUAL_SCREEN_ID);

    EXPECT_EQ(Dms().SetScreenSkipProtectedWindow({ screenId }, true), DMError::DM_OK);
    EXPECT_THAT(RenderServiceCalls("SetCastScreenEnableSkipWindow"),
        ElementsAre(std::to_string(FIRST_RS_VIRTUAL_SCREEN_ID) + ":1"));
    EXPECT_EQ(ReportsOfTheTagsToTheWindowManager(), std::vector<std::string>({ "SetScreenPrivacyWindowTagSwitch:" +
        std::to_string(FIRST_RS_VIRTUAL_SCREEN_ID) + ":1:SCB_KEYBOARD_FLOATING," }));

    EXPECT_EQ(Dms().SetScreenSkipProtectedWindow({ screenId }, false), DMError::DM_OK);
    EXPECT_THAT(RenderServiceCalls("SetCastScreenEnableSkipWindow").back(),
        std::to_string(FIRST_RS_VIRTUAL_SCREEN_ID) + ":0");
}

/**
 * @tc.name: TellsNothingAboutTheBuiltInScreen
 * @tc.desc: The request is for virtual screens, which a device adds. For the screen that is built
 *           into the device DMS tells neither RenderService nor the window manager service
 *           anything, and answers DM_OK.
 * @tc.type: FUNC
 */
HWTEST_F(SkipProtectedWindowTest, TellsNothingAboutTheBuiltInScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetScreenSkipProtectedWindow({ BUILT_IN_SCREEN_ID }, true), DMError::DM_OK);

    EXPECT_TRUE(RenderServiceCalls("SetCastScreenEnableSkipWindow").empty());
    EXPECT_TRUE(ReportsOfTheTagsToTheWindowManager().empty());
}

/**
 * @tc.name: IgnoresAScreenThatDoesNotExist
 * @tc.desc: DMS skips a screen that it does not know and answers DM_OK.
 * @tc.type: FUNC
 */
HWTEST_F(SkipProtectedWindowTest, IgnoresAScreenThatDoesNotExist, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetScreenSkipProtectedWindow({ UNKNOWN_DISPLAY }, true), DMError::DM_OK);

    EXPECT_TRUE(RenderServiceCalls("SetCastScreenEnableSkipWindow").empty());
    EXPECT_TRUE(ReportsOfTheTagsToTheWindowManager().empty());
}

/**
 * @tc.name: AnswersNotSystemAppToAClientThatIsNotASystemApplication
 * @tc.desc: Only a system application or the shell tool sets whether a screen skips the windows
 *           that protect their content. DMS answers DM_ERROR_NOT_SYSTEM_APP to another client.
 * @tc.type: FUNC
 */
HWTEST_F(SkipProtectedWindowTest, AnswersNotSystemAppToAClientThatIsNotASystemApplication, TestSize.Level1)
{
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    EXPECT_EQ(Dms().SetScreenSkipProtectedWindow({ BUILT_IN_SCREEN_ID }, true), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

// SetScreenPrivacyMaskImage(): the mask that covers a display that shows a window protecting its
// content wherever the display is shown to another device.
class PrivacyMaskTest : public DmsHostTestBase {
protected:
    // A mask: the content of the image does not matter to DMS.
    static std::shared_ptr<Media::PixelMap> NewMask()
    {
        return std::make_shared<Media::PixelMap>();
    }
};

/**
 * @tc.name: GivesTheMaskToRenderService
 * @tc.desc: DMS passes the mask of a screen to RenderService.
 * @tc.type: FUNC
 */
HWTEST_F(PrivacyMaskTest, GivesTheMaskToRenderService, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetScreenPrivacyMaskImage(BUILT_IN_SCREEN_ID, NewMask()), DMError::DM_OK);
    EXPECT_THAT(RenderServiceCalls("SetScreenSecurityMask"), ElementsAre("0:1"));
}

/**
 * @tc.name: RemovesTheMaskWhenNoImageIsGiven
 * @tc.desc: A client removes the mask of a screen by passing no image. DMS tells RenderService to
 *           remove the mask.
 * @tc.type: FUNC
 */
HWTEST_F(PrivacyMaskTest, RemovesTheMaskWhenNoImageIsGiven, TestSize.Level1)
{
    const std::shared_ptr<Media::PixelMap> noImage;

    EXPECT_EQ(Dms().SetScreenPrivacyMaskImage(BUILT_IN_SCREEN_ID, noImage), DMError::DM_OK);
    EXPECT_THAT(RenderServiceCalls("SetScreenSecurityMask"), ElementsAre("0:0"));
}

/**
 * @tc.name: AnswersAnErrorWhenRenderServiceFails
 * @tc.desc: DMS answers DM_ERROR_RENDER_SERVICE_FAILED when RenderService does not take the mask.
 * @tc.type: FUNC
 */
HWTEST_F(PrivacyMaskTest, AnswersAnErrorWhenRenderServiceFails, TestSize.Level1)
{
    RsStub::Instance().SetResult("SetScreenSecurityMask", -1);

    EXPECT_EQ(Dms().SetScreenPrivacyMaskImage(BUILT_IN_SCREEN_ID, NewMask()), DMError::DM_ERROR_RENDER_SERVICE_FAILED);
}

/**
 * @tc.name: AnswersAnErrorForAScreenThatDoesNotExist
 * @tc.desc: DMS answers DM_ERROR_NULLPTR for a screen that does not exist, and tells RenderService
 *           nothing.
 * @tc.type: FUNC
 */
HWTEST_F(PrivacyMaskTest, AnswersAnErrorForAScreenThatDoesNotExist, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetScreenPrivacyMaskImage(UNKNOWN_DISPLAY, NewMask()), DMError::DM_ERROR_NULLPTR);
    EXPECT_TRUE(RenderServiceCalls("SetScreenSecurityMask").empty());
}

/**
 * @tc.name: AnswersNotSystemAppToAClientThatIsNotASystemApplication
 * @tc.desc: Only a system application sets the mask. DMS answers DM_ERROR_NOT_SYSTEM_APP to
 *           another client and tells RenderService nothing.
 * @tc.type: FUNC
 */
HWTEST_F(PrivacyMaskTest, AnswersNotSystemAppToAClientThatIsNotASystemApplication, TestSize.Level1)
{
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    EXPECT_EQ(Dms().SetScreenPrivacyMaskImage(BUILT_IN_SCREEN_ID, NewMask()), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_TRUE(RenderServiceCalls("SetScreenSecurityMask").empty());
}
} // namespace OHOS::Rosen
