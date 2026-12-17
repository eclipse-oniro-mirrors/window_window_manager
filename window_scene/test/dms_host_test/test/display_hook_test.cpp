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
 * The requests of a client about the hooks that change what DMS answers it for a display.
 *
 * A display hook answers a client other values for a display than the actual ones. The client sets
 * it with UpdateDisplayHookInfo(), which has its tests in display_info_test.cpp. These are the
 * requests that ask whether a client has a hook and what it is: IsDisplayHookedByUid() and
 * GetDisplayHookInfo().
 *
 * The hook of the adaptive resolution makes DMS answer a client a smaller display, so that the
 * client renders fewer pixels. The SceneBoard sets it with UpdateAdaptiveResolutionHook().
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "caller_identity.h"
#include "dms_host_test_base.h"
#include "stub_reset.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DEFAULT_CALLER_UID;
using DmsHostTest::DmsHostTestBase;

namespace {
constexpr uint32_t HOOK_WIDTH = 720;
constexpr uint32_t HOOK_HEIGHT = 1560;
constexpr float HOOK_DENSITY = 2.0f;
// The uid of a client that has no hook.
constexpr int32_t OTHER_UID = DEFAULT_CALLER_UID + 1;

// A display hook with values that differ from every value of the built-in display. The parts that
// change the rotation are off.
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

// What DMS answers for the size and the density of display 0.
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

// What DMS answers for the size and the density of display 0.
Size SizeOfDisplay0(Rosen::IScreenSessionManager& dms)
{
    const sptr<DisplayInfo> info = dms.GetDisplayInfoById(0);
    return info == nullptr ? Size{} : Size{ info->GetWidth(), info->GetHeight(), info->GetVirtualPixelRatio() };
}
} // namespace

// The display hook of a client: whether the client has one and what it is.
class DisplayHookQueryTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersNoHookForAClientThatHasNone
 * @tc.desc: A client that did not set a display hook has none, and DMS changes nothing in the
 *           information that a client offers for the answer.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayHookQueryTest, AnswersNoHookForAClientThatHasNone, TestSize.Level1)
{
    EXPECT_FALSE(Dms().IsDisplayHookedByUid(DEFAULT_CALLER_UID));

    DMHookInfo info = HookOf(0);
    Dms().GetDisplayHookInfo(DEFAULT_CALLER_UID, info);
    EXPECT_EQ(info.width_, HOOK_WIDTH);
    EXPECT_EQ(info.height_, HOOK_HEIGHT);
}

/**
 * @tc.name: AnswersTheHookOfAClient
 * @tc.desc: After a client has set a display hook for display 0, DMS answers that the client is
 *           hooked and answers the values of the hook when asked for display 0.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayHookQueryTest, AnswersTheHookOfAClient, TestSize.Level1)
{
    const DMHookInfo hook = HookOf(0);
    Dms().UpdateDisplayHookInfo(DEFAULT_CALLER_UID, true, hook);
    RunPendingTasks();

    EXPECT_TRUE(Dms().IsDisplayHookedByUid(DEFAULT_CALLER_UID));
    DMHookInfo info;
    info.displayId_ = 0;
    Dms().GetDisplayHookInfo(DEFAULT_CALLER_UID, info);
    EXPECT_EQ(info.width_, hook.width_);
    EXPECT_EQ(info.height_, hook.height_);
    EXPECT_EQ(info.density_, hook.density_);
}

/**
 * @tc.name: AnswersNoHookForAnotherDisplay
 * @tc.desc: DMS answers the hook of a client only for the display that the hook is for. Asked for
 *           another display, DMS changes nothing in the information that a client offers.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayHookQueryTest, AnswersNoHookForAnotherDisplay, TestSize.Level1)
{
    Dms().UpdateDisplayHookInfo(DEFAULT_CALLER_UID, true, HookOf(0));
    RunPendingTasks();

    // Values that differ from the hook of display 0: a part that DMS changes shows it. DMHookInfo
    // leaves most of its parts without a value, so the test gives them one.
    DMHookInfo info = HookOf(DISPLAY_ID_FAKE);
    info.width_ = HOOK_WIDTH + 1;
    info.height_ = HOOK_HEIGHT + 1;
    info.density_ = HOOK_DENSITY + 1.0f;
    Dms().GetDisplayHookInfo(DEFAULT_CALLER_UID, info);
    EXPECT_EQ(info.width_, HOOK_WIDTH + 1);
    EXPECT_EQ(info.height_, HOOK_HEIGHT + 1);
    EXPECT_EQ(info.density_, HOOK_DENSITY + 1.0f);
}

/**
 * @tc.name: AnswersNoHookAfterTheClientEndsIt
 * @tc.desc: After a client has ended its display hook, DMS answers that the client has no hook.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayHookQueryTest, AnswersNoHookAfterTheClientEndsIt, TestSize.Level1)
{
    Dms().UpdateDisplayHookInfo(DEFAULT_CALLER_UID, true, HookOf(0));
    Dms().UpdateDisplayHookInfo(DEFAULT_CALLER_UID, false, HookOf(0));
    RunPendingTasks();

    EXPECT_FALSE(Dms().IsDisplayHookedByUid(DEFAULT_CALLER_UID));
}

/**
 * @tc.name: AnswersNoHookToAClientThatIsNotASystemApplication
 * @tc.desc: DMS answers only system applications whether a client has a display hook. Such a
 *           client gets "no hook" for a client that has one.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayHookQueryTest, AnswersNoHookToAClientThatIsNotASystemApplication, TestSize.Level1)
{
    Dms().UpdateDisplayHookInfo(DEFAULT_CALLER_UID, true, HookOf(0));
    RunPendingTasks();

    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    EXPECT_FALSE(Dms().IsDisplayHookedByUid(DEFAULT_CALLER_UID));
}

/**
 * @tc.name: AnswersNoHookForAnotherClient
 * @tc.desc: A display hook is the hook of the client that set it: DMS answers that a client
 *           without a hook has none while another client has one.
 * @tc.type: FUNC
 */
HWTEST_F(DisplayHookQueryTest, AnswersNoHookForAnotherClient, TestSize.Level1)
{
    Dms().UpdateDisplayHookInfo(DEFAULT_CALLER_UID, true, HookOf(0));
    RunPendingTasks();

    EXPECT_TRUE(Dms().IsDisplayHookedByUid(DEFAULT_CALLER_UID));
    EXPECT_FALSE(Dms().IsDisplayHookedByUid(OTHER_UID));
}

// The hook of the adaptive resolution of a client.
class AdaptiveResolutionTest : public DmsHostTestBase {
protected:
    void SetUp() override
    {
        DmsHostTestBase::SetUp();
        // The size and the density of display 0 before the test changes anything.
        actual = SizeOfDisplay0(Dms());
    }

    Size actual;
};

/**
 * @tc.name: AnswersASmallerDisplayToTheHookedClient
 * @tc.desc: After the SceneBoard has set the hook of the adaptive resolution of a client with a
 *           ratio of 0.8, DMS answers that client a display whose size and density are scaled by
 *           the ratio. The display that other clients get does not change.
 * @tc.type: FUNC
 */
HWTEST_F(AdaptiveResolutionTest, AnswersASmallerDisplayToTheHookedClient, TestSize.Level1)
{
    DMAdaptiveResolutionConfig config;
    config.scaleRatio_ = 0.8f;
    config.autoMetrics_ = true;
    config.notifyDisplay_ = false;
    Dms().UpdateAdaptiveResolutionHook(DEFAULT_CALLER_UID, true, config);

    const Size hooked = SizeOfDisplay0(Dms());
    EXPECT_EQ(hooked.width, static_cast<int32_t>(std::lround(actual.width * 0.8f)));
    EXPECT_EQ(hooked.height, static_cast<int32_t>(std::lround(actual.height * 0.8f)));
    EXPECT_FLOAT_EQ(hooked.density, actual.density * 0.8f);
}

/**
 * @tc.name: AnswersTheActualDisplayAgainAfterTheHookEnds
 * @tc.desc: After the SceneBoard has ended the hook of the adaptive resolution of a client, DMS
 *           answers that client the actual display again.
 * @tc.type: FUNC
 */
HWTEST_F(AdaptiveResolutionTest, AnswersTheActualDisplayAgainAfterTheHookEnds, TestSize.Level1)
{
    DMAdaptiveResolutionConfig config;
    config.scaleRatio_ = 0.8f;
    config.notifyDisplay_ = false;
    Dms().UpdateAdaptiveResolutionHook(DEFAULT_CALLER_UID, true, config);
    Dms().UpdateAdaptiveResolutionHook(DEFAULT_CALLER_UID, false, config);

    EXPECT_EQ(SizeOfDisplay0(Dms()), actual);
}

/**
 * @tc.name: KeepsTheActualDisplayForARatioThatIsNotValid
 * @tc.desc: The ratio of the hook of the adaptive resolution has to be between 0 and 1. DMS keeps
 *           the actual display for a ratio of 1, for a ratio above 1 and for a negative ratio.
 * @tc.type: FUNC
 */
HWTEST_F(AdaptiveResolutionTest, KeepsTheActualDisplayForARatioThatIsNotValid, TestSize.Level1)
{
    // Every ratio is asked for on its own: a ratio that DMS refuses ends the hook, so the next one
    // would hide whether DMS took the one before.
    for (const float ratio : { 1.0f, 1.5f, -0.5f }) {
        DMAdaptiveResolutionConfig config;
        config.scaleRatio_ = ratio;
        config.notifyDisplay_ = false;
        Dms().UpdateAdaptiveResolutionHook(DEFAULT_CALLER_UID, true, config);

        EXPECT_EQ(SizeOfDisplay0(Dms()), actual) << "ratio " << ratio;
    }
}

/**
 * @tc.name: AnswersTheDensityOfTheHookWhenTheMetricsDoNotFollowTheRatio
 * @tc.desc: The size of the display follows the ratio. When the hook says that the metrics do not
 *           follow the ratio, DMS answers the density of the hook instead.
 * @tc.type: FUNC
 */
HWTEST_F(AdaptiveResolutionTest, AnswersTheDensityOfTheHookWhenTheMetricsDoNotFollowTheRatio, TestSize.Level1)
{
    DMAdaptiveResolutionConfig config;
    config.scaleRatio_ = 0.8f;
    config.autoMetrics_ = false;
    config.notifyDisplay_ = false;
    config.density_ = 2.0f;
    Dms().UpdateAdaptiveResolutionHook(DEFAULT_CALLER_UID, true, config);

    const Size hooked = SizeOfDisplay0(Dms());
    EXPECT_EQ(hooked.width, static_cast<int32_t>(std::lround(actual.width * 0.8f)));
    EXPECT_FLOAT_EQ(hooked.density, 2.0f);
}

/**
 * @tc.name: ReportsTheChangedDisplayToTheDisplayManagerClients
 * @tc.desc: When the hook of the adaptive resolution of a client takes effect and the hook says
 *           that the clients are to be told, DMS reports the changed display to the display
 *           manager clients once, as a change of the size of the display.
 * @tc.type: FUNC
 */
HWTEST_F(AdaptiveResolutionTest, ReportsTheChangedDisplayToTheDisplayManagerClients, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, DisplayChangeEvent::DISPLAY_SIZE_CHANGED)).Times(1);

    DMAdaptiveResolutionConfig config;
    config.scaleRatio_ = 0.8f;
    config.notifyDisplay_ = true;
    Dms().UpdateAdaptiveResolutionHook(DEFAULT_CALLER_UID, true, config);
    RunPendingTasks();
}

/**
 * @tc.name: ReportsNothingWhenTheHookSaysNotToTellTheClients
 * @tc.desc: When the hook of the adaptive resolution of a client says that the clients are not to
 *           be told, DMS changes what it answers the client and reports nothing.
 * @tc.type: FUNC
 */
HWTEST_F(AdaptiveResolutionTest, ReportsNothingWhenTheHookSaysNotToTellTheClients, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, _)).Times(0);

    DMAdaptiveResolutionConfig config;
    config.scaleRatio_ = 0.8f;
    config.notifyDisplay_ = false;
    Dms().UpdateAdaptiveResolutionHook(DEFAULT_CALLER_UID, true, config);
    RunPendingTasks();

    EXPECT_EQ(SizeOfDisplay0(Dms()).width, static_cast<int32_t>(std::lround(actual.width * 0.8f)));
}

/**
 * @tc.name: IgnoresAClientThatIsNotASystemApplication
 * @tc.desc: Only a system application can change the hook of the adaptive resolution. Such a
 *           client changes nothing: DMS keeps answering the actual display.
 * @tc.type: FUNC
 */
HWTEST_F(AdaptiveResolutionTest, IgnoresAClientThatIsNotASystemApplication, TestSize.Level1)
{
    DMAdaptiveResolutionConfig config;
    config.scaleRatio_ = 0.8f;
    config.notifyDisplay_ = true;

    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    Dms().UpdateAdaptiveResolutionHook(DEFAULT_CALLER_UID, true, config);
}

/**
 * @tc.name: AnswersTheActualDisplayToAClientWithoutTheHook
 * @tc.desc: The hook of the adaptive resolution is the hook of one client: DMS answers the actual
 *           display to a client that has no hook while another client has one.
 * @tc.type: FUNC
 */
HWTEST_F(AdaptiveResolutionTest, AnswersTheActualDisplayToAClientWithoutTheHook, TestSize.Level1)
{
    DMAdaptiveResolutionConfig config;
    config.scaleRatio_ = 0.8f;
    config.notifyDisplay_ = false;
    Dms().UpdateAdaptiveResolutionHook(OTHER_UID, true, config);

    EXPECT_EQ(SizeOfDisplay0(Dms()), actual);
}
} // namespace OHOS::Rosen
