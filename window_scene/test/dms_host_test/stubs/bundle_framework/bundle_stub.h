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
 * State behind the bundle manager replacement. This file does not exist on the device.
 *
 * The bundle manager service does not run on the host. What it reports about a bundle comes from
 * the fields below, which the test fills.
 */

#ifndef DMS_HOST_TEST_STUBS_BUNDLE_STUB_H
#define DMS_HOST_TEST_STUBS_BUNDLE_STUB_H

#include <map>
#include <string>

#include "bundle_mgr_interface.h"
#include "iremote_stub.h"

namespace OHOS::DmsHostTest {

class BundleStub {
public:
    static BundleStub& Instance();

    // Clears the bundles.
    void Reset();

    // Test entry: describes a bundle: its name, the uid of its application and the access token
    // of its application.
    struct Bundle {
        int32_t uid = 0;
        AppExecFwk::BundleInfo info;
    };
    void AddBundle(const std::string& bundleName, const Bundle& bundle);

    // Test entry: describes a process that is not an application, such as hdcd, by the token id
    // that the access token service gives it. GetNameForUid() reports the name for its uid.
    void SetProcessName(uint32_t tokenId, int32_t uid, const std::string& processName);

    // The object that the test registers as the bundle manager service.
    static sptr<IRemoteObject> Service();

private:
    BundleStub() = default;

    friend class BundleMgrService;

    // The information that the service reports for a bundle, or nullptr for an unknown bundle.
    static const AppExecFwk::BundleInfo* Find(const std::string& bundleName);

    std::map<std::string, Bundle> bundles_;
};

// The object behind the bundle manager service on the host. The test does not use it directly.
class BundleMgrService : public OHOS::IRemoteStub<OHOS::AppExecFwk::IBundleMgr> {
public:
    OHOS::ErrCode GetBundleInfoForSelf(int32_t flags, OHOS::AppExecFwk::BundleInfo& bundleInfo) override;
    bool GetBundleInfo(const std::string& bundleName, OHOS::AppExecFwk::BundleFlag flag,
        OHOS::AppExecFwk::BundleInfo& bundleInfo, int32_t userId) override;
    bool GetBundleInfo(const std::string& bundleName, int32_t flags, OHOS::AppExecFwk::BundleInfo& bundleInfo,
        int32_t userId) override;
    OHOS::ErrCode GetBundleInfoV9(const std::string& bundleName, int32_t flags,
        OHOS::AppExecFwk::BundleInfo& bundleInfo, int32_t userId) override;
    OHOS::ErrCode GetNameForUid(const int uid, std::string& name) override;
};

} // namespace OHOS::DmsHostTest

#endif // DMS_HOST_TEST_STUBS_BUNDLE_STUB_H
