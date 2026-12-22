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
// The Connect reply path (session_proxy.cpp) delegates to
// WindowSessionProperty::UnmarshallingSplitRatios, so the data-driven deserialization cases
// (valid pairs, ratio range/NaN filtering, boundary values, truncated parcel) live in this
// target: ws_session_proxy_property_test links mock_message_parcel.cpp, whose Parcel writes
// are no-ops and cannot feed real bytes.

class WindowSessionPropertyTest2 : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
};

void WindowSessionPropertyTest2::SetUpTestCase() {}

void WindowSessionPropertyTest2::TearDownTestCase() {}

namespace {
/**
 * @tc.name: MarshallingUnmarshallingSelectModeAndSplitRatio001
 * @tc.desc: selectMode and split ratios roundtrip through Marshalling/Unmarshalling
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest2, MarshallingUnmarshallingSelectModeAndSplitRatio001, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetSelectMode(SelectMode::SQUARE_MODE);
    property->SetSplitRatios(0.5f, 0.6f);

    Parcel parcel;
    ASSERT_EQ(true, property->Marshalling(parcel));
    sptr<WindowSessionProperty> targetProperty = property->Unmarshalling(parcel);
    ASSERT_NE(nullptr, targetProperty);
    EXPECT_EQ(SelectMode::SQUARE_MODE, targetProperty->GetSelectMode());
    auto [wideRatio, squareRatio] = targetProperty->GetSplitRatios();
    EXPECT_FLOAT_EQ(0.5f, wideRatio);
    EXPECT_FLOAT_EQ(0.6f, squareRatio);
}

/**
 * @tc.name: MarshallingUnmarshallingSelectModeAndSplitRatio002
 * @tc.desc: defensive unmarshalling: out-of-range selectMode falls back to INVALID_MODE,
 *           out-of-range ratios are reset to INVALID_SPLIT_RATIO, boundary ratios are kept
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest2, MarshallingUnmarshallingSelectModeAndSplitRatio002, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    // out-of-range selectMode falls back to default INVALID_MODE
    property->SetSelectMode(static_cast<SelectMode>(99));
    // ratios outside [SMALL_SPLIT_RATIO, LARGE_SPLIT_RATIO] are reset to INVALID_SPLIT_RATIO
    property->SetSplitRatios(0.75f, 0.2f);

    Parcel parcel;
    ASSERT_EQ(true, property->Marshalling(parcel));
    sptr<WindowSessionProperty> targetProperty = property->Unmarshalling(parcel);
    ASSERT_NE(nullptr, targetProperty);
    EXPECT_EQ(SelectMode::INVALID_MODE, targetProperty->GetSelectMode());
    auto [wideRatio, squareRatio] = targetProperty->GetSplitRatios();
    EXPECT_FLOAT_EQ(INVALID_SPLIT_RATIO, wideRatio);
    EXPECT_FLOAT_EQ(INVALID_SPLIT_RATIO, squareRatio);

    // boundary ratios survive the roundtrip
    sptr<WindowSessionProperty> property2 = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property2);
    property2->SetSplitRatios(SMALL_SPLIT_RATIO, LARGE_SPLIT_RATIO);
    Parcel parcel2;
    ASSERT_EQ(true, property2->Marshalling(parcel2));
    sptr<WindowSessionProperty> targetProperty2 = property2->Unmarshalling(parcel2);
    ASSERT_NE(nullptr, targetProperty2);
    auto [wideRatio2, squareRatio2] = targetProperty2->GetSplitRatios();
    EXPECT_FLOAT_EQ(SMALL_SPLIT_RATIO, wideRatio2);
    EXPECT_FLOAT_EQ(LARGE_SPLIT_RATIO, squareRatio2);
}

/**
 * @tc.name: CopyFromSelectModeAndSplitRatios
 * @tc.desc: test CopyFrom with selectMode and split ratios
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest2, CopyFromSelectModeAndSplitRatios, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetSelectMode(SelectMode::WIDE_MODE);
    property->SetSplitRatios(0.5f, 0.6f);

    WindowSessionProperty targetProperty;
    targetProperty.CopyFrom(property);
    EXPECT_EQ(SelectMode::WIDE_MODE, targetProperty.GetSelectMode());
    auto [wideRatio, squareRatio] = targetProperty.GetSplitRatios();
    EXPECT_FLOAT_EQ(0.5f, wideRatio);
    EXPECT_FLOAT_EQ(0.6f, squareRatio);
}

/**
 * @tc.name: UnmarshallingSplitRatiosDefensive
 * @tc.desc: UnmarshallingSplitRatios drops data on exhausted/truncated parcel, filters NaN
 *           and out-of-range values, keeps boundary values
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest2, UnmarshallingSplitRatiosDefensive, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetLastDragRatio(SelectMode::WIDE_MODE, 0.5f);

    // both reads fail on exhausted parcel: existing ratios are untouched
    Parcel emptyParcel;
    WindowSessionProperty::UnmarshallingSplitRatios(emptyParcel, property);
    auto [wideRatio, squareRatio] = property->GetSplitRatios();
    EXPECT_FLOAT_EQ(0.5f, wideRatio);
    EXPECT_FLOAT_EQ(INVALID_SPLIT_RATIO, squareRatio);

    // truncated parcel (only the wide float present): no partial write
    Parcel truncatedParcel;
    truncatedParcel.WriteFloat(0.6f);
    WindowSessionProperty::UnmarshallingSplitRatios(truncatedParcel, property);
    auto [wideRatio2, squareRatio2] = property->GetSplitRatios();
    EXPECT_FLOAT_EQ(0.5f, wideRatio2);
    EXPECT_FLOAT_EQ(INVALID_SPLIT_RATIO, squareRatio2);

    // NaN wide ratio is filtered, valid square ratio is applied
    Parcel nanParcel;
    nanParcel.WriteFloat(std::numeric_limits<float>::quiet_NaN());
    nanParcel.WriteFloat(0.6f);
    WindowSessionProperty::UnmarshallingSplitRatios(nanParcel, property);
    auto [wideRatio3, squareRatio3] = property->GetSplitRatios();
    EXPECT_FLOAT_EQ(INVALID_SPLIT_RATIO, wideRatio3);
    EXPECT_FLOAT_EQ(0.6f, squareRatio3);

    // boundary ratios are kept
    Parcel boundaryParcel;
    boundaryParcel.WriteFloat(SMALL_SPLIT_RATIO);
    boundaryParcel.WriteFloat(LARGE_SPLIT_RATIO);
    WindowSessionProperty::UnmarshallingSplitRatios(boundaryParcel, property);
    auto [wideRatio4, squareRatio4] = property->GetSplitRatios();
    EXPECT_FLOAT_EQ(SMALL_SPLIT_RATIO, wideRatio4);
    EXPECT_FLOAT_EQ(LARGE_SPLIT_RATIO, squareRatio4);
}

/**
 * @tc.name: IsValidSplitRatioBoundary
 * @tc.desc: IsValidSplitRatio accepts [SMALL_SPLIT_RATIO, LARGE_SPLIT_RATIO] and rejects
 *           NaN, zero and out-of-range values
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest2, IsValidSplitRatioBoundary, TestSize.Level1)
{
    EXPECT_TRUE(WindowSessionProperty::IsValidSplitRatio(SMALL_SPLIT_RATIO));
    EXPECT_TRUE(WindowSessionProperty::IsValidSplitRatio(MIDDLE_SPLIT_RATIO));
    EXPECT_TRUE(WindowSessionProperty::IsValidSplitRatio(LARGE_SPLIT_RATIO));
    EXPECT_FALSE(WindowSessionProperty::IsValidSplitRatio(INVALID_SPLIT_RATIO));
    EXPECT_FALSE(WindowSessionProperty::IsValidSplitRatio(0.2f));
    EXPECT_FALSE(WindowSessionProperty::IsValidSplitRatio(0.75f));
    EXPECT_FALSE(WindowSessionProperty::IsValidSplitRatio(std::numeric_limits<float>::quiet_NaN()));
}
} // namespace
} // namespace Rosen
} // namespace OHOS
