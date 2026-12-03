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

#include <gtest/gtest.h>

#include "interfaces/include/ws_common.h"
#include "session_manager/include/scene_session_manager.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {
namespace {
constexpr const char* FLOAT_WINDOW_POLICY_NAME = "wms_floatwindow";
constexpr const char* PIP_POLICY_NAME = "wms_pictureinpicture";
constexpr const char* FLOAT_BALL_POLICY_NAME = "wms_floatball";
constexpr const char* FLOAT_VIEW_POLICY_NAME = "wms_floatview";
constexpr const char* TEST_BUNDLE_NAME = "com.ohos.floatingwindow.test";
constexpr const char* OTHER_BUNDLE_NAME = "com.ohos.floatingwindow.other";
} // namespace

class SceneSessionManagerFloatingWindowControlTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    static sptr<SceneSessionManager> ssm_;
};

sptr<SceneSessionManager> SceneSessionManagerFloatingWindowControlTest::ssm_ = nullptr;

void SceneSessionManagerFloatingWindowControlTest::SetUpTestCase()
{
    ssm_ = &SceneSessionManager::GetInstance();
}

void SceneSessionManagerFloatingWindowControlTest::TearDownTestCase()
{
    ssm_ = nullptr;
}

void SceneSessionManagerFloatingWindowControlTest::SetUp()
{
    ASSERT_NE(ssm_, nullptr);
    // Clean the policy state before each case to guarantee case isolation.
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_WINDOW_POLICY_NAME, "{}");
    ssm_->UpdateFloatingWindowControlPolicy(PIP_POLICY_NAME, "{}");
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_BALL_POLICY_NAME, "{}");
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_VIEW_POLICY_NAME, "{}");
}

void SceneSessionManagerFloatingWindowControlTest::TearDown()
{
    // Restore a clean policy state after each case.
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_WINDOW_POLICY_NAME, "{}");
    ssm_->UpdateFloatingWindowControlPolicy(PIP_POLICY_NAME, "{}");
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_BALL_POLICY_NAME, "{}");
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_VIEW_POLICY_NAME, "{}");
}

/**
 * @tc.name  : UpdatePolicy_ValidJson_BlocksFloatWindow
 * @tc.number: FloatingWindowControlTest_001
 * @tc.desc  : A valid float window policy with disable bit set should block the float window creation.
 */
HWTEST_F(SceneSessionManagerFloatingWindowControlTest, UpdatePolicy_ValidJson_BlocksFloatWindow, TestSize.Level1)
{
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_WINDOW_POLICY_NAME,
        std::string("{\"") + TEST_BUNDLE_NAME + "\":1}");

    EXPECT_TRUE(ssm_->IsFloatingWindowCreationBlocked(WindowType::WINDOW_TYPE_FLOAT, TEST_BUNDLE_NAME));
}

/**
 * @tc.name  : UpdatePolicy_InvalidJson_KeepsPreviousPolicy
 * @tc.number: FloatingWindowControlTest_002
 * @tc.desc  : An invalid JSON payload should be discarded and must not overwrite the previous valid policy.
 */
HWTEST_F(SceneSessionManagerFloatingWindowControlTest, UpdatePolicy_InvalidJson_KeepsPreviousPolicy, TestSize.Level1)
{
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_WINDOW_POLICY_NAME,
        std::string("{\"") + TEST_BUNDLE_NAME + "\":1}");
    ASSERT_TRUE(ssm_->IsFloatingWindowCreationBlocked(WindowType::WINDOW_TYPE_FLOAT, TEST_BUNDLE_NAME));

    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_WINDOW_POLICY_NAME, "not-a-json");

    EXPECT_TRUE(ssm_->IsFloatingWindowCreationBlocked(WindowType::WINDOW_TYPE_FLOAT, TEST_BUNDLE_NAME));
}

/**
 * @tc.name  : UpdatePolicy_JsonArray_Ignored
 * @tc.number: FloatingWindowControlTest_003
 * @tc.desc  : A JSON array (not object) payload should be rejected and the policy stays empty.
 */
HWTEST_F(SceneSessionManagerFloatingWindowControlTest, UpdatePolicy_JsonArray_Ignored, TestSize.Level1)
{
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_WINDOW_POLICY_NAME, "[1,2,3]");

    EXPECT_FALSE(ssm_->IsFloatingWindowCreationBlocked(WindowType::WINDOW_TYPE_FLOAT, TEST_BUNDLE_NAME));
}

/**
 * @tc.name  : UpdatePolicy_NonNumericValuesFiltered
 * @tc.number: FloatingWindowControlTest_004
 * @tc.desc  : Entries whose value is not an integer should be filtered out and never block creation.
 */
HWTEST_F(SceneSessionManagerFloatingWindowControlTest, UpdatePolicy_NonNumericValuesFiltered, TestSize.Level1)
{
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_WINDOW_POLICY_NAME,
        std::string("{\"") + TEST_BUNDLE_NAME + "\":\"1\"}");

    EXPECT_FALSE(ssm_->IsFloatingWindowCreationBlocked(WindowType::WINDOW_TYPE_FLOAT, TEST_BUNDLE_NAME));
}

/**
 * @tc.name  : IsCreationBlocked_EmptyBundleName_ReturnsFalse
 * @tc.number: FloatingWindowControlTest_005
 * @tc.desc  : Empty bundle name should never be treated as blocked.
 */
HWTEST_F(SceneSessionManagerFloatingWindowControlTest, IsCreationBlocked_EmptyBundleName_ReturnsFalse, TestSize.Level1)
{
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_WINDOW_POLICY_NAME, "{\"\":1}");

    EXPECT_FALSE(ssm_->IsFloatingWindowCreationBlocked(WindowType::WINDOW_TYPE_FLOAT, ""));
}

/**
 * @tc.name  : IsCreationBlocked_BundleNotInPolicy_ReturnsFalse
 * @tc.number: FloatingWindowControlTest_006
 * @tc.desc  : A bundle absent from the policy should not be blocked.
 */
HWTEST_F(SceneSessionManagerFloatingWindowControlTest, IsCreationBlocked_BundleNotInPolicy_ReturnsFalse,
    TestSize.Level1)
{
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_WINDOW_POLICY_NAME,
        std::string("{\"") + OTHER_BUNDLE_NAME + "\":1}");

    EXPECT_FALSE(ssm_->IsFloatingWindowCreationBlocked(WindowType::WINDOW_TYPE_FLOAT, TEST_BUNDLE_NAME));
}

/**
 * @tc.name  : IsCreationBlocked_DisableBitNotSet_ReturnsFalse
 * @tc.number: FloatingWindowControlTest_007
 * @tc.desc  : Value with only the auto-launch bit set must not block creation.
 */
HWTEST_F(SceneSessionManagerFloatingWindowControlTest, IsCreationBlocked_DisableBitNotSet_ReturnsFalse,
    TestSize.Level1)
{
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_WINDOW_POLICY_NAME,
        std::string("{\"") + TEST_BUNDLE_NAME + "\":2}");

    EXPECT_FALSE(ssm_->IsFloatingWindowCreationBlocked(WindowType::WINDOW_TYPE_FLOAT, TEST_BUNDLE_NAME));
}

/**
 * @tc.name  : IsCreationBlocked_NonFloatingWindowType_ReturnsFalse
 * @tc.number: FloatingWindowControlTest_008
 * @tc.desc  : A non-floating window type should never be blocked regardless of policy content.
 */
HWTEST_F(SceneSessionManagerFloatingWindowControlTest, IsCreationBlocked_NonFloatingWindowType_ReturnsFalse,
    TestSize.Level1)
{
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_WINDOW_POLICY_NAME,
        std::string("{\"") + TEST_BUNDLE_NAME + "\":1}");

    EXPECT_FALSE(ssm_->IsFloatingWindowCreationBlocked(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW, TEST_BUNDLE_NAME));
}

/**
 * @tc.name  : IsCreationBlocked_FloatCameraWindow_UsesFloatWindowPolicy
 * @tc.number: FloatingWindowControlTest_009
 * @tc.desc  : WINDOW_TYPE_FLOAT_CAMERA belongs to app floating window and uses the float window policy.
 */
HWTEST_F(SceneSessionManagerFloatingWindowControlTest, IsCreationBlocked_FloatCameraWindow_UsesFloatWindowPolicy,
    TestSize.Level1)
{
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_WINDOW_POLICY_NAME,
        std::string("{\"") + TEST_BUNDLE_NAME + "\":1}");

    EXPECT_TRUE(ssm_->IsFloatingWindowCreationBlocked(WindowType::WINDOW_TYPE_FLOAT_CAMERA, TEST_BUNDLE_NAME));
}

/**
 * @tc.name  : IsCreationBlocked_PipWindow_UsesPipPolicy
 * @tc.number: FloatingWindowControlTest_010
 * @tc.desc  : A pip window should be blocked only by the pip policy.
 */
HWTEST_F(SceneSessionManagerFloatingWindowControlTest, IsCreationBlocked_PipWindow_UsesPipPolicy, TestSize.Level1)
{
    ssm_->UpdateFloatingWindowControlPolicy(PIP_POLICY_NAME,
        std::string("{\"") + TEST_BUNDLE_NAME + "\":1}");

    EXPECT_TRUE(ssm_->IsFloatingWindowCreationBlocked(WindowType::WINDOW_TYPE_PIP, TEST_BUNDLE_NAME));
    EXPECT_FALSE(ssm_->IsFloatingWindowCreationBlocked(WindowType::WINDOW_TYPE_FLOAT, TEST_BUNDLE_NAME));
}

/**
 * @tc.name  : IsCreationBlocked_FbWindow_UsesFloatBallPolicy
 * @tc.number: FloatingWindowControlTest_011
 * @tc.desc  : A floating ball window should be blocked only by the float ball policy.
 */
HWTEST_F(SceneSessionManagerFloatingWindowControlTest, IsCreationBlocked_FbWindow_UsesFloatBallPolicy, TestSize.Level1)
{
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_BALL_POLICY_NAME,
        std::string("{\"") + TEST_BUNDLE_NAME + "\":1}");

    EXPECT_TRUE(ssm_->IsFloatingWindowCreationBlocked(WindowType::WINDOW_TYPE_FB, TEST_BUNDLE_NAME));
    EXPECT_FALSE(ssm_->IsFloatingWindowCreationBlocked(WindowType::WINDOW_TYPE_FLOAT, TEST_BUNDLE_NAME));
}

/**
 * @tc.name  : IsCreationBlocked_FvWindow_UsesFloatViewPolicy
 * @tc.number: FloatingWindowControlTest_012
 * @tc.desc  : A float view window should be blocked only by the float view policy.
 */
HWTEST_F(SceneSessionManagerFloatingWindowControlTest, IsCreationBlocked_FvWindow_UsesFloatViewPolicy, TestSize.Level1)
{
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_VIEW_POLICY_NAME,
        std::string("{\"") + TEST_BUNDLE_NAME + "\":1}");

    EXPECT_TRUE(ssm_->IsFloatingWindowCreationBlocked(WindowType::WINDOW_TYPE_FV, TEST_BUNDLE_NAME));
    EXPECT_FALSE(ssm_->IsFloatingWindowCreationBlocked(WindowType::WINDOW_TYPE_FLOAT, TEST_BUNDLE_NAME));
}

/**
 * @tc.name  : IsAutoLaunchBlocked_EmptyBundleName_ReturnsFalse
 * @tc.number: FloatingWindowControlTest_013
 * @tc.desc  : Empty bundle name should never be treated as auto-launch blocked.
 */
HWTEST_F(SceneSessionManagerFloatingWindowControlTest, IsAutoLaunchBlocked_EmptyBundleName_ReturnsFalse,
    TestSize.Level1)
{
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_BALL_POLICY_NAME, "{\"\":2}");

    EXPECT_FALSE(ssm_->IsFloatingBallAutoLaunchBlocked(""));
}

/**
 * @tc.name  : IsAutoLaunchBlocked_BundleNotInPolicy_ReturnsFalse
 * @tc.number: FloatingWindowControlTest_014
 * @tc.desc  : A bundle absent from the float ball policy should not be auto-launch blocked.
 */
HWTEST_F(SceneSessionManagerFloatingWindowControlTest, IsAutoLaunchBlocked_BundleNotInPolicy_ReturnsFalse,
    TestSize.Level1)
{
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_BALL_POLICY_NAME,
        std::string("{\"") + OTHER_BUNDLE_NAME + "\":2}");

    EXPECT_FALSE(ssm_->IsFloatingBallAutoLaunchBlocked(TEST_BUNDLE_NAME));
}

/**
 * @tc.name  : IsAutoLaunchBlocked_AutoLaunchBitSet_ReturnsTrue
 * @tc.number: FloatingWindowControlTest_015
 * @tc.desc  : Value with the auto-launch bit (bit 1) set should block auto launch.
 */
HWTEST_F(SceneSessionManagerFloatingWindowControlTest, IsAutoLaunchBlocked_AutoLaunchBitSet_ReturnsTrue,
    TestSize.Level1)
{
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_BALL_POLICY_NAME,
        std::string("{\"") + TEST_BUNDLE_NAME + "\":2}");

    EXPECT_TRUE(ssm_->IsFloatingBallAutoLaunchBlocked(TEST_BUNDLE_NAME));
}

/**
 * @tc.name  : IsAutoLaunchBlocked_AutoLaunchBitNotSet_ReturnsFalse
 * @tc.number: FloatingWindowControlTest_016
 * @tc.desc  : Value with only the creation-disable bit set must not block auto launch.
 */
HWTEST_F(SceneSessionManagerFloatingWindowControlTest, IsAutoLaunchBlocked_AutoLaunchBitNotSet_ReturnsFalse,
    TestSize.Level1)
{
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_BALL_POLICY_NAME,
        std::string("{\"") + TEST_BUNDLE_NAME + "\":1}");

    EXPECT_FALSE(ssm_->IsFloatingBallAutoLaunchBlocked(TEST_BUNDLE_NAME));
}

/**
 * @tc.name  : IsAutoLaunchBlocked_BothBitsSet_ReturnsTrue
 * @tc.number: FloatingWindowControlTest_017
 * @tc.desc  : Value with both bits set should block both creation and auto launch.
 */
HWTEST_F(SceneSessionManagerFloatingWindowControlTest, IsAutoLaunchBlocked_BothBitsSet_ReturnsTrue, TestSize.Level1)
{
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_BALL_POLICY_NAME,
        std::string("{\"") + TEST_BUNDLE_NAME + "\":3}");

    EXPECT_TRUE(ssm_->IsFloatingBallAutoLaunchBlocked(TEST_BUNDLE_NAME));
    EXPECT_TRUE(ssm_->IsFloatingWindowCreationBlocked(WindowType::WINDOW_TYPE_FB, TEST_BUNDLE_NAME));
}

/**
 * @tc.name  : UpdatePolicy_Overwrite_ReplacesPreviousContent
 * @tc.number: FloatingWindowControlTest_018
 * @tc.desc  : A subsequent valid policy should fully replace the previous policy content.
 */
HWTEST_F(SceneSessionManagerFloatingWindowControlTest, UpdatePolicy_Overwrite_ReplacesPreviousContent, TestSize.Level1)
{
    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_WINDOW_POLICY_NAME,
        std::string("{\"") + TEST_BUNDLE_NAME + "\":1}");
    ASSERT_TRUE(ssm_->IsFloatingWindowCreationBlocked(WindowType::WINDOW_TYPE_FLOAT, TEST_BUNDLE_NAME));

    ssm_->UpdateFloatingWindowControlPolicy(FLOAT_WINDOW_POLICY_NAME,
        std::string("{\"") + OTHER_BUNDLE_NAME + "\":1}");

    EXPECT_FALSE(ssm_->IsFloatingWindowCreationBlocked(WindowType::WINDOW_TYPE_FLOAT, TEST_BUNDLE_NAME));
    EXPECT_TRUE(ssm_->IsFloatingWindowCreationBlocked(WindowType::WINDOW_TYPE_FLOAT, OTHER_BUNDLE_NAME));
}

/**
 * @tc.name  : ApplyFeatureConfig_FloatingPolicy_UpdatesPolicy
 * @tc.number: FloatingWindowControlTest_019
 * @tc.desc  : ApplyFeatureConfig should route floating window policy entries to the policy update path.
 */
HWTEST_F(SceneSessionManagerFloatingWindowControlTest, ApplyFeatureConfig_FloatingPolicy_UpdatesPolicy, TestSize.Level1)
{
    std::unordered_map<std::string, std::string> configMap = {
        {FLOAT_WINDOW_POLICY_NAME, std::string("{\"") + TEST_BUNDLE_NAME + "\":1}"}
    };

    ssm_->ApplyFeatureConfig(configMap);

    EXPECT_TRUE(ssm_->IsFloatingWindowCreationBlocked(WindowType::WINDOW_TYPE_FLOAT, TEST_BUNDLE_NAME));
}
} // namespace Rosen
} // namespace OHOS