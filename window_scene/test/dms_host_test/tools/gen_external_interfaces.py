#!/usr/bin/env python3
# Copyright (c) 2026 Huawei Device Co., Ltd.
# Licensed under the Apache License, Version 2.0 (the "License");
# you may use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
"""Fill the generated parts of docs/dms/dms_host_test/dms_external_interfaces.md from the product code.

The document lists what the display manager service (DMS) offers to the other modules. Its tables
are extracted here, so that they do not get out of step with the code and with the tests:

- every method that IScreenSessionManager declares, with the request code that reaches it in the
  stub, the clients of this repository that reach it and whether a host test calls it;
- the requests of the lite interface and the method that each one forwards to;
- the notifications of IDisplayManagerAgent and the kinds of agent that receive each one;
- the methods of IScreenSessionManagerClient, through which DMS calls the SceneBoard.

The script replaces what stands between a line "<!-- GEN:name -->" and the next "<!-- /GEN -->"
with the same name. The rest of the document is written by hand.

usage: gen_external_interfaces.py [--check]

--check    Fails when the document is not what the script would write, and changes nothing.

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
DOCUMENT = os.path.join(REPO, 'docs', 'dms', 'dms_host_test', 'dms_external_interfaces.md')
HOST_TEST = os.path.join(REPO, 'window_scene', 'test', 'dms_host_test')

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
# planning the test cases; it is not part of the interface. Every method of the interface belongs
# to exactly one group, and the script stops when the interface and the groups differ.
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
        'NotifyExtendScreenDestroyFinish', 'MakeWindowMirror', 'StopWindowMirror', 'UpdateWindowMirror']),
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
    """The depth after one character of a list of items: brackets of every kind count, and '<'
    counts when it opens the list of the arguments of a template."""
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
    """The name of a parameter, or '' when the declaration gives none: the last word is a name
    when other words stand before it."""
    match = re.search(r'([A-Za-z_]\w*)\s*$', item)
    if match and re.search(r'[A-Za-z_]\w*', item[:match.start()]):
        return match.group(1)
    return ''


def declarations(text):
    """The virtual methods of an interface, in the order of their declaration: the name, the
    return type, the parameters as declared but without their default values, the name of each
    parameter ('' when it has none) and the number of parameters that have no default value."""
    result = []
    pos = 0
    while True:
        pos = text.find('virtual ', pos)
        if pos < 0:
            return result
        start = text.index('(', pos)
        i, depth = start, 0
        while i < len(text):
            if text[i] == '(':
                depth += 1
            elif text[i] == ')':
                depth -= 1
                if depth == 0:
                    break
            i += 1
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
    """Every call that a piece of code contains: the text before '.' or '->' (None when the call
    has none), the name of the function and the texts of the arguments. Strings and comments are
    not passed over: a call that is written in a comment is found as well."""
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
    # after the parameters, the declaration with the most names in the same places is the one.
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
        for handler in re.findall(r'\b(' + handler_prefix + r'\w+)\(', body):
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
    """For every method of a client library: the methods of the interface that a call of it
    reaches. A method of the library may call another one, which is followed as well."""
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


def find_callers(interface, entries):
    """The client libraries through which the product code of this repository reaches each
    method of the interface: method -> abbreviation of the library."""
    callers = {name: set() for name in interface}
    for dirpath, dirnames, filenames in os.walk(REPO):
        dirnames[:] = [d for d in dirnames if d not in ('.git', 'out', 'test', 'tests', 'fuzztest',
                                                        'third_party', 'docs')]
        for filename in filenames:
            if not filename.endswith('.cpp'):
                continue
            path = os.path.relpath(os.path.join(dirpath, filename), REPO)
            library = next((tag for tag, prefixes in CLIENT_LIBRARIES
                            if path.startswith(prefixes)), None)
            if library is None or path in (CLIENT_ADAPTER, DM_ADAPTER) or \
                    path.startswith('window_scene/screen_session_manager_client/'):
                continue
            text = read(path)
            made = calls_in(text)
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
            for method in interface:
                by_client, by_display = entries.get(method, [set(), set()])
                if (method in proxied
                        or any((name, entry) in pairs for name in client for entry in by_client)
                        or any((name, entry) in pairs for name in display for entry in by_display)):
                    callers[method].add(library)
    return callers


def collect():
    data = {}

    # The request codes.
    enum_text = read(REQUEST_CODES)
    enum_body = enum_text[enum_text.index('enum class DisplayManagerMessage'):]
    data['codes'] = re.findall(r'^\s*(TRANS_ID_[A-Z0-9_]+)\s*(?:=|,)',
                               enum_body[:enum_body.index('};')], re.M)
    data['base_markers'] = {code for code in data['codes'] if code.endswith('_BASE')}

    # The interface and the request code of each of its declarations.
    data['interface'] = declarations(read(INTERFACE))
    interface = by_name(data['interface'])
    data['stub'] = requests_of_stub(STUB, 'ScreenSessionManagerStub', 'Proc', interface)

    # The client libraries, their callers and the lite interface.
    entries = {}
    for entry, reached in adapter_reach(CLIENT_ADAPTER, 'ScreenSessionManagerClient',
                                        'screenSessionManager_', interface).items():
        for method in reached:
            entries.setdefault(method, [set(), set()])[0].add(entry)
    # DisplayManagerAdapter and ScreenManagerAdapter inherit from BaseAdapter: the three classes
    # are the client library of the DisplayManager.
    for library in ('BaseAdapter', 'DisplayManagerAdapter', 'ScreenManagerAdapter'):
        for entry, reached in adapter_reach(DM_ADAPTER, library, 'screenSessionManagerServiceProxy_',
                                            interface).items():
            for method in reached:
                entries.setdefault(method, [set(), set()])[1].add(entry)
    data['callers'] = find_callers(interface, entries)

    data['lite'] = requests_of_stub(LITE_STUB, 'ScreenSessionManagerLiteStub', 'Handle', interface)
    forwarded = {method for body in function_bodies(read(LITE_SERVICE), 'ScreenSessionManagerLite').values()
                 for receiver, method, _ in calls_in(body) if receiver == 'managerSharedPtr'}
    for code, declaration in data['lite'].items():
        if declaration.name not in forwarded:
            raise SystemExit('%s calls %s, which ScreenSessionManagerLite does not forward to the interface'
                             % (code, declaration.name))

    # The notifications and the callbacks.
    data['agents'] = declarations(read(AGENT_INTERFACE))
    data['agent_types'] = {declaration.name: set() for declaration in data['agents']}
    for body in function_bodies(read(DMS_ADAPTER), 'ScreenSessionManagerAdapter').values():
        types = set(re.findall(r'DisplayManagerAgentType::([A-Z_]+)', body))
        for receiver, method, _ in calls_in(body):
            if receiver is not None and method in data['agent_types']:
                data['agent_types'][method] |= types
    for name, kind in DIRECT_NOTIFICATIONS.items():
        data['agent_types'][name].add(kind)
    data['client'] = declarations(read(CLIENT_INTERFACE))

    # What the host tests call.
    tests = ''
    for filename in sorted(os.listdir(os.path.join(HOST_TEST, 'test'))):
        if filename.endswith('.cpp'):
            tests += read(os.path.join(HOST_TEST, 'test', filename))
    for receiver, method, arguments in calls_in(tests):
        # A case calls a method of the interface through Dms().
        if receiver == 'Dms()' and method in interface:
            resolve(method, arguments, interface[method]).tested = True
    # A case states through a mock that DMS sends a notification or calls the SceneBoard.
    for declaration in data['agents']:
        declaration.tested = bool(re.search(r'DisplayAgent\(\)\s*,\s*' + re.escape(declaration.name)
                                            + r'\s*\(', tests))
    for declaration in data['client']:
        declaration.tested = bool(re.search(r'SceneBoardClient\(\)\s*,\s*' + re.escape(declaration.name)
                                            + r'\s*\(', tests))
    # The test base calls a few methods of the interface while it prepares the environment.
    base = read(os.path.join(HOST_TEST, 'framework', 'dms_host_test_base.cpp'))
    for receiver, method, _ in calls_in(base):
        for declaration in interface.get(method, []):
            if receiver == 'dms_' and not declaration.tested:
                declaration.tested = 'base'
    return data


def table(header, rows):
    lines = ['| ' + ' | '.join(header) + ' |', '|' + ' --- |' * len(header)]
    lines += ['| ' + ' | '.join(str(cell) for cell in row) + ' |' for row in rows]
    return '\n'.join(lines)


def tested_cell(declaration):
    return {False: '', 'base': '仅测试基类', True: '有'}[declaration.tested]


def check_groups(groups, declarations_of_interface):
    grouped_names = [name for _, names in groups for name in names]
    names = {declaration.name for declaration in declarations_of_interface}
    if set(grouped_names) != names:
        raise SystemExit('the groups of the script and the interface differ:\n  missing from the groups: %s'
                         '\n  twice in the groups: %s\n  not in the interface: %s' % (
                             sorted(set(names) - set(grouped_names)),
                             sorted({name for name in grouped_names if grouped_names.count(name) > 1}),
                             sorted(set(grouped_names) - set(names))))


def generate(data):
    check_groups(GROUPS, data['interface'])
    check_groups(CLIENT_GROUPS, data['client'])
    interface = by_name(data['interface'])
    code_of = {id(declaration): code for code, declaration in data['stub'].items()}
    blocks = {}

    def who(name):
        return '、'.join(tag for tag, _ in CLIENT_LIBRARIES if tag in data['callers'][name]) or '—'

    def cell(declaration):
        return ['`%s`' % (', '.join(declaration.parameters) or '无'), '`%s`' % declaration.returned]

    for anchor, names in GROUPS:
        rows = []
        for name in names:
            for declaration in interface[name]:
                code = code_of.get(id(declaration))
                rows.append(['`%s`' % name] + cell(declaration)
                            + ['`%s`' % code if code else '无', who(name), tested_cell(declaration)])
        blocks['group:' + anchor] = table(['方法', '参数', '返回类型', '请求码', '调用方', '用例'], rows)

    unhandled = [code for code in data['codes'] if code not in data['stub']
                 and code not in data['base_markers']]
    blocks['unhandled'] = table(['请求码'], [['`%s`' % code] for code in unhandled])
    blocks['uncoded'] = table(
        ['方法', '参数', '返回类型', '调用方'],
        [['`%s`' % declaration.name] + cell(declaration) + [who(declaration.name)]
         for declaration in data['interface'] if id(declaration) not in code_of])

    blocks['lite'] = table(
        ['请求码', '转发到的接口方法', '参数'],
        [['`%s`' % code, '`%s`' % declaration.name, '`%s`' % (', '.join(declaration.parameters) or '无')]
         for code, declaration in sorted(data['lite'].items())])

    blocks['agents'] = table(
        ['通知', '参数', '接收的 agent 类型', '用例'],
        [['`%s`' % declaration.name, '`%s`' % (', '.join(declaration.parameters) or '无'),
          '、'.join('`%s`' % kind for kind in sorted(data['agent_types'][declaration.name])),
          tested_cell(declaration)] for declaration in data['agents']])

    by_client_name = {declaration.name: declaration for declaration in data['client']}
    for anchor, names in CLIENT_GROUPS:
        blocks['client:' + anchor] = table(
            ['方法', '参数', '返回类型', '用例'],
            [['`%s`' % name] + cell(by_client_name[name]) + [tested_cell(by_client_name[name])]
             for name in names])

    unhandled_count = len(unhandled)
    uncoded = [declaration for declaration in data['interface'] if id(declaration) not in code_of]
    rows = [
        ['`IScreenSessionManager` 声明的方法', '%d 个声明，方法名共 %d 个' % (
            len(data['interface']), len(interface))],
        ['请求码 `DisplayManagerMessage`', '%d 个，其中 %d 个是编号区间的起点' % (
            len(data['codes']), len(data['base_markers']))],
        ['主接口的 stub 处理的请求码', str(len(data['stub']))],
        ['主接口的 stub 没有处理的请求码', str(unhandled_count)],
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
    blocks['stats'] = table(['项目', '数量'], rows)
    return blocks


def main():
    blocks = generate(collect())
    with open(DOCUMENT, 'rb') as file:
        original = file.read().decode('utf-8')
    in_document = re.findall(r'<!-- GEN:([\w:-]+) -->', original)
    if sorted(in_document) != sorted(blocks):
        raise SystemExit('the generated blocks of the document and of the script differ:\n  only in the '
                         'document: %s\n  only in the script: %s' % (
                             sorted(set(in_document) - set(blocks)),
                             sorted(set(blocks) - set(in_document))))
    updated = original
    for name, content in blocks.items():
        pattern = re.compile(r'(<!-- GEN:' + re.escape(name) + r' -->\n).*?<!-- /GEN -->', re.S)
        updated, count = pattern.subn(lambda match: match.group(1) + content + '\n<!-- /GEN -->', updated)
        if count != 1:
            raise SystemExit('the block %s is not in the document exactly once' % name)
    if updated == original:
        print('up to date:', os.path.relpath(DOCUMENT, REPO))
    elif '--check' in sys.argv:
        raise SystemExit('not up to date: ' + os.path.relpath(DOCUMENT, REPO))
    else:
        with open(DOCUMENT, 'wb') as file:
            file.write(updated.encode('utf-8'))
        print('updated:', os.path.relpath(DOCUMENT, REPO))


if __name__ == '__main__':
    main()
