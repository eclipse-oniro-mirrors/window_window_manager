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

/* Host-side replacement for c_utils "unique_fd.h". The host copy never closes a descriptor. */
#ifndef DMS_HOST_TEST_STUBS_UNIQUE_FD_H
#define DMS_HOST_TEST_STUBS_UNIQUE_FD_H

namespace OHOS {
class UniqueFd {
public:
    UniqueFd() = default;
    explicit UniqueFd(int fd) : fd_(fd) {}
    ~UniqueFd() = default;
    UniqueFd(const UniqueFd&) = delete;
    UniqueFd& operator=(const UniqueFd&) = delete;

    int GetFD() const
    {
        return fd_;
    }

    int operator*() const
    {
        return fd_;
    }

    int Release()
    {
        int fd = fd_;
        fd_ = -1;
        return fd;
    }

    void SetFD(int fd)
    {
        fd_ = fd;
    }

    bool Valid() const
    {
        return fd_ >= 0;
    }

    int fd_ = -1;
};
} // namespace OHOS
#endif