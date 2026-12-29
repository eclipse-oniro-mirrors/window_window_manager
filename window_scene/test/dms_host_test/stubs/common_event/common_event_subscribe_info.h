/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for common_event_service "common_event_subscribe_info.h". Only the methods
 * that the host build uses.
 */
#ifndef DMS_HOST_TEST_STUBS_COMMON_EVENT_COMMON_EVENT_SUBSCRIBE_INFO_H
#define DMS_HOST_TEST_STUBS_COMMON_EVENT_COMMON_EVENT_SUBSCRIBE_INFO_H

#include <cstdint>

#include "matching_skills.h"

namespace OHOS {
namespace EventFwk {
class CommonEventSubscribeInfo : public Parcelable {
public:
    enum ThreadMode {
        DECUPLE = 0,
        COMMON,
    };

    CommonEventSubscribeInfo() = default;
    explicit CommonEventSubscribeInfo(const MatchingSkills& matchingSkills) : skills_(matchingSkills) {}

    void SetPublisherUid(int32_t uid)
    {
        publisherUid_ = uid;
    }

    int32_t GetPublisherUid() const
    {
        return publisherUid_;
    }

    void SetThreadMode(ThreadMode threadMode)
    {
        threadMode_ = threadMode;
    }

    const MatchingSkills& GetMatchingSkills() const
    {
        return skills_;
    }

    bool Marshalling(Parcel& parcel) const override
    {
        (void)parcel;
        return true;
    }

private:
    MatchingSkills skills_;
    int32_t publisherUid_ = 0;
    ThreadMode threadMode_ = DECUPLE;
};
} // namespace EventFwk
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_COMMON_EVENT_COMMON_EVENT_SUBSCRIBE_INFO_H
