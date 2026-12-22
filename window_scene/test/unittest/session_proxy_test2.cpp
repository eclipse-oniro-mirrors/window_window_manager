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

#include "session_proxy.h"
#include "iremote_object_mocker.h"
#include <gtest/gtest.h>
#include "ws_common.h"
#include "mock_message_parcel.h"
#include "pointer_event.h"
#include "feature/window_keyframe/rs_window_keyframe_node.h"
#include "transaction/rs_transaction.h"
#include "window_manager_hilog.h"

// using namespace FRAME_TRACE;
using namespace testing;
using namespace testing::ext;

namespace {
    std::string logMsg;
    void MyLogCallback(const LogType type, const LogLevel level, const unsigned int domain, const char* tag,
        const char* msg)
    {
        logMsg = msg;
    }
}

namespace OHOS {
namespace Rosen {
class SessionProxyTest2 : public testing::Test {
public:
    SessionProxyTest2() {}
    ~SessionProxyTest2() {}
};
namespace {
/**
 * @tc.name: SyncSessionEvent
 * @tc.desc: SyncSessionEvent test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, SyncSessionEvent, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: SyncSessionEvent start";
    sptr<IRemoteObject> iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);

    SessionEvent event = SessionEvent::EVENT_MAXIMIZE;
    WSError res = sProxy->SyncSessionEvent(event);
    ASSERT_EQ(res, WSError::WS_OK);
    GTEST_LOG_(INFO) << "SessionProxyTest: SyncSessionEvent end";
}

/**
 * @tc.name: OnLayoutFullScreenChange
 * @tc.desc: OnLayoutFullScreenChange test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, OnLayoutFullScreenChange, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: OnLayoutFullScreenChange start";
    sptr<IRemoteObject> iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);

    bool isLayoutFullScreen = true;
    WSError res = sProxy->OnLayoutFullScreenChange(isLayoutFullScreen);
    ASSERT_EQ(res, WSError::WS_OK);
    sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    res = sProxy->OnLayoutFullScreenChange(isLayoutFullScreen);
    ASSERT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    GTEST_LOG_(INFO) << "SessionProxyTest: OnLayoutFullScreenChange end";
}

/**
 * @tc.name: OnDefaultDensityEnabled
 * @tc.desc: OnDefaultDensityEnabled test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, OnDefaultDensityEnabled, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: OnDefaultDensityEnabled start";
    sptr<IRemoteObject> iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);

    bool isDefaultDensityEnabled = true;
    WSError res = sProxy->OnDefaultDensityEnabled(isDefaultDensityEnabled);
    ASSERT_EQ(res, WSError::WS_OK);
    sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    res = sProxy->OnDefaultDensityEnabled(isDefaultDensityEnabled);
    ASSERT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    GTEST_LOG_(INFO) << "SessionProxyTest: OnDefaultDensityEnabled end";
}

/**
 * @tc.name: NotifyRemovePrelaunchStartingWindow
 * @tc.desc: NotifyRemovePrelaunchStartingWindow test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, NotifyRemovePrelaunchStartingWindow, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: NotifyRemovePrelaunchStartingWindow start";
    sptr<IRemoteObject> iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);

    WMError res = sProxy->NotifyRemovePrelaunchStartingWindow();
    ASSERT_EQ(res, WMError::WM_OK);
    sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    res = sProxy->NotifyRemovePrelaunchStartingWindow();
    ASSERT_EQ(res, WMError::WM_ERROR_IPC_FAILED);
    GTEST_LOG_(INFO) << "SessionProxyTest: NotifyRemovePrelaunchStartingWindow end";
}

/**
 * @tc.name: NotifyFrameLayoutFinishFromApp
 * @tc.desc: NotifyFrameLayoutFinishFromApp test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, NotifyFrameLayoutFinishFromApp, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: NotifyFrameLayoutFinishFromApp start";
    sptr<IRemoteObject> iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);

    bool notifyListener = true;
    WSRect rect = { 200, 200, 200, 200 };
    WSError res = sProxy->NotifyFrameLayoutFinishFromApp(notifyListener, rect);
    ASSERT_EQ(res, WSError::WS_OK);
    sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    res = sProxy->NotifyFrameLayoutFinishFromApp(notifyListener, rect);
    ASSERT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    GTEST_LOG_(INFO) << "SessionProxyTest: NotifyFrameLayoutFinishFromApp end";
}

/**
 * @tc.name: NotifyWindowAttachStateListenerRegistered
 * @tc.desc: NotifyWindowAttachStateListenerRegistered test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, NotifyWindowAttachStateListenerRegistered, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: NotifyWindowAttachStateListenerRegistered start";
    logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(remoteMocker);

    remoteMocker->SetRequestResult(ERR_NONE);
    sProxy->NotifyWindowAttachStateListenerRegistered(true);
    EXPECT_TRUE(logMsg.find("SendRequest failed") == std::string::npos);

    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    sProxy->NotifyWindowAttachStateListenerRegistered(true);
    EXPECT_TRUE(logMsg.find("SendRequest failed") != std::string::npos);

    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    sProxy->NotifyWindowAttachStateListenerRegistered(true);
    EXPECT_TRUE(logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    MockMessageParcel::ClearAllErrorFlag();

    sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    sProxy->NotifyWindowAttachStateListenerRegistered(true);
    EXPECT_TRUE(logMsg.find("remote is null") != std::string::npos);
    GTEST_LOG_(INFO) << "SessionProxyTest: NotifySnapshotUpdate end";
}

/**
 * @tc.name: NotifySnapshotUpdate
 * @tc.desc: NotifySnapshotUpdate test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, NotifySnapshotUpdate, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: NotifySnapshotUpdate start";
    sptr<IRemoteObject> iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);

    WMError res = sProxy->NotifySnapshotUpdate();
    EXPECT_EQ(res, WMError::WM_OK);

    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    res = sProxy->NotifySnapshotUpdate();
    EXPECT_EQ(res, WMError::WM_ERROR_IPC_FAILED);
    MockMessageParcel::ClearAllErrorFlag();

    sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    res = sProxy->NotifySnapshotUpdate();
    EXPECT_EQ(res, WMError::WM_ERROR_IPC_FAILED);
    GTEST_LOG_(INFO) << "SessionProxyTest: NotifySnapshotUpdate end";
}

/**
 * @tc.name: RaiseAppMainWindowToTop
 * @tc.desc: RaiseAppMainWindowToTop test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, RaiseAppMainWindowToTop, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: RaiseAppMainWindowToTop start";
    sptr<IRemoteObject> iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);

    WSError res = sProxy->RaiseAppMainWindowToTop();
    ASSERT_EQ(res, WSError::WS_OK);
    sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    res = sProxy->RaiseAppMainWindowToTop();
    ASSERT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    GTEST_LOG_(INFO) << "SessionProxyTest: RaiseAppMainWindowToTop end";
}

/**
 * @tc.name: GetAllAvoidAreas
 * @tc.desc: GetAllAvoidAreas test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, GetAllAvoidAreas, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: GetAllAvoidAreas start";
    sptr<IRemoteObject> iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);

    std::map<AvoidAreaType, AvoidArea> avoidAreas;
    WSError res = sProxy->GetAllAvoidAreas(avoidAreas);
    ASSERT_EQ(res, WSError::WS_OK);
    sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    res = sProxy->GetAllAvoidAreas(avoidAreas);
    ASSERT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    GTEST_LOG_(INFO) << "SessionProxyTest: GetAllAvoidAreas end";
}

/**
 * @tc.name: SetLandscapeMultiWindow
 * @tc.desc: SetLandscapeMultiWindow test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, SetLandscapeMultiWindow, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: SetLandscapeMultiWindow start";
    sptr<IRemoteObject> iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);

    bool isLandscapeMultiWindow = true;
    WSError res = sProxy->SetLandscapeMultiWindow(isLandscapeMultiWindow);
    ASSERT_EQ(res, WSError::WS_OK);
    sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    res = sProxy->SetLandscapeMultiWindow(isLandscapeMultiWindow);
    ASSERT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    GTEST_LOG_(INFO) << "SessionProxyTest: SetLandscapeMultiWindow end";
}

/**
 * @tc.name: NotifySyncOn
 * @tc.desc: NotifySyncOn test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, NotifySyncOn, TestSize.Level1)
{
    auto sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    ASSERT_NE(sProxy, nullptr);
    sProxy->NotifySyncOn();

    auto iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);
    sProxy->NotifySyncOn();

    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    sProxy->NotifySyncOn();
    MockMessageParcel::ClearAllErrorFlag();
}

/**
 * @tc.name: TriggerBindModalUIExtension
 * @tc.desc: TriggerBindModalUIExtension test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, TriggerBindModalUIExtension, TestSize.Level1)
{
    auto sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    ASSERT_NE(sProxy, nullptr);
    sProxy->TriggerBindModalUIExtension();

    auto iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);
    sProxy->TriggerBindModalUIExtension();

    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    sProxy->TriggerBindModalUIExtension();
    MockMessageParcel::ClearAllErrorFlag();
}

/**
 * @tc.name: NotifyPiPWindowPrepareClose
 * @tc.desc: NotifyPiPWindowPrepareClose test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, NotifyPiPWindowPrepareClose, TestSize.Level1)
{
    auto sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    ASSERT_NE(sProxy, nullptr);
    sProxy->NotifyPiPWindowPrepareClose();

    auto iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);
    sProxy->NotifyPiPWindowPrepareClose();

    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    sProxy->NotifyPiPWindowPrepareClose();
    MockMessageParcel::ClearAllErrorFlag();
}

/**
 * @tc.name: UpdatePiPRect
 * @tc.desc: UpdatePiPRect test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, UpdatePiPRect, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: UpdatePiPRect start";
    sptr<IRemoteObject> iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);

    Rect rect = { 200, 200, 200, 200 };
    SizeChangeReason reason = SizeChangeReason::UNDEFINED;
    WSError res = sProxy->UpdatePiPRect(rect, reason);
    ASSERT_EQ(res, WSError::WS_OK);
    sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    res = sProxy->UpdatePiPRect(rect, reason);
    ASSERT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    GTEST_LOG_(INFO) << "SessionProxyTest: UpdatePiPRect end";
}

/**
 * @tc.name: SetSessionLabelAndIcon
 * @tc.desc: SetSessionLabelAndIcon
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, SetSessionLabelAndIcon, TestSize.Level1)
{
    std::string label = "SetSessionLabelAndIcon";
    std::shared_ptr<Media::PixelMap> icon = std::make_shared<Media::PixelMap>();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(nullptr);

    ASSERT_EQ(WSError::WS_ERROR_IPC_FAILED, sProxy->SetSessionLabelAndIcon(label, icon));
}

/**
 * @tc.name: UpdateFlag
 * @tc.desc: UpdateFlag
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, UpdateFlag, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: UpdateFlag start";
    auto iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    auto sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);
    std::string flag = "test";
    WSError res = sProxy->UpdateFlag(flag);
    ASSERT_EQ(res, WSError::WS_OK);
    GTEST_LOG_(INFO) << "SessionProxyTest: UpdateFlag end";
}

/**
 * @tc.name: ProcessPointDownSession
 * @tc.desc: ProcessPointDownSession test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, ProcessPointDownSession, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: ProcessPointDownSession start";
    sptr<IRemoteObject> iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);

    int32_t posX = 50;
    int32_t posY = 50;
    WSError res = sProxy->ProcessPointDownSession(posX, posY);
    ASSERT_EQ(res, WSError::WS_OK);
    sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    res = sProxy->ProcessPointDownSession(posX, posY);
    ASSERT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    GTEST_LOG_(INFO) << "SessionProxyTest: ProcessPointDownSession end";
}

/**
 * @tc.name: SendPointEventForMoveDrag
 * @tc.desc: SendPointEventForMoveDrag test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, SendPointEventForMoveDrag, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: SendPointEventForMoveDrag start";
    sptr<IRemoteObject> iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);

    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    bool isExecuteDelayRaise = true;
    WSError res = sProxy->SendPointEventForMoveDrag(pointerEvent, isExecuteDelayRaise);
    ASSERT_EQ(res, WSError::WS_OK);
    sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    res = sProxy->SendPointEventForMoveDrag(pointerEvent, isExecuteDelayRaise);
    ASSERT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    GTEST_LOG_(INFO) << "SessionProxyTest: SendPointEventForMoveDrag end";
}

/**
 * @tc.name: IsStartMoving
 * @tc.desc: IsStartMoving test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, IsStartMoving, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: IsStartMoving start";
    sptr<IRemoteObject> iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);

    bool res = sProxy->IsStartMoving();
    ASSERT_EQ(res, false);
    sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    res = sProxy->IsStartMoving();
    ASSERT_EQ(res, false);
    GTEST_LOG_(INFO) << "SessionProxyTest: IsStartMoving end";
}

/**
 * @tc.name: UpdateRectChangeListenerRegistered
 * @tc.desc: UpdateRectChangeListenerRegistered test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, UpdateRectChangeListenerRegistered, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: UpdateRectChangeListenerRegistered start";
    sptr<IRemoteObject> iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);

    bool isRegister = true;
    WSError res = sProxy->UpdateRectChangeListenerRegistered(isRegister);
    ASSERT_EQ(res, WSError::WS_OK);
    sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    res = sProxy->UpdateRectChangeListenerRegistered(isRegister);
    ASSERT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    GTEST_LOG_(INFO) << "SessionProxyTest: UpdateRectChangeListenerRegistered end";
}

/**
 * @tc.name: SendExtensionData
 * @tc.desc: SendExtensionData test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, SendExtensionData, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: SendExtensionData start";
    sptr<IRemoteObject> iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);

    MessageParcel data;
    MessageParcel reply;
    MessageOption option(MessageOption::TF_SYNC);
    WSError res = sProxy->SendExtensionData(data, reply, option);
    ASSERT_EQ(res, WSError::WS_OK);
    sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    res = sProxy->SendExtensionData(data, reply, option);
    ASSERT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    GTEST_LOG_(INFO) << "SessionProxyTest: SendExtensionData end";
}

/**
 * @tc.name: SetGestureBackEnabled
 * @tc.desc: SetGestureBackEnabled test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, SetGestureBackEnabled, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: SetGestureBackEnabled start";
    sptr<IRemoteObject> iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);

    bool isEnabled = true;
    WMError res = sProxy->SetGestureBackEnabled(isEnabled);
    ASSERT_EQ(res, WMError::WM_OK);
    sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    res = sProxy->SetGestureBackEnabled(isEnabled);
    ASSERT_EQ(res, WMError::WM_ERROR_IPC_FAILED);
    GTEST_LOG_(INFO) << "SessionProxyTest: SetGestureBackEnabled end";
}

/**
 * @tc.name: NotifySubModalTypeChange
 * @tc.desc: NotifySubModalTypeChange test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, NotifySubModalTypeChange, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: NotifySubModalTypeChange start";
    sptr<IRemoteObject> iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);

    SubWindowModalType subWindowModalType = SubWindowModalType::TYPE_APPLICATION_MODALITY;
    WSError res = sProxy->NotifySubModalTypeChange(subWindowModalType);
    ASSERT_EQ(res, WSError::WS_OK);
    sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    res = sProxy->NotifySubModalTypeChange(subWindowModalType);
    ASSERT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    GTEST_LOG_(INFO) << "SessionProxyTest: NotifySubModalTypeChange end";
}

/**
 * @tc.name: GetCrossAxisState
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, GetCrossAxisState, TestSize.Level1)
{
    auto iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    auto sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);
    CrossAxisState state = CrossAxisState::STATE_CROSS;
    WSError res = sProxy->GetCrossAxisState(state);
    ASSERT_EQ(res, WSError::WS_OK);
}

/**
 * @tc.name: OnContainerModalEvent
 * @tc.desc: OnContainerModalEvent Test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, OnContainerModalEvent, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: OnContainerModalEvent start";
    auto iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    auto sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);
    WSError res = sProxy->OnContainerModalEvent("name", "value");
    ASSERT_EQ(res, WSError::WS_OK);
    GTEST_LOG_(INFO) << "SessionProxyTest: OnContainerModalEvent end";
}

/**
 * @tc.name: GetWaterfallMode
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, GetWaterfallMode, TestSize.Level1)
{
    auto iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    auto sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);
    bool isWaterfallMode = false;
    WSError res = sProxy->GetWaterfallMode(isWaterfallMode);
    ASSERT_EQ(res, WSError::WS_OK);
}

/**
 * @tc.name: NotifyFollowParentMultiScreenPolicy
 * @tc.desc: NotifyFollowParentMultiScreenPolicy test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, NotifyFollowParentMultiScreenPolicy, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: NotifyFollowParentMultiScreenPolicy start";
    auto sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    ASSERT_EQ(sProxy->NotifyFollowParentMultiScreenPolicy(true), WSError::WS_ERROR_IPC_FAILED);
    auto iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_EQ(sProxy->NotifyFollowParentMultiScreenPolicy(true), WSError::WS_OK);
    GTEST_LOG_(INFO) << "SessionProxyTest: NotifyFollowParentMultiScreenPolicy end";
}

/**
 * @tc.name: UpdateScreenshotAppEventRegistered
 * @tc.desc: UpdateScreenshotAppEventRegistered test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, UpdateScreenshotAppEventRegistered, Function | SmallTest | Level2)
{
    MockMessageParcel::ClearAllErrorFlag();
    auto sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    ASSERT_NE(sProxy, nullptr);
    auto ret = sProxy->UpdateScreenshotAppEventRegistered(0, true);
    EXPECT_EQ(ret, WMError::WM_ERROR_IPC_FAILED);

    auto iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);
    ret = sProxy->UpdateScreenshotAppEventRegistered(0, true);
    EXPECT_EQ(ret, WMError::WM_OK);

    MockMessageParcel::SetReadInt32ErrorFlag(true);
    ret = sProxy->UpdateScreenshotAppEventRegistered(0, true);
    EXPECT_EQ(ret, WMError::WM_ERROR_IPC_FAILED);

    MockMessageParcel::SetWriteBoolErrorFlag(true);
    ret = sProxy->UpdateScreenshotAppEventRegistered(0, true);
    EXPECT_EQ(ret, WMError::WM_ERROR_IPC_FAILED);

    MockMessageParcel::SetWriteInt32ErrorFlag(true);
    ret = sProxy->UpdateScreenshotAppEventRegistered(0, true);
    EXPECT_EQ(ret, WMError::WM_ERROR_IPC_FAILED);

    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    ret = sProxy->UpdateScreenshotAppEventRegistered(0, true);
    EXPECT_EQ(ret, WMError::WM_ERROR_IPC_FAILED);
    MockMessageParcel::ClearAllErrorFlag();
}

/**
 * @tc.name: UpdateAcrossDisplaysChangeRegistered
 * @tc.desc: UpdateAcrossDisplaysChangeRegistered test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, UpdateAcrossDisplaysChangeRegistered, Function | SmallTest | Level2)
{
    MockMessageParcel::ClearAllErrorFlag();
    auto sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    ASSERT_NE(sProxy, nullptr);
    auto ret = sProxy->UpdateAcrossDisplaysChangeRegistered(true);
    EXPECT_EQ(ret, WMError::WM_ERROR_IPC_FAILED);

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    sProxy = sptr<SessionProxy>::MakeSptr(remoteMocker);
    ASSERT_NE(sProxy, nullptr);
    ret = sProxy->UpdateAcrossDisplaysChangeRegistered(true);
    EXPECT_EQ(ret, WMError::WM_OK);

    MockMessageParcel::SetReadInt32ErrorFlag(true);
    ret = sProxy->UpdateAcrossDisplaysChangeRegistered(true);
    EXPECT_EQ(ret, WMError::WM_ERROR_IPC_FAILED);

    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    ret = sProxy->UpdateAcrossDisplaysChangeRegistered(true);
    EXPECT_EQ(ret, WMError::WM_ERROR_IPC_FAILED);
    remoteMocker->SetRequestResult(ERR_NONE);

    MockMessageParcel::SetWriteBoolErrorFlag(true);
    ret = sProxy->UpdateAcrossDisplaysChangeRegistered(true);
    EXPECT_EQ(ret, WMError::WM_ERROR_IPC_FAILED);

    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    ret = sProxy->UpdateAcrossDisplaysChangeRegistered(true);
    EXPECT_EQ(ret, WMError::WM_ERROR_IPC_FAILED);
    MockMessageParcel::ClearAllErrorFlag();
}

/**
 * @tc.name: UpdateAcrossDisplaysChangeRegistered
 * @tc.desc: UpdateAcrossDisplaysChangeRegistered test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, IsMainWindowFullScreenAcrossDisplays, Function | SmallTest | Level2)
{
    bool isAcrossDisplays = false;
    MockMessageParcel::ClearAllErrorFlag();
    auto sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    ASSERT_NE(sProxy, nullptr);
    auto ret = sProxy->IsMainWindowFullScreenAcrossDisplays(isAcrossDisplays);
    EXPECT_EQ(ret, WMError::WM_ERROR_IPC_FAILED);

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    sProxy = sptr<SessionProxy>::MakeSptr(remoteMocker);
    ASSERT_NE(sProxy, nullptr);
    ret = sProxy->IsMainWindowFullScreenAcrossDisplays(isAcrossDisplays);
    EXPECT_EQ(ret, WMError::WM_OK);

    MockMessageParcel::SetReadInt32ErrorFlag(true);
    ret = sProxy->IsMainWindowFullScreenAcrossDisplays(isAcrossDisplays);
    EXPECT_EQ(ret, WMError::WM_ERROR_IPC_FAILED);

    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    ret = sProxy->IsMainWindowFullScreenAcrossDisplays(isAcrossDisplays);
    EXPECT_EQ(ret, WMError::WM_ERROR_IPC_FAILED);
    remoteMocker->SetRequestResult(ERR_NONE);

    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    ret = sProxy->IsMainWindowFullScreenAcrossDisplays(isAcrossDisplays);
    EXPECT_EQ(ret, WMError::WM_ERROR_IPC_FAILED);
    MockMessageParcel::ClearAllErrorFlag();
}

/**
 * @tc.name: OnUpdateColorMode
 * @tc.desc: OnUpdateColorMode test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, OnUpdateColorMode, Function | SmallTest | Level2)
{
    std::string colorMode = "DARK";
    bool hasDarkRes = true;
    auto sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    ASSERT_NE(sProxy, nullptr);
    auto ret = sProxy->OnUpdateColorMode(colorMode, hasDarkRes);
    EXPECT_EQ(ret, WMError::WM_ERROR_IPC_FAILED);

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    sProxy = sptr<SessionProxy>::MakeSptr(remoteMocker);
    ASSERT_NE(sProxy, nullptr);
    ret = sProxy->OnUpdateColorMode(colorMode, hasDarkRes);
    EXPECT_EQ(ret, WMError::WM_OK);

    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    ret = sProxy->OnUpdateColorMode(colorMode, hasDarkRes);
    EXPECT_EQ(ret, WMError::WM_ERROR_IPC_FAILED);
    remoteMocker->SetRequestResult(ERR_NONE);

    MockMessageParcel::SetWriteBoolErrorFlag(true);
    ret = sProxy->OnUpdateColorMode(colorMode, hasDarkRes);
    EXPECT_EQ(ret, WMError::WM_ERROR_IPC_FAILED);

    MockMessageParcel::SetWriteStringErrorFlag(true);
    ret = sProxy->OnUpdateColorMode(colorMode, hasDarkRes);
    EXPECT_EQ(ret, WMError::WM_ERROR_IPC_FAILED);

    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    ret = sProxy->OnUpdateColorMode(colorMode, hasDarkRes);
    EXPECT_EQ(ret, WMError::WM_ERROR_IPC_FAILED);
    MockMessageParcel::SetWriteBoolErrorFlag(false);
    MockMessageParcel::SetWriteStringErrorFlag(false);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);
}

/**
 * @tc.name: GetTargetOrientationConfigInfo
 * @tc.desc: GetTargetOrientationConfigInfo test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, GetTargetOrientationConfigInfo, Function | SmallTest | Level2)
{
    auto iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    auto sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);

    std::map<Rosen::WindowType, Rosen::SystemBarProperty> targetProperties;
    Rosen::SystemBarProperty targetStatusBarProperty;
    targetProperties[Rosen::WindowType::WINDOW_TYPE_STATUS_BAR] = targetStatusBarProperty;

    std::map<Rosen::WindowType, Rosen::SystemBarProperty> currentProperties;
    Rosen::SystemBarProperty currentStatusBarProperty;
    currentProperties[Rosen::WindowType::WINDOW_TYPE_STATUS_BAR] = currentStatusBarProperty;
    WSError res = sProxy->GetTargetOrientationConfigInfo(Orientation::USER_ROTATION_PORTRAIT,
        targetProperties, currentProperties);
    ASSERT_EQ(res, WSError::WS_OK);
}

/**
 * @tc.name: ConvertOrientationAndRotation
 * @tc.desc: Test ConvertOrientationAndRotation behavior in various IPC scenarios
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, ConvertOrientationAndRotation, Function | SmallTest | Level1)
{
    auto mockRemote = sptr<MockIRemoteObject>::MakeSptr();
    auto sessionProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    RotationInfoType from = RotationInfoType::DISPLAY_ORIENTATION;
    RotationInfoType to = RotationInfoType::DISPLAY_ORIENTATION;
    int32_t value = 0;
    int32_t convertedValue = 0;

    // Case 1: Failed to write interface token
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED,
        sessionProxy->ConvertOrientationAndRotation(from, to, value, convertedValue));
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    // Case 2: Failed to write RotationInfoType
    MockMessageParcel::SetWriteUint32ErrorFlag(true);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED,
        sessionProxy->ConvertOrientationAndRotation(from, to, value, convertedValue));
    MockMessageParcel::SetWriteUint32ErrorFlag(false);

    // Case 3: Failed to write convert value
    MockMessageParcel::SetWriteInt32ErrorFlag(true);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED,
        sessionProxy->ConvertOrientationAndRotation(from, to, value, convertedValue));
    MockMessageParcel::SetWriteInt32ErrorFlag(false);

    // Case 4: remote is nullptr
    sptr<SessionProxy> nullProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED,
        nullProxy->ConvertOrientationAndRotation(from, to, value, convertedValue));

    // Case 5: Failed to send request
    mockRemote->sendRequestResult_ = ERR_TRANSACTION_FAILED;
    sptr<SessionProxy> failProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED,
        failProxy->ConvertOrientationAndRotation(from, to, value, convertedValue));

    // Case 6: Success
    mockRemote->sendRequestResult_ = ERR_NONE;
    sptr<SessionProxy> okProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    EXPECT_EQ(WSError::WS_OK,
        okProxy->ConvertOrientationAndRotation(from, to, value, convertedValue));
}

/**
 * @tc.name: KeyFrameAnimateEnd
 * @tc.desc: KeyFrameAnimateEnd test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, KeyFrameAnimateEnd, Function | SmallTest | Level2)
{
    auto iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    auto sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);
    ASSERT_EQ(sProxy->KeyFrameAnimateEnd(), WSError::WS_OK);
}

/**
 * @tc.name: UpdateKeyFrameCloneNode
 * @tc.desc: UpdateKeyFrameCloneNode test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, UpdateKeyFrameCloneNode, Function | SmallTest | Level2)
{
    auto iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    auto sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);
    auto rsKeyFrameNode = RSWindowKeyFrameNode::Create();
    ASSERT_NE(rsKeyFrameNode, nullptr);
    auto rsTransaction = std::make_shared<RSTransaction>();
    ASSERT_NE(rsTransaction, nullptr);
    ASSERT_EQ(sProxy->UpdateKeyFrameCloneNode(rsKeyFrameNode, rsTransaction), WSError::WS_OK);

    rsKeyFrameNode.reset();
    rsTransaction.reset();
    ASSERT_EQ(sProxy->UpdateKeyFrameCloneNode(rsKeyFrameNode, rsTransaction), WSError::WS_ERROR_IPC_FAILED);
}

/**
 * @tc.name: GetIsHighlighted
 * @tc.desc: GetIsHighlighted test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, GetIsHighlighted, Function | SmallTest | Level2)
{
    auto iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    auto sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);
    bool isHighlighted = false;
    ASSERT_EQ(sProxy->GetIsHighlighted(isHighlighted), WSError::WS_OK);
}

/**
 * @tc.name: SetSubWindowSource
 * @tc.desc: SetSubWindowSource test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, SetSubWindowSource, Function | SmallTest | Level2)
{
    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto res = sProxy->SetSubWindowSource(SubWindowSource::SUB_WINDOW_SOURCE_UNKNOWN);
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);

    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);
    sptr<SessionProxy> tempProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    res = tempProxy->SetSubWindowSource(SubWindowSource::SUB_WINDOW_SOURCE_UNKNOWN);
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);

    remoteMocker->SetRequestResult(1);
    res = sProxy->SetSubWindowSource(SubWindowSource::SUB_WINDOW_SOURCE_UNKNOWN);
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);

    remoteMocker->SetRequestResult(0);
    SubWindowSource source = SubWindowSource::SUB_WINDOW_SOURCE_UNKNOWN;
    EXPECT_EQ(sProxy->SetSubWindowSource(source), WSError::WS_OK);
}

/**
 * @tc.name: StartMovingWithCoordinate
 * @tc.desc: StartMovingWithCoordinate test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, StartMovingWithCoordinate, TestSize.Level2)
{
    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    WSError res = sProxy->StartMovingWithCoordinate(0, 0, 0, 0, 0);
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);
 
    sptr<SessionProxy> tempProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    res = tempProxy->StartMovingWithCoordinate(0, 0, 0, 0, 0);
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
 
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    res = sProxy->StartMovingWithCoordinate(0, 0, 0, 0, 0);
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    remoteMocker->SetRequestResult(ERR_NONE);
 
    MockMessageParcel::SetReadInt32ErrorFlag(true);
    res = sProxy->StartMovingWithCoordinate(0, 0, 0, 0, 0);
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    MockMessageParcel::SetReadInt32ErrorFlag(false);

    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    res = sProxy->StartMovingWithCoordinate(0, 0, 0, 0, 0);
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    MockMessageParcel::SetWriteUint64ErrorFlag(false);
 
    MockMessageParcel::ClearAllErrorFlag();
    res = sProxy->StartMovingWithCoordinate(-1, 0, 0, 0, 0);
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    res = sProxy->StartMovingWithCoordinate(0, -1, 0, 0, 0);
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    res = sProxy->StartMovingWithCoordinate(0, 0, -1, 0, 0);
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    res = sProxy->StartMovingWithCoordinate(0, 0, 0, -1, 0);
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);

    res = sProxy->StartMovingWithCoordinate(0, 0, 0, 0, 0);
    EXPECT_EQ(res, WSError::WS_OK);
}

/**
 * @tc.name: SetFrameRectForPartialZoomIn
 * @tc.desc: SetFrameRectForPartialZoomIn test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, SetFrameRectForPartialZoomIn, Function | SmallTest | Level2)
{
    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(remoteMocker);

    Rect frameRect;
    WSError res = sProxy->SetFrameRectForPartialZoomIn(frameRect);
    EXPECT_EQ(res, WSError::WS_OK);

    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    res = sProxy->SetFrameRectForPartialZoomIn(frameRect);
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    MockMessageParcel::SetWriteInt32ErrorFlag(true);
    res = sProxy->SetFrameRectForPartialZoomIn(frameRect);
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    MockMessageParcel::SetWriteInt32ErrorFlag(false);

    MockMessageParcel::SetWriteUint32ErrorFlag(true);
    res = sProxy->SetFrameRectForPartialZoomIn(frameRect);
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    MockMessageParcel::SetWriteUint32ErrorFlag(false);

    MockMessageParcel::SetReadInt32ErrorFlag(true);
    res = sProxy->SetFrameRectForPartialZoomIn(frameRect);
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    MockMessageParcel::SetReadInt32ErrorFlag(false);

    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    res = sProxy->SetFrameRectForPartialZoomIn(frameRect);
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    remoteMocker->SetRequestResult(ERR_NONE);

    MockMessageParcel::ClearAllErrorFlag();
}

/**
 * @tc.name: SetFrameRectForPartialZoomIn01
 * @tc.desc: SetFrameRectForPartialZoomIn test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, SetFrameRectForPartialZoomIn01, Function | SmallTest | Level2)
{
    Rect frameRect;
    auto sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    WSError res = sProxy->SetFrameRectForPartialZoomIn(frameRect);
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
}

/**
 * @tc.name: ChangeKeyboardEffectOption01
 * @tc.desc: ChangeKeyboardEffectOption test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, ChangeKeyboardEffectOption01, Function | SmallTest | Level2)
{
    KeyboardEffectOption effectOption;
    auto sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    WSError res = sProxy->ChangeKeyboardEffectOption(effectOption);
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
}

/**
 * @tc.name: UpdateFloatingBall
 * @tc.desc: UpdateFloatingBall
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, UpdateFloatingBall, Function | SmallTest | Level2)
{
    auto iRemoteObjectMocker = sptr<MockIRemoteObject>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    auto sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);
    FloatingBallTemplateInfo fbTemplateInfo;

    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    WMError res = sProxy->UpdateFloatingBall(fbTemplateInfo);
    ASSERT_EQ(res, WMError::WM_ERROR_IPC_FAILED);

    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);
    res = sProxy->UpdateFloatingBall(fbTemplateInfo);
    ASSERT_EQ(res, WMError::WM_OK);

    MockMessageParcel::SetWriteParcelableErrorFlag(true);
    ASSERT_EQ(WMError::WM_ERROR_IPC_FAILED, sProxy->UpdateFloatingBall(fbTemplateInfo));
    MockMessageParcel::SetWriteParcelableErrorFlag(false);

    sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    ASSERT_EQ(WMError::WM_ERROR_IPC_FAILED, sProxy->UpdateFloatingBall(fbTemplateInfo));

    iRemoteObjectMocker->sendRequestResult_ = 1;
    sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_EQ(WMError::WM_ERROR_IPC_FAILED, sProxy->UpdateFloatingBall(fbTemplateInfo));
}

/**
 * @tc.name: RestoreFbMainWindow
 * @tc.desc: RestoreFbMainWindow
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, RestoreFbMainWindow, Function | SmallTest | Level2)
{
    auto iRemoteObjectMocker = sptr<MockIRemoteObject>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    auto want = std::make_shared<AAFwk::Want>();
    ASSERT_NE(want, nullptr);
    auto sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);

    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    ASSERT_EQ(WMError::WM_ERROR_IPC_FAILED, sProxy->RestoreFbMainWindow(want));
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    MockMessageParcel::SetWriteParcelableErrorFlag(true);
    ASSERT_EQ(WMError::WM_ERROR_IPC_FAILED, sProxy->RestoreFbMainWindow(want));
    MockMessageParcel::SetWriteParcelableErrorFlag(false);

    WMError res = sProxy->RestoreFbMainWindow(want);
    ASSERT_EQ(res, WMError::WM_OK);

    sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    ASSERT_EQ(WMError::WM_ERROR_IPC_FAILED, sProxy->RestoreFbMainWindow(want));

    iRemoteObjectMocker->sendRequestResult_ = 1;
    sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_EQ(WMError::WM_ERROR_IPC_FAILED, sProxy->RestoreFbMainWindow(want));
}

/**
 * @tc.name: GetFloatingBallWindowId
 * @tc.desc: GetFloatingBallWindowId
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, GetFloatingBallWindowId, Function | SmallTest | Level2)
{
    auto iRemoteObjectMocker = sptr<MockIRemoteObject>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    auto sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);
    uint32_t windowId = 0;

    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    ASSERT_EQ(WMError::WM_ERROR_IPC_FAILED, sProxy->GetFloatingBallWindowId(windowId));
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    WMError res = sProxy->GetFloatingBallWindowId(windowId);
    ASSERT_EQ(res, WMError::WM_OK);

    sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    ASSERT_EQ(WMError::WM_ERROR_IPC_FAILED, sProxy->GetFloatingBallWindowId(windowId));

    iRemoteObjectMocker->sendRequestResult_ = 1;
    sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_EQ(WMError::WM_ERROR_IPC_FAILED, sProxy->GetFloatingBallWindowId(windowId));
}

/**
 * @tc.name: NotifyFloatingBallPrepareClose
 * @tc.desc: NotifyFloatingBallPrepareClose
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, NotifyFloatingBallPrepareClose, Function | SmallTest | Level2)
{
    auto iRemoteObjectMocker = sptr<MockIRemoteObject>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    auto sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);

    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    sProxy->NotifyFloatingBallPrepareClose();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    sProxy->NotifyFloatingBallPrepareClose();

    sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    sProxy->NotifyFloatingBallPrepareClose();

    iRemoteObjectMocker->sendRequestResult_ = 1;
    sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    sProxy->NotifyFloatingBallPrepareClose();
}

/**
 * @tc.name: TestUpdateGlobalDisplayRectFromClient
 * @tc.desc: Test UpdateGlobalDisplayRectFromClient behavior in various IPC scenarios
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, TestUpdateGlobalDisplayRectFromClient, Function | SmallTest | Level1)
{
    auto mockRemote = sptr<MockIRemoteObject>::MakeSptr();
    auto sessionProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    WSRect rect { 10, 20, 200, 100 };
    SizeChangeReason reason = SizeChangeReason::UNDEFINED;

    // Case 1: Failed to write interface token
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, sessionProxy->UpdateGlobalDisplayRectFromClient(rect, reason));
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    // Case 2: Failed to write rect
    MockMessageParcel::SetWriteInt32ErrorFlag(true);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, sessionProxy->UpdateGlobalDisplayRectFromClient(rect, reason));
    MockMessageParcel::SetWriteInt32ErrorFlag(false);

    // Case 3: Failed to write reason
    MockMessageParcel::SetWriteUint32ErrorFlag(true);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, sessionProxy->UpdateGlobalDisplayRectFromClient(rect, reason));
    MockMessageParcel::SetWriteUint32ErrorFlag(false);

    // Case 4: remote is nullptr
    sptr<SessionProxy> nullProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, nullProxy->UpdateGlobalDisplayRectFromClient(rect, reason));

    // Case 5: Failed to send request
    mockRemote->sendRequestResult_ = ERR_TRANSACTION_FAILED;
    sptr<SessionProxy> failProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, failProxy->UpdateGlobalDisplayRectFromClient(rect, reason));

    // Case 6: Success
    mockRemote->sendRequestResult_ = ERR_NONE;
    sptr<SessionProxy> okProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    EXPECT_EQ(WSError::WS_OK, okProxy->UpdateGlobalDisplayRectFromClient(rect, reason));
}

/**
 * @tc.name: NotifyWindowStatusDidChangeAfterShowWindow
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, NotifyWindowStatusDidChangeAfterShowWindow, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: NotifyWindowStatusDidChangeAfterShowWindow start";
    logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    auto mockRemote = sptr<MockIRemoteObject>::MakeSptr();

    auto sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    sProxy->NotifyWindowStatusDidChangeAfterShowWindow();
    EXPECT_TRUE(logMsg.find("remote is null") != std::string::npos);

    sProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    sProxy->NotifyWindowStatusDidChangeAfterShowWindow();
    EXPECT_TRUE(logMsg.find("WriteInterfaceToken failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    mockRemote->SetRequestResult(ERR_INVALID_DATA);
    sProxy->NotifyWindowStatusDidChangeAfterShowWindow();
    EXPECT_TRUE(logMsg.find("SendRequest failed") != std::string::npos);

    GTEST_LOG_(INFO) << "SessionProxyTest: NotifyWindowStatusDidChangeAfterShowWindow end";
}

/**
 * @tc.name: TestSetContentAspectRatio
 * @tc.desc: Test SetContentAspectRatio behavior in various IPC scenarios
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, TestSetContentAspectRatio, TestSize.Level1)
{
    auto mockRemote = sptr<MockIRemoteObject>::MakeSptr();
    auto sessionProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    float ratio = 1.5f;
    bool isPersistent = true;
    bool needUpdateRect = false;

    // Case 1: Failed to write interface token
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, sessionProxy->SetContentAspectRatio(ratio, isPersistent, needUpdateRect));
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    // Case 2: Failed to write ratio
    MockMessageParcel::SetWriteFloatErrorFlag(true);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, sessionProxy->SetContentAspectRatio(ratio, isPersistent, needUpdateRect));
    MockMessageParcel::SetWriteFloatErrorFlag(false);

    // Case 3: Failed to write isPersistent and needUpdateRect
    MockMessageParcel::SetWriteBoolErrorFlag(true);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, sessionProxy->SetContentAspectRatio(ratio, isPersistent, needUpdateRect));
    MockMessageParcel::SetWriteBoolErrorFlag(false);

    // Case 4: remote is nullptr
    sptr<SessionProxy> nullProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, nullProxy->SetContentAspectRatio(ratio, isPersistent, needUpdateRect));

    // Case 5: Failed to send request
    mockRemote->sendRequestResult_ = ERR_TRANSACTION_FAILED;
    sptr<SessionProxy> failProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, failProxy->SetContentAspectRatio(ratio, isPersistent, needUpdateRect));

    // Case 6: Success
    mockRemote->sendRequestResult_ = ERR_NONE;
    sptr<SessionProxy> okProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    EXPECT_EQ(WSError::WS_OK, okProxy->SetContentAspectRatio(ratio, isPersistent, needUpdateRect));
}

/**
 * @tc.name: TestSetDecorVisible
 * @tc.desc: Test SetDecorVisible behavior in various IPC scenarios
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, TestSetDecorVisible, TestSize.Level1)
{
    auto mockRemote = sptr<MockIRemoteObject>::MakeSptr();
    auto sessionProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    bool isVisible = true;

    // Case 1: Failed to write interface token
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, sessionProxy->SetDecorVisible(isVisible));
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    // Case 2: Failed to write isVisible
    MockMessageParcel::SetWriteBoolErrorFlag(true);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, sessionProxy->SetDecorVisible(isVisible));
    MockMessageParcel::SetWriteBoolErrorFlag(false);

    // Case 3: remote is nullptr
    sptr<SessionProxy> nullProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, nullProxy->SetDecorVisible(isVisible));

    // Case 4: Failed to send request
    mockRemote->sendRequestResult_ = ERR_TRANSACTION_FAILED;
    sptr<SessionProxy> failProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, failProxy->SetDecorVisible(isVisible));

    // Case 5: Success
    mockRemote->sendRequestResult_ = ERR_NONE;
    sptr<SessionProxy> okProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    EXPECT_EQ(WSError::WS_OK, okProxy->SetDecorVisible(isVisible));
}

/*
 * @tc.name: SetFloatNavigationEnabled
 * @tc.desc: Test SetFloatNavigationEnabled behavior in various IPC scenarios
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, SetFloatNavigationEnabled, TestSize.Level1)
{
    auto mockRemote = sptr<MockIRemoteObject>::MakeSptr();
    auto sessionProxy = sptr<SessionProxy>::MakeSptr(mockRemote);

    // Case 1: Failed to write interface token
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    EXPECT_EQ(WMError::WM_ERROR_IPC_FAILED, sessionProxy->SetFloatNavigationEnabled(true));
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    // Case 2: Failed to write isVisible
    MockMessageParcel::SetWriteBoolErrorFlag(true);
    EXPECT_EQ(WMError::WM_ERROR_IPC_FAILED, sessionProxy->SetFloatNavigationEnabled(true));
    MockMessageParcel::SetWriteBoolErrorFlag(false);

    // Case 3: remote is nullptr
    sptr<SessionProxy> nullProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    EXPECT_EQ(WMError::WM_ERROR_IPC_FAILED, nullProxy->SetFloatNavigationEnabled(true));

    // Case 4: Failed to send request
    mockRemote->sendRequestResult_ = ERR_TRANSACTION_FAILED;
    sptr<SessionProxy> failProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    EXPECT_EQ(WMError::WM_ERROR_IPC_FAILED, failProxy->SetFloatNavigationEnabled(true));

    // Case 5: Success
    mockRemote->sendRequestResult_ = ERR_NONE;
    sptr<SessionProxy> okProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    EXPECT_EQ(WMError::WM_OK, okProxy->SetFloatNavigationEnabled(true));
}

/**
 * @tc.name: NotifyIsFullScreenInForceSplitMode
 * @tc.desc: NotifyIsFullScreenInForceSplitMode test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, NotifyIsFullScreenInForceSplitMode, TestSize.Level3)
{
    auto mockRemote = sptr<MockIRemoteObject>::MakeSptr();
    auto sessionProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    bool isFullScreen = true;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetReadInt32ErrorFlag(true);
    sessionProxy->NotifyIsFullScreenInForceSplitMode(isFullScreen);
    MockMessageParcel::SetReadInt32ErrorFlag(false);

    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, sessionProxy->NotifyIsFullScreenInForceSplitMode(isFullScreen));
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    MockMessageParcel::SetWriteBoolErrorFlag(true);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, sessionProxy->NotifyIsFullScreenInForceSplitMode(isFullScreen));
    MockMessageParcel::SetWriteBoolErrorFlag(false);

    sptr<SessionProxy> nullProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, nullProxy->NotifyIsFullScreenInForceSplitMode(isFullScreen));

    mockRemote->sendRequestResult_ = ERR_TRANSACTION_FAILED;
    sptr<SessionProxy> failProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, failProxy->NotifyIsFullScreenInForceSplitMode(isFullScreen));

    mockRemote->sendRequestResult_ = ERR_NONE;
    sptr<SessionProxy> okProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    EXPECT_EQ(WSError::WS_OK, okProxy->NotifyIsFullScreenInForceSplitMode(isFullScreen));
}

/**
 * @tc.name: RestartApp
 * @tc.desc: RestartApp test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, RestartApp, TestSize.Level3)
{
    auto mockRemote = sptr<MockIRemoteObject>::MakeSptr();
    auto sessionProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    std::shared_ptr<AAFwk::Want> want = nullptr;

    MockMessageParcel::ClearAllErrorFlag();
    EXPECT_EQ(WSError::WS_ERROR_INVALID_PARAM, sessionProxy->RestartApp(want));

    want = std::make_shared<AAFwk::Want>();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, sessionProxy->RestartApp(want));
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    MockMessageParcel::SetWriteParcelableErrorFlag(true);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, sessionProxy->RestartApp(want));
    MockMessageParcel::SetWriteParcelableErrorFlag(false);

    sptr<SessionProxy> nullProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, nullProxy->RestartApp(want));

    mockRemote->sendRequestResult_ = ERR_TRANSACTION_FAILED;
    sptr<SessionProxy> failProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, failProxy->RestartApp(want));

    mockRemote->sendRequestResult_ = ERR_NONE;
    sptr<SessionProxy> okProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    EXPECT_EQ(WSError::WS_OK, okProxy->RestartApp(want));
    MockMessageParcel::ClearAllErrorFlag();
}

/**
 * @tc.name: NotifyPageEnable
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, NotifyPageEnable, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: NotifyPageEnable start";
    sptr<IRemoteObject> iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    sptr<SessionProxy> sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);
    auto res = sProxy->NotifyPageEnable("enter", "HomePage");
    ASSERT_EQ(res, WSError::WS_OK);
    GTEST_LOG_(INFO) << "SessionProxyTest: NotifyPageEnable end";
}

/**
 * @tc.name: NotifyPageEnable01
 * @tc.desc: ShouldReturnIpcFailed_WhenWriteInterfaceTokenFails
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, NotifyPageEnable01, TestSize.Level1)
{
    auto iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    auto sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);
    
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto res = sProxy->NotifyPageEnable("enter", "HomePage");
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
    MockMessageParcel::ClearAllErrorFlag();
}

/**
 * @tc.name: NotifyPageEnable02
 * @tc.desc: NotifyPageEnable_ShouldReturnIpcFailed_WhenRemoteIsNull
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, NotifyPageEnable02, TestSize.Level1)
{
    auto sProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    ASSERT_NE(sProxy, nullptr);
    auto res = sProxy->NotifyPageEnable("enter", "HomePage");
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
}

/**
 * @tc.name: NotifyPageEnable03
 * @tc.desc: ShouldReturnIpcFailed_WhenSendRequestFails
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, NotifyPageEnable03, TestSize.Level1)
{
    auto mockRemote = sptr<MockIRemoteObject>::MakeSptr();
    mockRemote->sendRequestResult_ = ERR_TRANSACTION_FAILED;
    auto sProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    ASSERT_NE(sProxy, nullptr);
    auto res = sProxy->NotifyPageEnable("enter", "HomePage");
    EXPECT_EQ(res, WSError::WS_ERROR_IPC_FAILED);
}

/**
 * @tc.name: NotifyFloatViewPrepareClose
 * @tc.desc: NotifyFloatViewPrepareClose test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, NotifyFloatViewPrepareClose, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: NotifyFloatViewPrepareClose start";
    auto iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    auto sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);

    // Case 1: Failed to write interface token
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    sProxy->NotifyFloatViewPrepareClose();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    // Case 2: Remote is null
    sptr<SessionProxy> nullProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    ASSERT_NE(nullProxy, nullptr);
    nullProxy->NotifyFloatViewPrepareClose();

    // Case 3: Failed to send request
    auto mockRemote = sptr<MockIRemoteObject>::MakeSptr();
    mockRemote->sendRequestResult_ = ERR_TRANSACTION_FAILED;
    auto failProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    ASSERT_NE(failProxy, nullptr);
    failProxy->NotifyFloatViewPrepareClose();

    // Case 4: Success
    mockRemote->sendRequestResult_ = ERR_NONE;
    auto okProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    ASSERT_NE(okProxy, nullptr);
    okProxy->NotifyFloatViewPrepareClose();

    GTEST_LOG_(INFO) << "SessionProxyTest: NotifyFloatViewPrepareClose end";
}

/**
 * @tc.name: UpdateFloatView
 * @tc.desc: UpdateFloatView test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, UpdateFloatView, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: UpdateFloatView start";
    auto iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    auto sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, (nullptr));
    FloatViewTemplateInfo fvTemplateInfo;

    // Case 1: Failed to write interface token
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto res = sProxy->UpdateFloatView(fvTemplateInfo);
    EXPECT_EQ(res, WMError::WM_ERROR_IPC_FAILED);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    // Case 2: Failed to write parcelable
    MockMessageParcel::SetWriteParcelableErrorFlag(true);
    res = sProxy->UpdateFloatView(fvTemplateInfo);
    EXPECT_EQ(res, WMError::WM_ERROR_IPC_FAILED);
    MockMessageParcel::SetWriteParcelableErrorFlag(false);

    // Case 3: Remote is null
    sptr<SessionProxy> nullProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    ASSERT_NE(nullProxy, nullptr);
    res = nullProxy->UpdateFloatView(fvTemplateInfo);
    EXPECT_EQ(res, WMError::WM_ERROR_IPC_FAILED);

    // Case 4: Failed to send request
    auto mockRemote = sptr<MockIRemoteObject>::MakeSptr();
    mockRemote->sendRequestResult_ = ERR_TRANSACTION_FAILED;
    auto failProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    ASSERT_NE(failProxy, nullptr);
    res = failProxy->UpdateFloatView(fvTemplateInfo);
    EXPECT_EQ(res, WMError::WM_ERROR_IPC_FAILED);

    // Case 5: Failed to read reply
    MockMessageParcel::SetReadInt32ErrorFlag(true);
    res = sProxy->UpdateFloatView(fvTemplateInfo);
    EXPECT_EQ(res, WMError::WM_ERROR_IPC_FAILED);
    MockMessageParcel::SetReadInt32ErrorFlag(false);

    // Case 6: Success
    MockMessageParcel::ClearAllErrorFlag();
    mockRemote->sendRequestResult_ = ERR_NONE;
    auto okProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    ASSERT_NE(okProxy, nullptr);
    res = okProxy->UpdateFloatView(fvTemplateInfo);
    EXPECT_EQ(res, WMError::WM_OK);

    GTEST_LOG_(INFO) << "SessionProxyTest: UpdateFloatView end";
}

/**
 * @tc.name: RestoreFloatViewMainWindow
 * @tc.desc: RestoreFloatViewMainWindow test
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, RestoreFloatViewMainWindow, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyTest: RestoreFloatViewMainWindow start";
    auto iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    auto sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);
    std::shared_ptr<AAFwk::WantParams> wantParams = std::shared_ptr<AAFwk::WantParams>();

    // Case 1: Failed to write interface token
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto res = sProxy->RestoreFloatViewMainWindow(wantParams);
    EXPECT_EQ(res, WMError::WM_ERROR_IPC_FAILED);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    // Case 2: Failed to write parcelable
    MockMessageParcel::SetWriteParcelableErrorFlag(true);
    res = sProxy->RestoreFloatViewMainWindow(wantParams);
    EXPECT_EQ(res, WMError::WM_ERROR_IPC_FAILED);
    MockMessageParcel::SetWriteParcelableErrorFlag(false);

    // Case 3: Remote is null
    sptr<SessionProxy> nullProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    ASSERT_NE(nullProxy, nullptr);
    res = nullProxy->RestoreFloatViewMainWindow(wantParams);
    EXPECT_EQ(res, WMError::WM_ERROR_IPC_FAILED);

    // Case 4: Failed to send request
    auto mockRemote = sptr<MockIRemoteObject>::MakeSptr();
    mockRemote->sendRequestResult_ = ERR_TRANSACTION_FAILED;
    auto failProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    ASSERT_NE(failProxy, nullptr);
    res = failProxy->RestoreFloatViewMainWindow(wantParams);
    EXPECT_EQ(res, WMError::WM_ERROR_IPC_FAILED);

    // Case 5: Failed to read reply
    MockMessageParcel::SetReadInt32ErrorFlag(true);
    res = sProxy->RestoreFloatViewMainWindow(wantParams);
    EXPECT_EQ(res, WMError::WM_ERROR_IPC_FAILED);
    MockMessageParcel::SetReadInt32ErrorFlag(false);

    // Case 6: Success
    MockMessageParcel::ClearAllErrorFlag();
    mockRemote->sendRequestResult_ = ERR_NONE;
    auto okProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    ASSERT_NE(okProxy, nullptr);
    res = okProxy->RestoreFloatViewMainWindow(wantParams);
    EXPECT_EQ(res, WMError::WM_OK);

    GTEST_LOG_(INFO) << "SessionProxyTest: RestoreFloatViewMainWindow end";
}

/**
 * @tc.name: TestOnSessionEvent_RecoverSuccess
 * @tc.desc: Verify OnSessionEvent with EVENT_RECOVER writes duration and delay via WriteEventParam
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, TestOnSessionEvent_RecoverSuccess, TestSize.Level1)
{
    auto mockRemote = sptr<MockIRemoteObject>::MakeSptr();
    mockRemote->sendRequestResult_ = ERR_NONE;
    auto sessionProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    SessionEvent event = SessionEvent::EVENT_RECOVER;
    SessionEventParam param;
    param.snapshotAnimationConfig_.duration = 300;
    param.snapshotAnimationConfig_.delay = 50;

    // EVENT_RECOVER writes duration(int64) + delay(int64), no waterfall/titleButton
    EXPECT_EQ(WSError::WS_OK, sessionProxy->OnSessionEvent(event, param));
}

/**
 * @tc.name: TestOnSessionEvent_RecoverWriteInt64Failed
 * @tc.desc: Verify OnSessionEvent with EVENT_RECOVER fails when WriteInt64 fails
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, TestOnSessionEvent_RecoverWriteInt64Failed, TestSize.Level1)
{
    auto mockRemote = sptr<MockIRemoteObject>::MakeSptr();
    auto sessionProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    SessionEvent event = SessionEvent::EVENT_RECOVER;
    SessionEventParam param;

    MockMessageParcel::SetWriteInt64ErrorFlag(true);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, sessionProxy->OnSessionEvent(event, param));
    MockMessageParcel::SetWriteInt64ErrorFlag(false);
}

/**
 * @tc.name: TestOnSessionEvent_MaximizeWriteInt64Failed
 * @tc.desc: Verify OnSessionEvent with EVENT_MAXIMIZE fails when WriteInt64 (duration/delay) fails
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, TestOnSessionEvent_MaximizeWriteInt64Failed, TestSize.Level1)
{
    auto mockRemote = sptr<MockIRemoteObject>::MakeSptr();
    auto sessionProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    SessionEvent event = SessionEvent::EVENT_MAXIMIZE;
    SessionEventParam param;

    MockMessageParcel::SetWriteInt64ErrorFlag(true);
    EXPECT_EQ(WSError::WS_ERROR_IPC_FAILED, sessionProxy->OnSessionEvent(event, param));
    MockMessageParcel::SetWriteInt64ErrorFlag(false);
}

/**
 * @tc.name: TestOnSessionEvent_MaximizeWithSnapshotConfig
 * @tc.desc: Verify OnSessionEvent with EVENT_MAXIMIZE and valid SnapshotAnimationConfig succeeds
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, TestOnSessionEvent_MaximizeWithSnapshotConfig, TestSize.Level1)
{
    auto mockRemote = sptr<MockIRemoteObject>::MakeSptr();
    mockRemote->sendRequestResult_ = ERR_NONE;
    auto sessionProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    SessionEvent event = SessionEvent::EVENT_MAXIMIZE;
    SessionEventParam param;
    param.waterfallResidentState = 1;
    param.titleButtonEventType_ = 2;
    param.snapshotAnimationConfig_.duration = 200;
    param.snapshotAnimationConfig_.delay = 100;

    EXPECT_EQ(WSError::WS_OK, sessionProxy->OnSessionEvent(event, param));
}

/**
 * @tc.name: TestOnSessionEvent_OtherEventNoExtraParams
 * @tc.desc: Verify OnSessionEvent with event that writes no extra params (e.g. EVENT_CLOSE)
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, TestOnSessionEvent_OtherEventNoExtraParams, TestSize.Level1)
{
    auto mockRemote = sptr<MockIRemoteObject>::MakeSptr();
    mockRemote->sendRequestResult_ = ERR_NONE;
    auto sessionProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    SessionEvent event = SessionEvent::EVENT_CLOSE;
    SessionEventParam param;

    EXPECT_EQ(WSError::WS_OK, sessionProxy->OnSessionEvent(event, param));
}

/**
 * @tc.name: StartMoveWindowRoundTrip
 * @tc.desc: Verify the proxy sends a synchronous start-move request and returns the remote result.
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, StartMoveWindowRoundTrip, TestSize.Level1)
{
    auto remote = sptr<RemoteObjectMocker>::MakeSptr();
    auto proxy = sptr<SessionProxy>::MakeSptr(remote);
    for (auto result : { WSError::WS_OK, WSError::WS_ERROR_REPEAT_OPERATION }) {
        EXPECT_CALL(*remote, SendRequest(_, _, _, _))
            .WillOnce([result](uint32_t, MessageParcel&, MessageParcel& reply, MessageOption& option) {
                EXPECT_EQ(option.GetFlags(), MessageOption::TF_SYNC);
                const auto value = static_cast<int32_t>(result);
                // This suite mocks WriteInt32, so put the reply bytes directly into the parcel.
                EXPECT_TRUE(reply.WriteBuffer(&value, sizeof(value)));
                return ERR_NONE;
            });
        EXPECT_EQ(proxy->StartMoveWindow(), result);
    }
}

/**
 * @tc.name: StartMoveWindowHandlesIpcFailures
 * @tc.desc: Verify token, remote object and transport failures.
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, StartMoveWindowHandlesIpcFailures, TestSize.Level1)
{
    auto remote = sptr<RemoteObjectMocker>::MakeSptr();
    auto proxy = sptr<SessionProxy>::MakeSptr(remote);
    EXPECT_CALL(*remote, SendRequest(_, _, _, _)).Times(0);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    EXPECT_EQ(proxy->StartMoveWindow(), WSError::WS_ERROR_IPC_FAILED);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);
    testing::Mock::VerifyAndClearExpectations(remote.GetRefPtr());

    auto nullProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    EXPECT_EQ(nullProxy->StartMoveWindow(), WSError::WS_ERROR_IPC_FAILED);

    EXPECT_CALL(*remote, SendRequest(_, _, _, _)).WillOnce(Return(ERR_TRANSACTION_FAILED));
    EXPECT_EQ(proxy->StartMoveWindow(), WSError::WS_ERROR_IPC_FAILED);
}

/**
 * @tc.name: StartMovingWithOptionsWritesOptionsAndHandlesIpcFailures
 * @tc.desc: Verify StartMovingWithOptions serializes options and reports IPC failures
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, StartMovingWithOptionsWritesOptionsAndHandlesIpcFailures, TestSize.Level1)
{
    auto mockRemote = sptr<MockIRemoteObject>::MakeSptr();
    auto sessionProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    StartMovingOptions options;
    options.needFocused = false;
    options.avoidRect = { 1, 2, 3, 4 };

    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    EXPECT_EQ(sessionProxy->StartMovingWithOptions(options), WMError::WM_ERROR_IPC_FAILED);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    MockMessageParcel::SetWriteBoolErrorFlag(true);
    EXPECT_EQ(sessionProxy->StartMovingWithOptions(options), WMError::WM_ERROR_IPC_FAILED);
    MockMessageParcel::SetWriteBoolErrorFlag(false);

    MockMessageParcel::SetWriteInt32ErrorFlag(true);
    EXPECT_EQ(sessionProxy->StartMovingWithOptions(options), WMError::WM_ERROR_IPC_FAILED);
    MockMessageParcel::SetWriteInt32ErrorFlag(false);

    MockMessageParcel::SetWriteUint32ErrorFlag(true);
    EXPECT_EQ(sessionProxy->StartMovingWithOptions(options), WMError::WM_ERROR_IPC_FAILED);
    MockMessageParcel::SetWriteUint32ErrorFlag(false);

    sptr<SessionProxy> nullProxy = sptr<SessionProxy>::MakeSptr(nullptr);
    EXPECT_EQ(nullProxy->StartMovingWithOptions(options), WMError::WM_ERROR_IPC_FAILED);

    mockRemote->sendRequestResult_ = ERR_TRANSACTION_FAILED;
    EXPECT_EQ(sessionProxy->StartMovingWithOptions(options), WMError::WM_ERROR_IPC_FAILED);

    mockRemote->sendRequestResult_ = ERR_NONE;
    EXPECT_EQ(sessionProxy->StartMovingWithOptions(options), WMError::WM_OK);
}

 /**
 * @tc.name: StartMovingWithOptionsHandlesLaterRectWriteFailures
 * @tc.desc: Verify rect serialization failure is handled for the second int32 and second uint32 fields
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, StartMovingWithOptionsHandlesLaterRectWriteFailures, TestSize.Level1)
{
    auto mockRemote = sptr<MockIRemoteObject>::MakeSptr();
    auto sessionProxy = sptr<SessionProxy>::MakeSptr(mockRemote);
    StartMovingOptions options;
    options.avoidRect = { 1, 2, 3, 4 };

    MockMessageParcel::SetWriteInt32ErrorCount(1);
    MockMessageParcel::SetWriteInt32ErrorFlag(true);
    EXPECT_EQ(sessionProxy->StartMovingWithOptions(options), WMError::WM_ERROR_IPC_FAILED);
    MockMessageParcel::SetWriteInt32ErrorFlag(false);
    MockMessageParcel::SetWriteInt32ErrorCount(0);

    MockMessageParcel::SetWriteUint32ErrorCount(1);
    MockMessageParcel::SetWriteUint32ErrorFlag(true);
    EXPECT_EQ(sessionProxy->StartMovingWithOptions(options), WMError::WM_ERROR_IPC_FAILED);
    MockMessageParcel::SetWriteUint32ErrorFlag(false);
    MockMessageParcel::SetWriteUint32ErrorCount(0);
}

/**
 * @tc.name: BackgroundUsesSyncTransport
 * @tc.desc: Verify the main-window hide (Background) request is sent synchronously, so the
 *           caller blocks until the service side acknowledges, matching the show (Foreground) path.
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, BackgroundUsesSyncTransport, TestSize.Level1)
{
    auto remote = sptr<RemoteObjectMocker>::MakeSptr();
    auto proxy = sptr<SessionProxy>::MakeSptr(remote);
    EXPECT_CALL(*remote, SendRequest(_, _, _, _))
        .WillOnce([](uint32_t, MessageParcel&, MessageParcel&, MessageOption& option) {
            EXPECT_EQ(option.GetFlags(), MessageOption::TF_SYNC);
            return ERR_NONE;
        });
    EXPECT_EQ(proxy->Background(true, "", false), WSError::WS_OK);
}

/**
 * @tc.name: ShowHideUseSyncTransportInOrder
 * @tc.desc: Verify the client issues show (Foreground) then hide (Background) in order and both
 *           use synchronous transport. This is the same-thread ordering precondition: with sync IPC
 *           and a FIFO server handler, the call order on the client is preserved on the server.
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyTest2, ShowHideUseSyncTransportInOrder, TestSize.Level1)
{
    auto remote = sptr<RemoteObjectMocker>::MakeSptr();
    auto proxy = sptr<SessionProxy>::MakeSptr(remote);
    InSequence seq;
    EXPECT_CALL(*remote, SendRequest(_, _, _, _))
        .WillOnce([](uint32_t, MessageParcel&, MessageParcel&, MessageOption& option) {
            EXPECT_EQ(option.GetFlags(), MessageOption::TF_SYNC);
            return ERR_NONE;
        });
    EXPECT_CALL(*remote, SendRequest(_, _, _, _))
        .WillOnce([](uint32_t, MessageParcel&, MessageParcel&, MessageOption& option) {
            EXPECT_EQ(option.GetFlags(), MessageOption::TF_SYNC);
            return ERR_NONE;
        });
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    EXPECT_EQ(proxy->Foreground(property, true, "", false), WSError::WS_OK);
    EXPECT_EQ(proxy->Background(true, "", false), WSError::WS_OK);
}
} // namespace
} // namespace Rosen
} // namespace OHOS