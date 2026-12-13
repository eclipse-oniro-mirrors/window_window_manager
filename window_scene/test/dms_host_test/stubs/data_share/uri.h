/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for ability_base "uri.h". Only the methods that the host build uses.
 */
#ifndef DMS_HOST_TEST_STUBS_DATA_SHARE_URI_H
#define DMS_HOST_TEST_STUBS_DATA_SHARE_URI_H

#include <string>

#include "parcel.h"
#include "refbase.h"

namespace OHOS {
class Uri : public Parcelable {
public:
    Uri() = default;
    explicit Uri(const std::string& uriString) : uriString_(uriString) {}

    std::string ToString() const
    {
        return uriString_;
    }

    bool operator==(const Uri& other) const
    {
        return uriString_ == other.uriString_;
    }

    bool operator!=(const Uri& other) const
    {
        return !(*this == other);
    }

    bool Marshalling(Parcel& parcel) const override
    {
        (void)parcel;
        return true;
    }

private:
    std::string uriString_;
};
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_DATA_SHARE_URI_H
