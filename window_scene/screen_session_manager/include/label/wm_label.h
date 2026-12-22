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

#ifndef OHOS_ROSEN_WM_LABEL_H
#define OHOS_ROSEN_WM_LABEL_H

#include <array>
#include <atomic>
#include <cstdint>
#include <string>

namespace OHOS {
namespace Rosen {

enum class WmLabel : uint32_t {
    LABEL_CREATE_VIRTUAL_SCREEN = 0,
    LABEL_CREATE_VIRTUAL_SCREEN_FAIL_INVALID_PERMMISION,
    LABEL_CREATE_VIRTUAL_SCREEN_FAIL_NOT_SYSTEM_APP,
    LABEL_CREATE_DEFAULT_VIRTUAL_SCREEN,
    LABEL_CREATE_DEFAULT_VIRTUAL_SCREEN_FAIL,
    COUNT,
};

struct WmLabelEntry {
    const char* name = nullptr;
    std::atomic<uint64_t> count { 0 };
};

class WmLabelCounter final {
public:
    static WmLabelCounter& GetInstance();

    void Increment(WmLabel label, const char* name, uint64_t n = 1);
    std::string QueryLabels() const;
    std::string ClearLabels();

private:
    WmLabelCounter() = default;
    ~WmLabelCounter() = default;
    WmLabelCounter(const WmLabelCounter&) = delete;
    WmLabelCounter& operator=(const WmLabelCounter&) = delete;

    std::array<WmLabelEntry, static_cast<size_t>(WmLabel::COUNT)> labels_;
};

} // namespace Rosen
} // namespace OHOS

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define INC_DMS_LABEL(label, ...) \
    ::OHOS::Rosen::WmLabelCounter::GetInstance().Increment( \
        ::OHOS::Rosen::WmLabel::label, #label, ##__VA_ARGS__)

#endif // OHOS_ROSEN_WM_LABEL_H
