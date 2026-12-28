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
 * What DMS does when a display manager client registers its listener, and when the user changes.
 *
 * A display manager client gets the reports of DMS through an agent, which is an object of
 * IDisplayManagerAgent. The client registers the agent with DMS for the kinds of report that it
 * wants, with RegisterDisplayManagerAgent(), or for the attributes of a display that it wants to be
 * told about, with RegisterDisplayAttributeAgent(). It ends a registration with the method that
 * matches it. The kinds are the values of DisplayManagerAgentType.
 *
 * The test base registers the agent of the tests for every kind but the attributes of a display,
 * see dms_host_test_base.cpp. The tests here register other agents, to see what a registration
 * does from the start.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "caller_identity.h"
#include "dms_host_test_base.h"
#include "ipc/ipc_object_stub.h"
#include "stub_reset.h"
#include "wms/wms_stub.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DmsHostTestBase;

namespace {
using AgentType = DisplayManagerAgentType;
constexpr AgentType DISPLAY_EVENTS = AgentType::DISPLAY_EVENT_LISTENER;
constexpr AgentType SCREEN_EVENTS = AgentType::SCREEN_EVENT_LISTENER;
constexpr AgentType PRIVATE_WINDOWS = AgentType::PRIVATE_WINDOW_LISTENER;
constexpr AgentType ATTRIBUTES = AgentType::DISPLAY_ATTRIBUTE_CHANGED_LISTENER;

// Two densities that differ from the one that DMS answers for the built-in display and from each
// other.
constexpr float FIRST_DENSITY = 2.75f;
constexpr float SECOND_DENSITY = 3.0f;

// The display information is the one of the given display.
MATCHER_P(IsDisplayOf, displayId, "is the information of the display " + std::to_string(displayId))
{
    return arg != nullptr && arg->GetDisplayId() == displayId;
}

// The screen information is the one of the given screen.
MATCHER_P(IsInfoOf, screenId, "is the information of the screen " + std::to_string(screenId))
{
    return arg != nullptr && arg->GetScreenId() == screenId;
}

// The list of the attributes names the attribute.
MATCHER_P(NamesAttribute, name, "names the attribute " + std::string(name))
{
    return std::find(arg.begin(), arg.end(), name) != arg.end();
}
} // namespace

// A listener of a display manager client that the test registers.
class AgentRegistrationTest : public DmsHostTestBase {
protected:
    // The listeners are still registered with the adapter of DMS while DMS stops, as the listener
    // of the test base is. Their expectations are verified before that; the calls that reach them
    // in the tests that follow are of no interest.
    void TearDown() override
    {
        for (const sptr<DisplayManagerAgentMock>& listener : listeners_) {
            testing::Mock::VerifyAndClearExpectations(listener.GetRefPtr());
        }
        DmsHostTestBase::TearDown();
    }

    // A new listener of a display manager client. The adapter of DMS is a singleton of the process
    // and keeps a reference to every listener that it saw, so the listener is never deleted. The
    // test base allows the same for its own listener.
    sptr<DisplayManagerAgentMock> NewListener()
    {
        sptr<DisplayManagerAgentMock> listener = new DisplayManagerAgentMock();
        testing::Mock::AllowLeak(listener.GetRefPtr());
        listeners_.push_back(listener);
        return listener;
    }

    // Changes the density of the built-in display to a density that it does not have. DMS reports
    // the change to the listeners that are registered for it.
    void ChangeDensityOfDisplay()
    {
        const float density = Dms().GetDisplayInfoById(0)->GetVirtualPixelRatio() == FIRST_DENSITY ?
            SECOND_DENSITY : FIRST_DENSITY;
        EXPECT_EQ(Dms().SetVirtualPixelRatio(0, density), DMError::DM_OK);
        RunPendingTasks();
    }

private:
    std::vector<sptr<DisplayManagerAgentMock>> listeners_;
};

/**
 * @tc.name: ReportsTheDisplayToADisplayEventListener
 * @tc.desc: A listener that a client registers for the changes of a display gets the report of a
 *           change of the display.
 * @tc.type: FUNC
 */
HWTEST_F(AgentRegistrationTest, ReportsTheDisplayToADisplayEventListener, TestSize.Level1)
{
    const sptr<DisplayManagerAgentMock> listener = NewListener();
    EXPECT_CALL(*listener, OnDisplayChange(IsDisplayOf(0), DisplayChangeEvent::DISPLAY_VIRTUAL_PIXEL_RATIO_CHANGED))
        .Times(1);
    EXPECT_EQ(Dms().RegisterDisplayManagerAgent(listener, DISPLAY_EVENTS), DMError::DM_OK);

    ChangeDensityOfDisplay();
}

/**
 * @tc.name: ReportsTheScreensToAScreenEventListener
 * @tc.desc: A listener that a system application registers for the changes of the screens gets
 *           the report of a screen that connects.
 * @tc.type: FUNC
 */
HWTEST_F(AgentRegistrationTest, ReportsTheScreensToAScreenEventListener, TestSize.Level1)
{
    const sptr<DisplayManagerAgentMock> listener = NewListener();
    EXPECT_CALL(*listener, OnScreenChange(IsInfoOf(1), _)).Times(1);
    EXPECT_EQ(Dms().RegisterDisplayManagerAgent(listener, SCREEN_EVENTS), DMError::DM_OK);

    ConnectScreen(1);
}

/**
 * @tc.name: ReportsNothingToADisplayEventListenerAfterItIsUnregistered
 * @tc.desc: After a client unregisters its listener for the changes of a display, DMS reports no
 *           change of the display to it.
 * @tc.type: FUNC
 */
HWTEST_F(AgentRegistrationTest, ReportsNothingToADisplayEventListenerAfterItIsUnregistered, TestSize.Level1)
{
    const sptr<DisplayManagerAgentMock> listener = NewListener();
    Dms().RegisterDisplayManagerAgent(listener, DISPLAY_EVENTS);
    EXPECT_EQ(Dms().UnregisterDisplayManagerAgent(listener, DISPLAY_EVENTS), DMError::DM_OK);

    EXPECT_CALL(*listener, OnDisplayChange(_, _)).Times(0);
    ChangeDensityOfDisplay();
}

/**
 * @tc.name: ReportsTheDisplayToTheOtherListenersAfterOneIsUnregistered
 * @tc.desc: A client that unregisters its listener changes nothing for the listeners of the other
 *           clients: they still get the reports.
 * @tc.type: FUNC
 */
HWTEST_F(AgentRegistrationTest, ReportsTheDisplayToTheOtherListenersAfterOneIsUnregistered, TestSize.Level1)
{
    const sptr<DisplayManagerAgentMock> listener = NewListener();
    Dms().RegisterDisplayManagerAgent(listener, DISPLAY_EVENTS);
    Dms().UnregisterDisplayManagerAgent(listener, DISPLAY_EVENTS);

    // The listener of the test base, which is registered for the same kind of report.
    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, DisplayChangeEvent::DISPLAY_VIRTUAL_PIXEL_RATIO_CHANGED))
        .Times(1);
    ChangeDensityOfDisplay();
}

/**
 * @tc.name: RefusesAScreenEventListenerOfAClientThatIsNotASystemApplication
 * @tc.desc: Only system applications and the shell tool get the list of the screens, because it
 *           names the screens of the device. DMS refuses to register the listener of another
 *           client for the changes of the screens and for the private windows, and refuses to end
 *           such a registration for it.
 * @tc.type: FUNC
 */
HWTEST_F(AgentRegistrationTest, RefusesAScreenEventListenerOfAClientThatIsNotASystemApplication, TestSize.Level1)
{
    const sptr<DisplayManagerAgentMock> listener = NewListener();
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    EXPECT_EQ(Dms().RegisterDisplayManagerAgent(listener, SCREEN_EVENTS), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_EQ(Dms().RegisterDisplayManagerAgent(listener, PRIVATE_WINDOWS), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_EQ(Dms().UnregisterDisplayManagerAgent(listener, SCREEN_EVENTS), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_EQ(Dms().UnregisterDisplayManagerAgent(listener, PRIVATE_WINDOWS), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: AcceptsADisplayEventListenerOfAClientThatIsNotASystemApplication
 * @tc.desc: The changes of a display are for every application. DMS registers the listener of a
 *           client that is not a system application for them.
 * @tc.type: FUNC
 */
HWTEST_F(AgentRegistrationTest, AcceptsADisplayEventListenerOfAClientThatIsNotASystemApplication, TestSize.Level1)
{
    const sptr<DisplayManagerAgentMock> listener = NewListener();
    EXPECT_CALL(*listener, OnDisplayChange(IsDisplayOf(0), DisplayChangeEvent::DISPLAY_VIRTUAL_PIXEL_RATIO_CHANGED))
        .Times(1);
    {
        const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
        EXPECT_EQ(Dms().RegisterDisplayManagerAgent(listener, DISPLAY_EVENTS), DMError::DM_OK);
    }

    ChangeDensityOfDisplay();
}

/**
 * @tc.name: AnswersAnErrorForAListenerWithoutObject
 * @tc.desc: DMS answers an error when a client registers or unregisters no listener, for the
 *           changes of a display and for the attributes of a display.
 * @tc.type: FUNC
 */
HWTEST_F(AgentRegistrationTest, AnswersAnErrorForAListenerWithoutObject, TestSize.Level1)
{
    const sptr<IDisplayManagerAgent> noListener;
    EXPECT_EQ(Dms().RegisterDisplayManagerAgent(noListener, DISPLAY_EVENTS), DMError::DM_ERROR_NULLPTR);
    EXPECT_EQ(Dms().UnregisterDisplayManagerAgent(noListener, DISPLAY_EVENTS), DMError::DM_ERROR_NULLPTR);
    EXPECT_EQ(Dms().RegisterDisplayAttributeAgent({ "width" }, noListener), DMError::DM_ERROR_NULLPTR);
    EXPECT_EQ(Dms().UnRegisterDisplayAttribute({ "width" }, noListener), DMError::DM_ERROR_NULLPTR);
}

/**
 * @tc.name: AnswersAnErrorForAKindOfReportThatDoesNotExist
 * @tc.desc: A client names the kind of report that it wants with a value of
 *           DisplayManagerAgentType. DMS answers an error for a value that is not a kind.
 * @tc.type: FUNC
 */
HWTEST_F(AgentRegistrationTest, AnswersAnErrorForAKindOfReportThatDoesNotExist, TestSize.Level1)
{
    const sptr<DisplayManagerAgentMock> listener = NewListener();
    const AgentType noKind = AgentType::DISPLAY_MANAGER_MAX_AGENT_TYPE;
    EXPECT_EQ(Dms().RegisterDisplayManagerAgent(listener, noKind), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersOkWhenAListenerIsUnregisteredThatWasNotRegistered
 * @tc.desc: DMS answers DM_OK when a client unregisters a listener that it did not register. The
 *           answer does not tell whether a registration ended. The listeners that are registered
 *           still get their reports.
 * @tc.type: FUNC
 */
HWTEST_F(AgentRegistrationTest, AnswersOkWhenAListenerIsUnregisteredThatWasNotRegistered, TestSize.Level1)
{
    const sptr<DisplayManagerAgentMock> listener = NewListener();
    EXPECT_EQ(Dms().UnregisterDisplayManagerAgent(listener, DISPLAY_EVENTS), DMError::DM_OK);

    EXPECT_CALL(DisplayAgent(), OnDisplayChange(_, DisplayChangeEvent::DISPLAY_VIRTUAL_PIXEL_RATIO_CHANGED))
        .Times(1);
    ChangeDensityOfDisplay();
}

// The listeners for the attributes of a display.
class AttributeListenerTest : public AgentRegistrationTest {};

/**
 * @tc.name: ReportsOnlyTheAttributesThatChangedToAListener
 * @tc.desc: A listener that a client registers for the density of a display gets the attributes
 *           that changed when the density changes. DMS names every attribute that changed, not
 *           only the ones that the listener asked for. After the first report of a display, the
 *           next one names only the attributes that changed since the report before it.
 * @tc.type: FUNC
 */
HWTEST_F(AttributeListenerTest, ReportsOnlyTheAttributesThatChangedToAListener, TestSize.Level1)
{
    const sptr<DisplayManagerAgentMock> listener = NewListener();
    EXPECT_CALL(*listener, OnDisplayAttributeChange(IsDisplayOf(0), _)).Times(AnyNumber());
    EXPECT_EQ(Dms().RegisterDisplayAttributeAgent({ "densityPixels" }, listener), DMError::DM_OK);

    // The first change makes DMS report the display to the listener.
    ChangeDensityOfDisplay();
    testing::Mock::VerifyAndClearExpectations(listener.GetRefPtr());

    EXPECT_CALL(*listener,
        OnDisplayAttributeChange(IsDisplayOf(0), ElementsAre("densityDPI", "densityPixels", "scaledDensity")))
        .Times(1);
    ChangeDensityOfDisplay();
}

/**
 * @tc.name: NamesEveryAttributeInTheFirstReportOfADisplay
 * @tc.desc: DMS finds the attributes that changed by comparing the display with what it reported
 *           before. Before the first report it has nothing to compare with, so the first report
 *           names every attribute, also the ones that did not change, such as the id of the
 *           display.
 * @tc.type: FUNC
 */
HWTEST_F(AttributeListenerTest, NamesEveryAttributeInTheFirstReportOfADisplay, TestSize.Level1)
{
    const sptr<DisplayManagerAgentMock> listener = NewListener();
    EXPECT_CALL(*listener, OnDisplayAttributeChange(IsDisplayOf(0), NamesAttribute("id"))).Times(1);
    EXPECT_EQ(Dms().RegisterDisplayAttributeAgent({ "densityPixels" }, listener), DMError::DM_OK);

    ChangeDensityOfDisplay();
}

/**
 * @tc.name: ReportsNothingToAListenerForAChangeThatItDidNotAskFor
 * @tc.desc: A listener gets a report only when one of the attributes that it asked for changes.
 *           A listener for the rotation of a display gets nothing when the density changes.
 * @tc.type: FUNC
 */
HWTEST_F(AttributeListenerTest, ReportsNothingToAListenerForAChangeThatItDidNotAskFor, TestSize.Level1)
{
    const sptr<DisplayManagerAgentMock> listener = NewListener();
    EXPECT_CALL(*listener, OnDisplayAttributeChange(_, _)).Times(0);
    EXPECT_EQ(Dms().RegisterDisplayAttributeAgent({ "rotation" }, listener), DMError::DM_OK);

    ChangeDensityOfDisplay();
}

/**
 * @tc.name: ReportsNothingToAListenerAfterItsAttributesAreUnregistered
 * @tc.desc: After a client unregisters the attributes of its listener, DMS reports no change to
 *           the listener.
 * @tc.type: FUNC
 */
HWTEST_F(AttributeListenerTest, ReportsNothingToAListenerAfterItsAttributesAreUnregistered, TestSize.Level1)
{
    const sptr<DisplayManagerAgentMock> listener = NewListener();
    Dms().RegisterDisplayAttributeAgent({ "densityPixels" }, listener);
    EXPECT_EQ(Dms().UnRegisterDisplayAttribute({ "densityPixels" }, listener), DMError::DM_OK);

    EXPECT_CALL(*listener, OnDisplayAttributeChange(_, _)).Times(0);
    ChangeDensityOfDisplay();
}

/**
 * @tc.name: AnswersAnErrorWhenNoAttributeIsNamed
 * @tc.desc: A client names the attributes that it wants to be told about. DMS answers an error
 *           when a client names none, for a registration and for the end of one.
 * @tc.type: FUNC
 */
HWTEST_F(AttributeListenerTest, AnswersAnErrorWhenNoAttributeIsNamed, TestSize.Level1)
{
    const sptr<DisplayManagerAgentMock> listener = NewListener();
    const std::vector<std::string> noAttributes;
    EXPECT_EQ(Dms().RegisterDisplayAttributeAgent(noAttributes, listener), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().UnRegisterDisplayAttribute(noAttributes, listener), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: KeepsTheAttributesThatWereNotUnregistered
 * @tc.desc: A client can end the registration of some of the attributes of its listener. DMS
 *           answers DM_OK also for attributes that the listener did not register, and it removes
 *           nothing then: the listener still gets the reports of the attributes that it did
 *           register.
 * @tc.type: FUNC
 */
HWTEST_F(AttributeListenerTest, KeepsTheAttributesThatWereNotUnregistered, TestSize.Level1)
{
    const sptr<DisplayManagerAgentMock> listener = NewListener();
    Dms().RegisterDisplayAttributeAgent({ "densityPixels", "rotation" }, listener);
    EXPECT_EQ(Dms().UnRegisterDisplayAttribute({ "rotation", "width" }, listener), DMError::DM_OK);

    EXPECT_CALL(*listener, OnDisplayAttributeChange(IsDisplayOf(0), NamesAttribute("densityPixels"))).Times(1);
    ChangeDensityOfDisplay();
}

/**
 * @tc.name: EndsTheRegistrationOfAttributesThroughTheOtherMethod
 * @tc.desc: A client can end the registration of the attributes of its listener with either
 *           method: UnregisterDisplayManagerAgent() ends every registration of the attributes of
 *           the listener, and DMS reports no change to it afterwards.
 * @tc.type: FUNC
 */
HWTEST_F(AttributeListenerTest, EndsTheRegistrationOfAttributesThroughTheOtherMethod, TestSize.Level1)
{
    const sptr<DisplayManagerAgentMock> listener = NewListener();
    Dms().RegisterDisplayAttributeAgent({ "densityPixels", "rotation" }, listener);
    EXPECT_EQ(Dms().UnregisterDisplayManagerAgent(listener, ATTRIBUTES), DMError::DM_OK);

    EXPECT_CALL(*listener, OnDisplayAttributeChange(_, _)).Times(0);
    ChangeDensityOfDisplay();
}

/**
 * @tc.name: ReportsNoAttributeToAListenerRegisteredWithTheOtherMethod
 * @tc.desc: RegisterDisplayManagerAgent() accepts the kind DISPLAY_ATTRIBUTE_CHANGED_LISTENER and
 *           answers that it registered the listener, but DMS reports the attributes of a display
 *           only to the listeners that RegisterDisplayAttributeAgent() registered. Such a listener
 *           gets nothing. UnregisterDisplayManagerAgent() answers DM_OK for it.
 * @tc.type: FUNC
 */
HWTEST_F(AttributeListenerTest, ReportsNoAttributeToAListenerRegisteredWithTheOtherMethod, TestSize.Level1)
{
    const sptr<DisplayManagerAgentMock> listener = NewListener();
    EXPECT_CALL(*listener, OnDisplayAttributeChange(_, _)).Times(0);
    EXPECT_EQ(Dms().RegisterDisplayManagerAgent(listener, ATTRIBUTES), DMError::DM_OK);
    ChangeDensityOfDisplay();

    EXPECT_EQ(Dms().UnregisterDisplayManagerAgent(listener, ATTRIBUTES), DMError::DM_OK);
}

// The object of a client that DMS watches to learn when the client is gone.
class ClientDeathListenerTest : public DmsHostTestBase {};

/**
 * @tc.name: AnswersFalseWhenTheClientGivesNoObject
 * @tc.desc: A client that registers no object gets "false", and nothing is registered.
 * @tc.type: FUNC
 */
HWTEST_F(ClientDeathListenerTest, AnswersFalseWhenTheClientGivesNoObject, TestSize.Level1)
{
    const sptr<IRemoteObject> noObject;
    EXPECT_FALSE(Dms().RegisterClientDeathListener(noObject));
}

/**
 * @tc.name: RegistersTheObjectOfAClient
 * @tc.desc: DMS accepts the object of a client that registers one: it answers "true".
 * @tc.type: FUNC
 */
HWTEST_F(ClientDeathListenerTest, RegistersTheObjectOfAClient, TestSize.Level1)
{
    const sptr<IRemoteObject> object = new IPCObjectStub(u"dms_host_test.client");
    EXPECT_TRUE(Dms().RegisterClientDeathListener(object));

    // The client ends. DMS keeps the object until it hears of the end, so the test reports it;
    // otherwise the object lives on in the process and beyond the test.
    object->NotifyRemoteDied();
}

/**
 * @tc.name: AnswersTrueForASystemAbility
 * @tc.desc: A system ability that registers an object gets "true" too.
 * @tc.type: FUNC
 */
HWTEST_F(ClientDeathListenerTest, AnswersTrueForASystemAbility, TestSize.Level1)
{
    const CallerScope systemAbility(CallerKind::NATIVE_PROCESS);
    const sptr<IRemoteObject> object = new IPCObjectStub(u"dms_host_test.system_ability");
    EXPECT_TRUE(Dms().RegisterClientDeathListener(object));
}

// The change of the user of the device.
class SwitchUserTest : public DmsHostTestBase {
protected:
    // What DMS told the window manager service about the screens of a user, as
    // "NotifyWMSConnected:<userId>:<screenId>:<coldStart>".
    std::vector<std::string> ReportsToTheWindowManager() const
    {
        return DmsHostTest::WmsStub::Instance().Calls("NotifyWMSConnected");
    }
};

/**
 * @tc.name: TellsTheWindowManagerThatTheScreensAreConnectedForTheNewUser
 * @tc.desc: When the SceneBoard of another user tells DMS that the user changed, DMS tells the
 *           window manager service that the screens are connected for that user. The report is
 *           not a cold start: the window manager service was already running.
 * @tc.type: FUNC
 */
HWTEST_F(SwitchUserTest, TellsTheWindowManagerThatTheScreensAreConnectedForTheNewUser, TestSize.Level1)
{
    // The report that DMS made when the SceneBoard of the current user registered its client.
    const std::vector<std::string> before = ReportsToTheWindowManager();
    ASSERT_EQ(before.size(), 1u);

    const CallerScope sceneBoardOfTheOtherUser(CallerKind::SYSTEM_APP_OF_ANOTHER_USER);
    Dms().SwitchUser();
    RunPendingTasks();

    const std::vector<std::string> after = ReportsToTheWindowManager();
    ASSERT_EQ(after.size(), 2u);
    EXPECT_EQ(after.back(), "NotifyWMSConnected:101:0:0");
}

/**
 * @tc.name: DoesNothingWhenTheCurrentUserTellsItThatTheUserChanged
 * @tc.desc: The user did not change when the SceneBoard of the current user tells DMS that it
 *           did. DMS tells the window manager service nothing.
 * @tc.type: FUNC
 */
HWTEST_F(SwitchUserTest, DoesNothingWhenTheCurrentUserTellsItThatTheUserChanged, TestSize.Level1)
{
    Dms().SwitchUser();
    RunPendingTasks();

    EXPECT_EQ(ReportsToTheWindowManager().size(), 1u);
}

/**
 * @tc.name: IgnoresAClientThatIsNotASystemApplication
 * @tc.desc: Only a system application can tell DMS that the user changed. DMS tells the window
 *           manager service nothing for another client.
 * @tc.type: FUNC
 */
HWTEST_F(SwitchUserTest, IgnoresAClientThatIsNotASystemApplication, TestSize.Level1)
{
    const CallerScope nonSystemApp(CallerKind::NON_SYSTEM_APP);
    Dms().SwitchUser();
    RunPendingTasks();

    EXPECT_EQ(ReportsToTheWindowManager().size(), 1u);
}
} // namespace OHOS::Rosen
