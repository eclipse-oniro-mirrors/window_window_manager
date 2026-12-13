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
 * Host implementation of the product unit "window_scene/screen_session_manager/infra/src/common/
 * product_ext_wrapper.cpp". The declarations come from the product header.
 *
 * The product unit loads the extension of the product, libdm_extension.z.so, with dlopen() and
 * looks up the functions that create the product specific instances of ScreenPowerMgr,
 * SensorFoldStateMgr, ScreenSensorMgr and FoldScreenBasePolicy. The host has no extension, so
 * every lookup reports that the function does not exist. The product code then uses its own
 * default classes, as a device without the extension does.
 */

#include "product_ext_wrapper.h"

namespace OHOS {
namespace Rosen {
namespace DMS {

void* ProductExtWrapper::dmsExtHandle_ = nullptr;
std::mutex ProductExtWrapper::dmsExtHandleMutex_;

void ProductExtWrapper::InitProductExtWrapper()
{
    TryLoadDmsExtension();
}

void ProductExtWrapper::TryLoadDmsExtension()
{
    // The device loads libdm_extension.z.so here and retries with a sleep while the library is
    // not there yet. The host has no extension.
    dmsExtHandle_ = nullptr;
}

void* ProductExtWrapper::GetHandleByName(const std::string& getFuncName)
{
    (void)getFuncName;
    TryReloadDmsExtension();
    if (dmsExtHandle_ == nullptr) {
        return nullptr;
    }
    // The device looks the function up in the extension here. The host has none.
    return nullptr;
}

void ProductExtWrapper::TryReloadDmsExtension()
{
    std::lock_guard<std::mutex> lock(dmsExtHandleMutex_);
    if (dmsExtHandle_ == nullptr) {
        TryLoadDmsExtension();
    }
}
} // namespace DMS
} // namespace Rosen
} // namespace OHOS
