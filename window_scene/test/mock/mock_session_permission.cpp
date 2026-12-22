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

#include "mock_session_permission.h"

#include "session_permission.h"

namespace OHOS {
namespace {
bool g_isStartByHdcd = false;
}
namespace Rosen {
void MockSessionPermission::MockIsStartByHdcd(const bool isStartByHdcd)
{
    g_isStartByHdcd = isStartByHdcd;
}

void MockSessionPermission::MockIsStarByHdcd(const bool isStartByHdcd)
{
    MockIsStartByHdcd(isStartByHdcd);
}

bool SessionPermission::IsStartByHdcd()
{
    return g_isStartByHdcd;
}
}
}
