/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for common_event_service "common_event_publish_info.h". Only the methods
 * that the host build uses.
 */
#ifndef DMS_HOST_TEST_STUBS_COMMON_EVENT_COMMON_EVENT_PUBLISH_INFO_H
#define DMS_HOST_TEST_STUBS_COMMON_EVENT_COMMON_EVENT_PUBLISH_INFO_H

#include <string>

#include "parcel.h"

namespace OHOS {
namespace EventFwk {
class CommonEventPublishInfo : public Parcelable {
public:
    CommonEventPublishInfo() = default;

    void SetOrdered(bool ordered)
    {
        ordered_ = ordered;
    }

    bool IsOrdered() const
    {
        return ordered_;
    }

    void SetBundleName(const std::string& bundleName)
    {
        bundleName_ = bundleName;
    }

    std::string GetBundleName() const
    {
        return bundleName_;
    }

    bool Marshalling(Parcel& parcel) const override
    {
        (void)parcel;
        return true;
    }

private:
    bool ordered_ = true;
    std::string bundleName_;
};
} // namespace EventFwk
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_COMMON_EVENT_COMMON_EVENT_PUBLISH_INFO_H
