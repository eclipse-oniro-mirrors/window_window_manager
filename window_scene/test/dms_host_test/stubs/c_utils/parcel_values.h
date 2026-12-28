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
 * The functions of Parcel that write and read one value of a fixed-width type or of a string, and
 * a vector of them. They are the definitions of the members that "parcel.h" declares, so that the
 * header of the class stays short. "parcel.h" includes this file: do not include it on its own.
 */

#ifndef DMS_HOST_TEST_STUBS_PARCEL_VALUES_H
#define DMS_HOST_TEST_STUBS_PARCEL_VALUES_H

#include "parcel.h"

namespace OHOS {


// The functions of the vectors of values write the number of the items with WriteInt32, then every
// item with "write"; they read them the same way with "read".
template <typename T, typename Write>
inline bool Parcel::WriteEach(const std::vector<T>& values, Write write)
{
    WriteInt32(static_cast<int32_t>(values.size()));
    for (const auto& value : values) {
        if (!write(value)) {
            return false;
        }
    }
    return true;
}

// Reads the length that precedes a buffer or a vector and checks it: the length is negative,
// shorter than "minLength" or longer than the bytes that are left when the parcel was not written
// as expected. Returns -1 then and marks the error.
inline int32_t Parcel::ReadLength(size_t minLength)
{
    int32_t length = ReadInt32();
    if (error_ || length < 0 || static_cast<size_t>(length) < minLength ||
        static_cast<size_t>(length) > GetReadableBytes()) {
        error_ = true;
        return -1;
    }
    return length;
}

// Reads "size" items with "read" into the vector. Stops and answers false at the first item that
// "read" does not deliver.
template <typename T, typename Read>
inline bool Parcel::ReadItems(std::vector<T>& values, int32_t size, Read read)
{
    T value {};
    for (int32_t i = 0; i < size; i++) {
        if (!read(value)) {
            return false;
        }
        values.push_back(value);
    }
    return true;
}

template <typename T, typename Read>
inline bool Parcel::ReadEach(std::vector<T>& values, Read read)
{
    const int32_t size = ReadLength(0);
    if (size < 0) {
        return false;
    }
    values.clear();
    return ReadItems(values, size, read);
}

template <typename T, typename Read>
inline bool Parcel::ReadEach(std::vector<T>* values, Read read)
{
    if (values == nullptr) {
        return false;
    }
    return ReadEach(*values, read);
}


inline bool Parcel::WriteBool(bool value)
{
    return WritePod(value);
}

inline bool Parcel::ReadBool()
{
    bool value {};
    ReadPod(value);
    return value;
}

inline bool Parcel::ReadBool(bool& value)
{
    return ReadPod(value);
}


inline bool Parcel::WriteInt8(int8_t value)
{
    return WritePod(value);
}

inline int8_t Parcel::ReadInt8()
{
    int8_t value {};
    ReadPod(value);
    return value;
}

inline bool Parcel::ReadInt8(int8_t& value)
{
    return ReadPod(value);
}


inline bool Parcel::WriteUint8(uint8_t value)
{
    return WritePod(value);
}

inline uint8_t Parcel::ReadUint8()
{
    uint8_t value {};
    ReadPod(value);
    return value;
}

inline bool Parcel::ReadUint8(uint8_t& value)
{
    return ReadPod(value);
}


inline bool Parcel::WriteInt16(int16_t value)
{
    return WritePod(value);
}

inline int16_t Parcel::ReadInt16()
{
    int16_t value {};
    ReadPod(value);
    return value;
}

inline bool Parcel::ReadInt16(int16_t& value)
{
    return ReadPod(value);
}


inline bool Parcel::WriteUint16(uint16_t value)
{
    return WritePod(value);
}

inline uint16_t Parcel::ReadUint16()
{
    uint16_t value {};
    ReadPod(value);
    return value;
}

inline bool Parcel::ReadUint16(uint16_t& value)
{
    return ReadPod(value);
}


inline bool Parcel::WriteInt32(int32_t value)
{
    return WritePod(value);
}

inline int32_t Parcel::ReadInt32()
{
    int32_t value {};
    ReadPod(value);
    return value;
}

inline bool Parcel::ReadInt32(int32_t& value)
{
    return ReadPod(value);
}


inline bool Parcel::WriteUint32(uint32_t value)
{
    return WritePod(value);
}

inline uint32_t Parcel::ReadUint32()
{
    uint32_t value {};
    ReadPod(value);
    return value;
}

inline bool Parcel::ReadUint32(uint32_t& value)
{
    return ReadPod(value);
}


inline bool Parcel::WriteInt64(int64_t value)
{
    return WritePod(value);
}

inline int64_t Parcel::ReadInt64()
{
    int64_t value {};
    ReadPod(value);
    return value;
}

inline bool Parcel::ReadInt64(int64_t& value)
{
    return ReadPod(value);
}


inline bool Parcel::WriteUint64(uint64_t value)
{
    return WritePod(value);
}

inline uint64_t Parcel::ReadUint64()
{
    uint64_t value {};
    ReadPod(value);
    return value;
}

inline bool Parcel::ReadUint64(uint64_t& value)
{
    return ReadPod(value);
}


inline bool Parcel::WriteFloat(float value)
{
    return WritePod(value);
}

inline float Parcel::ReadFloat()
{
    float value {};
    ReadPod(value);
    return value;
}

inline bool Parcel::ReadFloat(float& value)
{
    return ReadPod(value);
}


inline bool Parcel::WriteDouble(double value)
{
    return WritePod(value);
}

inline double Parcel::ReadDouble()
{
    double value {};
    ReadPod(value);
    return value;
}

inline bool Parcel::ReadDouble(double& value)
{
    return ReadPod(value);
}


inline bool Parcel::WriteBoolVector(const std::vector<bool>& values)
{
    return WriteEach(values, [this](bool value) { return WritePod(value); });
}

inline bool Parcel::ReadBoolVector(std::vector<bool>& values)
{
    return ReadEach(values, [this](bool& value) { return ReadPod(value); });
}

inline bool Parcel::ReadBoolVector(std::vector<bool>* values)
{
    return ReadEach(values, [this](bool& value) { return ReadPod(value); });
}


inline bool Parcel::WriteInt8Vector(const std::vector<int8_t>& values)
{
    return WriteEach(values, [this](int8_t value) { return WritePod(value); });
}

inline bool Parcel::ReadInt8Vector(std::vector<int8_t>& values)
{
    return ReadEach(values, [this](int8_t& value) { return ReadPod(value); });
}

inline bool Parcel::ReadInt8Vector(std::vector<int8_t>* values)
{
    return ReadEach(values, [this](int8_t& value) { return ReadPod(value); });
}


inline bool Parcel::WriteInt16Vector(const std::vector<int16_t>& values)
{
    return WriteEach(values, [this](int16_t value) { return WritePod(value); });
}

inline bool Parcel::ReadInt16Vector(std::vector<int16_t>& values)
{
    return ReadEach(values, [this](int16_t& value) { return ReadPod(value); });
}

inline bool Parcel::ReadInt16Vector(std::vector<int16_t>* values)
{
    return ReadEach(values, [this](int16_t& value) { return ReadPod(value); });
}


inline bool Parcel::WriteInt32Vector(const std::vector<int32_t>& values)
{
    return WriteEach(values, [this](int32_t value) { return WritePod(value); });
}

inline bool Parcel::ReadInt32Vector(std::vector<int32_t>& values)
{
    return ReadEach(values, [this](int32_t& value) { return ReadPod(value); });
}

inline bool Parcel::ReadInt32Vector(std::vector<int32_t>* values)
{
    return ReadEach(values, [this](int32_t& value) { return ReadPod(value); });
}


inline bool Parcel::WriteInt64Vector(const std::vector<int64_t>& values)
{
    return WriteEach(values, [this](int64_t value) { return WritePod(value); });
}

inline bool Parcel::ReadInt64Vector(std::vector<int64_t>& values)
{
    return ReadEach(values, [this](int64_t& value) { return ReadPod(value); });
}

inline bool Parcel::ReadInt64Vector(std::vector<int64_t>* values)
{
    return ReadEach(values, [this](int64_t& value) { return ReadPod(value); });
}


inline bool Parcel::WriteUInt8Vector(const std::vector<uint8_t>& values)
{
    return WriteEach(values, [this](uint8_t value) { return WritePod(value); });
}

inline bool Parcel::ReadUInt8Vector(std::vector<uint8_t>& values)
{
    return ReadEach(values, [this](uint8_t& value) { return ReadPod(value); });
}

inline bool Parcel::ReadUInt8Vector(std::vector<uint8_t>* values)
{
    return ReadEach(values, [this](uint8_t& value) { return ReadPod(value); });
}


inline bool Parcel::WriteUInt16Vector(const std::vector<uint16_t>& values)
{
    return WriteEach(values, [this](uint16_t value) { return WritePod(value); });
}

inline bool Parcel::ReadUInt16Vector(std::vector<uint16_t>& values)
{
    return ReadEach(values, [this](uint16_t& value) { return ReadPod(value); });
}

inline bool Parcel::ReadUInt16Vector(std::vector<uint16_t>* values)
{
    return ReadEach(values, [this](uint16_t& value) { return ReadPod(value); });
}


inline bool Parcel::WriteUInt32Vector(const std::vector<uint32_t>& values)
{
    return WriteEach(values, [this](uint32_t value) { return WritePod(value); });
}

inline bool Parcel::ReadUInt32Vector(std::vector<uint32_t>& values)
{
    return ReadEach(values, [this](uint32_t& value) { return ReadPod(value); });
}

inline bool Parcel::ReadUInt32Vector(std::vector<uint32_t>* values)
{
    return ReadEach(values, [this](uint32_t& value) { return ReadPod(value); });
}


inline bool Parcel::WriteUInt64Vector(const std::vector<uint64_t>& values)
{
    return WriteEach(values, [this](uint64_t value) { return WritePod(value); });
}

inline bool Parcel::ReadUInt64Vector(std::vector<uint64_t>& values)
{
    return ReadEach(values, [this](uint64_t& value) { return ReadPod(value); });
}

inline bool Parcel::ReadUInt64Vector(std::vector<uint64_t>* values)
{
    return ReadEach(values, [this](uint64_t& value) { return ReadPod(value); });
}


inline bool Parcel::WriteFloatVector(const std::vector<float>& values)
{
    return WriteEach(values, [this](float value) { return WritePod(value); });
}

inline bool Parcel::ReadFloatVector(std::vector<float>& values)
{
    return ReadEach(values, [this](float& value) { return ReadPod(value); });
}

inline bool Parcel::ReadFloatVector(std::vector<float>* values)
{
    return ReadEach(values, [this](float& value) { return ReadPod(value); });
}


inline bool Parcel::WriteDoubleVector(const std::vector<double>& values)
{
    return WriteEach(values, [this](double value) { return WritePod(value); });
}

inline bool Parcel::ReadDoubleVector(std::vector<double>& values)
{
    return ReadEach(values, [this](double& value) { return ReadPod(value); });
}

inline bool Parcel::ReadDoubleVector(std::vector<double>* values)
{
    return ReadEach(values, [this](double& value) { return ReadPod(value); });
}


inline bool Parcel::WriteStringVector(const std::vector<std::string>& values)
{
    return WriteEach(values, [this](const std::string& value) { return WriteString(value); });
}

inline bool Parcel::ReadStringVector(std::vector<std::string>& values)
{
    return ReadEach(values, [this](std::string& value) { return ReadString(value); });
}

inline bool Parcel::ReadStringVector(std::vector<std::string>* values)
{
    return ReadEach(values, [this](std::string& value) { return ReadString(value); });
}


inline bool Parcel::WriteString16Vector(const std::vector<std::u16string>& values)
{
    return WriteEach(values, [this](const std::u16string& value) { return WriteString16(value); });
}

inline bool Parcel::ReadString16Vector(std::vector<std::u16string>& values)
{
    return ReadEach(values, [this](std::u16string& value) { return ReadString16(value); });
}

inline bool Parcel::ReadString16Vector(std::vector<std::u16string>* values)
{
    return ReadEach(values, [this](std::u16string& value) { return ReadString16(value); });
}

} // namespace OHOS

#endif // DMS_HOST_TEST_STUBS_PARCEL_VALUES_H
