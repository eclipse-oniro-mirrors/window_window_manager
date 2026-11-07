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
#include <message_parcel.h>
#include <limits>
#include "window_session_property.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Rosen {

class WindowSessionPropertyTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
};

void WindowSessionPropertyTest::SetUpTestCase() {}

void WindowSessionPropertyTest::TearDownTestCase() {}

namespace {
/**
 * @tc.name: SetDragEnabled001
 * @tc.desc: SetDragEnabled and GetDragEnabled to check the value
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetDragEnabled001, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetDragEnabled(true);
    ASSERT_EQ(property->GetDragEnabled(), true);
    property->SetDragEnabled(false);
    ASSERT_EQ(property->GetDragEnabled(), false);
}

/**
 * @tc.name: SetRaiseEnabled001
 * @tc.desc: SetRaiseEnabled and GetRaiseEnabled to check the value
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetRaiseEnabled001, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetRaiseEnabled(true);
    ASSERT_EQ(property->GetRaiseEnabled(), true);
    property->SetRaiseEnabled(false);
    ASSERT_EQ(property->GetRaiseEnabled(), false);
}

/**
 * @tc.name: WindowSessionProperty
 * @tc.desc: WindowSessionProperty
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, WindowSessionProperty, TestSize.Level1)
{
    const sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    sptr<WindowSessionProperty> targetProperty = sptr<WindowSessionProperty>::MakeSptr(property);
    ASSERT_NE(nullptr, targetProperty);
    ASSERT_EQ(property->GetDragEnabled(), targetProperty->GetDragEnabled());
}

/**
 * @tc.name: SetSessionInfo
 * @tc.desc: SetSessionInfo
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetSessionInfo, TestSize.Level1)
{
    SessionInfo* info = new SessionInfo();
    ASSERT_NE(nullptr, info);
    info->bundleName_ = "test";
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetSessionInfo(*info);
    auto result = property->GetSessionInfo();
    ASSERT_EQ(result.bundleName_, info->bundleName_);
    delete info;
}

/**
 * @tc.name: GetRealTimeSwitchInfo
 * @tc.desc: GetRealTimeSwitchInfo
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetRealTimeSwitchInfo, TestSize.Level1)
{
    WindowSessionProperty *propertyWindow = new WindowSessionProperty();
    ASSERT_EQ(propertyWindow->GetRealTimeSwitchInfo().isNeedChange_, false);
    ASSERT_EQ(propertyWindow->GetRealTimeSwitchInfo().showTypes_, 0);
}

/**
 * @tc.name: IsAdaptToCompatibleDevice
 * @tc.desc: IsAdaptToCompatibleDevice
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, IsAdaptToCompatibleDevice, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    property->compatibleModeProperty_ = nullptr;
    EXPECT_EQ(property->IsAdaptToCompatibleDevice(), false);
    property->compatibleModeProperty_ = sptr<CompatibleModeProperty>::MakeSptr();
    EXPECT_EQ(property->IsAdaptToCompatibleDevice(), false);
    property->compatibleModeProperty_->SetIsAdaptToCompatibleDevice(true);
    EXPECT_EQ(property->compatibleModeProperty_->IsAdaptToCompatibleDevice(), true);
    EXPECT_EQ(property->IsAdaptToCompatibleDevice(), true);
}

/**
 * @tc.name: SetPrivacyMode
 * @tc.desc: SetPrivacyMode as true and false
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetPrivacyMode, TestSize.Level0)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    ASSERT_EQ(property->GetPrivacyMode(), false);
    property->SetPrivacyMode(true);
    ASSERT_EQ(property->GetPrivacyMode(), true);
    property->SetPrivacyMode(false);
    ASSERT_EQ(property->GetPrivacyMode(), false);
}

/**
 * @tc.name: SetSystemPrivacyMode
 * @tc.desc: SetSystemPrivacyMode test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetSystemPrivacyMode, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetSystemPrivacyMode(false);
    ASSERT_EQ(property->GetSystemPrivacyMode(), false);
    property->SetSystemPrivacyMode(true);
    ASSERT_EQ(property->GetSystemPrivacyMode(), true);
}

/**
 * @tc.name: SetBrightness
 * @tc.desc: SetBrightness test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetBrightness, TestSize.Level1)
{
    float brightness = 0.02;
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetBrightness(brightness);
    ASSERT_EQ(brightness, property->GetBrightness());
}

/**
 * @tc.name: SetTopmost
 * @tc.desc: SetTopmost test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetTopmost, TestSize.Level1)
{
    bool topmost = true;
    WindowSessionProperty windowSessionProperty;
    windowSessionProperty.SetTopmost(topmost);
    ASSERT_TRUE(windowSessionProperty.IsTopmost());
}

/**
 * @tc.name: SetMainWindowTopmost
 * @tc.desc: SetMainWindowTopmost test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetMainWindowTopmost, TestSize.Level1)
{
    bool isTopmost = true;
    WindowSessionProperty windowSessionProperty;
    windowSessionProperty.SetMainWindowTopmost(isTopmost);
    ASSERT_TRUE(windowSessionProperty.IsMainWindowTopmost());
}

/**
 * @tc.name: GetParentId
 * @tc.desc: GetParentId test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetParentId, TestSize.Level1)
{
    WindowSessionProperty windowSessionProperty;
    windowSessionProperty.SetParentId(0);
    int32_t result = windowSessionProperty.GetParentId();
    ASSERT_EQ(0, result);
}

/**
 * @tc.name: SetWindowFlags
 * @tc.desc: SetWindowFlags test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetWindowFlags, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetWindowFlags(0);
    ASSERT_EQ(property->GetWindowFlags(), 0);
}

/**
 * @tc.name: SetAndGetPipTemplateInfo
 * @tc.desc: SetAndGetPipTemplateInfo test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetAndGetPipTemplateInfo, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    PiPTemplateInfo pipTemplateInfo;
    pipTemplateInfo.pipTemplateType = static_cast<uint32_t>(PiPTemplateType::VIDEO_CALL);
    property->SetPiPTemplateInfo(pipTemplateInfo);
    ASSERT_EQ(property->GetPiPTemplateInfo().pipTemplateType, static_cast<uint32_t>(PiPTemplateType::VIDEO_CALL));
}

/**
 * @tc.name: SetAndGetRealParentId
 * @tc.desc: SetRealParentId and GetRealParentId test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetAndGetRealParentId, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    property->SetRealParentId(1919);
    EXPECT_EQ(1919, property->GetRealParentId());
    property->SetRealParentId(810);
    EXPECT_EQ(810, property->GetRealParentId());
}

/**
 * @tc.name: SetAndGetUIExtensionUsage
 * @tc.desc: SetUIExtensionUsage and GetUIExtensionUsage test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetAndGetUIExtensionUsage, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    property->SetUIExtensionUsage(UIExtensionUsage::MODAL);
    EXPECT_EQ(UIExtensionUsage::MODAL, property->GetUIExtensionUsage());
    property->SetUIExtensionUsage(UIExtensionUsage::EMBEDDED);
    EXPECT_EQ(UIExtensionUsage::EMBEDDED, property->GetUIExtensionUsage());
}

/**
 * @tc.name: SetParentWindowType
 * @tc.desc: SetParentWindowType and GetParentWindowType test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetParentWindowType, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    property->SetParentWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    EXPECT_EQ(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW, property->GetParentWindowType());
    property->SetParentWindowType(WindowType::WINDOW_TYPE_TOAST);
    EXPECT_EQ(WindowType::WINDOW_TYPE_TOAST, property->GetParentWindowType());
}

/**
 * @tc.name: SetAndGetIsUIExtensionAbilityProcess
 * @tc.desc: SetIsUIExtensionAbilityProcess and GetIsUIExtensionAbilityProcess test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetAndGetIsUIExtensionAbilityProcess, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    property->SetIsUIExtensionAbilityProcess(true);
    EXPECT_EQ(true, property->GetIsUIExtensionAbilityProcess());
    property->SetIsUIExtensionAbilityProcess(false);
    EXPECT_EQ(false, property->GetIsUIExtensionAbilityProcess());
}

/**
 * @tc.name: AddWindowFlag
 * @tc.desc: AddWindowFlag test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, AddWindowFlag, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->AddWindowFlag(WindowFlag::WINDOW_FLAG_NEED_AVOID);
    uint32_t windowFlags = static_cast<uint32_t>(WindowFlag::WINDOW_FLAG_NEED_AVOID);
    ASSERT_EQ(property->GetWindowFlags(), windowFlags);
    property->AddWindowFlag(WindowFlag::WINDOW_FLAG_PARENT_LIMIT);
    windowFlags |= static_cast<uint32_t>(WindowFlag::WINDOW_FLAG_PARENT_LIMIT);
    ASSERT_EQ(property->GetWindowFlags(), windowFlags);
}

/**
 * @tc.name: IsTurnScreenOn
 * @tc.desc: IsTurnScreenOn test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, IsTurnScreenOn, TestSize.Level1)
{
    WindowSessionProperty windowSessionProperty;
    windowSessionProperty.SetTurnScreenOn(false);
    bool result = windowSessionProperty.IsTurnScreenOn();
    ASSERT_EQ(false, result);
}

/**
 * @tc.name: IsKeepScreenOn
 * @tc.desc: IsKeepScreenOn test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, IsKeepScreenOn, TestSize.Level1)
{
    WindowSessionProperty windowSessionProperty;
    windowSessionProperty.SetKeepScreenOn(false);
    bool result = windowSessionProperty.IsKeepScreenOn();
    ASSERT_EQ(false, result);
}

/**
 * @tc.name: GetAccessTokenId
 * @tc.desc: GetAccessTokenId test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetAccessTokenId, TestSize.Level1)
{
    WindowSessionProperty windowSessionProperty;
    windowSessionProperty.SetAccessTokenId(false);
    auto result = windowSessionProperty.GetAccessTokenId();
    ASSERT_EQ(false, result);
}

/**
 * @tc.name: SetTokenState
 * @tc.desc: SetTokenState test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetTokenState, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetTokenState(false);
    ASSERT_EQ(property->GetTokenState(), false);
    property->SetTokenState(true);
    ASSERT_EQ(property->GetTokenState(), true);
}

/**
 * @tc.name: SetMaximizeMode
 * @tc.desc: SetMaximizeMode test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetMaximizeMode, TestSize.Level1)
{
    WindowSessionProperty windowSessionProperty;
    MaximizeMode mode = MaximizeMode::MODE_RECOVER;
    windowSessionProperty.SetMaximizeMode(mode);
    ASSERT_EQ(windowSessionProperty.GetMaximizeMode(), mode);
}

/**
 * @tc.name: SetSystemBarProperty
 * @tc.desc: SetSystemBarProperty test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetSystemBarProperty, TestSize.Level1)
{
    SystemBarProperty* systemBarProperty = new SystemBarProperty();
    ASSERT_NE(nullptr, systemBarProperty);
    WindowType windowType = WindowType::WINDOW_TYPE_STATUS_BAR;
    WindowSessionProperty windowSessionProperty;
    windowSessionProperty.SetSystemBarProperty(windowType, *systemBarProperty);
    auto sysBarPropMap = windowSessionProperty.GetSystemBarProperty();
    auto sysBarProperty = sysBarPropMap[windowType];
    ASSERT_EQ(sysBarProperty, *systemBarProperty);
    delete systemBarProperty;
}

/**
 * @tc.name: IsDecorEnable
 * @tc.desc: IsDecorEnable test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, IsDecorEnable, TestSize.Level1)
{
    WindowSessionProperty windowSessionProperty;
    windowSessionProperty.SetDecorEnable(false);
    auto result = windowSessionProperty.IsDecorEnable();
    ASSERT_EQ(false, result);
}

/**
 * @tc.name: SetAttachedWindowLimits01
 * @tc.desc: Test SetAttachedWindowLimits with new sourceId
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetAttachedWindowLimits01, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    int32_t sourcePersistentId = 1001;
    WindowLimits attachedLimits = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    property->SetAttachedWindowLimits(sourcePersistentId, attachedLimits);

    auto attachedList = property->GetAttachedWindowLimitsList();
    EXPECT_EQ(attachedList.size(), 1u);
    EXPECT_EQ(attachedList[0].first, sourcePersistentId);
    EXPECT_EQ(attachedList[0].second.minWidth_, 200);
}

/**
 * @tc.name: SetAttachedWindowLimits02
 * @tc.desc: Test SetAttachedWindowLimits with existing sourceId (update)
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetAttachedWindowLimits02, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    int32_t sourcePersistentId = 1002;
    WindowLimits limits1 = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    property->SetAttachedWindowLimits(sourcePersistentId, limits1);

    WindowLimits limits2 = { 2200, 1100, 250, 350, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    property->SetAttachedWindowLimits(sourcePersistentId, limits2);

    auto attachedList = property->GetAttachedWindowLimitsList();
    EXPECT_EQ(attachedList.size(), 1u);
    EXPECT_EQ(attachedList[0].second.minWidth_, 250);
}

/**
 * @tc.name: SetAttachedWindowLimits03
 * @tc.desc: Test SetAttachedWindowLimits with multiple sourceIds (insertion order)
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetAttachedWindowLimits03, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    WindowLimits limits1 = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits limits2 = { 2200, 1100, 250, 350, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits limits3 = { 1800, 900, 150, 250, 0.0f, 0.0f, 0.0f, PixelUnit::PX };

    property->SetAttachedWindowLimits(1, limits1);
    property->SetAttachedWindowLimits(2, limits2);
    property->SetAttachedWindowLimits(3, limits3);

    auto attachedList = property->GetAttachedWindowLimitsList();
    EXPECT_EQ(attachedList.size(), 3u);
    EXPECT_EQ(attachedList[0].first, 1);
    EXPECT_EQ(attachedList[1].first, 2);
    EXPECT_EQ(attachedList[2].first, 3);
}

/**
 * @tc.name: SetAttachedWindowLimits04
 * @tc.desc: Test SetAttachedWindowLimits with VP unit limits
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetAttachedWindowLimits04, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    int32_t sourcePersistentId = 1004;
    WindowLimits attachedLimits = { 1000, 500, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    property->SetAttachedWindowLimits(sourcePersistentId, attachedLimits);

    auto attachedList = property->GetAttachedWindowLimitsList();
    EXPECT_EQ(attachedList.size(), 1u);
    EXPECT_EQ(attachedList[0].second.minWidth_, 50);
}

/**
 * @tc.name: RemoveAttachedWindowLimits01
 * @tc.desc: Test RemoveAttachedWindowLimits with existing sourceId
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, RemoveAttachedWindowLimits01, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    int32_t sourcePersistentId = 2001;
    WindowLimits attachedLimits = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    property->SetAttachedWindowLimits(sourcePersistentId, attachedLimits);

    property->RemoveAttachedWindowLimits(sourcePersistentId);

    auto attachedList = property->GetAttachedWindowLimitsList();
    EXPECT_EQ(attachedList.size(), 0u);
}

/**
 * @tc.name: RemoveAttachedWindowLimits02
 * @tc.desc: Test RemoveAttachedWindowLimits with non-existent sourceId
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, RemoveAttachedWindowLimits02, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    WindowLimits limits = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    property->SetAttachedWindowLimits(1, limits);
    property->SetAttachedWindowLimits(2, limits);

    property->RemoveAttachedWindowLimits(999);

    auto attachedList = property->GetAttachedWindowLimitsList();
    EXPECT_EQ(attachedList.size(), 2u);
}

/**
 * @tc.name: RemoveAttachedWindowLimits03
 * @tc.desc: Test RemoveAttachedWindowLimits with multiple sourceIds
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, RemoveAttachedWindowLimits03, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    WindowLimits limits1 = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits limits2 = { 2200, 1100, 250, 350, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    WindowLimits limits3 = { 1800, 900, 150, 250, 0.0f, 0.0f, 0.0f, PixelUnit::PX };

    property->SetAttachedWindowLimits(1, limits1);
    property->SetAttachedWindowLimits(2, limits2);
    property->SetAttachedWindowLimits(3, limits3);

    property->RemoveAttachedWindowLimits(2);

    auto attachedList = property->GetAttachedWindowLimitsList();
    EXPECT_EQ(attachedList.size(), 2u);
    EXPECT_EQ(attachedList[0].first, 1);
    EXPECT_EQ(attachedList[1].first, 3);
}

/**
 * @tc.name: GetAttachedWindowLimitsList01
 * @tc.desc: Test GetAttachedWindowLimitsList with empty list
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetAttachedWindowLimitsList01, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    auto attachedList = property->GetAttachedWindowLimitsList();
    EXPECT_EQ(attachedList.size(), 0u);
}

/**
 * @tc.name: GetAttachedWindowLimitsList02
 * @tc.desc: Test GetAttachedWindowLimitsList returns copy
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetAttachedWindowLimitsList02, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    WindowLimits limits = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    property->SetAttachedWindowLimits(1, limits);

    auto attachedList1 = property->GetAttachedWindowLimitsList();
    auto attachedList2 = property->GetAttachedWindowLimitsList();

    EXPECT_EQ(attachedList1.size(), attachedList2.size());
}

/**
 * @tc.name: ClearAttachedWindowLimitsList01
 * @tc.desc: Test ClearAttachedWindowLimitsList
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, ClearAttachedWindowLimitsList01, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    WindowLimits limits = { 2000, 1000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    property->SetAttachedWindowLimits(1, limits);
    property->SetAttachedWindowLimits(2, limits);
    property->SetAttachedWindowLimits(3, limits);

    property->ClearAttachedWindowLimitsList();

    auto attachedList = property->GetAttachedWindowLimitsList();
    EXPECT_EQ(attachedList.size(), 0u);
}

/**
 * @tc.name: SetLimitsForAttachedWindows01
 * @tc.desc: Test SetLimitsForAttachedWindows and GetLimitsForAttachedWindows with PX unit
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetLimitsForAttachedWindows01, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    WindowLimits limits = { 1000, 2000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    property->SetLimitsForAttachedWindows(limits);

    WindowLimits result = property->GetLimitsForAttachedWindows();
    EXPECT_EQ(result.minWidth_, 200);
    EXPECT_EQ(result.maxWidth_, 1000);
    EXPECT_EQ(result.minHeight_, 300);
    EXPECT_EQ(result.maxHeight_, 2000);
    EXPECT_EQ(result.pixelUnit_, PixelUnit::PX);
}

/**
 * @tc.name: SetLimitsForAttachedWindows02
 * @tc.desc: Test SetLimitsForAttachedWindows and GetLimitsForAttachedWindows with VP unit
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetLimitsForAttachedWindows02, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    WindowLimits limits = { 500, 1000, 50, 100, 0.0f, 0.0f, 0.0f, PixelUnit::VP };
    property->SetLimitsForAttachedWindows(limits);

    WindowLimits result = property->GetLimitsForAttachedWindows();
    EXPECT_EQ(result.minWidth_, 50);
    EXPECT_EQ(result.maxWidth_, 500);
    EXPECT_EQ(result.minHeight_, 100);
    EXPECT_EQ(result.maxHeight_, 1000);
    EXPECT_EQ(result.pixelUnit_, PixelUnit::VP);
}

/**
 * @tc.name: SetLimitsForAttachedWindows03
 * @tc.desc: Test SetLimitsForAttachedWindows with multiple updates
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetLimitsForAttachedWindows03, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    WindowLimits limits1 = { 1000, 2000, 200, 300, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    property->SetLimitsForAttachedWindows(limits1);

    WindowLimits result1 = property->GetLimitsForAttachedWindows();
    EXPECT_EQ(result1.minWidth_, 200);

    WindowLimits limits2 = { 1100, 2200, 250, 350, 0.0f, 0.0f, 0.0f, PixelUnit::PX };
    property->SetLimitsForAttachedWindows(limits2);

    WindowLimits result2 = property->GetLimitsForAttachedWindows();
    EXPECT_EQ(result2.minWidth_, 250);
    EXPECT_EQ(result2.maxWidth_, 1100);
}

/**
 * @tc.name: SetAttachedLimitOptions01
 * @tc.desc: Test SetAttachedLimitOptions and GetAttachedLimitOptions
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetAttachedLimitOptions01, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    AttachLimitOptions options1{ true, false }; // height=true, width=false
    property->SetAttachedLimitOptions(100, options1);

    AttachLimitOptions result1 = property->GetAttachedLimitOptions(100);
    EXPECT_TRUE(result1.isIntersectedHeightLimit);
    EXPECT_FALSE(result1.isIntersectedWidthLimit);

    AttachLimitOptions options2{ false, true }; // height=false, width=true
    property->SetAttachedLimitOptions(200, options2);

    AttachLimitOptions result2 = property->GetAttachedLimitOptions(200);
    EXPECT_FALSE(result2.isIntersectedHeightLimit);
    EXPECT_TRUE(result2.isIntersectedWidthLimit);
}

/**
 * @tc.name: SetAttachedLimitOptions02
 * @tc.desc: Test GetAttachedLimitOptions with non-existent window ID
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetAttachedLimitOptions02, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    AttachLimitOptions result = property->GetAttachedLimitOptions(999);
    // Should return default options (false, false)
    EXPECT_FALSE(result.isIntersectedHeightLimit);
    EXPECT_FALSE(result.isIntersectedWidthLimit);
}

/**
 * @tc.name: SetAttachedLimitOptions03
 * @tc.desc: Test SetAttachedLimitOptions with update
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetAttachedLimitOptions03, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    AttachLimitOptions options1{ true, true };
    property->SetAttachedLimitOptions(100, options1);

    AttachLimitOptions result1 = property->GetAttachedLimitOptions(100);
    EXPECT_TRUE(result1.isIntersectedHeightLimit);
    EXPECT_TRUE(result1.isIntersectedWidthLimit);

    // Update the same window ID
    AttachLimitOptions options2{ false, false };
    property->SetAttachedLimitOptions(100, options2);

    AttachLimitOptions result2 = property->GetAttachedLimitOptions(100);
    EXPECT_FALSE(result2.isIntersectedHeightLimit);
    EXPECT_FALSE(result2.isIntersectedWidthLimit);
}

/**
 * @tc.name: RemoveAttachedLimitOptions01
 * @tc.desc: Test RemoveAttachedLimitOptions
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, RemoveAttachedLimitOptions01, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    AttachLimitOptions options{ true, true };
    property->SetAttachedLimitOptions(100, options);
    property->SetAttachedLimitOptions(200, options);

    EXPECT_TRUE(property->GetAttachedLimitOptions(100).isIntersectedHeightLimit);
    EXPECT_TRUE(property->GetAttachedLimitOptions(200).isIntersectedHeightLimit);

    property->RemoveAttachedLimitOptions(100);

    AttachLimitOptions result = property->GetAttachedLimitOptions(100);
    EXPECT_FALSE(result.isIntersectedHeightLimit);
    EXPECT_FALSE(result.isIntersectedWidthLimit);

    // Window ID 200 should still exist
    AttachLimitOptions result2 = property->GetAttachedLimitOptions(200);
    EXPECT_TRUE(result2.isIntersectedHeightLimit);
    EXPECT_TRUE(result2.isIntersectedWidthLimit);
}

/**
 * @tc.name: GetAttachedLimitOptionsList01
 * @tc.desc: Test GetAttachedLimitOptionsList with multiple windows
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetAttachedLimitOptionsList01, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    property->SetAttachedLimitOptions(100, AttachLimitOptions{ true, false });
    property->SetAttachedLimitOptions(200, AttachLimitOptions{ false, true });
    property->SetAttachedLimitOptions(300, AttachLimitOptions{ true, true });

    auto optionsList = property->GetAttachedLimitOptionsList();
    EXPECT_EQ(optionsList.size(), 3u);

    EXPECT_EQ(optionsList[0].first, 100);
    EXPECT_TRUE(optionsList[0].second.isIntersectedHeightLimit);
    EXPECT_FALSE(optionsList[0].second.isIntersectedWidthLimit);

    EXPECT_EQ(optionsList[1].first, 200);
    EXPECT_FALSE(optionsList[1].second.isIntersectedHeightLimit);
    EXPECT_TRUE(optionsList[1].second.isIntersectedWidthLimit);

    EXPECT_EQ(optionsList[2].first, 300);
    EXPECT_TRUE(optionsList[2].second.isIntersectedHeightLimit);
    EXPECT_TRUE(optionsList[2].second.isIntersectedWidthLimit);
}

/**
 * @tc.name: ClearAttachedLimitOptionsList01
 * @tc.desc: Test ClearAttachedLimitOptionsList
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, ClearAttachedLimitOptionsList01, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    property->SetAttachedLimitOptions(100, AttachLimitOptions{ true, false });
    property->SetAttachedLimitOptions(200, AttachLimitOptions{ false, true });

    EXPECT_EQ(property->GetAttachedLimitOptionsList().size(), 2u);

    property->ClearAttachedLimitOptionsList();

    EXPECT_EQ(property->GetAttachedLimitOptionsList().size(), 0u);
}

/**
 * @tc.name: SetAttachedLimitOptions04
 * @tc.desc: Test SetAttachedLimitOptions preserves order when updating existing entry
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetAttachedLimitOptions04, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();

    // Add three entries in order: 100, 200, 300
    property->SetAttachedLimitOptions(100, AttachLimitOptions{ true, false });
    property->SetAttachedLimitOptions(200, AttachLimitOptions{ false, true });
    property->SetAttachedLimitOptions(300, AttachLimitOptions{ true, true });

    auto optionsList1 = property->GetAttachedLimitOptionsList();
    EXPECT_EQ(optionsList1.size(), 3u);
    EXPECT_EQ(optionsList1[0].first, 100);
    EXPECT_EQ(optionsList1[1].first, 200);
    EXPECT_EQ(optionsList1[2].first, 300);

    // Update entry 200 (middle element)
    property->SetAttachedLimitOptions(200, AttachLimitOptions{ false, false });

    auto optionsList2 = property->GetAttachedLimitOptionsList();
    EXPECT_EQ(optionsList2.size(), 3u);

    // Verify order is preserved: 100, 200, 300
    EXPECT_EQ(optionsList2[0].first, 100);
    EXPECT_TRUE(optionsList2[0].second.isIntersectedHeightLimit);
    EXPECT_FALSE(optionsList2[0].second.isIntersectedWidthLimit);

    EXPECT_EQ(optionsList2[1].first, 200);
    EXPECT_FALSE(optionsList2[1].second.isIntersectedHeightLimit);  // Updated to false
    EXPECT_FALSE(optionsList2[1].second.isIntersectedWidthLimit);    // Updated to false

    EXPECT_EQ(optionsList2[2].first, 300);
    EXPECT_TRUE(optionsList2[2].second.isIntersectedHeightLimit);
    EXPECT_TRUE(optionsList2[2].second.isIntersectedWidthLimit);
}

/**
 * @tc.name: SetWindowModeSupportType
 * @tc.desc: SetWindowModeSupportType test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetWindowModeSupportType, TestSize.Level1)
{
    uint32_t windowModeSupportType = static_cast<uint32_t>(WindowModeSupport::WINDOW_MODE_SUPPORT_ALL);
    WindowSessionProperty windowSessionProperty;
    windowSessionProperty.SetWindowModeSupportType(windowModeSupportType);
    ASSERT_EQ(windowSessionProperty.GetWindowModeSupportType(), windowModeSupportType);
}

/**
 * @tc.name: IsFloatingWindowAppType
 * @tc.desc: IsFloatingWindowAppType test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, IsFloatingWindowAppType, TestSize.Level1)
{
    WindowSessionProperty windowSessionProperty;
    windowSessionProperty.SetFloatingWindowAppType(false);
    auto result = windowSessionProperty.IsFloatingWindowAppType();
    ASSERT_EQ(false, result);
}

/**
 * @tc.name: SetTouchHotAreas
 * @tc.desc: SetTouchHotAreas test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetTouchHotAreas, TestSize.Level0)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    Rect rect{ 4, 4, 4, 4 };
    std::vector<Rect> vRect{ rect };
    property->SetPersistentId(0);
    property->SetSessionPropertyChangeCallback(nullptr);
    EXPECT_EQ(nullptr, property->touchHotAreasChangeCallback_);
    property->SetTouchHotAreas(vRect);

    auto func = []() {};
    property->SetPersistentId(1);
    property->SetSessionPropertyChangeCallback(func);
    property->SetTouchHotAreas(vRect);
    EXPECT_NE(nullptr, property->touchHotAreasChangeCallback_);

    Rect rect1{ 5, 5, 5, 5 };
    vRect.emplace_back(rect1);
    property->SetTouchHotAreas(vRect);
}

/**
 * @tc.name: SetKeyboardTouchHotAreas
 * @tc.desc: SetKeyboardTouchHotAreas test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetKeyboardTouchHotAreas, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    KeyboardTouchHotAreas hotAreas;
    Rect rect{ 4, 4, 4, 4 };
    hotAreas.landscapeKeyboardHotAreas_.push_back(rect);
    hotAreas.landscapePanelHotAreas_.push_back(rect);
    hotAreas.portraitKeyboardHotAreas_.push_back(rect);
    hotAreas.portraitPanelHotAreas_.push_back(rect);
    property->SetPersistentId(0);
    property->SetSessionPropertyChangeCallback(nullptr);
    EXPECT_EQ(nullptr, property->touchHotAreasChangeCallback_);
    property->SetKeyboardTouchHotAreas(hotAreas);

    auto func = []() {};
    property->SetPersistentId(1);
    property->SetSessionPropertyChangeCallback(func);
    property->SetKeyboardTouchHotAreas(hotAreas);
    EXPECT_NE(nullptr, property->touchHotAreasChangeCallback_);

    Rect rect1{ 5, 5, 5, 5 };
    hotAreas.landscapeKeyboardHotAreas_.push_back(rect1);
    hotAreas.landscapePanelHotAreas_.push_back(rect1);
    hotAreas.portraitKeyboardHotAreas_.push_back(rect1);
    hotAreas.portraitPanelHotAreas_.push_back(rect1);
    property->SetKeyboardTouchHotAreas(hotAreas);
}

/**
 * @tc.name: UnmarshallingWindowLimits
 * @tc.desc: UnmarshallingWindowLimits test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, UnmarshallingWindowLimits, TestSize.Level1)
{
    Parcel parcel = Parcel();
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    WindowSessionProperty windowSessionProperty;
    windowSessionProperty.UnmarshallingWindowLimits(parcel, property);
}

/**
 * @tc.name: Unmarshalling
 * @tc.desc: test whether unmarshalling property is ok
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, Unmarshalling, TestSize.Level1)
{
    std::string winName = "test";
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowName(winName);
    Parcel parcel = Parcel();
    property->Marshalling(parcel);
    sptr<WindowSessionProperty> property2 = property->Unmarshalling(parcel);
    ASSERT_NE(property2, nullptr);
    EXPECT_EQ(property2->GetWindowName(), winName);

    property->compatibleModeProperty_ = sptr<CompatibleModeProperty>::MakeSptr();
    property->compatibleModeProperty_->SetIsAdaptToCompatibleDevice(true);
    EXPECT_EQ(property->IsAdaptToCompatibleDevice(), true);
    Parcel parcel2 = Parcel();
    property->compatibleModeProperty_->Marshalling(parcel2);
    sptr<CompatibleModeProperty> compatibleModeProperty = property->compatibleModeProperty_->Unmarshalling(parcel2);
    ASSERT_NE(compatibleModeProperty, nullptr);
    EXPECT_EQ(compatibleModeProperty->IsAdaptToCompatibleDevice(), true);
}

/**
 * @tc.name: UnMarshallingSystemBarMap
 * @tc.desc: UnMarshallingSystemBarMap test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, UnMarshallingSystemBarMap, TestSize.Level1)
{
    Parcel parcel = Parcel();
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    WindowSessionProperty windowSessionProperty;
    windowSessionProperty.MarshallingSystemBarMap(parcel);
    windowSessionProperty.UnMarshallingSystemBarMap(parcel, property);
}

/**
 * @tc.name: UnmarshallingTouchHotAreas
 * @tc.desc: UnmarshallingTouchHotAreas test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, UnmarshallingTouchHotAreas, TestSize.Level1)
{
    Parcel parcel;
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    Rect rect{ 4, 4, 4, 4 };
    std::vector<Rect> vRect{ rect };
    WindowSessionProperty windowSessionProperty;
    windowSessionProperty.SetTouchHotAreas(vRect);
    windowSessionProperty.MarshallingTouchHotAreas(parcel);
    windowSessionProperty.UnmarshallingTouchHotAreas(parcel, property);
    ASSERT_NE(0, property->touchHotAreas_.size());
}

/**
 * @tc.name: UnmarshallingKeyboardTouchHotAreas
 * @tc.desc: UnmarshallingKeyboardTouchHotAreas test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, UnmarshallingKeyboardTouchHotAreas, TestSize.Level1)
{
    Parcel parcel;
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    KeyboardTouchHotAreas hotAreas;
    Rect rect{ 4, 4, 4, 4 };
    hotAreas.landscapeKeyboardHotAreas_.push_back(rect);
    hotAreas.landscapePanelHotAreas_.push_back(rect);
    hotAreas.portraitKeyboardHotAreas_.push_back(rect);
    hotAreas.portraitPanelHotAreas_.push_back(rect);
    WindowSessionProperty windowSessionProperty;
    windowSessionProperty.SetKeyboardTouchHotAreas(hotAreas);
    windowSessionProperty.MarshallingKeyboardTouchHotAreas(parcel);
    windowSessionProperty.UnmarshallingKeyboardTouchHotAreas(parcel, property);
    ASSERT_NE(0, property->keyboardTouchHotAreas_.landscapeKeyboardHotAreas_.size());
}

/**
 * @tc.name: UnmarshallingPiPTemplateInfo
 * @tc.desc: UnmarshallingPiPTemplateInfo test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, UnmarshallingPiPTemplateInfo, TestSize.Level1)
{
    Parcel parcel = Parcel();
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    EXPECT_NE(nullptr, property);
    property->SetWindowType(WindowType::WINDOW_TYPE_PIP);
    EXPECT_EQ(WindowType::WINDOW_TYPE_PIP, property->GetWindowType());
    PiPTemplateInfo pipTemplateInfo;
    pipTemplateInfo.pipTemplateType = static_cast<uint32_t>(PiPTemplateType::VIDEO_CALL);
    property->SetPiPTemplateInfo(pipTemplateInfo);
    property->MarshallingPiPTemplateInfo(parcel);
    property->UnmarshallingPiPTemplateInfo(parcel, property);
}

/**
 * @tc.name: CopyFrom
 * @tc.desc: CopyFrom test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, CopyFrom, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    EXPECT_NE(nullptr, property);
    std::string name = "test";
    property->SetWindowName(name);
    WindowSessionProperty windowSessionProperty;
    windowSessionProperty.CopyFrom(property);
    ASSERT_EQ(windowSessionProperty.GetWindowName(), name);
}

/**
 * @tc.name: SetFocusable
 * @tc.desc: SetFocusable and GetFocusable to check the value
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetFocusable, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetFocusable(true);
    ASSERT_EQ(property->GetFocusable(), true);
    property->SetFocusable(false);
    ASSERT_EQ(property->GetFocusable(), false);
}

/**
 * @tc.name: SetForceHide
 * @tc.desc: SetForceHide and GetForceHide to check the value
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetForceHide, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetForceHide(false);
    ASSERT_EQ(property->GetForceHide(), false);
    property->SetForceHide(true);
    ASSERT_EQ(property->GetForceHide(), true);
}

/**
 * @tc.name: SetSystemCalling
 * @tc.desc: SetSystemCalling and GetSystemCalling to check the value
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetSystemCalling, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetSystemCalling(false);
    ASSERT_EQ(property->GetSystemCalling(), false);
    property->SetSystemCalling(true);
    ASSERT_EQ(property->GetSystemCalling(), true);
}

/**
 * @tc.name: SetIsNeedUpdateWindowMode
 * @tc.desc: SetIsNeedUpdateWindowMode and GetIsNeedUpdateWindowMode to check the value
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetIsNeedUpdateWindowMode, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetIsNeedUpdateWindowMode(false);
    ASSERT_EQ(property->GetIsNeedUpdateWindowMode(), false);
    property->SetIsNeedUpdateWindowMode(true);
    ASSERT_EQ(property->GetIsNeedUpdateWindowMode(), true);
}

/**
 * @tc.name: SetIsShaped
 * @tc.desc: SetIsShaped and GetIsShaped to check the value
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetIsShaped, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetIsShaped(false);
    ASSERT_EQ(property->GetIsShaped(), false);
    property->SetIsShaped(true);
    ASSERT_EQ(property->GetIsShaped(), true);
}

/**
 * @tc.name: SetCollaboratorType
 * @tc.desc: SetCollaboratorType and GetCollaboratorType to check the value
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetCollaboratorType, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    int32_t typeValue = static_cast<int32_t>(CollaboratorType::DEFAULT_TYPE);
    property->SetCollaboratorType(typeValue);
    ASSERT_EQ(property->GetCollaboratorType(), typeValue);
    typeValue = static_cast<int32_t>(CollaboratorType::RESERVE_TYPE);
    property->SetCollaboratorType(typeValue);
    ASSERT_EQ(property->GetCollaboratorType(), typeValue);
    typeValue = static_cast<int32_t>(CollaboratorType::OTHERS_TYPE);
    property->SetCollaboratorType(typeValue);
    ASSERT_EQ(property->GetCollaboratorType(), typeValue);
}

/**
 * @tc.name: SetUserWindowLimits
 * @tc.desc: SetUserWindowLimits and GetUserWindowLimits to check the value
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetUserWindowLimits, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    WindowLimits limits;
    limits.minWidth_ = 10;
    property->SetUserWindowLimits(limits);
    WindowLimits result = property->GetUserWindowLimits();
    ASSERT_EQ(result.minWidth_, limits.minWidth_);
}

/**
 * @tc.name: SetConfigWindowLimitsVP
 * @tc.desc: SetConfigWindowLimitsVP and GetConfigWindowLimitsVP to check the value
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetConfigWindowLimitsVP, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    WindowLimits limits;
    limits.minWidth_ = 10;
    property->SetConfigWindowLimitsVP(limits);
    WindowLimits result = property->GetConfigWindowLimitsVP();
    ASSERT_EQ(result.minWidth_, limits.minWidth_);
}

/**
 * @tc.name: SetLastLimitsVpr
 * @tc.desc: SetLastLimitsVpr and GetLastLimitsVpr to check the value
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetLastLimitsVpr, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    float vpr = 1.0f;
    property->SetLastLimitsVpr(vpr);
    auto result = property->GetLastLimitsVpr();
    ASSERT_EQ(result, vpr);
}

/**
 * @tc.name: SetFullScreenStart
 * @tc.desc: SetFullScreenStart and GetFullScreenStart to check the value
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetFullScreenStart, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetFullScreenStart(true);
    ASSERT_EQ(property->GetFullScreenStart(), true);
    property->SetFullScreenStart(false);
    ASSERT_EQ(property->GetFullScreenStart(), false);
}

/**
 * @tc.name: SetHideNonSystemFloatingWindows
 * @tc.desc: SetHideNonSystemFloatingWindows and GetHideNonSystemFloatingWindows to check the value
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetHideNonSystemFloatingWindows, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetHideNonSystemFloatingWindows(false);
    ASSERT_EQ(property->GetHideNonSystemFloatingWindows(), false);
    property->SetHideNonSystemFloatingWindows(true);
    ASSERT_EQ(property->GetHideNonSystemFloatingWindows(), true);
}

/**
 * @tc.name: KeepKeyboardOnFocus
 * @tc.desc: KeepKeyboardOnFocus and GetKeepKeyboardFlag to check the value
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, KeepKeyboardOnFocus, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->KeepKeyboardOnFocus(false);
    ASSERT_EQ(property->GetKeepKeyboardFlag(), false);
    property->KeepKeyboardOnFocus(true);
    ASSERT_EQ(property->GetKeepKeyboardFlag(), true);
}

/**
 * @tc.name: SetTextFieldPositionY
 * @tc.desc: SetTextFieldPositionY and GetTextFieldPositionY to check the value
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetTextFieldPositionY, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetTextFieldPositionY(5.5);
    ASSERT_EQ(property->GetTextFieldPositionY(), 5.5);
}

/**
 * @tc.name: SetTextFieldHeight
 * @tc.desc: SetTextFieldHeight and GetTextFieldHeight to check the value
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetTextFieldHeight, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetTextFieldHeight(5.5);
    ASSERT_EQ(property->GetTextFieldHeight(), 5.5);
}

/**
 * @tc.name: SetIsLayoutFullScreen
 * @tc.desc: SetIsLayoutFullScreen and IsLayoutFullScreen to check the value
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetIsLayoutFullScreen, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetIsLayoutFullScreen(false);
    ASSERT_EQ(property->IsLayoutFullScreen(), false);
    property->SetIsLayoutFullScreen(true);
    ASSERT_EQ(property->IsLayoutFullScreen(), true);
}

/**
 * @tc.name: Read
 * @tc.desc: Read test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, Read, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    Parcel parcel = Parcel();
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_RECT);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_TURN_SCREEN_ON);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_KEEP_SCREEN_ON);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_FOCUSABLE);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_TOUCHABLE);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_SET_BRIGHTNESS);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_ORIENTATION);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_PRIVACY_MODE);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_SYSTEM_PRIVACY_MODE);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_SNAPSHOT_SKIP);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_MAXIMIZE_STATE);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_OTHER_PROPS);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_STATUS_PROPS);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_NAVIGATION_PROPS);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_NAVIGATION_INDICATOR_PROPS);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_FLAGS);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_MODE);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_ANIMATION_FLAG);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_TOUCH_HOT_AREA);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_TOUCH_HOT_AREA_NEED_PERMISSION);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_DECOR_ENABLE);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_WINDOW_LIMITS);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_DRAGENABLED);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_RAISEENABLED);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_HIDE_NON_SYSTEM_FLOATING_WINDOWS);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_TEXTFIELD_AVOID_INFO);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_WINDOW_MASK);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_TOPMOST);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_SUB_WINDOW_Z_LEVEL);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_MODE_SUPPORT_INFO);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_MAIN_WINDOW_TOPMOST);
    property->Read(parcel, WSPropertyChangeAction::ACTION_UPDATE_ROTATION_LOCK_CHANGE);
    ASSERT_EQ(property->GetPersistentId(), INVALID_SESSION_ID);
}

/**
 * @tc.name: Write
 * @tc.desc: Write and Read to check the value
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, Write, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    Parcel parcel = Parcel();
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_RECT);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_TURN_SCREEN_ON);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_KEEP_SCREEN_ON);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_FOCUSABLE);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_TOUCHABLE);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_SET_BRIGHTNESS);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_ORIENTATION);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_PRIVACY_MODE);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_SYSTEM_PRIVACY_MODE);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_SNAPSHOT_SKIP);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_MAXIMIZE_STATE);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_OTHER_PROPS);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_STATUS_PROPS);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_NAVIGATION_PROPS);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_NAVIGATION_INDICATOR_PROPS);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_FLAGS);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_MODE);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_ANIMATION_FLAG);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_TOUCH_HOT_AREA);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_TOUCH_HOT_AREA_NEED_PERMISSION);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_DECOR_ENABLE);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_WINDOW_LIMITS);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_DRAGENABLED);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_RAISEENABLED);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_HIDE_NON_SYSTEM_FLOATING_WINDOWS);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_TEXTFIELD_AVOID_INFO);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_WINDOW_MASK);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_TOPMOST);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_SUB_WINDOW_Z_LEVEL);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_MODE_SUPPORT_INFO);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_MAIN_WINDOW_TOPMOST);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_AVOID_AREA_OPTION);
    property->Write(parcel, WSPropertyChangeAction::ACTION_UPDATE_ROTATION_LOCK_CHANGE);
    ASSERT_EQ(property->GetPersistentId(), INVALID_SESSION_ID);
}

/**
 * @tc.name: GetWindowName
 * @tc.desc: GetWindowName
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetWindowName, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    std::string name = "test";
    property->SetWindowName(name);
    auto result = property->GetWindowName();
    ASSERT_EQ(result, name);
}

/**
 * @tc.name: GetSessionInfo
 * @tc.desc: GetSessionInfo
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetSessionInfo, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    SessionInfo* info = new SessionInfo();
    ASSERT_NE(nullptr, info);
    info->bundleName_ = "test";
    property->SetSessionInfo(*info);
    auto result = property->GetSessionInfo();
    ASSERT_EQ(result.bundleName_, info->bundleName_);
    delete info;
}

/**
 * @tc.name: EditSessionInfo
 * @tc.desc: EditSessionInfo
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, EditSessionInfo, TestSize.Level1)
{
    std::string abilityName = "1234";
    std::string abilityNameNew = "12345";
    SessionInfo info;
    info.abilityName_ = abilityName;
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetSessionInfo(info);
    property->EditSessionInfo().abilityName_ = abilityNameNew;
    ASSERT_EQ(property->EditSessionInfo().abilityName_, abilityNameNew);
}

/**
 * @tc.name: SetGlobalDisplayRect
 * @tc.desc: test whether get the value that set before
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetGlobalDisplayRect, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    Rect rect = { 10, 10, 20, 20 };
    property->SetGlobalDisplayRect(rect);
    auto result = property->GetGlobalDisplayRect();
    EXPECT_EQ(result, rect);
}

/**
 * @tc.name: GetWindowRect
 * @tc.desc: GetWindowRect
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetWindowRect, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    Rect rect = { 0, 0, 0, 0 };
    property->SetWindowRect(rect);
    auto result = property->GetWindowRect();
    ASSERT_EQ(result, rect);
}

/**
 * @tc.name: GetWindowSizeLimits
 * @tc.desc: GetWindowSizeLimits
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetWindowSizeLimits, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    WindowSizeLimits windowSizeLimits = { 0, 0, 0, 0 };
    property->SetWindowSizeLimits(windowSizeLimits);
    auto result = property->GetWindowSizeLimits();
    ASSERT_EQ(result, windowSizeLimits);
}

/**
 * @tc.name: GetRequestRect
 * @tc.desc: GetRequestRect
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetRequestRect, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    Rect requestRect = { 0, 0, 0, 0 };
    property->SetRequestRect(requestRect);
    auto result = property->GetRequestRect();
    ASSERT_EQ(result, requestRect);
}

/**
 * @tc.name: GetWindowType
 * @tc.desc: GetWindowType
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetWindowType, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    WindowType type = WindowType::APP_WINDOW_BASE;
    property->SetWindowType(type);
    auto result = property->GetWindowType();
    ASSERT_EQ(result, type);
}

/**
 * @tc.name: GetDisplayId
 * @tc.desc: GetDisplayId
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetDisplayId, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    DisplayId displayId = 1;
    property->SetDisplayId(displayId);
    auto result = property->GetDisplayId();
    ASSERT_EQ(result, displayId);
}

/**
 * @tc.name: GetKeyboardTargetDisplayId
 * @tc.desc: GetKeyboardTargetDisplayId
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetKeyboardTargetDisplayId, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    DisplayId keyboardTargetDisplayId = 100;
    property->SetKeyboardTargetDisplayId(keyboardTargetDisplayId);
    auto result = property->GetKeyboardTargetDisplayId();
    ASSERT_EQ(result, keyboardTargetDisplayId);
}

/**
 * @tc.name: GetPersistentId
 * @tc.desc: GetPersistentId
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetPersistentId, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    int32_t persistentId = 1;
    property->SetPersistentId(persistentId);
    auto result = property->GetPersistentId();
    ASSERT_EQ(result, persistentId);
}

/**
 * @tc.name: GetParentPersistentId
 * @tc.desc: GetParentPersistentId
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetParentPersistentId, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    int32_t persistentId = 1;
    property->SetParentPersistentId(persistentId);
    auto result = property->GetParentPersistentId();
    ASSERT_EQ(result, persistentId);
}

/**
 * @tc.name: SetTurnScreenOn
 * @tc.desc: SetTurnScreenOn
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetTurnScreenOn, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    bool turnScreenOn = false;
    property->SetTurnScreenOn(turnScreenOn);
    ASSERT_EQ(property->IsTurnScreenOn(), turnScreenOn);
}

/**
 * @tc.name: SetKeepScreenOn
 * @tc.desc: SetKeepScreenOn
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetKeepScreenOn, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    bool keepScreenOn = true;
    property->SetKeepScreenOn(keepScreenOn);
    ASSERT_EQ(keepScreenOn, property->IsKeepScreenOn());
    keepScreenOn = false;
    property->SetKeepScreenOn(keepScreenOn);
    ASSERT_EQ(keepScreenOn, property->IsKeepScreenOn());
}

/**
 * @tc.name: SetViewKeepScreenOn
 * @tc.desc: SetViewKeepScreenOn And IsViewKeepScreenOn
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetViewKeepScreenOn, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    bool keepScreenOn = true;
    property->SetViewKeepScreenOn(keepScreenOn);
    ASSERT_EQ(keepScreenOn, property->IsViewKeepScreenOn());
    keepScreenOn = false;
    property->SetViewKeepScreenOn(keepScreenOn);
    ASSERT_EQ(keepScreenOn, property->IsViewKeepScreenOn());
}

/**
 * @tc.name: SetWindowShadowEnabled
 * @tc.desc: SetWindowShadowEnabled And GetWindowShadowEnabled
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetWindowShadowEnabled, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    bool isEnabled = true;
    property->SetWindowShadowEnabled(isEnabled);
    EXPECT_NE(isEnabled, property->GetWindowShadowEnabled());
    isEnabled = false;
    property->SetWindowShadowEnabled(isEnabled);
    EXPECT_NE(isEnabled, property->GetWindowShadowEnabled());
}

/**
 * @tc.name: MarshallingSessionInfo
 * @tc.desc: MarshallingSessionInfo test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, MarshallingSessionInfo, TestSize.Level1)
{
    Parcel parcel;
    SessionInfo info = { "testBundleName", "testModuleName", "testAbilityName" };
    info.want = std::make_shared<AAFwk::Want>();
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    bool result = property->MarshallingSessionInfo(parcel);
    ASSERT_EQ(result, true);
}

/**
 * @tc.name: UnMarshallingSessionInfo
 * @tc.desc: UnMarshallingSessionInfo test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, UnMarshallingSessionInfo, TestSize.Level1)
{
    Parcel parcel;
    WindowSessionProperty windowSessionProperty;
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    SessionInfo info = { "testBundleName", "testModuleName", "testAbilityName" };
    info.want = std::make_shared<AAFwk::Want>();
    bool result = property->MarshallingSessionInfo(parcel);
    ASSERT_EQ(result, true);
    result = property->UnmarshallingSessionInfo(parcel, &windowSessionProperty);
    ASSERT_EQ(result, true);
}

/**
 * @tc.name: UnMarshallingSessionInfoFail
 * @tc.desc: UnMarshallingSessionInfo test when appIndex read fails
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, UnMarshallingSessionInfoFail, TestSize.Level1)
{
    Parcel parcel;
    parcel.WriteString("testBundleName");
    parcel.WriteString("testModuleName");
    parcel.WriteString("testAbilityName");
    parcel.WriteInt32(0);
    WindowSessionProperty windowSessionProperty;
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    bool result = windowSessionProperty.UnmarshallingSessionInfo(parcel, property);
    ASSERT_EQ(result, false);
}

/**
 * @tc.name: MarshallingTransitionAnimationMap
 * @tc.desc: MarshallingTransitionAnimationMap test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, MarshallingTransitionAnimationMap, TestSize.Level1)
{
    Parcel parcel;
    TransitionAnimation animation;
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    bool result = property->MarshallingTransitionAnimationMap(parcel);
    ASSERT_EQ(result, true);
    property->transitionAnimationConfig_[WindowTransitionType::DESTROY] =
        std::make_shared<TransitionAnimation>(animation);
    result = property->MarshallingTransitionAnimationMap(parcel);
    ASSERT_EQ(result, true);
    property->transitionAnimationConfig_[WindowTransitionType::DESTROY] = nullptr;
    result = property->MarshallingTransitionAnimationMap(parcel);
    ASSERT_EQ(result, false);
}

/**
 * @tc.name: UnmarshallingTransitionAnimationMap
 * @tc.desc: UnmarshallingTransitionAnimationMap test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, UnmarshallingTransitionAnimationMap, TestSize.Level1)
{
    Parcel parcel;
    TransitionAnimation animation;
    WindowSessionProperty windowSessionProperty;
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->transitionAnimationConfig_[WindowTransitionType::DESTROY] =
        std::make_shared<TransitionAnimation>(animation);
    bool result = property->MarshallingTransitionAnimationMap(parcel);
    ASSERT_EQ(result, true);
    result = property->UnmarshallingTransitionAnimationMap(parcel, &windowSessionProperty);
    ASSERT_EQ(result, true);
}

/**
 * @tc.name: SetAccessTokenId
 * @tc.desc: SetAccessTokenId
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetAccessTokenId, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    uint32_t accessTokenId = 1;
    property->SetAccessTokenId(accessTokenId);
    ASSERT_EQ(property->accessTokenId_, accessTokenId);
}

/**
 * @tc.name: GetWindowState
 * @tc.desc: GetWindowState
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetWindowState, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    WindowState state = WindowState::STATE_INITIAL;
    property->SetWindowState(state);
    auto result = property->GetWindowState();
    ASSERT_EQ(result, state);
}

/**
 * @tc.name: SetSystemPrivacyMode02
 * @tc.desc: SetSystemPrivacyMode
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetSystemPrivacyMode02, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    bool isSystemPrivate = false;
    property->SetSystemPrivacyMode(isSystemPrivate);
    ASSERT_EQ(property->GetSystemPrivacyMode(), isSystemPrivate);
}

/**
 * @tc.name: SetTokenState02
 * @tc.desc: SetTokenState
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetTokenState02, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    bool hasToken = false;
    property->SetTokenState(hasToken);
    ASSERT_EQ(property->GetTokenState(), hasToken);
}

/**
 * @tc.name: MarshallingTouchHotAreas
 * @tc.desc: MarshallingTouchHotAreas test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, MarshallingTouchHotAreas, TestSize.Level1)
{
    Parcel parcel;
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    std::vector<Rect> rects;
    for (int i = 0; i < 55; i++) {
        Rect rect{ i, i, i, i };
        rects.push_back(rect);
    }
    property->SetTouchHotAreas(rects);
    bool result = property->MarshallingTouchHotAreas(parcel);
    ASSERT_EQ(result, false);
}

/**
 * @tc.name: MarshallingKeyboardTouchHotAreas
 * @tc.desc: MarshallingKeyboardTouchHotAreas test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, MarshallingKeyboardTouchHotAreas, TestSize.Level1)
{
    Parcel parcel;
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    KeyboardTouchHotAreas hotAreas;
    for (int i = 0; i < 55; i++) {
        Rect rect{ i, i, i, i };
        hotAreas.landscapeKeyboardHotAreas_.push_back(rect);
        hotAreas.landscapePanelHotAreas_.push_back(rect);
        hotAreas.portraitKeyboardHotAreas_.push_back(rect);
        hotAreas.portraitPanelHotAreas_.push_back(rect);
    }
    property->SetKeyboardTouchHotAreas(hotAreas);
    bool result = property->MarshallingKeyboardTouchHotAreas(parcel);
    ASSERT_EQ(result, false);
}

/**
 * @tc.name: UnmarshallingPiPTemplateInfo02
 * @tc.desc: UnmarshallingPiPTemplateInfo test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, UnmarshallingPiPTemplateInfo02, TestSize.Level1)
{
    Parcel parcel = Parcel();
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetWindowType(WindowType::WINDOW_TYPE_APP_MAIN_WINDOW);
    WindowSessionProperty windowSessionProperty;
    windowSessionProperty.UnmarshallingPiPTemplateInfo(parcel, property);
}

/**
 * @tc.name: MarshallingPiPTemplateInfo
 * @tc.desc: MarshallingPiPTemplateInfo test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, MarshallingPiPTemplateInfo, TestSize.Level1)
{
    Parcel parcel = Parcel();
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetWindowType(WindowType::WINDOW_TYPE_PIP);
    auto info = property->GetPiPTemplateInfo();
    for (int i = 0; i < 10; i++) {
        info.controlGroup.push_back(i);
    }
    property->SetPiPTemplateInfo(info);
    bool result = property->MarshallingPiPTemplateInfo(parcel);
    ASSERT_EQ(result, false);
}

/**
 * @tc.name: SetIsPcAppInPad/GetIsPcAppInPad
 * @tc.desc: SetIsPcAppInPad/GetIsPcAppInPad
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetIsPcAppInPad, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    bool isPcAppInLargeScreenDevice = true;
    property->SetIsPcAppInPad(isPcAppInLargeScreenDevice);
    auto result = property->GetIsPcAppInPad();
    ASSERT_EQ(result, isPcAppInLargeScreenDevice);
}

/**
 * @tc.name: SetSubWindowLevel
 * @tc.desc: SetSubWindowLevel Test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetSubWindowLevel, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    EXPECT_NE(property, nullptr);
    uint32_t level = 4;
    property->SetSubWindowLevel(level);
    ASSERT_EQ(level, property->GetSubWindowLevel());
}

/**
 * @tc.name: GetSubWindowLevel
 * @tc.desc: GetSubWindowLevel Test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetSubWindowLevel, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    EXPECT_NE(property, nullptr);
    property->SetSubWindowLevel(1);
    ASSERT_EQ(1, property->GetSubWindowLevel());
}

/**
 * @tc.name: GetSubWindowZLevel
 * @tc.desc: GetSubWindowZLevel Test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetSubWindowZLevel, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    int32_t zLevel = 1;
    property->zLevel_ = zLevel;
    ASSERT_EQ(zLevel, property->GetSubWindowZLevel());
}

/**
 * @tc.name: SetSubWindowZLevel
 * @tc.desc: SetSubWindowZLevel Test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetSubWindowZLevel, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    int32_t zLevel = 1;
    property->SetSubWindowZLevel(zLevel);
    ASSERT_EQ(zLevel, property->zLevel_);
}

/**
 * @tc.name: GetWindowAnchorInfo
 * @tc.desc: GetWindowAnchorInfo Test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetWindowAnchorInfo, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    WindowAnchorInfo anchorInfo = { true, WindowAnchor::TOP_START, 0, 0 };
    property->windowAnchorInfo_ = anchorInfo;
    EXPECT_EQ(anchorInfo, property->GetWindowAnchorInfo());
}

/**
 * @tc.name: SetWindowAnchorInfo
 * @tc.desc: SetWindowAnchorInfo Test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetWindowAnchorInfo, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    WindowAnchorInfo anchorInfo = { true, WindowAnchor::TOP_START, 0, 0 };
    property->SetWindowAnchorInfo(anchorInfo);
    EXPECT_EQ(anchorInfo, property->windowAnchorInfo_);
}

/**
 * @tc.name: UnmarshallingWindowAnchorInfo
 * @tc.desc: UnmarshallingWindowAnchorInfo Test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, UnmarshallingWindowAnchorInfo, TestSize.Level1)
{
    Parcel parcel = Parcel();
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    WindowSessionProperty windowSessionProperty;
    windowSessionProperty.UnmarshallingWindowAnchorInfo(parcel, property);
    EXPECT_EQ(property->GetTokenState(), false);
}

/**
 * @tc.name: GetZIndex
 * @tc.desc: GetZIndex Test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetZIndex, Function | SmallTest | Level2)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    int32_t zIndex = 1;
    property->zIndex_ = zIndex;
    ASSERT_EQ(zIndex, property->GetZIndex());
}

/**
 * @tc.name: SetZIndex
 * @tc.desc: SetZIndex Test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetZIndex, Function | SmallTest | Level2)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    int32_t zIndex = 1;
    property->SetZIndex(zIndex);
    ASSERT_EQ(zIndex, property->zIndex_);
}
/**
 * @tc.name: SetAndIsSystemKeyboard
 * @tc.desc: SetIsSystemKeyboard and IsSystemKeyboard Test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetAndIsSystemKeyboard, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_EQ(false, property->IsSystemKeyboard());
    property->SetIsSystemKeyboard(true);
    ASSERT_EQ(true, property->IsSystemKeyboard());
}

/**
 * @tc.name: SetAvoidAreaOption
 * @tc.desc: SetAvoidAreaOption Test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetAvoidAreaOption, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    uint32_t avoidAreaOption = 0;
    property->SetAvoidAreaOption(avoidAreaOption);
    ASSERT_EQ(avoidAreaOption, property->GetAvoidAreaOption());
    avoidAreaOption = 2;
    property->SetAvoidAreaOption(avoidAreaOption);
    ASSERT_EQ(avoidAreaOption, property->GetAvoidAreaOption());
}

/**
 * @tc.name: GetAvoidAreaOption
 * @tc.desc: GetAvoidAreaOption Test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetAvoidAreaOption, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    uint32_t avoidAreaOption = 2;
    property->SetAvoidAreaOption(avoidAreaOption);
    ASSERT_EQ(2, property->GetAvoidAreaOption());
}

/**
 * @tc.name: SetBackgroundAlpha
 * @tc.desc: SetBackgroundAlpha Test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetBackgroundAlpha, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    uint8_t backgroundAlpha = 0;
    property->SetBackgroundAlpha(backgroundAlpha);
    ASSERT_EQ(backgroundAlpha, property->GetBackgroundAlpha());
    backgroundAlpha = 2;
    property->SetBackgroundAlpha(backgroundAlpha);
    ASSERT_EQ(backgroundAlpha, property->GetBackgroundAlpha());
}

/**
 * @tc.name: GetBackgroundAlpha
 * @tc.desc: GetBackgroundAlpha Test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetBackgroundAlpha, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    uint8_t backgroundAlpha = 2;
    property->SetBackgroundAlpha(backgroundAlpha);
    ASSERT_EQ(2, property->GetBackgroundAlpha());
}

/**
 * @tc.name: GetIsAtomicService
 * @tc.desc: GetIsAtomicService
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetIsAtomicService, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    bool isAtomicService = true;
    property->SetIsAtomicService(isAtomicService);
    auto result = property->GetIsAtomicService();
    ASSERT_EQ(result, isAtomicService);
}

/**
 * @tc.name: SetCombinedCompatibleConfig
 * @tc.desc: SetCombinedCompatibleConfig
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetCombinedCompatibleConfig, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    std::vector<std::string> config = {"logicalDeviceConfig", "arkUIAndWebConfig"};
    property->SetCombinedCompatibleConfig(config);
    auto result = property->GetCombinedCompatibleConfig();
    EXPECT_EQ(result.size(), config.size());
    bool isEqual = std::equal(result.begin(), result.end(), config.begin());
    EXPECT_TRUE(isEqual);
}

/**
 * @tc.name: SetHookSceneMessage
 * @tc.desc: SetHookSceneMessage and GetHookSceneMessage
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetHookSceneMessage, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    EXPECT_TRUE(property->GetHookSceneMessage().empty());
    std::string hookSceneMessage = "hookSceneMessage";
    property->SetHookSceneMessage(hookSceneMessage);
    EXPECT_EQ(property->GetHookSceneMessage(), hookSceneMessage);
    property->SetHookSceneMessage("");
    EXPECT_TRUE(property->GetHookSceneMessage().empty());
}

/**
 * @tc.name: HookSceneMessageMarshalling
 * @tc.desc: hookSceneMessage round-trip through Marshalling and Unmarshalling
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, HookSceneMessageMarshalling, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    std::string hookSceneMessage = "hookSceneMessage";
    property->SetHookSceneMessage(hookSceneMessage);
    Parcel parcel = Parcel();
    ASSERT_TRUE(property->Marshalling(parcel));
    sptr<WindowSessionProperty> property2 = property->Unmarshalling(parcel);
    ASSERT_NE(nullptr, property2);
    EXPECT_EQ(property2->GetHookSceneMessage(), hookSceneMessage);
}

/**
 * @tc.name: HookSceneMessageCopyFrom
 * @tc.desc: hookSceneMessage is copied by CopyFrom
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, HookSceneMessageCopyFrom, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    std::string hookSceneMessage = "hookSceneMessage";
    property->SetHookSceneMessage(hookSceneMessage);
    sptr<WindowSessionProperty> property2 = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property2);
    property2->CopyFrom(property);
    EXPECT_EQ(property2->GetHookSceneMessage(), hookSceneMessage);
}

/**
 * @tc.name: SetPcAppInpadCompatibleMode
 * @tc.desc: SetPcAppInpadCompatibleMode
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetPcAppInpadCompatibleMode, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    bool enabled = true;
    property->SetPcAppInpadCompatibleMode(enabled);
    auto result = property->GetPcAppInpadCompatibleMode();
    ASSERT_EQ(result, enabled);
}

/**
 * @tc.name: SetPcAppInpadSpecificSystemBarInvisible
 * @tc.desc: SetPcAppInpadSpecificSystemBarInvisible
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetPcAppInpadSpecificSystemBarInvisible, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    bool isPcAppInpadSpecificSystemBarInvisible = true;
    property->SetPcAppInpadSpecificSystemBarInvisible(isPcAppInpadSpecificSystemBarInvisible);
    auto result = property->GetPcAppInpadSpecificSystemBarInvisible();
    ASSERT_EQ(result, isPcAppInpadSpecificSystemBarInvisible);
}

/**
 * @tc.name: SetPcAppInpadOrientationLandscape
 * @tc.desc: SetPcAppInpadOrientationLandscape
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetPcAppInpadOrientationLandscape, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    bool isPcAppInpadOrientationLandscape = true;
    property->SetPcAppInpadOrientationLandscape(isPcAppInpadOrientationLandscape);
    auto result = property->GetPcAppInpadOrientationLandscape();
    ASSERT_EQ(result, isPcAppInpadOrientationLandscape);
}

/**
 * @tc.name: SetMobileAppInPadLayoutFullScreen
 * @tc.desc: SetMobileAppInPadLayoutFullScreen
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetMobileAppInPadLayoutFullScreen, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    bool isMobileAppInPadLayoutFullScreen = true;
    property->SetMobileAppInPadLayoutFullScreen(isMobileAppInPadLayoutFullScreen);
    auto result = property->GetMobileAppInPadLayoutFullScreen();
    EXPECT_EQ(result, isMobileAppInPadLayoutFullScreen);
}

/**
 * @tc.name: UnmarshallingFbTemplateInfoTest
 * @tc.desc: Test UnmarshallingFbTemplateInfo
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, UnmarshallingFbTemplateInfoTest, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetWindowType(WindowType::WINDOW_TYPE_FB);

    Parcel parcel;
    std::shared_ptr<Media::PixelMap> icon;
    FloatingBallTemplateInfo fbTemplateInfo {{1, "fb", "fb_content", "red", "green", "blue", 0, true, false, 0, true},
        icon, "test"};
    property->UnmarshallingFbTemplateInfo(parcel, property);
    ASSERT_NE(property->GetFbTemplateInfo().template_, fbTemplateInfo.template_);
    ASSERT_NE(property->GetFbTemplateInfo().title_, fbTemplateInfo.title_);
    ASSERT_NE(property->GetFbTemplateInfo().content_, fbTemplateInfo.content_);
    ASSERT_NE(property->GetFbTemplateInfo().backgroundColor_, fbTemplateInfo.backgroundColor_);
    ASSERT_NE(property->GetFbTemplateInfo().titleColor_, fbTemplateInfo.titleColor_);
    ASSERT_NE(property->GetFbTemplateInfo().contentColor_, fbTemplateInfo.contentColor_);
    ASSERT_EQ(property->GetFbTemplateInfo().icon_, fbTemplateInfo.icon_);
    ASSERT_EQ(property->GetFbTemplateInfo().textUpdateAnimationType_, fbTemplateInfo.textUpdateAnimationType_);

    parcel.WriteParcelable(&fbTemplateInfo);
    property->UnmarshallingFbTemplateInfo(parcel, property);
    ASSERT_EQ(property->GetFbTemplateInfo().template_, fbTemplateInfo.template_);
    ASSERT_EQ(property->GetFbTemplateInfo().title_, fbTemplateInfo.title_);
    ASSERT_EQ(property->GetFbTemplateInfo().content_, fbTemplateInfo.content_);
    ASSERT_EQ(property->GetFbTemplateInfo().backgroundColor_, fbTemplateInfo.backgroundColor_);
    ASSERT_EQ(property->GetFbTemplateInfo().icon_, fbTemplateInfo.icon_);
    ASSERT_EQ(property->GetFbTemplateInfo().textUpdateAnimationType_, fbTemplateInfo.textUpdateAnimationType_);
}

/**
 * @tc.name: SetIsShowDecorInFreeMultiWindow
 * @tc.desc: Test SetIsShowDecorInFreeMultiWindow
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetIsShowDecorInFreeMultiWindow, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    bool isShow = true;
    property->SetIsShowDecorInFreeMultiWindow(isShow);
    ASSERT_EQ(isShow, property->GetIsShowDecorInFreeMultiWindow());
    isShow = false;
    property->SetIsShowDecorInFreeMultiWindow(isShow);
    ASSERT_EQ(isShow, property->GetIsShowDecorInFreeMultiWindow());
}

/**
 * @tc.name: GetIsShowDecorInFreeMultiWindow
 * @tc.desc: Test GetIsShowDecorInFreeMultiWindow
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetIsShowDecorInFreeMultiWindow, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    bool isShow = true;
    property->SetIsShowDecorInFreeMultiWindow(isShow);
    ASSERT_EQ(true, property->GetIsShowDecorInFreeMultiWindow());
}

/**
 * @tc.name: SetRotationLocked
 * @tc.desc: Test SetRotationLocked
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetRotationLocked, TestSize.Level0)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetRotationLocked(true);
    EXPECT_EQ(property->isRotationLock_, true);
    property->SetRotationLocked(false);
    EXPECT_EQ(property->isRotationLock_, false);
}
 
/**
 * @tc.name: GetRotationLocked
 * @tc.desc: Test GetRotationLocked
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetRotationLocked, TestSize.Level0)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->isRotationLock_ = true;
    EXPECT_EQ(property->GetRotationLocked(), true);
    property->isRotationLock_ = false;
    EXPECT_EQ(property->GetRotationLocked(), false);
}

/**
 * @tc.name: FrameNum
 * @tc.desc: Test FrameNum
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, FrameNum, TestSize.Level0)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetFrameNum(3);
    EXPECT_EQ(property->GetFrameNum(), 3);
}

/**
 * @tc.name: Prelaunch
 * @tc.desc: Test Prelaunch
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, Prelaunch, TestSize.Level0)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    property->SetPrelaunch(true);
    EXPECT_TRUE(property->IsPrelaunch());
}

/**
 * @tc.name: AddKeyboardLayoutParams
 * @tc.desc: Test AddKeyboardLayoutParams
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, AddKeyboardLayoutParams, TestSize.Level0)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    EXPECT_TRUE(property->keyboardLayoutParamsMap_.empty());
    uint64_t screenId = 1;
    KeyboardLayoutParams params;
    const Rect expectedRect = { 1, 2, 3, 4 };
    params.LandscapeKeyboardRect_ = expectedRect;
    params.LandscapePanelRect_ = expectedRect;
    params.PortraitKeyboardRect_ = expectedRect;
    params.PortraitPanelRect_ = expectedRect;
    params.displayId_ = 10;
    params.gravity_ = WindowGravity::WINDOW_GRAVITY_BOTTOM;
    property->AddKeyboardLayoutParams(screenId, params);
    ASSERT_EQ(property->keyboardLayoutParamsMap_.size(), 1);
    const auto value = property->keyboardLayoutParamsMap_[screenId];
    EXPECT_EQ(value.displayId_, 10);
    EXPECT_EQ(value.gravity_, WindowGravity::WINDOW_GRAVITY_BOTTOM);
    EXPECT_EQ(value.LandscapeKeyboardRect_, expectedRect);
    EXPECT_EQ(value.LandscapePanelRect_, expectedRect);
    EXPECT_EQ(value.PortraitKeyboardRect_, expectedRect);
    EXPECT_EQ(value.PortraitPanelRect_, expectedRect);
}

HWTEST_F(WindowSessionPropertyTest, AddKeyboardLayoutParams_InvalidDisplayId, TestSize.Level0)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    EXPECT_TRUE(property->keyboardLayoutParamsMap_.empty());

    // adding with invalid displayid results in a no-op
    KeyboardLayoutParams params;
    property->AddKeyboardLayoutParams(DISPLAY_ID_INVALID, params);
    ASSERT_TRUE(property->keyboardLayoutParamsMap_.empty());
}

/**
 * @tc.name: ClearCachedKeyboardParamsOnScreenDisconnected
 * @tc.desc: Test ClearCachedKeyboardParamsOnScreenDisconnected
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, ClearCachedKeyboardParamsOnScreenDisconnected, TestSize.Level0)
{
    auto property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_TRUE(property->keyboardLayoutParamsMap_.empty());
    property->ClearCachedKeyboardParamsOnScreenDisconnected(1); // should be no-op
    ASSERT_TRUE(property->keyboardLayoutParamsMap_.empty());

    // insert two entries
    KeyboardLayoutParams params1, params2;
    property->AddKeyboardLayoutParams(1, params1);
    property->AddKeyboardLayoutParams(2, params2);
    ASSERT_EQ(property->keyboardLayoutParamsMap_.size(), 2);

    property->ClearCachedKeyboardParamsOnScreenDisconnected(1);
    ASSERT_EQ(property->keyboardLayoutParamsMap_.size(), 1);
    EXPECT_TRUE(property->keyboardLayoutParamsMap_.find(1) == property->keyboardLayoutParamsMap_.end());
    EXPECT_TRUE(property->keyboardLayoutParamsMap_.find(2) != property->keyboardLayoutParamsMap_.end());

    // clear an invalid screenId results in no-op
    property->ClearCachedKeyboardParamsOnScreenDisconnected(3);
    ASSERT_EQ(property->keyboardLayoutParamsMap_.size(), 1);
    EXPECT_TRUE(property->keyboardLayoutParamsMap_.find(2) != property->keyboardLayoutParamsMap_.end());
}

/**
 * @tc.name: GetKeyboardLayoutParamsByScreenId
 * @tc.desc: Test GetKeyboardLayoutParamsByScreenId
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetKeyboardLayoutParamsByScreenId, TestSize.Level0)
{
    auto property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_TRUE(property->keyboardLayoutParamsMap_.empty());

    KeyboardLayoutParams params;
    const Rect defaultRect = { 1, 2, 3, 4 };
    params.LandscapeKeyboardRect_ = defaultRect;
    params.displayId_ = 1234;
    property->GetKeyboardLayoutParamsByScreenId(1, params); // should be no-op
    ASSERT_EQ(params.LandscapeKeyboardRect_, defaultRect);

    KeyboardLayoutParams insertedParams;
    insertedParams.LandscapeKeyboardRect_ = { 5, 6, 7, 8 };
    insertedParams.displayId_ = 5678;
    property->AddKeyboardLayoutParams(1, insertedParams);
    ASSERT_EQ(property->keyboardLayoutParamsMap_.size(), 1);
    property->GetKeyboardLayoutParamsByScreenId(1, params);
    EXPECT_EQ(params.LandscapeKeyboardRect_, insertedParams.LandscapeKeyboardRect_);
    EXPECT_EQ(params.displayId_, insertedParams.displayId_);
}

/**
 * @tc.name: IsSameForceSplitConfig01
 * @tc.desc: Test IsSameForceSplitConfig when both containsConfig_ are false
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, IsSameForceSplitConfig01, TestSize.Level1)
{
    AppForceLandscapeConfig preconfig;
    preconfig.containsConfig_ = false;

    AppForceLandscapeConfig config;
    config.containsConfig_ = false;

    bool result = AppForceLandscapeConfig::IsSameForceSplitConfig(preconfig, config);
    EXPECT_EQ(result, true);
}

/**
 * @tc.name: IsSameForceSplitConfig02
 * @tc.desc: Test IsSameForceSplitConfig when containsConfig_ is true and isRouter_ matches
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, IsSameForceSplitConfig02, TestSize.Level1)
{
    AppForceLandscapeConfig preconfig;
    preconfig.containsConfig_ = true;
    preconfig.isRouter_ = true;

    AppForceLandscapeConfig config;
    config.containsConfig_ = true;
    config.isRouter_ = true;

    bool result = AppForceLandscapeConfig::IsSameForceSplitConfig(preconfig, config);
    EXPECT_EQ(result, true);
}

/**
 * @tc.name: IsSameForceSplitConfig03
 * @tc.desc: Test IsSameForceSplitConfig when containsConfig_ differs
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, IsSameForceSplitConfig03, TestSize.Level1)
{
    AppForceLandscapeConfig preconfig;
    preconfig.containsConfig_ = true;

    AppForceLandscapeConfig config;
    config.containsConfig_ = false;

    bool result = AppForceLandscapeConfig::IsSameForceSplitConfig(preconfig, config);
    EXPECT_EQ(result, false);
}

/**
 * @tc.name: IsSameForceSplitConfig04
 * @tc.desc: Test IsSameForceSplitConfig when containsConfig_ is true but isRouter_ differs
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, IsSameForceSplitConfig04, TestSize.Level1)
{
    AppForceLandscapeConfig preconfig;
    preconfig.containsConfig_ = true;
    preconfig.isRouter_ = true;

    AppForceLandscapeConfig config;
    config.containsConfig_ = true;
    config.isRouter_ = false;

    bool result = AppForceLandscapeConfig::IsSameForceSplitConfig(preconfig, config);
    EXPECT_EQ(result, false);
}

/**
 * @tc.name: IsSameForceSplitConfig05
 * @tc.desc: Test IsSameForceSplitConfig when containsConfig_ is true and all fields match
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, IsSameForceSplitConfig05, TestSize.Level1)
{
    AppForceLandscapeConfig preconfig;
    preconfig.containsConfig_ = true;
    preconfig.isRouter_ = false;
    preconfig.configJsonStr_ = "config1";

    AppForceLandscapeConfig config;
    config.containsConfig_ = true;
    config.isRouter_ = false;
    config.configJsonStr_ = "config1";

    bool result = AppForceLandscapeConfig::IsSameForceSplitConfig(preconfig, config);
    EXPECT_EQ(result, true);
}

/**
 * @tc.name: IsSameForceSplitConfig06
 * @tc.desc: Test IsSameForceSplitConfig when containsConfig_ is true but configJsonStr_ differs
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, IsSameForceSplitConfig06, TestSize.Level1)
{
    AppForceLandscapeConfig preconfig;
    preconfig.containsConfig_ = true;
    preconfig.isRouter_ = true;
    preconfig.configJsonStr_ = "config1";

    AppForceLandscapeConfig config;
    config.containsConfig_ = true;
    config.isRouter_ = true;
    config.configJsonStr_ = "config2";

    bool result = AppForceLandscapeConfig::IsSameForceSplitConfig(preconfig, config);
    EXPECT_EQ(result, false);
}

/**
 * @tc.name: IsSameForceSplitConfig07
 * @tc.desc: Test IsSameForceSplitConfig when both containsConfig_ are false but other fields differ
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, IsSameForceSplitConfig07, TestSize.Level1)
{
    AppForceLandscapeConfig preconfig;
    preconfig.containsConfig_ = false;
    preconfig.isRouter_ = true;
    preconfig.configJsonStr_ = "config1";

    AppForceLandscapeConfig config;
    config.containsConfig_ = false;
    config.isRouter_ = false;
    config.configJsonStr_ = "config2";

    bool result = AppForceLandscapeConfig::IsSameForceSplitConfig(preconfig, config);
    EXPECT_EQ(result, true);
}

/**
 * @tc.name: AppForceLandscapeConfigMarshalling01
 * @tc.desc: Marshalling and Unmarshalling carry lastWideDragRatio_ and lastSquareDragRatio_
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, AppForceLandscapeConfigMarshalling01, TestSize.Level1)
{
    AppForceLandscapeConfig config;
    config.configJsonStr_ = "{\"split\": \"half\"}";
    config.isRouter_ = true;
    config.containsConfig_ = true;
    config.lastWideDragRatio_ = 0.5f;
    config.lastSquareDragRatio_ = 0.75f;

    MessageParcel parcel;
    ASSERT_TRUE(config.Marshalling(parcel));

    std::unique_ptr<AppForceLandscapeConfig> unmarshalled(AppForceLandscapeConfig::Unmarshalling(parcel));
    ASSERT_NE(unmarshalled, nullptr);
    EXPECT_EQ(unmarshalled->configJsonStr_, config.configJsonStr_);
    EXPECT_EQ(unmarshalled->isRouter_, config.isRouter_);
    EXPECT_EQ(unmarshalled->containsConfig_, config.containsConfig_);
    EXPECT_FLOAT_EQ(unmarshalled->lastWideDragRatio_, 0.5f);
    EXPECT_FLOAT_EQ(unmarshalled->lastSquareDragRatio_, 0.75f);
}

/**
 * @tc.name: SetAppBufferReady
 * @tc.desc: SetAppBufferReady
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetAppBufferReady, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    bool appBufferReady = true;
    property->SetAppBufferReady(appBufferReady);
    auto result = property->IsAppBufferReady();
    ASSERT_EQ(result, appBufferReady);
}

/**
 * @tc.name: SetZLevelAboveParentLoosened
 * @tc.desc: test SetZLevelAboveParentLoosened and IsSubWindowZLevelAboveParentLoosened
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetZLevelAboveParentLoosened, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    property->SetZLevelAboveParentLoosened(true);
    ASSERT_EQ(true, property->IsSubWindowZLevelAboveParentLoosened());
    property->SetZLevelAboveParentLoosened(false);
    ASSERT_EQ(false, property->IsSubWindowZLevelAboveParentLoosened());
}

/**
 * @tc.name: SetZLevelAboveParentLoosenedDefault
 * @tc.desc: test default value of ZLevelAboveParentLoosened
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetZLevelAboveParentLoosenedDefault, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    ASSERT_EQ(false, property->IsSubWindowZLevelAboveParentLoosened());
}

/**
 * @tc.name: CopyFromZLevelAboveParentLoosened
 * @tc.desc: test CopyFrom with ZLevelAboveParentLoosened
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, CopyFromZLevelAboveParentLoosened, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    property->SetZLevelAboveParentLoosened(true);

    WindowSessionProperty targetProperty;
    targetProperty.CopyFrom(property);
    ASSERT_EQ(true, targetProperty.IsSubWindowZLevelAboveParentLoosened());
}

/**
 * @tc.name: MarshallingUnmarshallingZLevelAboveParentLoosened
 * @tc.desc: test Marshalling and Unmarshalling with ZLevelAboveParentLoosened
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, MarshallingUnmarshallingZLevelAboveParentLoosened, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(property, nullptr);
    property->SetZLevelAboveParentLoosened(true);
    property->SetPersistentId(100);

    Parcel parcel;
    bool ret = property->Marshalling(parcel);
    ASSERT_EQ(true, ret);

    sptr<WindowSessionProperty> targetProperty = property->Unmarshalling(parcel);
    ASSERT_NE(targetProperty, nullptr);
    ASSERT_EQ(true, targetProperty->IsSubWindowZLevelAboveParentLoosened());
}

/**
 * @tc.name: UnmarshallingFvTemplateInfo
 * @tc.desc: UnmarshallingFvTemplateInfo test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, UnmarshallingFvTemplateInfo, TestSize.Level1)
{
    Parcel parcel = Parcel();
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    EXPECT_NE(nullptr, property);
    property->SetWindowType(WindowType::WINDOW_TYPE_FV);
    EXPECT_EQ(WindowType::WINDOW_TYPE_FV, property->GetWindowType());
    FloatViewTemplateInfo fvTemplateInfo;
    fvTemplateInfo.bindWindowId_ = 1;
    property->SetFvTemplateInfo(fvTemplateInfo);
    property->MarshallingFvTemplateInfo(parcel);
    property->UnmarshallingFvTemplateInfo(parcel, property);
    EXPECT_EQ(property->GetFvTemplateInfo().bindWindowId_, fvTemplateInfo.bindWindowId_);
}

/**
 * @tc.name: SetForceSplitEnable001
 * @tc.desc: SetForceSplitEnable and GetForceSplitEnable test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetForceSplitEnable001, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);

    property->SetForceSplitEnable(true);
    ASSERT_EQ(property->GetForceSplitEnable(), true);

    property->SetForceSplitEnable(false);
    ASSERT_EQ(property->GetForceSplitEnable(), false);
}

/**
 * @tc.name: SetSelectMode001
 * @tc.desc: SetSelectMode and GetSelectMode test with WIDE_MODE
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetSelectMode001, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);

    property->SetSelectMode(SelectMode::WIDE_MODE);
    ASSERT_EQ(property->GetSelectMode(), SelectMode::WIDE_MODE);
}

/**
 * @tc.name: SetSelectMode002
 * @tc.desc: SetSelectMode and GetSelectMode test with SQUARE_MODE
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetSelectMode002, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);

    property->SetSelectMode(SelectMode::SQUARE_MODE);
    ASSERT_EQ(property->GetSelectMode(), SelectMode::SQUARE_MODE);
}

/**
 * @tc.name: SetSelectMode003
 * @tc.desc: SetSelectMode and GetSelectMode test with INVALID_MODE
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetSelectMode003, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);

    property->SetSelectMode(SelectMode::INVALID_MODE);
    ASSERT_EQ(property->GetSelectMode(), SelectMode::INVALID_MODE);
}

/**
 * @tc.name: SetHookWindowInfo001
 * @tc.desc: SetHookWindowInfo and GetHookWindowInfo test
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetHookWindowInfo001, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);

    HookWindowInfo hookInfo;
    hookInfo.enableHookWindow = true;
    hookInfo.widthHookRatio = 0.5f;
    hookInfo.drawableRectHook = true;

    property->SetHookWindowInfo(hookInfo);
    auto retInfo = property->GetHookWindowInfo();
    ASSERT_EQ(retInfo.enableHookWindow, true);
    ASSERT_EQ(retInfo.widthHookRatio, 0.5f);
    ASSERT_EQ(retInfo.drawableRectHook, true);
}

/**
 * @tc.name: MarshallingHookWindowInfo001
 * @tc.desc: test MarshallingHookWindowInfo
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, MarshallingHookWindowInfo001, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);

    HookWindowInfo hookInfo;
    hookInfo.enableHookWindow = true;
    hookInfo.widthHookRatio = 0.6f;
    property->SetHookWindowInfo(hookInfo);

    Parcel parcel;
    bool ret = property->MarshallingHookWindowInfo(parcel);
    ASSERT_EQ(true, ret);
}

/**
 * @tc.name: UnmarshallingHookWindowInfo001
 * @tc.desc: test UnmarshallingHookWindowInfo
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, UnmarshallingHookWindowInfo001, TestSize.Level1)
{
    Parcel parcel;
    HookWindowInfo hookInfo;
    hookInfo.enableHookWindow = true;
    hookInfo.widthHookRatio = 0.7f;
    parcel.WriteParcelable(&hookInfo);

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);

    WindowSessionProperty::UnmarshallingHookWindowInfo(parcel, property);
    auto retInfo = property->GetHookWindowInfo();
    ASSERT_EQ(retInfo.enableHookWindow, true);
    ASSERT_EQ(retInfo.widthHookRatio, 0.7f);
}

/**
 * @tc.name: UnmarshallingHookWindowInfo002
 * @tc.desc: test UnmarshallingHookWindowInfo with nullptr hookWindowInfo
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, UnmarshallingHookWindowInfo002, TestSize.Level1)
{
    Parcel parcel;
    // Do not write any HookWindowInfo, ReadParcelable will return nullptr

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);

    // Set initial value
    HookWindowInfo initialInfo;
    initialInfo.enableHookWindow = true;
    initialInfo.widthHookRatio = 0.5f;
    property->SetHookWindowInfo(initialInfo);

    // Call UnmarshallingHookWindowInfo with empty parcel
    WindowSessionProperty::UnmarshallingHookWindowInfo(parcel, property);

    // Property should remain unchanged when ReadParcelable returns nullptr
    auto retInfo = property->GetHookWindowInfo();
    ASSERT_EQ(retInfo.enableHookWindow, true);
    ASSERT_EQ(retInfo.widthHookRatio, 0.5f);
}

/**
 * @tc.name: MarshallingUnmarshallingWithHookWindowInfo
 * @tc.desc: test Marshalling and Unmarshalling with HookWindowInfo
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, MarshallingUnmarshallingWithHookWindowInfo, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetPersistentId(100);

    HookWindowInfo hookInfo;
    hookInfo.enableHookWindow = true;
    hookInfo.widthHookRatio = 0.8f;
    hookInfo.drawableRectHook = true;
    property->SetHookWindowInfo(hookInfo);
    property->SetForceSplitEnable(true);

    Parcel parcel;
    bool ret = property->Marshalling(parcel);
    ASSERT_EQ(true, ret);

    sptr<WindowSessionProperty> targetProperty = property->Unmarshalling(parcel);
    ASSERT_NE(targetProperty, nullptr);
    ASSERT_EQ(targetProperty->GetHookWindowInfo().enableHookWindow, true);
    ASSERT_EQ(targetProperty->GetHookWindowInfo().widthHookRatio, 0.8f);
    ASSERT_EQ(targetProperty->GetHookWindowInfo().drawableRectHook, true);
    ASSERT_EQ(targetProperty->GetForceSplitEnable(), true);
}

/**
 * @tc.name: GetWindowModeCompat001
 * @tc.desc: Non-SPLIT mode returns original window mode
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetWindowModeCompat001, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetWindowMode(WindowMode::WINDOW_MODE_FULLSCREEN);
    property->SetWindowModeInfo(WindowModeInfo{ WindowMode::WINDOW_MODE_FULLSCREEN });
    EXPECT_EQ(property->GetWindowModeCompat(), WindowMode::WINDOW_MODE_FULLSCREEN);

    property->SetWindowMode(WindowMode::WINDOW_MODE_FLOATING);
    property->SetWindowModeInfo(WindowModeInfo{ WindowMode::WINDOW_MODE_FLOATING });
    EXPECT_EQ(property->GetWindowModeCompat(), WindowMode::WINDOW_MODE_FLOATING);

    property->SetWindowMode(WindowMode::WINDOW_MODE_SPLIT_PRIMARY);
    property->SetWindowModeInfo(WindowModeInfo{ WindowMode::WINDOW_MODE_SPLIT_PRIMARY });
    EXPECT_EQ(property->GetWindowModeCompat(), WindowMode::WINDOW_MODE_SPLIT_PRIMARY);
}

/**
 * @tc.name: GetWindowModeCompat002
 * @tc.desc: SPLIT mode with TWO_WINDOW_HORIZONTAL and PRIMARY index maps to SPLIT_PRIMARY
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetWindowModeCompat002, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetWindowMode(WindowMode::WINDOW_MODE_SPLIT);
    WindowModeInfo splitInfo;
    splitInfo.windowMode = WindowMode::WINDOW_MODE_SPLIT;
    splitInfo.splitStyle = SplitStyle::TWO_WINDOW_HORIZONTAL;
    splitInfo.splitIndex = SPLIT_INDEX_PRIMARY;
    property->SetWindowModeInfo(splitInfo);
    EXPECT_EQ(property->GetWindowModeCompat(), WindowMode::WINDOW_MODE_SPLIT_PRIMARY);
}

/**
 * @tc.name: GetWindowModeCompat003
 * @tc.desc: SPLIT mode with TWO_WINDOW_VERTICAL and SECONDARY index maps to SPLIT_SECONDARY
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetWindowModeCompat003, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetWindowMode(WindowMode::WINDOW_MODE_SPLIT);
    WindowModeInfo splitInfo;
    splitInfo.windowMode = WindowMode::WINDOW_MODE_SPLIT;
    splitInfo.splitStyle = SplitStyle::TWO_WINDOW_VERTICAL;
    splitInfo.splitIndex = SPLIT_INDEX_SECONDARY;
    property->SetWindowModeInfo(splitInfo);
    EXPECT_EQ(property->GetWindowModeCompat(), WindowMode::WINDOW_MODE_SPLIT_SECONDARY);
}

/**
 * @tc.name: GetWindowModeCompat004
 * @tc.desc: SPLIT mode with non-TWO_WINDOW style returns original mode
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetWindowModeCompat004, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetWindowMode(WindowMode::WINDOW_MODE_SPLIT);
    WindowModeInfo splitInfo;
    splitInfo.windowMode = WindowMode::WINDOW_MODE_SPLIT;
    splitInfo.splitStyle = SplitStyle::THREE_WINDOW_HORIZONTAL;
    splitInfo.splitIndex = SPLIT_INDEX_PRIMARY;
    property->SetWindowModeInfo(splitInfo);
    // THREE_WINDOW_HORIZONTAL is not TWO_WINDOW_HORIZONTAL/VERTICAL, return original
    EXPECT_EQ(property->GetWindowModeCompat(), WindowMode::WINDOW_MODE_SPLIT);
}

/**
 * @tc.name: GetWindowModeCompat005
 * @tc.desc: SPLIT mode with invalid splitIndex returns original mode
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, GetWindowModeCompat005, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetWindowMode(WindowMode::WINDOW_MODE_SPLIT);
    WindowModeInfo splitInfo;
    splitInfo.windowMode = WindowMode::WINDOW_MODE_SPLIT;
    splitInfo.splitStyle = SplitStyle::TWO_WINDOW_HORIZONTAL;
    splitInfo.splitIndex = 99; // Invalid index
    property->SetWindowModeInfo(splitInfo);
    EXPECT_EQ(property->GetWindowModeCompat(), WindowMode::WINDOW_MODE_SPLIT);
}

/**
 * @tc.name: SetTitleAndDockHoverEnabled
 * @tc.desc: SetTitleAndDockHoverEnabled
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, SetTitleAndDockHoverEnabled, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    EXPECT_EQ(property->GetTitleHoverShowEnabled(), true);
    EXPECT_EQ(property->GetDockHoverShowEnabled(), true);

    property->SetTitleAndDockHoverEnabled(true, false);
    EXPECT_EQ(property->GetTitleHoverShowEnabled(), true);
    EXPECT_EQ(property->GetDockHoverShowEnabled(), false);

    property->SetTitleAndDockHoverEnabled(false, true);
    EXPECT_EQ(property->GetTitleHoverShowEnabled(), false);
    EXPECT_EQ(property->GetDockHoverShowEnabled(), true);

    property->SetTitleAndDockHoverEnabled(false, false);
    EXPECT_EQ(property->GetTitleHoverShowEnabled(), false);
    EXPECT_EQ(property->GetDockHoverShowEnabled(), false);
}

/**
 * @tc.name: MarshallingSupportWindowModes001
 * @tc.desc: test MarshallingSupportWindowModes
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, MarshallingSupportWindowModes001, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);

    std::vector<AppExecFwk::SupportWindowMode> supportedWindowModes;
    supportedWindowModes.emplace_back(static_cast<AppExecFwk::SupportWindowMode>(0));
    supportedWindowModes.emplace_back(static_cast<AppExecFwk::SupportWindowMode>(0));
    supportedWindowModes.emplace_back(static_cast<AppExecFwk::SupportWindowMode>(0));
    supportedWindowModes.emplace_back(static_cast<AppExecFwk::SupportWindowMode>(0));
    supportedWindowModes.emplace_back(static_cast<AppExecFwk::SupportWindowMode>(0));
    property->SetSupportedWindowModes(supportedWindowModes);

    Parcel parcel;
    bool ret = property->MarshallingSupportWindowModes(parcel);
    EXPECT_EQ(ret, false);
}

/**
 * @tc.name: MarshallingSupportWindowModes002
 * @tc.desc: test MarshallingSupportWindowModes
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, MarshallingSupportWindowModes002, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);

    std::vector<AppExecFwk::SupportWindowMode> supportedWindowModes;
    supportedWindowModes.emplace_back(static_cast<AppExecFwk::SupportWindowMode>(0));
    property->SetSupportedWindowModes(supportedWindowModes);

    Parcel parcel;
    bool ret = property->MarshallingSupportWindowModes(parcel);
    EXPECT_EQ(true, ret);
}

/**
 * @tc.name: UnmarshallingSupportWindowModes001
 * @tc.desc: test UnmarshallingSupportWindowModes
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, UnmarshallingSupportWindowModes001, TestSize.Level1)
{
    Parcel parcel;

    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);

    WindowSessionProperty::UnmarshallingSupportWindowModes(parcel, property);
    std::vector<AppExecFwk::SupportWindowMode> supportModeResult;
    property->GetSupportedWindowModes(supportModeResult);
    EXPECT_EQ(supportModeResult.size(), 0);
}

/**
 * @tc.name: UnmarshallingSupportWindowModes002
 * @tc.desc: test UnmarshallingSupportWindowModes
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, UnmarshallingSupportWindowModes002, TestSize.Level1)
{
    Parcel parcel;
    parcel.WriteUint32(-1);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);

    WindowSessionProperty::UnmarshallingSupportWindowModes(parcel, property);
    std::vector<AppExecFwk::SupportWindowMode> supportModeResult;
    property->GetSupportedWindowModes(supportModeResult);
    EXPECT_EQ(supportModeResult.size(), 0);
}

/**
 * @tc.name: UnmarshallingSupportWindowModes003
 * @tc.desc: test UnmarshallingSupportWindowModes
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, UnmarshallingSupportWindowModes003, TestSize.Level1)
{
    Parcel parcel;
    parcel.WriteUint32(5);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);

    WindowSessionProperty::UnmarshallingSupportWindowModes(parcel, property);
    std::vector<AppExecFwk::SupportWindowMode> supportModeResult;
    property->GetSupportedWindowModes(supportModeResult);
    EXPECT_EQ(supportModeResult.size(), 0);
}

/**
 * @tc.name: UnmarshallingSupportWindowModes004
 * @tc.desc: test UnmarshallingSupportWindowModes
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, UnmarshallingSupportWindowModes004, TestSize.Level1)
{
    Parcel parcel;
    parcel.WriteUint32(1);
    parcel.WriteInt32(0);
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);

    WindowSessionProperty::UnmarshallingSupportWindowModes(parcel, property);
    std::vector<AppExecFwk::SupportWindowMode> supportModeResult;
    property->GetSupportedWindowModes(supportModeResult);
    EXPECT_EQ(supportModeResult.size(), 1);
}

/**
 * @tc.name: LastDragRatioMap001
 * @tc.desc: SetLastDragRatio, SetLastDragRatioMap and GetLastDragRatioMap
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, LastDragRatioMap001, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);

    EXPECT_EQ(property->GetLastDragRatioMap().size(), 0);

    property->SetLastDragRatio(SelectMode::WIDE_MODE, 0.4f);
    property->SetLastDragRatio(SelectMode::SQUARE_MODE, 0.6f);
    property->SetLastDragRatio(SelectMode::WIDE_MODE, 0.75f);
    auto lastDragRatioMap = property->GetLastDragRatioMap();
    EXPECT_EQ(lastDragRatioMap.size(), 2);
    EXPECT_FLOAT_EQ(lastDragRatioMap[SelectMode::WIDE_MODE], 0.75f);
    EXPECT_FLOAT_EQ(lastDragRatioMap[SelectMode::SQUARE_MODE], 0.6f);

    property->SetLastDragRatioMap({
        { SelectMode::WIDE_MODE, 0.5f },
        { SelectMode::INVALID_MODE, 0.9f },
    });
    lastDragRatioMap = property->GetLastDragRatioMap();
    EXPECT_EQ(lastDragRatioMap.size(), 2);
    EXPECT_EQ(lastDragRatioMap.count(SelectMode::SQUARE_MODE), 0);
    EXPECT_FLOAT_EQ(lastDragRatioMap[SelectMode::WIDE_MODE], 0.5f);
    EXPECT_FLOAT_EQ(lastDragRatioMap[SelectMode::INVALID_MODE], 0.9f);

    lastDragRatioMap[SelectMode::WIDE_MODE] = 0.1f;
    EXPECT_FLOAT_EQ(property->GetLastDragRatioMap()[SelectMode::WIDE_MODE], 0.5f);

    property->SetLastDragRatioMap({});
    EXPECT_EQ(property->GetLastDragRatioMap().size(), 0);
}

/**
 * @tc.name: MarshallingUnmarshallingSelectModeAndLastDragRatio001
 * @tc.desc: selectMode and lastDragRatioMap roundtrip through Marshalling/Unmarshalling
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, MarshallingUnmarshallingSelectModeAndLastDragRatio001, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetSelectMode(SelectMode::SQUARE_MODE);
    property->SetLastDragRatioMap({
        { SelectMode::WIDE_MODE, 0.5f },
        { SelectMode::SQUARE_MODE, 0.6f },
    });

    Parcel parcel;
    ASSERT_EQ(true, property->Marshalling(parcel));
    sptr<WindowSessionProperty> targetProperty = property->Unmarshalling(parcel);
    ASSERT_NE(nullptr, targetProperty);
    EXPECT_EQ(SelectMode::SQUARE_MODE, targetProperty->GetSelectMode());
    auto lastDragRatioMap = targetProperty->GetLastDragRatioMap();
    EXPECT_EQ(2, lastDragRatioMap.size());
    EXPECT_FLOAT_EQ(0.5f, lastDragRatioMap[SelectMode::WIDE_MODE]);
    EXPECT_FLOAT_EQ(0.6f, lastDragRatioMap[SelectMode::SQUARE_MODE]);
}

/**
 * @tc.name: MarshallingUnmarshallingSelectModeAndLastDragRatio002
 * @tc.desc: defensive unmarshalling: out-of-range selectMode and oversize/invalid lastDragRatioMap entries
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, MarshallingUnmarshallingSelectModeAndLastDragRatio002, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    // out-of-range selectMode falls back to default INVALID_MODE
    property->SetSelectMode(static_cast<SelectMode>(99));
    // oversize map (size > LAST_DRAG_RATIO_MAP_MAX_SIZE) is dropped as a whole
    property->SetLastDragRatioMap({
        { SelectMode::WIDE_MODE, 0.5f },
        { SelectMode::SQUARE_MODE, 0.75f },
        { SelectMode::INVALID_MODE, 0.9f },
        { static_cast<SelectMode>(99), 0.1f },
    });

    Parcel parcel;
    ASSERT_EQ(true, property->Marshalling(parcel));
    sptr<WindowSessionProperty> targetProperty = property->Unmarshalling(parcel);
    ASSERT_NE(nullptr, targetProperty);
    EXPECT_EQ(SelectMode::INVALID_MODE, targetProperty->GetSelectMode());
    EXPECT_EQ(0, targetProperty->GetLastDragRatioMap().size());

    // valid-size map: entries outside WIDE/SQUARE whitelist are skipped, others are kept
    sptr<WindowSessionProperty> property2 = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property2);
    property2->SetLastDragRatioMap({
        { SelectMode::WIDE_MODE, 0.5f },
        { SelectMode::INVALID_MODE, 0.9f },
    });
    Parcel parcel2;
    ASSERT_EQ(true, property2->Marshalling(parcel2));
    sptr<WindowSessionProperty> targetProperty2 = property2->Unmarshalling(parcel2);
    ASSERT_NE(nullptr, targetProperty2);
    auto lastDragRatioMap = targetProperty2->GetLastDragRatioMap();
    EXPECT_EQ(1, lastDragRatioMap.size());
    EXPECT_FLOAT_EQ(0.5f, lastDragRatioMap[SelectMode::WIDE_MODE]);
}

/**
 * @tc.name: MarshallingUnmarshallingSelectModeAndLastDragRatio003
 * @tc.desc: ratio outside [SMALL_SPLIT_RATIO, LARGE_SPLIT_RATIO] or NaN is skipped, bounds are kept
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, MarshallingUnmarshallingSelectModeAndLastDragRatio003, TestSize.Level1)
{
    // ratio above LARGE_SPLIT_RATIO is skipped, in-range entry kept
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetLastDragRatioMap({
        { SelectMode::WIDE_MODE, 0.75f },
        { SelectMode::SQUARE_MODE, 0.6f },
    });
    Parcel parcel;
    ASSERT_EQ(true, property->Marshalling(parcel));
    sptr<WindowSessionProperty> targetProperty = property->Unmarshalling(parcel);
    ASSERT_NE(nullptr, targetProperty);
    auto lastDragRatioMap = targetProperty->GetLastDragRatioMap();
    EXPECT_EQ(1, lastDragRatioMap.size());
    EXPECT_EQ(0, lastDragRatioMap.count(SelectMode::WIDE_MODE));
    EXPECT_FLOAT_EQ(0.6f, lastDragRatioMap[SelectMode::SQUARE_MODE]);

    // ratio below SMALL_SPLIT_RATIO is skipped
    sptr<WindowSessionProperty> property2 = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property2);
    property2->SetLastDragRatioMap({
        { SelectMode::WIDE_MODE, 0.2f },
        { SelectMode::SQUARE_MODE, 0.5f },
    });
    Parcel parcel2;
    ASSERT_EQ(true, property2->Marshalling(parcel2));
    sptr<WindowSessionProperty> targetProperty2 = property2->Unmarshalling(parcel2);
    ASSERT_NE(nullptr, targetProperty2);
    lastDragRatioMap = targetProperty2->GetLastDragRatioMap();
    EXPECT_EQ(1, lastDragRatioMap.size());
    EXPECT_EQ(0, lastDragRatioMap.count(SelectMode::WIDE_MODE));
    EXPECT_FLOAT_EQ(0.5f, lastDragRatioMap[SelectMode::SQUARE_MODE]);

    // NaN ratio is skipped
    sptr<WindowSessionProperty> property3 = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property3);
    property3->SetLastDragRatioMap({
        { SelectMode::WIDE_MODE, std::numeric_limits<float>::quiet_NaN() },
        { SelectMode::SQUARE_MODE, 0.6f },
    });
    Parcel parcel3;
    ASSERT_EQ(true, property3->Marshalling(parcel3));
    sptr<WindowSessionProperty> targetProperty3 = property3->Unmarshalling(parcel3);
    ASSERT_NE(nullptr, targetProperty3);
    lastDragRatioMap = targetProperty3->GetLastDragRatioMap();
    EXPECT_EQ(1, lastDragRatioMap.size());
    EXPECT_EQ(0, lastDragRatioMap.count(SelectMode::WIDE_MODE));

    // boundary ratios SMALL_SPLIT_RATIO / LARGE_SPLIT_RATIO are kept
    sptr<WindowSessionProperty> property4 = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property4);
    property4->SetLastDragRatioMap({
        { SelectMode::WIDE_MODE, SMALL_SPLIT_RATIO },
        { SelectMode::SQUARE_MODE, LARGE_SPLIT_RATIO },
    });
    Parcel parcel4;
    ASSERT_EQ(true, property4->Marshalling(parcel4));
    sptr<WindowSessionProperty> targetProperty4 = property4->Unmarshalling(parcel4);
    ASSERT_NE(nullptr, targetProperty4);
    lastDragRatioMap = targetProperty4->GetLastDragRatioMap();
    EXPECT_EQ(2, lastDragRatioMap.size());
    EXPECT_FLOAT_EQ(SMALL_SPLIT_RATIO, lastDragRatioMap[SelectMode::WIDE_MODE]);
    EXPECT_FLOAT_EQ(LARGE_SPLIT_RATIO, lastDragRatioMap[SelectMode::SQUARE_MODE]);
}

/**
 * @tc.name: CopyFromSelectModeAndLastDragRatio
 * @tc.desc: test CopyFrom with selectMode and lastDragRatioMap
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, CopyFromSelectModeAndLastDragRatio, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetSelectMode(SelectMode::WIDE_MODE);
    property->SetLastDragRatioMap({
        { SelectMode::WIDE_MODE, 0.5f },
        { SelectMode::SQUARE_MODE, 0.6f },
    });

    WindowSessionProperty targetProperty;
    targetProperty.CopyFrom(property);
    EXPECT_EQ(SelectMode::WIDE_MODE, targetProperty.GetSelectMode());
    auto lastDragRatioMap = targetProperty.GetLastDragRatioMap();
    EXPECT_EQ(2, lastDragRatioMap.size());
    EXPECT_FLOAT_EQ(0.5f, lastDragRatioMap[SelectMode::WIDE_MODE]);
    EXPECT_FLOAT_EQ(0.6f, lastDragRatioMap[SelectMode::SQUARE_MODE]);
}

/**
 * @tc.name: UnmarshallingLastDragRatioMapDefensive
 * @tc.desc: UnmarshallingLastDragRatioMap drops data on exhausted/oversize/truncated parcel
 * @tc.type: FUNC
 */
HWTEST_F(WindowSessionPropertyTest, UnmarshallingLastDragRatioMapDefensive, TestSize.Level1)
{
    sptr<WindowSessionProperty> property = sptr<WindowSessionProperty>::MakeSptr();
    ASSERT_NE(nullptr, property);
    property->SetLastDragRatio(SelectMode::WIDE_MODE, 0.5f);

    // size read fails on exhausted parcel: existing map is untouched
    Parcel emptyParcel;
    WindowSessionProperty::UnmarshallingLastDragRatioMap(emptyParcel, property);
    EXPECT_EQ(1, property->GetLastDragRatioMap().size());

    // oversize map: dropped as a whole
    Parcel oversizeParcel;
    oversizeParcel.WriteUint32(LAST_DRAG_RATIO_MAP_MAX_SIZE + 1);
    for (uint32_t i = 0; i <= LAST_DRAG_RATIO_MAP_MAX_SIZE; i++) {
        oversizeParcel.WriteUint32(static_cast<uint32_t>(SelectMode::WIDE_MODE));
        oversizeParcel.WriteFloat(0.6f);
    }
    WindowSessionProperty::UnmarshallingLastDragRatioMap(oversizeParcel, property);
    EXPECT_EQ(1, property->GetLastDragRatioMap().size());
    EXPECT_FLOAT_EQ(0.5f, property->GetLastDragRatioMap()[SelectMode::WIDE_MODE]);

    // truncated entries (size=2 but only one entry present): drop whole map, no partial write
    Parcel truncatedParcel;
    truncatedParcel.WriteUint32(2);
    truncatedParcel.WriteUint32(static_cast<uint32_t>(SelectMode::SQUARE_MODE));
    truncatedParcel.WriteFloat(0.6f);
    WindowSessionProperty::UnmarshallingLastDragRatioMap(truncatedParcel, property);
    EXPECT_EQ(1, property->GetLastDragRatioMap().size());
    EXPECT_EQ(0, property->GetLastDragRatioMap().count(SelectMode::SQUARE_MODE));
}
} // namespace
} // namespace Rosen
} // namespace OHOS
