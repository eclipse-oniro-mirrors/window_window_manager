/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for ability_runtime "data_ability_observer_stub.h". On the device this
 * class forwards IPC requests to the methods of IDataAbilityObserver. The host has no IPC: the
 * DataShare replacement calls the methods directly.
 */
#ifndef DMS_HOST_TEST_STUBS_DATA_SHARE_DATA_ABILITY_OBSERVER_STUB_H
#define DMS_HOST_TEST_STUBS_DATA_SHARE_DATA_ABILITY_OBSERVER_STUB_H

#include "data_ability_observer_interface.h"
#include "iremote_stub.h"

namespace OHOS {
namespace AAFwk {
class DataAbilityObserverStub : public IRemoteStub<IDataAbilityObserver> {
public:
    DataAbilityObserverStub() = default;
    ~DataAbilityObserverStub() override = default;
};
} // namespace AAFwk
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_DATA_SHARE_DATA_ABILITY_OBSERVER_STUB_H
