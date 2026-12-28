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
 * The listeners of DMS as gmock objects.
 *
 * DMS reports to two kinds of listeners, which live in other processes on a device: the client of
 * the SceneBoard (IScreenSessionManagerClient) and the agent of the display manager clients
 * (IDisplayManagerAgent). The test base registers one object of each kind with DMS, so a test
 * states what DMS must report as an expectation on the object:
 *
 *     EXPECT_CALL(SceneBoardClient(), OnScreenConnectionChanged(_, ScreenEvent::CONNECTED)).Times(1);
 *
 * The two mocks are generated from the interfaces of the product: tools/gen_listener_mocks.py writes
 * their methods at configure time, so a method that the product adds to an interface can be
 * expected without a change here. This file adds what a failed expectation shows: the names of the
 * values of the enumerations of the product, instead of bytes.
 */

#ifndef DMS_HOST_TEST_FRAMEWORK_DMS_LISTENER_MOCKS_H
#define DMS_HOST_TEST_FRAMEWORK_DMS_LISTENER_MOCKS_H

#include <cstddef>
#include <initializer_list>
#include <ostream>
#include <utility>

#include "dms_listener_mocks_generated.h"

namespace OHOS {
namespace Rosen {

// Shows the value by name in the message of a failed expectation, instead of the bytes of a value
// of a type that GoogleTest does not know.
inline void PrintTo(ScreenEvent event, std::ostream* os)
{
    *os << "ScreenEvent(" << static_cast<int>(event) << ")";
}

// Shows a value of an enumeration of the fold device by the name of its enumerator, for example
// "FoldDisplayMode::MAIN". A value that has no name among the first "count" names shows its
// number.
template <typename T>
void PrintEnumValue(const char* type, const std::pair<T, const char*>* names, size_t count, T value,
    std::ostream* os)
{
    *os << type;
    for (size_t i = 0; i < count; i++) {
        if (names[i].first == value) {
            *os << "::" << names[i].second;
            return;
        }
    }
    *os << '(' << static_cast<uint64_t>(value) << ')';
}

// The same with the names in a list that is written at the call.
template <typename T>
void PrintEnumValue(const char* type, const std::initializer_list<std::pair<T, const char*>>& names, T value,
    std::ostream* os)
{
    PrintEnumValue(type, names.begin(), names.size(), value, os);
}

// The names of the enumerators of FoldStatus.
const std::pair<FoldStatus, const char*> FOLD_STATUS_NAMES[] = {
    { FoldStatus::UNKNOWN, "UNKNOWN" }, { FoldStatus::EXPAND, "EXPAND" }, { FoldStatus::FOLDED, "FOLDED" },
    { FoldStatus::HALF_FOLD, "HALF_FOLD" },
    { FoldStatus::FOLD_STATE_EXPAND_WITH_SECOND_EXPAND, "FOLD_STATE_EXPAND_WITH_SECOND_EXPAND" },
    { FoldStatus::FOLD_STATE_EXPAND_WITH_SECOND_HALF_FOLDED, "FOLD_STATE_EXPAND_WITH_SECOND_HALF_FOLDED" },
    { FoldStatus::FOLD_STATE_FOLDED_WITH_SECOND_EXPAND, "FOLD_STATE_FOLDED_WITH_SECOND_EXPAND" },
    { FoldStatus::FOLD_STATE_FOLDED_WITH_SECOND_HALF_FOLDED, "FOLD_STATE_FOLDED_WITH_SECOND_HALF_FOLDED" },
    { FoldStatus::FOLD_STATE_HALF_FOLDED_WITH_SECOND_EXPAND, "FOLD_STATE_HALF_FOLDED_WITH_SECOND_EXPAND" },
    { FoldStatus::FOLD_STATE_HALF_FOLDED_WITH_SECOND_HALF_FOLDED,
        "FOLD_STATE_HALF_FOLDED_WITH_SECOND_HALF_FOLDED" } };

inline void PrintTo(FoldStatus status, std::ostream* os)
{
    PrintEnumValue("FoldStatus", FOLD_STATUS_NAMES,
        std::size(FOLD_STATUS_NAMES), status, os);
}

inline void PrintTo(FoldDisplayMode mode, std::ostream* os)
{
    PrintEnumValue("FoldDisplayMode",
        { { FoldDisplayMode::UNKNOWN, "UNKNOWN" }, { FoldDisplayMode::FULL, "FULL" },
    { FoldDisplayMode::MAIN, "MAIN" }, { FoldDisplayMode::SUB, "SUB" },
    { FoldDisplayMode::COORDINATION, "COORDINATION" }, { FoldDisplayMode::GLOBAL_FULL, "GLOBAL_FULL" },
    { FoldDisplayMode::V_MAIN, "V_MAIN" }, { FoldDisplayMode::N_MAIN, "N_MAIN" },
    { FoldDisplayMode::L_FULL, "L_FULL" } },
        mode, os);
}

inline void PrintTo(SuperFoldStatus status, std::ostream* os)
{
    PrintEnumValue("SuperFoldStatus",
        { { SuperFoldStatus::UNKNOWN, "UNKNOWN" }, { SuperFoldStatus::FOLDED, "FOLDED" },
    { SuperFoldStatus::HALF_FOLDED, "HALF_FOLDED" }, { SuperFoldStatus::EXPANDED, "EXPANDED" },
    { SuperFoldStatus::KEYBOARD, "KEYBOARD" } },
        status, os);
}

inline void PrintTo(TentMode mode, std::ostream* os)
{
    PrintEnumValue("TentMode",
        { { TentMode::UNKNOWN, "UNKNOWN" }, { TentMode::TENT_MODE, "TENT_MODE" }, { TentMode::HOVER, "HOVER" },
    { TentMode::TENT_MODE_MAX, "TENT_MODE_MAX" } },
        mode, os);
}

// The names of the enumerators of ScreenPropertyChangeReason.
const std::pair<ScreenPropertyChangeReason, const char*> SCREEN_PROPERTY_CHANGE_REASON_NAMES[] = {
    { ScreenPropertyChangeReason::UNDEFINED, "UNDEFINED" },
    { ScreenPropertyChangeReason::ROTATION, "ROTATION" },
    { ScreenPropertyChangeReason::CHANGE_MODE, "CHANGE_MODE" },
    { ScreenPropertyChangeReason::FOLD_SCREEN_EXPAND, "FOLD_SCREEN_EXPAND" },
    { ScreenPropertyChangeReason::SCREEN_CONNECT, "SCREEN_CONNECT" },
    { ScreenPropertyChangeReason::SCREEN_DISCONNECT, "SCREEN_DISCONNECT" },
    { ScreenPropertyChangeReason::FOLD_SCREEN_FOLDING, "FOLD_SCREEN_FOLDING" },
    { ScreenPropertyChangeReason::VIRTUAL_SCREEN_RESIZE, "VIRTUAL_SCREEN_RESIZE" },
    { ScreenPropertyChangeReason::RELATIVE_POSITION_CHANGE, "RELATIVE_POSITION_CHANGE" },
    { ScreenPropertyChangeReason::SUPER_FOLD_STATUS_CHANGE, "SUPER_FOLD_STATUS_CHANGE" },
    { ScreenPropertyChangeReason::VIRTUAL_PIXEL_RATIO_CHANGE, "VIRTUAL_PIXEL_RATIO_CHANGE" },
    { ScreenPropertyChangeReason::ACCESS_INFO_CHANGE, "ACCESS_INFO_CHANGE" },
    { ScreenPropertyChangeReason::FOLD_SCREEN_EXPAND_SWITCH_USER, "FOLD_SCREEN_EXPAND_SWITCH_USER" },
    { ScreenPropertyChangeReason::FOLD_SCREEN_FOLDING_SWITCH_USER, "FOLD_SCREEN_FOLDING_SWITCH_USER" },
    { ScreenPropertyChangeReason::SCREEN_MODE_CHANGE, "SCREEN_MODE_CHANGE" },
    { ScreenPropertyChangeReason::ACTIVE_MODE_CHANGE, "ACTIVE_MODE_CHANGE" },
    { ScreenPropertyChangeReason::RESOLUTION_EFFECT_CHANGE, "RESOLUTION_EFFECT_CHANGE" },
    { ScreenPropertyChangeReason::SYNC_ClIENT_SCREEN_PROPERTY_ONLY, "SYNC_ClIENT_SCREEN_PROPERTY_ONLY" },
    { ScreenPropertyChangeReason::SUPER_OUTER_ONLY, "SUPER_OUTER_ONLY" } };

inline void PrintTo(ScreenPropertyChangeReason reason, std::ostream* os)
{
    PrintEnumValue("ScreenPropertyChangeReason", SCREEN_PROPERTY_CHANGE_REASON_NAMES,
        std::size(SCREEN_PROPERTY_CHANGE_REASON_NAMES), reason, os);
}

} // namespace Rosen
} // namespace OHOS

#endif // DMS_HOST_TEST_FRAMEWORK_DMS_LISTENER_MOCKS_H
