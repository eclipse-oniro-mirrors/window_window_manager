/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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

#include "iremote_object_mocker.h"
#include "mock_message_parcel.h"
#include "session_ipc_interface_code.h"
#include "session_proxy.h"
#include "ws_common.h"
#include <gtest/gtest.h>
#include <limits>

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {
// defined in session_proxy.cpp (external linkage); declared here for direct unit testing
void ReadLastDragRatioMap(MessageParcel& reply, sptr<WindowSessionProperty> property);

class SessionProxyPropertyTest : public testing::Test {
public:
    SessionProxyPropertyTest() {}
    ~SessionProxyPropertyTest() {}
};

namespace {

/**
 * @tc.name: UpdateSessionPropertyByAction01
 * @tc.desc: UpdateSessionPropertyByAction
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyPropertyTest, UpdateSessionPropertyByAction01, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyPropertyTest: UpdateSessionPropertyByAction01 start";
    sptr<IRemoteObject> iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    auto sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);
    WMError res = sProxy->UpdateSessionPropertyByAction(nullptr, WSPropertyChangeAction::ACTION_UPDATE_KEEP_SCREEN_ON);
    ASSERT_EQ(res, WMError::WM_OK);
    GTEST_LOG_(INFO) << "SessionProxyPropertyTest: UpdateSessionPropertyByAction01 end";
}

/**
 * @tc.name: UpdateSessionPropertyByAction02
 * @tc.desc: UpdateSessionPropertyByAction
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyPropertyTest, UpdateSessionPropertyByAction02, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SessionProxyPropertyTest: UpdateSessionPropertyByAction02 start";
    sptr<IRemoteObject> iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    ASSERT_NE(iRemoteObjectMocker, nullptr);
    auto sProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sProxy, nullptr);
    WMError res = sProxy->UpdateSessionPropertyByAction(nullptr, WSPropertyChangeAction::ACTION_UPDATE_TURN_SCREEN_ON);
    ASSERT_EQ(res, WMError::WM_OK);
    GTEST_LOG_(INFO) << "SessionProxyPropertyTest: UpdateSessionPropertyByAction02 end";
}

/**
 * @tc.name: UpdateSessionPropertyByAction
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyPropertyTest, UpdateSessionPropertyByAction, TestSize.Level1)
{
    MockMessageParcel::ClearAllErrorFlag();
    sptr<IRemoteObject> iRemoteObjectMocker = sptr<IRemoteObjectMocker>::MakeSptr();
    auto sessionProxy = sptr<SessionProxy>::MakeSptr(iRemoteObjectMocker);
    ASSERT_NE(sessionProxy, nullptr);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    ASSERT_EQ(
        WMError::WM_ERROR_IPC_FAILED,
        sessionProxy->UpdateSessionPropertyByAction(nullptr, WSPropertyChangeAction::ACTION_UPDATE_KEEP_SCREEN_ON));
    MockMessageParcel::ClearAllErrorFlag();

    MockMessageParcel::SetWriteUint32ErrorFlag(true);
    ASSERT_EQ(
        WMError::WM_ERROR_IPC_FAILED,
        sessionProxy->UpdateSessionPropertyByAction(nullptr, WSPropertyChangeAction::ACTION_UPDATE_KEEP_SCREEN_ON));
    MockMessageParcel::ClearAllErrorFlag();

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    MockMessageParcel::SetWriteBoolErrorFlag(true);
    ASSERT_EQ(
        WMError::WM_ERROR_IPC_FAILED,
        sessionProxy->UpdateSessionPropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_KEEP_SCREEN_ON));
    MockMessageParcel::ClearAllErrorFlag();

    MockMessageParcel::SetWriteBoolErrorFlag(false);
    ASSERT_EQ(
        WMError::WM_OK,
        sessionProxy->UpdateSessionPropertyByAction(property, WSPropertyChangeAction::ACTION_UPDATE_KEEP_SCREEN_ON));
    MockMessageParcel::ClearAllErrorFlag();

    MockMessageParcel::SetWriteBoolErrorFlag(true);
    ASSERT_EQ(
        WMError::WM_ERROR_IPC_FAILED,
        sessionProxy->UpdateSessionPropertyByAction(nullptr, WSPropertyChangeAction::ACTION_UPDATE_KEEP_SCREEN_ON));
    MockMessageParcel::ClearAllErrorFlag();

    MockMessageParcel::SetWriteBoolErrorFlag(false);
    ASSERT_EQ(
        WMError::WM_OK,
        sessionProxy->UpdateSessionPropertyByAction(nullptr, WSPropertyChangeAction::ACTION_UPDATE_KEEP_SCREEN_ON));
    MockMessageParcel::ClearAllErrorFlag();
}

/**
 * @tc.name: ReadLastDragRatioMap01
 * @tc.desc: valid entries are deserialized into lastDragRatioMap
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyPropertyTest, ReadLastDragRatioMap01, TestSize.Level1)
{
    MessageParcel reply;
    reply.WriteUint32(2); // lastDragRatioMap size
    reply.WriteUint32(static_cast<uint32_t>(SelectMode::WIDE_MODE));
    reply.WriteFloat(0.4f);
    reply.WriteUint32(static_cast<uint32_t>(SelectMode::SQUARE_MODE));
    reply.WriteFloat(0.6f);

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    ReadLastDragRatioMap(reply, property);

    auto lastDragRatioMap = property->GetLastDragRatioMap();
    ASSERT_EQ(lastDragRatioMap.size(), 2); // WIDE_MODE + SQUARE_MODE
    EXPECT_FLOAT_EQ(lastDragRatioMap[SelectMode::WIDE_MODE], 0.4f);
    EXPECT_FLOAT_EQ(lastDragRatioMap[SelectMode::SQUARE_MODE], 0.6f);
}

/**
 * @tc.name: ReadLastDragRatioMap02
 * @tc.desc: entries with invalid selectMode are filtered while the stream stays aligned
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyPropertyTest, ReadLastDragRatioMap02, TestSize.Level1)
{
    constexpr uint32_t invalidSelectMode = 99;
    MessageParcel reply;
    reply.WriteUint32(3); // lastDragRatioMap size
    reply.WriteUint32(static_cast<uint32_t>(SelectMode::WIDE_MODE));
    reply.WriteFloat(0.4f);
    reply.WriteUint32(invalidSelectMode);
    reply.WriteFloat(0.7f);
    reply.WriteUint32(static_cast<uint32_t>(SelectMode::SQUARE_MODE));
    reply.WriteFloat(0.6f);

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    ReadLastDragRatioMap(reply, property);

    auto lastDragRatioMap = property->GetLastDragRatioMap();
    ASSERT_EQ(lastDragRatioMap.size(), 2); // invalid entry filtered
    EXPECT_EQ(lastDragRatioMap.count(static_cast<SelectMode>(invalidSelectMode)), 0);
    EXPECT_FLOAT_EQ(lastDragRatioMap[SelectMode::WIDE_MODE], 0.4f);
    EXPECT_FLOAT_EQ(lastDragRatioMap[SelectMode::SQUARE_MODE], 0.6f);
}

/**
 * @tc.name: ReadLastDragRatioMap03
 * @tc.desc: truncated parcel drops the whole map and keeps property untouched
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyPropertyTest, ReadLastDragRatioMap03, TestSize.Level1)
{
    MessageParcel reply;
    reply.WriteUint32(2); // claims two entries but only one is present
    reply.WriteUint32(static_cast<uint32_t>(SelectMode::WIDE_MODE));
    reply.WriteFloat(0.4f);

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    property->SetLastDragRatioMap({ { SelectMode::SQUARE_MODE, 0.6f } });
    ReadLastDragRatioMap(reply, property);

    // entry read failure: no partial write, existing map kept as is
    auto lastDragRatioMap = property->GetLastDragRatioMap();
    ASSERT_EQ(lastDragRatioMap.size(), 1);
    EXPECT_FLOAT_EQ(lastDragRatioMap[SelectMode::SQUARE_MODE], 0.6f);
}

/**
 * @tc.name: ReadLastDragRatioMap04
 * @tc.desc: size read failure and out-of-range size skip writing
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyPropertyTest, ReadLastDragRatioMap04, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);

    // empty parcel: size read fails
    MessageParcel emptyParcel;
    ReadLastDragRatioMap(emptyParcel, property);
    EXPECT_EQ(property->GetLastDragRatioMap().size(), 0);

    // zero size: skip
    MessageParcel zeroSizeParcel;
    zeroSizeParcel.WriteUint32(0);
    ReadLastDragRatioMap(zeroSizeParcel, property);
    EXPECT_EQ(property->GetLastDragRatioMap().size(), 0);

    // oversize: skip
    MessageParcel oversizeParcel;
    oversizeParcel.WriteUint32(LAST_DRAG_RATIO_MAP_MAX_SIZE + 1);
    for (uint32_t i = 0; i <= LAST_DRAG_RATIO_MAP_MAX_SIZE; i++) {
        oversizeParcel.WriteUint32(static_cast<uint32_t>(SelectMode::WIDE_MODE));
        oversizeParcel.WriteFloat(0.4f);
    }
    ReadLastDragRatioMap(oversizeParcel, property);
    EXPECT_EQ(property->GetLastDragRatioMap().size(), 0);
}

/**
 * @tc.name: ReadLastDragRatioMap05
 * @tc.desc: entries with ratio outside [SMALL_SPLIT_RATIO, LARGE_SPLIT_RATIO] or NaN are filtered
 *          while the stream stays aligned; boundary ratios are kept
 * @tc.type: FUNC
 */
HWTEST_F(SessionProxyPropertyTest, ReadLastDragRatioMap05, TestSize.Level1)
{
    MessageParcel reply;
    reply.WriteUint32(2); // lastDragRatioMap size
    reply.WriteUint32(static_cast<uint32_t>(SelectMode::WIDE_MODE));
    reply.WriteFloat(0.75f); // above LARGE_SPLIT_RATIO: filtered
    reply.WriteUint32(static_cast<uint32_t>(SelectMode::SQUARE_MODE));
    reply.WriteFloat(0.2f); // below SMALL_SPLIT_RATIO: filtered

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    ReadLastDragRatioMap(reply, property);
    EXPECT_EQ(property->GetLastDragRatioMap().size(), 0);

    // NaN ratio is filtered, boundary ratios are kept
    MessageParcel nanParcel;
    nanParcel.WriteUint32(3);
    nanParcel.WriteUint32(static_cast<uint32_t>(SelectMode::WIDE_MODE));
    nanParcel.WriteFloat(std::numeric_limits<float>::quiet_NaN());
    nanParcel.WriteUint32(static_cast<uint32_t>(SelectMode::SQUARE_MODE));
    nanParcel.WriteFloat(SMALL_SPLIT_RATIO);
    nanParcel.WriteUint32(static_cast<uint32_t>(SelectMode::WIDE_MODE));
    nanParcel.WriteFloat(LARGE_SPLIT_RATIO);
    ReadLastDragRatioMap(nanParcel, property);

    auto lastDragRatioMap = property->GetLastDragRatioMap();
    ASSERT_EQ(lastDragRatioMap.size(), 2);
    EXPECT_FLOAT_EQ(lastDragRatioMap[SelectMode::SQUARE_MODE], SMALL_SPLIT_RATIO);
    EXPECT_FLOAT_EQ(lastDragRatioMap[SelectMode::WIDE_MODE], LARGE_SPLIT_RATIO);
}
} // namespace
} // namespace Rosen
} // namespace OHOS
