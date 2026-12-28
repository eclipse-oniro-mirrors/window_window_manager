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
 * Host-side replacement for bundle_framework "element_name.h".
 * Only the members that the host build uses.
 */

#ifndef DMS_HOST_TEST_STUBS_ELEMENT_NAME_H
#define DMS_HOST_TEST_STUBS_ELEMENT_NAME_H

#include <string>

namespace OHOS {
namespace AppExecFwk {
class ElementName {
public:
    ElementName() = default;
    ElementName(const std::string& bundle, const std::string& ability)
        : bundleName_(bundle), abilityName_(ability)
    {
    }
    ~ElementName() = default;

    void SetBundleName(const std::string& bundleName)
    {
        bundleName_ = bundleName;
    }

    void SetAbilityName(const std::string& abilityName)
    {
        abilityName_ = abilityName;
    }

    const std::string& GetBundleName() const
    {
        return bundleName_;
    }

    const std::string& GetAbilityName() const
    {
        return abilityName_;
    }

    bool operator==(const ElementName& other) const
    {
        return bundleName_ == other.bundleName_ && abilityName_ == other.abilityName_;
    }

private:
    std::string bundleName_;
    std::string abilityName_;
};
} // namespace AppExecFwk
} // namespace OHOS

#endif // DMS_HOST_TEST_STUBS_ELEMENT_NAME_H
