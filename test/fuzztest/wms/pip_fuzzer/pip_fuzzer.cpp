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

#include "marshalling_helper.h"
#include <memory>
#include <new>
#include <securec.h>
#include <iremote_broker.h>
#include "ability_context.h"
#include "ability_context_impl.h"
#include "pip_fuzzer.h"
#include "picture_in_picture_controller.h"
#include "picture_in_picture_manager.h"
#include "picture_in_picture_option.h"

using namespace OHOS::Rosen;

namespace OHOS {
namespace {
constexpr size_t DATA_MIN_SIZE = 2;
}

template<class T>
size_t GetObject(T& object, const uint8_t* data, size_t size)
{
    size_t objectSize = sizeof(object);
    if (objectSize > size) {
        return 0;
    }
    return memcpy_s(&object, objectSize, data, objectSize) == EOK ? objectSize : 0;
}

namespace {
constexpr uint32_t DEFAULT_PIP_TEMPLATE = static_cast<uint32_t>(PiPTemplateType::VIDEO_PLAY);
constexpr int32_t FUZZ_INVALID_HANDLE_ID = -1;
constexpr int32_t FUZZ_ZERO_SIZE = 0;
constexpr int32_t FUZZ_NEGATIVE_SIZE = -1;
constexpr int32_t FUZZ_SMALL_CONTENT_SIZE = 10;
constexpr int32_t FUZZ_CONTENT_WIDTH = 320;
constexpr int32_t FUZZ_CONTENT_HEIGHT = 180;
constexpr double FUZZ_PIP_SCALE = 1.0;

constexpr uint32_t FUZZ_ID_OFFSET_ONE = 1;
constexpr uint32_t FUZZ_ID_OFFSET_TWO = 2;
constexpr uint32_t FUZZ_ID_OFFSET_FOUR = 4;
constexpr uint32_t FUZZ_ID_OFFSET_FIVE = 5;
constexpr uint32_t FUZZ_ID_OFFSET_HUNDRED = 100;

constexpr uint32_t FUZZ_MAIN_WINDOW_ID_FIRST = 9101;
constexpr uint32_t FUZZ_MAIN_WINDOW_ID_SECOND = 9102;
constexpr uint32_t FUZZ_MAIN_WINDOW_ID_UNKNOWN = 9103;
constexpr uint32_t FUZZ_MAIN_WINDOW_ID_CALL = 9104;
constexpr uint32_t FUZZ_MAIN_WINDOW_ID_ABSENT = 9999;
constexpr uint32_t FUZZ_REUSE_MAIN_WINDOW_ID = 8001;

constexpr int32_t FUZZ_HANDLE_ID_DUPLICATE = 10;
constexpr int32_t FUZZ_HANDLE_ID_FIRST = 11;
constexpr int32_t FUZZ_HANDLE_ID_SECOND = 12;
constexpr int32_t FUZZ_HANDLE_ID_PLAY = 13;
constexpr int32_t FUZZ_HANDLE_ID_CALL = 14;
constexpr int32_t FUZZ_HANDLE_ID_UNKNOWN = 15;
constexpr int32_t FUZZ_HANDLE_ID_WRONG = 99;

constexpr int64_t FUZZ_START_TIMESTAMP_OLD = 10;
constexpr int64_t FUZZ_START_TIMESTAMP_NEW = 20;
constexpr int64_t FUZZ_START_TIMESTAMP_SEED = 1;

constexpr uint32_t FUZZ_GROUP_ID_PLAY = 1;
constexpr uint32_t FUZZ_GROUP_ID_CALL = 2;
constexpr uint32_t FUZZ_GROUP_MAX_COUNT = 5;
constexpr uint32_t FUZZ_GROUP_MAX_COUNT_ONE = 1;
constexpr uint32_t FUZZ_GROUP_MAX_COUNT_ZERO = 0;

const std::string FUZZ_WINDOW_NAME = "fuzz";
const std::string FUZZ_CONTENT_LISTENER_TYPE = "stateChange";
const std::string FUZZ_NAVIGATION_ID = "fuzz_nav";
const std::string FUZZ_ACTION_CLOSE = "close";
const std::string FUZZ_ACTION_UNKNOWN = "unknown_action";

class FuzzPictureInPictureController : public PictureInPictureController {
public:
    FuzzPictureInPictureController(sptr<PipOption> pipOption, sptr<Window> mainWindow, uint32_t mainWindowId)
        : PictureInPictureController(pipOption, mainWindow, mainWindowId, nullptr) {}
    void FuzzSetControllerState(PiPWindowState state) { curState_ = state; }
    void FuzzSetStartTimestamp(int64_t timestamp) { startTimestamp_ = timestamp; }
};

sptr<PipOption> CreateFuzzPipOption(uint32_t templateType, bool typeNodeEnabled,
    std::weak_ptr<AbilityRuntime::Context>* weakContext)
{
    sptr<PipOption> option = new (std::nothrow) PipOption();
    if (option == nullptr) {
        return nullptr;
    }
    option->SetContext(weakContext == nullptr ? nullptr : static_cast<void*>(weakContext));
    option->SetPipTemplate(templateType);
    option->SetContentSize(FUZZ_CONTENT_WIDTH, FUZZ_CONTENT_HEIGHT);
    option->SetTypeNodeEnabled(typeNodeEnabled);
    option->SetHandleId(FUZZ_INVALID_HANDLE_ID);
    return option;
}

void FuzzPipControllerNullOption(uint32_t windowId, const sptr<Window>& mainWindow)
{
    sptr<FuzzPictureInPictureController> controller =
        new (std::nothrow) FuzzPictureInPictureController(nullptr, mainWindow, windowId);
    if (controller == nullptr) {
        return;
    }
    controller->StartPictureInPicture(StartPipType::USER_START);
    controller->UpdateContentSize(FUZZ_SMALL_CONTENT_SIZE, FUZZ_SMALL_CONTENT_SIZE);
    controller->SetAutoStartEnabled(true);
    controller->UpdateContentNodeRef(nullptr);
    controller->RegisterPipContentListenerWithType(FUZZ_CONTENT_LISTENER_TYPE, nullptr);
    controller->UnRegisterPipContentListenerWithType(FUZZ_CONTENT_LISTENER_TYPE);
    controller->GetPipContentCallbackRef(FUZZ_CONTENT_LISTENER_TYPE);
    controller->IsTypeNodeEnabled();
    controller->GetPiPNavigationId();
    controller->GetCustomNodeController();
    controller->GetTypeNode();
}

void FuzzPipControllerNullWindow(uint32_t windowId)
{
    sptr<PipOption> option = CreateFuzzPipOption(DEFAULT_PIP_TEMPLATE, false, nullptr);
    sptr<FuzzPictureInPictureController> controller =
        new (std::nothrow) FuzzPictureInPictureController(option, nullptr, windowId);
    if (controller == nullptr) {
        return;
    }
    controller->SetAutoStartEnabled(true);
    controller->UpdateContentSize(FUZZ_CONTENT_WIDTH, FUZZ_CONTENT_HEIGHT);
    controller->StartPictureInPicture(StartPipType::USER_START);
}

void FuzzPipControllerNoContext(uint32_t windowId, const sptr<Window>& mainWindow)
{
    sptr<PipOption> option = CreateFuzzPipOption(DEFAULT_PIP_TEMPLATE, false, nullptr);
    sptr<FuzzPictureInPictureController> controller =
        new (std::nothrow) FuzzPictureInPictureController(option, mainWindow, windowId);
    if (controller == nullptr) {
        return;
    }
    controller->StartPictureInPicture(StartPipType::USER_START);
    controller->UpdateContentSize(FUZZ_ZERO_SIZE, FUZZ_ZERO_SIZE);
    controller->UpdateContentSize(FUZZ_NEGATIVE_SIZE, FUZZ_CONTENT_HEIGHT);
    controller->UpdateContentSize(FUZZ_CONTENT_WIDTH, FUZZ_CONTENT_HEIGHT);
    controller->SetAutoStartEnabled(true);
    controller->SetAutoStartEnabled(false);
    bool autoStartEnabled = false;
    controller->IsAutoStartEnabled(autoStartEnabled);
    controller->PrepareSource();
    controller->UpdateContentNodeRef(nullptr);
    controller->SetXComponentController(nullptr);
    controller->RestorePictureInPictureWindow();
    controller->RegisterPipContentListenerWithType(FUZZ_CONTENT_LISTENER_TYPE, nullptr);
    controller->UnRegisterPipContentListenerWithType(FUZZ_CONTENT_LISTENER_TYPE);
    controller->GetPipContentCallbackRef(FUZZ_CONTENT_LISTENER_TYPE);
    controller->LocateSource();
}

void FuzzPipControllerState(uint32_t windowId, const sptr<Window>& mainWindow,
    std::weak_ptr<AbilityRuntime::Context>& weakContext)
{
    sptr<PipOption> option = CreateFuzzPipOption(DEFAULT_PIP_TEMPLATE, false, &weakContext);
    sptr<FuzzPictureInPictureController> controller =
        new (std::nothrow) FuzzPictureInPictureController(option, mainWindow, windowId);
    if (controller == nullptr) {
        return;
    }
    controller->StartPictureInPicture(StartPipType::USER_START);
    controller->FuzzSetControllerState(PiPWindowState::STATE_STARTING);
    controller->StartPictureInPicture(StartPipType::USER_START);
    controller->FuzzSetControllerState(PiPWindowState::STATE_STARTED);
    controller->StartPictureInPicture(StartPipType::USER_START);
    controller->FuzzSetControllerState(PiPWindowState::STATE_UNDEFINED);
    controller->FuzzSetControllerState(PiPWindowState::STATE_STARTED);
    controller->UpdateContentSize(FUZZ_CONTENT_WIDTH, FUZZ_CONTENT_HEIGHT);
    sptr<Window> pipWindow = new (std::nothrow) Window();
    if (pipWindow == nullptr) {
        return;
    }
    controller->SetPipWindow(pipWindow);
    controller->UpdateContentSize(FUZZ_CONTENT_WIDTH, FUZZ_CONTENT_HEIGHT);
    controller->LocateSource();
    controller->SetPipWindow(nullptr);
    controller->SetXComponentController(nullptr);
    controller->SetPipWindow(pipWindow);
    controller->SetXComponentController(nullptr);
    controller->SetPipWindow(nullptr);
}

void FuzzPipControllerTypeNode(uint32_t windowId, const sptr<Window>& mainWindow,
    std::weak_ptr<AbilityRuntime::Context>& weakContext)
{
    sptr<PipOption> option = CreateFuzzPipOption(DEFAULT_PIP_TEMPLATE, true, &weakContext);
    sptr<FuzzPictureInPictureController> controller =
        new (std::nothrow) FuzzPictureInPictureController(option, mainWindow, windowId);
    if (controller == nullptr) {
        return;
    }
    controller->StartPictureInPicture(StartPipType::USER_START);
    controller->StartPictureInPicture(StartPipType::AUTO_START);
    controller->UpdateContentNodeRef(nullptr);
    controller->SetXComponentController(nullptr);
    controller->FuzzSetControllerState(PiPWindowState::STATE_STARTED);
    if (controller->GetPipWindow() == nullptr) {
        sptr<Window> pipWindow = new (std::nothrow) Window();
        if (pipWindow == nullptr) {
            return;
        }
        controller->SetPipWindow(pipWindow);
    }
    controller->UpdateContentSize(FUZZ_CONTENT_WIDTH, FUZZ_CONTENT_HEIGHT);
    controller->PrepareSource();
    controller->LocateSource();
    controller->DestroyPictureInPictureWindow();
}

void FuzzPipControllerNavigation(uint32_t windowId, const sptr<Window>& mainWindow,
    std::weak_ptr<AbilityRuntime::Context>& weakContext)
{
    sptr<PipOption> option = CreateFuzzPipOption(DEFAULT_PIP_TEMPLATE, false, &weakContext);
    if (option != nullptr) {
        option->SetNavigationId(FUZZ_NAVIGATION_ID);
    }
    sptr<FuzzPictureInPictureController> controller =
        new (std::nothrow) FuzzPictureInPictureController(option, mainWindow, windowId);
    if (controller == nullptr) {
        return;
    }
    controller->SetAutoStartEnabled(true);
    controller->SetIsAutoStartEnabled(true);
    controller->UpdateContentNodeRef(nullptr);
    controller->StartPictureInPicture(StartPipType::USER_START);
}

void FuzzPipManagerEmptyMap(uint32_t seedId)
{
    PictureInPictureManager::IsSupportPiP();
    PictureInPictureManager::GetPipEnabled();
    PictureInPictureManager::ShouldAbortPipStart();
    PictureInPictureManager::HasActiveController();
    PictureInPictureManager::GetCurrentWindow();
    PictureInPictureManager::GetPipControllerInfo(seedId);
    PictureInPictureManager::RemovePipControllerInfo(seedId);
    PictureInPictureManager::IsAttachedToSameWindow(seedId);
    PictureInPictureManager::GetCurrentWindowByMainWindowId(seedId);
    PictureInPictureManager::PutPipControllerInfo(INVALID_WINDOW_ID, nullptr);
    PictureInPictureManager::GetCurrentWindow();
    PictureInPictureManager::GetCurrentWindowByMainWindowId(seedId);
    PictureInPictureManager::GetCurrentWindowByMainWindowId(INVALID_WINDOW_ID);
    PictureInPictureManager::IsAttachedToSameWindow(INVALID_WINDOW_ID);
    PictureInPictureManager::HasActiveController();
    PictureInPictureManager::ShouldAbortPipStart();
    PictureInPictureManager::RemovePipControllerInfo(INVALID_WINDOW_ID);
}

void FuzzPipManagerControllerMap(uint32_t seedId, const sptr<Window>& mainWindow,
    std::weak_ptr<AbilityRuntime::Context>& weakContext)
{
    sptr<PipOption> option = CreateFuzzPipOption(DEFAULT_PIP_TEMPLATE, false, &weakContext);
    sptr<FuzzPictureInPictureController> activeController =
        new (std::nothrow) FuzzPictureInPictureController(option, mainWindow, seedId);
    sptr<FuzzPictureInPictureController> inactiveController =
        new (std::nothrow) FuzzPictureInPictureController(option, mainWindow, seedId + FUZZ_ID_OFFSET_ONE);
    if (activeController == nullptr || inactiveController == nullptr) {
        return;
    }
    activeController->FuzzSetControllerState(PiPWindowState::STATE_STARTING);
    activeController->FuzzSetStartTimestamp(FUZZ_START_TIMESTAMP_NEW);
    inactiveController->FuzzSetControllerState(PiPWindowState::STATE_STOPPED);
    PictureInPictureManager::PutPipControllerInfo(seedId, activeController);
    PictureInPictureManager::PutPipControllerInfo(seedId, activeController);
    PictureInPictureManager::PutPipControllerInfo(seedId + FUZZ_ID_OFFSET_ONE, inactiveController);
    PictureInPictureManager::ShouldAbortPipStart();
    PictureInPictureManager::HasActiveController();
    PictureInPictureManager::IsActiveController(activeController);
    PictureInPictureManager::IsActiveController(inactiveController);
    PictureInPictureManager::IsActiveController(nullptr);
    PictureInPictureManager::IsAttachedToSameWindow(seedId);
    PictureInPictureManager::IsAttachedToSameWindow(seedId + FUZZ_ID_OFFSET_HUNDRED);
    PictureInPictureManager::GetCurrentWindowByMainWindowId(seedId);
    PictureInPictureManager::GetCurrentWindow();
    PiPWindowState preState = PiPWindowState::STATE_UNDEFINED;
    PictureInPictureManager::GetSameGroupWindowByMainWindowId(seedId, PiPTemplateType::VIDEO_PLAY, preState);
    PictureInPictureManager::GetSameGroupWindowByMainWindowId(seedId, PiPTemplateType::END, preState);
    sptr<FuzzPictureInPictureController> olderController =
        new (std::nothrow) FuzzPictureInPictureController(option, mainWindow, seedId);
    if (olderController == nullptr) {
        PictureInPictureManager::RemovePipControllerInfo(seedId + FUZZ_ID_OFFSET_ONE);
        PictureInPictureManager::RemovePipControllerInfo(seedId);
        return;
    }
    olderController->FuzzSetControllerState(PiPWindowState::STATE_STARTED);
    olderController->FuzzSetStartTimestamp(FUZZ_START_TIMESTAMP_OLD);
    PictureInPictureManager::PutPipControllerInfo(seedId + FUZZ_ID_OFFSET_TWO, olderController);
    PictureInPictureManager::GetSameGroupWindowByMainWindowId(seedId, PiPTemplateType::VIDEO_PLAY, preState);
    PictureInPictureManager::RemovePipControllerInfo(seedId + FUZZ_ID_OFFSET_TWO);
    PictureInPictureManager::RemovePipControllerInfo(seedId + FUZZ_ID_OFFSET_ONE);
    PictureInPictureManager::RemovePipControllerInfo(seedId);
}

void FuzzPipManagerUnregisteredActions(uint32_t seedId)
{
    const uint32_t unregisteredId = seedId + FUZZ_ID_OFFSET_HUNDRED;
    PictureInPictureManager::DoPreRestore(unregisteredId);
    PictureInPictureManager::DoRestore(unregisteredId);
    PictureInPictureManager::DoPrepareSource(unregisteredId);
    PictureInPictureManager::DoLocateSource(unregisteredId);
    PictureInPictureManager::DoActionEvent(unregisteredId, FUZZ_ACTION_CLOSE, FUZZ_ZERO_SIZE);
    PictureInPictureManager::DoActionEvent(unregisteredId, FUZZ_ACTION_UNKNOWN, FUZZ_ZERO_SIZE);
    PictureInPictureManager::DoClose(unregisteredId, true, true);
    PictureInPictureManager::DoCloseWithReason(unregisteredId, false, false, PiPStateChangeReason::OTHER);
    PictureInPictureManager::DoControlEvent(unregisteredId, PiPControlType::VIDEO_PLAY_PAUSE,
        PiPControlStatus::PAUSE);
    PictureInPictureManager::DoDestroy(unregisteredId);
    PictureInPictureManager::DoCloseByMainWindowId(unregisteredId);
}

void FuzzPipManagerActions(uint32_t seedId, const sptr<Window>& mainWindow,
    std::weak_ptr<AbilityRuntime::Context>& weakContext)
{
    sptr<PipOption> option = CreateFuzzPipOption(DEFAULT_PIP_TEMPLATE, false, &weakContext);
    sptr<FuzzPictureInPictureController> controller =
        new (std::nothrow) FuzzPictureInPictureController(option, mainWindow, seedId);
    if (controller == nullptr) {
        return;
    }
    controller->FuzzSetControllerState(PiPWindowState::STATE_STARTING);
    PictureInPictureManager::PutPipControllerInfo(seedId, controller);
    PictureInPictureManager::DoPreRestore(seedId);
    PictureInPictureManager::DoRestore(seedId);
    PictureInPictureManager::DoPrepareSource(seedId);
    PictureInPictureManager::DoLocateSource(seedId);
    PictureInPictureManager::DoActiveStatusChangeEvent(seedId, true);
    PictureInPictureManager::PipSizeChange(seedId, FUZZ_CONTENT_WIDTH, FUZZ_CONTENT_HEIGHT, FUZZ_PIP_SCALE);
    PictureInPictureManager::DoControlEvent(seedId, PiPControlType::VIDEO_PLAY_PAUSE,
        PiPControlStatus::PLAY);
    PictureInPictureManager::DoActionEvent(seedId, FUZZ_ACTION_UNKNOWN, FUZZ_ZERO_SIZE);
    PictureInPictureManager::DoActionCloseByRequest(seedId);
    PictureInPictureManager::DoActionCloseByPanel(seedId);
    PictureInPictureManager::DoActionCloseByDumpster(seedId);
    PictureInPictureManager::DoActionClose(seedId);
    PictureInPictureManager::DoDestroy(seedId);
    PictureInPictureManager::DoCloseByMainWindowId(seedId);
    PictureInPictureManager::RemovePipControllerInfo(seedId);
    FuzzPipManagerUnregisteredActions(seedId);
}

void FuzzPipManagerAutoStartDuplicate(const sptr<Window>& mainWindow,
    std::weak_ptr<AbilityRuntime::Context>& weakContext)
{
    sptr<PipOption> option = CreateFuzzPipOption(DEFAULT_PIP_TEMPLATE, false, &weakContext);
    sptr<FuzzPictureInPictureController> controller =
        new (std::nothrow) FuzzPictureInPictureController(option, mainWindow, FUZZ_MAIN_WINDOW_ID_FIRST);
    if (controller == nullptr) {
        return;
    }
    PiPMultiConfig looseConfig;
    looseConfig.groups = { { FUZZ_GROUP_ID_PLAY, { PiPTemplateType::VIDEO_PLAY }, FUZZ_GROUP_MAX_COUNT } };
    PictureInPictureManager::SetMultiPipConfig(looseConfig, WindowType::WINDOW_TYPE_APP_MAIN_WINDOW,
        FUZZ_WINDOW_NAME);
    PictureInPictureManager::AttachAutoStartController(FUZZ_HANDLE_ID_DUPLICATE, nullptr);
    controller->SetHandleId(FUZZ_HANDLE_ID_DUPLICATE);
    PictureInPictureManager::AttachAutoStartController(FUZZ_HANDLE_ID_DUPLICATE, controller);
    PictureInPictureManager::AttachAutoStartController(FUZZ_HANDLE_ID_DUPLICATE, controller);
    PictureInPictureManager::IsAutoStartControllerMapEmpty();
    PictureInPictureManager::AutoStartPipWindow(FUZZ_MAIN_WINDOW_ID_FIRST);
    PictureInPictureManager::DetachAutoStartController(FUZZ_HANDLE_ID_WRONG, controller);
    PictureInPictureManager::DetachAutoStartController(FUZZ_HANDLE_ID_DUPLICATE, controller);
}

void FuzzPipManagerAutoStartEvict(const sptr<Window>& mainWindow,
    std::weak_ptr<AbilityRuntime::Context>& weakContext)
{
    sptr<PipOption> option = CreateFuzzPipOption(DEFAULT_PIP_TEMPLATE, false, &weakContext);
    sptr<PipOption> navOption = CreateFuzzPipOption(DEFAULT_PIP_TEMPLATE, false, &weakContext);
    if (navOption != nullptr) {
        navOption->SetNavigationId(FUZZ_NAVIGATION_ID);
    }
    sptr<FuzzPictureInPictureController> first =
        new (std::nothrow) FuzzPictureInPictureController(option, mainWindow, FUZZ_MAIN_WINDOW_ID_FIRST);
    sptr<FuzzPictureInPictureController> second =
        new (std::nothrow) FuzzPictureInPictureController(navOption, mainWindow, FUZZ_MAIN_WINDOW_ID_SECOND);
    if (first == nullptr || second == nullptr) {
        return;
    }
    first->SetHandleId(FUZZ_HANDLE_ID_FIRST);
    second->SetHandleId(FUZZ_HANDLE_ID_SECOND);
    PiPMultiConfig tightConfig;
    tightConfig.groups = { { FUZZ_GROUP_ID_PLAY,
        { PiPTemplateType::VIDEO_PLAY, PiPTemplateType::VIDEO_CALL }, FUZZ_GROUP_MAX_COUNT_ONE } };
    PictureInPictureManager::SetMultiPipConfig(tightConfig, WindowType::WINDOW_TYPE_APP_MAIN_WINDOW,
        FUZZ_WINDOW_NAME);
    PictureInPictureManager::AttachAutoStartController(FUZZ_HANDLE_ID_FIRST, first);
    PictureInPictureManager::AttachAutoStartController(FUZZ_HANDLE_ID_SECOND, second);
    PictureInPictureManager::AutoStartPipWindow(FUZZ_MAIN_WINDOW_ID_SECOND);
    PictureInPictureManager::DetachAutoStartController(FUZZ_HANDLE_ID_SECOND, second);
}

void FuzzPipManagerAutoStartGroups(const sptr<Window>& mainWindow,
    std::weak_ptr<AbilityRuntime::Context>& weakContext)
{
    sptr<PipOption> playOption = CreateFuzzPipOption(DEFAULT_PIP_TEMPLATE, false, &weakContext);
    sptr<PipOption> callOption = CreateFuzzPipOption(static_cast<uint32_t>(PiPTemplateType::VIDEO_CALL),
        false, &weakContext);
    sptr<PipOption> unknownOption = CreateFuzzPipOption(static_cast<uint32_t>(PiPTemplateType::END),
        false, &weakContext);
    sptr<FuzzPictureInPictureController> playController =
        new (std::nothrow) FuzzPictureInPictureController(playOption, mainWindow, FUZZ_MAIN_WINDOW_ID_FIRST);
    sptr<FuzzPictureInPictureController> callController =
        new (std::nothrow) FuzzPictureInPictureController(callOption, mainWindow, FUZZ_MAIN_WINDOW_ID_CALL);
    sptr<FuzzPictureInPictureController> unknownController =
        new (std::nothrow) FuzzPictureInPictureController(unknownOption, mainWindow, FUZZ_MAIN_WINDOW_ID_UNKNOWN);
    if (playController == nullptr || callController == nullptr || unknownController == nullptr) {
        return;
    }
    playController->SetHandleId(FUZZ_HANDLE_ID_PLAY);
    callController->SetHandleId(FUZZ_HANDLE_ID_CALL);
    unknownController->SetHandleId(FUZZ_HANDLE_ID_UNKNOWN);
    PiPMultiConfig multiGroupConfig;
    multiGroupConfig.groups = { { FUZZ_GROUP_ID_PLAY, { PiPTemplateType::VIDEO_PLAY }, FUZZ_GROUP_MAX_COUNT },
        { FUZZ_GROUP_ID_CALL, { PiPTemplateType::VIDEO_CALL }, FUZZ_GROUP_MAX_COUNT } };
    PictureInPictureManager::SetMultiPipConfig(multiGroupConfig, WindowType::WINDOW_TYPE_APP_MAIN_WINDOW,
        FUZZ_WINDOW_NAME);
    PictureInPictureManager::AttachAutoStartController(FUZZ_HANDLE_ID_PLAY, playController);
    PictureInPictureManager::AttachAutoStartController(FUZZ_HANDLE_ID_CALL, callController);
    PictureInPictureManager::DetachAutoStartController(FUZZ_HANDLE_ID_PLAY, playController);
    PictureInPictureManager::DetachAutoStartController(FUZZ_HANDLE_ID_CALL, callController);
    PictureInPictureManager::AttachAutoStartController(FUZZ_HANDLE_ID_UNKNOWN, unknownController);
    PictureInPictureManager::DetachAutoStartController(FUZZ_HANDLE_ID_UNKNOWN, unknownController);
    PictureInPictureManager::AutoStartPipWindow(FUZZ_MAIN_WINDOW_ID_ABSENT);
}

void FuzzPipManagerConfig(uint32_t seedId, const sptr<Window>& mainWindow,
    std::weak_ptr<AbilityRuntime::Context>& weakContext)
{
    sptr<PipOption> option = CreateFuzzPipOption(DEFAULT_PIP_TEMPLATE, false, &weakContext);
    sptr<PipOption> unknownOption = CreateFuzzPipOption(static_cast<uint32_t>(PiPTemplateType::END),
        false, &weakContext);
    sptr<FuzzPictureInPictureController> controller =
        new (std::nothrow) FuzzPictureInPictureController(option, mainWindow, seedId + FUZZ_ID_OFFSET_FOUR);
    sptr<FuzzPictureInPictureController> unknownController =
        new (std::nothrow) FuzzPictureInPictureController(unknownOption, mainWindow, seedId + FUZZ_ID_OFFSET_FIVE);
    if (controller == nullptr || unknownController == nullptr) {
        return;
    }
    PictureInPictureManager::PutPipControllerInfo(seedId + FUZZ_ID_OFFSET_FOUR, controller);
    PictureInPictureManager::PutPipControllerInfo(seedId + FUZZ_ID_OFFSET_FIVE, unknownController);
    PictureInPictureManager::RemovePipControllerInfo(seedId + FUZZ_ID_OFFSET_FIVE);
    PiPMultiConfig multiGroupConfig;
    multiGroupConfig.groups = { { FUZZ_GROUP_ID_PLAY, { PiPTemplateType::VIDEO_PLAY }, FUZZ_GROUP_MAX_COUNT },
        { FUZZ_GROUP_ID_CALL, { PiPTemplateType::VIDEO_CALL }, FUZZ_GROUP_MAX_COUNT } };
    PictureInPictureManager::SetMultiPipConfig(multiGroupConfig, WindowType::WINDOW_TYPE_APP_MAIN_WINDOW,
        FUZZ_WINDOW_NAME);
    PictureInPictureManager::RemovePipControllerInfo(seedId + FUZZ_ID_OFFSET_FOUR);
    PiPMultiConfig looseConfig;
    looseConfig.groups = { { FUZZ_GROUP_ID_PLAY, { PiPTemplateType::VIDEO_PLAY }, FUZZ_GROUP_MAX_COUNT } };
    PictureInPictureManager::SetMultiPipConfig(looseConfig, WindowType::WINDOW_TYPE_APP_SUB_WINDOW,
        FUZZ_WINDOW_NAME);
    PictureInPictureManager::IsTemplateTypeSupported(PiPTemplateType::VIDEO_PLAY);
    PictureInPictureManager::IsTemplateTypeSupported(PiPTemplateType::VIDEO_DRIVE);
    PictureInPictureManager::GetMultiPipConfig();
    PiPMultiConfig zeroConfig;
    zeroConfig.groups = { { FUZZ_GROUP_ID_PLAY, { PiPTemplateType::VIDEO_PLAY }, FUZZ_GROUP_MAX_COUNT_ZERO } };
    PictureInPictureManager::SetMultiPipConfig(zeroConfig, WindowType::WINDOW_TYPE_APP_MAIN_WINDOW,
        FUZZ_WINDOW_NAME);
    PictureInPictureManager::IsPipGroupLimitReached(PiPTemplateType::VIDEO_PLAY);
    PictureInPictureManager::IsPipGroupLimitReached(PiPTemplateType::VIDEO_DRIVE);
    PictureInPictureManager::SetMultiPipConfig(GetDefaultPiPMultiConfig(),
        WindowType::WINDOW_TYPE_APP_MAIN_WINDOW, FUZZ_WINDOW_NAME);
}

void FuzzPipControllerReuse(const sptr<Window>& mainWindow, const sptr<Window>& pipWindow,
    std::weak_ptr<AbilityRuntime::Context>& weakContext)
{
    uint32_t pipWindowId = pipWindow->GetWindowId();
    PiPMultiConfig reuseConfig;
    reuseConfig.groups = { { FUZZ_GROUP_ID_PLAY, { PiPTemplateType::VIDEO_PLAY }, FUZZ_GROUP_MAX_COUNT_ZERO } };
    PictureInPictureManager::SetMultiPipConfig(reuseConfig, WindowType::WINDOW_TYPE_APP_MAIN_WINDOW,
        FUZZ_WINDOW_NAME);
    sptr<PipOption> seedOption = CreateFuzzPipOption(DEFAULT_PIP_TEMPLATE, true, &weakContext);
    sptr<FuzzPictureInPictureController> seedController =
        new (std::nothrow) FuzzPictureInPictureController(seedOption, mainWindow, FUZZ_REUSE_MAIN_WINDOW_ID);
    if (seedController == nullptr) {
        PictureInPictureManager::SetMultiPipConfig(GetDefaultPiPMultiConfig(),
            WindowType::WINDOW_TYPE_APP_MAIN_WINDOW, FUZZ_WINDOW_NAME);
        return;
    }
    seedController->SetPipWindow(pipWindow);
    seedController->FuzzSetControllerState(PiPWindowState::STATE_STARTED);
    seedController->FuzzSetStartTimestamp(FUZZ_START_TIMESTAMP_SEED);
    PictureInPictureManager::PutPipControllerInfo(pipWindowId, seedController);
    sptr<PipOption> option = CreateFuzzPipOption(DEFAULT_PIP_TEMPLATE, true, &weakContext);
    sptr<FuzzPictureInPictureController> controller =
        new (std::nothrow) FuzzPictureInPictureController(option, mainWindow, FUZZ_REUSE_MAIN_WINDOW_ID);
    if (controller != nullptr) {
        controller->StartPictureInPicture(StartPipType::AUTO_START);
        controller->GetControllerState();
    }
    PictureInPictureManager::RemovePipControllerInfo(pipWindowId);
    seedController->SetPipWindow(nullptr);
    PictureInPictureManager::SetMultiPipConfig(GetDefaultPiPMultiConfig(),
        WindowType::WINDOW_TYPE_APP_MAIN_WINDOW, FUZZ_WINDOW_NAME);
}
} // namespace

bool PipControllerCoverageFuzzTest(const uint8_t* data, size_t size)
{
    if (data == nullptr || size < DATA_MIN_SIZE) {
        return false;
    }
    uint32_t windowId = INVALID_WINDOW_ID;
    GetObject(windowId, data, size);
    std::weak_ptr<AbilityRuntime::Context> weakContext;
    sptr<Window> mainWindow = new (std::nothrow) Window();
    if (mainWindow == nullptr) {
        return false;
    }
    FuzzPipControllerNullOption(windowId, mainWindow);
    FuzzPipControllerNullWindow(windowId);
    FuzzPipControllerNoContext(windowId, mainWindow);
    FuzzPipControllerState(windowId, mainWindow, weakContext);
    FuzzPipControllerTypeNode(windowId, mainWindow, weakContext);
    FuzzPipControllerNavigation(windowId, mainWindow, weakContext);
    return true;
}

bool PipManagerCoverageFuzzTest(const uint8_t* data, size_t size)
{
    if (data == nullptr || size < DATA_MIN_SIZE) {
        return false;
    }
    uint32_t seedId = static_cast<uint32_t>(DATA_MIN_SIZE);
    GetObject(seedId, data, size);
    std::weak_ptr<AbilityRuntime::Context> weakContext;
    sptr<Window> mainWindow = new (std::nothrow) Window();
    if (mainWindow == nullptr) {
        return false;
    }
    FuzzPipManagerEmptyMap(seedId);
    FuzzPipManagerControllerMap(seedId, mainWindow, weakContext);
    FuzzPipManagerActions(seedId, mainWindow, weakContext);
    FuzzPipManagerAutoStartDuplicate(mainWindow, weakContext);
    FuzzPipManagerAutoStartEvict(mainWindow, weakContext);
    FuzzPipManagerAutoStartGroups(mainWindow, weakContext);
    FuzzPipManagerConfig(seedId, mainWindow, weakContext);
    return true;
}

bool PipControllerReuseFuzzTest(const uint8_t* data, size_t size)
{
    if (data == nullptr || size < DATA_MIN_SIZE) {
        return false;
    }
    std::weak_ptr<AbilityRuntime::Context> weakContext;
    sptr<Window> mainWindow = new (std::nothrow) Window();
    sptr<Window> pipWindow = new (std::nothrow) Window();
    if (mainWindow == nullptr || pipWindow == nullptr) {
        return false;
    }
    FuzzPipControllerReuse(mainWindow, pipWindow, weakContext);
    return true;
}

bool DoSomethingInterestingWithMyAPI(const uint8_t* data, size_t size)
{
    if (data == nullptr || size < DATA_MIN_SIZE) {
        return false;
    }
    size_t startPos = 0;
    sptr<PipOption> option = new PipOption();
    AbilityRuntime::Context* context = nullptr;
    startPos += GetObject(context, data + startPos, size - startPos);
    option->SetContext(static_cast<void*>(context));
    std::string navigationId = "";
    option->SetNavigationId(navigationId);
    std::shared_ptr<XComponentController> xComponentController = nullptr;
    option->SetXComponentController(xComponentController);
    uint32_t templateType = 0;
    startPos += GetObject<uint32_t>(templateType, data + startPos, size - startPos);
    option->SetPipTemplate(templateType);
    uint32_t height = 0;
    startPos += GetObject<uint32_t>(height, data + startPos, size - startPos);
    uint32_t width = 0;
    startPos += GetObject<uint32_t>(width, data + startPos, size - startPos);
    option->SetContentSize(width, height);
    int32_t windowId;
    startPos += GetObject(windowId, data + startPos, size - startPos);
    napi_env env = nullptr;
    startPos += GetObject(env, data + startPos, size - startPos);
    sptr<Window> window = new Window();
    sptr<PictureInPictureController> controller = new PictureInPictureController(option, window, windowId, env);
    if (controller == nullptr) {
        return false;
    }
    bool boolVal = false;
    startPos += GetObject(boolVal, data + startPos, size - startPos);
    controller->SetAutoStartEnabled(boolVal);
    uint32_t w = 0;
    startPos += GetObject<uint32_t>(w, data + startPos, size - startPos);
    uint32_t h = 0;
    startPos += GetObject<uint32_t>(h, data + startPos, size - startPos);
    controller->UpdateContentSize(w, h);
    return true;
}
} // namespace.OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    /* Run your code on data */
    OHOS::DoSomethingInterestingWithMyAPI(data, size);
    OHOS::PipManagerCoverageFuzzTest(data, size);
    OHOS::PipControllerCoverageFuzzTest(data, size);
    OHOS::PipControllerReuseFuzzTest(data, size);
    return 0;
}