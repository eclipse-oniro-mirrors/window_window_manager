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
 * The colour settings of the built-in screen: the colour gamut, the gamut map, the pixel format,
 * the HDR format and the colour space. DMS passes them to RenderService, which knows what a screen
 * supports and what it uses. The tests describe a screen to the replacement of RenderService
 * (RsStub), and read what DMS passed to it.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "caller_identity.h"
#include "dms_host_test_base.h"
#include "graphic_2d/rs_stub.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DmsHostTestBase;
using DmsHostTest::RsStub;

namespace {
constexpr ScreenId BUILT_IN_SCREEN_ID = 0;
// A screen that does not exist.
constexpr ScreenId UNKNOWN_SCREEN_ID = 7;
// What RenderService answers when it cannot reach the screen.
constexpr int32_t RENDER_SERVICE_ERROR = static_cast<int32_t>(StatusCode::RS_CONNECTION_ERROR);

// What RenderService passed to the last call with the given name for the built-in screen, as the
// first argument. The test fails when DMS made no such call.
int64_t ArgumentOf(const char* name)
{
    const RsStub::Call* call = RsStub::Instance().LastCall(name, BUILT_IN_SCREEN_ID);
    EXPECT_NE(call, nullptr) << "DMS did not call RenderService." << name << " for the built-in screen";
    return call == nullptr ? -1 : call->arg0;
}
} // namespace

// A phone whose screen supports three colour gamuts.
class ColorGamutTest : public DmsHostTestBase {
protected:
    void ConfigureDms() override
    {
        DmsHostTestBase::ConfigureDms();
        RsStub::Instance().supportedColorGamuts[BUILT_IN_SCREEN_ID] = {
            COLOR_GAMUT_NATIVE, COLOR_GAMUT_DCI_P3, COLOR_GAMUT_BT2020
        };
    }

    // The colour gamut that DMS answers for the built-in screen.
    ScreenColorGamut AnsweredGamut() const
    {
        ScreenColorGamut gamut = COLOR_GAMUT_INVALID;
        EXPECT_EQ(Dms().GetScreenColorGamut(BUILT_IN_SCREEN_ID, gamut), DMError::DM_OK);
        return gamut;
    }
};

/**
 * @tc.name: AnswersTheGamutsThatRenderServiceReports
 * @tc.desc: DMS answers the colour gamuts that the built-in screen supports, as RenderService
 *           reports them
 * @tc.type: FUNC
 */
HWTEST_F(ColorGamutTest, AnswersTheGamutsThatRenderServiceReports, TestSize.Level1)
{
    std::vector<ScreenColorGamut> gamuts;

    EXPECT_EQ(Dms().GetScreenSupportedColorGamuts(BUILT_IN_SCREEN_ID, gamuts), DMError::DM_OK);
    EXPECT_EQ(gamuts, (std::vector<ScreenColorGamut>{ COLOR_GAMUT_NATIVE, COLOR_GAMUT_DCI_P3, COLOR_GAMUT_BT2020 }));
}

/**
 * @tc.name: AnswersTheNativeGamutAndAConstantGamutMapByDefault
 * @tc.desc: Before a client sets the colour gamut and the gamut map, DMS answers that the built-in
 *           screen uses its native gamut and a constant gamut map
 * @tc.type: FUNC
 */
HWTEST_F(ColorGamutTest, AnswersTheNativeGamutAndAConstantGamutMapByDefault, TestSize.Level1)
{
    ScreenGamutMap gamutMap = GAMUT_MAP_HDR_EXTENSION;

    EXPECT_EQ(AnsweredGamut(), COLOR_GAMUT_NATIVE);
    EXPECT_EQ(Dms().GetScreenGamutMap(BUILT_IN_SCREEN_ID, gamutMap), DMError::DM_OK);
    EXPECT_EQ(gamutMap, GAMUT_MAP_CONSTANT);
}

/**
 * @tc.name: SetsTheGamutOfTheScreen
 * @tc.desc: A client picks the second gamut that the built-in screen supports. DMS passes the
 *           index of the gamut to RenderService and answers the gamut from then on
 * @tc.type: FUNC
 */
HWTEST_F(ColorGamutTest, SetsTheGamutOfTheScreen, TestSize.Level1)
{
    const int32_t index = 1;

    EXPECT_EQ(Dms().SetScreenColorGamut(BUILT_IN_SCREEN_ID, index), DMError::DM_OK);

    EXPECT_EQ(ArgumentOf("SetScreenColorGamut"), index);
    EXPECT_EQ(AnsweredGamut(), COLOR_GAMUT_DCI_P3);
}

/**
 * @tc.name: AnswersErrorForGamutIndexThatIsNotSupported
 * @tc.desc: DMS answers an error when a client picks a gamut with an index that is negative or
 *           beyond the gamuts that the screen supports, and does not pass it to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(ColorGamutTest, AnswersErrorForGamutIndexThatIsNotSupported, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetScreenColorGamut(BUILT_IN_SCREEN_ID, -1), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().SetScreenColorGamut(BUILT_IN_SCREEN_ID, 3), DMError::DM_ERROR_INVALID_PARAM);

    EXPECT_FALSE(RsStub::Instance().HasCall("SetScreenColorGamut", BUILT_IN_SCREEN_ID));
}

/**
 * @tc.name: AnswersErrorWhenRenderServiceCannotListTheGamuts
 * @tc.desc: DMS answers an error when RenderService cannot report the gamuts that the screen
 *           supports, and therefore also when a client picks a gamut
 * @tc.type: FUNC
 */
HWTEST_F(ColorGamutTest, AnswersErrorWhenRenderServiceCannotListTheGamuts, TestSize.Level1)
{
    RsStub::Instance().SetResult("GetScreenSupportedColorGamuts", RENDER_SERVICE_ERROR);
    std::vector<ScreenColorGamut> gamuts;

    EXPECT_EQ(Dms().GetScreenSupportedColorGamuts(BUILT_IN_SCREEN_ID, gamuts), DMError::DM_ERROR_RENDER_SERVICE_FAILED);
    EXPECT_EQ(Dms().SetScreenColorGamut(BUILT_IN_SCREEN_ID, 1), DMError::DM_ERROR_RENDER_SERVICE_FAILED);
    EXPECT_FALSE(RsStub::Instance().HasCall("SetScreenColorGamut", BUILT_IN_SCREEN_ID));
    EXPECT_EQ(AnsweredGamut(), COLOR_GAMUT_NATIVE);
}

/**
 * @tc.name: KeepsTheGamutWhenRenderServiceCannotSetIt
 * @tc.desc: DMS answers an error when RenderService cannot set the gamut, and goes on answering
 *           the gamut that the screen used
 * @tc.type: FUNC
 */
HWTEST_F(ColorGamutTest, KeepsTheGamutWhenRenderServiceCannotSetIt, TestSize.Level1)
{
    RsStub::Instance().SetResult("SetScreenColorGamut", RENDER_SERVICE_ERROR);

    EXPECT_EQ(Dms().SetScreenColorGamut(BUILT_IN_SCREEN_ID, 1), DMError::DM_ERROR_RENDER_SERVICE_FAILED);

    EXPECT_EQ(AnsweredGamut(), COLOR_GAMUT_NATIVE);
}

/**
 * @tc.name: AnswersErrorWhenRenderServiceCannotAnswerTheGamut
 * @tc.desc: DMS answers an error when RenderService cannot report the gamut or the gamut map of
 *           the screen
 * @tc.type: FUNC
 */
HWTEST_F(ColorGamutTest, AnswersErrorWhenRenderServiceCannotAnswerTheGamut, TestSize.Level1)
{
    RsStub::Instance().SetResult("GetScreenColorGamut", RENDER_SERVICE_ERROR);
    RsStub::Instance().SetResult("GetScreenGamutMap", RENDER_SERVICE_ERROR);
    ScreenColorGamut gamut = COLOR_GAMUT_INVALID;
    ScreenGamutMap gamutMap = GAMUT_MAP_EXTENSION;

    EXPECT_EQ(Dms().GetScreenColorGamut(BUILT_IN_SCREEN_ID, gamut), DMError::DM_ERROR_RENDER_SERVICE_FAILED);
    EXPECT_EQ(Dms().GetScreenGamutMap(BUILT_IN_SCREEN_ID, gamutMap), DMError::DM_ERROR_RENDER_SERVICE_FAILED);
}

/**
 * @tc.name: AnswersErrorForInvalidScreenId
 * @tc.desc: DMS answers an error for the gamut requests about SCREEN_ID_INVALID, and passes
 *           nothing to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(ColorGamutTest, AnswersErrorForInvalidScreenId, TestSize.Level1)
{
    std::vector<ScreenColorGamut> gamuts;
    ScreenColorGamut gamut = COLOR_GAMUT_INVALID;
    ScreenGamutMap gamutMap = GAMUT_MAP_EXTENSION;

    EXPECT_EQ(Dms().GetScreenSupportedColorGamuts(SCREEN_ID_INVALID, gamuts), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().GetScreenColorGamut(SCREEN_ID_INVALID, gamut), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().SetScreenColorGamut(SCREEN_ID_INVALID, 1), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().GetScreenGamutMap(SCREEN_ID_INVALID, gamutMap), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().SetScreenGamutMap(SCREEN_ID_INVALID, GAMUT_MAP_EXTENSION), DMError::DM_ERROR_INVALID_PARAM);

    EXPECT_FALSE(RsStub::Instance().HasCall("SetScreenColorGamut", SCREEN_ID_INVALID));
    EXPECT_FALSE(RsStub::Instance().HasCall("SetScreenGamutMap", SCREEN_ID_INVALID));
}

/**
 * @tc.name: AnswersErrorForUnknownScreen
 * @tc.desc: DMS answers an error for the gamut requests about a screen that does not exist
 * @tc.type: FUNC
 */
HWTEST_F(ColorGamutTest, AnswersErrorForUnknownScreen, TestSize.Level1)
{
    std::vector<ScreenColorGamut> gamuts;
    ScreenColorGamut gamut = COLOR_GAMUT_INVALID;
    ScreenGamutMap gamutMap = GAMUT_MAP_EXTENSION;

    EXPECT_EQ(Dms().GetScreenSupportedColorGamuts(UNKNOWN_SCREEN_ID, gamuts), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().GetScreenColorGamut(UNKNOWN_SCREEN_ID, gamut), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().SetScreenColorGamut(UNKNOWN_SCREEN_ID, 1), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().GetScreenGamutMap(UNKNOWN_SCREEN_ID, gamutMap), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().SetScreenGamutMap(UNKNOWN_SCREEN_ID, GAMUT_MAP_EXTENSION), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: SetsTheGamutMapOfTheScreen
 * @tc.desc: A client picks another gamut map for the built-in screen. DMS passes it to
 *           RenderService and answers it from then on
 * @tc.type: FUNC
 */
HWTEST_F(ColorGamutTest, SetsTheGamutMapOfTheScreen, TestSize.Level1)
{
    ScreenGamutMap gamutMap = GAMUT_MAP_CONSTANT;

    EXPECT_EQ(Dms().SetScreenGamutMap(BUILT_IN_SCREEN_ID, GAMUT_MAP_EXTENSION), DMError::DM_OK);

    EXPECT_EQ(ArgumentOf("SetScreenGamutMap"), static_cast<int64_t>(GAMUT_MAP_EXTENSION));
    EXPECT_EQ(Dms().GetScreenGamutMap(BUILT_IN_SCREEN_ID, gamutMap), DMError::DM_OK);
    EXPECT_EQ(gamutMap, GAMUT_MAP_EXTENSION);
}

/**
 * @tc.name: AnswersErrorForGamutMapThatDoesNotExist
 * @tc.desc: DMS answers an error when a client picks a gamut map that is beyond the maps that
 *           exist, and does not pass it to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(ColorGamutTest, AnswersErrorForGamutMapThatDoesNotExist, TestSize.Level1)
{
    const ScreenGamutMap noSuchMap = static_cast<ScreenGamutMap>(GAMUT_MAP_HDR_EXTENSION + 1);

    EXPECT_EQ(Dms().SetScreenGamutMap(BUILT_IN_SCREEN_ID, noSuchMap), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_FALSE(RsStub::Instance().HasCall("SetScreenGamutMap", BUILT_IN_SCREEN_ID));
}

/**
 * @tc.name: KeepsTheGamutMapWhenRenderServiceCannotSetIt
 * @tc.desc: DMS answers an error when RenderService cannot set the gamut map, and goes on
 *           answering the map that the screen used
 * @tc.type: FUNC
 */
HWTEST_F(ColorGamutTest, KeepsTheGamutMapWhenRenderServiceCannotSetIt, TestSize.Level1)
{
    RsStub::Instance().SetResult("SetScreenGamutMap", RENDER_SERVICE_ERROR);
    ScreenGamutMap gamutMap = GAMUT_MAP_EXTENSION;

    EXPECT_EQ(Dms().SetScreenGamutMap(BUILT_IN_SCREEN_ID, GAMUT_MAP_EXTENSION),
        DMError::DM_ERROR_RENDER_SERVICE_FAILED);

    EXPECT_EQ(Dms().GetScreenGamutMap(BUILT_IN_SCREEN_ID, gamutMap), DMError::DM_OK);
    EXPECT_EQ(gamutMap, GAMUT_MAP_CONSTANT);
}

/**
 * @tc.name: AnswersErrorToNonSystemCaller
 * @tc.desc: DMS answers an error when a caller that is not a system application asks for the
 *           gamuts that the screen supports, or sets the gamut or the gamut map
 * @tc.type: FUNC
 */
HWTEST_F(ColorGamutTest, AnswersErrorToNonSystemCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    std::vector<ScreenColorGamut> gamuts;

    EXPECT_EQ(Dms().GetScreenSupportedColorGamuts(BUILT_IN_SCREEN_ID, gamuts), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_EQ(Dms().SetScreenColorGamut(BUILT_IN_SCREEN_ID, 1), DMError::DM_ERROR_NOT_SYSTEM_APP);
    EXPECT_EQ(Dms().SetScreenGamutMap(BUILT_IN_SCREEN_ID, GAMUT_MAP_EXTENSION), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: AnswersTheGamutAndTheGamutMapToEveryCaller
 * @tc.desc: DMS answers the gamut and the gamut map of the screen to every caller, also to one
 *           that is not a system application
 * @tc.type: FUNC
 */
HWTEST_F(ColorGamutTest, AnswersTheGamutAndTheGamutMapToEveryCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    ScreenColorGamut gamut = COLOR_GAMUT_INVALID;
    ScreenGamutMap gamutMap = GAMUT_MAP_EXTENSION;

    EXPECT_EQ(Dms().GetScreenColorGamut(BUILT_IN_SCREEN_ID, gamut), DMError::DM_OK);
    EXPECT_EQ(gamut, COLOR_GAMUT_NATIVE);
    EXPECT_EQ(Dms().GetScreenGamutMap(BUILT_IN_SCREEN_ID, gamutMap), DMError::DM_OK);
    EXPECT_EQ(gamutMap, GAMUT_MAP_CONSTANT);
}

/**
 * @tc.name: SetsTheGamutForTheDebugDaemon
 * @tc.desc: DMS sets the gamut and the gamut map for the daemon of the debugging connection,
 *           which is not a system application
 * @tc.type: FUNC
 */
HWTEST_F(ColorGamutTest, SetsTheGamutForTheDebugDaemon, TestSize.Level1)
{
    const CallerScope caller(CallerKind::HDCD);

    EXPECT_EQ(Dms().SetScreenColorGamut(BUILT_IN_SCREEN_ID, 1), DMError::DM_OK);
    EXPECT_EQ(Dms().SetScreenGamutMap(BUILT_IN_SCREEN_ID, GAMUT_MAP_EXTENSION), DMError::DM_OK);
}

/**
 * @tc.name: AppliesTheColourTransform
 * @tc.desc: A client asks DMS to apply the colour transform of the built-in screen. DMS accepts
 *           without asking RenderService
 * @tc.type: FUNC
 */
HWTEST_F(ColorGamutTest, AppliesTheColourTransform, TestSize.Level1)
{
    const size_t callsBefore = RsStub::Instance().calls.size();

    EXPECT_EQ(Dms().SetScreenColorTransform(BUILT_IN_SCREEN_ID), DMError::DM_OK);

    EXPECT_EQ(RsStub::Instance().calls.size(), callsBefore);
}

/**
 * @tc.name: AnswersErrorForTransformOfAScreenThatDoesNotExist
 * @tc.desc: DMS answers an error when a client asks for the colour transform of SCREEN_ID_INVALID
 *           or of a screen that does not exist
 * @tc.type: FUNC
 */
HWTEST_F(ColorGamutTest, AnswersErrorForTransformOfAScreenThatDoesNotExist, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetScreenColorTransform(SCREEN_ID_INVALID), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().SetScreenColorTransform(UNKNOWN_SCREEN_ID), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: RefusesTheColourTransformToNonSystemCaller
 * @tc.desc: DMS answers an error when a caller that is not a system application asks for the
 *           colour transform of a screen
 * @tc.type: FUNC
 */
HWTEST_F(ColorGamutTest, RefusesTheColourTransformToNonSystemCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().SetScreenColorTransform(BUILT_IN_SCREEN_ID), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

// A phone. RenderService reports what pixel format the built-in screen uses.
class PixelFormatTest : public DmsHostTestBase {
protected:
    // The pixel format that DMS answers for the built-in screen.
    GraphicPixelFormat AnsweredFormat() const
    {
        GraphicPixelFormat format = GraphicPixelFormat{};
        EXPECT_EQ(Dms().GetPixelFormat(BUILT_IN_SCREEN_ID, format), DMError::DM_OK);
        return format;
    }
};

/**
 * @tc.name: AnswersTheFormatThatRenderServiceReports
 * @tc.desc: DMS answers the pixel format that RenderService reports for the built-in screen
 * @tc.type: FUNC
 */
HWTEST_F(PixelFormatTest, AnswersTheFormatThatRenderServiceReports, TestSize.Level1)
{
    RsStub::Instance().pixelFormats[BUILT_IN_SCREEN_ID] = GRAPHIC_PIXEL_FMT_RGB_565;

    EXPECT_EQ(AnsweredFormat(), GRAPHIC_PIXEL_FMT_RGB_565);
}

/**
 * @tc.name: SetsTheFormatOfTheScreen
 * @tc.desc: A client picks a pixel format for the built-in screen. DMS passes it to RenderService
 *           and answers it from then on
 * @tc.type: FUNC
 */
HWTEST_F(PixelFormatTest, SetsTheFormatOfTheScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetPixelFormat(BUILT_IN_SCREEN_ID, GRAPHIC_PIXEL_FMT_RGBA_8888), DMError::DM_OK);

    EXPECT_EQ(ArgumentOf("SetPixelFormat"), static_cast<int64_t>(GRAPHIC_PIXEL_FMT_RGBA_8888));
    EXPECT_EQ(AnsweredFormat(), GRAPHIC_PIXEL_FMT_RGBA_8888);
}

/**
 * @tc.name: AnswersErrorForFormatThatDoesNotExist
 * @tc.desc: DMS answers an error when a client picks a pixel format beyond the formats that
 *           exist, and does not pass it to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(PixelFormatTest, AnswersErrorForFormatThatDoesNotExist, TestSize.Level1)
{
    const GraphicPixelFormat noSuchFormat = static_cast<GraphicPixelFormat>(GRAPHIC_PIXEL_FMT_VENDER_MASK + 1);

    EXPECT_EQ(Dms().SetPixelFormat(BUILT_IN_SCREEN_ID, noSuchFormat), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_FALSE(RsStub::Instance().HasCall("SetPixelFormat", BUILT_IN_SCREEN_ID));
}

/**
 * @tc.name: KeepsTheFormatWhenRenderServiceCannotSetIt
 * @tc.desc: DMS answers an error when RenderService cannot set the pixel format, and goes on
 *           answering the format that the screen used
 * @tc.type: FUNC
 */
HWTEST_F(PixelFormatTest, KeepsTheFormatWhenRenderServiceCannotSetIt, TestSize.Level1)
{
    RsStub::Instance().pixelFormats[BUILT_IN_SCREEN_ID] = GRAPHIC_PIXEL_FMT_RGB_565;
    RsStub::Instance().SetResult("SetPixelFormat", RENDER_SERVICE_ERROR);

    EXPECT_EQ(Dms().SetPixelFormat(BUILT_IN_SCREEN_ID, GRAPHIC_PIXEL_FMT_RGBA_8888),
        DMError::DM_ERROR_RENDER_SERVICE_FAILED);
    EXPECT_EQ(AnsweredFormat(), GRAPHIC_PIXEL_FMT_RGB_565);
}

/**
 * @tc.name: AnswersErrorWhenRenderServiceCannotAnswerTheFormat
 * @tc.desc: DMS answers an error when RenderService cannot report the pixel format of the screen
 * @tc.type: FUNC
 */
HWTEST_F(PixelFormatTest, AnswersErrorWhenRenderServiceCannotAnswerTheFormat, TestSize.Level1)
{
    RsStub::Instance().SetResult("GetPixelFormat", RENDER_SERVICE_ERROR);
    GraphicPixelFormat format = GraphicPixelFormat{};

    EXPECT_EQ(Dms().GetPixelFormat(BUILT_IN_SCREEN_ID, format), DMError::DM_ERROR_RENDER_SERVICE_FAILED);
}

/**
 * @tc.name: AnswersErrorForInvalidScreenId
 * @tc.desc: DMS answers an error for the pixel format requests about SCREEN_ID_INVALID
 * @tc.type: FUNC
 */
HWTEST_F(PixelFormatTest, AnswersErrorForInvalidScreenId, TestSize.Level1)
{
    GraphicPixelFormat format = GraphicPixelFormat{};

    EXPECT_EQ(Dms().GetPixelFormat(SCREEN_ID_INVALID, format), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().SetPixelFormat(SCREEN_ID_INVALID, GRAPHIC_PIXEL_FMT_RGBA_8888), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersErrorForUnknownScreen
 * @tc.desc: DMS answers an error for the pixel format requests about a screen that does not exist
 * @tc.type: FUNC
 */
HWTEST_F(PixelFormatTest, AnswersErrorForUnknownScreen, TestSize.Level1)
{
    GraphicPixelFormat format = GraphicPixelFormat{};

    EXPECT_EQ(Dms().GetPixelFormat(UNKNOWN_SCREEN_ID, format), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().SetPixelFormat(UNKNOWN_SCREEN_ID, GRAPHIC_PIXEL_FMT_RGBA_8888), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersErrorToNonSystemCaller
 * @tc.desc: DMS answers an error when a caller that is not a system application sets the pixel
 *           format of the screen
 * @tc.type: FUNC
 */
HWTEST_F(PixelFormatTest, AnswersErrorToNonSystemCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().SetPixelFormat(BUILT_IN_SCREEN_ID, GRAPHIC_PIXEL_FMT_RGBA_8888), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: AnswersTheFormatToEveryCaller
 * @tc.desc: DMS answers the pixel format of the screen to every caller, also to one that is not a
 *           system application
 * @tc.type: FUNC
 */
HWTEST_F(PixelFormatTest, AnswersTheFormatToEveryCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(AnsweredFormat(), GraphicPixelFormat{});
}

// A phone whose screen supports two HDR formats.
class HdrFormatTest : public DmsHostTestBase {
protected:
    void ConfigureDms() override
    {
        DmsHostTestBase::ConfigureDms();
        RsStub::Instance().supportedHdrFormats[BUILT_IN_SCREEN_ID] = { VIDEO_HLG, VIDEO_HDR10 };
    }

    // The HDR format that DMS answers for the built-in screen.
    ScreenHDRFormat AnsweredFormat() const
    {
        ScreenHDRFormat format = NOT_SUPPORT_HDR;
        EXPECT_EQ(Dms().GetScreenHDRFormat(BUILT_IN_SCREEN_ID, format), DMError::DM_OK);
        return format;
    }
};

/**
 * @tc.name: AnswersTheFormatsThatRenderServiceReports
 * @tc.desc: DMS answers the HDR formats that the built-in screen supports, as RenderService
 *           reports them
 * @tc.type: FUNC
 */
HWTEST_F(HdrFormatTest, AnswersTheFormatsThatRenderServiceReports, TestSize.Level1)
{
    std::vector<ScreenHDRFormat> formats;

    EXPECT_EQ(Dms().GetSupportedHDRFormats(BUILT_IN_SCREEN_ID, formats), DMError::DM_OK);
    EXPECT_EQ(formats, (std::vector<ScreenHDRFormat>{ VIDEO_HLG, VIDEO_HDR10 }));
}

/**
 * @tc.name: AnswersThatHdrIsNotSupportedByDefault
 * @tc.desc: Before a client sets the HDR format, DMS answers that the built-in screen does not
 *           show HDR content
 * @tc.type: FUNC
 */
HWTEST_F(HdrFormatTest, AnswersThatHdrIsNotSupportedByDefault, TestSize.Level1)
{
    EXPECT_EQ(AnsweredFormat(), NOT_SUPPORT_HDR);
}

/**
 * @tc.name: SetsTheFormatOfTheScreen
 * @tc.desc: A client picks the second HDR format that the built-in screen supports. DMS passes
 *           the index of the format to RenderService and answers the format from then on
 * @tc.type: FUNC
 */
HWTEST_F(HdrFormatTest, SetsTheFormatOfTheScreen, TestSize.Level1)
{
    const int32_t index = 1;

    EXPECT_EQ(Dms().SetScreenHDRFormat(BUILT_IN_SCREEN_ID, index), DMError::DM_OK);

    EXPECT_EQ(ArgumentOf("SetScreenHDRFormat"), index);
    EXPECT_EQ(AnsweredFormat(), VIDEO_HDR10);
}

/**
 * @tc.name: AnswersErrorForFormatIndexThatIsNotSupported
 * @tc.desc: DMS answers an error when a client picks an HDR format with an index that is negative
 *           or beyond the formats that the screen supports, and does not pass it to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(HdrFormatTest, AnswersErrorForFormatIndexThatIsNotSupported, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetScreenHDRFormat(BUILT_IN_SCREEN_ID, -1), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().SetScreenHDRFormat(BUILT_IN_SCREEN_ID, 2), DMError::DM_ERROR_INVALID_PARAM);

    EXPECT_FALSE(RsStub::Instance().HasCall("SetScreenHDRFormat", BUILT_IN_SCREEN_ID));
}

/**
 * @tc.name: AnswersErrorWhenRenderServiceCannotListTheFormats
 * @tc.desc: DMS answers an error when RenderService cannot report the HDR formats that the screen
 *           supports, and therefore also when a client picks a format
 * @tc.type: FUNC
 */
HWTEST_F(HdrFormatTest, AnswersErrorWhenRenderServiceCannotListTheFormats, TestSize.Level1)
{
    RsStub::Instance().SetResult("GetScreenSupportedHDRFormats", RENDER_SERVICE_ERROR);
    std::vector<ScreenHDRFormat> formats;

    EXPECT_EQ(Dms().GetSupportedHDRFormats(BUILT_IN_SCREEN_ID, formats), DMError::DM_ERROR_RENDER_SERVICE_FAILED);
    EXPECT_EQ(Dms().SetScreenHDRFormat(BUILT_IN_SCREEN_ID, 1), DMError::DM_ERROR_RENDER_SERVICE_FAILED);
    EXPECT_FALSE(RsStub::Instance().HasCall("SetScreenHDRFormat", BUILT_IN_SCREEN_ID));
}

/**
 * @tc.name: KeepsTheFormatWhenRenderServiceCannotSetIt
 * @tc.desc: DMS answers an error when RenderService cannot set the HDR format, and goes on
 *           answering the format that the screen used
 * @tc.type: FUNC
 */
HWTEST_F(HdrFormatTest, KeepsTheFormatWhenRenderServiceCannotSetIt, TestSize.Level1)
{
    RsStub::Instance().SetResult("SetScreenHDRFormat", RENDER_SERVICE_ERROR);

    EXPECT_EQ(Dms().SetScreenHDRFormat(BUILT_IN_SCREEN_ID, 1), DMError::DM_ERROR_RENDER_SERVICE_FAILED);

    EXPECT_EQ(AnsweredFormat(), NOT_SUPPORT_HDR);
}

/**
 * @tc.name: AnswersErrorWhenRenderServiceCannotAnswerTheFormat
 * @tc.desc: DMS answers an error when RenderService cannot report the HDR format of the screen
 * @tc.type: FUNC
 */
HWTEST_F(HdrFormatTest, AnswersErrorWhenRenderServiceCannotAnswerTheFormat, TestSize.Level1)
{
    RsStub::Instance().SetResult("GetScreenHDRFormat", RENDER_SERVICE_ERROR);
    ScreenHDRFormat format = NOT_SUPPORT_HDR;

    EXPECT_EQ(Dms().GetScreenHDRFormat(BUILT_IN_SCREEN_ID, format), DMError::DM_ERROR_RENDER_SERVICE_FAILED);
}

/**
 * @tc.name: AnswersErrorForInvalidScreenId
 * @tc.desc: DMS answers an error for the HDR requests about SCREEN_ID_INVALID
 * @tc.type: FUNC
 */
HWTEST_F(HdrFormatTest, AnswersErrorForInvalidScreenId, TestSize.Level1)
{
    std::vector<ScreenHDRFormat> formats;
    ScreenHDRFormat format = NOT_SUPPORT_HDR;

    EXPECT_EQ(Dms().GetSupportedHDRFormats(SCREEN_ID_INVALID, formats), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().GetScreenHDRFormat(SCREEN_ID_INVALID, format), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().SetScreenHDRFormat(SCREEN_ID_INVALID, 1), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersErrorForUnknownScreen
 * @tc.desc: DMS answers an error for the HDR requests about a screen that does not exist
 * @tc.type: FUNC
 */
HWTEST_F(HdrFormatTest, AnswersErrorForUnknownScreen, TestSize.Level1)
{
    std::vector<ScreenHDRFormat> formats;
    ScreenHDRFormat format = NOT_SUPPORT_HDR;

    EXPECT_EQ(Dms().GetSupportedHDRFormats(UNKNOWN_SCREEN_ID, formats), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().GetScreenHDRFormat(UNKNOWN_SCREEN_ID, format), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().SetScreenHDRFormat(UNKNOWN_SCREEN_ID, 1), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersErrorToNonSystemCaller
 * @tc.desc: DMS answers an error when a caller that is not a system application sets the HDR
 *           format of the screen
 * @tc.type: FUNC
 */
HWTEST_F(HdrFormatTest, AnswersErrorToNonSystemCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().SetScreenHDRFormat(BUILT_IN_SCREEN_ID, 1), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: AnswersTheFormatToEveryCaller
 * @tc.desc: DMS answers the HDR formats of the screen to every caller, also to one that is not a
 *           system application
 * @tc.type: FUNC
 */
HWTEST_F(HdrFormatTest, AnswersTheFormatToEveryCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    std::vector<ScreenHDRFormat> formats;

    EXPECT_EQ(Dms().GetSupportedHDRFormats(BUILT_IN_SCREEN_ID, formats), DMError::DM_OK);
    EXPECT_EQ(formats.size(), 2u);
    EXPECT_EQ(AnsweredFormat(), NOT_SUPPORT_HDR);
}

// A phone whose screen supports two colour spaces.
class ColorSpaceTest : public DmsHostTestBase {
protected:
    void ConfigureDms() override
    {
        DmsHostTestBase::ConfigureDms();
        RsStub::Instance().supportedColorSpaces[BUILT_IN_SCREEN_ID] = {
            GRAPHIC_CM_BT709_FULL, GRAPHIC_CM_BT2020_PQ_FULL };
    }

    // The colour space that DMS answers for the built-in screen.
    GraphicCM_ColorSpaceType AnsweredColorSpace() const
    {
        GraphicCM_ColorSpaceType colorSpace = GRAPHIC_CM_BT2020_PQ_FULL;
        EXPECT_EQ(Dms().GetScreenColorSpace(BUILT_IN_SCREEN_ID, colorSpace), DMError::DM_OK);
        return colorSpace;
    }
};

/**
 * @tc.name: AnswersTheColorSpacesThatRenderServiceReports
 * @tc.desc: DMS answers the colour spaces that the built-in screen supports, as RenderService
 *           reports them
 * @tc.type: FUNC
 */
HWTEST_F(ColorSpaceTest, AnswersTheColorSpacesThatRenderServiceReports, TestSize.Level1)
{
    std::vector<GraphicCM_ColorSpaceType> colorSpaces;

    EXPECT_EQ(Dms().GetSupportedColorSpaces(BUILT_IN_SCREEN_ID, colorSpaces), DMError::DM_OK);
    EXPECT_EQ(colorSpaces, (std::vector<GraphicCM_ColorSpaceType>{ GRAPHIC_CM_BT709_FULL, GRAPHIC_CM_BT2020_PQ_FULL }));
}

/**
 * @tc.name: AnswersNoColorSpaceByDefault
 * @tc.desc: Before a client sets the colour space, DMS answers no colour space for the built-in
 *           screen
 * @tc.type: FUNC
 */
HWTEST_F(ColorSpaceTest, AnswersNoColorSpaceByDefault, TestSize.Level1)
{
    EXPECT_EQ(AnsweredColorSpace(), GRAPHIC_CM_COLORSPACE_NONE);
}

/**
 * @tc.name: SetsTheColorSpaceOfTheScreen
 * @tc.desc: A client picks a colour space for the built-in screen. DMS passes it to RenderService
 *           and answers it from then on
 * @tc.type: FUNC
 */
HWTEST_F(ColorSpaceTest, SetsTheColorSpaceOfTheScreen, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetScreenColorSpace(BUILT_IN_SCREEN_ID, GRAPHIC_CM_BT2020_PQ_FULL), DMError::DM_OK);

    EXPECT_EQ(ArgumentOf("SetScreenColorSpace"), static_cast<int64_t>(GRAPHIC_CM_BT2020_PQ_FULL));
    EXPECT_EQ(AnsweredColorSpace(), GRAPHIC_CM_BT2020_PQ_FULL);
}

/**
 * @tc.name: AnswersErrorForColorSpaceThatDoesNotExist
 * @tc.desc: DMS answers an error when a client picks a colour space that is negative, and does
 *           not pass it to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(ColorSpaceTest, AnswersErrorForColorSpaceThatDoesNotExist, TestSize.Level1)
{
    const GraphicCM_ColorSpaceType noSuchColorSpace = static_cast<GraphicCM_ColorSpaceType>(-1);

    EXPECT_EQ(Dms().SetScreenColorSpace(BUILT_IN_SCREEN_ID, noSuchColorSpace), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_FALSE(RsStub::Instance().HasCall("SetScreenColorSpace", BUILT_IN_SCREEN_ID));
}

/**
 * @tc.name: AnswersErrorWhenRenderServiceCannotListTheColorSpaces
 * @tc.desc: DMS answers an error when RenderService cannot report the colour spaces that the
 *           screen supports
 * @tc.type: FUNC
 */
HWTEST_F(ColorSpaceTest, AnswersErrorWhenRenderServiceCannotListTheColorSpaces, TestSize.Level1)
{
    RsStub::Instance().SetResult("GetScreenSupportedColorSpaces", RENDER_SERVICE_ERROR);
    std::vector<GraphicCM_ColorSpaceType> colorSpaces;

    EXPECT_EQ(Dms().GetSupportedColorSpaces(BUILT_IN_SCREEN_ID, colorSpaces), DMError::DM_ERROR_RENDER_SERVICE_FAILED);
}

/**
 * @tc.name: KeepsTheColorSpaceWhenRenderServiceCannotSetIt
 * @tc.desc: DMS answers an error when RenderService cannot set the colour space, and goes on
 *           answering the colour space that the screen used
 * @tc.type: FUNC
 */
HWTEST_F(ColorSpaceTest, KeepsTheColorSpaceWhenRenderServiceCannotSetIt, TestSize.Level1)
{
    RsStub::Instance().SetResult("SetScreenColorSpace", RENDER_SERVICE_ERROR);

    EXPECT_EQ(Dms().SetScreenColorSpace(BUILT_IN_SCREEN_ID, GRAPHIC_CM_BT2020_PQ_FULL),
        DMError::DM_ERROR_RENDER_SERVICE_FAILED);

    EXPECT_EQ(AnsweredColorSpace(), GRAPHIC_CM_COLORSPACE_NONE);
}

/**
 * @tc.name: AnswersErrorWhenRenderServiceCannotAnswerTheColorSpace
 * @tc.desc: DMS answers an error when RenderService cannot report the colour space of the screen
 * @tc.type: FUNC
 */
HWTEST_F(ColorSpaceTest, AnswersErrorWhenRenderServiceCannotAnswerTheColorSpace, TestSize.Level1)
{
    RsStub::Instance().SetResult("GetScreenColorSpace", RENDER_SERVICE_ERROR);
    GraphicCM_ColorSpaceType colorSpace = GRAPHIC_CM_COLORSPACE_NONE;

    EXPECT_EQ(Dms().GetScreenColorSpace(BUILT_IN_SCREEN_ID, colorSpace), DMError::DM_ERROR_RENDER_SERVICE_FAILED);
}

/**
 * @tc.name: AnswersErrorForInvalidScreenId
 * @tc.desc: DMS answers an error for the colour space requests about SCREEN_ID_INVALID
 * @tc.type: FUNC
 */
HWTEST_F(ColorSpaceTest, AnswersErrorForInvalidScreenId, TestSize.Level1)
{
    std::vector<GraphicCM_ColorSpaceType> colorSpaces;
    GraphicCM_ColorSpaceType colorSpace = GRAPHIC_CM_COLORSPACE_NONE;

    EXPECT_EQ(Dms().GetSupportedColorSpaces(SCREEN_ID_INVALID, colorSpaces), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().GetScreenColorSpace(SCREEN_ID_INVALID, colorSpace), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().SetScreenColorSpace(SCREEN_ID_INVALID, GRAPHIC_CM_BT709_FULL), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersErrorForUnknownScreen
 * @tc.desc: DMS answers an error for the colour space requests about a screen that does not exist
 * @tc.type: FUNC
 */
HWTEST_F(ColorSpaceTest, AnswersErrorForUnknownScreen, TestSize.Level1)
{
    std::vector<GraphicCM_ColorSpaceType> colorSpaces;
    GraphicCM_ColorSpaceType colorSpace = GRAPHIC_CM_COLORSPACE_NONE;

    EXPECT_EQ(Dms().GetSupportedColorSpaces(UNKNOWN_SCREEN_ID, colorSpaces), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().GetScreenColorSpace(UNKNOWN_SCREEN_ID, colorSpace), DMError::DM_ERROR_INVALID_PARAM);
    EXPECT_EQ(Dms().SetScreenColorSpace(UNKNOWN_SCREEN_ID, GRAPHIC_CM_BT709_FULL), DMError::DM_ERROR_INVALID_PARAM);
}

/**
 * @tc.name: AnswersErrorToNonSystemCaller
 * @tc.desc: DMS answers an error when a caller that is not a system application sets the colour
 *           space of the screen
 * @tc.type: FUNC
 */
HWTEST_F(ColorSpaceTest, AnswersErrorToNonSystemCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().SetScreenColorSpace(BUILT_IN_SCREEN_ID, GRAPHIC_CM_BT709_FULL), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: AnswersTheColorSpaceToEveryCaller
 * @tc.desc: DMS answers the colour spaces of the screen to every caller, also to one that is not
 *           a system application
 * @tc.type: FUNC
 */
HWTEST_F(ColorSpaceTest, AnswersTheColorSpaceToEveryCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);
    std::vector<GraphicCM_ColorSpaceType> colorSpaces;

    EXPECT_EQ(Dms().GetSupportedColorSpaces(BUILT_IN_SCREEN_ID, colorSpaces), DMError::DM_OK);
    EXPECT_EQ(colorSpaces.size(), 2u);
    EXPECT_EQ(AnsweredColorSpace(), GRAPHIC_CM_COLORSPACE_NONE);
}

// A phone. A client asks DMS whether RenderService converts the colours of the content before it
// shows the content on the built-in screen.
class SkipColorSpaceConversionTest : public DmsHostTestBase {};

/**
 * @tc.name: AsksRenderServiceToSkipTheConversion
 * @tc.desc: A client asks that the colours of the content are not converted for the display of
 *           the built-in screen. DMS passes it to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(SkipColorSpaceConversionTest, AsksRenderServiceToSkipTheConversion, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetSkipColorSpaceConversion(0, true), DMError::DM_OK);

    EXPECT_EQ(ArgumentOf("SetSkipColorSpaceConversion"), 1);
}

/**
 * @tc.name: AsksRenderServiceToConvertTheColoursAgain
 * @tc.desc: After a client asked that the colours are not converted, another call asks that they
 *           are converted. DMS passes it to RenderService
 * @tc.type: FUNC
 */
HWTEST_F(SkipColorSpaceConversionTest, AsksRenderServiceToConvertTheColoursAgain, TestSize.Level1)
{
    Dms().SetSkipColorSpaceConversion(0, true);

    EXPECT_EQ(Dms().SetSkipColorSpaceConversion(0, false), DMError::DM_OK);

    EXPECT_EQ(ArgumentOf("SetSkipColorSpaceConversion"), 0);
}

/**
 * @tc.name: AnswersErrorForUnknownDisplay
 * @tc.desc: DMS answers an error when a client names a display that does not exist
 * @tc.type: FUNC
 */
HWTEST_F(SkipColorSpaceConversionTest, AnswersErrorForUnknownDisplay, TestSize.Level1)
{
    EXPECT_EQ(Dms().SetSkipColorSpaceConversion(7, true), DMError::DM_ERROR_ILLEGAL_PARAM);
}

/**
 * @tc.name: AnswersErrorToNonSystemCaller
 * @tc.desc: DMS answers an error when a caller that is not a system application asks that the
 *           colours are not converted
 * @tc.type: FUNC
 */
HWTEST_F(SkipColorSpaceConversionTest, AnswersErrorToNonSystemCaller, TestSize.Level1)
{
    const CallerScope caller(CallerKind::NON_SYSTEM_APP);

    EXPECT_EQ(Dms().SetSkipColorSpaceConversion(0, true), DMError::DM_ERROR_NOT_SYSTEM_APP);
}

/**
 * @tc.name: SkipsTheConversionForTheDebugDaemon
 * @tc.desc: DMS passes the request to RenderService for the daemon of the debugging connection,
 *           which is not a system application
 * @tc.type: FUNC
 */
HWTEST_F(SkipColorSpaceConversionTest, SkipsTheConversionForTheDebugDaemon, TestSize.Level1)
{
    const CallerScope caller(CallerKind::HDCD);

    EXPECT_EQ(Dms().SetSkipColorSpaceConversion(0, true), DMError::DM_OK);
}
} // namespace OHOS::Rosen
