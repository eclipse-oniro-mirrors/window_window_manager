/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for data_share "datashare_values_bucket.h". Only the methods that the host
 * build uses.
 */
#ifndef DMS_HOST_TEST_STUBS_DATA_SHARE_DATASHARE_VALUES_BUCKET_H
#define DMS_HOST_TEST_STUBS_DATA_SHARE_DATASHARE_VALUES_BUCKET_H

#include <map>
#include <string>

#include "datashare_value_object.h"

namespace OHOS {
namespace DataShare {
class DataShareValuesBucket {
public:
    void Put(const std::string& columnName, const DataShareValueObject& value = {})
    {
        values_[columnName] = value;
    }

    bool Get(const std::string& columnName, DataShareValueObject& value) const
    {
        auto it = values_.find(columnName);
        if (it == values_.end()) {
            return false;
        }
        value = it->second;
        return true;
    }

    void Delete(const std::string& columnName)
    {
        values_.erase(columnName);
    }

    void Clear()
    {
        values_.clear();
    }

    int Size() const
    {
        return static_cast<int>(values_.size());
    }

private:
    std::map<std::string, DataShareValueObject> values_;
};
} // namespace DataShare
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_DATA_SHARE_DATASHARE_VALUES_BUCKET_H
