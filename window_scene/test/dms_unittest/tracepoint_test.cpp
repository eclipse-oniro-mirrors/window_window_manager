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
#include <limits>

#include "tracepoint/tracepoint.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {
namespace {
constexpr int32_t K_WRAPPED_CALL_RESULT = 1;
constexpr int32_t K_DEACTIVATED_RESULT = 9;
constexpr int32_t K_INJECTED_RESIZE_RESULT = -2;
} // namespace

class WmTracePointTest : public testing::Test {
public:
    void SetUp() override
    {
        WmTracePoint::GetInstance().DeactivateAllTracePoints();
    }
};

/**
 * @tc.name: CallbackSkipsWrappedFlow
 * @tc.desc: An active matching callback replaces the wrapped original flow.
 * @tc.type: FUNC
 */
HWTEST_F(WmTracePointTest, CallbackSkipsWrappedFlow, TestSize.Level1)
{
    std::string response = WmTracePoint::GetInstance().ActivateTracePoint(
        "DMS_CREATE_VIRTUAL_SCREEN_RS_CREATE", "callback", 1, "18446744073709551615");
    EXPECT_NE(response.find("\"status\":\"ok\""), std::string::npos);

    bool realCallExecuted = false;
    uint64_t result = 0;
    WM_TP_START(DMS_CREATE_VIRTUAL_SCREEN_RS_CREATE, &result);
    realCallExecuted = true;
    result = K_WRAPPED_CALL_RESULT;
    WM_TP_END;

    EXPECT_FALSE(realCallExecuted);
    EXPECT_EQ(result, std::numeric_limits<uint64_t>::max());
}

/**
 * @tc.name: CallbackCountDeactivatesPoint
 * @tc.desc: A callback point deactivates after the configured activation count.
 * @tc.type: FUNC
 */
HWTEST_F(WmTracePointTest, CallbackCountDeactivatesPoint, TestSize.Level1)
{
    std::string response = WmTracePoint::GetInstance().ActivateTracePoint(
        "DMS_RESIZE_VIRTUAL_SCREEN_RS_RESIZE", "callback", 1, "-2");
    EXPECT_NE(response.find("\"status\":\"ok\""), std::string::npos);

    bool originalFlowExecuted = false;
    int32_t result = K_DEACTIVATED_RESULT;
    WM_TP_START(DMS_RESIZE_VIRTUAL_SCREEN_RS_RESIZE, &result);
    originalFlowExecuted = true;
    result = K_WRAPPED_CALL_RESULT;
    WM_TP_END;
    EXPECT_FALSE(originalFlowExecuted);
    EXPECT_EQ(result, K_INJECTED_RESIZE_RESULT);

    originalFlowExecuted = false;
    result = K_DEACTIVATED_RESULT;
    WM_TP_START(DMS_RESIZE_VIRTUAL_SCREEN_RS_RESIZE, &result);
    originalFlowExecuted = true;
    result = K_WRAPPED_CALL_RESULT;
    WM_TP_END;
    EXPECT_TRUE(originalFlowExecuted);
    EXPECT_EQ(result, K_WRAPPED_CALL_RESULT);
}

/**
 * @tc.name: PauseContinuesWrappedFlow
 * @tc.desc: A pause action waits and then continues the wrapped original flow.
 * @tc.type: FUNC
 */
HWTEST_F(WmTracePointTest, PauseContinuesWrappedFlow, TestSize.Level1)
{
    std::string response = WmTracePoint::GetInstance().ActivateTracePoint(
        "DMS_RESIZE_VIRTUAL_SCREEN_RS_RESIZE", "pause", 1, "1");
    EXPECT_NE(response.find("\"status\":\"ok\""), std::string::npos);

    bool originalFlowExecuted = false;
    int32_t result = 0;
    WM_TP_START(DMS_RESIZE_VIRTUAL_SCREEN_RS_RESIZE, &result);
    originalFlowExecuted = true;
    WM_TP_END;
    EXPECT_TRUE(originalFlowExecuted);
}

/**
 * @tc.name: RegistryFindsPointByName
 * @tc.desc: A registered point is obtained from the registry by its name.
 * @tc.type: FUNC
 */
HWTEST_F(WmTracePointTest, RegistryFindsPointByName, TestSize.Level1)
{
    WmTracePointInfo* tracePoint =
        WmTracePoint::GetTracePoint(WmTracePointId::DMS_CREATE_VIRTUAL_SCREEN_RS_CREATE);
    ASSERT_NE(tracePoint, nullptr);
    EXPECT_STREQ(tracePoint->name, "DMS_CREATE_VIRTUAL_SCREEN_RS_CREATE");
    EXPECT_EQ(WmTracePoint::GetTracePoint(WmTracePointId::DMS_CREATE_VIRTUAL_SCREEN_RS_CREATE), tracePoint);
}

/**
 * @tc.name: DeactivateSpecificPoint
 * @tc.desc: Deactivating a specific point stops it while leaving others active.
 * @tc.type: FUNC
 */
HWTEST_F(WmTracePointTest, DeactivateSpecificPoint, TestSize.Level1)
{
    WmTracePoint::GetInstance().ActivateTracePoint(
        "DMS_CREATE_VIRTUAL_SCREEN_RS_CREATE", "callback", 1, "0");
    WmTracePoint::GetInstance().ActivateTracePoint(
        "DMS_RESIZE_VIRTUAL_SCREEN_RS_RESIZE", "callback", 1, "0");

    WmTracePoint::GetInstance().DeactivateTracePoint("DMS_CREATE_VIRTUAL_SCREEN_RS_CREATE");

    WmTracePointInfo* tp1 = WmTracePoint::GetTracePoint(WmTracePointId::DMS_CREATE_VIRTUAL_SCREEN_RS_CREATE);
    WmTracePointInfo* tp2 = WmTracePoint::GetTracePoint(WmTracePointId::DMS_RESIZE_VIRTUAL_SCREEN_RS_RESIZE);
    ASSERT_NE(tp1, nullptr);
    ASSERT_NE(tp2, nullptr);
    EXPECT_EQ(tp1->state.load(), WmTracePointState::INACTIVE);
    EXPECT_EQ(tp2->state.load(), WmTracePointState::ACTIVE);
}

/**
 * @tc.name: DeactivateAllPoints
 * @tc.desc: Deactivating all points stops every registered point.
 * @tc.type: FUNC
 */
HWTEST_F(WmTracePointTest, DeactivateAllPoints, TestSize.Level1)
{
    WmTracePoint::GetInstance().ActivateTracePoint(
        "DMS_CREATE_VIRTUAL_SCREEN_RS_CREATE", "callback", 1, "0");
    WmTracePoint::GetInstance().ActivateTracePoint(
        "DMS_RESIZE_VIRTUAL_SCREEN_RS_RESIZE", "callback", 1, "0");

    std::string response = WmTracePoint::GetInstance().DeactivateAllTracePoints();
    EXPECT_NE(response.find("\"status\":\"ok\""), std::string::npos);

    WmTracePointInfo* tp1 = WmTracePoint::GetTracePoint(WmTracePointId::DMS_CREATE_VIRTUAL_SCREEN_RS_CREATE);
    WmTracePointInfo* tp2 = WmTracePoint::GetTracePoint(WmTracePointId::DMS_RESIZE_VIRTUAL_SCREEN_RS_RESIZE);
    ASSERT_NE(tp1, nullptr);
    ASSERT_NE(tp2, nullptr);
    EXPECT_EQ(tp1->state.load(), WmTracePointState::INACTIVE);
    EXPECT_EQ(tp2->state.load(), WmTracePointState::INACTIVE);
}

/**
 * @tc.name: RejectUnknownPoint
 * @tc.desc: Activating an unknown point returns an error.
 * @tc.type: FUNC
 */
HWTEST_F(WmTracePointTest, RejectUnknownPoint, TestSize.Level1)
{
    std::string response = WmTracePoint::GetInstance().ActivateTracePoint(
        "UNKNOWN_POINT", "callback", 1, "0");
    EXPECT_NE(response.find("\"status\":\"error\""), std::string::npos);
    EXPECT_EQ(WmTracePoint::GetTracePoint(static_cast<WmTracePointId>(99)), nullptr);
}

} // namespace Rosen
} // namespace OHOS
