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
 * The requests of a virtual screen and of a display that have no case in the other files about
 * virtual screens:
 *
 * - whether the sound of a virtual screen is off: SetVirtualDisplayMuteFlag(). The sound is a
 *   matter of the display that shows the virtual screen, so the cases use a virtual screen that
 *   shows what the built-in screen shows.
 * - the surface node of a window on a display: AddSurfaceNodeToDisplay() and
 *   RemoveSurfaceNodeFromDisplay(). DMS does not implement these two requests: the display manager
 *   answers them without asking DMS, as the cases here state.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <memory>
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
using DmsHostTest::DmsHostTestBase;
using DmsHostTest::FIRST_RS_VIRTUAL_SCREEN_ID;
using DmsHostTest::FIRST_VIRTUAL_SCREEN_ID;
using DmsHostTest::MirroredVirtualScreenTestBase;
using DmsHostTest::RsStub;

namespace {
// A screen that does not exist on the device.
constexpr ScreenId UNKNOWN_SCREEN = 50;

// What DMS told the display node of each screen about the sound of a virtual screen, in order.
// Each entry is "<rsScreenId>:<muteFlag>".
std::vector<std::string> MuteFlagCalls()
{
    std::vector<std::string> calls;
    for (const RsStub::Call& call : RsStub::Instance().calls) {
        if (call.name == "SetVirtualScreenMuteStatus") {
            calls.push_back(std::to_string(call.screenId) + ":" + std::to_string(call.arg0));
        }
    }
    return calls;
}
} // namespace

// SetVirtualDisplayMuteFlag(): whether the sound of a virtual screen is off.
class VirtualDisplayMuteTest : public MirroredVirtualScreenTestBase {};

/**
 * @tc.name: TurnsTheSoundOfAVirtualScreenOff
 * @tc.desc: DMS passes the flag to the display of the virtual screen. The display knows the screen
 *           by the id that RenderService gave it.
 * @tc.type: FUNC
 */
HWTEST_F(VirtualDisplayMuteTest, TurnsTheSoundOfAVirtualScreenOff, TestSize.Level1)
{
    const ScreenId screenId = CreateMirroredVirtualScreen();
    ASSERT_EQ(screenId, FIRST_VIRTUAL_SCREEN_ID);

    Dms().SetVirtualDisplayMuteFlag(screenId, true);
    Dms().SetVirtualDisplayMuteFlag(screenId, false);

    EXPECT_THAT(MuteFlagCalls(), ElementsAre(std::to_string(FIRST_RS_VIRTUAL_SCREEN_ID) + ":1",
        std::to_string(FIRST_RS_VIRTUAL_SCREEN_ID) + ":0"));
}

/**
 * @tc.name: TakesTheFlagFromTheShellTool
 * @tc.desc: The shell tool may turn the sound of a virtual screen off, like a system application.
 * @tc.type: FUNC
 */
HWTEST_F(VirtualDisplayMuteTest, TakesTheFlagFromTheShellTool, TestSize.Level1)
{
    const ScreenId screenId = CreateMirroredVirtualScreen();
    const CallerScope shellTool(CallerKind::HDCD);
    Dms().SetVirtualDisplayMuteFlag(screenId, true);

    EXPECT_THAT(MuteFlagCalls(), ElementsAre(std::to_string(FIRST_RS_VIRTUAL_SCREEN_ID) + ":1"));
}

/**
 * @tc.name: TakesNoFlagFromAClientThatIsNotASystemApplication
 * @tc.desc: Only a system application and the shell tool turn the sound of a virtual screen off.
 *           DMS tells the display nothing for another client.
 * @tc.type: FUNC
 */
HWTEST_F(VirtualDisplayMuteTest, TakesNoFlagFromAClientThatIsNotASystemApplication, TestSize.Level1)
{
    const ScreenId screenId = CreateMirroredVirtualScreen();
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    Dms().SetVirtualDisplayMuteFlag(screenId, true);

    EXPECT_TRUE(MuteFlagCalls().empty());
}

/**
 * @tc.name: TellsNothingForAVirtualScreenThatNoDisplayShows
 * @tc.desc: A virtual screen that a client created without putting it into a screen group has no
 *           display in RenderService, so there is no sound to turn off. DMS tells nothing.
 * @tc.type: FUNC
 */
HWTEST_F(VirtualDisplayMuteTest, TellsNothingForAVirtualScreenThatNoDisplayShows, TestSize.Level1)
{
    const ScreenId screenId = CreateVirtualScreen();
    ASSERT_EQ(screenId, FIRST_VIRTUAL_SCREEN_ID);

    Dms().SetVirtualDisplayMuteFlag(screenId, true);

    EXPECT_TRUE(MuteFlagCalls().empty());
}

/**
 * @tc.name: TellsNothingForAScreenThatDoesNotExist
 * @tc.desc: DMS has no display for a screen that it does not know, so it tells the display
 *           nothing.
 * @tc.type: FUNC
 */
HWTEST_F(VirtualDisplayMuteTest, TellsNothingForAScreenThatDoesNotExist, TestSize.Level1)
{
    Dms().SetVirtualDisplayMuteFlag(UNKNOWN_SCREEN, true);

    EXPECT_TRUE(MuteFlagCalls().empty());
}

// AddSurfaceNodeToDisplay() and RemoveSurfaceNodeFromDisplay(): the surface node of a window on a
// display.
class DisplaySurfaceNodeTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersOkForASurfaceNode
 * @tc.desc: DMS answers DM_OK when a client puts the surface node of a window on a display, and
 *           DM_OK when the client takes it off.
 * @tc.type: FUNC
 */
HWTEST_F(DisplaySurfaceNodeTest, AnswersOkForASurfaceNode, TestSize.Level1)
{
    std::shared_ptr<RSSurfaceNode> surfaceNode = std::make_shared<RSSurfaceNode>();

    EXPECT_EQ(Dms().AddSurfaceNodeToDisplay(BUILT_IN_SCREEN_ID, surfaceNode, true), DMError::DM_OK);
    EXPECT_EQ(Dms().RemoveSurfaceNodeFromDisplay(BUILT_IN_SCREEN_ID, surfaceNode), DMError::DM_OK);
}

/**
 * @tc.name: AnswersOkWhenNoSurfaceNodeIsGiven
 * @tc.desc: DMS answers DM_OK also when a client passes no surface node.
 * @tc.type: FUNC
 */
HWTEST_F(DisplaySurfaceNodeTest, AnswersOkWhenNoSurfaceNodeIsGiven, TestSize.Level1)
{
    std::shared_ptr<RSSurfaceNode> noSurfaceNode;

    EXPECT_EQ(Dms().AddSurfaceNodeToDisplay(BUILT_IN_SCREEN_ID, noSurfaceNode, false), DMError::DM_OK);
    EXPECT_EQ(Dms().RemoveSurfaceNodeFromDisplay(BUILT_IN_SCREEN_ID, noSurfaceNode), DMError::DM_OK);
}
} // namespace OHOS::Rosen
