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
 * State behind the common event replacements "common_event_*.h". This file does not exist on the
 * device.
 *
 * - The common event service does not run on the host. The events that the product code
 *   publishes are recorded, and nothing else receives them.
 * - A subscriber of the product code receives an event only when the test posts one with
 *   PostEvent. It receives it when the fake queues run their pending tasks, as some time after
 *   the post on the device.
 * - What the calls of the product code return comes from the fields below.
 */

#ifndef DMS_HOST_TEST_STUBS_COMMON_EVENT_STUB_H
#define DMS_HOST_TEST_STUBS_COMMON_EVENT_STUB_H

#include <cstdint>
#include <string>
#include <vector>

#include "common_event_data.h"
#include "common_event_subscriber.h"

namespace OHOS::DmsHostTest {

class CommonEventStub {
public:
    static CommonEventStub& Instance();

    // One event that the product code has published.
    struct PublishedEvent {
        std::string action;
        int32_t code = 0;
        std::string data;
    };

    // Clears the published events, the subscriptions and the results.
    void Reset();

    // Test entry: delivers a common event to the subscribers of the product code that are
    // subscribed to the action of the want.
    void PostEvent(const EventFwk::Want& want, int32_t code = 0, const std::string& data = "");

    // What the calls of the product code return.
    bool publishResult = true;
    bool subscribeResult = true;
    bool unsubscribeResult = true;

    // The events that the product code has published, in order.
    std::vector<PublishedEvent> published;

    // The actions to which the product code is subscribed, in the order of the subscriptions.
    std::vector<std::string> subscriptions;

    // How many published events have the action.
    size_t CountPublished(const std::string& action) const;

    // The behaviour of SubscribeCommonEvent and UnSubscribeCommonEvent.
    bool AddSubscriber(const std::shared_ptr<EventFwk::CommonEventSubscriber>& subscriber);
    bool RemoveSubscriber(const std::shared_ptr<EventFwk::CommonEventSubscriber>& subscriber);

private:
    CommonEventStub() = default;

    std::vector<std::shared_ptr<EventFwk::CommonEventSubscriber>> subscribers_;
};

} // namespace OHOS::DmsHostTest

#endif // DMS_HOST_TEST_STUBS_COMMON_EVENT_STUB_H
