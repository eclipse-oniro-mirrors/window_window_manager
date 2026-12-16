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
 
#include <gtest/gtest.h>
#include <transaction/rs_transaction.h>
 
#include "float_view_manager.h"
#include "floating_ball_manager.h"
#include "iremote_object_mocker.h"
#include "mock_session.h"
#include "window_helper.h"
#include "window_manager_hilog.h"
#include "window_session_impl.h"
 
using namespace testing;
using namespace testing::ext;
 
namespace OHOS {
namespace Rosen {
namespace {
constexpr int32_t PERSISTENT_ID = 100;
constexpr uint32_t WAIT_SYNC_IN_NS = 200000;
}
 
class WindowSessionImplTest6 : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;
 
    void PrepareConnectableWindow(WindowType type);
 
    sptr<WindowSessionImpl> window_ = nullptr;
    sptr<SessionMocker> session_ = nullptr;
};
 
void WindowSessionImplTest6::SetUpTestCase() {}
 
void WindowSessionImplTest6::TearDownTestCase() {}
 
void WindowSessionImplTest6::SetUp()
{
    // Reset static support flags to a known baseline to avoid cross-case pollution.
    FloatViewManager::isSupportFloatView_ = false;
    FloatingBallManager::isSupportFloatingBall_ = false;
 
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("WindowSessionImplTest6");
    window_ = sptr<WindowSessionImpl>::MakeSptr(option);
    ASSERT_NE(window_, nullptr);
    window_->GetProperty()->SetPersistentId(PERSISTENT_ID);
    window_->GetProperty()->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
 
    SessionInfo sessionInfo = { "WindowSessionImplTest6", "WindowSessionImplTest6", "WindowSessionImplTest6" };
    session_ = sptr<SessionMocker>::MakeSptr(sessionInfo);
    ASSERT_NE(session_, nullptr);
    window_->hostSession_ = session_;
 
    ON_CALL(*session_, Connect(_, _, _, _, _, _, _, _, _))
        .WillByDefault(Invoke([](const sptr<ISessionStage>& sessionStage,
        const sptr<IWindowEventChannel>& eventChannel, uint64_t nodeId,
        SystemSessionConfig& systemConfig, sptr<IRemoteObject>& renderSession,
        std::shared_ptr<RSSurfaceNode>& surfaceNode, sptr<WindowSessionProperty> property,
        sptr<IRemoteObject> token, const std::string& identityToken) {
            Rosen::RSSurfaceNodeConfig surfaceNodeConfig = { .SurfaceNodeName = "TestSurfaceNode" };
            surfaceNode = std::make_shared<Rosen::RSSurfaceNode>(surfaceNodeConfig, true);
            renderSession = new IRemoteObjectMocker();
            return WSError::WS_OK;
        }));
    // Declare the expected calls so gmock does not report "uninteresting mock function call".
    // Times(AnyNumber()) keeps the original default behavior/return values without adding assertions.
    EXPECT_CALL(*session_, Connect(_, _, _, _, _, _, _, _, _)).Times(AnyNumber());
    EXPECT_CALL(*session_, Disconnect(_, _, _)).Times(AnyNumber());
}
 
void WindowSessionImplTest6::TearDown()
{
    window_ = nullptr;
    session_ = nullptr;
    FloatViewManager::isSupportFloatView_ = false;
    FloatingBallManager::isSupportFloatingBall_ = false;
    usleep(WAIT_SYNC_IN_NS);
}
 
void WindowSessionImplTest6::PrepareConnectableWindow(WindowType type)
{
    window_->GetProperty()->SetWindowType(type);
    window_->GetProperty()->SetPersistentId(PERSISTENT_ID);
}
 
/**
 * @tc.name: Connect_MainWindow_SyncSupportFlagsTrue
 * @tc.desc: When the session type is a main window, Connect assigns the float view and floating ball
 *           support flags from windowSystemConfig_ (both true).
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionImplTest6, Connect_MainWindow_SyncSupportFlagsTrue, TestSize.Level1)
{
    PrepareConnectableWindow(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window_->windowSystemConfig_.supportCreateFloatView_ = true;
    window_->windowSystemConfig_.supportCreateFloatingBall_ = true;
 
    ASSERT_EQ(WMError::WM_OK, window_->Connect());
    EXPECT_TRUE(FloatViewManager::isSupportFloatView_);
    EXPECT_TRUE(FloatingBallManager::isSupportFloatingBall_);
}
 
/**
 * @tc.name: Connect_MainWindow_SyncSupportFlagsFalse
 * @tc.desc: When the session type is a main window, Connect overwrites the static support flags with
 *           windowSystemConfig_ values (assignment rather than OR). Pre-set statics to true, config to
 *           false, and verify the statics become false.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionImplTest6, Connect_MainWindow_SyncSupportFlagsFalse, TestSize.Level1)
{
    PrepareConnectableWindow(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    FloatViewManager::isSupportFloatView_ = true;
    FloatingBallManager::isSupportFloatingBall_ = true;
    window_->windowSystemConfig_.supportCreateFloatView_ = false;
    window_->windowSystemConfig_.supportCreateFloatingBall_ = false;
 
    ASSERT_EQ(WMError::WM_OK, window_->Connect());
    EXPECT_FALSE(FloatViewManager::isSupportFloatView_);
    EXPECT_FALSE(FloatingBallManager::isSupportFloatingBall_);
}
 
/**
 * @tc.name: Connect_NonMainWindow_KeepSupportFlags
 * @tc.desc: When the session type is not a main window, Connect does not touch the static support flags.
 *           Pre-set statics to true and config to false; statics must remain true.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionImplTest6, Connect_NonMainWindow_KeepSupportFlags, TestSize.Level1)
{
    PrepareConnectableWindow(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    FloatViewManager::isSupportFloatView_ = true;
    FloatingBallManager::isSupportFloatingBall_ = true;
    window_->windowSystemConfig_.supportCreateFloatView_ = false;
    window_->windowSystemConfig_.supportCreateFloatingBall_ = false;
 
    ASSERT_EQ(WMError::WM_OK, window_->Connect());
    EXPECT_TRUE(FloatViewManager::isSupportFloatView_);
    EXPECT_TRUE(FloatingBallManager::isSupportFloatingBall_);
}
} // namespace Rosen
} // namespace OHOS