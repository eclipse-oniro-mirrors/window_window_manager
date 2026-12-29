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

// Host-side implementation of the "mock_session_manager_service.h" replacement.

#include "mock_session_manager_service.h"

#include <algorithm>

#include "wms_stub.h"

namespace OHOS::DmsHostTest {
WmsStub& WmsStub::Instance()
{
    // The product code may use the stub while its static objects are destroyed, after main() has
    // returned. The stub must still exist then.
    static WmsStub* instance = new WmsStub();
    return *instance;
}

void WmsStub::Reset()
{
    calls.clear();
}

size_t WmsStub::CountCalls(const std::string& name) const
{
    return Calls(name).size();
}

std::vector<std::string> WmsStub::Calls(const std::string& name) const
{
    std::vector<std::string> result;
    for (const auto& call : calls) {
        if (call.compare(0, name.size(), name) == 0 && call.size() > name.size() && call[name.size()] == ':') {
            result.push_back(call);
        }
    }
    return result;
}
} // namespace OHOS::DmsHostTest

namespace OHOS {
namespace Rosen {
namespace {
template <typename T>
std::string Join(const std::vector<T>& values)
{
    std::string text;
    for (const auto& value : values) {
        text += (text.empty() ? "" : ",") + std::to_string(value);
    }
    return text;
}
} // namespace

MockSessionManagerService& MockSessionManagerService::GetInstance()
{
    // Never destroyed: the product code may call this while its static objects are destroyed,
    // after main() has returned.
    static MockSessionManagerService* service = new MockSessionManagerService();
    return *service;
}

void MockSessionManagerService::NotifyWMSConnected(int32_t userId, DisplayId screenId, bool isColdStart)
{
    DmsHostTest::WmsStub::Instance().calls.push_back("NotifyWMSConnected:" + std::to_string(userId) + ":" +
        std::to_string(screenId) + ":" + (isColdStart ? "1" : "0"));
}

void MockSessionManagerService::AddSkipSelfWhenShowOnVirtualScreenList(const std::vector<int32_t>& persistentIds,
    int32_t userId)
{
    DmsHostTest::WmsStub::Instance().calls.push_back("AddSkipSelfWhenShowOnVirtualScreenList:" +
        std::to_string(userId) + ":" + Join(persistentIds));
}

void MockSessionManagerService::RemoveSkipSelfWhenShowOnVirtualScreenList(const std::vector<int32_t>& persistentIds,
    int32_t userId)
{
    DmsHostTest::WmsStub::Instance().calls.push_back("RemoveSkipSelfWhenShowOnVirtualScreenList:" +
        std::to_string(userId) + ":" + Join(persistentIds));
}

void MockSessionManagerService::GetProcessSurfaceNodeIdByPersistentId(const int32_t pid,
    const std::vector<uint64_t>& windowIdList, std::vector<uint64_t>& surfaceNodeIds)
{
    DmsHostTest::WmsStub::Instance().calls.push_back("GetProcessSurfaceNodeIdByPersistentId:" +
        std::to_string(pid) + ":" + Join(windowIdList));
    // The session manager service knows no window on the host.
    surfaceNodeIds.assign(windowIdList.size(), 0);
}

void MockSessionManagerService::SetScreenPrivacyWindowTagSwitch(uint64_t screenId,
    const std::vector<std::string>& privacyWindowTags, bool enable)
{
    std::string tags;
    for (const std::string& tag : privacyWindowTags) {
        tags += tag + ",";
    }
    DmsHostTest::WmsStub::Instance().calls.push_back("SetScreenPrivacyWindowTagSwitch:" +
        std::to_string(screenId) + ":" + (enable ? "1" : "0") + ":" + tags);
}
} // namespace Rosen
} // namespace OHOS
