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
 * The request to turn HDR off for a screen, whatever its content: SetForceCloseHdr().
 *
 * HDR is the way a display shows very bright and very dark parts at the same time. DMS turns it
 * off by lowering the factor with which the display raises the brightness of these parts, and
 * turns it on again by raising the factor. The other requests about the colours of a screen have
 * their cases in screen_color_test.cpp.
 */

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "caller_identity.h"
#include "dms_host_test_base.h"
#include "graphic_2d/rs_stub.h"
#include "stub_reset.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DmsHostTestBase;
using DmsHostTest::RsStub;

namespace {
// The screen that is built into the phone, see DescribeScreen() in dms_host_test_base.cpp.
constexpr ScreenId BUILT_IN_SCREEN_ID = 0;
// A screen that does not exist on the device.
constexpr ScreenId UNKNOWN_SCREEN = 50;

// The factor with which DMS told the display of the built-in screen to raise the brightness of the
// bright parts, as a percentage, in order. DMS names the screen to the display by the id that
// RenderService gave it, which is 0 for the built-in screen.
std::vector<int64_t> BrightnessFactorsOfTheBuiltInDisplay()
{
    std::vector<int64_t> factors;
    for (const RsStub::Call& call : RsStub::Instance().calls) {
        if (call.name == "SetHDRBrightnessFactor" && call.screenId == BUILT_IN_SCREEN_ID) {
            factors.push_back(call.arg0);
        }
    }
    return factors;
}

// The duration in milliseconds of each animation with which DMS changed the factor, in order. A
// duration of 0 means that the display changes at once.
std::vector<int64_t> AnimationDurations()
{
    std::vector<int64_t> durations;
    for (const RsStub::Call& call : RsStub::Instance().calls) {
        if (call.name == "OpenImplicitAnimation") {
            durations.push_back(call.arg0);
        }
    }
    return durations;
}
} // namespace

class ForceCloseHdrTest : public DmsHostTestBase {};

/**
 * @tc.name: TurnsHdrOffWithTheBrightnessFactorOfTheDisplay
 * @tc.desc: After a client asks DMS to turn HDR off for the screen, DMS tells the display of the
 *           screen not to raise the brightness of the bright parts.
 * @tc.type: FUNC
 */
HWTEST_F(ForceCloseHdrTest, TurnsHdrOffWithTheBrightnessFactorOfTheDisplay, TestSize.Level1)
{
    Dms().SetForceCloseHdr(BUILT_IN_SCREEN_ID, true);

    EXPECT_THAT(BrightnessFactorsOfTheBuiltInDisplay(), ElementsAre(0));
}

/**
 * @tc.name: TellsTheDisplayNothingWhenHdrIsAlreadyOff
 * @tc.desc: DMS turns HDR off once: a second request to turn it off tells the display nothing.
 * @tc.type: FUNC
 */
HWTEST_F(ForceCloseHdrTest, TellsTheDisplayNothingWhenHdrIsAlreadyOff, TestSize.Level1)
{
    Dms().SetForceCloseHdr(BUILT_IN_SCREEN_ID, true);
    Dms().SetForceCloseHdr(BUILT_IN_SCREEN_ID, true);

    EXPECT_THAT(BrightnessFactorsOfTheBuiltInDisplay(), ElementsAre(0));
}

/**
 * @tc.name: TurnsHdrOnAgainAtOnceWhenTheScreenShowsNoHdrContent
 * @tc.desc: After HDR was turned off, a request to turn it on makes DMS ask RenderService whether
 *           the screen shows HDR content. When it does not, the display raises the brightness of
 *           the bright parts again at once.
 * @tc.type: FUNC
 */
HWTEST_F(ForceCloseHdrTest, TurnsHdrOnAgainAtOnceWhenTheScreenShowsNoHdrContent, TestSize.Level1)
{
    RsStub::Instance().hdrStatus = HdrStatus::NO_HDR;
    Dms().SetForceCloseHdr(BUILT_IN_SCREEN_ID, true);
    Dms().SetForceCloseHdr(BUILT_IN_SCREEN_ID, false);

    EXPECT_THAT(BrightnessFactorsOfTheBuiltInDisplay(), ElementsAre(0, 100));
    EXPECT_THAT(AnimationDurations(), ElementsAre(0, 0));
}

/**
 * @tc.name: TurnsHdrOnAgainOverASecondWhenTheScreenShowsHdrContent
 * @tc.desc: When RenderService answers that the screen shows HDR content, the display raises the
 *           brightness of the bright parts over one second, so that the change is not abrupt.
 * @tc.type: FUNC
 */
HWTEST_F(ForceCloseHdrTest, TurnsHdrOnAgainOverASecondWhenTheScreenShowsHdrContent, TestSize.Level1)
{
    RsStub::Instance().hdrStatus = HdrStatus::HDR_VIDEO;
    Dms().SetForceCloseHdr(BUILT_IN_SCREEN_ID, true);
    Dms().SetForceCloseHdr(BUILT_IN_SCREEN_ID, false);

    EXPECT_THAT(BrightnessFactorsOfTheBuiltInDisplay(), ElementsAre(0, 100));
    EXPECT_THAT(AnimationDurations(), ElementsAre(0, 1000));
}

/**
 * @tc.name: TurnsHdrOnAgainOverASecondWhenRenderServiceDoesNotAnswerWhetherTheScreenShowsHdrContent
 * @tc.desc: When RenderService fails to answer whether the screen shows HDR content, DMS turns HDR
 *           on again as it does for a screen that shows HDR content: over one second.
 * @tc.type: FUNC
 */
HWTEST_F(ForceCloseHdrTest, TurnsHdrOnAgainOverASecondWhenRenderServiceDoesNotAnswer, TestSize.Level1)
{
    RsStub::Instance().SetResult("GetScreenHDRStatus", 1);
    Dms().SetForceCloseHdr(BUILT_IN_SCREEN_ID, true);
    Dms().SetForceCloseHdr(BUILT_IN_SCREEN_ID, false);

    EXPECT_THAT(BrightnessFactorsOfTheBuiltInDisplay(), ElementsAre(0, 100));
    EXPECT_THAT(AnimationDurations(), ElementsAre(0, 1000));
}

/**
 * @tc.name: TellsTheDisplayNothingWhenHdrIsAlreadyOn
 * @tc.desc: DMS turns HDR on once: a request to turn it on again tells the display nothing and
 *           asks RenderService nothing.
 * @tc.type: FUNC
 */
HWTEST_F(ForceCloseHdrTest, TellsTheDisplayNothingWhenHdrIsAlreadyOn, TestSize.Level1)
{
    Dms().SetForceCloseHdr(BUILT_IN_SCREEN_ID, false);
    Dms().SetForceCloseHdr(BUILT_IN_SCREEN_ID, false);

    EXPECT_TRUE(BrightnessFactorsOfTheBuiltInDisplay().empty());
    EXPECT_TRUE(RsStub::Instance().Calls("GetScreenHDRStatus").empty());
}

/**
 * @tc.name: TakesNoRequestFromAClientThatIsNotASystemApplication
 * @tc.desc: Only a system application turns HDR off. DMS tells the display nothing for another
 *           client, and a later request of a system application still turns HDR off.
 * @tc.type: FUNC
 */
HWTEST_F(ForceCloseHdrTest, TakesNoRequestFromAClientThatIsNotASystemApplication, TestSize.Level1)
{
    {
        const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
        Dms().SetForceCloseHdr(BUILT_IN_SCREEN_ID, true);
    }
    EXPECT_TRUE(BrightnessFactorsOfTheBuiltInDisplay().empty());

    Dms().SetForceCloseHdr(BUILT_IN_SCREEN_ID, true);
    EXPECT_THAT(BrightnessFactorsOfTheBuiltInDisplay(), ElementsAre(0));
}

/**
 * @tc.name: TellsNothingForAScreenThatDoesNotExist
 * @tc.desc: DMS has no display for a screen that it does not know, so it tells the display
 *           nothing.
 * @tc.type: FUNC
 */
HWTEST_F(ForceCloseHdrTest, TellsNothingForAScreenThatDoesNotExist, TestSize.Level1)
{
    Dms().SetForceCloseHdr(UNKNOWN_SCREEN, true);

    EXPECT_TRUE(BrightnessFactorsOfTheBuiltInDisplay().empty());
}
} // namespace OHOS::Rosen
