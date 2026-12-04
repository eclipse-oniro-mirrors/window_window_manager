/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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

/**
 * @file window_pattern_bind_dock_snapshot_test.cpp
 * @brief Unit tests for the bindDock sub-window snapshot persistence changes.
 *
 * Covered changes:
 * Session::InitScenePersistenceForBindDock(): lazily creates scenePersistence_ for bindDock sub-windows.
 * Session::CheckSurfaceNodeForSnapshot(): does not delete the snapshot and returns false when the
 * bindDock sub-window buffer is unavailable.
 * SceneSessionManager::GetSessionSnapshotPixelMap(): skips and returns nullptr directly for non-bindDock
 * sub-windows; falls back to live capture when the cache is empty (needSnapshot=false falls back directly;
 * needSnapshot=true also falls back to a second capture when the first capture fails and there is no cache);
 * aligns useCurWindow for bindDock sub-windows (except LEASH_NODE).
 *
 * Dependency notes:
 * IsSubWindowBindDock() is a non-virtual member function bool IsSubWindowBindDock() const, whose
 * implementation reads GetSessionProperty()->IsSubWindowBindDock().
 *
 * Tests set whether the sub-window is bound to Dock via GetSessionProperty()->SetBindDock().
 *
 * To verify the fallback and useCurWindow alignment logic of GetSessionSnapshotPixelMap, this file overrides
 * `Session::Snapshot(const SnapshotOptions&)` (declared virtual in session.h) to record calls and arguments.
 *
 * This file needs to access protected/private members of the class under test (scenePersistence_,
 * sceneSessionMap_, RSSurfaceNode::bufferAvailable_), so the access-control macros are enabled after the
 * system headers and before the project headers.
 *
 * This file is registered in the window_pattern_snapshot_test unit test target.
 */

#include <gtest/gtest.h>

// Allow unit tests to access protected/private members of the class under test (effective only in this TU).
#define private public  // NOLINT(readability-identifier-naming)
#define protected public  // NOLINT(readability-identifier-naming)

#include <ui/rs_surface_node.h>

#include "interfaces/include/ws_common.h"
#include "session_info.h"
#include "session/host/include/scene_persistence.h"
#include "session/host/include/scene_session.h"
#include "session_manager/include/scene_session_manager.h"
#include "mock/mock_accesstoken_kit.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {
namespace {

/**
 * Test Session subclass: the bindDock state is set via GetSessionProperty()->SetBindDock(), and
 * Session::IsSubWindowBindDock() (non-virtual, implemented by another team) reads that property.
 */
class BindDockSession : public Session {
public:
    explicit BindDockSession(const SessionInfo& info) : Session(info) {}
    ~BindDockSession() override = default;
};

/**
 * Test SceneSession subclass: the bindDock state is set via GetSessionProperty()->SetBindDock(); it also
 * overrides Snapshot(const SnapshotOptions&) (declared virtual in session.h) to record calls and useCurWindow,
 * for verifying the fallback capture and useCurWindow alignment logic of GetSessionSnapshotPixelMap.
 */
class BindDockSceneSession : public SceneSession {
public:
    BindDockSceneSession(const SessionInfo& info, const sptr<SpecificSessionCallback>& specificCallback)
        : SceneSession(info, specificCallback) {}
    ~BindDockSceneSession() override = default;
    std::shared_ptr<Media::PixelMap> Snapshot(const Session::SnapshotOptions& options) const override
    {
        snapshotCallCount_++;
        lastSnapshotUseCurWindow_ = options.useCurWindow;
        return nullptr;
    }
    int32_t GetSnapshotCallCount() const
    {
        return snapshotCallCount_;
    }
    bool GetLastSnapshotUseCurWindow() const
    {
        return lastSnapshotUseCurWindow_;
    }
private:
    mutable int32_t snapshotCallCount_ = 0;
    mutable bool lastSnapshotUseCurWindow_ = false;
};

} // namespace

class WindowPatternBindDockSnapshotTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;
    static sptr<SceneSessionManager> ssm_;

    sptr<BindDockSession> CreateSession(WindowType windowType, bool isBindDock, const std::string& name)
    {
        SessionInfo info;
        info.abilityName_ = name;
        info.bundleName_ = name;
        sptr<BindDockSession> session = sptr<BindDockSession>::MakeSptr(info);
        if (session == nullptr) {
            return nullptr;
        }
        session->GetSessionProperty()->SetWindowType(windowType);
        session->GetSessionProperty()->SetBindDock(isBindDock);
        return session;
    }

    sptr<BindDockSceneSession> CreateSceneSession(bool isBindDock, const std::string& name)
    {
        SessionInfo info;
        info.abilityName_ = name;
        info.bundleName_ = name;
        sptr<BindDockSceneSession> sceneSession = sptr<BindDockSceneSession>::MakeSptr(info, nullptr);
        if (sceneSession == nullptr || ssm_ == nullptr) {
            return nullptr;
        }
        sceneSession->GetSessionProperty()->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
        sceneSession->GetSessionProperty()->SetBindDock(isBindDock);
        ssm_->sceneSessionMap_.insert(std::make_pair(1, sceneSession));
        return sceneSession;
    }
};

sptr<SceneSessionManager> WindowPatternBindDockSnapshotTest::ssm_ = nullptr;

void WindowPatternBindDockSnapshotTest::SetUpTestCase()
{
    ssm_ = &SceneSessionManager::GetInstance();
}

void WindowPatternBindDockSnapshotTest::TearDownTestCase()
{
    ssm_ = nullptr;
}

void WindowPatternBindDockSnapshotTest::SetUp() {}

void WindowPatternBindDockSnapshotTest::TearDown()
{
    if (ssm_) {
        ssm_->sceneSessionMap_.clear();
    }
}

namespace {

/**
 * @tc.name: InitScenePersistenceForBindDockMainWindow
 * @tc.desc: The main window does not create scenePersistence_
 * @tc.type: FUNC
 */
HWTEST_F(WindowPatternBindDockSnapshotTest, InitScenePersistenceForBindDockMainWindow, TestSize.Level1)
{
    sptr<BindDockSession> session = CreateSession(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW, true, "BindDockMainWindow");
    ASSERT_NE(session, nullptr);
    session->scenePersistence_ = nullptr;

    session->InitScenePersistenceForBindDock();
    EXPECT_EQ(session->scenePersistence_, nullptr);
}

/**
 * @tc.name: InitScenePersistenceForBindDockSubWindowNotBindDock
 * @tc.desc: A sub-window that is not bound to Dock does not create scenePersistence_
 * @tc.type: FUNC
 */
HWTEST_F(WindowPatternBindDockSnapshotTest, InitScenePersistenceForBindDockSubWindowNotBindDock, TestSize.Level1)
{
    sptr<BindDockSession> session = CreateSession(WindowType::WINDOW_TYPE_APP_SUB_WINDOW, false, "BindDockSubWindow");
    ASSERT_NE(session, nullptr);
    session->scenePersistence_ = nullptr;

    session->InitScenePersistenceForBindDock();
    EXPECT_EQ(session->scenePersistence_, nullptr);
}

/**
 * @tc.name: InitScenePersistenceForBindDockSubWindow
 * @tc.desc: A bindDock sub-window creates scenePersistence_
 * @tc.type: FUNC
 */
HWTEST_F(WindowPatternBindDockSnapshotTest, InitScenePersistenceForBindDockSubWindow, TestSize.Level1)
{
    sptr<BindDockSession> session =
        CreateSession(WindowType::WINDOW_TYPE_APP_SUB_WINDOW, true, "BindDockSubWindowCreate");
    ASSERT_NE(session, nullptr);
    session->scenePersistence_ = nullptr;

    session->InitScenePersistenceForBindDock();
    EXPECT_NE(session->scenePersistence_, nullptr);
}

/**
 * @tc.name: InitScenePersistenceForBindDockAlreadyExist
 * @tc.desc: scenePersistence_ is not created again when it already exists
 * @tc.type: FUNC
 */
HWTEST_F(WindowPatternBindDockSnapshotTest, InitScenePersistenceForBindDockAlreadyExist, TestSize.Level1)
{
    sptr<BindDockSession> session =
        CreateSession(WindowType::WINDOW_TYPE_APP_SUB_WINDOW, true, "BindDockSubWindowExist");
    ASSERT_NE(session, nullptr);
    sptr<ScenePersistence> existing = sptr<ScenePersistence>::MakeSptr("bundleName", 1);
    ASSERT_NE(existing, nullptr);
    session->scenePersistence_ = existing;

    session->InitScenePersistenceForBindDock();
    EXPECT_EQ(session->scenePersistence_, existing);
}

/**
 * @tc.name: CheckSurfaceNodeForSnapshotBindDockBufferUnavailable
 * @tc.desc: The snapshot is not deleted when the bindDock sub-window buffer is unavailable (returns false)
 * @tc.type: FUNC
 */
HWTEST_F(WindowPatternBindDockSnapshotTest, CheckSurfaceNodeForSnapshotBindDockBufferUnavailable, TestSize.Level1)
{
    sptr<BindDockSession> session =
        CreateSession(WindowType::WINDOW_TYPE_APP_SUB_WINDOW, true, "BindDockBufferUnavailable");
    ASSERT_NE(session, nullptr);
    session->scenePersistence_ = sptr<ScenePersistence>::MakeSptr("bundleName", 1);
    session->isPersistentImageFit_ = false;

    struct RSSurfaceNodeConfig config;
    auto surfaceNode = RSSurfaceNode::Create(config);
    ASSERT_NE(surfaceNode, nullptr);
    surfaceNode->bufferAvailable_ = false;

    EXPECT_EQ(session->CheckSurfaceNodeForSnapshot(surfaceNode), false);
}

/**
 * @tc.name: CheckSurfaceNodeForSnapshotNotBindDockBufferUnavailable
 * @tc.desc: The snapshot is deleted when a non-bindDock window buffer is unavailable (returns false)
 * @tc.type: FUNC
 */
HWTEST_F(WindowPatternBindDockSnapshotTest, CheckSurfaceNodeForSnapshotNotBindDockBufferUnavailable, TestSize.Level1)
{
    sptr<BindDockSession> session =
        CreateSession(WindowType::WINDOW_TYPE_APP_SUB_WINDOW, false, "NotBindDockBufferUnavailable");
    ASSERT_NE(session, nullptr);
    session->scenePersistence_ = sptr<ScenePersistence>::MakeSptr("bundleName", 1);
    session->isPersistentImageFit_ = false;

    struct RSSurfaceNodeConfig config;
    auto surfaceNode = RSSurfaceNode::Create(config);
    ASSERT_NE(surfaceNode, nullptr);
    surfaceNode->bufferAvailable_ = false;

    EXPECT_EQ(session->CheckSurfaceNodeForSnapshot(surfaceNode), false);
}

/**
 * @tc.name: GetSessionSnapshotPixelMapSubWindowNotBindDock
 * @tc.desc: A non-bindDock sub-window skips snapshotting and returns nullptr directly
 * @tc.type: FUNC
 */
HWTEST_F(WindowPatternBindDockSnapshotTest, GetSessionSnapshotPixelMapSubWindowNotBindDock, TestSize.Level1)
{
    sptr<BindDockSceneSession> sceneSession = CreateSceneSession(false, "BindDockPixelMap");
    ASSERT_NE(sceneSession, nullptr);

    int32_t persistentId = 1;
    float scaleParam = 0.5f;
    auto result = ssm_->GetSessionSnapshotPixelMap(persistentId, scaleParam);
    EXPECT_EQ(result, nullptr);
}

/**
 * @tc.name: GetSessionSnapshotPixelMapBindDockFallbackLiveCapture
 * @tc.desc: A bindDock sub-window falls back to live capture when the cache is empty and needSnapshot=false
 * @tc.type: FUNC
 */
HWTEST_F(WindowPatternBindDockSnapshotTest, GetSessionSnapshotPixelMapBindDockFallbackLiveCapture, TestSize.Level1)
{
    sptr<BindDockSceneSession> sceneSession = CreateSceneSession(true, "BindDockFallback");
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->isPersistentImageFit_ = false;
    sceneSession->scenePersistence_ = nullptr;

    int32_t persistentId = 1;
    float scaleParam = 0.5f;
    auto result = ssm_->GetSessionSnapshotPixelMap(persistentId, scaleParam, SnapshotNodeType::DEFAULT_NODE, false);
    EXPECT_EQ(result, nullptr);
    // When needSnapshot=false and the cache is empty, it falls back to live capture (Snapshot called once),
    // with useCurWindow aligned to true.
    EXPECT_EQ(sceneSession->GetSnapshotCallCount(), 1);
    EXPECT_EQ(sceneSession->GetLastSnapshotUseCurWindow(), true);
}

/**
 * @tc.name: GetSessionSnapshotPixelMapBindDockFallbackWhenNeedSnapshot
 * @tc.desc: When needSnapshot=true and live capture fails with no cache, the bindDock fallback capture is still used
 * @tc.type: FUNC
 */
HWTEST_F(WindowPatternBindDockSnapshotTest, GetSessionSnapshotPixelMapBindDockFallbackWhenNeedSnapshot, TestSize.Level1)
{
    sptr<BindDockSceneSession> sceneSession = CreateSceneSession(true, "BindDockFallbackNeedSnapshot");
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->isPersistentImageFit_ = false;
    sceneSession->scenePersistence_ = nullptr;

    int32_t persistentId = 1;
    float scaleParam = 0.5f;
    auto result = ssm_->GetSessionSnapshotPixelMap(persistentId, scaleParam, SnapshotNodeType::DEFAULT_NODE, true);
    EXPECT_EQ(result, nullptr);
    // When needSnapshot=true, it first performs live capture; on failure with no cache it still performs
    // the bindDock fallback capture.
    EXPECT_EQ(sceneSession->GetSnapshotCallCount(), 2);
}

/**
 * @tc.name: GetSessionSnapshotPixelMapBindDockUseCurWindowLeash
 * @tc.desc: LEASH_NODE goes through the gray-application path, so the fallback capture useCurWindow is aligned to false
 * @tc.type: FUNC
 */
HWTEST_F(WindowPatternBindDockSnapshotTest, GetSessionSnapshotPixelMapBindDockUseCurWindowLeash, TestSize.Level1)
{
    sptr<BindDockSceneSession> sceneSession = CreateSceneSession(true, "BindDockLeash");
    ASSERT_NE(sceneSession, nullptr);
    sceneSession->isPersistentImageFit_ = false;
    sceneSession->scenePersistence_ = nullptr;

    int32_t persistentId = 1;
    float scaleParam = 0.5f;
    auto result = ssm_->GetSessionSnapshotPixelMap(persistentId, scaleParam, SnapshotNodeType::LEASH_NODE, false);
    EXPECT_EQ(result, nullptr);
    EXPECT_EQ(sceneSession->GetSnapshotCallCount(), 1);
    EXPECT_EQ(sceneSession->GetLastSnapshotUseCurWindow(), false);
}

} // namespace
} // namespace Rosen
} // namespace OHOS