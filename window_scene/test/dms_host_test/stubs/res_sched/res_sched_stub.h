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
 * State behind the resource schedule service replacement. This file does not exist on the device.
 *
 * The resource schedule service does not run on the host. The data that the product code reports
 * to it is recorded here.
 */

#ifndef DMS_HOST_TEST_STUBS_RES_SCHED_RES_SCHED_STUB_H
#define DMS_HOST_TEST_STUBS_RES_SCHED_RES_SCHED_STUB_H

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace OHOS::DmsHostTest {

class ResSchedStub {
public:
    static ResSchedStub& Instance();

    // Removes the reports.
    void Reset();

    // One ReportData() call of the product code.
    struct Report {
        uint32_t resType = 0;
        int64_t value = 0;
        std::unordered_map<std::string, std::string> payload;
    };

    // The reports of the product code, in order.
    std::vector<Report> reports;

    // How many reports have the resource type.
    size_t CountReports(uint32_t resType) const;

private:
    ResSchedStub() = default;
};

} // namespace OHOS::DmsHostTest

#endif // DMS_HOST_TEST_STUBS_RES_SCHED_RES_SCHED_STUB_H
