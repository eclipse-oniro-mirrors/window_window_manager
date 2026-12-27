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
"""Generate the patched copies of the product files that a host compiler rejects as they are.

The product code is written for the compiler of the product build. A few spots use a construct
that this compiler accepts and another one rejects, for example an enumerator that is negative
in an enum with an unsigned underlying type. The product sources stay unchanged: the build
compiles a generated copy instead, in which the spelling of that place differs, and the value
stays the same. Each copy keeps the path of its source file, so that the include path of the
build finds it before the original.

Some copies change what the product code does on the host: a wait for a condition variable with
a time limit ends at once, because no thread of the host build notifies it and a real wait would
take the time of the device.

The host build compiles the generated copies with every compiler, so that every compiler builds
the same code. A copy that is up to date is not written again, so that the build does not compile
the files that include it again on every run.

usage: gen_replaced.py <repository root> <output directory>

The script fails when a pattern is not found exactly once, which means that the product file
changed. Fix the rule then, or drop it when the product code compiles with the compilers of the
host build.
"""

import os
import re
import sys

HEADER = """/*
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
 * GENERATED FILE for the host build: do not edit and do not commit.
 * It is a copy of "%s" with the change below. tools/gen_replaced.py writes it at build time.
 * %s
 */

"""


class Change:
    """One text change of a file: "old" must occur exactly once in the file and becomes "new"."""

    def __init__(self, old, new, reason, count=1):
        self.old = old
        self.new = new
        self.reason = reason
        self.count = count


class PatchedFile:
    """A copy of one product file with the changes applied, in order."""

    def __init__(self, path, *changes):
        self.path = path
        self.changes = changes


FILES = [
    PatchedFile(
        "window_scene/interfaces/include/ws_common.h",
        Change(
            "BROKER_NOT_START = -1",
            "BROKER_NOT_START = 0xFFFFFFFF",
            "BROKER_NOT_START is written as 0xFFFFFFFF instead of -1. The value is the same. "
            "Reason: g++ rejects a negative enumerator in an enum with underlying type uint32_t.",
        ),
    ),
    PatchedFile(
        "window_scene/screen_session_manager/src/zidl/screen_session_manager_stub.cpp",
        Change(
            "                .renderWidth_ = renderWidth,\n"
            "                .renderHeight_ = renderHeight,\n"
            "                .screenId_ = screenIdParam,\n",
            "                .screenId_ = screenIdParam,\n"
            "                .renderWidth_ = renderWidth,\n"
            "                .renderHeight_ = renderHeight,\n",
            "The designators of the VirtualScreenOption initializer follow the declaration order. "
            "Reason: g++ rejects designators that are out of declaration order.",
        ),
    ),
    PatchedFile(
        "interfaces/innerkits/wm/wm_common.h",
        Change(
            "    ALL = ~0,\n",
            "    ALL = 0xFF,\n",
            "WindowInfoTypeOption::ALL is written as 0xFF instead of ~0. The value is the same for "
            "the underlying type uint8_t. Reason: g++ rejects ~0, which is the int value -1, as the "
            "value of an enumerator whose underlying type is an unsigned type.",
        ),
        Change(
            "    INVALID_VALUE = -1,\n",
            "    INVALID_VALUE = 0xFFFFFFFF,\n",
            "CompatibleStyleMode::INVALID_VALUE is written as 0xFFFFFFFF instead of -1. The value "
            "is the same. Reason: g++ rejects a negative enumerator in an enum with underlying "
            "type uint32_t.",
        ),
    ),
    PatchedFile(
        "window_scene/screen_session_manager/src/setting_provider.cpp",
        Change(
            "    std::thread execCb(SettingProvider::ExecRegisterCb, observer);\n"
            "    execCb.detach();\n",
            "    OHOS::DmsHostTest::PostDetachedTask([observer]() { ExecRegisterCb(observer); });\n",
            "The detached thread that reports the first change to an observer is a task on a fake "
            "queue. Reason: a real thread would run at an unknown moment with respect to the test.",
            count=2,
        ),
    ),
    PatchedFile(
        "utils/include/dms_global_mutex.h",
        Change(
            "#include \"window_manager_hilog.h\"\n",
            "#include \"window_manager_hilog.h\"\n\n#include \"fake_task_queue.h\"\n",
            "The header includes the fake queue, which declares the function of the next change.",
        ),
        Change(
            "    DropLock unlockGuard;\n"
            "    auto status = cv.wait_for(lock, rel_time);\n"
            "    return status;\n",
            "    DropLock unlockGuard;\n"
            "    auto status = OHOS::DmsHostTest::WaitForConditionVariable(cv, lock,\n"
            "        std::chrono::duration_cast<std::chrono::nanoseconds>(rel_time).count());\n"
            "    return status;\n",
            "The wait for a condition variable with a time limit is the call of "
            "DmsHostTest::WaitForConditionVariable(), which returns at once. "
            "Reason: a real wait takes the time of the device, and no task of a test can end it early.",
        ),
        Change(
            "    DropLock unlockGuard;\n"
            "    bool result = cv.wait_for(lock, rel_time, pred);\n"
            "    return result;\n",
            "    DropLock unlockGuard;\n"
            "    const std::cv_status status = OHOS::DmsHostTest::WaitForConditionVariable(cv, lock,\n"
            "        std::chrono::duration_cast<std::chrono::nanoseconds>(rel_time).count());\n"
            "    // A real wait with a predicate answers false only when the time limit passed and the\n"
            "    // predicate still is false.\n"
            "    return status == std::cv_status::no_timeout || pred();\n",
            "The wait for a condition variable with a time limit and a predicate is the call of "
            "DmsHostTest::WaitForConditionVariable() too, and answers as the real wait does. "
            "Reason: the helper of the FFRT queue of the product code waits so for a task that it "
            "gave to a worker thread, which is a task of a fake queue here; without the change every "
            "such wait takes the whole time limit of the device, which is seconds.",
        ),
    ),
]

# A header finds the headers that sit next to it for an include with quotes, whatever the include
# path says: the compiler looks into the directory of the including file first. So a header next to
# the product copy of dms_global_mutex.h gets that copy, and its wait takes the whole time limit of
# the device. The host build compiles a copy of every such header in which an include of a header
# of the same directory uses brackets: with brackets the compiler follows the include path, which
# names the generated directories first.
DIRECTORY_OF_GLOBAL_MUTEX = "utils/include"
QUOTED_INCLUDE = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.MULTILINE)


def headers_that_reach(repo_root, directory, target):
    """The headers of a directory that reach a header of the directory through quoted includes.

    The reach is direct, or through other headers of the directory.
    """
    directory_path = os.path.join(repo_root, directory)
    names = set(os.listdir(directory_path))
    includers = {}
    for name in names:
        if not name.endswith(".h"):
            continue
        with open(os.path.join(directory_path, name), encoding="utf-8") as file:
            for included in QUOTED_INCLUDE.findall(file.read()):
                includers.setdefault(included, []).append(name)
    reached = []
    frontier = [target]
    while frontier:
        for includer in includers.get(frontier.pop(), []):
            if includer not in reached:
                reached.append(includer)
                frontier.append(includer)
    return sorted(reached)


def _changes_to_brackets(repo_root, path, names):
    """The changes that make the quoted includes of a header use brackets."""
    changes = []
    with open(os.path.join(repo_root, path), encoding="utf-8") as file:
        for line in file:
            included = QUOTED_INCLUDE.match(line)
            if included and included.group(1) in names:
                changes.append(Change(
                    line, line.replace('"', "<", 1).replace('"', ">", 1),
                    "The include of a header of the same directory uses brackets. Reason: the "
                    "header sits next to the product file of dms_global_mutex.h, whose wait "
                    "takes the whole time limit of the device. With brackets the compiler "
                    "follows the include path, which names the generated copy of that header "
                    "first."))
    return changes


def copies_with_brackets(repo_root):
    """The copies of the headers that reach dms_global_mutex.h, see DIRECTORY_OF_GLOBAL_MUTEX."""
    directory_path = os.path.join(repo_root, DIRECTORY_OF_GLOBAL_MUTEX)
    names = set(os.listdir(directory_path))
    copies = []
    for name in headers_that_reach(repo_root, DIRECTORY_OF_GLOBAL_MUTEX, "dms_global_mutex.h"):
        path = DIRECTORY_OF_GLOBAL_MUTEX + "/" + name
        copies.append(PatchedFile(path, *_changes_to_brackets(repo_root, path, names)))
    return copies


def generate(patched, repo_root, output_root):
    source = os.path.join(repo_root, patched.path)
    with open(source, encoding="utf-8") as file:
        content = file.read()
    reasons = []
    for change in patched.changes:
        count = content.count(change.old)
        if count != change.count:
            sys.exit("%s: a pattern of the host build patch occurs %d times, expected %d. "
                     "The product file changed: update or drop the patch in tools/gen_replaced.py."
                     % (patched.path, count, change.count))
        content = content.replace(change.old, change.new)
        reasons.append("Change: " + change.reason)
    content = HEADER % (patched.path, "\n".join(reasons)) + content
    target = os.path.join(output_root, patched.path)
    # The copy is written only when it differs from the one that exists. A file that is written
    # again without a change is newer for the build, which then compiles everything that includes
    # it on every run.
    if os.path.exists(target):
        with open(target, encoding="utf-8") as file:
            if file.read() == content:
                return target, False
    os.makedirs(os.path.dirname(target), exist_ok=True)
    with open(target, "w", encoding="utf-8") as file:
        file.write(content)
    return target, True


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    repo_root, output_root = sys.argv[1], sys.argv[2]
    for patched in FILES + copies_with_brackets(repo_root):
        target, written = generate(patched, repo_root, output_root)
        print(("generated " if written else "unchanged ") + os.path.relpath(target, output_root))


if __name__ == "__main__":
    main()
