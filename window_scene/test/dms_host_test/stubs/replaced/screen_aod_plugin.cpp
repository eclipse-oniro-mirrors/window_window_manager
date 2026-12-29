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
 * Host implementation of the product unit "window_scene/screen_session_manager/src/
 * screen_aod_plugin.cpp". The declarations come from the product header.
 *
 * The product unit loads libaod_native.z.so with dlopen() and asks it whether the screen is in
 * always-on display mode and tells it to stop. The library does not exist on the host. The answers
 * come from DmsHostTest::AodPluginStub, which also records the stop requests.
 */

#include "screen_aod_plugin.h"

#include "replaced_stubs.h"

namespace OHOS {
namespace Rosen {
namespace {
DmsHostTest::AodPluginStub& Plugin()
{
    return DmsHostTest::AodPluginStub::Instance();
}
} // namespace

bool LoadAodLib(void)
{
    // The device loads libaod_native.z.so here and retries with a sleep while the library is not
    // there yet. A library that is loaded stays loaded.
    if (Plugin().loaded_) {
        return true;
    }
    Plugin().loaded_ = Plugin().available;
    return Plugin().loaded_;
}

void UnloadAodLib(void)
{
    Plugin().loaded_ = false;
}

bool IsInAod()
{
    // The product unit reports false while the library is not loaded.
    return Plugin().loaded_ && Plugin().isInAod;
}

bool StopAod(int32_t status)
{
    // The product unit reports false while the library is not loaded.
    if (!Plugin().loaded_) {
        return false;
    }
    Plugin().stopRequests.push_back(status);
    return true;
}
} // namespace Rosen
} // namespace OHOS

namespace OHOS::DmsHostTest {
AodPluginStub& AodPluginStub::Instance()
{
    // Never destroyed: the product code may call the plugin while its static objects are
    // destroyed, after main() has returned.
    static AodPluginStub* instance = new AodPluginStub();
    return *instance;
}

void AodPluginStub::Reset()
{
    available = true;
    loaded_ = false;
    isInAod = false;
    stopRequests.clear();
}
} // namespace OHOS::DmsHostTest
