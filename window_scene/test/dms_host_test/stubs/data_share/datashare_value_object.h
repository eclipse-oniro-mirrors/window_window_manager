/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for data_share "datashare_value_object.h". On the device the object holds
 * one value of a set of types. The product code only uses values that are strings, so the host
 * keeps the value as text.
 */
#ifndef DMS_HOST_TEST_STUBS_DATA_SHARE_DATASHARE_VALUE_OBJECT_H
#define DMS_HOST_TEST_STUBS_DATA_SHARE_DATASHARE_VALUE_OBJECT_H

#include <string>

namespace OHOS {
namespace DataShare {
class DataShareValueObject {
public:
    DataShareValueObject() = default;
    explicit DataShareValueObject(int val) : value_(std::to_string(val)) {}
    explicit DataShareValueObject(int64_t val) : value_(std::to_string(val)) {}
    explicit DataShareValueObject(double val) : value_(std::to_string(val)) {}
    explicit DataShareValueObject(bool val) : value_(val ? "true" : "false") {}
    // Not explicit, as on the device: the product code passes a string to DataSharePredicates::
    // EqualTo(), which takes a DataShareValueObject.
    DataShareValueObject(std::string val) : value_(std::move(val)) {}

    const std::string& Text() const
    {
        return value_;
    }

private:
    std::string value_;
};
} // namespace DataShare
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_DATA_SHARE_DATASHARE_VALUE_OBJECT_H
