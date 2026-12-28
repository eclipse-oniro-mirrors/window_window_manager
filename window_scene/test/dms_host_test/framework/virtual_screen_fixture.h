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
 * Fixtures for the requests about virtual screens.
 *
 * A virtual screen is a screen that exists in RenderService only. A client that captures the
 * screen, records it or casts it asks DMS for one, and shows on it what another screen shows or
 * what the client renders into it. The fixtures prepare a phone whose caller may capture the
 * screen, which is what a system application needs to create a virtual screen, and create virtual
 * screens the way the clients do.
 */

#ifndef DMS_HOST_TEST_FRAMEWORK_VIRTUAL_SCREEN_FIXTURE_H
#define DMS_HOST_TEST_FRAMEWORK_VIRTUAL_SCREEN_FIXTURE_H

#include "access_token/access_token_stub.h"
#include "dms_host_test_base.h"
#include "stub_reset.h"

namespace OHOS::DmsHostTest {

// The permission that a system application needs to create a virtual screen.
inline const char* const CAPTURE_SCREEN_PERMISSION = "ohos.permission.CAPTURE_SCREEN";
// The permission with which an application that is not a system application may create a virtual
// screen and remove the ones it created.
inline const char* const ACCESS_VIRTUAL_SCREEN_PERMISSION = "ohos.permission.ACCESS_VIRTUAL_SCREEN";

// The screen that is built into the phone of the fixtures, see DmsHostTestBase::ConfigureDms().
constexpr Rosen::ScreenId BUILT_IN_SCREEN_ID = 0;
// The id that DMS answers for the first virtual screen, and the id that RenderService knows it by.
// DMS numbers the virtual screens that a client does not name from FIRST_VIRTUAL_SCREEN_ID on.
constexpr Rosen::ScreenId FIRST_VIRTUAL_SCREEN_ID = 1000;
constexpr Rosen::ScreenId FIRST_RS_VIRTUAL_SCREEN_ID = 100;
// The id of the screen group that DMS makes first, for example for a screen and the screen that
// shows what it shows.
constexpr Rosen::ScreenId FIRST_GROUP_ID = 1;
// The size of the virtual screens that the fixtures create.
constexpr uint32_t VIRTUAL_SCREEN_WIDTH = 480;
constexpr uint32_t VIRTUAL_SCREEN_HEIGHT = 320;

// The option of a virtual screen of VIRTUAL_SCREEN_WIDTH x VIRTUAL_SCREEN_HEIGHT with the given
// name. The screen is not the screen of a cast or of a recording in particular, and no client is
// told when it goes.
inline Rosen::VirtualScreenOption VirtualScreenOptionOf(const char* name = "virtual")
{
    Rosen::VirtualScreenOption option;
    option.name_ = name;
    option.width_ = VIRTUAL_SCREEN_WIDTH;
    option.height_ = VIRTUAL_SCREEN_HEIGHT;
    option.density_ = 1.0f;
    return option;
}

// A phone. The caller may capture the screen, so it may create virtual screens.
class VirtualScreenTestBase : public DmsHostTestBase {
protected:
    void ConfigureDms() override
    {
        DmsHostTestBase::ConfigureDms();
        AccessTokenStub::Instance().GrantPermission(DEFAULT_CALLER_TOKEN_ID, CAPTURE_SCREEN_PERMISSION);
    }

    // Creates a virtual screen with the given option, or with the option above, and answers the id
    // that DMS gave it. The work that DMS posts for the new screen is still waiting: RunPendingTasks()
    // runs it.
    Rosen::ScreenId CreateVirtualScreen(const Rosen::VirtualScreenOption& option);
    Rosen::ScreenId CreateVirtualScreen();
};

// A phone whose built-in screen is shown on a virtual screen: the two screens form a screen group,
// which a white list belongs to.
class MirroredVirtualScreenTestBase : public VirtualScreenTestBase {
protected:
    // Creates a virtual screen, tells DMS to show the built-in screen on it and answers the id of
    // the virtual screen. When the method returns, DMS has made the screen group.
    Rosen::ScreenId CreateMirroredVirtualScreen();
};

} // namespace OHOS::DmsHostTest

#endif // DMS_HOST_TEST_FRAMEWORK_VIRTUAL_SCREEN_FIXTURE_H
