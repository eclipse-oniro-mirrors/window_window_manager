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

// Host-side implementation of the resource schedule service replacement.

#include "res_sched_client.h"

#include <algorithm>

#include "res_sched_stub.h"

namespace OHOS::DmsHostTest {
ResSchedStub& ResSchedStub::Instance()
{
    // Never destroyed: the product code may report while its static objects are destroyed, after
    // main() has returned.
    static ResSchedStub* instance = new ResSchedStub();
    return *instance;
}

void ResSchedStub::Reset()
{
    reports.clear();
}

size_t ResSchedStub::CountReports(uint32_t resType) const
{
    return static_cast<size_t>(std::count_if(reports.begin(), reports.end(),
        [resType](const Report& report) { return report.resType == resType; }));
}
} // namespace OHOS::DmsHostTest

namespace OHOS::ResourceSchedule {
ResSchedClient& ResSchedClient::GetInstance()
{
    static ResSchedClient* client = new ResSchedClient();
    return *client;
}

void ResSchedClient::ReportData(uint32_t resType, int64_t value,
    const std::unordered_map<std::string, std::string>& mapPayload)
{
    DmsHostTest::ResSchedStub::Instance().reports.push_back({ resType, value, mapPayload });
}

int32_t ResSchedClient::KillProcess(const std::unordered_map<std::string, std::string>& mapPayload)
{
    (void)mapPayload;
    return 0;
}
} // namespace OHOS::ResourceSchedule
