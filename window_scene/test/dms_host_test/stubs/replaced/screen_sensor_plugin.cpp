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
 * Host implementation of the product unit "window_scene/screen_session_manager/src/
 * screen_sensor_plugin.cpp". The declarations come from the product header.
 *
 * The product unit loads libmotion_agent.z.so with dlopen() and forwards the subscribe calls to
 * it. The library does not exist on the host. Here the callbacks stay in DmsHostTest::
 * MotionPluginStub, and the test reports a motion event with MotionPluginStub::PostMotionEvent().
 */

#include "screen_sensor_plugin.h"

#include <algorithm>
#include <utility>

#include "replaced_stubs.h"

namespace OHOS {
namespace Rosen {
namespace {
DmsHostTest::MotionPluginStub& Plugin()
{
    return DmsHostTest::MotionPluginStub::Instance();
}
} // namespace

bool LoadMotionSensor(void)
{
    // The device loads libmotion_agent.z.so here and retries with a sleep while the library is
    // not there yet. A library that is loaded stays loaded.
    if (Plugin().loaded_) {
        return true;
    }
    Plugin().loaded_ = Plugin().available;
    return Plugin().loaded_;
}

void UnloadMotionSensor(void)
{
    Plugin().loaded_ = false;
    // The callbacks belong to the library that is unloaded.
    Plugin().subscribers_.clear();
}

bool SubscribeCallback(int32_t motionType, OnMotionChangedPtr callback)
{
    if (callback == nullptr) {
        return false;
    }
    if (!Plugin().loaded_ || !Plugin().subscribeResult) {
        return false;
    }
    Plugin().subscribers_.emplace(motionType, callback);
    return true;
}

bool UnsubscribeCallback(int32_t motionType, OnMotionChangedPtr callback)
{
    if (!Plugin().loaded_ || !Plugin().unsubscribeResult) {
        return false;
    }
    auto& subscribers = Plugin().subscribers_;
    bool found = false;
    for (auto it = subscribers.begin(); it != subscribers.end();) {
        if (it->first == motionType && it->second == callback) {
            it = subscribers.erase(it);
            found = true;
        } else {
            ++it;
        }
    }
    return found;
}
} // namespace Rosen
} // namespace OHOS

namespace OHOS::DmsHostTest {
MotionPluginStub& MotionPluginStub::Instance()
{
    // Never destroyed: the product code may call the plugin while its static objects are
    // destroyed, after main() has returned.
    static MotionPluginStub* instance = new MotionPluginStub();
    return *instance;
}

void MotionPluginStub::Reset()
{
    available = true;
    loaded_ = false;
    subscribeResult = true;
    unsubscribeResult = true;
    subscribers_.clear();
}

void MotionPluginStub::PostMotionEvent(int32_t motionType, const Rosen::MotionSensorEvent& event)
{
    // A copy of the callbacks: a callback may unsubscribe itself, which changes the container.
    std::vector<Rosen::OnMotionChangedPtr> callbacks;
    for (const auto& subscriber : subscribers_) {
        if (subscriber.first == motionType) {
            callbacks.push_back(subscriber.second);
        }
    }
    for (Rosen::OnMotionChangedPtr callback : callbacks) {
        callback(event);
    }
}

void MotionPluginStub::PostMotionStatus(int32_t motionType, int32_t status)
{
    Rosen::MotionSensorEvent event;
    event.type = motionType;
    event.status = status;
    PostMotionEvent(motionType, event);
}

size_t MotionPluginStub::SubscriberCount(int32_t motionType) const
{
    return static_cast<size_t>(std::count_if(subscribers_.begin(), subscribers_.end(),
        [motionType](const auto& subscriber) { return subscriber.first == motionType; }));
}
} // namespace OHOS::DmsHostTest
