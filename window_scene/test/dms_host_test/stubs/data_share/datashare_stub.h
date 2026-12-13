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

/*
 * State behind the DataShare replacement "datashare_helper.h". This file does not exist on the
 * device.
 *
 * The DataShare service does not run on the host. The replacement keeps the settings data in
 * memory with a model that is as small as the product code allows:
 *
 * - The data is a set of tables. A table is identified by the URI of a query without its query
 *   part, for example "datashare:///com.ohos.settingsdata/entry/settingsdata/SETTINGSDATA".
 * - A table has rows, and a row has columns, as "column name is text". The product code only
 *   uses the columns KEYWORD and VALUE.
 * - A row matches the conditions of a query, which is EqualTo(column, text), when every
 *   condition holds.
 * - The observers of a URI are told about a change of that URI by a task on a fake queue. The
 *   task runs in RunPendingTasks(), as the service tells them on the device some time after
 *   the change.
 *
 * What the service reports comes from the fields of DataShareStub, which the test sets.
 */

#ifndef DMS_HOST_TEST_STUBS_DATASHARE_STUB_H
#define DMS_HOST_TEST_STUBS_DATASHARE_STUB_H

#include <map>
#include <string>
#include <vector>

#include "datashare_helper.h"

namespace OHOS::DmsHostTest {

class DataShareStub {
public:
    static DataShareStub& Instance();

    // Clears the tables, the observers, the result and the calls.
    void Reset();

    // Test entry: sets the value of a column in the row of a table. The row is created when the
    // table does not have a row for the key yet. "table" is the URI without its query part and
    // "key" the value of the column KEYWORD of the row.
    void PutValue(const std::string& table, const std::string& key, const std::string& column,
        const std::string& value);

    // The value of a column in the row of a table, or "" when there is no such row or column.
    std::string GetValue(const std::string& table, const std::string& key, const std::string& column) const;

    // Whether the table has a row for the key.
    bool HasValue(const std::string& table, const std::string& key) const;

    // Test entry: tells the observers of the URI that the data changed. The observers run when
    // the fake queues run their pending tasks.
    void NotifyChange(const std::string& uri);

    // The observers that are registered for the URI, oldest first.
    std::vector<const AAFwk::IDataAbilityObserver*> ObserversOf(const std::string& uri) const;

    // Whether a helper can be created. When false, every call of the product code that creates
    // one fails as it does on the device when the DataShare service is missing.
    bool available = true;

    // What Query() returns to the product code: 0 is a result set, also for a query that matches
    // no row. Any other value makes Query() return no result set.
    int queryResult = 0;

    // The calls that the product code has made through a helper, in order: Query, Update,
    // Insert, Delete, RegisterObserver, UnregisterObserver and NotifyChange.
    std::vector<std::string> calls;

    // How many recorded calls have the given name.
    size_t CountCalls(const std::string& name) const;

private:
    DataShareStub() = default;

    friend class OHOS::DataShare::DataShareHelper;
    using Table = std::map<std::string, std::map<std::string, std::string>>;
    std::map<std::string, Table> tables_;
    std::vector<std::pair<std::string, sptr<AAFwk::IDataAbilityObserver>>> observers_;
};

} // namespace OHOS::DmsHostTest

#endif // DMS_HOST_TEST_STUBS_DATASHARE_STUB_H
