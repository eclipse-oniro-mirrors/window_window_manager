/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for ability_runtime "data_ability_observer_interface.h". The "ChangeInfo"
 * parameter of OnChangeExt on the device is left out: the host build does not use that method.
 */
#ifndef DMS_HOST_TEST_STUBS_DATA_SHARE_DATA_ABILITY_OBSERVER_INTERFACE_H
#define DMS_HOST_TEST_STUBS_DATA_SHARE_DATA_ABILITY_OBSERVER_INTERFACE_H

#include <string>

#include "iremote_broker.h"
#include "uri.h"

namespace OHOS {
namespace AAFwk {
class IDataAbilityObserver : public IRemoteBroker {
public:
    DECLARE_INTERFACE_DESCRIPTOR(u"ohos.aafwk.DataAbilityObserver");

    virtual void OnChange() = 0;
    virtual void OnChangeExt(const std::string& changeInfo)
    {
        (void)changeInfo;
    }

    virtual void OnChangePreferences(const std::string& key)
    {
        (void)key;
    }
};
} // namespace AAFwk
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_DATA_SHARE_DATA_ABILITY_OBSERVER_INTERFACE_H
