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
 * Host-side replacement for "ffrt_inner.h" and for the timer part of "ffrt.h".
 * Only the names that the product code uses are declared, with global names as in the device
 * header. The timer functions are part of "ffrt.h".
 *
 * ffrt_dump() always fails, which switches the statistics of the product code off.
 */
#ifndef DMS_HOST_TEST_STUBS_FFRT_INNER_H
#define DMS_HOST_TEST_STUBS_FFRT_INNER_H

#include <cstdint>

#include "ffrt.h"

typedef enum {
    DUMP_INFO_ALL = 0,
    DUMP_TASK_STATISTIC_INFO,
    DUMP_START_STAT,
    DUMP_STOP_STAT
} ffrt_dump_cmd_t;

#define MAX_TASK_NAME_LENGTH (64)

typedef struct ffrt_stat {
    char taskName[MAX_TASK_NAME_LENGTH];
    uint64_t funcPtr;
    uint64_t startTime;
    uint64_t endTime;
} ffrt_stat;

inline int ffrt_dump(ffrt_dump_cmd_t cmd, char* buf, uint32_t len)
{
    (void)cmd;
    (void)buf;
    (void)len;
    return -1;
}

#endif // DMS_HOST_TEST_STUBS_FFRT_INNER_H