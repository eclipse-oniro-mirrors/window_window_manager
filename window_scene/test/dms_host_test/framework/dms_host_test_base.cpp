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

#include "dms_host_test_base.h"

#include <cstdio>
#include <cstdlib>

#include "bundle_framework/bundle_stub.h"
#include "dms_listener_mocks.h"
#include "fake_queue/fake_task_queue.h"
#include "graphic_2d/rs_stub.h"
#include "ipc_object_stub.h"
#include "rs_screen_capability.h"
#include "samgr/samgr_stub.h"
#include "screen_manager/rs_screen_mode_info.h"
#include "stub_reset.h"
#include "system_ability.h"
#include "system_ability_definition.h"
#include "wms/wms_stub.h"

namespace OHOS::Rosen {
// The constructor of the product class is protected: on a device the product code creates the
// instance itself when its library is loaded. The host test creates it through this subclass and
// changes nothing else.
class ScreenSessionManagerForTest : public ScreenSessionManager {
public:
    ScreenSessionManagerForTest() = default;
    ~ScreenSessionManagerForTest() override = default;

    // The product class keeps this answer for its subclasses. DMS behaves differently for a PC
    // when a screen connects, so a test needs to know which one it has.
    bool IsPcDevice() const
    {
        return GetPcStatus();
    }

    // Puts the flag back that says whether the device is a PC. The flag belongs to the process,
    // see DmsHostTestBase::StartDms().
    void SetPcStatusOfTheProcess(bool isPc);
};

// ScreenSessionManager::SetPcStatus() is private, and the host test must call it. The usual access
// checking does not apply to the names of an explicit instantiation, so the explicit instantiation
// below stores the pointer of the private member in a slot. This needs neither a change of the
// product class nor a macro that makes every member public.
struct SetPcStatusTag {
    using Type = void (ScreenSessionManager::*)(bool);
};

template <typename Tag>
struct MemberSlot {
    static typename Tag::Type member;
};

template <typename Tag>
typename Tag::Type MemberSlot<Tag>::member = nullptr;

template <typename Tag, typename Tag::Type Member>
struct FillMemberSlot {
    struct Filler {
        Filler()
        {
            MemberSlot<Tag>::member = Member;
        }
    };
    static inline Filler filler{};
};

template struct FillMemberSlot<SetPcStatusTag, &ScreenSessionManager::SetPcStatus>;

void ScreenSessionManagerForTest::SetPcStatusOfTheProcess(bool isPc)
{
    // The flag belongs to the process; any instance of the product class can set it. This instance
    // is the new one, because GetInstance() answers the instance of the test before this one until
    // the base makes the new one the instance.
    (this->*MemberSlot<SetPcStatusTag>::member)(isPc);
}
} // namespace OHOS::Rosen

namespace OHOS::DmsHostTest {
namespace {
// Calls action for every kind of event but the attributes of a display. An agent of the attributes
// of a display is registered with RegisterDisplayAttributeAgent(), and UnregisterDisplayManagerAgent()
// looks for it there only: a registration through RegisterDisplayManagerAgent() could not be undone.
template <typename Action>
void ForEachGenericAgentType(Action action)
{
    using Rosen::DisplayManagerAgentType;
    const uint32_t maxType = static_cast<uint32_t>(DisplayManagerAgentType::DISPLAY_MANAGER_MAX_AGENT_TYPE);
    for (uint32_t type = 0; type < maxType; ++type) {
        const auto agentType = static_cast<DisplayManagerAgentType>(type);
        if (agentType != DisplayManagerAgentType::DISPLAY_ATTRIBUTE_CHANGED_LISTENER) {
            action(agentType);
        }
    }
}
} // namespace

DmsHostTestBase::DmsHostTestBase()
    : client_(new Rosen::ScreenSessionManagerClientMock()), agent_(new Rosen::DisplayManagerAgentMock())
{
}

DmsHostTestBase::~DmsHostTestBase() = default;

void DmsHostTestBase::SetUp()
{
    ResetStubs();
    ConfigureDms();
    StartDms();
    if (HasBuiltInScreen()) {
        ConnectScreen(0);
    }
}

void DmsHostTestBase::TearDown()
{
    // The expectations are verified while DMS still exists, so that a report of DMS that comes
    // late is a failure of the test that expected it.
    testing::Mock::VerifyAndClearExpectations(client_.GetRefPtr());
    testing::Mock::VerifyAndClearExpectations(agent_.GetRefPtr());
    StopDms();
    // Drop what DMS holds of the listeners only now: a report that DMS makes while it stops goes
    // to an object that still exists.
    client_ = nullptr;
    // The adapter of DMS keeps one reference to the agent after it unregisters: it records in a map
    // whether an agent is a system application, and nothing removes the agent from that map. The
    // agent is therefore never deleted. Its expectations are verified above, and the leak is
    // allowed here, so that gmock does not report it when the process exits.
    testing::Mock::AllowLeak(agent_.GetRefPtr());
    agent_ = nullptr;
}

void DmsHostTestBase::StartDms(bool registerListeners)
{
    StopDms();

    // The services that DMS asks for are up, as they are on a device that has finished booting:
    // the bundle manager, which answers the questions of DMS about bundles, and the window manager
    // service, whose object is the token that DMS shows when it reads the settings.
    SamgrStub::Instance().Register(BUNDLE_MGR_SERVICE_SYS_ABILITY_ID, BundleStub::Instance().Service());
    SamgrStub::Instance().Register(WINDOW_MANAGER_SERVICE_ID,
        new OHOS::IPCObjectStub(u"dms_host_test.window_manager_service"));

    // The constructor of the product class is protected, because on a device the product code
    // creates the instance itself when its library is loaded. This is the one reference through
    // which the base owns the instance, see StopDms().
    dms_ = new Rosen::ScreenSessionManagerForTest();
    // The flag that says whether the device is a PC belongs to the process. DMS sets it when it
    // starts and the product configuration says PC, and nothing sets it back. A test of a PC would
    // turn every test that follows in the process into a test of a PC. So the flag starts as it
    // does in a fresh process before DMS starts and applies the configuration.
    static_cast<Rosen::ScreenSessionManagerForTest*>(dms_.GetRefPtr())->SetPcStatusOfTheProcess(false);
    // GetInstance() answers the new instance from now on.
    Rosen::ScreenSessionManager::singleton_ = dms_.GetRefPtr();

    // What the product code does when its library is loaded, and what samgr does then: it calls
    // OnStart() on the ability.
    SystemAbility::MakeAndRegisterAbility(dms_.GetRefPtr());
    SamgrStub::Instance().StartAbilities();
    RunPendingTasks();

    if (!registerListeners) {
        return;
    }
    // What the SceneBoard and the display manager clients do when they find DMS.
    dms_->SetClient(client_);
    ForEachGenericAgentType([this](Rosen::DisplayManagerAgentType type) {
        dms_->RegisterDisplayManagerAgent(agent_, type);
    });
    listenersRegistered_ = true;
    RunPendingTasks();
}

void DmsHostTestBase::StopDms()
{
    if (dms_ == nullptr) {
        return;
    }
    if (listenersRegistered_) {
        // What a display manager client does before it goes away: it unregisters its agent. The
        // adapter of DMS, which keeps the agents of the clients, lives longer than the instance of
        // DMS: without this, it would keep the agent of this test.
        ForEachGenericAgentType([this](Rosen::DisplayManagerAgentType type) {
            dms_->UnregisterDisplayManagerAgent(agent_, type);
        });
        listenersRegistered_ = false;
    }
    // What samgr does when it stops the ability.
    SamgrStub::Instance().StopAbilities();
    // Forgets the ability, which drops the reference that samgr kept on the object that DMS
    // published in OnStart().
    SamgrStub::Instance().Reset();
    // OnStart() takes one more reference on the instance, which nothing releases: a device never
    // destroys DMS. The base releases it, so that the instance can be destroyed. The reference is
    // released only when the instance has more than the one of the base: were the product code to
    // stop taking it, the instance would be destroyed here, while the base still uses it below.
    if (dms_->GetSptrRefCount() > 1) {
        dms_->DecStrongRef(nullptr);
    }

    // Only the reference of the base may be left. A test must not keep a reference to DMS or to
    // an object of it, because the instance is destroyed here.
    if (dms_->GetSptrRefCount() != 1) {
        ADD_FAILURE() << "DMS is referenced " << dms_->GetSptrRefCount()
                      << " times after the test, expected once: the test or the product code keeps a reference to"
                         " the service or to an object of it.";
    }
    Rosen::ScreenSessionManager::singleton_ = nullptr;
    // The last reference goes: the instance is destroyed through the destructor of the product
    // class.
    dms_ = nullptr;
    // DMS leaves tasks behind when it stops, such as a delayed task that it posted. They belong to
    // the instance that is gone: discard them here, so that nothing of this test runs in the next.
    FakeTaskScheduler::Instance().ClearAll();
}

Rosen::IScreenSessionManager& DmsHostTestBase::Dms() const
{
    if (dms_ == nullptr) {
        // The test would go on with a null reference, which gives no message.
        fprintf(stderr, "DMS is not running: the test stopped it with StopDms() and did not start it again.\n");
        std::abort();
    }
    return *dms_;
}

bool DmsHostTestBase::IsPcDevice() const
{
    return static_cast<const Rosen::ScreenSessionManagerForTest&>(*dms_).IsPcDevice();
}

void DmsHostTestBase::DescribeScreen(Rosen::ScreenId screenId)
{
    DescribeScreen(screenId, ScreenDescription());
}

void DmsHostTestBase::DescribeScreen(Rosen::ScreenId screenId, const ScreenDescription& description)
{
    DmsHostTest::RsStub& rs = DmsHostTest::RsStub::Instance();
    std::vector<Rosen::RSScreenModeInfo> modes;
    for (size_t i = 0; i < description.refreshRates.size(); ++i) {
        modes.push_back(Rosen::RSScreenModeInfo(description.width, description.height, description.refreshRates[i],
            static_cast<int32_t>(i)));
    }
    Rosen::RSScreenCapability capability;
    capability.SetPhyWidth(static_cast<uint32_t>(description.width));
    capability.SetPhyHeight(static_cast<uint32_t>(description.height));
    rs.capabilities[screenId] = capability;
    rs.supportedModes[screenId] = modes;
    for (const auto& mode : modes) {
        if (mode.GetScreenRefreshRate() == description.activeRefreshRate) {
            rs.activeModes[screenId] = mode;
        }
    }
}

void DmsHostTestBase::RunPendingTasks()
{
    FakeTaskScheduler::Instance().RunPendingTasks();
}

void DmsHostTestBase::ReportScreenSwitching(bool isSwitching)
{
    const ScreenSwitchingNotifyCallback& callback = RsStub::Instance().screenSwitchingNotifyCallback;
    if (callback) {
        callback(isSwitching);
    }
}

void DmsHostTestBase::AdvanceTime(int64_t ms)
{
    FakeTaskScheduler::Instance().AdvanceTime(ms);
}

int64_t DmsHostTestBase::NowMs() const
{
    return FakeTaskScheduler::Instance().NowMs();
}

void DmsHostTestBase::ConnectScreen(Rosen::ScreenId screenId)
{
    TriggerScreenChange(screenId, Rosen::ScreenEvent::CONNECTED, Rosen::ScreenChangeReason::DEFAULT);
    RunPendingTasks();
}

void DmsHostTestBase::DisconnectScreen(Rosen::ScreenId screenId)
{
    TriggerScreenChange(screenId, Rosen::ScreenEvent::DISCONNECTED, Rosen::ScreenChangeReason::DEFAULT);
    RunPendingTasks();
}

void DmsHostTestBase::TriggerScreenChange(Rosen::ScreenId screenId, Rosen::ScreenEvent event,
    Rosen::ScreenChangeReason reason)
{
    RsStub::Instance().TriggerScreenChange(screenId, event, reason);
}

Rosen::ScreenSessionManagerClientMock& DmsHostTestBase::SceneBoardClient()
{
    return *client_;
}

Rosen::DisplayManagerAgentMock& DmsHostTestBase::DisplayAgent()
{
    return *agent_;
}
} // namespace OHOS::DmsHostTest
