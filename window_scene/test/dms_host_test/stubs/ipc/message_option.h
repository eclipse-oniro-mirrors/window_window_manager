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

/* Host-side replacement for IPC "message_option.h". Values follow the device implementation. */
#ifndef DMS_HOST_TEST_STUBS_MESSAGE_OPTION_H
#define DMS_HOST_TEST_STUBS_MESSAGE_OPTION_H

namespace OHOS {
class MessageOption {
public:
    enum {
        TF_SYNC = 0x00,
        TF_ASYNC = 0x01,
        TF_STATUS_CODE = 0x08,
        TF_ACCEPT_FDS = 0x10,
        TF_WAIT_TIME = 0x8,
        TF_UPDATE_TXN = 0x40,
        TF_ASYNC_FORCE_TRANS = 0x10000,
        TF_ASYNC_WAKEUP_LATER = 0x100000,
        TF_IMAGE = 0x200000,
    };

    explicit MessageOption(int flags = TF_SYNC, int waitTime = TF_WAIT_TIME) : flags_(flags), waitTime_(waitTime) {}
    ~MessageOption() = default;

    void SetFlags(int flags)
    {
        flags_ = flags;
    }

    int GetFlags() const
    {
        return flags_;
    }

    void SetWaitTime(int waitTime)
    {
        waitTime_ = waitTime;
    }

    int GetWaitTime() const
    {
        return waitTime_;
    }

private:
    int flags_;
    int waitTime_;
};
} // namespace OHOS
#endif