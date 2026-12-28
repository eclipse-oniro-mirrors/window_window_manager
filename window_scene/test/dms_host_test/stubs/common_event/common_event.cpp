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

// Host-side implementation of the common event replacements.

#include "common_event_manager.h"

#include <algorithm>

#include "common_event_stub.h"
#include "fake_task_queue.h"

namespace OHOS::DmsHostTest {
namespace {
// The queue that delivers the events to the subscribers.
FakeTaskQueue& DeliverQueue()
{
    // Never destroyed: the product code may post while its static objects are destroyed, after
    // main() has returned.
    static FakeTaskQueue* queue = new FakeTaskQueue("CommonEventService");
    return *queue;
}
} // namespace

CommonEventStub& CommonEventStub::Instance()
{
    // The product code may use the stub while its static objects are destroyed, after main() has
    // returned. The stub must still exist then.
    static CommonEventStub* instance = new CommonEventStub();
    return *instance;
}

void CommonEventStub::Reset()
{
    publishResult = true;
    subscribeResult = true;
    unsubscribeResult = true;
    published.clear();
    subscriptions.clear();
    subscribers_.clear();
}

void CommonEventStub::PostEvent(const EventFwk::Want& want, int32_t code, const std::string& data)
{
    const std::string action = want.GetAction();
    // A subscriber may unsubscribe while it handles the event. Iterate over a copy of the list.
    std::vector<std::shared_ptr<EventFwk::CommonEventSubscriber>> subscribers = subscribers_;
    DeliverQueue().Post(
        [subscribers, action, want, code, data]() {
            for (const auto& subscriber : subscribers) {
                const auto& events = subscriber->GetSubscribeInfo().GetMatchingSkills().GetEvents();
                if (std::find(events.begin(), events.end(), action) != events.end()) {
                    subscriber->OnReceiveEvent(EventFwk::CommonEventData(want, code, data));
                }
            }
        },
        "PostEvent:" + action, 0);
}

bool CommonEventStub::AddSubscriber(const std::shared_ptr<EventFwk::CommonEventSubscriber>& subscriber)
{
    if (!subscribeResult || subscriber == nullptr) {
        return false;
    }
    for (const auto& event : subscriber->GetSubscribeInfo().GetMatchingSkills().GetEvents()) {
        subscriptions.push_back(event);
    }
    subscribers_.push_back(subscriber);
    return true;
}

bool CommonEventStub::RemoveSubscriber(const std::shared_ptr<EventFwk::CommonEventSubscriber>& subscriber)
{
    if (!unsubscribeResult) {
        return false;
    }
    subscribers_.erase(std::remove(subscribers_.begin(), subscribers_.end(), subscriber), subscribers_.end());
    return true;
}

size_t CommonEventStub::CountPublished(const std::string& action) const
{
    return static_cast<size_t>(std::count_if(published.begin(), published.end(),
        [&action](const PublishedEvent& event) { return event.action == action; }));
}
} // namespace OHOS::DmsHostTest

namespace OHOS {
namespace EventFwk {
bool CommonEventManager::PublishCommonEvent(const CommonEventData& data, const CommonEventPublishInfo& publishInfo,
    const sptr<IRemoteObject>& commonEventListener)
{
    (void)publishInfo;
    (void)commonEventListener;
    DmsHostTest::CommonEventStub& stub = DmsHostTest::CommonEventStub::Instance();
    if (!stub.publishResult) {
        return false;
    }
    stub.published.push_back({ data.GetWant().GetAction(), data.GetCode(), data.GetData() });
    return true;
}

bool CommonEventManager::SubscribeCommonEvent(const std::shared_ptr<CommonEventSubscriber>& subscriber)
{
    return DmsHostTest::CommonEventStub::Instance().AddSubscriber(subscriber);
}

bool CommonEventManager::UnSubscribeCommonEvent(const std::shared_ptr<CommonEventSubscriber>& subscriber)
{
    return DmsHostTest::CommonEventStub::Instance().RemoveSubscriber(subscriber);
}
} // namespace EventFwk
} // namespace OHOS
