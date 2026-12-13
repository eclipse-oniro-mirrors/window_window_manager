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

// Host-side implementation of the bundle manager replacement.

#include "bundle_mgr_interface.h"

#include "bundle_stub.h"

namespace OHOS::DmsHostTest {
BundleStub& BundleStub::Instance()
{
    // The product code may use the stub while its static objects are destroyed, after main() has
    // returned. The stub must still exist then.
    static BundleStub* instance = new BundleStub();
    return *instance;
}

void BundleStub::Reset()
{
    bundles_.clear();
}

void BundleStub::AddBundle(const std::string& bundleName, const Bundle& bundle)
{
    Bundle& entry = bundles_[bundleName];
    entry = bundle;
    entry.info.name = bundleName;
}

void BundleStub::SetProcessName(uint32_t tokenId, int32_t uid, const std::string& processName)
{
    // A process without a bundle has a BundleInfo that carries its name only.
    Bundle& entry = bundles_[processName];
    entry.uid = uid;
    entry.info.name = processName;
    entry.info.applicationInfo.accessTokenId = tokenId;
}

const AppExecFwk::BundleInfo* BundleStub::Find(const std::string& bundleName)
{
    auto it = Instance().bundles_.find(bundleName);
    return it != Instance().bundles_.end() ? &it->second.info : nullptr;
}

sptr<IRemoteObject> BundleStub::Service()
{
    // Never destroyed: the product code may hold the object while its static objects are
    // destroyed, after main() has returned.
    static sptr<IRemoteObject>* service = new sptr<IRemoteObject>(new BundleMgrService());
    return *service;
}

ErrCode BundleMgrService::GetBundleInfoForSelf(int32_t flags, AppExecFwk::BundleInfo& bundleInfo)
{
    (void)flags;
    // The host has no calling application to ask about.
    bundleInfo = AppExecFwk::BundleInfo();
    return ERR_NAME_NOT_FOUND;
}

bool BundleMgrService::GetBundleInfo(const std::string& bundleName, AppExecFwk::BundleFlag flag,
    AppExecFwk::BundleInfo& bundleInfo, int32_t userId)
{
    (void)flag;
    (void)userId;
    const AppExecFwk::BundleInfo* info = BundleStub::Find(bundleName);
    if (info == nullptr) {
        return false;
    }
    bundleInfo = *info;
    return true;
}

bool BundleMgrService::GetBundleInfo(const std::string& bundleName, int32_t flags,
    AppExecFwk::BundleInfo& bundleInfo, int32_t userId)
{
    return GetBundleInfo(bundleName, static_cast<AppExecFwk::BundleFlag>(flags), bundleInfo, userId);
}

ErrCode BundleMgrService::GetBundleInfoV9(const std::string& bundleName, int32_t flags,
    AppExecFwk::BundleInfo& bundleInfo, int32_t userId)
{
    return GetBundleInfo(bundleName, static_cast<AppExecFwk::BundleFlag>(flags), bundleInfo, userId) ?
        ERR_OK : ERR_NAME_NOT_FOUND;
}

ErrCode BundleMgrService::GetNameForUid(const int uid, std::string& name)
{
    for (const auto& entry : BundleStub::Instance().bundles_) {
        if (entry.second.uid == uid) {
            name = entry.first;
            return ERR_OK;
        }
    }
    return ERR_NAME_NOT_FOUND;
}
} // namespace OHOS::DmsHostTest
