/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for the out-of-line member of ipc "iremote_object.h". The header is all
 * inline except this one, which is also the function that makes the compiler emit the vtable of
 * IRemoteObject.
 */
#ifndef DMS_HOST_TEST_STUBS_IPC_IPC_CPP
#define DMS_HOST_TEST_STUBS_IPC_IPC_CPP

#include "iremote_broker.h"
#include "iremote_object.h"

namespace OHOS {
sptr<IRemoteBroker> IRemoteObject::AsInterface()
{
    // The base implementation of the device reports no interface. A service object answers
    // through IRemoteStub<T>::AsInterface().
    return nullptr;
}
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_IPC_IPC_CPP
