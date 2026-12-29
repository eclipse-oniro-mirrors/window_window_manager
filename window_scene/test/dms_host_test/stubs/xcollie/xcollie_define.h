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

/* Host-side replacement for "xcollie/xcollie_define.h". */
#ifndef DMS_HOST_TEST_STUBS_XCOLLIE_XCOLLIE_DEFINE_H
#define DMS_HOST_TEST_STUBS_XCOLLIE_XCOLLIE_DEFINE_H

namespace OHOS::HiviewDFX {
enum XCollieFlag {
    XCOLLIE_FLAG_SYNC_THREAD = 0x00000001,
    XCOLLIE_FLAG_LOG = 0x00000002,
    XCOLLIE_FLAG_DUMP = 0x00000004,
    XCOLLIE_FLAG_RECOVERY = 0x00000008,
    XCOLLIE_FLAG_DEFAULT = XCOLLIE_FLAG_LOG,
};

enum XCollieErrorCode {
    XCOLLIE_ERR_INVALID_KEY = -2,
    XCOLLIE_ERR_INVALID_PARAM = -1,
    XCOLLIE_OK = 0,
};

constexpr unsigned int XCOLLIE_TIMEOUT_5S = 5;
constexpr unsigned int XCOLLIE_TIMEOUT_10S = 10;
constexpr unsigned int XCOLLIE_TIMEOUT_30S = 30;
constexpr unsigned int XCOLLIE_TIMEOUT_60S = 60;
} // namespace OHOS::HiviewDFX
#endif