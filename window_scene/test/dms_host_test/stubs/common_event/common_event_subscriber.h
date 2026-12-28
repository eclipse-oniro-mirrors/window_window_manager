/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for common_event_service "common_event_subscriber.h". Only the methods
 * that the host build uses. The common event service is replaced by CommonEventStub, see
 * "common_event_stub.h".
 */
#ifndef DMS_HOST_TEST_STUBS_COMMON_EVENT_COMMON_EVENT_SUBSCRIBER_H
#define DMS_HOST_TEST_STUBS_COMMON_EVENT_COMMON_EVENT_SUBSCRIBER_H

#include "common_event_data.h"
#include "common_event_subscribe_info.h"

namespace OHOS {
namespace EventFwk {
class CommonEventSubscriber {
public:
    CommonEventSubscriber() = default;
    explicit CommonEventSubscriber(const CommonEventSubscribeInfo& subscribeInfo) : subscribeInfo_(subscribeInfo) {}
    virtual ~CommonEventSubscriber() = default;

    virtual void OnReceiveEvent(const CommonEventData& data) = 0;

    const CommonEventSubscribeInfo& GetSubscribeInfo() const
    {
        return subscribeInfo_;
    }

private:
    CommonEventSubscribeInfo subscribeInfo_;
};
} // namespace EventFwk
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_COMMON_EVENT_COMMON_EVENT_SUBSCRIBER_H
