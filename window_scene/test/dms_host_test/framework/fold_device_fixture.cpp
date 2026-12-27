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

#include "fold_device_fixture.h"

#include "device.h"
#include "replaced/replaced_stubs.h"
#include "screen_sensor_mgr.h"
#include "sensor/sensor_stub.h"

namespace OHOS::DmsHostTest {
namespace {
// What the sensors of the device report, see the declarations in the header.
constexpr float HALL_OPEN = 1;
constexpr float ANGLE_OPEN = 180;
constexpr float ANGLE_HALF_FOLDED = 90;
constexpr float ANGLE_FOLDED = 10;
} // namespace

void FoldDeviceTestBase::ConfigureDms()
{
    DescribeScreen(OPEN_SCREEN_ID);
    DescribeScreen(FOLDED_SCREEN_ID);
    // A device that folds turns the display with the sensor that tells how it is held.
    SceneConfigStub::Instance().SetEnable("supportRotateWithSensor", true);
}

void FoldDeviceTestBase::SetUp()
{
    RequireDevice(FOLD);
    DmsHostTestBase::SetUp();
    AllowEveryFoldReport();
    ConnectScreen(FOLDED_SCREEN_ID);
    Dms().NotifyBootAnimationFinished();
    RunPendingTasks();
}

void FoldDeviceTestBase::AllowEveryFoldReport()
{
    using testing::_;
    using testing::AnyNumber;
    Rosen::ScreenSessionManagerClientMock& client = SceneBoardClient();
    EXPECT_CALL(client, OnFoldStatusChangedReportUE(_)).Times(AnyNumber());
    EXPECT_CALL(client, OnFoldPropertyChange(_, _, _, _, _)).Times(AnyNumber());
    EXPECT_CALL(client, OnUpdateFoldDisplayMode(_)).Times(AnyNumber());
    EXPECT_CALL(client, SetDisplayNodeScreenId(_, _)).Times(AnyNumber());
    EXPECT_CALL(client, OnSensorRotationChanged(_, _, _)).Times(AnyNumber());
    Rosen::DisplayManagerAgentMock& agent = DisplayAgent();
    EXPECT_CALL(agent, NotifyFoldStatusChanged(_)).Times(AnyNumber());
    EXPECT_CALL(agent, NotifyFoldAngleChanged(_)).Times(AnyNumber());
    EXPECT_CALL(agent, NotifyDisplayModeChanged(_)).Times(AnyNumber());
}

void FoldDeviceTestBase::ReportHall(float hall)
{
    Rosen::DMS::ExtHallData data;
    // The second bit says that the hall value is valid.
    constexpr uint32_t HALL_VALUE_IS_VALID = 1U << 1;
    data.flag = HALL_VALUE_IS_VALID;
    data.hall = hall;
    SensorStub::Instance().PostData(SENSOR_TYPE_ID_HALL_EXT, data);
}

void FoldDeviceTestBase::ReportAngle(float angle)
{
    PostureData data;
    data.angle = angle;
    SensorStub::Instance().PostData(SENSOR_TYPE_ID_POSTURE, data);
}

void FoldDeviceTestBase::HoldOpen()
{
    ReportHall(HALL_OPEN);
    ReportAngle(ANGLE_OPEN);
    RunPendingTasks();
}

void FoldDeviceTestBase::HalfFold()
{
    ReportHall(HALL_OPEN);
    ReportAngle(ANGLE_HALF_FOLDED);
    RunPendingTasks();
}

void FoldDeviceTestBase::Fold()
{
    ReportHall(HALL_OPEN);
    ReportAngle(ANGLE_FOLDED);
    RunPendingTasks();
}

void FoldDeviceTestBase::FinishDisplayModeChange()
{
    RunPendingTasks();
    ReportScreenSwitching(false);
    Dms().NotifyFoldToExpandCompletion(true);
    RunPendingTasks();
}

void OpenFoldDeviceTestBase::SetUp()
{
    FoldDeviceTestBase::SetUp();
    HoldOpenAndSettle();
}

void OpenFoldDeviceTestBase::HoldOpenAndSettle()
{
    HoldOpen();
    FinishDisplayModeChange();
}

void OpenFoldDeviceTestBase::FoldAndSettle()
{
    Fold();
    FinishDisplayModeChange();
}

} // namespace OHOS::DmsHostTest
