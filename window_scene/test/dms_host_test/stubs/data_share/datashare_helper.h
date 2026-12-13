/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for data_share "datashare_helper.h". Only the methods that the host build
 * uses. The DataShare service is replaced by DataShareStub, see "datashare_stub.h".
 */
#ifndef DMS_HOST_TEST_STUBS_DATA_SHARE_DATASHARE_HELPER_H
#define DMS_HOST_TEST_STUBS_DATA_SHARE_DATASHARE_HELPER_H

#include <memory>
#include <string>
#include <vector>

#include "data_ability_observer_stub.h"
#include "datashare_predicates.h"
#include "datashare_result_set.h"
#include "datashare_values_bucket.h"
#include "iremote_object.h"
#include "uri.h"

namespace OHOS {
namespace DataShare {
class DataShareHelper {
public:
    static std::shared_ptr<DataShareHelper> Creator(const sptr<IRemoteObject>& token,
        const std::string& strUri, const std::string& extUri = "", const int waitTime = 2, bool isSystem = false);

    explicit DataShareHelper(std::string strUri);
    virtual ~DataShareHelper() = default;

    virtual bool Release();
    virtual int Insert(Uri& uri, const DataShareValuesBucket& value);
    virtual int Update(Uri& uri, const DataSharePredicates& predicates, const DataShareValuesBucket& value);
    virtual int Delete(Uri& uri, const DataSharePredicates& predicates);
    virtual std::shared_ptr<DataShareResultSet> Query(Uri& uri, const DataSharePredicates& predicates,
        std::vector<std::string>& columns);
    virtual int RegisterObserver(const Uri& uri, const sptr<AAFwk::IDataAbilityObserver>& dataObserver);
    virtual int UnregisterObserver(const Uri& uri, const sptr<AAFwk::IDataAbilityObserver>& dataObserver);
    virtual void NotifyChange(const Uri& uri);

private:
    std::string strUri_;
};
} // namespace DataShare
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_DATA_SHARE_DATASHARE_HELPER_H
