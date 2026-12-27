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
 * The functions of Parcel that write and read buffers, strings, parcelables and objects. They are
 * the definitions of the members that "parcel.h" declares, so that the header of the class stays
 * short. "parcel.h" includes this file: do not include it on its own.
 */

#ifndef DMS_HOST_TEST_STUBS_PARCEL_CONTENT_H
#define DMS_HOST_TEST_STUBS_PARCEL_CONTENT_H

#include "parcel.h"

namespace OHOS {


inline bool Parcel::WriteBuffer(const void* data, size_t size)
{
    if (data == nullptr && size != 0) {
        error_ = true;
        return false;
    }
    WriteInt32(static_cast<int32_t>(size));
    Append(data, size);
    return true;
}


inline bool Parcel::WriteBufferAddTerminator(const void* data, size_t size, size_t typeSize)
{
    if (!WriteBuffer(data, size)) {
        return false;
    }
    std::vector<uint8_t> terminator(typeSize, 0);
    Append(terminator.data(), typeSize);
    return true;
}


inline const uint8_t* Parcel::ReadBuffer(size_t size)
{
    return ReadBuffer(size, true);
}


inline const uint8_t* Parcel::ReadBuffer(size_t size, bool isValidate)
{
    int32_t length = ReadInt32();
    if (error_ || length < 0 || static_cast<size_t>(length) < size ||
        static_cast<size_t>(length) > GetReadableBytes()) {
        error_ = true;
        return nullptr;
    }
    const uint8_t* current = data_.data() + readPos_;
    readPos_ += static_cast<size_t>(length);
    if (isValidate && length == 0) {
        return nullptr;
    }
    return current;
}


inline bool Parcel::WriteUnpadBuffer(const void* data, size_t size)
{
    if (data == nullptr && size != 0) {
        error_ = true;
        return false;
    }
    Append(data, size);
    return true;
}


inline const uint8_t* Parcel::ReadUnpadBuffer(size_t size)
{
    if (size > GetReadableBytes()) {
        error_ = true;
        return nullptr;
    }
    const uint8_t* current = data_.data() + readPos_;
    readPos_ += size;
    return current;
}


inline bool Parcel::WriteCString(const char* value)
{
    if (value == nullptr) {
        return WriteInt32(-1);
    }
    size_t length = strlen(value) + 1;
    WriteInt32(static_cast<int32_t>(length));
    Append(value, length);
    return true;
}


inline const char* Parcel::ReadCString()
{
    int32_t length = ReadInt32();
    if (error_ || length <= 0 || static_cast<size_t>(length) > GetReadableBytes()) {
        error_ = true;
        return nullptr;
    }
    const char* current = reinterpret_cast<const char*>(data_.data() + readPos_);
    readPos_ += static_cast<size_t>(length);
    return current;
}


inline bool Parcel::WriteString(const std::string& value)
{
    return WriteString8WithLength(value.c_str(), value.size());
}


inline bool Parcel::WriteString8WithLength(const char* value, size_t len)
{
    WriteInt32(static_cast<int32_t>(len));
    Append(value, len);
    return true;
}


inline const std::string Parcel::ReadString()
{
    std::string value;
    ReadString(value);
    return value;
}


inline bool Parcel::ReadString(std::string& value)
{
    int32_t length = ReadInt32();
    if (error_ || length < 0 || static_cast<size_t>(length) > GetReadableBytes()) {
        error_ = true;
        return false;
    }
    value.assign(reinterpret_cast<const char*>(data_.data() + readPos_), static_cast<size_t>(length));
    readPos_ += static_cast<size_t>(length);
    return true;
}


inline bool Parcel::WriteString16(const std::u16string& value)
{
    return WriteString16WithLength(value.c_str(), value.size());
}


inline bool Parcel::WriteString16WithLength(const char16_t* value, size_t len)
{
    WriteInt32(static_cast<int32_t>(len));
    Append(value, len * sizeof(char16_t));
    return true;
}


inline const std::u16string Parcel::ReadString16()
{
    std::u16string value;
    ReadString16(value);
    return value;
}


inline bool Parcel::ReadString16(std::u16string& value)
{
    int32_t length = ReadInt32();
    if (error_ || length < 0 || static_cast<size_t>(length) * sizeof(char16_t) > GetReadableBytes()) {
        error_ = true;
        return false;
    }
    value.assign(reinterpret_cast<const char16_t*>(data_.data() + readPos_), static_cast<size_t>(length));
    readPos_ += static_cast<size_t>(length) * sizeof(char16_t);
    return true;
}


inline bool Parcel::WriteParcelable(const Parcelable* object)
{
    if (object == nullptr) {
        return WriteInt32(0);
    }
    WriteInt32(1);
    return object->Marshalling(*this);
}


inline bool Parcel::WriteStrongParcelable(const sptr<Parcelable>& object)
{
    return WriteParcelable(object.GetRefPtr());
}


template <typename T>
inline bool Parcel::WriteParcelable(const std::vector<sptr<T>>& objects)
{
    WriteInt32(static_cast<int32_t>(objects.size()));
    for (const auto& object : objects) {
        if (!WriteParcelable(object.GetRefPtr())) {
            return false;
        }
    }
    return true;
}


template <typename T>
inline T* Parcel::ReadParcelable()
{
    int32_t size = ReadInt32();
    if (error_ || size == 0) {
        return nullptr;
    }
    return T::Unmarshalling(*this);
}


template <typename T>
inline sptr<T> Parcel::ReadStrongParcelable()
{
    return sptr<T>(ReadParcelable<T>());
}


template <typename T>
inline bool Parcel::ReadParcelable(std::vector<sptr<T>>* objects)
{
    if (objects == nullptr) {
        return false;
    }
    int32_t size = ReadInt32();
    if (error_ || size < 0 || static_cast<size_t>(size) > GetReadableBytes()) {
        error_ = true;
        return false;
    }
    objects->clear();
    for (int32_t i = 0; i < size; i++) {
        sptr<T> object = ReadStrongParcelable<T>();
        if (object == nullptr) {
            return false;
        }
        objects->push_back(object);
    }
    return true;
}


template <typename T>
inline bool Parcel::WriteObject(const sptr<T>& object)
{
    if (object == nullptr) {
        return T::Marshalling(*this, object);
    }
    return WriteRemoteObject(object.GetRefPtr());
}


template <typename T>
inline sptr<T> Parcel::ReadObject()
{
    return sptr<T>(T::Unmarshalling(*this));
}

} // namespace OHOS

#endif // DMS_HOST_TEST_STUBS_PARCEL_CONTENT_H
