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
 * screen_edid_parse.cpp". The declarations come from the product header.
 *
 * The product unit asks RenderService for the bytes of the EDID of a screen and hands them to
 * libedid_parse.z.so, which extracts the fields. The library does not exist on the host. RenderService
 * is still asked, and the fields come from DmsHostTest::EdidPluginStub. GetEdidCheckCode() is the
 * computation of the product unit.
 */

#include "screen_edid_parse.h"

#include "replaced_stubs.h"
#include "transaction/rs_interfaces.h"
#include "window_manager_hilog.h"

namespace OHOS {
namespace Rosen {
namespace {
constexpr uint32_t CHECK_INDEX_BEGIN = 0x8;
constexpr uint32_t CHECK_INDEX_END = 0x11;
constexpr int32_t CHECK_CODE_INVALID = -1;

DmsHostTest::EdidPluginStub& Plugin()
{
    return DmsHostTest::EdidPluginStub::Instance();
}
} // namespace

bool LoadEdidPlugin(void)
{
    // The device loads libedid_parse.z.so here and retries with a sleep while the library is not
    // there yet. A library that is loaded stays loaded.
    if (Plugin().loaded_) {
        return true;
    }
    Plugin().loaded_ = Plugin().available;
    return Plugin().loaded_;
}

void UnloadEdidPlugin(void)
{
    Plugin().loaded_ = false;
}

bool GetEdid(ScreenId rsScreenId, struct BaseEdid& edid)
{
    std::vector<uint8_t> edidData;
    uint8_t outPort;
    int32_t getEdidFromRS = RSInterfaces::GetInstance().GetDisplayIdentificationData(rsScreenId, outPort, edidData);
    if (getEdidFromRS != 0) {
        return false;
    }
    uint32_t edidSize = static_cast<uint32_t>(edidData.size());
    int32_t checkCode = GetEdidCheckCode(edidData);
    TLOGI(WmsLogTag::DMS, "get edid size %{public}u, checkCode %{public}d", edidSize, checkCode);
    if (!LoadEdidPlugin()) {
        return false;
    }
    // The device hands the bytes to the library here.
    const DmsHostTest::EdidPluginStub& plugin = Plugin();
    const BaseEdid* parsed = plugin.EdidOf(rsScreenId);
    if (parsed == nullptr) {
        return false;
    }
    edid = *parsed;
    return true;
}

int32_t GetEdidCheckCode(const std::vector<uint8_t>& edidData)
{
    int32_t checkCode = 0;
    if (edidData.size() <= CHECK_INDEX_END) {
        return CHECK_CODE_INVALID;
    }
    for (uint32_t i = CHECK_INDEX_BEGIN; i <= CHECK_INDEX_END; i++) {
        checkCode += edidData[i];
    }
    return checkCode;
}
} // namespace Rosen
} // namespace OHOS

namespace OHOS::DmsHostTest {
EdidPluginStub& EdidPluginStub::Instance()
{
    // Never destroyed: the product code may call the plugin while its static objects are
    // destroyed, after main() has returned.
    static EdidPluginStub* instance = new EdidPluginStub();
    return *instance;
}

void EdidPluginStub::Reset()
{
    available = true;
    loaded_ = false;
    edids_.clear();
}

void EdidPluginStub::SetEdid(Rosen::ScreenId screenId, const Rosen::BaseEdid& edid)
{
    edids_[screenId] = edid;
}

const Rosen::BaseEdid* EdidPluginStub::EdidOf(Rosen::ScreenId screenId) const
{
    auto it = edids_.find(screenId);
    return it != edids_.end() ? &it->second : nullptr;
}
} // namespace OHOS::DmsHostTest
