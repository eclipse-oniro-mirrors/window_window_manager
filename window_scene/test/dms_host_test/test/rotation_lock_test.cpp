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
 * Whether the screen may rotate with the device, and the rotation of a device that folds.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "caller_identity.h"
#include "dms_host_test_base.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DmsHostTestBase;

namespace {
// A phone. A client asks whether the screen may rotate, and stops and allows the rotation.
class RotationLockTest : public DmsHostTestBase {
protected:
    // Whether DMS answers that the screen may rotate with the device.
    bool IsUnlocked() const
    {
        bool isLocked = false;
        EXPECT_EQ(Dms().IsScreenRotationLocked(isLocked), DMError::DM_OK);
        return !isLocked;
    }
};

// A device without a screen that is built in, such as a TV box, while DMS is running.
class RotationLockWithoutScreenTest : public DmsHostTestBase {
protected:
    bool HasBuiltInScreen() override
    {
        return false;
    }
};
} // namespace

/**
 * @tc.name: AnswersThatTheRotationIsLockedAtFirst
 * @tc.desc: DMS answers that the rotation of the screen is locked before a client unlocked it
 * @tc.type: FUNC
 */
HWTEST_F(RotationLockTest, AnswersThatTheRotationIsLockedAtFirst, TestSize.Level1)
{
    EXPECT_FALSE(IsUnlocked());
}

/**
 * @tc.name: UnlocksAndLocksTheRotation
 * @tc.desc: A client unlocks the rotation of the screen and locks it again. DMS reports each
 *           change to the SceneBoard and answers the change each time it is asked
 * @tc.type: FUNC
 */
HWTEST_F(RotationLockTest, UnlocksAndLocksTheRotation, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnScreenRotationLockedChanged(0, false)).Times(1);
    EXPECT_EQ(Dms().SetScreenRotationLocked(false), DMError::DM_OK);
    EXPECT_TRUE(IsUnlocked());

    EXPECT_CALL(SceneBoardClient(), OnScreenRotationLockedChanged(0, true)).Times(1);
    EXPECT_EQ(Dms().SetScreenRotationLocked(true), DMError::DM_OK);
    EXPECT_FALSE(IsUnlocked());
}

/**
 * @tc.name: UnlocksTheRotationFromJs
 * @tc.desc: A client unlocks the rotation through the declaration that the JS interface uses. DMS
 *           answers that the rotation is unlocked, and reports nothing to the SceneBoard
 * @tc.type: FUNC
 */
HWTEST_F(RotationLockTest, UnlocksTheRotationFromJs, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnScreenRotationLockedChanged(_, _)).Times(0);

    EXPECT_EQ(Dms().SetScreenRotationLockedFromJs(false), DMError::DM_OK);

    EXPECT_TRUE(IsUnlocked());
}

/**
 * @tc.name: AnswersErrorToNonSystemCaller
 * @tc.desc: DMS answers an error when a caller that is not a system application asks whether the
 *           rotation is locked, or locks or unlocks the rotation
 * @tc.type: FUNC
 */
HWTEST_F(RotationLockTest, AnswersErrorToNonSystemCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    bool isLocked = false;
    EXPECT_CALL(SceneBoardClient(), OnScreenRotationLockedChanged(_, _)).Times(0);

    EXPECT_EQ(Dms().IsScreenRotationLocked(isLocked), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_EQ(Dms().SetScreenRotationLocked(false), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_EQ(Dms().SetScreenRotationLockedFromJs(false), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: LeavesTheRotationLockedAfterItRefusedACaller
 * @tc.desc: After DMS refused a caller that is not a system application, the rotation is still
 *           locked
 * @tc.type: FUNC
 */
HWTEST_F(RotationLockTest, LeavesTheRotationLockedAfterItRefusedACaller, TestSize.Level1)
{
    {
        const CallerScope caller(CallerKind::NON_SYSTEM_APP);
        Dms().SetScreenRotationLocked(false);
        Dms().SetScreenRotationLockedFromJs(false);
    }

    EXPECT_FALSE(IsUnlocked());
}

/**
 * @tc.name: UnlocksTheRotationForTheDebugDaemon
 * @tc.desc: DMS unlocks the rotation for the daemon of the debugging connection, which is not a
 *           system application
 * @tc.type: FUNC
 */
HWTEST_F(RotationLockTest, UnlocksTheRotationForTheDebugDaemon, TestSize.Level1)
{
    const CallerScope caller(CallerKind::HDCD);
    EXPECT_CALL(SceneBoardClient(), OnScreenRotationLockedChanged(0, false)).Times(1);

    EXPECT_EQ(Dms().SetScreenRotationLocked(false), DMError::DM_OK);
    EXPECT_EQ(Dms().SetScreenRotationLockedFromJs(false), DMError::DM_OK);
    EXPECT_TRUE(IsUnlocked());
}

/**
 * @tc.name: AnswersErrorWithoutScreen
 * @tc.desc: DMS answers an error when a client asks whether the rotation of the screen is locked,
 *           or locks or unlocks the rotation, on a device that has no screen
 * @tc.type: FUNC
 */
HWTEST_F(RotationLockWithoutScreenTest, AnswersErrorWithoutScreen, TestSize.Level1)
{
    bool isLocked = false;
    EXPECT_CALL(SceneBoardClient(), OnScreenRotationLockedChanged(_, _)).Times(0);

    EXPECT_EQ(Dms().IsScreenRotationLocked(isLocked), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().SetScreenRotationLocked(false), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().SetScreenRotationLockedFromJs(false), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersNoRotationOnAPhone
 * @tc.desc: A phone has no outer screen that rotates on its own, so DMS answers no rotation for
 *           the rotation of the outer screen
 * @tc.type: FUNC
 */
HWTEST_F(RotationLockTest, AnswersNoRotationOnAPhone, TestSize.Level1)
{
    EXPECT_FLOAT_EQ(Dms().GetSuperRotation(), -1.0f);
}
} // namespace OHOS::Rosen
