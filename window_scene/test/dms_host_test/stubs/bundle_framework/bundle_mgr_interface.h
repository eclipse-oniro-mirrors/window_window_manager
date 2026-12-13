/*
 * Copyright (c) 2026 Huawei Device Co., Ltd. Licensed under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the License. You may obtain a
 * copy of the License at  http://www.apache.org/licenses/LICENSE-2.0  Unless required by
 * applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See
 * the License for the specific language governing permissions and limitations under the License.
 */

/*
 * Host-side replacement for bundle_framework "bundle_mgr_interface.h". Only the methods that the
 * host build uses. The bundle manager service is replaced by BundleStub, see "bundle_stub.h".
 */
#ifndef DMS_HOST_TEST_STUBS_BUNDLE_FRAMEWORK_BUNDLE_MGR_INTERFACE_H
#define DMS_HOST_TEST_STUBS_BUNDLE_FRAMEWORK_BUNDLE_MGR_INTERFACE_H

#include "bundle_info.h"
#include "errors.h"
#include "iremote_broker.h"

namespace OHOS {
namespace AppExecFwk {
class IBundleMgr : public IRemoteBroker {
public:
    DECLARE_INTERFACE_DESCRIPTOR(u"ohos.bundleManager.BundleMgrService");

    virtual ErrCode GetBundleInfoForSelf(int32_t flags, BundleInfo& bundleInfo) = 0;
    virtual bool GetBundleInfo(const std::string& bundleName, const BundleFlag flag, BundleInfo& bundleInfo,
        int32_t userId = 0) = 0;
    virtual bool GetBundleInfo(const std::string& bundleName, int32_t flags, BundleInfo& bundleInfo,
        int32_t userId = 0) = 0;
    virtual ErrCode GetBundleInfoV9(const std::string& bundleName, int32_t flags, BundleInfo& bundleInfo,
        int32_t userId = 0) = 0;
    virtual ErrCode GetNameForUid(const int uid, std::string& name) = 0;
};
} // namespace AppExecFwk
} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_BUNDLE_FRAMEWORK_BUNDLE_MGR_INTERFACE_H
