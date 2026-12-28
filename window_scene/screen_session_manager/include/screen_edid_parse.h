/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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

#ifndef SCREEN_EDID_PARSE_H
#define SCREEN_EDID_PARSE_H

#include <string>
#include <map>
#include <stdio.h>
#include <stdlib.h>
#include <vector>

#include <dlfcn.h>
#include <unistd.h>

#include "edidparse.h"
#include "window_manager_hilog.h"
#include "dm_common.h"
#include "transaction/rs_interfaces.h"

namespace OHOS {
namespace Rosen {
class RSInterfaces;

struct MultiScreenInfo {
    bool isExtendMain;
    bool outerOnly;
    MultiScreenMode multiScreenMode;
    MultiScreenPositionOptions mainScreenOption;
    MultiScreenPositionOptions secondaryScreenOption;
};

struct ScreenModeDetail {
    MultiScreenSourceMode screenMode = MultiScreenSourceMode::SCREEN_MAIN;
    MultiScreenPositionOptions position;
};

struct MultiScreenModeInfo {
    std::string mainScreen;
    bool isSameSerialNumber = false;
    std::map<std::string, ScreenModeDetail> screenDetails;
};

// BaseEdid is defined by the edid parse plugin (edidparse.h). The caller must use exactly
// the same C++ type as the plugin: ParseBaseEdid is loaded with dlsym and invoked through
// a function pointer, and the cross-DSO CFI check compares the type registered by the
// plugin with the type of the call-site function pointer. A duplicated struct with only
// an identical layout is a different type and makes that check trap.
using BaseEdid = ::BaseEdid;

using ParseEdidFunc = int32_t (*)(const uint8_t*, const uint32_t, BaseEdid*);

bool LoadEdidPlugin(void);
void UnloadEdidPlugin(void);
bool GetEdid(ScreenId rsScreenId, BaseEdid& edid);
int32_t GetEdidCheckCode(const std::vector<uint8_t>& edidData);
}
}
#endif /* SCREEN_EDID_PARSE_H */