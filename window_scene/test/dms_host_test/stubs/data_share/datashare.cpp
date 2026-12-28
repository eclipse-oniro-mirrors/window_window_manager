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

// Host-side implementation of the DataShare replacement.

#include "datashare_helper.h"

#include <algorithm>

#include "datashare_stub.h"
#include "fake_task_queue.h"
#include "rdb_errno.h"

namespace OHOS::DmsHostTest {
// The queue that tells the observers about a change.
FakeTaskQueue& NotifyQueue()
{
    // Never destroyed: the product code may notify while its static objects are destroyed,
    // after main() has returned.
    static FakeTaskQueue* queue = new FakeTaskQueue("DataShare");
    return *queue;
}

// The table of a URI: the URI without its query part.
std::string TableOf(const std::string& uri)
{
    return uri.substr(0, uri.find('?'));
}

DataShareStub& DataShareStub::Instance()
{
    // The product code may use the stub while its static objects are destroyed, after main() has
    // returned. The stub must still exist then.
    static DataShareStub* instance = new DataShareStub();
    return *instance;
}

void DataShareStub::Reset()
{
    tables_.clear();
    observers_.clear();
    available = true;
    queryResult = 0;
    calls.clear();
}

void DataShareStub::PutValue(const std::string& table, const std::string& key, const std::string& column,
    const std::string& value)
{
    auto& rows = tables_[table];
    auto it = rows.find(key);
    if (it == rows.end()) {
        it = rows.emplace(key, std::map<std::string, std::string>()).first;
    }
    it->second[column] = value;
    it->second["KEYWORD"] = key;
}

std::string DataShareStub::GetValue(const std::string& table, const std::string& key,
    const std::string& column) const
{
    auto tableIt = tables_.find(table);
    if (tableIt == tables_.end()) {
        return "";
    }
    auto rowIt = tableIt->second.find(key);
    if (rowIt == tableIt->second.end()) {
        return "";
    }
    auto columnIt = rowIt->second.find(column);
    return columnIt != rowIt->second.end() ? columnIt->second : "";
}

bool DataShareStub::HasValue(const std::string& table, const std::string& key) const
{
    auto tableIt = tables_.find(table);
    return tableIt != tables_.end() && tableIt->second.count(key) != 0;
}

void DataShareStub::NotifyChange(const std::string& uri)
{
    // The observers may register or unregister. Iterate over a copy of the pointers.
    std::vector<AAFwk::IDataAbilityObserver*> observers;
    for (const auto& entry : observers_) {
        if (entry.first == uri) {
            observers.push_back(entry.second.GetRefPtr());
        }
    }
    NotifyQueue().Post(
        [observers]() {
            for (auto* observer : observers) {
                if (observer != nullptr) {
                    observer->OnChange();
                }
            }
        },
        "NotifyChange", 0);
}

std::vector<const AAFwk::IDataAbilityObserver*> DataShareStub::ObserversOf(const std::string& uri) const
{
    std::vector<const AAFwk::IDataAbilityObserver*> result;
    for (const auto& entry : observers_) {
        if (entry.first == uri) {
            result.push_back(entry.second.GetRefPtr());
        }
    }
    return result;
}

size_t DataShareStub::CountCalls(const std::string& name) const
{
    return static_cast<size_t>(std::count(calls.begin(), calls.end(), name));
}
} // namespace OHOS::DmsHostTest

namespace OHOS {
namespace DataShare {
using DmsHostTest::DataShareStub;

std::shared_ptr<DataShareHelper> DataShareHelper::Creator(const sptr<IRemoteObject>& token,
    const std::string& strUri, const std::string& extUri, const int waitTime, bool isSystem)
{
    (void)extUri;
    (void)waitTime;
    (void)isSystem;
    // The product code holds the remote object of the DataShare service. It is null when the
    // service is not registered.
    if (token == nullptr || !DataShareStub::Instance().available) {
        return nullptr;
    }
    return std::make_shared<DataShareHelper>(strUri);
}

DataShareHelper::DataShareHelper(std::string strUri) : strUri_(std::move(strUri)) {}

bool DataShareHelper::Release()
{
    return true;
}

int DataShareHelper::Insert(Uri& uri, const DataShareValuesBucket& value)
{
    DataShareStub& stub = DataShareStub::Instance();
    stub.calls.push_back("Insert");
    DataShareValueObject key;
    if (!value.Get("KEYWORD", key)) {
        return -1;
    }
    DataShareValueObject columnValue;
    for (const auto& column : { "KEYWORD", "VALUE" }) {
        if (value.Get(column, columnValue)) {
            stub.PutValue(DmsHostTest::TableOf(uri.ToString()), key.Text(), column, columnValue.Text());
        }
    }
    return 1;
}

int DataShareHelper::Update(Uri& uri, const DataSharePredicates& predicates, const DataShareValuesBucket& value)
{
    DataShareStub& stub = DataShareStub::Instance();
    stub.calls.push_back("Update");
    const std::string table = DmsHostTest::TableOf(uri.ToString());
    auto tableIt = stub.tables_.find(table);
    if (tableIt == stub.tables_.end()) {
        return 0;
    }
    int updated = 0;
    for (auto& row : tableIt->second) {
        bool matches = true;
        for (const auto& condition : predicates.Conditions()) {
            auto columnIt = row.second.find(condition.first);
            matches = matches && columnIt != row.second.end() && columnIt->second == condition.second;
        }
        if (!matches) {
            continue;
        }
        DataShareValueObject columnValue;
        for (const auto& column : { "KEYWORD", "VALUE" }) {
            if (value.Get(column, columnValue)) {
                row.second[column] = columnValue.Text();
                updated++;
            }
        }
    }
    return updated;
}

int DataShareHelper::Delete(Uri& uri, const DataSharePredicates& predicates)
{
    DataShareStub& stub = DataShareStub::Instance();
    stub.calls.push_back("Delete");
    const std::string table = DmsHostTest::TableOf(uri.ToString());
    auto tableIt = stub.tables_.find(table);
    if (tableIt == stub.tables_.end()) {
        return 0;
    }
    int deleted = 0;
    for (auto rowIt = tableIt->second.begin(); rowIt != tableIt->second.end();) {
        bool matches = true;
        for (const auto& condition : predicates.Conditions()) {
            auto columnIt = rowIt->second.find(condition.first);
            matches = matches && columnIt != rowIt->second.end() && columnIt->second == condition.second;
        }
        if (matches) {
            rowIt = tableIt->second.erase(rowIt);
            deleted++;
        } else {
            ++rowIt;
        }
    }
    return deleted;
}

std::shared_ptr<DataShareResultSet> DataShareHelper::Query(Uri& uri, const DataSharePredicates& predicates,
    std::vector<std::string>& columns)
{
    DataShareStub& stub = DataShareStub::Instance();
    stub.calls.push_back("Query");
    if (stub.queryResult != 0) {
        return nullptr;
    }
    std::vector<std::vector<std::string>> rows;
    auto tableIt = stub.tables_.find(DmsHostTest::TableOf(uri.ToString()));
    if (tableIt != stub.tables_.end()) {
        for (const auto& row : tableIt->second) {
            bool matches = true;
            for (const auto& condition : predicates.Conditions()) {
                auto columnIt = row.second.find(condition.first);
                matches = matches && columnIt != row.second.end() && columnIt->second == condition.second;
            }
            if (!matches) {
                continue;
            }
            std::vector<std::string> values;
            for (const auto& column : columns) {
                auto columnIt = row.second.find(column);
                values.push_back(columnIt != row.second.end() ? columnIt->second : "");
            }
            rows.push_back(std::move(values));
        }
    }
    return DataShareResultSet::Create(rows);
}

int DataShareHelper::RegisterObserver(const Uri& uri, const sptr<AAFwk::IDataAbilityObserver>& dataObserver)
{
    DataShareStub& stub = DataShareStub::Instance();
    stub.calls.push_back("RegisterObserver");
    stub.observers_.push_back({ uri.ToString(), dataObserver });
    return 0;
}

int DataShareHelper::UnregisterObserver(const Uri& uri, const sptr<AAFwk::IDataAbilityObserver>& dataObserver)
{
    DataShareStub& stub = DataShareStub::Instance();
    stub.calls.push_back("UnregisterObserver");
    auto& observers = stub.observers_;
    observers.erase(std::remove_if(observers.begin(), observers.end(),
        [&uri, &dataObserver](const auto& entry) {
            return entry.first == uri.ToString() && entry.second.GetRefPtr() == dataObserver.GetRefPtr();
        }), observers.end());
    return 0;
}

void DataShareHelper::NotifyChange(const Uri& uri)
{
    DataShareStub::Instance().calls.push_back("NotifyChange");
    DataShareStub::Instance().NotifyChange(uri.ToString());
}

int DataShareResultSet::GetRowCount(int& count)
{
    count = static_cast<int>(rows_.size());
    return NativeRdb::E_OK;
}

int DataShareResultSet::GoToRow(int position)
{
    if (position < 0 || position >= static_cast<int>(rows_.size())) {
        return -1;
    }
    row_ = position;
    return NativeRdb::E_OK;
}

int DataShareResultSet::GetString(int columnIndex, std::string& value)
{
    if (row_ < 0 || row_ >= static_cast<int>(rows_.size()) ||
        columnIndex < 0 || columnIndex >= static_cast<int>(rows_[row_].size())) {
        return -1;
    }
    value = rows_[row_][columnIndex];
    return NativeRdb::E_OK;
}

int DataShareResultSet::Close()
{
    return NativeRdb::E_OK;
}

std::shared_ptr<DataShareResultSet> DataShareResultSet::Create(const std::vector<std::vector<std::string>>& rows)
{
    auto resultSet = std::make_shared<DataShareResultSet>();
    resultSet->rows_ = rows;
    return resultSet;
}
} // namespace DataShare
} // namespace OHOS
