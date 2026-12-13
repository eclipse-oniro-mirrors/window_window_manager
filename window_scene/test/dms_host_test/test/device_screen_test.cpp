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
 * What DMS answers about a device, which does not depend on one screen: which displays are on the
 * mainboard of the device, how the device rotates according to the product configuration, and
 * whether the screen that extends the built-in one is connected.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "caller_identity.h"
#include "dms_host_test_base.h"
#include "replaced/replaced_stubs.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DmsHostTestBase;
using DmsHostTest::SceneConfigStub;

namespace {
// A display that does not exist.
constexpr DisplayId UNKNOWN_DISPLAY_ID = 7;
} // namespace

// A display is on board when the list of the screens that the product builds into the device
// names the screen of the display. The host build has the default list, which names the built-in
// screen 0 only.
class OnboardDisplayTest : public DmsHostTestBase {
protected:
    // What DMS answers about a display, and whether DMS accepted the id of the display.
    bool IsOnboard(DisplayId displayId) const
    {
        bool isOnboard = false;
        EXPECT_EQ(Dms().IsOnboardDisplay(displayId, isOnboard), DMError::DM_OK);
        return isOnboard;
    }
};

/**
 * @tc.name: AnswersThatTheBuiltInDisplayIsOnboard
 * @tc.desc: DMS answers that the display of the built-in screen is on the mainboard of the device
 * @tc.type: FUNC
 */
HWTEST_F(OnboardDisplayTest, AnswersThatTheBuiltInDisplayIsOnboard, TestSize.Level1)
{
    EXPECT_TRUE(IsOnboard(0));
}

/**
 * @tc.name: AnswersErrorForUnknownDisplay
 * @tc.desc: DMS answers an error when a client asks whether a display that does not exist is on
 *           the mainboard of the device
 * @tc.type: FUNC
 */
HWTEST_F(OnboardDisplayTest, AnswersErrorForUnknownDisplay, TestSize.Level1)
{
    bool isOnboard = false;

    EXPECT_EQ(Dms().IsOnboardDisplay(UNKNOWN_DISPLAY_ID, isOnboard), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersErrorToNonSystemCaller
 * @tc.desc: DMS answers an error when a caller that is not a system application asks whether a
 *           display is on the mainboard of the device
 * @tc.type: FUNC
 */
HWTEST_F(OnboardDisplayTest, AnswersErrorToNonSystemCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    bool isOnboard = false;

    EXPECT_EQ(Dms().IsOnboardDisplay(0, isOnboard), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

// A phone with a second screen, which is connected while DMS is running.
class OnboardDisplayOfLaterScreenTest : public OnboardDisplayTest {
protected:
    void ConfigureDms() override
    {
        DmsHostTestBase::ConfigureDms();
        DescribeScreen(1, DmsHostTest::ScreenDescription{ 1920, 1080, { 60 }, 60 });
    }
};

/**
 * @tc.name: AnswersThatADisplayOfALaterScreenIsNotOnboard
 * @tc.desc: DMS answers that the display of a screen that is connected later is not on the
 *           mainboard of the device, because the product does not build that screen in
 * @tc.type: FUNC
 */
HWTEST_F(OnboardDisplayOfLaterScreenTest, AnswersThatADisplayOfALaterScreenIsNotOnboard, TestSize.Level1)
{
    ConnectScreen(1);

    EXPECT_TRUE(IsOnboard(0));
    EXPECT_FALSE(IsOnboard(1));
}

// A phone whose product configuration says nothing about how the device rotates.
class DeviceScreenConfigDefaultTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersTheDefaultConfiguration
 * @tc.desc: DMS answers the default rotation policy of a device whose product configuration says
 *           nothing about how the device rotates
 * @tc.type: FUNC
 */
HWTEST_F(DeviceScreenConfigDefaultTest, AnswersTheDefaultConfiguration, TestSize.Level1)
{
    const DeviceScreenConfig config = Dms().GetDeviceScreenConfig();

    EXPECT_EQ(config.rotationPolicy_, "11");
    EXPECT_EQ(config.defaultRotationPolicy_, "1");
    EXPECT_TRUE(config.isRightPowerButton_);
}

// A phone whose product configuration says how the device rotates.
class DeviceScreenConfigTest : public DeviceScreenConfigDefaultTest {
protected:
    void ConfigureDms() override
    {
        SceneConfigStub::Instance().SetString("rotationPolicy", "0");
        SceneConfigStub::Instance().SetString("defaultRotationPolicy", "0");
        SceneConfigStub::Instance().SetEnable("isRightPowerButton", false);
    }
};

/**
 * @tc.name: AnswersTheConfigurationOfTheProduct
 * @tc.desc: DMS answers the rotation policy of the device that the product configuration gives
 * @tc.type: FUNC
 */
HWTEST_F(DeviceScreenConfigTest, AnswersTheConfigurationOfTheProduct, TestSize.Level1)
{
    const DeviceScreenConfig config = Dms().GetDeviceScreenConfig();

    EXPECT_EQ(config.rotationPolicy_, "0");
    EXPECT_EQ(config.defaultRotationPolicy_, "0");
    EXPECT_FALSE(config.isRightPowerButton_);
}

/**
 * @tc.name: AnswersTheDefaultConfigurationToNonSystemCaller
 * @tc.desc: DMS answers the default rotation policy of a device to a caller that is not a system
 *           application, whatever the product configuration of the device says
 * @tc.type: FUNC
 */
HWTEST_F(DeviceScreenConfigTest, AnswersTheDefaultConfigurationToNonSystemCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    const DeviceScreenConfig config = Dms().GetDeviceScreenConfig();

    EXPECT_EQ(config.rotationPolicy_, "11");
    EXPECT_EQ(config.defaultRotationPolicy_, "1");
    EXPECT_TRUE(config.isRightPowerButton_);
}

// A phone. RenderService knows a second screen, which nobody connects until a test does. A client
// asks DMS whether the screen that extends the built-in one is connected, which is a screen that
// some devices unfold to.
class ExtendScreenConnectStatusTest : public DmsHostTestBase {
protected:
    void ConfigureDms() override
    {
        DmsHostTestBase::ConfigureDms();
        DescribeScreen(1, DmsHostTest::ScreenDescription{ 1920, 1080, { 60 }, 60 });
    }
};

/**
 * @tc.name: AnswersThatTheStatusIsUnknownOnAPhone
 * @tc.desc: A phone has no screen that extends the built-in one, so DMS answers that the status of
 *           such a screen is unknown
 * @tc.type: FUNC
 */
HWTEST_F(ExtendScreenConnectStatusTest, AnswersThatTheStatusIsUnknownOnAPhone, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetExtendScreenConnectStatus(), ExtendScreenConnectStatus::UNKNOWN);
}

/**
 * @tc.name: AnswersThatTheStatusStaysUnknownWhenAnotherScreenIsConnected
 * @tc.desc: The status is for the screen that a device unfolds to, not for any other screen: on a
 *           phone, DMS still answers that the status is unknown after another screen is connected
 * @tc.type: FUNC
 */
HWTEST_F(ExtendScreenConnectStatusTest, AnswersThatTheStatusStaysUnknownWhenAnotherScreenIsConnected, TestSize.Level1)
{
    ConnectScreen(1);

    EXPECT_EQ(Dms().GetExtendScreenConnectStatus(), ExtendScreenConnectStatus::UNKNOWN);
}
} // namespace OHOS::Rosen
