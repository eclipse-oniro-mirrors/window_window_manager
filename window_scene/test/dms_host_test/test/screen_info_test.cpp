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
 * What DMS answers about the screens of a device, and what it does when a client sets a parameter
 * of a screen. The parameter here is the active mode of a screen, which is the mode that the
 * screen renders in.
 *
 * A client that asks for the screens gets the answer in the return value of the call. A client
 * that sets a parameter sees whether DMS accepted the request, what DMS asked RenderService for,
 * what DMS reported to its listeners and what DMS answers from then on.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "caller_identity.h"
#include "dms_host_test_base.h"
#include "graphic_2d/rs_stub.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DmsHostTestBase;

namespace {
// The modes of the built-in screen, see ScreenDescription: RenderService numbers them from 0 in
// the order of the refresh rates. Mode 1 has the refresh rate 90 and mode 3 the refresh rate 60.
constexpr uint32_t MODE_OF_90_HZ = 1;
constexpr uint32_t MODE_OF_60_HZ = 3;

// The two screens of a device that has two.
constexpr ScreenId BUILT_IN_SCREEN_ID = 0;
constexpr ScreenId SECOND_SCREEN_ID = 1;

// A screen that is not connected.
constexpr ScreenId UNKNOWN_SCREEN_ID = 7;
} // namespace

// A phone with its built-in screen. A client asks DMS for the screens of the device.
class ScreenInfoTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersActiveModeOfScreen
 * @tc.desc: DMS answers the information of a screen with the id of the screen and the number of
 *           the mode that RenderService reports as active
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoTest, AnswersActiveModeOfScreen, TestSize.Level1)
{
    sptr<ScreenInfo> info = Dms().GetScreenInfoById(BUILT_IN_SCREEN_ID);

    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->GetScreenId(), BUILT_IN_SCREEN_ID);
    EXPECT_EQ(info->GetModeId(), MODE_OF_60_HZ);
}

/**
 * @tc.name: AnswersNothingForUnknownScreen
 * @tc.desc: DMS answers nothing for the id of a screen that is not connected
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoTest, AnswersNothingForUnknownScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetScreenInfoById(UNKNOWN_SCREEN_ID).GetRefPtr(), nullptr);
}

/**
 * @tc.name: AnswersNothingToNonSystemCaller
 * @tc.desc: DMS answers nothing about a screen to a caller that is not a system application
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoTest, AnswersNothingToNonSystemCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().GetScreenInfoById(BUILT_IN_SCREEN_ID).GetRefPtr(), nullptr);
}

/**
 * @tc.name: AnswersNoScreenToNonSystemCaller
 * @tc.desc: DMS answers an error and no screen to a caller that is not a system application
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoTest, AnswersNoScreenToNonSystemCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    std::vector<sptr<ScreenInfo>> infos;

    EXPECT_EQ(Dms().GetAllScreenInfos(infos), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_TRUE(infos.empty());
}

/**
 * @tc.name: AnswersNoRealScreenToNonSystemCaller
 * @tc.desc: DMS answers an error and no screen to a caller that is not a system application
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoTest, AnswersNoRealScreenToNonSystemCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    std::vector<ScreenId> screenIds;

    EXPECT_EQ(Dms().GetPhysicalScreenIds(screenIds), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_TRUE(screenIds.empty());
}

/**
 * @tc.name: AnswersNoScreenGroupOnADeviceWithOneScreen
 * @tc.desc: A screen belongs to a screen group from the moment DMS combines it with another
 *           screen. The screen of a phone that has one screen is in no group, so DMS answers
 *           nothing for it
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoTest, AnswersNoScreenGroupOnADeviceWithOneScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetScreenGroupInfoById(BUILT_IN_SCREEN_ID).GetRefPtr(), nullptr);
}

/**
 * @tc.name: AnswersTheBuiltInScreenAsInternalScreen
 * @tc.desc: DMS answers the id of the screen that is built into the device
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoTest, AnswersTheBuiltInScreenAsInternalScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetInternalScreenId(), BUILT_IN_SCREEN_ID);
}

/**
 * @tc.name: AnswersWhatRenderServiceReportsOfTheScreen
 * @tc.desc: DMS answers the capability of a screen, such as its physical size, as RenderService
 *           reports it
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoTest, AnswersWhatRenderServiceReportsOfTheScreen, TestSize.Level1)
{
    ScreenCapability capability;

    EXPECT_EQ(Dms().GetScreenCapability(BUILT_IN_SCREEN_ID, capability), DMError::DM_OK);
    EXPECT_EQ(capability.phyWidth_, 1316u);
    EXPECT_EQ(capability.phyHeight_, 2832u);
}

/**
 * @tc.name: AnswersErrorForCapabilityOfInvalidScreenId
 * @tc.desc: DMS answers an error when a client asks for the capability of a screen with an
 *           invalid id
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoTest, AnswersErrorForCapabilityOfInvalidScreenId, TestSize.Level1)
{
    ScreenCapability capability;

    EXPECT_EQ(Dms().GetScreenCapability(SCREEN_ID_INVALID, capability), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersErrorForCapabilityOfUnknownScreen
 * @tc.desc: DMS answers an error when a client asks for the capability of a screen that is not
 *           connected
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoTest, AnswersErrorForCapabilityOfUnknownScreen, TestSize.Level1)
{
    ScreenCapability capability;

    EXPECT_EQ(Dms().GetScreenCapability(UNKNOWN_SCREEN_ID, capability), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersTheBuiltInScreenAsTheMainScreen
 * @tc.desc: DMS answers the role that a screen has in the combination of the screens of the
 *           device. The built-in screen is the main screen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoTest, AnswersTheBuiltInScreenAsTheMainScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetScreenCombination(BUILT_IN_SCREEN_ID), ScreenCombination::SCREEN_MAIN);
}

/**
 * @tc.name: AnswersAnAloneScreenForUnknownScreen
 * @tc.desc: DMS answers that a screen is alone, which is in no combination, for the id of a screen
 *           that is not connected
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoTest, AnswersAnAloneScreenForUnknownScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetScreenCombination(UNKNOWN_SCREEN_ID), ScreenCombination::SCREEN_ALONE);
}

/**
 * @tc.name: AnswersTheBuiltInScreenAsReal
 * @tc.desc: DMS answers that the built-in screen is a real screen, which is not virtual
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoTest, AnswersTheBuiltInScreenAsReal, TestSize.Level1)
{
    EXPECT_TRUE(Dms().GetIsRealScreen(BUILT_IN_SCREEN_ID));
}

/**
 * @tc.name: AnswersAnUnknownScreenAsNotReal
 * @tc.desc: DMS answers that a screen is not real for the id of a screen that is not connected
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoTest, AnswersAnUnknownScreenAsNotReal, TestSize.Level1)
{
    EXPECT_FALSE(Dms().GetIsRealScreen(UNKNOWN_SCREEN_ID));
}

/**
 * @tc.name: AnswersNotRealToNonSystemCaller
 * @tc.desc: DMS answers that a screen is not real to a caller that is not a system application
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoTest, AnswersNotRealToNonSystemCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_FALSE(Dms().GetIsRealScreen(BUILT_IN_SCREEN_ID));
}

// A device without a screen that is built in, such as a TV box: no screen is connected.
class ScreenInfoWithoutScreenTest : public DmsHostTestBase {
protected:
    bool HasBuiltInScreen() override
    {
        return false;
    }
};

/**
 * @tc.name: AnswersNoScreenWhenNoneIsConnected
 * @tc.desc: DMS answers no screen while no screen is connected
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoWithoutScreenTest, AnswersNoScreenWhenNoneIsConnected, TestSize.Level1)
{
    std::vector<sptr<ScreenInfo>> infos;

    EXPECT_EQ(Dms().GetAllScreenInfos(infos), DMError::DM_OK);
    EXPECT_TRUE(infos.empty());
}

/**
 * @tc.name: AnswersNoRealScreenWhenNoneIsConnected
 * @tc.desc: DMS answers no real screen while no screen is connected
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoWithoutScreenTest, AnswersNoRealScreenWhenNoneIsConnected, TestSize.Level1)
{
    std::vector<ScreenId> screenIds;

    EXPECT_EQ(Dms().GetPhysicalScreenIds(screenIds), DMError::DM_OK);
    EXPECT_TRUE(screenIds.empty());
}

/**
 * @tc.name: AnswersNoInternalScreenWhenNoneIsConnected
 * @tc.desc: DMS answers an invalid id for the internal screen of a device that has none
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoWithoutScreenTest, AnswersNoInternalScreenWhenNoneIsConnected, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetInternalScreenId(), SCREEN_ID_INVALID);
}

// A phone with a second screen. RenderService knows the second screen; a test reports it as
// connected with ConnectSecondScreen().
class ScreenInfoOfTwoScreensTest : public DmsHostTestBase {
protected:
    void ConfigureDms() override
    {
        DmsHostTestBase::ConfigureDms();
        DescribeScreen(SECOND_SCREEN_ID, DmsHostTest::ScreenDescription{ 1920, 1080, { 60 }, 60 });
    }

    void ConnectSecondScreen()
    {
        ConnectScreen(SECOND_SCREEN_ID);
    }

    // Makes DMS combine the two screens to one display area, the way the two built-in screens of
    // a device are laid out side by side, and returns the id of the screen group that DMS makes
    // of them.
    ScreenId ExpandScreens()
    {
        ConnectSecondScreen();
        ScreenId groupId = SCREEN_ID_INVALID;
        const std::vector<ScreenId> screens{ BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID };
        const std::vector<Point> origins{ Point{ 0, 0 }, Point{ 1316, 0 } };

        EXPECT_EQ(Dms().MakeExpand(screens, origins, groupId), DMError::DM_OK);
        RunPendingTasks();
        return groupId;
    }
};

/**
 * @tc.name: AnswersEveryConnectedScreen
 * @tc.desc: DMS answers the information of every screen that is connected
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoOfTwoScreensTest, AnswersEveryConnectedScreen, TestSize.Level1)
{
    ConnectSecondScreen();
    std::vector<sptr<ScreenInfo>> infos;

    EXPECT_EQ(Dms().GetAllScreenInfos(infos), DMError::DM_OK);

    ASSERT_THAT(infos, SizeIs(2));
    EXPECT_THAT((std::vector<ScreenId>{ infos[0]->GetScreenId(), infos[1]->GetScreenId() }),
        UnorderedElementsAre(BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID));
}

/**
 * @tc.name: AnswersEveryRealScreen
 * @tc.desc: DMS answers the id of every screen that is a real screen, which is not virtual
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoOfTwoScreensTest, AnswersEveryRealScreen, TestSize.Level1)
{
    ConnectSecondScreen();
    std::vector<ScreenId> screenIds;

    EXPECT_EQ(Dms().GetPhysicalScreenIds(screenIds), DMError::DM_OK);
    EXPECT_THAT(screenIds, UnorderedElementsAre(BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID));
}

/**
 * @tc.name: AnswersTheSecondScreenAsReal
 * @tc.desc: DMS answers that a screen that is connected later is a real screen too
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoOfTwoScreensTest, AnswersTheSecondScreenAsReal, TestSize.Level1)
{
    ConnectSecondScreen();

    EXPECT_TRUE(Dms().GetIsRealScreen(SECOND_SCREEN_ID));
}

/**
 * @tc.name: AnswersTheScreensOfAGroup
 * @tc.desc: A screen group is what DMS makes of the screens that show one display area together.
 *           DMS answers the screens of the group for the id of the group
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoOfTwoScreensTest, AnswersTheScreensOfAGroup, TestSize.Level1)
{
    const ScreenId groupId = ExpandScreens();

    sptr<ScreenGroupInfo> group = Dms().GetScreenGroupInfoById(groupId);

    ASSERT_NE(group, nullptr);
    EXPECT_THAT(group->GetChildren(), UnorderedElementsAre(BUILT_IN_SCREEN_ID, SECOND_SCREEN_ID));
}

/**
 * @tc.name: AnswersNoScreenGroupForAScreenOfAGroup
 * @tc.desc: DMS answers a screen group for the id of the group only, not for the id of a screen
 *           that is in the group
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoOfTwoScreensTest, AnswersNoScreenGroupForAScreenOfAGroup, TestSize.Level1)
{
    ExpandScreens();

    EXPECT_EQ(Dms().GetScreenGroupInfoById(BUILT_IN_SCREEN_ID).GetRefPtr(), nullptr);
}

/**
 * @tc.name: AnswersNoScreenGroupToNonSystemCaller
 * @tc.desc: DMS answers no screen group to a caller that is not a system application, not even
 *           for a group that exists
 * @tc.type: FUNC
 */
HWTEST_F(ScreenInfoOfTwoScreensTest, AnswersNoScreenGroupToNonSystemCaller, TestSize.Level1)
{
    const ScreenId groupId = ExpandScreens();
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().GetScreenGroupInfoById(groupId).GetRefPtr(), nullptr);
}

// Setting the active mode of a screen.
class ScreenActiveModeTest : public DmsHostTestBase {
protected:
    // Checks what DMS answers as the active mode of the built-in screen.
    void ExpectAnsweredModeId(uint32_t expected) const
    {
        sptr<ScreenInfo> info = Dms().GetScreenInfoById(BUILT_IN_SCREEN_ID);
        ASSERT_NE(info, nullptr);
        EXPECT_EQ(info->GetModeId(), expected);
    }

    // Whether DMS asked RenderService to set the active mode of a screen.
    static bool AskedRenderServiceToSetMode(ScreenId screenId)
    {
        return DmsHostTest::RsStub::Instance().HasCall("SetScreenActiveMode", screenId);
    }
};

/**
 * @tc.name: SetsActiveModeOfBuiltInScreen
 * @tc.desc: When a client sets the active mode of the built-in screen, DMS accepts the request,
 *           asks RenderService for the mode and answers that mode as the active mode from then on
 * @tc.type: FUNC
 */
HWTEST_F(ScreenActiveModeTest, SetsActiveModeOfBuiltInScreen, TestSize.Level1)
{
    ExpectAnsweredModeId(MODE_OF_60_HZ);

    EXPECT_EQ(Dms().SetScreenActiveMode(BUILT_IN_SCREEN_ID, MODE_OF_90_HZ), DMError::DM_OK);
    RunPendingTasks();

    EXPECT_TRUE(AskedRenderServiceToSetMode(BUILT_IN_SCREEN_ID));
    ExpectAnsweredModeId(MODE_OF_90_HZ);
}

/**
 * @tc.name: ReportsChangedActiveModeToListeners
 * @tc.desc: After a client set the active mode of a screen, DMS reports the change of the mode to
 *           the SceneBoard and to the display manager clients, each once
 * @tc.type: FUNC
 */
HWTEST_F(ScreenActiveModeTest, ReportsChangedActiveModeToListeners, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnPropertyChanged(BUILT_IN_SCREEN_ID, _, ScreenPropertyChangeReason::CHANGE_MODE))
        .Times(1);
    EXPECT_CALL(DisplayAgent(), OnScreenChange(_, ScreenChangeEvent::CHANGE_MODE)).Times(1);
    EXPECT_CALL(DisplayAgent(), NotifyScreenModeChange(_)).Times(1);

    EXPECT_EQ(Dms().SetScreenActiveMode(BUILT_IN_SCREEN_ID, MODE_OF_90_HZ), DMError::DM_OK);
    RunPendingTasks();
}

/**
 * @tc.name: AnswersErrorForUnknownScreen
 * @tc.desc: DMS answers an error when a client sets the active mode of a screen that is not
 *           connected, and does not ask RenderService
 * @tc.type: FUNC
 */
HWTEST_F(ScreenActiveModeTest, AnswersErrorForUnknownScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetScreenActiveMode(UNKNOWN_SCREEN_ID, MODE_OF_90_HZ), DMError::DM_ERROR_NULLPTR);
    RunPendingTasks();

    EXPECT_EQ(DmsHostTest::RsStub::Instance().CountCalls("SetScreenActiveMode"), 0u);
    ExpectAnsweredModeId(MODE_OF_60_HZ);
}

/**
 * @tc.name: AnswersErrorForInvalidScreenId
 * @tc.desc: DMS answers an error when a client sets the active mode for an invalid id of a screen,
 *           and does not ask RenderService
 * @tc.type: FUNC
 */
HWTEST_F(ScreenActiveModeTest, AnswersErrorForInvalidScreenId, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetScreenActiveMode(SCREEN_ID_INVALID, MODE_OF_90_HZ), DMError::DM_ERROR_NULLPTR);
    RunPendingTasks();

    EXPECT_EQ(DmsHostTest::RsStub::Instance().CountCalls("SetScreenActiveMode"), 0u);
    ExpectAnsweredModeId(MODE_OF_60_HZ);
}

/**
 * @tc.name: AnswersErrorToNonSystemCaller
 * @tc.desc: DMS answers an error and does not ask RenderService when a caller that is not a
 *           system application sets the active mode of a screen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenActiveModeTest, AnswersErrorToNonSystemCaller, TestSize.Level1)
{
    {
        const CallerScope caller(CallerKind::NON_SYSTEM_APP);

        EXPECT_EQ(Dms().SetScreenActiveMode(BUILT_IN_SCREEN_ID, MODE_OF_90_HZ), DMError::DM_ERROR_NOT_SYSTEM_APP);
    }

    EXPECT_EQ(DmsHostTest::RsStub::Instance().CountCalls("SetScreenActiveMode"), 0u);
    ExpectAnsweredModeId(MODE_OF_60_HZ);
}

/**
 * @tc.name: KeepsActiveModeWhenRenderServiceFails
 * @tc.desc: When RenderService fails to set the active mode of a screen, DMS answers an error and
 *           goes on answering the mode that was active
 * @tc.type: FUNC
 */
HWTEST_F(ScreenActiveModeTest, KeepsActiveModeWhenRenderServiceFails, TestSize.Level1)
{
    DmsHostTest::RsStub::Instance().SetResult("SetScreenActiveMode",
        static_cast<int32_t>(StatusCode::SCREEN_NOT_FOUND));

    EXPECT_EQ(Dms().SetScreenActiveMode(BUILT_IN_SCREEN_ID, MODE_OF_90_HZ), DMError::DM_ERROR_RENDER_SERVICE_FAILED);
    RunPendingTasks();

    ExpectAnsweredModeId(MODE_OF_60_HZ);
}
} // namespace OHOS::Rosen
