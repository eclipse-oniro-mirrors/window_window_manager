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
 * What DMS answers to the clients about a screen that RenderService reports as connected and as
 * disconnected. The tests need DMS before it knows the screen, so they use a device without a
 * built-in screen: there RenderService reports the screen while DMS is running.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "dms_host_test_base.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using OHOS::DmsHostTest::DmsHostTestBase;

class ScreenSessionTest : public DmsHostTestBase {
protected:
    bool HasBuiltInScreen() override
    {
        return false;
    }

    // What DMS answers for a screen to a client that asks for its display info: nullptr when DMS
    // has no display for the screen.
    sptr<DisplayInfo> DisplayInfoOf(ScreenId screenId) const
    {
        return Dms().GetDisplayInfoByScreen(screenId);
    }
};

/**
 * @tc.name: CreatesScreenSessionOnConnect
 * @tc.desc: DMS creates the screen session and the display of a screen that RenderService reports
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionTest, CreatesScreenSessionOnConnect, TestSize.Level1)
{
    EXPECT_EQ(DisplayInfoOf(0).GetRefPtr(), nullptr);

    ConnectScreen(0);

    EXPECT_NE(DisplayInfoOf(0).GetRefPtr(), nullptr);
    EXPECT_THAT(Dms().GetAllDisplayIds(), ElementsAre(0));
}

/**
 * @tc.name: ReportsConnectToSceneBoard
 * @tc.desc: DMS reports the connection of a screen to the SceneBoard once
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionTest, ReportsConnectToSceneBoard, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnScreenConnectionChanged(_, ScreenEvent::CONNECTED)).Times(1);

    ConnectScreen(0);
}

/**
 * @tc.name: KeepsScreenSessionOnRepeatedConnect
 * @tc.desc: A second report that the screen is connected does not make DMS create anything: the
 *           screen still has the one display that it had
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionTest, KeepsScreenSessionOnRepeatedConnect, TestSize.Level1)
{
    ConnectScreen(0);

    ConnectScreen(0);

    EXPECT_NE(DisplayInfoOf(0).GetRefPtr(), nullptr);
    EXPECT_THAT(Dms().GetAllDisplayIds(), ElementsAre(0));
}

/**
 * @tc.name: ReportsScreenToClientsOnConnect
 * @tc.desc: DMS reports the screens to the display manager clients once
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionTest, ReportsScreenToClientsOnConnect, TestSize.Level1)
{
    EXPECT_CALL(DisplayAgent(), NotifyScreenModeChange(SizeIs(1))).Times(1);

    ConnectScreen(0);
}

/**
 * @tc.name: RemovesScreenSessionOnDisconnect
 * @tc.desc: DMS removes the screen session and the display of a screen that RenderService reports as gone
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionTest, RemovesScreenSessionOnDisconnect, TestSize.Level1)
{
    ConnectScreen(0);

    DisconnectScreen(0);

    EXPECT_EQ(DisplayInfoOf(0).GetRefPtr(), nullptr);
    EXPECT_TRUE(Dms().GetAllDisplayIds().empty());
}

/**
 * @tc.name: ReportsDisconnectToSceneBoard
 * @tc.desc: DMS reports the disconnection of a screen to the SceneBoard once
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionTest, ReportsDisconnectToSceneBoard, TestSize.Level1)
{
    ConnectScreen(0);
    EXPECT_CALL(SceneBoardClient(), OnScreenConnectionChanged(_, ScreenEvent::DISCONNECTED)).Times(1);

    DisconnectScreen(0);
}
} // namespace OHOS::Rosen
