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
 * What DMS does for the clients whose process is frozen.
 *
 * The system freezes a process by proxying its binder object: from then on the process gets no
 * call. A display manager client that is frozen must not get the reports of DMS either, because
 * the report would wake the process up. The system tells DMS the processes that it froze with
 * ProxyForFreeze(). While a process is frozen, DMS holds back every report to the agents of the
 * process. When the process is unfrozen, DMS tells each agent what it needs to catch up with.
 *
 * The test base registers the display manager agent of the tests with DMS, as a client does. Its
 * process is the process of the caller, see stub_reset.h. A change of the density of the display
 * is what makes DMS report to the agent.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <ostream>
#include <set>

#include "caller_identity.h"
#include "dms_host_test_base.h"
#include "stub_reset.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DEFAULT_CALLER_PID;
using DmsHostTest::DmsHostTestBase;

namespace {
// Two densities that differ from the one that DMS answers for the built-in display and from each
// other.
constexpr float FIRST_DENSITY = 2.75f;
constexpr float SECOND_DENSITY = 3.0f;

// The display information is the one of the given display.
MATCHER_P(IsDisplayOf, displayId, "is the information of the display " + std::to_string(displayId))
{
    return arg != nullptr && arg->GetDisplayId() == displayId;
}
} // namespace

class FreezeTest : public DmsHostTestBase {
protected:
    // The processes of the display manager agent of the tests.
    const std::set<int32_t> agentPids{ DEFAULT_CALLER_PID };

    // Changes the density of the built-in display to a density that it does not have. DMS reports
    // the change to the agents of the processes that are not frozen.
    void ChangeDensityOfDisplay()
    {
        const float density = Dms().GetDisplayInfoById(0)->GetVirtualPixelRatio() == FIRST_DENSITY ?
            SECOND_DENSITY : FIRST_DENSITY;
        EXPECT_EQ(Dms().SetVirtualPixelRatio(0, density), DMError::DM_OK);
        RunPendingTasks();
    }
};

/**
 * @tc.name: HoldsBackTheReportsToAFrozenProcess
 * @tc.desc: After the system has told DMS that the process of a display manager agent is frozen,
 *           DMS answers that the display changed, but reports nothing to the agent.
 * @tc.type: FUNC
 */
HWTEST_F(FreezeTest, HoldsBackTheReportsToAFrozenProcess, TestSize.Level1)
{
    EXPECT_EQ(Dms().ProxyForFreeze(agentPids, true), DMError::DM_OK);

    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, _)).Times(0);
    ChangeDensityOfDisplay();
}

/**
 * @tc.name: ReportsTheDisplayAgainToAnUnfrozenProcess
 * @tc.desc: After the system has told DMS that the process is running again, DMS reports to the
 *           agent of the process that the display is unfrozen. The reports that DMS held back
 *           while the process was frozen are not sent later.
 * @tc.type: FUNC
 */
HWTEST_F(FreezeTest, ReportsTheDisplayAgainToAnUnfrozenProcess, TestSize.Level1)
{
    Dms().ProxyForFreeze(agentPids, true);
    // The report of the change is due while the process is frozen: DMS holds it back.
    ChangeDensityOfDisplay();

    EXPECT_CALL(DisplayAgent(), OnDisplayChange(IsDisplayOf(0), DisplayChangeEvent::DISPLAY_UNFREEZED)).Times(1);
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, DisplayChangeEvent::DISPLAY_VIRTUAL_PIXEL_RATIO_CHANGED))
        .Times(0);
    EXPECT_EQ(Dms().ProxyForFreeze(agentPids, false), DMError::DM_OK);
    RunPendingTasks();
}

/**
 * @tc.name: ReportsToTheProcessAgainAfterItIsUnfrozen
 * @tc.desc: A process that is not frozen gets the reports of DMS again: after the system has told
 *           DMS that the process is running, DMS reports the next change of the display to it.
 * @tc.type: FUNC
 */
HWTEST_F(FreezeTest, ReportsToTheProcessAgainAfterItIsUnfrozen, TestSize.Level1)
{
    Dms().ProxyForFreeze(agentPids, true);
    Dms().ProxyForFreeze(agentPids, false);
    RunPendingTasks();

    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, DisplayChangeEvent::DISPLAY_VIRTUAL_PIXEL_RATIO_CHANGED))
        .Times(1);
    ChangeDensityOfDisplay();
}

/**
 * @tc.name: ReportsNothingToAnUnfrozenProcessThatMissedNoReport
 * @tc.desc: DMS reports that the display is unfrozen only to a process whose reports it held
 *           back. A process that is unfrozen before DMS had anything to report to it gets nothing.
 * @tc.type: FUNC
 */
HWTEST_F(FreezeTest, ReportsNothingToAnUnfrozenProcessThatMissedNoReport, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, _)).Times(0);

    Dms().ProxyForFreeze(agentPids, true);
    Dms().ProxyForFreeze(agentPids, false);
    RunPendingTasks();
}

/**
 * @tc.name: ReportsToTheOtherProcessesWhileOneIsFrozen
 * @tc.desc: DMS holds back the reports to the frozen process only. A process that is not frozen
 *           gets the reports while another process is frozen.
 * @tc.type: FUNC
 */
HWTEST_F(FreezeTest, ReportsToTheOtherProcessesWhileOneIsFrozen, TestSize.Level1)
{
    // A process that has no agent: freezing it changes nothing for the agent of the tests.
    const std::set<int32_t> otherPids{ DEFAULT_CALLER_PID + 1 };
    EXPECT_EQ(Dms().ProxyForFreeze(otherPids, true), DMError::DM_OK);

    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, DisplayChangeEvent::DISPLAY_VIRTUAL_PIXEL_RATIO_CHANGED))
        .Times(1);
    ChangeDensityOfDisplay();
}

/**
 * @tc.name: ForgetsTheHeldBackReportsWhenAllFreezeStatusIsReset
 * @tc.desc: After the system has told DMS that no process is frozen any more, DMS reports the
 *           next change to every agent. The reports that DMS held back are dropped: no agent gets
 *           a report that the display is unfrozen.
 * @tc.type: FUNC
 */
HWTEST_F(FreezeTest, ForgetsTheHeldBackReportsWhenAllFreezeStatusIsReset, TestSize.Level1)
{
    Dms().ProxyForFreeze(agentPids, true);
    // The report of the change is due while the process is frozen: DMS holds it back.
    ChangeDensityOfDisplay();

    EXPECT_EQ(Dms().ResetAllFreezeStatus(), DMError::DM_OK);
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, DisplayChangeEvent::DISPLAY_UNFREEZED)).Times(0);
    RunPendingTasks();

    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, DisplayChangeEvent::DISPLAY_VIRTUAL_PIXEL_RATIO_CHANGED))
        .Times(1);
    ChangeDensityOfDisplay();
}

/**
 * @tc.name: RefusesToFreezeAProcessForAClientThatIsNotASystemApplication
 * @tc.desc: Only a system application or the shell tool can tell DMS which processes are frozen.
 *           Another client gets an error and freezes nothing: the agent still gets its reports.
 * @tc.type: FUNC
 */
HWTEST_F(FreezeTest, RefusesToFreezeAProcessForAClientThatIsNotASystemApplication, TestSize.Level1)
{
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    EXPECT_EQ(Dms().ProxyForFreeze(agentPids, true), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: RefusesToResetTheFrozenProcessesForAClientThatIsNotASystemApplication
 * @tc.desc: Only a system application or the shell tool can tell DMS that no process is frozen.
 *           Another client gets an error, and DMS still holds back the reports to the process.
 * @tc.type: FUNC
 */
HWTEST_F(FreezeTest, RefusesToResetTheFrozenProcessesForAClientThatIsNotASystemApplication, TestSize.Level1)
{
    Dms().ProxyForFreeze(agentPids, true);
    {
        const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
        EXPECT_EQ(Dms().ResetAllFreezeStatus(), DMError::DM_ERROR_NOT_SYSTEM_APP);
    }

    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, _)).Times(0);
    ChangeDensityOfDisplay();
}

/**
 * @tc.name: FreezesAProcessForTheShellTool
 * @tc.desc: The shell tool may tell DMS which processes are frozen, although it is not a system
 *           application. After its request, DMS holds back the reports to the process.
 * @tc.type: FUNC
 */
HWTEST_F(FreezeTest, FreezesAProcessForTheShellTool, TestSize.Level1)
{
    const CallerScope shellTool(CallerKind::HDCD);
    EXPECT_EQ(Dms().ProxyForFreeze(agentPids, true), DMError::DM_OK);
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, _)).Times(0);
    Dms().SetVirtualPixelRatio(0, FIRST_DENSITY);
    RunPendingTasks();
}

/**
 * @tc.name: AnswersFalseForAFreezeOfDisplays
 * @tc.desc: DMS has no implementation of a freeze of single displays: SetFreeze() answers false
 *           and changes nothing.
 * @tc.type: FUNC
 */
HWTEST_F(FreezeTest, AnswersFalseForAFreezeOfDisplays, TestSize.Level1)
{
    EXPECT_FALSE(Dms().SetFreeze({ 0 }, true));
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, DisplayChangeEvent::DISPLAY_VIRTUAL_PIXEL_RATIO_CHANGED))
        .Times(1);
    ChangeDensityOfDisplay();
    EXPECT_FALSE(Dms().SetFreeze({ 0 }, false));
}
} // namespace OHOS::Rosen
