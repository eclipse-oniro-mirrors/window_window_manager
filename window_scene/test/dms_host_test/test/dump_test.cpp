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
 * The information that DMS exports about its screens for developers.
 *
 * A developer reads the information with the shell tool "hidumper", which asks DMS for it as the
 * daemon of the debugging connection. DMS gives the information to that daemon and to a system
 * ability only: the names and the identifiers of the screens are not for applications, not even
 * for system applications.
 *
 * The format of the information is for reading by a person, so the tests do not compare the whole
 * text. They check who gets the information and which screens and values it names.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>

#include "caller_identity.h"
#include "dms_host_test_base.h"
#include "stub_reset.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DmsHostTestBase;

namespace {
// A screen that does not exist.
constexpr ScreenId UNKNOWN_SCREEN_ID = 7;

// Whether the text contains the part.
bool Contains(const std::string& text, const std::string& part)
{
    return text.find(part) != std::string::npos;
}
} // namespace

// The information of every screen.
class DumpAllScreensTest : public DmsHostTestBase {};

/**
 * @tc.name: NamesEveryScreenForASystemAbility
 * @tc.desc: A system ability that asks for the information of the screens gets a table with a row
 *           for every screen, which names the type of the screen, and the number of the screens.
 *           DMS appends the table to the text that the caller passes in.
 * @tc.type: FUNC
 */
HWTEST_F(DumpAllScreensTest, NamesEveryScreenForASystemAbility, TestSize.Level1)
{
    const CallerScope systemAbility(CallerKind::NATIVE_PROCESS);
    std::string info = "start";
    Dms().DumpAllScreensInfo(info);

    EXPECT_TRUE(Contains(info, "start")) << "DMS replaces what the caller put in the text";
    EXPECT_TRUE(Contains(info, "ScreenName")) << "the text has no table of the screens: " << info;
    // The built-in screen is a screen that really exists.
    EXPECT_TRUE(Contains(info, "REAL")) << "the text does not name the built-in screen: " << info;
    EXPECT_TRUE(Contains(info, "total screen num: 1")) << info;
}

/**
 * @tc.name: NamesEveryScreenForTheShellTool
 * @tc.desc: The daemon of the debugging connection gets the information of the screens too.
 * @tc.type: FUNC
 */
HWTEST_F(DumpAllScreensTest, NamesEveryScreenForTheShellTool, TestSize.Level1)
{
    const CallerScope shellTool(CallerKind::HDCD);
    std::string info;
    Dms().DumpAllScreensInfo(info);

    EXPECT_TRUE(Contains(info, "total screen num: 1")) << info;
}

/**
 * @tc.name: NamesNoScreenForASystemApplication
 * @tc.desc: The information of the screens is not for applications. A system application gets
 *           an empty text.
 * @tc.type: FUNC
 */
HWTEST_F(DumpAllScreensTest, NamesNoScreenForASystemApplication, TestSize.Level1)
{
    std::string info;
    Dms().DumpAllScreensInfo(info);

    EXPECT_TRUE(info.empty()) << info;
}

// The information of one screen.
class DumpSpecialScreenTest : public DmsHostTestBase {};

/**
 * @tc.name: NamesTheValuesOfTheScreenForASystemAbility
 * @tc.desc: A system ability that asks for the information of one screen gets text that names the
 *           screen with its identifiers and its values.
 * @tc.type: FUNC
 */
HWTEST_F(DumpSpecialScreenTest, NamesTheValuesOfTheScreenForASystemAbility, TestSize.Level1)
{
    const CallerScope systemAbility(CallerKind::NATIVE_PROCESS);
    std::string info;
    Dms().DumpSpecialScreenInfo(0, info);

    EXPECT_TRUE(Contains(info, "DmsId: 0")) << "the text does not name the screen: " << info;
    EXPECT_TRUE(Contains(info, "Type: REAL")) << "the text does not say that the screen is real: " << info;
    EXPECT_TRUE(Contains(info, "Rotation: ")) << info;
}

/**
 * @tc.name: NamesTheValuesOfTheScreenForTheShellTool
 * @tc.desc: The daemon of the debugging connection gets the information of one screen too.
 * @tc.type: FUNC
 */
HWTEST_F(DumpSpecialScreenTest, NamesTheValuesOfTheScreenForTheShellTool, TestSize.Level1)
{
    const CallerScope shellTool(CallerKind::HDCD);
    std::string info;
    Dms().DumpSpecialScreenInfo(0, info);

    EXPECT_TRUE(Contains(info, "DmsId: 0")) << "the text does not name the screen: " << info;
}

/**
 * @tc.name: AnswersThatAScreenDoesNotExist
 * @tc.desc: When a system ability asks for the information of a screen that does not exist, DMS
 *           says so in its text.
 * @tc.type: FUNC
 */
HWTEST_F(DumpSpecialScreenTest, AnswersThatAScreenDoesNotExist, TestSize.Level1)
{
    const CallerScope systemAbility(CallerKind::NATIVE_PROCESS);
    std::string info;
    Dms().DumpSpecialScreenInfo(UNKNOWN_SCREEN_ID, info);

    EXPECT_TRUE(Contains(info, "This screen id is invalid.")) << info;
}

/**
 * @tc.name: NamesNoValueOfTheScreenForASystemApplication
 * @tc.desc: The information of a screen is not for applications. A system application gets an
 *           empty text.
 * @tc.type: FUNC
 */
HWTEST_F(DumpSpecialScreenTest, NamesNoValueOfTheScreenForASystemApplication, TestSize.Level1)
{
    std::string info;
    Dms().DumpSpecialScreenInfo(0, info);

    EXPECT_TRUE(info.empty()) << info;
}
} // namespace OHOS::Rosen
