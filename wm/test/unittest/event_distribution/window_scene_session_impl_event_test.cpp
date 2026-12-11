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

#include "window_scene_session_impl.h"
#include "mock_session.h"
#include "mock_session_stub.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {
class WindowSceneSessionImplEventTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;
};

void WindowSceneSessionImplEventTest::SetUpTestCase()
{
}

void WindowSceneSessionImplEventTest::TearDownTestCase()
{
}

void WindowSceneSessionImplEventTest::SetUp()
{
}

void WindowSceneSessionImplEventTest::TearDown()
{
}

namespace {
/**
 * @tc.name: LockCursor
 * @tc.desc: LockCursor
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplEventTest, LockCursor, TestSize.Level0)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("LockCursor");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->hostSession_ = nullptr;
    auto ret = window->LockCursor(1, true);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_WINDOW);

    window->property_->persistentId_ = 10;
    window->state_ = WindowState::STATE_SHOWN;
    sptr<SessionStubMocker> session = sptr<SessionStubMocker>::MakeSptr();
    window->hostSession_ = session;
    ret = window->LockCursor(1, true);
    EXPECT_EQ(ret, WMError::WM_OK);
}

/**
 * @tc.name: UnlockCursor
 * @tc.desc: UnlockCursor
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplEventTest, UnlockCursor, TestSize.Level0)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("UnlockCursor");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->hostSession_ = nullptr;
    auto ret = window->UnlockCursor(1);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_WINDOW);

    window->property_->persistentId_ = 10;
    window->state_ = WindowState::STATE_SHOWN;
    sptr<SessionStubMocker> session = sptr<SessionStubMocker>::MakeSptr();
    window->hostSession_ = session;
    ret = window->UnlockCursor(1);
    EXPECT_EQ(ret, WMError::WM_OK);
}

/**
 * @tc.name: SetReceiveDragEventEnabled
 * @tc.desc: SetReceiveDragEventEnabled
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplEventTest, SetReceiveDragEventEnabled, TestSize.Level0)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetReceiveDragEventEnabled");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->hostSession_ = nullptr;
    auto ret = window->SetReceiveDragEventEnabled(true);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_WINDOW);

    window->property_->persistentId_ = 11;
    window->state_ = WindowState::STATE_SHOWN;
    sptr<SessionStubMocker> session = sptr<SessionStubMocker>::MakeSptr();
    window->hostSession_ = session;
    ret = window->SetReceiveDragEventEnabled(true);
    EXPECT_EQ(ret, WMError::WM_OK);
}

/**
 * @tc.name: IsReceiveDragEventEnabled
 * @tc.desc: IsReceiveDragEventEnabled
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplEventTest, IsReceiveDragEventEnabled, TestSize.Level0)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("IsReceiveDragEventEnabled");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->hostSession_ = nullptr;
    auto ret = window->SetReceiveDragEventEnabled(true);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_WINDOW);

    auto isRet =  window->IsReceiveDragEventEnabled();
    EXPECT_EQ(isRet, true);

    window->property_->persistentId_ = 11;
    window->state_ = WindowState::STATE_SHOWN;
    sptr<SessionStubMocker> session = sptr<SessionStubMocker>::MakeSptr();
    window->hostSession_ = session;

    ret = window->SetReceiveDragEventEnabled(false);
    EXPECT_EQ(ret, WMError::WM_OK);

    isRet =  window->IsReceiveDragEventEnabled();
    EXPECT_EQ(isRet, false);
}

/**
 * @tc.name: SetSeparationTouchEnabled
 * @tc.desc: SetSeparationTouchEnabled
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplEventTest, SetSeparationTouchEnabled, TestSize.Level0)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetSeparationTouchEnabled");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->hostSession_ = nullptr;
    auto ret = window->SetSeparationTouchEnabled(true);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_WINDOW);

    window->property_->persistentId_ = 11;
    window->state_ = WindowState::STATE_SHOWN;
    sptr<SessionStubMocker> session = sptr<SessionStubMocker>::MakeSptr();
    window->hostSession_ = session;
    ret = window->SetSeparationTouchEnabled(true);
    EXPECT_EQ(ret, WMError::WM_OK);

    window->property_->persistentId_ = 12;
    window->state_ = WindowState::STATE_SHOWN;
    window->hostSession_ = session;
    ret = window->SetSeparationTouchEnabled(false);
    EXPECT_EQ(ret, WMError::WM_OK);
}

/**
 * @tc.name: SetPointerInterceptable
 * @tc.desc: SetPointerInterceptable
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplEventTest, SetPointerInterceptable, TestSize.Level0)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetPointerInterceptable");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->hostSession_ = nullptr;
    auto ret = window->SetPointerInterceptable(true);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_WINDOW);

    window->property_->persistentId_ = 11;
    window->state_ = WindowState::STATE_SHOWN;
    sptr<SessionStubMocker> session = sptr<SessionStubMocker>::MakeSptr();
    window->hostSession_ = session;
    ret = window->SetPointerInterceptable(true);
    EXPECT_EQ(ret, WMError::WM_OK);

    window->property_->persistentId_ = 12;
    window->state_ = WindowState::STATE_SHOWN;
    window->hostSession_ = session;
    ret = window->SetPointerInterceptable(false);
    EXPECT_EQ(ret, WMError::WM_OK);
}

/**
 * @tc.name: IsSeparationTouchEnabled
 * @tc.desc: IsSeparationTouchEnabled
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplEventTest, IsSeparationTouchEnabled, TestSize.Level0)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("IsSeparationTouchEnabled");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->hostSession_ = nullptr;
    auto ret = window->SetSeparationTouchEnabled(true);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_WINDOW);

    auto isRet =  window->IsSeparationTouchEnabled();
    EXPECT_EQ(isRet, true);

    window->property_->persistentId_ = 11;
    window->state_ = WindowState::STATE_SHOWN;
    sptr<SessionStubMocker> session = sptr<SessionStubMocker>::MakeSptr();
    window->hostSession_ = session;

    ret = window->SetSeparationTouchEnabled(false);
    EXPECT_EQ(ret, WMError::WM_OK);

    isRet =  window->IsSeparationTouchEnabled();
    EXPECT_EQ(isRet, false);
}

/**
 * @tc.name: ClearWindowMask
 * @tc.desc: ClearWindowMask
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplEventTest, ClearWindowMask, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("ClearWindowMask");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    // 1.invalid window
    window->hostSession_ = nullptr;
    auto ret = window->ClearWindowMask();
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_WINDOW);

    window->property_->persistentId_ = 11;
    window->state_ = WindowState::STATE_SHOWN;
    SessionInfo sessionInfo;
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    // 2.is not shaped window
    ret = window->ClearWindowMask();
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_OPERATION);
    window->property_->SetIsShaped(true);

    EXPECT_CALL(*session, UpdateSessionPropertyByAction(_, _)).WillRepeatedly(Return(WMError::WM_OK));
    // 3.recover default corner and shadow
    EXPECT_EQ(WMError::WM_OK, window->ClearWindowMask());
    window->property_->SetIsShaped(true);
    // 4.recover default shadow
    window->property_->SetWindowCornerRadius(10);
    EXPECT_EQ(WMError::WM_OK, window->ClearWindowMask());
    window->property_->SetIsShaped(true);
    // 5.recover default corner
    ShadowsInfo shadowsInfo = window->property_->GetWindowShadows();
    shadowsInfo.hasRadiusValue_ = true;
    window->property_->SetWindowShadows(shadowsInfo);
    window->property_->SetWindowCornerRadius(WINDOW_CORNER_RADIUS_INVALID);
    EXPECT_EQ(WMError::WM_OK, window->ClearWindowMask());
    window->property_->SetIsShaped(true);
    // 6.no need recover default value
    window->property_->SetWindowCornerRadius(10);
    EXPECT_EQ(WMError::WM_OK, window->ClearWindowMask());
    window->property_->SetIsShaped(true);
    // 7.update property failed
    EXPECT_CALL(*session, UpdateSessionPropertyByAction(_, _)).WillOnce(Return(WMError::WM_ERROR_INVALID_OPERATION));
    EXPECT_EQ(WMError::WM_ERROR_INVALID_OPERATION, window->ClearWindowMask());
}

/**
 * @tc.name: SetWindowMaskWithAlphaInvalidWindow
 * @tc.desc: SetWindowMaskWithAlpha with invalid window
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplEventTest, SetWindowMaskWithAlphaInvalidWindow, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetWindowMaskWithAlphaInvalidWindow");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->hostSession_ = nullptr;
    uint8_t maskData[4] = { 0, 128, 255, 64 };
    auto ret = window->SetWindowMaskWithAlpha(maskData, 2, 2);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_WINDOW);
}

/**
 * @tc.name: SetWindowMaskWithAlphaNullMask
 * @tc.desc: SetWindowMaskWithAlpha with nullptr mask
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplEventTest, SetWindowMaskWithAlphaNullMask, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetWindowMaskWithAlphaNullMask");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->persistentId_ = 12;
    window->state_ = WindowState::STATE_SHOWN;
    SessionInfo sessionInfo;
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    auto ret = window->SetWindowMaskWithAlpha(nullptr, 2, 2);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_OPERATION);
}

/**
 * @tc.name: SetWindowMaskWithAlphaSuccess
 * @tc.desc: SetWindowMaskWithAlpha with valid parameters
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplEventTest, SetWindowMaskWithAlphaSuccess, TestSize.Level1)
{
    sptr<WindowOption> option = sptr<WindowOption>::MakeSptr();
    option->SetWindowName("SetWindowMaskWithAlphaSuccess");
    sptr<WindowSceneSessionImpl> window = sptr<WindowSceneSessionImpl>::MakeSptr(option);
    window->property_->persistentId_ = 13;
    window->state_ = WindowState::STATE_SHOWN;
    SessionInfo sessionInfo;
    sptr<SessionMocker> session = sptr<SessionMocker>::MakeSptr(sessionInfo);
    window->hostSession_ = session;
    EXPECT_CALL(*session, UpdateSessionPropertyByAction(_, _)).WillRepeatedly(Return(WMError::WM_OK));
    uint8_t maskData[4] = { 0, 128, 255, 64 };
    auto ret = window->SetWindowMaskWithAlpha(maskData, 2, 2);
    EXPECT_EQ(ret, WMError::WM_OK);
}

/**
 * @tc.name: SetDialogBackGestureEnabled
 * @tc.desc: SetDialogBackGestureEnabled branch coverage
 * @tc.type: FUNC
 */
HWTEST_F(WindowSceneSessionImplEventTest, SetDialogBackGestureEnabled, TestSize.Level1)
{
    // Branch A: window type is not dialog -> WM_ERROR_INVALID_CALLING
    sptr<WindowOption> optionA = sptr<WindowOption>::MakeSptr();
    optionA->SetWindowName("SetDialogBackGestureEnabledA");
    optionA->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    sptr<WindowSceneSessionImpl> windowA = sptr<WindowSceneSessionImpl>::MakeSptr(optionA);
    auto ret = windowA->SetDialogBackGestureEnabled(true);
    EXPECT_EQ(ret, WMError::WM_ERROR_INVALID_CALLING);

    // Branch B: dialog but hostSession is null -> WM_ERROR_NULLPTR
    sptr<WindowOption> optionB = sptr<WindowOption>::MakeSptr();
    optionB->SetWindowName("SetDialogBackGestureEnabledB");
    optionB->SetWindowType(WindowType::WINDOW_TYPE_DIALOG);
    sptr<WindowSceneSessionImpl> windowB = sptr<WindowSceneSessionImpl>::MakeSptr(optionB);
    windowB->hostSession_ = nullptr;
    ret = windowB->SetDialogBackGestureEnabled(true);
    EXPECT_EQ(ret, WMError::WM_ERROR_NULLPTR);

    // Branch C: hostSession returns OK -> WM_OK and flag updated
    sptr<WindowOption> optionC = sptr<WindowOption>::MakeSptr();
    optionC->SetWindowName("SetDialogBackGestureEnabledC");
    optionC->SetWindowType(WindowType::WINDOW_TYPE_DIALOG);
    sptr<WindowSceneSessionImpl> windowC = sptr<WindowSceneSessionImpl>::MakeSptr(optionC);
    SessionInfo sessionInfo;
    sptr<SessionMocker> sessionC = sptr<SessionMocker>::MakeSptr(sessionInfo);
    windowC->hostSession_ = sessionC;
    EXPECT_CALL(*sessionC, SetDialogSessionBackGestureEnabled(_)).WillOnce(Return(WSError::WS_OK));
    ret = windowC->SetDialogBackGestureEnabled(true);
    EXPECT_EQ(ret, WMError::WM_OK);
    EXPECT_TRUE(windowC->IsDialogSessionBackGestureEnabled());

    // Branch D: hostSession returns error -> else branch, flag not updated
    sptr<WindowOption> optionD = sptr<WindowOption>::MakeSptr();
    optionD->SetWindowName("SetDialogBackGestureEnabledD");
    optionD->SetWindowType(WindowType::WINDOW_TYPE_DIALOG);
    sptr<WindowSceneSessionImpl> windowD = sptr<WindowSceneSessionImpl>::MakeSptr(optionD);
    sptr<SessionMocker> sessionD = sptr<SessionMocker>::MakeSptr(sessionInfo);
    windowD->hostSession_ = sessionD;
    EXPECT_CALL(*sessionD, SetDialogSessionBackGestureEnabled(_)).WillOnce(Return(WSError::WS_ERROR_INTERNAL_ERROR));
    ret = windowD->SetDialogBackGestureEnabled(true);
    EXPECT_NE(ret, WMError::WM_OK);
    EXPECT_FALSE(windowD->IsDialogSessionBackGestureEnabled());
}
} // namespace
} // namespace Rosen
} // namespace OHOS
