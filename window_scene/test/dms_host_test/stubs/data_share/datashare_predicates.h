/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for data_share "datashare_predicates.h". Only EqualTo(), which is the one
 * condition that the host build uses.
 */
#ifndef DMS_HOST_TEST_STUBS_DATA_SHARE_DATASHARE_PREDICATES_H
#define DMS_HOST_TEST_STUBS_DATA_SHARE_DATASHARE_PREDICATES_H

#include <string>
#include <utility>
#include <vector>

#include "datashare_value_object.h"

namespace OHOS {
namespace DataShare {
class DataSharePredicates {
public:
    DataSharePredicates* EqualTo(const std::string& field, const DataShareValueObject& value)
    {
        conditions_.push_back({ field, value.Text() });
        return this;
    }

    // Host only: the conditions, as "column is equal to text".
    const std::vector<std::pair<std::string, std::string>>& Conditions() const
    {
        return conditions_;
    }

private:
    std::vector<std::pair<std::string, std::string>> conditions_;
};
} // namespace DataShare
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_DATA_SHARE_DATASHARE_PREDICATES_H
