/*
 * Copyright (c) 2023 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <gtest/gtest.h>
#include <regex>
#include <bundle_mgr_proxy.h>
#include <unistd.h>

#include "ipc_skeleton.h"
#include "iremote_object_mocker.h"
#include "session/host/include/scene_session.h"
#include "session_info.h"
#include "session_manager.h"
#include "session_manager/include/scene_session_manager.h"
#include "window_manager_agent.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {
 
class SceneSessionManagerPatternTest : public testing::Test {
public:
    static void SetUpTestCase();

    static void TearDownTestCase();

    void SetUp() override;

    void TearDown() override;

    static sptr<SceneSessionManager> ssm_;

private:
    static constexpr uint32_t waitSyncInNs = 200000;
};

sptr<SceneSessionManager> SceneSessionManagerPatternTest::ssm_ = nullptr;

void SceneSessionManagerPatternTest::SetUpTestCase()
{
    ssm_ = &SceneSessionManager::GetInstance();
}

void SceneSessionManagerPatternTest::TearDownTestCase()
{
    ssm_->sceneSessionMap_.clear();
    ssm_ = nullptr;
}

void SceneSessionManagerPatternTest::SetUp()
{
    ssm_->sceneSessionMap_.clear();
    ssm_->startingWindowColorFromAppMap_.clear();
    ssm_->startingWindowFollowAppMap_.clear();
    ssm_->bundleMgr_ = nullptr;
}

void SceneSessionManagerPatternTest::TearDown()
{
    ssm_->sceneSessionMap_.clear();
    ssm_->startingWindowColorFromAppMap_.clear();
    ssm_->startingWindowFollowAppMap_.clear();
    usleep(waitSyncInNs);
}

namespace {

/**
 * @tc.name: VisitSnapshotFromCache
 * @tc.desc: VisitSnapshotFromCache
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerPatternTest, VisitSnapshotFromCache, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ssm_->sceneSessionMap_.clear();
    SessionInfo info;
    info.abilityName_ = "test1";
    info.bundleName_ = "test2";
    info.persistentId_ = 30;
    sptr<SceneSession> sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    std::string bundleName = "testBundleName";
    int32_t persistentId = 30;
    sceneSession->scenePersistence_ = sptr<ScenePersistence>::MakeSptr(bundleName, persistentId);
    ssm_->sceneSessionMap_.insert({ 30, sceneSession });
    sceneSession->snapshot_ = std::make_shared<Media::PixelMap>();
    for (int32_t id = 30; id < 30 + ssm_->snapshotCapacity_; ++id) {
        ssm_->PutSnapshotToCache(id);
    }
    ssm_->PutSnapshotToCache(30 + ssm_->snapshotCapacity_);
    ssm_->VisitSnapshotFromCache(30);
    ASSERT_EQ(sceneSession->snapshot_, nullptr);
}

/**
 * @tc.name: RegisterSaveSnapshotFunc
 * @tc.desc: RegisterSaveSnapshotFunc Test
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerPatternTest, RegisterSaveSnapshotFunc, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    sptr<SceneSession> sceneSession = nullptr;
    ASSERT_EQ(WSError::WS_ERROR_NULLPTR, ssm_->RegisterSaveSnapshotFunc(sceneSession));

    SessionInfo info;
    info.windowType_ = 1000;
    sceneSession = sptr<SceneSession>::MakeSptr(info, nullptr);
    sceneSession->property_->SetPersistentId(1);
    ASSERT_EQ(WSError::WS_ERROR_INVALID_WINDOW, ssm_->RegisterSaveSnapshotFunc(sceneSession));

    sceneSession->property_->SetWindowType(WindowType::APP_MAIN_WINDOW_BASE);
    ASSERT_EQ(WSError::WS_OK, ssm_->RegisterSaveSnapshotFunc(sceneSession));
    usleep(waitSyncInNs);
}

/**
 * @tc.name: SetStartWindowBackgroundColor
 * @tc.desc: SceneSessionManager set start window background color with matched calling uid
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerPatternTest, SetStartWindowBackgroundColor, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    int32_t callingUid = static_cast<int32_t>(IPCSkeleton::GetCallingUid());
    std::string errMsg = "stale message";
    auto res = ssm_->SetStartWindowBackgroundColor("mName", "aName", 0xffffffff, callingUid, errMsg);
    EXPECT_EQ(res, WMError::WM_ERROR_NO_MEM);
    EXPECT_EQ(errMsg, "bundleMgr is nullptr");
    EXPECT_EQ(ssm_->startingWindowColorFromAppMap_.size(), 0u);

    sptr<MockIRemoteObject> iRemoteObjectMocker = sptr<MockIRemoteObject>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    iRemoteObjectMocker->SetRequestResult(-1);
    ssm_->bundleMgr_ = sptr<AppExecFwk::BundleMgrProxy>::MakeSptr(iRemoteObjectMocker);
    errMsg.clear();
    res = ssm_->SetStartWindowBackgroundColor("mName", "aName", 0xffffffff, callingUid, errMsg);
    EXPECT_EQ(res, WMError::WM_ERROR_NO_MEM);
    EXPECT_EQ(errMsg, "get bundle name failed");
    EXPECT_EQ(ssm_->startingWindowColorFromAppMap_.size(), 0u);

    res = ssm_->SetStartWindowBackgroundColor("mName", "aName", 0xffffffff, callingUid);
    EXPECT_EQ(res, WMError::WM_ERROR_NO_MEM);
    EXPECT_EQ(ssm_->startingWindowColorFromAppMap_.size(), 0u);
}

/**
 * @tc.name: SetStartWindowBackgroundColorUidMismatch
 * @tc.desc: SetStartWindowBackgroundColor rejects mismatched calling uid and does not update app color map
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerPatternTest, SetStartWindowBackgroundColorUidMismatch, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    int32_t callingUid = static_cast<int32_t>(IPCSkeleton::GetCallingUid());
    int32_t mismatchUid = callingUid + 1;
    ssm_->startingWindowColorFromAppMap_["existingBundle"]["existingKey"] = 0x12345678;
    std::string errMsg = "stale message";

    auto res = ssm_->SetStartWindowBackgroundColor("mName", "aName", 0xffffffff, mismatchUid, errMsg);

    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_CALLING);
    EXPECT_EQ(errMsg, "invalid calling uid");
    EXPECT_EQ(ssm_->startingWindowColorFromAppMap_.size(), 1u);
    auto iter = ssm_->startingWindowColorFromAppMap_.find("existingBundle");
    ASSERT_NE(iter, ssm_->startingWindowColorFromAppMap_.end());
    ASSERT_EQ(iter->second.size(), 1u);
    EXPECT_EQ(iter->second.at("existingKey"), 0x12345678u);
}

/**
 * @tc.name: SetStartWindowBackgroundColorUidMismatchWithoutErrMsg
 * @tc.desc: SetStartWindowBackgroundColor overload without errMsg rejects mismatched calling uid
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerPatternTest, SetStartWindowBackgroundColorUidMismatchWithoutErrMsg, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    int32_t callingUid = static_cast<int32_t>(IPCSkeleton::GetCallingUid());
    int32_t mismatchUid = callingUid + 1;

    auto res = ssm_->SetStartWindowBackgroundColor("mName", "aName", 0xffffffff, mismatchUid);

    EXPECT_EQ(res, WMError::WM_ERROR_INVALID_CALLING);
    EXPECT_EQ(ssm_->startingWindowColorFromAppMap_.size(), 0u);
}

/**
 * @tc.name: ClearStartWindowColorFromAppMapRemovesTargetBundle
 * @tc.desc: ClearStartWindowColorFromAppMap erases only the target bundle entry
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerPatternTest, ClearStartWindowColorFromAppMapRemovesTargetBundle, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ssm_->startingWindowColorFromAppMap_["bundleA"]["moduleAabilityA"] = 0x11111111;
    ssm_->startingWindowColorFromAppMap_["bundleB"]["moduleBabilityB"] = 0x22222222;

    ssm_->ClearStartWindowColorFromAppMap("bundleA");

    EXPECT_EQ(ssm_->startingWindowColorFromAppMap_.size(), 1u);
    EXPECT_EQ(ssm_->startingWindowColorFromAppMap_.find("bundleA"), ssm_->startingWindowColorFromAppMap_.end());
    auto iter = ssm_->startingWindowColorFromAppMap_.find("bundleB");
    ASSERT_NE(iter, ssm_->startingWindowColorFromAppMap_.end());
    ASSERT_EQ(iter->second.size(), 1u);
    EXPECT_EQ(iter->second.at("moduleBabilityB"), 0x22222222u);
}

/**
 * @tc.name: ClearStartWindowColorFromAppMapWhenBundleAbsent
 * @tc.desc: ClearStartWindowColorFromAppMap keeps existing entries when bundle is absent
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerPatternTest, ClearStartWindowColorFromAppMapWhenBundleAbsent, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ssm_->startingWindowColorFromAppMap_["bundleA"]["moduleAabilityA"] = 0x11111111;

    ssm_->ClearStartWindowColorFromAppMap("notExistBundle");

    EXPECT_EQ(ssm_->startingWindowColorFromAppMap_.size(), 1u);
    auto iter = ssm_->startingWindowColorFromAppMap_.find("bundleA");
    ASSERT_NE(iter, ssm_->startingWindowColorFromAppMap_.end());
    EXPECT_EQ(iter->second.at("moduleAabilityA"), 0x11111111u);
}

/**
 * @tc.name: OnBundleUpdatedClearsStartWindowColorFromAppMap
 * @tc.desc: OnBundleUpdated async task clears the updated bundle from app color map
 * @tc.type: FUNC
 */
HWTEST_F(SceneSessionManagerPatternTest, OnBundleUpdatedClearsStartWindowColorFromAppMap, TestSize.Level1)
{
    ASSERT_NE(ssm_, nullptr);
    ASSERT_NE(ssm_->taskScheduler_, nullptr);
    ssm_->startingWindowColorFromAppMap_["bundleA"]["moduleAabilityA"] = 0x11111111;
    ssm_->startingWindowColorFromAppMap_["bundleB"]["moduleBabilityB"] = 0x22222222;

    ssm_->OnBundleUpdated("bundleA", 0);
    ssm_->taskScheduler_->PostVoidSyncTask([] {});

    EXPECT_EQ(ssm_->startingWindowColorFromAppMap_.size(), 1u);
    EXPECT_EQ(ssm_->startingWindowColorFromAppMap_.find("bundleA"), ssm_->startingWindowColorFromAppMap_.end());
    auto iter = ssm_->startingWindowColorFromAppMap_.find("bundleB");
    ASSERT_NE(iter, ssm_->startingWindowColorFromAppMap_.end());
    ASSERT_EQ(iter->second.size(), 1u);
    EXPECT_EQ(iter->second.at("moduleBabilityB"), 0x22222222u);
}

} // namespace
} // namespace Rosen
} // namespace OHOS

