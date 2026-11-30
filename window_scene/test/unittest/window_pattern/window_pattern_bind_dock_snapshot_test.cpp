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
 * @brief bindDock 子窗口快照持久化相关改动的单元测试。
 * 覆盖的改动点：
 * Session::InitScenePersistenceForBindDock()：为 bindDock 子窗口懒建 scenePersistence_。
 * Session::CheckSurfaceNodeForSnapshot()：bindDock 子窗口 buffer 不可用时不删除快照，并返回 false。
 * SceneSessionManager::GetSessionSnapshotPixelMap()：非 bindDock 子窗口直接跳过返回 nullptr；
 * 缓存为空时回退实时抓图（needSnapshot=false 直接兜底；needSnapshot=true 首次抓图失败且无缓存时也兜底二次抓图）；
 * bindDock 子窗口 useCurWindow 对齐（LEASH_NODE 除外）。
 *
 * 依赖说明：
 * IsSubWindowBindDock() 是普通成员函数 bool IsSubWindowBindDock() const（非虚），
 * 实现读取 GetSessionProperty()->IsSubWindowBindDock()；
 *
 * 测试通过 GetSessionProperty()->SetBindDock() 设置「子窗口是否绑定 Dock」。
 *
 * 为验证 GetSessionSnapshotPixelMap 的兜底与 useCurWindow 对齐逻辑，本文件 override 了
 * `Session::Snapshot(const SnapshotOptions&)`（session.h 中已声明为 virtual）以记录调用与入参。
 *
 * 本文件需要访问被测类的 protected/private 成员（scenePersistence_、sceneSessionMap_、
 * RSSurfaceNode::bufferAvailable_），因此在系统头之后、项目头之前打开访问控制宏。
 */

#include <gtest/gtest.h>

// 允许单测访问被测类的 protected/private 成员（仅本编译单元生效）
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
 * 测试用 Session 子类：bindDock 状态通过 GetSessionProperty()->SetBindDock() 设置，
 * Session::IsSubWindowBindDock()（非虚，由其它团队实现）会读取该属性。
 */
class BindDockSession : public Session {
public:
    explicit BindDockSession(const SessionInfo& info) : Session(info) {}
    ~BindDockSession() override = default;
};

/**
 * 测试用 SceneSession 子类：bindDock 状态通过 GetSessionProperty()->SetBindDock() 设置；
 * 并 override Snapshot(const SnapshotOptions&)（session.h 已声明 virtual）记录调用与 useCurWindow，
 * 用于验证 GetSessionSnapshotPixelMap 的兜底抓图与 useCurWindow 对齐逻辑。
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
 * @tc.desc: 主窗口不会创建 scenePersistence_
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
 * @tc.desc: 子窗口但未绑定 Dock 时不会创建 scenePersistence_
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
 * @tc.desc: bindDock 子窗口会创建 scenePersistence_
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
 * @tc.desc: scenePersistence_ 已存在时不重复创建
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
 * @tc.desc: bindDock 子窗口 buffer 不可用时不删除快照（返回 false）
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
 * @tc.desc: 非 bindDock 窗口 buffer 不可用时删除快照（返回 false）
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
 * @tc.desc: 非 bindDock 子窗口跳过快照，直接返回 nullptr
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
 * @tc.desc: bindDock 子窗口缓存为空且 needSnapshot=false 时，回退到实时抓图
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
    // needSnapshot=false 且缓存为空时，应回退到实时抓图（Snapshot 被调用一次），useCurWindow 对齐为 true。
    EXPECT_EQ(sceneSession->GetSnapshotCallCount(), 1);
    EXPECT_EQ(sceneSession->GetLastSnapshotUseCurWindow(), true);
}

/**
 * @tc.name: GetSessionSnapshotPixelMapBindDockFallbackWhenNeedSnapshot
 * @tc.desc: needSnapshot=true 且实时抓图失败、无缓存时，仍走 bindDock 兜底二次抓图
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
    // needSnapshot=true 时先走实时抓图，失败且无缓存时仍会走 bindDock 兜底二次抓图。
    EXPECT_EQ(sceneSession->GetSnapshotCallCount(), 2);
}

/**
 * @tc.name: GetSessionSnapshotPixelMapBindDockUseCurWindowLeash
 * @tc.desc: LEASH_NODE 走灰色应用链路，兜底抓图 useCurWindow 应对齐为 false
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