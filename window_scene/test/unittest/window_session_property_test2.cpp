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
#include <message_parcel.h>
#include <limits>
#include "window_session_property.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {
// defined in session_proxy.cpp (external linkage); declared here for direct unit testing.
// data-driven ReadLastDragRatioMap cases live in this target because
// ws_session_proxy_property_test links mock_message_parcel.cpp, whose Parcel writes are no-ops
void ReadLastDragRatioMap(MessageParcel& reply, sptr<WindowSessionProperty> property);

class WindowSessionPropertyTest2 : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
};

void WindowSessionPropertyTest2::SetUpTestCase() {}

void WindowSessionPropertyTest2::TearDownTestCase() {}

namespace {
/**
 * @tc.name: MarshallingUnmarshallingSelectModeAndLastDragRatio001
 * @tc.desc: selectMode and lastDragRatioMap roundtrip through Marshalling/Unmarshalling
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest2, MarshallingUnmarshallingSelectModeAndLastDragRatio001, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetSelectMode(SelectMode::SQUARE_MODE);
    property->SetLastDragRatioMap({
        { SelectMode::WIDE_MODE, 0.5f },
        { SelectMode::SQUARE_MODE, 0.6f },
    });

    Parcel parcel;
    ASSERT_EQ(true, property->Marshalling(parcel));
    sptr<WindowSessionProperty> targetProperty = property->Unmarshalling(parcel);
    ASSERT_NE(nullptr, targetProperty);
    EXPECT_EQ(SelectMode::SQUARE_MODE, targetProperty->GetSelectMode());
    auto lastDragRatioMap = targetProperty->GetLastDragRatioMap();
    EXPECT_EQ(2, lastDragRatioMap.size());
    EXPECT_FLOAT_EQ(0.5f, lastDragRatioMap[SelectMode::WIDE_MODE]);
    EXPECT_FLOAT_EQ(0.6f, lastDragRatioMap[SelectMode::SQUARE_MODE]);
}

/**
 * @tc.name: MarshallingUnmarshallingSelectModeAndLastDragRatio002
 * @tc.desc: defensive unmarshalling: out-of-range selectMode and oversize/invalid lastDragRatioMap entries
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest2, MarshallingUnmarshallingSelectModeAndLastDragRatio002, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    // out-of-range selectMode falls back to default INVALID_MODE
    property->SetSelectMode(static_cast<SelectMode>(99));
    // oversize map (size > LAST_DRAG_RATIO_MAP_MAX_SIZE) is dropped as a whole
    property->SetLastDragRatioMap({
        { SelectMode::WIDE_MODE, 0.5f },
        { SelectMode::SQUARE_MODE, 0.75f },
        { SelectMode::INVALID_MODE, 0.9f },
        { static_cast<SelectMode>(99), 0.1f },
    });

    Parcel parcel;
    ASSERT_EQ(true, property->Marshalling(parcel));
    sptr<WindowSessionProperty> targetProperty = property->Unmarshalling(parcel);
    ASSERT_NE(nullptr, targetProperty);
    EXPECT_EQ(SelectMode::INVALID_MODE, targetProperty->GetSelectMode());
    EXPECT_EQ(0, targetProperty->GetLastDragRatioMap().size());

    // valid-size map: entries outside WIDE/SQUARE whitelist are skipped, others are kept
    sptr<WindowSessionProperty> property2 = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property2);
    property2->SetLastDragRatioMap({
        { SelectMode::WIDE_MODE, 0.5f },
        { SelectMode::INVALID_MODE, 0.9f },
    });
    Parcel parcel2;
    ASSERT_EQ(true, property2->Marshalling(parcel2));
    sptr<WindowSessionProperty> targetProperty2 = property2->Unmarshalling(parcel2);
    ASSERT_NE(nullptr, targetProperty2);
    auto lastDragRatioMap = targetProperty2->GetLastDragRatioMap();
    EXPECT_EQ(1, lastDragRatioMap.size());
    EXPECT_FLOAT_EQ(0.5f, lastDragRatioMap[SelectMode::WIDE_MODE]);
}

/**
 * @tc.name: CopyFromSelectModeAndLastDragRatio
 * @tc.desc: test CopyFrom with selectMode and lastDragRatioMap
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest2, CopyFromSelectModeAndLastDragRatio, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetSelectMode(SelectMode::WIDE_MODE);
    property->SetLastDragRatioMap({
        { SelectMode::WIDE_MODE, 0.5f },
        { SelectMode::SQUARE_MODE, 0.6f },
    });

    WindowSessionProperty targetProperty;
    targetProperty.CopyFrom(property);
    EXPECT_EQ(SelectMode::WIDE_MODE, targetProperty.GetSelectMode());
    auto lastDragRatioMap = targetProperty.GetLastDragRatioMap();
    EXPECT_EQ(2, lastDragRatioMap.size());
    EXPECT_FLOAT_EQ(0.5f, lastDragRatioMap[SelectMode::WIDE_MODE]);
    EXPECT_FLOAT_EQ(0.6f, lastDragRatioMap[SelectMode::SQUARE_MODE]);
}

/**
 * @tc.name: UnmarshallingLastDragRatioMapDefensive
 * @tc.desc: UnmarshallingLastDragRatioMap drops data on exhausted/oversize/truncated parcel
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest2, UnmarshallingLastDragRatioMapDefensive, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetLastDragRatio(SelectMode::WIDE_MODE, 0.5f);

    // size read fails on exhausted parcel: existing map is untouched
    Parcel emptyParcel;
    WindowSessionProperty::UnmarshallingLastDragRatioMap(emptyParcel, property);
    EXPECT_EQ(1, property->GetLastDragRatioMap().size());

    // oversize map: dropped as a whole
    Parcel oversizeParcel;
    oversizeParcel.WriteUint32(LAST_DRAG_RATIO_MAP_MAX_SIZE + 1);
    for (uint32_t i = 0; i <= LAST_DRAG_RATIO_MAP_MAX_SIZE; i++) {
        oversizeParcel.WriteUint32(static_cast<uint32_t>(SelectMode::WIDE_MODE));
        oversizeParcel.WriteFloat(0.6f);
    }
    WindowSessionProperty::UnmarshallingLastDragRatioMap(oversizeParcel, property);
    EXPECT_EQ(1, property->GetLastDragRatioMap().size());
    EXPECT_FLOAT_EQ(0.5f, property->GetLastDragRatioMap()[SelectMode::WIDE_MODE]);

    // truncated entries (size=2 but only one entry present): drop whole map, no partial write
    Parcel truncatedParcel;
    truncatedParcel.WriteUint32(2);
    truncatedParcel.WriteUint32(static_cast<uint32_t>(SelectMode::SQUARE_MODE));
    truncatedParcel.WriteFloat(0.6f);
    WindowSessionProperty::UnmarshallingLastDragRatioMap(truncatedParcel, property);
    EXPECT_EQ(1, property->GetLastDragRatioMap().size());
    EXPECT_EQ(0, property->GetLastDragRatioMap().count(SelectMode::SQUARE_MODE));
}

/**
 * @tc.name: ReadLastDragRatioMapRealParcel01
 * @tc.desc: valid entries are deserialized into lastDragRatioMap (real parcel data;
 *           moved here from session_proxy_property_test whose Parcel writes are mocked no-ops)
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest2, ReadLastDragRatioMapRealParcel01, TestSize.Level1)
{
    MessageParcel reply;
    reply.WriteUint32(2); // lastDragRatioMap size
    reply.WriteUint32(static_cast<uint32_t>(SelectMode::WIDE_MODE));
    reply.WriteFloat(0.4f);
    reply.WriteUint32(static_cast<uint32_t>(SelectMode::SQUARE_MODE));
    reply.WriteFloat(0.6f);

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    ReadLastDragRatioMap(reply, property);

    auto lastDragRatioMap = property->GetLastDragRatioMap();
    ASSERT_EQ(2, lastDragRatioMap.size());
    EXPECT_FLOAT_EQ(0.4f, lastDragRatioMap[SelectMode::WIDE_MODE]);
    EXPECT_FLOAT_EQ(0.6f, lastDragRatioMap[SelectMode::SQUARE_MODE]);
}

/**
 * @tc.name: ReadLastDragRatioMapRealParcel02
 * @tc.desc: entries with invalid selectMode, ratio outside [SMALL_SPLIT_RATIO, LARGE_SPLIT_RATIO]
 *           or NaN are filtered while the stream stays aligned; boundary ratio is kept
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest2, ReadLastDragRatioMapRealParcel02, TestSize.Level1)
{
    MessageParcel reply;
    reply.WriteUint32(3); // lastDragRatioMap size
    reply.WriteUint32(99); // selectMode outside whitelist: filtered
    reply.WriteFloat(0.5f);
    reply.WriteUint32(static_cast<uint32_t>(SelectMode::WIDE_MODE));
    reply.WriteFloat(0.75f); // above LARGE_SPLIT_RATIO: filtered
    reply.WriteUint32(static_cast<uint32_t>(SelectMode::SQUARE_MODE));
    reply.WriteFloat(0.6f); // valid: kept

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    ReadLastDragRatioMap(reply, property);
    auto lastDragRatioMap = property->GetLastDragRatioMap();
    ASSERT_EQ(1, lastDragRatioMap.size());
    EXPECT_FLOAT_EQ(0.6f, lastDragRatioMap[SelectMode::SQUARE_MODE]);

    // NaN and below-range ratios are filtered, boundary ratio is kept
    MessageParcel mixedParcel;
    mixedParcel.WriteUint32(3);
    mixedParcel.WriteUint32(static_cast<uint32_t>(SelectMode::WIDE_MODE));
    mixedParcel.WriteFloat(std::numeric_limits<float>::quiet_NaN()); // NaN: filtered
    mixedParcel.WriteUint32(static_cast<uint32_t>(SelectMode::SQUARE_MODE));
    mixedParcel.WriteFloat(0.2f); // below SMALL_SPLIT_RATIO: filtered
    mixedParcel.WriteUint32(static_cast<uint32_t>(SelectMode::WIDE_MODE));
    mixedParcel.WriteFloat(LARGE_SPLIT_RATIO); // boundary: kept
    ReadLastDragRatioMap(mixedParcel, property);
    lastDragRatioMap = property->GetLastDragRatioMap();
    ASSERT_EQ(1, lastDragRatioMap.size());
    EXPECT_FLOAT_EQ(LARGE_SPLIT_RATIO, lastDragRatioMap[SelectMode::WIDE_MODE]);
}
} // namespace
} // namespace Rosen
} // namespace OHOS
