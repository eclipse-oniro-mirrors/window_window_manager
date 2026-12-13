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
 * Host-side replacement for c_utils "parcel.h" and IPC "message_parcel.h".
 *
 * The data is kept in memory. Padding and alignment differ from the device implementation, but a
 * value written by one of these functions is read back consistently, and the markers that the
 * product code relies on (the int32 size in front of a Parcelable, for example) are the same.
 *
 * Remote objects are not flattened. WriteRemoteObject keeps the object in a list and
 * ReadRemoteObject returns it, so an object written into a parcel is received as the same object.
 */

#ifndef DMS_HOST_TEST_STUBS_PARCEL_H
#define DMS_HOST_TEST_STUBS_PARCEL_H

#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "nocopyable.h"
#include "refbase.h"

namespace OHOS {

class IRemoteObject;
class Parcel;

class Parcelable : public virtual RefBase {
public:
    enum BehaviorFlag {
        IPC = 0x01,
        RPC = 0x02,
        HOLD_OBJECT = 0x10,
    };

    Parcelable() = default;

    explicit Parcelable(bool asRemote) : asRemote_(asRemote) {}

    ~Parcelable() override = default;

    virtual bool Marshalling(Parcel& parcel) const = 0;

    void SetBehavior(uint32_t behavior)
    {
        behavior_ |= behavior;
    }

    uint32_t TestBehavior(uint32_t behavior) const
    {
        return behavior_ & behavior;
    }

    bool asRemote_ = false;

private:
    uint32_t behavior_ = 0;
};

class Parcel {
public:
    Parcel() = default;
    virtual ~Parcel() = default;

    Parcel(const Parcel&) = delete;
    Parcel& operator=(const Parcel&) = delete;

    bool SetDataSize(size_t dataSize)
    {
        if (dataSize > data_.size()) {
            return false;
        }
        dataSize_ = dataSize;
        if (readPos_ > dataSize_) {
            readPos_ = dataSize_;
        }
        return true;
    }

    size_t GetDataSize() const
    {
        return dataSize_;
    }

    uintptr_t GetData() const
    {
        return reinterpret_cast<uintptr_t>(data_.data());
    }

    size_t GetDataCapacity() const
    {
        return data_.size();
    }

    size_t GetWritableBytes() const
    {
        return SIZE_MAX - dataSize_;
    }

    size_t GetReadableBytes() const
    {
        return dataSize_ - readPos_;
    }

    size_t GetReadPosition() const
    {
        return readPos_;
    }

    size_t GetWritePosition() const
    {
        return dataSize_;
    }

    bool SetData(const uint8_t* data, size_t size)
    {
        if (data == nullptr && size != 0) {
            return false;
        }
        data_.assign(data, data + size);
        dataSize_ = size;
        readPos_ = 0;
        return true;
    }

    bool ParseFrom(uintptr_t data, size_t size)
    {
        if (data == 0) {
            return false;
        }
        return SetData(reinterpret_cast<const uint8_t*>(data), size);
    }

    void FlushBuffer()
    {
        data_.clear();
        dataSize_ = 0;
        readPos_ = 0;
        remoteObjects_.clear();
        remoteReadPos_ = 0;
        error_ = false;
    }

    void SkipBytes(size_t numberOfBytes)
    {
        if (numberOfBytes > GetReadableBytes()) {
            error_ = true;
            return;
        }
        readPos_ += numberOfBytes;
    }

    bool RewindRead(size_t numberOfBytes)
    {
        if (numberOfBytes > readPos_) {
            return false;
        }
        readPos_ -= numberOfBytes;
        return true;
    }

    bool RewindWrite(size_t numberOfBytes)
    {
        if (numberOfBytes > dataSize_) {
            return false;
        }
        dataSize_ -= numberOfBytes;
        return true;
    }

    bool CheckOffsets()
    {
        return true;
    }

    void SetError(bool error)
    {
        error_ = error;
    }

    bool GetError() const
    {
        return error_;
    }

#define DMS_HOST_TEST_PARCEL_POD(typeName, funcName)                          \
    bool Write##funcName(typeName value)                                      \
    {                                                                         \
        Append(&value, sizeof(value));                                        \
        return true;                                                          \
    }                                                                         \
    typeName Read##funcName()                                                 \
    {                                                                         \
        typeName value {};                                                    \
        ReadPod(value);                                                       \
        return value;                                                         \
    }                                                                         \
    bool Read##funcName(typeName& value)                                      \
    {                                                                         \
        return ReadPod(value);                                                \
    }

    DMS_HOST_TEST_PARCEL_POD(bool, Bool)
    DMS_HOST_TEST_PARCEL_POD(int8_t, Int8)
    DMS_HOST_TEST_PARCEL_POD(uint8_t, Uint8)
    DMS_HOST_TEST_PARCEL_POD(int16_t, Int16)
    DMS_HOST_TEST_PARCEL_POD(uint16_t, Uint16)
    DMS_HOST_TEST_PARCEL_POD(int32_t, Int32)
    DMS_HOST_TEST_PARCEL_POD(uint32_t, Uint32)
    DMS_HOST_TEST_PARCEL_POD(int64_t, Int64)
    DMS_HOST_TEST_PARCEL_POD(uint64_t, Uint64)
    DMS_HOST_TEST_PARCEL_POD(float, Float)
    DMS_HOST_TEST_PARCEL_POD(double, Double)
#undef DMS_HOST_TEST_PARCEL_POD

    bool WritePointer(uintptr_t value)
    {
        return WriteUint64(static_cast<uint64_t>(value));
    }

    uintptr_t ReadPointer()
    {
        return static_cast<uintptr_t>(ReadUint64());
    }

#define DMS_HOST_TEST_PARCEL_VECTOR(typeName, funcName, writeItem, readItem)  \
    bool Write##funcName(const std::vector<typeName>& values)                  \
    {                                                                         \
        WriteInt32(static_cast<int32_t>(values.size()));                       \
        for (const auto& value : values) {                                     \
            if (!writeItem(value)) {                                           \
                return false;                                                  \
            }                                                                  \
        }                                                                      \
        return true;                                                           \
    }                                                                          \
    bool Read##funcName(std::vector<typeName>& values)                         \
    {                                                                         \
        int32_t size = ReadInt32();                                            \
        if (error_ || size < 0 || static_cast<size_t>(size) > GetReadableBytes()) { \
            error_ = true;                                                     \
            return false;                                                      \
        }                                                                      \
        values.clear();                                                        \
        typeName value {};                                                     \
        for (int32_t i = 0; i < size; i++) {                                   \
            if (!readItem(value)) {                                            \
                return false;                                                  \
            }                                                                  \
            values.push_back(value);                                            \
        }                                                                      \
        return true;                                                           \
    }                                                                          \
    bool Read##funcName(std::vector<typeName>* values)                         \
    {                                                                         \
        if (values == nullptr) {                                               \
            return false;                                                      \
        }                                                                      \
        return Read##funcName(*values);                                        \
    }

    DMS_HOST_TEST_PARCEL_VECTOR(bool, BoolVector, WriteBool, ReadBool)
    DMS_HOST_TEST_PARCEL_VECTOR(int8_t, Int8Vector, WriteInt8, ReadInt8)
    DMS_HOST_TEST_PARCEL_VECTOR(int16_t, Int16Vector, WriteInt16, ReadInt16)
    DMS_HOST_TEST_PARCEL_VECTOR(int32_t, Int32Vector, WriteInt32, ReadInt32)
    DMS_HOST_TEST_PARCEL_VECTOR(int64_t, Int64Vector, WriteInt64, ReadInt64)
    DMS_HOST_TEST_PARCEL_VECTOR(uint8_t, UInt8Vector, WriteUint8, ReadUint8)
    DMS_HOST_TEST_PARCEL_VECTOR(uint16_t, UInt16Vector, WriteUint16, ReadUint16)
    DMS_HOST_TEST_PARCEL_VECTOR(uint32_t, UInt32Vector, WriteUint32, ReadUint32)
    DMS_HOST_TEST_PARCEL_VECTOR(uint64_t, UInt64Vector, WriteUint64, ReadUint64)
    DMS_HOST_TEST_PARCEL_VECTOR(float, FloatVector, WriteFloat, ReadFloat)
    DMS_HOST_TEST_PARCEL_VECTOR(double, DoubleVector, WriteDouble, ReadDouble)
    DMS_HOST_TEST_PARCEL_VECTOR(std::string, StringVector, WriteString, ReadString)
    DMS_HOST_TEST_PARCEL_VECTOR(std::u16string, String16Vector, WriteString16, ReadString16)
#undef DMS_HOST_TEST_PARCEL_VECTOR

    bool WriteBuffer(const void* data, size_t size)
    {
        if (data == nullptr && size != 0) {
            error_ = true;
            return false;
        }
        WriteInt32(static_cast<int32_t>(size));
        Append(data, size);
        return true;
    }

    bool WriteBufferAddTerminator(const void* data, size_t size, size_t typeSize)
    {
        if (!WriteBuffer(data, size)) {
            return false;
        }
        std::vector<uint8_t> terminator(typeSize, 0);
        Append(terminator.data(), typeSize);
        return true;
    }

    const uint8_t* ReadBuffer(size_t size)
    {
        return ReadBuffer(size, true);
    }

    const uint8_t* ReadBuffer(size_t size, bool isValidate)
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

    bool WriteUnpadBuffer(const void* data, size_t size)
    {
        if (data == nullptr && size != 0) {
            error_ = true;
            return false;
        }
        Append(data, size);
        return true;
    }

    const uint8_t* ReadUnpadBuffer(size_t size)
    {
        if (size > GetReadableBytes()) {
            error_ = true;
            return nullptr;
        }
        const uint8_t* current = data_.data() + readPos_;
        readPos_ += size;
        return current;
    }

    bool WriteCString(const char* value)
    {
        if (value == nullptr) {
            return WriteInt32(-1);
        }
        size_t length = strlen(value) + 1;
        WriteInt32(static_cast<int32_t>(length));
        Append(value, length);
        return true;
    }

    const char* ReadCString()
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

    bool WriteString(const std::string& value)
    {
        return WriteString8WithLength(value.c_str(), value.size());
    }

    bool WriteString8WithLength(const char* value, size_t len)
    {
        WriteInt32(static_cast<int32_t>(len));
        Append(value, len);
        return true;
    }

    const std::string ReadString()
    {
        std::string value;
        ReadString(value);
        return value;
    }

    bool ReadString(std::string& value)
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

    bool WriteString16(const std::u16string& value)
    {
        return WriteString16WithLength(value.c_str(), value.size());
    }

    bool WriteString16WithLength(const char16_t* value, size_t len)
    {
        WriteInt32(static_cast<int32_t>(len));
        Append(value, len * sizeof(char16_t));
        return true;
    }

    const std::u16string ReadString16()
    {
        std::u16string value;
        ReadString16(value);
        return value;
    }

    bool ReadString16(std::u16string& value)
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

    bool WriteParcelable(const Parcelable* object)
    {
        if (object == nullptr) {
            return WriteInt32(0);
        }
        WriteInt32(1);
        return object->Marshalling(*this);
    }

    bool WriteStrongParcelable(const sptr<Parcelable>& object)
    {
        return WriteParcelable(object.GetRefPtr());
    }

    template <typename T>
    bool WriteParcelable(const std::vector<sptr<T>>& objects)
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
    T* ReadParcelable()
    {
        int32_t size = ReadInt32();
        if (error_ || size == 0) {
            return nullptr;
        }
        return T::Unmarshalling(*this);
    }

    template <typename T>
    sptr<T> ReadStrongParcelable()
    {
        return sptr<T>(ReadParcelable<T>());
    }

    template <typename T>
    bool ReadParcelable(std::vector<sptr<T>>* objects)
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

    // Same split as on the device: a null object is encoded by T::Marshalling, a present object is
    // written as a remote object.
    template <typename T>
    bool WriteObject(const sptr<T>& object)
    {
        if (object == nullptr) {
            return T::Marshalling(*this, object);
        }
        return WriteRemoteObject(object.GetRefPtr());
    }

    template <typename T>
    sptr<T> ReadObject()
    {
        return sptr<T>(T::Unmarshalling(*this));
    }

    virtual bool WriteRemoteObject(const sptr<IRemoteObject>& object)
    {
        bool isValid = object != nullptr;
        WriteInt32(isValid ? 1 : 0);
        if (!isValid) {
            return true;
        }
        remoteObjects_.push_back(object);
        return true;
    }

    virtual sptr<IRemoteObject> ReadRemoteObject()
    {
        int32_t isValid = ReadInt32();
        if (error_ || isValid == 0) {
            return nullptr;
        }
        if (remoteReadPos_ >= remoteObjects_.size()) {
            error_ = true;
            return nullptr;
        }
        return remoteObjects_[remoteReadPos_++];
    }

    virtual bool WriteInterfaceToken(const std::u16string& name)
    {
        return WriteString16WithLength(name.c_str(), name.size());
    }

    virtual std::u16string ReadInterfaceToken()
    {
        return ReadString16();
    }

protected:
    void Append(const void* data, size_t size)
    {
        if (size == 0) {
            return;
        }
        const uint8_t* bytes = static_cast<const uint8_t*>(data);
        if (dataSize_ + size > data_.size()) {
            data_.insert(data_.end(), bytes, bytes + size);
        } else {
            std::copy(bytes, bytes + size, data_.begin() + static_cast<std::ptrdiff_t>(dataSize_));
        }
        dataSize_ += size;
    }

    template <typename T>
    bool ReadPod(T& value)
    {
        if (sizeof(T) > GetReadableBytes()) {
            error_ = true;
            return false;
        }
        memcpy(&value, data_.data() + readPos_, sizeof(T));
        readPos_ += sizeof(T);
        return true;
    }

private:
    std::vector<uint8_t> data_;
    size_t dataSize_ = 0;
    size_t readPos_ = 0;
    std::vector<sptr<IRemoteObject>> remoteObjects_;
    size_t remoteReadPos_ = 0;
    bool error_ = false;
};

class MessageParcel : public Parcel {
public:
    MessageParcel() = default;
    ~MessageParcel() override = default;

    bool WriteRawData(const void* raw, size_t size)
    {
        rawData_.assign(static_cast<const uint8_t*>(raw), static_cast<const uint8_t*>(raw) + size);
        return WriteInt32(static_cast<int32_t>(size));
    }

    const void* ReadRawData(size_t size)
    {
        int32_t length = ReadInt32();
        if (GetError() || length < 0 || static_cast<size_t>(length) != size) {
            return nullptr;
        }
        return rawData_.data();
    }

    bool WriteFileDescriptor(int fd)
    {
        return WriteInt32(fd);
    }

    int ReadFileDescriptor()
    {
        return ReadInt32();
    }

    bool ContainFileDescriptors() const
    {
        return false;
    }

    void WriteNoException()
    {
        WriteInt32(0);
    }

    int32_t ReadException()
    {
        return ReadInt32();
    }

private:
    std::vector<uint8_t> rawData_;
};

} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_PARCEL_H
