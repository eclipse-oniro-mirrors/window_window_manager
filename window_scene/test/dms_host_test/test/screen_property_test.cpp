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
 * What DMS answers about a screen without a request that changes anything: the property of the
 * screen, the property of the physical screen, the node that RenderService draws the screen with,
 * the id that RenderService knows the screen by, and the session that a client renders through.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "caller_identity.h"
#include "dms_host_test_base.h"
#include "graphic_2d/rs_stub.h"
#include "ipc/iremote_object.h"
#include "replaced/replaced_stubs.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DmsHostTestBase;
using DmsHostTest::RsStub;
using DmsHostTest::SceneConfigStub;

namespace {
constexpr ScreenId BUILT_IN_SCREEN_ID = 0;
// A screen that does not exist.
constexpr ScreenId UNKNOWN_SCREEN_ID = 7;
// The size of the built-in screen of a phone.
constexpr int32_t BUILT_IN_WIDTH = 1316;
constexpr int32_t BUILT_IN_HEIGHT = 2832;
// The resolution that the tests set.
constexpr uint32_t NEW_WIDTH = 1080;
constexpr uint32_t NEW_HEIGHT = 2340;

// The width and the height of what a property names as the bounds of a screen.
struct Size {
    float width = 0.0f;
    float height = 0.0f;
};

bool operator==(const Size& a, const Size& b)
{
    return ROSEN_EQ<float>(a.width, b.width) && ROSEN_EQ<float>(a.height, b.height);
}

bool operator!=(const Size& a, const Size& b)
{
    return !(a == b);
}

// Shows the size by its values in the message of a failed expectation.
void PrintTo(const Size& size, std::ostream* os)
{
    *os << "Size(" << size.width << ", " << size.height << ")";
}

Size BoundsOf(const ScreenProperty& property)
{
    const RRect& bounds = property.GetBounds();
    return Size{ bounds.rect_.GetWidth(), bounds.rect_.GetHeight() };
}

Size PhyBoundsOf(const ScreenProperty& property)
{
    const RRect& bounds = property.GetPhyBounds();
    return Size{ bounds.rect_.GetWidth(), bounds.rect_.GetHeight() };
}

constexpr Size NO_SIZE{};
constexpr Size BUILT_IN_SIZE{ static_cast<float>(BUILT_IN_WIDTH), static_cast<float>(BUILT_IN_HEIGHT) };
} // namespace

// A phone. A client asks for the property of the built-in screen.
class ScreenPropertyTest : public DmsHostTestBase {
protected:
    ScreenProperty AnsweredProperty() const
    {
        return Dms().GetScreenProperty(BUILT_IN_SCREEN_ID);
    }
};

/**
 * @tc.name: AnswersTheSizeOfTheBuiltInScreen
 * @tc.desc: DMS answers a property whose bounds are the resolution of the built-in screen, for the
 *           screen itself and for the physical screen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenPropertyTest, AnswersTheSizeOfTheBuiltInScreen, TestSize.Level1)
{
    const ScreenProperty property = AnsweredProperty();

    EXPECT_EQ(BoundsOf(property), BUILT_IN_SIZE);
    EXPECT_EQ(PhyBoundsOf(property), BUILT_IN_SIZE);
    EXPECT_EQ(property.GetRsId(), BUILT_IN_SCREEN_ID);
}

/**
 * @tc.name: AnswersTheResolutionInUseAndThePhysicalSize
 * @tc.desc: After a client set another resolution, DMS answers the new resolution as the bounds of
 *           the screen and goes on answering the size of the physical screen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenPropertyTest, AnswersTheResolutionInUseAndThePhysicalSize, TestSize.Level1)
{
    ASSERT_EQ(Dms().SetResolution(BUILT_IN_SCREEN_ID, NEW_WIDTH, NEW_HEIGHT, 2.0f), DMError::DM_OK);
    RunPendingTasks();

    const ScreenProperty property = AnsweredProperty();

    EXPECT_EQ(BoundsOf(property), (Size{ static_cast<float>(NEW_WIDTH), static_cast<float>(NEW_HEIGHT) }));
    EXPECT_EQ(PhyBoundsOf(property), BUILT_IN_SIZE);
}

/**
 * @tc.name: AnswersTheOrientationOfTheScreen
 * @tc.desc: After a client set the orientation of the built-in screen, DMS answers that orientation
 *           in the property of the screen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenPropertyTest, AnswersTheOrientationOfTheScreen, TestSize.Level1)
{
    ASSERT_EQ(Dms().SetOrientation(BUILT_IN_SCREEN_ID, Orientation::HORIZONTAL, false), DMError::DM_OK);
    RunPendingTasks();

    EXPECT_EQ(AnsweredProperty().GetOrientation(), Orientation::HORIZONTAL);
}

/**
 * @tc.name: AnswersNoPropertyForUnknownScreen
 * @tc.desc: DMS answers an empty property for a screen that does not exist
 * @tc.type: FUNC
 */
HWTEST_F(ScreenPropertyTest, AnswersNoPropertyForUnknownScreen, TestSize.Level1)
{
    const ScreenProperty property = Dms().GetScreenProperty(UNKNOWN_SCREEN_ID);

    EXPECT_EQ(BoundsOf(property), NO_SIZE);
    EXPECT_EQ(property.GetRsId(), SCREEN_ID_INVALID);
}

/**
 * @tc.name: AnswersNoPropertyToNonSystemCaller
 * @tc.desc: DMS answers an empty property to a caller that is not a system application
 * @tc.type: FUNC
 */
HWTEST_F(ScreenPropertyTest, AnswersNoPropertyToNonSystemCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    const ScreenProperty property = AnsweredProperty();

    EXPECT_EQ(BoundsOf(property), NO_SIZE);
}

/**
 * @tc.name: AnswersThePropertyToTheDebugDaemon
 * @tc.desc: DMS answers the property of the screen to the daemon of the debugging connection,
 *           which is not a system application
 * @tc.type: FUNC
 */
HWTEST_F(ScreenPropertyTest, AnswersThePropertyToTheDebugDaemon, TestSize.Level1)
{
    const CallerScope caller(CallerKind::HDCD);

    EXPECT_EQ(BoundsOf(AnsweredProperty()), BUILT_IN_SIZE);
}

// A phone. A client asks for the property of the physical screen behind the built-in screen.
class PhysicalScreenPropertyTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersTheSizeOfThePhysicalScreen
 * @tc.desc: DMS answers a property whose bounds are the size of the physical screen
 * @tc.type: FUNC
 */
HWTEST_F(PhysicalScreenPropertyTest, AnswersTheSizeOfThePhysicalScreen, TestSize.Level1)
{
    const ScreenProperty property = Dms().GetPhyScreenProperty(BUILT_IN_SCREEN_ID);

    EXPECT_EQ(BoundsOf(property), BUILT_IN_SIZE);
}

/**
 * @tc.name: AnswersTheSizeOfThePhysicalScreenAfterTheResolutionChanged
 * @tc.desc: After a client set another resolution for the screen, DMS goes on answering the size
 *           of the physical screen
 * @tc.type: FUNC
 */
HWTEST_F(PhysicalScreenPropertyTest, AnswersTheSizeOfThePhysicalScreenAfterTheResolutionChanged, TestSize.Level1)
{
    ASSERT_EQ(Dms().SetResolution(BUILT_IN_SCREEN_ID, NEW_WIDTH, NEW_HEIGHT, 2.0f), DMError::DM_OK);
    RunPendingTasks();

    const ScreenProperty property = Dms().GetPhyScreenProperty(BUILT_IN_SCREEN_ID);

    EXPECT_EQ(BoundsOf(property), BUILT_IN_SIZE);
}

/**
 * @tc.name: AnswersThePhysicalScreenToEveryCaller
 * @tc.desc: DMS answers the property of the physical screen to every caller, also to one that is
 *           not a system application
 * @tc.type: FUNC
 */
HWTEST_F(PhysicalScreenPropertyTest, AnswersThePhysicalScreenToEveryCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    const ScreenProperty property = Dms().GetPhyScreenProperty(BUILT_IN_SCREEN_ID);

    EXPECT_EQ(BoundsOf(property), BUILT_IN_SIZE);
}

/**
 * @tc.name: AnswersNoPhysicalScreenForUnknownScreen
 * @tc.desc: DMS answers an empty property for the physical screen behind a screen that does not
 *           exist
 * @tc.type: FUNC
 */
HWTEST_F(PhysicalScreenPropertyTest, AnswersNoPhysicalScreenForUnknownScreen, TestSize.Level1)
{
    const ScreenProperty property = Dms().GetPhyScreenProperty(UNKNOWN_SCREEN_ID);

    EXPECT_EQ(BoundsOf(property), NO_SIZE);
}

// A phone. A client asks for the node that RenderService draws the built-in screen with.
class DisplayNodeTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersTheNodeOfTheBuiltInScreen
 * @tc.desc: DMS answers a node for the built-in screen
 * @tc.type: FUNC
 */
HWTEST_F(DisplayNodeTest, AnswersTheNodeOfTheBuiltInScreen, TestSize.Level1)
{
    EXPECT_NE(Dms().GetDisplayNode(BUILT_IN_SCREEN_ID), nullptr);
}

/**
 * @tc.name: AnswersNoNodeForUnknownScreen
 * @tc.desc: DMS answers no node for a screen that does not exist
 * @tc.type: FUNC
 */
HWTEST_F(DisplayNodeTest, AnswersNoNodeForUnknownScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetDisplayNode(UNKNOWN_SCREEN_ID), nullptr);
}

/**
 * @tc.name: AnswersNoNodeToNonSystemCaller
 * @tc.desc: DMS answers no node to a caller that is not a system application
 * @tc.type: FUNC
 */
HWTEST_F(DisplayNodeTest, AnswersNoNodeToNonSystemCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().GetDisplayNode(BUILT_IN_SCREEN_ID), nullptr);
}

// A phone. A client asks which id RenderService knows the built-in screen by.
class ScreenIdConversionTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersTheIdThatRenderServiceKnowsTheScreenBy
 * @tc.desc: For a screen that is built into the device, RenderService knows it by the same id as
 *           DMS
 * @tc.type: FUNC
 */
HWTEST_F(ScreenIdConversionTest, AnswersTheIdThatRenderServiceKnowsTheScreenBy, TestSize.Level1)
{
    ScreenId rsScreenId = SCREEN_ID_INVALID;

    EXPECT_TRUE(Dms().ConvertScreenIdToRsScreenId(BUILT_IN_SCREEN_ID, rsScreenId));
    EXPECT_EQ(rsScreenId, BUILT_IN_SCREEN_ID);
}

/**
 * @tc.name: AnswersThatRenderServiceKnowsNoScreenForAnUnknownScreen
 * @tc.desc: DMS answers false for a screen that does not exist
 * @tc.type: FUNC
 */
HWTEST_F(ScreenIdConversionTest, AnswersThatRenderServiceKnowsNoScreenForAnUnknownScreen, TestSize.Level1)
{
    ScreenId rsScreenId = SCREEN_ID_INVALID;

    EXPECT_FALSE(Dms().ConvertScreenIdToRsScreenId(UNKNOWN_SCREEN_ID, rsScreenId));
}

// A device that gets its screens while DMS is running. RenderService reports the built-in screen
// together with the session that a client renders through.
class RenderSessionTest : public DmsHostTestBase {
protected:
    bool HasBuiltInScreen() override
    {
        return false;
    }

    // Reports the built-in screen with the given render session.
    void ConnectScreenWithRenderSession(const sptr<IRemoteObject>& renderSession)
    {
        RsStub::Instance().TriggerScreenChange(BUILT_IN_SCREEN_ID, ScreenEvent::CONNECTED, ScreenChangeReason::DEFAULT,
            renderSession);
        RunPendingTasks();
    }
};

/**
 * @tc.name: AnswersTheRenderSessionThatCameWithTheScreen
 * @tc.desc: DMS answers the render session that RenderService reported for the screen
 * @tc.type: FUNC
 */
HWTEST_F(RenderSessionTest, AnswersTheRenderSessionThatCameWithTheScreen, TestSize.Level1)
{
    const sptr<IRemoteObject> renderSession = new IRemoteObject();
    ConnectScreenWithRenderSession(renderSession);

    EXPECT_EQ(Dms().GetRenderSession(BUILT_IN_SCREEN_ID), renderSession);
}

/**
 * @tc.name: AnswersNoRenderSessionForUnknownScreen
 * @tc.desc: DMS answers no render session for a screen that does not exist
 * @tc.type: FUNC
 */
HWTEST_F(RenderSessionTest, AnswersNoRenderSessionForUnknownScreen, TestSize.Level1)
{
    ConnectScreenWithRenderSession(new IRemoteObject());

    EXPECT_EQ(Dms().GetRenderSession(UNKNOWN_SCREEN_ID), nullptr);
}

// A phone.
class KeyboardStateTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersThatNoKeyboardIsAttachedOnAPhone
 * @tc.desc: A phone has no keyboard that a user attaches to it, so DMS answers that no keyboard is
 *           attached
 * @tc.type: FUNC
 */
HWTEST_F(KeyboardStateTest, AnswersThatNoKeyboardIsAttachedOnAPhone, TestSize.Level1)
{
    EXPECT_FALSE(Dms().GetKeyboardState());
}

// A phone with a flat screen.
class CurvedCompressionAreaTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersNoCompressionForAFlatScreen
 * @tc.desc: DMS answers that no area of the screen is compressed in the landscape orientation on
 *           a device whose screen is flat
 * @tc.type: FUNC
 */
HWTEST_F(CurvedCompressionAreaTest, AnswersNoCompressionForAFlatScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetCurvedCompressionArea(), 0u);
}

// A phone with a waterfall screen whose product configuration names the area that is compressed
// in the landscape orientation.
class CurvedCompressionAreaOfWaterfallScreenTest : public DmsHostTestBase {
protected:
    void ConfigureDms() override
    {
        SceneConfigStub::Instance().SetEnable("isWaterfallDisplay", true);
        SceneConfigStub::Instance().SetEnable("isWaterfallAreaCompressionEnableWhenHorizontal", true);
        SceneConfigStub::Instance().SetNumbers("waterfallAreaCompressionSizeWhenHorzontal", { 52 });
    }
};

/**
 * @tc.name: AnswersTheCompressedAreaOfAWaterfallScreen
 * @tc.desc: DMS answers the area that the product configuration names for the curved edge of a
 *           waterfall screen in the landscape orientation
 * @tc.type: FUNC
 */
HWTEST_F(CurvedCompressionAreaOfWaterfallScreenTest, AnswersTheCompressedAreaOfAWaterfallScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().GetCurvedCompressionArea(), 52u);
}
} // namespace OHOS::Rosen
