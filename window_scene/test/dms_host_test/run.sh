#!/bin/bash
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

# Builds the host tests of the display manager service when needed, and runs them. With --report
# it also checks the framework against the product code and the documents: it fills the generated
# parts of the documents under docs/dms/dms_host_test/ and reports what the product code declares
# and the framework does not cover yet. See dms_host_test.md there.
#
# usage: run.sh [options] [-- <options of the test program>]
#
#   -f <pattern>       Runs the tests whose full names match the pattern, with the wildcards of
#                      --gtest_filter, for example "ScreenSessionTest.*" or
#                      "ScreenSessionTest.CreatesScreenSessionOnConnect". Default: every test.
#   --isolate          Runs every selected test in a process of its own. Use it when a test fails
#                      only after another test ran.
#   --report           After the tests, fills the generated parts of the documents and reports what
#                      needs attention. Run it after pulling or merging the upstream code.
#   -j <jobs>          The number of the compilers that build at the same time. Default: 4. More
#                      compilers build faster and take more memory.
#   --build-dir <dir>  Where the build lives. Default: $DMS_HOST_TEST_BUILD_DIR, or ~/.cache/dms_host_test.
#   --no-build         Runs the tests without building.
#   -h, --help         Shows this text.
#
# Everything after "--" goes to the test program, for example "-- --gtest_repeat=10".
# The first build takes a minute or more. The next ones compile what changed only: a run without
# a change takes less than a second.

usage()
{
    # The text between the lines of "usage:" and "Everything after".
    sed -n '/^# usage:/,/^# Everything after/p' "$0" | sed 's/^# \{0,1\}//' | sed '$d'
}

fail()
{
    echo "run.sh: $1" >&2
    exit 2
}

here=$(cd "$(dirname "$0")" && pwd)
build_dir=${DMS_HOST_TEST_BUILD_DIR:-$HOME/.cache/dms_host_test}
# Four compilers by default, not one per processor: the sources of DMS take a large amount of
# memory per compiler, and a host that runs an IDE on the same source tree at the same time needs
# the rest. -j <jobs> selects another number.
jobs=4
filter='*'
isolate=0
report=0
build=1

while [ $# -gt 0 ]; do
    case "$1" in
        -f)
            [ $# -ge 2 ] || fail "-f needs a pattern"
            filter=$2
            shift 2
            ;;
        --isolate)
            isolate=1
            shift
            ;;
        --report)
            report=1
            shift
            ;;
        -j)
            [ $# -ge 2 ] || fail "-j needs a number"
            jobs=$2
            shift 2
            ;;
        --build-dir)
            [ $# -ge 2 ] || fail "--build-dir needs a directory"
            build_dir=$2
            shift 2
            ;;
        --no-build)
            build=0
            shift
            ;;
        -h | --help)
            usage
            exit 0
            ;;
        --)
            shift
            break
            ;;
        *)
            echo "run.sh: unknown option: $1" >&2
            usage >&2
            exit 2
            ;;
    esac
done

if [ "$build" = 1 ]; then
    configure_log=$(mktemp -p "${TMPDIR:-/tmp}" dms_host_test_configure.XXXXXX)
    if ! cmake -S "$here" -B "$build_dir" > "$configure_log" 2>&1; then
        tail -n 30 "$configure_log"
        rm -f "$configure_log"
        echo "run.sh: the configuration failed" >&2
        exit 1
    fi
    grep -oE 'DMS host test: (compiler|the compiler of C,|googletest|securec|listener mocks).*' "$configure_log"
    rm -f "$configure_log"
    cmake --build "$build_dir" -j "$jobs" || exit 1
fi

executable="$build_dir/dms_host_test"
if [ ! -x "$executable" ]; then
    echo "run.sh: $executable does not exist: build it first, or pass --build-dir" >&2
    exit 2
fi

if [ "$isolate" = 0 ]; then
    "$executable" --gtest_filter="$filter" "$@"
    status=$?
else
    # The names of the selected tests, as the test program lists them:
    #   SuiteName.
    #     TestName
    tests=$("$executable" --gtest_filter="$filter" --gtest_list_tests 2> /dev/null |
        awk '/^[^[:space:]]/ { suite = $1 } /^[[:space:]]/ { print suite $1 }')
    if [ -z "$tests" ]; then
        echo "run.sh: no test matches \"$filter\"" >&2
        exit 1
    fi

    failed=()
    count=0
    for test in $tests; do
        count=$((count + 1))
        if ! "$executable" --gtest_filter="$test" "$@"; then
            failed+=("$test")
        fi
    done

    echo
    echo "$count tests ran in isolation, ${#failed[@]} failed."
    for test in "${failed[@]}"; do
        echo "FAILED: $test"
    done
    [ ${#failed[@]} -eq 0 ]
    status=$?
fi

# With --report, the framework against the product code and the documents. The script fills the
# generated parts of the documents and reports the declarations, the notifications and the test
# files that need attention. A run without the option builds and runs the tests only.
if [ "$report" = 1 ]; then
    echo
    echo "== The framework against the product code and the documents"
    if ! python3 "$here/tools/gen_external_interfaces.py" --report; then
        echo "run.sh: tools/gen_external_interfaces.py did not finish: see its message above" >&2
        [ "$status" -ne 0 ] || status=1
    fi
fi
exit $status
