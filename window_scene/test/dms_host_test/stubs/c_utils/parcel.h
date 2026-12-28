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

#include <algorithm>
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

    // The values of the fixed-width types, of strings, and of vectors of them. A Write function
    // appends the value, a Read function reads one: "parcel_values.h" defines them.
    bool WriteBool(bool value);
    bool ReadBool();
    bool ReadBool(bool& value);
    bool WriteInt8(int8_t value);
    int8_t ReadInt8();
    bool ReadInt8(int8_t& value);
    bool WriteUint8(uint8_t value);
    uint8_t ReadUint8();
    bool ReadUint8(uint8_t& value);
    bool WriteInt16(int16_t value);
    int16_t ReadInt16();
    bool ReadInt16(int16_t& value);
    bool WriteUint16(uint16_t value);
    uint16_t ReadUint16();
    bool ReadUint16(uint16_t& value);
    bool WriteInt32(int32_t value);
    int32_t ReadInt32();
    bool ReadInt32(int32_t& value);
    bool WriteUint32(uint32_t value);
    uint32_t ReadUint32();
    bool ReadUint32(uint32_t& value);
    bool WriteInt64(int64_t value);
    int64_t ReadInt64();
    bool ReadInt64(int64_t& value);
    bool WriteUint64(uint64_t value);
    uint64_t ReadUint64();
    bool ReadUint64(uint64_t& value);
    bool WriteFloat(float value);
    float ReadFloat();
    bool ReadFloat(float& value);
    bool WriteDouble(double value);
    double ReadDouble();
    bool ReadDouble(double& value);

    bool WriteBoolVector(const std::vector<bool>& values);
    bool ReadBoolVector(std::vector<bool>& values);
    bool ReadBoolVector(std::vector<bool>* values);
    bool WriteInt8Vector(const std::vector<int8_t>& values);
    bool ReadInt8Vector(std::vector<int8_t>& values);
    bool ReadInt8Vector(std::vector<int8_t>* values);
    bool WriteInt16Vector(const std::vector<int16_t>& values);
    bool ReadInt16Vector(std::vector<int16_t>& values);
    bool ReadInt16Vector(std::vector<int16_t>* values);
    bool WriteInt32Vector(const std::vector<int32_t>& values);
    bool ReadInt32Vector(std::vector<int32_t>& values);
    bool ReadInt32Vector(std::vector<int32_t>* values);
    bool WriteInt64Vector(const std::vector<int64_t>& values);
    bool ReadInt64Vector(std::vector<int64_t>& values);
    bool ReadInt64Vector(std::vector<int64_t>* values);
    bool WriteUInt8Vector(const std::vector<uint8_t>& values);
    bool ReadUInt8Vector(std::vector<uint8_t>& values);
    bool ReadUInt8Vector(std::vector<uint8_t>* values);
    bool WriteUInt16Vector(const std::vector<uint16_t>& values);
    bool ReadUInt16Vector(std::vector<uint16_t>& values);
    bool ReadUInt16Vector(std::vector<uint16_t>* values);
    bool WriteUInt32Vector(const std::vector<uint32_t>& values);
    bool ReadUInt32Vector(std::vector<uint32_t>& values);
    bool ReadUInt32Vector(std::vector<uint32_t>* values);
    bool WriteUInt64Vector(const std::vector<uint64_t>& values);
    bool ReadUInt64Vector(std::vector<uint64_t>& values);
    bool ReadUInt64Vector(std::vector<uint64_t>* values);
    bool WriteFloatVector(const std::vector<float>& values);
    bool ReadFloatVector(std::vector<float>& values);
    bool ReadFloatVector(std::vector<float>* values);
    bool WriteDoubleVector(const std::vector<double>& values);
    bool ReadDoubleVector(std::vector<double>& values);
    bool ReadDoubleVector(std::vector<double>* values);
    bool WriteStringVector(const std::vector<std::string>& values);
    bool ReadStringVector(std::vector<std::string>& values);
    bool ReadStringVector(std::vector<std::string>* values);
    bool WriteString16Vector(const std::vector<std::u16string>& values);
    bool ReadString16Vector(std::vector<std::u16string>& values);
    bool ReadString16Vector(std::vector<std::u16string>* values);

    // What the functions of the vectors of values call for every item, see "parcel_values.h".
    template <typename T, typename Write>
    bool WriteEach(const std::vector<T>& values, Write write);
    template <typename T, typename Read>
    bool ReadEach(std::vector<T>& values, Read read);
    template <typename T, typename Read>
    bool ReadEach(std::vector<T>* values, Read read);

    bool WriteBuffer(const void* data, size_t size);

    bool WriteBufferAddTerminator(const void* data, size_t size, size_t typeSize);

    const uint8_t* ReadBuffer(size_t size);

    const uint8_t* ReadBuffer(size_t size, bool isValidate);

    bool WriteUnpadBuffer(const void* data, size_t size);

    const uint8_t* ReadUnpadBuffer(size_t size);

    bool WriteCString(const char* value);

    const char* ReadCString();

    bool WriteString(const std::string& value);

    bool WriteString8WithLength(const char* value, size_t len);

    const std::string ReadString();

    bool ReadString(std::string& value);

    bool WriteString16(const std::u16string& value);

    bool WriteString16WithLength(const char16_t* value, size_t len);

    const std::u16string ReadString16();

    bool ReadString16(std::u16string& value);

    bool WriteParcelable(const Parcelable* object);

    bool WriteStrongParcelable(const sptr<Parcelable>& object);

    template <typename T>
    bool WriteParcelable(const std::vector<sptr<T>>& objects);

    template <typename T>
    T* ReadParcelable();

    template <typename T>
    sptr<T> ReadStrongParcelable();

    template <typename T>
    bool ReadParcelable(std::vector<sptr<T>>* objects);

    // Same split as on the device: a null object is encoded by T::Marshalling, a present object is
    // written as a remote object.
    template <typename T>
    bool WriteObject(const sptr<T>& object);

    template <typename T>
    sptr<T> ReadObject();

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

    // Appends the bytes of one value of a fixed-width type.
    template <typename T>
    bool WritePod(const T& value)
    {
        Append(&value, sizeof(value));
        return true;
    }

    template <typename T>
    bool ReadPod(T& value)
    {
        if (sizeof(T) > GetReadableBytes()) {
            error_ = true;
            return false;
        }
        std::copy_n(data_.data() + readPos_, sizeof(T), reinterpret_cast<uint8_t*>(&value));
        readPos_ += sizeof(T);
        return true;
    }

private:
    // What ReadEach() and ReadBuffer() use, see "parcel_values.h" and "parcel_content.h".
    // ReadLength() reads the number of the bytes or of the items that follow and checks it.
    int32_t ReadLength(size_t minLength);
    template <typename T, typename Read>
    bool ReadItems(std::vector<T>& values, int32_t size, Read read);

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
// The definitions of the members that parcel.h declares after this class.
#include "parcel_values.h"
#include "parcel_content.h"

#endif // DMS_HOST_TEST_STUBS_PARCEL_H
