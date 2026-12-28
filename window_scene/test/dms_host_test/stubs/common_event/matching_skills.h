/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for common_event_service "matching_skills.h". Only the methods that the
 * host build uses.
 */
#ifndef DMS_HOST_TEST_STUBS_COMMON_EVENT_MATCHING_SKILLS_H
#define DMS_HOST_TEST_STUBS_COMMON_EVENT_MATCHING_SKILLS_H

#include <string>
#include <vector>

#include "parcel.h"

namespace OHOS {
namespace EventFwk {
class MatchingSkills : public Parcelable {
public:
    MatchingSkills() = default;

    void AddEvent(const std::string& event)
    {
        events_.push_back(event);
    }

    void RemoveEvent(const std::string& event)
    {
        for (auto it = events_.begin(); it != events_.end();) {
            it = *it == event ? events_.erase(it) : it + 1;
        }
    }

    size_t CountEvent() const
    {
        return events_.size();
    }

    std::vector<std::string> GetEvents() const
    {
        return events_;
    }

    bool Marshalling(Parcel& parcel) const override
    {
        (void)parcel;
        return true;
    }

private:
    std::vector<std::string> events_;
};
} // namespace EventFwk
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_COMMON_EVENT_MATCHING_SKILLS_H
