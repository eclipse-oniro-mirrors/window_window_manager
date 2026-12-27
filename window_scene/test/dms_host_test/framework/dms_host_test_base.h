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
 * Base of the tests of the display manager service (DMS) on the host.
 *
 * A test gets a DMS that is up and that nobody else has used:
 *
 * 1. Before the test, the base restores the initial state of every replacement (ResetStubs()) and
 *    moves the fake clock to 0.
 * 2. The fixture can set what DMS reads when it starts in ConfigureDms(), for example the product
 *    configuration or a setting.
 * 3. The base creates a new ScreenSessionManager and starts it the way a device does, registers a
 *    listener of the SceneBoard and a listener of the display manager clients with it, and reports
 *    the built-in screen as connected (HasBuiltInScreen()).
 * 4. After the test, the base verifies the expectations on the two listeners and stops DMS.
 *
 * Nothing runs on its own: DMS posts its work to fake queues. RunPendingTasks() runs it, and
 * AdvanceTime() moves the clock so that a delayed task or a timer becomes due. A test that reports
 * an event to DMS with a method of this class gets the follow-up work of DMS done when the method
 * returns.
 *
 * The product code reads the caller identity from IPCSkeleton. By default the caller is a system
 * application of the current user, which is what the SceneBoard is, see stub_reset.h.
 */

#ifndef DMS_HOST_TEST_FRAMEWORK_DMS_HOST_TEST_BASE_H
#define DMS_HOST_TEST_FRAMEWORK_DMS_HOST_TEST_BASE_H

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "dms_listener_mocks.h"
#include "screen_session_manager.h"
#include "zidl/screen_session_manager_interface.h"

namespace OHOS::DmsHostTest {

// What a screen is that RenderService reports to DMS.
struct ScreenDescription {
    // The resolution of every mode.
    int32_t width = 1316;
    int32_t height = 2832;
    // The refresh rates of the modes that the screen supports, in the order of the modes.
    std::vector<uint32_t> refreshRates = { 120, 90, 72, 60, 45, 40, 36, 30 };
    // The refresh rate of the active mode.
    uint32_t activeRefreshRate = 60;
};

class DmsHostTestBase : public testing::Test {
public:
    DmsHostTestBase();
    ~DmsHostTestBase() override;

protected:
    void SetUp() override;
    void TearDown() override;

    // Whether the device has a screen that is built in, such as the screen of a phone. The base
    // reports it as connected right after DMS has started, as RenderService does while a device
    // starts: the screen is screen 0, see ConfigureDms(). A device without a built-in screen, such
    // as a TV box, gets its screens while DMS is running: a fixture returns false here and reports
    // the screens itself with ConnectScreen().
    virtual bool HasBuiltInScreen()
    {
        return true;
    }

    // A fixture sets here what DMS reads when it starts: the product configuration
    // (SceneConfigStub), the settings (SettingProvider, DataShareStub), the system parameters, the
    // state of the power service (PowerStub) and the screens that RenderService knows (RsStub).
    // It runs after the replacements are in their initial state and before DMS is created.
    virtual void ConfigureDms()
    {
        // A phone with one screen. A test that needs another device describes other screens in its
        // own ConfigureDms().
        DescribeScreen(0);
    }

    // Tells RenderService what the screen is, before DMS learns that it is connected. Without a
    // description, the screen has no mode: DMS creates its session, but logs errors for it.
    static void DescribeScreen(Rosen::ScreenId screenId, const ScreenDescription& description);
    // The same with the screen of a phone, see ScreenDescription.
    static void DescribeScreen(Rosen::ScreenId screenId);

    // Creates a new ScreenSessionManager and starts it as a device does: the instance is
    // registered with samgr, which calls OnStart(). The instance of an earlier call is dropped
    // first. With registerListeners, the SceneBoard client and the display manager agent below
    // are registered with DMS afterwards, as they are on a device that has finished booting.
    void StartDms(bool registerListeners = true);

    // Stops DMS and forgets the instance. DMS is gone when the method returns: the test must not
    // use the service or an object of it afterwards. A call of Dms() ends the test run until
    // StartDms() creates the service again.
    void StopDms();

    // The display manager service that this test uses, through the interface that the clients in
    // the other processes use: a method that a client can call on DMS is called here by the same
    // name. A test uses nothing else of DMS. The classes and the files behind the interface may
    // change in a refactoring, the interface does not. What a test checks is what the clients see:
    // return values, the reports to the two listeners below, the calls to other services and the
    // answers of later calls.
    Rosen::IScreenSessionManager& Dms() const;

    // Whether DMS takes the device for a PC. It does while the product configuration has the
    // external screen default mode "none" (SceneConfigStub::SetString()) or while the system
    // parameter "persist.sceneboard.ispcmode" is true, and after DMS switched to the PC mode. The
    // default is false: the device is a phone.
    bool IsPcDevice() const;

    // Runs the tasks and the timers that are due, until none is left. It includes the work that
    // DMS posts while it runs.
    void RunPendingTasks();

    // Moves the fake clock forward. A task or a timer with a delay becomes due when the clock
    // reaches its time. RunPendingTasks() runs it.
    void AdvanceTime(int64_t ms);

    // The time of the fake clock, in milliseconds since the start of the test.
    int64_t NowMs() const;

    // Reports to DMS that RenderService found a screen, and runs the work that DMS posts for it.
    // When the method returns, the screen session and its display exist.
    void ConnectScreen(Rosen::ScreenId screenId);

    // Reports to DMS that RenderService lost a screen, and runs the work that DMS posts for it.
    // When the method returns, the screen session and its display are gone.
    void DisconnectScreen(Rosen::ScreenId screenId);

    // Reports to DMS that RenderService started or ended switching the screen of a device that
    // folds, as RenderService does while the device folds or unfolds. DMS does not start a change
    // of the display mode while a switch is running, and the end of the switch ends the change
    // that was running, see FoldDeviceTestBase::FinishDisplayModeChange().
    static void ReportScreenSwitching(bool isSwitching);

    // Reports a screen change to DMS and returns at once: the work that DMS posts for it is still
    // waiting. RunPendingTasks() runs it. ConnectScreen() and DisconnectScreen() combine the two
    // for the events that occur the most.
    void TriggerScreenChange(Rosen::ScreenId screenId, Rosen::ScreenEvent event,
        Rosen::ScreenChangeReason reason = Rosen::ScreenChangeReason::DEFAULT);

    // The listener of the SceneBoard that is registered with DMS. A test states what DMS must
    // report to it as an expectation on the result, for example that `OnScreenConnectionChanged`
    // is called with `_` and `ScreenEvent::CONNECTED`.
    Rosen::ScreenSessionManagerClientMock& SceneBoardClient();

    // The listener of the display manager clients that is registered with DMS, for every kind of
    // event.
    Rosen::DisplayManagerAgentMock& DisplayAgent();

private:
    // The reference through which the base owns DMS, see StopDms().
    sptr<Rosen::ScreenSessionManager> dms_;
    // Whether the two listeners below are registered with DMS.
    bool listenersRegistered_ = false;
    sptr<Rosen::ScreenSessionManagerClientMock> client_;
    sptr<Rosen::DisplayManagerAgentMock> agent_;
};

} // namespace OHOS::DmsHostTest

#endif // DMS_HOST_TEST_FRAMEWORK_DMS_HOST_TEST_BASE_H
