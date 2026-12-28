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
 * What DMS answers to a client that asks for the information of a display: the default display, a
 * display by its id, a display by the id of its screen and the list of the displays. A client can
 * get DMS to answer it other values than the actual ones for a display, which is a display hook.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <set>
#include <vector>

#include "dms_host_test_base.h"
#include "stub_reset.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::DmsHostTestBase;
using DmsHostTest::ScreenDescription;

namespace {
// What DMS answers for the size and the density of a display.
struct Size {
    int32_t width = 0;
    int32_t height = 0;
    float density = 0.0f;

    bool operator==(const Size& other) const
    {
        return width == other.width && height == other.height && density == other.density;
    }
};

void PrintTo(const Size& size, std::ostream* os)
{
    *os << size.width << " x " << size.height << ", density " << size.density;
}

// The values of the display hook that the tests set.
constexpr int32_t HOOK_WIDTH = 720;
constexpr int32_t HOOK_HEIGHT = 1560;
constexpr float HOOK_DENSITY = 2.0f;
const Size HOOKED{ HOOK_WIDTH, HOOK_HEIGHT, HOOK_DENSITY };

// A display hook for a client: the width, the height and the density that DMS answers the client
// for a display instead of the actual values. The parts of a hook that change the rotation are off.
DMHookInfo HookOf(DisplayId displayId)
{
    DMHookInfo hook;
    hook.displayId_ = displayId;
    hook.width_ = HOOK_WIDTH;
    hook.height_ = HOOK_HEIGHT;
    hook.density_ = HOOK_DENSITY;
    hook.rotation_ = 0;
    hook.enableHookRotation_ = false;
    hook.displayOrientation_ = 0;
    hook.enableHookDisplayOrientation_ = false;
    hook.isFullScreenInForceSplit_ = false;
    return hook;
}
} // namespace

class DisplayInfoTest : public DmsHostTestBase {
protected:
    // The screen of the phone, as RenderService reports it.
    const ScreenDescription screen;

    // The refresh rates that DMS answers for the screen: those of its modes, each once and from the
    // lowest to the highest. DMS does not answer them in the order of the modes.
    std::vector<uint32_t> RefreshRatesOfScreen() const
    {
        std::set<uint32_t> rates(screen.refreshRates.begin(), screen.refreshRates.end());
        return std::vector<uint32_t>(rates.begin(), rates.end());
    }

    // What DMS answers for the display when a client asks for it by the id of the display.
    Size AnsweredById(DisplayId displayId) const
    {
        return SizeOf(Dms().GetDisplayInfoById(displayId));
    }

    // What DMS answers for the actual information of the display.
    Size ActualAnsweredById(DisplayId displayId) const
    {
        return SizeOf(Dms().GetDisplayInfoById(displayId, true));
    }

    // What DMS answers for the display when a client asks for it by the id of the screen.
    Size AnsweredByScreen(ScreenId screenId) const
    {
        return SizeOf(Dms().GetDisplayInfoByScreen(screenId));
    }

    // What DMS answers for the display when a client asks for the default display.
    Size AnsweredAsDefault() const
    {
        return SizeOf(Dms().GetDefaultDisplayInfo());
    }

private:
    static Size SizeOf(const sptr<DisplayInfo>& info)
    {
        return info == nullptr ? Size{} : Size{ info->GetWidth(), info->GetHeight(), info->GetVirtualPixelRatio() };
    }
};

/**
 * @tc.name: AnswersBuiltInDisplayAsDefault
 * @tc.desc: DMS answers the built-in display as the default display, and it is the only display
 * @tc.type: FUNC
 */
HWTEST_F(DisplayInfoTest, AnswersBuiltInDisplayAsDefault, TestSize.Level1)
{
    sptr<DisplayInfo> info = Dms().GetDefaultDisplayInfo();
    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->GetDisplayId(), 0);
    EXPECT_EQ(info->GetScreenId(), 0);
    EXPECT_THAT(Dms().GetAllDisplayIds(), ElementsAre(0));
}

/**
 * @tc.name: AnswersParametersOfActiveScreenMode
 * @tc.desc: DMS answers the size and the refresh rate of the mode that RenderService reports as
 *           active. It answers the refresh rates that the screen supports each once and from the
 *           lowest to the highest, whatever the order of the modes is.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayInfoTest, AnswersParametersOfActiveScreenMode, TestSize.Level1)
{
    sptr<DisplayInfo> info = Dms().GetDefaultDisplayInfo();
    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->GetWidth(), screen.width);
    EXPECT_EQ(info->GetHeight(), screen.height);
    EXPECT_EQ(info->GetRefreshRate(), screen.activeRefreshRate);
    EXPECT_THAT(info->GetSupportedRefreshRate(), ElementsAreArray(RefreshRatesOfScreen()));
}

/**
 * @tc.name: AnswersTheSameDisplayByIdAndByScreen
 * @tc.desc: Whether a client asks for the display by its id, by the id of its screen or as the
 *           default display, DMS answers the same display
 * @tc.type: FUNC
 */
HWTEST_F(DisplayInfoTest, AnswersTheSameDisplayByIdAndByScreen, TestSize.Level1)
{
    sptr<DisplayInfo> byId = Dms().GetDisplayInfoById(0);
    sptr<DisplayInfo> byScreen = Dms().GetDisplayInfoByScreen(0);
    sptr<DisplayInfo> defaultInfo = Dms().GetDefaultDisplayInfo();
    ASSERT_NE(byId, nullptr);
    ASSERT_NE(byScreen, nullptr);
    ASSERT_NE(defaultInfo, nullptr);
    EXPECT_EQ(byId->GetDisplayId(), defaultInfo->GetDisplayId());
    EXPECT_EQ(byScreen->GetDisplayId(), defaultInfo->GetDisplayId());
    EXPECT_EQ(byId->GetWidth(), defaultInfo->GetWidth());
    EXPECT_EQ(byScreen->GetWidth(), defaultInfo->GetWidth());
}

/**
 * @tc.name: AnswersNothingForUnknownDisplay
 * @tc.desc: DMS answers nothing for the id of a display that it does not have
 * @tc.type: FUNC
 */
HWTEST_F(DisplayInfoTest, AnswersNothingForUnknownDisplay, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetDisplayInfoById(7).GetRefPtr(), nullptr);
    EXPECT_EQ(Dms().GetDisplayInfoById(7, true).GetRefPtr(), nullptr);
}

/**
 * @tc.name: AnswersNothingForUnknownScreen
 * @tc.desc: DMS answers nothing for the id of a screen that has no display
 * @tc.type: FUNC
 */
HWTEST_F(DisplayInfoTest, AnswersNothingForUnknownScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetDisplayInfoByScreen(7).GetRefPtr(), nullptr);
}

/**
 * @tc.name: AnswersDisplayHookOfCaller
 * @tc.desc: After a client has DMS hook a display for it, DMS answers that client the size and the
 *           density of the hook when it asks for the display by its id or as the default display.
 *           The actual information of the display, which a client asks for with isGetActualInfo or
 *           by the id of the screen, is not hooked.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayInfoTest, AnswersDisplayHookOfCaller, TestSize.Level1)
{
    const Size actual = AnsweredById(0);

    Dms().UpdateDisplayHookInfo(DmsHostTest::DEFAULT_CALLER_UID, true, HookOf(0));
    RunPendingTasks();

    EXPECT_EQ(AnsweredById(0), HOOKED);
    EXPECT_EQ(AnsweredAsDefault(), HOOKED);
    EXPECT_EQ(ActualAnsweredById(0), actual);
    EXPECT_EQ(AnsweredByScreen(0), actual);
}

/**
 * @tc.name: AnswersDisplayHookOfEveryDisplay
 * @tc.desc: A display hook that is for no display in particular goes for every display that DMS
 *           answers the client
 * @tc.type: FUNC
 */
HWTEST_F(DisplayInfoTest, AnswersDisplayHookOfEveryDisplay, TestSize.Level1)
{
    Dms().UpdateDisplayHookInfo(DmsHostTest::DEFAULT_CALLER_UID, true, HookOf(DISPLAY_ID_INVALID));
    RunPendingTasks();

    EXPECT_EQ(AnsweredById(0), HOOKED);
}

/**
 * @tc.name: DoesNotAnswerDisplayHookOfAnotherClient
 * @tc.desc: A display hook is for the client that had DMS set it: DMS answers another client the
 *           actual information of the display
 * @tc.type: FUNC
 */
HWTEST_F(DisplayInfoTest, DoesNotAnswerDisplayHookOfAnotherClient, TestSize.Level1)
{
    const Size actual = AnsweredById(0);
    const int32_t otherClient = DmsHostTest::DEFAULT_CALLER_UID + 1;

    Dms().UpdateDisplayHookInfo(otherClient, true, HookOf(0));
    RunPendingTasks();

    EXPECT_EQ(AnsweredById(0), actual);
}

/**
 * @tc.name: StopsAnsweringDisplayHookWhenClientEndsIt
 * @tc.desc: After a client has DMS end its display hook, DMS answers the client the actual
 *           information of the display again
 * @tc.type: FUNC
 */
HWTEST_F(DisplayInfoTest, StopsAnsweringDisplayHookWhenClientEndsIt, TestSize.Level1)
{
    const Size actual = AnsweredById(0);

    Dms().UpdateDisplayHookInfo(DmsHostTest::DEFAULT_CALLER_UID, true, HookOf(0));
    Dms().UpdateDisplayHookInfo(DmsHostTest::DEFAULT_CALLER_UID, false, HookOf(0));
    RunPendingTasks();

    EXPECT_EQ(AnsweredById(0), actual);
}

// A phone whose screen is not the screen of ScreenDescription.
class DisplayInfoOfDescribedScreenTest : public DmsHostTestBase {
protected:
    void ConfigureDms() override
    {
        DescribeScreen(0, described);
    }

    // A screen of 1080 by 2340 with three modes, two of which have the refresh rate 90, as modes
    // of different resolutions can. The active mode has the refresh rate 60.
    const ScreenDescription described{ 1080, 2340, { 90, 60, 90 }, 60 };
};

/**
 * @tc.name: AnswersParametersOfTheScreenThatRenderServiceReports
 * @tc.desc: DMS answers the parameters of the screen that RenderService reports, whatever they are.
 *           A refresh rate that more than one mode has is answered once.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayInfoOfDescribedScreenTest, AnswersParametersOfTheScreenThatRenderServiceReports, TestSize.Level1)
{
    sptr<DisplayInfo> info = Dms().GetDefaultDisplayInfo();
    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->GetWidth(), 1080);
    EXPECT_EQ(info->GetHeight(), 2340);
    EXPECT_EQ(info->GetRefreshRate(), 60u);
    EXPECT_THAT(info->GetSupportedRefreshRate(), ElementsAre(60, 90));
}

// A device without a screen that is built in, such as a TV box. RenderService reports its screen
// while DMS is running.
class DisplayInfoWithoutScreenTest : public DmsHostTestBase {
protected:
    bool HasBuiltInScreen() override
    {
        return false;
    }
};

/**
 * @tc.name: AnswersNoDisplayWithoutScreen
 * @tc.desc: DMS answers no display while it knows no screen, and answers the display of a screen
 *           as the default display from the moment RenderService reports the screen
 * @tc.type: FUNC
 */
HWTEST_F(DisplayInfoWithoutScreenTest, AnswersNoDisplayWithoutScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetDefaultDisplayInfo().GetRefPtr(), nullptr);
    EXPECT_EQ(Dms().GetDisplayInfoById(0).GetRefPtr(), nullptr);
    EXPECT_TRUE(Dms().GetAllDisplayIds().empty());

    ConnectScreen(0);

    sptr<DisplayInfo> info = Dms().GetDefaultDisplayInfo();
    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->GetDisplayId(), 0);
    EXPECT_THAT(Dms().GetAllDisplayIds(), ElementsAre(0));
}
} // namespace OHOS::Rosen
