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

#include "stub_reset.h"

#include "access_token/access_token_stub.h"
#include "account/account_stub.h"
#include "ability_runtime/ability_runtime_stub.h"
#include "bundle_framework/bundle_stub.h"
#include "common_event/common_event_stub.h"
#include "data_share/datashare_stub.h"
#include "fake_queue/fake_task_queue.h"
#include "graphic_2d/rs_stub.h"
#include "init/parameters.h"
#include "inputmethod/input_method_stub.h"
#include "ipc/ipc_skeleton.h"
#include "multimodal_input/input_stub.h"
#include "power_manager/power_stub.h"
#include "replaced/replaced_stubs.h"
#include "res_sched/res_sched_stub.h"
#include "samgr/samgr_stub.h"
#include "sensor/sensor_stub.h"
#include "wms/wms_stub.h"

namespace OHOS::DmsHostTest {
namespace {
// Every replacement that keeps state, in the order of the directories under "stubs/".
void ResetReplacements()
{
    RsStub::Instance().Reset();
    SamgrStub::Instance().Reset();
    AbilityRuntimeStub::Instance().Reset();
    AccessTokenStub::Instance().Reset();
    AccountStub::Instance().Reset();
    BundleStub::Instance().Reset();
    CommonEventStub::Instance().Reset();
    DataShareStub::Instance().Reset();
    InputStub::Instance().Reset();
    InputMethodStub::Instance().Reset();
    PowerStub::Instance().Reset();
    ResSchedStub::Instance().Reset();
    SensorStub::Instance().Reset();
    WmsStub::Instance().Reset();

    MotionPluginStub::Instance().Reset();
    AodPluginStub::Instance().Reset();
    EdidPluginStub::Instance().Reset();
    SceneConfigStub::Instance().Reset();
}
} // namespace

void ResetStubs()
{
    ResetReplacements();

    // No system parameter is set, as on a device that has none of the parameters the product code
    // reads: a read returns the default value, except for what a test sets.
    ResetHostTestParameters();

    // Every test starts at the time 0.
    FakeTaskScheduler::Instance().Reset();

    // The caller is an application of the current user, see stub_reset.h.
    AccessTokenStub::TokenInfo callerToken;
    callerToken.type = Security::AccessToken::ATokenTypeEnum::TOKEN_HAP;
    callerToken.processName = "dms_host_test";
    callerToken.isSystemApp = true;
    AccessTokenStub::Instance().AddToken(DEFAULT_CALLER_TOKEN_ID, callerToken);
    IPCSkeleton::SetCallingIdentityInfo(DEFAULT_CALLER_PID, DEFAULT_CALLER_UID, DEFAULT_CALLER_TOKEN_ID,
        static_cast<uint64_t>(CURRENT_USER_ID));
}
} // namespace OHOS::DmsHostTest
