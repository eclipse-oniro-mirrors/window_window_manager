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
 * Host-side replacement for IPC "ipc_skeleton.h".
 * The identity of the caller is plain test state. The framework sets it before each test case
 * through SetCallingIdentityInfo; the product code reads it through the static getters.
 */
#ifndef DMS_HOST_TEST_STUBS_IPC_SKELETON_H
#define DMS_HOST_TEST_STUBS_IPC_SKELETON_H

#include <cstdint>
#include <string>

#include "iremote_object.h"

namespace OHOS {
class IPCSkeleton {
public:
    static pid_t GetCallingPid()
    {
        return Identity().pid;
    }

    static pid_t GetCallingRealPid()
    {
        return Identity().pid;
    }

    static pid_t GetCallingUid()
    {
        return Identity().uid;
    }

    static uint32_t GetCallingTokenID()
    {
        return Identity().tokenId;
    }

    static uint64_t GetCallingFullTokenID()
    {
        return Identity().tokenId;
    }

    static uint32_t GetFirstTokenID()
    {
        return Identity().tokenId;
    }

    static uint64_t GetFirstFullTokenID()
    {
        return Identity().tokenId;
    }

    static uint64_t GetCallingUserID()
    {
        return Identity().userId;
    }

    static uint64_t GetSelfTokenID()
    {
        return Identity().selfTokenId;
    }

    static std::string GetLocalDeviceID()
    {
        return Identity().localDeviceId;
    }

    static std::string GetCallingDeviceID()
    {
        return Identity().callingDeviceId;
    }

    static bool IsLocalCalling()
    {
        return true;
    }

    static std::string GetCallingSid()
    {
        return Identity().callingSid;
    }

    static IPCSkeleton& GetInstance()
    {
        static IPCSkeleton instance;
        return instance;
    }

    static std::string ResetCallingIdentity()
    {
        return Identity().TakeOver();
    }

    static bool SetCallingIdentity(const std::string& identity, bool flag = false)
    {
        (void)flag;
        Identity().identity = identity;
        return true;
    }

    static int32_t GetThreadInvocationState()
    {
        return 0;
    }

    static pid_t GetCallingAppUid()
    {
        return Identity().uid;
    }

    // Test entry, not part of the device interface. On a device, the access token service derives
    // the user of the caller from its token; here the caller gives the user separately.
    static void SetCallingIdentityInfo(pid_t pid, pid_t uid, uint32_t tokenId, uint64_t userId)
    {
        Identity().pid = pid;
        Identity().uid = uid;
        Identity().tokenId = tokenId;
        Identity().userId = userId;
    }

private:
    struct CallingIdentity {
        pid_t pid = 0;
        pid_t uid = 0;
        uint32_t tokenId = 0;
        uint64_t userId = 0;
        uint64_t selfTokenId = 0;
        std::string localDeviceId;
        std::string callingDeviceId;
        std::string callingSid;
        std::string identity;

        std::string TakeOver()
        {
            std::string previous = identity;
            identity.clear();
            return previous;
        }
    };

    static CallingIdentity& Identity()
    {
        static CallingIdentity identity;
        return identity;
    }
};
} // namespace OHOS
#endif