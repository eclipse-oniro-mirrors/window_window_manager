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

#include "move_drag_controller.h"

#include <gtest/gtest.h>
#include <memory>

#include "pointer_event.h"
#include "ui/rs_surface_node.h"

#include "display_manager.h"
#include "mock_vsync_station.h"
#include "pc_fold_screen_manager.h"
#include "scene_board_judgement.h"
#include "scene_session.h"
#include "screen_manager.h"
#include "screen_session_manager_client/include/screen_session_manager_client.h"
#include "session.h"
#include "session/screen/include/screen_session.h"
#include "window_display_isolation_policy.h"
#include "window_manager_hilog.h"
#include "window_scene.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {
class MoveDragControllerTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    void SetUp() override;
    void TearDown() override;
    sptr<MoveDragController> moveDragController;
    sptr<SceneSession> session_;
    std::shared_ptr<MockVsyncStation> mockVsyncStation_;
};

// Configuration updates affect new controllers, while existing instances retain their snapshot.
HWTEST_F(MoveDragControllerTest, MoveDragConfigSnapshot, TestSize.Level1)
{
    auto original = sptr<MoveDragController>::MakeSptr(session_);
    MoveDragConfig originalConfig;
    originalConfig.moveResampleConfig = original->moveResampleConfig_;
    originalConfig.movingEventThrottleIntervalUs = original->movingEventThrottleIntervalUs_;
    MoveResampleConfig config;
    config.enable = true;
    config.minFps = 60;
    config.maxFps = 120;
    config.pointerTypes = { MMI::PointerEvent::SOURCE_TYPE_MOUSE };
    config.secondaryPhaseEnable = true;
    config.secondaryPhaseLeadTimeMs = 3;
    MoveDragConfig dragConfig;
    dragConfig.moveResampleConfig = config;
    dragConfig.movingEventThrottleIntervalUs = 8000;
    MoveDragController::SetMoveDragConfig(dragConfig);
    auto first = sptr<MoveDragController>::MakeSptr(session_);
    EXPECT_EQ(first->moveResampleConfig_.ToString(), config.ToString());
    EXPECT_EQ(first->movingEventThrottleIntervalUs_, 8000u);

    MoveResampleConfig defaults;
    MoveDragController::SetMoveDragConfig(MoveDragConfig {});
    auto second = sptr<MoveDragController>::MakeSptr(session_);
    EXPECT_EQ(second->moveResampleConfig_.ToString(), defaults.ToString());
    EXPECT_EQ(second->movingEventThrottleIntervalUs_, 0u);
    EXPECT_EQ(first->moveResampleConfig_.ToString(), config.ToString());
    EXPECT_EQ(first->movingEventThrottleIntervalUs_, 8000u);
    MoveDragController::SetMoveDragConfig(originalConfig);
}

void MoveDragControllerTest::SetUpTestCase() {}

void MoveDragControllerTest::TearDownTestCase() {}

void MoveDragControllerTest::SetUp()
{
    SessionInfo info;
    info.abilityName_ = "testSession1";
    info.moduleName_ = "testSession2";
    info.bundleName_ = "testSession3";
    session_ = sptr<SceneSession>::MakeSptr(info, nullptr);

    mockVsyncStation_ = std::make_shared<MockVsyncStation>();
    session_->SetVsyncStation(mockVsyncStation_);

    moveDragController = sptr<MoveDragController>::MakeSptr(wptr(session_));
}

void MoveDragControllerTest::TearDown()
{
    session_ = nullptr;
    moveDragController = nullptr;
    mockVsyncStation_ = nullptr;
}

namespace {
/**
 * @tc.name: SetStartMoveFlag
 * @tc.desc: test function : SetStartMoveFlag
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, SetStartMoveFlag, TestSize.Level0)
{
    moveDragController->hasPointDown_ = false;
    moveDragController->SetStartMoveFlag(true);
    ASSERT_FALSE(moveDragController->isStartMove_);
    moveDragController->hasPointDown_ = true;
    moveDragController->SetStartMoveFlag(true);
    ASSERT_TRUE(moveDragController->isStartMove_);
    moveDragController->hasPointDown_ = false;
}

/**
 * @tc.name: GetStartMoveFlag
 * @tc.desc: test function : GetStartMoveFlag
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, GetStartMoveFlag, TestSize.Level0)
{
    auto preIsStartMove = moveDragController->isStartMove_;
    auto preHasPointDown = moveDragController->hasPointDown_;
    moveDragController->hasPointDown_ = false;
    moveDragController->SetStartMoveFlag(true);
    bool res = moveDragController->GetStartMoveFlag();
    EXPECT_EQ(preIsStartMove, res);
    moveDragController->SetStartMoveFlag(false);
    res = moveDragController->GetStartMoveFlag();
    EXPECT_EQ(false, res);
    moveDragController->hasPointDown_ = true;
    moveDragController->SetStartMoveFlag(true);
    res = moveDragController->GetStartMoveFlag();
    EXPECT_EQ(true, res);
    moveDragController->SetStartMoveFlag(false);
    res = moveDragController->GetStartMoveFlag();
    EXPECT_EQ(false, res);
    moveDragController->isStartMove_ = preIsStartMove;
    moveDragController->hasPointDown_ = preHasPointDown;
}

/**
 * @tc.name: GetStartDragFlag
 * @tc.desc: test function : GetStartDragFlag
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, GetStartDragFlag, TestSize.Level1)
{
    bool res = moveDragController->GetStartDragFlag();
    EXPECT_EQ(false, res);
}

/**
 * @tc.name: TestDisplayIdAccessors
 * @tc.desc: Verify start and end display IDs are returned from controller state
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestDisplayIdAccessors, TestSize.Level1)
{
    constexpr DisplayId START_DISPLAY_ID = 1;
    constexpr DisplayId END_DISPLAY_ID = 2;
    moveDragController->startDisplayId_ = START_DISPLAY_ID;
    moveDragController->endDisplayId_ = END_DISPLAY_ID;

    EXPECT_EQ(START_DISPLAY_ID, moveDragController->GetStartDisplayId());
    EXPECT_EQ(END_DISPLAY_ID, moveDragController->GetEndDisplayId());
}

/**
 * @tc.name: TestOverlappedDisplayIds
 * @tc.desc: Verify overlapped display IDs are added, deduplicated and cleared
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestOverlappedDisplayIds, TestSize.Level1)
{
    constexpr DisplayId DISPLAY_ID = 1;
    moveDragController->ClearOverlappedDisplayIds();
    EXPECT_TRUE(moveDragController->GetOverlappedDisplayIds().empty());

    EXPECT_TRUE(moveDragController->AddOverlappedDisplayId(DISPLAY_ID));
    EXPECT_FALSE(moveDragController->AddOverlappedDisplayId(DISPLAY_ID));
    EXPECT_EQ(moveDragController->GetOverlappedDisplayIds().size(), 1);
    EXPECT_EQ(moveDragController->GetOverlappedDisplayIds().count(DISPLAY_ID), 1);

    moveDragController->ClearOverlappedDisplayIds();
    EXPECT_TRUE(moveDragController->GetOverlappedDisplayIds().empty());
}

/**
 * @tc.name: GetTargetRect
 * @tc.desc: test function : GetTargetRect
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, GetTargetRect, TestSize.Level1)
{
    uint32_t tmp = 0;
    int32_t pos = 0;
    moveDragController->InitMoveDragProperty();
    WSRect res = moveDragController->GetTargetRect(MoveDragController::TargetRectCoordinate::GLOBAL);
    EXPECT_EQ(tmp, res.height_);
    EXPECT_EQ(tmp, res.width_);
    EXPECT_EQ(pos, res.posX_);
    EXPECT_EQ(pos, res.posY_);

    res = moveDragController->GetTargetRect(MoveDragController::TargetRectCoordinate::RELATED_TO_START_DISPLAY);
    EXPECT_EQ(tmp, res.height_);
    EXPECT_EQ(tmp, res.width_);
    EXPECT_EQ(pos, res.posX_);
    EXPECT_EQ(pos, res.posY_);
}

/**
 * @tc.name: InitCrossDisplayProperty
 * @tc.desc: test function : InitCrossDisplayProperty
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, InitCrossDisplayProperty, TestSize.Level0)
{
    moveDragController->InitCrossDisplayProperty(1);
    ASSERT_EQ(true,
              moveDragController->GetOverlappedDisplayIds().find(1) !=
                  moveDragController->GetOverlappedDisplayIds().end());
}

/**
 * @tc.name: SetOriginalMoveDragPos
 * @tc.desc: test function : SetOriginalMoveDragPos
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, SetOriginalMoveDragPos, TestSize.Level0)
{
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    int32_t pointerId = pointerEvent->GetPointerId();
    int32_t pointerType = pointerEvent->GetSourceType();
    int32_t pointerPosX = 10;
    int32_t pointerPosY = 30;
    int32_t pointerWindowX = 10;
    int32_t pointerWindowY = 10;
    WSRect winRect = { 100, 100, 1000, 1000 };
    moveDragController->SetOriginalMoveDragPos(
        pointerId, pointerType, pointerPosX, pointerPosY, pointerWindowX, pointerWindowY, winRect);
    ASSERT_EQ(moveDragController->moveDragProperty_.pointerId_, pointerId);
    ASSERT_EQ(moveDragController->moveDragProperty_.pointerType_, pointerType);
    ASSERT_EQ(moveDragController->moveDragProperty_.originalPointerPosX_, pointerPosX);
    ASSERT_EQ(moveDragController->moveDragProperty_.originalPointerPosY_, pointerPosY);
    ASSERT_EQ(moveDragController->moveDragProperty_.originalPointerWindowX_, pointerWindowX);
    ASSERT_EQ(moveDragController->moveDragProperty_.originalPointerWindowY_, pointerWindowY);
    ASSERT_EQ(moveDragController->moveDragProperty_.originalRect_, winRect);
}

/**
 * @tc.name: UpdateGravityWhenDrag
 * @tc.desc: test function : UpdateGravityWhenDrag
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, UpdateGravityWhenDrag, TestSize.Level0)
{
    struct RSSurfaceNodeConfig config;
    std::shared_ptr<RSSurfaceNode> surfaceNode = RSSurfaceNode::Create(config);
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(nullptr, surfaceNode);
        ASSERT_NE(nullptr, pointerEvent);
        pointerEvent->SetButtonId(MMI::PointerEvent::MOUSE_BUTTON_LEFT);
        pointerEvent->SetSourceType(MMI::PointerEvent::SOURCE_TYPE_MOUSE);
        pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_BUTTON_DOWN);
        moveDragController->UpdateGravityWhenDrag(nullptr, surfaceNode);
        moveDragController->UpdateGravityWhenDrag(pointerEvent, nullptr);
        moveDragController->resizeAreaType_ = AreaType::UNDEFINED;
        moveDragController->UpdateGravityWhenDrag(pointerEvent, surfaceNode);
        moveDragController->resizeAreaType_ = AreaType::RIGHT;
        moveDragController->UpdateGravityWhenDrag(pointerEvent, surfaceNode);
        auto modifier = surfaceNode->GetModifierByType(ModifierNG::RSModifierType::CLIP_TO_FRAME);
        ASSERT_NE(modifier, nullptr);

        pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_BUTTON_DOWN);
        moveDragController->UpdateGravityWhenDrag(pointerEvent, surfaceNode);
        modifier = surfaceNode->GetModifierByType(ModifierNG::RSModifierType::CLIP_TO_FRAME);
        ASSERT_NE(modifier, nullptr);

        pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_DOWN);
        moveDragController->UpdateGravityWhenDrag(pointerEvent, surfaceNode);
        modifier = surfaceNode->GetModifierByType(ModifierNG::RSModifierType::CLIP_TO_FRAME);
        ASSERT_NE(modifier, nullptr);

        pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_UP);
        moveDragController->UpdateGravityWhenDrag(pointerEvent, surfaceNode);
        modifier = surfaceNode->GetModifierByType(ModifierNG::RSModifierType::CLIP_TO_FRAME);
        ASSERT_NE(modifier, nullptr);

        pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_BUTTON_UP);
        moveDragController->UpdateGravityWhenDrag(pointerEvent, surfaceNode);
        modifier = surfaceNode->GetModifierByType(ModifierNG::RSModifierType::CLIP_TO_FRAME);
        ASSERT_NE(modifier, nullptr);

        pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_CANCEL);
        moveDragController->UpdateGravityWhenDrag(pointerEvent, surfaceNode);
        modifier = surfaceNode->GetModifierByType(ModifierNG::RSModifierType::CLIP_TO_FRAME);
        ASSERT_NE(modifier, nullptr);

        pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_UNKNOWN);
        moveDragController->UpdateGravityWhenDrag(pointerEvent, surfaceNode);
        modifier = surfaceNode->GetModifierByType(ModifierNG::RSModifierType::CLIP_TO_FRAME);
        ASSERT_NE(modifier, nullptr);
    }
}

/**
 * @tc.name: CalcMoveInputBarRect
 * @tc.desc: test function : CalcMoveInputBarRect
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, CalcMoveInputBarRect, TestSize.Level1)
{
    moveDragController->InitMoveDragProperty();
    moveDragController->SetMoveAvailableArea({ 0, 75, 3120, 1980 });
    moveDragController->SetMoveInputBarStartDisplayId(1);
    WSRect originalRect = { 10, 20, 336, 146 };

    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    pointerEvent->SetTargetDisplayId(1);
    pointerEvent->SetPointerId(1);
    pointerEvent->SetSourceType(MMI::PointerEvent::SOURCE_TYPE_MOUSE);
    MMI::PointerEvent::PointerItem pointerItem;
    pointerItem.SetPointerId(1);
    pointerItem.SetOriginPointerId(1);
    pointerItem.SetDisplayX(100);
    pointerItem.SetDisplayY(200);
    pointerEvent->AddPointerItem(pointerItem);
    int32_t pointerPosX = 10;
    int32_t pointerPosY = 30;
    int32_t pointerWindowX = 10;
    int32_t pointerWindowY = 10;
    moveDragController->SetOriginalMoveDragPos(pointerItem.GetOriginPointerId(),
                                               pointerEvent->GetSourceType(),
                                               pointerPosX,
                                               pointerPosY,
                                               pointerWindowX,
                                               pointerWindowY,
                                               originalRect);
    moveDragController->CalcMoveInputBarRect(pointerEvent, originalRect, SizeChangeReason::DRAG_MOVE);

    ASSERT_EQ(90, moveDragController->moveDragProperty_.targetRect_.posX_);
    ASSERT_EQ(190, moveDragController->moveDragProperty_.targetRect_.posY_);
}

/**
 * @tc.name: AdjustTargetPositionByAvailableArea
 * @tc.desc: test function : AdjustTargetPositionByAvailableArea
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, AdjustTargetPositionByAvailableArea, TestSize.Level1)
{
    DMRect moveAvailableArea = { 0, 75, 3120, 1980 };
    WSRect originalRect = { 10, 20, 336, 146 };
    moveDragController->moveAvailableArea_ = moveAvailableArea;
    moveDragController->moveDragProperty_.originalRect_ = originalRect;

    int32_t x;
    int32_t y;

    x = 50, y = 100;
    moveDragController->AdjustTargetPositionByAvailableArea(x, y);
    EXPECT_EQ(x, 50);
    EXPECT_EQ(y, 100);

    x = -10, y = 100;
    moveDragController->AdjustTargetPositionByAvailableArea(x, y);
    EXPECT_EQ(x, 0);
    EXPECT_EQ(y, 100);

    x = 3200, y = 200;
    moveDragController->AdjustTargetPositionByAvailableArea(x, y);
    EXPECT_EQ(x, 2784);
    EXPECT_EQ(y, 200);

    x = 100, y = 60;
    moveDragController->AdjustTargetPositionByAvailableArea(x, y);
    EXPECT_EQ(x, 100);
    EXPECT_EQ(y, 75);

    x = 100, y = 1980;
    moveDragController->AdjustTargetPositionByAvailableArea(x, y);
    EXPECT_EQ(x, 100);
    EXPECT_EQ(y, 1909);
}

/**
 * @tc.name: EventDownInit
 * @tc.desc: test function : EventDownInit
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, EventDownInit, TestSize.Level1)
{
    moveDragController->InitMoveDragProperty();
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    WSRect originalRect = { 100, 100, 1000, 1000 };
    session_->SetSessionRect(originalRect);
    session_->SetSessionGlobalRect(originalRect);

    pointerEvent = MMI::PointerEvent::Create();
    pointerEvent->SetButtonId(MMI::PointerEvent::MOUSE_BUTTON_RIGHT);
    pointerEvent->SetSourceType(MMI::PointerEvent::SOURCE_TYPE_MOUSE);

    auto res = moveDragController->EventDownInit(pointerEvent);
    EXPECT_EQ(false, res);
    pointerEvent->SetButtonId(MMI::PointerEvent::MOUSE_BUTTON_LEFT);
    pointerEvent->SetTargetDisplayId(0);
    MMI::PointerEvent::PointerItem pointerItem;
    pointerItem.SetPointerId(0);
    pointerItem.SetOriginPointerId(0);
    pointerItem.SetWindowX(5);
    pointerItem.SetWindowY(5);
    pointerEvent->SetPointerId(0);
    pointerEvent->AddPointerItem(pointerItem);
    originalRect = { 10, 10, 10, 10 };
    session_->SetSessionRect(originalRect);
    session_->SetSessionGlobalRect(originalRect);
    res = moveDragController->EventDownInit(pointerEvent);
    EXPECT_EQ(true, res);
}

/**
 * @tc.name: EventDownInit01
 * @tc.desc: test function : EventDownInit
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, EventDownInit01, TestSize.Level1)
{
    moveDragController->InitMoveDragProperty();
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    MMI::PointerEvent::PointerItem pointerItem;
    pointerItem.SetPointerId(1);
    pointerItem.SetOriginPointerId(1);
    pointerItem.SetWindowX(1);
    pointerItem.SetWindowY(1);
    pointerEvent->SetPointerId(1);
    pointerEvent->AddPointerItem(pointerItem);
    pointerEvent->SetButtonId(MMI::PointerEvent::MOUSE_BUTTON_LEFT);
    pointerEvent->SetSourceType(MMI::PointerEvent::SOURCE_TYPE_MOUSE);
    WSRect originalRect = { 100, 100, 1000, 1000 };
    session_->SetSessionRect(originalRect);
    session_->SetSessionGlobalRect(originalRect);
    auto res = moveDragController->EventDownInit(pointerEvent);
    EXPECT_EQ(true, res);
}

/**
 * @tc.name: EventDownInit02
 * @tc.desc: test function : EventDownInit
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, EventDownInit02, TestSize.Level1)
{
    moveDragController->InitMoveDragProperty();
    moveDragController->winType_ = WindowType::WINDOW_TYPE_FLOAT;
    moveDragController->moveDragProperty_.scaleX_ = 1.0;
    moveDragController->moveDragProperty_.scaleY_ = 1.0;
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    MMI::PointerEvent::PointerItem pointerItem;
    pointerItem.SetPointerId(1);
    pointerItem.SetOriginPointerId(1);
    pointerItem.SetWindowX(1);
    pointerItem.SetWindowY(1);
    pointerEvent->SetPointerId(1);
    pointerEvent->AddPointerItem(pointerItem);
    pointerEvent->SetButtonId(MMI::PointerEvent::MOUSE_BUTTON_LEFT);
    pointerEvent->SetSourceType(MMI::PointerEvent::SOURCE_TYPE_MOUSE);
    WSRect originalRect = { 100, 100, 1000, 1000 };
    moveDragController->parentRect_ = { 100, 100, 1000, 1000 };
    session_->SetSessionRect(originalRect);
    session_->SetSessionGlobalRect(originalRect);
    auto res = moveDragController->EventDownInit(pointerEvent);
    EXPECT_EQ(true, res);
    EXPECT_EQ(originalRect, moveDragController->moveDragProperty_.originalRect_);
}

/**
 * @tc.name: CalcFirstOriginalRectPos
 * @tc.desc: test function : CalcFirstOriginalRectPos
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, CalcFirstOriginalRectPos, TestSize.Level1)
{
    moveDragController->InitMoveDragProperty();
    moveDragController->winType_ = WindowType::WINDOW_TYPE_FLOAT;
    moveDragController->moveDragProperty_.scaleX_ = 2.0;
    moveDragController->moveDragProperty_.scaleY_ = 2.0;
    moveDragController->parentRect_ = { 10, 20, 30, 40 };
    WSRect windowRect = { 50, 60, 70, 80 };
    WSRect res = moveDragController->CalcFirstOriginalRectPos(windowRect);
    EXPECT_EQ(windowRect.posX_ / moveDragController->moveDragProperty_.scaleX_, res.posX_);
    EXPECT_EQ(windowRect.posY_ / moveDragController->moveDragProperty_.scaleY_, res.posY_);

    moveDragController->winType_ = WindowType::WINDOW_TYPE_APP_SUB_WINDOW;
    res = moveDragController->CalcFirstOriginalRectPos(windowRect);
    const float expectedPosX = (windowRect.posX_ - moveDragController->parentRect_.posX_) /
                                moveDragController->moveDragProperty_.scaleX_;
    const float expectedPosY = (windowRect.posY_ - moveDragController->parentRect_.posY_) /
                                moveDragController->moveDragProperty_.scaleY_;
    EXPECT_EQ(expectedPosX, res.posX_);
    EXPECT_EQ(expectedPosY, res.posY_);
    
    moveDragController->winType_ = WindowType::WINDOW_TYPE_DIALOG;
    res = moveDragController->CalcFirstOriginalRectPos(windowRect);
    EXPECT_EQ(expectedPosX, res.posX_);
    EXPECT_EQ(expectedPosY, res.posY_);
}

/**
 * @tc.name: CalcFirstOriginalRectPos_scaleZero
 * @tc.desc: test function : CalcFirstOriginalRectPos
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, CalcFirstOriginalRectPos_scaleZero, TestSize.Level1)
{
    moveDragController->InitMoveDragProperty();
    moveDragController->winType_ = WindowType::WINDOW_TYPE_FLOAT;
    moveDragController->moveDragProperty_.scaleX_ = 0.0;
    moveDragController->moveDragProperty_.scaleY_ = 0.0;
    WSRect windowRect = { 100, 100, 1000, 1000 };
    WSRect res = moveDragController->CalcFirstOriginalRectPos(windowRect);
    EXPECT_EQ(windowRect.posX_, res.posX_);
    EXPECT_EQ(windowRect.posY_, res.posY_);
}

/**
 * @tc.name: CalcFreeformTargetRect
 * @tc.desc: test function : CalcFreeformTargetRect
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, CalcFreeformTargetRect, TestSize.Level1)
{
    AreaType type = AreaType::RIGHT;
    WSRect originalRect = { 100, 100, 1000, 1000 };
    int32_t tranX = 10;
    int32_t tranY = 30;
    ASSERT_TRUE((moveDragController != nullptr));
    moveDragController->CalcFreeformTargetRect(type, tranX, tranY, originalRect);
    type = AreaType::LEFT;
    moveDragController->CalcFreeformTargetRect(type, tranX, tranY, originalRect);
    type = AreaType::RIGHT;
    moveDragController->CalcFreeformTargetRect(type, tranX, tranY, originalRect);
    type = AreaType::BOTTOM;
    ASSERT_TRUE((moveDragController != nullptr));
    moveDragController->CalcFreeformTargetRect(type, tranX, tranY, originalRect);
    originalRect = { 100, 100, 1000, 0 };
    ASSERT_TRUE((moveDragController != nullptr));
    moveDragController->CalcFreeformTargetRect(type, tranX, tranY, originalRect);
    originalRect = { 100, 100, 500, 100 };
    moveDragController->limits_ = { 3, 3, 3, 3, 2.0, 2.0 };
    ASSERT_TRUE((moveDragController != nullptr));
    moveDragController->CalcFreeformTargetRect(type, tranX, tranY, originalRect);
    moveDragController->isAdaptToDragScale_ = true;
    originalRect = { 100, 100, 500, 100 };
    moveDragController->limits_ = { 3, 3, 3, 3, 2.0, 2.0 };
    ASSERT_TRUE((moveDragController != nullptr));
    moveDragController->CalcFreeformTargetRect(type, tranX, tranY, originalRect);
    moveDragController->isAdaptToDragScale_ = false;
    type = AreaType::RIGHT;
    originalRect = { 100, 100, 500, 0 };
    ASSERT_TRUE((moveDragController != nullptr));
    moveDragController->CalcFreeformTargetRect(type, tranX, tranY, originalRect);
    originalRect = { 100, 100, 100, 100 };
    ASSERT_TRUE((moveDragController != nullptr));
    moveDragController->CalcFreeformTargetRect(type, tranX, tranY, originalRect);
    type = AreaType::UNDEFINED;
    originalRect = { 100, 100, 500, 100 };
    ASSERT_TRUE((moveDragController != nullptr));
    moveDragController->CalcFreeformTargetRect(type, tranX, tranY, originalRect);
    type = AreaType::RIGHT;
    ASSERT_TRUE((moveDragController != nullptr));
    moveDragController->CalcFreeformTargetRect(type, tranX, tranY, originalRect);
    moveDragController->limits_ = { 3, 3, 3, 3, 0.0001, 0.0001 };
    ASSERT_TRUE((moveDragController != nullptr));
    moveDragController->CalcFreeformTargetRect(type, tranX, tranY, originalRect);
}

/**
 * @tc.name: CalcFixedAspectRatioTargetRect01
 * @tc.desc: test function : CalcFixedAspectRatioTargetRect01
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, CalcFixedAspectRatioTargetRect01, TestSize.Level0)
{
    AreaType type = AreaType::RIGHT;
    float aspectRatio = 0.5;
    WSRect originalRect = { 100, 100, 1000, 1000 };
    int32_t tranX = 0;
    int32_t tranY = 0;
    ASSERT_TRUE((moveDragController != nullptr));
    moveDragController->CalcFixedAspectRatioTargetRect(type, tranX, tranY, aspectRatio, originalRect);
}

/**
 * @tc.name: CalcFixedAspectRatioTargetRect02
 * @tc.desc: test function : CalcFixedAspectRatioTargetRect02
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, CalcFixedAspectRatioTargetRect02, TestSize.Level1)
{
    AreaType type = AreaType::RIGHT;
    float aspectRatio = 0.5;
    WSRect originalRect = { 100, 100, 1000, 1000 };
    int32_t tranX = 20;
    int32_t tranY = 20;
    ASSERT_TRUE((moveDragController != nullptr));
    type = AreaType::UNDEFINED;
    moveDragController->mainMoveAxis_ = MoveDragController::AxisType::UNDEFINED;
    tranX = 0;
    tranY = 0;
    moveDragController->CalcFixedAspectRatioTargetRect(type, tranX, tranY, aspectRatio, originalRect);
    type = AreaType::RIGHT;
    moveDragController->CalcFixedAspectRatioTargetRect(type, tranX, tranY, aspectRatio, originalRect);
    moveDragController->mainMoveAxis_ = MoveDragController::AxisType::X_AXIS;
    moveDragController->CalcFixedAspectRatioTargetRect(type, tranX, tranY, aspectRatio, originalRect);
    type = AreaType::LEFT_TOP;
    moveDragController->CalcFixedAspectRatioTargetRect(type, tranX, tranY, aspectRatio, originalRect);
    type = AreaType::RIGHT_TOP;
    moveDragController->CalcFixedAspectRatioTargetRect(type, tranX, tranY, aspectRatio, originalRect);
    type = AreaType::RIGHT_BOTTOM;
    moveDragController->CalcFixedAspectRatioTargetRect(type, tranX, tranY, aspectRatio, originalRect);
    type = AreaType::LEFT_BOTTOM;
    moveDragController->CalcFixedAspectRatioTargetRect(type, tranX, tranY, aspectRatio, originalRect);
    type = AreaType::LEFT;
    moveDragController->CalcFixedAspectRatioTargetRect(type, tranX, tranY, aspectRatio, originalRect);
    type = AreaType::TOP;
    moveDragController->CalcFixedAspectRatioTargetRect(type, tranX, tranY, aspectRatio, originalRect);
    type = AreaType::RIGHT;
    moveDragController->CalcFixedAspectRatioTargetRect(type, tranX, tranY, aspectRatio, originalRect);
    type = AreaType::BOTTOM;
    moveDragController->CalcFixedAspectRatioTargetRect(type, tranX, tranY, aspectRatio, originalRect);
    type = AreaType::UNDEFINED;
    moveDragController->CalcFixedAspectRatioTargetRect(type, tranX, tranY, aspectRatio, originalRect);
}

/**
 * @tc.name: CalcFreeformTranslateLimits01
 * @tc.desc: test function : CalcFreeformTranslateLimits01
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, CalcFreeformTranslateLimits01, TestSize.Level0)
{
    AreaType type = AreaType::RIGHT;
    ASSERT_TRUE((moveDragController != nullptr));
    moveDragController->CalcFreeformTranslateLimits(type);
    type = AreaType::BOTTOM;
    moveDragController->CalcFreeformTranslateLimits(type);
    type = AreaType::TOP;
    moveDragController->CalcFreeformTranslateLimits(type);
    type = AreaType::LEFT;
    moveDragController->CalcFreeformTranslateLimits(type);
}

/**
 * @tc.name: CalcFixedAspectRatioTranslateLimitsAbnormalBranches
 * @tc.desc: Verify early-return and default branch (invalid AreaType) behaviors
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, CalcFixedAspectRatioTranslateLimitsAbnormalBranches, TestSize.Level1)
{
    moveDragController->limits_ = WindowLimits(300, 150, 100, 50, FLT_MAX, 0.0f);
    moveDragController->decoration_ = {0, 0, 0, 0}; // no decoration
    moveDragController->moveDragProperty_.originalRect_ = {0, 0, 200, 120};
    moveDragController->minTranX_ = INT32_MIN;
    moveDragController->minTranY_ = INT32_MIN;
    moveDragController->maxTranX_ = INT32_MAX;
    moveDragController->maxTranY_ = INT32_MAX;

    // Case 1: aspectRatio_ is near zero -> early return, no modification
    moveDragController->aspectRatio_ = 0.0f;
    moveDragController->CalcFixedAspectRatioTranslateLimits(AreaType::LEFT);
    EXPECT_EQ(moveDragController->minTranX_, INT32_MIN);
    EXPECT_EQ(moveDragController->minTranY_, INT32_MIN);
    EXPECT_EQ(moveDragController->maxTranX_, INT32_MAX);
    EXPECT_EQ(moveDragController->maxTranY_, INT32_MAX);

    // Case 2: invalid AreaType -> no modification
    moveDragController->aspectRatio_ = 2.0f;
    moveDragController->CalcFixedAspectRatioTranslateLimits(AreaType::UNDEFINED);
    EXPECT_EQ(moveDragController->minTranX_, INT32_MIN);
    EXPECT_EQ(moveDragController->minTranY_, INT32_MIN);
    EXPECT_EQ(moveDragController->maxTranX_, INT32_MAX);
    EXPECT_EQ(moveDragController->maxTranY_, INT32_MAX);
}

/**
 * @tc.name: CalcFixedAspectRatioTranslateLimitsNormalBranches
 * @tc.desc: Verify correct translate limits for all handled AreaType when aspectRatio is valid
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, CalcFixedAspectRatioTranslateLimitsNormalBranches, TestSize.Level1)
{
    moveDragController->limits_ = WindowLimits(300, 150, 100, 50, FLT_MAX, 0.0f); // compatible with aspectRatio = 2.0
    moveDragController->decoration_ = {0, 0, 0, 0};  // no decoration
    moveDragController->moveDragProperty_.originalRect_ = {0, 0, 200, 120};
    moveDragController->aspectRatio_ = 2.0f;

    // Case 1: LEFT
    moveDragController->CalcFixedAspectRatioTranslateLimits(AreaType::LEFT);
    EXPECT_EQ(moveDragController->minTranX_, -100);
    EXPECT_EQ(moveDragController->maxTranX_, 100);
    EXPECT_EQ(moveDragController->minTranY_, -70);
    EXPECT_EQ(moveDragController->maxTranY_, 30);

    // Case 2: LEFT_BOTTOM
    moveDragController->CalcFixedAspectRatioTranslateLimits(AreaType::LEFT_BOTTOM);
    EXPECT_EQ(moveDragController->minTranX_, -100);
    EXPECT_EQ(moveDragController->maxTranX_, 100);
    EXPECT_EQ(moveDragController->minTranY_, -70);
    EXPECT_EQ(moveDragController->maxTranY_, 30);

    // Case 3: LEFT_TOP
    moveDragController->CalcFixedAspectRatioTranslateLimits(AreaType::LEFT_TOP);
    EXPECT_EQ(moveDragController->minTranX_, -100);
    EXPECT_EQ(moveDragController->maxTranX_, 100);
    EXPECT_EQ(moveDragController->minTranY_, -30);
    EXPECT_EQ(moveDragController->maxTranY_, 70);

    // Case 4: RIGHT
    moveDragController->CalcFixedAspectRatioTranslateLimits(AreaType::RIGHT);
    EXPECT_EQ(moveDragController->minTranX_, -100);
    EXPECT_EQ(moveDragController->maxTranX_, 100);
    EXPECT_EQ(moveDragController->minTranY_, -70);
    EXPECT_EQ(moveDragController->maxTranY_, 30);

    // Case 5: RIGHT_BOTTOM
    moveDragController->CalcFixedAspectRatioTranslateLimits(AreaType::RIGHT_BOTTOM);
    EXPECT_EQ(moveDragController->minTranX_, -100);
    EXPECT_EQ(moveDragController->maxTranX_, 100);
    EXPECT_EQ(moveDragController->minTranY_, -70);
    EXPECT_EQ(moveDragController->maxTranY_, 30);

    // Case 6: BOTTOM
    moveDragController->CalcFixedAspectRatioTranslateLimits(AreaType::BOTTOM);
    EXPECT_EQ(moveDragController->minTranX_, -100);
    EXPECT_EQ(moveDragController->maxTranX_, 100);
    EXPECT_EQ(moveDragController->minTranY_, -70);
    EXPECT_EQ(moveDragController->maxTranY_, 30);

    // Case 7: RIGHT_TOP
    moveDragController->CalcFixedAspectRatioTranslateLimits(AreaType::RIGHT_TOP);
    EXPECT_EQ(moveDragController->minTranX_, -100);
    EXPECT_EQ(moveDragController->maxTranX_, 100);
    EXPECT_EQ(moveDragController->minTranY_, -30);
    EXPECT_EQ(moveDragController->maxTranY_, 70);

    // Case 8: TOP
    moveDragController->CalcFixedAspectRatioTranslateLimits(AreaType::TOP);
    EXPECT_EQ(moveDragController->minTranX_, -100);
    EXPECT_EQ(moveDragController->maxTranX_, 100);
    EXPECT_EQ(moveDragController->minTranY_, -30);
    EXPECT_EQ(moveDragController->maxTranY_, 70);
}

/**
 * @tc.name: FixTranslateByLimits01
 * @tc.desc: test function : FixTranslateByLimits01
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, FixTranslateByLimits01, TestSize.Level1)
{
    int32_t tranX = 100;
    int32_t tranY = 100;
    moveDragController->maxTranX_ = 50;
    moveDragController->maxTranY_ = 50;
    ASSERT_TRUE((moveDragController != nullptr));
    moveDragController->FixTranslateByLimits(tranX, tranY);
    tranX = 10;
    moveDragController->FixTranslateByLimits(tranX, tranY);
    tranY = 10;
    moveDragController->FixTranslateByLimits(tranX, tranY);
}

/**
 * @tc.name: FixTranslateByLimitsDpiScale001
 * @tc.desc: DpiForceScale enabled and scale valid, bounds are scaled before clamp
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, FixTranslateByLimitsDpiScale001, TestSize.Level1)
{
    ASSERT_NE(session_, nullptr);
    ASSERT_NE(moveDragController, nullptr);
    session_->SetIsDpiForceScale(true);
    session_->SetDpiForceScale(2.0f);
    EXPECT_TRUE(session_->GetIsDpiForceScale());
    EXPECT_EQ(session_->GetDpiForceScale(), 2.0f);

    moveDragController->minTranX_ = -100;
    moveDragController->maxTranX_ = 50;
    moveDragController->minTranY_ = -30;
    moveDragController->maxTranY_ = 70;

    // scaled bounds: X [-200, 100], Y [-60, 140]
    int32_t tranX = 200;
    int32_t tranY = 200;
    moveDragController->FixTranslateByLimits(tranX, tranY);
    EXPECT_EQ(tranX, 100); // clamped by scaled maxTranX (50 * 2)
    EXPECT_EQ(tranY, 140); // clamped by scaled maxTranY (70 * 2)

    tranX = -300;
    tranY = -100;
    moveDragController->FixTranslateByLimits(tranX, tranY);
    EXPECT_EQ(tranX, -200); // clamped by scaled minTranX (-100 * 2)
    EXPECT_EQ(tranY, -60);  // clamped by scaled minTranY (-30 * 2)

    // value inside scaled limits is unchanged
    tranX = 0;
    tranY = 0;
    moveDragController->FixTranslateByLimits(tranX, tranY);
    EXPECT_EQ(tranX, 0);
    EXPECT_EQ(tranY, 0);

    session_->SetIsDpiForceScale(false);
    session_->SetDpiForceScale(1.0f);
}

/**
 * @tc.name: FixTranslateByLimitsDpiScale002
 * @tc.desc: DpiForceScale enabled, INT32_MAX/INT32_MIN bounds are not scaled
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, FixTranslateByLimitsDpiScale002, TestSize.Level1)
{
    ASSERT_NE(session_, nullptr);
    ASSERT_NE(moveDragController, nullptr);
    session_->SetIsDpiForceScale(true);
    session_->SetDpiForceScale(2.0f);

    // mix of sentinel bounds and normal bounds
    moveDragController->minTranX_ = INT32_MIN; // sentinel, not scaled
    moveDragController->maxTranX_ = INT32_MAX; // sentinel, not scaled
    moveDragController->minTranY_ = -30;       // normal, scaled to -60
    moveDragController->maxTranY_ = INT32_MAX; // sentinel, not scaled

    int32_t tranX = INT32_MAX;
    int32_t tranY = INT32_MIN;
    moveDragController->FixTranslateByLimits(tranX, tranY);
    EXPECT_EQ(tranX, INT32_MAX); // unscaled sentinel max keeps tranX unclamped
    EXPECT_EQ(tranY, -60);       // tranY clamped by scaled minTranY (-30 * 2)

    tranX = INT32_MIN;
    moveDragController->FixTranslateByLimits(tranX, tranY);
    EXPECT_EQ(tranX, INT32_MIN); // unscaled sentinel min keeps tranX unclamped

    moveDragController->minTranY_ = INT32_MIN; // sentinel, not scaled
    moveDragController->maxTranY_ = 70;       // normal, scaled to 140
    tranY = 200;
    moveDragController->FixTranslateByLimits(tranX, tranY);
    EXPECT_EQ(tranY, 140); // clamped by scaled maxTranY (70 * 2)

    session_->SetIsDpiForceScale(false);
    session_->SetDpiForceScale(1.0f);
}

/**
 * @tc.name: FixTranslateByLimitsDpiScale003
 * @tc.desc: DpiForceScale disabled or scale invalid, original limits are used without scaling
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, FixTranslateByLimitsDpiScale003, TestSize.Level1)
{
    ASSERT_NE(session_, nullptr);
    ASSERT_NE(moveDragController, nullptr);
    moveDragController->minTranX_ = -100;
    moveDragController->maxTranX_ = 50;
    moveDragController->minTranY_ = -30;
    moveDragController->maxTranY_ = 70;

    // flag off: scale value is ignored, original bounds clamp
    session_->SetIsDpiForceScale(false);
    session_->SetDpiForceScale(2.0f);
    int32_t tranX = 200;
    int32_t tranY = 200;
    moveDragController->FixTranslateByLimits(tranX, tranY);
    EXPECT_EQ(tranX, 50);  // clamped by unscaled maxTranX
    EXPECT_EQ(tranY, 70);  // clamped by unscaled maxTranY
    tranX = -300;
    tranY = -100;
    moveDragController->FixTranslateByLimits(tranX, tranY);
    EXPECT_EQ(tranX, -100); // clamped by unscaled minTranX
    EXPECT_EQ(tranY, -30);  // clamped by unscaled minTranY

    // flag on but scale == 1.0f: no scaling, original bounds clamp
    session_->SetIsDpiForceScale(true);
    session_->SetDpiForceScale(1.0f);
    tranX = 200;
    tranY = -100;
    moveDragController->FixTranslateByLimits(tranX, tranY);
    EXPECT_EQ(tranX, 50);
    EXPECT_EQ(tranY, -30);

    // flag on but scale <= 0: no scaling, original bounds clamp
    session_->SetDpiForceScale(0.0f);
    tranX = -300;
    tranY = 200;
    moveDragController->FixTranslateByLimits(tranX, tranY);
    EXPECT_EQ(tranX, -100);
    EXPECT_EQ(tranY, 70);

    session_->SetIsDpiForceScale(false);
    session_->SetDpiForceScale(1.0f);
}

/**
 * @tc.name: InitMainAxis01
 * @tc.desc: test function : InitMainAxis01
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, InitMainAxis01, TestSize.Level1)
{
    AreaType type = AreaType::LEFT;
    int32_t tranX = 100;
    int32_t tranY = 100;
    ASSERT_TRUE((moveDragController != nullptr));
    moveDragController->InitMainAxis(type, tranX, tranY);
    type = AreaType::RIGHT;
    moveDragController->InitMainAxis(type, tranX, tranY);
    type = AreaType::TOP;
    moveDragController->InitMainAxis(type, tranX, tranY);
    type = AreaType::BOTTOM;
    moveDragController->InitMainAxis(type, tranX, tranY);
    type = AreaType::UNDEFINED;
    tranX = 0;
    tranY = 0;
    moveDragController->InitMainAxis(type, tranX, tranY);
    tranY = 1;
    moveDragController->InitMainAxis(type, tranX, tranY);
}

/**
 * @tc.name: ConvertXYByAspectRatio01
 * @tc.desc: test function : ConvertXYByAspectRatio01
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, ConvertXYByAspectRatio01, TestSize.Level1)
{
    float aspectRatio = 1.0f;
    int32_t tx = 100;
    int32_t ty = 100;
    moveDragController->mainMoveAxis_ = MoveDragController::AxisType::X_AXIS;
    ASSERT_TRUE((moveDragController != nullptr));
    moveDragController->ConvertXYByAspectRatio(tx, ty, aspectRatio);
    moveDragController->mainMoveAxis_ = MoveDragController::AxisType::Y_AXIS;
    moveDragController->ConvertXYByAspectRatio(tx, ty, aspectRatio);
}

/**
 * @tc.name: GetScaleResizeAnchorGravityUndefined
 * @tc.desc: test function : GetScaleResizeAnchorGravity
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, GetScaleResizeAnchorGravityUndefined, TestSize.Level1)
{
    moveDragController->scaleResizeAreaType_ = AreaType::UNDEFINED;
    Gravity gravity = moveDragController->GetScaleResizeAnchorGravity();
    EXPECT_EQ(gravity, Gravity::TOP_LEFT);
}

/**
 * @tc.name: GetScaleResizeAnchorGravityTopRight
 * @tc.desc: test function : GetScaleResizeAnchorGravity
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, GetScaleResizeAnchorGravityTopRight, TestSize.Level1)
{
    moveDragController->scaleResizeAreaType_ = AreaType::LEFT_BOTTOM;
    Gravity gravity = moveDragController->GetScaleResizeAnchorGravity();
    EXPECT_EQ(gravity, Gravity::TOP_RIGHT);
}

/**
 * @tc.name: TestConsumeMoveEventWithEarlyReturns
 * @tc.desc: Verify that ConsumeMoveEvent handles various early-return scenarios
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestConsumeMoveEventWithEarlyReturns, TestSize.Level1)
{
    if (!SceneBoardJudgement::IsSceneBoardEnabled()) {
        GTEST_SKIP() << "Skip test when SceneBoard is disabled.";
    }

    constexpr int32_t pointerId = 0;
    MMI::PointerEvent::PointerItem pointerItem;
    pointerItem.SetPointerId(pointerId);
    pointerItem.SetOriginPointerId(pointerId);
    auto pointerEvent = MMI::PointerEvent::Create();
    pointerEvent->SetPointerId(pointerId);
    pointerEvent->AddPointerItem(pointerItem);

    // Case 1: Pointer event is null
    EXPECT_FALSE(moveDragController->ConsumeMoveEvent(nullptr));

    // Case 2: Start drag flag is true
    pointerEvent->SetSourceType(MMI::PointerEvent::SOURCE_TYPE_TOUCHSCREEN);
    moveDragController->SetStartDragFlag(true);
    EXPECT_FALSE(moveDragController->ConsumeMoveEvent(pointerEvent));
    moveDragController->SetStartDragFlag(false);

    // Case 3: Failed to get pointer item
    std::shared_ptr<MMI::PointerEvent> noItemEvent = MMI::PointerEvent::Create();
    noItemEvent->SetSourceType(MMI::PointerEvent::SOURCE_TYPE_TOUCHSCREEN);
    noItemEvent->SetPointerId(pointerId);
    EXPECT_FALSE(moveDragController->ConsumeMoveEvent(noItemEvent));

    // Case 4: StartPointerId mismatch
    moveDragController->moveDragProperty_.pointerId_ = pointerId + 1;
    EXPECT_FALSE(moveDragController->ConsumeMoveEvent(pointerEvent));
    moveDragController->moveDragProperty_.pointerId_ = pointerId;

    // Case 5: StartPointerType mismatch
    pointerEvent->SetSourceType(MMI::PointerEvent::SOURCE_TYPE_MOUSE);
    moveDragController->moveDragProperty_.pointerType_ = pointerEvent->GetSourceType() + 1;
    EXPECT_FALSE(moveDragController->ConsumeMoveEvent(pointerEvent));
}

/**
 * @tc.name: TestConsumeMoveEventWithNotStartMove
 * @tc.desc: Verify that ConsumeMoveEvent handles not-start-move flows
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestConsumeMoveEventWithNotStartMove, TestSize.Level1)
{
    if (!SceneBoardJudgement::IsSceneBoardEnabled()) {
        GTEST_SKIP() << "Skip test when SceneBoard is disabled.";
    }

    constexpr int32_t pointerId = 0;
    MMI::PointerEvent::PointerItem pointerItem;
    pointerItem.SetPointerId(pointerId);
    pointerItem.SetOriginPointerId(pointerId);
    auto pointerEvent = MMI::PointerEvent::Create();
    pointerEvent->SetPointerId(pointerId);
    pointerEvent->AddPointerItem(pointerItem);
    pointerEvent->SetSourceType(MMI::PointerEvent::SOURCE_TYPE_MOUSE);
    moveDragController->SetStartDragFlag(false);
    moveDragController->moveDragProperty_.pointerId_ = pointerId;
    moveDragController->moveDragProperty_.pointerType_ = pointerEvent->GetSourceType();
    moveDragController->isStartMove_ = false;

    // Case 1: Mouse right button & not start move
    pointerEvent->SetButtonId(MMI::PointerEvent::MOUSE_BUTTON_RIGHT);
    EXPECT_FALSE(moveDragController->ConsumeMoveEvent(pointerEvent));

    // Case 2: Mouse left button & not start move
    pointerEvent->SetButtonId(MMI::PointerEvent::MOUSE_BUTTON_LEFT);
    pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_UNKNOWN);
    EXPECT_FALSE(moveDragController->ConsumeMoveEvent(pointerEvent));

    // Case 3: ACTION_DOWN sets hasPointDown_
    moveDragController->hasPointDown_ = false;
    pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_DOWN);
    EXPECT_FALSE(moveDragController->ConsumeMoveEvent(pointerEvent));
    EXPECT_TRUE(moveDragController->hasPointDown_);

    // Case 4: ACTION_BUTTON_DOWN sets hasPointDown_
    moveDragController->hasPointDown_ = false;
    pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_BUTTON_DOWN);
    EXPECT_FALSE(moveDragController->ConsumeMoveEvent(pointerEvent));
    EXPECT_TRUE(moveDragController->hasPointDown_);

    // Case 5: ACTION_UP resets hasPointDown_
    moveDragController->hasPointDown_ = true;
    pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_UP);
    EXPECT_FALSE(moveDragController->ConsumeMoveEvent(pointerEvent));
    EXPECT_FALSE(moveDragController->hasPointDown_);

    // Case 6: ACTION_BUTTON_UP resets hasPointDown_
    moveDragController->hasPointDown_ = true;
    pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_BUTTON_UP);
    EXPECT_FALSE(moveDragController->ConsumeMoveEvent(pointerEvent));
    EXPECT_FALSE(moveDragController->hasPointDown_);

    // Case 7: ACTION_CANCEL resets hasPointDown_
    moveDragController->hasPointDown_ = true;
    pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_CANCEL);
    EXPECT_FALSE(moveDragController->ConsumeMoveEvent(pointerEvent));
    EXPECT_FALSE(moveDragController->hasPointDown_);
}

/**
 * @tc.name: TestConsumeMoveEventWithStartMove
 * @tc.desc: Verify that ConsumeMoveEvent handles start-move flows
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestConsumeMoveEventWithStartMove, TestSize.Level1)
{
    if (!SceneBoardJudgement::IsSceneBoardEnabled()) {
        GTEST_SKIP() << "Skip test when SceneBoard is disabled.";
    }

    constexpr int32_t pointerId = 0;
    MMI::PointerEvent::PointerItem pointerItem;
    pointerItem.SetPointerId(pointerId);
    pointerItem.SetOriginPointerId(pointerId);
    auto pointerEvent = MMI::PointerEvent::Create();
    pointerEvent->SetPointerId(pointerId);
    pointerEvent->AddPointerItem(pointerItem);
    pointerEvent->SetSourceType(MMI::PointerEvent::SOURCE_TYPE_MOUSE);
    moveDragController->SetStartDragFlag(false);
    moveDragController->moveDragProperty_.pointerId_ = pointerId;
    moveDragController->moveDragProperty_.pointerType_ = pointerEvent->GetSourceType();

    // Case 1: MOVE normal flow
    moveDragController->isStartMove_ = true;
    moveDragController->SetInterrupted(false);
    pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_MOVE);
    EXPECT_TRUE(moveDragController->ConsumeMoveEvent(pointerEvent));

    // Case 2: MOVE interrupted
    moveDragController->isStartMove_ = true;
    moveDragController->SetInterrupted(true);
    EXPECT_TRUE(moveDragController->ConsumeMoveEvent(pointerEvent));
    EXPECT_FALSE(moveDragController->isStartMove_);

    // Case 3: UP ends drag
    moveDragController->isStartMove_ = true;
    moveDragController->hasPointDown_ = true;
    moveDragController->SetInterrupted(false);
    pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_UP);
    EXPECT_FALSE(moveDragController->ConsumeMoveEvent(pointerEvent));
    EXPECT_FALSE(moveDragController->hasPointDown_);
    EXPECT_FALSE(moveDragController->isStartMove_);

    // Case 4: CANCEL with hasPointDown_ is false
    moveDragController->isStartMove_ = true;
    moveDragController->hasPointDown_ = false;
    pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_CANCEL);
    EXPECT_TRUE(moveDragController->ConsumeMoveEvent(pointerEvent));

    // Case 5: BUTTON_DOWN with interrupted state is true
    moveDragController->isStartMove_ = true;
    moveDragController->hasPointDown_ = true;
    moveDragController->SetInterrupted(true);
    pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_BUTTON_DOWN);
    EXPECT_TRUE(moveDragController->ConsumeMoveEvent(pointerEvent));
    EXPECT_FALSE(moveDragController->isStartMove_);

    // Case 6: UNKNOWN action
    moveDragController->isStartMove_ = true;
    pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_UNKNOWN);
    EXPECT_FALSE(moveDragController->ConsumeMoveEvent(pointerEvent));
}

/**
 * @tc.name: ProcessWindowDragHotAreaFunc
 * @tc.desc: test function : ProcessWindowDragHotAreaFunc
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, ProcessWindowDragHotAreaFunc, TestSize.Level1)
{
    bool isCalled = false;
    DisplayId displayId = 0;
    uint32_t type = 0;
    SizeChangeReason reason = SizeChangeReason::UNDEFINED;

    moveDragController->SetWindowDragHotAreaFunc([&](DisplayId d, uint32_t t, SizeChangeReason r) {
        isCalled = true;
        displayId = d;
        type = t;
        reason = r;
    });

    // Test Case 1: Callback should be called when hot area type change
    moveDragController->windowDragHotAreaType_ = 1;
    moveDragController->hotAreaDisplayId_ = 100;
    moveDragController->ProcessWindowDragHotAreaFunc(0, 100, SizeChangeReason::DRAG_MOVE);
    EXPECT_TRUE(isCalled);
    EXPECT_EQ(displayId, 100);
    EXPECT_EQ(type, 1);
    EXPECT_EQ(reason, SizeChangeReason::DRAG_MOVE);

    // Test Case 2: Callback should be called when display ID changes
    isCalled = false;
    moveDragController->windowDragHotAreaType_ = 1;
    moveDragController->hotAreaDisplayId_ = 200;
    moveDragController->ProcessWindowDragHotAreaFunc(1, 100, SizeChangeReason::DRAG_END);
    EXPECT_TRUE(isCalled);

    // Test Case 3: Callback should NOT be called when nothing changes
    isCalled = false;
    moveDragController->hotAreaDisplayId_ = 100;
    moveDragController->windowDragHotAreaType_ = 1;
    moveDragController->ProcessWindowDragHotAreaFunc(1, 100, SizeChangeReason::DRAG_MOVE);
    EXPECT_FALSE(isCalled);

    // Test Case 5: Callback with WINDOW_HOT_AREA_TYPE_UNDEFINED
    isCalled = false;
    type = 0;
    moveDragController->windowDragHotAreaType_ = WINDOW_HOT_AREA_TYPE_UNDEFINED;
    moveDragController->hotAreaDisplayId_ = 100;
    moveDragController->ProcessWindowDragHotAreaFunc(1, 100, SizeChangeReason::DRAG_END);
    EXPECT_TRUE(isCalled);
    EXPECT_EQ(type, WINDOW_HOT_AREA_TYPE_UNDEFINED);
}

/**
 * @tc.name: ConsumeDragEvent
 * @tc.desc: test function : ConsumeDragEvent
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, ConsumeDragEvent, TestSize.Level1)
{
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    ASSERT_NE(nullptr, pointerEvent);
    pointerEvent->SetSourceType(MMI::PointerEvent::SOURCE_TYPE_MOUSE);
    pointerEvent->SetButtonId(MMI::PointerEvent::MOUSE_BUTTON_LEFT);
    moveDragController->moveDragProperty_.pointerId_ = pointerEvent->GetPointerId();
    moveDragController->moveDragProperty_.pointerType_ = pointerEvent->GetSourceType();
    ASSERT_EQ(false, moveDragController->ConsumeDragEvent(nullptr));
    ASSERT_EQ(false, moveDragController->ConsumeDragEvent(pointerEvent));
    moveDragController->SetStartMoveFlag(true);
    ASSERT_EQ(false, moveDragController->ConsumeDragEvent(pointerEvent));
    moveDragController->SetStartMoveFlag(false);
    pointerEvent->SetPointerAction(static_cast<int32_t>(MMI::PointerEvent::POINTER_ACTION_DOWN));
    ASSERT_EQ(false, moveDragController->ConsumeDragEvent(pointerEvent));
    MMI::PointerEvent::PointerItem pointerItem;
    pointerItem.SetPointerId(0);
    pointerItem.SetOriginPointerId(0);
    pointerItem.SetWindowX(0);
    pointerItem.SetWindowY(0);
    pointerEvent->AddPointerItem(pointerItem);
    pointerEvent->SetPointerId(0);
    pointerEvent->SetPointerAction(static_cast<int32_t>(MMI::PointerEvent::POINTER_ACTION_DOWN));
    ASSERT_EQ(true, moveDragController->ConsumeDragEvent(pointerEvent));
    pointerEvent->SetButtonId(MMI::PointerEvent::MOUSE_BUTTON_RIGHT);
    ASSERT_EQ(false, moveDragController->ConsumeDragEvent(pointerEvent));
    pointerEvent->SetPointerAction(static_cast<int32_t>(MMI::PointerEvent::POINTER_ACTION_MOVE));
    ASSERT_EQ(true, moveDragController->ConsumeDragEvent(pointerEvent));
    pointerEvent->SetPointerAction(static_cast<int32_t>(MMI::PointerEvent::POINTER_ACTION_UP));
    ASSERT_EQ(true, moveDragController->ConsumeDragEvent(pointerEvent));
    pointerEvent->SetPointerAction(static_cast<int32_t>(MMI::PointerEvent::POINTER_ACTION_UNKNOWN));
    ASSERT_EQ(false, moveDragController->ConsumeDragEvent(pointerEvent));
    moveDragController->moveDragProperty_.pointerId_ = -1;
    ASSERT_EQ(false, moveDragController->ConsumeDragEvent(pointerEvent));
    moveDragController->moveDragProperty_.pointerId_ = pointerItem.GetOriginPointerId();
    moveDragController->moveDragProperty_.pointerType_ = MMI::PointerEvent::SOURCE_TYPE_UNKNOWN;
    ASSERT_EQ(false, moveDragController->ConsumeDragEvent(pointerEvent));
}

/**
 * @tc.name: ConsumeDragEvent2
 * @tc.desc: test function : ConsumeDragEvent2
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, ConsumeDragEvent2, TestSize.Level1)
{
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(nullptr, pointerEvent);
        pointerEvent->SetSourceType(MMI::PointerEvent::SOURCE_TYPE_MOUSE);
        pointerEvent->SetButtonId(MMI::PointerEvent::MOUSE_BUTTON_LEFT);
        WSRect originalRect = { 100, 100, 1000, 1000 };
        session_->SetSessionRect(originalRect);
        session_->SetSessionGlobalRect(originalRect);
        ASSERT_EQ(false, moveDragController->ConsumeDragEvent(nullptr));
        ASSERT_EQ(false, moveDragController->ConsumeDragEvent(pointerEvent));
        moveDragController->SetStartMoveFlag(true);
        ASSERT_EQ(false, moveDragController->ConsumeDragEvent(pointerEvent));
        moveDragController->SetStartMoveFlag(false);
        pointerEvent->SetPointerAction(static_cast<int32_t>(MMI::PointerEvent::POINTER_ACTION_DOWN));
        ASSERT_EQ(false, moveDragController->ConsumeDragEvent(pointerEvent));
        MMI::PointerEvent::PointerItem pointerItem;
        pointerItem.SetPointerId(0);
        pointerItem.SetOriginPointerId(0);
        pointerItem.SetWindowX(0);
        pointerItem.SetWindowY(0);
        pointerEvent->AddPointerItem(pointerItem);
        pointerEvent->SetPointerId(0);
        pointerEvent->SetPointerAction(static_cast<int32_t>(MMI::PointerEvent::POINTER_ACTION_DOWN));
        ASSERT_EQ(true, moveDragController->ConsumeDragEvent(pointerEvent));
        moveDragController->moveDragProperty_.pointerId_ = pointerItem.GetOriginPointerId();
        moveDragController->moveDragProperty_.pointerType_ = pointerEvent->GetSourceType();
        pointerEvent->SetButtonId(MMI::PointerEvent::MOUSE_BUTTON_RIGHT);
        ASSERT_EQ(false, moveDragController->ConsumeDragEvent(pointerEvent));
        pointerEvent->SetPointerAction(static_cast<int32_t>(MMI::PointerEvent::POINTER_ACTION_MOVE));
        ASSERT_EQ(true, moveDragController->ConsumeDragEvent(pointerEvent));
        moveDragController->SetInterrupted(false);
        ASSERT_EQ(true, moveDragController->ConsumeDragEvent(pointerEvent));
        moveDragController->SetInterrupted(true);
        pointerEvent->SetPointerAction(static_cast<int32_t>(MMI::PointerEvent::POINTER_ACTION_UP));
        ASSERT_EQ(true, moveDragController->ConsumeDragEvent(pointerEvent));
        moveDragController->hasPointDown_ = false;
        ASSERT_EQ(false, moveDragController->ConsumeDragEvent(pointerEvent));
        moveDragController->hasPointDown_ = true;
        moveDragController->SetInterrupted(false);
        ScreenProperty screenProperty0;
        ScreenSessionManagerClient::GetInstance().screenSessionMap_[0] =
            sptr<ScreenSession>::MakeSptr(0, screenProperty0, 0);
        moveDragController->startDisplayId_ = 0;
        ASSERT_EQ(false, moveDragController->ConsumeDragEvent(pointerEvent));
    }
}

/**
 * @tc.name: CalcFirstMoveTargetRect
 * @tc.desc: test function : CalcFirstMoveTargetRect
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, CalcFirstMoveTargetRect, TestSize.Level1)
{
    int res = 0;
    WSRect windowRect = { 0, 0, 0, 0 };
    moveDragController->CalcFirstMoveTargetRect(windowRect, false);
    res++;
    moveDragController->moveTempProperty_.pointerId_ = 0;
    moveDragController->CalcFirstMoveTargetRect(windowRect, false);
    EXPECT_EQ(res, 1);
    auto preIsStartMove = moveDragController->GetStartMoveFlag();
    auto preMoveTempProperty = moveDragController->moveTempProperty_;
    moveDragController->isStartMove_ = false;
    moveDragController->moveTempProperty_ = { -1, -1, -1, -1, -1, -1, -1, -1 };
    moveDragController->CalcFirstMoveTargetRect(windowRect, false);
    EXPECT_EQ(res, 1);
    moveDragController->moveTempProperty_ = { 1, 1, 1, 1, 1, 1, 1, 1 };
    moveDragController->CalcFirstMoveTargetRect(windowRect, false);
    EXPECT_EQ(res, 1);
    moveDragController->isStartMove_ = true;
    moveDragController->CalcFirstMoveTargetRect(windowRect, false);
    EXPECT_EQ(res, 1);
    moveDragController->moveTempProperty_ = { -1, -1, -1, -1, -1, -1, -1, -1 };
    moveDragController->CalcFirstMoveTargetRect(windowRect, false);
    EXPECT_EQ(res, 1);
    moveDragController->moveTempProperty_ = { 1, 1, 1, 1, 1, 1, 1, 1 };
    moveDragController->CalcFirstMoveTargetRect(windowRect, false);
    EXPECT_EQ(res, 1);
    moveDragController->CalcFirstMoveTargetRect(windowRect, true);
    EXPECT_EQ(res, 1);

    moveDragController->CalcFirstMoveTargetRect(windowRect, false);
    EXPECT_EQ(0, moveDragController->moveDragProperty_.targetRect_.posX_);
    EXPECT_EQ(0, moveDragController->moveDragProperty_.targetRect_.posY_);

    moveDragController->winType_ = WindowType::WINDOW_TYPE_APP_SUB_WINDOW;
    moveDragController->SetParentRect({10, 10, 10, 10});
    moveDragController->CalcFirstMoveTargetRect(windowRect, false);
    EXPECT_EQ(-10, moveDragController->moveDragProperty_.targetRect_.posX_);
    EXPECT_EQ(-10, moveDragController->moveDragProperty_.targetRect_.posY_);

    moveDragController->isStartMove_ = preIsStartMove;
    moveDragController->moveTempProperty_ = preMoveTempProperty;
}

/**
 * @tc.name: CalcFirstMoveTargetRect001
 * @tc.desc: test function : CalcFirstMoveTargetRect001
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, CalcFirstMoveTargetRect001, TestSize.Level1)
{
    WSRect windowRect = { 1, 2, 3, 4 };
    moveDragController->InitMoveDragProperty();
    moveDragController->SetStartMoveFlag(true);
    moveDragController->CalcFirstMoveTargetRect(windowRect, true);
    WSRect targetRect =
        moveDragController->GetTargetRect(MoveDragController::TargetRectCoordinate::RELATED_TO_START_DISPLAY);
    EXPECT_EQ(targetRect.posX_, 0);
}

/**
 * @tc.name: CalcFirstMoveTargetRect002
 * @tc.desc: test function : CalcFirstMoveTargetRect002
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, CalcFirstMoveTargetRect002, TestSize.Level1)
{
    WSRect windowRect = { 1, 2, 3, 4 };
    moveDragController->InitMoveDragProperty();
    moveDragController->moveTempProperty_ = { 1, 1, 1, 1, 1, 1, 1, 1 };
    moveDragController->isStartMove_ = true;
    moveDragController->specifyMoveStartDisplayId_ = 0;
    moveDragController->isSpecifyMoveStart_ = true;
    moveDragController->CalcFirstMoveTargetRect(windowRect, false);
    WSRect targetRect =
        moveDragController->GetTargetRect(MoveDragController::TargetRectCoordinate::RELATED_TO_START_DISPLAY);
    EXPECT_EQ(targetRect.posX_, 0);
}

/**
 * @tc.name: CalcFirstMoveTargetRect003
 * @tc.desc: test function : CalcFirstMoveTargetRect003
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, CalcFirstMoveTargetRect003, TestSize.Level1)
{
    WSRect windowRect = { 1, 2, 3, 4 };
    moveDragController->InitMoveDragProperty();
    moveDragController->parentRect_ = { 100, 100, 1000, 1000 };
    moveDragController->moveDragProperty_.scaleX_ = 1.0f;
    moveDragController->moveDragProperty_.scaleY_ = 1.0f;
    moveDragController->winType_ = WindowType::WINDOW_TYPE_FLOAT;
    moveDragController->moveTempProperty_ = { 1, 1, 1, 1, 1, 1, 1, 1 };
    moveDragController->isStartMove_ = true;
    moveDragController->isSpecifyMoveStart_ = false;
    moveDragController->CalcFirstMoveTargetRect(windowRect, false);
    EXPECT_EQ(windowRect, moveDragController->moveDragProperty_.originalRect_);
}

/**
 * @tc.name: GetFullScreenToFloatingRect
 * @tc.desc: test function : GetFullScreenToFloatingRect
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, GetFullScreenToFloatingRect, TestSize.Level1)
{
    WSRect originalRect = { 1, 2, 0, 4 };
    WSRect windowRect = { 5, 6, 7, 8 };
    auto preMoveTempProperty = moveDragController->moveTempProperty_;
    moveDragController->moveTempProperty_ = { -1, -1, -1, -1, -1, -1, -1, -1 };
    WSRect rect = moveDragController->GetFullScreenToFloatingRect(originalRect, windowRect);
    // move temporary property is empty
    EXPECT_EQ(originalRect.posX_, rect.posX_);
    moveDragController->moveTempProperty_ = { 1, 1, 1, 1, 1, 1, 1, 1 };
    rect = moveDragController->GetFullScreenToFloatingRect(originalRect, windowRect);
    // original rect witch is zero
    EXPECT_EQ(windowRect.posX_, rect.posX_);
    originalRect = { 1, 2, 3, 4 };
    rect = moveDragController->GetFullScreenToFloatingRect(originalRect, windowRect);
    WSRect targetRect = { 1, 2, 7, 8 };
    EXPECT_EQ(targetRect.posX_, rect.posX_);
    moveDragController->moveTempProperty_ = preMoveTempProperty;
}

/**
 * @tc.name: GetFullScreenToFloatingRectWithLimits
 * @tc.desc: test function : GetFullScreenToFloatingRect clamps rect by windowLimits
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, GetFullScreenToFloatingRectWithLimits, TestSize.Level1)
{
    WSRect originalRect = { 1, 2, 3, 4 };
    WSRect windowRect = { 5, 6, 7, 8 };
    auto preMoveTempProperty = moveDragController->moveTempProperty_;
    auto preLimits = moveDragController->limits_;
    moveDragController->moveTempProperty_ = { 1, 1, 1, 1, 1, 1, 1, 1 };

    // windowRect width/height exceed limits max, clamp down to max
    moveDragController->limits_ = WindowLimits(5, 6, 1, 1, FLT_MAX, 0.0f);
    WSRect rect = moveDragController->GetFullScreenToFloatingRect(originalRect, windowRect);
    EXPECT_EQ(5, rect.width_);
    EXPECT_EQ(6, rect.height_);

    // windowRect width/height below limits min, clamp up to min
    moveDragController->limits_ = WindowLimits(10, 10, 9, 9, FLT_MAX, 0.0f);
    rect = moveDragController->GetFullScreenToFloatingRect(originalRect, windowRect);
    EXPECT_EQ(9, rect.width_);
    EXPECT_EQ(9, rect.height_);

    moveDragController->moveTempProperty_ = preMoveTempProperty;
    moveDragController->limits_ = preLimits;
}

/**
 * @tc.name: IsValidDragEvent
 * @tc.desc: test function : IsValidDragEvent
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, IsValidDragEvent, TestSize.Level1)
{
    constexpr int32_t pointerId = 0;
    MMI::PointerEvent::PointerItem pointerItem;
    pointerItem.SetPointerId(pointerId);
    pointerItem.SetOriginPointerId(pointerId);
    auto pointerEvent = MMI::PointerEvent::Create();
    pointerEvent->SetPointerId(pointerId);
    pointerEvent->AddPointerItem(pointerItem);
    pointerEvent->SetSourceType(MMI::PointerEvent::SOURCE_TYPE_TOUCHSCREEN);
    auto result = moveDragController->IsValidDragEvent(nullptr);
    EXPECT_EQ(result, false);
    result = moveDragController->IsValidDragEvent(pointerEvent);
    EXPECT_EQ(result, false);
    moveDragController->isStartMove_ = true;
    result = moveDragController->IsValidDragEvent(pointerEvent);
    EXPECT_EQ(result, false);
    moveDragController->isStartMove_ = false;
    pointerEvent->SetPointerAction(static_cast<int32_t>(MMI::PointerEvent::POINTER_ACTION_UP));
    result = moveDragController->IsValidDragEvent(pointerEvent);
    EXPECT_EQ(result, false);
    pointerEvent->SetPointerAction(static_cast<int32_t>(MMI::PointerEvent::POINTER_ACTION_DOWN));
    result = moveDragController->IsValidDragEvent(pointerEvent);
    EXPECT_EQ(result, true);
    pointerEvent->SetPointerAction(static_cast<int32_t>(MMI::PointerEvent::POINTER_ACTION_BUTTON_DOWN));
    result = moveDragController->IsValidDragEvent(pointerEvent);
    EXPECT_EQ(result, true);
    auto preMoveDragProperty = moveDragController->moveDragProperty_;
    moveDragController->moveDragProperty_.pointerId_ = -1;
    result = moveDragController->IsValidDragEvent(pointerEvent);
    EXPECT_EQ(result, true);
    moveDragController->moveDragProperty_ = preMoveDragProperty;
}

/**
 * @tc.name: ValidateMoveAndDragEventSourceTypes
 * @tc.desc: Verify both validators accept only mouse, touchscreen and touchpad events.
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, ValidateMoveAndDragEventSourceTypes, TestSize.Level1)
{
    using PointerEvent = MMI::PointerEvent;
    auto event = PointerEvent::Create();
    ASSERT_NE(event, nullptr);
    constexpr int32_t pointerId = 0;
    PointerEvent::PointerItem item;
    item.SetPointerId(pointerId);
    item.SetOriginPointerId(pointerId);
    event->SetPointerId(pointerId);
    event->AddPointerItem(item);
    event->SetPointerAction(PointerEvent::POINTER_ACTION_DOWN);
    event->SetButtonId(PointerEvent::MOUSE_BUTTON_LEFT);

    for (auto sourceType : { PointerEvent::SOURCE_TYPE_MOUSE,
                             PointerEvent::SOURCE_TYPE_TOUCHSCREEN,
                             PointerEvent::SOURCE_TYPE_TOUCHPAD }) {
        SCOPED_TRACE(sourceType);
        event->SetSourceType(sourceType);
        EXPECT_TRUE(moveDragController->IsValidDragEvent(event));
        EXPECT_TRUE(moveDragController->IsValidMoveEvent(event));
    }
    event->SetSourceType(PointerEvent::SOURCE_TYPE_UNKNOWN);
    EXPECT_FALSE(moveDragController->IsValidDragEvent(event));
    EXPECT_FALSE(moveDragController->IsValidMoveEvent(event));
}

/**
 * @tc.name: UpdateMoveTempProperty
 * @tc.desc: test function : UpdateMoveTempProperty
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, UpdateMoveTempProperty, TestSize.Level1)
{
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    ASSERT_NE(pointerEvent, nullptr);
    pointerEvent->SetSourceType(MMI::PointerEvent::SOURCE_TYPE_TOUCHSCREEN);
    pointerEvent->SetButtonId(MMI::PointerEvent::MOUSE_BUTTON_RIGHT);
    auto result = moveDragController->UpdateMoveTempProperty(pointerEvent);
    EXPECT_EQ(result, WSError::WS_ERROR_NULLPTR);
    MMI::PointerEvent::PointerItem pointerItem;
    pointerItem.SetPointerId(0);
    pointerItem.SetOriginPointerId(0);
    pointerEvent->AddPointerItem(pointerItem);
    pointerEvent->SetPointerId(0);
    pointerEvent->SetSourceType(MMI::PointerEvent::SOURCE_TYPE_MOUSE);
    result = moveDragController->UpdateMoveTempProperty(pointerEvent);
    EXPECT_EQ(result, WSError::WS_ERROR_NULLPTR);
    pointerEvent->SetSourceType(MMI::PointerEvent::SOURCE_TYPE_MOUSE);
    pointerEvent->SetButtonId(MMI::PointerEvent::MOUSE_BUTTON_RIGHT);
    result = moveDragController->UpdateMoveTempProperty(pointerEvent);
    EXPECT_EQ(result, WSError::WS_ERROR_NULLPTR);
    pointerEvent->SetButtonId(MMI::PointerEvent::MOUSE_BUTTON_LEFT);
    pointerEvent->SetPointerAction(static_cast<int32_t>(MMI::PointerEvent::POINTER_ACTION_BUTTON_DOWN));
    result = moveDragController->UpdateMoveTempProperty(pointerEvent);
    EXPECT_EQ(result, WSError::WS_OK);
    pointerEvent->SetPointerAction(static_cast<int32_t>(MMI::PointerEvent::POINTER_ACTION_DOWN));
    result = moveDragController->UpdateMoveTempProperty(pointerEvent);
    EXPECT_EQ(result, WSError::WS_OK);
    pointerEvent->SetPointerAction(static_cast<int32_t>(MMI::PointerEvent::POINTER_ACTION_MOVE));
    result = moveDragController->UpdateMoveTempProperty(pointerEvent);
    EXPECT_EQ(result, WSError::WS_OK);
    pointerEvent->SetPointerAction(static_cast<int32_t>(MMI::PointerEvent::POINTER_ACTION_UP));
    result = moveDragController->UpdateMoveTempProperty(pointerEvent);
    EXPECT_EQ(result, WSError::WS_OK);
    pointerEvent->SetPointerAction(static_cast<int32_t>(MMI::PointerEvent::POINTER_ACTION_BUTTON_UP));
    result = moveDragController->UpdateMoveTempProperty(pointerEvent);
    EXPECT_EQ(result, WSError::WS_OK);
    pointerEvent->SetPointerAction(static_cast<int32_t>(MMI::PointerEvent::POINTER_ACTION_CANCEL));
    result = moveDragController->UpdateMoveTempProperty(pointerEvent);
    EXPECT_EQ(result, WSError::WS_OK);
    pointerEvent->SetPointerAction(static_cast<int32_t>(MMI::PointerEvent::POINTER_ACTION_UNKNOWN));
    result = moveDragController->UpdateMoveTempProperty(pointerEvent);
    EXPECT_EQ(result, WSError::WS_OK);
}

/**
 * @tc.name: UpdateHotAreaType
 * @tc.desc: UpdateHotAreaType
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, UpdateHotAreaType, TestSize.Level1)
{
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    ASSERT_NE(pointerEvent, nullptr);
    moveDragController->UpdateHotAreaType(pointerEvent);
    MMI::PointerEvent::PointerItem pointerItem;
    pointerItem.SetPointerId(0);
    pointerItem.SetOriginPointerId(0);
    pointerEvent->AddPointerItem(pointerItem);
    pointerEvent->SetPointerId(0);
    moveDragController->UpdateHotAreaType(pointerEvent);
    auto preWindowDragHotAreaType = moveDragController->windowDragHotAreaType_;
    moveDragController->windowDragHotAreaType_ = WINDOW_HOT_AREA_TYPE_UNDEFINED;
    moveDragController->UpdateHotAreaType(pointerEvent);
    moveDragController->windowDragHotAreaType_ = preWindowDragHotAreaType;
}

/**
 * @tc.name: OnLostFocus
 * @tc.desc: OnLostFocus
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, OnLostFocus, TestSize.Level1)
{
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    ASSERT_NE(pointerEvent, nullptr);
    moveDragController->isStartMove_ = true;
    moveDragController->isStartDrag_ = false;
    moveDragController->OnLostFocus();
    moveDragController->isStartMove_ = false;
    moveDragController->isStartDrag_ = true;
    int windowHotAreaTypeOther = 1;
    moveDragController->windowDragHotAreaType_ = windowHotAreaTypeOther;
    moveDragController->OnLostFocus();
    moveDragController->windowDragHotAreaType_ = WINDOW_HOT_AREA_TYPE_UNDEFINED;
    moveDragController->OnLostFocus();
}

/**
 * @tc.name: NotifyWindowInputPidChange
 * @tc.desc: NotifyWindowInputPidChange
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, NotifyWindowInputPidChange, TestSize.Level1)
{
    bool isServerPid = true;
    auto preCallback = moveDragController->pidChangeCallback_;
    moveDragController->NotifyWindowInputPidChange(isServerPid);
    isServerPid = false;
    moveDragController->NotifyWindowInputPidChange(isServerPid);
    moveDragController->SetNotifyWindowPidChangeCallback(nullptr);
    ASSERT_EQ(moveDragController->pidChangeCallback_, nullptr);
    isServerPid = true;
    moveDragController->NotifyWindowInputPidChange(isServerPid);
    isServerPid = false;
    moveDragController->NotifyWindowInputPidChange(isServerPid);
    moveDragController->SetNotifyWindowPidChangeCallback(preCallback);
}

/**
 * @tc.name: HasPointDown
 * @tc.desc: HasPointDown
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, HasPointDown, TestSize.Level1)
{
    bool preHasPointDown = moveDragController->hasPointDown_;
    moveDragController->hasPointDown_ = true;
    bool res = moveDragController->HasPointDown();
    EXPECT_EQ(res, true);
    moveDragController->hasPointDown_ = false;
    res = moveDragController->HasPointDown();
    EXPECT_EQ(res, false);
    moveDragController->hasPointDown_ = preHasPointDown;
}

/**
 * @tc.name: GetOriginalPointerPosX
 * @tc.desc: GetOriginalPointerPosX
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, GetOriginalPointerPosX, TestSize.Level1)
{
    int32_t posX = moveDragController->moveDragProperty_.originalPointerPosX_;
    int32_t res = moveDragController->GetOriginalPointerPosX();
    EXPECT_EQ(posX, res);
}

/**
 * @tc.name: GetOriginalPointerPosY
 * @tc.desc: GetOriginalPointerPosY
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, GetOriginalPointerPosY, TestSize.Level1)
{
    int32_t posY = moveDragController->moveDragProperty_.originalPointerPosY_;
    int32_t res = moveDragController->GetOriginalPointerPosY();
    EXPECT_EQ(posY, res);
}

/**
 * @tc.name: GetPointerType
 * @tc.desc: GetPointerType
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, GetPointerType, TestSize.Level1)
{
    int32_t testType = MMI::PointerEvent::SOURCE_TYPE_TOUCHSCREEN;
    moveDragController->moveDragProperty_.pointerType_ = testType;
    EXPECT_EQ(testType, moveDragController->GetPointerType());
}

/**
 * @tc.name: TestCollectNewOverlappedDisplayIdsReturnsNewDisplay
 * @tc.desc: Verify empty cache and one newly overlapped display
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestCollectNewOverlappedDisplayIdsReturnsNewDisplay, TestSize.Level1)
{
    auto res = moveDragController->CollectNewOverlappedDisplayIds();
    EXPECT_TRUE(res.empty());

    constexpr DisplayId testDisplayId = 1;
    moveDragController->moveDragProperty_.targetRect_ = { 10, 10, 40, 40 };
    moveDragController->globalScreenRectMap_ = {
        { testDisplayId, { 0, 0, 100, 100 } }
    };

    res = moveDragController->CollectNewOverlappedDisplayIds();

    EXPECT_EQ(res.size(), 1);
    EXPECT_EQ(res.count(testDisplayId), 1);
    EXPECT_EQ(moveDragController->overlappedDisplayIds_.count(testDisplayId), 1);
}

/**
 * @tc.name: TestCollectNewOverlappedDisplayIdsSkipsExistingDisplays
 * @tc.desc: Verify existing overlapped displays are not returned again
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestCollectNewOverlappedDisplayIdsSkipsExistingDisplays, TestSize.Level1)
{
    auto res = moveDragController->CollectNewOverlappedDisplayIds();
    EXPECT_TRUE(res.empty());

    moveDragController->overlappedDisplayIds_.insert(0);
    moveDragController->overlappedDisplayIds_.insert(1001);
    moveDragController->moveDragProperty_.targetRect_ = { 10, 10, 40, 40 };
    moveDragController->globalScreenRectMap_ = {
        { 0, { 0, 0, 100, 100 } },
        { 1001, { 0, 0, 100, 100 } }
    };

    res = moveDragController->CollectNewOverlappedDisplayIds();
    EXPECT_TRUE(res.empty());
}

/**
 * @tc.name: MoveDragInterrupted
 * @tc.desc: test function : MoveDragInterrupted
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, MoveDragInterrupted, TestSize.Level1)
{
    moveDragController->MoveDragInterrupted();
    EXPECT_EQ(false, moveDragController->GetStartDragFlag());
    EXPECT_EQ(false, moveDragController->GetStartMoveFlag());
    EXPECT_EQ(false, moveDragController->hasPointDown_);
    moveDragController->isStartMove_ = true;
    EXPECT_EQ(false, moveDragController->GetStartDragFlag());
    EXPECT_EQ(true, moveDragController->GetStartMoveFlag());
    EXPECT_EQ(false, moveDragController->hasPointDown_);
    moveDragController->isStartMove_ = false;

    moveDragController->SetStartDragFlag(true);
    moveDragController->MoveDragInterrupted();
    EXPECT_EQ(false, moveDragController->GetStartDragFlag());
}

/**
 * @tc.name: ResetCrossMoveDragProperty
 * @tc.desc: test function : ResetCrossMoveDragProperty
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, ResetCrossMoveDragProperty, TestSize.Level1)
{
    moveDragController->startDisplayGroupId_ = 1;
    moveDragController->startDisplayId_ = 1;
    moveDragController->endDisplayId_ = 2;
    moveDragController->startDisplayOffsetX_ = 100;
    moveDragController->startDisplayOffsetY_ = 200;
    moveDragController->AddOverlappedDisplayId(1);

    moveDragController->ResetCrossMoveDragProperty();

    EXPECT_EQ(false, moveDragController->hasPointDown_);
    EXPECT_EQ(DISPLAY_GROUP_ID_DEFAULT, moveDragController->startDisplayGroupId_);
    EXPECT_EQ(DISPLAY_ID_INVALID, moveDragController->startDisplayId_);
    EXPECT_EQ(DISPLAY_ID_INVALID, moveDragController->endDisplayId_);
    EXPECT_EQ(0, moveDragController->startDisplayOffsetX_);
    EXPECT_EQ(0, moveDragController->startDisplayOffsetY_);
    EXPECT_TRUE(moveDragController->GetOverlappedDisplayIds().empty());
}

/**
 * @tc.name: SetInterrupted
 * @tc.desc: test function : SetInterrupted and IsInterrupted
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, SetInterrupted, TestSize.Level1)
{
    moveDragController->SetInterrupted(true);
    EXPECT_TRUE(moveDragController->IsInterrupted());
}

/**
 * @tc.name: TestScreenChangeListenerInterruptsController
 * @tc.desc: Verify screen change events interrupt the move-drag controller
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestScreenChangeListenerInterruptsController, TestSize.Level1)
{
    constexpr ScreenId SCREEN_ID = 1;
    auto listener = sptr<MoveDragController::ScreenChangeListener>::MakeSptr(wptr(moveDragController));
    ASSERT_NE(listener, nullptr);

    moveDragController->SetInterrupted(false);
    listener->OnConnect(SCREEN_ID);
    EXPECT_TRUE(moveDragController->IsInterrupted());

    moveDragController->SetInterrupted(false);
    listener->OnDisconnect(SCREEN_ID);
    EXPECT_TRUE(moveDragController->IsInterrupted());

    moveDragController->SetInterrupted(false);
    listener->OnChange(SCREEN_ID);
    EXPECT_TRUE(moveDragController->IsInterrupted());
}

/**
 * @tc.name: TestScreenChangeListenerWithoutController
 * @tc.desc: Verify screen change events are ignored after the controller is released
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestScreenChangeListenerWithoutController, TestSize.Level1)
{
    constexpr ScreenId SCREEN_ID = 1;
    auto listener = sptr<MoveDragController::ScreenChangeListener>::MakeSptr(wptr<MoveDragController>(nullptr));
    ASSERT_NE(listener, nullptr);

    moveDragController->SetInterrupted(false);
    listener->OnConnect(SCREEN_ID);
    listener->OnDisconnect(SCREEN_ID);
    listener->OnChange(SCREEN_ID);
    EXPECT_FALSE(moveDragController->IsInterrupted());
}

/**
 * @tc.name: StopMoving
 * @tc.desc: test function : StopMoving
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, StopMoving, TestSize.Level1)
{
    moveDragController->isStartMove_ = true;
    moveDragController->StopMoving();
    EXPECT_EQ(false, moveDragController->GetStartMoveFlag());
    EXPECT_EQ(false, moveDragController->hasPointDown_);
}

/**
 * @tc.name: HandleStartMovingWithCoordinate
 * @tc.desc: test function : HandleStartMovingWithCoordinate
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, HandleStartMovingWithCoordinate, TestSize.Level1)
{
    WSRect winRect = { 200, 200, 1000, 1000 };
    MoveDragController::MoveCoordinateProperty property = { 100, 50, 300, 500, 0, winRect };
    moveDragController->HandleStartMovingWithCoordinate(property);
    EXPECT_EQ(300, moveDragController->moveTempProperty_.lastDownPointerPosX_);
    EXPECT_EQ(500, moveDragController->moveTempProperty_.lastDownPointerPosY_);
    EXPECT_EQ(300, moveDragController->moveTempProperty_.lastMovePointerPosX_);
    EXPECT_EQ(500, moveDragController->moveTempProperty_.lastMovePointerPosY_);
    EXPECT_EQ(100, moveDragController->moveTempProperty_.lastDownPointerWindowX_);
    EXPECT_EQ(50, moveDragController->moveTempProperty_.lastDownPointerWindowY_);
    EXPECT_EQ(200, moveDragController->moveDragProperty_.targetRect_.posX_);
    EXPECT_EQ(200, moveDragController->moveDragProperty_.targetRect_.posY_);
    EXPECT_EQ(1000, moveDragController->moveDragProperty_.targetRect_.width_);
    EXPECT_EQ(1000, moveDragController->moveDragProperty_.targetRect_.height_);
}

/**
 * @tc.name: SetSpecifyMoveStartDisplay
 * @tc.desc: test function : SetSpecifyMoveStartDisplay
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, SetSpecifyMoveStartDisplay, TestSize.Level1)
{
    moveDragController->specifyMoveStartDisplayId_ = 0;
    moveDragController->isSpecifyMoveStart_ = false;
    moveDragController->SetSpecifyMoveStartDisplay(1);
    EXPECT_EQ(1, moveDragController->specifyMoveStartDisplayId_);
    EXPECT_EQ(true, moveDragController->isSpecifyMoveStart_);
}

/**
 * @tc.name: ClearSpecifyMoveStartDisplay
 * @tc.desc: test function : ClearSpecifyMoveStartDisplay
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, ClearSpecifyMoveStartDisplay, TestSize.Level1)
{
    moveDragController->specifyMoveStartDisplayId_ = 1;
    moveDragController->isSpecifyMoveStart_ = true;
    moveDragController->ClearSpecifyMoveStartDisplay();
    EXPECT_EQ(DISPLAY_ID_INVALID, moveDragController->specifyMoveStartDisplayId_);
    EXPECT_EQ(false, moveDragController->isSpecifyMoveStart_);
}

/**
 * @tc.name: MapRectFromTargetToStart
 * @tc.desc: test function : MapRectFromTargetToStart
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, MapRectFromTargetToStart, TestSize.Level1)
{
    WSRect winRect = { 200, 200, 1000, 1000 };
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
    WSRect ret = moveDragController->MapRectFromTargetToStart(winRect, 0);
    EXPECT_EQ(ret, winRect);

    ScreenProperty screenProperty0;
    ScreenSessionManagerClient::GetInstance().screenSessionMap_[0] =
        sptr<ScreenSession>::MakeSptr(0, screenProperty0, 0);
    ret = moveDragController->MapRectFromTargetToStart(winRect, 0);
    int32_t currentDisplayOffsetX = static_cast<int32_t>(screenProperty0.GetStartX());
    int32_t currentDisplayOffsetY = static_cast<int32_t>(screenProperty0.GetStartY());
    WSRect testRect = { winRect.posX_ + currentDisplayOffsetX - moveDragController->startDisplayOffsetX_,
                        winRect.posY_ + currentDisplayOffsetY - moveDragController->startDisplayOffsetY_,
                        winRect.width_,
                        winRect.height_ };
    EXPECT_EQ(ret, testRect);
}

/**
 * @tc.name: GetTargetRectByDisplayId
 * @tc.desc: test function : GetTargetRectByDisplayId
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, GetTargetRectByDisplayId, TestSize.Level1)
{
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
    WSRect ret = moveDragController->GetTargetRectByDisplayId(0);
    EXPECT_EQ(ret, moveDragController->moveDragProperty_.targetRect_);
    ScreenProperty screenProperty0;
    ScreenSessionManagerClient::GetInstance().screenSessionMap_[0] =
        sptr<ScreenSession>::MakeSptr(0, screenProperty0, 0);
    ret = moveDragController->GetTargetRectByDisplayId(0);
    int32_t currentDisplayOffsetX = static_cast<int32_t>(screenProperty0.GetStartX());
    int32_t currentDisplayOffsetY = static_cast<int32_t>(screenProperty0.GetStartY());
    WSRect testRect = { moveDragController->moveDragProperty_.targetRect_.posX_ +
                            moveDragController->startDisplayOffsetX_ - currentDisplayOffsetX,
                        moveDragController->moveDragProperty_.targetRect_.posY_ +
                            moveDragController->startDisplayOffsetY_ - currentDisplayOffsetY,
                        moveDragController->moveDragProperty_.targetRect_.width_,
                        moveDragController->moveDragProperty_.targetRect_.height_ };
    EXPECT_EQ(ret, testRect);
}

/**
 * @tc.name: UpdateMoveAvailableArea
 * @tc.desc: test function : UpdateMoveAvailableArea
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, UpdateMoveAvailableArea, TestSize.Level1)
{
    moveDragController->UpdateMoveAvailableArea(-1);
    EXPECT_EQ(moveDragController->moveAvailableArea_.posX_, 0);
    SessionOption option = {
        .rsId_ = 0,
        .isExtend_ = false,
        .screenId_ = 0,
    };
    ScreenEvent screenEvent = ScreenEvent::CONNECTED;
    ScreenSessionManagerClient::GetInstance().OnScreenConnectionChanged(option, screenEvent);
    moveDragController->UpdateMoveAvailableArea(0);
    EXPECT_EQ(moveDragController->moveAvailableArea_.posX_, 0);
}

/**
 * @tc.name: SetCurrentScreenProperty
 * @tc.desc: test function : SetCurrentScreenProperty
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, SetCurrentScreenProperty, TestSize.Level1)
{
    SessionOption option = {
        .rsId_ = 0,
        .isExtend_ = false,
        .screenId_ = 0,
    };
    ScreenEvent screenEvent = ScreenEvent::CONNECTED;
    ScreenSessionManagerClient::GetInstance().OnScreenConnectionChanged(option, screenEvent);
    moveDragController->SetCurrentScreenProperty(-1);
    EXPECT_EQ(moveDragController->screenSizeProperty_.currentDisplayStartX, 0);
    moveDragController->SetCurrentScreenProperty(0);
    EXPECT_EQ(moveDragController->screenSizeProperty_.currentDisplayStartX, 0);
}

/**
 * @tc.name: GetResizeAnchorGravity
 * @tc.desc: GetResizeAnchorGravity
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, GetResizeAnchorGravity01, TestSize.Level1)
{
    SessionInfo info;
    sptr<SceneSession> followSession = sptr<SceneSession>::MakeSptr(info, nullptr);

    sptr<MoveDragController> followedController =
        sptr<MoveDragController>::MakeSptr(wptr(followSession));

    followedController->resizeAreaType_ = AreaType::TOP;
    EXPECT_EQ(Gravity::BOTTOM_LEFT, followedController->GetResizeAnchorGravity());
}

/**
 * @tc.name: TestUpdateTargetRectOnDragEvent
 * @tc.desc: Verify normal flows of UpdateTargetRectOnDragEvent
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestUpdateTargetRectOnDragEvent, TestSize.Level1)
{
    WSRect originalRect = {0, 0, 200, 100};
    moveDragController->moveDragProperty_.originalRect_ = originalRect;
    moveDragController->limits_ = WindowLimits(400, 400, 200, 50, FLT_MAX, 0.0f);
    moveDragController->decoration_ = {0, 0, 0, 0};
    moveDragController->resizeAreaType_ = AreaType::RIGHT;

    // Prepare pointer event + item
    auto pointerEvent = MMI::PointerEvent::Create();
    MMI::PointerEvent::PointerItem pointerItem;
    pointerItem.SetPointerId(1);
    pointerItem.SetOriginPointerId(1);
    pointerItem.SetDisplayX(100);  // Current pointer position
    pointerItem.SetDisplayY(200);
    pointerEvent->SetPointerId(1);
    pointerEvent->AddPointerItem(pointerItem);
    pointerEvent->SetTargetDisplayId(0);

    // Case 1: Cross-display disabled & displayId mismatch → no update
    moveDragController->moveDragProperty_.targetRect_ = WSRect::EMPTY_RECT;
    moveDragController->supportCrossDisplay_ = false;
    moveDragController->startDisplayId_ = 1;
    moveDragController->UpdateTargetRectOnDragEvent(pointerEvent, SizeChangeReason::DRAG);
    EXPECT_EQ(moveDragController->moveDragProperty_.targetRect_, WSRect::EMPTY_RECT);

    // Case 2: Cross-display enabled but aspect ratio is 0
    moveDragController->moveDragProperty_.targetRect_ = WSRect::EMPTY_RECT;
    moveDragController->supportCrossDisplay_ = true;
    moveDragController->aspectRatio_ = 0.0f;
    moveDragController->UpdateTargetRectOnDragEvent(pointerEvent, SizeChangeReason::DRAG);
    EXPECT_NE(moveDragController->moveDragProperty_.targetRect_, WSRect::EMPTY_RECT);

    // Case 3: PointerEvent displayId equals moveDragStartDisplayId and aspect ratio is not 0
    moveDragController->moveDragProperty_.targetRect_ = WSRect::EMPTY_RECT;
    pointerEvent->SetTargetDisplayId(0);
    moveDragController->startDisplayId_ = 0;
    moveDragController->aspectRatio_ = 1.0f;
    moveDragController->UpdateTargetRectOnDragEvent(pointerEvent, SizeChangeReason::DRAG);
    EXPECT_NE(moveDragController->moveDragProperty_.targetRect_, WSRect::EMPTY_RECT);
}

/**
 * @tc.name: TestGetResizeAnchorGravity
 * @tc.desc: Verify GetResizeAnchorGravity returns correct value or TOP_LEFT when not found
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestGetResizeAnchorGravity, TestSize.Level1)
{
    // Case 1: type in RESIZE_ANCHOR_GRAVITY_MAP
    moveDragController->resizeAreaType_ = AreaType::TOP;
    auto gravity = moveDragController->GetResizeAnchorGravity();
    EXPECT_EQ(gravity, Gravity::BOTTOM_LEFT);

    // Case 2: type not in RESIZE_ANCHOR_GRAVITY_MAP
    moveDragController->resizeAreaType_ = static_cast<AreaType>(999);
    gravity = moveDragController->GetResizeAnchorGravity();
    EXPECT_EQ(gravity, Gravity::TOP_LEFT);
}

/**
 * @tc.name: TestGetResizeDirectionGravity
 * @tc.desc: Verify GetResizeDirectionGravity returns correct value or TOP_LEFT when not found
 * @tc.type: FUNC
*/
HWTEST_F(MoveDragControllerTest, TestGetResizeDirectionGravity, TestSize.Level1)
{
    // Case 1: type in RESIZE_DIRECTION_GRAVITY_MAP
    moveDragController->resizeAreaType_ = AreaType::TOP;
    auto gravity = moveDragController->GetResizeDirectionGravity();
    EXPECT_EQ(gravity, Gravity::TOP);

    // Case 2: type not in RESIZE_DIRECTION_GRAVITY_MAP
    moveDragController->resizeAreaType_ = AreaType::UNDEFINED;
    gravity = moveDragController->GetResizeDirectionGravity();
    EXPECT_EQ(gravity, Gravity::TOP_LEFT);
}

/**
 * @tc.name: TestRestoreToPreDragGravity
 * @tc.desc: Verify RestoreToPreDragGravity handles null, no-value, and valid cases
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestRestoreToPreDragGravity, TestSize.Level1)
{
    // Case 1: surfaceNode is null
    auto res = moveDragController->RestoreToPreDragGravity(nullptr);
    EXPECT_FALSE(res);

    struct RSSurfaceNodeConfig config;
    auto surfaceNode = RSSurfaceNode::Create(config);

    // Case 2: preDragGravity is nullopt
    moveDragController->preDragGravity_ = std::nullopt;
    res = moveDragController->RestoreToPreDragGravity(surfaceNode);
    EXPECT_FALSE(res);

    // Case 3: preDragGravity has value
    moveDragController->preDragGravity_ = Gravity::BOTTOM_RIGHT;
    res = moveDragController->RestoreToPreDragGravity(surfaceNode);
    Gravity gravity = surfaceNode->GetStagingProperties().GetFrameGravity();
    EXPECT_TRUE(res);
    EXPECT_EQ(gravity, Gravity::BOTTOM_RIGHT);
    EXPECT_EQ(moveDragController->preDragGravity_, std::nullopt);
}

/**
 * @tc.name: TestMoveDragControllerCtor
 * @tc.desc: Verify MoveDragController constructor initializes members correctly
 */
HWTEST_F(MoveDragControllerTest, TestMoveDragControllerCtor, TestSize.Level0)
{
    // Case 1: sceneSession is not null
    ASSERT_EQ(moveDragController->persistentId_, session_->GetPersistentId());
    ASSERT_EQ(moveDragController->winType_, session_->GetWindowType());

    // Case 2: sceneSession is null
    sptr<MoveDragController> moveDragControllerNull = sptr<MoveDragController>::MakeSptr(wptr<SceneSession>(nullptr));
    ASSERT_EQ(moveDragControllerNull->persistentId_, INVALID_WINDOW_ID);
}

/**
 * @tc.name: TestConvertXYByAspectRatio
 * @tc.desc: Verify aspect-ratio-based coordinate conversion with area type adjustment
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestConvertXYByAspectRatio, TestSize.Level1)
{
    int32_t tx, ty;

    // Case 1: aspectRatio near zero → no modification
    {
        tx = 100;
        ty = 50;
        moveDragController->mainMoveAxis_ = MoveDragController::AxisType::X_AXIS;
        moveDragController->resizeAreaType_ = AreaType::RIGHT;
        moveDragController->ConvertXYByAspectRatio(tx, ty, 0.0f);

        EXPECT_EQ(tx, 100);
        EXPECT_EQ(ty, 50);
    }

    // Case 2: mainMoveAxis = X_AXIS, positive correlation
    {
        tx = 120;
        ty = 0;
        moveDragController->mainMoveAxis_ = MoveDragController::AxisType::X_AXIS;
        moveDragController->resizeAreaType_ = AreaType::RIGHT; // POSITIVE_CORRELATION
        moveDragController->ConvertXYByAspectRatio(tx, ty, 2.0f);
        // ty = tx / ratio = 120 / 2 = 60 → positive correlation → 60
        EXPECT_EQ(tx, 120);
        EXPECT_EQ(ty, 60);
    }

    // Case 3: mainMoveAxis = X_AXIS, negative correlation
    {
        tx = 90;
        ty = 0;
        moveDragController->mainMoveAxis_ = MoveDragController::AxisType::X_AXIS;
        moveDragController->resizeAreaType_ = AreaType::LEFT; // NEGATIVE_CORRELATION
        moveDragController->ConvertXYByAspectRatio(tx, ty, 3.0f);
        // temp ty = 90 / 3 = 30 → negative correlation → -30
        EXPECT_EQ(tx, 90);
        EXPECT_EQ(ty, -30);
    }

    // Case 4: mainMoveAxis = Y_AXIS, positive correlation
    {
        tx = 0;
        ty = 50;
        moveDragController->mainMoveAxis_ = MoveDragController::AxisType::Y_AXIS;
        moveDragController->resizeAreaType_ = AreaType::BOTTOM; // POSITIVE_CORRELATION
        moveDragController->ConvertXYByAspectRatio(tx, ty, 1.5f);
        // tx = ty * ratio = 50 * 1.5 = 75 → positive correlation → 75
        EXPECT_EQ(tx, 75);
        EXPECT_EQ(ty, 50);
    }

    // Case 5: mainMoveAxis = Y_AXIS, negative correlation
    {
        tx = 0;
        ty = 40;
        moveDragController->mainMoveAxis_ = MoveDragController::AxisType::Y_AXIS;
        moveDragController->resizeAreaType_ = AreaType::TOP; // NEGATIVE_CORRELATION
        moveDragController->ConvertXYByAspectRatio(tx, ty, 0.5f);
        // temp tx = 40 * 0.5 = 20 → negative correlation → -20
        EXPECT_EQ(tx, -20);
        EXPECT_EQ(ty, 40);
    }
}

/**
 * @tc.name: TestHandleDragEnd
 * @tc.desc: Verify return value and key state changes of HandleDragEnd
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestHandleDragEnd, TestSize.Level1)
{
    auto pointerEvent = MMI::PointerEvent::Create();
    pointerEvent->SetTargetDisplayId(1);

    // Prepare a valid screen session (display 0)
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
    auto screenSession = sptr<ScreenSession>::MakeSptr();
    ScreenProperty prop;
    prop.SetStartX(0);
    prop.SetStartY(0);
    RRect bounds({ 0, 0, 300, 200}, 0.0f, 0.0f);
    prop.SetBounds(bounds);
    screenSession->SetScreenProperty(prop);

    ScreenSessionManagerClient::GetInstance().screenSessionMap_.insert({ 0, screenSession });

    // Case 1: hasPointDown_ = false → return true
    {
        moveDragController->hasPointDown_ = false; // no pointer down
        bool ret = moveDragController->HandleDragEnd(pointerEvent);
        EXPECT_TRUE(ret);
    }

    // Case 2: screenRect invalid → return true
    {
        moveDragController->hasPointDown_ = true;
        moveDragController->startDisplayId_ = 5; // not in screenSessionMap → invalid
        moveDragController->SetInterrupted(false);
        bool ret = moveDragController->HandleDragEnd(pointerEvent);
        EXPECT_TRUE(ret);
        EXPECT_FALSE(moveDragController->hasPointDown_);
    }

    // Case 3: normal flow → return true
    {
        moveDragController->hasPointDown_ = true;
        moveDragController->startDisplayId_ = 0;
        moveDragController->SetInterrupted(false);
        // Make GetTargetRect() return rect overlapping screen rect
        moveDragController->moveDragProperty_.targetRect_ = { 0, 0, 50, 50 };
        bool ret = moveDragController->HandleDragEnd(pointerEvent);
        EXPECT_TRUE(ret);
        // Because target rect overlaps screen 0, drag end display should remain 0
        EXPECT_EQ(moveDragController->endDisplayId_, 0);
    }

    // Case 4: pointer ends on different display → choose pointerEvent->TargetDisplayId()
    {
        moveDragController->hasPointDown_ = true;
        moveDragController->startDisplayId_ = 0;
        // Make targetRect NOT overlap screen rect → force choose pointerEvent display
        moveDragController->moveDragProperty_.targetRect_ = { 400, 400, 100, 100 };
        pointerEvent->SetTargetDisplayId(7);
        bool ret = moveDragController->HandleDragEnd(pointerEvent);
        EXPECT_TRUE(ret);
        EXPECT_EQ(moveDragController->endDisplayId_, 7);
    }

    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
}

/**
 * @tc.name: TestShouldBlockCrossDisplay
 * @tc.desc: Verify the blocking rule for cross-display dragging
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestShouldBlockCrossDisplay, TestSize.Level1)
{
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();

    // Case 1: targetDisplayId != startDisplayId_ AND supportCrossDisplay_ == false → should block
    {
        pointerEvent->SetTargetDisplayId(1);
        moveDragController->startDisplayId_ = 0;
        moveDragController->supportCrossDisplay_ = false;

        bool ret = moveDragController->ShouldBlockCrossDisplay(pointerEvent);
        EXPECT_TRUE(ret);
    }

    // Case 2: targetDisplayId != startDisplayId_ AND supportCrossDisplay_ == true → should NOT block
    {
        pointerEvent->SetTargetDisplayId(2);
        moveDragController->startDisplayId_ = 0;
        moveDragController->supportCrossDisplay_ = true;

        bool ret = moveDragController->ShouldBlockCrossDisplay(pointerEvent);
        EXPECT_FALSE(ret);
    }

    // Case 3: targetDisplayId == startDisplayId_ → never block, regardless of supportCrossDisplay_
    {
        pointerEvent->SetTargetDisplayId(5);
        moveDragController->startDisplayId_ = 5;
        moveDragController->supportCrossDisplay_ = false; // or true

        bool ret = moveDragController->ShouldBlockCrossDisplay(pointerEvent);
        EXPECT_FALSE(ret);
    }
}

/**
 * @tc.name: TestComputeOffsetFromStart
 * @tc.desc: Verify deltaX/deltaY calculation in unified coordinates
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestComputeOffsetFromStart, TestSize.Level1)
{
    // Prepare pointer event + item
    auto pointerEvent = MMI::PointerEvent::Create();
    MMI::PointerEvent::PointerItem pointerItem;
    pointerItem.SetPointerId(1);
    pointerItem.SetOriginPointerId(1);
    pointerItem.SetDisplayX(100);  // Current pointer position
    pointerItem.SetDisplayY(200);
    pointerEvent->SetPointerId(1);
    pointerEvent->AddPointerItem(pointerItem);
    pointerEvent->SetTargetDisplayId(0);

    // Prepare ScreenSessionManagerClient screen offset
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
    auto screenSession = sptr<ScreenSession>::MakeSptr();
    ScreenProperty prop;
    prop.SetStartX(10);  // We define the screen offset
    prop.SetStartY(20);
    screenSession->SetScreenProperty(prop);
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.insert(std::make_pair(0, screenSession));

    // Setup MoveDragController internal state
    // Assume original pointer position was at (50, 80)
    moveDragController->moveDragProperty_.originalPointerPosX_ = 50;
    moveDragController->moveDragProperty_.originalPointerPosY_ = 80;
    // Assume original display offset at drag start was (0, 0)
    moveDragController->startDisplayOffsetX_ = 0;
    moveDragController->startDisplayOffsetY_ = 0;
    // Normal scaling
    moveDragController->moveDragProperty_.scaleX_ = 2.0f;
    moveDragController->moveDragProperty_.scaleY_ = 4.0f;
    // Disable special path
    moveDragController->isAdaptToProportionalScale_ = false;

    // Case 1: Normal path, with scaling
    {
        auto [dx, dy] = moveDragController->ComputeOffsetFromStart(pointerEvent);

        // Unified current coordinates: (10 + 100, 20 + 200) = (110, 220)
        // Unified origin: (0 + 50, 0 + 80) = (50, 80)
        // Raw delta: (60, 140)
        // With scale: (60 / 2.0, 140 / 4.0) = (30, 35)
        EXPECT_EQ(dx, 30);
        EXPECT_EQ(dy, 35);
    }

    // Case 2: scaleX or scaleY is near zero → fallback raw delta
    {
        moveDragController->moveDragProperty_.scaleX_ = 0.0f; // near zero
        moveDragController->moveDragProperty_.scaleY_ = 1.0f;

        auto [dx, dy] = moveDragController->ComputeOffsetFromStart(pointerEvent);

        // Raw delta = (60, 140)
        EXPECT_EQ(dx, 60);
        EXPECT_EQ(dy, 140);
    }

    // Case 3: isAdaptToProportionalScale_ = true → no scaling
    {
        moveDragController->isAdaptToProportionalScale_ = true;

        auto [dx, dy] = moveDragController->ComputeOffsetFromStart(pointerEvent);

        // Raw delta still (60, 140)
        EXPECT_EQ(dx, 60);
        EXPECT_EQ(dy, 140);
    }
}

/**
 * @tc.name: TestShouldOpenMoveResampleAllBranches
 * @tc.desc: Verify all decision branches of ShouldOpenMoveResample
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestShouldOpenMoveResampleAllBranches, TestSize.Level1)
{
    // Case 1: Global enable switch disabled
    moveDragController->moveResampleConfig_.enable = false;
    EXPECT_FALSE(moveDragController->ShouldOpenMoveResample(MMI::PointerEvent::SOURCE_TYPE_TOUCHSCREEN));
    moveDragController->moveResampleConfig_.enable = true;

    // Case 2: Pointer type is not in allow-list
    moveDragController->moveResampleConfig_.pointerTypes = { MMI::PointerEvent::SOURCE_TYPE_TOUCHSCREEN };
    EXPECT_FALSE(moveDragController->ShouldOpenMoveResample(MMI::PointerEvent::SOURCE_TYPE_MOUSE));

    // Case 3: Input window does not support move resample
    moveDragController->winType_ = WindowType::WINDOW_TYPE_INPUT_METHOD_FLOAT;
    EXPECT_FALSE(moveDragController->ShouldOpenMoveResample(MMI::PointerEvent::SOURCE_TYPE_TOUCHSCREEN));

    // Case 7: Touchscreen is in allow-list
    moveDragController->winType_ = WindowType::APP_WINDOW_BASE;
    EXPECT_TRUE(moveDragController->ShouldOpenMoveResample(MMI::PointerEvent::SOURCE_TYPE_TOUCHSCREEN));

    // Case 8: Mouse is in allow-list
    moveDragController->moveResampleConfig_.pointerTypes = { MMI::PointerEvent::SOURCE_TYPE_MOUSE };
    EXPECT_TRUE(moveDragController->ShouldOpenMoveResample(MMI::PointerEvent::SOURCE_TYPE_MOUSE));
    EXPECT_FALSE(moveDragController->ShouldOpenMoveResample(MMI::PointerEvent::SOURCE_TYPE_TOUCHSCREEN));
}

/**
 * @tc.name: TestSyncPropertiesFromSceneSession
 * @tc.desc: Verify MoveDragController correctly syncs properties from SceneSession
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestSyncPropertiesFromSceneSession, TestSize.Level1)
{
    // Case 1: session is null → return false
    {
        moveDragController->sceneSession_ = nullptr;
        bool ret = moveDragController->SyncPropertiesFromSceneSession();
        EXPECT_FALSE(ret);
    }

    // Case 2: session is valid → properties copied correctly
    {
        constexpr DisplayId testDisplayId = 10;
        constexpr DisplayGroupId testDisplayGroupId = 20;
        constexpr int32_t testStartX = 100;
        constexpr int32_t testStartY = 200;
        ScreenProperty screenProperty;
        screenProperty.SetStartX(testStartX);
        screenProperty.SetStartY(testStartY);
        screenProperty.SetDisplayGroupId(testDisplayGroupId);
        ScreenSessionManagerClient::GetInstance().screenSessionMap_[testDisplayId] =
            sptr<ScreenSession>::MakeSptr(testDisplayId, screenProperty, testDisplayId);
        session_->GetSessionProperty()->SetDisplayId(testDisplayId);
        moveDragController->sceneSession_ = wptr(session_);
        bool ret = moveDragController->SyncPropertiesFromSceneSession();
        EXPECT_TRUE(ret);
        EXPECT_EQ(testDisplayId, moveDragController->startDisplayId_);
        EXPECT_EQ(testStartX, moveDragController->startDisplayOffsetX_);
        EXPECT_EQ(testStartY, moveDragController->startDisplayOffsetY_);
        EXPECT_EQ(testDisplayGroupId, moveDragController->startDisplayGroupId_);
        ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
    }
}

/**
 * @tc.name: TestSyncPropertiesFromSceneSessionFallback
 * @tc.desc: Verify display properties fall back when screen session is unavailable
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestSyncPropertiesFromSceneSessionFallback, TestSize.Level1)
{
    constexpr DisplayId missingDisplayId = 30;
    moveDragController->startDisplayOffsetX_ = 100;
    moveDragController->startDisplayOffsetY_ = 200;
    moveDragController->startDisplayGroupId_ = 1;
    session_->GetSessionProperty()->SetDisplayId(missingDisplayId);

    bool ret = moveDragController->SyncPropertiesFromSceneSession();

    EXPECT_TRUE(ret);
    EXPECT_EQ(missingDisplayId, moveDragController->startDisplayId_);
    EXPECT_EQ(0, moveDragController->startDisplayOffsetX_);
    EXPECT_EQ(0, moveDragController->startDisplayOffsetY_);
    EXPECT_EQ(DISPLAY_GROUP_ID_DEFAULT, moveDragController->startDisplayGroupId_);
}

/**
 * @tc.name: TestIsDragEndedOnSameDisplay
 * @tc.desc: Verify the IsDragEndedOnSameDisplay logic for various start/end display ID combinations
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestIsDragEndedOnSameDisplay, TestSize.Level1)
{
    moveDragController->startDisplayId_ = DISPLAY_ID_INVALID;
    moveDragController->endDisplayId_ = DISPLAY_ID_INVALID;
    EXPECT_FALSE(moveDragController->IsDragEndedOnSameDisplay());

    moveDragController->startDisplayId_ = DISPLAY_ID_INVALID;
    moveDragController->endDisplayId_ = 1;
    EXPECT_FALSE(moveDragController->IsDragEndedOnSameDisplay());

    moveDragController->startDisplayId_ = 1;
    moveDragController->endDisplayId_ = DISPLAY_ID_INVALID;
    EXPECT_FALSE(moveDragController->IsDragEndedOnSameDisplay());

    moveDragController->startDisplayId_ = 1;
    moveDragController->endDisplayId_ = 1;
    EXPECT_TRUE(moveDragController->IsDragEndedOnSameDisplay());

    moveDragController->startDisplayId_ = 1;
    moveDragController->endDisplayId_ = 2;
    EXPECT_FALSE(moveDragController->IsDragEndedOnSameDisplay());
}

/**
 * @tc.name: TestUpdateTargetRectOnMoveEvent
 * @tc.desc: Verify return values of UpdateTargetRectOnMoveEvent without mocking
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestUpdateTargetRectOnMoveEvent, TestSize.Level1)
{
    std::shared_ptr<MMI::PointerEvent> pointerEvent = MMI::PointerEvent::Create();
    pointerEvent->SetPointerAction(MMI::PointerEvent::POINTER_ACTION_MOVE);
    pointerEvent->SetSourceType(MMI::PointerEvent::SOURCE_TYPE_TOUCHSCREEN);
    pointerEvent->SetActionTime(123456);

    // Case 1: Cross-display is blocked → UNCHANGED
    {
        moveDragController->startDisplayId_ = 0;
        moveDragController->supportCrossDisplay_ = false; // Disable cross-display
        pointerEvent->SetTargetDisplayId(1);              // Different display → block

        auto state = moveDragController->UpdateTargetRectOnMoveEvent(pointerEvent, SizeChangeReason::DRAG_MOVE);
        EXPECT_EQ(state, TargetRectUpdateMode::NONE);
    }

    // Case 2: Move resample activated → RESAMPLE_SCHEDULED
    {
        moveDragController->startDisplayId_ = 0;
        moveDragController->supportCrossDisplay_ = true; // Not blocked now
        pointerEvent->SetTargetDisplayId(0);             // Same display
        moveDragController->moveDragProperty_.isMoveResampleActive_ = true;  // Enable resample

        auto state = moveDragController->UpdateTargetRectOnMoveEvent(pointerEvent, SizeChangeReason::DRAG_MOVE);
        EXPECT_EQ(state, TargetRectUpdateMode::RESAMPLE_SCHEDULED);
    }

    // Case 3: Direct update → UPDATED_IMMEDIATELY
    {
        moveDragController->startDisplayId_ = 0;
        moveDragController->supportCrossDisplay_ = true; // Allowed
        moveDragController->moveDragProperty_.isMoveResampleActive_ = false; // Disable resample
        pointerEvent->SetTargetDisplayId(0);             // Same display

        auto state = moveDragController->UpdateTargetRectOnMoveEvent(pointerEvent, SizeChangeReason::DRAG_MOVE);
        EXPECT_EQ(state, TargetRectUpdateMode::UPDATED_IMMEDIATELY);

        moveDragController->moveDragProperty_.isMoveResampleActive_ = true; // Enable resample but reason is DRAG_END
        state = moveDragController->UpdateTargetRectOnMoveEvent(pointerEvent, SizeChangeReason::DRAG_END);
        EXPECT_EQ(state, TargetRectUpdateMode::UPDATED_IMMEDIATELY);
    }
}

/**
 * @tc.name: TestUpdateTargetRectOnMoveEndWithoutSample
 * @tc.desc: Verify move end uses actual pointer offset when no sample exists
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestUpdateTargetRectOnMoveEndWithoutSample, TestSize.Level1)
{
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
    auto screenSession = sptr<ScreenSession>::MakeSptr();
    ScreenProperty prop;
    prop.SetStartX(0);
    prop.SetStartY(0);
    screenSession->SetScreenProperty(prop);
    ScreenSessionManagerClient::GetInstance().screenSessionMap_[0] = screenSession;
    moveDragController->supportCrossDisplay_ = true;
    moveDragController->moveDragProperty_.originalPointerPosX_ = 50;
    moveDragController->moveDragProperty_.originalPointerPosY_ = 80;
    moveDragController->moveDragProperty_.scaleX_ = 1.0f;
    moveDragController->moveDragProperty_.scaleY_ = 1.0f;
    moveDragController->moveDragProperty_.originalRect_ = { 100, 200, 300, 400 };
    moveDragController->moveResampler_.Reset();
    auto pointerEvent = MMI::PointerEvent::Create();
    MMI::PointerEvent::PointerItem pointerItem;
    pointerItem.SetPointerId(1);
    pointerItem.SetOriginPointerId(1);
    pointerItem.SetDisplayX(100);
    pointerItem.SetDisplayY(200);
    pointerEvent->SetPointerId(1);
    pointerEvent->AddPointerItem(pointerItem);
    pointerEvent->SetTargetDisplayId(0);

    const auto state = moveDragController->UpdateTargetRectOnMoveEnd(pointerEvent);
    EXPECT_EQ(state, TargetRectUpdateMode::UPDATED_IMMEDIATELY);
    EXPECT_EQ(moveDragController->moveDragProperty_.targetRect_.posX_, 150);
    EXPECT_EQ(moveDragController->moveDragProperty_.targetRect_.posY_, 320);
}

/**
 * @tc.name: TestUpdateTargetRectOnMoveEndAtThreshold
 * @tc.desc: Verify touch move end uses actual position when deviation is at threshold
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestUpdateTargetRectOnMoveEndAtThreshold, TestSize.Level1)
{
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
    auto screenSession = sptr<ScreenSession>::MakeSptr();
    ScreenProperty prop;
    prop.SetStartX(0);
    prop.SetStartY(0);
    screenSession->SetScreenProperty(prop);
    ScreenSessionManagerClient::GetInstance().screenSessionMap_[0] = screenSession;
    moveDragController->supportCrossDisplay_ = true;
    moveDragController->moveDragProperty_.originalPointerPosX_ = 50;
    moveDragController->moveDragProperty_.originalPointerPosY_ = 80;
    moveDragController->moveDragProperty_.scaleX_ = 1.0f;
    moveDragController->moveDragProperty_.scaleY_ = 1.0f;
    moveDragController->moveDragProperty_.originalRect_ = { 100, 200, 300, 400 };
    moveDragController->moveResampler_.Reset();
    moveDragController->moveResampler_.startupInitialized_ = true;
    moveDragController->moveDragProperty_.pointerType_ = MMI::PointerEvent::SOURCE_TYPE_TOUCHSCREEN;
    moveDragController->moveResampler_.startupPhase_ = false;
    moveDragController->moveResampler_.PushEvent(1000, 10, 20);
    moveDragController->moveResampler_.ResampleAt(2000);
    auto pointerEvent = MMI::PointerEvent::Create();
    MMI::PointerEvent::PointerItem pointerItem;
    pointerItem.SetPointerId(1);
    pointerItem.SetOriginPointerId(1);
    pointerItem.SetDisplayX(100);
    pointerItem.SetDisplayY(200);
    pointerEvent->SetPointerId(1);
    pointerEvent->AddPointerItem(pointerItem);
    pointerEvent->SetTargetDisplayId(0);
    const auto sample = moveDragController->moveResampler_.GetLastResampledEvent();
    ASSERT_TRUE(sample.has_value());

    pointerItem.SetDisplayX(50 + sample->posX + 10);
    pointerItem.SetDisplayY(80 + sample->posY - 10);
    pointerEvent->UpdatePointerItem(1, pointerItem);
    const auto state = moveDragController->UpdateTargetRectOnMoveEnd(pointerEvent);
    EXPECT_EQ(state, TargetRectUpdateMode::UPDATED_IMMEDIATELY);
    EXPECT_EQ(moveDragController->moveDragProperty_.targetRect_.posX_, 100 + sample->posX + 10);
    EXPECT_EQ(moveDragController->moveDragProperty_.targetRect_.posY_, 200 + sample->posY - 10);
}

/**
 * @tc.name: TestUpdateTargetRectOnMoveEndBeyondThreshold
 * @tc.desc: Verify touch move end uses resampled position when either deviation exceeds threshold
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestUpdateTargetRectOnMoveEndBeyondThreshold, TestSize.Level1)
{
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
    auto screenSession = sptr<ScreenSession>::MakeSptr();
    ScreenProperty prop;
    prop.SetStartX(0);
    prop.SetStartY(0);
    screenSession->SetScreenProperty(prop);
    ScreenSessionManagerClient::GetInstance().screenSessionMap_[0] = screenSession;
    moveDragController->supportCrossDisplay_ = true;
    moveDragController->moveDragProperty_.originalPointerPosX_ = 50;
    moveDragController->moveDragProperty_.originalPointerPosY_ = 80;
    moveDragController->moveDragProperty_.scaleX_ = 1.0f;
    moveDragController->moveDragProperty_.scaleY_ = 1.0f;
    moveDragController->moveDragProperty_.originalRect_ = { 100, 200, 300, 400 };
    moveDragController->moveResampler_.Reset();
    moveDragController->moveResampler_.startupInitialized_ = true;
    moveDragController->moveDragProperty_.pointerType_ = MMI::PointerEvent::SOURCE_TYPE_TOUCHSCREEN;
    moveDragController->moveResampler_.startupPhase_ = false;
    moveDragController->moveResampler_.PushEvent(1000, 10, 20);
    moveDragController->moveResampler_.ResampleAt(2000);
    auto pointerEvent = MMI::PointerEvent::Create();
    MMI::PointerEvent::PointerItem pointerItem;
    pointerItem.SetPointerId(1);
    pointerItem.SetOriginPointerId(1);
    pointerItem.SetDisplayX(100);
    pointerItem.SetDisplayY(200);
    pointerEvent->SetPointerId(1);
    pointerEvent->AddPointerItem(pointerItem);
    pointerEvent->SetTargetDisplayId(0);
    const auto sample = moveDragController->moveResampler_.GetLastResampledEvent();
    ASSERT_TRUE(sample.has_value());

    pointerItem.SetDisplayX(50 + sample->posX + 11);
    pointerItem.SetDisplayY(80 + sample->posY);
    pointerEvent->UpdatePointerItem(1, pointerItem);
    const auto state = moveDragController->UpdateTargetRectOnMoveEnd(pointerEvent);
    EXPECT_EQ(state, TargetRectUpdateMode::UPDATED_IMMEDIATELY);
    EXPECT_EQ(moveDragController->moveDragProperty_.targetRect_.posX_, 100 + sample->posX);
    EXPECT_EQ(moveDragController->moveDragProperty_.targetRect_.posY_, 200 + sample->posY);
}

/**
 * @tc.name: TestUpdateTargetRectOnMoveEndForNonTouch
 * @tc.desc: Verify non-touch move end uses resampled position
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestUpdateTargetRectOnMoveEndForNonTouch, TestSize.Level1)
{
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
    auto screenSession = sptr<ScreenSession>::MakeSptr();
    ScreenProperty prop;
    prop.SetStartX(0);
    prop.SetStartY(0);
    screenSession->SetScreenProperty(prop);
    ScreenSessionManagerClient::GetInstance().screenSessionMap_[0] = screenSession;
    moveDragController->supportCrossDisplay_ = true;
    moveDragController->moveDragProperty_.originalPointerPosX_ = 50;
    moveDragController->moveDragProperty_.originalPointerPosY_ = 80;
    moveDragController->moveDragProperty_.scaleX_ = 1.0f;
    moveDragController->moveDragProperty_.scaleY_ = 1.0f;
    moveDragController->moveDragProperty_.originalRect_ = { 100, 200, 300, 400 };
    moveDragController->moveResampler_.Reset();
    moveDragController->moveResampler_.startupInitialized_ = true;
    moveDragController->moveDragProperty_.pointerType_ = MMI::PointerEvent::SOURCE_TYPE_TOUCHSCREEN;
    moveDragController->moveResampler_.startupPhase_ = false;
    moveDragController->moveResampler_.PushEvent(1000, 10, 20);
    moveDragController->moveResampler_.ResampleAt(2000);
    auto pointerEvent = MMI::PointerEvent::Create();
    MMI::PointerEvent::PointerItem pointerItem;
    pointerItem.SetPointerId(1);
    pointerItem.SetOriginPointerId(1);
    pointerItem.SetDisplayX(100);
    pointerItem.SetDisplayY(200);
    pointerEvent->SetPointerId(1);
    pointerEvent->AddPointerItem(pointerItem);
    pointerEvent->SetTargetDisplayId(0);
    pointerEvent->SetSourceType(MMI::PointerEvent::SOURCE_TYPE_MOUSE);
    const auto sample = moveDragController->moveResampler_.GetLastResampledEvent();
    ASSERT_TRUE(sample.has_value());
    moveDragController->moveDragProperty_.pointerType_ = MMI::PointerEvent::SOURCE_TYPE_MOUSE;
    pointerItem.SetDisplayX(100 + sample->posX + 11);
    pointerItem.SetDisplayY(200 + sample->posY + 11);
    pointerEvent->UpdatePointerItem(1, pointerItem);

    const auto state = moveDragController->UpdateTargetRectOnMoveEnd(pointerEvent);
    EXPECT_EQ(state, TargetRectUpdateMode::UPDATED_IMMEDIATELY);
    EXPECT_EQ(moveDragController->moveDragProperty_.targetRect_.posX_, 100 + sample->posX);
    EXPECT_EQ(moveDragController->moveDragProperty_.targetRect_.posY_, 200 + sample->posY);
}

/**
 * @tc.name: TestResampleTargetRectAtAllBranches
 * @tc.desc: Verify ResampleTargetRectAt behavior under different move/resample states
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestResampleTargetRectAtAllBranches, TestSize.Level1)
{
    constexpr int64_t vsyncTime = 1000;
    auto& prop = moveDragController->moveDragProperty_;

    // Case 1: Drag not started
    moveDragController->isStartMove_ = false;

    {
        auto [mode, _] = moveDragController->ResampleTargetRectAt(vsyncTime);
        EXPECT_EQ(mode, TargetRectUpdateMode::NONE);
    }

    // Case 2: Drag started but move resample is inactive
    moveDragController->isStartMove_ = true;
    prop.isMoveResampleActive_ = false;
    prop.isResampleFpsRangeChecked_ = true; // Skip FPS logic

    {
        auto [mode, _] = moveDragController->ResampleTargetRectAt(vsyncTime);
        EXPECT_EQ(mode, TargetRectUpdateMode::NONE);
    }

    // Case 3: Drag started and move resample is active
    prop.isMoveResampleActive_ = true;
    prop.isResampleFpsRangeChecked_ = true;

    {
        auto [mode, _] = moveDragController->ResampleTargetRectAt(vsyncTime);
        EXPECT_EQ(mode, TargetRectUpdateMode::UPDATED_IMMEDIATELY);
    }
}

/**
 * @tc.name: TestResampleTargetRectAtFiltersStaleSampleTime
 * @tc.desc: Verify resampling accepts zero time, filters stale samples, and resets time state for a new move
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestResampleTargetRectAtFiltersStaleSampleTime, TestSize.Level1)
{
    auto& prop = moveDragController->moveDragProperty_;
    moveDragController->isStartMove_ = true;
    prop.isMoveResampleActive_ = true;
    prop.isResampleFpsRangeChecked_ = true;

    {
        auto [mode, _] = moveDragController->ResampleTargetRectAt(0);
        EXPECT_EQ(mode, TargetRectUpdateMode::UPDATED_IMMEDIATELY);
    }
    EXPECT_EQ(moveDragController->moveDragProperty_.lastResampledTimeUs_, 0);

    {
        auto [mode, _] = moveDragController->ResampleTargetRectAt(0);
        EXPECT_EQ(mode, TargetRectUpdateMode::RESAMPLE_SCHEDULED);
    }

    {
        auto [mode, _] = moveDragController->ResampleTargetRectAt(-1);
        EXPECT_EQ(mode, TargetRectUpdateMode::RESAMPLE_SCHEDULED);
    }

    moveDragController->InitMoveDragProperty();
    EXPECT_EQ(moveDragController->moveDragProperty_.lastResampledTimeUs_, -1);
}

/**
 * @tc.name: TestGetSecondaryPhaseResamplingDelayMs
 * @tc.desc: Verify secondary phase delay is controlled by the resample policy and lead time
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestGetSecondaryPhaseResamplingDelayMs, TestSize.Level1)
{
    moveDragController->moveResampleConfig_.secondaryPhaseEnable = false;
    EXPECT_FALSE(moveDragController->GetSecondaryPhaseResamplingDelayMs().has_value());

    moveDragController->moveResampleConfig_.secondaryPhaseEnable = true;
    moveDragController->moveResampleConfig_.secondaryPhaseLeadTimeMs = 1;
    moveDragController->sceneSession_ = nullptr;
    EXPECT_FALSE(moveDragController->GetSecondaryPhaseResamplingDelayMs().has_value());
    moveDragController->sceneSession_ = wptr(session_);

    EXPECT_CALL(*mockVsyncStation_, GetVSyncPeriod())
        .WillOnce(Return(0))
        .WillOnce(Return(16000000))
        .WillOnce(Return(16000000));
    EXPECT_FALSE(moveDragController->GetSecondaryPhaseResamplingDelayMs().has_value());

    auto delayMs = moveDragController->GetSecondaryPhaseResamplingDelayMs();
    ASSERT_TRUE(delayMs.has_value());
    EXPECT_EQ(*delayMs, 15);

    moveDragController->moveResampleConfig_.secondaryPhaseLeadTimeMs = 160;
    EXPECT_FALSE(moveDragController->GetSecondaryPhaseResamplingDelayMs().has_value());
}

/**
 * @tc.name: TestUpdateResampleActivationByFpsNoOp
 * @tc.desc: Verify no-op branches of UpdateResampleActivationByFps
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestUpdateResampleActivationByFpsNoOp, TestSize.Level1)
{
    auto& prop = moveDragController->moveDragProperty_;

    // Case 1: move resample not activated → no-op
    prop.isMoveResampleActive_ = false;
    prop.isResampleFpsRangeChecked_ = false;
    moveDragController->UpdateResampleActivationByFps();
    EXPECT_FALSE(prop.isMoveResampleActive_);
    EXPECT_FALSE(prop.isResampleFpsRangeChecked_);

    // Case 2: FPS range already checked → no-op
    prop.isMoveResampleActive_ = true;
    prop.isResampleFpsRangeChecked_ = true;
    moveDragController->UpdateResampleActivationByFps();
    EXPECT_TRUE(prop.isMoveResampleActive_);
    EXPECT_TRUE(prop.isResampleFpsRangeChecked_);
}

/**
 * @tc.name: TestUpdateResampleActivationByFpsRangeCheck
 * @tc.desc: Verify FPS range validation behavior of UpdateResampleActivationByFps
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestUpdateResampleActivationByFpsRangeCheck, TestSize.Level1)
{
    constexpr uint32_t FPS_30  = 30;
    constexpr uint32_t FPS_60  = 60;
    constexpr uint32_t FPS_120 = 120;

    std::optional<uint32_t> fps = FPS_60;
    EXPECT_CALL(*mockVsyncStation_, GetFps())
        .WillRepeatedly(InvokeWithoutArgs([&fps]() { return fps; }));

    auto& prop = moveDragController->moveDragProperty_;

    // Case 1: failed to get FPS → disable
    prop.isMoveResampleActive_ = true;
    prop.isResampleFpsRangeChecked_ = false;
    fps = std::nullopt;
    moveDragController->UpdateResampleActivationByFps();
    EXPECT_FALSE(prop.isMoveResampleActive_);
    EXPECT_TRUE(prop.isResampleFpsRangeChecked_);

    // Case 2: FPS below minimum threshold → disable
    prop.isMoveResampleActive_ = true;
    prop.isResampleFpsRangeChecked_ = false;
    moveDragController->moveResampleConfig_.minFps = FPS_60;
    fps = FPS_30;
    moveDragController->UpdateResampleActivationByFps();
    EXPECT_FALSE(prop.isMoveResampleActive_);
    EXPECT_TRUE(prop.isResampleFpsRangeChecked_);
    moveDragController->moveResampleConfig_.minFps.reset();

    // Case 3: FPS above maximum threshold → disable
    prop.isMoveResampleActive_ = true;
    prop.isResampleFpsRangeChecked_ = false;
    moveDragController->moveResampleConfig_.maxFps = FPS_60;
    fps = FPS_120;
    moveDragController->UpdateResampleActivationByFps();
    EXPECT_FALSE(prop.isMoveResampleActive_);
    EXPECT_TRUE(prop.isResampleFpsRangeChecked_);
    moveDragController->moveResampleConfig_.maxFps.reset();

    // Case 4: FPS within range → keep activated
    prop.isMoveResampleActive_ = true;
    prop.isResampleFpsRangeChecked_ = false;
    fps = FPS_60;
    moveDragController->UpdateResampleActivationByFps();
    EXPECT_TRUE(prop.isMoveResampleActive_);
    EXPECT_TRUE(prop.isResampleFpsRangeChecked_);

    // Case 5: explicit min/max range and FPS inside → keep activated
    prop.isMoveResampleActive_ = true;
    prop.isResampleFpsRangeChecked_ = false;
    moveDragController->moveResampleConfig_.minFps = FPS_30;
    moveDragController->moveResampleConfig_.maxFps = FPS_120;
    fps = FPS_60;
    moveDragController->UpdateResampleActivationByFps();
    EXPECT_TRUE(prop.isMoveResampleActive_);
    EXPECT_TRUE(prop.isResampleFpsRangeChecked_);
}

/**
 * @tc.name: KeepsTargetRectInsideAvailableAreaWhenAvoidRectWouldOverflow
 * @tc.desc: Verify single-screen avoidance keeps the avoid rect inside the available area
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, KeepsTargetRectInsideAvailableAreaWhenAvoidRectWouldOverflow, TestSize.Level1)
{
    moveDragController->SetMovingAvoidRect({ 70, 20, 40, 40 });
    moveDragController->globalScreenRectMap_ = {
        { 0, { 0, 0, 200, 200 } }
    };
    moveDragController->globalAvailableScreenRectMap_ = {
        { 0, { 0, 0, 180, 180 } }
    };

    const WSRect targetRect = { 100, 100, 80, 80 };
    const WSRect adjustedRect = moveDragController->AdjustByAvoidStrategy(targetRect);
    const WSRect expectedRect = { 70, 100, 80, 80 };

    EXPECT_EQ(adjustedRect, expectedRect);
}

/**
 * @tc.name: MovesWindowOntoPointerTargetScreenDuringCrossScreenAvoidance
 * @tc.desc: Verify cross-screen avoidance pushes the target rect away from non-target screens
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, MovesWindowOntoPointerTargetScreenDuringCrossScreenAvoidance, TestSize.Level1)
{
    moveDragController->SetMovingAvoidRect({ 10, 10, 20, 20 });
    moveDragController->globalScreenRectMap_ = {
        { 0, { 0, 0, 100, 100 } },
        { 1, { 100, 0, 100, 100 } }
    };
    moveDragController->globalAvailableScreenRectMap_ = {
        { 0, { 0, 0, 100, 100 } },
        { 1, { 100, 0, 100, 100 } }
    };
    moveDragController->lastMoveEventPointerDisplayId_ = 1;

    const WSRect targetRect = { 80, 20, 40, 40 };
    const WSRect adjustedRect = moveDragController->AdjustByAvoidStrategy(targetRect);
    const WSRect expectedRect = { 100, 20, 40, 40 };

    EXPECT_EQ(adjustedRect, expectedRect);
}

/**
 * @tc.name: ClearsMovingAvoidRectWhenMoveStops
 * @tc.desc: Verify stopping movement resets the temporary avoid rect
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, ClearsMovingAvoidRectWhenMoveStops, TestSize.Level1)
{
    moveDragController->SetMovingAvoidRect({ 10, 10, 20, 20 });
    moveDragController->StopMoving();

    EXPECT_EQ(moveDragController->movingAvoidRect_, WSRect::EMPTY_RECT);
}

/**
 * @tc.name: TestInitMoveDragPropertyRefreshesSameGroupCache
 * @tc.desc: Verify move-drag init clears avoid rect and refreshes same-group screen cache
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestInitMoveDragPropertyRefreshesSameGroupCache, TestSize.Level1)
{
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
    constexpr DisplayId testDisplayId = 1;
    constexpr DisplayGroupId testDisplayGroupId = 10;
    ScreenProperty screenProperty;
    screenProperty.SetDisplayGroupId(testDisplayGroupId);
    screenProperty.SetBounds(RRect({ 0, 0, 100, 100 }, 0.0f, 0.0f));
    ScreenSessionManagerClient::GetInstance().screenSessionMap_[testDisplayId] =
        sptr<ScreenSession>::MakeSptr(testDisplayId, screenProperty, 0);
    session_->GetSessionProperty()->SetDisplayId(testDisplayId);
    moveDragController->SetMovingAvoidRect({ 1, 2, 3, 4 });

    moveDragController->InitMoveDragProperty();

    EXPECT_EQ(moveDragController->movingAvoidRect_, WSRect::EMPTY_RECT);
    EXPECT_EQ(moveDragController->startDisplayGroupId_, testDisplayGroupId);
    EXPECT_EQ(moveDragController->globalScreenRectMap_.count(testDisplayId), 1);
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
}

/**
 * @tc.name: UpdateTargetRectWithOffsetAppliesAvoidStrategyBeforePublishingTarget
 * @tc.desc: Verify UpdateTargetRectWithOffset adjusts the computed target rect by the avoid strategy
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, UpdateTargetRectWithOffsetAppliesAvoidStrategyBeforePublishingTarget, TestSize.Level1)
{
    WSRect originalRect = { 100, 100, 80, 80 };
    session_->SetSessionRect(originalRect);
    session_->SetSessionGlobalRect(originalRect);
    moveDragController->moveDragProperty_.originalRect_ = originalRect;
    moveDragController->moveDragProperty_.targetRect_ = moveDragController->moveDragProperty_.originalRect_;
    moveDragController->SetMovingAvoidRect({ 70, 20, 40, 40 });
    moveDragController->globalScreenRectMap_ = {
        { 0, { 0, 0, 200, 200 } }
    };
    moveDragController->globalAvailableScreenRectMap_ = {
        { 0, { 0, 0, 180, 180 } }
    };

    moveDragController->UpdateTargetRectWithOffset(0, 0, SizeChangeReason::DRAG_MOVE);

    const WSRect expectedRect = { 70, 100, 80, 80 };
    EXPECT_EQ(moveDragController->moveDragProperty_.targetRect_, expectedRect);
}

/**
 * @tc.name: TestRefreshGlobalScreenRectsFiltersDisplayGroup
 * @tc.desc: Verify only same-group screen rects are cached in global coordinates
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestRefreshGlobalScreenRectsFiltersDisplayGroup, TestSize.Level1)
{
    constexpr ScreenId screenId = 1;
    constexpr ScreenId otherGroupScreenId = 2;
    constexpr DisplayGroupId testDisplayGroupId = 10;
    constexpr DisplayGroupId otherDisplayGroupId = 11;
    moveDragController->startDisplayGroupId_ = testDisplayGroupId;

    ScreenProperty screenProperty;
    screenProperty.SetDisplayGroupId(testDisplayGroupId);
    screenProperty.SetStartX(10);
    screenProperty.SetStartY(20);
    screenProperty.SetBounds(RRect({ 0, 0, 300, 200 }, 0.0f, 0.0f));
    ScreenSessionManagerClient::GetInstance().screenSessionMap_[screenId] =
        sptr<ScreenSession>::MakeSptr(screenId, screenProperty, 0);

    ScreenProperty otherGroupScreenProperty;
    otherGroupScreenProperty.SetDisplayGroupId(otherDisplayGroupId);
    otherGroupScreenProperty.SetBounds(RRect({ 0, 0, 100, 100 }, 0.0f, 0.0f));
    ScreenSessionManagerClient::GetInstance().screenSessionMap_[otherGroupScreenId] =
        sptr<ScreenSession>::MakeSptr(otherGroupScreenId, otherGroupScreenProperty, 0);

    moveDragController->RefreshGlobalScreenRects();

    const WSRect expectedScreenRect = { 10, 20, 300, 200 };
    EXPECT_EQ(moveDragController->globalScreenRectMap_[screenId], expectedScreenRect);
    EXPECT_EQ(moveDragController->globalScreenRectMap_.count(otherGroupScreenId), 0);
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
}

/**
 * @tc.name: TestRefreshGlobalScreenRectsFiltersIsolatedDisplay
 * @tc.desc: Verify isolated screens are excluded from drag-move screen rect caches
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestRefreshGlobalScreenRectsFiltersIsolatedDisplay, TestSize.Level1)
{
    constexpr ScreenId startScreenId = 0;
    constexpr ScreenId isolatedScreenId = 5;
    constexpr DisplayGroupId displayGroupId = 10;
    const auto originalConfig = WindowDisplayIsolationPolicy::LoadDisplayIsolationSystemConfig();
    DisplayIsolationConfig testConfig = originalConfig;
    testConfig.dragIsolatedDisplayIds = { isolatedScreenId };
    WindowDisplayIsolationPolicy::SaveDisplayIsolationSystemConfig(testConfig);

    moveDragController->startDisplayId_ = startScreenId;
    moveDragController->startDisplayGroupId_ = displayGroupId;

    ScreenProperty screenProperty;
    screenProperty.SetDisplayGroupId(displayGroupId);
    screenProperty.SetBounds(RRect({ 0, 0, 300, 200 }, 0.0f, 0.0f));
    ScreenSessionManagerClient::GetInstance().screenSessionMap_[startScreenId] =
        sptr<ScreenSession>::MakeSptr(startScreenId, screenProperty, 0);
    ScreenSessionManagerClient::GetInstance().screenSessionMap_[isolatedScreenId] =
        sptr<ScreenSession>::MakeSptr(isolatedScreenId, screenProperty, 0);

    moveDragController->RefreshGlobalScreenRects();

    EXPECT_EQ(moveDragController->globalScreenRectMap_.count(startScreenId), 1);
    EXPECT_EQ(moveDragController->globalAvailableScreenRectMap_.count(startScreenId), 1);
    EXPECT_EQ(moveDragController->globalScreenRectMap_.count(isolatedScreenId), 0);
    EXPECT_EQ(moveDragController->globalAvailableScreenRectMap_.count(isolatedScreenId), 0);
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
    WindowDisplayIsolationPolicy::SaveDisplayIsolationSystemConfig(originalConfig);
}

/**
 * @tc.name: TestGetScreenAvailableRectWithoutDisplay
 * @tc.desc: Verify missing display falls back to ScreenProperty available area
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestGetScreenAvailableRectWithoutDisplay, TestSize.Level1)
{
    constexpr ScreenId screenId = DISPLAY_ID_INVALID;
    moveDragController->startDisplayGroupId_ = DISPLAY_GROUP_ID_DEFAULT;
    ScreenProperty screenProperty;
    screenProperty.SetDisplayGroupId(DISPLAY_GROUP_ID_DEFAULT);
    screenProperty.SetStartX(10);
    screenProperty.SetStartY(20);
    screenProperty.SetAvailableArea({ 5, 6, 250, 150 });
    ScreenSessionManagerClient::GetInstance().screenSessionMap_[screenId] =
        sptr<ScreenSession>::MakeSptr(screenId, screenProperty, 0);

    auto& foldManager = PcFoldScreenManager::GetInstance();
    const DisplayId originalDisplayId = foldManager.GetDisplayId();
    const SuperFoldStatus originalFoldStatus = foldManager.GetScreenFoldStatus();
    const auto originalDisplayRects = foldManager.GetDisplayRects();
    foldManager.UpdateFoldScreenStatus(screenId, SuperFoldStatus::EXPANDED, {}, {}, {});

    moveDragController->RefreshGlobalScreenRects();

    const WSRect expectedAvailableRect = { 15, 26, 250, 150 };
    EXPECT_EQ(moveDragController->globalAvailableScreenRectMap_[screenId], expectedAvailableRect);

    foldManager.UpdateFoldScreenStatus(originalDisplayId,
                                       originalFoldStatus,
                                       std::get<0>(originalDisplayRects),
                                       std::get<1>(originalDisplayRects),
                                       std::get<2>(originalDisplayRects));
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
}

/**
 * @tc.name: TestGetScreenAvailableRectWithoutExpandedArea
 * @tc.desc: Verify half-folded screen falls back when expanded area is unavailable
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, TestGetScreenAvailableRectWithoutExpandedArea, TestSize.Level1)
{
    constexpr ScreenId screenId = DISPLAY_ID_INVALID;
    moveDragController->startDisplayGroupId_ = DISPLAY_GROUP_ID_DEFAULT;
    ScreenProperty screenProperty;
    screenProperty.SetDisplayGroupId(DISPLAY_GROUP_ID_DEFAULT);
    screenProperty.SetStartX(10);
    screenProperty.SetStartY(20);
    screenProperty.SetAvailableArea({ 5, 6, 250, 150 });
    ScreenSessionManagerClient::GetInstance().screenSessionMap_[screenId] =
        sptr<ScreenSession>::MakeSptr(screenId, screenProperty, 0);

    auto& foldManager = PcFoldScreenManager::GetInstance();
    const DisplayId originalDisplayId = foldManager.GetDisplayId();
    const SuperFoldStatus originalFoldStatus = foldManager.GetScreenFoldStatus();
    const auto originalDisplayRects = foldManager.GetDisplayRects();
    foldManager.UpdateFoldScreenStatus(screenId, SuperFoldStatus::HALF_FOLDED, {}, {}, {});

    moveDragController->RefreshGlobalScreenRects();

    const WSRect expectedAvailableRect = { 15, 26, 250, 150 };
    EXPECT_EQ(moveDragController->globalAvailableScreenRectMap_[screenId], expectedAvailableRect);

    foldManager.UpdateFoldScreenStatus(originalDisplayId,
                                       originalFoldStatus,
                                       std::get<0>(originalDisplayRects),
                                       std::get<1>(originalDisplayRects),
                                       std::get<2>(originalDisplayRects));
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
}

/**
 * @tc.name: GetsScreenRectFromScreenPropertyInGlobalCoordinates
 * @tc.desc: Verify GetScreenRectById returns the screen property bounds in global coordinates
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, GetsScreenRectFromScreenPropertyInGlobalCoordinates, TestSize.Level1)
{
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
    ScreenProperty screenProperty;
    screenProperty.SetStartX(10);
    screenProperty.SetStartY(20);
    screenProperty.SetBounds(RRect({ 0, 0, 300, 200 }, 0.0f, 0.0f));
    ScreenSessionManagerClient::GetInstance().screenSessionMap_[1] =
        sptr<ScreenSession>::MakeSptr(1, screenProperty, 0);

    const WSRect expectedRect = { 10, 20, 300, 200 };
    const WSRect invalidRect = { -1, -1, -1, -1 };
    EXPECT_EQ(moveDragController->GetScreenRectById(1), expectedRect);
    EXPECT_EQ(moveDragController->GetScreenRectById(2), invalidRect);
    ScreenSessionManagerClient::GetInstance().screenSessionMap_.clear();
}

/**
 * @tc.name: ReturnsCachedRectsOnlyForKnownScreens
 * @tc.desc: Verify cached screen rect lookup helpers ignore unknown screen ids
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, ReturnsCachedRectsOnlyForKnownScreens, TestSize.Level1)
{
    moveDragController->globalScreenRectMap_ = {
        { 1, { 0, 0, 100, 100 } },
        { 2, { 100, 0, 100, 100 } }
    };
    moveDragController->globalAvailableScreenRectMap_ = {
        { 1, { 0, 0, 90, 90 } }
    };

    const WSRect expectedScreenRect = { 0, 0, 100, 100 };
    const WSRect expectedAvailableRect = { 0, 0, 90, 90 };
    EXPECT_EQ(moveDragController->GetGlobalScreenRect(1), std::optional<WSRect>(expectedScreenRect));
    EXPECT_EQ(moveDragController->GetGlobalScreenRect(3), std::nullopt);
    EXPECT_EQ(moveDragController->GetGlobalAvailableScreenRect(1), std::optional<WSRect>(expectedAvailableRect));
    EXPECT_EQ(moveDragController->GetGlobalAvailableScreenRect(2), std::nullopt);

    const std::unordered_set<ScreenId> screenIds = { 1, 3, 2 };
    const auto screenRects = moveDragController->GetGlobalScreenRects(screenIds);
    EXPECT_EQ(screenRects.size(), 2);
}

/**
 * @tc.name: FindsOnlyScreensOverlappingTargetRect
 * @tc.desc: Verify GetOverlapScreenIds returns the exact set of overlapped screens
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, FindsOnlyScreensOverlappingTargetRect, TestSize.Level1)
{
    moveDragController->globalScreenRectMap_ = {
        { 1, { 0, 0, 100, 100 } },
        { 2, { 100, 0, 100, 100 } },
        { 3, { 300, 0, 100, 100 } }
    };

    const auto overlapScreenIds = moveDragController->GetOverlapScreenIds({ 80, 10, 40, 40 });

    EXPECT_EQ(overlapScreenIds.size(), 2);
    EXPECT_EQ(overlapScreenIds.count(1), 1);
    EXPECT_EQ(overlapScreenIds.count(2), 1);
    EXPECT_EQ(overlapScreenIds.count(3), 0);
}

/**
 * @tc.name: SkipsAvoidanceWhenAvoidRectIsInvalidOrNoScreenOverlaps
 * @tc.desc: Verify AdjustByAvoidStrategy returns the target rect when avoidance does not apply
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, SkipsAvoidanceWhenAvoidRectIsInvalidOrNoScreenOverlaps, TestSize.Level1)
{
    const WSRect targetRect = { 20, 20, 40, 40 };
    moveDragController->globalScreenRectMap_ = {
        { 1, { 0, 0, 100, 100 } }
    };

    EXPECT_EQ(moveDragController->AdjustByAvoidStrategy(targetRect), targetRect);

    moveDragController->SetMovingAvoidRect({ 10, 10, 20, 20 });
    const WSRect nonOverlappingRect = { 200, 200, 40, 40 };
    EXPECT_EQ(moveDragController->AdjustByAvoidStrategy(nonOverlappingRect), nonOverlappingRect);
}

/**
 * @tc.name: LeavesTargetRectUnchangedWhenSingleScreenAvailableAreaIsMissing
 * @tc.desc: Verify single-screen avoidance falls back when no available rect is cached
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, LeavesTargetRectUnchangedWhenSingleScreenAvailableAreaIsMissing, TestSize.Level1)
{
    moveDragController->SetMovingAvoidRect({ 10, 10, 20, 20 });
    const WSRect targetRect = { 20, 20, 40, 40 };

    EXPECT_EQ(moveDragController->AdjustBySingleScreenAvoidStrategy(targetRect, 1), targetRect);
}

/**
 * @tc.name: SkipsCrossScreenAvoidanceWhenTargetScreenDataIsMissing
 * @tc.desc: Verify cross-screen avoidance falls back without target screen cache
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, SkipsCrossScreenAvoidanceWhenTargetScreenDataIsMissing, TestSize.Level1)
{
    moveDragController->SetMovingAvoidRect({ 10, 10, 20, 20 });
    moveDragController->lastMoveEventPointerDisplayId_ = 2;
    std::unordered_set<ScreenId> overlapScreenIds = { 1, 2 };
    const WSRect targetRect = { 80, 10, 40, 40 };

    EXPECT_EQ(moveDragController->AdjustByCrossScreenAvoidStrategy(targetRect, overlapScreenIds), targetRect);
}

/**
 * @tc.name: KeepsTargetRectWhenCrossScreenUnionCannotFit
 * @tc.desc: Verify cross-screen avoidance treats the avoid rect as invalid when the union is too large
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, KeepsTargetRectWhenCrossScreenUnionCannotFit, TestSize.Level1)
{
    moveDragController->SetMovingAvoidRect({ 70, 10, 40, 20 });
    moveDragController->lastMoveEventPointerDisplayId_ = 2;
    moveDragController->globalScreenRectMap_ = {
        { 1, { 0, 0, 100, 100 } },
        { 2, { 100, 0, 100, 100 } }
    };
    moveDragController->globalAvailableScreenRectMap_ = {
        { 2, { 100, 0, 100, 100 } }
    };
    std::unordered_set<ScreenId> overlapScreenIds = { 1, 2 };
    const WSRect targetRect = { 80, 10, 80, 40 };

    EXPECT_EQ(moveDragController->AdjustByCrossScreenAvoidStrategy(targetRect, overlapScreenIds), targetRect);
}

/**
 * @tc.name: AvoidsOverlappingScreensAccordingToRelativePosition
 * @tc.desc: Verify AvoidOverlappingScreen adjusts along the cross-screen direction
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, AvoidsOverlappingScreensAccordingToRelativePosition, TestSize.Level1)
{
    const WSRect targetRect = { 90, 10, 30, 30 };
    const WSRect screenRightOfOther = { 100, 0, 100, 100 };
    const WSRect screenLeftOfOther = { 0, 0, 100, 100 };
    const WSRect screenBelowOther = { 0, 100, 100, 100 };
    const WSRect expectedFromLeft = { 100, 10, 30, 30 };
    const WSRect expectedFromRight = { 70, 10, 30, 30 };
    const WSRect expectedFromTop = { 90, 100, 30, 30 };
    const WSRect expectedFromBottom = { 90, 10, 30, 30 };
    EXPECT_EQ(moveDragController->AvoidOverlappingScreen(targetRect, screenRightOfOther, screenLeftOfOther),
        expectedFromLeft);
    EXPECT_EQ(moveDragController->AvoidOverlappingScreen(targetRect, screenLeftOfOther, screenRightOfOther),
        expectedFromRight);
    EXPECT_EQ(moveDragController->AvoidOverlappingScreen(targetRect, screenBelowOther, screenLeftOfOther),
        expectedFromTop);
    EXPECT_EQ(moveDragController->AvoidOverlappingScreen(targetRect, screenLeftOfOther, screenBelowOther),
        expectedFromBottom);
}

/**
 * @tc.name: AvoidsEachOverlappingNonTargetScreenInOrder
 * @tc.desc: Verify AvoidOverlappingOtherScreens applies every avoidance adjustment
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, AvoidsEachOverlappingNonTargetScreenInOrder, TestSize.Level1)
{
    const auto adjustedRect = moveDragController->AvoidOverlappingOtherScreens(
        { 80, 10, 40, 40 }, { 100, 0, 100, 100 }, { { 0, 0, 100, 100 }, { 200, 0, 100, 100 } });

    const WSRect expectedRect = { 100, 10, 40, 40 };
    EXPECT_EQ(adjustedRect, expectedRect);
}

/**
 * @tc.name: AdjustsTargetRectOnlyWhenAvoidRectCanFit
 * @tc.desc: Verify AdjustTargetRectByAvoidRect handles inside, overflow, and valid adjustment paths
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, AdjustsTargetRectOnlyWhenAvoidRectCanFit, TestSize.Level1)
{
    moveDragController->SetMovingAvoidRect({ 10, 10, 20, 20 });
    const WSRect availableRect = { 0, 0, 100, 100 };
    const WSRect insideRect = { 20, 20, 40, 40 };
    EXPECT_EQ(moveDragController->AdjustTargetRectByAvoidRect(insideRect, availableRect), insideRect);

    moveDragController->SetMovingAvoidRect({ 70, 10, 40, 20 });
    const WSRect tooLargeRect = { 20, 20, 80, 40 };
    EXPECT_EQ(moveDragController->AdjustTargetRectByAvoidRect(tooLargeRect, availableRect), tooLargeRect);

    moveDragController->SetMovingAvoidRect({ 70, 10, 20, 20 });
    const WSRect overflowRect = { 20, 20, 60, 40 };
    const WSRect adjustedRect = { 10, 20, 60, 40 };
    EXPECT_EQ(moveDragController->AdjustTargetRectByAvoidRect(overflowRect, availableRect), adjustedRect);
}

/**
 * @tc.name: SkipsCrossScreenAvoidanceWhenOnlyOneTargetCacheIsMissing
 * @tc.desc: Verify cross-screen avoidance falls back when either target cache entry is absent
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, SkipsCrossScreenAvoidanceWhenOnlyOneTargetCacheIsMissing, TestSize.Level1)
{
    moveDragController->SetMovingAvoidRect({ 10, 10, 20, 20 });
    moveDragController->lastMoveEventPointerDisplayId_ = 2;
    const WSRect targetRect = { 80, 10, 40, 40 };

    moveDragController->globalScreenRectMap_ = {
        { 2, { 100, 0, 100, 100 } }
    };
    std::unordered_set<ScreenId> overlapScreenIds = { 1, 2 };
    EXPECT_EQ(moveDragController->AdjustByCrossScreenAvoidStrategy(targetRect, overlapScreenIds), targetRect);

    moveDragController->globalScreenRectMap_.clear();
    moveDragController->globalAvailableScreenRectMap_ = {
        { 2, { 100, 0, 100, 100 } }
    };
    overlapScreenIds = { 1, 2 };
    EXPECT_EQ(moveDragController->AdjustByCrossScreenAvoidStrategy(targetRect, overlapScreenIds), targetRect);
}

/**
 * @tc.name: CoversRemainingAvoidOverlappingScreenBranches
 * @tc.desc: Verify no-overlap, overlap-relative, and diagonal avoidance branches
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, CoversRemainingAvoidOverlappingScreenBranches, TestSize.Level1)
{
    auto targetRect = moveDragController->AvoidOverlappingScreen({ 10, 10, 20, 20 },
                                                                 { 0, 0, 100, 100 },
                                                                 { 200, 0, 100, 100 });
    EXPECT_EQ(targetRect, WSRect({ 10, 10, 20, 20 }));

    targetRect = moveDragController->AvoidOverlappingScreen({ 10, 10, 20, 20 },
                                                            { 0, 0, 100, 100 },
                                                            { 0, 0, 100, 100 });
    EXPECT_EQ(targetRect, WSRect({ 10, 10, 20, 20 }));

    targetRect = moveDragController->AvoidOverlappingScreen({ 90, 90, 30, 30 },
                                                            { 100, 100, 100, 100 },
                                                            { 0, 0, 100, 100 });
    EXPECT_EQ(targetRect, WSRect({ 100, 90, 30, 30 }));

    targetRect = moveDragController->AvoidOverlappingScreen({ 90, 90, 30, 30 },
                                                            { 100, -100, 100, 100 },
                                                            { 0, 0, 100, 100 });
    EXPECT_EQ(targetRect, WSRect({ 100, 90, 30, 30 }));

    targetRect = moveDragController->AvoidOverlappingScreen({ 90, 90, 30, 30 },
                                                            { -100, 100, 100, 100 },
                                                            { 0, 0, 100, 100 });
    EXPECT_EQ(targetRect, WSRect({ -30, 90, 30, 30 }));

    targetRect = moveDragController->AvoidOverlappingScreen({ 90, 90, 30, 30 },
                                                            { -100, -100, 100, 100 },
                                                            { 0, 0, 100, 100 });
    EXPECT_EQ(targetRect, WSRect({ -30, 90, 30, 30 }));
}

/**
 * @tc.name: AdjustsTargetRectForEachOverflowDirection
 * @tc.desc: Verify avoid rect overflow on the left, top, and bottom produces the expected offsets
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, AdjustsTargetRectForEachOverflowDirection, TestSize.Level1)
{
    const WSRect availableRect = { 0, 0, 100, 100 };

    moveDragController->SetMovingAvoidRect({ -10, 10, 20, 20 });
    EXPECT_EQ(moveDragController->AdjustTargetRectByAvoidRect({ 20, 20, 60, 40 }, availableRect),
        WSRect({ 20, 20, 60, 40 }));

    moveDragController->SetMovingAvoidRect({ 10, -10, 20, 20 });
    EXPECT_EQ(moveDragController->AdjustTargetRectByAvoidRect({ 20, 20, 60, 40 }, availableRect),
        WSRect({ 20, 20, 60, 40 }));

    moveDragController->SetMovingAvoidRect({ 10, 70, 20, 20 });
    EXPECT_EQ(moveDragController->AdjustTargetRectByAvoidRect({ 20, 20, 60, 40 }, availableRect),
        WSRect({ 20, 10, 60, 40 }));
}

/**
 * @tc.name: AvoidingNoOtherScreensLeavesTargetRectUnchanged
 * @tc.desc: Verify AvoidOverlappingOtherScreens returns the original rect when the list is empty
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, AvoidingNoOtherScreensLeavesTargetRectUnchanged, TestSize.Level1)
{
    const WSRect targetRect = { 10, 10, 20, 20 };
    EXPECT_EQ(moveDragController->AvoidOverlappingOtherScreens(targetRect, { 0, 0, 100, 100 }, {}), targetRect);
}

/**
 * @tc.name: MoveDragInterruptedWithoutReset01
 * @tc.desc: MoveDragInterrupted with resetPosition=false should clear move flag and keep current position
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, MoveDragInterruptedWithoutReset01, TestSize.Level1)
{
    moveDragController->hasPointDown_ = true;
    moveDragController->SetStartMoveFlag(true);
    ASSERT_TRUE(moveDragController->GetStartMoveFlag());
 
    moveDragController->MoveDragInterrupted(false);
    EXPECT_FALSE(moveDragController->GetStartMoveFlag());
    EXPECT_FALSE(moveDragController->hasPointDown_);
}
 
/**
 * @tc.name: MoveDragInterruptedWithoutReset02
 * @tc.desc: MoveDragInterrupted with resetPosition=false should clear drag flag
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, MoveDragInterruptedWithoutReset02, TestSize.Level1)
{
    moveDragController->SetStartDragFlag(true);
    ASSERT_TRUE(moveDragController->GetStartDragFlag());
 
    moveDragController->MoveDragInterrupted(false);
    EXPECT_FALSE(moveDragController->GetStartDragFlag());
}
 
/**
 * @tc.name: MoveDragInterruptedWithoutReset03
 * @tc.desc: MoveDragInterrupted with resetPosition=false should not reset to original rect
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, MoveDragInterruptedWithoutReset03, TestSize.Level1)
{
    WSRect originalRect = { 100, 100, 200, 200 };
    moveDragController->moveDragProperty_.originalRect_ = originalRect;
 
    moveDragController->hasPointDown_ = true;
    moveDragController->SetStartMoveFlag(true);
 
    moveDragController->MoveDragInterrupted(false);
    // resetPosition=false should not change targetRect to originalRect
    WSRect targetRect = moveDragController->GetTargetRect(
        MoveDragController::TargetRectCoordinate::RELATED_TO_START_DISPLAY);
    EXPECT_NE(targetRect.posX_, originalRect.posX_);
}
 
/**
 * @tc.name: MoveDragInterruptedWithReset01
 * @tc.desc: MoveDragInterrupted with resetPosition=true should reset to original rect
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, MoveDragInterruptedWithReset01, TestSize.Level1)
{
    WSRect originalRect = { 100, 100, 200, 200 };
    moveDragController->moveDragProperty_.originalRect_ = originalRect;
 
    moveDragController->hasPointDown_ = true;
    moveDragController->SetStartMoveFlag(true);
 
    moveDragController->MoveDragInterrupted(true);
    // resetPosition=true should reset targetRect to originalRect
    WSRect targetRect = moveDragController->GetTargetRect(
        MoveDragController::TargetRectCoordinate::RELATED_TO_START_DISPLAY);
    EXPECT_EQ(targetRect.posX_, originalRect.posX_);
    EXPECT_EQ(targetRect.posY_, originalRect.posY_);
}

/**
 * @tc.name: GetIsDpiForceScale01
 * @tc.desc: Test GetIsDpiForceScale returns session value via CallSceneSession
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, GetIsDpiForceScale01, TestSize.Level1)
{
    ASSERT_NE(session_, nullptr);
    ASSERT_NE(moveDragController, nullptr);
    // default: session not enabled -> false
    session_->SetIsDpiForceScale(false);
    EXPECT_FALSE(moveDragController->GetIsDpiForceScale());

    session_->SetIsDpiForceScale(true);
    EXPECT_TRUE(moveDragController->GetIsDpiForceScale());
}

/**
 * @tc.name: GetDpiForceScale01
 * @tc.desc: Test GetDpiForceScale returns session value via CallSceneSession
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, GetDpiForceScale01, TestSize.Level1)
{
    ASSERT_NE(session_, nullptr);
    ASSERT_NE(moveDragController, nullptr);
    // default 1.0f
    session_->SetDpiForceScale(1.0f);
    EXPECT_FLOAT_EQ(moveDragController->GetDpiForceScale(), 1.0f);

    session_->SetDpiForceScale(1.5f);
    EXPECT_FLOAT_EQ(moveDragController->GetDpiForceScale(), 1.5f);
}

/**
 * @tc.name: CalcFirstOriginalRectPosDpiForceScale
 * @tc.desc: Test CalcFirstOriginalRectPos early returns when DpiForceScale enabled
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, CalcFirstOriginalRectPosDpiForceScale, TestSize.Level1)
{
    ASSERT_NE(session_, nullptr);
    ASSERT_NE(moveDragController, nullptr);
    moveDragController->InitMoveDragProperty();
    moveDragController->winType_ = WindowType::WINDOW_TYPE_FLOAT;
    moveDragController->moveDragProperty_.scaleX_ = 2.0;
    moveDragController->moveDragProperty_.scaleY_ = 2.0;
    moveDragController->parentRect_ = { 10, 20, 30, 40 };
    WSRect windowRect = { 50, 60, 70, 80 };

    // enable DpiForceScale -> early return original rect unchanged
    session_->SetIsDpiForceScale(true);
    WSRect res = moveDragController->CalcFirstOriginalRectPos(windowRect);
    EXPECT_EQ(res.posX_, windowRect.posX_);
    EXPECT_EQ(res.posY_, windowRect.posY_);
    EXPECT_EQ(res.width_, windowRect.width_);
    EXPECT_EQ(res.height_, windowRect.height_);

    // disable DpiForceScale -> normal scaling path applies
    session_->SetIsDpiForceScale(false);
    res = moveDragController->CalcFirstOriginalRectPos(windowRect);
    EXPECT_EQ(windowRect.posX_ / moveDragController->moveDragProperty_.scaleX_, res.posX_);
}

/**
 * @tc.name: CalcFreeformTargetRectDpiForceScale
 * @tc.desc: Test CalcFreeformTargetRect divides tranX/tranY by dpiForceScale when enabled
 * @tc.type: FUNC
 */
HWTEST_F(MoveDragControllerTest, CalcFreeformTargetRectDpiForceScale, TestSize.Level1)
{
    ASSERT_NE(session_, nullptr);
    ASSERT_NE(moveDragController, nullptr);
    AreaType type = AreaType::RIGHT;
    WSRect originalRect = { 100, 100, 1000, 1000 };
    int32_t tranX = 30;
    int32_t tranY = 60;

    session_->SetIsDpiForceScale(true);
    session_->SetDpiForceScale(2.0f);
    moveDragController->isAdaptToDragScale_ = true; // skip FixTranslateByLimits to keep inputs intact
    // RIGHT area: posX += tranX; BOTTOM area: posY += tranY
    auto rect = moveDragController->CalcFreeformTargetRect(type, tranX, tranY, originalRect);
    // Verify posX was adjusted by scaled tranX (RIGHT type adds to posX)
    EXPECT_EQ(rect.width_, 1000 + static_cast<int32_t>(tranX / 2.0f));

    // disable -> no scaling applied
    session_->SetIsDpiForceScale(false);
    rect = moveDragController->CalcFreeformTargetRect(type, tranX, tranY, originalRect);
    EXPECT_EQ(rect.width_, 1000 + tranX);
}
} // namespace
} // namespace Rosen
} // namespace OHOS
