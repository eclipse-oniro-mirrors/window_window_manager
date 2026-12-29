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
 * Host-side replacement for ability_base "want.h".
 * Only the members that the host build uses.
 */

#ifndef DMS_HOST_TEST_STUBS_WANT_H
#define DMS_HOST_TEST_STUBS_WANT_H

#include <map>
#include <string>

#include "element_name.h"
#include "parcel.h"

namespace OHOS {
namespace AAFwk {
class WantParams {
public:
    WantParams() = default;
    ~WantParams() = default;

    // Only string parameters are kept, which is the type that the product code sets.
    void SetParam(const std::string& key, const std::string& value)
    {
        strings_[key] = value;
    }

    std::string GetStringParam(const std::string& key) const
    {
        auto it = strings_.find(key);
        return it != strings_.end() ? it->second : "";
    }

    void SetParam(const std::string& key, int value)
    {
        integers_[key] = value;
    }

    // Returns false when the key is not set.
    bool GetIntParam(const std::string& key, int& value) const
    {
        auto it = integers_.find(key);
        if (it == integers_.end()) {
            return false;
        }
        value = it->second;
        return true;
    }

private:
    std::map<std::string, std::string> strings_;
    std::map<std::string, int> integers_;
};

class Want : public Parcelable {
public:
    Want() = default;
    ~Want() = default;
    Want(const Want&) = default;
    Want(Want&&) = default;
    Want& operator=(const Want&) = default;
    Want& operator=(Want&&) = default;

    void SetElementName(const std::string& bundleName, const std::string& abilityName)
    {
        element_ = AppExecFwk::ElementName(bundleName, abilityName);
    }

    const AppExecFwk::ElementName& GetElement() const
    {
        return element_;
    }

    void SetParam(const std::string& key, const std::string& value)
    {
        params_.SetParam(key, value);
    }

    std::string GetStringParam(const std::string& key) const
    {
        return params_.GetStringParam(key);
    }

    void SetAction(const std::string& action)
    {
        action_ = action;
    }

    std::string GetAction() const
    {
        return action_;
    }

    void SetParam(const std::string& key, int value)
    {
        params_.SetParam(key, value);
    }

    int GetIntParam(const std::string& key, int defaultValue) const
    {
        int value = defaultValue;
        params_.GetIntParam(key, value);
        return value;
    }

    const WantParams& GetParams() const
    {
        return params_;
    }

    bool Marshalling(Parcel& parcel) const override
    {
        (void)parcel;
        return true;
    }

private:
    AppExecFwk::ElementName element_;
    WantParams params_;
    std::string action_;
};
} // namespace AAFwk
} // namespace OHOS

#endif // DMS_HOST_TEST_STUBS_WANT_H
