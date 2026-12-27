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

/*
 * The fixture bases of the tests of a phone that folds, with one display.
 *
 * The tests run in a process that started as the fold device, see device.h. Their test suite is
 * named after the device, for example "FoldDisplayModeOnFoldDeviceTest": the test program starts
 * a process of the device for each test with such a name, and the bases verify it, see
 * RequireDevice().
 *
 * Before a test, the device has finished booting and is up, the way it is while somebody uses it:
 *
 * - DMS knows the two screens of the device as RenderService reports them: screen 0, which is the
 *   display while the device is open, and screen 5, which is the display while it is folded.
 * - The boot animation has ended (NotifyBootAnimationFinished()).
 * - DMS listens to the sensors of the device: the hall sensor, which tells whether the two halves
 *   touch, and the posture sensor, which tells the angle between them.
 *
 * FoldDeviceTestBase leaves the device as it is right after the boot: nobody has moved it, so DMS
 * does not know whether it is open or folded. OpenFoldDeviceTestBase holds it open before the test
 * starts, which is the state that most tests need: the fold status is EXPAND, the display mode is
 * FULL, and no change is running.
 *
 * DMS reports the fold status, the display mode and the screen that the display shows on many
 * paths, and a test that checks something else should not have to know them all: the base lets
 * every report of these kinds pass, see AllowEveryFoldReport(). A test states what it checks with
 * an expectation of its own, which comes after the ones of the base and comes first when the
 * framework of the mocks looks for the expectation of a report.
 *
 * A change of the display mode is not over when the call that asked for it returns. DMS accepts
 * the next change when the device has reported the end of the switch of the screen, and until
 * then it keeps the mode that was asked for meanwhile. FinishDisplayModeChange() does what the
 * device does while the screen switches and runs the work that DMS posts for it: when the method
 * returns, the change has ended, and a change that was asked for meanwhile has been made.
 */

#ifndef DMS_HOST_TEST_FRAMEWORK_FOLD_DEVICE_FIXTURE_H
#define DMS_HOST_TEST_FRAMEWORK_FOLD_DEVICE_FIXTURE_H

#include "dms_host_test_base.h"

namespace OHOS::DmsHostTest {

// The two screens of the fold device: the display while the device is open, and the display while
// it is folded.
constexpr Rosen::ScreenId OPEN_SCREEN_ID = 0;
constexpr Rosen::ScreenId FOLDED_SCREEN_ID = 5;

class FoldDeviceTestBase : public DmsHostTestBase {
protected:
    void ConfigureDms() override;
    void SetUp() override;

    // Lets every report of DMS about the fold status, the display mode and the screen that the
    // display shows pass, see the comment of the class. SetUp() calls it before DMS knows that the
    // device folds, which is when DMS makes the first of these reports.
    void AllowEveryFoldReport();

    // Reports what the hall sensor measures: 1 while the two halves of the device are apart and 0
    // while they touch. DMS uses it together with the angle.
    static void ReportHall(float hall);

    // Reports the angle between the two halves of the device, in degrees: 180 while the device is
    // open, 90 while it is half folded and 10 while it is folded. The sensors of a device report
    // often; DMS reports the fold status when it changes.
    static void ReportAngle(float angle);

    // Moves the device, starting from the position that the last report named. When the method
    // returns, DMS has the fold status of the position and has reported it to its listeners. The
    // display mode follows the fold status unless it is locked, and the change of the display mode
    // is still running when the method returns: see FinishDisplayModeChange().
    void HoldOpen();
    void HalfFold();
    void Fold();

    // Does what the device does when the switch of the screen has ended, and runs the work that
    // DMS posts for it. A change of the display mode that was asked for while a change was running
    // is made now.
    void FinishDisplayModeChange();
};

// The fold device, held open before the test starts.
class OpenFoldDeviceTestBase : public FoldDeviceTestBase {
protected:
    void SetUp() override;

    // Moves the device and waits for the end of the switch of the screen: when the method returns,
    // the display mode is the one that matches the fold status, and no change is running.
    void HoldOpenAndSettle();
    void FoldAndSettle();
};

} // namespace OHOS::DmsHostTest

#endif // DMS_HOST_TEST_FRAMEWORK_FOLD_DEVICE_FIXTURE_H
