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
 * What DMS is when a test starts: running, with the built-in screen and its display, and the
 * built-in screen reported to the SceneBoard and to the display manager clients.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "dms_host_test_base.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using OHOS::DmsHostTest::DmsHostTestBase;

class DmsStartupTest : public DmsHostTestBase {};

/**
 * @tc.name: HasBuiltInScreenWhenStarted
 * @tc.desc: DMS has the screen session and the display of the built-in screen when a test starts,
 *           and the device is a phone: not a PC and not foldable
 * @tc.type: FUNC
 */
HWTEST_F(DmsStartupTest, HasBuiltInScreenWhenStarted, TestSize.Level1)
{
    sptr<DisplayInfo> info = Dms().GetDisplayInfoByScreen(0);
    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->GetDisplayId(), 0);
    EXPECT_THAT(Dms().GetAllDisplayIds(), ElementsAre(0));
    EXPECT_FALSE(IsPcDevice());
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::UNKNOWN);
    EXPECT_EQ(Dms().GetFoldDisplayMode(), FoldDisplayMode::UNKNOWN);
}

// A device while it starts. The base starts DMS in SetUp(), so the fixture states what DMS must
// report before it calls the base.
class DmsBootTest : public DmsHostTestBase {
protected:
    void SetUp() override
    {
        // While a device starts, RenderService reports its built-in screen.
        EXPECT_CALL(SceneBoardClient(), OnScreenConnectionChanged(_, ScreenEvent::CONNECTED)).Times(1);
        EXPECT_CALL(DisplayAgent(), NotifyScreenModeChange(_)).Times(1);
        DmsHostTestBase::SetUp();
    }
};

/**
 * @tc.name: ReportsBuiltInScreenWhileStarting
 * @tc.desc: DMS reports the built-in screen to the SceneBoard and to the display manager clients
 *           when it starts
 * @tc.type: FUNC
 */
HWTEST_F(DmsBootTest, ReportsBuiltInScreenWhileStarting, TestSize.Level1)
{
    EXPECT_NE(Dms().GetDisplayInfoByScreen(0).GetRefPtr(), nullptr);
}
} // namespace OHOS::Rosen
