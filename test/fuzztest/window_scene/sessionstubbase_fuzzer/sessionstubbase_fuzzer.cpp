/*
 * Copyright (c) 2024-2026 Huawei Device Co., Ltd.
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

#include <cstddef>
#include <cstdint>
#include <string>
#include <parcel.h>
#include <securec.h>

#include <iremote_stub.h>
#include "message_option.h"
#include "message_parcel.h"
#include "marshalling_helper.h"
#include "want.h"
#include "session/host/include/zidl/session_ipc_interface_code.h"
#include "session/host/include/zidl/session_stub.h"
#include "session/host/include/session.h"
#include "data_source.h"
#include "sessionstubbase_fuzzer.h"

using namespace OHOS::Rosen;

namespace OHOS {
namespace {
constexpr size_t DATA_MIN_SIZE = 2;
// SessionStub::HandleBatchPendingSessionsActivation only accepts the counts
// that are within [0, MAX_ABILITY_SESSION_INFOS], MAX_ABILITY_SESSION_INFOS is 4.
constexpr int32_t MAX_BATCH_SESSION_COUNT = 4;
// SessionStub::ReadOneAbilitySessionInfo only consumes the support window
// modes when the count is not greater than WINDOW_SUPPORT_MODE_MAX_SIZE,
// WINDOW_SUPPORT_MODE_MAX_SIZE is 4.
constexpr uint32_t MAX_SUPPORT_WINDOW_MODE_COUNT = 4;

/**
 * @brief The parameters of the batch pending sessions activation request.
 *
 * The counts that are declared by the request and the counts of the items
 * that are written into the payload are kept apart, so that the requests
 * whose counts are out of the range accepted by the stub are covered without
 * writing a huge number of items.
 */
struct BatchActivationParams {
    int32_t infoCount = 0;
    int32_t configCount = 0;
    int32_t writtenInfoCount = 0;
    int32_t writtenConfigCount = 0;
    bool hasCallerToken = false;
    bool hasStartSetting = false;
    bool hasStartWindowOption = false;
    uint32_t supportWindowModeCount = 0;
    bool forceStart = false;
    bool forceNewWant = false;
    std::string instanceKey;
    std::string specifiedFlag;
};

/**
 * @brief Get a boolean value from the fuzz data.
 *
 * DataSource::GetObject<bool> copies an arbitrary byte into a bool, the byte
 * values other than 0 and 1 are not valid for a bool, so the byte is read as
 * an uint8_t and compared.
 *
 * @param source The fuzz data source.
 * @return The boolean value carried by the fuzz data.
 */
bool GetFuzzBool(DataSource& source)
{
    return source.GetObject<uint8_t>() != 0;
}

/**
 * @brief Limit the count of the items to the count that the stub accepts.
 *
 * @param count The count of the items carried by the request.
 * @return The count of the items within [0, MAX_BATCH_SESSION_COUNT].
 */
int32_t ClampBatchCount(int32_t count)
{
    if (count < 0) {
        return 0;
    }
    return count > MAX_BATCH_SESSION_COUNT ? MAX_BATCH_SESSION_COUNT : count;
}

/**
 * @brief Write one ability session info.
 *
 * The layout is the one of SessionProxy::WriteOneSessionInfo, so the stub is
 * able to parse the request and to reach
 * SessionStub::BatchPendingSessionsActivation. The parcelables are written
 * with the same interfaces that the proxy uses.
 *
 * The fields are the writes of the proxy: want, requestCode, persistentId,
 * state, uiAbilityId, callingTokenId, requestId, specifiedReason, reuse,
 * processOptions, canStartAbilityFromBackground, isAtomicService,
 * isBackTransition, needClearInNotShowRecent, hasCallerToken, callerToken,
 * hasStartSetting, startSetting, hasStartWindowOption, startWindowOption,
 * instanceKey, supportWindowModes, specifiedFlag, reuseDelegatorWindow.
 *
 * @param parcel The parcel that carries the payload.
 * @param params The parameters of the request.
 * @return Whether the ability session info is written successfully.
 */
bool WriteOneAbilitySessionInfo(MessageParcel& parcel, const BatchActivationParams& params)
{
    AAFwk::Want want;
    if (!parcel.WriteParcelable(&want) ||
        !parcel.WriteInt32(0) ||
        !parcel.WriteInt32(-1) ||
        !parcel.WriteInt32(0) ||
        !parcel.WriteInt64(0) ||
        !parcel.WriteInt32(0) ||
        !parcel.WriteInt32(0) ||
        !parcel.WriteInt32(0) ||
        !parcel.WriteBool(false) ||
        // The process options are not carried by the request, the proxy writes
        // a null parcelable in the same way.
        !parcel.WriteParcelable(nullptr) ||
        !parcel.WriteBool(false) ||
        !parcel.WriteBool(false) ||
        !parcel.WriteBool(false) ||
        !parcel.WriteBool(false)) {
        return false;
    }
    if (!parcel.WriteBool(params.hasCallerToken)) {
        return false;
    }
    if (params.hasCallerToken && !parcel.WriteRemoteObject(nullptr)) {
        return false;
    }
    if (!parcel.WriteBool(params.hasStartSetting)) {
        return false;
    }
    if (params.hasStartSetting && !parcel.WriteParcelable(nullptr)) {
        return false;
    }
    if (!parcel.WriteBool(params.hasStartWindowOption)) {
        return false;
    }
    if (params.hasStartWindowOption && !parcel.WriteParcelable(nullptr)) {
        return false;
    }
    if (!parcel.WriteString(params.instanceKey) ||
        !parcel.WriteUint32(params.supportWindowModeCount)) {
        return false;
    }
    for (uint32_t i = 0; i < params.supportWindowModeCount; ++i) {
        if (!parcel.WriteInt32(static_cast<int32_t>(i))) {
            return false;
        }
    }
    return parcel.WriteString(params.specifiedFlag) && parcel.WriteBool(false);
}

/**
 * @brief Write one pending session activation config.
 *
 * @param parcel The parcel that carries the payload.
 * @param params The parameters of the request.
 * @return Whether the activation config is written successfully.
 */
bool WriteOneActivationConfig(MessageParcel& parcel, const BatchActivationParams& params)
{
    return parcel.WriteBool(params.forceStart) && parcel.WriteBool(params.forceNewWant);
}

/**
 * @brief Write the ability session info list of the request.
 *
 * @param parcel The parcel that carries the payload.
 * @param params The parameters of the request.
 */
void WriteAbilitySessionInfoList(MessageParcel& parcel, const BatchActivationParams& params)
{
    for (int32_t i = 0; i < params.writtenInfoCount; ++i) {
        if (!WriteOneAbilitySessionInfo(parcel, params)) {
            return;
        }
    }
}

/**
 * @brief Write the activation config list of the request.
 *
 * @param parcel The parcel that carries the payload.
 * @param params The parameters of the request.
 */
void WriteActivationConfigList(MessageParcel& parcel, const BatchActivationParams& params)
{
    for (int32_t i = 0; i < params.writtenConfigCount; ++i) {
        if (!WriteOneActivationConfig(parcel, params)) {
            return;
        }
    }
}

/**
 * @brief Send a batch pending sessions activation request to the session stub.
 *
 * @param sessionStub The session stub under test.
 * @param params The parameters of the request.
 */
void SendBatchActivePendingSessionRequest(sptr<Session> sessionStub, const BatchActivationParams& params)
{
    MessageParcel parcel;
    MessageParcel reply;
    MessageOption option;
    parcel.WriteInterfaceToken(SessionStub::GetDescriptor());
    parcel.WriteInt32(params.infoCount);
    WriteAbilitySessionInfoList(parcel, params);
    parcel.WriteInt32(params.configCount);
    WriteActivationConfigList(parcel, params);
    parcel.RewindRead(0);
    sessionStub->OnRemoteRequest(
        static_cast<uint32_t>(Rosen::SessionInterfaceCode::TRANS_ID_BATCH_ACTIVE_PENDING_SESSION),
        parcel, reply, option);
}

/**
 * @brief Send the raw fuzz data to the session stub.
 *
 * The raw data covers the malformed requests of
 * SessionStub::HandleBatchPendingSessionsActivation.
 *
 * @param sessionStub The session stub under test.
 * @param data The fuzz data.
 * @param size The size of the fuzz data.
 */
void SendBatchActivePendingSessionRawRequest(sptr<Session> sessionStub, const uint8_t* data, size_t size)
{
    MessageParcel parcel;
    MessageParcel reply;
    MessageOption option;
    parcel.WriteInterfaceToken(SessionStub::GetDescriptor());
    parcel.WriteBuffer(data, size);
    parcel.RewindRead(0);
    sessionStub->OnRemoteRequest(
        static_cast<uint32_t>(Rosen::SessionInterfaceCode::TRANS_ID_BATCH_ACTIVE_PENDING_SESSION),
        parcel, reply, option);
}

/**
 * @brief Send the batch pending sessions activation requests to the session stub.
 *
 * The requests are:
 * 1. the raw fuzz data, it covers the malformed requests;
 * 2. the well formed request, its counts are accepted by the stub, so it
 *    reaches SessionStub::BatchPendingSessionsActivation;
 * 3. the request whose counts are the fuzz ones, it covers the requests whose
 *    counts are out of the range accepted by the stub;
 * 4. the request whose optional fields are carried, it covers the branches
 *    that read the caller token, the start setting and the start window option.
 *
 * @param sessionStub The session stub under test.
 * @param data The fuzz data.
 * @param size The size of the fuzz data.
 */
void BatchActivePendingSessionTest(sptr<Session> sessionStub, const uint8_t* data, size_t size)
{
    // The raw fuzz data, it covers the malformed requests.
    SendBatchActivePendingSessionRawRequest(sessionStub, data, size);

    DataSource source(data, size);
    BatchActivationParams params;
    params.instanceKey = source.GetString();
    params.specifiedFlag = source.GetString();
    params.supportWindowModeCount = source.GetObject<uint32_t>() % (MAX_SUPPORT_WINDOW_MODE_COUNT + 1);
    params.forceStart = GetFuzzBool(source);
    params.forceNewWant = GetFuzzBool(source);
    params.hasCallerToken = GetFuzzBool(source);
    params.hasStartSetting = GetFuzzBool(source);
    params.hasStartWindowOption = GetFuzzBool(source);
    int32_t infoCount = source.GetObject<int32_t>();
    int32_t configCount = source.GetObject<int32_t>();

    // The well formed request, it reaches SessionStub::BatchPendingSessionsActivation.
    BatchActivationParams wellFormed = params;
    wellFormed.infoCount = ClampBatchCount(infoCount);
    wellFormed.configCount = ClampBatchCount(configCount);
    wellFormed.writtenInfoCount = wellFormed.infoCount;
    wellFormed.writtenConfigCount = wellFormed.configCount;
    wellFormed.hasCallerToken = false;
    wellFormed.hasStartSetting = false;
    wellFormed.hasStartWindowOption = false;
    SendBatchActivePendingSessionRequest(sessionStub, wellFormed);

    // The request whose counts are the fuzz ones, the counts that are out of
    // the range accepted by the stub are rejected before the lists are read.
    BatchActivationParams counted = params;
    counted.infoCount = infoCount;
    counted.configCount = configCount;
    counted.writtenInfoCount = ClampBatchCount(infoCount);
    counted.writtenConfigCount = ClampBatchCount(configCount);
    SendBatchActivePendingSessionRequest(sessionStub, counted);

    // The request whose optional fields are carried.
    BatchActivationParams optional = params;
    optional.infoCount = ClampBatchCount(infoCount);
    optional.configCount = ClampBatchCount(configCount);
    optional.writtenInfoCount = optional.infoCount;
    optional.writtenConfigCount = optional.configCount;
    optional.hasCallerToken = true;
    optional.hasStartSetting = true;
    optional.hasStartWindowOption = true;
    SendBatchActivePendingSessionRequest(sessionStub, optional);
}
} // namespace

void SessionStubBaseTest(sptr<Session> sessionStub, MessageParcel& parcel)
{
    MessageParcel reply;
    MessageOption option;
    parcel.RewindRead(0);
    sessionStub->OnRemoteRequest(static_cast<uint32_t>(Rosen::SessionInterfaceCode::TRANS_ID_CONNECT),
        parcel, reply, option);
    parcel.RewindRead(0);
    sessionStub->OnRemoteRequest(static_cast<uint32_t>(Rosen::SessionInterfaceCode::TRANS_ID_DISCONNECT),
        parcel, reply, option);
    parcel.RewindRead(0);
    sessionStub->OnRemoteRequest(static_cast<uint32_t>(Rosen::SessionInterfaceCode::TRANS_ID_FOREGROUND),
        parcel, reply, option);
    parcel.RewindRead(0);
    sessionStub->OnRemoteRequest(static_cast<uint32_t>(Rosen::SessionInterfaceCode::TRANS_ID_BACKGROUND),
        parcel, reply, option);
    parcel.RewindRead(0);
    sessionStub->OnRemoteRequest(static_cast<uint32_t>(Rosen::SessionInterfaceCode::TRANS_ID_SHOW),
        parcel, reply, option);
    parcel.RewindRead(0);
    sessionStub->OnRemoteRequest(static_cast<uint32_t>(Rosen::SessionInterfaceCode::TRANS_ID_HIDE),
        parcel, reply, option);
    parcel.RewindRead(0);
    sessionStub->OnRemoteRequest(
        static_cast<uint32_t>(Rosen::SessionInterfaceCode::TRANS_ID_CHANGE_SESSION_VISIBILITY_WITH_STATUS_BAR),
        parcel, reply, option);
    parcel.RewindRead(0);
    sessionStub->OnRemoteRequest(static_cast<uint32_t>(Rosen::SessionInterfaceCode::TRANS_ID_ACTIVE_PENDING_SESSION),
        parcel, reply, option);
    parcel.RewindRead(0);
    sessionStub->OnRemoteRequest(static_cast<uint32_t>(Rosen::SessionInterfaceCode::TRANS_ID_TERMINATE),
        parcel, reply, option);
    parcel.RewindRead(0);
    sessionStub->OnRemoteRequest(static_cast<uint32_t>(Rosen::SessionInterfaceCode::TRANS_ID_EXCEPTION),
        parcel, reply, option);
    parcel.RewindRead(0);
    sessionStub->OnRemoteRequest(static_cast<uint32_t>(Rosen::SessionInterfaceCode::TRANS_ID_NOTIFY_SNAPSHOT_UPDATE),
        parcel, reply, option);
    parcel.RewindRead(0);
    sessionStub->OnRemoteRequest(
        static_cast<uint32_t>(Rosen::SessionInterfaceCode::TRANS_ID_NOTIFY_WINDOW_ATTACH_STATE_LISTENER_REGISTERED),
        parcel, reply, option);
}

bool DoSomethingInterestingWithMyAPI(const uint8_t* data, size_t size)
{
    if (data == nullptr || size < DATA_MIN_SIZE) {
        return false;
    }

    MessageParcel parcel;

    parcel.WriteInterfaceToken(SessionStub::GetDescriptor());
    parcel.WriteBuffer(data, size);

    SessionInfo info;
    info.abilityName_ = "stubConnectFuzzTest";
    info.bundleName_ = "stubConnectFuzzTest";
    sptr<Session> sessionStub = new (std::nothrow) Session(info);
    if (sessionStub == nullptr) {
        return false;
    }

    SessionStubBaseTest(sessionStub, parcel);

    BatchActivePendingSessionTest(sessionStub, data, size);

    return true;
}
} // namespace.OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    /* Run your code on data */
    OHOS::DoSomethingInterestingWithMyAPI(data, size);
    return 0;
}
