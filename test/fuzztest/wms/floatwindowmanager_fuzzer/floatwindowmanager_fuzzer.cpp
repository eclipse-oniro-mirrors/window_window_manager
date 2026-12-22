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

#include "floatwindowmanager_fuzzer.h"
#include <map>
#include <securec.h>
#include <fuzzer/FuzzedDataProvider.h>
#include "float_window_manager.h"
#include "float_view_controller.h"
#include "float_view_interface.h"
#include "floating_ball_controller.h"
#include "floating_ball_interface.h"
#include "floating_ball_option.h"
#include "float_view_option.h"
#include "window.h"
#include "window_option.h"

using namespace OHOS::Rosen;

namespace OHOS {
namespace {
constexpr size_t DATA_MIN_SIZE = 4;
constexpr uint8_t FV_WINDOW_STATE_SIZE = 9;
constexpr size_t MAX_STRING_LENGTH = 64;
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

class MockFvStateChangeObserver : public IFvStateChangeObserver {
public:
    void OnStateChange(const FloatViewState& state, const std::string& stopReason) override
    {
        (void)state;
        (void)stopReason;
    }
};

class MockFvRectChangeObserver : public IFvRectChangeObserver {
public:
    void OnRectangleChange(const Rect& window, double scale, const std::string& reason) override
    {
        (void)window;
        (void)scale;
        (void)reason;
    }
};

class MockFvLimitsChangeObserver : public IFvLimitsChangeObserver {
public:
    void OnLimitsChange(const FloatViewLimits& limits) override
    {
        (void)limits;
    }
};

void FillFvOption(FvOption& fvOption, FuzzedDataProvider& fdp)
{
    fvOption.SetUIPath(fdp.ConsumeRandomLengthString(MAX_STRING_LENGTH));
    fvOption.SetTemplate(fdp.ConsumeIntegral<uint32_t>());
    Rect rect;
    rect.posX_ = fdp.ConsumeIntegral<int32_t>();
    rect.posY_ = fdp.ConsumeIntegral<int32_t>();
    rect.width_ = fdp.ConsumeIntegral<uint32_t>();
    rect.height_ = fdp.ConsumeIntegral<uint32_t>();
    fvOption.SetRect(rect);
    fvOption.SetVisibilityInApp(fdp.ConsumeBool());
    fvOption.SetShowWhenCreate(fdp.ConsumeBool());
    fvOption.SetCloseConfirm(fdp.ConsumeBool());
    fvOption.SetContext(nullptr);
    fvOption.SetStorage(std::shared_ptr<NativeReference>());
    fvOption.SetStorage(static_cast<ani_env*>(nullptr), static_cast<ani_ref>(nullptr));
}

void FloatWindowManagerBindFuzzTest(const uint8_t* data, size_t size)
{
    if (data == nullptr || size < DATA_MIN_SIZE) {
        return;
    }
    FuzzedDataProvider fdp(data, size);

    uint32_t windowId = fdp.ConsumeIntegral<uint32_t>();
    sptr<Window> mainWindow = sptr<Window>::MakeSptr();

    FvOption fvOption;
    std::string uiPath = fdp.ConsumeRandomLengthString(MAX_STRING_LENGTH);
    fvOption.SetUIPath(uiPath);
    uint32_t fvTemplateType = fdp.ConsumeIntegral<uint32_t>();
    fvOption.SetTemplate(fvTemplateType);
    Rect rect;
    rect.posX_ = fdp.ConsumeIntegral<int32_t>();
    rect.posY_ = fdp.ConsumeIntegral<int32_t>();
    rect.width_ = fdp.ConsumeIntegral<uint32_t>();
    rect.height_ = fdp.ConsumeIntegral<uint32_t>();
    fvOption.SetRect(rect);

    napi_env env = nullptr;
    sptr<FloatViewController> fvController = sptr<FloatViewController>::MakeSptr(fvOption, env);
    sptr<FloatingBallController> fbController = sptr<FloatingBallController>::MakeSptr(mainWindow, windowId, nullptr);

    FbOption fbOption;
    std::string title = fdp.ConsumeRandomLengthString(MAX_STRING_LENGTH);
    std::string content = fdp.ConsumeRandomLengthString(MAX_STRING_LENGTH);
    fbOption.SetTitle(title);
    fbOption.SetContent(content);
    uint32_t templateType = fdp.ConsumeIntegral<uint32_t>();
    fbOption.SetTemplate(templateType);

    FloatWindowManager::Bind(fvController, fbController, fbOption);
    FloatWindowManager::UnBind(fvController, fbController);
}

void FloatWindowManagerStartBindFuzzTest(const uint8_t* data, size_t size)
{
    if (data == nullptr || size < DATA_MIN_SIZE) {
        return;
    }
    FuzzedDataProvider fdp(data, size);

    uint32_t windowId = fdp.ConsumeIntegral<uint32_t>();
    sptr<Window> mainWindow = sptr<Window>::MakeSptr();

    FvOption fvOption;
    std::string uiPath = fdp.ConsumeRandomLengthString(MAX_STRING_LENGTH);
    fvOption.SetUIPath(uiPath);
    uint32_t fvTemplateType = fdp.ConsumeIntegral<uint32_t>();
    fvOption.SetTemplate(fvTemplateType);
    Rect rect;
    rect.posX_ = fdp.ConsumeIntegral<int32_t>();
    rect.posY_ = fdp.ConsumeIntegral<int32_t>();
    rect.width_ = fdp.ConsumeIntegral<uint32_t>();
    rect.height_ = fdp.ConsumeIntegral<uint32_t>();
    fvOption.SetRect(rect);

    napi_env env = nullptr;
    sptr<FloatViewController> fvController = sptr<FloatViewController>::MakeSptr(fvOption, env);
    sptr<FloatingBallController> fbController = sptr<FloatingBallController>::MakeSptr(mainWindow, windowId, nullptr);

    wptr<FloatViewController> fvControllerWeak = fvController;
    wptr<FloatingBallController> fbControllerWeak = fbController;

    sptr<FbOption> option = sptr<FbOption>::MakeSptr();
    std::string title = fdp.ConsumeRandomLengthString(MAX_STRING_LENGTH);
    option->SetTitle(title);
    uint32_t fbTemplateType = fdp.ConsumeIntegral<uint32_t>();
    option->SetTemplate(fbTemplateType);

    FloatWindowManager::StartBindFloatView(fvControllerWeak);
    FloatWindowManager::StartBindFloatingBall(fbControllerWeak, option);
    FloatWindowManager::StopBindFloatView(fvControllerWeak);
    FloatWindowManager::StopBindFloatingBall(fbControllerWeak);
}

void FloatWindowManagerGetBoundFuzzTest(const uint8_t* data, size_t size)
{
    if (data == nullptr || size < DATA_MIN_SIZE) {
        return;
    }
    FuzzedDataProvider fdp(data, size);

    uint32_t windowId = fdp.ConsumeIntegral<uint32_t>();
    sptr<Window> mainWindow = sptr<Window>::MakeSptr();

    FvOption fvOption;
    std::string uiPath = fdp.ConsumeRandomLengthString(MAX_STRING_LENGTH);
    fvOption.SetUIPath(uiPath);
    Rect rect;
    rect.posX_ = fdp.ConsumeIntegral<int32_t>();
    rect.posY_ = fdp.ConsumeIntegral<int32_t>();
    rect.width_ = fdp.ConsumeIntegral<uint32_t>();
    rect.height_ = fdp.ConsumeIntegral<uint32_t>();
    fvOption.SetRect(rect);

    napi_env env = nullptr;
    sptr<FloatViewController> fvController = sptr<FloatViewController>::MakeSptr(fvOption, env);
    sptr<FloatingBallController> fbController = sptr<FloatingBallController>::MakeSptr(mainWindow, windowId, nullptr);

    FloatWindowManager::GetBoundFloatingBall(fvController);
    FloatWindowManager::GetBoundFloatView(fbController);
}

void FloatWindowManagerDestroyFuzzTest(const uint8_t* data, size_t size)
{
    if (data == nullptr || size < DATA_MIN_SIZE) {
        return;
    }
    FuzzedDataProvider fdp(data, size);

    sptr<Window> window = sptr<Window>::MakeSptr();
    uint8_t windowTypeIndex = fdp.ConsumeIntegral<uint8_t>() % 3;
    uint32_t windowId = fdp.ConsumeIntegral<uint32_t>();
    (void)windowTypeIndex;
    (void)windowId;
    FloatWindowManager::DestroyFloatWindow(window);
}

void FloatWindowManagerProcessStateChangeFuzzTest(const uint8_t* data, size_t size)
{
    if (data == nullptr || size < DATA_MIN_SIZE) {
        return;
    }
    FuzzedDataProvider fdp(data, size);

    sptr<Window> mainWindow = sptr<Window>::MakeSptr();

    FvOption fvOption;
    std::string uiPath = fdp.ConsumeRandomLengthString(MAX_STRING_LENGTH);
    fvOption.SetUIPath(uiPath);
    Rect rect;
    rect.posX_ = fdp.ConsumeIntegral<int32_t>();
    rect.posY_ = fdp.ConsumeIntegral<int32_t>();
    rect.width_ = fdp.ConsumeIntegral<uint32_t>();
    rect.height_ = fdp.ConsumeIntegral<uint32_t>();
    fvOption.SetRect(rect);

    napi_env env = nullptr;
    sptr<FloatViewController> fvController = sptr<FloatViewController>::MakeSptr(fvOption, env);

    wptr<FloatViewController> fvControllerWeak = fvController;

    uint8_t stateIndex = fdp.ConsumeIntegral<uint8_t>() % FV_WINDOW_STATE_SIZE;
    FvWindowState state = static_cast<FvWindowState>(stateIndex);

    FloatWindowManager::ProcessBindFloatViewStateChange(fvControllerWeak, state);
}

void FloatViewOptionFuzzTest(const uint8_t* data, size_t size)
{
    if (data == nullptr || size < DATA_MIN_SIZE) {
        return;
    }
    FuzzedDataProvider fdp(data, size);

    FvOption fvOption;
    FillFvOption(fvOption, fdp);
    (void)fvOption.GetTemplate();
    (void)fvOption.GetUIPath();
    (void)fvOption.GetStorage();
    (void)fvOption.GetAniStorage();
    (void)fvOption.GetRect();
    (void)fvOption.GetVisibilityInApp();
    (void)fvOption.GetContext();
    (void)fvOption.GetShowWhenCreate();
    (void)fvOption.IsRectValid();
    (void)fvOption.IsUIPathValid();
    FloatViewTemplateInfo fvTemplateInfo;
    fvOption.GetFvTemplateInfo(fvTemplateInfo);

    FvOption emptyOption;
    (void)emptyOption.IsRectValid();
    (void)emptyOption.IsUIPathValid();

    fvOption.SetStorage(nullptr, reinterpret_cast<ani_ref>(const_cast<uint8_t*>(data)));
    fvOption.SetStorage(static_cast<ani_env*>(nullptr), reinterpret_cast<ani_ref>(const_cast<uint8_t*>(data)));
    fvOption.ClearAniReference(nullptr);
}

void FloatViewControllerStateFuzzTest(const sptr<FloatViewController>& fvController,
    const sptr<Window>& mainWindow, uint32_t windowId)
{
    fvController->UpdateMainWindow(nullptr);
    fvController->UpdateMainWindow(mainWindow);
    (void)fvController->GetMainWindowId();
    (void)fvController->GetTemplateType();
    for (uint8_t i = 0; i < FV_WINDOW_STATE_SIZE; i++) {
        (void)fvController->IsStateWithWindow(static_cast<FvWindowState>(i));
    }
    fvController->SetBindState(true);
    (void)fvController->IsBind();
    fvController->SetBindWindowId(windowId);
    fvController->SetShowWhenCreate(true);
    fvController->SetShowWhenCreate(false);

    auto stateListener = sptr<MockFvStateChangeObserver>::MakeSptr();
    auto rectListener = sptr<MockFvRectChangeObserver>::MakeSptr();
    auto limitsListener = sptr<MockFvLimitsChangeObserver>::MakeSptr();
    (void)fvController->RegisterStateChangeListener(stateListener);
    (void)fvController->RegisterStateChangeListener(stateListener);
    (void)fvController->RegisterStateChangeListener(nullptr);
    (void)fvController->RegisterRectChangeListener(rectListener);
    (void)fvController->RegisterRectChangeListener(nullptr);
    (void)fvController->RegisterLimitsChangeListener(limitsListener);
    (void)fvController->RegisterLimitsChangeListener(nullptr);

    fvController->ChangeState(FvWindowState::FV_STATE_STARTED);
    fvController->ChangeState(FvWindowState::FV_STATE_IN_FLOATING_BALL);
    fvController->ChangeState(FvWindowState::FV_STATE_HIDDEN);
    fvController->ChangeState(FvWindowState::FV_STATE_STOPPED);
    fvController->ChangeState(FvWindowState::FV_STATE_STARTED);
    (void)fvController->GetCurState();

    (void)fvController->UnregisterStateChangeListener(stateListener);
    (void)fvController->UnregisterStateChangeListener(nullptr);
    (void)fvController->UnregisterRectChangeListener(rectListener);
    (void)fvController->UnregisterRectChangeListener(nullptr);
    (void)fvController->UnregisterLimitsChangeListener(limitsListener);
    (void)fvController->UnregisterLimitsChangeListener(nullptr);
}

void FloatViewControllerPropertyFuzzTest(const sptr<FloatViewController>& fvController,
    FuzzedDataProvider& fdp, uint32_t windowId, uint32_t templateType)
{
    std::shared_ptr<AAFwk::WantParams> wantParams = std::make_shared<AAFwk::WantParams>();
    (void)fvController->RestoreMainWindow(nullptr);
    (void)fvController->RestoreMainWindow(wantParams);

    (void)fvController->SetVisibilityInApp(true);
    (void)fvController->SetVisibilityInApp(false);
    Rect setRect { 0, 0, fdp.ConsumeIntegral<uint32_t>(), fdp.ConsumeIntegral<uint32_t>() };
    (void)fvController->SetWindowSize(setRect);
    auto templateProperty = std::make_shared<TemplateProperty>();
    templateProperty->templateType = fdp.ConsumeIntegral<uint32_t>();
    templateProperty->width = fdp.ConsumeIntegral<int32_t>();
    templateProperty->height = fdp.ConsumeIntegral<int32_t>();
    (void)fvController->SetTemplateTypeAndSize(templateProperty);

    FloatViewWindowInfo windowInfo;
    windowInfo.windowRect_ = setRect;
    windowInfo.scale_ = fdp.ConsumeFloatingPoint<float>();
    fvController->SyncWindowInfo(windowId, windowInfo, "fuzz");
    fvController->SyncWindowInfo(0, windowInfo, "fuzz");
    std::map<uint32_t, FloatViewLimits> fvLimits;
    fvLimits[templateType] = FloatViewLimits {};
    fvController->SyncLimits(windowId, fvLimits);
    (void)fvController->GetWindowInfo();
    (void)fvController->GetWindow();
}

void FloatViewControllerStartStopFuzzTest(const sptr<FloatViewController>& fvController)
{
    (void)fvController->StartFloatView();
    (void)fvController->StartFloatViewSingle(true);
    (void)fvController->StartFloatViewSingle(false);
    (void)fvController->StopFloatViewFromClient();
    (void)fvController->StopFloatViewFromClientSingle(false);
    (void)fvController->StopFloatViewFromClientSingle(true);
    (void)fvController->StopFloatView("fuzz");
    (void)fvController->SetUIContext("fuzz", std::shared_ptr<NativeReference>(), true);
    (void)fvController->SetUIContext("fuzz", std::shared_ptr<NativeReference>(), false);
}

void FloatViewControllerAniFuzzTest(const sptr<FloatViewController>& aniController)
{
    (void)aniController->SetUIContext("fuzz", static_cast<ani_ref>(nullptr), true);
    (void)aniController->SetUIContext("fuzz", static_cast<ani_ref>(nullptr), false);
    (void)aniController->SetUIContext("fuzz", std::shared_ptr<NativeReference>(), true);
    (void)aniController->StartFloatView();
    aniController->ChangeState(FvWindowState::FV_STATE_STARTED);
    (void)aniController->SetVisibilityInApp(true);
    (void)aniController->StopFloatView("fuzz");
}

void FloatViewControllerFuzzTest(const uint8_t* data, size_t size)
{
    if (data == nullptr || size < DATA_MIN_SIZE) {
        return;
    }
    FuzzedDataProvider fdp(data, size);

    FvOption fvOption;
    FillFvOption(fvOption, fdp);
    fvOption.SetContext(static_cast<void*>(nullptr));
    uint32_t windowId = fdp.ConsumeIntegral<uint32_t>();
    sptr<Window> mainWindow = sptr<Window>::MakeSptr();
    sptr<FloatViewController> fvController =
        sptr<FloatViewController>::MakeSptr(fvOption, static_cast<napi_env>(nullptr));
    sptr<FloatViewController> aniController =
        sptr<FloatViewController>::MakeSptr(fvOption, static_cast<ani_env*>(nullptr));
    if (fvController == nullptr || aniController == nullptr) {
        return;
    }

    FloatViewControllerStateFuzzTest(fvController, mainWindow, windowId);
    FloatViewControllerPropertyFuzzTest(fvController, fdp, windowId, fvOption.GetTemplate());
    FloatViewControllerStartStopFuzzTest(fvController);
    FloatViewControllerAniFuzzTest(aniController);
}

void FloatWindowManagerUnboundFuzzTest(const sptr<FloatViewController>& fvController,
    const sptr<FloatingBallController>& fbController, const sptr<FbOption>& fbOption)
{
    (void)FloatWindowManager::UnBind(fvController, fbController);
    (void)FloatWindowManager::StartBindFloatView(fvController);
    (void)FloatWindowManager::StartBindFloatingBall(fbController, fbOption);
    (void)FloatWindowManager::StopBindFloatView(fvController);
    (void)FloatWindowManager::StopBindFloatingBall(fbController);

    wptr<FloatViewController> emptyFv;
    wptr<FloatingBallController> emptyFb;
    (void)FloatWindowManager::StartBindFloatView(emptyFv);
    (void)FloatWindowManager::StartBindFloatingBall(emptyFb, fbOption);
    (void)FloatWindowManager::StopBindFloatView(emptyFv);
    (void)FloatWindowManager::StopBindFloatingBall(emptyFb);
    FloatWindowManager::ProcessBindFloatViewStateChange(emptyFv, FvWindowState::FV_STATE_STARTED);
}

void FloatWindowManagerBoundFuzzTest(const sptr<FloatViewController>& fvController,
    const sptr<FloatingBallController>& fbController, const FbOption& bindOption)
{
    auto bindRet = FloatWindowManager::Bind(fvController, fbController, bindOption);
    if (bindRet.errCode != WMError::WM_OK) {
        return;
    }
    FloatWindowManager::ProcessBindFloatViewStateChange(fvController, FvWindowState::FV_STATE_STARTED);
    FloatWindowManager::ProcessBindFloatViewStateChange(fvController, FvWindowState::FV_STATE_IN_FLOATING_BALL);
    FloatWindowManager::ProcessBindFloatViewStateChange(fvController, FvWindowState::FV_STATE_HIDDEN);
    (void)FloatWindowManager::GetBoundFloatingBall(fvController);
    (void)FloatWindowManager::GetBoundFloatView(fbController);
    (void)FloatWindowManager::Bind(fvController, fbController, bindOption);
    (void)FloatWindowManager::UnBind(fvController, fbController);
    (void)FloatWindowManager::UnBind(fvController, fbController);
}

void FloatWindowManagerWindowCreateFuzzTest(const sptr<FloatViewController>& fvController,
    const sptr<FloatingBallController>& fbController)
{
    sptr<WindowOption> windowOption = sptr<WindowOption>::MakeSptr();
    FloatingBallTemplateBaseInfo fbTemplateInfo;
    FloatViewTemplateInfo fvTemplateInfo;
    PiPTemplateInfo pipTemplateInfo;
    std::shared_ptr<AbilityRuntime::Context> context = nullptr;
    WMError error = WMError::WM_OK;
    sptr<Window> fbWindow =
        FloatWindowManager::CreateFbWindow(windowOption, fbTemplateInfo, nullptr, context, error, fbController);
    if (fbWindow != nullptr) {
        (void)FloatWindowManager::DestroyFloatWindow(fbWindow);
    }
    sptr<Window> fvWindow =
        FloatWindowManager::CreateFvWindow(windowOption, fvTemplateInfo, context, error, fvController);
    if (fvWindow != nullptr) {
        (void)FloatWindowManager::DestroyFloatWindow(fvWindow);
    }
    sptr<Window> pipWindow = FloatWindowManager::CreatePipWindow(windowOption, pipTemplateInfo, context, error);
    if (pipWindow != nullptr) {
        (void)FloatWindowManager::DestroyFloatWindow(pipWindow);
    }
    (void)FloatWindowManager::DestroyFloatWindow(nullptr);
    (void)FloatWindowManager::GetBoundFloatingBall(nullptr);
    (void)FloatWindowManager::GetBoundFloatView(nullptr);
}

void FloatWindowManagerRelationFuzzTest(const uint8_t* data, size_t size)
{
    if (data == nullptr || size < DATA_MIN_SIZE) {
        return;
    }
    FuzzedDataProvider fdp(data, size);

    sptr<Window> mainWindow = sptr<Window>::MakeSptr();
    uint32_t windowId = fdp.ConsumeIntegral<uint32_t>();
    FvOption fvOption;
    FillFvOption(fvOption, fdp);
    sptr<FloatViewController> fvController =
        sptr<FloatViewController>::MakeSptr(fvOption, static_cast<napi_env>(nullptr));
    sptr<FloatingBallController> fbController =
        sptr<FloatingBallController>::MakeSptr(mainWindow, windowId, nullptr);
    if (fvController == nullptr || fbController == nullptr) {
        return;
    }

    sptr<FbOption> fbOption = sptr<FbOption>::MakeSptr();
    fbOption->SetTitle(fdp.ConsumeRandomLengthString(MAX_STRING_LENGTH));
    fbOption->SetContent(fdp.ConsumeRandomLengthString(MAX_STRING_LENGTH));
    fbOption->SetTemplate(fdp.ConsumeIntegral<uint32_t>());

    FloatWindowManagerUnboundFuzzTest(fvController, fbController, fbOption);
    FbOption bindOption;
    bindOption.SetTemplate(fdp.ConsumeIntegral<uint32_t>());
    FloatWindowManagerBoundFuzzTest(fvController, fbController, bindOption);
    FloatWindowManagerWindowCreateFuzzTest(fvController, fbController);
}

bool DoSomethingInterestingWithMyAPI(const uint8_t* data, size_t size)
{
    if (data == nullptr || size < DATA_MIN_SIZE) {
        return false;
    }

    FloatWindowManagerBindFuzzTest(data, size);
    FloatWindowManagerStartBindFuzzTest(data, size);
    FloatWindowManagerGetBoundFuzzTest(data, size);
    FloatWindowManagerDestroyFuzzTest(data, size);
    FloatWindowManagerProcessStateChangeFuzzTest(data, size);
    FloatViewOptionFuzzTest(data, size);
    FloatViewControllerFuzzTest(data, size);
    FloatWindowManagerRelationFuzzTest(data, size);

    return true;
}

} // namespace OHOS

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    OHOS::DoSomethingInterestingWithMyAPI(data, size);
    return 0;
}