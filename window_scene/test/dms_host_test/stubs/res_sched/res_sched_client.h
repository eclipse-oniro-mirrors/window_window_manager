/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for resource_schedule_service "res_sched_client.h". Only the methods that
 * the host build uses. The schedule service is replaced by ResSchedStub, see "res_sched_stub.h".
 */
#ifndef DMS_HOST_TEST_STUBS_RES_SCHED_RES_SCHED_CLIENT_H
#define DMS_HOST_TEST_STUBS_RES_SCHED_RES_SCHED_CLIENT_H

#include <cstdint>
#include <string>
#include <unordered_map>

namespace OHOS::DmsHostTest {
class ResSchedStub;
}

namespace OHOS {
namespace ResourceSchedule {
class ResSchedClient {
public:
    static ResSchedClient& GetInstance();

    void ReportData(uint32_t resType, int64_t value, const std::unordered_map<std::string, std::string>& mapPayload);
    int32_t KillProcess(const std::unordered_map<std::string, std::string>& mapPayload);

private:
    friend class OHOS::DmsHostTest::ResSchedStub;
    ResSchedClient() = default;
};
} // namespace ResourceSchedule
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_RES_SCHED_RES_SCHED_CLIENT_H
