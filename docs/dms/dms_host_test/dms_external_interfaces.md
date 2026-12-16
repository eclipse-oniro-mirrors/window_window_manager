# DMS 提供给外部模块的接口清单

本文列出合一架构下 DMS（`ScreenSessionManager`）与其他模块之间的接口，作为安排主机侧用例的依据：用例按清单逐项编写，“用例”一栏记录每个接口是否已经有用例。测试框架的设计见 `dms_host_test.md`。

- 基线：提交 `35efa23e57`。
- 标有“自动生成”的表格，以及写在 `<!-- GEN -->` 与 `<!-- /GEN -->` 之间的数字，由 `window_scene/test/dms_host_test/tools/gen_external_interfaces.py` 从产品代码和测试代码中提取，不要手工修改。`./run.sh --report` 在编译和运行之后运行这个脚本。也可以在仓库根目录运行 `python3 window_scene/test/dms_host_test/tools/gen_external_interfaces.py`：加上 `--check` 时只检查、不修改文件；加上 `--report` 时列出需要处理的事项。
- 本文描述代码的现状，不构成接口承诺。

## 1. 范围

DMS 与其他模块之间的往来有下面四类，各对应一张表。

| 类别 | 接口 | 方向 | 规模 | 所在节 |
| --- | --- | --- | --- | --- |
| 请求 | `IScreenSessionManager` | 其他模块 → DMS | <!-- GEN:interface:declarations -->207<!-- /GEN --> 个声明，方法名 <!-- GEN:interface:names -->197<!-- /GEN --> 个 | 第 4 节 |
| 转发请求 | `IScreenSessionManagerLite` | 窗口服务进程 → DMS，由 `ScreenSessionManagerLite` 转给 `IScreenSessionManager` 的同名方法 | 9 个请求码 | 第 6 节 |
| 通知 | `IDisplayManagerAgent` | DMS → 登记了 agent 的客户端 | <!-- GEN:agent:methods -->28<!-- /GEN --> 个方法 | 第 7 节 |
| 回调 | `IScreenSessionManagerClient` | DMS → SceneBoard | <!-- GEN:client:methods -->41<!-- /GEN --> 个方法 | 第 8 节 |

其他组件还有不经过以上接口、直接调用 DMS 的入口，见第 9 节。

目前只为请求（`IScreenSessionManager`）逐项编写用例。转发请求、通知和回调三类暂不逐项编写用例，本文保留它们的清单作为参考。请求的用例仍然通过 `IDisplayManagerAgent` 和 `IScreenSessionManagerClient` 的替身，断言 DMS 发出的通知和回调。

不在本文范围内：

- 分离架构的接口 `IDisplayManager`（`dmserver/`），见 `README.md` 第 5.1 节。主机侧测试框架目前不覆盖分离架构。
- proxy 和 stub 对 `MessageParcel` 参数的读写。重构不改变这一层，用例也不经过它。
- DMS 目录内部的代码通过 `ScreenSessionManager::GetInstance()` 进行的调用。它们属于内部实现。

## 2. 总览

自动生成。

<!-- GEN:stats -->
| 项目 | 数量 |
| --- | --- |
| `IScreenSessionManager` 声明的方法 | 207 个声明，方法名共 197 个 |
| 请求码 `DisplayManagerMessage` | 211 个，其中 4 个是编号区间的起点 |
| 主接口的 stub 处理的请求码 | 201 |
| 主接口的 stub 没有处理的请求码 | 6 |
| 没有请求码的声明 | 6 个 |
| 在本仓库中找到调用方的声明 | 199 个 |
| 　其中调用方包括SceneBoard 使用的 JS 和 ANI 接口 | 32 |
| 　其中调用方包括窗口管理服务 | 12 |
| 　其中调用方包括`wm/` 中的客户端代码 | 1 |
| 　其中调用方包括`DisplayManager` 客户端 | 149 |
| 　其中调用方包括Lite 客户端 | 48 |
| 有用例的声明 | 204 个，另有 0 个只有测试基类调用 |
| Lite 接口转发的请求码 | 9 |
| `IDisplayManagerAgent` 的通知 | 28 个方法，其中有用例的是 20 个 |
| `IScreenSessionManagerClient` 的回调 | 41 个方法，其中有用例的是 24 个 |
<!-- /GEN -->

## 3. 如何读表

**方法和参数。** 一个方法名有多个声明时，每个声明各占一行，例如 `GetDisplayInfoById` 有带 `isGetActualInfo` 和不带两种形式，两者的行为不同，用例需要分别覆盖。参数一栏照抄接口头文件中的声明，省略了默认值。

**请求码。** 合一架构下，跨进程的请求带着 `DisplayManagerMessage` 中的一个值进入 `ScreenSessionManagerStub::OnRemoteRequestInner()`，stub 按请求码调用对应的声明。“无”表示没有请求码会到达这个声明，原因见第 5.2 节。

**调用方。** 产品代码不直接调用接口，而是调用客户端库的方法，再由客户端库调用接口。这一栏列出在本仓库的产品代码中能到达该方法的调用方，缩写如下。

| 缩写 | 含义 | 代码位置 |
| --- | --- | --- |
| JS | SceneBoard 使用的 JS 和 ANI 接口 | `window_scene/interfaces/kits/`、`interfaces/kits/` |
| WMS | 窗口管理服务 | `window_scene/session_manager/`、`window_scene/session/` 等 |
| wm | 窗口客户端库中的代码 | `wm/` |
| DM | `DisplayManager` 和 `Screen` 的客户端 | `dm/` |
| Lite | Lite 客户端 | `dm_lite/` |

脚本沿客户端库查找调用：`ScreenSessionManagerClient`，以及 `dm/src/display_manager_adapter.cpp` 中的 `BaseAdapter`、`DisplayManagerAdapter` 和 `ScreenManagerAdapter`；Lite 客户端通过持有的 proxy 发出的调用也计入在内。脚本只识别这些客户端库在产品代码中的常见写法。用其他写法调用客户端库的代码，以及其他仓库中的调用（SceneBoard 的实现在其他仓库中），不会被找到。因此“—”只表示在本仓库中没有找到调用方。调用方按方法名统计，同名各个声明的调用方相同。

**用例。** `有` 表示 `window_scene/test/dms_host_test/test/` 下的用例直接调用了这个声明；对通知和回调，表示用例通过替身断言了这次调用。`仅测试基类` 表示只有测试基类在准备环境时调用了它，还没有用例检查它的行为。空白表示还没有用例。用例在执行中间接经过的其他接口不记录在这一栏。

## 4. 请求：`IScreenSessionManager` 的方法

接口共 <!-- GEN:interface:declarations -->207<!-- /GEN --> 个声明，下表按用途分成 <!-- GEN:interface:groups -->16<!-- /GEN --> 组。分组是为了安排用例，不是接口定义的一部分，与接口头文件中的顺序和请求码的编号区间也不同。其中 <!-- GEN:interface:tested -->204<!-- /GEN --> 条声明已经有用例，<!-- GEN:interface:untested -->3<!-- /GEN --> 条还没有。接口新增、还没有归入任何一组的声明列在第 4.17 节，`./run.sh --report` 会报告它们，见设计文档第 15 节。

### 4.1 显示信息查询

自动生成。

<!-- GEN:group:display-info -->
| 方法 | 参数 | 返回类型 | 请求码 | 调用方 | 用例 |
| --- | --- | --- | --- | --- | --- |
| `GetDefaultDisplayInfo` | `int32_t userId` | `sptr<DisplayInfo>` | `TRANS_ID_GET_DEFAULT_DISPLAY_INFO` | DM、Lite | 有 |
| `GetDisplayInfoById` | `DisplayId displayId` | `sptr<DisplayInfo>` | 无 | DM、Lite | 有 |
| `GetDisplayInfoById` | `DisplayId displayId, bool isGetActualInfo` | `sptr<DisplayInfo>` | `TRANS_ID_GET_DISPLAY_BY_ID` | DM、Lite | 有 |
| `GetVisibleAreaDisplayInfoById` | `DisplayId displayId` | `sptr<DisplayInfo>` | `TRANS_ID_GET_VISIBLE_AREA_DISPLAY_INFO_BY_ID` | DM | 有 |
| `GetDisplayInfoByScreen` | `ScreenId screenId` | `sptr<DisplayInfo>` | `TRANS_ID_GET_DISPLAY_BY_SCREEN` | DM | 有 |
| `GetAllDisplayIds` | `int32_t userId` | `std::vector<DisplayId>` | `TRANS_ID_GET_ALL_DISPLAYIDS` | wm、DM、Lite | 有 |
| `GetPrimaryDisplayInfo` | `无` | `sptr<DisplayInfo>` | `TRANS_ID_GET_PRIMARY_DISPLAY_INFO` | DM | 有 |
| `GetPrimaryDisplayId` | `无` | `DisplayId` | `TRANS_ID_GET_PRIMARY_DISPLAY_ID` | DM | 有 |
| `GetAllDisplayPhysicalResolution` | `无` | `std::vector<DisplayPhysicalResolution>` | `TRANS_ID_GET_ALL_PHYSICAL_DISPLAY_RESOLUTION` | DM | 有 |
| `GetDisplayCapability` | `std::string& capabilitInfo` | `DMError` | `TRANS_ID_GET_DISPLAY_CAPABILITY` | DM | 有 |
| `GetScreenAreaOfDisplayArea` | `DisplayId displayId, const DMRect& displayArea, ScreenId& screenId, DMRect& screenArea` | `DMError` | `TRANS_ID_GET_SCREEN_AREA_OF_DISPLAY_AREA` | DM | 有 |
| `GetAvailableArea` | `DisplayId displayId, DMRect& area` | `DMError` | `TRANS_ID_GET_AVAILABLE_AREA` | DM | 有 |
| `GetExpandAvailableArea` | `DisplayId displayId, DMRect& area` | `DMError` | `TRANS_ID_GET_EXPAND_AVAILABLE_AREA` | DM | 有 |
| `GetCutoutInfo` | `DisplayId displayId` | `sptr<CutoutInfo>` | `TRANS_ID_GET_CUTOUT_INFO` | DM、Lite | 有 |
| `GetCutoutInfo` | `DisplayId displayId, int32_t width, int32_t height, Rotation rotation` | `sptr<CutoutInfo>` | `TRANS_ID_GET_CUTOUT_INFO_WITH_ROTATION` | DM、Lite | 有 |
| `GetRoundedCorner` | `DisplayId displayId, int& radius` | `DMError` | `TRANS_ID_GET_ROUNDED_CORNER` | DM | 有 |
| `GetDensityInCurResolution` | `ScreenId screenId, float& virtualPixelRatio` | `DMError` | `TRANS_ID_GET_DENSITY_IN_CURRENT_RESOLUTION` | DM | 有 |
| `GetBrightnessInfo` | `DisplayId displayId, ScreenBrightnessInfo& brightnessInfo` | `DMError` | `TRANS_ID_SCREEN_GET_SCREEN_BRIGHTNESS_INFO` | DM | 有 |
<!-- /GEN -->

### 4.2 屏幕信息查询与参数设置

自动生成。

<!-- GEN:group:screen-info -->
| 方法 | 参数 | 返回类型 | 请求码 | 调用方 | 用例 |
| --- | --- | --- | --- | --- | --- |
| `GetScreenInfoById` | `ScreenId screenId, bool isNeedUnused` | `sptr<ScreenInfo>` | `TRANS_ID_GET_SCREEN_INFO_BY_ID` | DM、Lite | 有 |
| `GetScreenGroupInfoById` | `ScreenId screenId` | `sptr<ScreenGroupInfo>` | `TRANS_ID_GET_SCREEN_GROUP_INFO_BY_ID` | DM | 有 |
| `GetAllScreenInfos` | `std::vector<sptr<ScreenInfo>>& screenInfos, bool isNeedUnused` | `DMError` | `TRANS_ID_GET_ALL_SCREEN_INFOS` | DM、Lite | 有 |
| `GetPhysicalScreenIds` | `std::vector<ScreenId>& screenIds` | `DMError` | `TRANS_ID_GET_PHYSICAL_SCREEN_IDS` | Lite | 有 |
| `GetInternalScreenId` | `无` | `ScreenId` | `TRANS_ID_GET_INTERNAL_SCREEN_ID` | DM、Lite | 有 |
| `IsOnboardDisplay` | `DisplayId displayId, bool& isOnboardDisplay` | `DMError` | `TRANS_ID_IS_ON_BOARD_DISPLAY` | DM、Lite | 有 |
| `GetDeviceScreenConfig` | `无` | `DeviceScreenConfig` | `TRANS_ID_GET_DEVICE_SCREEN_CONFIG` | JS | 有 |
| `GetScreenCombination` | `ScreenId screenId` | `ScreenCombination` | `TRANS_ID_GET_SCREEN_COMBINATION` | — | 有 |
| `GetIsRealScreen` | `ScreenId screenId` | `bool` | `TRANS_ID_GET_IS_REAL_SCREEN` | — | 有 |
| `GetExtendScreenConnectStatus` | `无` | `ExtendScreenConnectStatus` | `TRANS_ID_GET_EXTEND_SCREEN_CONNECT_STATUS` | JS | 有 |
| `GetScreenCapability` | `ScreenId screenId, ScreenCapability& capability` | `DMError` | `TRANS_ID_GET_SCREEN_CAPABILITY` | DM | 有 |
| `SetResolution` | `ScreenId screenId, uint32_t width, uint32_t height, float virtualPixelRatio` | `DMError` | `TRANS_ID_SET_RESOLUTION` | DM、Lite | 有 |
| `SetScreenActiveMode` | `ScreenId screenId, uint32_t modeId` | `DMError` | `TRANS_ID_SET_SCREEN_ACTIVE_MODE` | DM | 有 |
| `SetOrientation` | `ScreenId screenId, Orientation orientation, bool isFromNapi` | `DMError` | `TRANS_ID_SET_ORIENTATION` | DM | 有 |
| `SetOrientation` | `ScreenId screenId, Orientation orientation, const OrientationOptions& options, bool isFromNapi` | `DMError` | `TRANS_ID_SET_ORIENTATION_WITH_OPTIONS` | DM | 有 |
| `SetVirtualPixelRatio` | `ScreenId screenId, float virtualPixelRatio` | `DMError` | `TRANS_ID_SET_VIRTUAL_PIXEL_RATIO` | DM | 有 |
| `SetVirtualPixelRatioSystem` | `ScreenId screenId, float virtualPixelRatio` | `DMError` | `TRANS_ID_SET_VIRTUAL_PIXEL_RATIO_SYSTEM` | DM | 有 |
| `SetDefaultDensityDpi` | `ScreenId screenId, float virtualPixelRatio` | `DMError` | `TRANS_ID_SET_DEFAULT_DENSITY_DPI` | DM | 有 |
| `SetPrimaryDisplaySystemDpi` | `float dpi` | `DMError` | `TRANS_ID_SET_PRIMARY_DISPLAY_SYSTEM_DPI` | JS | 有 |
| `SetDisplayScale` | `ScreenId screenId, float scaleX, float scaleY, float pivotX, float pivotY` | `void` | `TRANS_ID_SCENE_BOARD_SET_DISPLAY_SCALE` | DM | 有 |
| `GetSupportsInput` | `DisplayId displayId, bool& supportsInput` | `DMError` | `TRANS_ID_SCREEN_GET_SUPPORTS_INPUT` | DM | 有 |
| `SetSupportsInput` | `DisplayId displayId, bool supportsInput` | `DMError` | `TRANS_ID_SCREEN_SET_SUPPORTS_INPUT` | DM | 有 |
| `RSIOPluginRenderParamUpdate` | `DisplayId displayId, const std::vector<uint8_t>& params` | `DMError` | `TRANS_ID_RSIO_PLUGIN_RENDER_PARAM_UPDATE` | DM | 有 |
<!-- /GEN -->

### 4.3 截图与录制

自动生成。

<!-- GEN:group:snapshot -->
| 方法 | 参数 | 返回类型 | 请求码 | 调用方 | 用例 |
| --- | --- | --- | --- | --- | --- |
| `GetDisplaySnapshot` | `DisplayId displayId, DmErrorCode* errorCode, bool isUseDma, bool isCaptureFullOfScreen` | `std::shared_ptr<Media::PixelMap>` | `TRANS_ID_GET_DISPLAY_SNAPSHOT` | DM | 有 |
| `GetDisplayHDRSnapshot` | `DisplayId displayId, DmErrorCode& errorCode, bool isUseDma, bool isCaptureFullOfScreen, DisplayIntentType displayIntent` | `std::vector<std::shared_ptr<Media::PixelMap>>` | `TRANS_ID_GET_DISPLAY_HDR_SNAPSHOT` | DM | 有 |
| `GetDisplaySnapshotWithOption` | `const CaptureOption& captureOption, DmErrorCode* errorCode` | `std::shared_ptr<Media::PixelMap>` | `TRANS_ID_GET_DISPLAY_SNAPSHOT_WITH_OPTION` | DM | 有 |
| `GetDisplayHDRSnapshotWithOption` | `const CaptureOption& captureOption, DmErrorCode& errorCode` | `std::vector<std::shared_ptr<Media::PixelMap>>` | `TRANS_ID_GET_DISPLAY_HDR_SNAPSHOT_WITH_OPTION` | DM | 有 |
| `GetScreenCapture` | `const CaptureOption& captureOption, DmErrorCode* errorCode` | `std::shared_ptr<Media::PixelMap>` | `TRANS_ID_GET_DISPLAY_CAPTURE` | DM | 有 |
| `GetSnapshotByPicker` | `Media::Rect &rect, DmErrorCode* errorCode` | `std::shared_ptr<Media::PixelMap>` | `TRANS_ID_GET_SNAPSHOT_BY_PICKER` | DM | 有 |
| `IsCaptured` | `无` | `bool` | `TRANS_ID_DEVICE_IS_CAPTURE` | DM | 有 |
| `IsCapturedByBundleNameList` | `const std::vector<std::string>& bundleNameList` | `bool` | `TRANS_ID_DEVICE_IS_CAPTURE_BY_BUNDLE_LIST` | DM | 有 |
<!-- /GEN -->

### 4.4 显示钩子

自动生成。

<!-- GEN:group:hook -->
| 方法 | 参数 | 返回类型 | 请求码 | 调用方 | 用例 |
| --- | --- | --- | --- | --- | --- |
| `UpdateDisplayHookInfo` | `int32_t uid, bool enable, const DMHookInfo& hookInfo` | `void` | `TRANS_ID_NOTIFY_DISPLAY_HOOK_INFO` | WMS | 有 |
| `GetDisplayHookInfo` | `int32_t uid, DMHookInfo& hookInfo` | `void` | `TRANS_ID_GET_DISPLAY_HOOK_INFO` | WMS | 有 |
| `UpdateAdaptiveResolutionHook` | `int32_t uid, bool enable, const DMAdaptiveResolutionConfig& config` | `void` | `TRANS_ID_UPDATE_ADAPTIVE_RESOLUTION_HOOK` | WMS | 有 |
| `IsDisplayHookedByUid` | `int32_t uid` | `bool` | `TRANS_ID_IS_DISPLAY_HOOKED_BY_UID` | WMS | 有 |
<!-- /GEN -->

### 4.5 色彩与像素格式

自动生成。

<!-- GEN:group:color -->
| 方法 | 参数 | 返回类型 | 请求码 | 调用方 | 用例 |
| --- | --- | --- | --- | --- | --- |
| `GetScreenSupportedColorGamuts` | `ScreenId screenId, std::vector<ScreenColorGamut>& colorGamuts` | `DMError` | `TRANS_ID_SCREEN_GET_SUPPORTED_COLOR_GAMUTS` | DM | 有 |
| `GetScreenColorGamut` | `ScreenId screenId, ScreenColorGamut& colorGamut` | `DMError` | `TRANS_ID_SCREEN_GET_COLOR_GAMUT` | DM | 有 |
| `SetScreenColorGamut` | `ScreenId screenId, int32_t colorGamutIdx` | `DMError` | `TRANS_ID_SCREEN_SET_COLOR_GAMUT` | DM | 有 |
| `GetScreenGamutMap` | `ScreenId screenId, ScreenGamutMap& gamutMap` | `DMError` | `TRANS_ID_SCREEN_GET_GAMUT_MAP` | DM | 有 |
| `SetScreenGamutMap` | `ScreenId screenId, ScreenGamutMap gamutMap` | `DMError` | `TRANS_ID_SCREEN_SET_GAMUT_MAP` | DM | 有 |
| `SetScreenColorTransform` | `ScreenId screenId` | `DMError` | `TRANS_ID_SCREEN_SET_COLOR_TRANSFORM` | DM | 有 |
| `GetPixelFormat` | `ScreenId screenId, GraphicPixelFormat &pixelFormat` | `DMError` | `TRANS_ID_SCREEN_GET_PIXEL_FORMAT` | DM | 有 |
| `SetPixelFormat` | `ScreenId screenId, GraphicPixelFormat pixelFormat` | `DMError` | `TRANS_ID_SCREEN_SET_PIXEL_FORMAT` | DM | 有 |
| `GetSupportedHDRFormats` | `ScreenId screenId, std::vector<ScreenHDRFormat> &hdrFormats` | `DMError` | `TRANS_ID_SCREEN_GET_SUPPORTED_HDR_FORMAT` | DM | 有 |
| `GetScreenHDRFormat` | `ScreenId screenId, ScreenHDRFormat &hdrFormat` | `DMError` | `TRANS_ID_SCREEN_GET_HDR_FORMAT` | DM | 有 |
| `SetScreenHDRFormat` | `ScreenId screenId, int32_t modeIdx` | `DMError` | `TRANS_ID_SCREEN_SET_HDR_FORMAT` | DM | 有 |
| `GetSupportedColorSpaces` | `ScreenId screenId, std::vector<GraphicCM_ColorSpaceType> &colorSpaces` | `DMError` | `TRANS_ID_SCREEN_GET_SUPPORTED_COLOR_SPACE` | DM | 有 |
| `GetScreenColorSpace` | `ScreenId screenId, GraphicCM_ColorSpaceType &colorSpace` | `DMError` | `TRANS_ID_SCREEN_GET_COLOR_SPACE` | DM | 有 |
| `SetScreenColorSpace` | `ScreenId screenId, GraphicCM_ColorSpaceType colorSpace` | `DMError` | `TRANS_ID_SCREEN_SET_COLOR_SPACE` | DM | 有 |
| `SetSkipColorSpaceConversion` | `DisplayId displayId, bool isSkipColorSpaceConversion` | `DMError` | `TRANS_ID_SET_SKIP_COLOR_SPACE_CONVERSION` | DM | 有 |
| `SetForceCloseHdr` | `ScreenId screenid, bool isForceCloseHdr` | `void` | `TRANS_ID_SCENE_BOARD_FORCE_CLOSE_HDR` | JS | 有 |
<!-- /GEN -->

### 4.6 旋转与旋转锁

自动生成。

<!-- GEN:group:rotation -->
| 方法 | 参数 | 返回类型 | 请求码 | 调用方 | 用例 |
| --- | --- | --- | --- | --- | --- |
| `IsScreenRotationLocked` | `bool& isLocked` | `DMError` | `TRANS_ID_IS_SCREEN_ROTATION_LOCKED` | DM | 有 |
| `SetScreenRotationLocked` | `bool isLocked` | `DMError` | `TRANS_ID_SET_SCREEN_ROTATION_LOCKED` | DM | 有 |
| `SetScreenRotationLockedFromJs` | `bool isLocked` | `DMError` | `TRANS_ID_SET_SCREEN_ROTATION_LOCKED_FROM_JS` | DM | 有 |
| `GetSuperRotation` | `无` | `float` | `TRANS_ID_SCENE_BOARD_GET_SUPER_ROTATION` | JS | 有 |
<!-- /GEN -->

### 4.7 电源、状态与亮度

自动生成。

<!-- GEN:group:power -->
| 方法 | 参数 | 返回类型 | 请求码 | 调用方 | 用例 |
| --- | --- | --- | --- | --- | --- |
| `WakeUpBegin` | `PowerStateChangeReason reason` | `bool` | `TRANS_ID_WAKE_UP_BEGIN` | DM、Lite | 有 |
| `WakeUpBegin` | `DisplayId displayId, PowerStateChangeReason reason` | `bool` | `TRANS_ID_WAKE_UP_BEGIN_WITH_DISPLAY_ID` | DM、Lite | 有 |
| `WakeUpEnd` | `无` | `bool` | `TRANS_ID_WAKE_UP_END` | DM、Lite | 有 |
| `WakeUpEnd` | `DisplayId displayId` | `bool` | `TRANS_ID_WAKE_UP_END_WITH_DISPLAY_ID` | DM、Lite | 有 |
| `SuspendBegin` | `PowerStateChangeReason reason` | `bool` | `TRANS_ID_SUSPEND_BEGIN` | DM、Lite | 有 |
| `SuspendBegin` | `DisplayId displayId, PowerStateChangeReason reason` | `bool` | `TRANS_ID_SUSPEND_BEGIN_WITH_DISPLAY_ID` | DM、Lite | 有 |
| `SuspendEnd` | `无` | `bool` | `TRANS_ID_SUSPEND_END` | DM、Lite | 有 |
| `SuspendEnd` | `DisplayId displayId` | `bool` | `TRANS_ID_SUSPEND_END_WITH_DISPLAY_ID` | DM、Lite | 有 |
| `SetScreenPowerById` | `ScreenId screenId, ScreenPowerState state, PowerStateChangeReason reason` | `bool` | `TRANS_ID_SET_SCREEN_POWER_BY_ID` | DM、Lite | 有 |
| `SetSpecifiedScreenPower` | `ScreenId, ScreenPowerState, PowerStateChangeReason` | `bool` | `TRANS_ID_SET_SPECIFIED_SCREEN_POWER` | DM、Lite | 有 |
| `SetScreenPowerForAll` | `ScreenPowerState state, PowerStateChangeReason reason` | `bool` | `TRANS_ID_SET_SCREEN_POWER_FOR_ALL` | DM、Lite | 有 |
| `SetScreenPowerForSpecifiedId` | `DisplayId, ScreenPowerState, PowerStateChangeReason` | `bool` | `TRANS_ID_SET_SCREEN_POWER_FOR_SPECIFIED_ID` | Lite | 有 |
| `GetScreenPower` | `ScreenId dmsScreenId` | `ScreenPowerState` | `TRANS_ID_GET_SCREEN_POWER` | DM、Lite | 有 |
| `GetScreenPower` | `无` | `ScreenPowerState` | `TRANS_ID_GET_SCREEN_POWER_AUTO` | DM、Lite | 有 |
| `SetDisplayState` | `DisplayState state` | `bool` | `TRANS_ID_SET_DISPLAY_STATE` | DM、Lite | 有 |
| `SetDisplayState` | `DisplayId displayId, DisplayState state` | `bool` | `TRANS_ID_SET_DISPLAY_STATE_WITH_DISPLAY_ID` | DM、Lite | 有 |
| `GetDisplayState` | `DisplayId displayId` | `DisplayState` | `TRANS_ID_GET_DISPLAY_STATE` | DM、Lite | 有 |
| `NotifyDisplayEvent` | `DisplayEvent event` | `void` | `TRANS_ID_NOTIFY_DISPLAY_EVENT` | DM | 有 |
| `TryToCancelScreenOff` | `无` | `bool` | `TRANS_ID_TRY_TO_CANCEL_SCREEN_OFF` | DM、Lite | 有 |
| `SetScreenBrightness` | `const DmsScreenBrightnessData& brightnessData` | `bool` | `TRANS_ID_SET_SCREEN_BRIGHTNESS` | Lite | 有 |
| `GetScreenBrightness` | `uint64_t screenId` | `uint32_t` | `TRANS_ID_GET_SCREEN_BRIGHTNESS` | Lite | 有 |
| `SetScreenOffDelayTime` | `int32_t delay` | `int32_t` | `TRANS_ID_SET_SCREEN_OFF_DELAY_TIME` | JS | 有 |
| `SetScreenOnDelayTime` | `int32_t delay` | `int32_t` | `TRANS_ID_SET_SCREEN_ON_DELAY_TIME` | JS | 有 |
| `SynchronizePowerStatus` | `ScreenPowerState state` | `bool` | `TRANS_ID_SYNCHRONIZED_POWER_STATUS` | Lite | 有 |
| `SyncScreenPowerState` | `ScreenPowerState state` | `void` | `TRANS_ID_SYNC_SCREEN_POWER_STATE` | Lite | 有 |
| `SetPowerStateForAod` | `ScreenPowerState state` | `void` | `TRANS_ID_SET_POWER_STATE_AOD` | JS | 有 |
| `NotifyAodOpCompletion` | `AodOP op, int32_t result` | `void` | `TRANS_ID_NOTIFY_AOD_OP_COMPLETION` | JS | 有 |
| `DisablePowerOffRenderControl` | `ScreenId screenId` | `void` | `TRANS_ID_DISABLE_POWEROFF_RENDER_CONTROL` | DM | 有 |
<!-- /GEN -->

### 4.8 折叠

自动生成。

<!-- GEN:group:fold -->
| 方法 | 参数 | 返回类型 | 请求码 | 调用方 | 用例 |
| --- | --- | --- | --- | --- | --- |
| `SetFoldDisplayMode` | `const FoldDisplayMode displayMode` | `void` | `TRANS_ID_SCENE_BOARD_SET_FOLD_DISPLAY_MODE` | DM、Lite | 有 |
| `SetFoldDisplayModeFromJs` | `const FoldDisplayMode displayMode, std::string reason` | `DMError` | `TRANS_ID_SET_FOLD_DISPLAY_MODE_FROM_JS` | DM | 有 |
| `GetFoldDisplayMode` | `无` | `FoldDisplayMode` | `TRANS_ID_SCENE_BOARD_GET_FOLD_DISPLAY_MODE` | JS、DM、Lite | 有 |
| `IsFoldable` | `无` | `bool` | `TRANS_ID_SCENE_BOARD_IS_FOLDABLE` | WMS、DM、Lite | 有 |
| `GetFoldStatus` | `无` | `FoldStatus` | `TRANS_ID_SCENE_BOARD_GET_FOLD_STATUS` | JS、DM、Lite | 有 |
| `GetSuperFoldStatus` | `无` | `SuperFoldStatus` | `TRANS_ID_SCENE_BOARD_GET_SUPER_FOLD_STATUS` | JS | 有 |
| `GetCurrentFoldCreaseRegion` | `无` | `sptr<FoldCreaseRegion>` | `TRANS_ID_SCENE_BOARD_GET_CURRENT_FOLD_CREASE_REGION` | DM、Lite | 有 |
| `GetLiveCreaseRegion` | `FoldCreaseRegion& region` | `DMError` | `TRANS_ID_SCENE_BOARD_GET_LIVE_CREASE_REGION` | DM | 有 |
| `SetLandscapeLockStatus` | `bool isLocked` | `void` | `TRANS_ID_SCENE_BOARD_LANDSCAPE_LOCK_STATUS` | JS | 有 |
| `MakeUniqueScreen` | `const std::vector<ScreenId>& screenIds, std::vector<DisplayId>& displayIds, const UniqueScreenRotationOptions& options` | `DMError` | `TRANS_ID_SCENE_BOARD_MAKE_UNIQUE_SCREEN` | DM | 有 |
| `SetFoldStatusLocked` | `bool locked` | `void` | `TRANS_ID_SCENE_BOARD_LOCK_FOLD_DISPLAY_STATUS` | DM | 有 |
| `SetFoldStatusLockedFromJs` | `bool locked` | `DMError` | `TRANS_ID_SET_LOCK_FOLD_DISPLAY_STATUS_FROM_JS` | DM | 有 |
| `ForceSetFoldStatusAndLock` | `FoldStatus targetFoldStatus` | `DMError` | `TRANS_ID_SET_TARGET_FOLD_STATUS_AND_LOCK` | DM | 有 |
| `RestorePhysicalFoldStatus` | `无` | `DMError` | `TRANS_ID_UNLOCK_TARGET_FOLD_STATUS` | DM | 有 |
| `SetFoldStatusExpandAndLocked` | `bool locked` | `void` | `TRANS_ID_SET_FOLD_STATUS_EXPAND_AND_LOCKED` | DM | 有 |
| `NotifyFoldToExpandCompletion` | `bool foldToExpand` | `void` | `TRANS_ID_NOTIFY_FOLD_TO_EXPAND_COMPLETION` | JS | 有 |
| `UpdateSuperFoldAvailableArea` | `ScreenId screenId, DMRect bArea, DMRect cArea` | `void` | `TRANS_ID_UPDATE_SUPER_FOLD_AVAILABLE_AREA` | JS | 有 |
| `UpdateSuperFoldExpandAvailableArea` | `ScreenId screenId, DMRect area` | `void` | `TRANS_ID_UPDATE_SUPER_FOLD_EXPAND_AVAILABLE_AREA` | JS | 有 |
| `GetTentModeStatus` | `无` | `TentMode` | `TRANS_ID_SCENE_BOARD_GET_TENT_MODE` | DM | 有 |
<!-- /GEN -->

### 4.9 虚拟屏

自动生成。

<!-- GEN:group:virtual-screen -->
| 方法 | 参数 | 返回类型 | 请求码 | 调用方 | 用例 |
| --- | --- | --- | --- | --- | --- |
| `CreateVirtualScreen` | `VirtualScreenOption option, const sptr<IRemoteObject>& displayManagerAgent, DMError* errorCode` | `ScreenId` | `TRANS_ID_CREATE_VIRTUAL_SCREEN` | DM | 有 |
| `DestroyVirtualScreen` | `ScreenId screenId, bool isCallingByThirdParty` | `DMError` | `TRANS_ID_DESTROY_VIRTUAL_SCREEN` | DM | 有 |
| `SetVirtualScreenSurface` | `ScreenId screenId, sptr<IBufferProducer> surface` | `DMError` | `TRANS_ID_SET_VIRTUAL_SCREEN_SURFACE` | DM | 有 |
| `AddVirtualScreenBlockList` | `const std::vector<int32_t> &persistentIds` | `DMError` | `TRANS_ID_ADD_VIRTUAL_SCREEN_BLOCK_LIST` | DM | 有 |
| `RemoveVirtualScreenBlockList` | `const std::vector<int32_t> &persistentIds` | `DMError` | `TRANS_ID_REMOVE_VIRTUAL_SCREEN_BLOCK_LIST` | DM | 有 |
| `AddVirtualScreenWhiteList` | `ScreenId screenId, const std::vector<uint64_t>& missionIds` | `DMError` | `TRANS_ID_ADD_VIRTUAL_SCREEN_WHITE_LIST` | DM | 有 |
| `RemoveVirtualScreenWhiteList` | `ScreenId screenId, const std::vector<uint64_t>& missionIds` | `DMError` | `TRANS_ID_REMOVE_VIRTUAL_SCREEN_WHITE_LIST` | DM | 有 |
| `SetVirtualMirrorScreenCanvasRotation` | `ScreenId screenId, bool autoRotate` | `DMError` | `TRANS_ID_SET_VIRTUAL_SCREEN_CANVAS_ROTATION` | DM | 有 |
| `RemoveVirtualScreenFromGroup` | `std::vector<ScreenId> screens` | `void` | `TRANS_ID_REMOVE_VIRTUAL_SCREEN_FROM_SCREEN_GROUP` | DM | 有 |
| `ResizeVirtualScreen` | `ScreenId screenId, uint32_t width, uint32_t height, uint32_t renderWidth, uint32_t renderHeight` | `DMError` | `TRANS_ID_RESIZE_VIRTUAL_SCREEN` | DM | 有 |
| `GetVirtualScreenFlag` | `ScreenId screenId` | `VirtualScreenFlag` | `TRANS_ID_GET_VIRTUAL_SCREEN_FLAG` | DM、Lite | 有 |
| `SetVirtualScreenFlag` | `ScreenId screenId, VirtualScreenFlag screenFlag` | `DMError` | `TRANS_ID_SET_VIRTUAL_SCREEN_FLAG` | DM | 有 |
| `SetVirtualMirrorScreenScaleMode` | `ScreenId screenId, ScreenScaleMode scaleMode` | `DMError` | `TRANS_ID_SET_VIRTUAL_SCREEN_SCALE_MODE` | DM | 有 |
| `SetVirtualScreenRefreshRate` | `ScreenId screenId, uint32_t refreshInterval` | `DMError` | `TRANS_ID_SET_VIRTUAL_SCREEN_REFRESH_RATE` | DM | 有 |
| `SetVirtualScreenBlackList` | `ScreenId screenId, std::vector<uint64_t>& windowIdList, std::vector<uint64_t> surfaceIdList, std::vector<uint8_t> typeBlackList` | `void` | `TRANS_ID_SET_VIRTUAL_SCREEN_BLACK_LIST` | DM | 有 |
| `SetVirtualScreenStatus` | `ScreenId screenId, VirtualScreenStatus screenStatus` | `bool` | `TRANS_ID_SET_VIRTUAL_SCREEN_STATUS` | DM | 有 |
| `SetVirtualScreenSecurityExemption` | `ScreenId screenId, uint32_t pid, std::vector<uint64_t>& windowIdList, bool exemptAll` | `DMError` | `TRANS_ID_SET_VIRTUAL_SCREEN_SECURITY_EXEMPTION` | DM | 有 |
| `SetVirtualScreenMaxRefreshRate` | `ScreenId id, uint32_t refreshRate, uint32_t& actualRefreshRate` | `DMError` | `TRANS_ID_SET_VIRTUAL_SCREEN_MAX_REFRESHRATE` | DM | 有 |
| `SetVirtualDisplayMuteFlag` | `ScreenId screenId, bool muteFlag` | `void` | `TRANS_ID_SET_VIRTUAL_DISPLAY_MUTE_FLAG` | DM | 有 |
| `SetVirtualScreenAutoRotation` | `ScreenId screenId, bool enable` | `DMError` | `TRANS_ID_SET_VIRTUAL_SCREEN_AUTO_ROTATION` | DM | 有 |
| `SetVirtualScreenCursorMode` | `ScreenId screenId, RSVirtualScreenCursorMode mode` | `DMError` | `TRANS_ID_SET_VIRTUAL_SCREEN_CURSOR_MODE` | DM | 有 |
| `AddVirtualScreenSurface` | `ScreenId screenId, sptr<IBufferProducer> surface, const DMRect& surfaceRegion` | `DMError` | 无 | DM | 有 |
| `RemoveVirtualScreenSurface` | `ScreenId screenId, sptr<IBufferProducer> surface` | `DMError` | 无 | DM | 有 |
| `AddSurfaceNodeToDisplay` | `DisplayId displayId, std::shared_ptr<class RSSurfaceNode>& surfaceNode, bool onTop` | `DMError` | 无 | DM | 有 |
| `RemoveSurfaceNodeFromDisplay` | `DisplayId displayId, std::shared_ptr<class RSSurfaceNode>& surfaceNode` | `DMError` | 无 | DM | 有 |
<!-- /GEN -->

### 4.10 镜像与扩展

自动生成。

<!-- GEN:group:mirror-expand -->
| 方法 | 参数 | 返回类型 | 请求码 | 调用方 | 用例 |
| --- | --- | --- | --- | --- | --- |
| `MakeMirror` | `ScreenId mainScreenId, std::vector<ScreenId> mirrorScreenIds, ScreenId& screenGroupId, const RotationOption& rotationOption, bool forceMirror` | `DMError` | `TRANS_ID_SCREEN_MAKE_MIRROR` | DM | 有 |
| `MakeMirror` | `ScreenId mainScreenId, std::vector<ScreenId> mirrorScreenIds, DMRect mainScreenRegion, ScreenId& screenGroupId` | `DMError` | `TRANS_ID_SCREEN_MAKE_MIRROR_WITH_REGION` | DM | 有 |
| `MakeMirrorForRecord` | `const std::vector<ScreenId>& mainScreenIds, std::vector<ScreenId>& mirrorScreenIds, ScreenId &screenGroupId` | `DMError` | `TRANS_ID_SCREEN_MAKE_MIRROR_FOR_RECORD` | DM | 有 |
| `QueryMultiScreenCapture` | `const std::vector<ScreenId>& displayIdList, DMRect& rect` | `DMError` | `TRANS_ID_QUERY_MULTI_SCREEN_CAPTURE` | DM | 有 |
| `SetMultiScreenMode` | `ScreenId mainScreenId, ScreenId secondaryScreenId, MultiScreenMode screenMode` | `DMError` | `TRANS_ID_MULTI_SCREEN_MODE_SWITCH` | DM | 有 |
| `SetMultiScreenRelativePosition` | `MultiScreenPositionOptions mainScreenOptions, MultiScreenPositionOptions secondScreenOption` | `DMError` | `TRANS_ID_SET_MULTI_SCREEN_POSITION` | DM | 有 |
| `MakeExpand` | `std::vector<ScreenId> screenId, std::vector<Point> startPoints, ScreenId& screenGroupId` | `DMError` | `TRANS_ID_SCREEN_MAKE_EXPAND` | DM | 有 |
| `StopMirror` | `const std::vector<ScreenId>& mirrorScreenIds` | `DMError` | `TRANS_ID_SCREEN_STOP_MIRROR` | DM | 有 |
| `StopExpand` | `const std::vector<ScreenId>& expandScreenIds` | `DMError` | `TRANS_ID_SCREEN_STOP_EXPAND` | DM | 有 |
| `DisableMirror` | `bool disableOrNot` | `DMError` | `TRANS_ID_SCREEN_DISABLE_MIRROR` | DM | 有 |
| `SetDefaultMultiScreenModeWhenSwitchUser` | `无` | `void` | `TRANS_ID_SET_DEFAULT_MODE_WHEN_SWITCH_USER` | JS | 有 |
| `NotifyExtendScreenCreateFinish` | `无` | `void` | `TRANS_ID_NOTIFY_EXTEND_SCREEN_CREATE_FINISH` | JS | 有 |
| `NotifyExtendScreenDestroyFinish` | `无` | `void` | `TRANS_ID_NOTIFY_EXTEND_SCREEN_DESTROY_FINISH` | JS | 有 |
| `MakeWindowMirror` | `ScreenId mainId, const std::vector<ScreenId>& screenIds, const WindowMirrorOption& option` | `DMError` | `TRANS_ID_SCREEN_MAKE_WINDOW_MIRROR` | DM | 有 |
| `StopWindowMirror` | `const std::vector<ScreenId>& mirrorScreenIds` | `DMError` | `TRANS_ID_SCREEN_STOP_WINDOW_MIRROR` | DM | 有 |
| `UpdateWindowMirror` | `ScreenId mainId, const std::vector<ScreenId>& screenIds, const WindowMirrorOption& option` | `DMError` | `TRANS_ID_SCREEN_UPDATE_WINDOW_MIRROR` | DM | 有 |
| `GetSecondaryDisplayAvailable` | `int32_t uid` | `bool` | `TRANS_ID_GET_SECONDARY_DISPLAY_AVAILABLE` | DM |  |
| `StartSecondaryDisplay` | `无` | `DMError` | `TRANS_ID_START_SECONDARY_DISPLAY` | DM |  |
| `StopSecondaryDisplay` | `无` | `DMError` | `TRANS_ID_STOP_SECONDARY_DISPLAY` | DM |  |
<!-- /GEN -->

### 4.11 隐私与窗口状态

自动生成。

<!-- GEN:group:privacy -->
| 方法 | 参数 | 返回类型 | 请求码 | 调用方 | 用例 |
| --- | --- | --- | --- | --- | --- |
| `HasPrivateWindow` | `DisplayId displayId, bool& hasPrivateWindow` | `DMError` | `TRANS_ID_HAS_PRIVATE_WINDOW` | DM | 有 |
| `HasImmersiveWindow` | `ScreenId screenId, bool &immersive` | `DMError` | `TRANS_ID_HAS_IMMERSIVE_WINDOW` | DM | 有 |
| `GetBundleName` | `DisplayId displayId, std::string& bundleName` | `DMError` | `TRANS_ID_SCREEN_GET_BUNDLE_NAME` | DM | 有 |
| `SetScreenPrivacyState` | `bool hasPrivate` | `void` | `TRANS_ID_SET_SCREEN_PRIVACY_STATE` | — | 有 |
| `SetPrivacyStateByDisplayId` | `std::unordered_map<DisplayId, bool>& privacyBundleDisplayId` | `void` | `TRANS_ID_SET_SCREENID_PRIVACY_STATE` | WMS | 有 |
| `SetScreenPrivacyWindowList` | `DisplayId id, std::vector<std::string> privacyWindowList` | `void` | `TRANS_ID_SET_SCREEN_PRIVACY_WINDOW_LIST` | WMS | 有 |
| `SetScreenPrivacyWindowTagSwitch` | `ScreenId screenId, const std::vector<std::string>& privacyWindowTag, bool enable` | `DMError` | `TRANS_ID_SET_SCREEN_PRIVACY_WINDOW_TAG_SWITCH` | WMS、DM | 有 |
| `SetScreenSkipProtectedWindow` | `const std::vector<ScreenId> &screenIds, bool isEnable` | `DMError` | `TRANS_ID_SET_SCREEN_SKIP_PROTECTED_WINDOW` | DM | 有 |
| `SetScreenPrivacyMaskImage` | `ScreenId screenId, const std::shared_ptr<Media::PixelMap>& privacyMaskImg` | `DMError` | `TRANS_ID_SET_SCREEN_PRIVACY_MASKIMAGE` | DM | 有 |
<!-- /GEN -->

### 4.12 冻结

自动生成。

<!-- GEN:group:freeze -->
| 方法 | 参数 | 返回类型 | 请求码 | 调用方 | 用例 |
| --- | --- | --- | --- | --- | --- |
| `ProxyForFreeze` | `const std::set<int32_t>& pidList, bool isProxy` | `DMError` | `TRANS_ID_PROXY_FOR_FREEZE` | DM | 有 |
| `ResetAllFreezeStatus` | `无` | `DMError` | `TRANS_ID_RESET_ALL_FREEZE_STATUS` | DM | 有 |
| `SetFreeze` | `std::vector<DisplayId> displayIds, bool isFreeze` | `bool` | 无 | DM | 有 |
<!-- /GEN -->

### 4.13 SceneBoard 向 DMS 上报状态

自动生成。

<!-- GEN:group:sceneboard-report -->
| 方法 | 参数 | 返回类型 | 请求码 | 调用方 | 用例 |
| --- | --- | --- | --- | --- | --- |
| `SetClient` | `const sptr<IScreenSessionManagerClient>& client` | `void` | `TRANS_ID_SET_CLIENT` | JS | 有 |
| `UpdateScreenDirectionInfo` | `ScreenId screenId, const ScreenDirectionInfo& directionInfo, ScreenPropertyChangeType screenPropertyChangeType, const RRect& bounds` | `void` | `TRANS_ID_UPDATE_SCREEN_DIRECTION_INFO` | JS | 有 |
| `UpdateScreenRotationProperty` | `ScreenId screenId, const RRectT<float>& bounds, float rotation, ScreenPropertyChangeType screenPropertyChangeType, bool isSwitchUser` | `void` | `TRANS_ID_UPDATE_SCREEN_ROTATION_PROPERTY` | JS | 有 |
| `UpdateAvailableArea` | `ScreenId screenId, DMRect area` | `void` | `TRANS_ID_UPDATE_AVAILABLE_AREA` | JS | 有 |
| `NotifyDisplayChangeInfoChanged` | `const sptr<DisplayChangeInfo>& info` | `void` | `TRANS_ID_NOTIFY_DISPLAY_CHANGE_INFO` | WMS | 有 |
| `SyncScreenPropertyChangedToServer` | `ScreenId screenId, const ScreenProperty& screenProperty` | `DMError` | `TRANS_ID_UPDATE_SCREEN_PROPERTY_BY_FOLD_STATE_CHANGE` | JS | 有 |
| `NotifyScreenConnectCompletion` | `ScreenId screenId` | `void` | `TRANS_ID_NOTIFY_SCREEN_CONNECT_COMPLETION` | JS | 有 |
| `NotifySwitchUserAnimationFinish` | `无` | `void` | `TRANS_ID_NOTIFY_SWITCH_USER_ANIMATION_FINISH` | JS、WMS | 有 |
| `NotifyBootAnimationFinished` | `无` | `void` | `TRANS_ID_NOTIFY_BOOT_ANIMATION_FINISHED` | Lite | 有 |
| `RecordEventFromScb` | `std::string description, bool needRecordEvent` | `void` | `TRANS_ID_RECORD_EVENT_FROM_SCB` | JS | 有 |
| `SetCameraStatus` | `int32_t cameraStatus, int32_t cameraPosition` | `void` | `TRANS_ID_SET_CAMERA_STATUS` | JS | 有 |
| `SetSystemKeyboardStatus` | `bool isTpKeyboardOn` | `DMError` | `TRANS_ID_SET_SYSTEM_KEYBOARD_STATUS` | Lite | 有 |
| `SetHoverBlockList` | `const std::vector<std::string>& hoverBlockList` | `void` | `TRANS_ID_SET_HOVER_BLOCK_LIST` | JS | 有 |
| `SetScreenSwitchState` | `ScreenClosedState screenClosedState, bool isScreenOn` | `DMError` | `TRANS_ID_SET_SCREEN_SWITCH_STATE` | Lite | 有 |
| `NotifyIsFullScreenInForceSplitMode` | `int32_t uid, bool isFullScreen` | `void` | `TRANS_ID_NOTIFY_IS_FULL_SCREEN_IN_FORCE_SPLIT` | WMS | 有 |
| `NotifyScreenMaskAppear` | `无` | `void` | `TRANS_ID_NOTIFY_SCREEN_MASK_APPEAR` | JS | 有 |
<!-- /GEN -->

### 4.14 屏幕属性查询

自动生成。

<!-- GEN:group:screen-property -->
| 方法 | 参数 | 返回类型 | 请求码 | 调用方 | 用例 |
| --- | --- | --- | --- | --- | --- |
| `GetScreenProperty` | `ScreenId screenId` | `ScreenProperty` | `TRANS_ID_GET_SCREEN_PROPERTY` | — | 有 |
| `GetPhyScreenProperty` | `ScreenId screenId` | `ScreenProperty` | `TRANS_ID_GET_PHY_SCREEN_PROPERTY` | JS | 有 |
| `GetDisplayNode` | `ScreenId screenId` | `std::shared_ptr<RSDisplayNode>` | `TRANS_ID_GET_DISPLAY_NODE` | — | 有 |
| `ConvertScreenIdToRsScreenId` | `ScreenId screenId, ScreenId& rsScreenId` | `bool` | `TRANS_ID_CONVERT_SCREENID_TO_RSSCREENID` | DM | 有 |
| `GetRenderSession` | `ScreenId screenId` | `sptr<IRemoteObject>` | `TRANS_ID_GET_RENDER_SESSION` | — | 有 |
| `GetKeyboardState` | `无` | `bool` | `TRANS_ID_GET_KEYBOARD_STATE` | Lite | 有 |
| `GetCurvedCompressionArea` | `无` | `uint32_t` | `TRANS_ID_GET_CURVED_SCREEN_COMPRESSION_AREA` | JS | 有 |
<!-- /GEN -->

### 4.15 登记监听者与切换用户

自动生成。

<!-- GEN:group:listeners -->
| 方法 | 参数 | 返回类型 | 请求码 | 调用方 | 用例 |
| --- | --- | --- | --- | --- | --- |
| `RegisterDisplayManagerAgent` | `const sptr<IDisplayManagerAgent>& displayManagerAgent, DisplayManagerAgentType type` | `DMError` | `TRANS_ID_REGISTER_DISPLAY_MANAGER_AGENT` | DM、Lite | 有 |
| `UnregisterDisplayManagerAgent` | `const sptr<IDisplayManagerAgent>& displayManagerAgent, DisplayManagerAgentType type` | `DMError` | `TRANS_ID_UNREGISTER_DISPLAY_MANAGER_AGENT` | DM、Lite | 有 |
| `RegisterDisplayAttributeAgent` | `const std::vector<std::string>& attributes, const sptr<IDisplayManagerAgent>& displayManagerAgent` | `DMError` | `TRANS_ID_REGISTER_DISPLAY_ATTRIBUTE_AGENT` | DM、Lite | 有 |
| `UnRegisterDisplayAttribute` | `const std::vector<std::string>& attributes, const sptr<IDisplayManagerAgent>& displayManagerAgent` | `DMError` | `TRANS_ID_UNREGISTER_DISPLAY_ATTRIBUTE` | DM | 有 |
| `RegisterClientDeathListener` | `sptr<IRemoteObject> reverseDeathObject` | `bool` | `TRANS_ID_REGISTER_DEATH_LISTENER` | Lite | 有 |
| `SwitchUser` | `无` | `void` | `TRANS_ID_SWITCH_USER` | WMS | 有 |
<!-- /GEN -->

### 4.16 信息导出

自动生成。

<!-- GEN:group:dump -->
| 方法 | 参数 | 返回类型 | 请求码 | 调用方 | 用例 |
| --- | --- | --- | --- | --- | --- |
| `DumpAllScreensInfo` | `std::string& dumpInfo` | `void` | `TRANS_ID_SCENE_BOARD_DUMP_ALL_SCREEN` | — | 有 |
| `DumpSpecialScreenInfo` | `ScreenId id, std::string& dumpInfo` | `void` | `TRANS_ID_SCENE_BOARD_DUMP_SPECIAL_SCREEN` | — | 有 |
<!-- /GEN -->

### 4.17 没有归组的声明

自动生成。接口新增、还没有归入以上各组的声明列在这里，把方法名写进 `gen_external_interfaces.py` 的 `GROUPS` 之后就出现在所在组的表中。目前<!-- GEN:interface:ungrouped-sentence -->没有<!-- /GEN -->。

<!-- GEN:ungrouped -->

<!-- /GEN -->

## 5. 主接口的 stub 没有处理的请求码和没有请求码的声明

### 5.1 stub 没有处理的请求码

`DisplayManagerMessage` 共 <!-- GEN:requests:all -->211<!-- /GEN --> 个值：<!-- GEN:requests:handled -->201<!-- /GEN --> 个由合一架构的 stub 处理，<!-- GEN:requests:markers -->4<!-- /GEN --> 个是编号区间的起点，其余 <!-- GEN:requests:unhandled -->6<!-- /GEN --> 个在 `ScreenSessionManagerStub::OnRemoteRequestInner()` 中没有对应的分支。带有这 6 个请求码的请求进入 `default` 分支，交给 `IPCObjectStub::OnRemoteRequest()` 处理，并记录一条 `unknown transaction code` 日志。

自动生成。

<!-- GEN:unhandled -->
| 请求码 |
| --- |
| `TRANS_ID_SET_FREEZE_EVENT` |
| `TRANS_ID_ADD_VIRTUAL_SCREEN_SURFACE` |
| `TRANS_ID_REMOVE_VIRTUAL_SCREEN_SURFACE` |
| `TRANS_ID_SET_VIRTUAL_SCREEN_AS_DEFAULT` |
| `TRANS_ID_ADD_SURFACE_NODE` |
| `TRANS_ID_REMOVE_SURFACE_NODE` |
<!-- /GEN -->

在本仓库的产品代码中，`screen_session_manager_proxy.cpp` 的 `AddVirtualScreenSurface()` 和 `RemoveVirtualScreenSurface()` 发送其中的 `TRANS_ID_ADD_VIRTUAL_SCREEN_SURFACE` 和 `TRANS_ID_REMOVE_VIRTUAL_SCREEN_SURFACE`。第 4.9 节显示 `DisplayManager` 客户端会到达这两个方法，但 stub 没有处理这两个请求码的分支。其余 4 个请求码在本仓库的产品代码中没有找到发送方；其中 `TRANS_ID_SET_VIRTUAL_SCREEN_AS_DEFAULT` 在 `IScreenSessionManager` 中没有对应的方法，客户端库 `dm/src/display_manager_adapter.cpp` 中的 `SetVirtualScreenAsDefault()` 只调用分离架构的 proxy。分离架构的接口 `IDisplayManager` 由 IDL 生成，生成结果不在仓库中，没有检查。

### 5.2 没有请求码的声明

下面的声明没有任何请求码到达，只能从进程内调用，或者经第 6 节的转发接口到达。

自动生成。

<!-- GEN:uncoded -->
| 方法 | 参数 | 返回类型 | 调用方 |
| --- | --- | --- | --- |
| `GetDisplayInfoById` | `DisplayId displayId` | `sptr<DisplayInfo>` | DM、Lite |
| `AddVirtualScreenSurface` | `ScreenId screenId, sptr<IBufferProducer> surface, const DMRect& surfaceRegion` | `DMError` | DM |
| `RemoveVirtualScreenSurface` | `ScreenId screenId, sptr<IBufferProducer> surface` | `DMError` | DM |
| `SetFreeze` | `std::vector<DisplayId> displayIds, bool isFreeze` | `bool` | DM |
| `AddSurfaceNodeToDisplay` | `DisplayId displayId, std::shared_ptr<class RSSurfaceNode>& surfaceNode, bool onTop` | `DMError` | DM |
| `RemoveSurfaceNodeFromDisplay` | `DisplayId displayId, std::shared_ptr<class RSSurfaceNode>& surfaceNode` | `DMError` | DM |
<!-- /GEN -->

- `GetDisplayInfoById(DisplayId)`：主接口的 stub 在 `TRANS_ID_GET_DISPLAY_BY_ID` 的分支中调用的是带 `isGetActualInfo` 的声明；转发接口的 stub 调用的是这一个声明。
- `AddVirtualScreenSurface`、`RemoveVirtualScreenSurface`、`SetFreeze`、`AddSurfaceNodeToDisplay`、`RemoveSurfaceNodeFromDisplay`：主接口的 stub 没有调用它们的分支。前两个方法的 proxy 发送的请求码见第 5.1 节；后三个方法与第 5.1 节中名称相近的请求码相对应，但 stub 中没有分支可以证明这一点。

## 6. 转发请求：`IScreenSessionManagerLite`

这个接口的描述符是 `OHOS.IScreenSessionManagerLite`，请求码是独立的枚举 `ScreenManagerLiteMessage`。`ScreenSessionManagerLite` 实现这个接口，把每个请求转发给 `IScreenSessionManager` 中同名的声明。它不是 SA，由窗口服务进程中的 `SessionManagerLite` 使用，见 `README.md` 第 9 节。它只转发 9 个请求，请求码的编号也与主接口不同。

`dm_lite/` 下的 Lite 客户端不经过这个接口。合一架构下，Lite 客户端的 `DisplayManagerLiteProxy` 使用主接口的请求码，直接与 `ScreenSessionManagerStub` 对接。第 4 节“调用方”一栏中的 Lite 指的是这条路径。

自动生成。

<!-- GEN:lite -->
| 请求码 | 转发到的接口方法 | 参数 |
| --- | --- | --- |
| `TRANS_ID_GET_CUTOUT_INFO` | `GetCutoutInfo` | `DisplayId displayId` |
| `TRANS_ID_GET_DEFAULT_DISPLAY_INFO` | `GetDefaultDisplayInfo` | `int32_t userId` |
| `TRANS_ID_GET_DISPLAY_BY_ID` | `GetDisplayInfoById` | `DisplayId displayId` |
| `TRANS_ID_REGISTER_DISPLAY_MANAGER_AGENT` | `RegisterDisplayManagerAgent` | `const sptr<IDisplayManagerAgent>& displayManagerAgent, DisplayManagerAgentType type` |
| `TRANS_ID_SCENE_BOARD_GET_FOLD_DISPLAY_MODE` | `GetFoldDisplayMode` | `无` |
| `TRANS_ID_SCENE_BOARD_GET_FOLD_STATUS` | `GetFoldStatus` | `无` |
| `TRANS_ID_SCENE_BOARD_IS_FOLDABLE` | `IsFoldable` | `无` |
| `TRANS_ID_SCENE_BOARD_SET_FOLD_DISPLAY_MODE` | `SetFoldDisplayMode` | `const FoldDisplayMode displayMode` |
| `TRANS_ID_UNREGISTER_DISPLAY_MANAGER_AGENT` | `UnregisterDisplayManagerAgent` | `const sptr<IDisplayManagerAgent>& displayManagerAgent, DisplayManagerAgentType type` |
<!-- /GEN -->

## 7. 通知：`IDisplayManagerAgent`

客户端通过 `RegisterDisplayManagerAgent(agent, type)` 登记 agent，`DisplayManagerAgentType` 共 <!-- GEN:agent:kinds -->20<!-- /GEN --> 种。DMS 通知客户端时，按通知的内容只发给登记了相应类型的 agent。“接收的 agent 类型”一栏由脚本从 `screen_session_manager_adapter.cpp` 和 `screen_session_manager.cpp` 中提取。其中 `NotifyBrightnessInfoChanged` 和 `NotifyRecordingDisplayChanged` 不经过适配层，由 `ScreenSessionManager` 直接发送。

<!-- GEN:agent:methods -->28<!-- /GEN --> 条通知中，<!-- GEN:agent:tested -->20<!-- /GEN --> 条有用例，<!-- GEN:agent:untested -->8<!-- /GEN --> 条还没有：<!-- GEN:agent:untested-names -->`OnDisplayCreate()`、`NotifyScreenMagneticStateChanged()`、`NotifyAbnormalScreenConnectChange()`、`NotifyBrightnessInfoChanged()`、`OnDisplayAttributeChange()`、`NotifyRecordingDisplayChanged()`、`NotifyTentModeChanged()` 和 `NotifySecondaryDisplayAvailable()`<!-- /GEN -->。

自动生成。

<!-- GEN:agents -->
| 通知 | 参数 | 接收的 agent 类型 | 用例 |
| --- | --- | --- | --- |
| `NotifyDisplayPowerEvent` | `DisplayPowerEvent event, EventStatus status` | `DISPLAY_POWER_EVENT_LISTENER` | 有 |
| `NotifyDisplayStateChanged` | `DisplayId id, DisplayState state` | `DISPLAY_STATE_LISTENER` | 有 |
| `OnScreenConnect` | `sptr<ScreenInfo>` | `SCREEN_EVENT_LISTENER` | 有 |
| `OnScreenDisconnect` | `ScreenId` | `SCREEN_EVENT_LISTENER` | 有 |
| `OnScreenChange` | `const sptr<ScreenInfo>&, ScreenChangeEvent` | `SCREEN_EVENT_LISTENER` | 有 |
| `OnScreenGroupChange` | `const std::string& trigger, const std::vector<sptr<ScreenInfo>>&, ScreenGroupChangeEvent` | `SCREEN_EVENT_LISTENER` | 有 |
| `OnDisplayCreate` | `sptr<DisplayInfo>` | `DISPLAY_EVENT_LISTENER` |  |
| `OnDisplayDestroy` | `DisplayId` | `DISPLAY_EVENT_LISTENER` | 有 |
| `OnDisplayChange` | `sptr<DisplayInfo>, DisplayChangeEvent` | `DISPLAY_EVENT_LISTENER` | 有 |
| `OnScreenshot` | `sptr<ScreenshotInfo>` | `SCREENSHOT_EVENT_LISTENER` | 有 |
| `NotifyPrivateWindowStateChanged` | `bool hasPrivate` | `PRIVATE_WINDOW_LISTENER` | 有 |
| `NotifyPrivateStateWindowListChanged` | `DisplayId id, std::vector<std::string> privacyWindowList` | `PRIVATE_WINDOW_LIST_LISTENER` | 有 |
| `NotifyFoldStatusChanged` | `FoldStatus` | `FOLD_STATUS_CHANGED_LISTENER` | 有 |
| `NotifyFoldAngleChanged` | `std::vector<float> foldAngles` | `FOLD_ANGLE_CHANGED_LISTENER` | 有 |
| `NotifyCaptureStatusChanged` | `bool isCapture` | `CAPTURE_STATUS_CHANGED_LISTENER` | 有 |
| `NotifyDisplayChangeInfoChanged` | `const sptr<DisplayChangeInfo>& info` | `DISPLAY_UPDATE_LISTENER` | 有 |
| `NotifyDisplayModeChanged` | `FoldDisplayMode` | `DISPLAY_MODE_CHANGED_LISTENER` | 有 |
| `NotifyAvailableAreaChanged` | `DMRect, DisplayId` | `AVAILABLE_AREA_CHANGED_LISTENER` | 有 |
| `NotifyScreenMagneticStateChanged` | `bool isMagneticState` | `SCREEN_MAGNETIC_STATE_CHANGED_LISTENER` |  |
| `NotifyScreenModeChange` | `const std::vector<sptr<ScreenInfo>>& screenInfos` | `SCREEN_MODE_CHANGE_EVENT_LISTENER` | 有 |
| `NotifyAbnormalScreenConnectChange` | `ScreenId screenId` | `ABNORMAL_SCREEN_CONNECT_CHANGE_LISTENER` |  |
| `NotifyBrightnessInfoChanged` | `ScreenId screenId, const ScreenBrightnessInfo& info` | `BRIGHTNESS_INFO_CHANGED_LISTENER` |  |
| `OnDisplayAttributeChange` | `sptr<DisplayInfo> displayInfo, const std::vector<std::string>& attributes` | `DISPLAY_ATTRIBUTE_CHANGED_LISTENER` |  |
| `NotifyRecordingDisplayChanged` | `const std::vector<DisplayId>& displayIds` | `SCREEN_EVENT_LISTENER` |  |
| `NotifyDisplayStateChangedById` | `ScreenId screenId, DisplayState state` | `DISPLAY_STATE_LISTENER` | 有 |
| `NotifySpecifiedDisplayPowerEvent` | `DisplayId displayId, DisplayPowerEvent event, EventStatus status` | `DISPLAY_POWER_EVENT_LISTENER` | 有 |
| `NotifyTentModeChanged` | `TentMode tentMode` | `TENT_MODE_CHANGED_LISTENER` |  |
| `NotifySecondaryDisplayAvailable` | `bool isAvailable` | `SECONDARY_DISPLAY_AVAILABLE_LISTENER` |  |
<!-- /GEN -->

## 8. 回调：`IScreenSessionManagerClient`

SceneBoard 通过 `SetClient()` 把自己的 `ScreenSessionManagerClient` 登记到 DMS，DMS 通过这个接口的方法把屏幕、折叠、电源等变化通知 SceneBoard。主机侧用例用 `ScreenSessionManagerClientMock` 接收回调并断言。<!-- GEN:client:methods -->41<!-- /GEN --> 条回调中，<!-- GEN:client:tested -->24<!-- /GEN --> 条有用例，<!-- GEN:client:untested -->17<!-- /GEN --> 条还没有。接口新增、还没有归入以下各组的方法列在第 8.9 节。

### 8.1 屏幕

自动生成。

<!-- GEN:client:screen -->
| 方法 | 参数 | 返回类型 | 用例 |
| --- | --- | --- | --- |
| `OnScreenConnectionChanged` | `SessionOption option, ScreenEvent screenEvent` | `void` | 有 |
| `OnPropertyChanged` | `ScreenId screenId, const ScreenProperty& property, ScreenPropertyChangeReason reason` | `void` | 有 |
| `OnFoldPropertyChange` | `ScreenId screenId, const ScreenProperty& property, ScreenPropertyChangeReason reason, FoldDisplayMode displayMode, ScreenProperty& midProperty` | `bool` | 有 |
| `OnScreenModeChanged` | `ScreenModeChangeEvent screenModeChangeEvent` | `void` |  |
| `OnScreenExtendChanged` | `ScreenId mainScreenId, ScreenId extendScreenId` | `void` |  |
| `OnExtendScreenConnectStatusChanged` | `ScreenId screenId, ExtendScreenConnectStatus extendScreenConnectStatus` | `void` |  |
| `OnExtendDisplayNodeChange` | `ScreenId mainScreenId, ScreenId extendScreenId` | `bool` |  |
| `OnCreateScreenSessionOnly` | `ScreenId screenId, ScreenId rsId, const std::string& name, sptr<IRemoteObject> renderSession, bool isExtend` | `bool` | 有 |
| `OnMainDisplayNodeChange` | `ScreenId mainScreenId, ScreenId extendScreenId, ScreenId extendRSId` | `bool` |  |
| `SetScreenCombination` | `ScreenId mainScreenId, ScreenId extendScreenId, ScreenCombination extendCombination` | `void` | 有 |
| `SetDisplayNodeScreenId` | `ScreenId screenId, ScreenId displayNodeScreenId` | `void` | 有 |
| `SetDisplayNodeRSScreenId` | `ScreenId screenId, ScreenId rsScreenId` | `void` |  |
| `SetInternalClipToBounds` | `ScreenId screenId, bool clipToBounds` | `void` |  |
| `OnVirtualScreenDisconnected` | `DisplayId displayId` | `void` | 有 |
| `OnAnimationFinish` | `无` | `void` | 有 |
<!-- /GEN -->

### 8.2 折叠

自动生成。

<!-- GEN:client:fold -->
| 方法 | 参数 | 返回类型 | 用例 |
| --- | --- | --- | --- |
| `OnSuperFoldStatusChanged` | `ScreenId screenId, SuperFoldStatus superFoldStatus` | `void` |  |
| `OnUpdateFoldDisplayMode` | `FoldDisplayMode displayMode` | `void` | 有 |
| `OnBeforeScreenPropertyChanged` | `FoldStatus foldStatus` | `void` |  |
| `OnTentModeChange` | `TentMode tentMode` | `void` |  |
| `OnSecondaryReflexionChanged` | `ScreenId screenId, bool isSecondaryReflexion` | `void` |  |
<!-- /GEN -->

### 8.3 电源与显示状态

自动生成。

<!-- GEN:client:power -->
| 方法 | 参数 | 返回类型 | 用例 |
| --- | --- | --- | --- |
| `OnPowerStatusChanged` | `DisplayPowerEvent event, EventStatus status, PowerStateChangeReason reason` | `void` | 有 |
| `OnDisplayStateChanged` | `DisplayId defaultDisplayId, sptr<DisplayInfo> displayInfo, const std::map<DisplayId, sptr<DisplayInfo>>& displayInfoMap, DisplayStateChangeType type` | `void` | 有 |
<!-- /GEN -->

### 8.4 旋转与悬停

自动生成。

<!-- GEN:client:rotation -->
| 方法 | 参数 | 返回类型 | 用例 |
| --- | --- | --- | --- |
| `OnSensorRotationChanged` | `ScreenId screenId, float sensorRotation, bool isSwitchUser` | `void` |  |
| `OnScreenOrientationChanged` | `ScreenId screenId, float screenOrientation` | `void` | 有 |
| `OnScreenOrientationChangedWithOptions` | `ScreenId screenId, float screenOrientation, const OrientationOptions& options` | `void` | 有 |
| `OnScreenRotationLockedChanged` | `ScreenId screenId, bool isLocked` | `void` | 有 |
| `OnHoverStatusChanged` | `ScreenId screenId, int32_t hoverStatus, bool needRotate` | `void` |  |
<!-- /GEN -->

### 8.5 截屏与相机

自动生成。

<!-- GEN:client:capture -->
| 方法 | 参数 | 返回类型 | 用例 |
| --- | --- | --- | --- |
| `OnScreenshot` | `DisplayId displayId` | `void` | 有 |
| `ScreenCaptureNotify` | `ScreenId mainScreenId, int32_t uid, const std::string& clientName, uint32_t tokenId, const std::vector<std::string>& permissions` | `void` | 有 |
| `OnCameraBackSelfieChanged` | `ScreenId screenId, bool isCameraBackSelfie` | `void` | 有 |
<!-- /GEN -->

### 8.6 窗口状态

自动生成。

<!-- GEN:client:window -->
| 方法 | 参数 | 返回类型 | 用例 |
| --- | --- | --- | --- |
| `OnImmersiveStateChanged` | `ScreenId screenId, bool& immersive` | `void` | 有 |
| `OnGetSurfaceNodeIdsFromMissionIdsChanged` | `std::vector<uint64_t>& missionIds, std::vector<uint64_t>& surfaceNodeIds, const std::vector<uint32_t>& needWindowTypeList, bool isNeedForceCheck` | `void` | 有 |
| `OnSetSurfaceNodeIdsChanged` | `DisplayId displayId, const std::vector<uint64_t>& surfaceNodeIds` | `void` | 有 |
| `OnRegisterSessionSurfaceListenerChanged` | `const sptr<ISessionSurfaceListener>& listener, const std::vector<int32_t>& persistentIdList` | `WSError` | 有 |
| `OnUnregisterSessionSurfaceListenerChanged` | `const sptr<ISessionSurfaceListener>& listener` | `WSError` | 有 |
<!-- /GEN -->

### 8.7 其他

自动生成。

<!-- GEN:client:misc -->
| 方法 | 参数 | 返回类型 | 用例 |
| --- | --- | --- | --- |
| `SwitchUserCallback` | `std::vector<int32_t> oldScbPids, int32_t currentScbPid` | `void` |  |
| `SetVirtualPixelRatioSystem` | `ScreenId screenId, float virtualPixelRatio` | `void` | 有 |
| `OnFoldStatusChangedReportUE` | `const std::vector<std::string>& screenFoldInfo` | `void` | 有 |
| `OnTransRSEvent` | `const sptr<RSEventDataBase>& param` | `void` |  |
| `OnScreenClosedStateChange` | `ScreenClosedState screenClosedState` | `void` |  |
<!-- /GEN -->

### 8.8 信息导出

自动生成。

<!-- GEN:client:dump -->
| 方法 | 参数 | 返回类型 | 用例 |
| --- | --- | --- | --- |
| `OnDumperClientScreenSessions` | `无` | `std::string` |  |
<!-- /GEN -->

### 8.9 没有归组的方法

自动生成。接口新增、还没有归入以上各组的方法列在这里，把方法名写进 `gen_external_interfaces.py` 的 `CLIENT_GROUPS` 之后就出现在所在组的表中。目前<!-- GEN:client:ungrouped-sentence -->没有<!-- /GEN -->。

<!-- GEN:client:ungrouped -->

<!-- /GEN -->

## 9. 不经过以上接口的入口

其他组件也会直接调用 DMS，这些调用不经过请求码。它们同样是 DMS 对外提供的行为，用例需要通过替身触发。下表列出 DMS 登记这些回调的位置，均在 `window_scene/screen_session_manager/src/` 下。

| 来源 | DMS 接收调用的方式 |
| --- | --- |
| RenderService 的屏幕变化 | `screen_session_manager.cpp` 通过 `rsInterface_.SetScreenChangeCallback()` 登记回调，回调进入 `ScreenSessionManager::OnScreenChange()` |
| RenderService 的首帧提交 | `screen_session_manager.cpp` 调用 `RSInterfaces::GetInstance().RegisterFirstFrameCommitCallback()` |
| 传感器的姿态和霍尔数据 | `DMS::ScreenSensorMgr`、`SuperFoldSensorManager`、`SecondaryFoldSensorManager` 的 `RegisterPostureCallback()` 和 `RegisterHallCallback()` |
| 应用的状态 | `DMS::ScreenSensorMgr` 的 `RegisterApplicationStateObserver()` |
| 系统参数 | `screen_session_manager.cpp` 和 `fold_screen_controller/super_fold_state_manager.cpp` 用 `WatchParameter()` 登记 `BootFinishedCallback` 和 `BootFinishedUnfreezeCallback` |
| 公共事件 | `ScreenSessionPublish` 的 `RegisterLowTempSubscriber()`、`RegisterUserSwitchedSubscriber()`、`RegisterOnehopDeviceDownSubscriber()` |
| samgr 的系统能力管理 | `ScreenSessionManager` 作为 `SystemAbility` 重写的 `OnStart()`、`OnAddSystemAbility()` 和 `Dump()`，以及 `AddSystemAbilityListener()` 登记的通知 |
| agent 和 SceneBoard 客户端的死亡通知 | DMS 用 `AddDeathRecipient()` 登记，收到通知后进入 `OnRemoteDied()`；客户端也可以通过第 4.15 节的 `RegisterClientDeathListener()` 登记其他对象的死亡通知 |

现有的用例经过了其中两个入口：屏幕变化（图形替身的 `RsStub::TriggerScreenChange()`，测试基类的 `ConnectScreen()` 和 `DisconnectScreen()` 封装了它）和启动（测试基类的 `StartDms()` 调用 `OnStart()`）。其余入口还没有用例。各个入口的替身位于 `window_scene/test/dms_host_test/stubs/` 下对应的模块目录中。

## 10. 待确认

1. 第 4 节的分组是按方法名和请求码归类的，用于安排用例的顺序，可以调整。一个方法最多属于一个组；还没有归组的声明列在第 4.17 节。
2. 先为哪一组请求编写用例。
