/*
 * Copyright (c) 2023-2025 Huawei Device Co., Ltd.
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

#include <common/rs_rect.h>
#include <gtest/gtest.h>
#include <iremote_broker.h>
#include <iremote_object_mocker.h>
#include <transaction/rs_marshalling_helper.h>

#include "display_manager_adapter.h"
#include "display_manager_agent_default.h"
#include "fold_screen_state_internel.h"
#include "mock_message_parcel.h"
#include "scene_board_judgement.h"
#include "screen_session_manager/include/screen_session_manager.h"
#include "session_manager/include/scene_session_manager.h"
#include "zidl/screen_session_manager_proxy.h"
#include "motion_manager.h"
#include "mock_message_parcel.h"

using namespace testing;
using namespace testing::ext;

namespace {
    std::string g_logMsg;
    void MyLogCallback(const LogType type, const LogLevel level, const unsigned int domain, const char *tag,
        const char *msg)
    {
        g_logMsg = msg;
    }
}
namespace OHOS::Rosen {
class ScreenSessionManagerProxyTest : public testing::Test {
public:
    static void SetUpTestSuite();
    void SetUp() override;
    sptr<ScreenSessionManagerProxy> screenSessionManagerProxy;
};

void ScreenSessionManagerProxyTest::SetUpTestSuite()
{
}

void ScreenSessionManagerProxyTest::SetUp()
{
    if (screenSessionManagerProxy) {
        return;
    }

    sptr<IRemoteObject> impl = sptr<IRemoteObjectMocker>::MakeSptr();
    screenSessionManagerProxy = sptr<ScreenSessionManagerProxy>::MakeSptr(impl);
}

namespace {
/**
 * @tc.name: SetPrivacyStateByDisplayId
 * @tc.desc: SetPrivacyStateByDisplayId
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetPrivacyStateByDisplayId, TestSize.Level1)
{
    DisplayId id = 0;
    bool hasPrivate = false;

    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    std::function<void()> func = [&]()
    {
        std::unordered_map<DisplayId, bool> privacyBundleDisplayId = {{id, hasPrivate}};
        screenSessionManagerProxy->SetPrivacyStateByDisplayId(privacyBundleDisplayId);
    };
    func();
    EXPECT_TRUE(g_logMsg.find("failed") == std::string::npos &&
        g_logMsg.find("remote is null") == std::string::npos);
    g_logMsg.clear();
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetScreenPrivacyWindowList
 * @tc.desc: SetScreenPrivacyWindowList
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetScreenPrivacyWindowList, TestSize.Level1)
{
    DisplayId id = 0;
    std::vector<std::string> privacyWindowList{"win0", "win1"};

    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    std::function<void()> func = [&]()
    {
        screenSessionManagerProxy->SetScreenPrivacyWindowList(id, privacyWindowList);
    };
    func();
    EXPECT_TRUE(g_logMsg.find("failed") == std::string::npos &&
        g_logMsg.find("remote is null") == std::string::npos);
    g_logMsg.clear();
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetVirtualScreenBlackList
 * @tc.desc: SetVirtualScreenBlackList
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetVirtualScreenBlackList, TestSize.Level1)
{
    ScreenId id = 1001;
    std::vector<uint64_t> windowIdList{10, 20, 30};

    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    std::function<void()> func = [&]()
    {
        screenSessionManagerProxy->SetVirtualScreenBlackList(id, windowIdList);
    };
    func();
    EXPECT_TRUE(g_logMsg.find("failed") == std::string::npos &&
        g_logMsg.find("remote is null") == std::string::npos);
    g_logMsg.clear();
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetVirtualScreenBlackList02
 * @tc.desc: SetVirtualScreenBlackList with only two params
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetVirtualScreenBlackList02, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId id = 1001;
    std::vector<uint64_t> windowIdList{10, 20, 30};

    // remote == nullptr
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(nullptr);
    proxy->SetVirtualScreenBlackList(id, windowIdList);
    EXPECT_TRUE(g_logMsg.find("Remote is nullptr") != std::string::npos);

    // WriteInterfaceToken failed
    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    ASSERT_NE(proxy, nullptr);
    proxy->SetVirtualScreenBlackList(id, windowIdList);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);

    // Write screenId failed
    g_logMsg.clear();
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    proxy->SetVirtualScreenBlackList(id, windowIdList);
    EXPECT_TRUE(g_logMsg.find("Write screenId failed") != std::string::npos);

    // Write windowIdList failed
    g_logMsg.clear();
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64VectorErrorFlag(true);
    proxy->SetVirtualScreenBlackList(id, windowIdList);
    EXPECT_TRUE(g_logMsg.find("Write windowIdList failed") != std::string::npos);

    // SendRequest failed
    g_logMsg.clear();
    MockMessageParcel::ClearAllErrorFlag();
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    proxy->SetVirtualScreenBlackList(id, windowIdList);
    EXPECT_TRUE(g_logMsg.find("SendRequest failed") != std::string::npos);
    remoteMocker->SetRequestResult(ERR_NONE);

    // Pass all
    g_logMsg.clear();
    MockMessageParcel::ClearAllErrorFlag();
    proxy->SetVirtualScreenBlackList(id, windowIdList);
    EXPECT_TRUE(g_logMsg.find("failed") == std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetVirtualDisplayMuteFlag
 * @tc.desc: SetVirtualDisplayMuteFlag
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetVirtualDisplayMuteFlag, Function | SmallTest | Level1)
{
    ScreenId id = 1001;
    bool muteFlag = false;
    screenSessionManagerProxy->SetVirtualDisplayMuteFlag(id, muteFlag);
    auto screenSession = ScreenSessionManager::GetInstance().GetScreenSession(2000);
    EXPECT_EQ(screenSession, nullptr);
}

/**
 * @tc.name: ProxyForFreeze
 * @tc.desc: ProxyForFreeze
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, ProxyForFreeze, TestSize.Level1)
{
    const std::set<int32_t>& pidList = {1, 2, 3};
    bool isProxy = true;

    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->ProxyForFreeze(pidList, isProxy));
    } else {
        ASSERT_EQ(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->ProxyForFreeze(pidList, isProxy));
    }
}

/**
 * @tc.name: SetVirtualScreenStatus
 * @tc.desc: SetVirtualScreenStatus
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetVirtualScreenStatus, TestSize.Level1)
{
    ScreenId id = 1001;
    VirtualScreenStatus screenStatus = VirtualScreenStatus::VIRTUAL_SCREEN_PAUSE;

    bool expectation = true;
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_NE(expectation, screenSessionManagerProxy->SetVirtualScreenStatus(id, screenStatus));
    } else {
        EXPECT_NE(expectation, screenSessionManagerProxy->SetVirtualScreenStatus(id, screenStatus));
    }
}

/**
 * @tc.name: SetVirtualScreenSecurityExemption
 * @tc.desc: SetVirtualScreenSecurityExemption
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetVirtualScreenSecurityExemption, TestSize.Level1)
{
    ScreenId id = 1001;
    uint32_t pid = 1;
    std::vector<uint64_t> windowIdList{10, 20, 30};

    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->SetVirtualScreenSecurityExemption(id, pid, windowIdList));
    } else {
        ASSERT_EQ(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->SetVirtualScreenSecurityExemption(id, pid, windowIdList));
    }
}

/**
 * @tc.name: QueryMultiScreenCapture
 * @tc.desc: QueryMultiScreenCapture
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, QueryMultiScreenCapture, TestSize.Level1)
{
    MockMessageParcel::ClearAllErrorFlag();
    std::vector<ScreenId> displayIdList = {0};
    DMRect rect;
 
    // remote == nullptr
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(nullptr);
    proxy->QueryMultiScreenCapture(displayIdList, rect);
 
    // WriteInterfaceToken failed
    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    ASSERT_NE(proxy, nullptr);
    auto ret = proxy->QueryMultiScreenCapture(displayIdList, rect);
    EXPECT_EQ(DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED, ret);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);
 
    // WriteVector failed
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64VectorErrorFlag(true);
    ret = proxy->QueryMultiScreenCapture(displayIdList, rect);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    MockMessageParcel::SetWriteUint64VectorErrorFlag(false);
 
    // SendRequest failed
    ASSERT_NE(proxy, nullptr);
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    ret = proxy->QueryMultiScreenCapture(displayIdList, rect);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    remoteMocker->SetRequestResult(ERR_NONE);
 
    // No mock reply data; parsing reply
    MockMessageParcel::ClearAllErrorFlag();
    ret = proxy->QueryMultiScreenCapture(displayIdList, rect);
    EXPECT_NE(ret, DMError::DM_ERROR_IPC_FAILED);
}

/**
 * @tc.name: GetAllDisplayPhysicalResolution
 * @tc.desc: GetAllDisplayPhysicalResolution
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetAllDisplayPhysicalResolution, TestSize.Level1)
{
    MockMessageParcel::ClearAllErrorFlag();
    auto allSize = screenSessionManagerProxy->GetAllDisplayPhysicalResolution();
    ASSERT_TRUE(!allSize.empty());
}

/**
 * @tc.name: GetDefaultDisplayInfo
 * @tc.desc: GetDefaultDisplayInfo
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetDefaultDisplayInfo, TestSize.Level1)
{
    MockMessageParcel::ClearAllErrorFlag();
    auto res = screenSessionManagerProxy->GetDefaultDisplayInfo();
    ASSERT_EQ(res, nullptr);
}

/**
 * @tc.name: SetScreenActiveMode
 * @tc.desc: SetScreenActiveMode
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetScreenActiveMode, TestSize.Level1)
{
    ScreenId id = 1001;
    uint32_t modeId = 1;


    DMError res = DMError::DM_ERROR_NOT_SYSTEM_APP;
    std::function<void()> func = [&]()
    {
        res = screenSessionManagerProxy->SetScreenActiveMode(id, modeId);
    };
    func();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(res, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_EQ(res, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: SetVirtualPixelRatio
 * @tc.desc: SetVirtualPixelRatio
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetVirtualPixelRatio, TestSize.Level1)
{
    ScreenId id = 1001;
    float virtualPixelRatio = 1.0;


    DMError res = DMError::DM_ERROR_NOT_SYSTEM_APP;
    std::function<void()> func = [&]()
    {
        res = screenSessionManagerProxy->SetVirtualPixelRatio(id, virtualPixelRatio);
    };
    func();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(res, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_EQ(res, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: NotifyScreenConnectCompletion
 * @tc.desc: NotifyScreenConnectCompletion
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, NotifyScreenConnectCompletion, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId id = 1001;
 
    std::function<void()> func = [&]()
    {
        screenSessionManagerProxy->NotifyScreenConnectCompletion(id);
    };
    func();
    EXPECT_TRUE(g_logMsg.find("SendRequest failed") == std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetVirtualPixelRatioSystem
 * @tc.desc: SetVirtualPixelRatioSystem
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetVirtualPixelRatioSystem, TestSize.Level1)
{
    ScreenId id = 1001;
    float virtualPixelRatio = 1.0;


    DMError res = DMError::DM_ERROR_NOT_SYSTEM_APP;
    std::function<void()> func = [&]()
    {
        res = screenSessionManagerProxy->SetVirtualPixelRatioSystem(id, virtualPixelRatio);
    };
    func();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(res, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_EQ(res, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: SetDefaultDensityDpi
 * @tc.desc: SetDefaultDensityDpi
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetDefaultDensityDpi, TestSize.Level1)
{
    ScreenId id = 1001;
    float virtualPixelRatio = 1.0;


    DMError res = DMError::DM_ERROR_NOT_SYSTEM_APP;
    std::function<void()> func = [&]()
    {
        res = screenSessionManagerProxy->SetDefaultDensityDpi(id, virtualPixelRatio);
    };
    func();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(res, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_EQ(res, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: SetResolution
 * @tc.desc: SetResolution
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetResolution, TestSize.Level1)
{
    ScreenId id = 1001;
    uint32_t width = 1024;
    uint32_t height = 1024;
    float virtualPixelRatio = 1.0;


    DMError res = DMError::DM_ERROR_NOT_SYSTEM_APP;
    std::function<void()> func = [&]()
    {
        res = screenSessionManagerProxy->SetResolution(id, width, height, virtualPixelRatio);
    };
    func();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(res, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_EQ(res, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: GetDensityInCurResolution
 * @tc.desc: GetDensityInCurResolution
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetDensityInCurResolution, TestSize.Level1)
{
    ScreenId id = 1001;
    float virtualPixelRatio = 1.0;


    DMError res = DMError::DM_ERROR_NOT_SYSTEM_APP;
    std::function<void()> func = [&]()
    {
        res = screenSessionManagerProxy->GetDensityInCurResolution(id, virtualPixelRatio);
    };
    func();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(res, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_EQ(res, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: GetScreenColorGamut
 * @tc.desc: GetScreenColorGamut
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetScreenColorGamut, TestSize.Level1)
{
    ScreenId id = 1001;
    ScreenColorGamut colorGamut {0};


    DMError res = DMError::DM_ERROR_NOT_SYSTEM_APP;
    std::function<void()> func = [&]()
    {
        res = screenSessionManagerProxy->GetScreenColorGamut(id, colorGamut);
    };
    func();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(res, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_EQ(res, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: SetScreenColorGamut
 * @tc.desc: SetScreenColorGamut
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetScreenColorGamut, TestSize.Level1)
{
    ScreenId id = 1001;
    uint32_t colorGamut = 0;


    DMError res = DMError::DM_ERROR_NOT_SYSTEM_APP;
    std::function<void()> func = [&]()
    {
        res = screenSessionManagerProxy->SetScreenColorGamut(id, colorGamut);
    };
    func();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(res, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_EQ(res, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: GetScreenGamutMap
 * @tc.desc: GetScreenGamutMap
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetScreenGamutMap, TestSize.Level1)
{
    ScreenId id = 1001;
    ScreenGamutMap colorGamut;


    DMError res = DMError::DM_ERROR_NOT_SYSTEM_APP;
    std::function<void()> func = [&]()
    {
        res = screenSessionManagerProxy->GetScreenGamutMap(id, colorGamut);
    };
    func();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(res, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_EQ(res, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: SetScreenGamutMap
 * @tc.desc: SetScreenGamutMap
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetScreenGamutMap, TestSize.Level1)
{
    ScreenId id = 1001;
    ScreenGamutMap colorGamut {0};


    DMError res = DMError::DM_ERROR_NOT_SYSTEM_APP;
    std::function<void()> func = [&]()
    {
        res = screenSessionManagerProxy->SetScreenGamutMap(id, colorGamut);
    };
    func();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(res, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_EQ(res, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: SetScreenColorTransform
 * @tc.desc: SetScreenColorTransform
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetScreenColorTransform, TestSize.Level1)
{
    ScreenId id = 1001;


    DMError res = DMError::DM_ERROR_NOT_SYSTEM_APP;
    std::function<void()> func = [&]()
    {
        res = screenSessionManagerProxy->SetScreenColorTransform(id);
    };
    func();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(res, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_EQ(res, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: RSIOPluginRenderParamUpdate
 * @tc.desc: RSIOPluginRenderParamUpdate
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, RSIOPluginRenderParamUpdate, TestSize.Level1)
{
    DisplayId displayId = 0;
    std::vector<uint8_t> params = { 0x01, 0x02, 0x03 };

    DMError res = DMError::DM_ERROR_NOT_SYSTEM_APP;
    std::function<void()> func = [&]()
    {
        res = screenSessionManagerProxy->RSIOPluginRenderParamUpdate(displayId, params);
    };
    func();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(res, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_EQ(res, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: GetPixelFormat
 * @tc.desc: GetPixelFormat
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetPixelFormat, TestSize.Level1)
{
    ScreenId id = 1001;
    GraphicPixelFormat pixelFormat = GraphicPixelFormat {GRAPHIC_PIXEL_FMT_CLUT8};


    DMError res = DMError::DM_ERROR_NOT_SYSTEM_APP;
    std::function<void()> func = [&]()
    {
        res = screenSessionManagerProxy->GetPixelFormat(id, pixelFormat);
    };
    func();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(res, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_EQ(res, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: SetPixelFormat
 * @tc.desc: SetPixelFormat
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetPixelFormat, TestSize.Level1)
{
    ScreenId id = 1001;
    GraphicPixelFormat pixelFormat = GraphicPixelFormat {GRAPHIC_PIXEL_FMT_CLUT8};


    DMError res = DMError::DM_ERROR_NOT_SYSTEM_APP;
    std::function<void()> func = [&]()
    {
        res = screenSessionManagerProxy->SetPixelFormat(id, pixelFormat);
    };
    func();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(res, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_EQ(res, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: GetSupportedHDRFormats
 * @tc.desc: GetSupportedHDRFormats
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetSupportedHDRFormats, TestSize.Level1)
{
    ScreenId id = 1001;
    vector<ScreenHDRFormat> hdrFormats;


    DMError res = DMError::DM_ERROR_NOT_SYSTEM_APP;
    std::function<void()> func = [&]()
    {
        res = screenSessionManagerProxy->GetSupportedHDRFormats(id, hdrFormats);
    };
    func();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(res, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_EQ(res, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: GetScreenHDRFormat
 * @tc.desc: GetScreenHDRFormat
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetScreenHDRFormat, TestSize.Level1)
{
    ScreenId id = 1001;
    ScreenHDRFormat hdrFormatS {0};


    DMError res = DMError::DM_ERROR_NOT_SYSTEM_APP;
    std::function<void()> func = [&]()
    {
        res = screenSessionManagerProxy->GetScreenHDRFormat(id, hdrFormatS);
    };
    func();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(res, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_EQ(res, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: SetScreenHDRFormat
 * @tc.desc: SetScreenHDRFormat
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetScreenHDRFormat, TestSize.Level1)
{
    ScreenId id = 1001;
    ScreenHDRFormat hdrFormatS {0};


    DMError res = DMError::DM_ERROR_NOT_SYSTEM_APP;
    std::function<void()> func = [&]()
    {
        res = screenSessionManagerProxy->SetScreenHDRFormat(id, hdrFormatS);
    };
    func();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(res, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_EQ(res, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: RegisterDisplayManagerAgent
 * @tc.desc: RegisterDisplayManagerAgent
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, RegisterDisplayManagerAgent, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    DisplayManagerAgentType type = DisplayManagerAgentType::SCREEN_EVENT_LISTENER;
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_EQ(DMError::DM_OK, screenSessionManagerProxy->RegisterDisplayManagerAgent(displayManagerAgent, type));
    } else {
        EXPECT_NE(DMError::DM_OK, screenSessionManagerProxy->RegisterDisplayManagerAgent(displayManagerAgent, type));
    }
    displayManagerAgent = nullptr;
    EXPECT_EQ(DMError::DM_ERROR_INVALID_PARAM,
              screenSessionManagerProxy->RegisterDisplayManagerAgent(displayManagerAgent, type));
}

/**
 * @tc.name: UnregisterDisplayManagerAgent
 * @tc.desc: UnregisterDisplayManagerAgent
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, UnregisterDisplayManagerAgent, TestSize.Level1)
{
    sptr<IDisplayManagerAgent> displayManagerAgent = new DisplayManagerAgentDefault();
    DisplayManagerAgentType type = DisplayManagerAgentType::SCREEN_EVENT_LISTENER;
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_EQ(DMError::DM_OK, screenSessionManagerProxy->UnregisterDisplayManagerAgent(displayManagerAgent, type));
    } else {
        EXPECT_NE(DMError::DM_OK, screenSessionManagerProxy->UnregisterDisplayManagerAgent(displayManagerAgent, type));
    }
    displayManagerAgent = nullptr;
    EXPECT_EQ(DMError::DM_ERROR_INVALID_PARAM,
              screenSessionManagerProxy->UnregisterDisplayManagerAgent(displayManagerAgent, type));
}

/**
 * @tc.name: WakeUpBegin
 * @tc.desc: WakeUpBegin
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, WakeUpBegin, TestSize.Level1)
{
    PowerStateChangeReason reason {0};
    MockMessageParcel::ClearAllErrorFlag();
    EXPECT_EQ(false, screenSessionManagerProxy->WakeUpBegin(reason));
}

/**
 * @tc.name: WakeUpEnd
 * @tc.desc: WakeUpEnd
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, WakeUpEnd, TestSize.Level1)
{
    MockMessageParcel::ClearAllErrorFlag();
    EXPECT_EQ(false, screenSessionManagerProxy->WakeUpEnd());
}

/**
 * @tc.name: SuspendBegin
 * @tc.desc: SuspendBegin
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SuspendBegin, TestSize.Level1)
{
    PowerStateChangeReason reason {0};
    MockMessageParcel::ClearAllErrorFlag();
    EXPECT_EQ(false, screenSessionManagerProxy->SuspendBegin(reason));
}

/**
 * @tc.name: SuspendEnd
 * @tc.desc: SuspendEnd
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SuspendEnd, TestSize.Level1)
{
    MockMessageParcel::ClearAllErrorFlag();
    EXPECT_EQ(false, screenSessionManagerProxy->SuspendEnd());
}

/**
 * @tc.name: SetScreenPowerById
 * @tc.desc: SetScreenPowerById
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetScreenPowerById, TestSize.Level1)
{
    ScreenPowerState state {0};
    ScreenId id = 1001;
    PowerStateChangeReason reason {1};

    MockMessageParcel::ClearAllErrorFlag();
    EXPECT_EQ(false, screenSessionManagerProxy->SetScreenPowerById(id, state, reason));
}

/**
 * @tc.name: SetDisplayState
 * @tc.desc: SetDisplayState
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetDisplayState, TestSize.Level1)
{
    DisplayState state {1};
    MockMessageParcel::ClearAllErrorFlag();
    auto ret = screenSessionManagerProxy->SetDisplayState(state);
    ASSERT_EQ(ret, false);
}

/**
 * @tc.name: SetSpecifiedScreenPower
 * @tc.desc: SetSpecifiedScreenPower
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetSpecifiedScreenPower, TestSize.Level1)
{
    ScreenPowerState state {0};
    ScreenId id = 1001;
    PowerStateChangeReason reason {1};
    MockMessageParcel::ClearAllErrorFlag();
    EXPECT_EQ(false, screenSessionManagerProxy->SetSpecifiedScreenPower(id, state, reason));
}

/**
 * @tc.name: SetScreenPowerForAll
 * @tc.desc: SetScreenPowerForAll
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetScreenPowerForAll, TestSize.Level1)
{
    ScreenPowerState state {0};
    PowerStateChangeReason reason {1};
    MockMessageParcel::ClearAllErrorFlag();
    EXPECT_EQ(false, screenSessionManagerProxy->SetScreenPowerForAll(state, reason));
}

/**
 * @tc.name: GetDisplayState
 * @tc.desc: GetDisplayState
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetDisplayState, TestSize.Level1)
{
    DisplayId displayId {0};
    MockMessageParcel::ClearAllErrorFlag();
    EXPECT_EQ(DisplayState::UNKNOWN, screenSessionManagerProxy->GetDisplayState(displayId));
}

/**
 * @tc.name: TryToCancelScreenOff
 * @tc.desc: TryToCancelScreenOff
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, TryToCancelScreenOff, TestSize.Level1)
{
    bool expectation = true;
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_NE(expectation, screenSessionManagerProxy->TryToCancelScreenOff());
    } else {
        EXPECT_NE(expectation, screenSessionManagerProxy->TryToCancelScreenOff());
    }
}

/**
 * @tc.name: NotifyDisplayEvent
 * @tc.desc: NotifyDisplayEvent
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, NotifyDisplayEvent, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    DisplayEvent event {0};
    std::function<void()> func = [&]()
    {
        screenSessionManagerProxy->NotifyDisplayEvent(event);
    };
    func();
    EXPECT_TRUE(g_logMsg.find("failed") == std::string::npos &&
        g_logMsg.find("NotifyDisplayEvent remote is nullptr") == std::string::npos);
    g_logMsg.clear();
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetScreenPower
 * @tc.desc: GetScreenPower
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetScreenPower, TestSize.Level1)
{
    ScreenId dmsScreenId = 1001;
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_NE(ScreenPowerState::INVALID_STATE, screenSessionManagerProxy->GetScreenPower(dmsScreenId));
    } else {
        EXPECT_EQ(ScreenPowerState::INVALID_STATE, screenSessionManagerProxy->GetScreenPower(dmsScreenId));
    }
}

/**
 * @tc.name: AddVirtualScreenBlockList
 * @tc.desc: AddVirtualScreenBlockList
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, AddVirtualScreenBlockList, TestSize.Level1)
{
    std::vector<int32_t> persistentIds {0, 1, 2};
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_NE(DMError::DM_ERROR_IPC_FAILED, screenSessionManagerProxy->AddVirtualScreenBlockList(persistentIds));
    } else {
        EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, screenSessionManagerProxy->AddVirtualScreenBlockList(persistentIds));
    }
}

/**
 * @tc.name: RemoveVirtualScreenBlockList
 * @tc.desc: RemoveVirtualScreenBlockList
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, RemoveVirtualScreenBlockList, TestSize.Level1)
{
    std::vector<int32_t> persistentIds {0, 1, 2};
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_NE(DMError::DM_ERROR_IPC_FAILED, screenSessionManagerProxy->RemoveVirtualScreenBlockList(persistentIds));
    } else {
        EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, screenSessionManagerProxy->RemoveVirtualScreenBlockList(persistentIds));
    }
}

/**
 * @tc.name: SetVirtualMirrorScreenCanvasRotation
 * @tc.desc: SetVirtualMirrorScreenCanvasRotation
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetVirtualMirrorScreenCanvasRotation, TestSize.Level1)
{
    ScreenId ScreenId = 1001;
    bool canvasRotation = true;
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_NE(DMError::DM_ERROR_IPC_FAILED,
            screenSessionManagerProxy->SetVirtualMirrorScreenCanvasRotation(ScreenId, canvasRotation));
    } else {
        EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED,
            screenSessionManagerProxy->SetVirtualMirrorScreenCanvasRotation(ScreenId, canvasRotation));
    }
}

/**
 * @tc.name: IsOnboardDisplay
 * @tc.desc: IsOnboardDisplay
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, IsOnboardDisplay, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    DisplayId displayId = 0;
    bool isOnboardDisplay = false;
    MockMessageParcel::ClearAllErrorFlag();

    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    screenSessionManagerProxy->IsOnboardDisplay(displayId, isOnboardDisplay);
    EXPECT_TRUE(g_logMsg.find("write interface token failed") != std::string::npos);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    g_logMsg.clear();
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    screenSessionManagerProxy->IsOnboardDisplay(displayId, isOnboardDisplay);
    EXPECT_TRUE(g_logMsg.find("write displayId failed") != std::string::npos);
    MockMessageParcel::SetWriteUint64ErrorFlag(false);

    g_logMsg.clear();
    MockMessageParcel::ClearAllErrorFlag();
    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    proxy->IsOnboardDisplay(displayId, isOnboardDisplay);
    EXPECT_TRUE(g_logMsg.find("send request failed") != std::string::npos);
    remoteMocker->SetRequestResult(ERR_NONE);

    g_logMsg.clear();
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetReadBoolErrorFlag(true);
    screenSessionManagerProxy->IsOnboardDisplay(displayId, isOnboardDisplay);
    EXPECT_TRUE(g_logMsg.find("read result failed") != std::string::npos);
    MockMessageParcel::SetReadBoolErrorFlag(false);

    g_logMsg.clear();
    MockMessageParcel::ClearAllErrorFlag();
    remoteMocker = nullptr;
    proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    proxy->IsOnboardDisplay(displayId, isOnboardDisplay);
    EXPECT_TRUE(g_logMsg.find("remote is null") != std::string::npos);
    
    LOG_SetCallback(nullptr);
    MockMessageParcel::ClearAllErrorFlag();
}

/**
 * @tc.name: IsDisplayHookedByUid
 * @tc.desc: every error branch returns false
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, IsDisplayHookedByUid, TestSize.Level1)
{
    // null remote
    sptr<ScreenSessionManagerProxy> nullProxy = sptr<ScreenSessionManagerProxy>::MakeSptr(nullptr);
    ASSERT_NE(nullProxy, nullptr);
    EXPECT_FALSE(nullProxy->IsDisplayHookedByUid(100));

    auto remote = sptr<RemoteObjectMocker>::MakeSptr();
    ASSERT_NE(remote, nullptr);
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remote);
    ASSERT_NE(proxy, nullptr);
    auto noSend = [&]() {
        EXPECT_CALL(*remote, SendRequest(_, _, _, _)).Times(0);
        EXPECT_FALSE(proxy->IsDisplayHookedByUid(100));
        Mock::VerifyAndClearExpectations(&*remote);
    };
    // token / uid write failures: no send fires
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    noSend();
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInt32ErrorFlag(true);
    noSend();
    MockMessageParcel::ClearAllErrorFlag();
    // send failure
    EXPECT_CALL(*remote, SendRequest(_, _, _, _)).WillOnce(Return(ERR_INVALID_DATA));
    EXPECT_FALSE(proxy->IsDisplayHookedByUid(100));
    Mock::VerifyAndClearExpectations(&*remote);
    // reply read failure (the send succeeded)
    EXPECT_CALL(*remote, SendRequest(_, _, _, _)).WillOnce(Return(ERR_NONE));
    MockMessageParcel::SetReadBoolErrorFlag(true);
    EXPECT_FALSE(proxy->IsDisplayHookedByUid(100));
    MockMessageParcel::SetReadBoolErrorFlag(false);
    Mock::VerifyAndClearExpectations(&*remote);
    // read succeeds (the mock leaves the value false): the final return executes
    EXPECT_CALL(*remote, SendRequest(_, _, _, _)).WillOnce(Return(ERR_NONE));
    EXPECT_FALSE(proxy->IsDisplayHookedByUid(100));
    Mock::VerifyAndClearExpectations(&*remote);
}

/**
 * @tc.name: UpdateAdaptiveResolutionHookVariants
 * @tc.desc: every write failure short-circuits before the send; the clean path sends
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, UpdateAdaptiveResolutionHookVariants, TestSize.Level1)
{
    DMAdaptiveResolutionConfig config;
    config.scaleRatio_ = 0.5f;
    config.autoMetrics_ = true;
    config.notifyDisplay_ = false;
    config.density_ = 1.0f;
    config.xDpi_ = 480.0f;
    config.yDpi_ = 460.0f;
    constexpr float WRITE_FAIL_FLOAT = -1.0f; // the mock's write-failure sentinel
    auto remote = sptr<RemoteObjectMocker>::MakeSptr();
    ASSERT_NE(remote, nullptr);
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remote);
    ASSERT_NE(proxy, nullptr);
    auto callAndVerifyNoSend = [&](const DMAdaptiveResolutionConfig& cfg) {
        EXPECT_CALL(*remote, SendRequest(_, _, _, _)).Times(0);
        proxy->UpdateAdaptiveResolutionHook(100, true, cfg);
        Mock::VerifyAndClearExpectations(&*remote);
    };

    // remote == nullptr: returns before any parcel work
    sptr<ScreenSessionManagerProxy> nullProxy = sptr<ScreenSessionManagerProxy>::MakeSptr(nullptr);
    ASSERT_NE(nullProxy, nullptr);
    nullProxy->UpdateAdaptiveResolutionHook(100, true, config);

    // token failure
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    callAndVerifyNoSend(config);

    // uid write failed (first Int32 of the chain)
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInt32ErrorFlag(true);
    callAndVerifyNoSend(config);

    // bool positions: enable, autoMetrics, notifyDisplay, systemModified
    for (int skip = 0; skip < 4; skip++) {
        MockMessageParcel::ClearAllErrorFlag();
        MockMessageParcel::SetWriteBoolErrorFlag(true);
        MockMessageParcel::SetWriteBoolErrorCount(skip);
        callAndVerifyNoSend(config);
    }

    // float positions by sentinel value: scaleRatio, density, xDpi, yDpi
    for (int field = 0; field < 4; field++) {
        MockMessageParcel::ClearAllErrorFlag();
        DMAdaptiveResolutionConfig bad = config;
        switch (field) {
            case 0: bad.scaleRatio_ = WRITE_FAIL_FLOAT; break;
            case 1: bad.density_ = WRITE_FAIL_FLOAT; break;
            case 2: bad.xDpi_ = WRITE_FAIL_FLOAT; break;
            default: bad.yDpi_ = WRITE_FAIL_FLOAT; break;
        }
        callAndVerifyNoSend(bad);
    }
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteBoolErrorCount(0); // counts are not covered by ClearAllErrorFlag
    MockMessageParcel::SetWriteInt32ErrorCount(0);

    // the send itself fails after all writes passed
    EXPECT_CALL(*remote, SendRequest(_, _, _, _)).Times(1).WillOnce(Return(ERR_INVALID_DATA));
    proxy->UpdateAdaptiveResolutionHook(100, true, config);
    Mock::VerifyAndClearExpectations(&*remote);

    // clean path: all nine writes pass and the sync send fires exactly once
    EXPECT_CALL(*remote, SendRequest(_, _, _, _)).Times(1).WillOnce(Return(ERR_NONE));
    proxy->UpdateAdaptiveResolutionHook(100, true, config);
    Mock::VerifyAndClearExpectations(&*remote);
}

/**
 * @tc.name: SetVirtualMirrorScreenScaleMode
 * @tc.desc: SetVirtualMirrorScreenScaleMode
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetVirtualMirrorScreenScaleMode, TestSize.Level1)
{
    ScreenId ScreenId = 1001;
    ScreenScaleMode scaleMode {0};
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_NE(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->SetVirtualMirrorScreenScaleMode(ScreenId, scaleMode));
    } else {
        EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->SetVirtualMirrorScreenScaleMode(ScreenId, scaleMode));
    }
}

/**
 * @tc.name: DestroyVirtualScreen
 * @tc.desc: DestroyVirtualScreen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, DestroyVirtualScreen, TestSize.Level1)
{
    ScreenId ScreenId = 1001;
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_NE(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->DestroyVirtualScreen(ScreenId));
    } else {
        EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->DestroyVirtualScreen(ScreenId));
    }
}

/**
 * @tc.name: MakeMirror
 * @tc.desc: MakeMirror
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, MakeMirror, TestSize.Level1)
{
    ScreenId Id = 1001;
    std::vector<ScreenId> mirrorScreenIds = {1003, 1004, 1005};
    ScreenId screenGroupId = 1002;
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_NE(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->MakeMirror(Id, mirrorScreenIds, screenGroupId));
    } else {
        EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->MakeMirror(Id, mirrorScreenIds, screenGroupId));
    }
}

/**
 * @tc.name: MakeMirrorForRecord
 * @tc.desc: MakeMirrorForRecord
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, MakeMirrorForRecord, TestSize.Level1)
{
    std::vector<ScreenId> mainScreenIds = {1001};
    std::vector<ScreenId> mirrorScreenIds = {1003};
    ScreenId screenGroupId = 1002;
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        RotationOption rotationOption = {Rotation::ROTATION_90, true};
        EXPECT_NE(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->MakeMirrorForRecord(mainScreenIds, mirrorScreenIds, screenGroupId,
                    rotationOption));
        // legacy 3-arg call uses the default rotation option
        EXPECT_NE(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->MakeMirrorForRecord(mainScreenIds, mirrorScreenIds, screenGroupId));
    } else {
        EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->MakeMirrorForRecord(mainScreenIds, mirrorScreenIds, screenGroupId));
    }
}

/**
 * @tc.name: StopMirror
 * @tc.desc: StopMirror
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, StopMirror, TestSize.Level1)
{
    const std::vector<ScreenId> mirrorScreenIds = {1003, 1004, 1005};
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_NE(DMError::DM_ERROR_IPC_FAILED, screenSessionManagerProxy->StopMirror(mirrorScreenIds));
    } else {
        EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, screenSessionManagerProxy->StopMirror(mirrorScreenIds));
    }
}

/**
 * @tc.name: DisableMirror
 * @tc.desc: DisableMirror
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, DisableMirror, TestSize.Level1)
{
    bool disableOrNot = true;
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_NE(DMError::DM_ERROR_IPC_FAILED, screenSessionManagerProxy->DisableMirror(disableOrNot));
    } else {
        EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, screenSessionManagerProxy->DisableMirror(disableOrNot));
    }
}

/**
 * @tc.name: MakeExpand
 * @tc.desc: MakeExpand
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, MakeExpand, TestSize.Level1)
{
    std::vector<ScreenId> screenId = {1003, 1004, 1005};
    std::vector<Point> startPoint {};
    ScreenId screenGroupId = 1001;
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_NE(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->MakeExpand(screenId, startPoint, screenGroupId));
    } else {
        EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->MakeExpand(screenId, startPoint, screenGroupId));
    }
}

/**
 * @tc.name: StopExpand
 * @tc.desc: StopExpand
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, StopExpand, TestSize.Level1)
{
    const std::vector<ScreenId> expandScreenIds = {1003, 1004, 1005};
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_NE(DMError::DM_ERROR_IPC_FAILED, screenSessionManagerProxy->StopExpand(expandScreenIds));
    } else {
        EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, screenSessionManagerProxy->StopExpand(expandScreenIds));
    }
}

/**
 * @tc.name: GetScreenGroupInfoById
 * @tc.desc: GetScreenGroupInfoById
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetScreenGroupInfoById, TestSize.Level1)
{
    sptr<ScreenGroupInfo> expectation = nullptr;
    sptr<ScreenGroupInfo> res = nullptr;
    ScreenId Id {0};
    std::function<void()> func = [&]()
    {
        res = screenSessionManagerProxy->GetScreenGroupInfoById(Id);
    };
    func();
    ASSERT_EQ(res, expectation);
}

/**
 * @tc.name: RemoveVirtualScreenFromGroup
 * @tc.desc: RemoveVirtualScreenFromGroup
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, RemoveVirtualScreenFromGroup, TestSize.Level1)
{
    std::vector<ScreenId> screens = {1002, 1003, 1004};
    screenSessionManagerProxy->RemoveVirtualScreenFromGroup(screens);
    auto screenSession = ScreenSessionManager::GetInstance().GetScreenSession(2000);
    EXPECT_EQ(screenSession, nullptr);
}

/**
 * @tc.name: GetDisplaySnapshot
 * @tc.desc: GetDisplaySnapshot
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetDisplaySnapshot, TestSize.Level1)
{
    std::shared_ptr<Media::PixelMap> expectation = nullptr;
    DisplayId displayId {0};
    DmErrorCode* errorCode = nullptr;
    MockMessageParcel::ClearAllErrorFlag();
    auto res = screenSessionManagerProxy->GetDisplaySnapshot(displayId, errorCode, false, false);
    ASSERT_EQ(res, expectation);
}

/**
 * @tc.name: GetDisplayInfoById
 * @tc.desc: GetDisplayInfoById
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetDisplayInfoById, TestSize.Level1)
{
    sptr<DisplayInfo> expectation = nullptr;
    DisplayId displayId {0};
    MockMessageParcel::ClearAllErrorFlag();
    auto res = screenSessionManagerProxy->GetDisplayInfoById(displayId);
    ASSERT_EQ(res, expectation);
}

/**
 * @tc.name: GetDisplayInfoByIdWithHookRequired
 * @tc.desc: GetDisplayInfoById with isGetActualInfo = true
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetDisplayInfoByIdWithHookRequired, TestSize.Level1)
{
    sptr<DisplayInfo> expectation = nullptr;
    DisplayId displayId {0};
    MockMessageParcel::ClearAllErrorFlag();
    auto res = screenSessionManagerProxy->GetDisplayInfoById(displayId, true);
    ASSERT_EQ(res, expectation);
}

/**
 * @tc.name: GetDisplayInfoByIdWithHookRequiredFalse
 * @tc.desc: GetDisplayInfoById with isGetActualInfo = false
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetDisplayInfoByIdWithHookRequiredFalse, TestSize.Level1)
{
    sptr<DisplayInfo> expectation = nullptr;
    DisplayId displayId {0};
    MockMessageParcel::ClearAllErrorFlag();
    auto res = screenSessionManagerProxy->GetDisplayInfoById(displayId, false);
    ASSERT_EQ(res, expectation);
}

/**
 * @tc.name: GetDisplayInfoByScreen
 * @tc.desc: GetDisplayInfoByScreen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetDisplayInfoByScreen, TestSize.Level1)
{
    sptr<DisplayInfo> expectation = nullptr;
    ScreenId screenId {0};
    MockMessageParcel::ClearAllErrorFlag();
    auto res = screenSessionManagerProxy->GetDisplayInfoByScreen(screenId);
    ASSERT_EQ(res, expectation);
}

/**
 * @tc.name: GetAllDisplayIds
 * @tc.desc: GetAllDisplayIds
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetAllDisplayIds, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    std::function<void()> func = [&]()
    {
        screenSessionManagerProxy->GetAllDisplayIds();
    };
    func();
    EXPECT_TRUE(g_logMsg.find("failed") == std::string::npos &&
        g_logMsg.find("remote is null") == std::string::npos);
    g_logMsg.clear();
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetScreenInfoById
 * @tc.desc: GetScreenInfoById
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetScreenInfoById, TestSize.Level1)
{
    sptr<ScreenInfo> expectation = nullptr;
    ScreenId Id {0};
    MockMessageParcel::ClearAllErrorFlag();
    auto res = screenSessionManagerProxy->GetScreenInfoById(Id);
    ASSERT_EQ(res, expectation);
}

/**
 * @tc.name: GetAllScreenInfos
 * @tc.desc: GetAllScreenInfos
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetAllScreenInfos, TestSize.Level1)
{
    std::vector<sptr<ScreenInfo>> screenInfos {};
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->GetAllScreenInfos(screenInfos));
    } else {
        ASSERT_EQ(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->GetAllScreenInfos(screenInfos));
    }
}

/**
 * @tc.name: GetScreenSupportedColorGamuts
 * @tc.desc: GetScreenSupportedColorGamuts
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetScreenSupportedColorGamuts, TestSize.Level1)
{
    ScreenId screenId = 1001;
    std::vector<ScreenColorGamut> colorGamuts {};
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->GetScreenSupportedColorGamuts(screenId, colorGamuts));
    } else {
        ASSERT_EQ(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->GetScreenSupportedColorGamuts(screenId, colorGamuts));
    }
}

/**
 * @tc.name: SetOrientation
 * @tc.desc: SetOrientation
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetOrientation, TestSize.Level1)
{
    ScreenId screenId = 1001;
    Orientation orientation = Orientation::BEGIN;
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->SetOrientation(screenId, orientation, false));
    } else {
        ASSERT_EQ(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->SetOrientation(screenId, orientation, false));
    }
}

/**
 * @tc.name: SetScreenRotationLocked
 * @tc.desc: SetScreenRotationLocked
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetScreenRotationLocked, TestSize.Level1)
{
    bool isLocked = true;
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->SetScreenRotationLocked(isLocked));
    } else {
        ASSERT_EQ(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->SetScreenRotationLocked(isLocked));
    }
}

/**
 * @tc.name: SetScreenRotationLockedFromJs
 * @tc.desc: SetScreenRotationLockedFromJs
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetScreenRotationLockedFromJs, TestSize.Level1)
{
    bool isLocked = true;
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->SetScreenRotationLockedFromJs(isLocked));
    } else {
        ASSERT_EQ(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->SetScreenRotationLockedFromJs(isLocked));
    }
}

/**
 * @tc.name: SetMultiScreenMode
 * @tc.desc: SetMultiScreenMode
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetMultiScreenMode, TestSize.Level1)
{
    ScreenId mainScreenId = 0;
    ScreenId secondaryScreenId = 1;
    MultiScreenMode screenMode = MultiScreenMode::SCREEN_EXTEND;

    DMError res = DMError::DM_ERROR_NOT_SYSTEM_APP;
    std::function<void()> func = [&]()
    {
        res = screenSessionManagerProxy->SetMultiScreenMode(mainScreenId, secondaryScreenId, screenMode);
    };
    func();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(res, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_EQ(res, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: SetMultiScreenRelativePosition
 * @tc.desc: SetMultiScreenRelativePosition
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetMultiScreenRelativePosition, TestSize.Level1)
{
    ScreenId testId = 2060;
    ScreenId testId1 = 3060;
    MultiScreenPositionOptions mainScreenOptions = {testId, 100, 100};
    MultiScreenPositionOptions secondScreenOption = {testId1, 100, 100};

    DMError res = DMError::DM_ERROR_NOT_SYSTEM_APP;
    std::function<void()> func = [&]()
    {
        res = screenSessionManagerProxy->SetMultiScreenRelativePosition(mainScreenOptions, secondScreenOption);
    };
    func();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(res, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_EQ(res, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: SetVirtualScreenMaxRefreshRate
 * @tc.desc: SetVirtualScreenMaxRefreshRate
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetVirtualScreenMaxRefreshRate, TestSize.Level1)
{
    ScreenId id = 0;
    uint32_t refreshRate = 12;
    uint32_t actualRefreshRate = 0;

    DMError res = DMError::DM_ERROR_NOT_SYSTEM_APP;
    std::function<void()> func = [&]()
    {
        res = screenSessionManagerProxy->SetVirtualScreenMaxRefreshRate(id, refreshRate, actualRefreshRate);
    };
    func();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(res, DMError::DM_ERROR_IPC_FAILED);
    } else {
        ASSERT_NE(res, DMError::DM_ERROR_IPC_FAILED);
    }
}

/**
 * @tc.name: IsScreenRotationLocked
 * @tc.desc: IsScreenRotationLocked
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, IsScreenRotationLocked, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    bool isLocked = true;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    EXPECT_EQ(DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED,
            screenSessionManagerProxy->IsScreenRotationLocked(isLocked));
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);

    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_NE(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->IsScreenRotationLocked(isLocked));
    } else {
        EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->IsScreenRotationLocked(isLocked));
    }
}

/**
 * @tc.name: GetCutoutInfo
 * @tc.desc: GetCutoutInfo
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetCutoutInfo, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    sptr<CutoutInfo> expectation = nullptr;
    DisplayId displayId = 0;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto res = screenSessionManagerProxy->GetCutoutInfo(displayId);
    EXPECT_TRUE(g_logMsg.find("failed") != std::string::npos);
    EXPECT_EQ(res, expectation);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    res = screenSessionManagerProxy->GetCutoutInfo(displayId);
    EXPECT_TRUE(g_logMsg.find("write displayId failed") != std::string::npos);
    EXPECT_EQ(res, expectation);

    MockMessageParcel::ClearAllErrorFlag();
    res = screenSessionManagerProxy->GetCutoutInfo(displayId);
    EXPECT_EQ(res, expectation);
}

/**
 * @tc.name: GetCutoutInfo2
 * @tc.desc: GetCutoutInfo2
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetCutoutInfo2, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    sptr<CutoutInfo> expectation = nullptr;
    DisplayId displayId = 0;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    auto res = screenSessionManagerProxy->GetCutoutInfo(displayId, 0, 0, Rotation::ROTATION_0);
    EXPECT_EQ(res, expectation);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInt32ErrorFlag(true);
    res = screenSessionManagerProxy->GetCutoutInfo(displayId, 0, 0, Rotation::ROTATION_0);
    EXPECT_EQ(res, expectation);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint32ErrorFlag(true);
    res = screenSessionManagerProxy->GetCutoutInfo(displayId, 0, 0, Rotation::ROTATION_0);
    EXPECT_EQ(res, expectation);
}

/**
 * @tc.name: HasImmersiveWindow
 * @tc.desc: HasImmersiveWindow
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, HasImmersiveWindow, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    bool immersive = true;

    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_NE(DMError::DM_ERROR_IPC_FAILED, screenSessionManagerProxy->HasImmersiveWindow(0u, immersive));
    } else {
        EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, screenSessionManagerProxy->HasImmersiveWindow(0u, immersive));
    }

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    EXPECT_EQ(DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED,
        screenSessionManagerProxy->HasImmersiveWindow(0u, immersive));
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, screenSessionManagerProxy->HasImmersiveWindow(0u, immersive));
}

/**
 * @tc.name: ConvertScreenIdToRsScreenId
 * @tc.desc: ConvertScreenIdToRsScreenId
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, ConvertScreenIdToRsScreenId, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1001;
    ScreenId rsScreenId = 1002;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto ret = screenSessionManagerProxy->ConvertScreenIdToRsScreenId(screenId, rsScreenId);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    EXPECT_EQ(ret, false);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    ret = screenSessionManagerProxy->ConvertScreenIdToRsScreenId(screenId, rsScreenId);
    EXPECT_EQ(ret, false);

    MockMessageParcel::ClearAllErrorFlag();
    ret = screenSessionManagerProxy->ConvertScreenIdToRsScreenId(screenId, rsScreenId);
    EXPECT_EQ(ret, false);
}

/**
 * @tc.name: HasPrivateWindow
 * @tc.desc: HasPrivateWindow
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, HasPrivateWindow, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    bool hasPrivateWindow = true;
    DisplayId displayId = 0;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    EXPECT_EQ(DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED,
            screenSessionManagerProxy->HasPrivateWindow(displayId, hasPrivateWindow));
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED,
            screenSessionManagerProxy->HasPrivateWindow(displayId, hasPrivateWindow));

    MockMessageParcel::ClearAllErrorFlag();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_NE(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->HasPrivateWindow(displayId, hasPrivateWindow));
    } else {
        EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->HasPrivateWindow(displayId, hasPrivateWindow));
    }
}

/**
 * @tc.name: DumpAllScreensInfo
 * @tc.desc: DumpAllScreensInfo
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, DumpAllScreensInfo, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    std::string dumpInfo;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    screenSessionManagerProxy->DumpAllScreensInfo(dumpInfo);
    EXPECT_TRUE(g_logMsg.find("failed") != std::string::npos);
    EXPECT_EQ(dumpInfo, "");

    MockMessageParcel::ClearAllErrorFlag();
    screenSessionManagerProxy->DumpAllScreensInfo(dumpInfo);
    EXPECT_EQ(dumpInfo, "");
}

/**
 * @tc.name: DumpSpecialScreenInfo
 * @tc.desc: DumpSpecialScreenInfo
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, DumpSpecialScreenInfo, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId id = 1001;
    std::string dumpInfo;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    screenSessionManagerProxy->DumpSpecialScreenInfo(id, dumpInfo);
    EXPECT_TRUE(g_logMsg.find("failed") != std::string::npos);
    EXPECT_EQ(dumpInfo, "");

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    screenSessionManagerProxy->DumpSpecialScreenInfo(id, dumpInfo);
    EXPECT_TRUE(g_logMsg.find("write ScreenId failed") != std::string::npos);
    EXPECT_EQ(dumpInfo, "");

    MockMessageParcel::ClearAllErrorFlag();
    screenSessionManagerProxy->DumpSpecialScreenInfo(id, dumpInfo);
    EXPECT_EQ(dumpInfo, "");
}

/**
 * @tc.name: SetFoldDisplayMode
 * @tc.desc: SetFoldDisplayMode
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetFoldDisplayMode, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    FoldDisplayMode displayMode = FoldDisplayMode::UNKNOWN;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    screenSessionManagerProxy->SetFoldDisplayMode(displayMode);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken Failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint32ErrorFlag(true);
    screenSessionManagerProxy->SetFoldDisplayMode(displayMode);
    EXPECT_TRUE(g_logMsg.find("Write displayMode failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    screenSessionManagerProxy->SetFoldDisplayMode(displayMode);
    if (screenSessionManagerProxy->IsFoldable() && !FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        EXPECT_NE(ScreenSessionManager::GetInstance().foldScreenController_, nullptr);
    } else if (FoldScreenStateInternel::IsDualDisplayFoldDevice()) {
        EXPECT_NE(ScreenSessionManager::GetInstance().foldScreenController_, nullptr);
    } else {
        EXPECT_EQ(ScreenSessionManager::GetInstance().foldScreenController_, nullptr);
    }
}

/**
 * @tc.name: SetFoldDisplayModeAsync
 * @tc.desc: SetFoldDisplayModeAsync
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetFoldDisplayModeAsync, TestSize.Level1)
{
    FoldDisplayMode displayMode = FoldDisplayMode::UNKNOWN;
    screenSessionManagerProxy->SetFoldDisplayMode(displayMode);
    if (screenSessionManagerProxy->IsFoldable() && !FoldScreenStateInternel::IsSuperFoldDisplayDevice()) {
        EXPECT_NE(ScreenSessionManager::GetInstance().foldScreenController_, nullptr);
    } else if (FoldScreenStateInternel::IsDualDisplayFoldDevice()) {
        EXPECT_NE(ScreenSessionManager::GetInstance().foldScreenController_, nullptr);
    } else {
        EXPECT_EQ(ScreenSessionManager::GetInstance().foldScreenController_, nullptr);
    }
}

/**
 * @tc.name: SetFoldDisplayModeFromJs
 * @tc.desc: SetFoldDisplayModeFromJs
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetFoldDisplayModeFromJs, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    FoldDisplayMode displayMode = FoldDisplayMode::UNKNOWN;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    EXPECT_EQ(DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED,
        screenSessionManagerProxy->SetFoldDisplayModeFromJs(displayMode));
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken Failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint32ErrorFlag(true);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, screenSessionManagerProxy->SetFoldDisplayModeFromJs(displayMode));
    EXPECT_TRUE(g_logMsg.find("Write displayMode failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_NE(DMError::DM_ERROR_IPC_FAILED, screenSessionManagerProxy->SetFoldDisplayModeFromJs(displayMode));
    } else {
        EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, screenSessionManagerProxy->SetFoldDisplayModeFromJs(displayMode));
    }
}

/**
 * @tc.name: SetFoldStatusLocked
 * @tc.desc: SetFoldStatusLocked
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetFoldStatusLocked, TestSize.Level1)
{
    bool locked = true;
    screenSessionManagerProxy->SetFoldStatusLocked(locked);
    if (ScreenSessionManager::GetInstance().IsFoldable()) {
        EXPECT_NE(ScreenSessionManager::GetInstance().foldScreenController_, nullptr);
    } else {
        EXPECT_EQ(ScreenSessionManager::GetInstance().foldScreenController_, nullptr);
    }
}

/**
 * @tc.name: GetFoldDisplayMode
 * @tc.desc: GetFoldDisplayMode
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetFoldDisplayMode, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    EXPECT_EQ(FoldDisplayMode::UNKNOWN, screenSessionManagerProxy->GetFoldDisplayMode());
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken Failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    EXPECT_EQ(FoldDisplayMode::UNKNOWN, screenSessionManagerProxy->GetFoldDisplayMode());
}

/**
 * @tc.name: IsFoldable
 * @tc.desc: IsFoldable
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, IsFoldable, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    screenSessionManagerProxy->IsFoldable();
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    screenSessionManagerProxy->IsFoldable();
    auto screenSession = ScreenSessionManager::GetInstance().GetScreenSession(2000);
    EXPECT_EQ(screenSession, nullptr);
}

/**
 * @tc.name: IsCaptured
 * @tc.desc: IsCaptured
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, IsCaptured, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto ret = screenSessionManagerProxy->IsCaptured();
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    EXPECT_EQ(ret, false);

    MockMessageParcel::ClearAllErrorFlag();
    ret = screenSessionManagerProxy->IsCaptured();
    EXPECT_EQ(ret, false);
}

/**
 * @tc.name: GetFoldStatus
 * @tc.desc: GetFoldStatus
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetFoldStatus, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto foldStatus = screenSessionManagerProxy->GetFoldStatus();
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    EXPECT_EQ(foldStatus, FoldStatus::UNKNOWN);

    MockMessageParcel::ClearAllErrorFlag();
    foldStatus = screenSessionManagerProxy->GetFoldStatus();
    EXPECT_EQ(foldStatus, FoldStatus::UNKNOWN);
}

/**
 * @tc.name: GetTentModeStatus
 * @tc.desc: GetTentModeStatus with token error, reply read failure and SendRequest failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetTentModeStatus, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto tentMode = screenSessionManagerProxy->GetTentModeStatus();
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    EXPECT_EQ(tentMode, TentMode::UNKNOWN);

    MockMessageParcel::ClearAllErrorFlag();
    tentMode = screenSessionManagerProxy->GetTentModeStatus();
    EXPECT_EQ(tentMode, TentMode::UNKNOWN);
    EXPECT_TRUE(g_logMsg.find("Read tentMode failed") != std::string::npos); // real parcel read on empty reply

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    tentMode = proxy->GetTentModeStatus();
    EXPECT_EQ(tentMode, TentMode::UNKNOWN);
    EXPECT_TRUE(g_logMsg.find("SendRequest failed") != std::string::npos);
    remoteMocker->SetRequestResult(ERR_NONE);
}

/**
 * @tc.name: GetSuperFoldStatus
 * @tc.desc: GetSuperFoldStatus
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetSuperFoldStatus, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto superFoldStatus = screenSessionManagerProxy->GetSuperFoldStatus();
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    EXPECT_EQ(superFoldStatus, SuperFoldStatus::UNKNOWN);

    MockMessageParcel::ClearAllErrorFlag();
    superFoldStatus = screenSessionManagerProxy->GetSuperFoldStatus();
    EXPECT_EQ(superFoldStatus, SuperFoldStatus::UNKNOWN);
}

/**
 * @tc.name: GetSuperRotation
 * @tc.desc: GetSuperRotation
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetSuperRotation, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    EXPECT_FLOAT_EQ(screenSessionManagerProxy->GetSuperRotation(), -1.f);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    EXPECT_FLOAT_EQ(screenSessionManagerProxy->GetSuperRotation(), 0);
}

/**
 * @tc.name: SetLandscapeLockStatus
 * @tc.desc: SetLandscapeLockStatus
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetLandscapeLockStatus, Function | SmallTest | Level1)
{
    bool isLocked = false;
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    screenSessionManagerProxy->SetLandscapeLockStatus(isLocked);
    EXPECT_TRUE(g_logMsg.find("failed") == std::string::npos &&
        g_logMsg.find("remote is null") == std::string::npos);
    g_logMsg.clear();
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetCurrentFoldCreaseRegion
 * @tc.desc: GetCurrentFoldCreaseRegion
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetCurrentFoldCreaseRegion, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto foldCreaseRegion = screenSessionManagerProxy->GetCurrentFoldCreaseRegion();
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    EXPECT_EQ(foldCreaseRegion, nullptr);

    MockMessageParcel::ClearAllErrorFlag();
    foldCreaseRegion = screenSessionManagerProxy->GetCurrentFoldCreaseRegion();
    EXPECT_EQ(foldCreaseRegion, nullptr);
}

/**
 * @tc.name: MakeUniqueScreen
 * @tc.desc: MakeUniqueScreen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, MakeUniqueScreen, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    const std::vector<ScreenId> screenIds {1001, 1002, 1003};
    std::vector<DisplayId> displayIds;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    EXPECT_EQ(DMError::DM_ERROR_NULLPTR, screenSessionManagerProxy->MakeUniqueScreen(screenIds, displayIds,
        UniqueScreenRotationOptions()));
    EXPECT_TRUE(g_logMsg.find("writeInterfaceToken failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint32ErrorFlag(true);
    EXPECT_EQ(DMError::DM_ERROR_INVALID_PARAM, screenSessionManagerProxy->MakeUniqueScreen(screenIds, displayIds,
        UniqueScreenRotationOptions()));
    EXPECT_TRUE(g_logMsg.find("write screenIds size failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    EXPECT_EQ(DMError::DM_OK, screenSessionManagerProxy->MakeUniqueScreen(screenIds, displayIds,
        UniqueScreenRotationOptions()));
}

/**
 * @tc.name: SetClient
 * @tc.desc: SetClient
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetClient, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    const sptr<IScreenSessionManagerClient> client = nullptr;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    screenSessionManagerProxy->SetClient(client);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    EXPECT_EQ(client, nullptr);

    MockMessageParcel::ClearAllErrorFlag();
    screenSessionManagerProxy->SetClient(client);
    EXPECT_TRUE(g_logMsg.find("WriteRemoteObject failed") != std::string::npos);
    EXPECT_EQ(client, nullptr);
}

/**
 * @tc.name: SwitchUser
 * @tc.desc: SwitchUser
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SwitchUser, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    screenSessionManagerProxy->SwitchUser();
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    screenSessionManagerProxy->SwitchUser();
    auto screenSession = ScreenSessionManager::GetInstance().GetScreenSession(2000);
    EXPECT_EQ(screenSession, nullptr);
}

/**
 * @tc.name: GetScreenProperty
 * @tc.desc: GetScreenProperty
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetScreenProperty, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1001;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    screenSessionManagerProxy->GetScreenProperty(screenId);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    screenSessionManagerProxy->GetScreenProperty(screenId);
    EXPECT_TRUE(g_logMsg.find("Write screenId failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    screenSessionManagerProxy->GetScreenProperty(screenId);
    auto screenSession = ScreenSessionManager::GetInstance().GetScreenSession(2000);
    EXPECT_EQ(screenSession, nullptr);
}

/**
 * @tc.name: GetDisplayHookInfo
 * @tc.desc: GetDisplayHookInfo
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetDisplayHookInfo, Function | SmallTest | Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    int32_t uid = 0;
    DMHookInfo hookInfo;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    screenSessionManagerProxy->GetDisplayHookInfo(uid, hookInfo);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    screenSessionManagerProxy->GetDisplayHookInfo(uid, hookInfo);
    EXPECT_EQ(hookInfo.height_, 0);
    EXPECT_EQ(hookInfo.width_, 0);
}

/**
 * @tc.name: GetScreenCapture
 * @tc.desc: GetScreenCapture test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetScreenCapture, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_TRUE(screenSessionManagerProxy != nullptr);

    CaptureOption option;
    option.displayId_ = 0;
    DmErrorCode errorCode = DmErrorCode::DM_OK;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto res = screenSessionManagerProxy->GetScreenCapture(option, &errorCode);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    EXPECT_EQ(res, nullptr);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    res = screenSessionManagerProxy->GetScreenCapture(option, &errorCode);
    EXPECT_TRUE(g_logMsg.find("Write displayId or isNeedNotify or isNeedPointer failed") != std::string::npos);
    EXPECT_EQ(res, nullptr);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteBoolErrorFlag(true);
    res = screenSessionManagerProxy->GetScreenCapture(option, &errorCode);
    EXPECT_TRUE(g_logMsg.find("Write displayId or isNeedNotify or isNeedPointer failed") != std::string::npos);
    EXPECT_EQ(res, nullptr);

    MockMessageParcel::ClearAllErrorFlag();
    res = screenSessionManagerProxy->GetScreenCapture(option, &errorCode);
    EXPECT_EQ(res, nullptr);
}

/**
 * @tc.name: GetPrimaryDisplayInfo
 * @tc.desc: GetPrimaryDisplayInfo test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetPrimaryDisplayInfo, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_TRUE(screenSessionManagerProxy != nullptr);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto res = screenSessionManagerProxy->GetPrimaryDisplayInfo();
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    EXPECT_EQ(res, nullptr);

    MockMessageParcel::ClearAllErrorFlag();
    res = screenSessionManagerProxy->GetPrimaryDisplayInfo();
    EXPECT_EQ(res, nullptr);
}

/**
 * @tc.name: GetDisplaySnapshotWithOption01
 * @tc.desc: GetDisplaySnapshotWithOption test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetDisplaySnapshotWithOption01, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_TRUE(screenSessionManagerProxy != nullptr);

    CaptureOption option;
    option.displayId_ = 0;
    DmErrorCode errorCode = DmErrorCode::DM_OK;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto res = screenSessionManagerProxy->GetDisplaySnapshotWithOption(option, &errorCode);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    EXPECT_EQ(res, nullptr);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    res = screenSessionManagerProxy->GetDisplaySnapshotWithOption(option, &errorCode);
    EXPECT_TRUE(g_logMsg.find("Write displayId or isNeedNotify or isNeedPointer failed") != std::string::npos);
    EXPECT_EQ(res, nullptr);

    MockMessageParcel::ClearAllErrorFlag();
    res = screenSessionManagerProxy->GetDisplaySnapshotWithOption(option, &errorCode);
    EXPECT_EQ(res, nullptr);
}


/**
 * @tc.name: GetDisplaySnapshotWithOption02
 * @tc.desc: GetDisplaySnapshotWithOption test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetDisplaySnapshotWithOption02, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_TRUE(screenSessionManagerProxy != nullptr);

    CaptureOption option;
    option.displayId_ = 0;
    DmErrorCode errorCode = DmErrorCode::DM_OK;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteFloatErrorFlag(true);
    auto res = screenSessionManagerProxy->GetDisplaySnapshotWithOption(option, &errorCode);
    EXPECT_TRUE(g_logMsg.find("Write scale or rect failed") != std::string::npos);
    EXPECT_EQ(res, nullptr);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInt32ErrorFlag(true);
    res = screenSessionManagerProxy->GetDisplaySnapshotWithOption(option, &errorCode);
    EXPECT_TRUE(g_logMsg.find("Write scale or rect failed") != std::string::npos);
    EXPECT_EQ(res, nullptr);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint32ErrorFlag(true);
    res = screenSessionManagerProxy->GetDisplaySnapshotWithOption(option, &errorCode);
    EXPECT_TRUE(g_logMsg.find("Write scale or rect failed") != std::string::npos);
    EXPECT_EQ(res, nullptr);

    MockMessageParcel::ClearAllErrorFlag();
    res = screenSessionManagerProxy->GetDisplaySnapshotWithOption(option, &errorCode);
    EXPECT_EQ(res, nullptr);
}

/**
 * @tc.name: SetScreenSkipProtectedWindow
 * @tc.desc: SetScreenSkipProtectedWindow test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetScreenSkipProtectedWindow, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_TRUE(screenSessionManagerProxy != nullptr);

    const std::vector<ScreenId> screenIds = {1001, 1002};
    bool isEnable = true;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto res = screenSessionManagerProxy->SetScreenSkipProtectedWindow(screenIds, isEnable);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    EXPECT_EQ(res, DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteBoolErrorFlag(true);
    res = screenSessionManagerProxy->SetScreenSkipProtectedWindow(screenIds, isEnable);
    EXPECT_TRUE(g_logMsg.find("Write isEnable failed") != std::string::npos);
    EXPECT_EQ(res, DMError::DM_ERROR_WRITE_DATA_FAILED);

    MockMessageParcel::ClearAllErrorFlag();
    res = screenSessionManagerProxy->SetScreenSkipProtectedWindow(screenIds, isEnable);
    EXPECT_EQ(res, DMError::DM_OK);
}

/**
 * @tc.name: GetDisplayCapability
 * @tc.desc: GetDisplayCapability test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetDisplayCapability, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ASSERT_TRUE(screenSessionManagerProxy != nullptr);
    std::string capabilitInfo;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    EXPECT_EQ(DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED,
            screenSessionManagerProxy->GetDisplayCapability(capabilitInfo));
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_NE(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->GetDisplayCapability(capabilitInfo));
    } else {
        EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->GetDisplayCapability(capabilitInfo));
    }
}

/**
 * @tc.name: SetFoldStatusExpandAndLocked
 * @tc.desc: SetFoldStatusExpandAndLocked
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetFoldStatusExpandAndLocked, Function | SmallTest | Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    screenSessionManagerProxy->SetFoldStatusExpandAndLocked(false);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken Failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint32ErrorFlag(true);
    screenSessionManagerProxy->SetFoldStatusExpandAndLocked(false);
    EXPECT_TRUE(g_logMsg.find("Write lock fold display status failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    screenSessionManagerProxy->SetFoldStatusExpandAndLocked(false);
    EXPECT_EQ(ScreenSessionManager::GetInstance().GetIsFoldStatusLocked(), false);
}

/**
 * @tc.name: SetPrimaryDisplaySystemDpi
 * @tc.desc: SetPrimaryDisplaySystemDpi
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetPrimaryDisplaySystemDpi, Function | SmallTest | Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    float dpi = 2.2f;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto ret = screenSessionManagerProxy->SetPrimaryDisplaySystemDpi(dpi);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    EXPECT_EQ(DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED, ret);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteFloatErrorFlag(true);
    ret = screenSessionManagerProxy->SetPrimaryDisplaySystemDpi(dpi);
    EXPECT_TRUE(g_logMsg.find("write dpi failed") != std::string::npos);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);

    MockMessageParcel::ClearAllErrorFlag();
    ret = screenSessionManagerProxy->SetPrimaryDisplaySystemDpi(dpi);
    EXPECT_EQ(DMError::DM_OK, ret);
}

/**
 * @tc.name: GetScreenAreaOfDisplayArea
 * @tc.desc: GetScreenAreaOfDisplayArea
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetScreenAreaOfDisplayArea, Function | SmallTest | Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    DisplayId displayId = 0;
    DMRect displayArea = DMRect::NONE();
    ScreenId screenId = 0;
    DMRect screenArea = DMRect::NONE();

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto ret = screenSessionManagerProxy->GetScreenAreaOfDisplayArea(displayId, displayArea, screenId, screenArea);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    EXPECT_EQ(DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED, ret);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    ret = screenSessionManagerProxy->GetScreenAreaOfDisplayArea(displayId, displayArea, screenId, screenArea);
    EXPECT_TRUE(g_logMsg.find("Write displayId failed") != std::string::npos);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInt32ErrorFlag(true);
    ret = screenSessionManagerProxy->GetScreenAreaOfDisplayArea(displayId, displayArea, screenId, screenArea);
    EXPECT_TRUE(g_logMsg.find("Write displayArea failed") != std::string::npos);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint32ErrorFlag(true);
    ret = screenSessionManagerProxy->GetScreenAreaOfDisplayArea(displayId, displayArea, screenId, screenArea);
    EXPECT_TRUE(g_logMsg.find("Write displayArea failed") != std::string::npos);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);

    MockMessageParcel::ClearAllErrorFlag();
    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        EXPECT_NE(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->GetScreenAreaOfDisplayArea(displayId, displayArea, screenId, screenArea));
    } else {
        EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED,
                screenSessionManagerProxy->GetScreenAreaOfDisplayArea(displayId, displayArea, screenId, screenArea));
    }
}

/**
 * @tc.name: GetPhysicalScreenIds
 * @tc.desc: GetPhysicalScreenIds
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetPhysicalScreenIds, Function | SmallTest | Level1)
{
    std::vector<ScreenId> screenIds;
    sptr<IRemoteObject> impl;
    auto ret = screenSessionManagerProxy->GetPhysicalScreenIds(screenIds);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);

    if (SceneBoardJudgement::IsSceneBoardEnabled()) {
        ASSERT_NE(SingletonContainer::Get<ScreenManagerAdapter>().screenSessionManagerServiceProxy_, nullptr);
        impl = SingletonContainer::Get<ScreenManagerAdapter>().screenSessionManagerServiceProxy_->AsObject();
    } else {
        ASSERT_NE(SingletonContainer::Get<ScreenManagerAdapter>().displayManagerServiceProxy_, nullptr);
        impl = SingletonContainer::Get<ScreenManagerAdapter>().displayManagerServiceProxy_->AsObject();
    }

    screenSessionManagerProxy = new (std::nothrow) ScreenSessionManagerProxy(impl);
    ASSERT_NE(screenSessionManagerProxy, nullptr);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    ret = screenSessionManagerProxy->GetPhysicalScreenIds(screenIds);
    EXPECT_EQ(DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED, ret);
    
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);
    MockMessageParcel::SetReadInt32ErrorFlag(true);
    ret = screenSessionManagerProxy->GetPhysicalScreenIds(screenIds);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);

    MockMessageParcel::SetReadInt32ErrorFlag(false);
    ret = screenSessionManagerProxy->GetPhysicalScreenIds(screenIds);
    EXPECT_EQ(DMError::DM_OK, ret);
}

/**
 * @tc.name: SetVirtualScreenAutoRotation
 * @tc.desc: SetVirtualScreenAutoRotation test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetVirtualScreenAutoRotation, Function | SmallTest | Level1)
{
    ASSERT_TRUE(screenSessionManagerProxy != nullptr);
    ScreenId screenId = 0;
    bool enable = false;
    auto res = screenSessionManagerProxy->SetVirtualScreenAutoRotation(screenId, enable);
    EXPECT_EQ(DMError::DM_ERROR_INVALID_PARAM, res);

    screenId = 111;

    auto ret = screenSessionManagerProxy->SetVirtualScreenAutoRotation(screenId, enable);
    EXPECT_EQ(DMError::DM_ERROR_INVALID_PARAM, ret);
}

/**
 * @tc.name: SetVirtualScreenCursorMode
 * @tc.desc: SetVirtualScreenCursorMode test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetVirtualScreenCursorMode, Function | SmallTest | Level1)
{
    LOG_SetCallback(MyLogCallback);
    ScreenId cursorScreenId = 2111;

    sptr<MockIRemoteObject> remoteMocker = nullptr;
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    DMError ret = proxy->SetVirtualScreenCursorMode(cursorScreenId, RSVirtualScreenCursorMode::HIDE);
    EXPECT_TRUE(g_logMsg.find("remote is null") != std::string::npos);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);

    g_logMsg.clear();
    MockMessageParcel::ClearAllErrorFlag();
    remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    ret = proxy->SetVirtualScreenCursorMode(cursorScreenId, RSVirtualScreenCursorMode::HIDE);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    EXPECT_EQ(ret, DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED);

    g_logMsg.clear();
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    ret = proxy->SetVirtualScreenCursorMode(cursorScreenId, RSVirtualScreenCursorMode::HIDE);
    EXPECT_TRUE(g_logMsg.find("Write screenId failed") != std::string::npos);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);

    g_logMsg.clear();
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint8ErrorFlag(true);
    ret = proxy->SetVirtualScreenCursorMode(cursorScreenId, RSVirtualScreenCursorMode::HIDE);
    EXPECT_TRUE(g_logMsg.find("Write cursor mode failed") != std::string::npos);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);

    g_logMsg.clear();
    MockMessageParcel::ClearAllErrorFlag();
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    ret = proxy->SetVirtualScreenCursorMode(cursorScreenId, RSVirtualScreenCursorMode::HIDE);
    EXPECT_TRUE(g_logMsg.find("SendRequest failed") != std::string::npos);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    remoteMocker->SetRequestResult(ERR_NONE);

    g_logMsg.clear();
    MockMessageParcel::ClearAllErrorFlag();
    proxy->SetVirtualScreenCursorMode(cursorScreenId, RSVirtualScreenCursorMode::HIDE);
    EXPECT_TRUE(g_logMsg.find("SendRequest failed") == std::string::npos);
    MockMessageParcel::ClearAllErrorFlag();
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetScreenPrivacyWindowTagSwitch
 * @tc.desc: SetScreenPrivacyWindowTagSwitch test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetScreenPrivacyWindowTagSwitch, Function | SmallTest | Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId mainScreenId = 0;
    std::vector<std::string> privacyWindowTag{"test1", "test2"};

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    screenSessionManagerProxy->SetScreenPrivacyWindowTagSwitch(mainScreenId, privacyWindowTag, true);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    screenSessionManagerProxy->SetScreenPrivacyWindowTagSwitch(mainScreenId, privacyWindowTag, true);
    EXPECT_TRUE(g_logMsg.find("Write screenId failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteBoolErrorFlag(true);
    screenSessionManagerProxy->SetScreenPrivacyWindowTagSwitch(mainScreenId, privacyWindowTag, true);
    EXPECT_TRUE(g_logMsg.find("Write enable failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    screenSessionManagerProxy->SetScreenPrivacyWindowTagSwitch(mainScreenId, privacyWindowTag, true);
    EXPECT_TRUE(g_logMsg.find("SendRequest failed") == std::string::npos);

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    proxy->SetScreenPrivacyWindowTagSwitch(mainScreenId, privacyWindowTag, true);
    EXPECT_TRUE(g_logMsg.find("SendRequest failed") != std::string::npos);
    remoteMocker->SetRequestResult(ERR_NONE);

    remoteMocker = nullptr;
    proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    proxy->SetScreenPrivacyWindowTagSwitch(mainScreenId, privacyWindowTag, true);
    EXPECT_TRUE(g_logMsg.find("remote is null") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: NotifySwitchUserAnimationFinish
 * @tc.desc: NotifySwitchUserAnimationFinish test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, NotifySwitchUserAnimationFinish, TestSize.Level1)
{
    MockMessageParcel::ClearAllErrorFlag();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(nullptr);
    proxy->NotifySwitchUserAnimationFinish();

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    ASSERT_NE(proxy, nullptr);
    proxy->NotifySwitchUserAnimationFinish();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);
    ASSERT_NE(proxy, nullptr);
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    proxy->NotifySwitchUserAnimationFinish();
    remoteMocker->SetRequestResult(ERR_NONE);
    proxy->NotifySwitchUserAnimationFinish();
    MockMessageParcel::ClearAllErrorFlag();
}

/**
 * @tc.name: NotifyIsFullScreenInForceSplitMode
 * @tc.desc: NotifyIsFullScreenInForceSplitMode test
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, NotifyIsFullScreenInForceSplitMode, TestSize.Level3)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    MockMessageParcel::ClearAllErrorFlag();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(nullptr);
    proxy->NotifyIsFullScreenInForceSplitMode(0, true);
    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    proxy->NotifyIsFullScreenInForceSplitMode(0, true);
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    proxy->NotifyIsFullScreenInForceSplitMode(0, true);
    remoteMocker->SetRequestResult(ERR_NONE);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    proxy->NotifyIsFullScreenInForceSplitMode(0, true);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    MockMessageParcel::ClearAllErrorFlag();

    MockMessageParcel::SetWriteInt32ErrorFlag(true);
    proxy->NotifyIsFullScreenInForceSplitMode(0, true);
    EXPECT_TRUE(g_logMsg.find("Write uid failed") != std::string::npos);
    MockMessageParcel::ClearAllErrorFlag();

    MockMessageParcel::SetWriteBoolErrorFlag(true);
    proxy->NotifyIsFullScreenInForceSplitMode(0, true);
    EXPECT_TRUE(g_logMsg.find("Write isFullScreen failed") != std::string::npos);
    MockMessageParcel::ClearAllErrorFlag();
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetBrightnessInfo
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetBrightnessInfo, TestSize.Level1)
{
    MockMessageParcel::ClearAllErrorFlag();
    ScreenBrightnessInfo brightnessInfo;

    // remote == nullptr
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(nullptr);
    auto ret = proxy->GetBrightnessInfo(0, brightnessInfo);
    EXPECT_EQ(DMError::DM_ERROR_NULLPTR, ret);

    // WriteInterfaceToken failed
    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    proxy =  sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    ASSERT_NE(DMError::DM_ERROR_NULLPTR, ret);
    ret = proxy->GetBrightnessInfo(0, brightnessInfo);
    EXPECT_EQ(DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED, ret);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    // WriteUint64 failed
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    ret = proxy->GetBrightnessInfo(0, brightnessInfo);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);
    MockMessageParcel::SetWriteUint64ErrorFlag(false);

    // SendRequest failed
    ASSERT_NE(proxy, nullptr);
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    ret = proxy->GetBrightnessInfo(0, brightnessInfo);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);
    remoteMocker->SetRequestResult(ERR_NONE);

    // Pass all
    ret = proxy->GetBrightnessInfo(0, brightnessInfo);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);
}

/**
 * @tc.name: GetRoundedCorner
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetRoundedCorner, TestSize.Level1)
{
    MockMessageParcel::ClearAllErrorFlag();
    int radius;

    // remote == nullptr
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(nullptr);
    auto ret = proxy->GetRoundedCorner(0, radius);
    EXPECT_EQ(DMError::DM_ERROR_NULLPTR, ret);

    // WriteInterfaceToken failed
    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    proxy =  sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    ASSERT_NE(proxy, nullptr);
    ret = proxy->GetRoundedCorner(0, radius);
    EXPECT_EQ(DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED, ret);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    // WriteUint64 failed
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    ret = proxy->GetRoundedCorner(0, radius);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    MockMessageParcel::SetWriteUint64ErrorFlag(false);

    // SendRequest failed
    ASSERT_NE(proxy, nullptr);
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    ret = proxy->GetRoundedCorner(0, radius);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    remoteMocker->SetRequestResult(ERR_NONE);

    // Pass all
    ret = proxy->GetRoundedCorner(0, radius);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
}

/**
 * @tc.name: GetSupportsInput
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetSupportsInput, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    bool supportInput;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    screenSessionManagerProxy->GetSupportsInput(0, supportInput);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    screenSessionManagerProxy->GetSupportsInput(0, supportInput);
    EXPECT_TRUE(g_logMsg.find("Write displayId failed") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetSupportsInput
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetSupportsInput, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    bool supportInput = true;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    screenSessionManagerProxy->SetSupportsInput(0, supportInput);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    screenSessionManagerProxy->SetSupportsInput(0, supportInput);
    EXPECT_TRUE(g_logMsg.find("Write displayId failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteBoolErrorFlag(true);
    screenSessionManagerProxy->SetSupportsInput(0, supportInput);
    EXPECT_TRUE(g_logMsg.find("Write supportsInput failed") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetRoundedCorner02
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetRoundedCorner02, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    int radius;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    screenSessionManagerProxy->GetRoundedCorner(0, radius);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    screenSessionManagerProxy->GetRoundedCorner(0, radius);
    EXPECT_TRUE(g_logMsg.find("Write displayId failed") != std::string::npos);
    LOG_SetCallback(nullptr);

    auto proxyNull = sptr<ScreenSessionManagerProxy>::MakeSptr(nullptr);
    auto ret = proxyNull->GetRoundedCorner(0, radius);
    EXPECT_EQ(ret, DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: GetSupportsInput01
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetSupportsInput01, TestSize.Level1)
{
    MockMessageParcel::ClearAllErrorFlag();
    bool supportInput;

    // remote == nullptr
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(nullptr);
    auto ret = proxy->GetSupportsInput(0, supportInput);
    EXPECT_EQ(DMError::DM_ERROR_NULLPTR, ret);

    // WriteInterfaceToken failed
    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    proxy =  sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    ASSERT_NE(DMError::DM_ERROR_NULLPTR, ret);
    ret = proxy->GetSupportsInput(0, supportInput);
    EXPECT_EQ(DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED, ret);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    // WriteUint64 failed
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    ret = proxy->GetSupportsInput(0, supportInput);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);
    MockMessageParcel::SetWriteUint64ErrorFlag(false);

    // SendRequest failed
    ASSERT_NE(proxy, nullptr);
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    ret = proxy->GetSupportsInput(0, supportInput);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);
    remoteMocker->SetRequestResult(ERR_NONE);

    // Pass all
    ret = proxy->GetSupportsInput(0, supportInput);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);
}

/**
 * @tc.name: SetSupportsInput01
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetSupportsInput01, TestSize.Level1)
{
    MockMessageParcel::ClearAllErrorFlag();
    bool supportInput = false;

    // remote == nullptr
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(nullptr);
    auto ret = proxy->SetSupportsInput(0, supportInput);
    EXPECT_EQ(DMError::DM_ERROR_NULLPTR, ret);

    // WriteInterfaceToken failed
    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    proxy =  sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    ASSERT_NE(DMError::DM_ERROR_NULLPTR, ret);
    ret = proxy->SetSupportsInput(0, supportInput);
    EXPECT_EQ(DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED, ret);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    // WriteUint64 failed
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    ret = proxy->SetSupportsInput(0, supportInput);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);
    MockMessageParcel::SetWriteUint64ErrorFlag(false);

    // WriteBool failed
    MockMessageParcel::SetWriteBoolErrorFlag(true);
    ret = proxy->SetSupportsInput(0, supportInput);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);
    MockMessageParcel::SetWriteBoolErrorFlag(false);

    // SendRequest failed
    ASSERT_NE(proxy, nullptr);
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    ret = proxy->SetSupportsInput(0, supportInput);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);
    remoteMocker->SetRequestResult(ERR_NONE);

    // Pass all
    ret = proxy->SetSupportsInput(0, supportInput);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);
}

/**
 * @tc.name: GetBundleName
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetBundleName, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    std::string bundleName = "";

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    screenSessionManagerProxy->GetBundleName(0, bundleName);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    screenSessionManagerProxy->GetBundleName(0, bundleName);
    EXPECT_TRUE(g_logMsg.find("Write displayId failed") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetBundleName01
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetBundleName01, TestSize.Level1)
{
    MockMessageParcel::ClearAllErrorFlag();
    std::string bundleName = "";

    // remote == nullptr
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(nullptr);
    auto ret = proxy->GetBundleName(0, bundleName);
    EXPECT_EQ(DMError::DM_ERROR_NULLPTR, ret);

    // WriteInterfaceToken failed
    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    proxy =  sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    ASSERT_NE(DMError::DM_ERROR_NULLPTR, ret);
    ret = proxy->GetBundleName(0, bundleName);
    EXPECT_EQ(DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED, ret);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    // WriteUint64 failed
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    ret = proxy->GetBundleName(0, bundleName);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);
    MockMessageParcel::SetWriteUint64ErrorFlag(false);

    // WriteBool failed
    MockMessageParcel::SetWriteBoolErrorFlag(true);
    ret = proxy->GetBundleName(0, bundleName);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);
    MockMessageParcel::SetWriteBoolErrorFlag(false);

    // SendRequest failed
    ASSERT_NE(proxy, nullptr);
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    ret = proxy->GetBundleName(0, bundleName);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);
    remoteMocker->SetRequestResult(ERR_NONE);

    // Pass all
    ret = proxy->GetBundleName(0, bundleName);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);
}

/**
 * @tc.name: SetOrientation
 * @tc.desc: SetOrientation
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetOrientation02, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1234;
    Orientation orientation = Orientation::HORIZONTAL;
 
    // remote == nullptr
    auto proxyNull = sptr<ScreenSessionManagerProxy>::MakeSptr(nullptr);
    proxyNull->SetOrientation(screenId, orientation, false);
    EXPECT_TRUE(g_logMsg.find("remote is null") != std::string::npos);
 
    // WriteInterfaceToken failed
    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    sptr<ScreenSessionManagerProxy> proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    ASSERT_NE(proxy, nullptr);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    g_logMsg.clear();
    proxy->SetOrientation(screenId, orientation, false);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
 
    // Write screenId failed
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    g_logMsg.clear();
    proxy->SetOrientation(screenId, orientation, false);
    EXPECT_TRUE(g_logMsg.find("Write screenId failed") != std::string::npos);
 
    // Write orientation failed
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint32ErrorFlag(true);
    g_logMsg.clear();
    proxy->SetOrientation(screenId, orientation, false);
    EXPECT_TRUE(g_logMsg.find("Write orientation failed") != std::string::npos);
 
    // Write isFromNapi failed
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteBoolErrorFlag(true);
    g_logMsg.clear();
    proxy->SetOrientation(screenId, orientation, false);
    EXPECT_TRUE(g_logMsg.find("Write isFromNapi failed") != std::string::npos);
 
    // SendRequest failed
    MockMessageParcel::ClearAllErrorFlag();
    g_logMsg.clear();
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    proxy->SetOrientation(screenId, orientation, false);
    EXPECT_TRUE(g_logMsg.find("SendRequest failed") != std::string::npos);
    remoteMocker->SetRequestResult(ERR_NONE);
 
    MockMessageParcel::ClearAllErrorFlag();
    g_logMsg.clear();
    proxy->SetOrientation(screenId, orientation, false);
    EXPECT_FALSE(g_logMsg.find("SendRequest failed") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetSkipColorSpaceConversion
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetSkipColorSpaceConversion, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    bool isSkipColorSpaceConversion = true;

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    screenSessionManagerProxy->SetSkipColorSpaceConversion(0, isSkipColorSpaceConversion);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    screenSessionManagerProxy->SetSkipColorSpaceConversion(0, isSkipColorSpaceConversion);
    EXPECT_TRUE(g_logMsg.find("Write displayId failed") != std::string::npos);

    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteBoolErrorFlag(true);
    screenSessionManagerProxy->SetSkipColorSpaceConversion(0, isSkipColorSpaceConversion);
    EXPECT_TRUE(g_logMsg.find("Write isSkipColorSpaceConversion failed") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetSkipColorSpaceConversion01
 * @tc.desc: normal function
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetSkipColorSpaceConversion01, TestSize.Level1)
{
    MockMessageParcel::ClearAllErrorFlag();
    bool isSkipColorSpaceConversion = true;

    // remote == nullptr
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(nullptr);
    auto ret = proxy->SetSkipColorSpaceConversion(0, isSkipColorSpaceConversion);
    EXPECT_EQ(DMError::DM_ERROR_NULLPTR, ret);

    // WriteInterfaceToken failed
    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    ret = proxy->SetSkipColorSpaceConversion(0, isSkipColorSpaceConversion);
    EXPECT_EQ(DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED, ret);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);

    // WriteUint64 failed
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    ret = proxy->SetSkipColorSpaceConversion(0, isSkipColorSpaceConversion);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);
    MockMessageParcel::SetWriteUint64ErrorFlag(false);

    // WriteBool failed
    MockMessageParcel::SetWriteBoolErrorFlag(true);
    ret = proxy->SetSkipColorSpaceConversion(0, isSkipColorSpaceConversion);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);
    MockMessageParcel::SetWriteBoolErrorFlag(false);

    // SendRequest failed
    ASSERT_NE(proxy, nullptr);
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    ret = proxy->SetSkipColorSpaceConversion(0, isSkipColorSpaceConversion);
    EXPECT_EQ(DMError::DM_ERROR_IPC_FAILED, ret);
    remoteMocker->SetRequestResult(ERR_NONE);
}

/**
 * @tc.name: ResizeVirtualScreen
 * @tc.desc: ResizeVirtualScreen
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, ResizeVirtualScreen, TestSize.Level1)
{
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 2111;
    uint32_t width = 1024;
    uint32_t height = 1024;
    uint32_t renderWidth = 2048;
    uint32_t renderHeight = 2048;
    // remote is null
    sptr<MockIRemoteObject> remoteMocker = nullptr;
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    DMError ret = proxy->ResizeVirtualScreen(screenId, width, height, renderWidth, renderHeight);
    EXPECT_EQ(ret, DMError::DM_ERROR_REMOTE_CREATE_FAILED);
    // write token failed
    g_logMsg.clear();
    MockMessageParcel::ClearAllErrorFlag();
    remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    ret = proxy->ResizeVirtualScreen(screenId, width, height, renderWidth, renderHeight);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    EXPECT_EQ(ret, DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED);
    // Write screenId failed
    g_logMsg.clear();
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    ret = proxy->ResizeVirtualScreen(screenId, width, height, renderWidth, renderHeight);
    EXPECT_TRUE(g_logMsg.find("WriteUnit64 screenId failed") != std::string::npos);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    // Write uint32 failed
    g_logMsg.clear();
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint32ErrorFlag(true);
    ret = proxy->ResizeVirtualScreen(screenId, width, height, renderWidth, renderHeight);
    EXPECT_TRUE(g_logMsg.find("WriteUnit32 width failed") != std::string::npos);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    // SendRequest failed
    g_logMsg.clear();
    MockMessageParcel::ClearAllErrorFlag();
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    ret = proxy->ResizeVirtualScreen(screenId, width, height, renderWidth, renderHeight);
    EXPECT_TRUE(g_logMsg.find("SendRequest failed") != std::string::npos);
    remoteMocker->SetRequestResult(ERR_NONE);
    // all success
    g_logMsg.clear();
    MockMessageParcel::ClearAllErrorFlag();
    ret = proxy->ResizeVirtualScreen(screenId, width, height, renderWidth, renderHeight);
    EXPECT_EQ(ret, DMError::DM_OK);
    MockMessageParcel::ClearAllErrorFlag();
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetHoverBlockListTestMockSendRequestFail
 * @tc.desc: mock
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetHoverBlockListTestMockSendRequestFail, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    proxy->SetHoverBlockList({"11", "22"});
    EXPECT_TRUE(g_logMsg.find("SendRequest failed") != std::string::npos);
    // all success
    g_logMsg.clear();
    remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    ASSERT_NE(proxy, nullptr);
    proxy->SetHoverBlockList({"11", "22"});

    g_logMsg.clear();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    proxy->SetHoverBlockList({"11", "22"});
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    MockMessageParcel::ClearAllErrorFlag();
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetHoverBlockListTestMockWriteParamFail
 * @tc.desc: mock write string vector param fail
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetHoverBlockListTestMockWriteParamFail, TestSize.Level1)
{
    #define ENABLE_MOCK_WRITE_STRING_VECTOR true
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    MockMessageParcel::ClearAllErrorFlag();
    // Write state failed
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);
    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::SetReadStringVectorErrorFlag(true);
    proxy->SetHoverBlockList({});
    EXPECT_TRUE(g_logMsg.find("Write hoverBlockList failed") != std::string::npos);
    LOG_SetCallback(nullptr);
    #undef ENABLE_MOCK_WRITE_STRING_VECTOR
}

/**
 * @tc.name: SetHoverBlockListTestMockRemoteNullptr
 * @tc.desc: mock remote nullptr
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetHoverBlockListTestMockRemoteNullptr, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);

    sptr<MockIRemoteObject> remoteMocker = nullptr;
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    proxy->SetHoverBlockList({"11", "22"});
    EXPECT_TRUE(g_logMsg.find("Remote is nullptr") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: IsCapturedByBundleNameList001
 * @tc.desc: IsCapturedByBundleNameList with remote is nullptr
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, IsCapturedByBundleNameList001, TestSize.Level1)
{
    sptr<IRemoteObject> remoteMocker = nullptr;
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    std::vector<std::string> bundleNameList = {"com.test.app"};
    auto ret = proxy->IsCapturedByBundleNameList(bundleNameList);
    EXPECT_EQ(ret, false);
}

/**
 * @tc.name: IsCapturedByBundleNameList002
 * @tc.desc: IsCapturedByBundleNameList with WriteInterfaceToken failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, IsCapturedByBundleNameList002, TestSize.Level1)
{
    MockMessageParcel::ClearAllErrorFlag();

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    
    std::vector<std::string> bundleNameList = {"com.test.app"};
    auto ret = proxy->IsCapturedByBundleNameList(bundleNameList);
    EXPECT_EQ(ret, false);

    MockMessageParcel::ClearAllErrorFlag();
}

/**
 * @tc.name: IsCapturedByBundleNameList003
 * @tc.desc: IsCapturedByBundleNameList with WriteStringVector failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, IsCapturedByBundleNameList003, TestSize.Level1)
{
    MockMessageParcel::ClearAllErrorFlag();

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::SetWriteStringVectorErrorFlag(true);
    
    std::vector<std::string> bundleNameList = {"com.test.app"};
    auto ret = proxy->IsCapturedByBundleNameList(bundleNameList);
    EXPECT_EQ(ret, false);

    MockMessageParcel::ClearAllErrorFlag();
}

/**
 * @tc.name: IsCapturedByBundleNameList004
 * @tc.desc: IsCapturedByBundleNameList with SendRequest failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, IsCapturedByBundleNameList004, TestSize.Level1)
{
    MockMessageParcel::ClearAllErrorFlag();

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    
    std::vector<std::string> bundleNameList = {"com.test.app"};
    auto ret = proxy->IsCapturedByBundleNameList(bundleNameList);
    EXPECT_EQ(ret, false);
    
    remoteMocker->SetRequestResult(ERR_NONE);
    MockMessageParcel::ClearAllErrorFlag();
}

/**
 * @tc.name: IsCapturedByBundleNameList005
 * @tc.desc: normal
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, IsCapturedByBundleNameList005, TestSize.Level1)
{
    MockMessageParcel::ClearAllErrorFlag();
    
    std::vector<std::string> bundleNameList = {"com.test.app"};
    auto ret = screenSessionManagerProxy->IsCapturedByBundleNameList(bundleNameList);
    EXPECT_EQ(ret, false);
}

/**
 * @tc.name: IsCapturedByBundleNameList006
 * @tc.desc: empty bundleNameList
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, IsCapturedByBundleNameList006, TestSize.Level1)
{
    MockMessageParcel::ClearAllErrorFlag();
    
    std::vector<std::string> bundleNameList;
    auto ret = screenSessionManagerProxy->IsCapturedByBundleNameList(bundleNameList);
    EXPECT_EQ(ret, false);
}

/**
 * @tc.name: SetOrientationWithOptions01
 * @tc.desc: SetOrientation with Options - remote is nullptr
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetOrientationWithOptions01, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1234;
    Orientation orientation = Orientation::HORIZONTAL;
    OrientationOptions options;
    options.needAnimation = true;
    options.ignoreRotationLock = false;

    // remote == nullptr
    auto proxyNull = sptr<ScreenSessionManagerProxy>::MakeSptr(nullptr);
    auto ret = proxyNull->SetOrientation(screenId, orientation, options, false);
    EXPECT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    EXPECT_TRUE(g_logMsg.find("remote is null") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetOrientationWithOptions02
 * @tc.desc: SetOrientation with Options - WriteInterfaceToken failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetOrientationWithOptions02, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1234;
    Orientation orientation = Orientation::HORIZONTAL;
    OrientationOptions options;
    options.needAnimation = true;
    options.ignoreRotationLock = false;

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    sptr<ScreenSessionManagerProxy> proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    ASSERT_NE(proxy, nullptr);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto ret = proxy->SetOrientation(screenId, orientation, options, false);
    EXPECT_EQ(ret, DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetOrientationWithOptions03
 * @tc.desc: SetOrientation with Options - Write screenId failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetOrientationWithOptions03, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1234;
    Orientation orientation = Orientation::HORIZONTAL;
    OrientationOptions options;
    options.needAnimation = true;
    options.ignoreRotationLock = false;

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    sptr<ScreenSessionManagerProxy> proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    ASSERT_NE(proxy, nullptr);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    auto ret = proxy->SetOrientation(screenId, orientation, options, false);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    EXPECT_TRUE(g_logMsg.find("Write screenId failed") != std::string::npos);
    MockMessageParcel::SetWriteUint64ErrorFlag(false);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetOrientationWithOptions04
 * @tc.desc: SetOrientation with Options - Write orientation failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetOrientationWithOptions04, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1234;
    Orientation orientation = Orientation::HORIZONTAL;
    OrientationOptions options;
    options.needAnimation = true;
    options.ignoreRotationLock = false;

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    sptr<ScreenSessionManagerProxy> proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    ASSERT_NE(proxy, nullptr);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint32ErrorFlag(true);
    auto ret = proxy->SetOrientation(screenId, orientation, options, false);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    EXPECT_TRUE(g_logMsg.find("Write orientation failed") != std::string::npos);
    MockMessageParcel::SetWriteUint32ErrorFlag(false);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetOrientationWithOptions05
 * @tc.desc: SetOrientation with Options - Write needAnimation failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetOrientationWithOptions05, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1234;
    Orientation orientation = Orientation::HORIZONTAL;
    OrientationOptions options;
    options.needAnimation = true;
    options.ignoreRotationLock = false;

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    sptr<ScreenSessionManagerProxy> proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    ASSERT_NE(proxy, nullptr);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteBoolErrorFlag(true);
    auto ret = proxy->SetOrientation(screenId, orientation, options, false);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    EXPECT_TRUE(g_logMsg.find("Write needAnimation failed") != std::string::npos);
    MockMessageParcel::SetWriteBoolErrorFlag(false);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetOrientationWithOptions06
 * @tc.desc: SetOrientation with Options - SendRequest failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetOrientationWithOptions06, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1234;
    Orientation orientation = Orientation::HORIZONTAL;
    OrientationOptions options;
    options.needAnimation = true;
    options.ignoreRotationLock = false;

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    sptr<ScreenSessionManagerProxy> proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    ASSERT_NE(proxy, nullptr);
    MockMessageParcel::ClearAllErrorFlag();
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    auto ret = proxy->SetOrientation(screenId, orientation, options, false);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    EXPECT_TRUE(g_logMsg.find("SendRequest failed") != std::string::npos);
    remoteMocker->SetRequestResult(ERR_NONE);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: SetOrientationWithOptions09
 * @tc.desc: SetOrientation with Options - normal success case
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, SetOrientationWithOptions09, TestSize.Level1)
{
    ScreenId screenId = 1234;
    Orientation orientation = Orientation::VERTICAL;
    OrientationOptions options;
    options.needAnimation = false;
    options.ignoreRotationLock = true;

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    sptr<ScreenSessionManagerProxy> proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    ASSERT_NE(proxy, nullptr);
    MockMessageParcel::ClearAllErrorFlag();
    auto ret = proxy->SetOrientation(screenId, orientation, options, true);
    EXPECT_EQ(ret, DMError::DM_OK);
}

/**
 * @tc.name: GetScreenCapability01
 * @tc.desc: GetScreenCapability with remote is nullptr
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetScreenCapability01, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1001;
    ScreenCapability capability;

    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(nullptr);
    auto ret = proxy->GetScreenCapability(screenId, capability);
    EXPECT_EQ(ret, DMError::DM_ERROR_NULLPTR);
    EXPECT_TRUE(g_logMsg.find("remote is nullptr") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetScreenCapability02
 * @tc.desc: GetScreenCapability with WriteInterfaceToken failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetScreenCapability02, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1001;
    ScreenCapability capability;

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto ret = proxy->GetScreenCapability(screenId, capability);
    EXPECT_EQ(ret, DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetScreenCapability03
 * @tc.desc: GetScreenCapability with WriteUint64 screenId failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetScreenCapability03, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1001;
    ScreenCapability capability;

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    auto ret = proxy->GetScreenCapability(screenId, capability);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    EXPECT_TRUE(g_logMsg.find("WriteUint64 screenId failed") != std::string::npos);
    MockMessageParcel::SetWriteUint64ErrorFlag(false);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetScreenCapability04
 * @tc.desc: GetScreenCapability with SendRequest failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetScreenCapability04, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1001;
    ScreenCapability capability;

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    auto ret = proxy->GetScreenCapability(screenId, capability);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    EXPECT_TRUE(g_logMsg.find("SendRequest failed") != std::string::npos);
    remoteMocker->SetRequestResult(ERR_NONE);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetScreenCapability05
 * @tc.desc: GetScreenCapability normal success
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetScreenCapability05, TestSize.Level1)
{
    ScreenId screenId = 1001;
    ScreenCapability capability;

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    remoteMocker->SetRequestResult(ERR_NONE);
    auto ret = proxy->GetScreenCapability(screenId, capability);
    EXPECT_EQ(ret, DMError::DM_OK);
    EXPECT_EQ(capability.phyWidth_, 0);
    EXPECT_EQ(capability.phyHeight_, 0);
    EXPECT_EQ(capability.interfaceType_, static_cast<ScreenInterfaceType>(0));
    EXPECT_EQ(capability.colorBitDepth_, 0);
}

/**
 * @tc.name: AddVirtualScreenSurface01
 * @tc.desc: AddVirtualScreenSurface with remote is nullptr
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, AddVirtualScreenSurface01, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1001;
    sptr<IBufferProducer> surface = nullptr;
    DMRect surfaceRegion = {0, 0, 100, 100};

    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(nullptr);
    auto ret = proxy->AddVirtualScreenSurface(screenId, surface, surfaceRegion);
    EXPECT_EQ(ret, DMError::DM_ERROR_REMOTE_CREATE_FAILED);
    EXPECT_TRUE(g_logMsg.find("remote is nullptr") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: AddVirtualScreenSurface02
 * @tc.desc: AddVirtualScreenSurface with WriteInterfaceToken failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, AddVirtualScreenSurface02, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1001;
    sptr<IBufferProducer> surface = nullptr;
    DMRect surfaceRegion = {0, 0, 100, 100};

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto ret = proxy->AddVirtualScreenSurface(screenId, surface, surfaceRegion);
    EXPECT_EQ(ret, DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: AddVirtualScreenSurface03
 * @tc.desc: AddVirtualScreenSurface with WriteUint64 screenId failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, AddVirtualScreenSurface03, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1001;
    sptr<IBufferProducer> surface = nullptr;
    DMRect surfaceRegion = {0, 0, 100, 100};

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    auto ret = proxy->AddVirtualScreenSurface(screenId, surface, surfaceRegion);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    EXPECT_TRUE(g_logMsg.find("Write screenId/surface/surfaceRegion failed") != std::string::npos);
    MockMessageParcel::SetWriteUint64ErrorFlag(false);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: AddVirtualScreenSurface04
 * @tc.desc: AddVirtualScreenSurface with SendRequest failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, AddVirtualScreenSurface04, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1001;
    sptr<IBufferProducer> surface = nullptr;
    DMRect surfaceRegion = {0, 0, 100, 100};

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    auto ret = proxy->AddVirtualScreenSurface(screenId, surface, surfaceRegion);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    EXPECT_TRUE(g_logMsg.find("SendRequest failed") != std::string::npos);
    remoteMocker->SetRequestResult(ERR_NONE);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: AddVirtualScreenSurface05
 * @tc.desc: AddVirtualScreenSurface normal success with surface nullptr
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, AddVirtualScreenSurface05, TestSize.Level1)
{
    ScreenId screenId = 1001;
    sptr<IBufferProducer> surface = nullptr;
    DMRect surfaceRegion = {0, 0, 100, 100};

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    remoteMocker->SetRequestResult(ERR_NONE);
    auto ret = proxy->AddVirtualScreenSurface(screenId, surface, surfaceRegion);
    EXPECT_EQ(ret, DMError::DM_OK);
}

/**
 * @tc.name: RemoveVirtualScreenSurface01
 * @tc.desc: RemoveVirtualScreenSurface with remote is nullptr
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, RemoveVirtualScreenSurface01, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1001;
    sptr<IBufferProducer> surface = nullptr;

    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(nullptr);
    auto ret = proxy->RemoveVirtualScreenSurface(screenId, surface);
    EXPECT_EQ(ret, DMError::DM_ERROR_REMOTE_CREATE_FAILED);
    EXPECT_TRUE(g_logMsg.find("remote is nullptr") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: RemoveVirtualScreenSurface02
 * @tc.desc: RemoveVirtualScreenSurface with WriteInterfaceToken failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, RemoveVirtualScreenSurface02, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1001;
    sptr<IBufferProducer> surface = nullptr;

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto ret = proxy->RemoveVirtualScreenSurface(screenId, surface);
    EXPECT_EQ(ret, DMError::DM_ERROR_WRITE_INTERFACE_TOKEN_FAILED);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken failed") != std::string::npos);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: RemoveVirtualScreenSurface03
 * @tc.desc: RemoveVirtualScreenSurface with WriteUint64 screenId failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, RemoveVirtualScreenSurface03, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1001;
    sptr<IBufferProducer> surface = nullptr;

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    auto ret = proxy->RemoveVirtualScreenSurface(screenId, surface);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    EXPECT_TRUE(g_logMsg.find("Write screenId/surface failed") != std::string::npos);
    MockMessageParcel::SetWriteUint64ErrorFlag(false);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: RemoveVirtualScreenSurface04
 * @tc.desc: RemoveVirtualScreenSurface with SendRequest failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, RemoveVirtualScreenSurface04, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1001;
    sptr<IBufferProducer> surface = nullptr;

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    auto ret = proxy->RemoveVirtualScreenSurface(screenId, surface);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    EXPECT_TRUE(g_logMsg.find("SendRequest failed") != std::string::npos);
    remoteMocker->SetRequestResult(ERR_NONE);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: RemoveVirtualScreenSurface05
 * @tc.desc: RemoveVirtualScreenSurface normal success with surface nullptr
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, RemoveVirtualScreenSurface05, TestSize.Level1)
{
    ScreenId screenId = 1001;
    sptr<IBufferProducer> surface = nullptr;

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    remoteMocker->SetRequestResult(ERR_NONE);
    auto ret = proxy->RemoveVirtualScreenSurface(screenId, surface);
    EXPECT_EQ(ret, DMError::DM_OK);
}

/**
 * @tc.name: AddVirtualScreenSurface06
 * @tc.desc: AddVirtualScreenSurface with WriteInt32 failed (surfaceRegion.posX_)
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, AddVirtualScreenSurface06, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1001;
    sptr<IBufferProducer> surface = nullptr;
    DMRect surfaceRegion = {0, 0, 100, 100};

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInt32ErrorFlag(true);
    auto ret = proxy->AddVirtualScreenSurface(screenId, surface, surfaceRegion);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    EXPECT_TRUE(g_logMsg.find("Write screenId/surface/surfaceRegion failed") != std::string::npos);
    MockMessageParcel::SetWriteInt32ErrorFlag(false);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: AddVirtualScreenSurface07
 * @tc.desc: AddVirtualScreenSurface with WriteUint32 failed (surfaceRegion.width_)
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, AddVirtualScreenSurface07, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1001;
    sptr<IBufferProducer> surface = nullptr;
    DMRect surfaceRegion = {0, 0, 100, 100};

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint32ErrorFlag(true);
    auto ret = proxy->AddVirtualScreenSurface(screenId, surface, surfaceRegion);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    MockMessageParcel::SetWriteUint32ErrorFlag(false);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: AddVirtualScreenSurface08
 * @tc.desc: AddVirtualScreenSurface with WriteBool failed (isSurfaceValid)
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, AddVirtualScreenSurface08, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1001;
    sptr<IBufferProducer> surface = nullptr;
    DMRect surfaceRegion = {0, 0, 100, 100};

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteBoolErrorFlag(true);
    auto ret = proxy->AddVirtualScreenSurface(screenId, surface, surfaceRegion);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    EXPECT_TRUE(g_logMsg.find("Write screenId/surface/surfaceRegion failed") != std::string::npos);
    MockMessageParcel::SetWriteBoolErrorFlag(false);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: RemoveVirtualScreenSurface06
 * @tc.desc: RemoveVirtualScreenSurface with WriteBool failed (isSurfaceValid)
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, RemoveVirtualScreenSurface06, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1001;
    sptr<IBufferProducer> surface = nullptr;

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteBoolErrorFlag(true);
    auto ret = proxy->RemoveVirtualScreenSurface(screenId, surface);
    EXPECT_EQ(ret, DMError::DM_ERROR_IPC_FAILED);
    EXPECT_TRUE(g_logMsg.find("Write screenId/surface failed") != std::string::npos);
    MockMessageParcel::SetWriteBoolErrorFlag(false);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetRenderSession01
 * @tc.desc: GetRenderSession with remote is null
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetRenderSession01, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 0;

    sptr<MockIRemoteObject> remoteMocker = nullptr;
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    auto ret = proxy->GetRenderSession(screenId);
    EXPECT_EQ(ret, nullptr);
    EXPECT_TRUE(g_logMsg.find("remote is null") != std::string::npos);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetRenderSession02
 * @tc.desc: GetRenderSession with WriteInterfaceToken failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetRenderSession02, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 0;

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(true);
    auto ret = proxy->GetRenderSession(screenId);
    EXPECT_EQ(ret, nullptr);
    EXPECT_TRUE(g_logMsg.find("WriteInterfaceToken Failed") != std::string::npos);
    MockMessageParcel::SetWriteInterfaceTokenErrorFlag(false);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetRenderSession03
 * @tc.desc: GetRenderSession with WriteUint64 (screenId) failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetRenderSession03, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1001;

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    MockMessageParcel::SetWriteUint64ErrorFlag(true);
    auto ret = proxy->GetRenderSession(screenId);
    EXPECT_EQ(ret, nullptr);
    EXPECT_TRUE(g_logMsg.find("Write screenId failed") != std::string::npos);
    MockMessageParcel::SetWriteUint64ErrorFlag(false);
    LOG_SetCallback(nullptr);
}

/**
 * @tc.name: GetRenderSession04
 * @tc.desc: GetRenderSession with SendRequest failed
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionManagerProxyTest, GetRenderSession04, TestSize.Level1)
{
    g_logMsg.clear();
    LOG_SetCallback(MyLogCallback);
    ScreenId screenId = 1001;

    sptr<MockIRemoteObject> remoteMocker = sptr<MockIRemoteObject>::MakeSptr();
    auto proxy = sptr<ScreenSessionManagerProxy>::MakeSptr(remoteMocker);
    MockMessageParcel::ClearAllErrorFlag();
    remoteMocker->SetRequestResult(ERR_INVALID_DATA);
    auto ret = proxy->GetRenderSession(screenId);
    EXPECT_EQ(ret, nullptr);
    EXPECT_TRUE(g_logMsg.find("Send TRANS_ID_GET_RENDER_SESSION request failed") != std::string::npos);
    remoteMocker->SetRequestResult(ERR_NONE);
    LOG_SetCallback(nullptr);
}
} // namespace
} // namespace OHOS::Rosen
