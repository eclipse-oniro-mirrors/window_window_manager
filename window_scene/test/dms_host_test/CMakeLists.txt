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

# Host tests of the display manager service (DMS).
#
# The build runs on the host with CMake: it does not use the build of the product. See
# docs/dms/dms_host_test/dms_host_test.md for the design. To build and run:
#     window_scene/test/dms_host_test/run.sh
#
# The build has four parts:
# 1. googletest and securec of the OpenHarmony source tree.
# 2. stubs/: the replacements of the libraries that DMS calls on a device.
# 3. The product code: the sources of DMS, compiled against the replacements.
# 4. framework/ and test/: the base of the tests and the tests themselves.

cmake_minimum_required(VERSION 3.16)

# The locations, relative to this file.
#     <OpenHarmony source root>/foundation/window/window_manager/window_scene/test/dms_host_test
get_filename_component(DMS_HOST_TEST_DIR "${CMAKE_CURRENT_SOURCE_DIR}" ABSOLUTE)
get_filename_component(DMS_REPO_ROOT "${DMS_HOST_TEST_DIR}/../../.." ABSOLUTE)
get_filename_component(OHOS_SOURCE_ROOT_DEFAULT "${DMS_REPO_ROOT}/../../.." ABSOLUTE)
set(OHOS_SOURCE_ROOT "${OHOS_SOURCE_ROOT_DEFAULT}" CACHE PATH
    "The root of the OpenHarmony source tree, which has the compiler, googletest and securec.")

# The compilers: the ones of the OpenHarmony source tree when they exist, else the compilers of the
# host. DMS_HOST_TEST_CXX and DMS_HOST_TEST_CC name other ones, for example -D DMS_HOST_TEST_CXX=g++.
# C compiles securec only.
# The docstring of a cache entry is one argument: written as two strings, the command would set a
# normal variable to all of its arguments, and the build would fail in every new build directory.
set(DMS_HOST_TEST_CXX "" CACHE STRING
    "The compiler of C++. Empty: the C++ compiler of the source tree when it exists, else the one of the host.")
set(DMS_HOST_TEST_CC "" CACHE STRING
    "The compiler of C, for securec. Empty: the one next to the compiler of C++, else the one of the host.")
if(NOT DMS_HOST_TEST_CXX)
    set(ohos_cxx "${OHOS_SOURCE_ROOT}/prebuilts/clang/ohos/linux-x86_64/llvm/bin/clang++")
    if(EXISTS "${ohos_cxx}")
        set(DMS_HOST_TEST_CXX "${ohos_cxx}")
    endif()
endif()
# The compiler of C follows the compiler of C++: the C compiler stands next to the C++ compiler, as
# gcc next to g++ and cc next to c++, also for names with a version, such as g++-13 and gcc-13. A
# toolchain that is not
# in the PATH of the host, or a host without cc, compiles securec as well. The file next to the
# compiler of C++ is used first, then the one next to the file it leads to when it is a link. When
# neither exists, CMake looks for the name alone, as it does when the compiler of C++ has none of
# these names.
if(DMS_HOST_TEST_CC STREQUAL "" AND DMS_HOST_TEST_CXX)
    set(dms_cxx "${DMS_HOST_TEST_CXX}")
    if(NOT IS_ABSOLUTE "${dms_cxx}")
        unset(dms_cxx_program CACHE)
        find_program(dms_cxx_program NAMES "${dms_cxx}")
        if(dms_cxx_program)
            set(dms_cxx "${dms_cxx_program}")
        endif()
    endif()
    get_filename_component(dms_cxx_real "${dms_cxx}" REALPATH)
    set(dms_cc "")
    foreach(dms_candidate IN ITEMS "${dms_cxx}" "${dms_cxx_real}")
        if(NOT IS_ABSOLUTE "${dms_candidate}")
            continue()
        endif()
        if(dms_candidate MATCHES "^(.*)clang\\+\\+(-[0-9][0-9.]*)?$")
            set(dms_cc_next "${CMAKE_MATCH_1}clang${CMAKE_MATCH_2}")
        elseif(dms_candidate MATCHES "^(.*)g\\+\\+(-[0-9][0-9.]*)?$")
            set(dms_cc_next "${CMAKE_MATCH_1}gcc${CMAKE_MATCH_2}")
        elseif(dms_candidate MATCHES "^(.*)c\\+\\+(-[0-9][0-9.]*)?$")
            set(dms_cc_next "${CMAKE_MATCH_1}cc${CMAKE_MATCH_2}")
        else()
            continue()
        endif()
        if(EXISTS "${dms_cc_next}")
            set(dms_cc "${dms_cc_next}")
            break()
        endif()
        if(NOT dms_cc)
            set(dms_cc "${dms_cc_next}")
        endif()
    endforeach()
    if(dms_cc AND EXISTS "${dms_cc}")
        set(DMS_HOST_TEST_CC "${dms_cc}")
    elseif(dms_cc)
        get_filename_component(DMS_HOST_TEST_CC "${dms_cc}" NAME)
    endif()
endif()
if(DMS_HOST_TEST_CXX AND IS_ABSOLUTE "${DMS_HOST_TEST_CXX}" AND NOT EXISTS "${DMS_HOST_TEST_CXX}")
    message(FATAL_ERROR "The compiler of C++ is not at ${DMS_HOST_TEST_CXX}: "
        "correct DMS_HOST_TEST_CXX or OHOS_SOURCE_ROOT.")
endif()
if(DMS_HOST_TEST_CC AND IS_ABSOLUTE "${DMS_HOST_TEST_CC}" AND NOT EXISTS "${DMS_HOST_TEST_CC}")
    message(FATAL_ERROR "The compiler of C, which compiles securec, is not at ${DMS_HOST_TEST_CC}: "
        "correct DMS_HOST_TEST_CC.")
endif()
if(DMS_HOST_TEST_CXX)
    set(CMAKE_CXX_COMPILER "${DMS_HOST_TEST_CXX}")
endif()
if(DMS_HOST_TEST_CC)
    set(CMAKE_C_COMPILER "${DMS_HOST_TEST_CC}")
endif()

# C++ first: a compiler of C++ that does not work on this host is reported as such, before the
# compiler of C is looked for.
project(dms_host_test LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type of the host test." FORCE)
endif()

set(DMS_HOST_TEST_GOOGLETEST_DIR "${OHOS_SOURCE_ROOT}/third_party/googletest" CACHE PATH
    "The googletest of the source tree.")
set(DMS_HOST_TEST_JSON_INCLUDE_DIR "${OHOS_SOURCE_ROOT}/third_party/json/single_include" CACHE PATH
    "The directory that has nlohmann/json.hpp.")
# A sanitizer finds the errors that a run without it misses, such as a use of an object after its
# deletion. Example: -D DMS_HOST_TEST_SANITIZE=address
set(DMS_HOST_TEST_SANITIZE "" CACHE STRING
    "The sanitizer of the host test: address, undefined, or empty for none.")
if(DMS_HOST_TEST_SANITIZE)
    add_compile_options(-fno-omit-frame-pointer -fsanitize=${DMS_HOST_TEST_SANITIZE})
    add_link_options(-fsanitize=${DMS_HOST_TEST_SANITIZE})
endif()

find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_package(Threads REQUIRED)
message(STATUS "DMS host test: compiler ${CMAKE_CXX_COMPILER}")
message(STATUS "DMS host test: the compiler of C, for securec: ${CMAKE_C_COMPILER}")
message(STATUS "DMS host test: googletest ${DMS_HOST_TEST_GOOGLETEST_DIR}")

# ---------------------------------------------------------------------------------------------------
# 1. googletest
#
# The googletest of the source tree has the extensions of the OpenHarmony tests (HWTEST_F and
# TestSize); its gtest-all.cc includes their sources.

if(NOT EXISTS "${DMS_HOST_TEST_GOOGLETEST_DIR}/googletest/src/gtest-all.cc")
    message(FATAL_ERROR "googletest is not at ${DMS_HOST_TEST_GOOGLETEST_DIR}: set OHOS_SOURCE_ROOT or DMS_HOST_TEST_GOOGLETEST_DIR")
endif()

add_library(dms_host_test_gtest STATIC
    "${DMS_HOST_TEST_GOOGLETEST_DIR}/googletest/src/gtest-all.cc"
    "${DMS_HOST_TEST_GOOGLETEST_DIR}/googlemock/src/gmock-all.cc")
target_include_directories(dms_host_test_gtest PUBLIC
    "${DMS_HOST_TEST_GOOGLETEST_DIR}/googletest/include"
    "${DMS_HOST_TEST_GOOGLETEST_DIR}/googletest"
    "${DMS_HOST_TEST_GOOGLETEST_DIR}/googlemock/include"
    "${DMS_HOST_TEST_GOOGLETEST_DIR}/googlemock")
target_compile_options(dms_host_test_gtest PRIVATE -w)

# securec: the product code calls its functions (<securec.h>). The host build compiles the library
# of the source tree, with the options of its product build, so that it behaves as on a device and
# a function that the product code starts to use needs nothing here.

set(DMS_HOST_TEST_SECUREC_DIR "${OHOS_SOURCE_ROOT}/third_party/bounds_checking_function" CACHE PATH
    "The directory of securec (bounds_checking_function) in the source tree.")
if(NOT EXISTS "${DMS_HOST_TEST_SECUREC_DIR}/include/securec.h")
    message(FATAL_ERROR "securec is not at ${DMS_HOST_TEST_SECUREC_DIR}: "
        "set OHOS_SOURCE_ROOT or DMS_HOST_TEST_SECUREC_DIR")
endif()
file(GLOB dms_securec_sources "${DMS_HOST_TEST_SECUREC_DIR}/src/*.c")
list(LENGTH dms_securec_sources dms_securec_count)
add_library(dms_host_test_securec STATIC ${dms_securec_sources})
target_include_directories(dms_host_test_securec PUBLIC "${DMS_HOST_TEST_SECUREC_DIR}/include")
# The options of the targets of the library in its BUILD.gn.
target_compile_options(dms_host_test_securec PRIVATE -w
    -D_INC_STRING_S -D_INC_WCHAR_S "-D_SECIMP=//" -D_STDIO_S_DEFINED
    -D_INC_STDIO_S -D_INC_STDLIB_S -D_INC_MEMORY_S)
message(STATUS "DMS host test: securec ${DMS_HOST_TEST_SECUREC_DIR}, ${dms_securec_count} sources")

# ---------------------------------------------------------------------------------------------------
# 2. What a target needs to compile against the replacements
#
# The directories of stubs/ come first, so that a replacement is found before the header of the
# device that has the same name and that lives in the repository or in another repository.

file(GLOB stub_top_levels LIST_DIRECTORIES true
    "${DMS_HOST_TEST_DIR}/stubs" "${DMS_HOST_TEST_DIR}/stubs/*")
file(GLOB stub_second_levels LIST_DIRECTORIES true "${DMS_HOST_TEST_DIR}/stubs/*/*")
set(DMS_HOST_STUB_INCLUDE_DIRS)
foreach(dir IN LISTS stub_top_levels stub_second_levels)
    if(IS_DIRECTORY "${dir}")
        list(APPEND DMS_HOST_STUB_INCLUDE_DIRS "${dir}")
    endif()
endforeach()

# The copies of the product files that tools/gen_replaced.py generates at configure time.
set(DMS_HOST_TEST_GENERATED_DIR "${CMAKE_BINARY_DIR}/generated")
execute_process(
    COMMAND "${Python3_EXECUTABLE}" "${DMS_HOST_TEST_DIR}/tools/gen_replaced.py"
        "${DMS_REPO_ROOT}" "${DMS_HOST_TEST_GENERATED_DIR}"
    RESULT_VARIABLE generated_result OUTPUT_VARIABLE generated_output ERROR_VARIABLE generated_output)
if(NOT generated_result EQUAL 0)
    message(FATAL_ERROR "tools/gen_replaced.py failed:\n${generated_output}")
endif()
message(STATUS "DMS host test: ${generated_output}")
# The product files whose copies the script generated, read from its output. The script finds the
# headers of utils/include that it copies on its own, so the list below names the other files only.
set(dms_generated_product_files)
string(REPLACE "\n" ";" generated_lines "${generated_output}")
foreach(line IN LISTS generated_lines)
    if(line MATCHES "^(generated|unchanged) (.+)$")
        list(APPEND dms_generated_product_files "${DMS_REPO_ROOT}/${CMAKE_MATCH_2}")
    endif()
endforeach()

# The methods of the two listener mocks, written by tools/gen_listener_mocks.py from the interfaces
# of the product at configure time: a method that the product adds to an interface needs no change
# in the framework.
set(DMS_HOST_TEST_GENERATED_MOCKS_DIR "${CMAKE_BINARY_DIR}/generated_mocks")
set(dms_listener_interfaces
    "${DMS_REPO_ROOT}/dm/include/zidl/idisplay_manager_agent.h"
    "${DMS_REPO_ROOT}/window_scene/screen_session_manager_client/include/zidl/"
        "screen_session_manager_client_interface.h")
execute_process(
    COMMAND "${Python3_EXECUTABLE}" "${DMS_HOST_TEST_DIR}/tools/gen_listener_mocks.py"
        "${DMS_HOST_TEST_GENERATED_MOCKS_DIR}/dms_listener_mocks_generated.h"
    RESULT_VARIABLE mocks_result OUTPUT_VARIABLE mocks_output ERROR_VARIABLE mocks_output)
if(NOT mocks_result EQUAL 0)
    message(FATAL_ERROR "tools/gen_listener_mocks.py failed:\n${mocks_output}")
endif()
message(STATUS "DMS host test: ${mocks_output}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${DMS_HOST_TEST_DIR}/tools/gen_listener_mocks.py" "${DMS_HOST_TEST_DIR}/tools/gen_external_interfaces.py"
    ${dms_listener_interfaces})

# What the product code defines on the device for the build configuration of the host test. They
# select the features that DMS compiles in.
set(DMS_PRODUCT_DEFINES
    SENSOR_ENABLE
    POWER_MANAGER_ENABLE
    POWERMGR_DISPLAY_MANAGER_ENABLE
    DEVICE_STATUS_ENABLE
    FOLD_ABILITY_ENABLE
    WM_SCREEN_ACTIVE_MODE_ENABLE
    WM_SCREEN_COLOR_GAMUT_ENABLE
    WM_SCREEN_HDR_FORMAT_ENABLE
    WM_SCREEN_COLOR_SPACE_ENABLE
    WM_MULTI_SCREEN_ENABLE
    WM_MULTI_SCREEN_CTL_ABILITY_ENABLE
    WM_CAM_MODE_ABILITY_ENABLE
    WM_MULTI_USR_ABILITY_ENABLE
    WM_SCREENLOCK_MANAGER_ENABLED
    RES_SCHED_ENABLE
    # The input method framework is part of the source tree, so window_scene/common compiles with
    # IMF_ENABLE on a device.
    IMF_ENABLE)

add_library(dms_host_test_build INTERFACE)
# The consumers find <securec.h> and link the library through this target.
target_link_libraries(dms_host_test_build INTERFACE dms_host_test_securec)
target_include_directories(dms_host_test_build INTERFACE
    ${DMS_HOST_STUB_INCLUDE_DIRS}
    "${DMS_HOST_TEST_GENERATED_MOCKS_DIR}"
    "${DMS_HOST_TEST_GENERATED_DIR}/window_scene"
    "${DMS_HOST_TEST_GENERATED_DIR}/window_scene/interfaces/include"
    "${DMS_HOST_TEST_GENERATED_DIR}/interfaces/innerkits/wm"
    "${DMS_HOST_TEST_GENERATED_DIR}/utils/include"
    "${DMS_REPO_ROOT}/interfaces/innerkits/wm"
    "${DMS_REPO_ROOT}/interfaces/include"
    "${DMS_REPO_ROOT}/window_scene"
    "${DMS_REPO_ROOT}/window_scene/common/include"
    "${DMS_REPO_ROOT}/window_scene/interfaces/include"
    "${DMS_REPO_ROOT}/window_scene/interfaces/innerkits/include"
    "${DMS_REPO_ROOT}/window_scene/screen_session_manager/include"
    "${DMS_REPO_ROOT}/window_scene/screen_session_manager/include/zidl"
    "${DMS_REPO_ROOT}/window_scene/screen_session_manager/infra/include/fold_screen"
    "${DMS_REPO_ROOT}/window_scene/screen_session_manager/infra/include/common"
    "${DMS_REPO_ROOT}/window_scene/screen_session_manager/infra/include/ffrt"
    "${DMS_REPO_ROOT}/window_scene/screen_session_manager/infra/include/screen_power"
    "${DMS_REPO_ROOT}/window_scene/session/screen/include"
    "${DMS_REPO_ROOT}/window_scene/session_manager/include"
    "${DMS_REPO_ROOT}/window_scene/session_manager/include/zidl"
    "${DMS_REPO_ROOT}/window_scene/session_manager_service/include"
    "${DMS_REPO_ROOT}/window_scene/screen_session_manager_client/include"
    "${DMS_REPO_ROOT}/window_scene/screen_session_manager_client/include/zidl"
    "${DMS_REPO_ROOT}/window_scene/session/container/include/zidl"
    "${DMS_REPO_ROOT}/window_scene/intention_event/service/event_stage/include"
    "${DMS_REPO_ROOT}/utils/include"
    "${DMS_REPO_ROOT}/dm/include"
    "${DMS_REPO_ROOT}/dm/include/zidl"
    "${DMS_REPO_ROOT}/dm/src"
    "${DMS_REPO_ROOT}/interfaces/innerkits"
    "${DMS_REPO_ROOT}/interfaces/innerkits/dm"
    "${DMS_REPO_ROOT}/dmserver/include"
    "${DMS_REPO_ROOT}/dmserver/include/zidl"
    "${DMS_REPO_ROOT}/wm/include"
    "${DMS_REPO_ROOT}/wm/include/zidl"
    "${DMS_REPO_ROOT}/test/common/mock"
    "${DMS_REPO_ROOT}/test/common/utils/include"
    "${DMS_HOST_TEST_JSON_INCLUDE_DIR}")
target_compile_definitions(dms_host_test_build INTERFACE ${DMS_PRODUCT_DEFINES})
# host_compatibility.h makes the replacements compile with the compilers of the host, which differ
# in the C++ library that they use. The warnings come from the product code and from the headers of
# the device, which the host build does not change.
target_compile_options(dms_host_test_build INTERFACE
    -include "${DMS_HOST_TEST_DIR}/stubs/host_compatibility.h" -w -Wno-narrowing)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    # The C++ compiler of the source tree reports a narrowing as an error even with -w.
    target_compile_options(dms_host_test_build INTERFACE -Wno-c++11-narrowing)
endif()
target_compile_features(dms_host_test_build INTERFACE cxx_std_17)

# ---------------------------------------------------------------------------------------------------
# 3. The product code
#
# The sources of the display manager service in the unified architecture ("screen_session_manager"
# of window_scene/screen_session_manager/BUILD.gn) and the units of other targets that it needs.
#
# The sources of the DMS are collected and not listed: the build compiles every *.cpp under
# DMS_PRODUCT_SOURCE_DIRS. The product build adds, renames or moves a source of the DMS inside
# these directories, and the host build follows without a change here. The host build compiles one
# configuration: it does not read the conditions of the product build. The paths of the lists
# below are relative to the root of the repository.
#
# Three lists name the product files that are not compiled as they are.
#
# DMS_HOST_EXCLUDED_PRODUCT_SOURCES: files under DMS_PRODUCT_SOURCE_DIRS that are not part of the
# DMS. They are the proxy of the interface, which belongs to the client libraries, and the object,
# the proxy and the stub that forward the requests of the window manager service to the DMS. The
# host build does not need them: the tests call the interface in the process of the DMS, and the
# window manager service is not part of the host build. A file is named by its name alone, so
# that it stays out of the build when the product build moves it.

set(DMS_PRODUCT_SOURCE_DIRS
    "window_scene/screen_session_manager")

set(DMS_HOST_EXCLUDED_PRODUCT_SOURCES
    "screen_session_manager_lite.cpp"
    "screen_session_manager_lite_proxy.cpp"
    "screen_session_manager_lite_stub.cpp"
    "screen_session_manager_proxy.cpp")

# DMS_HOST_REPLACED_PRODUCT_SOURCES: the units that do not run on the host, because they load a
# library or parse the XML configuration of the product. stubs/replaced/ has a host implementation
# of each; these units are not compiled from the product code.

set(DMS_HOST_REPLACED_PRODUCT_SOURCES
    "window_scene/screen_session_manager/src/screen_aod_plugin.cpp"
    "window_scene/screen_session_manager/src/screen_edid_parse.cpp"
    "window_scene/screen_session_manager/src/screen_scene_config.cpp"
    "window_scene/screen_session_manager/src/screen_sensor_plugin.cpp"
    "window_scene/screen_session_manager/infra/src/common/product_ext_wrapper.cpp")

# DMS_HOST_PATCHED_SOURCES: the product files that the host build does not compile as they are,
# because a host compiler rejects them, or because they do not run on the host. The build compiles
# or includes the copy that tools/gen_replaced.py generates, see the script. A change of a file of
# this list makes the configuration run the script again, so the list names the headers as well.

set(DMS_HOST_PATCHED_SOURCES
    "interfaces/innerkits/wm/wm_common.h"
    "utils/include/dms_global_mutex.h"
    "window_scene/interfaces/include/ws_common.h"
    "window_scene/screen_session_manager/src/setting_provider.cpp"
    "window_scene/screen_session_manager/src/zidl/screen_session_manager_stub.cpp")

# DMS_PRODUCT_EXTRA_SOURCES: the units outside of DMS_PRODUCT_SOURCE_DIRS that the DMS needs. They
# belong to other targets of the product.

set(DMS_PRODUCT_EXTRA_SOURCES
    "dm/src/zidl/display_manager_agent_proxy.cpp"
    "window_scene/screen_session_manager_client/src/zidl/screen_session_manager_client_proxy.cpp"
    "window_scene/session/screen/src/screen_property.cpp"
    "window_scene/session/screen/src/screen_session.cpp"
    "window_scene/session_manager/src/zidl/session_surface_listener_stub.cpp"
    "window_scene/common/src/dms_task_scheduler.cpp"
    "window_scene/common/src/task_scheduler.cpp"
    "window_scene/common/src/session_permission.cpp"
    "window_scene/interfaces/innerkits/src/scene_board_judgement.cpp"
    "utils/src/agent_death_recipient.cpp"
    "utils/src/cutout_info.cpp"
    "utils/src/display_change_info.cpp"
    "utils/src/display_info.cpp"
    "utils/src/dms_global_mutex.cpp"
    "utils/src/dms_xcollie.cpp"
    "utils/src/ffrt_queue_helper.cpp"
    "utils/src/permission.cpp"
    "utils/src/rs_adapter.cpp"
    "utils/src/screen_group_info.cpp"
    "utils/src/screen_info.cpp"
    "utils/src/screenshot_info.cpp"
    "utils/src/string_util.cpp"
    "utils/src/sys_cap_util.cpp"
    "utils/src/task_sequence_process.cpp"
    "utils/src/window_manager_hilog.cpp"
    "utils/src/xml_config_base.cpp")

# DMS_PRODUCT_SOURCES: the sources that take part in the build: the ones collected under
# DMS_PRODUCT_SOURCE_DIRS, without the excluded ones, then the extra sources. The replaced and the
# patched ones are among them.

set(DMS_PRODUCT_SOURCES)
set(dms_collected_names)
foreach(dir IN LISTS DMS_PRODUCT_SOURCE_DIRS)
    file(GLOB_RECURSE dms_dir_sources CONFIGURE_DEPENDS "${DMS_REPO_ROOT}/${dir}/*.cpp")
    if(NOT dms_dir_sources)
        message(FATAL_ERROR "no *.cpp file was found under ${dir}: update DMS_PRODUCT_SOURCE_DIRS")
    endif()
    foreach(source IN LISTS dms_dir_sources)
        get_filename_component(dms_source_name "${source}" NAME)
        list(APPEND dms_collected_names "${dms_source_name}")
        if(dms_source_name IN_LIST DMS_HOST_EXCLUDED_PRODUCT_SOURCES)
            continue()
        endif()
        file(RELATIVE_PATH dms_source_path "${DMS_REPO_ROOT}" "${source}")
        list(APPEND DMS_PRODUCT_SOURCES "${dms_source_path}")
    endforeach()
endforeach()
list(APPEND DMS_PRODUCT_SOURCES ${DMS_PRODUCT_EXTRA_SOURCES})

# A replaced or a patched source that is not among the sources means that the product build moved
# or removed it: its path is out of date in one of the lists above.
foreach(source IN LISTS DMS_HOST_REPLACED_PRODUCT_SOURCES DMS_HOST_PATCHED_SOURCES)
    if(source MATCHES "[.]cpp$" AND NOT (source IN_LIST DMS_PRODUCT_SOURCES))
        message(FATAL_ERROR "${source} is a replaced or a patched source of the host build, but it is not among the product sources: the product build moved or removed it. Update its path in CMakeLists.txt.")
    endif()
endforeach()
# An excluded name that matches no file under DMS_PRODUCT_SOURCE_DIRS is misspelt, or names a
# file that the product build renamed or removed.
foreach(dms_source_name IN LISTS DMS_HOST_EXCLUDED_PRODUCT_SOURCES)
    if(NOT (dms_source_name IN_LIST dms_collected_names))
        message(FATAL_ERROR "no file under DMS_PRODUCT_SOURCE_DIRS is named ${dms_source_name}: correct the name or remove it from DMS_HOST_EXCLUDED_PRODUCT_SOURCES.")
    endif()
endforeach()

set(dms_product_compile_sources)
set(dms_patched_files)
foreach(source IN LISTS DMS_HOST_PATCHED_SOURCES)
    list(APPEND dms_patched_files "${DMS_REPO_ROOT}/${source}")
endforeach()
foreach(source IN LISTS DMS_PRODUCT_SOURCES)
    if(source IN_LIST DMS_HOST_REPLACED_PRODUCT_SOURCES)
        # stubs/replaced/ has the host implementation of this unit.
        continue()
    endif()
    if(source IN_LIST DMS_HOST_PATCHED_SOURCES)
        # A patched file compiles from its generated copy, which keeps the path of the source.
        list(APPEND dms_product_compile_sources "${DMS_HOST_TEST_GENERATED_DIR}/${source}")
    else()
        list(APPEND dms_product_compile_sources "${DMS_REPO_ROOT}/${source}")
    endif()
endforeach()
list(LENGTH DMS_PRODUCT_SOURCES dms_source_count)
list(LENGTH dms_product_compile_sources dms_compiled_count)
message(STATUS "DMS host test: ${dms_source_count} product sources, ${dms_compiled_count} of them compiled")

# Generate the copies again when the tool or one of the product files changes.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${DMS_HOST_TEST_DIR}/tools/gen_replaced.py" ${dms_patched_files} ${dms_generated_product_files})

add_library(dms_product OBJECT ${dms_product_compile_sources})
target_link_libraries(dms_product PRIVATE dms_host_test_build)

# ---------------------------------------------------------------------------------------------------
# 4. The replacements, the base of the tests and the tests

file(GLOB_RECURSE dms_stub_sources CONFIGURE_DEPENDS "${DMS_HOST_TEST_DIR}/stubs/*.cpp")
add_library(dms_host_stubs OBJECT ${dms_stub_sources})
target_link_libraries(dms_host_stubs PRIVATE dms_host_test_build)

# framework/: the base of the tests and the checks of the framework itself. test_main.cpp is the
# main of the executable; the other sources of the directory without a name in *_test.cpp are the
# base.
file(GLOB dms_framework_sources CONFIGURE_DEPENDS "${DMS_HOST_TEST_DIR}/framework/*.cpp")
list(FILTER dms_framework_sources EXCLUDE REGEX "_test\\.cpp$")
list(REMOVE_ITEM dms_framework_sources "${DMS_HOST_TEST_DIR}/framework/test_main.cpp")
add_library(dms_host_framework OBJECT ${dms_framework_sources})
target_link_libraries(dms_host_framework PRIVATE dms_host_test_build dms_host_test_gtest)
target_include_directories(dms_host_framework PUBLIC "${DMS_HOST_TEST_DIR}/framework")

# test/: every file in *_test.cpp is a test file. A new file needs no entry here.
file(GLOB_RECURSE dms_test_sources CONFIGURE_DEPENDS "${DMS_HOST_TEST_DIR}/test/*_test.cpp")
file(GLOB dms_framework_test_sources CONFIGURE_DEPENDS "${DMS_HOST_TEST_DIR}/framework/*_test.cpp")

add_executable(dms_host_test
    "${DMS_HOST_TEST_DIR}/framework/test_main.cpp"
    ${dms_framework_test_sources}
    ${dms_test_sources})
target_link_libraries(dms_host_test PRIVATE
    dms_host_framework dms_host_test_gtest dms_host_test_build dms_product dms_host_stubs Threads::Threads)

enable_testing()
add_test(NAME dms_host_test COMMAND dms_host_test)
