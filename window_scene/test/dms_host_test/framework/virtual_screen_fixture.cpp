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
 * The fixtures of the requests about virtual screens, see virtual_screen_fixture.h.
 */

#include "virtual_screen_fixture.h"

#include <gtest/gtest.h>

namespace OHOS::DmsHostTest {

Rosen::ScreenId VirtualScreenTestBase::CreateVirtualScreen(const Rosen::VirtualScreenOption& option)
{
    Rosen::DMError errorCode = Rosen::DMError::DM_ERROR_UNKNOWN;
    return Dms().CreateVirtualScreen(option, nullptr, &errorCode);
}

Rosen::ScreenId VirtualScreenTestBase::CreateVirtualScreen()
{
    return CreateVirtualScreen(VirtualScreenOptionOf());
}

Rosen::ScreenId MirroredVirtualScreenTestBase::CreateMirroredVirtualScreen()
{
    const Rosen::ScreenId virtualScreenId = CreateVirtualScreen();
    Rosen::ScreenId groupId = Rosen::SCREEN_ID_INVALID;
    EXPECT_EQ(Dms().MakeMirror(BUILT_IN_SCREEN_ID, { virtualScreenId }, groupId), Rosen::DMError::DM_OK);
    RunPendingTasks();
    return virtualScreenId;
}

} // namespace OHOS::DmsHostTest
