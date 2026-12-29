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
 * State behind the replacement of the product header "mock_session_manager_service.h".
 * This file does not exist on the device.
 *
 * The display manager reports to the session manager service through MockSessionManagerService.
 * On the host nobody receives the reports: every call is recorded in "calls".
 */

#ifndef DMS_HOST_TEST_STUBS_WMS_STUB_H
#define DMS_HOST_TEST_STUBS_WMS_STUB_H

#include <string>
#include <vector>

namespace OHOS::DmsHostTest {

class WmsStub {
public:
    static WmsStub& Instance();

    // Clears the calls.
    void Reset();

    // The calls that the display manager has made, in order. Each call is
    // "<name>:<userId or screenId>:<detail>":
    // - "NotifyWMSConnected:<userId>:<screenId>:<coldStart>" with coldStart 0 or 1
    // - "AddSkipSelfWhenShowOnVirtualScreenList:<userId>:<persistentIds>" with the ids joined by ','
    // - "RemoveSkipSelfWhenShowOnVirtualScreenList:<userId>:<persistentIds>"
    // - "GetProcessSurfaceNodeIdByPersistentId:<pid>:<windowIds>"
    // - "SetScreenPrivacyWindowTagSwitch:<screenId>:<enable>:<tags>" with enable 0 or 1 and every
    //   tag followed by a comma
    std::vector<std::string> calls;

    // How many recorded calls have the given name, which is the text before the first colon.
    size_t CountCalls(const std::string& name) const;

    // The recorded calls that have the given name.
    std::vector<std::string> Calls(const std::string& name) const;
};

} // namespace OHOS::DmsHostTest

#endif // DMS_HOST_TEST_STUBS_WMS_STUB_H
