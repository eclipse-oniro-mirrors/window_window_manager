/*
 * Copyright (c) 2026-2026 Huawei Device Co., Ltd.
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

#include <gmock/gmock.h>
#include "ability_context_impl.h"
#include "float_view_controller.h"
#include "float_window_manager.h"
#include "native_engine/native_engine.h"
#include "window.h"
#include "wm_common.h"
#include "float_view_manager.h"
#include "window_session_impl.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {

class MockWindow : public Window {
public:
    WindowState state_ = WindowState::STATE_INITIAL;
    const uint32_t mockWindowId_ = 101;
    MockWindow() {};
    ~MockWindow() {};
    MOCK_METHOD5(Show, WMError(uint32_t reason, bool withAnimation, bool withFocus,
        int32_t requestId, int32_t scbRequestId));
    MOCK_METHOD2(Destroy, WMError(uint32_t reason, bool isFromInnerkits));
    MOCK_METHOD0(NotifyPrepareCloseFloatView, void());
    MOCK_METHOD1(UpdateFloatView, WMError(const FloatViewTemplateInfo& fvTemplateInfo));
    MOCK_METHOD1(RestoreFloatViewMainWindow, WMError(const std::shared_ptr<AAFwk::WantParams>& wantParams));
    MOCK_METHOD6(NapiSetUIContent, WMError(const std::string& contentUrl, napi_env env, napi_value storage,
        BackupAndRestoreType type, sptr<IRemoteObject> token, AppExecFwk::Ability* ability));
    MOCK_METHOD6(AniSetUIContent, WMError(const std::string& contentUrl, ani_env* env, ani_object storage,
        BackupAndRestoreType type, sptr<IRemoteObject> token, AppExecFwk::Ability* ability));
    MOCK_METHOD6(NapiSetUIContentByName, WMError(const std::string& contentName, napi_env env, napi_value storage,
        BackupAndRestoreType type, sptr<IRemoteObject> token, AppExecFwk::Ability* ability));
    MOCK_METHOD1(RegisterLifeCycleListener, WMError(const sptr<IWindowLifeCycle>& listener));
    MOCK_METHOD1(UnregisterLifeCycleListener, WMError(const sptr<IWindowLifeCycle>& listener));

    uint32_t GetWindowId() const override
    {
        return mockWindowId_;
    }

    void SetWindowState(const WindowState& state)
    {
        state_ = state;
    }

    WindowState GetWindowState() const override
    {
        return state_;
    }
};

class MockStateChangeListener : public IFvStateChangeObserver {
public:
    void OnStateChange(const FloatViewState& state, const std::string& stopReason) override
    {
        return;
    }
};

class MockRectChangeListener : public IFvRectChangeObserver {
public:
    void OnRectangleChange(const Rect& rect, double scale, const std::string& reason) override
    {
        return;
    }
};

class MockLimitsChangeListener : public IFvLimitsChangeObserver {
public:
    uint32_t maxHeight_  = 0;
    void OnLimitsChange(const FloatViewLimits& limits) override
    {
        maxHeight_ = limits.maxHeight_;
        return;
    }
};

class FloatViewControllerTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;

    sptr<FloatViewController> fvController_;
    sptr<FvOption> option_;
    sptr<MockWindow> mw_;
};

void FloatViewControllerTest::SetUpTestCase()
{
}

void FloatViewControllerTest::TearDownTestCase()
{
}

void FloatViewControllerTest::SetUp()
{
    mw_ = sptr<MockWindow>::MakeSptr();
    ASSERT_NE(nullptr, mw_);
    option_ = sptr<FvOption>::MakeSptr();
    ASSERT_NE(nullptr, option_);
    fvController_ = sptr<FloatViewController>::MakeSptr(*option_, static_cast<napi_env>(nullptr));
    ASSERT_NE(nullptr, fvController_);
}

void FloatViewControllerTest::TearDown()
{
    fvController_ = nullptr;
    option_ = nullptr;
    mw_ = nullptr;
    WindowSessionImpl::windowSessionMap_.clear();
}

namespace {
/**
 * @tc.name: ChangeState
 * @tc.desc: ChangeState with all valid states
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, ChangeState, TestSize.Level1)
{
    FvWindowState state = fvController_->GetCurState();
    EXPECT_EQ(FvWindowState::FV_STATE_UNDEFINED, state);
    auto listener = sptr<MockStateChangeListener>::MakeSptr();
    fvController_->stateChangeObservers_.push_back(nullptr);
    fvController_->stateChangeObservers_.push_back(listener);
    fvController_->ChangeState(FvWindowState::FV_STATE_STARTED);
    EXPECT_EQ(FvWindowState::FV_STATE_STARTED, fvController_->GetCurState());
    fvController_->ChangeState(FvWindowState::FV_STATE_STOPPED);
    EXPECT_EQ(FvWindowState::FV_STATE_STOPPED, fvController_->GetCurState());
    fvController_->ChangeState(FvWindowState::FV_STATE_STARTING);
    EXPECT_EQ(FvWindowState::FV_STATE_STARTING, fvController_->GetCurState());
    fvController_->ChangeState(FvWindowState::FV_STATE_IN_SIDEBAR);
    EXPECT_EQ(FvWindowState::FV_STATE_IN_SIDEBAR, fvController_->GetCurState());
    fvController_->ChangeState(FvWindowState::FV_STATE_IN_FLOATING_BALL);
    EXPECT_EQ(FvWindowState::FV_STATE_IN_FLOATING_BALL, fvController_->GetCurState());
}

/**
 * @tc.name: IsStateWithWindow
 * @tc.desc: IsStateWithWindow
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, IsStateWithWindow, TestSize.Level1)
{
    EXPECT_TRUE(fvController_->IsStateWithWindow(FvWindowState::FV_STATE_STARTED));
    EXPECT_TRUE(fvController_->IsStateWithWindow(FvWindowState::FV_STATE_HIDDEN));
    EXPECT_TRUE(fvController_->IsStateWithWindow(FvWindowState::FV_STATE_IN_SIDEBAR));
    EXPECT_TRUE(fvController_->IsStateWithWindow(FvWindowState::FV_STATE_IN_FLOATING_BALL));
    EXPECT_FALSE(fvController_->IsStateWithWindow(FvWindowState::FV_STATE_UNDEFINED));
    EXPECT_FALSE(fvController_->IsStateWithWindow(FvWindowState::FV_STATE_STOPPED));
}

/**
 * @tc.name: SetBindState
 * @tc.desc: SetBindState
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, SetBindState, TestSize.Level1)
{
    fvController_->SetBindState(true);
    EXPECT_TRUE(fvController_->IsBind());
    fvController_->SetBindState(false);
    EXPECT_FALSE(fvController_->IsBind());
}

/**
 * @tc.name: StartFloatView
 * @tc.desc: StartFloatView with various states
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, StartFloatView, TestSize.Level1)
{
    fvController_->SetBindState(true);
    EXPECT_NE(WMError::WM_OK, fvController_->StartFloatView().errCode);
    fvController_->UpdateMainWindow(nullptr);
    EXPECT_EQ(fvController_->mainWindow_, nullptr);

    fvController_->SetBindState(false);
    fvController_->UpdateMainWindow(mw_);
    EXPECT_NE(WMError::WM_OK, fvController_->StartFloatView().errCode);
}

/**
 * @tc.name: StartFloatViewSingle
 * @tc.desc: StartFloatViewSingle with various scenarios
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, StartFloatViewSingle, TestSize.Level1)
{
    fvController_->ChangeState(FvWindowState::FV_STATE_STARTING);
    EXPECT_EQ(WMError::WM_ERROR_FV_REPEAT_OPERATION, fvController_->StartFloatViewSingle().errCode);

    fvController_->ChangeState(FvWindowState::FV_STATE_STARTED);
    EXPECT_EQ(WMError::WM_ERROR_FV_REPEAT_OPERATION, fvController_->StartFloatViewSingle().errCode);

    fvController_->ChangeState(FvWindowState::FV_STATE_STOPPING);
    EXPECT_EQ(WMError::WM_ERROR_FV_INVALID_STATE, fvController_->StartFloatViewSingle().errCode);

    auto otherController = sptr<FloatViewController>::MakeSptr(*option_, static_cast<napi_env>(nullptr));
    FloatViewManager::SetActiveController(otherController);
    EXPECT_EQ(WMError::WM_ERROR_FV_START_FAILED, fvController_->StartFloatViewSingle().errCode);
    FloatViewManager::SetActiveController(fvController_);
    EXPECT_EQ(WMError::WM_ERROR_FV_INVALID_STATE, fvController_->StartFloatViewSingle().errCode);
    fvController_->UpdateMainWindow(mw_);
    EXPECT_NE(WMError::WM_OK, fvController_->StartFloatViewSingle(false).errCode);
    EXPECT_NE(WMError::WM_OK, fvController_->StartFloatViewSingle(true).errCode);
}

/**
 * @tc.name: CreateFloatViewWindow
 * @tc.desc: Test CreateFloatViewWindow with various scenarios
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, CreateFloatViewWindow, TestSize.Level1)
{
    void* invalidContext = nullptr;
    option_->SetContext(invalidContext);
    fvController_ = sptr<FloatViewController>::MakeSptr(*option_, static_cast<napi_env>(nullptr));
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, fvController_->CreateFloatViewWindow().errCode);

    fvController_->UpdateMainWindow(mw_);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, fvController_->CreateFloatViewWindow().errCode);

    WindowSessionImpl::windowSessionMap_.clear();
    sptr<WindowOption> windowOption = sptr<WindowOption>::MakeSptr();
    windowOption->SetWindowName("IsAnyWindowMatchState");
    sptr<WindowSessionImpl> windowSession = sptr<WindowSessionImpl>::MakeSptr(windowOption);
    WindowSessionImpl::windowSessionMap_.insert(std::make_pair("test",
        std::pair<uint64_t, sptr<WindowSessionImpl>>(1, windowSession)));
    windowSession->state_ = WindowState::STATE_SHOWN;

    std::shared_ptr<AbilityRuntime::Context> context = std::make_shared<AbilityRuntime::AbilityContextImpl>();
    fvController_->option_.contextPtr_ = &context;
    EXPECT_EQ(WMError::WM_ERROR_FV_START_FAILED, fvController_->CreateFloatViewWindow().errCode);

    mw_->SetWindowState(WindowState::STATE_SHOWN);
    fvController_->SetBindState(true);
    FloatWindowManager::pipCnt_ = 1;
    EXPECT_EQ(WMError::WM_ERROR_FLOAT_CONFLICT_WITH_OTHERS, fvController_->CreateFloatViewWindow().errCode);
    fvController_->SetBindState(false);

    Rect rect {0, 0, 100, 100};
    fvController_->option_.SetRect(rect);
    EXPECT_NE(WMError::WM_OK, fvController_->CreateFloatViewWindow().errCode);
    FloatWindowManager::pipCnt_ = 0;
}

/**
 * @tc.name: StopFloatViewFromClient
 * @tc.desc: StopFloatViewFromClient with various states
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, StopFloatViewFromClient, TestSize.Level1)
{
    fvController_->SetBindState(true);
    EXPECT_NE(WMError::WM_OK, fvController_->StopFloatViewFromClient().errCode);

    fvController_->SetBindState(false);
    fvController_->ChangeState(FvWindowState::FV_STATE_STARTED);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, fvController_->StopFloatViewFromClient().errCode);
}

/**
 * @tc.name: StopFloatViewFromClientSingle
 * @tc.desc: StopFloatViewFromClientSingle with various states
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, StopFloatViewFromClientSingle, TestSize.Level1)
{
    fvController_->ChangeState(FvWindowState::FV_STATE_STOPPED);
    EXPECT_EQ(WMError::WM_ERROR_FV_REPEAT_OPERATION, fvController_->StopFloatViewFromClientSingle().errCode);

    fvController_->ChangeState(FvWindowState::FV_STATE_STOPPING);
    EXPECT_EQ(WMError::WM_ERROR_FV_REPEAT_OPERATION, fvController_->StopFloatViewFromClientSingle().errCode);

    fvController_->ChangeState(FvWindowState::FV_STATE_UNDEFINED);
    EXPECT_EQ(WMError::WM_ERROR_FV_INVALID_STATE, fvController_->StopFloatViewFromClientSingle().errCode);

    fvController_->ChangeState(FvWindowState::FV_STATE_STARTING);
    EXPECT_EQ(WMError::WM_ERROR_FV_INVALID_STATE, fvController_->StopFloatViewFromClientSingle().errCode);

    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, fvController_->StopFloatViewFromClientSingle(true).errCode);

    fvController_->ChangeState(FvWindowState::FV_STATE_STARTED);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, fvController_->StopFloatViewFromClientSingle().errCode);

    fvController_->window_ = mw_;
    EXPECT_EQ(WMError::WM_OK, fvController_->StopFloatViewFromClientSingle().errCode);
}

/**
 * @tc.name: StopFloatView
 * @tc.desc: StopFloatView with various states
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, StopFloatView, TestSize.Level1)
{
    fvController_->ChangeState(FvWindowState::FV_STATE_STOPPED);
    EXPECT_EQ(WMError::WM_ERROR_FV_REPEAT_OPERATION, fvController_->StopFloatView("test").errCode);

    fvController_->ChangeState(FvWindowState::FV_STATE_STOPPING);
    EXPECT_EQ(WMError::WM_ERROR_FV_REPEAT_OPERATION, fvController_->StopFloatView("test").errCode);

    fvController_->ChangeState(FvWindowState::FV_STATE_STARTED);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, fvController_->StopFloatView("test").errCode);
    fvController_->window_ = mw_;
    fvController_->ChangeState(FvWindowState::FV_STATE_STARTED);
    EXPECT_EQ(WMError::WM_OK, fvController_->StopFloatView("test").errCode);
}

/**
 * @tc.name: StopFloatView
 * @tc.desc: StopFloatView with various states
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, DestroyFloatViewWindow, TestSize.Level1)
{
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, fvController_->DestroyFloatViewWindow("testReason").errCode);
    fvController_->window_ = mw_;
    EXPECT_CALL(*mw_, Destroy(_, _)).Times(AtLeast(1)).WillRepeatedly(Return(WMError::WM_ERROR_INVALID_WINDOW));
    EXPECT_EQ(WMError::WM_ERROR_SYSTEM_ABNORMALLY, fvController_->DestroyFloatViewWindow("testReason").errCode);
    EXPECT_CALL(*mw_, Destroy(_, _)).Times(AtLeast(1)).WillRepeatedly(Return(WMError::WM_OK));
    EXPECT_EQ(WMError::WM_OK, fvController_->DestroyFloatViewWindow("testReason").errCode);
    fvController_->window_ = mw_;
    EXPECT_EQ(WMError::WM_OK, fvController_->DestroyFloatViewWindow("testReason").errCode);
}

/**
 * @tc.name: RestoreMainWindow
 * @tc.desc: RestoreMainWindow with various states
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, RestoreMainWindow, TestSize.Level1)
{
    std::shared_ptr<AAFwk::WantParams> wantParams = std::make_shared<AAFwk::WantParams>();
    fvController_->ChangeState(FvWindowState::FV_STATE_STARTED);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, fvController_->RestoreMainWindow(wantParams).errCode);

    fvController_->ChangeState(FvWindowState::FV_STATE_STOPPED);
    EXPECT_EQ(WMError::WM_ERROR_FV_INVALID_STATE, fvController_->RestoreMainWindow(wantParams).errCode);

    fvController_->ChangeState(FvWindowState::FV_STATE_STARTED);
    fvController_->window_ = mw_;
    EXPECT_EQ(WMError::WM_OK, fvController_->RestoreMainWindow(wantParams).errCode);

    EXPECT_CALL(*mw_, RestoreFloatViewMainWindow(_)).Times(AtLeast(1)).
        WillRepeatedly(Return(WMError::WM_ERROR_INVALID_WINDOW));
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, fvController_->RestoreMainWindow(wantParams).errCode);
}

/**
 * @tc.name: SetFloatViewContext
 * @tc.desc: SetFloatViewContext
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, SetFloatViewContext, TestSize.Level1)
{
    fvController_->window_ = nullptr;
    EXPECT_EQ(WMError::WM_OK, fvController_->SetFloatViewContext().errCode);
    fvController_->window_ = mw_;
    option_->SetUIPath("");
    EXPECT_EQ(WMError::WM_OK, fvController_->SetFloatViewContext().errCode);
    option_->SetUIPath("testPath");
    EXPECT_EQ(WMError::WM_OK, fvController_->SetFloatViewContext().errCode);
}

/**
 * @tc.name: NoneTypeSetUIContext
 * @tc.desc: SetUIContext is not napi and ani
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, NoneTypeSetUIContext, TestSize.Level1)
{
    sptr<FloatViewController> controller =
        sptr<FloatViewController>::MakeSptr(*option_, static_cast<napi_env>(nullptr));
    controller->type_ = FloatViewController::APIType::NONE;
    EXPECT_EQ(WMError::WM_OK, controller->SetUIContextInner(true).errCode);
}

/**
 * @tc.name: NAPISetUIContext
 * @tc.desc: SetUIContext with various states
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, NAPISetUIContext, TestSize.Level1)
{
    sptr<FloatViewController> napiController =
        sptr<FloatViewController>::MakeSptr(*option_, static_cast<napi_env>(nullptr));
    std::string contextUrl = "test_url";
    std::shared_ptr<NativeReference> contentStorage = nullptr;

    ani_object fakeStorage = nullptr;
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, napiController->SetUIContext(contextUrl, fakeStorage, false).errCode);

    napiController->window_ = nullptr;
    EXPECT_EQ(WMError::WM_OK, napiController->SetUIContext(contextUrl, contentStorage, false).errCode);

    napiController->ChangeState(FvWindowState::FV_STATE_STARTED);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW,
        napiController->SetUIContext(contextUrl, contentStorage, false).errCode);
    napiController->ChangeState(FvWindowState::FV_STATE_HIDDEN);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW,
        napiController->SetUIContext(contextUrl, contentStorage, false).errCode);
    napiController->ChangeState(FvWindowState::FV_STATE_IN_SIDEBAR);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW,
        napiController->SetUIContext(contextUrl, contentStorage, false).errCode);
    napiController->ChangeState(FvWindowState::FV_STATE_IN_FLOATING_BALL);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW,
        napiController->SetUIContext(contextUrl, contentStorage, false).errCode);

    napiController->window_ = mw_;
    EXPECT_CALL(*mw_, NapiSetUIContent(_, _, _, _, _, _)).WillOnce(Return(WMError::WM_OK));
    EXPECT_EQ(WMError::WM_OK, napiController->SetUIContext(contextUrl, contentStorage, false).errCode);
    EXPECT_CALL(*mw_, NapiSetUIContent(_, _, _, _, _, _)).WillOnce(Return(WMError::WM_DO_NOTHING));
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW,
        napiController->SetUIContext(contextUrl, contentStorage, false).errCode);
    EXPECT_CALL(*mw_, NapiSetUIContentByName(_, _, _, _, _, _)).WillOnce(Return(WMError::WM_OK));
    EXPECT_EQ(WMError::WM_OK, napiController->SetUIContext(contextUrl, contentStorage, true).errCode);
}

/**
 * @tc.name: ANISetUIContext
 * @tc.desc: SetUIContext with various states
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, ANISetUIContext, TestSize.Level1)
{
    sptr<FloatViewController> aniController =
        sptr<FloatViewController>::MakeSptr(*option_, static_cast<ani_env*>(nullptr));
    std::string contextUrl = "test_url";
    ani_ref contentStorage = nullptr;

    std::shared_ptr<NativeReference> fakeStorage = nullptr;
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, aniController->SetUIContext(contextUrl, fakeStorage, false).errCode);

    aniController->window_ = nullptr;
    EXPECT_EQ(WMError::WM_OK, aniController->SetUIContext(contextUrl, contentStorage, false).errCode);

    aniController->ChangeState(FvWindowState::FV_STATE_STARTED);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, aniController->SetUIContext(contextUrl, contentStorage, false).errCode);
    aniController->ChangeState(FvWindowState::FV_STATE_HIDDEN);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, aniController->SetUIContext(contextUrl, contentStorage, false).errCode);
    aniController->ChangeState(FvWindowState::FV_STATE_IN_SIDEBAR);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, aniController->SetUIContext(contextUrl, contentStorage, false).errCode);
    aniController->ChangeState(FvWindowState::FV_STATE_IN_FLOATING_BALL);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, aniController->SetUIContext(contextUrl, contentStorage, false).errCode);

    aniController->window_ = mw_;
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, aniController->SetUIContext(contextUrl, contentStorage, true).errCode);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, aniController->SetUIContext(contextUrl, contentStorage, false).errCode);
}

/**
 * @tc.name: SetVisibilityInApp
 * @tc.desc: SetVisibilityInApp with null window
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, SetVisibilityInApp, TestSize.Level1)
{
    EXPECT_EQ(WMError::WM_OK, fvController_->SetVisibilityInApp(true).errCode);
    EXPECT_EQ(WMError::WM_OK, fvController_->SetVisibilityInApp(false).errCode);

    fvController_->ChangeState(FvWindowState::FV_STATE_STARTED);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, fvController_->SetVisibilityInApp(true).errCode);

    EXPECT_CALL(*mw_, UpdateFloatView(_)).Times(1).WillOnce(Return(WMError::WM_OK));
    fvController_->window_ = mw_;
    EXPECT_EQ(WMError::WM_OK, fvController_->SetVisibilityInApp(true).errCode);
    EXPECT_CALL(*mw_, UpdateFloatView(_)).Times(1).WillOnce(Return(WMError::WM_DO_NOTHING));
    EXPECT_EQ(WMError::WM_ERROR_SYSTEM_ABNORMALLY, fvController_->SetVisibilityInApp(true).errCode);
}

/**
 * @tc.name: SetWindowSize
 * @tc.desc: SetWindowSize with null window
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, SetWindowSize, TestSize.Level1)
{
    Rect rect {0, 0, 100, 100};
    EXPECT_EQ(WMError::WM_OK, fvController_->SetWindowSize(rect).errCode);

    fvController_->ChangeState(FvWindowState::FV_STATE_STARTED);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, fvController_->SetWindowSize(rect).errCode);
}

/**
 * @tc.name: SetTemplateType
 * @tc.desc: SetTemplateType with null window
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, SetTemplateTypeAndSize, TestSize.Level1)
{
    std::shared_ptr<TemplateProperty> tp = std::make_shared<TemplateProperty>(TemplateProperty{0, 100, 100});
    EXPECT_EQ(WMError::WM_OK, fvController_->SetTemplateTypeAndSize(tp).errCode);

    fvController_->ChangeState(FvWindowState::FV_STATE_STARTED);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, fvController_->SetTemplateTypeAndSize(tp).errCode);
}

/**
 * @tc.name: UpdateFloatView
 * @tc.desc: UpdateFloatView with null window
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, UpdateFloatView, TestSize.Level1)
{
    EXPECT_EQ(WMError::WM_OK, fvController_->UpdateFloatView().errCode);

    fvController_->ChangeState(FvWindowState::FV_STATE_STARTED);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_WINDOW, fvController_->UpdateFloatView().errCode);

    fvController_->window_ = mw_;
    EXPECT_CALL(*mw_, UpdateFloatView(_)).Times(1).WillOnce(Return(WMError::WM_DO_NOTHING));
    EXPECT_EQ(WMError::WM_ERROR_SYSTEM_ABNORMALLY, fvController_->UpdateFloatView().errCode);

    EXPECT_CALL(*mw_, UpdateFloatView(_)).Times(1).WillOnce(Return(WMError::WM_OK));
    EXPECT_EQ(WMError::WM_OK, fvController_->UpdateFloatView().errCode);
    fvController_->window_ = nullptr;
}

/**
 * @tc.name: GetWindow
 * @tc.desc: GetWindow
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, GetWindow, TestSize.Level1)
{
    fvController_->window_ = mw_;
    sptr<Window> window = fvController_->GetWindow();
    EXPECT_TRUE(fvController_->GetWindow() != nullptr);
    fvController_->window_ = nullptr;
    window = fvController_->GetWindow();
    EXPECT_TRUE(fvController_->GetWindow() == nullptr);
}

/**
 * @tc.name: GetWindow
 * @tc.desc: GetWindow
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, SyncWindowInfoTest, TestSize.Level1)
{
    FloatViewWindowInfo windowInfo;
    windowInfo.scale_ = 1.1;
    fvController_->SyncWindowInfo(1, windowInfo, "testReason");
    fvController_->window_ = mw_;
    fvController_->SyncWindowInfo(1, windowInfo, "testReason");
    fvController_->SyncWindowInfo(fvController_->window_->GetWindowId(), windowInfo, "testReason");
    EXPECT_EQ(fvController_->windowInfo_.scale_, windowInfo.scale_);
    EXPECT_EQ(fvController_->GetWindowInfo().scale_, windowInfo.scale_);
    auto listener = sptr<MockRectChangeListener>::MakeSptr();
    fvController_->rectChangeObservers_.push_back(nullptr);
    fvController_->rectChangeObservers_.push_back(listener);
    fvController_->SyncWindowInfo(fvController_->window_->GetWindowId(), windowInfo, "testReason");
    EXPECT_EQ(fvController_->windowInfo_.scale_, windowInfo.scale_);
}

/**
 * @tc.name: GetWindow
 * @tc.desc: GetWindow
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, SyncLimitsTest, TestSize.Level1)
{
    std::map<uint32_t, FloatViewLimits> limitsInfo;
    FloatViewLimits limit;
    limit.maxHeight_ = 1;
    limitsInfo.emplace(0, limit);
    fvController_->SyncLimits(1, limitsInfo);
    fvController_->window_ = mw_;
    fvController_->SyncLimits(1, limitsInfo);

    auto listener = sptr<MockLimitsChangeListener>::MakeSptr();
    EXPECT_EQ(WMError::WM_OK, fvController_->RegisterLimitsChangeListener(listener).errCode);
    fvController_->limitsChangeObservers_.push_back(nullptr);
    fvController_->SyncLimits(fvController_->window_->GetWindowId(), limitsInfo);
    EXPECT_EQ(listener->maxHeight_, limit.maxHeight_);

    std::map<uint32_t, FloatViewLimits> limitsInfo1;
    FloatViewLimits limit1;
    limit1.maxHeight_ = 1;
    limitsInfo1.emplace(1, limit1);
    fvController_->SyncLimits(fvController_->window_->GetWindowId(), limitsInfo1);
}

/**
 * @tc.name: RegisterStateChangeListener
 * @tc.desc: RegisterStateChangeListener
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, RegisterStateChangeListener, TestSize.Level1)
{
    EXPECT_EQ(WMError::WM_ERROR_INVALID_OPERATION, fvController_->RegisterStateChangeListener(nullptr).errCode);
    auto listener = sptr<MockStateChangeListener>::MakeSptr();
    EXPECT_EQ(WMError::WM_OK, fvController_->RegisterStateChangeListener(listener).errCode);
    EXPECT_EQ(WMError::WM_ERROR_FV_REPEAT_OPERATION, fvController_->RegisterStateChangeListener(listener).errCode);
}

/**
 * @tc.name: UnregisterStateChangeListener
 * @tc.desc: UnregisterStateChangeListener
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, UnregisterStateChangeListener, TestSize.Level1)
{
    EXPECT_EQ(WMError::WM_ERROR_INVALID_OPERATION, fvController_->UnregisterStateChangeListener(nullptr).errCode);
    auto listener = sptr<MockStateChangeListener>::MakeSptr();
    EXPECT_EQ(WMError::WM_OK, fvController_->UnregisterStateChangeListener(listener).errCode);
}

/**
 * @tc.name: RegisterRectChangeListener
 * @tc.desc: RegisterRectChangeListener
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, RegisterRectChangeListener, TestSize.Level1)
{
    EXPECT_EQ(WMError::WM_ERROR_INVALID_OPERATION, fvController_->RegisterRectChangeListener(nullptr).errCode);
    auto listener = sptr<MockRectChangeListener>::MakeSptr();
    EXPECT_EQ(WMError::WM_OK, fvController_->RegisterRectChangeListener(listener).errCode);
    EXPECT_EQ(WMError::WM_ERROR_FV_REPEAT_OPERATION, fvController_->RegisterRectChangeListener(listener).errCode);
}

/**
 * @tc.name: UnregisterRectChangeListener
 * @tc.desc: UnregisterRectChangeListener
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, UnregisterRectChangeListener, TestSize.Level1)
{
    EXPECT_EQ(WMError::WM_ERROR_INVALID_OPERATION, fvController_->UnregisterRectChangeListener(nullptr).errCode);
    auto listener = sptr<MockRectChangeListener>::MakeSptr();
    EXPECT_EQ(WMError::WM_OK, fvController_->UnregisterRectChangeListener(listener).errCode);
}

/**
 * @tc.name: RegisterLimitsChangeListener
 * @tc.desc: RegisterLimitsChangeListener
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, RegisterLimitsChangeListener, TestSize.Level1)
{
    EXPECT_EQ(WMError::WM_ERROR_INVALID_OPERATION, fvController_->RegisterLimitsChangeListener(nullptr).errCode);
    auto listener = sptr<MockLimitsChangeListener>::MakeSptr();
    EXPECT_EQ(WMError::WM_OK, fvController_->RegisterLimitsChangeListener(listener).errCode);
    EXPECT_EQ(WMError::WM_ERROR_FV_REPEAT_OPERATION, fvController_->RegisterLimitsChangeListener(listener).errCode);
}

/**
 * @tc.name: UnregisterLimitsChangeListener
 * @tc.desc: UnregisterLimitsChangeListener
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, UnregisterLimitsChangeListener, TestSize.Level1)
{
    EXPECT_EQ(WMError::WM_ERROR_INVALID_OPERATION, fvController_->UnregisterLimitsChangeListener(nullptr).errCode);
    auto listener = sptr<MockLimitsChangeListener>::MakeSptr();
    EXPECT_EQ(WMError::WM_OK, fvController_->UnregisterLimitsChangeListener(listener).errCode);
}

/**
 * @tc.name: ListenerNullTest
 * @tc.desc: Test all listener operations with null
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, ListenerNullTest, TestSize.Level1)
{
    EXPECT_EQ(WMError::WM_ERROR_INVALID_OPERATION, fvController_->RegisterStateChangeListener(nullptr).errCode);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_OPERATION, fvController_->UnregisterStateChangeListener(nullptr).errCode);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_OPERATION, fvController_->RegisterRectChangeListener(nullptr).errCode);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_OPERATION, fvController_->UnregisterRectChangeListener(nullptr).errCode);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_OPERATION, fvController_->RegisterLimitsChangeListener(nullptr).errCode);
    EXPECT_EQ(WMError::WM_ERROR_INVALID_OPERATION, fvController_->UnregisterLimitsChangeListener(nullptr).errCode);
}

/**
 * @tc.name: StartFloatViewInner
 * @tc.desc: Test StartFloatViewInner with various scenarios
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, StartFloatViewInner, TestSize.Level1)
{
    void* invalidContext = nullptr;
    option_->SetContext(invalidContext);
    fvController_ = sptr<FloatViewController>::MakeSptr(*option_, static_cast<napi_env>(nullptr));
    EXPECT_NE(WMError::WM_OK, fvController_->StartFloatViewInner().errCode);
}

/**
 * @tc.name: AfterDestroy_Test
 * @tc.desc: AfterDestroy_Test
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, AfterDestroy_Test, TestSize.Level1)
{
    fvController_ = sptr<FloatViewController>::MakeSptr(*option_, static_cast<napi_env>(nullptr));
    FloatViewManager::SetActiveController(fvController_);
    fvController_->mainWindowLifeCycleListener_ =
        sptr<FloatViewController::WindowLifeCycleListener>::MakeSptr(INVALID_WINDOW_ID);
    fvController_->mainWindowLifeCycleListener_->AfterDestroyed();
    EXPECT_EQ(FvWindowState::FV_STATE_UNDEFINED, fvController_->curState_);
}

/**
 * @tc.name: SetShowWhenCreate_Test
 * @tc.desc: SetShowWhenCreate_Test
 * @tc.type: FUNC
 */
HWTEST_F(FloatViewControllerTest, SetShowWhenCreate_Test, TestSize.Level1)
{
    fvController_ = sptr<FloatViewController>::MakeSptr(*option_, static_cast<napi_env>(nullptr));
    FloatViewManager::SetActiveController(fvController_);
    fvController_->SetShowWhenCreate(true);
    fvController_->window_ = mw_;
    fvController_->SetShowWhenCreate(true);
    EXPECT_EQ(true, fvController_->option_.showWhenCreate_);
}
}
}
}
