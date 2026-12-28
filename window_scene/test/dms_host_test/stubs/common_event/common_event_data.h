/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for common_event_service "common_event_data.h". Only the methods that the
 * host build uses.
 */
#ifndef DMS_HOST_TEST_STUBS_COMMON_EVENT_COMMON_EVENT_DATA_H
#define DMS_HOST_TEST_STUBS_COMMON_EVENT_COMMON_EVENT_DATA_H

#include <cstdint>
#include <string>

#include "parcel.h"
#include "want.h"

namespace OHOS {
namespace EventFwk {
using Want = OHOS::AAFwk::Want;

class CommonEventData : public Parcelable {
public:
    CommonEventData() = default;
    explicit CommonEventData(const Want& want) : want_(want) {}
    CommonEventData(const Want& want, const int32_t& code, const std::string& data)
        : want_(want), code_(code), data_(data) {}

    void SetWant(const Want& want)
    {
        want_ = want;
    }

    const Want& GetWant() const
    {
        return want_;
    }

    void SetCode(const int32_t& code)
    {
        code_ = code;
    }

    int32_t GetCode() const
    {
        return code_;
    }

    void SetData(const std::string& data)
    {
        data_ = data;
    }

    std::string GetData() const
    {
        return data_;
    }

    bool Marshalling(Parcel& parcel) const override
    {
        (void)parcel;
        return true;
    }

private:
    Want want_;
    int32_t code_ = 0;
    std::string data_;
};
} // namespace EventFwk
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_COMMON_EVENT_COMMON_EVENT_DATA_H
