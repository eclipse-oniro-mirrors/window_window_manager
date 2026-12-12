/*
 * Copyright (c) 2023 Huawei Device Co., Ltd.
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
#include "picture_in_picture_manager.h"
#include "scene_board_judgement.h"
#include "singleton_container.h"
#include "window_scene_session_impl.h"
#include "wm_common.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {
class PictureInPictureManagerTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;
};

class MockWindow : public Window {
public:
    MockWindow() {};
    ~MockWindow() {};
};

void PictureInPictureManagerTest::SetUpTestCase()
{
}

void PictureInPictureManagerTest::TearDownTestCase()
{
}

void PictureInPictureManagerTest::SetUp()
{
}

void PictureInPictureManagerTest::TearDown()
{
    PictureInPictureManager::windowToControllerMap_.clear();
    PictureInPictureManager::autoStartControllerMap_.clear();
    PictureInPictureManager::mainWindowToAutoStartControllersMap_.clear();
    PictureInPictureManager::pipMultiConfig_.groups = {
        { 1, { PiPTemplateType::VIDEO_PLAY, PiPTemplateType::VIDEO_CALL,
               PiPTemplateType::VIDEO_MEETING, PiPTemplateType::VIDEO_LIVE }, 1 }
    };
    PictureInPictureManager::pipMultiConfig_.ResetGroupCounts();
}

namespace {

/**
 * @tc.name: IsSupportPiP
 * @tc.desc: IsSupportPiP
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, IsSupportPiP, TestSize.Level1)
{
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_EQ(true, PictureInPictureManager::IsSupportPiP());
    } else {
        ASSERT_EQ(false, PictureInPictureManager::IsSupportPiP());
    }
}

/**
 * @tc.name: PiPWindowState
 * @tc.desc: PutPipControllerInfo/RemovePipControllerInfo/ReportPiPStartWindow/ReportPiPStopWindow/ReportPiPActionEvent
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, PipControllerInfo, TestSize.Level1)
{
    sptr<PipOption> option = new PipOption();
    sptr<PictureInPictureController> pipController = new PictureInPictureController(option, nullptr, 100, nullptr);
    PictureInPictureManager::PutPipControllerInfo(100, pipController);
    ASSERT_EQ(1, static_cast<int>(PictureInPictureManager::windowToControllerMap_.size()));
    PictureInPictureManager::RemovePipControllerInfo(100);
    ASSERT_EQ(0, static_cast<int>(PictureInPictureManager::windowToControllerMap_.size()));
    int32_t source = 0;
    std::string errorReason = "";
    SingletonContainer::Get<PiPReporter>().ReportPiPStartWindow(source, 1, 1, errorReason);
    SingletonContainer::Get<PiPReporter>().ReportPiPStopWindow(source, 1, 1, errorReason);
    source = 1;
    SingletonContainer::Get<PiPReporter>().ReportPiPStartWindow(source, 1, 1, errorReason);
    SingletonContainer::Get<PiPReporter>().ReportPiPStopWindow(source, 1, 1, errorReason);
    std::string actionEvent = "";
    SingletonContainer::Get<PiPReporter>().ReportPiPActionEvent(1, actionEvent);
    actionEvent = "nextVideo";
    SingletonContainer::Get<PiPReporter>().ReportPiPActionEvent(1, actionEvent);
}

/**
 * @tc.name: PictureInPictureController
 * @tc.desc: PutPipControllerInfo/IsActiveController/HasActiveController/RemovePipControllerInfo
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, PictureInPictureController, TestSize.Level1)
{
    sptr<PipOption> option = new PipOption();
    sptr<PictureInPictureController> pipController =
        new PictureInPictureController(option, nullptr, 100, nullptr);
    pipController->curState_ = PiPWindowState::STATE_STARTED;
    PictureInPictureManager::windowToControllerMap_.clear();
    ASSERT_FALSE(PictureInPictureManager::HasActiveController());
    PictureInPictureManager::RemovePipControllerInfo(200);
    ASSERT_FALSE(PictureInPictureManager::HasActiveController());
    ASSERT_FALSE(PictureInPictureManager::IsActiveController(pipController));

    PictureInPictureManager::PutPipControllerInfo(200, pipController);
    ASSERT_TRUE(PictureInPictureManager::HasActiveController());
    ASSERT_TRUE(PictureInPictureManager::IsActiveController(pipController));
    ASSERT_TRUE(PictureInPictureManager::IsAttachedToSameWindow(100));
    ASSERT_FALSE(PictureInPictureManager::IsAttachedToSameWindow(1));
    PictureInPictureManager::RemovePipControllerInfo(200);
    ASSERT_FALSE(PictureInPictureManager::HasActiveController());
    ASSERT_FALSE(PictureInPictureManager::IsActiveController(pipController));
}

/**
 * @tc.name: ShouldAbortPipStart
 * @tc.desc: ShouldAbortPipStart
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, ShouldAbortPipStart, TestSize.Level1)
{
    ASSERT_FALSE(PictureInPictureManager::ShouldAbortPipStart());

    sptr<PipOption> option = new (std::nothrow) PipOption();
    ASSERT_NE(nullptr, option);
    sptr<PictureInPictureController> pipController =
        new (std::nothrow) PictureInPictureController(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);
    PictureInPictureManager::PutPipControllerInfo(201, pipController);
    pipController->curState_ = PiPWindowState::STATE_STARTING;

    ASSERT_TRUE(PictureInPictureManager::ShouldAbortPipStart());
    PictureInPictureManager::RemovePipControllerInfo(201);
}

/**
 * @tc.name: GetPipControllerInfo
 * @tc.desc: GetPipControllerInfo
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, GetPipControllerInfo, TestSize.Level1)
{
    sptr<PipOption> option = new (std::nothrow) PipOption();
    ASSERT_NE(nullptr, option);
    sptr<PictureInPictureController> pipController =
        new (std::nothrow) PictureInPictureController(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);
    PictureInPictureManager::PutPipControllerInfo(202, pipController);
    uint32_t windowId = 1;
    ASSERT_EQ(nullptr, PictureInPictureManager::GetPipControllerInfo(windowId));

    sptr<PictureInPictureControllerBase> pipController1 =
        new (std::nothrow) PictureInPictureController(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController1, nullptr);
    PictureInPictureManager::PutPipControllerInfo(windowId, pipController1);
    ASSERT_EQ(pipController1, PictureInPictureManager::GetPipControllerInfo(windowId));
    PictureInPictureManager::RemovePipControllerInfo(202);
    PictureInPictureManager::RemovePipControllerInfo(1);
}

/**
 * @tc.name: AttachAutoStartController
 * @tc.desc: AttachAutoStartController
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, AttachAutoStartController, TestSize.Level1)
{
    PictureInPictureManager::AttachAutoStartController(0, nullptr);
    sptr<PipOption> option = new (std::nothrow) PipOption();
    ASSERT_NE(nullptr, option);
    sptr<PictureInPictureController> pipController =
        new (std::nothrow) PictureInPictureController(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);
    PictureInPictureManager::PutPipControllerInfo(203, pipController);
    wptr<PictureInPictureController> pipController1 =
        new (std::nothrow) PictureInPictureController(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController1, nullptr);
    PictureInPictureManager::AttachAutoStartController(1, pipController1);
    ASSERT_EQ(pipController1, PictureInPictureManager::autoStartControllerMap_[1]);
    PictureInPictureManager::RemovePipControllerInfo(203);
    PictureInPictureManager::autoStartControllerMap_.clear();
    PictureInPictureManager::mainWindowToAutoStartControllersMap_.clear();
}

/**
 * @tc.name: DetachAutoStartController
 * @tc.desc: DetachAutoStartController
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, DetachAutoStartController, TestSize.Level1)
{
    sptr<PipOption> option = new (std::nothrow) PipOption();
    ASSERT_NE(nullptr, option);
    wptr<PictureInPictureController> pipController =
        new (std::nothrow) PictureInPictureController(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);
    wptr<PictureInPictureController> pipController1 =
        new (std::nothrow) PictureInPictureController(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController1, nullptr);
    PictureInPictureManager::AttachAutoStartController(0, pipController);
    PictureInPictureManager::AttachAutoStartController(1, pipController1);
    ASSERT_EQ(2, PictureInPictureManager::autoStartControllerMap_.size());
    PictureInPictureManager::DetachAutoStartController(0, nullptr);
    ASSERT_EQ(1, PictureInPictureManager::autoStartControllerMap_.size());
    PictureInPictureManager::DetachAutoStartController(0, pipController);
    ASSERT_EQ(1, PictureInPictureManager::autoStartControllerMap_.size());
    PictureInPictureManager::DetachAutoStartController(1, pipController1);
    PictureInPictureManager::autoStartControllerMap_.clear();
    PictureInPictureManager::mainWindowToAutoStartControllersMap_.clear();
}

/**
 * @tc.name: IsAttachedToSameWindow
 * @tc.desc: IsAttachedToSameWindow
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, IsAttachedToSameWindow, TestSize.Level1)
{
    bool res = PictureInPictureManager::IsAttachedToSameWindow(0);
    ASSERT_EQ(res, false);

    sptr<PipOption> option = new (std::nothrow) PipOption();
    ASSERT_NE(nullptr, option);
    sptr<PictureInPictureController> pipController =
        new (std::nothrow) PictureInPictureController(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);

    PictureInPictureManager::windowToControllerMap_.clear();
    ASSERT_FALSE(PictureInPictureManager::HasActiveController());
    bool res1 = PictureInPictureManager::IsAttachedToSameWindow(1);
    ASSERT_EQ(res1, false);

    PictureInPictureManager::PutPipControllerInfo(204, pipController);
    bool res2 = PictureInPictureManager::IsAttachedToSameWindow(100);
    ASSERT_EQ(res2, true);
    bool res3 = PictureInPictureManager::IsAttachedToSameWindow(1);
    ASSERT_EQ(res3, false);
    PictureInPictureManager::RemovePipControllerInfo(204);
}

/**
 * @tc.name: GetCurrentWindow
 * @tc.desc: GetCurrentWindow
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, GetCurrentWindow, TestSize.Level1)
{
    ASSERT_EQ(nullptr, PictureInPictureManager::GetCurrentWindow());

    sptr<PipOption> option = new (std::nothrow) PipOption();
    ASSERT_NE(nullptr, option);
    sptr<PictureInPictureController> pipController =
        new (std::nothrow) PictureInPictureController(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);

    PictureInPictureManager::windowToControllerMap_.clear();
    ASSERT_FALSE(PictureInPictureManager::HasActiveController());
    ASSERT_EQ(nullptr, PictureInPictureManager::GetCurrentWindow());

    sptr<Window> window = nullptr;
    ASSERT_EQ(window, pipController->window_);
    PictureInPictureManager::PutPipControllerInfo(205, pipController);
    window = PictureInPictureManager::GetCurrentWindow();
    ASSERT_EQ(window, pipController->window_);
    PictureInPictureManager::RemovePipControllerInfo(205);
}

/**
 * @tc.name: DoPreRestore
 * @tc.desc: DoPreRestore
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, DoPreRestore, TestSize.Level1)
{
    auto mw = sptr<MockWindow>::MakeSptr();
    ASSERT_NE(nullptr, mw);
    auto option = sptr<PipOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    auto pipController = sptr<PictureInPictureController>::MakeSptr(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);
    sptr<MockWindow> pipWin = sptr<MockWindow>::MakeSptr();
    pipController->window_ = pipWin;
    PictureInPictureManager::PutPipControllerInfo(206, pipController);
    PictureInPictureManager::DoPreRestore(206);
    ASSERT_EQ(pipController->curState_, PiPWindowState::STATE_RESTORING);
    PictureInPictureManager::RemovePipControllerInfo(206);
}

/**
 * @tc.name: DoPrepareSource
 * @tc.desc: DoPrepareSource
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, DoPrepareSource, TestSize.Level1)
{
    auto mw = sptr<MockWindow>::MakeSptr();
    ASSERT_NE(nullptr, mw);
    auto option = sptr<PipOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    auto pipController = sptr<PictureInPictureController>::MakeSptr(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);
    PictureInPictureManager::windowToControllerMap_.clear();
    PictureInPictureManager::DoPrepareSource(207);
    pipController->window_ = mw;
    PictureInPictureManager::PutPipControllerInfo(207, pipController);
    PictureInPictureManager::DoPrepareSource(207);
    PictureInPictureManager::RemovePipControllerInfo(207);
}

/**
 * @tc.name: DoLocateSource
 * @tc.desc: DoLocateSource
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, DoLocateSource, TestSize.Level1)
{
    auto mw = sptr<MockWindow>::MakeSptr();
    ASSERT_NE(nullptr, mw);
    auto option = sptr<PipOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    auto pipController = sptr<PictureInPictureController>::MakeSptr(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);
    PictureInPictureManager::windowToControllerMap_.clear();
    PictureInPictureManager::DoLocateSource(208);
    pipController->window_ = mw;
    PictureInPictureManager::PutPipControllerInfo(208, pipController);
    PictureInPictureManager::DoLocateSource(208);
    PictureInPictureManager::RemovePipControllerInfo(208);
}

/**
 * @tc.name: DoRestore
 * @tc.desc: DoRestore
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, DoRestore, TestSize.Level1)
{
    auto mw = sptr<MockWindow>::MakeSptr();
    ASSERT_NE(nullptr, mw);
    auto option = sptr<PipOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    sptr<PictureInPictureController> pipController =
        new (std::nothrow) PictureInPictureController(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);
    pipController->curState_ = PiPWindowState::STATE_STARTED;
    PictureInPictureManager::windowToControllerMap_.clear();
    PictureInPictureManager::DoRestore(209);
    ASSERT_EQ(pipController->curState_, PiPWindowState::STATE_STARTED);
    pipController->window_ = mw;
    PictureInPictureManager::PutPipControllerInfo(209, pipController);
    PictureInPictureManager::DoRestore(209);
    ASSERT_EQ(pipController->curState_, PiPWindowState::STATE_STOPPING);
    PictureInPictureManager::RemovePipControllerInfo(209);
}

/**
 * @tc.name: DoCloseByMainWindowId
 * @tc.desc: DoCloseByMainWindowId
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, DoCloseByMainWindowId, TestSize.Level1)
{
    auto mw = sptr<MockWindow>::MakeSptr();
    ASSERT_NE(nullptr, mw);
    auto option = sptr<PipOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    auto pipController1 = sptr<PictureInPictureController>::MakeSptr(option, mw, 100, nullptr);
    ASSERT_NE(pipController1, nullptr);
    pipController1->curState_ = PiPWindowState::STATE_STARTED;
    pipController1->window_ = mw;
    auto pipController2 = sptr<PictureInPictureController>::MakeSptr(option, mw, 100, nullptr);
    ASSERT_NE(pipController2, nullptr);
    pipController2->curState_ = PiPWindowState::STATE_STARTED;
    pipController2->window_ = mw;
    auto mw2 = sptr<MockWindow>::MakeSptr();
    ASSERT_NE(nullptr, mw2);
    auto pipController3 = sptr<PictureInPictureController>::MakeSptr(option, mw2, 200, nullptr);
    ASSERT_NE(pipController3, nullptr);
    pipController3->curState_ = PiPWindowState::STATE_STARTED;
    pipController3->window_ = mw2;
    PictureInPictureManager::windowToControllerMap_.clear();
    ASSERT_EQ(false, PictureInPictureManager::HasActiveController());
    PictureInPictureManager::PutPipControllerInfo(101, pipController1);
    PictureInPictureManager::PutPipControllerInfo(102, pipController2);
    PictureInPictureManager::PutPipControllerInfo(103, nullptr);
    PictureInPictureManager::PutPipControllerInfo(201, pipController3);

    PictureInPictureManager::DoCloseByMainWindowId(100);
    ASSERT_EQ(pipController1->curState_, PiPWindowState::STATE_STOPPED);
    ASSERT_EQ(pipController2->curState_, PiPWindowState::STATE_STOPPED);
    ASSERT_EQ(pipController3->curState_, PiPWindowState::STATE_STARTED);
}

/**
 * @tc.name: DoClose
 * @tc.desc: DoClose
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, DoClose, TestSize.Level1)
{
    auto mw = sptr<MockWindow>::MakeSptr();
    ASSERT_NE(nullptr, mw);
    auto option = sptr<PipOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    auto pipController = sptr<PictureInPictureController>::MakeSptr(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);
    pipController->curState_ = PiPWindowState::STATE_STARTED;
    PictureInPictureManager::windowToControllerMap_.clear();
    ASSERT_EQ(false, PictureInPictureManager::HasActiveController());
    pipController->window_ = mw;
    PictureInPictureManager::PutPipControllerInfo(210, pipController);
    PictureInPictureManager::PutPipControllerInfo(211, nullptr);
    ASSERT_EQ(true, PictureInPictureManager::HasActiveController());
    PictureInPictureManager::DoClose(210, true, true);
    PictureInPictureManager::DoClose(210, false, true);
    ASSERT_EQ(false, PictureInPictureManager::HasActiveController());
    ASSERT_EQ(pipController->curState_, PiPWindowState::STATE_STOPPED);
}

/**
 * @tc.name: DoActionEvent
 * @tc.desc: DoActionEvent
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, DoActionEvent, TestSize.Level1)
{
    auto option = sptr<PipOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    auto pipController = sptr<PictureInPictureController>::MakeSptr(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);
    pipController->curState_ = PiPWindowState::STATE_STARTED;
    PictureInPictureManager::windowToControllerMap_.clear();
    ASSERT_EQ(false, PictureInPictureManager::HasActiveController());
    std::string actionName = "test";
    pipController->window_ = sptr<MockWindow>::MakeSptr();
    PictureInPictureManager::PutPipControllerInfo(211, pipController);
    PictureInPictureManager::DoActionEvent(211, actionName, 0);
    ASSERT_EQ(true, PictureInPictureManager::HasActiveController());
    const std::string ACTION_CLOSE = "close";
    PictureInPictureManager::DoActionEvent(211, ACTION_CLOSE, 0);
    PictureInPictureManager::RemovePipControllerInfo(211);
}

/**
 * @tc.name: AutoStartPipWindow
 * @tc.desc: AutoStartPipWindow
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, AutoStartPipWindow, TestSize.Level1)
{
    PictureInPictureManager::mainWindowToAutoStartControllersMap_.clear();
    PictureInPictureManager::autoStartControllerMap_.clear();
    PictureInPictureManager::AutoStartPipWindow(100);

    sptr<PipOption> option = new (std::nothrow) PipOption();
    ASSERT_NE(nullptr, option);
    sptr<PictureInPictureController> pipController =
        new (std::nothrow) PictureInPictureController(option, nullptr, 100, nullptr);
    PictureInPictureManager::mainWindowToAutoStartControllersMap_[100] =
        { wptr<PictureInPictureController>(pipController) };
    option->SetTypeNodeEnabled(true);
    PictureInPictureManager::AutoStartPipWindow(100);
    option->SetTypeNodeEnabled(false);
    PictureInPictureManager::AutoStartPipWindow(100);
    SingletonContainer::Get<PiPReporter>().ReportPiPActionEvent(1, "close");
}

/**
 * @tc.name: DoDestroy
 * @tc.desc: DoDestroy
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, DoDestroy, TestSize.Level1)
{
    auto mw = sptr<MockWindow>::MakeSptr();
    ASSERT_NE(nullptr, mw);
    auto option = sptr<PipOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    auto pipController = sptr<PictureInPictureController>::MakeSptr(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);

    pipController->window_ = mw;
    PictureInPictureManager::PutPipControllerInfo(212, pipController);
    PictureInPictureManager::DoDestroy(212);
    ASSERT_EQ(pipController->curState_, PiPWindowState::STATE_STOPPED);
}

/**
 * @tc.name: DoActiveStatusChangeEvent
 * @tc.desc: DoActiveStatusChangeEvent
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, DoActiveStatusChangeEvent, TestSize.Level1)
{
    auto mw = sptr<MockWindow>::MakeSptr();
    ASSERT_NE(nullptr, mw);
    auto option = sptr<PipOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    auto pipController = sptr<PictureInPictureController>::MakeSptr(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);

    pipController->window_ = mw;
    PictureInPictureManager::PutPipControllerInfo(213, pipController);
    PictureInPictureManager::DoActiveStatusChangeEvent(213, true);
    ASSERT_EQ(pipController->curActiveStatus_, true);
    PictureInPictureManager::RemovePipControllerInfo(213);
}

/**
 * @tc.name: DoCloseWithReason
 * @tc.desc: DoCloseWithReason
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, DoCloseWithReason, TestSize.Level1)
{
    auto mw = sptr<MockWindow>::MakeSptr();
    ASSERT_NE(nullptr, mw);
    auto option = sptr<PipOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    auto pipController = sptr<PictureInPictureController>::MakeSptr(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);
    pipController->curState_ = PiPWindowState::STATE_STARTED;
    PictureInPictureManager::windowToControllerMap_.clear();
    ASSERT_EQ(false, PictureInPictureManager::HasActiveController());
    PictureInPictureManager::DoCloseWithReason(214, true, true, PiPStateChangeReason::REQUEST_DELETE);
    pipController->window_ = mw;
    PictureInPictureManager::PutPipControllerInfo(214, pipController);
    ASSERT_EQ(true, PictureInPictureManager::HasActiveController());
    PictureInPictureManager::DoCloseWithReason(214, true, true, PiPStateChangeReason::REQUEST_DELETE);
    PictureInPictureManager::PutPipControllerInfo(214, pipController);
    PictureInPictureManager::DoActionCloseByRequest(214);
    PictureInPictureManager::PutPipControllerInfo(214, pipController);
    PictureInPictureManager::DoActionCloseByPanel(214);
    PictureInPictureManager::PutPipControllerInfo(214, pipController);
    PictureInPictureManager::DoActionCloseByDumpster(214);
    PictureInPictureManager::RemovePipControllerInfo(214);
}

/**
 * @tc.name: IsControllerStateActive
 * @tc.desc: IsControllerStateActive - test all PiPWindowState branches
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, IsControllerStateActive, TestSize.Level1)
{
    ASSERT_FALSE(PictureInPictureManager::IsControllerStateActive(PiPWindowState::STATE_UNDEFINED));
    ASSERT_TRUE(PictureInPictureManager::IsControllerStateActive(PiPWindowState::STATE_STARTING));
    ASSERT_TRUE(PictureInPictureManager::IsControllerStateActive(PiPWindowState::STATE_STARTED));
    ASSERT_TRUE(PictureInPictureManager::IsControllerStateActive(PiPWindowState::STATE_RESTORING));
    ASSERT_FALSE(PictureInPictureManager::IsControllerStateActive(PiPWindowState::STATE_STOPPING));
    ASSERT_FALSE(PictureInPictureManager::IsControllerStateActive(PiPWindowState::STATE_STOPPED));
}

/**
 * @tc.name: GetCurrentWindowByMainWindowId
 * @tc.desc: GetCurrentWindowByMainWindowId - found and not found cases
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, GetCurrentWindowByMainWindowId, TestSize.Level1)
{
    ASSERT_EQ(nullptr, PictureInPictureManager::GetCurrentWindowByMainWindowId(999));
    
    auto mw = sptr<MockWindow>::MakeSptr();
    ASSERT_NE(nullptr, mw);
    auto option = sptr<PipOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    auto pipController = sptr<PictureInPictureController>::MakeSptr(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);
    pipController->window_ = mw;
    pipController->mainWindowId_ = 300;
    PictureInPictureManager::windowToControllerMap_.clear();
    PictureInPictureManager::PutPipControllerInfo(300, pipController);
    auto result = PictureInPictureManager::GetCurrentWindowByMainWindowId(300);
    ASSERT_EQ(mw.GetRefPtr(), result.GetRefPtr());
    ASSERT_EQ(nullptr, PictureInPictureManager::GetCurrentWindowByMainWindowId(301));
    PictureInPictureManager::RemovePipControllerInfo(300);
}

/**
 * @tc.name: GetSameGroupWindowByMainWindowId
 * @tc.desc: GetSameGroupWindowByMainWindowId - found and not found cases
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, GetSameGroupWindowByMainWindowId, TestSize.Level1)
{
    auto mw = sptr<MockWindow>::MakeSptr();
    ASSERT_NE(nullptr, mw);
    auto option = sptr<PipOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    auto pipController = sptr<PictureInPictureController>::MakeSptr(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);
    pipController->window_ = mw;
    pipController->mainWindowId_ = 400;
    PictureInPictureManager::windowToControllerMap_.clear();
    PictureInPictureManager::PutPipControllerInfo(400, pipController);
    PiPWindowState preState = PiPWindowState::STATE_UNDEFINED;
    ASSERT_EQ(mw.GetRefPtr(), PictureInPictureManager::GetSameGroupWindowByMainWindowId(
        400, PiPTemplateType::VIDEO_PLAY, preState).GetRefPtr());
    ASSERT_EQ(nullptr, PictureInPictureManager::GetSameGroupWindowByMainWindowId(
        999, PiPTemplateType::VIDEO_PLAY, preState).GetRefPtr());
    ASSERT_EQ(nullptr, PictureInPictureManager::GetSameGroupWindowByMainWindowId(
        400, PiPTemplateType::VIDEO_NAVIGATION, preState).GetRefPtr());
    PictureInPictureManager::RemovePipControllerInfo(400);
}

/**
 * @tc.name: DoActionEventWithUnknownAction
 * @tc.desc: DoActionEvent - action not found in PIP_ACTION_MAP
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, DoActionEventWithUnknownAction, TestSize.Level1)
{
    auto option = sptr<PipOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    auto pipController = sptr<PictureInPictureController>::MakeSptr(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);
    PictureInPictureManager::windowToControllerMap_.clear();
    pipController->window_ = sptr<MockWindow>::MakeSptr();
    PictureInPictureManager::PutPipControllerInfo(500, pipController);
    std::string unknownAction = "unknown_action_xyz";
    PictureInPictureManager::DoActionEvent(500, unknownAction, 0);
    PictureInPictureManager::RemovePipControllerInfo(500);
}

/**
 * @tc.name: DoActionEventWithControlEvent
 * @tc.desc: DoActionEvent - trigger controller DoActionEvent with status
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, DoActionEventWithControlEvent, TestSize.Level1)
{
    auto option = sptr<PipOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    auto pipController = sptr<PictureInPictureController>::MakeSptr(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);
    PictureInPictureManager::windowToControllerMap_.clear();
    pipController->window_ = sptr<MockWindow>::MakeSptr();
    PictureInPictureManager::PutPipControllerInfo(501, pipController);
    std::string actionName = "nextVideo";
    PictureInPictureManager::DoActionEvent(501, actionName, 1);
    PictureInPictureManager::RemovePipControllerInfo(501);
}

/**
 * @tc.name: DoControlEvent
 * @tc.desc: DoControlEvent
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, DoControlEvent, TestSize.Level1)
{
    auto option = sptr<PipOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    auto pipController = sptr<PictureInPictureController>::MakeSptr(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);
    PictureInPictureManager::windowToControllerMap_.clear();
    pipController->window_ = sptr<MockWindow>::MakeSptr();
    PictureInPictureManager::PutPipControllerInfo(502, pipController);
    PictureInPictureManager::DoControlEvent(502, PiPControlType::VIDEO_PLAY_PAUSE, PiPControlStatus::PLAY);
    PictureInPictureManager::RemovePipControllerInfo(502);
}

/**
 * @tc.name: PipSizeChange
 * @tc.desc: PipSizeChange
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, PipSizeChange, TestSize.Level1)
{
    auto option = sptr<PipOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    auto pipController = sptr<PictureInPictureController>::MakeSptr(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);
    PictureInPictureManager::windowToControllerMap_.clear();
    pipController->window_ = sptr<MockWindow>::MakeSptr();
    PictureInPictureManager::PutPipControllerInfo(503, pipController);
    PictureInPictureManager::PipSizeChange(503, 1920.0, 1080.0, 1.0);
    PictureInPictureManager::RemovePipControllerInfo(503);
}

/**
 * @tc.name: AttachAutoStartControllerWithControllerPromoteFail
 * @tc.desc: AttachAutoStartController - nullptr controller after promote
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, AttachAutoStartControllerWithControllerPromoteFail, TestSize.Level1)
{
    wptr<PictureInPictureControllerBase> invalidController;
    PictureInPictureManager::AttachAutoStartController(0, invalidController);
    ASSERT_TRUE(PictureInPictureManager::autoStartControllerMap_.empty());
}

/**
 * @tc.name: AttachAutoStartControllerWithMaxCount
 * @tc.desc: AttachAutoStartController - reach max count in group
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, AttachAutoStartControllerWithMaxCount, TestSize.Level1)
{
    PictureInPictureManager::autoStartControllerMap_.clear();
    PictureInPictureManager::mainWindowToAutoStartControllersMap_.clear();
    PictureInPictureManager::windowToControllerMap_.clear();
    
    auto option = sptr<PipOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    auto pipController1 = sptr<PictureInPictureController>::MakeSptr(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController1, nullptr);
    pipController1->mainWindowId_ = 600;
    pipController1->handleId_ = 601;
    
    auto pipController2 = sptr<PictureInPictureController>::MakeSptr(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController2, nullptr);
    pipController2->mainWindowId_ = 600;
    pipController2->handleId_ = 602;
    
    PictureInPictureManager::AttachAutoStartController(601, pipController1);
    PictureInPictureManager::AttachAutoStartController(602, pipController2);
    
    PictureInPictureManager::autoStartControllerMap_.clear();
    PictureInPictureManager::mainWindowToAutoStartControllersMap_.clear();
}

/**
 * @tc.name: DetachAutoStartControllerWithNullPromote
 * @tc.desc: DetachAutoStartController - nullptr after promote
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, DetachAutoStartControllerWithNullPromote, TestSize.Level1)
{
    wptr<PictureInPictureControllerBase> invalidController;
    PictureInPictureManager::DetachAutoStartController(0, invalidController);
    ASSERT_TRUE(PictureInPictureManager::autoStartControllerMap_.empty());
}

/**
 * @tc.name: IsActiveControllerWithPromoteFail
 * @tc.desc: IsActiveController - nullptr after promote
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, IsActiveControllerWithPromoteFail, TestSize.Level1)
{
    wptr<PictureInPictureControllerBase> invalidController;
    ASSERT_FALSE(PictureInPictureManager::IsActiveController(invalidController));
}

/**
 * @tc.name: IsActiveControllerWithControllerInMap
 * @tc.desc: IsActiveController - controller found in map but not active state
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, IsActiveControllerWithControllerInMap, TestSize.Level1)
{
    auto option = sptr<PipOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    auto pipController = sptr<PictureInPictureController>::MakeSptr(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);
    pipController->curState_ = PiPWindowState::STATE_STOPPED;
    PictureInPictureManager::windowToControllerMap_.clear();
    PictureInPictureManager::PutPipControllerInfo(700, pipController);
    ASSERT_FALSE(PictureInPictureManager::IsActiveController(pipController));
    PictureInPictureManager::RemovePipControllerInfo(700);
}

/**
 * @tc.name: SetMultiPipConfig
 * @tc.desc: SetMultiPipConfig updates config when windowType is a main window
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, SetMultiPipConfig, TestSize.Level1)
{
    PiPMultiConfig config;
    config.groups.clear();
    PiPGroupConfig group;
    group.groupId = 1;
    group.types = { PiPTemplateType::VIDEO_PLAY };
    group.maxCount = 2;
    config.groups.push_back(group);

    // Main window type -> config is applied.
    PictureInPictureManager::SetMultiPipConfig(config, WindowType::WINDOW_TYPE_APP_MAIN_WINDOW, "test");
    const PiPMultiConfig& retrievedConfig = PictureInPictureManager::GetMultiPipConfig();
    ASSERT_EQ(retrievedConfig.groups.size(), 1);
    ASSERT_EQ(retrievedConfig.groups[0].groupId, 1);
    ASSERT_EQ(retrievedConfig.groups[0].maxCount, 2);
}

/**
 * @tc.name: SetMultiPipConfigNotUpdateWhenNotMainWindow
 * @tc.desc: SetMultiPipConfig keeps current config when windowType is not a main window
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, SetMultiPipConfigNotUpdateWhenNotMainWindow, TestSize.Level1)
{
    PiPMultiConfig largerConfig;
    largerConfig.groups.clear();
    largerConfig.groups = {
        { 1, { PiPTemplateType::VIDEO_PLAY }, 1 },
        { 2, { PiPTemplateType::VIDEO_CALL }, 2 },
        { 3, { PiPTemplateType::VIDEO_MEETING }, 1 }
    };
    // Main window type -> config is applied.
    PictureInPictureManager::SetMultiPipConfig(largerConfig, WindowType::WINDOW_TYPE_APP_MAIN_WINDOW, "mainWindow");
    ASSERT_EQ(PictureInPictureManager::GetMultiPipConfig().groups.size(), 3);

    PiPMultiConfig smallerConfig;
    smallerConfig.groups.clear();
    smallerConfig.groups = {
        { 1, { PiPTemplateType::VIDEO_PLAY }, 1 }
    };
    // Non main window type (sub window) -> config is ignored and previous one retained.
    PictureInPictureManager::SetMultiPipConfig(smallerConfig, WindowType::WINDOW_TYPE_MEDIA, "uiExtension");
    const PiPMultiConfig& retainedConfig = PictureInPictureManager::GetMultiPipConfig();
    ASSERT_EQ(retainedConfig.groups.size(), 3);
    ASSERT_EQ(retainedConfig.groups[0].groupId, 1);
    ASSERT_EQ(retainedConfig.groups[2].groupId, 3);
}

/**
 * @tc.name: SetMultiPipConfigUpdateWhenMainWindow
 * @tc.desc: SetMultiPipConfig updates config and refreshes group counts when windowType is a main window
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, SetMultiPipConfigUpdateWhenMainWindow, TestSize.Level1)
{
    // Register a controller so the update branch also exercises the group-count refresh loop.
    sptr<PipOption> option = new PipOption();
    sptr<PictureInPictureController> pipController =
        new PictureInPictureController(option, nullptr, 300, nullptr);
    PictureInPictureManager::windowToControllerMap_.clear();
    PictureInPictureManager::PutPipControllerInfo(300, pipController);

    // Main window type -> update branch.
    PiPMultiConfig largeConfig;
    largeConfig.groups.clear();
    for (uint32_t i = 1; i <= 3; ++i) {
        PiPGroupConfig group;
        group.groupId = i;
        group.types = { PiPTemplateType::VIDEO_PLAY };
        group.maxCount = 2;
        largeConfig.groups.push_back(group);
    }
    PictureInPictureManager::SetMultiPipConfig(largeConfig, WindowType::WINDOW_TYPE_APP_MAIN_WINDOW, "large");

    const PiPMultiConfig& updatedConfig = PictureInPictureManager::GetMultiPipConfig();
    ASSERT_EQ(updatedConfig.groups.size(), 3);
    ASSERT_EQ(updatedConfig.groups[0].groupId, 1);
    ASSERT_EQ(updatedConfig.groups[2].groupId, 3);
}

/**
 * @tc.name: SetMultiPipConfigSkipWhenNotMainWindow
 * @tc.desc: SetMultiPipConfig skips update when windowType is not a main window and keeps previous config
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, SetMultiPipConfigSkipWhenNotMainWindow, TestSize.Level1)
{
    // Prepare a 3-group config directly so this case only exercises the skip branch.
    PictureInPictureManager::pipMultiConfig_.groups = {
        { 1, { PiPTemplateType::VIDEO_PLAY }, 2 },
        { 2, { PiPTemplateType::VIDEO_PLAY }, 2 },
        { 3, { PiPTemplateType::VIDEO_PLAY }, 2 }
    };
    PictureInPictureManager::pipMultiConfig_.ResetGroupCounts();

    // Non main window type (sub window) -> skip branch, previous config retained.
    PiPMultiConfig smallConfig;
    smallConfig.groups.clear();
    PiPGroupConfig smallGroup;
    smallGroup.groupId = 9;
    smallGroup.types = { PiPTemplateType::VIDEO_PLAY };
    smallGroup.maxCount = 1;
    smallConfig.groups.push_back(smallGroup);
    PictureInPictureManager::SetMultiPipConfig(smallConfig, WindowType::WINDOW_TYPE_MEDIA, "small");

    const PiPMultiConfig& retainedConfig = PictureInPictureManager::GetMultiPipConfig();
    ASSERT_EQ(retainedConfig.groups.size(), 3);
    ASSERT_EQ(retainedConfig.groups[0].groupId, 1);
    ASSERT_EQ(retainedConfig.groups[2].groupId, 3);
}

/**
 * @tc.name: IsTemplateTypeSupported
 * @tc.desc: IsTemplateTypeSupported
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, IsTemplateTypeSupported, TestSize.Level1)
{
    ASSERT_TRUE(PictureInPictureManager::IsTemplateTypeSupported(PiPTemplateType::VIDEO_PLAY));
    ASSERT_FALSE(PictureInPictureManager::IsTemplateTypeSupported(PiPTemplateType::VIDEO_DRIVE));
}

/**
 * @tc.name: IsPipGroupLimitReached
 * @tc.desc: IsPipGroupLimitReached
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, IsPipGroupLimitReached, TestSize.Level1)
{
    ASSERT_FALSE(PictureInPictureManager::IsPipGroupLimitReached(PiPTemplateType::VIDEO_PLAY));
}

/**
 * @tc.name: IsPipGroupLimitReachedWithUnsupportedType
 * @tc.desc: IsPipGroupLimitReached - unsupported template type
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, IsPipGroupLimitReachedWithUnsupportedType, TestSize.Level1)
{
    ASSERT_FALSE(PictureInPictureManager::IsPipGroupLimitReached(PiPTemplateType::VIDEO_DRIVE));
}

/**
 * @tc.name: UpdatePipGroupCountLockedWithNullController
 * @tc.desc: UpdatePipGroupCountLocked - nullptr controller
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, UpdatePipGroupCountLockedWithNullController, TestSize.Level1)
{
    PictureInPictureManager::UpdatePipGroupCountLocked(nullptr, true);
    PictureInPictureManager::UpdatePipGroupCountLocked(nullptr, false);
}

/**
 * @tc.name: UpdatePipGroupCountLockedWithUnsupportedType
 * @tc.desc: UpdatePipGroupCountLocked - template type not in any group
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, UpdatePipGroupCountLockedWithUnsupportedType, TestSize.Level1)
{
    auto option = sptr<PipOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    auto pipController = sptr<PictureInPictureController>::MakeSptr(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);
    PictureInPictureManager::UpdatePipGroupCountLocked(pipController, true);
    PictureInPictureManager::UpdatePipGroupCountLocked(pipController, false);
}

/**
 * @tc.name: HasActiveControllerWithDifferentStates
 * @tc.desc: HasActiveController - test STATE_STOPPED (not active)
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, HasActiveControllerWithDifferentStates, TestSize.Level1)
{
    auto option = sptr<PipOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    auto pipController = sptr<PictureInPictureController>::MakeSptr(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);
    pipController->curState_ = PiPWindowState::STATE_STOPPED;
    PictureInPictureManager::windowToControllerMap_.clear();
    PictureInPictureManager::PutPipControllerInfo(800, pipController);
    ASSERT_FALSE(PictureInPictureManager::HasActiveController());
    PictureInPictureManager::RemovePipControllerInfo(800);
}

/**
 * @tc.name: DoCloseWithReasonByPriority
 * @tc.desc: DoCloseWithReason - test byPriority=true branch
 * @tc.type: FUNC
 */
HWTEST_F(PictureInPictureManagerTest, DoCloseWithReasonByPriority, TestSize.Level1)
{
    auto mw = sptr<MockWindow>::MakeSptr();
    ASSERT_NE(nullptr, mw);
    auto option = sptr<PipOption>::MakeSptr();
    ASSERT_NE(nullptr, option);
    auto pipController = sptr<PictureInPictureController>::MakeSptr(option, nullptr, 100, nullptr);
    ASSERT_NE(pipController, nullptr);
    pipController->window_ = mw;
    pipController->curState_ = PiPWindowState::STATE_STARTED;
    PictureInPictureManager::windowToControllerMap_.clear();
    PictureInPictureManager::PutPipControllerInfo(900, pipController);
    PictureInPictureManager::DoCloseWithReason(900, true, true, PiPStateChangeReason::OTHER);
    PictureInPictureManager::RemovePipControllerInfo(900);
}
} // namespace
} // namespace Rosen
} // namespace OHOS