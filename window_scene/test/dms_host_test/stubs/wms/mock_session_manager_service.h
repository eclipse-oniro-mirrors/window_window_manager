/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for the product header wmserver/include/mock_session_manager_service.h.
 * The product header declares the system ability that acts for the session manager service in the
 * scene board architecture, and it includes the interfaces of the session manager. The host build keeps
 * only the methods that the display manager calls. The calls are recorded by WmsStub, see
 * "wms_stub.h".
 */
#ifndef DMS_HOST_TEST_STUBS_WMS_MOCK_SESSION_MANAGER_SERVICE_H
#define DMS_HOST_TEST_STUBS_WMS_MOCK_SESSION_MANAGER_SERVICE_H

#include <cstdint>
#include <string>
#include <vector>

#include "dm_common.h"

namespace OHOS {
namespace Rosen {
class MockSessionManagerService {
public:
    static MockSessionManagerService& GetInstance();

    void NotifyWMSConnected(int32_t userId, DisplayId screenId, bool isColdStart);
    void AddSkipSelfWhenShowOnVirtualScreenList(const std::vector<int32_t>& persistentIds, int32_t userId);
    void RemoveSkipSelfWhenShowOnVirtualScreenList(const std::vector<int32_t>& persistentIds, int32_t userId);
    void GetProcessSurfaceNodeIdByPersistentId(const int32_t pid, const std::vector<uint64_t>& windowIdList,
        std::vector<uint64_t>& surfaceNodeIds);
    void SetScreenPrivacyWindowTagSwitch(uint64_t screenId, const std::vector<std::string>& privacyWindowTags,
        bool enable);

private:
    MockSessionManagerService() = default;
    ~MockSessionManagerService() = default;
};
} // namespace Rosen
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_WMS_MOCK_SESSION_MANAGER_SERVICE_H
