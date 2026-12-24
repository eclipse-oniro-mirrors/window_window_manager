/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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
#include <gmock/gmock.h>
#include <parameters.h>

#include "ability_context_impl.h"
#include "display_info.h"
#include "mock_display_manager_adapter.h"
#include "mock_session.h"
#include "mock_uicontent.h"
#include "mock_window_adapter.h"
#include "mock_window_scene_session_impl.h"
#include "scene_board_judgement.h"
#include "session/host/include/scene_session.h"
#include "singleton_mocker.h"
#include "window_limits_threshold.h"
#include "window_scene_session_impl.h"
#include "window_session_impl.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {

class MockWindowChangeListener : public IWindowChangeListener {
public:
    MOCK_METHOD3(OnSizeChange,
                 void(Rect rect, WindowSizeChangeReason reason, const std::shared_ptr<RSTransaction>& rsTransaction));
};

class MockWindowLifeCycleListener : public IWindowLifeCycle {
public:
    MOCK_METHOD0(AfterForeground, void(void));
    MOCK_METHOD0(AfterBackground, void(void));
    MOCK_METHOD0(AfterFocused, void(void));
    MOCK_METHOD0(AfterUnfocused, void(void));
    MOCK_METHOD1(ForegroundFailed, void(int32_t));
    MOCK_METHOD0(AfterActive, void(void));
    MOCK_METHOD0(AfterInactive, void(void));
    MOCK_METHOD0(AfterResumed, void(void));
    MOCK_METHOD0(AfterPaused, void(void));
};

class WindowSceneSessionImplLayoutTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    std::shared_ptr<AbilityRuntime::AbilityContext> abilityContext_;

protected:
    // Helper function to create WindowSceneSessionImpl with option
    sptr<WindowSceneSessionImpl> CreateWindowSession(const std::string& name, WindowType windowType)
    {
        sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
        option->SetWindowName(name);
        sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
        window->property_->SetWindowType(windowType);
        return window;
    }

private:
    RSSurfaceNode::SharedPtr CreateRSSurfaceNode();
    static constexpr uint32_t WAIT_SYNC_IN_NS = 200000;
    static constexpr uint32_t WAIT_SERVERAL_FRAMES = 36000;
};

void WindowSceneSessionImplLayoutTest::SetUpTestCase() {}

void WindowSceneSessionImplLayoutTest::TearDownTestCase() {}

void WindowSceneSessionImplLayoutTest::SetUp()
{
    abilityContext_ = std::make_shared<AbilityRuntime::AbilityContextImpl>();
}

void WindowSceneSessionImplLayoutTest::TearDown()
{
    usleep(WAIT_SYNC_IN_NS);
    abilityContext_ = nullptr;
}

RSSurfaceNode::SharedPtr WindowSceneSessionImplLayoutTest::CreateRSSurfaceNode()
{
    struct RSSurfaceNodeConfig rsSurfaceNodeConfig;
    rsSurfaceNodeConfig.SurfaceNodeName = "startingWindowTestSurfaceNode";
    auto surfaceNode = RSSurfaceNode::Create(rsSurfaceNodeConfig, RSSurfaceNodeType::DEFAULT);
    return surfaceNode;
}

namespace {
// WorkArea capping test env: display 2000x1000 px, vpr 2.0, workArea 2000x1000, percentage 81
constexpr int32_t WORK_AREA_TEST_PERCENTAGE = 81;
constexpr uint32_t WORK_AREA_TEST_CAP_W = 1620; // 2000 * 0.81
constexpr uint32_t WORK_AREA_TEST_CAP_H = 810;  // 1000 * 0.81
constexpr float WORK_AREA_TEST_VPR = 2.0f;
constexpr float DEFAULT_DENSITY = 1.9f;

// Inject the limits-threshold config into WindowLimitsThreshold (updates parameter and static cache).
// Each test case calls this explicitly, so no cross-case pollution of the cached config.
void SaveWorkAreaThresholdConfig(bool enable, int32_t percentage)
{
    WindowLimitsThresholdConfig config;
    config.enable = enable;
    config.limitsThresholdPercentage = percentage;
    WindowLimitsThreshold::SaveLimitsThresholdConfig(config);
}

// Disable the work-area min-limit capping (WindowLimitsThreshold); the caller keeps responsibility
// for saving/restoring the original config.
void DisableWorkAreaCapping()
{
    WindowLimitsThresholdConfig disabledConfig;
    disabledConfig.enable = false;
    disabledConfig.limitsThresholdPercentage = 0;
    WindowLimitsThreshold::SaveLimitsThresholdConfig(disabledConfig);
}

sptr<DisplayInfo> CreateWorkAreaTestDisplayInfo()
{
    sptr<DisplayInfo> displayInfo = sptr<DisplayInfo>::MakeSptr();
    displayInfo->SetDisplayId(0);
    displayInfo->SetWidth(2000);
    displayInfo->SetHeight(1000);
    displayInfo->SetVirtualPixelRatio(WORK_AREA_TEST_VPR);
    return displayInfo;
}

sptr<MockWindowSceneSessionImpl> CreateWorkAreaTestWindow(const std::string& name)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName(name);
    option->SetDisplayId(0);
    sptr<MockWindowSceneSessionImpl> window = sptr<MockWindowSceneSessionImpl>::MakeSptr(option);
    window->GetProperty()->SetPersistentId(1);
    window->GetProperty()->SetDisplayId(0);
    window->GetProperty()->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->state_ = WindowState::STATE_FROZEN;
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    window->hostSession_ = sptr<SessionMocker>::MakeSptr(sessionInfo);
    SaveWorkAreaThresholdConfig(true, WORK_AREA_TEST_PERCENTAGE);
    return window;
}

// Create the common mocked main-window for the density/limits tests; also returns the mocked host
// session so callers can set EXPECT_CALL on it.
sptr<MockWindowSceneSessionImpl> CreateMockedMainWindow(const std::string& name, sptr<SessionMocker>& session)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName(name);
    option->SetDisplayId(0);
    sptr<MockWindowSceneSessionImpl> window = sptr<MockWindowSceneSessionImpl>::MakeSptr(option);
    window->GetProperty()->SetPersistentId(1);
    window->GetProperty()->SetDisplayId(0);
    window->GetProperty()->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->state_ = WindowState::STATE_FROZEN;
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    return window;
}

// Create a real (non-mock) window with an independent density for SetWindowLimits cases.
sptr<WindowSceneSessionImpl> CreateUniqueDensityTestWindow(const std::string& name)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName(name);
    option->SetDisplayId(0);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->state_ = WindowState::STATE_FROZEN;
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    window->hostSession_ = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->useUniqueDensity_ = true;
    window->virtualPixelRatio_ = DEFAULT_DENSITY;
    return window;
}

// Mock both GetVirtualPixelRatio overloads to return the given density: the float& overload is
// called by the limits branch of UpdateDensityInner and again on the display-info change path
// (UpdateViewportConfig), so it must be WillRepeatedly, not WillOnce.
void MockDensityOverloads(const sptr<MockWindowSceneSessionImpl>& window, float vpr)
{
    EXPECT_CALL(*window, GetVirtualPixelRatio(::testing::An<const sptr<DisplayInfo>&>()))
        .WillRepeatedly(::testing::Return(vpr));
    EXPECT_CALL(*window, GetVirtualPixelRatio(
        ::testing::An<float&>(), ::testing::An<sptr<DisplayInfo>*>()))
        .WillRepeatedly(::testing::DoAll(::testing::SetArgReferee<0>(vpr),
            ::testing::Return(WMError::WM_OK)));
}

// Set up display adapter mocks: displayInfo 2000x1000/vpr 2.0, workArea 2000x1000
std::unique_ptr<SingletonMocker<DisplayManagerAdapter, MockDisplayManagerAdapter>>
    SetUpWorkAreaDisplayMock()
{
    using DisplayMocker = SingletonMocker<DisplayManagerAdapter, MockDisplayManagerAdapter>;
    auto displayMocker = std::make_unique<DisplayMocker>();
    EXPECT_CALL(displayMocker->Mock(), GetDisplayInfo(_, _))
        .WillRepeatedly(Return(CreateWorkAreaTestDisplayInfo()));
    DMRect workArea = { 0, 0, 2000, 1000 };
    EXPECT_CALL(displayMocker->Mock(), GetAvailableArea(_, _))
        .WillRepeatedly(DoAll(SetArgReferee<1>(workArea), Return(DMError::DM_OK)));
    return displayMocker;
}
} // namespace

namespace {

/**
 * @tc.name: SetAspectRatio01
 * @tc.desc: SetAspectRatio test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, SetAspectRatio01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetAspectRatio01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::APP_SUB_WINDOW_BASE);
    ASSERT_EQ(WMError::WM_ERROR_INVALID_WINDOW, window->SetAspectRatio(0.1));
}

/**
 * @tc.name: SetAspectRatio02
 * @tc.desc: SetAspectRatio test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, SetAspectRatio02, TestSize.Level0)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetAspectRatio02");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::APP_SUB_WINDOW_BASE);
    ASSERT_EQ(WMError::WM_ERROR_INVALID_WINDOW, window->SetAspectRatio(0.1));

    window->property_->SetPersistentId(1);
    window->property_->SetDisplayId(0);
    WindowLimits windowLimits = { 3000, 3000, 2000, 2000, 2.0, 2.0 };
    window->property_->SetWindowLimits(windowLimits);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SceneSession> session = sptr<SceneSession>::MakeSptr(sessionInfo, nullptr);
    window->hostSession_ = session;
    session->GetSessionProperty()->SetWindowLimits(windowLimits);
    const float ratio = 1.2;
    ASSERT_EQ(WMError::WM_OK, window->SetAspectRatio(ratio));
    ASSERT_EQ(ratio, session->GetAspectRatio());
}

/**
 * @tc.name: SetAspectRatio03
 * @tc.desc: SetAspectRatio
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, SetAspectRatio03, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetAspectRatio03");
    sptr<WindowSceneSessionImpl> windowSceneSessionImpl = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    windowSceneSessionImpl->hostSession_ = session;
    auto ret = windowSceneSessionImpl->SetAspectRatio(MathHelper::INF);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, ret);
    windowSceneSessionImpl->property_->SetPersistentId(1);
    ret = windowSceneSessionImpl->SetAspectRatio(MathHelper::INF);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_PARAM, ret);
    ret = windowSceneSessionImpl->SetAspectRatio(MathHelper::NAG_INF);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_PARAM, ret);
    ret = windowSceneSessionImpl->SetAspectRatio(std::sqrt(-1.0));
    EXPECT_EQ(WMError::WM_ERROR_INVALID_PARAM, ret);
    ret = windowSceneSessionImpl->SetAspectRatio(0.0f);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_PARAM, ret);
    ret = windowSceneSessionImpl->SetAspectRatio(1.0f);
    EXPECT_EQ(WMError::WM_OK, ret);
}

/**
 * @tc.name: SetAspectRatio04
 * @tc.desc: SetAspectRatio
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, SetAspectRatio04, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetAspectRatio04");
    sptr<WindowSceneSessionImpl> windowSceneSessionImpl = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    auto property = windowSceneSessionImpl->GetProperty();
    property->SetPersistentId(123);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    ASSERT_NE(nullptr, session);
    windowSceneSessionImpl->hostSession_ = session;

    //case 1: is compatibility mode => WM_OK
    sptr<CompatibleModeProperty> compatibleModeProperty = sptr<CompatibleModeProperty>::MakeSptr();
    compatibleModeProperty->SetIsAdaptToProportionalScale(true);
    property->SetCompatibleModeProperty(compatibleModeProperty);
    const float ratio = 1.5f;
    auto ret = windowSceneSessionImpl->SetAspectRatio(ratio);
    EXPECT_EQ(ret, WMError::WM_OK);
}

/**
 * @tc.name: ResetAspectRatioTest
 * @tc.desc: Verify ResetAspectRatio behavior in different scenarios.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, ResetAspectRatioTest, TestSize.Level1)
{
    auto option = sptr<WindowOption>::MakeSptr();
    auto window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetAspectRatio(1.5f);
    SessionInfo sessionInfo;
    auto mockHostSession = sptr<SessionMocker>::MakeSptr(sessionInfo);

    // Case 1: hostSession_ is nullptr
    {
        window->hostSession_ = nullptr;
        auto ret = window->ResetAspectRatio();
        EXPECT_EQ(WMError::WM_ERROR_NULLPTR, ret);
        EXPECT_FLOAT_EQ(1.5f, window->property_->GetAspectRatio());
    }

    // Case 2: hostSession_->SetAspectRatio fails
    {
        EXPECT_CALL(*mockHostSession, SetAspectRatio(_))
            .Times(1).WillOnce(Return(WSError::WS_ERROR_IPC_FAILED));
        window->hostSession_ = mockHostSession;
        auto ret = window->ResetAspectRatio();
        EXPECT_EQ(WMError::WM_ERROR_INVALID_OPERATION, ret);
        EXPECT_FLOAT_EQ(1.5f, window->property_->GetAspectRatio());
    }

    // Case 3: hostSession_->SetAspectRatio succeeds
    {
        EXPECT_CALL(*mockHostSession, SetAspectRatio(_))
            .Times(1).WillOnce(Return(WSError::WS_OK));
        auto ret = window->ResetAspectRatio();
        EXPECT_EQ(WMError::WM_OK, ret);
        EXPECT_FLOAT_EQ(0.0f, window->property_->GetAspectRatio());
    }
}

/**
 * @tc.name: SetWindowLimits01
 * @tc.desc: SetWindowLimits
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, SetWindowLimits01, TestSize.Level0)
{
    sptr<WindowSceneSessionImpl> window = CreateUniqueDensityTestWindow("SetWindowLimits01");

    // The work-area min-limit capping (WindowLimitsThreshold) is a process-level static that can
    // leak enabled from other tests; disable it and mock the display so limits are not capped.
    const auto originalConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    DisableWorkAreaCapping();
    auto displayMocker = SetUpWorkAreaDisplayMock();

    WindowLimits windowLimits = { 2000, 2000, 2000, 2000, 0.0f, 0.0f };
    EXPECT_EQ(WMError::WM_OK, window->SetWindowLimits(windowLimits, false));
    WindowLimits windowSizeLimits = window->property_->GetWindowLimits();
    EXPECT_EQ(windowSizeLimits.maxWidth_, 2000);
    EXPECT_EQ(windowSizeLimits.maxHeight_, 2000);
    EXPECT_EQ(windowSizeLimits.minWidth_, 2000);
    EXPECT_EQ(windowSizeLimits.minHeight_, 2000);

    windowLimits = { 2000, 2000, 100, 100, 0.0f, 0.0f };
    EXPECT_EQ(WMError::WM_OK, window->SetWindowLimits(windowLimits, false));
    windowSizeLimits = window->property_->GetWindowLimits();
    EXPECT_EQ(windowSizeLimits.maxWidth_, 2000);
    EXPECT_EQ(windowSizeLimits.maxHeight_, 2000);
    EXPECT_NE(windowSizeLimits.minWidth_, 100);
    EXPECT_NE(windowSizeLimits.minHeight_, 100);

    windowLimits = { 10000, 10000, 30, 30, 0.0f, 0.0f };
    EXPECT_EQ(WMError::WM_OK, window->SetWindowLimits(windowLimits, false));
    windowSizeLimits = window->property_->GetWindowLimits();
    EXPECT_NE(windowSizeLimits.maxWidth_, 10000);
    EXPECT_NE(windowSizeLimits.maxHeight_, 10000);
    EXPECT_NE(windowSizeLimits.minWidth_, 30);
    EXPECT_NE(windowSizeLimits.minHeight_, 30);

    WindowLimitsThreshold::SaveLimitsThresholdConfig(originalConfig);
}

/**
 * @tc.name: SetWindowLimits06
 * @tc.desc: SetWindowLimits
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, SetWindowLimits06, TestSize.Level0)
{
    sptr<WindowSceneSessionImpl> window = CreateUniqueDensityTestWindow("SetWindowLimits06");

    // The work-area min-limit capping (WindowLimitsThreshold) is a process-level static that can
    // leak enabled from other tests; disable it and mock the display so limits are not capped.
    const auto originalConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    DisableWorkAreaCapping();
    auto displayMocker = SetUpWorkAreaDisplayMock();

    WindowLimits windowLimits = { 2000, 2000, 2000, 2000, 0.0f, 0.0f };
    EXPECT_EQ(WMError::WM_OK, window->SetWindowLimits(windowLimits, true));
    WindowLimits windowSizeLimits = window->property_->GetWindowLimits();
    EXPECT_EQ(windowSizeLimits.maxWidth_, 2000);
    EXPECT_EQ(windowSizeLimits.maxHeight_, 2000);
    EXPECT_EQ(windowSizeLimits.minWidth_, 2000);
    EXPECT_EQ(windowSizeLimits.minHeight_, 2000);

    windowLimits = { 2000, 2000, 100, 100, 0.0f, 0.0f };
    EXPECT_EQ(WMError::WM_OK, window->SetWindowLimits(windowLimits, true));
    windowSizeLimits = window->property_->GetWindowLimits();
    EXPECT_EQ(windowSizeLimits.maxWidth_, 2000);
    EXPECT_EQ(windowSizeLimits.maxHeight_, 2000);
    EXPECT_NE(windowSizeLimits.minWidth_, 100);
    EXPECT_NE(windowSizeLimits.minHeight_, 100);

    windowLimits = { 2000, 2000, 100, 100, 0.0f, 0.0f };
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    EXPECT_EQ(WMError::WM_OK, window->SetWindowLimits(windowLimits, true));
    windowSizeLimits = window->property_->GetWindowLimits();
    EXPECT_EQ(windowSizeLimits.maxWidth_, 2000);
    EXPECT_EQ(windowSizeLimits.maxHeight_, 2000);
    EXPECT_EQ(windowSizeLimits.minWidth_, 100);
    EXPECT_EQ(windowSizeLimits.minHeight_, 100);

    windowLimits = { 10000, 10000, 30, 30, 0.0f, 0.0f };
    EXPECT_EQ(WMError::WM_OK, window->SetWindowLimits(windowLimits, true));
    windowSizeLimits = window->property_->GetWindowLimits();
    EXPECT_NE(windowSizeLimits.maxWidth_, 10000);
    EXPECT_NE(windowSizeLimits.maxHeight_, 10000);
    EXPECT_NE(windowSizeLimits.minWidth_, 30);
    EXPECT_NE(windowSizeLimits.minHeight_, 30);

    WindowLimitsThreshold::SaveLimitsThresholdConfig(originalConfig);
}

/**
 * @tc.name: SetWindowLimits02
 * @tc.desc: SetWindowLimits
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, SetWindowLimits02, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetWindowLimits02");
    sptr<WindowSceneSessionImpl> windowSceneSessionImpl = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    WindowLimits windowLimits = { 1000, 1000, 1000, 1000, 0.0f, 0.0f };

    windowSceneSessionImpl->property_->SetWindowType(WindowType::APP_SUB_WINDOW_END);
    auto ret = windowSceneSessionImpl->SetWindowLimits(windowLimits, false);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, ret);
    ret = windowSceneSessionImpl->SetWindowLimits(windowLimits, true);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, ret);
}

/**
 * @tc.name: SetWindowLimits03
 * @tc.desc: SetWindowLimits
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, SetWindowLimits03, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetWindowLimits03");
    sptr<WindowSceneSessionImpl> windowSceneSessionImpl = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    WindowLimits windowLimits = { 1000, 1000, 1000, 1000, 0.0f, 0.0f };
    windowSceneSessionImpl->property_->SetPersistentId(1);
    windowSceneSessionImpl->property_->SetDisplayId(0);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    windowSceneSessionImpl->hostSession_ = session;
    windowSceneSessionImpl->state_ = WindowState::STATE_CREATED;
    windowSceneSessionImpl->property_->SetWindowType(WindowType::WINDOW_TYPE_DIALOG);
    auto ret = windowSceneSessionImpl->SetWindowLimits(windowLimits, false);
    EXPECT_EQ(WMError::WM_OK, ret);
    ret = windowSceneSessionImpl->SetWindowLimits(windowLimits, true);
    EXPECT_EQ(WMError::WM_OK, ret);
}

/**
 * @tc.name: SetWindowLimits04
 * @tc.desc: SetWindowLimits
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, SetWindowLimits04, TestSize.Level1)
{
    sptr<WindowOption> subWindow = sptr<WindowOption>::MakeSptr();
    subWindow->SetWindowName("SetWindowLimits04");
    sptr<WindowSceneSessionImpl> windowSceneSessionImpl = sptr<WindowSceneSessionImpl>::MakeSptr(subWindow);
    WindowLimits windowLimits = { 1000, 1000, 1000, 1000, 0.0f, 0.0f };
    windowSceneSessionImpl->SetWindowLimits(windowLimits, false);
    windowSceneSessionImpl->property_->SetPersistentId(1004);
    windowSceneSessionImpl->property_->SetDisplayId(0);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    windowSceneSessionImpl->hostSession_ = session;
    windowSceneSessionImpl->state_ = WindowState::STATE_CREATED;
    windowSceneSessionImpl->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_LAUNCHING);
    auto ret = windowSceneSessionImpl->SetWindowLimits(windowLimits, false);
    EXPECT_EQ(WMError::WM_OK, ret);
    ret = windowSceneSessionImpl->SetWindowLimits(windowLimits, true);
    EXPECT_EQ(WMError::WM_OK, ret);
}

/**
 * @tc.name: SetWindowLimits05
 * @tc.desc: SetWindowLimits
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, SetWindowLimits05, TestSize.Level1)
{
    sptr<WindowOption> subWindow = sptr<WindowOption>::MakeSptr();
    subWindow->SetWindowName("SetWindowLimits05");
    sptr<WindowSceneSessionImpl> windowSceneSessionImpl = sptr<WindowSceneSessionImpl>::MakeSptr(subWindow);
    WindowLimits windowLimits = { 1000, 1000, 1000, 1000, 0.0f, 0.0f };
    windowSceneSessionImpl->property_->SetPersistentId(1005);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> subSession = sptr<SessionMocker>::MakeSptr(sessionInfo);
    windowSceneSessionImpl->hostSession_ = subSession;
    windowSceneSessionImpl->property_->SetWindowType(WindowType::APP_SUB_WINDOW_END);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_CALLING, windowSceneSessionImpl->SetWindowLimits(windowLimits, false));
    EXPECT_EQ(WMError::WM_ERROR_INVALID_CALLING, windowSceneSessionImpl->SetWindowLimits(windowLimits, true));

    windowSceneSessionImpl->property_->SetWindowType(WindowType::BELOW_APP_SYSTEM_WINDOW_BASE);
    EXPECT_EQ(WMError::WM_OK, windowSceneSessionImpl->SetWindowLimits(windowLimits, false));
    EXPECT_EQ(WMError::WM_OK, windowSceneSessionImpl->SetWindowLimits(windowLimits, true));

    windowSceneSessionImpl->property_->SetDragEnabled(false);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_CALLING, windowSceneSessionImpl->SetWindowLimits(windowLimits, false));
    EXPECT_EQ(WMError::WM_ERROR_INVALID_CALLING, windowSceneSessionImpl->SetWindowLimits(windowLimits, true));
}

/**
 * @tc.name: SetWindowLimits_Test_Diff_Unit
 * @tc.desc: SetWindowLimits
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, SetWindowLimits_Test_Diff_Unit, TestSize.Level1)
{
    sptr<WindowOption> windowOption = sptr<WindowOption>::MakeSptr();
    windowOption->SetWindowName("SetWindowLimits_Test_Diff_Unit");
    sptr<WindowSceneSessionImpl> windowSceneSessionImpl = sptr<WindowSceneSessionImpl>::MakeSptr(windowOption);
    windowSceneSessionImpl->GetProperty()->SetPersistentId(1005);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> sessionMocker = sptr<SessionMocker>::MakeSptr(sessionInfo);
    windowSceneSessionImpl->hostSession_ = sessionMocker;
    windowSceneSessionImpl->GetProperty()->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    // Case1: set window limits measured in px
    windowSceneSessionImpl->forceLimits_ = false;
    windowSceneSessionImpl->userLimitsSet_ = false;
    WindowLimits windowLimitsPx = { 2000, 2000, 2000, 2000, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits limitsPxCopy = windowLimitsPx;
    EXPECT_EQ(WMError::WM_OK, windowSceneSessionImpl->SetWindowLimits(limitsPxCopy, true));
    EXPECT_EQ(windowSceneSessionImpl->forceLimits_, true);
    EXPECT_EQ(windowSceneSessionImpl->userLimitsSet_, true);
    WindowLimits userWindowLimits = windowSceneSessionImpl->GetProperty()->GetUserWindowLimits();
    EXPECT_EQ(userWindowLimits.maxWidth_, windowLimitsPx.maxWidth_);
    EXPECT_EQ(userWindowLimits.maxHeight_, windowLimitsPx.maxHeight_);
    EXPECT_EQ(userWindowLimits.minWidth_, windowLimitsPx.minWidth_);
    EXPECT_EQ(userWindowLimits.minHeight_, windowLimitsPx.minHeight_);
    EXPECT_EQ(userWindowLimits.pixelUnit_, windowLimitsPx.pixelUnit_);

    // Case1: set window limits measured in vp
    windowSceneSessionImpl->forceLimits_ = true;
    windowSceneSessionImpl->userLimitsSet_ = false;
    WindowLimits windowLimitsVp = { 1000, 1000, 1000, 1000, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    WindowLimits limitsVpCopy = windowLimitsVp;
    EXPECT_EQ(WMError::WM_OK, windowSceneSessionImpl->SetWindowLimits(limitsVpCopy, true));
    EXPECT_EQ(windowSceneSessionImpl->forceLimits_, false);
    EXPECT_EQ(windowSceneSessionImpl->userLimitsSet_, true);
    userWindowLimits = windowSceneSessionImpl->GetProperty()->GetUserWindowLimits();
    EXPECT_EQ(userWindowLimits.maxWidth_, windowLimitsVp.maxWidth_);
    EXPECT_EQ(userWindowLimits.maxHeight_, windowLimitsVp.maxHeight_);
    EXPECT_EQ(userWindowLimits.minWidth_, windowLimitsVp.minWidth_);
    EXPECT_EQ(userWindowLimits.minHeight_, windowLimitsVp.minHeight_);
    EXPECT_EQ(userWindowLimits.pixelUnit_, windowLimitsVp.pixelUnit_);
}

/**
 * @tc.name: SetMinimumDimensions_Test_Other_Window_Type
 * @tc.desc: SetMinimumDimensions test other window types besides the main window, sub window,
 *           dialog window and system window
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, SetMinimumDimensions_Test_Other_Window_Type, TestSize.Level1)
{
    sptr<WindowOption> windowOption = sptr<WindowOption>::MakeSptr();
    windowOption->SetWindowName("SetMinimumDimensions_Test_Other_Window_Type");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(windowOption);
    window->GetProperty()->SetPersistentId(1005);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> sessionMocker = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = sessionMocker;
    window->GetProperty()->SetWindowType(WindowType::WINDOW_TYPE_UI_EXTENSION);

    WindowLimits systemLimits;
    WindowLimits systemLimitsVP = WindowLimits::DEFAULT_VP_LIMITS();
    const uint32_t displayWidth = 3120;
    const uint32_t displayHeight = 2080;
    const float virtualPixelRatio = 1.9f;
    window->SetMinimumDimensions(systemLimits, systemLimitsVP, displayWidth, displayHeight, virtualPixelRatio);
    EXPECT_EQ(systemLimits.minWidth_, static_cast<uint32_t>(MIN_FLOATING_WIDTH * virtualPixelRatio));
    EXPECT_EQ(systemLimits.minHeight_, static_cast<uint32_t>(MIN_FLOATING_HEIGHT * virtualPixelRatio));
    EXPECT_EQ(systemLimitsVP.minWidth_, MIN_FLOATING_WIDTH);
    EXPECT_EQ(systemLimitsVP.minHeight_, MIN_FLOATING_HEIGHT);
}

/**
 * @tc.name: UpdateWindowSizeLimits_Test_By_WinType
 * @tc.desc: UpdateWindowSizeLimits test result by window types
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateWindowSizeLimits_Test_By_WinType, TestSize.Level1)
{
    sptr<WindowOption> windowOption = sptr<WindowOption>::MakeSptr();
    windowOption->SetWindowName("UpdateWindowSizeLimits_Test_By_WinType");
    sptr<MockWindowSceneSessionImpl> window = sptr<MockWindowSceneSessionImpl>::MakeSptr(windowOption);
    window->GetProperty()->SetPersistentId(1005);
    window->GetProperty()->SetDisplayId(0);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> sessionMocker = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = sessionMocker;
    EXPECT_CALL(*window, GetVirtualPixelRatio(::testing::An<const sptr<DisplayInfo>&>()))
        .Times(3)
        .WillRepeatedly(Return(3.25f));

    // Case1: Not system window
    window->GetProperty()->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->UpdateWindowSizeLimits();
    EXPECT_NE(window->GetProperty()->GetWindowLimits().minWidth_, 1);
    EXPECT_NE(window->GetProperty()->GetWindowLimits().minHeight_, 1);

    // Case2: System window and user limits has been set
    window->GetProperty()->SetWindowType(WindowType::WINDOW_TYPE_FLOAT);
    window->userLimitsSet_ = true;
    window->UpdateWindowSizeLimits();
    EXPECT_NE(window->GetProperty()->GetWindowLimits().minWidth_, 1);
    EXPECT_NE(window->GetProperty()->GetWindowLimits().minHeight_, 1);

    // Case3: System window and user limits has not been set
    window->userLimitsSet_ = false;
    window->UpdateWindowSizeLimits();
    EXPECT_EQ(window->GetProperty()->GetWindowLimits().minWidth_, 1);
    EXPECT_EQ(window->GetProperty()->GetWindowLimits().minHeight_, 1);
}

/**
 * @tc.name: CalculateNewLimitsByRatio01
 * @tc.desc: CalculateNewLimitsByRatio
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalculateNewLimitsByRatio01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalculateNewLimitsByRatio01");
    sptr<WindowSceneSessionImpl> windowSceneSessionImpl = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    WindowLimits newLimits = { 0, 0, 0, 0, 0.0, 0.0 };
    WindowLimits newLimitsVP = WindowLimits::DEFAULT_VP_LIMITS();
    WindowLimits customizedLimits = { 3, 3, 3, 3, 0.0, 0.0 };
    windowSceneSessionImpl->CalculateNewLimitsByRatio(newLimits, newLimitsVP, customizedLimits);
    newLimits = { 500, 500, 500, 500, 0.0, 0.0 };
    customizedLimits = { 3, 3, 3, 3, 2.0, 2.0 };
    windowSceneSessionImpl->CalculateNewLimitsByRatio(newLimits, newLimitsVP, customizedLimits);
    customizedLimits = { 3, 3, 3, 3, 1.0, 1.0 };
    windowSceneSessionImpl->CalculateNewLimitsByRatio(newLimits, newLimitsVP, customizedLimits);
    windowSceneSessionImpl->property_->SetWindowType(WindowType::BELOW_APP_SYSTEM_WINDOW_END);
    auto ret = windowSceneSessionImpl->UpdateAnimationFlagProperty(true);
    EXPECT_EQ(WMError::WM_OK, ret);
}

/**
 * @tc.name: CalculateNewLimitsByRatio02
 * @tc.desc: CalculateNewLimitsByRatio
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalculateNewLimitsByRatio02, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalculateNewLimitsByRatio02");
    sptr<WindowSceneSessionImpl> windowSceneSessionImpl = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    WindowLimits newLimits = { 0, 0, 0, 0, 0.0, 0.0 };
    WindowLimits newLimitsVP = WindowLimits::DEFAULT_VP_LIMITS();
    WindowLimits customizedLimits = { 3, 3, 3, 3, 0.0, 0.0 };
    windowSceneSessionImpl->CalculateNewLimitsByRatio(newLimits, newLimitsVP, customizedLimits);
    newLimits = { 500, 500, 500, 500, 0.0, 0.0 };
    customizedLimits = { 3, 3, 3, 3, 2.0, 2.0 };
    windowSceneSessionImpl->CalculateNewLimitsByRatio(newLimits, newLimitsVP, customizedLimits);
    customizedLimits = { 3, 3, 3, 3, 1.0, 1.0 };
    windowSceneSessionImpl->CalculateNewLimitsByRatio(newLimits, newLimitsVP, customizedLimits);
    windowSceneSessionImpl->property_->SetWindowType(WindowType::BELOW_APP_SYSTEM_WINDOW_BASE);
    auto ret = windowSceneSessionImpl->UpdateAnimationFlagProperty(true);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, ret);
}

/**
 * @tc.name: MoveToAsync01
 * @tc.desc: MoveToAsync
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, MoveToAsync01, TestSize.Level0)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("MoveToAsync01");
    option->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    option->SetWindowType(WindowType::WINDOW_TYPE_PIP);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    ASSERT_EQ(WMError::WM_ERROR_INVALID_WINDOW, window->MoveToAsync(10, 10));

    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->property_->SetPersistentId(1);
    ASSERT_EQ(WMError::WM_ERROR_INVALID_OP_IN_CUR_STATUS, window->MoveToAsync(10, 10));
}

/**
 * @tc.name: MoveToAsync02
 * @tc.desc: MoveToAsync
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, MoveToAsync02, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("MoveToAsync02");
    option->SetWindowType(WindowType::WINDOW_TYPE_TOAST);
    option->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(10001);
    Rect rect;
    WMError ret;
    ret = window->Create(abilityContext_, nullptr);
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_EQ(WMError::WM_OK, ret);
        ret = window->Show();
        EXPECT_EQ(WMError::WM_OK, ret);
        window->state_ = WindowState::STATE_SHOWN;
        ret = window->MoveToAsync(500, 500);
        EXPECT_EQ(WMError::WM_OK, ret);
        rect = window->property_->GetWindowRect();
        EXPECT_EQ(500, rect.posX_);
        EXPECT_EQ(500, rect.posY_);
        window->state_ = WindowState::STATE_HIDDEN;
        ret = window->MoveToAsync(20000, 20000);
        usleep(10 * WAIT_SERVERAL_FRAMES);
        EXPECT_EQ(WMError::WM_OK, ret);
        rect = window->property_->GetWindowRect();
        EXPECT_EQ(20000, rect.posX_);
        EXPECT_EQ(20000, rect.posY_);
        ASSERT_EQ(WMError::WM_OK, window->Destroy(true));
    } else {
        EXPECT_EQ(WMError::WM_ERROR_NULLPTR, ret);
    }
}

/**
 * @tc.name: ResizeAsync01
 * @tc.desc: ResizeAsync
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, ResizeAsync01, TestSize.Level0)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("ResizeAsync01");
    option->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    option->SetWindowType(WindowType::WINDOW_TYPE_PIP);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->property_->SetPersistentId(1);
    ASSERT_EQ(WMError::WM_ERROR_INVALID_OP_IN_CUR_STATUS, window->ResizeAsync(500, 500));
}

/**
 * @tc.name: ResizeAsync02
 * @tc.desc: ResizeAsync
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, ResizeAsync02, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("ResizeAsync02");
    option->SetWindowType(WindowType::WINDOW_TYPE_TOAST);
    option->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(10012);
    Rect rect;
    WMError ret;
    ret = window->Create(abilityContext_, nullptr);
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_EQ(WMError::WM_OK, ret);
        ret = window->Show();
        EXPECT_EQ(WMError::WM_OK, ret);
        WindowLimits windowLimits;
        ret = window->GetWindowLimits(windowLimits);
        EXPECT_EQ(WMError::WM_OK, ret);
        window->state_ = WindowState::STATE_SHOWN;
        ret = window->ResizeAsync(windowLimits.maxWidth_ - 100, windowLimits.maxHeight_ - 100);
        EXPECT_EQ(WMError::WM_OK, ret);
        rect = window->property_->GetWindowRect();
        EXPECT_EQ(windowLimits.maxWidth_ - 100, rect.width_);
        EXPECT_EQ(windowLimits.maxHeight_ - 100, rect.height_);
        window->state_ = WindowState::STATE_HIDDEN;
        ret = window->ResizeAsync(windowLimits.maxWidth_ + 100, windowLimits.maxHeight_ + 100);
        EXPECT_EQ(WMError::WM_OK, ret);
        usleep(WAIT_SERVERAL_FRAMES);
        rect = window->property_->GetWindowRect();
        EXPECT_EQ(windowLimits.maxWidth_, rect.width_);
        EXPECT_EQ(windowLimits.maxHeight_, rect.height_);
        ASSERT_EQ(WMError::WM_OK, window->Destroy(true));
    } else {
        EXPECT_EQ(WMError::WM_ERROR_NULLPTR, ret);
    }
}

/**
 * @tc.name: MoveTo01
 * @tc.desc: MoveTo
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, MoveTo01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("MoveTo01");
    sptr<WindowSceneSessionImpl> windowSceneSession = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    windowSceneSession->property_->SetPersistentId(1);
    windowSceneSession->state_ = WindowState::STATE_HIDDEN;
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    windowSceneSession->hostSession_ = session;
    ASSERT_EQ(WMError::WM_OK, windowSceneSession->MoveTo(2, 2));
}

/**
 * @tc.name: MoveTo02
 * @tc.desc: MoveTo
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, MoveTo02, TestSize.Level1)
{
    sptr<WindowOption> subOption = sptr<WindowOption>::MakeSptr();
    subOption->SetWindowName("MoveTo02SubWindow");
    subOption->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sptr<WindowSceneSessionImpl> subWindow = sptr<WindowSceneSessionImpl>::MakeSptr(subOption);
    subWindow->property_->SetPersistentId(1001);
    SessionInfo subSessionInfo = { "CreateSubTestBundle", "CreateSubTestModule", "CreateSubTestAbility" };
    sptr<SessionMocker> subSession = sptr<SessionMocker>::MakeSptr(subSessionInfo);
    subWindow->hostSession_ = subSession;
    ASSERT_EQ(WMError::WM_OK, subWindow->MoveTo(2, 2));

    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("MoveTo02");
    option->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle2", "CreateTestModule2", "CreateTestAbility2" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->state_ = WindowState::STATE_SHOWN;
    ASSERT_EQ(WMError::WM_OK, window->Create(abilityContext_, session));
    ASSERT_EQ(WMError::WM_OK, subWindow->MoveTo(3, 3));
    window->property_->SetWindowMode(WindowMode::WINDOW_MODE_SPLIT_SECONDARY);
    ASSERT_EQ(WMError::WM_OK, subWindow->MoveTo(3, 3));
    ASSERT_EQ(WMError::WM_OK, subWindow->MoveTo(3, 4));
    ASSERT_EQ(WMError::WM_OK, subWindow->MoveTo(4, 4));
    window->property_->SetWindowMode(WindowMode::WINDOW_MODE_SPLIT_PRIMARY);
    ASSERT_EQ(WMError::WM_OK, subWindow->MoveTo(4, 4));
    ASSERT_EQ(WMError::WM_OK, subWindow->MoveTo(4, 5));
    ASSERT_EQ(WMError::WM_OK, subWindow->MoveTo(5, 5));
    ASSERT_EQ(WMError::WM_OK, window->Destroy(true));
}

/**
 * @tc.name: MoveTo03
 * @tc.desc: MoveTo
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, MoveTo03, TestSize.Level1)
{
    sptr<WindowOption> subOption = sptr<WindowOption>::MakeSptr();
    subOption->SetWindowName("MoveTo01SubWindow");
    subOption->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    sptr<WindowSceneSessionImpl> subWindow = sptr<WindowSceneSessionImpl>::MakeSptr(subOption);
    subWindow->property_->SetPersistentId(1001);
    SessionInfo subSessionInfo = { "CreateSubTestBundle", "CreateSubTestModule", "CreateSubTestAbility" };
    sptr<SessionMocker> subSession = sptr<SessionMocker>::MakeSptr(subSessionInfo);
    subWindow->hostSession_ = subSession;
    ASSERT_EQ(WMError::WM_OK, subWindow->MoveTo(2, 2));

    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("MoveTo02");
    option->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    WindowSceneSessionImpl::windowSessionMap_.insert(std::make_pair(
        window->GetWindowName(), std::pair<uint64_t, sptr<WindowSessionImpl>>(window->GetWindowId(), window)));
    ASSERT_EQ(WMError::WM_OK, subWindow->MoveTo(3, 3));
    window->property_->SetWindowMode(WindowMode::WINDOW_MODE_SPLIT_SECONDARY);
    ASSERT_EQ(WMError::WM_OK, subWindow->MoveTo(4, 3));
    ASSERT_EQ(WMError::WM_OK, subWindow->MoveTo(4, 4));
    window->property_->SetWindowMode(WindowMode::WINDOW_MODE_SPLIT_PRIMARY);
    ASSERT_EQ(WMError::WM_OK, subWindow->MoveTo(5, 4));
    ASSERT_EQ(WMError::WM_OK, subWindow->MoveTo(5, 4));
    WindowSceneSessionImpl::windowSessionMap_.erase(window->GetWindowName());
}

/**
 * @tc.name: UpdateWindowModeForUITest01
 * @tc.desc: UpdateWindowModeForUITest
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateWindowModeForUITest01, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateWindowModeForUITest01");
    option->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    const int32_t windowId = 1;
    window->property_->SetPersistentId(windowId);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    WMError res = window->UpdateWindowModeForUITest(static_cast<int32_t>(WindowMode::WINDOW_MODE_UNDEFINED));
    EXPECT_EQ(WMError::WM_DO_NOTHING, res);
    res = window->UpdateWindowModeForUITest(static_cast<int32_t>(WindowMode::WINDOW_MODE_FULLSCREEN));
    EXPECT_EQ(WMError::WM_OK, res);
    res = window->UpdateWindowModeForUITest(static_cast<int32_t>(WindowMode::WINDOW_MODE_SPLIT_PRIMARY));
    EXPECT_EQ(WMError::WM_OK, res);
    res = window->UpdateWindowModeForUITest(static_cast<int32_t>(WindowMode::WINDOW_MODE_SPLIT_SECONDARY));
    EXPECT_EQ(WMError::WM_OK, res);
    res = window->UpdateWindowModeForUITest(static_cast<int32_t>(WindowMode::WINDOW_MODE_FLOATING));
    EXPECT_EQ(WMError::WM_OK, res);
}

/**
 * @tc.name: GetWindowLimits_Test_Unit
 * @tc.desc: Test the return value of getWindowLimits under different unit input parameters.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, GetWindowLimits_Test_Unit, TestSize.Level0)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetWindowLimits_Test_Unit");
    option->SetDisplayId(0);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    window->GetProperty()->SetPersistentId(2025);
    window->GetProperty()->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->state_ = WindowState::STATE_SHOWN;
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    WindowLimits windowLimitsPx = { 2000, 2000, 2000, 2000, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits windowLimitsVp = { 1000, 1000, 1000, 1000, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    window->GetProperty()->SetWindowLimits(windowLimitsPx);
    window->GetProperty()->SetWindowLimitsVP(windowLimitsVp);

    // Case1: getWindowLimits measured in px
    WindowLimits windowSizeLimitsPx;
    EXPECT_EQ(window->GetWindowLimits(windowSizeLimitsPx, false), WMError::WM_OK);
    EXPECT_EQ(windowSizeLimitsPx.maxWidth_, windowLimitsPx.maxWidth_);
    EXPECT_EQ(windowSizeLimitsPx.maxHeight_, windowLimitsPx.maxHeight_);
    EXPECT_EQ(windowSizeLimitsPx.minWidth_, windowLimitsPx.minWidth_);
    EXPECT_EQ(windowSizeLimitsPx.minHeight_, windowLimitsPx.minHeight_);
    EXPECT_EQ(windowSizeLimitsPx.pixelUnit_, windowLimitsPx.pixelUnit_);

    // Case2: getWindowLimits measured in vp
    WindowLimits windowSizeLimitsVp;
    EXPECT_EQ(window->GetWindowLimits(windowSizeLimitsVp, true), WMError::WM_OK);
    EXPECT_EQ(windowSizeLimitsVp.maxWidth_, windowLimitsVp.maxWidth_);
    EXPECT_EQ(windowSizeLimitsVp.maxHeight_, windowLimitsVp.maxHeight_);
    EXPECT_EQ(windowSizeLimitsVp.minWidth_, windowLimitsVp.minWidth_);
    EXPECT_EQ(windowSizeLimitsVp.minHeight_, windowLimitsVp.minHeight_);
    EXPECT_EQ(windowSizeLimitsVp.pixelUnit_, windowLimitsVp.pixelUnit_);
}

/**
 * @tc.name: FillWindowLimits_By_PixelUnit
 * @tc.desc: Test the return value of FillWindowLimits under different unit input parameters.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, FillWindowLimits_By_PixelUnit, TestSize.Level0)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("FillWindowLimits_By_PixelUnit");
    option->SetDisplayId(0);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);

    window->GetProperty()->SetPersistentId(2025);
    window->GetProperty()->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    WindowLimits windowLimitsPx = { 2000, 2000, 2000, 2000, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits windowLimitsVp = { 1000, 1000, 1000, 1000, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    window->GetProperty()->SetWindowLimits(windowLimitsPx);
    window->GetProperty()->SetWindowLimitsVP(windowLimitsVp);

    // Case1: px
    WindowLimits windowSizeLimitsPx;
    window->FillWindowLimits(windowSizeLimitsPx, PixelUnit::PX);
    EXPECT_EQ(windowSizeLimitsPx.maxWidth_, windowLimitsPx.maxWidth_);
    EXPECT_EQ(windowSizeLimitsPx.maxHeight_, windowLimitsPx.maxHeight_);
    EXPECT_EQ(windowSizeLimitsPx.minWidth_, windowLimitsPx.minWidth_);
    EXPECT_EQ(windowSizeLimitsPx.minHeight_, windowLimitsPx.minHeight_);
    EXPECT_EQ(windowSizeLimitsPx.pixelUnit_, windowLimitsPx.pixelUnit_);

    // Case2: vp
    WindowLimits windowSizeLimitsVp;
    window->FillWindowLimits(windowSizeLimitsVp, PixelUnit::VP);
    EXPECT_EQ(windowSizeLimitsVp.maxWidth_, windowLimitsVp.maxWidth_);
    EXPECT_EQ(windowSizeLimitsVp.maxHeight_, windowLimitsVp.maxHeight_);
    EXPECT_EQ(windowSizeLimitsVp.minWidth_, windowLimitsVp.minWidth_);
    EXPECT_EQ(windowSizeLimitsVp.minHeight_, windowLimitsVp.minHeight_);
    EXPECT_EQ(windowSizeLimitsVp.pixelUnit_, windowLimitsVp.pixelUnit_);
}

/**
 * @tc.name: UpdateAttachedWindowLimits01
 * @tc.desc: Test UpdateAttachedWindowLimits with null sessionStage
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateAttachedWindowLimits01, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateAttachedWindowLimits01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ASSERT_NE(window, nullptr);

    WindowLimits limits = { 2000, 2000, 100, 1000, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WSError res = window->UpdateAttachedWindowLimits(999, limits, false, false);
    EXPECT_EQ(res, WSError::WS_OK);
}

/**
 * @tc.name: UpdateAttachedWindowLimits02
 * @tc.desc: Test UpdateAttachedWindowLimits with valid sessionStage
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateAttachedWindowLimits02, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateAttachedWindowLimits02");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ASSERT_NE(window, nullptr);

    // Create and attach sessionStage mock
    SessionInfo sessionInfo = { "UpdateAttachedWindowLimits02", "Module", "Ability" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    WindowLimits limits = { 1800, 1200, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WSError res = window->UpdateAttachedWindowLimits(888, limits, true, true);
    EXPECT_EQ(res, WSError::WS_OK);
}

/**
 * @tc.name: RemoveAttachedWindowLimits01
 * @tc.desc: Test RemoveAttachedWindowLimits functionality
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, RemoveAttachedWindowLimits01, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("RemoveAttachedWindowLimits01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ASSERT_NE(window, nullptr);

    SessionInfo sessionInfo = { "RemoveAttachedWindowLimits01", "Module", "Ability" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    // First add limits
    WindowLimits limits = { 2000, 1000, 150, 250, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->UpdateAttachedWindowLimits(777, limits, true, true);

    // Then remove
    WSError res = window->RemoveAttachedWindowLimits(777);
    EXPECT_EQ(res, WSError::WS_OK);
}

/**
 * @tc.name: UpdateSubWindowDragEnabled01
 * @tc.desc: Sub-window with decor enabled should be draggable in free multi-window mode
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateSubWindowDragEnabled01,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateSubWindowDragEnabled01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    window->property_->SetDecorEnable(true);
    window->property_->SetPersistentId(1);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    window->hostSession_ = sptr<SessionMocker>::MakeSptr(sessionInfo);

    window->property_->SetDragEnabled(false);
    window->UpdateSubWindowDragEnabled(true);
    EXPECT_TRUE(window->property_->GetDragEnabled());
}

/**
 * @tc.name: UpdateSubWindowDragEnabled02
 * @tc.desc: Sub-window with decor disabled should not be draggable in free multi-window mode
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateSubWindowDragEnabled02,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateSubWindowDragEnabled02");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    window->property_->SetDecorEnable(false);
    window->property_->SetPersistentId(1);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    window->hostSession_ = sptr<SessionMocker>::MakeSptr(sessionInfo);

    window->property_->SetDragEnabled(true);
    window->UpdateSubWindowDragEnabled(true);
    EXPECT_FALSE(window->property_->GetDragEnabled());
}

/**
 * @tc.name: UpdateSubWindowDragEnabled03
 * @tc.desc: Main window should skip update
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateSubWindowDragEnabled03,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateSubWindowDragEnabled03");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->property_->SetPersistentId(1);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PC_WINDOW;
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    window->hostSession_ = sptr<SessionMocker>::MakeSptr(sessionInfo);

    window->property_->SetDragEnabled(true);
    window->UpdateSubWindowDragEnabled(false);
    // Main window should not be affected, drag remains true
    EXPECT_TRUE(window->property_->GetDragEnabled());
}

/**
 * @tc.name: UpdateSubWindowDragEnabled04
 * @tc.desc: Respect explicit drag settings and compatibility restrictions
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateSubWindowDragEnabled04,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateSubWindowDragEnabled04");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    window->property_->SetDecorEnable(true);
    window->property_->SetDragEnabled(false);

    window->hasSetEnableDrag_.store(true);
    window->UpdateSubWindowDragEnabled(true);
    EXPECT_FALSE(window->property_->GetDragEnabled());

    window->hasSetEnableDrag_.store(false);
    auto compatibleMode = sptr<CompatibleModeProperty>::MakeSptr();
    compatibleMode->SetDisableDragResize(true);
    window->property_->SetCompatibleModeProperty(compatibleMode);
    window->UpdateSubWindowDragEnabled(true);
    EXPECT_FALSE(window->property_->GetDragEnabled());
}

/**
 * @tc.name: UpdateSubWindowDragEnabled05
 * @tc.desc: Hidden decor should not disable dragging when the sub-window property enables decor
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateSubWindowDragEnabled05,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateSubWindowDragEnabled05");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    window->property_->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    window->property_->SetIsLayoutFullScreen(true);
    window->property_->SetDecorEnable(true);
    window->property_->SetIsShowDecorInFreeMultiWindow(true);
    window->property_->SetDragEnabled(false);
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.isSystemDecorEnable_ = true;
    auto uiContent = std::make_unique<Ace::UIContentMocker>();
    EXPECT_CALL(*uiContent, GetContainerModalTitleVisible(_)).Times(0);
    window->uiContent_ = std::move(uiContent);

    EXPECT_FALSE(window->UpdateDecorEnable(true));
    window->UpdateSubWindowDragEnabled(true);

    EXPECT_TRUE(window->property_->GetDragEnabled());
}

/**
 * @tc.name: UpdateSubWindowDragEnabled06
 * @tc.desc: Only decorated PC app sub-windows on Pad remain draggable after exiting free multi-window mode
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateSubWindowDragEnabled06,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateSubWindowDragEnabled06");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    window->windowSystemConfig_.windowUIType_ = WindowUIType::PAD_WINDOW;
    window->property_->SetDecorEnable(true);
    window->property_->SetDragEnabled(true);

    window->UpdateSubWindowDragEnabled(false);
    EXPECT_FALSE(window->property_->GetDragEnabled());

    window->property_->SetIsPcAppInPad(true);
    window->UpdateSubWindowDragEnabled(false);
    EXPECT_TRUE(window->property_->GetDragEnabled());

    window->property_->SetDecorEnable(false);
    window->UpdateSubWindowDragEnabled(false);
    EXPECT_FALSE(window->property_->GetDragEnabled());
}

/**
 * @tc.name: SupportedWindowModesSwitchFreeMultiWindow01
 * @tc.desc: Switch out: user vector in property preserved, type reset to metadata
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, SupportedWindowModesSwitchFreeMultiWindow01,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SupportedWindowModesSwitchFreeMultiWindow01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    window->hostSession_ = sptr<SessionMocker>::MakeSptr(sessionInfo);

    // Simulate: user called SetSupportedWindowModes — vector stored in property
    std::vector<AppExecFwk::SupportWindowMode> userModes = { AppExecFwk::SupportWindowMode::FLOATING };
    window->property_->SetSupportedWindowModes(userModes);
    uint32_t userType = WindowModeSupport::WINDOW_MODE_SUPPORT_FLOATING;
    window->property_->SetWindowModeSupportType(userType);

    // Switch out of free multi window mode
    window->windowSystemConfig_.freeMultiWindowEnable_ = false;
    window->UpdateSupportWindowModesWhenSwitchFreeMultiWindow();

    // Falls through to metadata recalc (returns from null abilityContext)
    // User vector in property should be preserved
    std::vector<AppExecFwk::SupportWindowMode> storedModes;
    window->property_->GetSupportedWindowModes(storedModes);
    ASSERT_EQ(storedModes.size(), 1u);
    EXPECT_EQ(storedModes[0], AppExecFwk::SupportWindowMode::FLOATING);
}

/**
 * @tc.name: SupportedWindowModesSwitchFreeMultiWindow02
 * @tc.desc: Switch back to free multi window, property vector should restore type
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, SupportedWindowModesSwitchFreeMultiWindow02,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SupportedWindowModesSwitchFreeMultiWindow02");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    window->hostSession_ = sptr<SessionMocker>::MakeSptr(sessionInfo);

    // Simulate: user set modes — vector stored in property, type was reset during switch out
    std::vector<AppExecFwk::SupportWindowMode> userModes = { AppExecFwk::SupportWindowMode::FLOATING };
    window->property_->SetSupportedWindowModes(userModes);

    // Switch back to free multi window — metadata recalc reads vector from property
    window->context_ = abilityContext_;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->UpdateSupportWindowModesWhenSwitchFreeMultiWindow();

    // Type should be restored from property's supportedWindowModes vector
    EXPECT_EQ(window->property_->GetWindowModeSupportType(), WindowModeSupport::WINDOW_MODE_SUPPORT_ALL);
}

/**
 * @tc.name: SupportedWindowModesSwitchFreeMultiWindow03
 * @tc.desc: Without user-set vector, switch out should go through metadata path
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, SupportedWindowModesSwitchFreeMultiWindow03,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SupportedWindowModesSwitchFreeMultiWindow03");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->property_->SetPersistentId(1);
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    window->hostSession_ = sptr<SessionMocker>::MakeSptr(sessionInfo);

    // No user-set vector (default state)
    window->windowSystemConfig_.freeMultiWindowEnable_ = false;

    window->UpdateSupportWindowModesWhenSwitchFreeMultiWindow();

    // Falls through to metadata recalc (returns from null abilityContext), no crash
    std::vector<AppExecFwk::SupportWindowMode> storedModes;
    window->property_->GetSupportedWindowModes(storedModes);
    EXPECT_TRUE(storedModes.empty());
}

/**
 * @tc.name: CalcSingleWinIntersect01
 * @tc.desc: Test PX limits intersection calculation
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalcSingleWinIntersect01,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalcSingleWinIntersect01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    WindowLimits currentLimits = { 2000, 2000, 100, 1000, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits currentLimitsVP = { 1000, 500, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    WindowLimits attachedLimits = { 800, 1500, 150, 250, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    AttachLimitOptions limitOptions{ true, true }; // Enable both height and width limits intersection
    float virtualPixelRatio = 2.0f;

    auto result = window->CalcSingleWinIntersect(
        currentLimits, currentLimitsVP, attachedLimits, limitOptions, { virtualPixelRatio, virtualPixelRatio });

    EXPECT_TRUE(result.pxValid);
    EXPECT_TRUE(result.vpValid);
    EXPECT_EQ(result.pxLimits.minWidth_, 150); // max(100, 150)
    EXPECT_EQ(result.pxLimits.maxWidth_, 800);  // min(2000, 800)
    EXPECT_EQ(result.pxLimits.minHeight_, 1000); // max(1000, 250)
    EXPECT_EQ(result.pxLimits.maxHeight_, 1500); // min(2000, 1500)
}

/**
 * @tc.name: CalcSingleWinIntersect02
 * @tc.desc: Test VP limits intersection calculation
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalcSingleWinIntersect02,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalcSingleWinIntersect02");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    WindowLimits currentLimits = { 2000, 2000, 100, 1000, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits currentLimitsVP = { 1000, 500, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    WindowLimits attachedLimits = { 1200, 600, 80, 120, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    AttachLimitOptions limitOptions{ true, true }; // Enable both height and width limits intersection
    float virtualPixelRatio = 2.0f;

    auto result = window->CalcSingleWinIntersect(
        currentLimits, currentLimitsVP, attachedLimits, limitOptions, { virtualPixelRatio, virtualPixelRatio });

    EXPECT_TRUE(result.pxValid);
    EXPECT_TRUE(result.vpValid);
    EXPECT_EQ(result.vpLimits.minWidth_, 80);   // max(50, 80)
    EXPECT_EQ(result.vpLimits.maxWidth_, 1000);  // min(1000, 1200)
}

/**
 * @tc.name: CalcSingleWinIntersect03
 * @tc.desc: Test invalid intersection (min > max)
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalcSingleWinIntersect03,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalcSingleWinIntersect03");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    WindowLimits currentLimits = { 2000, 2000, 100, 1000, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits currentLimitsVP = { 1000, 500, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    // Attached limits have minWidth > current maxWidth (no intersection)
    WindowLimits attachedLimits = { 2200, 3000, 2500, 500, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    AttachLimitOptions limitOptions{ true, true }; // Enable both height and width limits intersection
    float virtualPixelRatio = 2.0f;

    auto result = window->CalcSingleWinIntersect(
        currentLimits, currentLimitsVP, attachedLimits, limitOptions, { virtualPixelRatio, virtualPixelRatio });

    EXPECT_FALSE(result.pxValid);
}

/**
 * @tc.name: CalculateAttachedWindowLimitsIntersection01
 * @tc.desc: Test multiple attached windows with priority order
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalculateAttachedWindowLimitsIntersection01,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalculateAttachedWindowLimitsIntersection01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;

    // Simulate attached windows list
    WindowLimits limits1 = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits limits2 = { 2200, 1200, 150, 250, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetAttachedWindowLimits(1, limits1);
    window->property_->SetAttachedWindowLimits(2, limits2);

    // Set limit options for each window
    AttachLimitOptions limitOptions{ true, true };
    window->property_->SetAttachedLimitOptions(1, limitOptions);
    window->property_->SetAttachedLimitOptions(2, limitOptions);

    WindowLimits newLimits = { 2500, 1500, 100, 200, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits newLimitsVP = { 1250, 750, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    float vpr = 2.0f;

    window->CalculateAttachedWindowLimitsIntersection(newLimits, newLimitsVP, { vpr, vpr });

    // First attached window: minWidth=max(100,200)=200, maxWidth=min(2500,2000)=2000
    // Second window applied: minWidth=max(200,150)=200, maxWidth=min(2000,2200)=2000
    EXPECT_EQ(newLimits.minWidth_, 200);
    EXPECT_EQ(newLimits.maxWidth_, 2000);
}

/**
 * @tc.name: CalculateAttachedWindowLimitsIntersection02
 * @tc.desc: Test with empty attached limits list
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalculateAttachedWindowLimitsIntersection02,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalculateAttachedWindowLimitsIntersection02");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;

    WindowLimits newLimits = { 2500, 1500, 100, 200, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits newLimitsVP = { 1250, 750, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    float vpr = 2.0f;

    window->CalculateAttachedWindowLimitsIntersection(newLimits, newLimitsVP, { vpr, vpr });

    // Limits should remain unchanged
    EXPECT_EQ(newLimits.minWidth_, 100);
    EXPECT_EQ(newLimits.maxWidth_, 2500);
}

/**
 * @tc.name: UpdateAttachedWindowLimits03
 * @tc.desc: Test UpdateAttachedWindowLimits updates existing sourceId
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateAttachedWindowLimits03, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateAttachedWindowLimits03");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    SessionInfo sessionInfo = { "UpdateAttachedWindowLimits03", "Module", "Ability" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    // Add limits first time
    WindowLimits limits1 = { 1000, 800, 100, 200, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->UpdateAttachedWindowLimits(111, limits1, true, false);

    // Update with new limits for same sourceId
    WindowLimits limits2 = { 1200, 900, 150, 250, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->UpdateAttachedWindowLimits(111, limits2, true, true);

    // Verify the limits were updated, not duplicated
    auto attachedList = window->property_->GetAttachedWindowLimitsList();
    bool found = false;
    for (const auto& [id, limits] : attachedList) {
        if (id == 111) {
            EXPECT_EQ(limits.minWidth_, 150);
            EXPECT_EQ(limits.maxWidth_, 1200);
            found = true;
            break;
        }
    }
    EXPECT_TRUE(found);
}

/**
 * @tc.name: UpdateAttachedWindowLimits04
 * @tc.desc: Test UpdateAttachedWindowLimits with VP unit limits
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateAttachedWindowLimits04, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateAttachedWindowLimits04");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    SessionInfo sessionInfo = { "UpdateAttachedWindowLimits04", "Module", "Ability" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    WindowLimits limits = { 800, 500, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    WSError res = window->UpdateAttachedWindowLimits(222, limits, false, true);
    EXPECT_EQ(res, WSError::WS_OK);
}

/**
 * @tc.name: RemoveAttachedWindowLimits02
 * @tc.desc: Test RemoveAttachedWindowLimits with non-existent sourceId
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, RemoveAttachedWindowLimits02, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("RemoveAttachedWindowLimits02");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    SessionInfo sessionInfo = { "RemoveAttachedWindowLimits02", "Module", "Ability" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    // Try to remove non-existent sourceId
    WSError res = window->RemoveAttachedWindowLimits(99999);
    EXPECT_EQ(res, WSError::WS_OK);
}

/**
 * @tc.name: RemoveAttachedWindowLimits03
 * @tc.desc: Test RemoveAttachedWindowLimits with multiple sources
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, RemoveAttachedWindowLimits03, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("RemoveAttachedWindowLimits03");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    SessionInfo sessionInfo = { "RemoveAttachedWindowLimits03", "Module", "Ability" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    // Add multiple limits
    WindowLimits limits1 = { 1000, 800, 100, 200, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits limits2 = { 1200, 900, 150, 250, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits limits3 = { 1500, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->UpdateAttachedWindowLimits(1, limits1, true, true);
    window->UpdateAttachedWindowLimits(2, limits2, true, true);
    window->UpdateAttachedWindowLimits(3, limits3, true, true);

    // Remove middle one
    window->RemoveAttachedWindowLimits(2);

    // Verify only 2 remain and sourceId 2 is removed
    auto attachedList = window->property_->GetAttachedWindowLimitsList();
    EXPECT_EQ(attachedList.size(), 2u);
    for (const auto& [id, limits] : attachedList) {
        EXPECT_NE(id, 2);
    }
}

/**
 * @tc.name: RemoveAttachedWindowLimits04
 * @tc.desc: Test RemoveAttachedWindowLimits when sourceId matches current window (detaching)
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, RemoveAttachedWindowLimits04, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("RemoveAttachedWindowLimits04");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    SessionInfo sessionInfo = { "RemoveAttachedWindowLimits04", "Module", "Ability" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    // Add multiple limits
    WindowLimits limits1 = { 1000, 800, 100, 200, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits limits2 = { 1200, 900, 150, 250, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits limits3 = { 1500, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->UpdateAttachedWindowLimits(1, limits1, true, true);
    window->UpdateAttachedWindowLimits(2, limits2, true, true);
    window->UpdateAttachedWindowLimits(3, limits3, true, true);

    // Verify limits are added
    auto attachedList = window->property_->GetAttachedWindowLimitsList();
    EXPECT_EQ(attachedList.size(), 3u);

    // Call RemoveAttachedWindowLimits with current window's persistentId
    // This simulates the window detaching from all attached windows
    int32_t currentPersistentId = window->GetPersistentId();
    window->RemoveAttachedWindowLimits(currentPersistentId);

    // Verify all limits are cleared
    attachedList = window->property_->GetAttachedWindowLimitsList();
    EXPECT_EQ(attachedList.size(), 0u);

    // Verify limit options are also cleared
    auto limitOptionsList = window->property_->GetAttachedLimitOptionsList();
    EXPECT_EQ(limitOptionsList.size(), 0u);
}

/**
 * @tc.name: CalcSingleWinIntersect04
 * @tc.desc: Test intersection with height only
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalcSingleWinIntersect04,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalcSingleWinIntersect04");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    WindowLimits currentLimits = { 2000, 2000, 100, 1000, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits currentLimitsVP = { 1000, 500, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    WindowLimits attachedLimits = { 1100, 1500, 80, 250, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    // Only intersect height
    AttachLimitOptions limitOptions{ true, false }; // height=true, width=false
    float virtualPixelRatio = 2.0f;

    auto result = window->CalcSingleWinIntersect(
        currentLimits, currentLimitsVP, attachedLimits, limitOptions, { virtualPixelRatio, virtualPixelRatio });

    EXPECT_TRUE(result.pxValid);
    EXPECT_TRUE(result.vpValid);
    // Width should remain unchanged
    EXPECT_EQ(result.pxLimits.minWidth_, 100);
    EXPECT_EQ(result.pxLimits.maxWidth_, 2000);
    // Height should be intersected
    EXPECT_EQ(result.pxLimits.minHeight_, 1000);  // max(1000, 250)
    EXPECT_EQ(result.pxLimits.maxHeight_, 1500);   // min(2000, 1500)
}

/**
 * @tc.name: CalcSingleWinIntersect05
 * @tc.desc: Test intersection with width only
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalcSingleWinIntersect05,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalcSingleWinIntersect05");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    WindowLimits currentLimits = { 2000, 2000, 100, 1000, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits currentLimitsVP = { 1000, 500, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    WindowLimits attachedLimits = { 800, 2200, 150, 200, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    // Only intersect width
    AttachLimitOptions limitOptions{ false, true }; // height=false, width=true
    float virtualPixelRatio = 2.0f;

    auto result = window->CalcSingleWinIntersect(
        currentLimits, currentLimitsVP, attachedLimits, limitOptions, { virtualPixelRatio, virtualPixelRatio });

    EXPECT_TRUE(result.pxValid);
    EXPECT_TRUE(result.vpValid);
    // Width should be intersected
    EXPECT_EQ(result.pxLimits.minWidth_, 150);  // max(100, 150)
    EXPECT_EQ(result.pxLimits.maxWidth_, 800);   // min(2000, 800)
    // Height should remain unchanged
    EXPECT_EQ(result.pxLimits.minHeight_, 1000);
    EXPECT_EQ(result.pxLimits.maxHeight_, 2000);
}

/**
 * @tc.name: CalcSingleWinIntersect06
 * @tc.desc: Test intersection with both PX and VP invalid
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalcSingleWinIntersect06,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalcSingleWinIntersect06");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    WindowLimits currentLimits = { 1000, 500, 100, 200, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits currentLimitsVP = { 500, 250, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    // Attached limits have no intersection with current
    WindowLimits attachedLimits = { 1500, 1500, 150, 800, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    AttachLimitOptions limitOptions{ true, true }; // Enable both height and width limits intersection
    float virtualPixelRatio = 2.0f;

    auto result = window->CalcSingleWinIntersect(
        currentLimits, currentLimitsVP, attachedLimits, limitOptions, { virtualPixelRatio, virtualPixelRatio });

    EXPECT_FALSE(result.pxValid);
    EXPECT_FALSE(result.vpValid);
}

/**
 * @tc.name: CalcSingleWinIntersect07
 * @tc.desc: Test VP to PX conversion in intersection
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalcSingleWinIntersect07,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalcSingleWinIntersect07");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    WindowLimits currentLimits = { 2000, 2000, 100, 1000, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits currentLimitsVP = { 1000, 500, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    // Attached limits in VP, should be converted to PX
    WindowLimits attachedLimits = { 900, 600, 60, 110, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    AttachLimitOptions limitOptions{ true, true }; // Enable both height and width limits intersection
    float virtualPixelRatio = 2.0f;

    auto result = window->CalcSingleWinIntersect(
        currentLimits, currentLimitsVP, attachedLimits, limitOptions, { virtualPixelRatio, virtualPixelRatio });

    EXPECT_TRUE(result.pxValid);
    EXPECT_TRUE(result.vpValid);
    // VP->PX conversion: {maxWidth=1800, maxHeight=1200, minWidth=120, minHeight=220}
    // Intersection PX: max(100,120)=120, min(2000,1800)=1800, max(1000,220)=1000, min(2000,1200)=1200
    EXPECT_EQ(result.pxLimits.minWidth_, 120);
    EXPECT_EQ(result.pxLimits.maxWidth_, 1800);
    EXPECT_EQ(result.pxLimits.minHeight_, 1000);
    EXPECT_EQ(result.pxLimits.maxHeight_, 1200);
}

/**
 * @tc.name: CalcSingleWinIntersect08
 * @tc.desc: Test PX to VP conversion in intersection
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalcSingleWinIntersect08,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalcSingleWinIntersect08");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    WindowLimits currentLimits = { 2000, 2000, 100, 1000, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits currentLimitsVP = { 1000, 500, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    // Attached limits in PX, should be converted to VP
    // maxHeight_=1200 so PX intersection is valid: min(2000,1200)=1200 >= max(1000,220)=1000
    WindowLimits attachedLimits = { 1800, 1200, 120, 220, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    AttachLimitOptions limitOptions{ true, true }; // Enable both height and width limits intersection
    float virtualPixelRatio = 2.0f;

    auto result = window->CalcSingleWinIntersect(
        currentLimits, currentLimitsVP, attachedLimits, limitOptions, { virtualPixelRatio, virtualPixelRatio });

    EXPECT_TRUE(result.pxValid);
    EXPECT_TRUE(result.vpValid);
    // PX intersection: maxWidth_=min(2000,1800)=1800, maxHeight_=min(2000,1200)=1200
    //                 minWidth_=max(100,120)=120, minHeight_=max(1000,220)=1000
    // VP->PX conversion of attached: {900, 600, 60, 110}
    // VP intersection: maxWidth_=min(1000,900)=900, minWidth_=max(50,60)=60
    EXPECT_EQ(result.vpLimits.minWidth_, 60);
    EXPECT_EQ(result.vpLimits.maxWidth_, 900);
}

/**
 * @tc.name: CalcSingleWinIntersect09
 * @tc.desc: Test intersection with zero virtual pixel ratio
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalcSingleWinIntersect09,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalcSingleWinIntersect09");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    WindowLimits currentLimits = { 2000, 2000, 100, 200, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits currentLimitsVP = { 1000, 500, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    WindowLimits attachedLimits = { 1500, 800, 150, 250, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    AttachLimitOptions limitOptions{ true, true }; // Enable both height and width limits intersection
    float virtualPixelRatio = 0.0f; // Invalid ratio

    auto result = window->CalcSingleWinIntersect(
        currentLimits, currentLimitsVP, attachedLimits, limitOptions, { virtualPixelRatio, virtualPixelRatio });

    // With zero ratio, conversion fails but direct PX intersection should still work
    EXPECT_TRUE(result.pxValid);
}

/**
 * @tc.name: CalcSingleWinIntersect10
 * @tc.desc: Attached VP limits carry an independent density snapshot (vpRatio_=3.0) different from
 *           the local vpr (2.0): PX conversion uses the snapshot, VP view derived with local vpr.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalcSingleWinIntersect10,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalcSingleWinIntersect10");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    WindowLimits currentLimits = { 2000, 2000, 100, 1000, 0.0f, 0.0f, 2.0f, PixelUnit::PX };
    WindowLimits currentLimitsVP = { 1000, 500, 50, 100, 0.0f, 0.0f, 2.0f, PixelUnit::VP };
    // Attached limits in VP computed by a provider with independent density 3.0
    WindowLimits attachedLimits = { 900, 600, 60, 110, 0.0f, 0.0f, 3.0f, PixelUnit::VP };
    AttachLimitOptions limitOptions{ true, true };
    float virtualPixelRatio = 2.0f;

    auto result = window->CalcSingleWinIntersect(
        currentLimits, currentLimitsVP, attachedLimits, limitOptions, { virtualPixelRatio, virtualPixelRatio });

    EXPECT_TRUE(result.pxValid);
    EXPECT_TRUE(result.vpValid);
    // VP->PX conversion uses the snapshot 3.0 (NOT local 2.0): {2700, 1800, 180, 330}
    EXPECT_EQ(result.pxLimits.minWidth_, 180);   // max(100, 180)
    EXPECT_EQ(result.pxLimits.maxWidth_, 2000);  // min(2000, 2700)
    EXPECT_EQ(result.pxLimits.minHeight_, 1000); // max(1000, 330)
    EXPECT_EQ(result.pxLimits.maxHeight_, 1800); // min(2000, 1800)
    // VP view derived from the PX result with the local vpr 2.0
    EXPECT_EQ(result.vpLimits.minWidth_, 90);    // round(180 / 2)
    EXPECT_EQ(result.vpLimits.maxHeight_, 900);  // round(1800 / 2)
}

/**
 * @tc.name: CalcSingleWinIntersect11
 * @tc.desc: Attached VP limits without a density snapshot (vpRatio_=0): conversion falls back to
 *           the raw display density, preserving the behaviour for non-independent providers.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalcSingleWinIntersect11,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalcSingleWinIntersect11");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    WindowLimits currentLimits = { 2000, 2000, 100, 1000, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits currentLimitsVP = { 1000, 500, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    WindowLimits attachedLimits = { 900, 600, 60, 110, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    AttachLimitOptions limitOptions{ true, true };
    float virtualPixelRatio = 2.0f;
    float displayVpr = 2.0f;

    auto result = window->CalcSingleWinIntersect(
        currentLimits, currentLimitsVP, attachedLimits, limitOptions, { virtualPixelRatio, displayVpr });

    EXPECT_TRUE(result.pxValid);
    EXPECT_TRUE(result.vpValid);
    // Snapshot invalid -> fallback display density 2.0: VP->PX = {1800, 1200, 120, 220}
    EXPECT_EQ(result.pxLimits.minWidth_, 120);  // max(100, 120)
    EXPECT_EQ(result.pxLimits.maxWidth_, 1800); // min(2000, 1800)
    EXPECT_EQ(result.vpLimits.minWidth_, 60);   // round(120 / 2)
}

/**
 * @tc.name: CalcSingleWinIntersect12
 * @tc.desc: Receiver with an independent (custom) density 3.0 converts a snapshot-invalid (0) VP
 *           source with the raw display density 2.0 (NOT its own effective 3.0), while the VP view
 *           is derived with the effective density 3.0.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalcSingleWinIntersect12,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalcSingleWinIntersect12");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    WindowLimits currentLimits = { 2000, 2000, 100, 1000, 0.0f, 0.0f, 3.0f, PixelUnit::PX };
    WindowLimits currentLimitsVP = { 666, 666, 33, 333, 0.0f, 0.0f, 3.0f, PixelUnit::VP };
    // Attached limits in VP shared by a provider without independent density (snapshot 0)
    WindowLimits attachedLimits = { 900, 600, 60, 110, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    AttachLimitOptions limitOptions{ true, true };
    float virtualPixelRatio = 3.0f; // receiver's independent density
    float displayVpr = 2.0f;        // raw display density

    auto result = window->CalcSingleWinIntersect(
        currentLimits, currentLimitsVP, attachedLimits, limitOptions, { virtualPixelRatio, displayVpr });

    EXPECT_TRUE(result.pxValid);
    EXPECT_TRUE(result.vpValid);
    // Snapshot invalid -> fallback display density 2.0 (NOT effective 3.0):
    // VP->PX = {1800, 1200, 120, 220}
    EXPECT_EQ(result.pxLimits.minWidth_, 120);   // max(100, 120)
    EXPECT_EQ(result.pxLimits.maxWidth_, 1800);  // min(2000, 1800)
    EXPECT_EQ(result.pxLimits.minHeight_, 1000); // max(1000, 220)
    EXPECT_EQ(result.pxLimits.maxHeight_, 1200); // min(2000, 1200)
    // VP view derived from the PX result with the effective density 3.0
    EXPECT_EQ(result.vpLimits.minWidth_, 40);  // round(120 / 3)
    EXPECT_EQ(result.vpLimits.maxWidth_, 600); // round(1800 / 3)
}

/**
 * @tc.name: CalculateAttachedWindowLimitsIntersection03
 * @tc.desc: Test with three attached windows (priority order)
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalculateAttachedWindowLimitsIntersection03,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalculateAttachedWindowLimitsIntersection03");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;

    // Simulate three attached windows with different limits
    WindowLimits limits1 = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits limits2 = { 2200, 1200, 250, 350, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits limits3 = { 1800, 900, 150, 250, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetAttachedWindowLimits(1, limits1);
    window->property_->SetAttachedWindowLimits(2, limits2);
    window->property_->SetAttachedWindowLimits(3, limits3);

    // Set limit options for each window
    AttachLimitOptions limitOptions{ true, true };
    window->property_->SetAttachedLimitOptions(1, limitOptions);
    window->property_->SetAttachedLimitOptions(2, limitOptions);
    window->property_->SetAttachedLimitOptions(3, limitOptions);

    WindowLimits newLimits = { 2500, 1500, 100, 200, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits newLimitsVP = { 1250, 750, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    float vpr = 2.0f;

    window->CalculateAttachedWindowLimitsIntersection(newLimits, newLimitsVP, { vpr, vpr });

    // First window: minWidth=max(100,200)=200, maxWidth=min(2500,2000)=2000
    // Second window: minWidth=max(200,250)=250, maxWidth=min(2000,2200)=2000
    // Third window: minWidth=max(250,150)=250, maxWidth=min(2000,1800)=1800
    EXPECT_EQ(newLimits.minWidth_, 250);
    EXPECT_EQ(newLimits.maxWidth_, 1800);
}

/**
 * @tc.name: CalculateAttachedWindowLimitsIntersection04
 * @tc.desc: Test with no intersect flags set
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalculateAttachedWindowLimitsIntersection04,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalculateAttachedWindowLimitsIntersection04");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;

    WindowLimits limits1 = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetAttachedWindowLimits(1, limits1);

    // No intersect flags set
    AttachLimitOptions limitOptions{ false, false };
    window->property_->SetAttachedLimitOptions(1, limitOptions);

    WindowLimits newLimits = { 2500, 1500, 100, 200, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits newLimitsVP = { 1250, 750, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    float vpr = 2.0f;

    window->CalculateAttachedWindowLimitsIntersection(newLimits, newLimitsVP, { vpr, vpr });

    // Limits should remain unchanged since no intersect flags
    EXPECT_EQ(newLimits.minWidth_, 100);
    EXPECT_EQ(newLimits.maxWidth_, 2500); // maxWidth_ unchanged, was maxHeight_ value 1500
}

/**
 * @tc.name: CalculateAttachedWindowLimitsIntersection05
 * @tc.desc: Test with window that has no intersection (skipped)
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalculateAttachedWindowLimitsIntersection05,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalculateAttachedWindowLimitsIntersection05");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;

    // First window has valid intersection
    WindowLimits limits1 = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    // Second window has no intersection
    WindowLimits limits2 = { 4000, 3000, 2000, 3000, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetAttachedWindowLimits(1, limits1);
    window->property_->SetAttachedWindowLimits(2, limits2);

    // Set limit options for both windows
    AttachLimitOptions limitOptions{ true, true };
    window->property_->SetAttachedLimitOptions(1, limitOptions);
    window->property_->SetAttachedLimitOptions(2, limitOptions);

    WindowLimits newLimits = { 2500, 1500, 100, 200, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits newLimitsVP = { 1250, 750, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    float vpr = 2.0f;

    window->CalculateAttachedWindowLimitsIntersection(newLimits, newLimitsVP, { vpr, vpr });

    // Should only apply first window's limits (second skipped due to invalid intersection)
    EXPECT_EQ(newLimits.minWidth_, 200);
    EXPECT_EQ(newLimits.maxWidth_, 2000);
}

/**
 * @tc.name: CalculateAttachedWindowLimitsIntersection06
 * @tc.desc: Test with mixed PX and VP attached limits
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalculateAttachedWindowLimitsIntersection06,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalculateAttachedWindowLimitsIntersection06");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;

    // First window in PX
    WindowLimits limits1 = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    // Second window in VP
    WindowLimits limits2 = { 800, 400, 80, 120, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    window->property_->SetAttachedWindowLimits(1, limits1);
    window->property_->SetAttachedWindowLimits(2, limits2);

    // Set limit options for both windows
    AttachLimitOptions limitOptions{ true, true };
    window->property_->SetAttachedLimitOptions(1, limitOptions);
    window->property_->SetAttachedLimitOptions(2, limitOptions);

    WindowLimits newLimits = { 2500, 1500, 100, 200, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits newLimitsVP = { 1250, 750, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    float vpr = 2.5f;

    window->CalculateAttachedWindowLimitsIntersection(newLimits, newLimitsVP, { vpr, vpr });

    // First window PX: minWidth=max(100,200)=200, maxWidth=min(2500,2000)=2000
    // Second window VP->PX: {maxWidth=2000,maxHeight=1000,minWidth=200,minHeight=300}
    // PX: minWidth=max(200,200)=200, maxWidth=min(2000,2000)=2000
    EXPECT_EQ(newLimits.minWidth_, 200);
    EXPECT_EQ(newLimits.maxWidth_, 2000);
}

/**
 * @tc.name: CalculateAttachedWindowLimitsIntersection07
 * @tc.desc: Test with zero virtualPixelRatio
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalculateAttachedWindowLimitsIntersection07,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalculateAttachedWindowLimitsIntersection07");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;

    // Add attached limits
    WindowLimits limits1 = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetAttachedWindowLimits(1, limits1);

    WindowLimits newLimits = { 2500, 1500, 100, 200, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits newLimitsVP = { 1250, 750, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    float vpr = 0.0f;  // Zero ratio - function should return early

    window->CalculateAttachedWindowLimitsIntersection(newLimits, newLimitsVP, { vpr, vpr });

    // Limits should remain unchanged due to zero ratio
    EXPECT_EQ(newLimits.minWidth_, 100);
    EXPECT_EQ(newLimits.maxWidth_, 2500); // maxWidth_ unchanged, was maxHeight_ value 1500
    EXPECT_EQ(newLimitsVP.minWidth_, 50);
    EXPECT_EQ(newLimitsVP.maxWidth_, 1250); // maxWidthVP_ unchanged, was maxHeightVP_ value 750
}

/**
 * @tc.name: CalculateAttachedWindowLimitsIntersection08
 * @tc.desc: Test when not in PC or pad free multi-window mode
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalculateAttachedWindowLimitsIntersection08,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalculateAttachedWindowLimitsIntersection08");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    // Set freeMultiWindowEnable to false - not in free multi-window mode
    window->windowSystemConfig_.freeMultiWindowEnable_ = false;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;

    // Add attached limits
    WindowLimits limits1 = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetAttachedWindowLimits(1, limits1);

    WindowLimits newLimits = { 2500, 1500, 100, 200, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits newLimitsVP = { 1250, 750, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    float vpr = 2.0f;

    window->CalculateAttachedWindowLimitsIntersection(newLimits, newLimitsVP, { vpr, vpr });

    // Limits should remain unchanged since not in free multi-window mode
    EXPECT_EQ(newLimits.minWidth_, 100);
    EXPECT_EQ(newLimits.maxWidth_, 2500); // maxWidth_ unchanged, was maxHeight_ value 1500
    EXPECT_EQ(newLimitsVP.minWidth_, 50);
    EXPECT_EQ(newLimitsVP.maxWidth_, 1250); // maxWidthVP_ unchanged, was maxHeightVP_ value 750
}

/**
 * @tc.name: CalculateAttachedWindowLimitsIntersection09
 * @tc.desc: Test with sub window (uses windowAnchorInfo instead of property limitOptions)
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalculateAttachedWindowLimitsIntersection09,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("CalculateAttachedWindowLimitsIntersection09");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    // Sub window type
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;

    // Set up windowAnchorInfo for sub window
    WindowAnchorInfo anchorInfo;
    anchorInfo.isAnchoredByAttach_ = true;
    anchorInfo.isFromAttachOrDetach_ = true;
    anchorInfo.attachOptions.isIntersectedHeightLimit = true;
    anchorInfo.attachOptions.isIntersectedWidthLimit = false;  // Only limit height
    window->property_->SetWindowAnchorInfo(anchorInfo);

    // Add attached limits (sub window doesn't use per-source limitOptions)
    WindowLimits limits1 = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetAttachedWindowLimits(1, limits1);

    WindowLimits newLimits = { 2500, 1500, 100, 200, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits newLimitsVP = { 1250, 750, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    float vpr = 2.0f;

    window->CalculateAttachedWindowLimitsIntersection(newLimits, newLimitsVP, { vpr, vpr });

    // Height should be intersected, width should remain unchanged
    EXPECT_EQ(newLimits.minWidth_, 100);   // Width not intersected
    EXPECT_EQ(newLimits.maxWidth_, 2500);  // Width not intersected
    EXPECT_EQ(newLimits.minHeight_, 300);  // Height intersected: max(200, 300)
    EXPECT_EQ(newLimits.maxHeight_, 1000); // Height intersected: min(1500, 1000)
}

/**
 * @tc.name: CalculateAttachedWindowLimitsIntersection10
 * @tc.desc: Two collaborating windows with different densities (B: VP-user with independent
 *           density 3.0, A: PX-user with local density 2.0) each compute the intersection with
 *           the other's shared limits; both must derive identical PX results.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalculateAttachedWindowLimitsIntersection10,
    Function | SmallTest | Level2)
{
    // Window A: PX-user, local vpr 2.0
    sptr<WindowOption> optionA = sptr<WindowOption>::MakeSptr();
    optionA->SetWindowName("CalculateAttachedWindowLimitsIntersection10A");
    sptr<WindowSceneSessionImpl> windowA = sptr<WindowSceneSessionImpl>::MakeSptr(optionA);
    windowA->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    windowA->windowSystemConfig_.freeMultiWindowEnable_ = true;
    windowA->windowSystemConfig_.freeMultiWindowSupport_ = true;
    // A's own base limits
    WindowLimits limitsA = { 1000, 800, 400, 200, 0.0f, 0.0f, 2.0f, PixelUnit::PX };
    WindowLimits limitsVPA = { 500, 400, 200, 100, 0.0f, 0.0f, 2.0f, PixelUnit::VP };
    // B's shared limits: VP unit, computed at its independent density 3.0 (snapshot 3.0)
    WindowLimits sharedByB = { 300, 250, 200, 100, 0.0f, 0.0f, 3.0f, PixelUnit::VP };
    windowA->property_->SetAttachedWindowLimits(2, sharedByB);
    windowA->property_->SetAttachedLimitOptions(2, AttachLimitOptions{ true, true });

    windowA->CalculateAttachedWindowLimitsIntersection(limitsA, limitsVPA, { 2.0f, 2.0f });
    // B's shared VP converted with snapshot 3.0 -> PX [900, 750, 600, 300];
    // intersect with A's base [1000, 800, 400, 200] -> [600, 900, 300, 750]
    EXPECT_EQ(limitsA.minWidth_, 600);
    EXPECT_EQ(limitsA.maxWidth_, 900);
    EXPECT_EQ(limitsA.minHeight_, 300);
    EXPECT_EQ(limitsA.maxHeight_, 750);

    // Window B: VP-user with independent density 3.0
    sptr<WindowOption> optionB = sptr<WindowOption>::MakeSptr();
    optionB->SetWindowName("CalculateAttachedWindowLimitsIntersection10B");
    sptr<WindowSceneSessionImpl> windowB = sptr<WindowSceneSessionImpl>::MakeSptr(optionB);
    windowB->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    windowB->windowSystemConfig_.freeMultiWindowEnable_ = true;
    windowB->windowSystemConfig_.freeMultiWindowSupport_ = true;
    // B's own base limits (at its density 3.0)
    WindowLimits limitsB = { 900, 750, 600, 300, 0.0f, 0.0f, 3.0f, PixelUnit::PX };
    WindowLimits limitsVPB = { 300, 250, 200, 100, 0.0f, 0.0f, 3.0f, PixelUnit::VP };
    // A's shared limits: PX unit (absolute, no conversion needed)
    WindowLimits sharedByA = { 1000, 800, 400, 200, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    windowB->property_->SetAttachedWindowLimits(1, sharedByA);
    windowB->property_->SetAttachedLimitOptions(1, AttachLimitOptions{ true, true });

    windowB->CalculateAttachedWindowLimitsIntersection(limitsB, limitsVPB, { 3.0f, 2.0f });
    // A's shared PX is absolute -> intersect with B's base [900, 750, 600, 300] -> same PX result
    EXPECT_EQ(limitsB.minWidth_, limitsA.minWidth_);
    EXPECT_EQ(limitsB.maxWidth_, limitsA.maxWidth_);
    EXPECT_EQ(limitsB.minHeight_, limitsA.minHeight_);
    EXPECT_EQ(limitsB.maxHeight_, limitsA.maxHeight_);
    // VP view is per-window: B derives it with its own density 3.0
    EXPECT_EQ(limitsVPB.minWidth_, 200);  // round(600 / 3)
    EXPECT_EQ(limitsVPB.maxWidth_, 300);  // round(900 / 3)
}

/**
 * @tc.name: CalculateAttachedWindowLimitsIntersection11
 * @tc.desc: Mixed-density pair: A has independent custom density 3.0, B follows the display (2.0)
 *           and shares VP limits WITHOUT a snapshot. Both sides must derive identical PX results:
 *           A converts B's shared limits with the raw display density 2.0, not its own 3.0.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CalculateAttachedWindowLimitsIntersection11,
    Function | SmallTest | Level2)
{
    // Window A: PX user with independent custom density 3.0 on a display of density 2.0
    sptr<WindowOption> optionA = sptr<WindowOption>::MakeSptr();
    optionA->SetWindowName("CalculateAttachedWindowLimitsIntersection11A");
    sptr<WindowSceneSessionImpl> windowA = sptr<WindowSceneSessionImpl>::MakeSptr(optionA);
    windowA->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    windowA->windowSystemConfig_.freeMultiWindowEnable_ = true;
    windowA->windowSystemConfig_.freeMultiWindowSupport_ = true;
    // A's own base limits
    WindowLimits limitsA = { 1000, 800, 400, 200, 0.0f, 0.0f, 3.0f, PixelUnit::PX };
    WindowLimits limitsVPA = { 333, 266, 133, 66, 0.0f, 0.0f, 3.0f, PixelUnit::VP };
    // B's shared limits: VP unit, no density snapshot (non-independent provider)
    WindowLimits sharedByB = { 900, 600, 60, 110, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    windowA->property_->SetAttachedWindowLimits(2, sharedByB);
    windowA->property_->SetAttachedLimitOptions(2, AttachLimitOptions{ true, true });

    windowA->CalculateAttachedWindowLimitsIntersection(limitsA, limitsVPA, { 3.0f, 2.0f });
    // B's shared VP converted with the display density 2.0 (NOT A's effective 3.0)
    // -> PX [1800, 1200, 120, 220]; intersect with A's base [1000, 800, 400, 200]
    // -> [minW 400, maxW 1000, minH 220, maxH 800]
    EXPECT_EQ(limitsA.minWidth_, 400);
    EXPECT_EQ(limitsA.maxWidth_, 1000);
    EXPECT_EQ(limitsA.minHeight_, 220);
    EXPECT_EQ(limitsA.maxHeight_, 800);

    // Window B: VP user following the display density 2.0
    sptr<WindowOption> optionB = sptr<WindowOption>::MakeSptr();
    optionB->SetWindowName("CalculateAttachedWindowLimitsIntersection11B");
    sptr<WindowSceneSessionImpl> windowB = sptr<WindowSceneSessionImpl>::MakeSptr(optionB);
    windowB->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    windowB->windowSystemConfig_.freeMultiWindowEnable_ = true;
    windowB->windowSystemConfig_.freeMultiWindowSupport_ = true;
    // B's own base limits (px at the display density 2.0)
    WindowLimits limitsB = { 1800, 1200, 120, 220, 0.0f, 0.0f, 2.0f, PixelUnit::PX };
    WindowLimits limitsVPB = { 900, 600, 60, 110, 0.0f, 0.0f, 2.0f, PixelUnit::VP };
    // A's shared limits: PX unit (absolute, no conversion needed)
    WindowLimits sharedByA = { 1000, 800, 400, 200, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    windowB->property_->SetAttachedWindowLimits(1, sharedByA);
    windowB->property_->SetAttachedLimitOptions(1, AttachLimitOptions{ true, true });

    windowB->CalculateAttachedWindowLimitsIntersection(limitsB, limitsVPB, { 2.0f, 2.0f });
    // A's shared PX is absolute -> intersect with B's base [1800, 1200, 120, 220] -> same PX result
    EXPECT_EQ(limitsB.minWidth_, limitsA.minWidth_);
    EXPECT_EQ(limitsB.maxWidth_, limitsA.maxWidth_);
    EXPECT_EQ(limitsB.minHeight_, limitsA.minHeight_);
    EXPECT_EQ(limitsB.maxHeight_, limitsA.maxHeight_);
}

/**
 * @tc.name: UpdateWindowSizeLimits01
 * @tc.desc: Test UpdateWindowSizeLimits with needNotifySession=false
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateWindowSizeLimits01, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateWindowSizeLimits01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ASSERT_NE(window, nullptr);

    WindowLimits limits = { 2000, 1200, 300, 400, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetWindowLimits(limits);

    // Call without notification
    window->UpdateWindowSizeLimits(false);

    // Verify limits were updated
    auto updatedLimits = window->property_->GetWindowLimits();
    EXPECT_EQ(updatedLimits.minWidth_, 300);
}

/**
 * @tc.name: UpdateWindowSizeLimits02
 * @tc.desc: Test UpdateWindowSizeLimits with needNotifySession=true and attached windows
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateWindowSizeLimits02, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateWindowSizeLimits02");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ASSERT_NE(window, nullptr);

    SessionInfo sessionInfo = { "UpdateWindowSizeLimits02", "Module", "Ability" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;

    // Set up attached window scenario
    WindowLimits attachedLimits = { 1800, 1000, 250, 350, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetAttachedWindowLimits(1, attachedLimits);
    AttachLimitOptions limitOptions{ true, true }; // isIntersectedHeightLimit, isIntersectedWidthLimit
    window->property_->SetAttachedLimitOptions(1, limitOptions);

    // Test the intersection logic directly (UpdateWindowSizeLimits requires display mock)
    WindowLimits newLimits = { 2500, 1500, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits newLimitsVP = { 1250, 750, 100, 150, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    float vpr = 2.0f;

    window->CalculateAttachedWindowLimitsIntersection(newLimits, newLimitsVP, { vpr, vpr });

    // Verify limits were intersected with attached window
    EXPECT_EQ(newLimits.minWidth_, 250); // max(200, 250)
}

/**
 * @tc.name: GetDensitySnapshotForAttachedWindows01
 * @tc.desc: Density snapshot is the invalid marker (0) without independent density, and equals the
 *           effective density when custom / default / unique density mode is active.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, GetDensitySnapshotForAttachedWindows01,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetDensitySnapshotForAttachedWindows01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    const float effectiveVpr = 2.5f;

    // No independent density: snapshot is the invalid marker
    EXPECT_FLOAT_EQ(window->GetDensitySnapshotForAttachedWindows(effectiveVpr), 0.0f);

    // Custom density set: snapshot equals the effective density
    window->customDensity_ = 2.5f;
    EXPECT_FLOAT_EQ(window->GetDensitySnapshotForAttachedWindows(effectiveVpr), 2.5f);
    window->customDensity_ = UNDEFINED_DENSITY;

    // Unique density enabled: snapshot equals the effective density
    window->useUniqueDensity_ = true;
    EXPECT_FLOAT_EQ(window->GetDensitySnapshotForAttachedWindows(effectiveVpr), 2.5f);
    window->useUniqueDensity_ = false;

    // Default density enabled: snapshot equals the effective density
    window->SetDefaultDensityEnabledValue(true);
    EXPECT_FLOAT_EQ(window->GetDensitySnapshotForAttachedWindows(effectiveVpr), 2.5f);
    window->SetDefaultDensityEnabledValue(false);
}

/**
 * @tc.name: NotifySessionSideLimitsChanged01
 * @tc.desc: Test notification for sub window without attach relationship
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, NotifySessionSideLimitsChanged01, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("NotifySessionSideLimitsChanged01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);

    SessionInfo sessionInfo = { "NotifySessionSideLimitsChanged01", "Module", "Ability" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    WindowLimits limitsToNotify = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };

    // No attach relationship set for sub window
    WindowAnchorInfo anchorInfo;
    anchorInfo.isAnchoredByAttach_ = false;
    window->property_->SetWindowAnchorInfo(anchorInfo);

    // Should not call NotifyAttachedWindowsLimitsChanged since no attach relationship
    EXPECT_CALL(*session, NotifyAttachedWindowsLimitsChanged(testing::_)).Times(0);
    window->NotifySessionSideLimitsChanged(limitsToNotify);
}

/**
 * @tc.name: NotifySessionSideLimitsChanged02
 * @tc.desc: Test notification for sub window with attach relationship
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, NotifySessionSideLimitsChanged02, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("NotifySessionSideLimitsChanged02");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);

    SessionInfo sessionInfo = { "NotifySessionSideLimitsChanged02", "Module", "Ability" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    WindowLimits limitsToNotify = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };

    // Set up attach relationship for sub window
    WindowAnchorInfo anchorInfo;
    anchorInfo.isAnchoredByAttach_ = true;
    anchorInfo.attachOptions.isIntersectedHeightLimit = true;
    anchorInfo.attachOptions.isIntersectedWidthLimit = true;
    window->property_->SetWindowAnchorInfo(anchorInfo);

    // User limits in PX
    WindowLimits userLimits = { 2200, 1200, 150, 250, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetUserWindowLimits(userLimits);

    // Should notify with PX limits
    EXPECT_CALL(*session, NotifyAttachedWindowsLimitsChanged(testing::_))
        .Times(1)
        .WillOnce(testing::Return(WSError::WS_OK));
    window->NotifySessionSideLimitsChanged(limitsToNotify);
}

/**
 * @tc.name: NotifySessionSideLimitsChanged03
 * @tc.desc: Test notification for sub window with VP unit user limits
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, NotifySessionSideLimitsChanged03, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("NotifySessionSideLimitsChanged03");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);

    SessionInfo sessionInfo = { "NotifySessionSideLimitsChanged03", "Module", "Ability" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    WindowLimits limitsToNotify = { 1000, 500, 100, 150, 0.0f, 0.0f, 0.0f, PixelUnit::VP };

    // Set up attach relationship for sub window
    WindowAnchorInfo anchorInfo;
    anchorInfo.isAnchoredByAttach_ = true;
    anchorInfo.attachOptions.isIntersectedHeightLimit = true;
    anchorInfo.attachOptions.isIntersectedWidthLimit = true;
    window->property_->SetWindowAnchorInfo(anchorInfo);

    // User limits in VP
    WindowLimits userLimits = { 1000, 500, 100, 150, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    window->property_->SetUserWindowLimits(userLimits);

    // Should notify with VP limits
    EXPECT_CALL(*session, NotifyAttachedWindowsLimitsChanged(testing::_))
        .Times(1)
        .WillOnce(testing::Return(WSError::WS_OK));
    window->NotifySessionSideLimitsChanged(limitsToNotify);
}

/**
 * @tc.name: NotifySessionSideLimitsChanged04
 * @tc.desc: Test notification for sub window without intersected limits
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, NotifySessionSideLimitsChanged04, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("NotifySessionSideLimitsChanged04");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);

    SessionInfo sessionInfo = { "NotifySessionSideLimitsChanged04", "Module", "Ability" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    WindowLimits limitsToNotify = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };

    // Attach relationship but no intersected limits for sub window
    WindowAnchorInfo anchorInfo;
    anchorInfo.isAnchoredByAttach_ = true;
    anchorInfo.attachOptions.isIntersectedHeightLimit = false;
    anchorInfo.attachOptions.isIntersectedWidthLimit = false;
    window->property_->SetWindowAnchorInfo(anchorInfo);

    // Should return early without notification
    EXPECT_CALL(*session, NotifyAttachedWindowsLimitsChanged(testing::_)).Times(0);
    window->NotifySessionSideLimitsChanged(limitsToNotify);
}

/**
 * @tc.name: NotifySessionSideLimitsChanged05
 * @tc.desc: Test notification for main window with attached sub windows
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, NotifySessionSideLimitsChanged05, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("NotifySessionSideLimitsChanged05");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    SessionInfo sessionInfo = { "NotifySessionSideLimitsChanged05", "Module", "Ability" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    WindowLimits limitsToNotify = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };

    // Add sub window with limit options
    WindowLimits subLimits = { 1500, 800, 150, 250, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetAttachedWindowLimits(100, subLimits);
    AttachLimitOptions limitOptions{ true, true }; // sub window attaches with both height and width limits
    window->property_->SetAttachedLimitOptions(100, limitOptions);

    // Should notify session side
    EXPECT_CALL(*session, NotifyAttachedWindowsLimitsChanged(testing::_))
        .Times(1)
        .WillOnce(testing::Return(WSError::WS_OK));
    window->NotifySessionSideLimitsChanged(limitsToNotify);
}

/**
 * @tc.name: NotifySessionSideLimitsChanged06
 * @tc.desc: Test notification for main window without attached sub windows
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, NotifySessionSideLimitsChanged06, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("NotifySessionSideLimitsChanged06");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    SessionInfo sessionInfo = { "NotifySessionSideLimitsChanged06", "Module", "Ability" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    WindowLimits limitsToNotify = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };

    // No attached sub windows (attachedLimitOptionsList_ is empty)
    // Should not notify session side
    EXPECT_CALL(*session, NotifyAttachedWindowsLimitsChanged(testing::_)).Times(0);
    window->NotifySessionSideLimitsChanged(limitsToNotify);
}

/**
 * @tc.name: NotifySessionSideLimitsChanged07
 * @tc.desc: Test notification when hostSession is null
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, NotifySessionSideLimitsChanged07, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("NotifySessionSideLimitsChanged07");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    // Do NOT set hostSession_ - leave it as nullptr

    WindowLimits limitsToNotify = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };

    // Add sub window with limit options
    WindowLimits subLimits = { 1500, 800, 150, 250, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetAttachedWindowLimits(100, subLimits);
    AttachLimitOptions limitOptions{ true, true };
    window->property_->SetAttachedLimitOptions(100, limitOptions);

    // Should return early without crashing when hostSession_ is null
    window->NotifySessionSideLimitsChanged(limitsToNotify);

    // Verify early return when hostSession is null
    EXPECT_EQ(window->GetHostSession(), nullptr);
}

/**
 * @tc.name: AttachedWindowLimitsPriority01
 * @tc.desc: Test priority order with vector insertion order
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, AttachedWindowLimitsPriority01, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("AttachedWindowLimitsPriority01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    // Add limits in specific order
    WindowLimits limits1 = { 2400, 1200, 300, 400, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits limits2 = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits limits3 = { 2200, 1100, 250, 350, 0.0f, 0.0f, 0.0f, PixelUnit::PX };

    window->property_->SetAttachedWindowLimits(1, limits1);
    window->property_->SetAttachedWindowLimits(2, limits2);
    window->property_->SetAttachedWindowLimits(3, limits3);

    auto attachedList = window->property_->GetAttachedWindowLimitsList();

    // Verify insertion order is preserved
    EXPECT_EQ(attachedList.size(), 3u);
    EXPECT_EQ(attachedList[0].first, 1);
    EXPECT_EQ(attachedList[1].first, 2);
    EXPECT_EQ(attachedList[2].first, 3);
}

/**
 * @tc.name: AttachedWindowLimitsPriority02
 * @tc.desc: Test priority with existing sourceId update
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, AttachedWindowLimitsPriority02, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("AttachedWindowLimitsPriority02");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    // Add limits
    WindowLimits limits1 = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits limits2 = { 2200, 1100, 250, 350, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetAttachedWindowLimits(1, limits1);
    window->property_->SetAttachedWindowLimits(2, limits2);

    // Update existing sourceId 1
    WindowLimits limits1Updated = { 2100, 1050, 220, 330, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetAttachedWindowLimits(1, limits1Updated);

    auto attachedList = window->property_->GetAttachedWindowLimitsList();

    // Should still be 2 entries, with sourceId 1 at the beginning
    EXPECT_EQ(attachedList.size(), 2u);
    EXPECT_EQ(attachedList[0].first, 1);
    EXPECT_EQ(attachedList[0].second.minWidth_, 220); // Updated value
}

/**
 * @tc.name: GetGlobalScaledRect
 * @tc.desc: GetGlobalScaledRect
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, GetGlobalScaledRect, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetGlobalScaledRect");
    option->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    const int32_t windowId = 2025;
    window->property_->SetPersistentId(windowId);
    SessionInfo sessionInfo = { "CreateTestBundle", "CreateTestModule", "CreateTestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    HookWindowInfo hookWindowInfo;
    hookWindowInfo.enableHookWindow = true;
    hookWindowInfo.widthHookRatio = 0.5f;
    window->SetAppHookWindowInfo(hookWindowInfo);
    Rect globalScaledRect = { 0, 0, 800, 800 };
    EXPECT_CALL(*session, GetGlobalScaledRect(_)).Times(1).WillOnce(Return(WMError::WM_OK));
    WMError res = window->GetGlobalScaledRect(globalScaledRect);
    EXPECT_EQ(res, WMError::WM_OK);
    EXPECT_NE(globalScaledRect.width_, 800);
}
/**
 * @tc.name: SyncAllAttachedLimitsToChild01
 * @tc.desc: Test SyncAllAttachedLimitsToChild stores all limits and options
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, SyncAllAttachedLimitsToChild01, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SyncAllAttachedLimitsToChild01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ASSERT_NE(window, nullptr);

    SessionInfo sessionInfo = { "SyncAllAttachedLimitsToChild01", "Module", "Ability" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    std::vector<std::pair<int32_t, WindowLimits>> limitsList;
    std::vector<std::pair<int32_t, AttachLimitOptions>> optionsList;

    // Parent's limits (sourceId=100)
    limitsList.emplace_back(100, WindowLimits{ 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX });
    optionsList.emplace_back(100, AttachLimitOptions{ true, true });

    // Sub-window's limits (sourceId=200)
    limitsList.emplace_back(200, WindowLimits{ 1500, 800, 150, 250, 0.0f, 0.0f, 0.0f, PixelUnit::PX });
    optionsList.emplace_back(200, AttachLimitOptions{ true, false });

    WSError res = window->SyncAllAttachedLimitsToChild(limitsList, optionsList);
    EXPECT_EQ(res, WSError::WS_OK);

    // Verify limits were stored
    auto storedLimits = window->property_->GetAttachedWindowLimitsList();
    EXPECT_EQ(storedLimits.size(), 2u);

    // Verify options were stored
    auto storedOptions = window->property_->GetAttachedLimitOptionsList();
    EXPECT_EQ(storedOptions.size(), 2u);
}

/**
 * @tc.name: SyncAllAttachedLimitsToChild02
 * @tc.desc: Test SyncAllAttachedLimitsToChild clears existing limits first
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, SyncAllAttachedLimitsToChild02, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SyncAllAttachedLimitsToChild02");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ASSERT_NE(window, nullptr);

    SessionInfo sessionInfo = { "SyncAllAttachedLimitsToChild02", "Module", "Ability" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    // Pre-populate with existing limits
    WindowLimits oldLimits = { 3000, 2000, 500, 600, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->UpdateAttachedWindowLimits(999, oldLimits, true, true);
    EXPECT_EQ(window->property_->GetAttachedWindowLimitsList().size(), 1u);

    // Sync new limits - should clear old and store new
    std::vector<std::pair<int32_t, WindowLimits>> limitsList;
    std::vector<std::pair<int32_t, AttachLimitOptions>> optionsList;
    limitsList.emplace_back(100, WindowLimits{ 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX });
    optionsList.emplace_back(100, AttachLimitOptions{ true, true });

    WSError res = window->SyncAllAttachedLimitsToChild(limitsList, optionsList);
    EXPECT_EQ(res, WSError::WS_OK);

    // Verify old limits were replaced, not accumulated
    auto storedLimits = window->property_->GetAttachedWindowLimitsList();
    EXPECT_EQ(storedLimits.size(), 1u);

    // Verify old sourceId 999 is gone
    bool foundOld = false;
    for (const auto& [id, limits] : storedLimits) {
        if (id == 999) foundOld = true;
    }
    EXPECT_FALSE(foundOld);
}

/**
 * @tc.name: SyncAllAttachedLimitsToChild03
 * @tc.desc: Test SyncAllAttachedLimitsToChild with empty lists clears all
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, SyncAllAttachedLimitsToChild03, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SyncAllAttachedLimitsToChild03");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ASSERT_NE(window, nullptr);

    SessionInfo sessionInfo = { "SyncAllAttachedLimitsToChild03", "Module", "Ability" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    // Pre-populate with existing limits
    WindowLimits oldLimits = { 3000, 2000, 500, 600, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->UpdateAttachedWindowLimits(888, oldLimits, true, true);
    EXPECT_EQ(window->property_->GetAttachedWindowLimitsList().size(), 1u);

    // Sync with empty lists - should clear everything
    std::vector<std::pair<int32_t, WindowLimits>> limitsList;
    std::vector<std::pair<int32_t, AttachLimitOptions>> optionsList;

    WSError res = window->SyncAllAttachedLimitsToChild(limitsList, optionsList);
    EXPECT_EQ(res, WSError::WS_OK);

    EXPECT_EQ(window->property_->GetAttachedWindowLimitsList().size(), 0u);
    EXPECT_EQ(window->property_->GetAttachedLimitOptionsList().size(), 0u);
}

/**
 * @tc.name: SyncAllAttachedLimitsToChild04
 * @tc.desc: Test SyncAllAttachedLimitsToChild with VP unit limits
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, SyncAllAttachedLimitsToChild04, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SyncAllAttachedLimitsToChild04");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    ASSERT_NE(window, nullptr);

    SessionInfo sessionInfo = { "SyncAllAttachedLimitsToChild04", "Module", "Ability" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    std::vector<std::pair<int32_t, WindowLimits>> limitsList;
    std::vector<std::pair<int32_t, AttachLimitOptions>> optionsList;

    limitsList.emplace_back(300, WindowLimits{ 800, 500, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP });
    optionsList.emplace_back(300, AttachLimitOptions{ false, true });

    WSError res = window->SyncAllAttachedLimitsToChild(limitsList, optionsList);
    EXPECT_EQ(res, WSError::WS_OK);

    auto storedLimits = window->property_->GetAttachedWindowLimitsList();
    EXPECT_EQ(storedLimits.size(), 1u);
    for (const auto& [id, limits] : storedLimits) {
        if (id == 300) {
            EXPECT_EQ(limits.pixelUnit_, PixelUnit::VP);
        }
    }
}

/**
 * @tc.name: HasIntersectedAttachLimits01
 * @tc.desc: Test HasIntersectedAttachLimits with no attach relation
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, HasIntersectedAttachLimits01, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("HasIntersectedAttachLimits01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    EXPECT_FALSE(window->HasIntersectedAttachLimits());
}

/**
 * @tc.name: HasIntersectedAttachLimits02
 * @tc.desc: Test HasIntersectedAttachLimits with main window having attached sub with intersected limits
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, HasIntersectedAttachLimits02, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("HasIntersectedAttachLimits02");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    WindowLimits attachedLimits = { 1800, 1000, 250, 350, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetAttachedWindowLimits(1, attachedLimits);
    AttachLimitOptions limitOptions{ false, true };
    window->property_->SetAttachedLimitOptions(1, limitOptions);
    EXPECT_TRUE(window->HasIntersectedAttachLimits());
}

/**
 * @tc.name: HasIntersectedAttachLimits03
 * @tc.desc: Test HasIntersectedAttachLimits with sub window anchored by attach with intersected limits
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, HasIntersectedAttachLimits03, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("HasIntersectedAttachLimits03");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);

    WindowAnchorInfo anchorInfo;
    anchorInfo.isAnchoredByAttach_ = true;
    anchorInfo.attachOptions = { "", true, false };
    window->property_->SetWindowAnchorInfo(anchorInfo);
    EXPECT_TRUE(window->HasIntersectedAttachLimits());
}

/**
 * @tc.name: HasIntersectedAttachLimits04
 * @tc.desc: Test HasIntersectedAttachLimits with attach but no intersection flags
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, HasIntersectedAttachLimits04, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("HasIntersectedAttachLimits04");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    WindowLimits attachedLimits = { 1800, 1000, 250, 350, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetAttachedWindowLimits(1, attachedLimits);
    AttachLimitOptions limitOptions{ false, false };
    window->property_->SetAttachedLimitOptions(1, limitOptions);
    EXPECT_FALSE(window->HasIntersectedAttachLimits());
}

/**
 * @tc.name: GetCustomizedLimitsForSetWindowLimits01
 * @tc.desc: Test without attach relation, returns GetWindowLimits/GetWindowLimitsVP
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, GetCustomizedLimitsForSetWindowLimits01, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetCustomizedLimitsForSetWindowLimits01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    WindowLimits pxLimits = { 3000, 2000, 300, 400, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetWindowLimits(pxLimits);
    WindowLimits vpLimits = { 1500, 1000, 150, 200, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    window->property_->SetWindowLimitsVP(vpLimits);

    WindowLimits requestPx = { 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits result = window->GetCustomizedLimitsForSetWindowLimits(requestPx);
    EXPECT_EQ(result.maxWidth_, 3000);
    EXPECT_EQ(result.pixelUnit_, PixelUnit::PX);

    WindowLimits requestVp = { 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    result = window->GetCustomizedLimitsForSetWindowLimits(requestVp);
    EXPECT_EQ(result.maxWidth_, 1500);
    EXPECT_EQ(result.pixelUnit_, PixelUnit::VP);
}

/**
 * @tc.name: GetCustomizedLimitsForSetWindowLimits02
 * @tc.desc: Test with intersected attach, same PX unit, returns base (not intersected)
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, GetCustomizedLimitsForSetWindowLimits02, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetCustomizedLimitsForSetWindowLimits02");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    // GetWindowLimits = intersected (maxWidth clipped to 2000)
    WindowLimits intersectedLimits = { 2000, 1500, 300, 400, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetWindowLimits(intersectedLimits);
    // GetLimitsForAttachedWindows = base before intersection (maxWidth = 5000)
    WindowLimits baseLimits = { 5000, 3000, 300, 400, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetLimitsForAttachedWindows(baseLimits);
    // Set up intersected attach
    window->property_->SetAttachedWindowLimits(1, intersectedLimits);
    window->property_->SetAttachedLimitOptions(1, AttachLimitOptions{ true, true });

    WindowLimits requestPx = { 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits result = window->GetCustomizedLimitsForSetWindowLimits(requestPx);
    EXPECT_EQ(result.maxWidth_, 5000); // base, not 2000
    EXPECT_EQ(result.maxHeight_, 3000); // base, not 1500
}

/**
 * @tc.name: GetCustomizedLimitsForSetWindowLimits03
 * @tc.desc: Test with intersected attach, same VP unit, returns base (not intersected)
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, GetCustomizedLimitsForSetWindowLimits03, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("GetCustomizedLimitsForSetWindowLimits03");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);

    // GetWindowLimitsVP = intersected
    WindowLimits intersectedVP = { 1000, 750, 150, 200, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    window->property_->SetWindowLimitsVP(intersectedVP);
    // GetLimitsForAttachedWindows = base VP before intersection
    WindowLimits baseVP = { 1500, 1000, 150, 200, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    window->property_->SetLimitsForAttachedWindows(baseVP);
    // Set up intersected attach
    window->property_->SetAttachedWindowLimits(1, intersectedVP);
    window->property_->SetAttachedLimitOptions(1, AttachLimitOptions{ true, true });

    WindowLimits requestVp = { 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    WindowLimits result = window->GetCustomizedLimitsForSetWindowLimits(requestVp);
    EXPECT_EQ(result.maxWidth_, 1500); // base, not 1000
    EXPECT_EQ(result.maxHeight_, 1000); // base, not 750
}

/**
 * @tc.name: SetWindowLimits_AttachPreserveBase01
 * @tc.desc: Sub window first SetWindowLimits after attach intersection preserves base values
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, SetWindowLimits_AttachPreserveBase01, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetWindowLimits_AttachPreserveBase01");
    option->SetDisplayId(0);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    window->state_ = WindowState::STATE_FROZEN;
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->useUniqueDensity_ = true;
    window->virtualPixelRatio_ = 2.0;

    // Simulate: sub window limits intersected by main window
    WindowLimits intersectedLimits = { 2000, 1500, 300, 400, 0.0f, 0.0f, 2.0f, PixelUnit::PX };
    window->property_->SetWindowLimits(intersectedLimits);
    // Base before intersection (stored in LimitsForAttachedWindows)
    WindowLimits baseLimits = { 5000, 3000, 300, 400, 0.0f, 0.0f, 2.0f, PixelUnit::PX };
    window->property_->SetLimitsForAttachedWindows(baseLimits);
    // Set up intersected attach
    window->property_->SetAttachedWindowLimits(100, intersectedLimits);
    window->property_->SetAttachedLimitOptions(100, AttachLimitOptions{ true, true });
    WindowAnchorInfo anchorInfo;
    anchorInfo.isAnchoredByAttach_ = true;
    anchorInfo.attachOptions = { "", true, true };
    window->property_->SetWindowAnchorInfo(anchorInfo);

    // First call: maxWidth=0 should use base 5000, not intersected 2000
    WindowLimits userLimits = { 0, 0, 500, 500, 0.0f, 0.0f, 2.0f, PixelUnit::PX };
    EXPECT_EQ(WMError::WM_OK, window->SetWindowLimits(userLimits, false));

    WindowLimits stored = window->property_->GetUserWindowLimits();
    EXPECT_EQ(stored.maxWidth_, 5000); // base preserved, not intersected 2000
    EXPECT_EQ(stored.maxHeight_, 3000); // base preserved
    EXPECT_EQ(stored.minWidth_, 500); // user's explicit value
    EXPECT_EQ(stored.minHeight_, 500); // user's explicit value
}

/**
 * @tc.name: SetWindowLimits_AttachPreserveBase02
 * @tc.desc: Main window second SetWindowLimits preserves base through GetLimitsForAttachedWindows
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, SetWindowLimits_AttachPreserveBase02, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetWindowLimits_AttachPreserveBase02");
    option->SetDisplayId(0);
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetPersistentId(1);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->state_ = WindowState::STATE_FROZEN;
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->useUniqueDensity_ = true;
    window->virtualPixelRatio_ = 2.0;

    // Set up intersected attach
    WindowLimits attachedLimits = { 2000, 1500, 300, 400, 0.0f, 0.0f, 2.0f, PixelUnit::PX };
    window->property_->SetAttachedWindowLimits(1, attachedLimits);
    window->property_->SetAttachedLimitOptions(1, AttachLimitOptions{ true, true });
    // Base before intersection
    WindowLimits baseLimits = { 3000, 2000, 300, 400, 0.0f, 0.0f, 2.0f, PixelUnit::PX };
    window->property_->SetLimitsForAttachedWindows(baseLimits);
    // Intersected limits (simulating what UpdateWindowSizeLimits would produce)
    window->property_->SetWindowLimits(attachedLimits);

    // Second call with maxWidth=0, minWidth=500 — should use base 3000
    WindowLimits userLimits = { 0, 0, 500, 500, 0.0f, 0.0f, 2.0f, PixelUnit::PX };
    EXPECT_EQ(WMError::WM_OK, window->SetWindowLimits(userLimits, false));

    WindowLimits stored = window->property_->GetUserWindowLimits();
    EXPECT_EQ(stored.maxWidth_, 3000); // base preserved, not intersected 2000
    EXPECT_EQ(stored.maxHeight_, 2000); // base preserved
    EXPECT_EQ(stored.minWidth_, 500); // user's explicit value
    EXPECT_EQ(stored.minHeight_, 500); // user's explicit value
}

/**
 * @tc.name: UpdateDensityInner_PXAttach01
 * @tc.desc: PX user with intersected attach uses base PX path in UpdateDensityInner
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateDensityInner_PXAttach01, Function | SmallTest | Level2)
{
    sptr<SessionMocker> session;
    sptr<MockWindowSceneSessionImpl> window = CreateMockedMainWindow("UpdateDensityInner_PXAttach01", session);
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;

    // The work-area min-limit capping (WindowLimitsThreshold) is a process-level static that can
    // leak enabled from other tests; disable it so the PX path keeps the user's base limits and
    // the attached intersection below.
    const auto originalConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    DisableWorkAreaCapping();
    // UpdateDensityInner's tail (NotifyDisplayInfoChange) re-runs UpdateWindowSizeLimits whenever
    // it observes a system-density change. This window never called SetWindowLimits (userLimitsSet_
    // stays false), so that path would fall back to the config limits (VP min 1) and clamp them to
    // the main-window system minimum (640x480 at vpr 2.0), overwriting the PX-branch result. Mock
    // the display at vpr 2.0 and pin lastSystemDensity_ to it so the density detection stays quiet.
    auto displayMocker = SetUpWorkAreaDisplayMock();
    window->lastSystemDensity_ = 2.0f;

    // Set user limits as PX
    WindowLimits userLimits = { 3000, 2000, 300, 400, 0.0f, 0.0f, 2.0f, PixelUnit::PX };
    window->property_->SetUserWindowLimits(userLimits);
    // Set base PX (before intersection)
    WindowLimits baseLimits = { 3000, 2000, 300, 400, 0.0f, 0.0f, 2.0f, PixelUnit::PX };
    window->property_->SetLimitsForAttachedWindows(baseLimits);
    // Set intersected limits
    WindowLimits intersectedLimits = { 2000, 1500, 300, 400, 0.0f, 0.0f, 2.0f, PixelUnit::PX };
    window->property_->SetWindowLimits(intersectedLimits);
    WindowLimits intersectedLimitsVP = { 1000, 750, 150, 200, 0.0f, 0.0f, 2.0f, PixelUnit::VP };
    window->property_->SetWindowLimitsVP(intersectedLimitsVP);
    // Set up intersected attach
    window->property_->SetAttachedWindowLimits(1, intersectedLimits);
    window->property_->SetAttachedLimitOptions(1, AttachLimitOptions{ true, true });

    MockDensityOverloads(window, 2.0f);
    // The density snapshot changes (2.0 -> 0: no independent density), so the shared limits are
    // re-notified to attached windows once with the refreshed snapshot.
    WindowLimits notifiedLimits;
    EXPECT_CALL(*session, NotifyAttachedWindowsLimitsChanged(::testing::_))
        .WillOnce(::testing::DoAll(::testing::SaveArg<0>(&notifiedLimits),
            ::testing::Return(WSError::WS_OK)));

    // Call UpdateDensityInner to trigger PX + intersected attach branch
    window->UpdateDensityInner(nullptr);

    // The shared limits carry the refreshed (invalid marker) density snapshot
    EXPECT_FLOAT_EQ(window->property_->GetLimitsForAttachedWindows().vpRatio_, 0.0f);
    EXPECT_FLOAT_EQ(notifiedLimits.vpRatio_, 0.0f);
    EXPECT_EQ(notifiedLimits.maxWidth_, 3000);

    // Verify: base PX (3000) was used, recalculated VP, then intersected
    WindowLimits resultPx = window->property_->GetWindowLimits();
    WindowLimits resultVp = window->property_->GetWindowLimitsVP();
    EXPECT_EQ(resultPx.vpRatio_, 2.0f);
    EXPECT_EQ(resultVp.vpRatio_, 2.0f);
    // After intersection with attached maxWidth=2000, result should be clipped
    EXPECT_EQ(resultPx.maxWidth_, 2000);
    EXPECT_EQ(resultPx.maxHeight_, 1500);
    EXPECT_EQ(resultPx.minWidth_, 300);
    EXPECT_EQ(resultPx.minHeight_, 400);

    WindowLimitsThreshold::SaveLimitsThresholdConfig(originalConfig);
}

/**
 * @tc.name: UpdateDensityInner_CustomDensityReNotify01
 * @tc.desc: While bound to attached windows, setting an independent (custom) density makes
 *           UpdateDensityInner re-notify the shared limits carrying the new density snapshot,
 *           so collaborating windows update the density they stored for this window.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateDensityInner_CustomDensityReNotify01,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateDensityInner_CustomDensityReNotify01");
    option->SetDisplayId(0);
    sptr<MockWindowSceneSessionImpl> window = sptr<MockWindowSceneSessionImpl>::MakeSptr(option);
    window->GetProperty()->SetPersistentId(1);
    window->GetProperty()->SetDisplayId(0);
    window->GetProperty()->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->state_ = WindowState::STATE_FROZEN;
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;

    // PX user limits and base shared limits with no density snapshot yet
    WindowLimits userLimits = { 3000, 2000, 300, 400, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetUserWindowLimits(userLimits);
    WindowLimits baseLimits = { 3000, 2000, 300, 400, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetLimitsForAttachedWindows(baseLimits);
    // Bound to an attached window (main window notifies when options list is non-empty)
    WindowLimits attachedLimits = { 2000, 1500, 300, 400, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetAttachedWindowLimits(1, attachedLimits);
    window->property_->SetAttachedLimitOptions(1, AttachLimitOptions{ true, true });
    // The window has set its own independent density (custom density 3.0)
    window->customDensity_ = 3.0f;

    EXPECT_CALL(*window, GetVirtualPixelRatio(::testing::An<const sptr<DisplayInfo>&>()))
        .WillRepeatedly(::testing::Return(3.0f));
    EXPECT_CALL(*window, GetVirtualPixelRatio(
        ::testing::An<float&>(), ::testing::An<sptr<DisplayInfo>*>()))
        .WillRepeatedly(::testing::DoAll(::testing::SetArgReferee<0>(3.0f), ::testing::Return(WMError::WM_OK)));
    // Snapshot changes (0 -> 3.0): shared limits re-notified once with the new snapshot
    WindowLimits notifiedLimits;
    EXPECT_CALL(*session, NotifyAttachedWindowsLimitsChanged(::testing::_))
        .WillOnce(::testing::DoAll(::testing::SaveArg<0>(&notifiedLimits),
            ::testing::Return(WSError::WS_OK)));

    window->UpdateDensityInner(nullptr);

    // Collaborators receive the shared limits carrying the independent density snapshot
    EXPECT_FLOAT_EQ(3.0f, window->property_->GetLimitsForAttachedWindows().vpRatio_);
    EXPECT_FLOAT_EQ(3.0f, notifiedLimits.vpRatio_);
    EXPECT_EQ(notifiedLimits.maxWidth_, 3000);
    EXPECT_EQ(notifiedLimits.pixelUnit_, PixelUnit::PX);
}

/**
 * @tc.name: UpdateDensityInner_SystemDensityNoReNotify01
 * @tc.desc: A system density change on a window without independent density keeps the snapshot
 *           unchanged (invalid marker), so no re-notify is sent to collaborating windows.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateDensityInner_SystemDensityNoReNotify01,
    Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UpdateDensityInner_SystemDensityNoReNotify01");
    option->SetDisplayId(0);
    sptr<MockWindowSceneSessionImpl> window = sptr<MockWindowSceneSessionImpl>::MakeSptr(option);
    window->GetProperty()->SetPersistentId(1);
    window->GetProperty()->SetDisplayId(0);
    window->GetProperty()->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    window->state_ = WindowState::STATE_FROZEN;
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;

    // PX user limits and base shared limits without independent density (snapshot 0)
    WindowLimits userLimits = { 3000, 2000, 300, 400, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetUserWindowLimits(userLimits);
    WindowLimits baseLimits = { 3000, 2000, 300, 400, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetLimitsForAttachedWindows(baseLimits);
    // Bound to an attached window
    WindowLimits attachedLimits = { 2000, 1500, 300, 400, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->property_->SetAttachedWindowLimits(1, attachedLimits);
    window->property_->SetAttachedLimitOptions(1, AttachLimitOptions{ true, true });

    // System density (vpr) changes 1.0 -> 2.0, but the window has no independent density
    EXPECT_CALL(*window, GetVirtualPixelRatio(::testing::An<const sptr<DisplayInfo>&>()))
        .WillRepeatedly(::testing::Return(2.0f));
    EXPECT_CALL(*window, GetVirtualPixelRatio(
        ::testing::An<float&>(), ::testing::An<sptr<DisplayInfo>*>()))
        .WillRepeatedly(::testing::DoAll(::testing::SetArgReferee<0>(2.0f), ::testing::Return(WMError::WM_OK)));
    // Snapshot stays 0: no re-notify to collaborating windows
    EXPECT_CALL(*session, NotifyAttachedWindowsLimitsChanged(::testing::_)).Times(0);

    window->UpdateDensityInner(nullptr);

    EXPECT_FLOAT_EQ(0.0f, window->property_->GetLimitsForAttachedWindows().vpRatio_);
}

/**
 * @tc.name: ConvertBaseLimitsToTargetUnit01
 * @tc.desc: PX→VP conversion with valid vpr
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, ConvertBaseLimitsToTargetUnit01, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("ConvertBaseLimitsToTargetUnit01");
    sptr<MockWindowSceneSessionImpl> window = sptr<MockWindowSceneSessionImpl>::MakeSptr(option);
    window->GetProperty()->SetPersistentId(1);
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    window->hostSession_ = sptr<SessionMocker>::MakeSptr(sessionInfo);

    WindowLimits srcPx = { 3000, 2000, 300, 400, 0.0f, 0.0f, 2.0f, PixelUnit::PX };
    EXPECT_CALL(*window, GetVirtualPixelRatio(
        ::testing::An<float&>(), ::testing::An<sptr<DisplayInfo>*>()))
        .WillOnce(::testing::DoAll(::testing::SetArgReferee<0>(2.0f), ::testing::Return(WMError::WM_OK)));

    WindowLimits result = window->ConvertBaseLimitsToTargetUnit(srcPx, PixelUnit::VP);

    EXPECT_EQ(result.pixelUnit_, PixelUnit::VP);
    EXPECT_EQ(result.vpRatio_, 2.0f);
    EXPECT_EQ(result.maxWidth_, 1500);  // 3000 / 2.0
    EXPECT_EQ(result.maxHeight_, 1000); // 2000 / 2.0
    EXPECT_EQ(result.minWidth_, 150);   // 300 / 2.0
    EXPECT_EQ(result.minHeight_, 200);  // 400 / 2.0
    EXPECT_EQ(result.maxRatio_, 0.0f);
    EXPECT_EQ(result.minRatio_, 0.0f);
}

/**
 * @tc.name: ConvertBaseLimitsToTargetUnit02
 * @tc.desc: VP→PX conversion with valid vpr
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, ConvertBaseLimitsToTargetUnit02, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("ConvertBaseLimitsToTargetUnit02");
    sptr<MockWindowSceneSessionImpl> window = sptr<MockWindowSceneSessionImpl>::MakeSptr(option);
    window->GetProperty()->SetPersistentId(1);
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    window->hostSession_ = sptr<SessionMocker>::MakeSptr(sessionInfo);

    WindowLimits srcVp = { 1500, 1000, 150, 200, 0.0f, 0.0f, 2.0f, PixelUnit::VP };
    EXPECT_CALL(*window, GetVirtualPixelRatio(
        ::testing::An<float&>(), ::testing::An<sptr<DisplayInfo>*>()))
        .WillOnce(::testing::DoAll(::testing::SetArgReferee<0>(2.0f), ::testing::Return(WMError::WM_OK)));

    WindowLimits result = window->ConvertBaseLimitsToTargetUnit(srcVp, PixelUnit::PX);

    EXPECT_EQ(result.pixelUnit_, PixelUnit::PX);
    EXPECT_EQ(result.vpRatio_, 2.0f);
    EXPECT_EQ(result.maxWidth_, 3000);  // 1500 * 2.0
    EXPECT_EQ(result.maxHeight_, 2000); // 1000 * 2.0
    EXPECT_EQ(result.minWidth_, 300);   // 150 * 2.0
    EXPECT_EQ(result.minHeight_, 400);  // 200 * 2.0
}

/**
 * @tc.name: ConvertBaseLimitsToTargetUnit03
 * @tc.desc: GetVirtualPixelRatio fails, target=VP returns stored VP limits
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, ConvertBaseLimitsToTargetUnit03, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("ConvertBaseLimitsToTargetUnit03");
    sptr<MockWindowSceneSessionImpl> window = sptr<MockWindowSceneSessionImpl>::MakeSptr(option);
    window->GetProperty()->SetPersistentId(1);
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    window->hostSession_ = sptr<SessionMocker>::MakeSptr(sessionInfo);

    WindowLimits storedVp = { 1500, 1000, 150, 200, 0.0f, 0.0f, 2.0f, PixelUnit::VP };
    window->property_->SetWindowLimitsVP(storedVp);

    WindowLimits srcPx = { 3000, 2000, 300, 400, 0.0f, 0.0f, 2.0f, PixelUnit::PX };
    EXPECT_CALL(*window, GetVirtualPixelRatio(
        ::testing::An<float&>(), ::testing::An<sptr<DisplayInfo>*>()))
        .WillOnce(::testing::Return(WMError::WM_ERROR_NULLPTR));

    WindowLimits result = window->ConvertBaseLimitsToTargetUnit(srcPx, PixelUnit::VP);

    EXPECT_EQ(result.maxWidth_, 1500);
    EXPECT_EQ(result.maxHeight_, 1000);
}

/**
 * @tc.name: ConvertBaseLimitsToTargetUnit04
 * @tc.desc: GetVirtualPixelRatio fails, target=PX returns stored PX limits
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, ConvertBaseLimitsToTargetUnit04, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("ConvertBaseLimitsToTargetUnit04");
    sptr<MockWindowSceneSessionImpl> window = sptr<MockWindowSceneSessionImpl>::MakeSptr(option);
    window->GetProperty()->SetPersistentId(1);
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    window->hostSession_ = sptr<SessionMocker>::MakeSptr(sessionInfo);

    WindowLimits storedPx = { 3000, 2000, 300, 400, 0.0f, 0.0f, 2.0f, PixelUnit::PX };
    window->property_->SetWindowLimits(storedPx);

    WindowLimits srcVp = { 1500, 1000, 150, 200, 0.0f, 0.0f, 2.0f, PixelUnit::VP };
    EXPECT_CALL(*window, GetVirtualPixelRatio(
        ::testing::An<float&>(), ::testing::An<sptr<DisplayInfo>*>()))
        .WillOnce(::testing::Return(WMError::WM_ERROR_NULLPTR));

    WindowLimits result = window->ConvertBaseLimitsToTargetUnit(srcVp, PixelUnit::PX);

    EXPECT_EQ(result.maxWidth_, 3000);
    EXPECT_EQ(result.maxHeight_, 2000);
}

/**
 * @tc.name: ConvertBaseLimitsToTargetUnit05
 * @tc.desc: vpr is near zero, fallback to stored VP limits
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, ConvertBaseLimitsToTargetUnit05, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("ConvertBaseLimitsToTargetUnit05");
    sptr<MockWindowSceneSessionImpl> window = sptr<MockWindowSceneSessionImpl>::MakeSptr(option);
    window->GetProperty()->SetPersistentId(1);
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    window->hostSession_ = sptr<SessionMocker>::MakeSptr(sessionInfo);

    WindowLimits storedVp = { 1500, 1000, 150, 200, 0.0f, 0.0f, 2.0f, PixelUnit::VP };
    window->property_->SetWindowLimitsVP(storedVp);

    WindowLimits srcPx = { 3000, 2000, 300, 400, 0.0f, 0.0f, 2.0f, PixelUnit::PX };
    EXPECT_CALL(*window, GetVirtualPixelRatio(
        ::testing::An<float&>(), ::testing::An<sptr<DisplayInfo>*>()))
        .WillOnce(::testing::DoAll(::testing::SetArgReferee<0>(0.0f), ::testing::Return(WMError::WM_OK)));

    WindowLimits result = window->ConvertBaseLimitsToTargetUnit(srcPx, PixelUnit::VP);

    EXPECT_EQ(result.maxWidth_, 1500);
    EXPECT_EQ(result.maxHeight_, 1000);
}

/**
 * @tc.name: NotifyRebindAttachAfterParentChange01
 * @tc.desc: No anchor binding → early return
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, NotifyRebindAttachAfterParentChange01, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("NotifyRebindAttachAfterParentChange01");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    ASSERT_NE(window, nullptr);

    // Default WindowAnchorInfo has isAnchorEnabled_ = false
    WSError res = window->NotifyRebindAttachAfterParentChange(100);
    EXPECT_EQ(res, WSError::WS_OK);
}

/**
 * @tc.name: NotifyRebindAttachAfterParentChange02
 * @tc.desc: Attach binding + new parent is main window → re-attach
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, NotifyRebindAttachAfterParentChange02, Function | SmallTest | Level2)
{
    sptr<WindowOption> mainOpt = sptr<WindowOption>::MakeSptr();
    mainOpt->SetWindowName("NotifyRebindAttachAfterParentChange02_Main");
    sptr<WindowSceneSessionImpl> mainWindow = sptr<WindowSceneSessionImpl>::MakeSptr(mainOpt);
    mainWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    uint32_t mainWinId = 200;
    mainWindow->property_->SetPersistentId(mainWinId);

    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("NotifyRebindAttachAfterParentChange02_Sub");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    window->property_->SetPersistentId(201);
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->windowSessionMap_["NotifyRebindAttachAfterParentChange02_Main"] = {mainWinId, mainWindow};

    WindowAnchorInfo attachInfo;
    attachInfo.isAnchorEnabled_ = true;
    attachInfo.isAnchoredByAttach_ = true;
    attachInfo.isFromAttachOrDetach_ = true;
    window->property_->SetWindowAnchorInfo(attachInfo);

    WSError res = window->NotifyRebindAttachAfterParentChange(mainWinId);
    EXPECT_EQ(res, WSError::WS_OK);

    window->windowSessionMap_.erase("NotifyRebindAttachAfterParentChange02_Main");
}

/**
 * @tc.name: NotifyRebindAttachAfterParentChange03
 * @tc.desc: Attach binding + new parent is not main window → detach and clear listeners
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, NotifyRebindAttachAfterParentChange03, Function | SmallTest | Level2)
{
    sptr<WindowOption> parentOpt = sptr<WindowOption>::MakeSptr();
    parentOpt->SetWindowName("NotifyRebindAttachAfterParentChange03_Parent");
    sptr<WindowSceneSessionImpl> parentWindow = sptr<WindowSceneSessionImpl>::MakeSptr(parentOpt);
    parentWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    uint32_t parentWinId = 300;
    parentWindow->property_->SetPersistentId(parentWinId);

    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("NotifyRebindAttachAfterParentChange03_Sub");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->windowSessionMap_["NotifyRebindAttachAfterParentChange03_Parent"] = {parentWinId, parentWindow};

    WindowAnchorInfo attachInfo;
    attachInfo.isAnchorEnabled_ = true;
    attachInfo.isAnchoredByAttach_ = true;
    attachInfo.isFromAttachOrDetach_ = true;
    attachInfo.attachOptions.isIntersectedWidthLimit = true;
    attachInfo.attachOptions.isIntersectedHeightLimit = true;
    window->property_->SetWindowAnchorInfo(attachInfo);

    WSError res = window->NotifyRebindAttachAfterParentChange(parentWinId);
    EXPECT_EQ(res, WSError::WS_OK);

    WindowAnchorInfo afterInfo = window->property_->GetWindowAnchorInfo();
    EXPECT_FALSE(afterInfo.isAnchorEnabled_);
    EXPECT_FALSE(afterInfo.isAnchoredByAttach_);
    EXPECT_TRUE(afterInfo.isFromAttachOrDetach_);

    window->windowSessionMap_.erase("NotifyRebindAttachAfterParentChange03_Parent");
}

/**
 * @tc.name: NotifyRebindAttachAfterParentChange04
 * @tc.desc: Attach binding + new parent not found in windowSessionMap_ → detach
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, NotifyRebindAttachAfterParentChange04, Function | SmallTest | Level2)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("NotifyRebindAttachAfterParentChange04");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;

    WindowAnchorInfo attachInfo;
    attachInfo.isAnchorEnabled_ = true;
    attachInfo.isAnchoredByAttach_ = true;
    attachInfo.isFromAttachOrDetach_ = true;
    window->property_->SetWindowAnchorInfo(attachInfo);

    WSError res = window->NotifyRebindAttachAfterParentChange(999);
    EXPECT_EQ(res, WSError::WS_OK);

    WindowAnchorInfo afterInfo = window->property_->GetWindowAnchorInfo();
    EXPECT_FALSE(afterInfo.isAnchorEnabled_);
    EXPECT_FALSE(afterInfo.isAnchoredByAttach_);
    EXPECT_TRUE(afterInfo.isFromAttachOrDetach_);
}

/**
 * @tc.name: NotifyRebindAttachAfterParentChange05
 * @tc.desc: RelativePosition binding + new parent is main window → re-attach
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, NotifyRebindAttachAfterParentChange05, Function | SmallTest | Level2)
{
    sptr<WindowOption> mainOpt = sptr<WindowOption>::MakeSptr();
    mainOpt->SetWindowName("NotifyRebindAttachAfterParentChange05_Main");
    sptr<WindowSceneSessionImpl> mainWindow = sptr<WindowSceneSessionImpl>::MakeSptr(mainOpt);
    mainWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    uint32_t mainWinId = 500;
    mainWindow->property_->SetPersistentId(mainWinId);

    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("NotifyRebindAttachAfterParentChange05_Sub");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    window->property_->SetPersistentId(501);
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->windowSessionMap_["NotifyRebindAttachAfterParentChange05_Main"] = {mainWinId, mainWindow};

    WindowAnchorInfo relPosInfo;
    relPosInfo.isAnchorEnabled_ = true;
    relPosInfo.isAnchoredByAttach_ = false;
    relPosInfo.isFromAttachOrDetach_ = false;
    window->property_->SetWindowAnchorInfo(relPosInfo);

    WSError res = window->NotifyRebindAttachAfterParentChange(mainWinId);
    EXPECT_EQ(res, WSError::WS_OK);

    window->windowSessionMap_.erase("NotifyRebindAttachAfterParentChange05_Main");
}

/**
 * @tc.name: NotifyRebindAttachAfterParentChange06
 * @tc.desc: RelativePosition binding + new parent is not main window → detach
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, NotifyRebindAttachAfterParentChange06, Function | SmallTest | Level2)
{
    sptr<WindowOption> parentOpt = sptr<WindowOption>::MakeSptr();
    parentOpt->SetWindowName("NotifyRebindAttachAfterParentChange06_Parent");
    sptr<WindowSceneSessionImpl> parentWindow = sptr<WindowSceneSessionImpl>::MakeSptr(parentOpt);
    parentWindow->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    uint32_t parentWinId = 600;
    parentWindow->property_->SetPersistentId(parentWinId);

    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("NotifyRebindAttachAfterParentChange06_Sub");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->SetWindowType(WindowType::WINDOW_TYPE_APP_SUB_WINDOW);
    SessionInfo sessionInfo = { "TestBundle", "TestModule", "TestAbility" };
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    window->windowSessionMap_["NotifyRebindAttachAfterParentChange06_Parent"] = {parentWinId, parentWindow};

    WindowAnchorInfo relPosInfo;
    relPosInfo.isAnchorEnabled_ = true;
    relPosInfo.isAnchoredByAttach_ = false;
    relPosInfo.isFromAttachOrDetach_ = false;
    window->property_->SetWindowAnchorInfo(relPosInfo);

    WSError res = window->NotifyRebindAttachAfterParentChange(parentWinId);
    EXPECT_EQ(res, WSError::WS_OK);

    WindowAnchorInfo afterInfo = window->property_->GetWindowAnchorInfo();
    EXPECT_FALSE(afterInfo.isAnchorEnabled_);
    EXPECT_FALSE(afterInfo.isAnchoredByAttach_);
    EXPECT_TRUE(afterInfo.isFromAttachOrDetach_);

    window->windowSessionMap_.erase("NotifyRebindAttachAfterParentChange06_Parent");
}

/**
 * @tc.name: UpdateDensityInner_ValueChangeReNotify01
 * @tc.desc: A density change that flips the system-bound clamps of a VP user changes the shared
 *           limits values, so UpdateDensityInner re-notifies attached windows with the new values
 *           even though the density snapshot stays invalid (0); ordinary recompute with unchanged
 *           values would send nothing.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateDensityInner_ValueChangeReNotify01, Function | SmallTest | Level2)
{
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("UpdateDensityInner_ValueChangeReNotify01");
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;
    SessionMocker& session = static_cast<SessionMocker&>(*(window->hostSession_));

    // VP user limits within the system bounds at display 2000x1000 / vpr 2.0
    WindowLimits userLimits = { 1000, 800, 400, 350, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    window->GetProperty()->SetUserWindowLimits(userLimits);
    window->userLimitsSet_ = true;
    // Stale shared limits recorded under an older, tighter system clamp
    WindowLimits staleShared = { 500, 400, 450, 360, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    window->GetProperty()->SetLimitsForAttachedWindows(staleShared);
    // Bound to an attached window
    WindowLimits attachedLimits = { 1200, 900, 300, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    window->GetProperty()->SetAttachedWindowLimits(1, attachedLimits);
    window->GetProperty()->SetAttachedLimitOptions(1, AttachLimitOptions{ true, true });
    auto displayMocker = SetUpWorkAreaDisplayMock();
    // The VP branch resolves the effective density through the DisplayInfo overload
    EXPECT_CALL(*window, GetVirtualPixelRatio(::testing::An<const sptr<DisplayInfo>&>()))
        .WillRepeatedly(::testing::Return(2.0f));
    EXPECT_CALL(*window, GetVirtualPixelRatio(
        ::testing::An<float&>(), ::testing::An<sptr<DisplayInfo>*>()))
        .WillRepeatedly(::testing::DoAll(::testing::SetArgReferee<0>(2.0f),
            ::testing::Return(WMError::WM_OK)));

    // The recompute flips the shared values while the snapshot stays invalid (0):
    // the re-notify is driven purely by the value change and fires exactly once
    WindowLimits notifiedLimits;
    EXPECT_CALL(session, NotifyAttachedWindowsLimitsChanged(::testing::_))
        .WillOnce(::testing::DoAll(::testing::SaveArg<0>(&notifiedLimits),
            ::testing::Return(WSError::WS_OK)));

    window->UpdateDensityInner(nullptr);

    EXPECT_EQ(notifiedLimits.pixelUnit_, PixelUnit::VP);
    EXPECT_FLOAT_EQ(notifiedLimits.vpRatio_, 0.0f);
    EXPECT_EQ(notifiedLimits.maxWidth_, 1000u);  // clamp no longer applies
    EXPECT_EQ(notifiedLimits.maxHeight_, 800u);
    EXPECT_EQ(notifiedLimits.minWidth_, 400u);
    EXPECT_EQ(notifiedLimits.minHeight_, 350u);
}

/**
 * @tc.name: GetVirtualPixelRatio_ProvidedInfo01
 * @tc.desc: A non-null displayInfo is used directly: no display fetch happens and the same
 *           instance is passed to the effective-density resolution.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, GetVirtualPixelRatio_ProvidedInfo01, Function | SmallTest | Level1)
{
    const auto originalConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("GetVirtualPixelRatio_ProvidedInfo01");
    auto displayMocker = SetUpWorkAreaDisplayMock();
    // The provided info must be used as-is: any display fetch is a failure.
    EXPECT_CALL(displayMocker->Mock(), GetDisplayInfo(::testing::_, ::testing::_)).Times(0);
    sptr<DisplayInfo> passed;
    EXPECT_CALL(*window, GetVirtualPixelRatio(::testing::An<const sptr<DisplayInfo>&>()))
        .WillOnce(::testing::DoAll(::testing::SaveArg<0>(&passed), ::testing::Return(2.0f)));

    sptr<DisplayInfo> provided = CreateWorkAreaTestDisplayInfo();
    float vpr = 1.0f;
    auto ret = window->CallRealGetVirtualPixelRatio(vpr, &provided);

    EXPECT_EQ(WMError::WM_OK, ret);
    EXPECT_FLOAT_EQ(2.0f, vpr);
    EXPECT_EQ(provided, passed); // resolved from the provided info, not a refetch

    WindowLimitsThreshold::SaveLimitsThresholdConfig(originalConfig);
}

/**
 * @tc.name: GetVirtualPixelRatio_FetchAndWriteBack01
 * @tc.desc: A null displayInfo with an out-parameter is resolved from the display manager and
 *           written back through the pointer.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, GetVirtualPixelRatio_FetchAndWriteBack01, Function | SmallTest | Level1)
{
    const auto originalConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("GetVirtualPixelRatio_FetchAndWriteBack01");
    auto displayMocker = SetUpWorkAreaDisplayMock();
    EXPECT_CALL(*window, GetVirtualPixelRatio(::testing::An<const sptr<DisplayInfo>&>()))
        .WillRepeatedly(::testing::Return(2.0f));

    float vpr = 1.0f;
    sptr<DisplayInfo> displayInfo; // null: triggers the fetch + write-back path
    auto ret = window->CallRealGetVirtualPixelRatio(vpr, &displayInfo);

    EXPECT_EQ(WMError::WM_OK, ret);
    EXPECT_FLOAT_EQ(2.0f, vpr);
    ASSERT_NE(nullptr, displayInfo); // written back by the resolution
    EXPECT_FLOAT_EQ(WORK_AREA_TEST_VPR, displayInfo->GetVirtualPixelRatio());

    WindowLimitsThreshold::SaveLimitsThresholdConfig(originalConfig);
}

/**
 * @tc.name: GetVirtualPixelRatio_NullOutParam01
 * @tc.desc: Without the optional out-parameter the display is still fetched and the resolution
 *           succeeds, keeping the plain single-argument behaviour.
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, GetVirtualPixelRatio_NullOutParam01, Function | SmallTest | Level1)
{
    const auto originalConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("GetVirtualPixelRatio_NullOutParam01");
    auto displayMocker = SetUpWorkAreaDisplayMock();
    EXPECT_CALL(*window, GetVirtualPixelRatio(::testing::An<const sptr<DisplayInfo>&>()))
        .WillRepeatedly(::testing::Return(2.0f));

    float vpr = 1.0f;
    auto ret = window->CallRealGetVirtualPixelRatio(vpr);

    EXPECT_EQ(WMError::WM_OK, ret);
    EXPECT_FLOAT_EQ(2.0f, vpr);

    WindowLimitsThreshold::SaveLimitsThresholdConfig(originalConfig);
}

/**
 * @tc.name: GetVirtualPixelRatio_FetchFail01
 * @tc.desc: When the display info cannot be resolved the call fails and the out-parameter is
 *           left untouched (stays null).
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, GetVirtualPixelRatio_FetchFail01, Function | SmallTest | Level1)
{
    const auto originalConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("GetVirtualPixelRatio_FetchFail01");
    auto displayMocker = SetUpWorkAreaDisplayMock();
    EXPECT_CALL(displayMocker->Mock(), GetDisplayInfo(::testing::_, ::testing::_))
        .WillRepeatedly(::testing::Return(nullptr));

    float vpr = 1.0f;
    sptr<DisplayInfo> displayInfo;
    auto ret = window->CallRealGetVirtualPixelRatio(vpr, &displayInfo);

    EXPECT_EQ(WMError::WM_ERROR_NULLPTR, ret);
    EXPECT_EQ(nullptr, displayInfo);

    WindowLimitsThreshold::SaveLimitsThresholdConfig(originalConfig);
}

/**
 * @tc.name: AdjustMinLimitsByWorkArea01
 * @tc.desc: Threshold disabled, whole path short-circuits without work area query
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, AdjustMinLimitsByWorkArea01, Function | SmallTest | Level1)
{
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("AdjustMinLimitsByWorkArea01");
    SaveWorkAreaThresholdConfig(false, WORK_AREA_TEST_PERCENTAGE);

    using DisplayMocker = SingletonMocker<DisplayManagerAdapter, MockDisplayManagerAdapter>;
    auto displayMocker = std::make_unique<DisplayMocker>();
    EXPECT_CALL(displayMocker->Mock(), GetDisplayInfo(_, _)).Times(0);
    EXPECT_CALL(displayMocker->Mock(), GetAvailableArea(_, _)).Times(0);

    WindowLimits newLimits = { 3840, 1920, 1800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    WindowLimits newLimitsVP = WindowLimits::DEFAULT_VP_LIMITS();
    EXPECT_FALSE(window->AdjustMinLimitsByWorkArea(newLimits, newLimitsVP, WORK_AREA_TEST_VPR));
    EXPECT_EQ(newLimits.minWidth_, 1800u);
    EXPECT_EQ(newLimits.minHeight_, 900u);
}

/**
 * @tc.name: AdjustMinLimitsByWorkArea02
 * @tc.desc: Invalid percentage (0 or 150), short-circuits like disabled
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, AdjustMinLimitsByWorkArea02, Function | SmallTest | Level1)
{
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("AdjustMinLimitsByWorkArea02");
    SaveWorkAreaThresholdConfig(true, 0);

    using DisplayMocker = SingletonMocker<DisplayManagerAdapter, MockDisplayManagerAdapter>;
    auto displayMocker = std::make_unique<DisplayMocker>();
    EXPECT_CALL(displayMocker->Mock(), GetAvailableArea(_, _)).Times(0);

    WindowLimits newLimits = { 3840, 1920, 1800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    WindowLimits newLimitsVP = WindowLimits::DEFAULT_VP_LIMITS();
    EXPECT_FALSE(window->AdjustMinLimitsByWorkArea(newLimits, newLimitsVP, WORK_AREA_TEST_VPR));
    EXPECT_EQ(newLimits.minWidth_, 1800u);

    // percentage >= 100 (ratio >= 1) is also invalid
    SaveWorkAreaThresholdConfig(true, 150);
    EXPECT_FALSE(window->AdjustMinLimitsByWorkArea(newLimits, newLimitsVP, WORK_AREA_TEST_VPR));
    EXPECT_EQ(newLimits.minWidth_, 1800u);
    EXPECT_EQ(newLimits.minHeight_, 900u);
}

/**
 * @tc.name: AdjustMinLimitsByWorkArea03
 * @tc.desc: Work area fetch failed, keep current behavior
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, AdjustMinLimitsByWorkArea03, Function | SmallTest | Level1)
{
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("AdjustMinLimitsByWorkArea03");

    using DisplayMocker = SingletonMocker<DisplayManagerAdapter, MockDisplayManagerAdapter>;
    auto displayMocker = std::make_unique<DisplayMocker>();
    EXPECT_CALL(displayMocker->Mock(), GetDisplayInfo(_, _))
        .WillRepeatedly(Return(CreateWorkAreaTestDisplayInfo()));
    EXPECT_CALL(displayMocker->Mock(), GetAvailableArea(_, _))
        .WillRepeatedly(Return(DMError::DM_ERROR_NULLPTR));

    WindowLimits newLimits = { 3840, 1920, 1800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    WindowLimits newLimitsVP = WindowLimits::DEFAULT_VP_LIMITS();
    EXPECT_FALSE(window->AdjustMinLimitsByWorkArea(newLimits, newLimitsVP, WORK_AREA_TEST_VPR));
    EXPECT_EQ(newLimits.minWidth_, 1800u);
    EXPECT_EQ(newLimits.minHeight_, 900u);
}

/**
 * @tc.name: AdjustMinLimitsByWorkArea04
 * @tc.desc: Min limits within caps, not triggered
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, AdjustMinLimitsByWorkArea04, Function | SmallTest | Level1)
{
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("AdjustMinLimitsByWorkArea04");
    auto displayMocker = SetUpWorkAreaDisplayMock();

    WindowLimits newLimits = { 3840, 1920, 1600, 800, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    WindowLimits newLimitsVP = WindowLimits::DEFAULT_VP_LIMITS();
    EXPECT_FALSE(window->AdjustMinLimitsByWorkArea(newLimits, newLimitsVP, WORK_AREA_TEST_VPR));
    EXPECT_EQ(newLimits.minWidth_, 1600u);
    EXPECT_EQ(newLimits.minHeight_, 800u);
}

/**
 * @tc.name: AdjustMinLimitsByWorkArea05
 * @tc.desc: Both min width and height over caps, capped independently with VP synced
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, AdjustMinLimitsByWorkArea05, Function | SmallTest | Level1)
{
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("AdjustMinLimitsByWorkArea05");
    auto displayMocker = SetUpWorkAreaDisplayMock();

    WindowLimits newLimits = { 3840, 1920, 1800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    WindowLimits newLimitsVP = WindowLimits::DEFAULT_VP_LIMITS();
    EXPECT_TRUE(window->AdjustMinLimitsByWorkArea(newLimits, newLimitsVP, WORK_AREA_TEST_VPR));
    EXPECT_EQ(newLimits.minWidth_, WORK_AREA_TEST_CAP_W);
    EXPECT_EQ(newLimits.minHeight_, WORK_AREA_TEST_CAP_H);
    EXPECT_EQ(newLimits.maxWidth_, 3840u);
    EXPECT_EQ(newLimits.maxHeight_, 1920u);
    EXPECT_EQ(newLimitsVP.minWidth_, 810u);  // round(1620 / 2.0)
    EXPECT_EQ(newLimitsVP.minHeight_, 405u); // round(810 / 2.0)
    EXPECT_EQ(newLimitsVP.maxWidth_, 1920u); // round(3840 / 2.0)
    EXPECT_EQ(newLimitsVP.maxHeight_, 960u); // round(1920 / 2.0)
}

/**
 * @tc.name: AdjustMinLimitsByWorkArea06
 * @tc.desc: Only min width over cap
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, AdjustMinLimitsByWorkArea06, Function | SmallTest | Level1)
{
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("AdjustMinLimitsByWorkArea06");
    auto displayMocker = SetUpWorkAreaDisplayMock();

    WindowLimits newLimits = { 3840, 1920, 1800, 500, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    WindowLimits newLimitsVP = WindowLimits::DEFAULT_VP_LIMITS();
    EXPECT_TRUE(window->AdjustMinLimitsByWorkArea(newLimits, newLimitsVP, WORK_AREA_TEST_VPR));
    EXPECT_EQ(newLimits.minWidth_, WORK_AREA_TEST_CAP_W);
    EXPECT_EQ(newLimits.minHeight_, 500u);
}

/**
 * @tc.name: AdjustMinLimitsByWorkArea07
 * @tc.desc: Only min height over cap
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, AdjustMinLimitsByWorkArea07, Function | SmallTest | Level1)
{
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("AdjustMinLimitsByWorkArea07");
    auto displayMocker = SetUpWorkAreaDisplayMock();

    WindowLimits newLimits = { 3840, 1920, 800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    WindowLimits newLimitsVP = WindowLimits::DEFAULT_VP_LIMITS();
    EXPECT_TRUE(window->AdjustMinLimitsByWorkArea(newLimits, newLimitsVP, WORK_AREA_TEST_VPR));
    EXPECT_EQ(newLimits.minWidth_, 800u);
    EXPECT_EQ(newLimits.minHeight_, WORK_AREA_TEST_CAP_H);
}

/**
 * @tc.name: AdjustMinLimitsByWorkArea08
 * @tc.desc: AspectRatio set, derive width from capped height within cap (rule 4.2)
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, AdjustMinLimitsByWorkArea08, Function | SmallTest | Level1)
{
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("AdjustMinLimitsByWorkArea08");
    window->GetProperty()->SetAspectRatio(1.5f);
    auto displayMocker = SetUpWorkAreaDisplayMock();

    WindowLimits newLimits = { 3840, 1920, 800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    WindowLimits newLimitsVP = WindowLimits::DEFAULT_VP_LIMITS();
    EXPECT_TRUE(window->AdjustMinLimitsByWorkArea(newLimits, newLimitsVP, WORK_AREA_TEST_VPR));
    // capped minH = 810, derived minW = ceil(810 * 1.5) = 1215 <= capW
    EXPECT_EQ(newLimits.minWidth_, 1215u);
    EXPECT_EQ(newLimits.minHeight_, WORK_AREA_TEST_CAP_H);
}

/**
 * @tc.name: AdjustMinLimitsByWorkArea09
 * @tc.desc: Derived width over cap, width capped then height derived back (rule 4.1)
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, AdjustMinLimitsByWorkArea09, Function | SmallTest | Level1)
{
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("AdjustMinLimitsByWorkArea09");
    window->GetProperty()->SetAspectRatio(2.5f);
    auto displayMocker = SetUpWorkAreaDisplayMock();

    WindowLimits newLimits = { 3840, 1920, 800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    WindowLimits newLimitsVP = WindowLimits::DEFAULT_VP_LIMITS();
    EXPECT_TRUE(window->AdjustMinLimitsByWorkArea(newLimits, newLimitsVP, WORK_AREA_TEST_VPR));
    // ceil(810 * 2.5) = 2025 > capW, so minW = 1620, minH = ceil(1620 / 2.5) = 648
    EXPECT_EQ(newLimits.minWidth_, WORK_AREA_TEST_CAP_W);
    EXPECT_EQ(newLimits.minHeight_, 648u);
}

/**
 * @tc.name: AdjustMinLimitsByWorkArea10
 * @tc.desc: AspectRatio not set, fallback to limits built-in minRatio_
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, AdjustMinLimitsByWorkArea10, Function | SmallTest | Level1)
{
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("AdjustMinLimitsByWorkArea10");
    auto displayMocker = SetUpWorkAreaDisplayMock();

    // aspectRatio unset (0.0), built-in minRatio_ = 0.9 as fallback
    WindowLimits newLimits = { 3840, 1920, 1800, 900, 3.0f, 0.9f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    WindowLimits newLimitsVP = WindowLimits::DEFAULT_VP_LIMITS();
    EXPECT_TRUE(window->AdjustMinLimitsByWorkArea(newLimits, newLimitsVP, WORK_AREA_TEST_VPR));
    // capped minH = 810, derived minW = ceil(810 * 0.9) = 729 <= capW
    EXPECT_EQ(newLimits.minWidth_, 729u);
    EXPECT_EQ(newLimits.minHeight_, WORK_AREA_TEST_CAP_H);
    EXPECT_EQ(newLimitsVP.minWidth_, 365u);  // round(729 / 2.0)
    EXPECT_EQ(newLimitsVP.minHeight_, 405u); // round(810 / 2.0)
}

/**
 * @tc.name: GetEffectiveAspectRatio01
 * @tc.desc: Set-interface value first, built-in minRatio_ as fallback
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, GetEffectiveAspectRatio01, Function | SmallTest | Level1)
{
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("GetEffectiveAspectRatio01");

    WindowLimits limits = { 3840, 1920, 1800, 900, 3.0f, 0.8f, 0.0f, PixelUnit::PX };
    // not set: fallback to limits minRatio_
    EXPECT_EQ(window->GetEffectiveAspectRatio(limits), 0.8f);
    // set via interface: takes priority
    window->GetProperty()->SetAspectRatio(1.25f);
    EXPECT_EQ(window->GetEffectiveAspectRatio(limits), 1.25f);
}

/**
 * @tc.name: CapMinLimitsByAspectRatio01
 * @tc.desc: Cap min limits by caps without aspect ratio (rule 1/2/3)
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CapMinLimitsByAspectRatio01, Function | SmallTest | Level1)
{
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("CapMinLimitsByAspectRatio01");

    // No aspect ratio: both min values capped independently
    WindowLimits limits = { 3840, 1920, 1800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    window->CapMinLimitsByAspectRatio(limits, WORK_AREA_TEST_CAP_W, WORK_AREA_TEST_CAP_H);
    EXPECT_EQ(limits.minWidth_, WORK_AREA_TEST_CAP_W);
    EXPECT_EQ(limits.minHeight_, WORK_AREA_TEST_CAP_H);
    EXPECT_EQ(limits.maxWidth_, 3840u);
    EXPECT_EQ(limits.maxHeight_, 1920u);
}

/**
 * @tc.name: CapMinLimitsByAspectRatio02
 * @tc.desc: Cap min limits by caps with aspect ratio (rule 4/4.1/4.2)
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, CapMinLimitsByAspectRatio02, Function | SmallTest | Level1)
{
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("CapMinLimitsByAspectRatio02");

    // Rule 4.2: derived width within cap
    window->GetProperty()->SetAspectRatio(1.5f);
    WindowLimits limits = { 3840, 1920, 800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    window->CapMinLimitsByAspectRatio(limits, WORK_AREA_TEST_CAP_W, WORK_AREA_TEST_CAP_H);
    EXPECT_EQ(limits.minWidth_, 1215u); // ceil(810 * 1.5)
    EXPECT_EQ(limits.minHeight_, WORK_AREA_TEST_CAP_H);

    // Rule 4.1: derived width over cap, cap takes priority
    window->GetProperty()->SetAspectRatio(2.5f);
    limits = { 3840, 1920, 800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    window->CapMinLimitsByAspectRatio(limits, WORK_AREA_TEST_CAP_W, WORK_AREA_TEST_CAP_H);
    EXPECT_EQ(limits.minWidth_, WORK_AREA_TEST_CAP_W);
    EXPECT_EQ(limits.minHeight_, 648u); // ceil(1620 / 2.5)
}

/**
 * @tc.name: UpdateWindowSizeLimits_WorkArea01
 * @tc.desc: Funnel integration: oversized user min limits capped by work area rule
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateWindowSizeLimits_WorkArea01, Function | SmallTest | Level1)
{
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("UpdateWindowSizeLimits_WorkArea01");
    window->userLimitsSet_ = true;
    window->forceLimits_ = false;
    WindowLimits userLimits = { 3000, 2000, 1800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    window->GetProperty()->SetUserWindowLimits(userLimits);
    auto displayMocker = SetUpWorkAreaDisplayMock();
    EXPECT_CALL(*window, GetVirtualPixelRatio(::testing::An<const sptr<DisplayInfo>&>()))
        .WillRepeatedly(Return(2.0f));

    window->isMinLimitsAdjusted_ = false;
    window->UpdateWindowSizeLimits();

    WindowLimits result = window->GetProperty()->GetWindowLimits();
    EXPECT_EQ(result.minWidth_, WORK_AREA_TEST_CAP_W);
    EXPECT_EQ(result.minHeight_, WORK_AREA_TEST_CAP_H);
    WindowLimits resultVP = window->GetProperty()->GetWindowLimitsVP();
    EXPECT_EQ(resultVP.minWidth_, 810u);
    EXPECT_EQ(resultVP.minHeight_, 405u);
    EXPECT_EQ(true, window->isMinLimitsAdjusted_.load());
}

/**
 * @tc.name: UpdateWindowSizeLimits_WorkArea02
 * @tc.desc: Funnel integration: threshold disabled, behavior identical to mainline
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateWindowSizeLimits_WorkArea02, Function | SmallTest | Level1)
{
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("UpdateWindowSizeLimits_WorkArea02");
    SaveWorkAreaThresholdConfig(false, WORK_AREA_TEST_PERCENTAGE);
    window->userLimitsSet_ = true;
    window->forceLimits_ = false;
    WindowLimits userLimits = { 3000, 2000, 1800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    window->GetProperty()->SetUserWindowLimits(userLimits);
    auto displayMocker = SetUpWorkAreaDisplayMock();
    EXPECT_CALL(*window, GetVirtualPixelRatio(::testing::An<const sptr<DisplayInfo>&>()))
        .WillRepeatedly(Return(2.0f));

    window->isMinLimitsAdjusted_ = false;
    window->UpdateWindowSizeLimits();

    WindowLimits result = window->GetProperty()->GetWindowLimits();
    EXPECT_EQ(result.minWidth_, 1800u);
    EXPECT_EQ(result.minHeight_, 900u);
    EXPECT_EQ(false, window->isMinLimitsAdjusted_.load());
}

/**
 * @tc.name: UpdateDensityInner_PXWorkArea01
 * @tc.desc: PX user limits capped by work area rule in UpdateDensityInner else branch
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateDensityInner_PXWorkArea01, Function | SmallTest | Level2)
{
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("UpdateDensityInner_PXWorkArea01");
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;

    // PX user limits with oversized min values (1800x900 over caps)
    WindowLimits userLimits = { 3840, 1920, 1800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    window->GetProperty()->SetUserWindowLimits(userLimits);
    window->GetProperty()->SetWindowLimits(userLimits);
    auto displayMocker = SetUpWorkAreaDisplayMock();
    EXPECT_CALL(*window, GetVirtualPixelRatio(
        ::testing::An<float&>(), ::testing::An<sptr<DisplayInfo>*>()))
        .WillRepeatedly(::testing::DoAll(::testing::SetArgReferee<0>(2.0f),
            ::testing::Return(WMError::WM_OK)));

    // Call UpdateDensityInner to trigger PX branch with work area capping
    window->UpdateDensityInner(nullptr);

    WindowLimits resultPx = window->GetProperty()->GetWindowLimits();
    WindowLimits resultVp = window->GetProperty()->GetWindowLimitsVP();
    EXPECT_EQ(resultPx.minWidth_, WORK_AREA_TEST_CAP_W);
    EXPECT_EQ(resultPx.minHeight_, WORK_AREA_TEST_CAP_H);
    EXPECT_EQ(resultPx.maxWidth_, 3840u);
    EXPECT_EQ(resultPx.maxHeight_, 1920u);
    EXPECT_EQ(resultVp.minWidth_, 810u);  // round(1620 / 2.0)
    EXPECT_EQ(resultVp.minHeight_, 405u); // round(810 / 2.0)
    EXPECT_EQ(true, window->isMinLimitsAdjusted_.load());
}

/**
 * @tc.name: UpdateDensityInner_PXWorkArea02
 * @tc.desc: PX user with work area capping before attached intersection, baseline refreshed
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, UpdateDensityInner_PXWorkArea02, Function | SmallTest | Level2)
{
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("UpdateDensityInner_PXWorkArea02");
    window->windowSystemConfig_.freeMultiWindowEnable_ = true;
    window->windowSystemConfig_.freeMultiWindowSupport_ = true;

    // PX user limits with oversized min values
    WindowLimits userLimits = { 3840, 1920, 1800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    window->GetProperty()->SetUserWindowLimits(userLimits);
    // Attached scenario takes limits from the attached baseline, preset it with the oversized values
    window->GetProperty()->SetLimitsForAttachedWindows(userLimits);
    // Set up intersected attach with tighter max limits
    WindowLimits attachedLimits = { 2000, 1500, 300, 400, 0.0f, 0.0f, 2.0f, PixelUnit::PX };
    window->GetProperty()->SetAttachedWindowLimits(1, attachedLimits);
    window->GetProperty()->SetAttachedLimitOptions(1, AttachLimitOptions{ true, true });
    auto displayMocker = SetUpWorkAreaDisplayMock();
    EXPECT_CALL(*window, GetVirtualPixelRatio(
        ::testing::An<float&>(), ::testing::An<sptr<DisplayInfo>*>()))
        .WillRepeatedly(::testing::DoAll(::testing::SetArgReferee<0>(2.0f),
            ::testing::Return(WMError::WM_OK)));

    window->UpdateDensityInner(nullptr);

    // Capped min (1620x810) then intersected with attached max (2000x1500)
    WindowLimits resultPx = window->GetProperty()->GetWindowLimits();
    EXPECT_EQ(resultPx.minWidth_, WORK_AREA_TEST_CAP_W);
    EXPECT_EQ(resultPx.minHeight_, WORK_AREA_TEST_CAP_H);
    EXPECT_EQ(resultPx.maxWidth_, 2000u);
    EXPECT_EQ(resultPx.maxHeight_, 1500u);
    // Attached baseline refreshed with the final result
    WindowLimits baseline = window->GetProperty()->GetLimitsForAttachedWindows();
}

/**
 * @tc.name: IsExceedingWorkAreaCap01
 * @tc.desc: Threshold disabled or null display, no refresh needed
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, IsExceedingWorkAreaCap01, Function | SmallTest | Level1)
{
    const auto originalConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("IsExceedingWorkAreaCap01");
    SaveWorkAreaThresholdConfig(false, WORK_AREA_TEST_PERCENTAGE);
    auto displayMocker = SetUpWorkAreaDisplayMock();
    auto display = SingletonContainer::Get<DisplayManager>().GetDisplayById(0);

    // Disabled: false regardless of limits
    WindowLimits limits = { 3840, 1920, 1800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    window->GetProperty()->SetWindowLimits(limits);
    EXPECT_FALSE(window->IsExceedingWorkAreaCap(display));
    // Null display: false
    SaveWorkAreaThresholdConfig(true, WORK_AREA_TEST_PERCENTAGE);
    EXPECT_FALSE(window->IsExceedingWorkAreaCap(nullptr));

    WindowLimitsThreshold::SaveLimitsThresholdConfig(originalConfig);
}

/**
 * @tc.name: IsExceedingWorkAreaCap02
 * @tc.desc: Exceeds caps returns true, within caps returns false
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, IsExceedingWorkAreaCap02, Function | SmallTest | Level1)
{
    const auto originalConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("IsExceedingWorkAreaCap02");
    auto displayMocker = SetUpWorkAreaDisplayMock();
    auto display = SingletonContainer::Get<DisplayManager>().GetDisplayById(0);

    // min 1800x900 exceeds caps 1620x810
    WindowLimits overLimits = { 3840, 1920, 1800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    window->GetProperty()->SetWindowLimits(overLimits);
    EXPECT_TRUE(window->IsExceedingWorkAreaCap(display));

    // min 1600x800 within caps
    WindowLimits inLimits = { 3840, 1920, 1600, 800, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    window->GetProperty()->SetWindowLimits(inLimits);
    EXPECT_FALSE(window->IsExceedingWorkAreaCap(display));

    // only width exceeds
    WindowLimits widthOver = { 3840, 1920, 1700, 800, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    window->GetProperty()->SetWindowLimits(widthOver);
    EXPECT_TRUE(window->IsExceedingWorkAreaCap(display));

    WindowLimitsThreshold::SaveLimitsThresholdConfig(originalConfig);
}

/**
 * @tc.name: IsExceedingWorkAreaCap03
 * @tc.desc: Work area fetch failed returns false
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, IsExceedingWorkAreaCap03, Function | SmallTest | Level1)
{
    const auto originalConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("IsExceedingWorkAreaCap03");

    using DisplayMocker = SingletonMocker<DisplayManagerAdapter, MockDisplayManagerAdapter>;
    auto displayMocker = std::make_unique<DisplayMocker>();
    EXPECT_CALL(displayMocker->Mock(), GetDisplayInfo(_, _))
        .WillRepeatedly(Return(CreateWorkAreaTestDisplayInfo()));
    EXPECT_CALL(displayMocker->Mock(), GetAvailableArea(_, _))
        .WillRepeatedly(Return(DMError::DM_ERROR_NULLPTR));

    auto display = SingletonContainer::Get<DisplayManager>().GetDisplayById(0);
    WindowLimits overLimits = { 3840, 1920, 1800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    window->GetProperty()->SetWindowLimits(overLimits);
    EXPECT_FALSE(window->IsExceedingWorkAreaCap(display));

    WindowLimitsThreshold::SaveLimitsThresholdConfig(originalConfig);
}

/**
 * @tc.name: RefreshLimitsOnGeometryChange01
 * @tc.desc: Threshold disabled, returns false without touching records
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, RefreshLimitsOnGeometryChange01, Function | SmallTest | Level1)
{
    const auto originalConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("RefreshLimitsOnGeometryChange01");
    SaveWorkAreaThresholdConfig(false, WORK_AREA_TEST_PERCENTAGE);
    auto displayMocker = SetUpWorkAreaDisplayMock();

    // Records keep initial values (0): disabled path returns false before any detection
    EXPECT_FALSE(window->RefreshLimitsOnGeometryChange());
    EXPECT_EQ(window->lastDisplayWidth_, 0u);
    EXPECT_EQ(window->lastDisplayHeight_, 0u);

    WindowLimitsThreshold::SaveLimitsThresholdConfig(originalConfig);
}

/**
 * @tc.name: RefreshLimitsOnGeometryChange02
 * @tc.desc: Geometry unchanged, returns false without refresh
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, RefreshLimitsOnGeometryChange02, Function | SmallTest | Level1)
{
    const auto originalConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("RefreshLimitsOnGeometryChange02");
    auto displayMocker = SetUpWorkAreaDisplayMock();

    // Records preset to the actual geometry (2000x1000, ROTATION_0): no change
    window->lastDisplayWidth_ = 2000;
    window->lastDisplayHeight_ = 1000;
    window->lastDisplayRotation_ = Rotation::ROTATION_0;
    EXPECT_FALSE(window->RefreshLimitsOnGeometryChange());

    WindowLimitsThreshold::SaveLimitsThresholdConfig(originalConfig);
}

/**
 * @tc.name: RefreshLimitsOnGeometryChange03
 * @tc.desc: Geometry changed and limits exceed new caps, returns true and updates records
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, RefreshLimitsOnGeometryChange03, Function | SmallTest | Level1)
{
    const auto originalConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("RefreshLimitsOnGeometryChange03");
    auto displayMocker = SetUpWorkAreaDisplayMock();

    // Records preset to landscape (1000x2000), actual mock display is portrait 2000x1000: changed
    window->lastDisplayWidth_ = 1000;
    window->lastDisplayHeight_ = 2000;
    window->lastDisplayRotation_ = Rotation::ROTATION_0;
    // Limits exceed caps 1620x810
    WindowLimits overLimits = { 3840, 1920, 1800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    window->GetProperty()->SetWindowLimits(overLimits);

    EXPECT_TRUE(window->RefreshLimitsOnGeometryChange());
    // Records updated to the actual geometry
    EXPECT_EQ(window->lastDisplayWidth_, 2000u);
    EXPECT_EQ(window->lastDisplayHeight_, 1000u);
    // Second call: geometry unchanged now, no refresh needed (dedup)
    EXPECT_FALSE(window->RefreshLimitsOnGeometryChange());

    WindowLimitsThreshold::SaveLimitsThresholdConfig(originalConfig);
}

/**
 * @tc.name: RefreshLimitsOnGeometryChange04
 * @tc.desc: Geometry changed but limits within caps, returns false while records still update
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, RefreshLimitsOnGeometryChange04, Function | SmallTest | Level1)
{
    const auto originalConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("RefreshLimitsOnGeometryChange04");
    auto displayMocker = SetUpWorkAreaDisplayMock();

    window->lastDisplayWidth_ = 1000;
    window->lastDisplayHeight_ = 2000;
    window->lastDisplayRotation_ = Rotation::ROTATION_90;
    // Limits within caps
    WindowLimits inLimits = { 3840, 1920, 1600, 800, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    window->GetProperty()->SetWindowLimits(inLimits);

    // No refresh needed (within caps), but the change is absorbed into records
    EXPECT_FALSE(window->RefreshLimitsOnGeometryChange());
    EXPECT_EQ(window->lastDisplayWidth_, 2000u);
    EXPECT_EQ(window->lastDisplayHeight_, 1000u);
    EXPECT_EQ(window->lastDisplayRotation_, Rotation::ROTATION_0);

    WindowLimitsThreshold::SaveLimitsThresholdConfig(originalConfig);
}

/**
 * @tc.name: RecalcPxLimitsOnDensity01
 * @tc.desc: vpr fetch failed, limits keep unchanged
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, RecalcPxLimitsOnDensity01, Function | SmallTest | Level1)
{
    const auto originalConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("RecalcPxLimitsOnDensity01");
    auto displayMocker = SetUpWorkAreaDisplayMock();

    WindowLimits limits = { 3840, 1920, 1800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    window->GetProperty()->SetWindowLimits(limits);
    EXPECT_CALL(*window, GetVirtualPixelRatio(
        ::testing::An<float&>(), ::testing::An<sptr<DisplayInfo>*>()))
        .WillOnce(::testing::Return(WMError::WM_ERROR_NULLPTR));

    window->RecalcPxLimitsOnDensity(nullptr);

    // vpr failed: early return, stored limits unchanged
    WindowLimits result = window->GetProperty()->GetWindowLimits();
    EXPECT_EQ(result.minWidth_, 1800u);
    EXPECT_EQ(result.minHeight_, 900u);
    EXPECT_EQ(false, window->isMinLimitsAdjusted_.load());

    WindowLimitsThreshold::SaveLimitsThresholdConfig(originalConfig);
}

/**
 * @tc.name: RecalcPxLimitsOnDensity02
 * @tc.desc: Oversized PX min capped by work area rule, VP view refreshed
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, RecalcPxLimitsOnDensity02, Function | SmallTest | Level1)
{
    const auto originalConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("RecalcPxLimitsOnDensity02");
    auto displayMocker = SetUpWorkAreaDisplayMock();

    WindowLimits limits = { 3840, 1920, 1800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    window->GetProperty()->SetWindowLimits(limits);
    EXPECT_CALL(*window, GetVirtualPixelRatio(
        ::testing::An<float&>(), ::testing::An<sptr<DisplayInfo>*>()))
        .WillOnce(::testing::DoAll(::testing::SetArgReferee<0>(2.0f), ::testing::Return(WMError::WM_OK)));

    window->RecalcPxLimitsOnDensity(nullptr);

    WindowLimits resultPx = window->GetProperty()->GetWindowLimits();
    WindowLimits resultVp = window->GetProperty()->GetWindowLimitsVP();
    EXPECT_EQ(resultPx.minWidth_, WORK_AREA_TEST_CAP_W);
    EXPECT_EQ(resultPx.minHeight_, WORK_AREA_TEST_CAP_H);
    EXPECT_EQ(resultVp.minWidth_, 810u);  // round(1620 / 2.0)
    EXPECT_EQ(resultVp.minHeight_, 405u); // round(810 / 2.0)
    EXPECT_EQ(true, window->isMinLimitsAdjusted_.load());

    WindowLimitsThreshold::SaveLimitsThresholdConfig(originalConfig);
}

/**
 * @tc.name: RecalcPxLimitsOnDensityDpi001
 * @tc.desc: dpi force scale enabled, effective vpr is overridden to windowStartDensity
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, RecalcPxLimitsOnDensityDpi001, Function | SmallTest | Level1)
{
    const auto originalConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("RecalcPxLimitsOnDensityDpi001");
    auto displayMocker = SetUpWorkAreaDisplayMock();
 
    WindowLimits limits = { 3840, 1920, 1800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    window->GetProperty()->SetWindowLimits(limits);
    window->isDpiForceScale_ = true;
    window->windowStartDensity_ = 4.0f;
    EXPECT_CALL(*window, GetVirtualPixelRatio(
        ::testing::An<float&>(), ::testing::An<sptr<DisplayInfo>*>()))
        .WillOnce(::testing::DoAll(::testing::SetArgReferee<0>(2.0f), ::testing::Return(WMError::WM_OK)));
 
    window->RecalcPxLimitsOnDensity(nullptr);
 
    // vpr is overridden to windowStartDensity (4.0) instead of the fetched 2.0.
    EXPECT_FLOAT_EQ(window->GetProperty()->GetLastLimitsVpr(), 4.0f);
    WindowLimits resultPx = window->GetProperty()->GetWindowLimits();
    WindowLimits resultVp = window->GetProperty()->GetWindowLimitsVP();
    EXPECT_FLOAT_EQ(resultPx.vpRatio_, 4.0f);
    EXPECT_FLOAT_EQ(resultVp.vpRatio_, 4.0f);
 
    WindowLimitsThreshold::SaveLimitsThresholdConfig(originalConfig);
}
 
/**
 * @tc.name: RecalcPxLimitsOnDensityDpi002
 * @tc.desc: dpi force scale disabled, effective vpr keeps the fetched value
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplLayoutTest, RecalcPxLimitsOnDensityDpi002, Function | SmallTest | Level1)
{
    const auto originalConfig = WindowLimitsThreshold::LoadLimitsThresholdConfig();
    sptr<MockWindowSceneSessionImpl> window = CreateWorkAreaTestWindow("RecalcPxLimitsOnDensityDpi002");
    auto displayMocker = SetUpWorkAreaDisplayMock();
 
    WindowLimits limits = { 3840, 1920, 1800, 900, 0.0f, 0.0f, WORK_AREA_TEST_VPR, PixelUnit::PX };
    window->GetProperty()->SetWindowLimits(limits);
    window->isDpiForceScale_ = false;
    window->windowStartDensity_ = 4.0f;
    EXPECT_CALL(*window, GetVirtualPixelRatio(
        ::testing::An<float&>(), ::testing::An<sptr<DisplayInfo>*>()))
        .WillOnce(::testing::DoAll(::testing::SetArgReferee<0>(2.0f), ::testing::Return(WMError::WM_OK)));
 
    window->RecalcPxLimitsOnDensity(nullptr);
 
    // vpr keeps the fetched 2.0 when dpi force scale is disabled.
    EXPECT_FLOAT_EQ(window->GetProperty()->GetLastLimitsVpr(), 2.0f);
    WindowLimits resultPx = window->GetProperty()->GetWindowLimits();
    WindowLimits resultVp = window->GetProperty()->GetWindowLimitsVP();
    EXPECT_FLOAT_EQ(resultPx.vpRatio_, 2.0f);
    EXPECT_FLOAT_EQ(resultVp.vpRatio_, 2.0f);
 
    WindowLimitsThreshold::SaveLimitsThresholdConfig(originalConfig);
}
} // namespace
} // namespace Rosen
} // namespace OHOS
