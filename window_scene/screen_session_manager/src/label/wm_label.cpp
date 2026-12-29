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

#include "label/wm_label.h"

namespace OHOS {
namespace Rosen {

WmLabelCounter& WmLabelCounter::GetInstance()
{
    static WmLabelCounter instance;
    return instance;
}

void WmLabelCounter::Increment(WmLabel label, const char* name, uint64_t n)
{
    auto idx = static_cast<size_t>(label);
    if (idx >= static_cast<size_t>(WmLabel::COUNT) || n == 0) {
        return;
    }
    if (labels_[idx].name == nullptr) {
        labels_[idx].name = name;
    }
    labels_[idx].count.fetch_add(n, std::memory_order_relaxed);
}

std::string WmLabelCounter::QueryLabels() const
{
    std::string result = "";
    bool first = true;
    for (const auto& entry : labels_) {
        uint64_t count = entry.count.load(std::memory_order_relaxed);
        if (count == 0 || entry.name == nullptr) {
            continue;
        }
        if (!first) {
            result += "\n";
        }
        first = false;
        result += entry.name;
        result += "  ";
        result += std::to_string(count);
    }
    return result;
}

std::string WmLabelCounter::ClearLabels()
{
    size_t cleared = 0;
    for (auto& entry : labels_) {
        if (entry.count.load(std::memory_order_relaxed) > 0) {
            entry.count.store(0, std::memory_order_relaxed);
            ++cleared;
        }
    }
    return "cleared " + std::to_string(cleared) + " labels";
}

} // namespace Rosen
} // namespace OHOS
