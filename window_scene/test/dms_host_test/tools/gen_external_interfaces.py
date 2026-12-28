#!/usr/bin/env python3
# Copyright (c) 2026 Huawei Device Co., Ltd.
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
"""Fill the generated parts of the documents under docs/dms/dms_host_test/ from the product code.

The documents state facts of the product code and of the tests: what the display manager service
(DMS) offers to the other modules, how many declarations an interface has, how many tests exist.
Every such fact is written here and not by hand, so that a change of the product code or of the
tests cannot leave a number or a table behind:

- every method that IScreenSessionManager declares, with the request code that reaches it in the
  stub, the clients of this repository that reach it and whether a host test calls it;
- the requests of the lite interface and the method that each one forwards to;
- the notifications of IDisplayManagerAgent and the kinds of agent that receive each one;
- the methods of IScreenSessionManagerClient, through which DMS calls the SceneBoard;
- the counts of the tests, in all and by the parts of the design document that describe them;
- the macros that the product build defines and the host build does not.

The script replaces what stands between a line "<!-- GEN:name -->" and the next "<!-- /GEN -->"
with the same name. Between the two marks on one line it writes a number or a phrase, and on lines
of its own a table. The rest of the documents is written by hand.

A method that is in no group of the interface list does not stop the script: it is listed in the
table of the methods without a group, and --report names it. The same holds for a test file that no
part of the design document describes.

usage: gen_external_interfaces.py [--check | --report]

--check    Fails when a document is not what the script would write, and changes nothing.
--report   Writes the documents as without an option, then prints what needs attention: the
           declarations without a test, the methods in no group, the notifications and the callbacks
           without a test, the test files that the design document does not describe, the macros of
           the product build that the host build does not define, and the waits, the threads and the
           sleeps that the product code has outside of its baseline.

A client does not call the methods of the interface directly: it calls a method of a client
library, which calls the next one and, at the end, the interface. The script follows these calls
through the client libraries of this repository: ScreenSessionManagerClient, and BaseAdapter,
DisplayManagerAdapter and ScreenManagerAdapter in dm/src/display_manager_adapter.cpp. The client
library of dm_lite holds a proxy of the DMS; a call through such a member is found as well. The
script finds the callers of these libraries by their usual spelling in the product code. A caller
that reaches a client library in another way, and a caller in another repository, are not found.
"""

import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
HOST_TEST = os.path.join(REPO, 'window_scene', 'test', 'dms_host_test')
HOST_TEST_RELATIVE = 'window_scene/test/dms_host_test'

# The documents, with the name that the output uses.
DOCUMENTS = [
    ('interfaces', 'docs/dms/dms_host_test/dms_external_interfaces.md'),
    ('design', 'docs/dms/dms_host_test/dms_host_test.md'),
    ('share', 'docs/dms/dms_host_test/dms_host_test_share.md'),
]

INTERFACE = 'window_scene/screen_session_manager/include/zidl/screen_session_manager_interface.h'
STUB = 'window_scene/screen_session_manager/src/zidl/screen_session_manager_stub.cpp'
LITE_STUB = 'window_scene/screen_session_manager/src/zidl/screen_session_manager_lite_stub.cpp'
LITE_SERVICE = 'window_scene/screen_session_manager/src/screen_session_manager_lite.cpp'
REQUEST_CODES = 'dmserver/include/display_manager_interface_code.h'
CLIENT_INTERFACE = ('window_scene/screen_session_manager_client/include/zidl/'
                    'screen_session_manager_client_interface.h')
DMS_ADAPTER = 'window_scene/screen_session_manager/src/screen_session_manager_adapter.cpp'
CLIENT_ADAPTER = 'window_scene/screen_session_manager_client/src/screen_session_manager_client.cpp'
DM_ADAPTER = 'dm/src/display_manager_adapter.cpp'
AGENT_INTERFACE = 'dm/include/zidl/idisplay_manager_agent.h'
CMAKE_LISTS = os.path.join(HOST_TEST_RELATIVE, 'CMakeLists.txt')
PRODUCT_BUILD = 'window_scene/screen_session_manager/BUILD.gn'

# The kind of agent that receives a notification which the adapter of DMS does not send itself.
DIRECT_NOTIFICATIONS = {
    'NotifyBrightnessInfoChanged': 'BRIGHTNESS_INFO_CHANGED_LISTENER',
    'NotifyRecordingDisplayChanged': 'SCREEN_EVENT_LISTENER',
}

# The client libraries through which a request reaches the interface, the directories whose code
# uses them, and how the document names the caller.
CLIENT_LIBRARIES = [
    ('JS', ('window_scene/interfaces/kits/', 'interfaces/kits/')),
    ('WMS', ('window_scene/session_manager', 'window_scene/session/', 'window_scene/intention_event',
             'window_scene/common/', 'wmserver/')),
    ('wm', ('wm/',)),
    ('DM', ('dm/',)),
    ('Lite', ('dm_lite/',)),
]
LIBRARY_DESCRIPTIONS = ['SceneBoard 使用的 JS 和 ANI 接口', '窗口管理服务', '`wm/` 中的客户端代码',
                        '`DisplayManager` 客户端', 'Lite 客户端']

# The methods of IScreenSessionManager in the groups of the document. The grouping is made for
# planning the test cases; it is not part of the interface. A method that is in no group is listed
# in the table of the methods without a group until it is put into one; a name that is in a group
# but not in the interface is reported.
GROUPS = [
    ('display-info', [
        'GetDefaultDisplayInfo', 'GetDisplayInfoById', 'GetVisibleAreaDisplayInfoById',
        'GetDisplayInfoByScreen', 'GetAllDisplayIds', 'GetPrimaryDisplayInfo', 'GetPrimaryDisplayId',
        'GetAllDisplayPhysicalResolution', 'GetDisplayCapability', 'GetScreenAreaOfDisplayArea',
        'GetAvailableArea', 'GetExpandAvailableArea', 'GetCutoutInfo', 'GetRoundedCorner',
        'GetDensityInCurResolution', 'GetBrightnessInfo']),
    ('screen-info', [
        'GetScreenInfoById', 'GetScreenGroupInfoById', 'GetAllScreenInfos', 'GetPhysicalScreenIds',
        'GetInternalScreenId', 'IsOnboardDisplay', 'GetDeviceScreenConfig', 'GetScreenCombination',
        'GetIsRealScreen', 'GetExtendScreenConnectStatus', 'GetScreenCapability',
        'SetResolution', 'SetScreenActiveMode', 'SetOrientation', 'SetVirtualPixelRatio',
        'SetVirtualPixelRatioSystem', 'SetDefaultDensityDpi', 'SetPrimaryDisplaySystemDpi',
        'SetDisplayScale', 'GetSupportsInput', 'SetSupportsInput', 'RSIOPluginRenderParamUpdate']),
    ('snapshot', [
        'GetDisplaySnapshot', 'GetDisplayHDRSnapshot', 'GetDisplaySnapshotWithOption',
        'GetDisplayHDRSnapshotWithOption', 'GetScreenCapture', 'GetSnapshotByPicker', 'IsCaptured',
        'IsCapturedByBundleNameList']),
    ('hook', [
        'UpdateDisplayHookInfo', 'GetDisplayHookInfo', 'UpdateAdaptiveResolutionHook',
        'IsDisplayHookedByUid']),
    ('color', [
        'GetScreenSupportedColorGamuts', 'GetScreenColorGamut', 'SetScreenColorGamut',
        'GetScreenGamutMap', 'SetScreenGamutMap', 'SetScreenColorTransform', 'GetPixelFormat',
        'SetPixelFormat', 'GetSupportedHDRFormats', 'GetScreenHDRFormat', 'SetScreenHDRFormat',
        'GetSupportedColorSpaces', 'GetScreenColorSpace', 'SetScreenColorSpace',
        'SetSkipColorSpaceConversion', 'SetForceCloseHdr']),
    ('rotation', [
        'IsScreenRotationLocked', 'SetScreenRotationLocked', 'SetScreenRotationLockedFromJs',
        'GetSuperRotation']),
    ('power', [
        'WakeUpBegin', 'WakeUpEnd', 'SuspendBegin', 'SuspendEnd', 'SetScreenPowerById',
        'SetSpecifiedScreenPower', 'SetScreenPowerForAll', 'SetScreenPowerForSpecifiedId',
        'GetScreenPower', 'SetDisplayState', 'GetDisplayState', 'NotifyDisplayEvent',
        'TryToCancelScreenOff', 'SetScreenBrightness', 'GetScreenBrightness', 'SetScreenOffDelayTime',
        'SetScreenOnDelayTime', 'SynchronizePowerStatus', 'SyncScreenPowerState', 'SetPowerStateForAod',
        'NotifyAodOpCompletion', 'DisablePowerOffRenderControl']),
    ('fold', [
        'SetFoldDisplayMode', 'SetFoldDisplayModeFromJs', 'GetFoldDisplayMode', 'IsFoldable',
        'GetFoldStatus', 'GetSuperFoldStatus', 'GetCurrentFoldCreaseRegion', 'GetLiveCreaseRegion',
        'SetLandscapeLockStatus', 'MakeUniqueScreen', 'SetFoldStatusLocked', 'SetFoldStatusLockedFromJs',
        'ForceSetFoldStatusAndLock', 'RestorePhysicalFoldStatus', 'SetFoldStatusExpandAndLocked',
        'NotifyFoldToExpandCompletion', 'UpdateSuperFoldAvailableArea',
        'UpdateSuperFoldExpandAvailableArea', 'GetTentModeStatus']),
    ('virtual-screen', [
        'CreateVirtualScreen', 'DestroyVirtualScreen', 'SetVirtualScreenSurface',
        'AddVirtualScreenBlockList', 'RemoveVirtualScreenBlockList', 'AddVirtualScreenWhiteList',
        'RemoveVirtualScreenWhiteList', 'SetVirtualMirrorScreenCanvasRotation',
        'RemoveVirtualScreenFromGroup', 'ResizeVirtualScreen', 'GetVirtualScreenFlag',
        'SetVirtualScreenFlag', 'SetVirtualMirrorScreenScaleMode', 'SetVirtualScreenRefreshRate',
        'SetVirtualScreenBlackList', 'SetVirtualScreenStatus', 'SetVirtualScreenSecurityExemption',
        'SetVirtualScreenMaxRefreshRate', 'SetVirtualDisplayMuteFlag', 'SetVirtualScreenAutoRotation',
        'SetVirtualScreenCursorMode', 'AddVirtualScreenSurface', 'RemoveVirtualScreenSurface',
        'AddSurfaceNodeToDisplay', 'RemoveSurfaceNodeFromDisplay']),
    ('mirror-expand', [
        'MakeMirror', 'MakeMirrorForRecord', 'QueryMultiScreenCapture', 'SetMultiScreenMode',
        'SetMultiScreenRelativePosition', 'MakeExpand', 'StopMirror', 'StopExpand', 'DisableMirror',
        'SetDefaultMultiScreenModeWhenSwitchUser', 'NotifyExtendScreenCreateFinish',
        'NotifyExtendScreenDestroyFinish', 'MakeWindowMirror', 'StopWindowMirror', 'UpdateWindowMirror',
        'GetSecondaryDisplayAvailable', 'StartSecondaryDisplay', 'StopSecondaryDisplay']),
    ('privacy', [
        'HasPrivateWindow', 'HasImmersiveWindow', 'GetBundleName', 'SetScreenPrivacyState',
        'SetPrivacyStateByDisplayId', 'SetScreenPrivacyWindowList', 'SetScreenPrivacyWindowTagSwitch',
        'SetScreenSkipProtectedWindow', 'SetScreenPrivacyMaskImage']),
    ('freeze', ['ProxyForFreeze', 'ResetAllFreezeStatus', 'SetFreeze']),
    ('sceneboard-report', [
        'SetClient', 'UpdateScreenDirectionInfo', 'UpdateScreenRotationProperty', 'UpdateAvailableArea',
        'NotifyDisplayChangeInfoChanged', 'SyncScreenPropertyChangedToServer',
        'NotifyScreenConnectCompletion', 'NotifySwitchUserAnimationFinish', 'NotifyBootAnimationFinished',
        'RecordEventFromScb', 'SetCameraStatus', 'SetSystemKeyboardStatus', 'SetHoverBlockList',
        'SetScreenSwitchState', 'NotifyIsFullScreenInForceSplitMode', 'NotifyScreenMaskAppear']),
    ('screen-property', [
        'GetScreenProperty', 'GetPhyScreenProperty', 'GetDisplayNode', 'ConvertScreenIdToRsScreenId',
        'GetRenderSession', 'GetKeyboardState', 'GetCurvedCompressionArea']),
    ('listeners', [
        'RegisterDisplayManagerAgent', 'UnregisterDisplayManagerAgent', 'RegisterDisplayAttributeAgent',
        'UnRegisterDisplayAttribute', 'RegisterClientDeathListener', 'SwitchUser']),
    ('dump', ['DumpAllScreensInfo', 'DumpSpecialScreenInfo']),
]

# The methods of IScreenSessionManagerClient in the groups of the document.
CLIENT_GROUPS = [
    ('screen', [
        'OnScreenConnectionChanged', 'OnPropertyChanged', 'OnFoldPropertyChange', 'OnScreenModeChanged',
        'OnScreenExtendChanged', 'OnExtendScreenConnectStatusChanged', 'OnExtendDisplayNodeChange',
        'OnCreateScreenSessionOnly', 'OnMainDisplayNodeChange', 'SetScreenCombination',
        'SetDisplayNodeScreenId', 'SetDisplayNodeRSScreenId', 'SetInternalClipToBounds',
        'OnVirtualScreenDisconnected', 'OnAnimationFinish']),
    ('fold', [
        'OnSuperFoldStatusChanged', 'OnUpdateFoldDisplayMode', 'OnBeforeScreenPropertyChanged',
        'OnTentModeChange', 'OnSecondaryReflexionChanged']),
    ('power', ['OnPowerStatusChanged', 'OnDisplayStateChanged']),
    ('rotation', [
        'OnSensorRotationChanged', 'OnScreenOrientationChanged', 'OnScreenOrientationChangedWithOptions',
        'OnScreenRotationLockedChanged', 'OnHoverStatusChanged']),
    ('capture', ['OnScreenshot', 'ScreenCaptureNotify', 'OnCameraBackSelfieChanged']),
    ('window', [
        'OnImmersiveStateChanged', 'OnGetSurfaceNodeIdsFromMissionIdsChanged', 'OnSetSurfaceNodeIdsChanged',
        'OnRegisterSessionSurfaceListenerChanged', 'OnUnregisterSessionSurfaceListenerChanged']),
    ('misc', [
        'SwitchUserCallback', 'SetVirtualPixelRatioSystem', 'OnFoldStatusChangedReportUE',
        'OnTransRSEvent', 'OnScreenClosedStateChange']),
    ('dump', ['OnDumperClientScreenSessions']),
]

# The parts of section 9.2 of the design document that describe the tests: the title of the group
# of the interface list, then for each part its name in a block, its title in the design document
# and the test files whose cases it describes, under test/. The counts of the design document come
# from here and from the test files. A test file that no part names is reported, and so is a file
# that no longer exists.
TEST_SECTIONS = [
    ('显示信息查询', [
        ('display-info', '显示的信息', ['display_info_test.cpp']),
        ('display-info-query', '显示信息的其余查询', ['display_query_test.cpp'])]),
    ('屏幕信息查询与参数设置', [
        ('screen-session', '屏幕的接入和断开', ['dms_startup_test.cpp', 'screen_session_test.cpp']),
        ('screen-info', '屏幕的信息和屏幕参数',
         ['screen_info_test.cpp', 'screen_parameter_test.cpp', 'device_screen_test.cpp'])]),
    ('截图与录制', [('snapshot', '截图与录制', ['snapshot_test.cpp'])]),
    ('显示钩子', [('hook', '显示钩子', ['display_hook_test.cpp'])]),
    ('色彩与像素格式', [('color', '色彩与像素格式', ['screen_color_test.cpp', 'hdr_test.cpp'])]),
    ('旋转与旋转锁', [('rotation', '旋转与旋转锁', ['rotation_lock_test.cpp'])]),
    ('电源、状态与亮度', [('power', '电源、状态与亮度', ['power_test.cpp'])]),
    ('折叠', [('fold', '折叠', ['fold_screen_test.cpp'])]),
    ('虚拟屏', [('virtual-screen', '虚拟屏', ['virtual_screen_test.cpp', 'virtual_screen_setting_test.cpp',
                                           'virtual_screen_display_test.cpp'])]),
    ('镜像与扩展', [('mirror-expand', '镜像与扩展',
                 ['screen_mirror_test.cpp', 'multi_screen_mode_test.cpp', 'window_mirror_test.cpp'])]),
    ('隐私与窗口状态', [('privacy', '隐私与窗口状态', ['privacy_window_test.cpp'])]),
    ('冻结', [('freeze', '冻结', ['freeze_test.cpp'])]),
    ('SceneBoard 向 DMS 上报状态', [('sceneboard-report', 'SceneBoard 向 DMS 上报状态', ['scene_board_report_test.cpp'])]),
    ('屏幕属性查询', [('screen-property', '屏幕属性查询', ['screen_property_test.cpp'])]),
    ('登记监听者与切换用户', [('listeners', '登记监听者与切换用户', ['listener_registration_test.cpp'])]),
    ('信息导出', [('dump', '信息导出', ['dump_test.cpp'])]),
]

# The macros that the product build defines under a condition that the configuration of the host
# test does not select. Section 5.5 of the design document lists them; another one is reported.
PRODUCT_DEFINES_NOT_ON_HOST = ['WM_SUBSCRIBE_MOTION_ENABLE', 'TP_FEATURE_ENABLE']

# A call that waits, starts a thread or sleeps: the host build cannot run it as it is. The fake
# queue and the patched copy of dms_global_mutex.h stand in for the calls of the product code at
# the positions of the baseline, KNOWN_BLOCKING_CALLS; a call at another position is reported.
BLOCKING_CALL = re.compile(
    r'\.(?:wait_for|wait_until|wait)\s*\(|std::(?:j?thread|async)\b|pthread_create\s*\('
    r'|sleep_for\s*\(|(?<!\w)u?sleep\s*\(')
KNOWN_BLOCKING_CALLS = {
    ('utils/include/dms_global_mutex.h', 'auto status = cv.wait_for(lock, rel_time);'),
    ('utils/include/dms_global_mutex.h', 'bool result = cv.wait_for(lock, rel_time, pred);'),
    ('utils/include/ffrt_timer.h', 'ffrt::this_task::sleep_for(std::chrono::milliseconds(TIMER_MAX_INTERVAL_MS));'),
    ('utils/include/ffrt_timer.h', 'ffrt::this_task::sleep_for(std::chrono::milliseconds(remainTime));'),
    ('utils/include/ffrt_timer.h', 'timerCond_.wait(locker, [this] { return stopStatus_ == true; });'),
    ('window_scene/screen_session_manager/src/connection/screen_session_ability_connection.cpp',
     'blockSendMessageCV_.wait(lockSendMessage);'),
    ('window_scene/screen_session_manager/src/fold_screen_controller/secondary_display_fold_policy.cpp',
     'usleep(COORDINATION_DELAY_TIMEOUT);'),
    ('window_scene/screen_session_manager/src/fold_screen_controller/single_display_pocket_fold_policy.cpp',
     'std::this_thread::sleep_for(std::chrono::milliseconds(timeStamp));'),
    ('window_scene/screen_session_manager/src/fold_screen_controller/super_fold_policy.cpp',
     'std::this_thread::sleep_for(std::chrono::milliseconds(POWER_INIT_TIME_MS));'),
    ('window_scene/screen_session_manager/src/screen_session_manager.cpp',
     'std::this_thread::sleep_for(std::chrono::milliseconds(timeStamp));'),
    ('window_scene/screen_session_manager/src/screen_session_manager.cpp', 'usleep(SLEEP_TIME_US);'),
    ('window_scene/screen_session_manager/src/setting_provider.cpp',
     'std::thread execCb(SettingProvider::ExecRegisterCb, observer);'),
}

TEST = re.compile(r'^HWTEST_F\(\s*(\w+)\s*,\s*(\w+)', re.M)


class Declaration(object):
    """One method that an interface declares."""

    def __init__(self, name, returned, parameters, names, required):
        self.name = name
        self.returned = returned
        self.parameters = parameters
        self.names = names
        self.required = required
        # Whether a host test calls the method: False, 'base' when only the test base calls it.
        self.tested = False


# A call: the text before '.' or '->' (which may end with '()'), the name of the function and
# the opening parenthesis.
CALL = re.compile(r'(?<![\w>])(?:(\w[\w:<>]*(?:\(\))?)\s*(?:\.|->)\s*)?(\w+)\s*\(')


def read(path):
    with open(os.path.join(REPO, path), 'rb') as file:
        return file.read().decode('utf-8', errors='replace')


def collapse(text):
    return re.sub(r'\s+', ' ', text).strip()


def track_bracket(depth, char, previous):
    """The depth after one character of a list of items.

    Brackets of every kind count, and '<' counts when it opens the list of the arguments of a
    template.
    """
    if char in '([{':
        return depth + 1
    if char in ')]}':
        return depth - 1
    if char == '<' and (previous.isalnum() or previous in '_>'):
        return depth + 1
    if char == '>' and depth > 0 and previous != '-':
        return depth - 1
    return depth


def split_items(text):
    """The items of a list that commas separate at the outermost level."""
    items, depth, current, previous = [], 0, '', ''
    for char in text:
        depth = track_bracket(depth, char, previous)
        if char == ',' and depth == 0:
            items.append(current.strip())
            current = ''
        else:
            current += char
        previous = char
    if current.strip():
        items.append(current.strip())
    return items


def without_default(item):
    """A parameter of a declaration without the default value that follows '='."""
    depth, previous = 0, ''
    for i, char in enumerate(item):
        if char == '=' and depth == 0:
            return item[:i].strip()
        depth = track_bracket(depth, char, previous)
        previous = char
    return item


def parameter_name(item):
    """The name of a parameter, or '' when the declaration gives none.

    The last word is a name when other words stand before it.
    """
    match = re.search(r'([A-Za-z_]\w*)\s*$', item)
    if match and re.search(r'[A-Za-z_]\w*', item[:match.start()]):
        return match.group(1)
    return ''


def _matching(text, start, opening, closing):
    """The index of the bracket that closes the one at `start`."""
    i, depth = start, 0
    while i < len(text):
        if text[i] == opening:
            depth += 1
        elif text[i] == closing:
            depth -= 1
            if depth == 0:
                break
        i += 1
    return i


def declarations(text):
    """The virtual methods of an interface, in the order of their declaration.

    A method has the name, the return type, the parameters as declared but without their default
    values, the name of each parameter ('' when it has none) and the number of parameters that
    have no default value.
    """
    result = []
    pos = 0
    while True:
        pos = text.find('virtual ', pos)
        if pos < 0:
            return result
        start = text.index('(', pos)
        i = _matching(text, start, '(', ')')
        # The default value of a parameter may contain braces: the declaration ends after them.
        end = min(x for x in (text.find('{', i), text.find(';', i)) if x >= 0)
        head = collapse(text[pos + len('virtual '):start])
        pos = end
        if head.startswith('~'):
            continue
        name = re.search(r'([A-Za-z_]\w*)\s*$', head).group(1)
        items = split_items(text[start + 1:i])
        result.append(Declaration(name, head[:head.rfind(name)].strip(),
                                  [without_default(item) for item in items],
                                  [parameter_name(item) for item in items],
                                  sum(1 for item in items if without_default(item) == item)))


def calls_in(body):
    """Every call that a piece of code contains.

    A call has the text before '.' or '->' (None when the call has none), the name of the function
    and the texts of the arguments. Strings and comments are not passed over: a call that is
    written in a comment is found as well.
    """
    found = []
    for match in CALL.finditer(body):
        i, depth = match.end(), 1
        while i < len(body) and depth:
            depth += {'(': 1, ')': -1}.get(body[i], 0)
            i += 1
        found.append((match.group(1), match.group(2), split_items(body[match.end():i - 1])))
    return found


def resolve(name, arguments, candidates):
    """The declaration that a call reaches, among the declarations that have the same name."""
    if len(candidates) == 1:
        return candidates[0]
    # Two declarations may take the same number of arguments. When the caller names its arguments
    # after the parameters, the declaration with the most names in the same positions is the one.
    by_names = []
    for declaration in candidates:
        if len(arguments) <= len(declaration.parameters):
            same = sum(1 for i, argument in enumerate(arguments)
                       if declaration.names[i] and declaration.names[i] == argument)
            if same:
                by_names.append((same, declaration))
    if by_names:
        best = max(same for same, _ in by_names)
        winners = [declaration for same, declaration in by_names if same == best]
        if len(winners) == 1:
            return winners[0]
    # A declaration takes the call when every parameter without a default value gets an argument
    # and no argument is left over; C++ prefers the one that needs the fewest default values.
    by_count = [d for d in candidates if d.required <= len(arguments) <= len(d.parameters)]
    fewest = min(len(d.parameters) - len(arguments) for d in by_count)
    by_defaults = [d for d in by_count if len(d.parameters) - len(arguments) == fewest]
    if len(by_defaults) == 1:
        return by_defaults[0]
    raise SystemExit('cannot tell which declaration of %s a call with the arguments (%s) reaches'
                     % (name, ', '.join(arguments)))


def function_bodies(text, class_name):
    """The body of every function of the class that is defined outside of it: name -> body."""
    bodies = {}
    pattern = (r'^(?:__attribute__\s*\(\(.*?\)\)\s*)?[A-Za-z][A-Za-z0-9_:<>, &*]*\s+'
               + re.escape(class_name) + r'::(\w+)\s*\(')
    for match in re.finditer(pattern, text, re.M):
        i, depth = match.end(), 1
        while i < len(text) and depth:
            depth += {'(': 1, ')': -1}.get(text[i], 0)
            i += 1
        start = text.find('{', i)
        if start < 0:
            continue
        depth, i = 1, start + 1
        while depth and i < len(text):
            depth += {'{': 1, '}': -1}.get(text[i], 0)
            i += 1
        bodies[match.group(1)] = bodies.get(match.group(1), '') + text[start:i]
    return bodies


def by_name(declarations_of_interface):
    """name -> the declarations that have this name."""
    result = {}
    for declaration in declarations_of_interface:
        result.setdefault(declaration.name, []).append(declaration)
    return result


def requests_of_stub(path, class_name, handler_prefix, interface):
    """request code -> the declaration of the interface that the case of the stub calls."""
    text = read(path)
    handlers = function_bodies(text, class_name)
    result = {}
    for match in re.finditer(r'case \w+::(TRANS_ID_[A-Z0-9_]+):\s*\{', text):
        following = re.search(r'\n\s*(?:case \w+::TRANS_ID_|default:)', text[match.end():])
        body = text[match.end():match.end() + following.start()] if following else text[match.end():]
        for handler in re.findall(r'\b(%s\w+)\(' % handler_prefix, body):
            body += handlers.get(handler, '')
        # The stub calls the method of the interface without an object before it.
        found = {resolve(method, arguments, interface[method])
                 for receiver, method, arguments in calls_in(body)
                 if receiver is None and method in interface}
        if len(found) != 1:
            raise SystemExit('the case %s of %s calls %d declarations of the interface: %s' % (
                match.group(1), os.path.basename(path), len(found), ', '.join(sorted(
                    d.name + '(' + ', '.join(d.parameters) + ')' for d in found))))
        result[match.group(1)] = found.pop()
    return result


def adapter_reach(path, class_name, receiver, interface):
    """The methods of the interface that a call of a method of a client library reaches.

    The result has an entry for every method of the library. A method of the library may call
    another one, which is followed as well.
    """
    bodies = function_bodies(read(path), class_name)
    made = {name: calls_in(body) for name, body in bodies.items()}
    reach = {}

    def visit(name, on_the_way):
        if name not in reach:
            reached = {method for receiver_, method, _ in made[name]
                       if receiver_ == receiver and method in interface}
            for other in bodies:
                if other != name and other not in on_the_way and any(
                        receiver_ is None and method == other for receiver_, method, _ in made[name]):
                    reached |= visit(other, on_the_way | {name})
            reach[name] = reached
        return reach[name]

    for name in bodies:
        visit(name, set())
    return reach


def _library_of(path):
    """The abbreviation of the client library that a file belongs to, or None when it is none.

    The adapters of the two services and the files of the client of the SceneBoard are left out.
    """
    library = next((tag for tag, prefixes in CLIENT_LIBRARIES if path.startswith(prefixes)), None)
    adapted = path in (CLIENT_ADAPTER, DM_ADAPTER) or \
        path.startswith('window_scene/screen_session_manager_client/')
    return None if library is None or adapted else library


def _sources_of_client_libraries():
    """The path of every .cpp file of a client library, with the abbreviation of the library."""
    for dirpath, dirnames, filenames in os.walk(REPO):
        dirnames[:] = [d for d in dirnames if d not in ('.git', 'out', 'test', 'tests', 'fuzztest',
                                                        'third_party', 'docs')]
        for filename in filenames:
            path = os.path.relpath(os.path.join(dirpath, filename), REPO)
            library = _library_of(path) if filename.endswith('.cpp') else None
            if library is not None:
                yield path, library


def _objects_of_libraries(text, made):
    """The calls of a file, the names of its objects of the client libraries and of its proxies."""
    pairs = {(receiver_, method) for receiver_, method, _ in made}
    # A member that holds a proxy of the DMS, as the client libraries of dm_lite have.
    proxied = {method for receiver_, method, _ in made
               if receiver_ and re.fullmatch(r'\w+', receiver_)
               and ('proxy' in receiver_.lower() or receiver_.startswith('screenSessionManager_'))}
    # The ways in which the product code names an object of a client library.
    receivers = {receiver_ for receiver_, _, _ in made if receiver_}
    client = {name for name in receivers
              if name in re.findall(r'auto&?\s+(\w+)\s*=\s*ScreenSessionManagerClient::GetInstance\(\)',
                                   text)}
    client.add('ScreenSessionManagerClient::GetInstance()')
    display = {name for name in receivers if re.search(
        r'Get<(?:DisplayManagerAdapter|ScreenManagerAdapter)>\(\)'
        r'|(?:DisplayManagerAdapter|ScreenManagerAdapter)::GetInstance\(\)', name)}
    display |= set(re.findall(
        r'auto&?\s+(\w+)\s*=\s*(?:SingletonContainer::Get<(?:DisplayManagerAdapter|'
        r'ScreenManagerAdapter)>\(\)|(?:DisplayManagerAdapter|ScreenManagerAdapter)::'
        r'GetInstance\(\))', text))
    return pairs, client, display, proxied


def _reaches(method, entries, pairs, client, display, proxied):
    """Whether a file of a client library reaches the method of the interface."""
    if method in proxied:
        return True
    by_client, by_display = entries
    reached = [(name, entry) in pairs for name in client for entry in by_client]
    reached += [(name, entry) in pairs for name in display for entry in by_display]
    return any(reached)


def find_callers(interface, entries):
    """The client libraries through which the code of this repository reaches the interface.

    The result maps each method of the interface to the abbreviations of the libraries through
    which the product code of the repository reaches it.
    """
    callers = {name: set() for name in interface}
    for path, library in _sources_of_client_libraries():
        text = read(path)
        pairs, client, display, proxied = _objects_of_libraries(text, calls_in(text))
        for method in interface:
            if _reaches(method, entries.get(method, [set(), set()]), pairs, client, display, proxied):
                callers[method].add(library)
    return callers


def _test_files(folder):
    """The paths, relative to the host test directory, of the test files of a folder."""
    for dirpath, _, filenames in os.walk(os.path.join(HOST_TEST, folder)):
        for filename in filenames:
            if filename.endswith('_test.cpp'):
                path = os.path.relpath(os.path.join(dirpath, filename), HOST_TEST)
                yield path.replace(os.sep, '/')


def collect_tests():
    """The tests, from their sources.

    The result maps the path of each test file under the host test directory to the number of its
    tests, the number of those that run in the process of a device other than a phone, and whether
    it holds the tests of the framework itself.
    """
    result = {}
    for folder in ('test', 'framework'):
        for path in _test_files(folder):
            found = TEST.findall(read(os.path.join(HOST_TEST_RELATIVE, path)))
            result[path] = {
                'tests': len(found),
                'devices': sum(1 for suite, _ in found if 'OnFoldDevice' in suite),
                'framework': folder == 'framework',
            }
    return result


def split_groups(groups, declarations_of_interface):
    """The names that the groups list but the interface no longer declares, and the ungrouped ones.

    The second value holds the declarations that are in no group. A name in two groups stops the
    script.
    """
    grouped = [name for _, names in groups for name in names]
    twice = sorted({name for name in grouped if grouped.count(name) > 1})
    if twice:
        raise SystemExit('a method is in two groups: %s' % ', '.join(twice))
    names = {declaration.name for declaration in declarations_of_interface}
    gone = [name for name in grouped if name not in names]
    ungrouped = [declaration for declaration in declarations_of_interface if declaration.name not in grouped]
    return gone, ungrouped


def _request_codes():
    """The request codes of DisplayManagerMessage, and the ones that are the start of a range."""
    enum_text = read(REQUEST_CODES)
    enum_body = enum_text[enum_text.index('enum class DisplayManagerMessage'):]
    codes = re.findall(r'^\s*(TRANS_ID_[A-Z0-9_]+)\s*(?:=|,)', enum_body[:enum_body.index('};')], re.M)
    return codes, {code for code in codes if code.endswith('_BASE')}


def _entries_of_libraries(interface):
    """For each method of the interface: the methods of the client libraries that reach it.

    DisplayManagerAdapter and ScreenManagerAdapter inherit from BaseAdapter: the three classes
    are the client library of the DisplayManager.
    """
    entries = {}
    libraries = ((CLIENT_ADAPTER, 'ScreenSessionManagerClient', 'screenSessionManager_', 0),
                 (DM_ADAPTER, 'BaseAdapter', 'screenSessionManagerServiceProxy_', 1),
                 (DM_ADAPTER, 'DisplayManagerAdapter', 'screenSessionManagerServiceProxy_', 1),
                 (DM_ADAPTER, 'ScreenManagerAdapter', 'screenSessionManagerServiceProxy_', 1))
    for path, class_name, receiver, index in libraries:
        for entry, reached in adapter_reach(path, class_name, receiver, interface).items():
            for method in reached:
                entries.setdefault(method, [set(), set()])[index].add(entry)
    return entries


def _check_lite(lite):
    """Stop when the lite interface calls a method that ScreenSessionManagerLite does not forward."""
    forwarded = {method for body in function_bodies(read(LITE_SERVICE), 'ScreenSessionManagerLite').values()
                 for receiver, method, _ in calls_in(body) if receiver == 'managerSharedPtr'}
    for code, declaration in lite.items():
        if declaration.name not in forwarded:
            raise SystemExit('%s calls %s, which ScreenSessionManagerLite does not forward to the interface'
                             % (code, declaration.name))


def _notifications():
    """The notifications of the agent interface, the kinds of agent that receive each one, and the kinds."""
    agents = declarations(read(AGENT_INTERFACE))
    types = {declaration.name: set() for declaration in agents}
    for body in function_bodies(read(DMS_ADAPTER), 'ScreenSessionManagerAdapter').values():
        found = set(re.findall(r'DisplayManagerAgentType::([A-Z_]+)', body))
        for receiver, method, _ in calls_in(body):
            if receiver is not None and method in types:
                types[method] |= found
    for name, kind in DIRECT_NOTIFICATIONS.items():
        types[name].add(kind)
    # The kinds of agent: the values of the enumeration before the one that ends it.
    agent_text = read(AGENT_INTERFACE)
    enum_body = agent_text[agent_text.index('enum class DisplayManagerAgentType'):]
    enum_body = enum_body[:enum_body.index('};')]
    kinds = [name for name in re.findall(r'^\s*([A-Z][A-Z_0-9]*)\s*,', re.sub(r'//.*', '', enum_body), re.M)
             if name != 'DISPLAY_MANAGER_MAX_AGENT_TYPE']
    return agents, types, kinds


def _mark_tested(data, interface):
    """Mark the declarations of the interface, the notifications and the callbacks that a test calls."""
    tests = ''.join(read(os.path.join(HOST_TEST_RELATIVE, 'test', filename))
                    for filename in sorted(os.listdir(os.path.join(HOST_TEST, 'test')))
                    if filename.endswith('.cpp'))
    # A case calls a method of the interface through Dms().
    for receiver, method, arguments in calls_in(tests):
        if receiver == 'Dms()' and method in interface:
            resolve(method, arguments, interface[method]).tested = True
    # A case states through a mock that DMS sends a notification or calls the SceneBoard.
    for declaration in data['agents']:
        declaration.tested = bool(re.search(
            r'DisplayAgent\(\)\s*,\s*%s\s*\(' % re.escape(declaration.name), tests))
    for declaration in data['client']:
        declaration.tested = bool(re.search(
            r'SceneBoardClient\(\)\s*,\s*%s\s*\(' % re.escape(declaration.name), tests))
    # The test base calls a few methods of the interface while it prepares the environment.
    base = read(os.path.join(HOST_TEST_RELATIVE, 'framework', 'dms_host_test_base.cpp'))
    for receiver, method, _ in calls_in(base):
        for declaration in interface.get(method, []):
            if receiver == 'dms_' and not declaration.tested:
                declaration.tested = 'base'


def collect():
    data = {}
    # The request codes.
    data['codes'], data['base_markers'] = _request_codes()

    # The interface and the request code of each of its declarations.
    data['interface'] = declarations(read(INTERFACE))
    interface = by_name(data['interface'])
    data['stub'] = requests_of_stub(STUB, 'ScreenSessionManagerStub', 'Proc', interface)

    # The client libraries, their callers and the lite interface.
    data['callers'] = find_callers(interface, _entries_of_libraries(interface))
    data['lite'] = requests_of_stub(LITE_STUB, 'ScreenSessionManagerLiteStub', 'Handle', interface)
    _check_lite(data['lite'])

    # The notifications and the callbacks.
    data['agents'], data['agent_types'], data['agent_kinds'] = _notifications()
    data['client'] = declarations(read(CLIENT_INTERFACE))

    # What the host tests call.
    _mark_tested(data, interface)

    # The tests, the groups and the macros.
    data['tests'] = collect_tests()
    data['stub_directories'] = sorted(name for name in os.listdir(os.path.join(HOST_TEST, 'stubs'))
                                      if os.path.isdir(os.path.join(HOST_TEST, 'stubs', name)))
    data['host_defines'] = host_defines()
    data['product_defines'] = product_defines()
    data['blocking_calls'] = new_blocking_calls()
    return data


def host_defines():
    """The macros that CMakeLists.txt defines for the product code: DMS_PRODUCT_DEFINES."""
    text = re.sub(r'^\s*#.*$', '', read(CMAKE_LISTS), flags=re.M)
    block = text[text.index('set(DMS_PRODUCT_DEFINES'):]
    block = block[len('set(DMS_PRODUCT_DEFINES'):block.index(')')]
    return re.findall(r'[A-Za-z_][A-Za-z_0-9]*', block)


def cmake_list(name):
    """The quoted items of a list that CMakeLists.txt sets: set(<name> "..." ...)."""
    text = re.sub(r'^\s*#.*$', '', read(CMAKE_LISTS), flags=re.M)
    block = text[text.index('set(%s' % name):]
    return re.findall(r'"([^"]+)"', block[block.index('(') + 1:block.index(')')])


def product_files():
    """The product files that the host build compiles, as CMakeLists.txt collects them.

    They are the files under DMS_PRODUCT_SOURCE_DIRS without the excluded ones, the extra sources
    and the directories of the patched headers, without the replaced sources. A patched file is
    named by its path in the repository.
    """
    directories = cmake_list('DMS_PRODUCT_SOURCE_DIRS')
    directories += sorted({os.path.dirname(path) for path in cmake_list('DMS_HOST_PATCHED_SOURCES')
                           if path.endswith('.h')})
    # The excluded files are named by their name, the replaced ones by their path.
    excluded_names = set(cmake_list('DMS_HOST_EXCLUDED_PRODUCT_SOURCES'))
    excluded_paths = set(cmake_list('DMS_HOST_REPLACED_PRODUCT_SOURCES'))
    found = []
    for directory in directories:
        for dirpath, _, filenames in os.walk(os.path.join(REPO, directory)):
            found += [path for path in (os.path.relpath(os.path.join(dirpath, filename), REPO)
                                        .replace(os.sep, '/') for filename in filenames
                                        if filename.endswith(('.cpp', '.h')))
                      if os.path.basename(path) not in excluded_names and path not in excluded_paths]
    found += [path for path in cmake_list('DMS_PRODUCT_EXTRA_SOURCES')
              if os.path.basename(path) not in excluded_names and path not in excluded_paths]
    return sorted(set(found))


def new_blocking_calls():
    """The waits, the threads and the sleeps of the compiled product files beyond the baseline.

    The product files are the ones that the host build compiles. On the host no thread notifies a
    wait, and no sleep is shortened: a test that reaches a new one is slow or does not end. Each
    one is known by its file and the text of its line, so that a change elsewhere in the file does
    not count.
    """
    found = set()
    for path in product_files():
        for line in read(path).split('\n'):
            text = line.strip()
            if text.startswith('//'):
                continue
            if BLOCKING_CALL.search(text):
                found.add((path, text))
    return sorted(found - KNOWN_BLOCKING_CALLS)


def product_defines():
    """The macros that the build of the product may define for the sources of the DMS."""
    text = re.sub(r'#.*', '', read(PRODUCT_BUILD))
    found = []
    for body in re.findall(r'defines\s*\+?=\s*\[(.*?)\]', text, re.S):
        found += re.findall(r'"([A-Za-z_][A-Za-z_0-9]*)"', body)
    return sorted(set(found))


def table(header, rows):
    """A table of the documents, or nothing when there is no row.

    A subsection then states in its introduction that there is nothing to list.
    """
    if not rows:
        return ''
    lines = ['| ' + ' | '.join(header) + ' |', '|' + ' --- |' * len(header)]
    lines += ['| ' + ' | '.join(str(cell) for cell in row) + ' |' for row in rows]
    return '\n'.join(lines)


def tested_cell(declaration):
    return {False: '', 'base': '仅测试基类', True: '有'}[declaration.tested]


def join_and(items):
    """The items of a list as the documents write them: "A", "A 和 B", "A、B 和 C".

    The documents put a space between 和 and a word in code format, and none between 和 and a
    Chinese word.
    """
    if len(items) <= 1:
        return ''.join(items)
    before = ' ' if items[-2].endswith('`') else ''
    after = ' ' if items[-1].startswith('`') else ''
    return '、'.join(items[:-1]) + before + '和' + after + items[-1]


def interface_sections():
    """The groups of section 4 of the interface list: title -> the number of its subsection.

    The headings are written by hand; a group that has no heading stops the script.
    """
    found = re.findall(r'^### 4\.(\d+) (.+)$', read(DOCUMENTS[0][1]), re.M)
    return {title.strip(): number for number, title in found}


def _counts_of_part(title, files, data, described):
    """The test files of a part of the design document, each with its numbers of tests."""
    counts = []
    for filename in files:
        path = 'test/' + filename
        if path not in data['tests']:
            raise SystemExit('%s is named in TEST_SECTIONS of the script but does not exist: correct the '
                             'list of the test files of "%s".' % (filename, title))
        described.add(path)
        entry = data['tests'][path]
        counts.append((filename, entry['tests'], entry['devices']))
    return counts


def section_counts(data):
    """The numbers of the tests of each part of section 9.2 of the design document.

    A part has the title of its group, the name of the part, its title, the test files with their
    numbers of tests, and the numbers of its tests in the processes of a phone and of another
    device. The second value holds the paths of the test files that the parts name.
    """
    described, result = set(), []
    for group, parts in TEST_SECTIONS:
        for name, title, files in parts:
            counts = _counts_of_part(title, files, data, described)
            result.append({'group': group, 'name': name, 'title': title, 'files': counts,
                           'tests': sum(count for _, count, _ in counts),
                           'devices': sum(devices for _, _, devices in counts)})
    return result, described


def _who(data, name):
    return '、'.join(tag for tag, _ in CLIENT_LIBRARIES if tag in data['callers'][name]) or '—'


def _cell(declaration):
    return ['`%s`' % (', '.join(declaration.parameters) or '无'), '`%s`' % declaration.returned]


def _rows_of(data, interface, code_of, names):
    rows = []
    for name in names:
        for declaration in interface[name]:
            code = code_of.get(id(declaration))
            rows.append(['`%s`' % name] + _cell(declaration)
                        + ['`%s`' % code if code else '无', _who(data, name), tested_cell(declaration)])
    return rows


def _interface_tables(data, interface, code_of):
    """The tables of the interface list, and what they leave out."""
    header = ['方法', '参数', '返回类型', '请求码', '调用方', '用例']
    gone, ungrouped = split_groups(GROUPS, data['interface'])
    blocks = {'group:' + anchor: table(header, _rows_of(data, interface, code_of, names))
              for anchor, names in GROUPS}
    blocks['ungrouped'] = table(
        header, _rows_of(data, interface, code_of, [declaration.name for declaration in ungrouped]))
    unhandled = [code for code in data['codes'] if code not in data['stub']
                 and code not in data['base_markers']]
    blocks['unhandled'] = table(['请求码'], [['`%s`' % code] for code in unhandled])
    blocks['uncoded'] = table(
        ['方法', '参数', '返回类型', '调用方'],
        [['`%s`' % declaration.name] + _cell(declaration) + [_who(data, declaration.name)]
         for declaration in data['interface'] if id(declaration) not in code_of])
    blocks['lite'] = table(
        ['请求码', '转发到的接口方法', '参数'],
        [['`%s`' % code, '`%s`' % declaration.name, '`%s`' % (', '.join(declaration.parameters) or '无')]
         for code, declaration in sorted(data['lite'].items())])
    return blocks, gone, ungrouped, unhandled


def _stats_table(data, interface, unhandled, uncoded):
    """The overview of section 2 of the interface list."""
    rows = [
        ['`IScreenSessionManager` 声明的方法', '%d 个声明，方法名共 %d 个' % (len(data['interface']), len(interface))],
        ['请求码 `DisplayManagerMessage`', '%d 个，其中 %d 个是编号区间的起点' % (
            len(data['codes']), len(data['base_markers']))],
        ['主接口的 stub 处理的请求码', str(len(data['stub']))],
        ['主接口的 stub 没有处理的请求码', str(len(unhandled))],
        ['没有请求码的声明', '%d 个' % len(uncoded)],
        ['在本仓库中找到调用方的声明', '%d 个' % sum(
            1 for declaration in data['interface'] if data['callers'][declaration.name])],
    ]
    rows += [['　其中调用方包括' + description, str(sum(1 for declaration in data['interface']
                                                         if tag in data['callers'][declaration.name]))]
             for (tag, _), description in zip(CLIENT_LIBRARIES, LIBRARY_DESCRIPTIONS)]
    rows += [
        ['有用例的声明', '%d 个，另有 %d 个只有测试基类调用' % (
            sum(1 for declaration in data['interface'] if declaration.tested is True),
            sum(1 for declaration in data['interface'] if declaration.tested == 'base'))],
        ['Lite 接口转发的请求码', str(len(data['lite']))],
        ['`IDisplayManagerAgent` 的通知', '%d 个方法，其中有用例的是 %d 个' % (
            len(data['agents']), sum(1 for declaration in data['agents'] if declaration.tested))],
        ['`IScreenSessionManagerClient` 的回调', '%d 个方法，其中有用例的是 %d 个' % (
            len(data['client']), sum(1 for declaration in data['client'] if declaration.tested))],
    ]
    return table(['项目', '数量'], rows)


def _agent_tables(data):
    """The table of the notifications, and the tables of the callbacks by group."""
    blocks = {'agents': table(
        ['通知', '参数', '接收的 agent 类型', '用例'],
        [['`%s`' % declaration.name, '`%s`' % (', '.join(declaration.parameters) or '无'),
          '、'.join('`%s`' % kind for kind in sorted(data['agent_types'][declaration.name])),
          tested_cell(declaration)] for declaration in data['agents']])}
    by_client_name = {declaration.name: declaration for declaration in data['client']}
    gone, ungrouped = split_groups(CLIENT_GROUPS, data['client'])
    header = ['方法', '参数', '返回类型', '用例']
    for anchor, names in CLIENT_GROUPS:
        blocks['client:' + anchor] = table(
            header,
            [['`%s`' % name] + _cell(by_client_name[name]) + [tested_cell(by_client_name[name])]
             for name in names if name in by_client_name])
    blocks['client:ungrouped'] = table(
        header, [['`%s`' % declaration.name] + _cell(declaration) + [tested_cell(declaration)]
                 for declaration in ungrouped])
    return blocks, gone, [declaration.name for declaration in ungrouped]


def _listed(names_in_order):
    """The names of methods with "()", or 无 when there is none."""
    return join_and(['`%s()`' % name for name in names_in_order]) or '无'


def _counted(names_in_order, unit):
    """"有 3 条：A、B 和 C", or 没有 when the list is empty."""
    if not names_in_order:
        return '没有'
    return '有 %d %s：%s' % (len(names_in_order), unit, _listed(names_in_order))


def _groups_sentence(interface):
    """The sentence that states how many groups of the interface list have tests."""
    with_tests = sum(1 for _, group_names in GROUPS
                     if any(declaration.tested for name in group_names
                            for declaration in interface[name]))
    if with_tests == len(GROUPS):
        return '%d 组都有了用例' % len(GROUPS)
    return '%d 组中的 %d 组有了用例' % (len(GROUPS), with_tests)


def _parts_of_untested(untested_names):
    """The parts of section 9.2 of the design document that describe the groups of the names."""
    return [title for _, sections_ in TEST_SECTIONS for anchor, title, _ in sections_
            if any(name in group_names for name in untested_names
                   for group_anchor, group_names in GROUPS if group_anchor == anchor)]


def _untested_clause(data, untested_names, tested):
    """The sentence of the interface list about the declarations that have no test."""
    if not untested_names:
        return '每条声明都有用例'
    clause = '%d 条声明还没有用例：%s' % (len(data['interface']) - tested, _listed(untested_names))
    if all(any(name in group_names for _, group_names in GROUPS) for name in untested_names):
        titles = ['“%s”' % title for title in _parts_of_untested(untested_names)]
        clause += '，见第 9.2 节的' + join_and(titles)
    return clause


def _interface_numbers(data, interface, ungrouped, unhandled, client_ungrouped):
    """The numbers of the interface list, with the names of the declarations that have no test."""
    tested = sum(1 for declaration in data['interface'] if declaration.tested is True)
    untested = list(dict.fromkeys(declaration.name for declaration in data['interface']
                                  if declaration.tested is False))
    numbers = {
        'interface:declarations': str(len(data['interface'])),
        'interface:names': str(len(interface)),
        'interface:groups': str(len(GROUPS)),
        'interface:groups-sentence': _groups_sentence(interface),
        'interface:tested': str(tested),
        'interface:untested': str(len(data['interface']) - tested),
        'interface:untested-names': _listed(untested),
        'interface:untested-clause': _untested_clause(data, untested, tested),
        'interface:ungrouped-sentence': _counted(
            sorted({declaration.name for declaration in ungrouped}), '条'),
        'requests:all': str(len(data['codes'])),
        'requests:markers': str(len(data['base_markers'])),
        'requests:handled': str(len(data['stub'])),
        'requests:unhandled': str(len(unhandled)),
        'agent:methods': str(len(data['agents'])),
        'agent:tested': str(sum(1 for declaration in data['agents'] if declaration.tested)),
        'agent:untested': str(sum(1 for declaration in data['agents'] if not declaration.tested)),
        'agent:untested-names': _listed([declaration.name for declaration in data['agents']
                                         if not declaration.tested]),
        'agent:kinds': str(len(data['agent_kinds'])),
        'client:methods': str(len(data['client'])),
        'client:tested': str(sum(1 for declaration in data['client'] if declaration.tested)),
        'client:untested': str(sum(1 for declaration in data['client'] if not declaration.tested)),
        'client:ungrouped-sentence': _counted(client_ungrouped, '个'),
        'stubs:directories': str(len(data['stub_directories'])),
    }
    return numbers, tested, untested


def _test_counts(tests):
    """The numbers of the tests, in all and by the process that runs them."""
    return {
        'tests:total': str(sum(entry['tests'] for entry in tests)),
        'tests:dms': str(sum(entry['tests'] for entry in tests if not entry['framework'])),
        'tests:self': str(sum(entry['tests'] for entry in tests if entry['framework'])),
        'tests:devices': str(sum(entry['devices'] for entry in tests)),
        'tests:phone': str(sum(entry['tests'] - entry['devices'] for entry in tests)),
    }


def _files_of(section):
    """The test files of a part of the design document, as its sentence writes them."""
    return ['`test/%s`' % filename if len(section['files']) == 1
            else '`test/%s`（%d 个）' % (filename, count)
            for filename, count, _ in section['files']]


def _sections_table(sections):
    """The table that relates the groups of the interface list to the parts of the design document."""
    numbers = interface_sections()
    rows = []
    for group, _ in TEST_SECTIONS:
        if group not in numbers:
            raise SystemExit('section 4 of the interface list has no subsection "%s": add its heading and its '
                             'generated table, or correct TEST_SECTIONS of the script.' % group)
        parts = [section for section in sections if section['group'] == group]
        counts = [section['tests'] for section in parts]
        rows.append(['第 4.%s 节 %s' % (numbers[group], group), '、'.join(section['title'] for section in parts),
                     ' + '.join(str(count) for count in counts) +
                     (' = %d' % sum(counts) if len(counts) > 1 else '')])
    return table(['接口清单的分组', '本节中的说明', '用例数'], rows)


def _test_blocks(data):
    """The numbers of the tests, the sentences of each part, and the table of the parts."""
    sections, described = section_counts(data)
    blocks = _test_counts(data['tests'].values())
    for section in sections:
        blocks['tests:of:' + section['name']] = '共 %d 个，位于 %s' % (
            section['tests'], join_and(_files_of(section)))
        if section['devices']:
            blocks['tests:processes:' + section['name']] = (
                '其中 %d 个用例在手机的进程中运行，%d 个在折叠屏设备的进程中运行'
                % (section['tests'] - section['devices'], section['devices']))
    blocks['tests:sections'] = _sections_table(sections)
    return blocks, described


def _report(data, blocks, described, interface, tested, untested, ungrouped, gone, client_gone,
            client_ungrouped):
    """What --report tells: the numbers, and the lists of what needs attention."""
    return {
        'declarations': len(data['interface']),
        'names': len(interface),
        'groups': len(GROUPS),
        'tested': tested,
        'untested': untested,
        'ungrouped': ungrouped,
        'gone': gone,
        'client_ungrouped': client_ungrouped,
        'client_gone': client_gone,
        'agent_methods': len(data['agents']),
        'agent_tested': sum(1 for declaration in data['agents'] if declaration.tested),
        'agent_without_type': sorted(name for name, kinds in data['agent_types'].items() if not kinds),
        'client_methods': len(data['client']),
        'client_tested': sum(1 for declaration in data['client'] if declaration.tested),
        'tests': blocks['tests:total'],
        'tests_dms': blocks['tests:dms'],
        'tests_self': blocks['tests:self'],
        'tests_phone': blocks['tests:phone'],
        'tests_devices': blocks['tests:devices'],
        'tests_not_described': sorted(path[len('test/'):] for path in data['tests']
                                      if not data['tests'][path]['framework'] and path not in described),
        'defines_missing': [name for name in data['product_defines']
                            if name not in data['host_defines'] and name not in PRODUCT_DEFINES_NOT_ON_HOST],
        'blocking_calls': data['blocking_calls'],
    }


def generate(data):
    """The content of every generated block, and what --report tells."""
    interface = by_name(data['interface'])
    code_of = {id(declaration): code for code, declaration in data['stub'].items()}
    blocks, gone, ungrouped, unhandled = _interface_tables(data, interface, code_of)
    uncoded = [declaration for declaration in data['interface'] if id(declaration) not in code_of]
    blocks['stats'] = _stats_table(data, interface, unhandled, uncoded)
    agent_tables, client_gone, client_ungrouped = _agent_tables(data)
    blocks.update(agent_tables)
    numbers, tested, untested = _interface_numbers(data, interface, ungrouped, unhandled,
                                                    client_ungrouped)
    blocks.update(numbers)
    test_blocks, described = _test_blocks(data)
    blocks.update(test_blocks)
    report = _report(data, blocks, described, interface, tested, untested,
                     sorted({declaration.name for declaration in ungrouped}), gone, client_gone,
                     client_ungrouped)
    return blocks, report


def replace_block(text, name, content):
    """The text with the content of one generated block.

    The block fills its own lines when a line break follows its first mark, and a part of a line
    otherwise.
    """
    pattern = re.compile(r'(<!-- GEN:' + re.escape(name) + r' -->)(\n?).*?<!-- /GEN -->', re.S)

    def put(match):
        break_ = match.group(2)
        return match.group(1) + break_ + content + break_ + '<!-- /GEN -->'
    return pattern.sub(put, text)


def print_report(report):
    out = []
    out.append('接口清单：%d 条声明（%d 个方法名），%d 组，%d 条有用例。' % (
        report['declarations'], report['names'], report['groups'], report['tested']))
    if report['untested']:
        out.append('  没有用例的声明 %d 条：%s。%s' % (
            len(report['untested']), '、'.join(report['untested']),
            ('其中 %d 条还没有归组，见接口清单“没有归组的声明”一节。' % len(report['ungrouped']))
            if report['ungrouped'] else '它们在接口清单的“用例”一栏为空。'))
    else:
        out.append('  每条声明都有用例。')
    if report['ungrouped']:
        out.append('  还没有归组的声明 %d 条：%s。把它们写进 gen_external_interfaces.py 的 GROUPS。' % (
            len(report['ungrouped']), '、'.join(report['ungrouped'])))
    if report['gone']:
        out.append('  分组中有 %d 个方法已经不在接口里：%s。把它们从 GROUPS 中删掉。' % (
            len(report['gone']), '、'.join(report['gone'])))
    if report['client_ungrouped'] or report['client_gone']:
        out.append('  IScreenSessionManagerClient 中没有归组的方法：%s；分组中已不在接口里的方法：%s。' % (
            '、'.join(report['client_ungrouped']) or '无', '、'.join(report['client_gone']) or '无'))
    out.append('通知与回调：IDisplayManagerAgent 的 %d 条通知中 %d 条有用例，IScreenSessionManagerClient 的 %d 条回调中 %d 条有用例。' % (
        report['agent_methods'], report['agent_tested'], report['client_methods'], report['client_tested']))
    if report['agent_without_type']:
        out.append('  通知 %s 没有找到接收它的 agent 类型。脚本从 screen_session_manager_adapter.cpp 中提取类型；通知如果不经过'
                   '适配层，把方法和 agent 类型写进 gen_external_interfaces.py 的 DIRECT_NOTIFICATIONS。'
                   % '、'.join(report['agent_without_type']))
    out.append('用例：%s 个，其中 DMS 的 %s 个、框架自检用例 %s 个；手机的进程中 %s 个，折叠屏设备的进程中 %s 个。' % (
        report['tests'], report['tests_dms'], report['tests_self'], report['tests_phone'], report['tests_devices']))
    if report['tests_not_described']:
        out.append('  设计文档第 9.2 节还没有说明的测试文件：%s。把它们写进 gen_external_interfaces.py 的 TEST_SECTIONS。' % (
            '、'.join(report['tests_not_described'])))
    if report['defines_missing']:
        out.append('编译宏：产品的构建脚本会定义、主机构建没有定义的宏：%s。确认它们在默认配置下是否启用，'
                   '然后加进 CMakeLists.txt 的 DMS_PRODUCT_DEFINES，或者加进脚本里的 PRODUCT_DEFINES_NOT_ON_HOST。'
                   % '、'.join(report['defines_missing']))
    if report['blocking_calls']:
        out.append('等待、线程和休眠：产品代码在基线之外新增了 %d 处。主机上没有线程唤醒等待，休眠也不会缩短，'
                   '到达这里的用例会变慢或者不结束。用 DMS 的等待入口改写它（utils/include/dms_global_mutex.h），'
                   '或者把线程和定时器交给任务队列；处理后把这个位置加进脚本里的 KNOWN_BLOCKING_CALLS：'
                   % len(report['blocking_calls']))
        out += ['  %s: %s' % (path, text) for path, text in report['blocking_calls']]
    return '\n'.join(out)


def main():
    blocks, report = generate(collect())
    changed, seen = [], set()
    for _, relative in DOCUMENTS:
        path = os.path.join(REPO, relative)
        with open(path, 'rb') as file:
            original = file.read().decode('utf-8')
        names = re.findall(r'<!-- GEN:([\w:-]+) -->', original)
        seen.update(names)
        unknown = sorted(set(names) - set(blocks))
        if unknown:
            raise SystemExit('the document %s has generated blocks that the script does not write: %s'
                             % (relative, ', '.join(unknown)))
        updated = original
        # A number may be stated at more than one place of a document: every block of a name is
        # filled with the same content.
        for name in names:
            updated = replace_block(updated, name, blocks[name])
        if updated != original:
            changed.append((relative, updated))
    only_script = sorted(set(blocks) - seen)
    if only_script:
        raise SystemExit('the generated blocks of the documents and of the script differ:\n  only in the script: %s'
                         % ', '.join(only_script))
    if not changed:
        print('up to date: ' + ', '.join(relative for _, relative in DOCUMENTS))
    elif '--check' in sys.argv:
        raise SystemExit('not up to date: ' + ', '.join(relative for relative, _ in changed))
    else:
        for relative, updated in changed:
            with open(os.path.join(REPO, relative), 'wb') as file:
                file.write(updated.encode('utf-8'))
        print('updated: ' + ', '.join(relative for relative, _ in changed))
    if '--report' in sys.argv:
        print(print_report(report))


if __name__ == '__main__':
    main()
