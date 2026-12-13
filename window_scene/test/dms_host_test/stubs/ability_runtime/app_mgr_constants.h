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
 * Host-side replacement for ability_runtime "app_mgr_constants.h". Only ApplicationState.
 */
#ifndef DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_APP_MGR_CONSTANTS_H
#define DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_APP_MGR_CONSTANTS_H

namespace OHOS {
namespace AppExecFwk {
enum class ApplicationState {
    APP_STATE_CREATE = 0,
    APP_STATE_READY,
    APP_STATE_FOREGROUND,
    APP_STATE_FOCUS,
    APP_STATE_BACKGROUND,
    APP_STATE_TERMINATED,
    APP_STATE_END,
    APP_STATE_SET_COLD_START = 99,
    APP_STATE_CACHED = 100,
    APP_STATE_PRE_FOREGROUND = 101,
};
} // namespace AppExecFwk
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_ABILITY_RUNTIME_APP_MGR_CONSTANTS_H
