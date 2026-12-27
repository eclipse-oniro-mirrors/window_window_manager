# DMS 主机侧测试框架（dms_host_test）设计与使用

本文记录 DMS 主机侧测试框架的需求、讨论结论、实现方式和当前状态，供评审和维护使用。第一次接触框架的读者可以先读第 14 节：它按学习的顺序逐步讲解框架，并以一个接口为例说明怎样写一组用例。

- 状态：工程、替身、测试基类和用例已经实现，可以在主机上编译和运行，当前 <!-- GEN:tests:total -->695<!-- /GEN --> 个用例全部通过（DMS 的用例 <!-- GEN:tests:dms -->678<!-- /GEN --> 个，框架自检用例 <!-- GEN:tests:self -->17<!-- /GEN --> 个），见第 9 节。接口清单第 4 节的 <!-- GEN:interface:groups-sentence -->16 组都有了用例<!-- /GEN -->，接口的 <!-- GEN:interface:declarations -->207<!-- /GEN --> 条声明（<!-- GEN:interface:names -->197<!-- /GEN --> 个方法名）中 <!-- GEN:interface:tested -->204<!-- /GEN --> 条已经被用例调用，<!-- GEN:interface:untested-clause -->3 条声明还没有用例：`GetSecondaryDisplayAvailable()`、`StartSecondaryDisplay()` 和 `StopSecondaryDisplay()`，见第 9.2 节的“镜像与扩展”<!-- /GEN -->。各组中还没有用例的分支见第 9.2 节。用例通过接口 `IScreenSessionManager` 访问 DMS，见第 13.4 节。
- 基线：提交 `35efa23e57`，2026-12-16 合并了上游 master（`b064a15cfe`）。合并上游之后怎样保持一致，见第 15 节。
- 代码：`window_scene/test/dms_host_test/`。产品代码没有改动，与产品代码的差别都登记在第 5.3 节。
- 本文描述当前实现，不构成接口承诺。

## 1. 目标

| 要求 | 含义 |
| --- | --- |
| 不依赖设备 | 在 Linux 主机上直接编译成可执行文件并运行，不需要开发板、QEMU 和整仓编译 |
| 快速执行 | 整套用例在毫秒级跑完，用例中不使用固定的 sleep |
| 方便新增 | 新增用例只需要增加一个 `*_test.cpp`，不需要修改构建文件 |
| 聚焦 DMS 内部实现 | 直接编译 DMS 的真实源码，外部接口打桩 |
| 结构清晰 | 目录按“打桩、框架、用例”分层，代码全部位于 `window_scene/test/dms_host_test/` |
| 沉淀讨论 | 需求、结论、设计以及实现中发现的问题记录在 `docs/dms/` 下 |
| 服务于重构 | 框架的用途是为 DMS 的重构提供保护：用例以 DMS 的外部接口为清单，记录重构前的行为；重构后用例通过，作为快速提交的依据 |

不包含在内的内容：

- 不替代现有的 `ohos_unittest`，不接入 GN 构建和 CI 门禁。
- 不改动 `window_scene/test/dms_unittest/` 下已有的内容，包括其中的 `dms_test_framework`。
- 第一版不测试手写的 IPC proxy 和 stub。
- 假队列模式下不验证真实线程的并发行为。

## 2. 讨论结论

| 议题 | 结论 | 说明 |
| --- | --- | --- |
| 与现有 `dms_test_framework` 的关系 | 保留，另起新目录 | 现有内容继续用于设备上的单元测试 |
| 运行方式 | 仅主机侧 | 用 CMake 编译，不经过 GN |
| 编译器 | 默认用 OpenHarmony 源码树自带的编译器，可以改用主机的 g++ | 与产品使用同一个编译器，但标准库是主机的 libstdc++，不是产品使用的 LLVM 标准库。用 `-D DMS_HOST_TEST_CXX=g++` 切换，两种编译器都已验证 |
| 覆盖范围 | 合一架构服务端、SceneBoard 侧客户端、分离架构 `dmserver` | 第一版只支持合一架构服务端（`ScreenSessionManager`） |
| 产品代码 | 不修改 | 6 个无法在主机上运行的产品文件由主机实现代替，10 个文件编译打了补丁的副本，见第 5.3 节 |
| 测试库 | gtest 和 gmock | 源码树中的 `third_party/googletest`（1.17.0），沿用 `HWTEST_F` 的写法 |
| 异步任务 | 第一版使用假队列 | 真实线程模式以后按需增加 |
| 时间 | 队列的延迟任务和定时器由测试推进 | DMS 直接读取时钟的定时器不能加速，见第 6.3 节 |
| 用例隔离 | 每个用例新建 DMS 实例；`--isolate` 让每个用例独占一个进程 | 见第 7 节 |
| 默认设备 | 手机：有一块内置屏幕，不是 PC，不是折叠屏 | 用例通过 `ConfigureDms()` 换成其它形态，见第 8.2 节 |
| 设备形态 | 每个进程是一种设备。折叠屏设备的用例每个用例独占一个进程 | 设备形态由启动参数决定，产品代码在一个进程中只读取一次，见第 7.5 节 |
| 交付顺序 | 先合一架构服务端，再接入另外两部分 | 首批用例覆盖屏幕接入和断开，之后按接口清单的分组补充 |
| 用例的入口 | 接口 `IScreenSessionManager` | 用例通过基类的 `Dms()` 调用接口上的方法，不使用具体类，也不经过 proxy 和 stub 的参数读写。断言只写从外部能看到的结果，见第 13.4 节 |
| 跟随上游 | 产品代码的事实只写在一处，由脚本生成其余的副本；拉取或合并上游之后先运行 `./run.sh --report` | securec 取自源码树，监听者 mock 的方法和文档中的数字由脚本生成；不使用 git hook，靠约定执行，见第 15 节 |

## 3. 目录与分层

```
window_scene/test/dms_host_test/
├── CMakeLists.txt              构建入口
├── run.sh                      配置、编译、运行；加 --report 时检查并报告框架与产品代码、文档是否一致
├── stubs/                      替身：外部接口在主机上的实现，按来源的库分目录
│   └── replaced/               DMS 内 5 个只负责调用外部库的源文件，在主机上的替代实现
├── framework/                  测试基类、调用方身份、替身复位、监听者的 mock、程序入口、框架自检用例
│   ├── device.h、device.cpp    设备的表：手机和折叠屏
│   ├── fold_device_fixture.*   折叠屏设备的测试基类
│   └── virtual_screen_fixture.*   有虚拟屏的设备的测试基类
├── test/                       DMS 的用例，每个 *_test.cpp 自动参与编译
└── tools/
    ├── gen_replaced.py         生成产品文件的补丁副本
    ├── gen_listener_mocks.py   从产品接口生成两个监听者 mock 的方法
    └── gen_external_interfaces.py   生成接口清单中标有“自动生成”的表格和三份文档中的数字，并报告需要注意的事项
```

分层关系：

```
用例（test/*_test.cpp）
    │  使用 framework 提供的触发、执行和断言接口
    ▼
framework/
    │  与 DMS 源码、替身一起编译链接成一个可执行文件
    ▼
DMS 真实源码 ──调用──▶ stubs/（外部接口的替身）
```

- DMS 源码直接引用仓库中的文件，不复制。
- `stubs/` 中的头文件与被替代的头文件路径相同。编译时把 `stubs/` 的各层目录放在 include 目录的最前面，DMS 源码包含到的就是替身。
- 所有用例链接成一个可执行文件 `dms_host_test`。

CMake 中的目标：

| 目标 | 内容 |
| --- | --- |
| `dms_host_test_gtest` | 静态库，googletest |
| `dms_host_test_securec` | 静态库，源码树中的 securec（`third_party/bounds_checking_function`），与产品构建使用相同的编译选项 |
| `dms_host_test_build` | INTERFACE 目标，提供 include 目录、编译宏和编译选项 |
| `dms_product` | OBJECT 库，产品源码。DMS 目录下的源文件由构建自动收集，见第 4 节 |
| `dms_host_stubs` | OBJECT 库，`stubs/` 下的全部 `.cpp` |
| `dms_host_framework` | OBJECT 库，`framework/` 中除入口和自检用例以外的源码 |
| `dms_host_test` | 可执行文件：入口、框架自检用例和 `test/` 下的全部用例 |

## 4. 编译与运行

| 项目 | 方案 |
| --- | --- |
| 构建系统 | CMake 3.16 及以上 |
| 编译器 | 默认 `<源码根>/prebuilts/clang/ohos/linux-x86_64/llvm/bin/clang++`（本机为 15.0.4）；源码树中没有这个文件时使用主机的默认编译器。`-D DMS_HOST_TEST_CXX=<编译器>` 指定其它编译器。C 代码只有 securec，它的编译器跟随 C++ 编译器，取同一套工具链里的 C 编译器：`clang++` 旁边的 C 编译器，`g++` 旁边的 `gcc`，`c++` 旁边的 `cc`；都没有时使用主机的默认 C 编译器。也可以用 `-D DMS_HOST_TEST_CC=<编译器>` 指定 |
| C++ 标准 | C++17，与 `window_scene/screen_session_manager/BUILD.gn` 一致 |
| 测试库 | gtest 和 gmock，从 `<源码根>/third_party/googletest` 编译 |
| 产品代码用到的库 | securec 从 `<源码根>/third_party/bounds_checking_function` 编译，使用它的 `BUILD.gn` 中的编译选项，行为与设备上相同。产品代码开始使用它的新函数时，框架不需要改动 |
| 其它依赖 | python3（配置阶段生成补丁副本和监听者 mock 的方法；运行后填写文档中的生成内容）、`third_party/json` 中的 `nlohmann/json.hpp` |
| 入口 | `window_scene/test/dms_host_test/run.sh` |

**新环境上先执行的命令。** `./run.sh` 只用到源码树中的三个仓库和主机上的几个工具，不需要编译整个系统，也不需要执行 `build/prebuilts_download.sh` 下载预置工具。在新主机上，或者在新检出的源码树上，先执行：

```bash
# 1. 主机上的工具：CMake、make、python3、gcc 和 g++。以 Ubuntu、Debian 为例，其它系统安装同名的工具
sudo apt install -y build-essential cmake python3

# 2. 框架用到的三个仓库。在源码根目录执行；完整执行过 repo sync 的源码树已经有它们，可以跳过
repo sync third_party/googletest third_party/bounds_checking_function third_party/json

# 3. 编译并运行
cd foundation/window/window_manager/window_scene/test/dms_host_test
./run.sh
```

三个仓库提供 gtest 和 gmock、securec 和 `nlohmann/json.hpp`。源码树不是用 repo 管理时，把这三个仓库放到源码根目录的 `third_party/` 下也可以，它们在 `https://gitcode.com/openharmony/` 下的名字是 `third_party_googletest`、`third_party_bounds_checking_function` 和 `third_party_json`。

预置的编译器也由 `build/prebuilts_download.sh` 下载。源码树中有它时用它编译，没有时自动改用主机的 `g++` 和 `gcc`，两种编译器下用例的结果相同。`./run.sh` 开始构建时打印所用的两个编译器。

配置失败时，按报错找到缺少的部分：

| 报错中的文字 | 缺少的部分 | 处理 |
| --- | --- | --- |
| `No CMAKE_C_COMPILER could be found`、`No CMAKE_CXX_COMPILER could be found` | 主机上没有 C 或 C++ 编译器 | 第 1 步 |
| `The compiler of C++ is not at`、`The compiler of C, which compiles securec, is not at` | `DMS_HOST_TEST_CXX`、`DMS_HOST_TEST_CC` 或 `OHOS_SOURCE_ROOT` 指向的编译器不存在 | 改正这个变量 |
| `CMake was unable to find a build program corresponding to` | make | 第 1 步 |
| `googletest is not at`、`securec is not at` | 第 2 步的仓库，或者 `OHOS_SOURCE_ROOT` 不是源码根目录 | 第 2 步；或者配置时加上 `-DOHOS_SOURCE_ROOT=<源码根>` |

`run.sh` 的用法：

| 命令 | 作用 |
| --- | --- |
| `./run.sh` | 配置、编译并运行全部用例 |
| `./run.sh --report` | 在此之后检查框架与产品代码、文档是否一致：更新文档中的数字，列出需要处理的事项，见第 15 节 |
| `./run.sh -f <pattern>` | 只运行名字匹配的用例，写法与 `--gtest_filter` 相同，例如 `"ScreenSessionTest.*"` |
| `./run.sh --isolate` | 每个用例在独立的进程中运行，见第 7.4 节 |
| `./run.sh -j <n>` | 同时运行的编译器数量。默认为 4：数量越多编译越快，占用的内存也越多，主机内存充足时可以调大 |
| `./run.sh --build-dir <dir>` | 构建目录。默认取环境变量 `DMS_HOST_TEST_BUILD_DIR`，否则为 `~/.cache/dms_host_test` |
| `./run.sh --no-build` | 不编译，直接运行 |
| `./run.sh -- <gtest 选项>` | 把选项传给测试程序 |

本机的实测结果（使用 `-j 8`，测量时主机负载较高）：

- 从零开始构建并运行，`-j 8` 约 50 秒。之后 `./run.sh` 只编译有改动的文件：没有改动时约 0.3 秒，不编译也不链接；只修改了一个用例文件时约 4 秒；修改 `stubs/hilog/log.h` 这类被广泛包含的头文件后，默认的 `-j 4` 约 30 秒。
- <!-- GEN:tests:total -->695<!-- /GEN --> 个用例的运行时间不到 1 秒，其中折叠屏设备的 <!-- GEN:tests:devices -->33<!-- /GEN --> 个用例各在一个进程中运行，合计约 0.1 秒。

环境变量：

| 环境变量 | 作用 |
| --- | --- |
| `DMS_LL=DEBUG\|INFO\|WARN\|ERROR\|FATAL` | 打开产品代码的日志，默认不输出，以便只看用例结果。无法识别的级别按 WARN 处理 |
| `DMS_GV=info\|warning\|error` | gmock 的输出级别。默认是 error：不打印没有设期望的调用，违反期望的调用总是打印。调试时设为 info 可以看到 DMS 向监听者上报的全部调用 |

两个需要知道的行为：

1. 源码树中的 googletest 有一个问题：命令行里有它不认识的参数时（例如 `--gmock_verbose=info`），它不选择任何用例，并报告通过。因此入口程序 `framework/test_main.cpp` 遇到不以 `--gtest_` 或 `--gtest-` 开头的参数时输出错误并以退出码 2 结束。过滤条件没有匹配到任何用例时，同样以退出码 2 结束，避免把拼写错误当成通过。
   测试程序按照测试套的名字区分手机的用例和其它设备的用例：其它设备的用例各在一个带设备启动参数的进程中运行，见第 7.5 节。
2. CMake 选项 `-D DMS_HOST_TEST_SANITIZE=address` 或 `undefined` 打开 sanitizer。源码树自带的编译器不带主机侧的 sanitizer 运行库，打开后链接失败。sanitizer 需要与 `-D DMS_HOST_TEST_CXX=g++` 一起使用：g++ 13.3 加 AddressSanitizer 下 <!-- GEN:tests:total -->695<!-- /GEN --> 个用例通过（同一进程 <!-- GEN:tests:phone -->662<!-- /GEN --> 个，用时约 2.5 秒），没有报告内存错误。`undefined` 没有验证。

**产品源文件的收集。** 产品源文件由构建自动收集，`CMakeLists.txt` 不逐个列出 DMS 的源文件：

- `DMS_PRODUCT_SOURCE_DIRS` 列出 DMS 的目录，目前只有 `window_scene/screen_session_manager`。目录下的每个 `.cpp` 都参与编译，包括子目录中的文件。重构时在这个目录下新增、改名或移动源文件，构建文件不用改。
- 目录以外的源文件由 `DMS_PRODUCT_EXTRA_SOURCES` 列出，共 26 个，它们属于产品的其它目标，例如 `utils/` 和 `window_scene/common/`。
- 三个短列表给出不按原样编译的文件。列表中的路径相对于仓库根目录，配置时会检查这些路径和文件名是否仍然对应产品文件，不再对应时配置失败并指出是哪一项：
  1. `DMS_HOST_EXCLUDED_PRODUCT_SOURCES`：DMS 目录下不属于 DMS 的 4 个文件，即接口的 proxy，以及 lite 转发对象、它的 proxy 和 stub。用例在 DMS 所在的进程内直接调用接口，发出转发请求的窗口管理服务也不在主机侧的编译范围内，因此主机侧不需要这些文件。这一栏按文件名匹配，文件在目录内移动后仍然有效。
  2. `DMS_HOST_REPLACED_PRODUCT_SOURCES`：由主机实现代替的 5 个文件，见第 5.3 节第 (1) 类。
  3. `DMS_HOST_PATCHED_SOURCES`：使用补丁副本的文件，见第 5.3 节第 (3) 类。列表中是 5 个；另外 5 个是 `utils/include` 下的头文件，脚本自己找到它们，构建从脚本的输出得知它们对应的产品文件。

基线下，DMS 目录下有 61 个源文件，其中 57 个属于 DMS；加上目录以外的 26 个，共 83 个，其中 78 个参与编译，另外 5 个由主机实现代替；参与编译的 78 个中，76 个按原样编译，2 个编译补丁副本。`CMakeLists.txt` 在配置时输出这两个数字。

主机侧不读取产品构建中的条件，会编译 DMS 目录下的全部源文件。重构新增的源文件如果依赖主机上没有的库，需要为这个库补充替身，或者按第 5.3 节用主机实现代替这个文件。

头文件目录仍然手写在 `CMakeLists.txt` 中，即 `dms_host_test_build` 的 include 列表，其中 DMS 目录下的有 6 项。哪些目录在 include 路径中由产品构建显式指定，取决于 `#include` 的写法，不能从目录结构推出。例如 `infra/include/fold_screen` 在 include 路径中，`include/fold_screen_controller` 不在其中，产品代码对后者的头文件写成 `#include "fold_screen_controller/xxx.h"`。在已有的头文件目录中新增或移动头文件不用改构建文件；新增头文件目录时，需要把它加进这个列表。

## 5. 打桩策略

### 5.1 原则

1. DMS 源码直接引用仓库中的文件，不复制、不改写。例外只有第 5.3 节列出的三类，每一类都说明了原因和影响。
2. 外部接口用替身代替。替身只实现 DMS 用到的部分，行为由测试设置，或者记录下来供断言使用。
3. 一个产品文件在主机上无法运行时，才用主机实现代替它。被代替的产品代码没有被测试到，所以每代替一个文件都要登记到第 5.3 节。

### 5.2 替身清单

替身位于 `stubs/`，共 <!-- GEN:stubs:directories -->25<!-- /GEN --> 个目录。每个目录对应一个系统库或一组相关的头文件，目录名是来源的库名。securec 不在其中：主机侧直接编译源码树里的 `third_party/bounds_checking_function`，与使用 googletest 的方式相同，见第 4 节。

| 目录 | 替代的接口 | 在测试中的行为 |
| --- | --- | --- |
| `graphic_2d/` | RenderService 的客户端接口：`RSInterfaces`、`RSScreenCapability`、`RSScreenModeInfo`、`RSUIContext`、`RSNode`、`RSDisplayNode` 等 | `RSInterfaces` 的方法记录到 `RsStub`，返回值来自 `RsStub`。屏幕的物理尺寸、支持的刷新率模式和当前模式，以及支持的色域、HDR 格式和色彩空间由测试写入。DMS 注册给 RenderService 的回调（屏幕变化、亮度信息、刷新率变化、屏幕切换的开始和结束等）保存在 `RsStub` 中，由测试触发。任何方法的结果都可以用 `RsStub::SetResult("<方法名>", 结果)` 设为失败，用来验证 DMS 处理 RenderService 失败的分支；DMS 上次调用时传的参数用 `LastCall("<方法名>", 屏幕号)` 读取。display node 上设置的录制配置（`SetWindowRecordConfig()`）被记录下来，供窗口镜像的用例断言。其它几组用例用到的调用也记录参数，例如电源状态（`SetScreenPowerStatus()`，记录状态）、亮度（`SetScreenBacklight()`，记录亮度值）、截图（`TakeSurfaceCapture()`，记录要留出的 Surface）、隐私遮罩（`SetScreenSecurityMask()`）、跳过受保护的窗口（`SetCastScreenEnableSkipWindow()`）、虚拟屏静音（`SetVirtualScreenMuteStatus()`）和关闭 HDR 时的亮度系数（`SetHDRBrightnessFactor`）。`RsStub::Calls("<方法名>")` 返回每一次调用的记录，`CountCalls()`、`HasCall()` 和 `LastCall()` 是按次数和屏幕号查询的简便方法。RenderService 对 `GetScreenPowerStatus()`、`GetScreenBacklight()`、`GetBrightnessInfo()` 和 `GetScreenHDRStatus()` 的回答由测试写入替身。替身的 `RSUIDirector` 像设备上一样创建 `RSUIContext`，每个屏幕会话都拿得到它 |
| `ipc/`、`c_utils/` | IPC 和 c_utils 的基础类型：`refbase.h` 中的 `sptr`、`wptr`，`IRemoteObject`、`IRemoteStub`、`IRemoteProxy`、`IPCObjectStub`、`MessageParcel`、`Parcel` | 实现引用计数和 Binder 对象的基本行为，不包含跨进程通信。`sptr`、`wptr` 的规则有自检用例 |
| `samgr/` | 系统能力框架：`SystemAbility`、`IServiceRegistry`、`IPCSkeleton` | `SamgrStub` 登记系统能力，`Publish` 和注册都返回成功。`SamgrStub::StartAbilities()` 和 `StopAbilities()` 调用系统能力的 `OnStart()` 和 `OnStop()`。调用方的 pid、uid、token 和用户由测试设置 |
| `fake_queue/`、`eventhandler/`、`ffrt/` | `EventHandler`、`EventRunner`、`ffrt::queue`、`ffrt::timer` | 假队列和假时钟，见第 6 节 |
| `hilog/` | HiLog | 日志默认不输出，由 `DMS_LL` 打开 |
| `init/` | 系统参数 | 测试没有设置的参数返回默认值。设置参数会通知产品代码注册的监听者。进程启动时的设备参数来自环境变量 `DMS_HOST_TEST_PARAMETERS`，见第 7.5 节。每个进程都有启动参数 `const.product.devicetype=phone`，产品代码用它判断设备的类型 |
| `hitrace/`、`hisysevent/`、`xcollie/` | 跟踪、系统事件写入、看门狗 | 空实现 |
| `access_token/` | `AccessTokenKit`、`TokenIdKit`、`PrivacyKit` | 令牌的类型、是否属于系统应用、权限校验的结果由 `AccessTokenStub` 设置 |
| `account/`、`bundle_framework/`、`ability_runtime/`、`common_event/`、`data_share/`、`res_sched/`、`sensor/`、`power_manager/`、`multimodal_input/`、`inputmethod/` | 账号、包管理、Ability 运行时、公共事件、数据共享、资源调度、传感器、电源、多模输入、输入法的客户端接口 | 每个目录有一个 `*Stub` 类（如 `PowerStub`、`SensorStub`）。测试用它写入服务应当返回的内容和状态，并读取产品代码发起的调用。订阅类的接口保存产品代码注册的回调，由测试触发事件 |
| `wms/` | 本仓库的头文件 `wmserver/include/mock_session_manager_service.h` | DMS 调用窗口管理服务的接口由 `WmsStub` 记录，见第 5.3 节 |
| `replaced/` | DMS 的 5 个产品文件 | 主机实现，见第 5.3 节 |

所有 `*Stub` 类都在 `namespace OHOS::DmsHostTest` 中，由 `ResetStubs()`（`framework/stub_reset.h`）在每个用例开始前恢复初始状态。新增一个有状态的替身时，要同时在这里登记它的复位。

`stubs/host_compatibility.h` 由编译选项强制包含在每个编译单元之前。产品代码是按照产品使用的编译器加 LLVM 标准库写的，有的文件间接依赖 LLVM 标准库顺带声明的名字（例如 `<math.h>` 带出的 `float_t`）。这个文件统一包含所需的标准头文件，使产品源码不必修改。

### 5.3 未按原样编译的产品代码

**(1) 由主机实现代替的产品文件。** 这些文件在设备上只是对一个外部库的包装，外部库在主机上不存在。主机实现保留产品文件对外声明的函数和语义，把来自外部库的内容换成由测试填写的 `*Stub` 类。

| 产品文件 | 产品实现的作用 | 主机实现 | 没有被测试到的部分 |
| --- | --- | --- | --- |
| `window_scene/screen_session_manager/src/screen_sensor_plugin.cpp` | 用 `dlopen` 加载 `libmotion_agent.z.so`，转发传感器订阅 | 回调保存在 `MotionPluginStub` 中，测试用 `PostMotionEvent()` 触发事件 | 加载插件和查找符号的代码 |
| `window_scene/screen_session_manager/src/screen_aod_plugin.cpp` | 加载 `libaod_native.z.so`，查询和停止息屏显示 | 结果来自 `AodPluginStub` | 同上 |
| `window_scene/screen_session_manager/src/screen_edid_parse.cpp` | 把 RenderService 返回的 EDID 字节交给 `libedid_parse.z.so` 解析 | 仍然向 RenderService 查询，解析结果来自 `EdidPluginStub`。校验码的计算与产品相同 | 同上 |
| `window_scene/screen_session_manager/src/screen_scene_config.cpp` | 用 libxml2 读取 `display_manager_config.xml`，用 Skia 计算刘海的边界 | 配置内容来自 `SceneConfigStub`，刘海的边界由测试登记。合并配置值的函数与产品相同 | XML 的解析和 SVG 路径的计算。合并配置值的函数是从产品文件复制的，产品修改这些函数时需要同步修改 |
| `window_scene/screen_session_manager/infra/src/common/product_ext_wrapper.cpp` | 加载 `libdm_extension.z.so`，创建产品定制的电源管理、传感器管理等对象 | 所有符号都报告为不存在，产品代码改用自己的默认实现，与没有扩展库的设备相同 | 产品定制扩展的加载 |

**(2) 由替身代替的产品头文件。**

| 产品头文件 | 原因 | 影响 |
| --- | --- | --- |
| `wmserver/include/mock_session_manager_service.h` | 它包含了会话管理服务的全部接口，这些接口又依赖大量主机上没有的头文件 | 主机版本只保留 DMS 调用的方法，调用由 `WmsStub` 记录 |

**(3) 编译补丁副本的产品文件。** 产品代码是按产品的编译器写的，有几处产品的编译器接受而 g++ 拒绝的写法，另有两处在主机上不能按原样运行。`tools/gen_replaced.py` 在 CMake 的配置阶段把这些文件复制到构建目录并修改这几处，产品文件本身不变。前三个文件的修改不改变数值和行为，所有编译器都编译同一份副本；`setting_provider.cpp` 和 `dms_global_mutex.h` 的修改改变了主机上的执行时序；最后 5 个头文件的副本只改变 `#include` 的写法，使前一项的修改对它们生效。副本的内容没有变化时，脚本不重写文件，因此没有改动的一次运行不会重新编译包含它们的文件。

| 产品文件 | 修改 | 原因 |
| --- | --- | --- |
| `window_scene/interfaces/include/ws_common.h` | `BROKER_NOT_START = -1` 写成 `0xFFFFFFFF` | g++ 拒绝在底层类型为无符号的枚举中使用负数，数值不变 |
| `interfaces/innerkits/wm/wm_common.h` | `WindowInfoTypeOption::ALL = ~0` 写成 `0xFF`，`CompatibleStyleMode::INVALID_VALUE = -1` 写成 `0xFFFFFFFF` | 同上，数值不变 |
| `window_scene/screen_session_manager/src/zidl/screen_session_manager_stub.cpp` | `VirtualScreenOption` 初始化列表的字段改为按声明的顺序排列 | g++ 拒绝不按声明顺序的指定初始化 |
| `window_scene/screen_session_manager/src/setting_provider.cpp` | 两处用分离线程通知观察者的代码，改为向假队列投递任务 | 真实线程相对测试的执行时机不确定 |
| `utils/include/dms_global_mutex.h` | `DmUtils::safe_wait_for` 的两个重载（不带和带判断条件的）改为调用 `DmsHostTest::WaitForConditionVariable()`，它立即返回，结果与收到通知时相同（`no_timeout`）；带判断条件的重载按真实等待的规则由这个结果和判断条件得出回答。用例可以用两个入口安排一次等待，见第 6.2 节 | 主机上没有其它线程在等待期间发出通知，真实的等待要等满时限。时限最长的是 `FfrtQueueHelper::SubmitTaskAndWait()` 的 10 秒，例如 `SetScreenPowerForSpecifiedId()` 等待工作线程把电源状态交给 RenderService；PC 上切换两个屏幕的模式时等待 SceneBoard 客户端的回答，最长 500 毫秒 |
| `utils/include/` 下的 `future.h`、`timeout_future.h`、`surface_capture_future.h`、`ffrt_queue_helper.h`、`ffrt_serial_queue_helper.h` | 包含同目录的头文件时，`#include` 的引号改为尖括号 | 这 5 个头文件直接或间接包含 `dms_global_mutex.h`，并且与它在同一个目录中。`#include` 带引号时，编译器先在头文件所在的目录中查找，它们包含到的是产品的 `dms_global_mutex.h`，上一项的修改对它们不起作用，`SubmitTaskAndWait()` 中的等待仍然要等满 10 秒。改为尖括号后，编译器按头文件目录的顺序查找，首先找到生成目录中的副本。脚本自己找出 `utils/include` 中这样的头文件，产品代码新增一个这样的头文件时不需要修改脚本 |

`dms_global_mutex.h` 是头文件，列在 `DMS_HOST_PATCHED_SOURCES` 中只起一个作用：这个文件变化后重新运行脚本。生成的副本所在的目录在 include 路径中排在原来的目录之前，产品代码包含到的就是副本。脚本在配置阶段运行。`run.sh` 每次运行都执行配置，脚本因此每次都运行；不经 `run.sh`、直接用 `cmake --build` 或 `make` 构建时，列表中的 5 个文件、表中最后 5 个头文件和脚本本身有变化才会重新配置并重新运行脚本。

产品文件变化导致某个修改位置匹配不到时，脚本报错，配置失败。这时需要更新脚本中的规则；如果产品代码已经能在 g++ 下编译，就删掉对应的规则。

### 5.4 插件加载

DMS 启动时用 `dlopen` 加载四个插件：传感器、息屏显示、EDID 解析和产品扩展。加载失败后每隔 10 毫秒重试一次，最多 3 次。主机上没有这些 `.so` 文件，按原样编译会带来固定的等待。这四个插件所在的文件和产品扩展所在的文件就是第 5.3 节第 (1) 类中的 5 个文件：它们由主机实现代替，不走 `dlopen`，因此没有等待。

### 5.5 编译宏

DMS 的大量代码由编译宏控制。主机侧定义的宏以产品的构建配置为准：

```
SENSOR_ENABLE  POWER_MANAGER_ENABLE  POWERMGR_DISPLAY_MANAGER_ENABLE
DEVICE_STATUS_ENABLE  FOLD_ABILITY_ENABLE  RES_SCHED_ENABLE
WM_SCREEN_ACTIVE_MODE_ENABLE  WM_SCREEN_COLOR_GAMUT_ENABLE
WM_SCREEN_HDR_FORMAT_ENABLE  WM_SCREEN_COLOR_SPACE_ENABLE
WM_MULTI_SCREEN_ENABLE  WM_MULTI_SCREEN_CTL_ABILITY_ENABLE
WM_CAM_MODE_ABILITY_ENABLE  WM_MULTI_USR_ABILITY_ENABLE
WM_SCREENLOCK_MANAGER_ENABLED  IMF_ENABLE
```

- 前 15 个来自 `window_scene/screen_session_manager/BUILD.gn`，按 `windowmanager_aafwk.gni` 的默认值和源码树包含的部件确定。
- `IMF_ENABLE` 来自 `window_scene/common/BUILD.gn`，对 `session_permission.cpp` 生效。
- `WM_SUBSCRIBE_MOTION_ENABLE` 和 `TP_FEATURE_ENABLE` 在默认配置下不定义，主机侧也不定义。
- 产品构建新增宏时，`./run.sh --report` 的报告会列出主机侧没有定义的宏，见第 15 节。确认它在默认配置下是否启用：启用的加进 `CMakeLists.txt` 的 `DMS_PRODUCT_DEFINES`；不启用的加进 `tools/gen_external_interfaces.py` 的 `PRODUCT_DEFINES_NOT_ON_HOST`，并写进上面一行。

## 6. 异步任务与时间

### 6.1 挂接点

DMS 的 `TaskScheduler` 内部使用系统库的 `AppExecFwk::EventHandler`，`FfrtQueueHelper` 和 `FfrtQueue` 使用 FFRT 的 `ffrt::queue` 和 `ffrt::timer`。这几处都是外部接口，在主机侧由替身实现，替身都建立在 `stubs/fake_queue/fake_task_queue.h` 之上。`TaskScheduler`、`DmsTaskScheduler` 等 DMS 自己的源码保持原样。

### 6.2 假队列的行为

1. 投递：产品代码投递的任务一律进入队列，不创建线程。这相当于设备上由 RS 回调线程或 IPC 线程投递任务。
2. 同步任务：`PostSyncTask` 在调用线程立即执行并返回。
3. 执行：`RunPendingTasks()` 按登记顺序执行各个队列中已经到期的任务，执行过程中新投递的任务也会被执行，直到没有任何任务为止。
4. 嵌套投递：执行某个队列的任务期间，向同一个队列投递的不带延迟的任务立即执行，与设备上的行为一致；向其它队列投递的任务等待。
5. 延迟任务：带延迟的任务记录到期时间。`AdvanceTime(ms)` 推进假时钟使其到期，再由 `RunPendingTasks()` 执行。
6. 定时器：FFRT 的定时器登记在假时钟上，一次性定时器和重复定时器都在时钟到达时触发。
7. 移除：`RemoveTask(name)` 按名称移除尚未执行的任务。
8. 清理：每个用例结束时清空全部队列和定时器，时钟回到 0。
9. 产品代码中的等待：产品代码带时限地等待条件变量时（这些等待都经过 `DmUtils::safe_wait_for`，见第 5.3 节），等待立即结束，回答与收到通知时相同。用例可以用两个入口安排紧接着的一次等待：`WhileWaitingForAConditionVariable(action)` 让产品代码在等待期间执行 `action`，此时等待所用的锁已经释放，与真实的等待相同；`LetTheNextWaitReachItsTimeLimit()` 让这次等待的回答与超时相同。两个入口都只对一次等待有效，用例结束时清除。

规则 2 到 9 各有自检用例，见第 9.1 节。

### 6.3 时间

- 通过队列投递的延迟任务可以加速。例如 `WaitForDefaultDisplayReady` 投递了一个 10 秒后执行的任务，测试中调用 `AdvanceTime(10000)` 即可触发。
- 产品代码带时限地等待条件变量的地方都经过 `DmUtils::safe_wait_for`，在主机上由补丁副本接管，等待立即结束，见第 6.2 节规则 9。用例涉及两处：PC 上切换两个屏幕的模式时，DMS 等待 SceneBoard 客户端的回答，最长 500 毫秒；`FfrtQueueHelper::SubmitTaskAndWait()` 等待工作线程完成任务，`SetScreenPowerForSpecifiedId()` 给它的时限是 10 秒。前一种等待在用例中直接结束；后一种等待需要用例告诉 DMS 工作已经完成，见下一条。有自检用例（`FakeTaskQueueTest.WaitOfTheProductCodeWithATimeLimitEndsAtOnce`、`WhatATestDoesWhileTheProductCodeWaitsRunsWithoutTheLock`、`AWaitEndsAsAtTheTimeLimitWhenATestSaysSo`、`AWaitWithAPredicateAnswersAsTheRealOne`）。
- DMS 把工作交给另一个线程并等待结果的地方：`FfrtQueueHelper::SubmitTaskAndWait()` 把任务交给 FFRT 的工作队列，然后等待任务完成。主机上没有工作线程，任务在假队列中，要等用例调用 `RunPendingTasks()` 才执行；等待本身按上一条立即结束。用例要让工作在等待期间完成，在调用接口之前写 `WhileWaitingForAConditionVariable([] { FakeTaskScheduler::Instance().RunPendingTasks(); })`，电源的用例把它封装为 `LetAWorkerThreadRunWhileDmsWaits()`（`test/power_test.cpp`）。不这样安排时，DMS 在工作完成之前就继续执行后面的步骤，与设备上等到时限之后的做法相同。
- 折叠屏切换显示模式时，DMS 开始切换屏幕，等待设备报告切换结束，最长 2 秒（`MODE_CHANGE_TIMEOUT_MS`）。调用立即返回，这段等待不阻塞调用线程，超时由产品代码的定时器处理，用例不去触发它。用例用两种方式告诉 DMS 切换已经结束：`DmsHostTestBase::ReportScreenSwitching(false)` 触发 RenderService 的回调，`NotifyFoldToExpandCompletion(true)` 是 SceneBoard 调用的接口。折叠屏的测试基类把前一种封装为 `FinishDisplayModeChange()`。
- DMS 直接读取时钟的定时器不能加速。`ScreenStateTimer`（`screen_state_timer.cpp`）直接调用 `std::chrono::steady_clock::now()` 并等待条件变量，当前的用例不涉及，见第 11 节。折叠屏的开机电源任务中有一处 `std::this_thread::sleep_for(50 毫秒)`，折叠屏设备的用例没有因此等待：33 个用例合计约 0.1 秒。

### 6.4 真实线程模式

第一版不实现。假队列集中在 `stubs/fake_queue/` 中，对外只暴露投递、移除和执行几个操作。以后需要验证线程交互时，在这里增加“由真实线程执行”的模式，由个别用例选用，用例通过等待队列清空的接口同步。

## 7. 用例隔离

### 7.1 问题

`ScreenSessionManager` 是进程级的单例，同一个可执行文件中的所有用例共用一个实例。模块内还有不随实例变化的静态变量，例如 `g_isPcDevice`。如果每个用例都复用同一个实例，前一个用例创建的屏幕会话和注册的监听者会影响后一个用例。现有的 `dms_test_framework` 就是这样做的。

### 7.2 发现的缺陷

`utils/include/wm_single_instance.h` 中 `WM_IMPLEMENT_SINGLE_INSTANCE` 定义的 `DestroyInstance()` 把判断条件写反了：

```cpp
if (!singleton_) {          // 只有实例不存在时才进入，此时删除的是空指针
    delete singleton_;
    singleton_ = nullptr;
}
```

结果是这个函数不会销毁已经存在的实例，不能用它来重置单例。

- 影响范围：仓库中有 51 个源文件使用了这个宏，包括 `ScreenSessionManager` 和 `DisplayManagerService`。
- 现有调用位置：`dm_lite/src/screen_manager_lite.cpp` 和 `dm_lite/src/display_manager_lite.cpp` 各有一处，位于库卸载时执行的清理函数中，本意是在卸载时销毁单例。
- 处理：主机侧测试框架不使用这个函数，只记录。是否修复见第 12 节。

### 7.3 方案对比

| 方案 | 做法 | 优点 | 代价 |
| --- | --- | --- | --- |
| A. 每个用例新建实例 | 测试基类在 `SetUp()` 中构造一个新的 `ScreenSessionManager`，替换静态指针 `ScreenSessionManager::singleton_` | 用例之间的实例状态互不影响，速度快 | 模块级的静态变量和进程级的单例不会重置 |
| B. 每个用例一个进程 | `run.sh` 对每个用例启动一个进程 | 隔离最彻底，包括静态变量 | 每个用例都要重新加载程序，耗时增加 |
| C. 复用同一个实例 | 每个用例调用 `OnStart()` | 没有额外工作 | 用例之间互相影响 |

### 7.4 实现

以方案 A 为默认方式，方案 B 通过 `./run.sh --isolate` 选用。

测试基类 `DmsHostTestBase`（`framework/dms_host_test_base.h`）在每个用例中的流程：

```
SetUp()
  1. ResetStubs()：恢复每个替身的初始状态，时钟回到 0
  2. ConfigureDms()：用例设置 DMS 启动时要读取的内容
  3. StartDms()：新建 ScreenSessionManager，按设备上的方式启动，注册监听者
  4. 有内置屏幕的设备：报告内置屏幕接入（HasBuiltInScreen()）
用例体
  触发事件，执行任务，断言
TearDown()
  1. 校验两个监听者上的期望
  2. StopDms()：注销监听者，停止并销毁 DMS，清空队列
```

实现中确定的几点：

- **构造实例。** 产品类的构造函数是 protected 的，设备上由产品代码自己创建实例。测试框架通过派生类 `ScreenSessionManagerForTest` 创建实例，并替换静态指针 `singleton_`，产品代码不需要修改。
- **启动实例。** 与设备上一致：先把实例登记为系统能力，再由 `SamgrStub::StartAbilities()` 调用 `OnStart()`。
- **销毁实例。** 产品的 `OnStart()` 中有一处 `IncStrongRef(nullptr)`，给实例增加了一个引用，设备上没有任何代码释放它，因为设备上 DMS 不会停止。测试框架在 `StopDms()` 中释放这个引用。之后如果引用计数不是 1，说明用例或者产品代码还留有对 DMS 或其对象的引用，当前用例失败，实例不被销毁。
- **旧实例可以安全析构。** 在 AddressSanitizer 下，695 个用例依次新建和销毁实例，没有报告内存错误。
- **期望的校验时机。** gmock 在 mock 对象析构时校验期望。基类在 `TearDown()` 中先显式校验两个监听者上的期望，再停止 DMS，这时 DMS 还在运行。DMS 停止过程中发出的通知不会违反已经校验过的期望。
- **注销监听者。** `ScreenSessionManagerAdapter` 是进程级的单例，DMS 销毁后它仍然存在。基类在停止 DMS 之前注销用例注册的 agent，避免它被带到下一个用例。由于第 12 节第 2、3 项的两个问题，agent 对象最终仍被适配器持有，不会被销毁。基类对它调用 `Mock::AllowLeak()`，gmock 在进程退出时不再把它报告为泄漏。
- **不会重置的状态。** 模块内的静态变量和进程级的单例（例如 `ScreenSessionPublish`、`ScreenSessionManagerAdapter`）在同一个进程的用例之间保留。依赖这些状态的用例应当使用 `--isolate`，或者在用例开始时显式设置。与设备形态有关的状态属于另一种情况：它们在进程启动时确定，由测试程序为每个用例启动一个设备的进程，见第 7.5 节。
- **基类重置的两个状态。** 一个是 `g_isPcDevice`，它说明设备是否为 PC。它是模块内的静态变量，DMS 启动时根据产品配置设置它，没有代码把它改回去。PC 的用例之后，同一个进程中的下一个用例就成了 PC 上的用例，而电源和折叠等接口在 PC 上的做法不同。所以基类在创建新实例之后、启动它之前先把它恢复为 false；需要 PC 的用例由 `ConfigureDms()` 使 DMS 在启动时再把它设为 true。`SetPcStatus()` 是产品的私有成员，基类通过 `framework/dms_host_test_base.cpp` 中的 `ScreenSessionManagerForTest` 调用它，产品代码不因此修改。另一个是屏幕状态机 `ScreenStateMachine`：它是进程级的单例，`ScreenSessionManager` 的构造函数把它重新初始化，所以每个用例开始时它都处于 DMS 启动后的状态，手机上是 `SCREEN_ON`。

### 7.5 不同设备的用例

DMS 根据启动参数判断设备的形态，例如是否为折叠屏。这些判断不能由一个用例改变：

- 模块内的静态变量在第一次使用时读取启动参数，之后不再读取，例如 `g_isPcDevice`。
- 折叠屏的类型在一个进程中被读取一次，之后沿用这个结果（`FoldScreenStateInternel` 中的各个判断）。
- 进程级的单例保存与设备形态有关的状态，例如折叠屏策略 `FoldScreenBasePolicy::GetInstance()`。折叠屏的电源初始化中还有一个只执行一次的 `std::once_flag`。

因此一个进程是一种设备，手机的用例和某种设备的用例不能在同一个进程中运行。测试程序 `framework/test_main.cpp` 按下面的方式处理：

1. 设备登记在 `framework/device.cpp` 的设备表中，每项有设备的名字、这种设备的测试套的名字中含有的一段文字，以及启动参数。目前只有折叠屏一项：名字是 `fold`，测试套的名字含有 `OnFoldDevice`，启动参数是 `const.window.foldscreen.type=1,1,3,0` 和 `const.display.foldscreen.crease_region=0,1064,2496,171`，即只有一个 display 的折叠屏。
2. 测试程序列出被选中的用例。测试套的名字含有那一段文字的用例属于这种设备，其余的用例在当前进程中运行。
3. 属于设备的每个用例各启动一个进程，命令行带 `--gtest_filter=测试套.用例`，环境变量 `DMS_HOST_TEST_PARAMETERS` 带设备的启动参数。参数替身（`stubs/init/parameters.cpp`）在进程启动时读取这个环境变量，之后回答其中的参数；`ResetHostTestParameters()` 不清除它们。有自检用例 `BootParametersOnFoldDeviceTest.AnswersTheBootParametersOfTheDevice`。
4. 输出中每种设备是一组：开始的一行是 `[----------] N tests of the device "fold" run in a process of the device.`，然后是用例自己的行，结束的一行是 `[  PASSED  ] N tests of the device "fold".`。启动一个进程不到 10 毫秒。

一个设备的用例各用一个进程，而不是共用一个，原因是上面的第三点：折叠屏策略是进程级的单例，上一个用例留下的状态会带到下一个用例。

| 运行方式 | 行为 |
| --- | --- |
| `--gtest_list_tests` | 列出全部用例，不启动设备的进程 |
| 过滤条件只选中手机的用例 | 与没有设备的用例时相同 |
| 过滤条件选中设备的用例 | 设备的用例各在一个进程中运行，其余的在当前进程中运行 |
| 过滤条件没有选中用例 | 退出码 2 |

新增一种设备时，在表中加一项，它的测试套的名字要含有表中的那一段文字。测试套的名字决定用例在哪个进程中运行，因此手机的测试套不要取含有这一段文字的名字。

## 8. 如何新增用例

本节给出写法的约定。从编写过程的角度讲解，并以 `SetScreenActiveMode()` 为例给出一组完整的用例，见第 14.8 节。

### 8.1 写法

在 `test/` 下增加一个 `*_test.cpp`，构建时自动收集。下面是一个完整的例子：

```cpp
#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "dms_host_test_base.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using OHOS::DmsHostTest::DmsHostTestBase;

class ScreenSessionTest : public DmsHostTestBase {
protected:
    // 这组用例需要 DMS 启动时还没有屏幕，因此设备没有内置屏幕。
    bool HasBuiltInScreen() override
    {
        return false;
    }
};

/**
 * @tc.name: ReportsConnectToSceneBoard
 * @tc.desc: DMS reports the connection of a screen to the SceneBoard once
 * @tc.type: FUNC
 */
HWTEST_F(ScreenSessionTest, ReportsConnectToSceneBoard, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnScreenConnectionChanged(_, ScreenEvent::CONNECTED)).Times(1);

    ConnectScreen(0);
}
} // namespace OHOS::Rosen
```

约定：

- 测试类继承 `OHOS::DmsHostTest::DmsHostTestBase`，测试代码放在 `namespace OHOS::Rosen` 中，与产品的类型在同一个命名空间。
- 调用 DMS 只用 `Dms()`，它返回接口 `IScreenSessionManager` 的引用，接口上的方法按原名调用。不要在用例中包含产品的头文件，不要使用 `ScreenSessionManager` 这个具体类，也不要调用只在具体类上才有的进程内访问方法，例如 `GetScreenSession()` 和 `GetAllScreenIds()`。检查一块屏幕有没有 display，用 `GetDisplayInfoByScreen(screenId)` 或 `GetAllDisplayIds()`。
- 断言只写从外部能看到的结果：接口方法的返回值，发给 `SceneBoardClient()` 和 `DisplayAgent()` 的报告，DMS 发给其它服务的调用（通过替身查询），以及之后调用接口方法得到的回答。不要断言 DMS 内部由哪个类或函数处理、私有成员的值和内部函数的调用顺序。重构会改变这些内容，而用例的用途是在重构之后继续使用。
- 对 DMS 的报告设期望时，使用 `EXPECT_CALL(SceneBoardClient(), ...)` 或 `EXPECT_CALL(DisplayAgent(), ...)`。两个监听者上的全部方法都是 gmock 方法，见 `framework/dms_listener_mocks.h`；方法由 `tools/gen_listener_mocks.py` 在配置时从产品接口生成，产品给接口新增方法后可以直接设期望。
- 用 `ConnectScreen()`、`DisconnectScreen()` 触发屏幕的接入和断开，方法返回时 DMS 投递的任务已经执行完。用其它方式触发事件后，调用 `RunPendingTasks()` 执行 DMS 投递的任务。用 `AdvanceTime(ms)` 推进时间。不在用例中使用 sleep。
- 需要以另一个调用方的身份调用 DMS 时，在用例体内定义一个 `CallerScope` 对象（`framework/caller_identity.h`）。它存在期间，调用方是一个非系统应用（`CallerKind::NON_SYSTEM_APP`）、一个系统服务（`CallerKind::NATIVE_PROCESS`）调试连接的守护进程 hdcd（`CallerKind::HDCD`，即 `hdc shell` 中运行的进程）或者另一个用户的系统应用（`CallerKind::SYSTEM_APP_OF_ANOTHER_USER`），它析构时恢复默认调用方。第二个参数是调用方持有的权限，例如 `CallerScope(CallerKind::NON_SYSTEM_APP, { "ohos.permission.CAPTURE_SCREEN" })`；用 `TokenId()` 得到这个调用方的令牌。不要把它放进测试类的成员：基类在 `TearDown()` 中以默认调用方的身份停止 DMS，而测试类的成员在 `TearDown()` 之后才析构，那时 DMS 注销监听者会因为调用方的身份不符而失败。
- 让 RenderService 的某个调用失败：`RsStub::Instance().SetResult("<RSInterfaces 的方法名>", 结果)`，例如 `SetResult("SetScreenColorGamut", StatusCode::SCREEN_NOT_FOUND)`。此后 RenderService 对这个方法的每次调用都返回这个结果，下一个用例开始前由 `ResetStubs()` 恢复。
- 读取 DMS 发给 RenderService 的调用：`RsStub::Instance().HasCall("<方法名>", 屏幕号)` 判断是否调用过，`CountCalls("<方法名>")` 返回次数，`Calls("<方法名>")` 返回每一次调用的记录（`RsStub::Call`，含 `screenId`、`arg0`、`arg1`、`ids`、`text`），`LastCall("<方法名>", 屏幕号)` 返回最近一次。DMS 发给窗口管理服务的调用用 `WmsStub::Instance().Calls("<方法名>")` 读取，每项是一段文本。
- 产品代码在一个请求中等待另一个线程时（见第 6.3 节），用例在调用接口之前安排等待期间的事：`WhileWaitingForAConditionVariable(action)` 让产品代码在下一次等待期间执行 `action`，`LetTheNextWaitReachItsTimeLimit()` 让下一次等待按超时结束。两者声明在 `stubs/fake_queue/fake_task_queue.h` 中，都只对一次等待有效。让假队列中的任务在等待期间执行，写 `WhileWaitingForAConditionVariable([] { FakeTaskScheduler::Instance().RunPendingTasks(); })`。
- 一个请求从外部看不到结果时（例如 SceneBoard 报告的一个状态在手机上没有被使用），用例比较请求前后从外部能看到的状态：display 信息、DMS 发给 RenderService 的调用次数、两个监听者收到的报告次数，断言前后相同。
- 用例让一个客户端向 DMS 登记死亡通知（`RegisterClientDeathListener()`）后，要在用例结束前调用该客户端对象的 `NotifyRemoteDied()`，表示客户端结束。DMS 在得知客户端结束之前一直保存它的对象；不报告结束时，这个对象在用例结束后仍然存在，AddressSanitizer 在进程退出时把它报告为泄漏。
- 对一个报告既要有严格的期望，又要允许 DMS 发出这个方法的其它报告时，先声明匹配任何参数的期望，再声明严格的期望，例如先写 `EXPECT_CALL(DisplayAgent(), OnScreenChange(_, _)).Times(AnyNumber())`，再写 `EXPECT_CALL(DisplayAgent(), OnScreenChange(IsInfoOf(1), ScreenChangeEvent::CHANGE_MODE)).Times(1)`。gmock 先尝试后声明的期望；一个方法没有任何期望匹配时，这个调用算作意外调用，用例失败。
- 需要虚拟屏时，继承 `VirtualScreenTestBase`（`framework/virtual_screen_fixture.h`）：调用方持有截屏权限 `ohos.permission.CAPTURE_SCREEN`，`CreateVirtualScreen()` 创建一块虚拟屏并回答 DMS 给它的编号。`MirroredVirtualScreenTestBase` 在此之上让内置屏幕显示在一块虚拟屏上。
- 折叠屏设备的用例继承 `FoldDeviceTestBase` 或 `OpenFoldDeviceTestBase`（`framework/fold_device_fixture.h`），测试套的名字必须含有 `OnFoldDevice`，原因见第 7.5 节；放错了进程时，基类调用的 `RequireDevice()` 使用例失败。用 `ReportHall()` 和 `ReportAngle()` 报告传感器的数据，用 `HoldOpen()`、`HalfFold()`、`Fold()` 把设备放到一个姿态，用 `FinishDisplayModeChange()` 告诉 DMS 屏幕的切换已经结束。`OpenFoldDeviceTestBase` 另外提供 `HoldOpenAndSettle()` 和 `FoldAndSettle()`。
- 用例中不要保存指向 DMS 或其对象的 `sptr` 到用例结束之后，否则 `StopDms()` 中的检查会失败。
- 实际行为与预期不一致时，不要直接把当前行为写进断言。先记录为疑似问题（第 12 节），确认后再决定是修改产品代码还是调整用例。

### 8.2 用例开始时的环境

基类的 `SetUp()` 完成后，用例看到的是一台已经开机的手机：

| 项目 | 默认状态 |
| --- | --- |
| DMS | 已经启动（`OnStart()` 已执行），并登记为系统能力 |
| SceneBoard 客户端 | `SceneBoardClient()` 返回的 mock 已经通过 `SetClient()` 注册到 DMS |
| display manager 的 agent | `DisplayAgent()` 返回的 mock 已经注册到 DMS。除 display 属性变化（`DISPLAY_ATTRIBUTE_CHANGED_LISTENER`）以外的各种事件都会报告给它，原因见第 12 节第 3 项 |
| 屏幕 | 内置屏幕已接入，屏幕号为 0；`GetAllDisplayIds()` 返回 `{0}`，`GetDisplayInfoByScreen(0)` 不为空 |
| 屏幕参数 | 分辨率 1316x2832，支持的刷新率为 120、90、72、60、45、40、36、30，当前为 60 Hz |
| 设备形态 | 不是 PC（`IsPcDevice()` 为 false），不是折叠屏（`GetFoldStatus()` 和 `GetFoldDisplayMode()` 都是 `UNKNOWN`） |
| 调用方 | 当前用户（100）下的一个系统应用，即 SceneBoard 的身份 |
| 时间和任务 | 假时钟为 0，没有等待执行的任务 |
| 电源状态 | 屏幕状态机处于 DMS 启动后的状态，手机上是 `SCREEN_ON`（屏幕亮着）；`GetDisplayState()` 回答 `UNKNOWN`，`GetScreenPower()` 回答 RenderService 的初始状态 `POWER_ON`。见第 7.4 节 |
| 启动参数 | `const.product.devicetype=phone`，见第 5.2 节 |

改变默认环境的方法：

| 需求 | 做法 |
| --- | --- |
| 没有内置屏幕的设备（例如电视盒） | 在测试类中改写 `HasBuiltInScreen()` 返回 false，用例中用 `ConnectScreen()` 接入屏幕 |
| 另一块屏幕或另一种屏幕参数 | 在 `ConfigureDms()` 中调用 `DescribeScreen(screenId, description)` |
| 产品配置（设备形态、默认分辨率等） | 在 `ConfigureDms()` 中设置 `SceneConfigStub`，例如 `SetString("externalScreenDefaultMode", "none")` 使设备成为 PC |
| 系统参数、设置项、电源状态 | 在 `ConfigureDms()` 中使用 `SetHostTestParameter()`、`DataShareStub`、`PowerStub` 等 |
| 另一个调用方 | 在用例体内定义 `CallerScope` 对象，见第 8.1 节。需要这三种之外的身份时，调用 `IPCSkeleton::SetCallingIdentityInfo()`，并用 `AccessTokenStub::AddToken()` 描述这个调用方的令牌 |
| PC | 在 `ConfigureDms()` 中调用 `SceneConfigStub::Instance().SetString("externalScreenDefaultMode", "none")`。DMS 启动时据此把自己当作 PC，`IsPcDevice()` 返回 true。PC 上第二块屏幕接入后显示自己的内容，手机上它是内置屏幕的镜像 |
| 虚拟屏 | 继承 `VirtualScreenTestBase` 或 `MirroredVirtualScreenTestBase`，见第 8.1 节 |
| 折叠屏设备 | 继承 `FoldDeviceTestBase`，见第 7.5 节。用例开始时设备已经开机：内置屏幕（屏幕 0）和折叠屏的屏幕（屏幕 5）都已接入，折叠状态和显示模式都是 `UNKNOWN`，`IsFoldable()` 返回 true |
| RenderService 失败 | `RsStub::Instance().SetResult("<方法名>", 结果)`，见第 8.1 节 |
| DMS 启动过程中的行为 | 改写 `SetUp()`：先设好期望，再调用 `DmsHostTestBase::SetUp()`，写法见 `test/dms_startup_test.cpp` 中的 `DmsBootTest` |
| 让 DMS 在等待期间执行一段代码，或者让等待按超时结束 | `WhileWaitingForAConditionVariable(...)`、`LetTheNextWaitReachItsTimeLimit()`，见第 6.2 节 |

### 8.3 调试

- 看产品代码的日志：`DMS_LL=INFO ./run.sh --no-build -f <pattern>`。
- 看每个用例各自输出了哪些日志：设置 `DMS_LL=INFO` 运行，产品日志和用例结果一起输出，每个用例的日志位于它的 `[ RUN ]` 和 `[ OK ]` 两行之间。把输出存入文件后，可以用下面的命令取出一个用例的部分，即从它的 `[ RUN ]` 行到下一个用例开始之前：

  ```bash
  DMS_LL=INFO ./run.sh --no-build > run.log 2>&1
  awk '/^\[ RUN/ {on = ($NF == "<用例的全名>")} on' run.log
  ```

  框架自检用例（`FakeSptrTest`、`FakeTaskQueueTest`、`BootParametersOnFoldDeviceTest`）不产生产品日志；DMS 的用例中，大部分日志来自每个用例开始时的 DMS 启动过程。
- 看 DMS 向监听者上报了什么：`DMS_GV=info ./run.sh --no-build -f <pattern>`。
- 一个用例单独运行时通过、与其它用例一起运行时失败：使用 `--isolate` 确认是否与不会重置的状态有关，见第 7.4 节。
- 打开日志后会出现一些 ERROR，其中下面这些是预期内的，不代表用例的环境有问题：
  - `RSNode is null`：产品代码在构造 `ScreenSession` 时，先设置 display node 的上下文，之后才创建 display node。
  - `GetUserDisplayNodeMap: … not found`：屏幕接入之前，还没有属于当前用户的 display node。
  - `ConfigureCastParams: not find cast bundleName in config xml`：默认的产品配置中没有投屏应用的包名。
  - `The rsTransHandler is null`：替身不提供事务处理器，见第 11 节。
  - `ScreenSessionPublish has been initialized`：进程级的单例在同一进程的第二及以后的用例中已经初始化过，见第 7.4 节。

## 9. 当前的用例

### 9.1 框架自检用例

替身本身也需要验证。`framework/framework_self_test.cpp` 中有 <!-- GEN:tests:self -->17<!-- /GEN --> 个用例：

| 测试套 | 用例 | 验证内容 |
| --- | --- | --- |
| `FakeSptrTest` | `LastStrongReferenceDeletesTheObject` | 最后一个强引用释放时对象被销毁 |
| | `MoveLeavesTheSourceEmpty` | 移动后原来的 `sptr` 为空 |
| | `WeakReferenceDoesNotKeepTheObjectAlive` | 弱引用不延长对象的生命周期 |
| `FakeTaskQueueTest` | `DelayedTaskRunsWhenTheClockReachesItsTime` | 延迟任务在时钟到期后执行 |
| | `SyncTaskRunsAtOnceOnTheCallingThread` | 同步任务在调用线程立即执行，执行期间向本队列投递的任务立即执行，向其它队列投递的任务等待 |
| | `DueTasksRunInRegistrationOrderAcrossQueues` | 多个队列中到期的任务按登记顺序执行 |
| | `TaskOfTheRunningQueuePostedWithoutDelayRunsAtOnce` | 向正在执行的队列投递的不带延迟的任务立即执行 |
| | `TaskOfAnotherQueuePostedWhileATaskRunsWaits` | 向其它队列投递的任务等待 |
| | `RepeatingTimerFiresAfterEveryPeriod` | 重复定时器每个周期触发一次 |
| | `CancelledTimerDoesNotFire` | 取消的定时器不再触发 |
| | `RemoveTaskRemovesTheWaitingTasksOfTheName` | 按名称移除等待中的任务 |
| | `WaitOfTheProductCodeWithATimeLimitEndsAtOnce` | 产品代码中带超时的条件变量等待（`DmUtils::safe_wait_for`）立即返回，结果与收到通知时相同，锁仍在调用方手中，见第 5.3 节 |
| | `WhatATestDoesWhileTheProductCodeWaitsRunsWithoutTheLock` | 用例用 `WhileWaitingForAConditionVariable()` 安排的动作在产品代码的下一次等待期间执行，执行时等待所用的锁已经释放，等待结束后锁回到产品代码手中。这个安排只对一次等待有效 |
| | `AWaitEndsAsAtTheTimeLimitWhenATestSaysSo` | 用例用 `LetTheNextWaitReachItsTimeLimit()` 安排后，产品代码的下一次等待立即结束，结果与超时相同（`timeout`），锁仍在调用方手中。这个安排只对一次等待有效 |
| | `AWaitWithAPredicateAnswersAsTheRealOne` | 带判断条件的 `safe_wait_for` 在主机上按真实等待的规则回答：等待期间判断条件成立时回答 true；按超时结束并且判断条件不成立时回答 false；按超时结束，但判断条件在等待期间成立时回答 true |
| | `ResetGivesTheNextTestACleanScheduler` | 复位后调度器回到初始状态 |
| `BootParametersOnFoldDeviceTest` | `AnswersTheBootParametersOfTheDevice` | 设备的进程启动后，参数替身回答设备的启动参数；用例设置的参数优先于设备的启动参数，复位后又是设备的启动参数。这个用例在折叠屏设备的进程中运行，见第 7.5 节 |

### 9.2 DMS 的用例

DMS 的用例共 <!-- GEN:tests:dms -->678<!-- /GEN --> 个，都只通过接口 `IScreenSessionManager` 和两个监听者与 DMS 交互，见第 13.4 节。接口清单第 4 节的 <!-- GEN:interface:declarations -->207<!-- /GEN --> 条声明（<!-- GEN:interface:names -->197<!-- /GEN --> 个方法名）中 <!-- GEN:interface:tested -->204<!-- /GEN --> 条已经被用例调用；<!-- GEN:interface:untested-clause -->3 条声明还没有用例：`GetSecondaryDisplayAvailable()`、`StartSecondaryDisplay()` 和 `StopSecondaryDisplay()`，见第 9.2 节的“镜像与扩展”<!-- /GEN -->。这些声明共分为 <!-- GEN:interface:groups -->16<!-- /GEN --> 组，下表列出每组的用例数。本节按组说明：先是最初写的几组，再按接口清单的顺序说明后来补齐的各组。每组的开头写用例所在的文件和数量，表中一行为一条或者几条相关的声明；表后写这一组中还没有用例的分支。

<!-- GEN:tests:sections -->
| 接口清单的分组 | 本节中的说明 | 用例数 |
| --- | --- | --- |
| 第 4.1 节 显示信息查询 | 显示的信息、显示信息的其余查询 | 11 + 30 = 41 |
| 第 4.2 节 屏幕信息查询与参数设置 | 屏幕的接入和断开、屏幕的信息和屏幕参数 | 8 + 84 = 92 |
| 第 4.3 节 截图与录制 | 截图与录制 | 34 |
| 第 4.4 节 显示钩子 | 显示钩子 | 14 |
| 第 4.5 节 色彩与像素格式 | 色彩与像素格式 | 62 |
| 第 4.6 节 旋转与旋转锁 | 旋转与旋转锁 | 8 |
| 第 4.7 节 电源、状态与亮度 | 电源、状态与亮度 | 67 |
| 第 4.8 节 折叠 | 折叠 | 53 |
| 第 4.9 节 虚拟屏 | 虚拟屏 | 94 |
| 第 4.10 节 镜像与扩展 | 镜像与扩展 | 77 |
| 第 4.11 节 隐私与窗口状态 | 隐私与窗口状态 | 31 |
| 第 4.12 节 冻结 | 冻结 | 10 |
| 第 4.13 节 SceneBoard 向 DMS 上报状态 | SceneBoard 向 DMS 上报状态 | 45 |
| 第 4.14 节 屏幕属性查询 | 屏幕属性查询 | 20 |
| 第 4.15 节 登记监听者与切换用户 | 登记监听者与切换用户 | 23 |
| 第 4.16 节 信息导出 | 信息导出 | 7 |
<!-- /GEN -->

屏幕的接入和断开，<!-- GEN:tests:of:screen-session -->共 8 个，位于 `test/dms_startup_test.cpp`（2 个）和 `test/screen_session_test.cpp`（6 个）<!-- /GEN -->。这批用例最初用来验证替身是否够用：

| 用例 | 验证内容 | 代码依据 |
| --- | --- | --- |
| `DmsStartupTest.HasBuiltInScreenWhenStarted` | 用例开始时 DMS 已经有内置屏幕的 display（`GetDisplayInfoByScreen(0)` 不为空，是 display 0），display 列表是 `{0}`；设备不是 PC，不是折叠屏 | `Init()` |
| `DmsBootTest.ReportsBuiltInScreenWhileStarting` | DMS 启动过程中把内置屏幕报告给 SceneBoard 和 display manager 的客户端各一次 | `ScreenConnectionChanged()`、`NotifyScreenModeChange()` |
| `ScreenSessionTest.CreatesScreenSessionOnConnect` | 屏幕接入后 DMS 对这块屏幕给出了 display 信息（`GetDisplayInfoByScreen(0)` 不为空），display 列表是 `{0}` | `GetOrCreateScreenSession()` |
| `ScreenSessionTest.ReportsConnectToSceneBoard` | 屏幕接入后 `OnScreenConnectionChanged(…, CONNECTED)` 被调用一次 | `ScreenConnectionChanged()` |
| `ScreenSessionTest.KeepsScreenSessionOnRepeatedConnect` | 同一块屏幕再次报告接入后，DMS 没有新建 display：仍然只有 display 0，这块屏幕的 display 信息不为空 | `GetOrCreateScreenSession()` |
| `ScreenSessionTest.ReportsScreenToClientsOnConnect` | 屏幕接入后 agent 收到一次 `NotifyScreenModeChange`，带有一块屏幕的信息 | `NotifyScreenModeChange()` |
| `ScreenSessionTest.RemovesScreenSessionOnDisconnect` | 屏幕断开后 DMS 不再对这块屏幕给出 display 信息（`GetDisplayInfoByScreen(0)` 为空），display 列表为空 | `HandleDisconnectEventDefault()`、`HandleMapWhenScreenDisconnect()` |
| `ScreenSessionTest.ReportsDisconnectToSceneBoard` | 屏幕断开后 `OnScreenConnectionChanged(…, DISCONNECTED)` 被调用一次 | `HandleDisconnectEventInner()` |

`ScreenSessionTest` 的设备没有内置屏幕，用例自己接入屏幕，以便断言接入前的状态。`DmsBootTest` 验证的是 DMS 启动过程中的行为。

显示的信息，<!-- GEN:tests:of:display-info -->共 11 个，位于 `test/display_info_test.cpp`<!-- /GEN -->。查询接口有四个：默认 display、按 display 号查询（`isGetActualInfo` 为 true 时查询实际信息）、按屏幕号查询和 display 列表。显示 hook（`UpdateDisplayHookInfo()`）是客户端让 DMS 对它回答不同于实际值的接口，用例通过它区分这几个查询接口：

| 用例 | 验证内容 | 代码依据 |
| --- | --- | --- |
| `DisplayInfoTest.AnswersBuiltInDisplayAsDefault` | 默认 display 是 display 0，属于屏幕 0；DMS 只有这一个 display | `GetDefaultDisplayInfo()` |
| `DisplayInfoTest.AnswersParametersOfActiveScreenMode` | display 信息中的宽、高和刷新率是 RenderService 报告的当前模式的值；支持的刷新率是各模式的刷新率，每个一次，从低到高排列 | `ScreenSession::ConvertToDisplayInfo()`、`SetSupportedRefreshRate()` |
| `DisplayInfoTest.AnswersTheSameDisplayByIdAndByScreen` | 按 display 号查询、按屏幕号查询和查询默认 display，得到的是同一个 display | `GetDisplayInfoById()`、`GetDisplayInfoByScreen()` |
| `DisplayInfoTest.AnswersNothingForUnknownDisplay` | 查询不存在的 display 号时返回空，`isGetActualInfo` 为 true 和 false 时相同 | `GetDisplayInfoById()` |
| `DisplayInfoTest.AnswersNothingForUnknownScreen` | 查询没有 display 的屏幕号时返回空 | `GetDisplayInfoByScreen()` |
| `DisplayInfoTest.AnswersDisplayHookOfCaller` | 调用方为 display 0 设置显示 hook 后，它按 display 号查询和查询默认 display 时得到 hook 中的宽、高和密度；用 `isGetActualInfo` 查询或按屏幕号查询时得到的仍是实际值 | `UpdateDisplayHookInfo()`、`HookDisplayInfoByUid()` |
| `DisplayInfoTest.AnswersDisplayHookOfEveryDisplay` | 没有指定 display 号的显示 hook 对所有 display 生效 | `FindHookInfoByDisplay()` |
| `DisplayInfoTest.DoesNotAnswerDisplayHookOfAnotherClient` | 显示 hook 只对设置它的调用方生效，其它调用方得到实际值 | `HookDisplayInfoByUid()` |
| `DisplayInfoTest.StopsAnsweringDisplayHookWhenClientEndsIt` | 调用方取消显示 hook 后，它得到的又是实际值 | `UpdateDisplayHookInfo()` |
| `DisplayInfoOfDescribedScreenTest.AnswersParametersOfTheScreenThatRenderServiceReports` | 换一块屏幕参数后，display 信息随之变化；多个模式具有相同的刷新率时，这个刷新率只回答一次 | `ScreenSession::ConvertToDisplayInfo()`、`SetSupportedRefreshRate()` |
| `DisplayInfoWithoutScreenTest.AnswersNoDisplayWithoutScreen` | 没有屏幕时各个查询都返回空；屏幕接入后，它的 display 成为默认 display | `GetDefaultDisplayIdByUserId()`、`GetAllDisplayIdsInner()` |

`DisplayInfoWithoutScreenTest` 的设备同样没有内置屏幕。

这批用例中发现的一个行为：支持的刷新率不是按 RenderService 报告的模式的顺序返回的。`SetSupportedRefreshRate()` 把各模式的刷新率放进 `std::set`，因此返回的顺序是从低到高，并且没有重复。用例按这个行为断言。

验证这批用例能发现回归：在产品代码中临时植入两处错误，一处让显示 hook 不生效，一处让支持的刷新率按模式的顺序返回并保留重复。每处错误都使对应的两个用例失败，其余用例不受影响。验证后产品代码已恢复原样。

屏幕的信息和屏幕参数，<!-- GEN:tests:of:screen-info -->共 84 个，位于 `test/screen_info_test.cpp`（30 个）、`test/screen_parameter_test.cpp`（45 个）和 `test/device_screen_test.cpp`（9 个）<!-- /GEN -->。这批用例对应接口清单第 4.2 节“屏幕信息查询与参数设置”，该组的 23 条声明（22 个方法名）都已经被用例调用。下表按接口汇总，用例一栏写的是测试类和用例名。

屏幕的信息，位于 `test/screen_info_test.cpp`：

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `GetScreenInfoById()` | `ScreenInfoTest`：`AnswersActiveModeOfScreen`、`AnswersNothingForUnknownScreen`、`AnswersNothingToNonSystemCaller` | 查询内置屏幕的信息时，返回的信息不为空，屏幕号是 0，当前模式的编号是 RenderService 报告的当前模式（默认屏幕是 3，即 60 Hz）。查询没有接入的屏幕时返回空。非系统应用调用时返回空 | `GetScreenInfoById()`、`InitAbstractScreenModesInfo()`、`ScreenSession::FillScreenInfo()` |
| `GetScreenGroupInfoById()` | `ScreenInfoTest`：`AnswersNoScreenGroupOnADeviceWithOneScreen`；`ScreenInfoOfTwoScreensTest`：`AnswersTheScreensOfAGroup`、`AnswersNoScreenGroupForAScreenOfAGroup`、`AnswersNoScreenGroupToNonSystemCaller` | 只有一块屏幕时没有屏幕组，返回空。`MakeExpand()` 把两块屏幕组合之后，用屏幕组的编号查询，返回的组以这两块屏幕为成员。用组内屏幕的编号查询返回空。非系统应用调用时返回空 | `GetScreenGroupInfoById()`、`AddToGroupLocked()` |
| `GetAllScreenInfos()` | `ScreenInfoTest`：`AnswersNoScreenToNonSystemCaller`；`ScreenInfoOfTwoScreensTest`：`AnswersEveryConnectedScreen`；`ScreenInfoWithoutScreenTest`：`AnswersNoScreenWhenNoneIsConnected` | 返回 `DM_OK`，结果是每块已接入屏幕的信息，接入两块屏幕时有两项。没有屏幕时结果为空，仍然返回 `DM_OK`。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP`，结果为空 | `GetAllScreenInfos()` |
| `GetPhysicalScreenIds()` | `ScreenInfoTest`：`AnswersNoRealScreenToNonSystemCaller`；`ScreenInfoOfTwoScreensTest`：`AnswersEveryRealScreen`；`ScreenInfoWithoutScreenTest`：`AnswersNoRealScreenWhenNoneIsConnected` | 返回 `DM_OK`，结果是每块真实屏幕（不是虚拟屏）的屏幕号。没有屏幕时结果为空。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP`，结果为空 | `GetPhysicalScreenIds()` |
| `GetInternalScreenId()` | `ScreenInfoTest`：`AnswersTheBuiltInScreenAsInternalScreen`；`ScreenInfoWithoutScreenTest`：`AnswersNoInternalScreenWhenNoneIsConnected` | 返回内置屏幕的屏幕号 0。设备没有内置屏幕时返回 `SCREEN_ID_INVALID` | `GetInternalScreenId()` |
| `GetScreenCombination()` | `ScreenInfoTest`：`AnswersTheBuiltInScreenAsTheMainScreen`、`AnswersAnAloneScreenForUnknownScreen` | 内置屏幕在屏幕组合中的角色是主屏（`SCREEN_MAIN`）。屏幕不存在时返回 `SCREEN_ALONE` | `GetScreenCombination()` |
| `GetIsRealScreen()` | `ScreenInfoTest`：`AnswersTheBuiltInScreenAsReal`、`AnswersAnUnknownScreenAsNotReal`、`AnswersNotRealToNonSystemCaller`；`ScreenInfoOfTwoScreensTest`：`AnswersTheSecondScreenAsReal` | 内置屏幕和之后接入的屏幕都是真实屏幕。屏幕不存在时返回 false。非系统应用调用时返回 false | `GetIsRealScreen()` |
| `GetScreenCapability()` | `ScreenInfoTest`：`AnswersWhatRenderServiceReportsOfTheScreen`、`AnswersErrorForCapabilityOfInvalidScreenId`、`AnswersErrorForCapabilityOfUnknownScreen` | 返回 `DM_OK`，能力中的物理宽高与 RenderService 报告的一致。屏幕号是 `SCREEN_ID_INVALID` 或者屏幕不存在时返回 `DM_ERROR_INVALID_PARAM` | `GetScreenCapability()` |
| `SetScreenActiveMode()` | `ScreenActiveModeTest`：`SetsActiveModeOfBuiltInScreen`、`ReportsChangedActiveModeToListeners`、`AnswersErrorForUnknownScreen`、`AnswersErrorForInvalidScreenId`、`AnswersErrorToNonSystemCaller`、`KeepsActiveModeWhenRenderServiceFails` | 设置内置屏幕的当前模式后返回 `DM_OK`，DMS 向 RenderService 发出针对屏幕 0 的设置请求，之后查询到的当前模式是新设置的模式。DMS 向 SceneBoard 客户端上报一次 `OnPropertyChanged(…, CHANGE_MODE)`，向 agent 上报一次 `OnScreenChange(…, CHANGE_MODE)` 和一次 `NotifyScreenModeChange`。对没有接入的屏幕或者 `SCREEN_ID_INVALID` 返回 `DM_ERROR_NULLPTR`，不向 RenderService 发出请求。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP`。RenderService 设置失败时返回 `DM_ERROR_RENDER_SERVICE_FAILED`，之后查询到的当前模式不变 | `SetScreenActiveMode()`、`UpdateSessionByActiveModeChange()`、`CheckAndNotifyChangeMode()`、`NotifyScreenModeChange()` |

设置当前模式之后，DMS 把发给 display manager 客户端的两类报告（`OnScreenChange` 和 `NotifyScreenModeChange`）投递到队列中，发给 SceneBoard 客户端的 `OnPropertyChanged` 则在设置的调用返回之前同步发出。因此用例在设置之后调用 `RunPendingTasks()`，见第 6 节。下面屏幕参数的用例同样在设置之后调用 `RunPendingTasks()`。

屏幕参数，位于 `test/screen_parameter_test.cpp`。设置参数的效果大多通过 display 信息（`GetDisplayInfoById()`）来检查，例如宽、高、密度和方向：

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `SetResolution()` | `ScreenResolutionTest`：`ChangesSizeAndDensityOfDisplay`、`WritesResolutionToSystemParameters`、`AnswersErrorForSizeOfZero`、`AnswersErrorForDensityOutOfRange`、`AnswersErrorForUnknownScreen`、`AnswersErrorForInvalidScreenId`、`ChangesNothingWhenRenderServiceFails`、`DoesNotAskRenderServiceAgainForTheSameResolution`、`AnswersErrorToNonSystemCaller` | 设置内置屏幕的分辨率后返回 `DM_OK`，DMS 向 RenderService 发出设置请求，之后查询到的 display 的宽、高和密度是新值（1080、2340、2.0）。DMS 向 SceneBoard 客户端上报一次 `OnDisplayStateChanged(…, RESOLUTION_CHANGE)` 和一次 `OnPropertyChanged(…, CHANGE_MODE)`，向 agent 上报一次 `OnDisplayChange(…, DISPLAY_SIZE_CHANGED)` 和一次 `OnScreenChange(…, CHANGE_MODE)`。系统参数 `persist.window.screen.width`、`height`、`dpi`、`isSupportRog` 写入了新值。宽或高为 0、密度超出范围时返回 `DM_ERROR_INVALID_PARAM`。屏幕不存在或者屏幕号无效时返回 `DM_ERROR_NULLPTR`。这几种情况都不向 RenderService 发出请求。RenderService 设置失败时返回 `DM_ERROR_IPC_FAILED`，display 的宽、高和密度不变。再次设置相同的分辨率时返回 `DM_OK`，不再向 RenderService 发出请求。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP` | `SetResolution()`、`CheckSetResolutionIsValid()`、`SetRogParameter()` |
| `SetVirtualPixelRatio()` | `ScreenDensityTest`：`ChangesDensityOfDisplay`、`ReportsNothingWhenTheDensityIsTheSame`、`AnswersErrorForUnknownScreen`、`AnswersErrorToNonSystemCaller` | 设置内置屏幕的密度后返回 `DM_OK`，之后查询到的 display 的密度是新值。DMS 向 SceneBoard 客户端上报一次 `OnPropertyChanged(…, VIRTUAL_PIXEL_RATIO_CHANGE)` 和一次 `OnDisplayStateChanged(…, VIRTUAL_PIXEL_RATIO_CHANGE)`，向 agent 上报一次 `OnScreenChange(…, VIRTUAL_PIXEL_RATIO_CHANGED)`。设置的密度与当前相同时返回 `DM_OK`，不上报。屏幕不存在时返回 `DM_ERROR_UNKNOWN`。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP`，display 的密度不变 | `SetVirtualPixelRatio()` |
| `SetVirtualPixelRatioSystem()` | `ScreenDensityTest`：`TellsTheSceneBoardTheDensityOfScreen`、`TellsTheSceneBoardNothingForNonSystemCaller` | 返回 `DM_OK`，把屏幕号和密度原样转给 SceneBoard 客户端的 `SetVirtualPixelRatioSystem()`。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP`，不转给 SceneBoard | `SetVirtualPixelRatioSystem()` |
| `SetDefaultDensityDpi()` | `ScreenDensityTest`：`AnswersErrorForDefaultDensityOfUnknownScreen`、`AnswersErrorForDefaultDensityToNonSystemCaller`、`ScalesTheDensityOfANewResolutionByTheDefaultDensity` | 屏幕不存在时返回 `DM_ERROR_UNKNOWN`。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP`。设置默认密度之后再设置分辨率，display 的密度按默认密度缩放：默认密度是 display 密度的两倍时，display 的密度是请求值的一半，见本节后面的说明 | `SetDefaultDensityDpi()`、`SetResolution()` |
| `SetPrimaryDisplaySystemDpi()` | `ScreenDensityTest`：`ChangesDensityOfPrimaryDisplay`、`AnswersErrorForPrimaryDensityToNonSystemCaller`；`ScreenDensityWithoutScreenTest`：`AnswersErrorForPrimaryDensityWithoutDisplay` | 设置主 display 的密度后返回 `DM_OK`，之后查询到的 display 的密度是新值，DMS 向 SceneBoard 客户端上报一次 `OnDisplayStateChanged(…, VIRTUAL_PIXEL_RATIO_CHANGE)`。设备没有 display 时返回 `DM_ERROR_NULLPTR`。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP` | `SetPrimaryDisplaySystemDpi()` |
| `SetOrientation()`，两个声明 | `ScreenOrientationTest`：`SetsOrientationOfDisplay`、`ReportsTheRotationThatComesWithEachOrientation`、`AnswersErrorForOrientationThatIsNotFixed`、`AnswersErrorForUnknownScreen`、`AnswersErrorToNonSystemCaller`、`RefusesOrientationWithOptionsForBuiltInScreen`；`ScreenOrientationOfExternalScreenTest`：`SetsOrientationWithOptionsOfExternalScreen` | 设置内置屏幕的方向后返回 `DM_OK`，之后查询到的 display 的方向是新值。五种固定的方向各自对应一个旋转角度（0、0、90、180、270 度），DMS 把它上报给 SceneBoard 客户端（`OnScreenOrientationChanged`）；请求来自 JS 接口还是来自系统内部，结果相同。带选项的声明只对外接屏幕可用：对外接屏幕返回 `DM_OK`，并把同样的选项上报（`OnScreenOrientationChangedWithOptions`）；用在内置屏幕上返回 `DM_ERROR_NULLPTR`，不上报。方向不固定（跟随传感器）时返回 `DM_ERROR_INVALID_PARAM`。屏幕不存在时返回 `DM_ERROR_NULLPTR`。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP` | `SetOrientation()`、`SetOrientationInternal()`、`ScreenSession::GetScreenOrientation()` |
| `SetDisplayScale()` | `ScreenScaleTest`：`ReportsScaledDisplayToSceneBoard`、`ReportsNothingForAPivotOutsideOfTheDisplay`、`ReportsNothingForUnknownScreen`；`ScreenParameterTest`：`ReportsScaledDisplayToNoApplication` | 系统服务（native 进程）设置内置屏幕的缩放后，DMS 向 SceneBoard 客户端上报一次 `OnDisplayStateChanged(…, UPDATE_SCALE)`。缩放的中心不在 display 上（横纵坐标超出 0 到 1）、屏幕不存在、调用方是系统应用时，DMS 不上报 | `SetDisplayScale()`、`SetDisplayScaleInner()` |
| `GetSupportsInput()` | `ScreenInputTest`：`AnswersThatADisplaySupportsInput`、`AnswersErrorForInputOfUnknownDisplay`、`AnswersErrorForInputToNonSystemCaller` | 查询内置屏幕的 display 是否接受输入时返回 `DM_OK`，结果为 true。display 不存在时返回 `DM_ERROR_ILLEGAL_PARAM`。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP` | `GetSupportsInput()` |
| `SetSupportsInput()` | `ScreenInputTest`：`MakesADisplayStopSupportingInput`、`AnswersErrorForTurningInputOffOfUnknownDisplay`、`AnswersErrorForTurningInputOffToNonSystemCaller` | 关闭内置屏幕的 display 的输入后返回 `DM_OK`，之后 `GetSupportsInput()` 返回 false，display 信息中的 `GetSupportsInput()` 也是 false。display 不存在时返回 `DM_ERROR_ILLEGAL_PARAM`。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP` | `SetSupportsInput()` |
| `RSIOPluginRenderParamUpdate()` | `ScreenRenderParamTest`：`PassesParametersToRenderService`、`AnswersErrorForInvalidDisplayId`、`AnswersErrorForUnknownDisplay`、`AnswersErrorForNoParameters`、`AnswersErrorForTooManyParameters`、`AnswersErrorWhenRenderServiceFails`、`AnswersErrorToNonSystemCaller` | 传入 display 0 的三个字节后返回 `DM_OK`，DMS 向 RenderService 发出设置请求。display 号是 `DISPLAY_ID_INVALID`、display 不存在、参数为空、参数超过 64 KB 时返回 `DM_ERROR_INVALID_PARAM`，不向 RenderService 发出请求。RenderService 处理失败时返回 `DM_ERROR_RENDER_SERVICE_FAILED`。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP` | `RSIOPluginRenderParamUpdate()` |

与整台设备有关的查询，位于 `test/device_screen_test.cpp`：

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `IsOnboardDisplay()` | `OnboardDisplayTest`：`AnswersThatTheBuiltInDisplayIsOnboard`、`AnswersErrorForUnknownDisplay`、`AnswersErrorToNonSystemCaller`；`OnboardDisplayOfLaterScreenTest`：`AnswersThatADisplayOfALaterScreenIsNotOnboard` | 返回 `DM_OK`，内置屏幕的 display 在设备的主板上，之后接入的屏幕的 display 不在主板上。display 不存在时返回 `DM_ERROR_INVALID_PARAM`。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP` | `IsOnboardDisplay()`、`ProductConfig::GetBoardList()` |
| `GetDeviceScreenConfig()` | `DeviceScreenConfigDefaultTest`：`AnswersTheDefaultConfiguration`；`DeviceScreenConfigTest`：`AnswersTheConfigurationOfTheProduct`、`AnswersTheDefaultConfigurationToNonSystemCaller` | 产品配置没有设置时返回默认值：旋转策略 `"11"`、默认旋转策略 `"1"`、电源键在右侧。产品配置设置了 `rotationPolicy`、`defaultRotationPolicy` 和 `isRightPowerButton` 时返回配置的值。非系统应用调用时返回默认值，与产品配置无关 | `GetDeviceScreenConfig()`、`ConfigureScreenScene()` |
| `GetExtendScreenConnectStatus()` | `ExtendScreenConnectStatusTest`：`AnswersThatTheStatusIsUnknownOnAPhone`、`AnswersThatTheStatusStaysUnknownWhenAnotherScreenIsConnected` | 手机上返回 `UNKNOWN`，接入另一块屏幕之后仍然返回 `UNKNOWN` | `GetExtendScreenConnectStatus()` |

这批用例用到的环境：

- **两块屏幕的设备。** `ScreenInfoOfTwoScreensTest`、`ScreenOrientationOfExternalScreenTest`、`OnboardDisplayOfLaterScreenTest` 和 `ExtendScreenConnectStatusTest` 的测试类在 `ConfigureDms()` 中先用 `DescribeScreen(0)` 描述内置屏幕，再用 `DescribeScreen(1, …)` 描述第二块屏幕；用例中用 `ConnectScreen(1)` 接入它。RenderService 报告的屏幕号不是 0 的屏幕，DMS 把它当作外接屏幕。
- **另一个调用方。** 用例在用例体内定义 `CallerScope` 对象，在这段时间内以非系统应用、系统服务或者 hdcd 的身份调用 DMS，见第 8.1 节。
- **RenderService 失败。** 用例用 `RsStub::SetResult()` 让 RenderService 的某个调用失败，验证 DMS 处理失败的分支。
- **屏幕组。** 需要屏幕组时，用例调用 `MakeExpand()` 把两块屏幕组合起来。它自己的用例见本节的“镜像与扩展”。

写这批用例时确认的行为：

1. **单块屏幕没有屏幕组。** DMS 从把一块屏幕与另一块屏幕组合时起才创建屏幕组。只有内置屏幕时，`GetScreenGroupInfoById()` 对它返回空，系统应用和非系统应用得到的都是空。所以“非系统应用调用时返回空”这一条是在两块屏幕组成屏幕组之后验证的，只有那时两种调用方的结果才有区别。
2. **内置屏幕的角色是主屏。** `GetScreenCombination()` 对内置屏幕返回 `SCREEN_MAIN`，不是“单屏”（`SCREEN_ALONE`）。
3. **分辨率与密度。** `SetResolution()` 之后，display 的密度等于请求的密度乘以“display 原来的密度与原来的默认密度之比”。默认环境下两者相等，display 的密度就是请求的密度。`SetDefaultDensityDpi()` 改变的是默认密度，它的作用只通过这一点表现出来。
4. **相同分辨率的判断。** `SetResolution()` 发现请求的分辨率与上一次设置的相同，就直接返回 `DM_OK`。主机侧这个值保存在 `SceneConfigStub` 中，每个用例开始时恢复为“没有设置过”。
5. **缩放只对系统服务生效。** `SetDisplayScale()` 没有返回值。系统应用调用它时，DMS 既不设置缩放，也不上报。

这一组中还没有用例的分支：

- `GetScreenInfoById()` 和 `GetAllScreenInfos()` 的 `isNeedUnused` 参数为 true 时，也回答当前没有使用的屏幕。在主机上镜像和扩展之后，两块屏幕仍然都在使用中，没有构造出没有使用的屏幕。
- 调用方是非系统应用、但持有 `ACCESS_VIRTUAL_SCREEN` 权限时，`GetScreenInfoById()` 照常回答。
- `SetResolution()` 成功后冻结屏幕，开机完成后解冻。替身中 `RSRenderInterface::FreezeScreen()` 是空实现，冻结和解冻在主机上不可观察，见第 11 节。

验证这批用例能发现回归：在产品代码中临时植入错误，每个用例独占一个进程运行，分三次编译。

- 第一次植入 37 处，覆盖这一组的全部接口，例如去掉权限检查、跳过参数校验、不向 RenderService 发出请求、不向监听者上报、改变计算出来的密度。36 个用例失败，都是植入的错误所对应的用例，其余用例通过。这一轮有 3 处没有被发现：一处植入的位置不对，改动的分支与用例验证的分支不同；另外两处都在 `SetDisplayScale()` 中，被同一个调用链上先植入的另一处错误（不上报）掩盖。
- 第二次只植入修正后的 3 处：已有的屏幕被当成不是真实屏幕、`SetDisplayScale()` 不再检查调用方、不再检查缩放的中心。对应的 4 个用例失败，其余 110 个通过。
- 第三次在 `screen_session.cpp` 中植入 1 处，让来自系统内部的方向请求得到固定的旋转角度。只有 `ReportsTheRotationThatComesWithEachOrientation` 失败。

同一个调用链上的多处错误要分开植入，否则先起作用的一处会使后面的错误看不到，这是第二次编译的原因。验证后产品代码都已恢复原样，用 `git diff` 确认。

色彩与像素格式（接口清单第 4.5 节），<!-- GEN:tests:of:color -->共 62 个，位于 `test/screen_color_test.cpp`（54 个）和 `test/hdr_test.cpp`（8 个）<!-- /GEN -->。这一组的 16 条声明都已经有用例。色域、像素格式、HDR 格式和色彩空间由 RenderService 掌握，它知道一块屏幕支持哪些、正在用哪一个。用例向 `RsStub` 写入屏幕支持的内容，检查 DMS 的回答和 DMS 传给 RenderService 的调用。

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `GetScreenSupportedColorGamuts()`、`GetScreenColorGamut()`、`SetScreenColorGamut()`、`SetScreenGamutMap()`、`GetScreenGamutMap()` | `ColorGamutTest`：`AnswersTheGamutsThatRenderServiceReports`、`AnswersTheNativeGamutAndAConstantGamutMapByDefault`、`SetsTheGamutOfTheScreen`、`AnswersErrorForGamutIndexThatIsNotSupported`、`AnswersErrorWhenRenderServiceCannotListTheGamuts`、`KeepsTheGamutWhenRenderServiceCannotSetIt`、`AnswersErrorWhenRenderServiceCannotAnswerTheGamut`、`AnswersErrorForInvalidScreenId`、`AnswersErrorForUnknownScreen`、`SetsTheGamutMapOfTheScreen`、`AnswersErrorForGamutMapThatDoesNotExist`、`KeepsTheGamutMapWhenRenderServiceCannotSetIt`、`AnswersErrorToNonSystemCaller`、`AnswersTheGamutAndTheGamutMapToEveryCaller`、`SetsTheGamutForTheDebugDaemon` | 查询内置屏幕支持的色域时返回 `DM_OK`，结果是 RenderService 报告的色域；默认使用的色域是 `NATIVE`，色域映射是 `GAMUT_MAP_CONSTANT`。设置色域或者色域映射后返回 `DM_OK`，之后查询到的是新值。序号或者映射不存在时返回 `DM_ERROR_INVALID_PARAM`。屏幕号无效或者屏幕不存在时返回 `DM_ERROR_INVALID_PARAM`。RenderService 不能列出、设置或者回答时返回 `DM_ERROR_RENDER_SERVICE_FAILED`，原来的值不变。设置接口对非系统应用返回 `DM_ERROR_NOT_SYSTEM_APP`，对 hdcd 返回 `DM_OK`；查询接口不检查调用方 | `GetScreenSupportedColorGamuts()`、`SetScreenColorGamut()`、`GetScreenGamutMap()`、`SetScreenGamutMap()`、`ScreenSession::SetScreenColorGamut()` |
| `GetPixelFormat()`、`SetPixelFormat()` | `PixelFormatTest`，9 个：`AnswersTheFormatThatRenderServiceReports`、`SetsTheFormatOfTheScreen`、`AnswersErrorForFormatThatDoesNotExist`、`KeepsTheFormatWhenRenderServiceCannotSetIt`、`AnswersErrorWhenRenderServiceCannotAnswerTheFormat`、`AnswersErrorForInvalidScreenId`、`AnswersErrorForUnknownScreen`、`AnswersErrorToNonSystemCaller`、`AnswersTheFormatToEveryCaller` | 与色域相同：查询和设置返回 `DM_OK`，格式不存在、屏幕号无效、屏幕不存在时返回 `DM_ERROR_INVALID_PARAM`，RenderService 失败时返回 `DM_ERROR_RENDER_SERVICE_FAILED`，设置接口对非系统应用返回 `DM_ERROR_NOT_SYSTEM_APP`，查询接口不检查调用方 | `GetPixelFormat()`、`SetPixelFormat()` |
| `GetSupportedHDRFormats()`、`GetScreenHDRFormat()`、`SetScreenHDRFormat()` | `HdrFormatTest`，11 个：`AnswersTheFormatsThatRenderServiceReports`、`AnswersThatHdrIsNotSupportedByDefault`、`SetsTheFormatOfTheScreen`、`AnswersErrorForFormatIndexThatIsNotSupported`、`AnswersErrorWhenRenderServiceCannotListTheFormats`、`KeepsTheFormatWhenRenderServiceCannotSetIt`、`AnswersErrorWhenRenderServiceCannotAnswerTheFormat`、`AnswersErrorForInvalidScreenId`、`AnswersErrorForUnknownScreen`、`AnswersErrorToNonSystemCaller`、`AnswersTheFormatToEveryCaller` | 与色域相同，另外：屏幕默认不使用 HDR 格式 | `GetSupportedHDRFormats()`、`GetScreenHDRFormat()`、`SetScreenHDRFormat()` |
| `GetSupportedColorSpaces()`、`GetScreenColorSpace()`、`SetScreenColorSpace()` | `ColorSpaceTest`，11 个：`AnswersTheColorSpacesThatRenderServiceReports`、`AnswersNoColorSpaceByDefault`、`SetsTheColorSpaceOfTheScreen`、`AnswersErrorForColorSpaceThatDoesNotExist`、`AnswersErrorWhenRenderServiceCannotListTheColorSpaces`、`KeepsTheColorSpaceWhenRenderServiceCannotSetIt`、`AnswersErrorWhenRenderServiceCannotAnswerTheColorSpace`、`AnswersErrorForInvalidScreenId`、`AnswersErrorForUnknownScreen`、`AnswersErrorToNonSystemCaller`、`AnswersTheColorSpaceToEveryCaller` | 与色域相同，另外：屏幕默认不使用色彩空间 | `GetSupportedColorSpaces()`、`GetScreenColorSpace()`、`SetScreenColorSpace()` |
| `SetScreenColorTransform()` | `ColorGamutTest`：`AppliesTheColourTransform`、`AnswersErrorForTransformOfAScreenThatDoesNotExist`、`RefusesTheColourTransformToNonSystemCaller` | 对内置屏幕返回 `DM_OK`。屏幕不存在时返回 `DM_ERROR_INVALID_PARAM`。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP`。DMS 不为此调用 RenderService，见第 12 节第 16 项 | `SetScreenColorTransform()` |
| `SetSkipColorSpaceConversion()` | `SkipColorSpaceConversionTest`：`AsksRenderServiceToSkipTheConversion`、`AsksRenderServiceToConvertTheColoursAgain`、`AnswersErrorForUnknownDisplay`、`AnswersErrorToNonSystemCaller`、`SkipsTheConversionForTheDebugDaemon` | 设置后返回 `DM_OK`，DMS 把 display 号和开关的值传给 RenderService。display 不存在时返回 `DM_ERROR_ILLEGAL_PARAM`。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP`；hdcd 调用返回 `DM_OK` | `SetSkipColorSpaceConversion()` |
| `SetForceCloseHdr()` | `ForceCloseHdrTest`，8 个：`TurnsHdrOffWithTheBrightnessFactorOfTheDisplay`、`TellsTheDisplayNothingWhenHdrIsAlreadyOff`、`TurnsHdrOnAgainAtOnceWhenTheScreenShowsNoHdrContent`、`TurnsHdrOnAgainOverASecondWhenTheScreenShowsHdrContent`、`TurnsHdrOnAgainOverASecondWhenRenderServiceDoesNotAnswer`、`TellsTheDisplayNothingWhenHdrIsAlreadyOn`、`TakesNoRequestFromAClientThatIsNotASystemApplication`、`TellsNothingForAScreenThatDoesNotExist` | 调用方要求关闭屏幕的 HDR 之后，DMS 让屏幕的 display 不再提高亮部的亮度：它把 HDR 亮度系数设为 0，用一个时长为 0 的隐式动画交给 RenderService（`SetHDRBrightnessFactor`）。已经关闭时再请求关闭，DMS 不告诉 display。要求重新打开时，DMS 先向 RenderService 询问屏幕是否正在显示 HDR 内容（`GetScreenHDRStatus`）：没有显示时立即恢复系数（时长 0）；正在显示时，或者 RenderService 不能回答时，用一秒钟逐渐恢复（时长 1000 毫秒）。已经打开时再请求打开，DMS 不告诉 display，也不询问 RenderService。非系统应用调用时没有作用，之后系统应用的请求照常生效。屏幕不存在时没有作用 | `SetForceCloseHdr()`、`ScreenSession::SetForceCloseHdr()` |

旋转与旋转锁（接口清单第 4.6 节），<!-- GEN:tests:of:rotation -->共 8 个，位于 `test/rotation_lock_test.cpp`<!-- /GEN -->。这一组的 4 条声明都已经有用例。

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `IsScreenRotationLocked()`、`SetScreenRotationLocked()`、`SetScreenRotationLockedFromJs()` | `RotationLockTest`：`AnswersThatTheRotationIsLockedAtFirst`、`UnlocksAndLocksTheRotation`、`UnlocksTheRotationFromJs`、`AnswersErrorToNonSystemCaller`、`LeavesTheRotationLockedAfterItRefusedACaller`、`UnlocksTheRotationForTheDebugDaemon`；`RotationLockWithoutScreenTest`：`AnswersErrorWithoutScreen` | DMS 启动后旋转是锁定的。`SetScreenRotationLocked(false)` 之后 `IsScreenRotationLocked()` 返回 false，再设为 true 之后又是锁定的；来自 JS 的接口 `SetScreenRotationLockedFromJs()` 结果相同。设备没有屏幕时三个接口都返回 `DM_ERROR_INVALID_PARAM`。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP`，旋转保持原来的状态；hdcd 调用返回 `DM_OK` | `SetScreenRotationLocked()`、`SetScreenRotationLockedFromJs()`、`IsScreenRotationLocked()`、`ScreenSession::SetScreenRotationLocked()` |
| `GetSuperRotation()` | `RotationLockTest`：`AnswersNoRotationOnAPhone` | 手机上返回 -1，即没有外屏的旋转角度 | `GetSuperRotation()` |

屏幕属性查询（接口清单第 4.14 节），<!-- GEN:tests:of:screen-property -->共 20 个，位于 `test/screen_property_test.cpp`<!-- /GEN -->。这一组的 7 条声明都已经有用例。

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `GetScreenProperty()` | `ScreenPropertyTest`：`AnswersTheSizeOfTheBuiltInScreen`、`AnswersTheResolutionInUseAndThePhysicalSize`、`AnswersTheOrientationOfTheScreen`、`AnswersNoPropertyForUnknownScreen`、`AnswersNoPropertyToNonSystemCaller`、`AnswersThePropertyToTheDebugDaemon` | 查询内置屏幕的属性时，属性的边界和物理边界都是屏幕的分辨率。`SetResolution()` 之后，边界是新分辨率，物理边界不变。`SetOrientation()` 之后，属性中的方向是新方向。屏幕不存在或者调用方是非系统应用时返回空的属性；hdcd 调用得到属性 | `GetScreenProperty()` |
| `GetPhyScreenProperty()` | `PhysicalScreenPropertyTest`：`AnswersTheSizeOfThePhysicalScreen`、`AnswersTheSizeOfThePhysicalScreenAfterTheResolutionChanged`、`AnswersThePhysicalScreenToEveryCaller`、`AnswersNoPhysicalScreenForUnknownScreen` | 查询内置屏幕后面那块物理屏幕的属性时，边界是屏幕的分辨率，`SetResolution()` 之后不变。不检查调用方。屏幕不存在时返回空的属性 | `GetPhyScreenProperty()` |
| `GetDisplayNode()` | `DisplayNodeTest`：`AnswersTheNodeOfTheBuiltInScreen`、`AnswersNoNodeForUnknownScreen`、`AnswersNoNodeToNonSystemCaller` | 内置屏幕有一个 display node。屏幕不存在或者调用方是非系统应用时返回空 | `GetDisplayNode()` |
| `ConvertScreenIdToRsScreenId()` | `ScreenIdConversionTest`：`AnswersTheIdThatRenderServiceKnowsTheScreenBy`、`AnswersThatRenderServiceKnowsNoScreenForAnUnknownScreen` | 内置屏幕在 RenderService 中的编号与 DMS 的屏幕号相同。屏幕不存在时返回 false | `ConvertScreenIdToRsScreenId()` |
| `GetRenderSession()` | `RenderSessionTest`：`AnswersTheRenderSessionThatCameWithTheScreen`、`AnswersNoRenderSessionForUnknownScreen` | 返回屏幕接入时 RenderService 报告的渲染会话。屏幕不存在时返回空 | `GetRenderSession()` |
| `GetKeyboardState()` | `KeyboardStateTest`：`AnswersThatNoKeyboardIsAttachedOnAPhone` | 手机上返回 false | `GetKeyboardState()` |
| `GetCurvedCompressionArea()` | `CurvedCompressionAreaTest`：`AnswersNoCompressionForAFlatScreen`；`CurvedCompressionAreaOfWaterfallScreenTest`：`AnswersTheCompressedAreaOfAWaterfallScreen` | 屏幕是平面时返回 0。产品配置了瀑布屏的压缩区域时返回配置的值 | `GetCurvedCompressionArea()` |

虚拟屏（接口清单第 4.9 节），<!-- GEN:tests:of:virtual-screen -->共 94 个，位于 `test/virtual_screen_test.cpp`（42 个）、`test/virtual_screen_setting_test.cpp`（45 个）和 `test/virtual_screen_display_test.cpp`（7 个）<!-- /GEN -->。这一组的 25 条声明都已经有用例。创建虚拟屏的调用方需要持有截屏权限，用例继承 `VirtualScreenTestBase`。

创建、销毁和属性，位于 `test/virtual_screen_test.cpp`：

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `CreateVirtualScreen()` | `VirtualScreenTest`：`AnswersTheIdOfANewVirtualScreen`、`AnswersIdsInSequenceForNewVirtualScreens`、`AnswersTheNewScreenAsAVirtualScreen`、`AnswersTheSizeThatTheClientAskedFor`、`ReportsTheNewScreenToTheDisplayManagerClients`、`PassesTheSizeAndTheNameToRenderService`、`PassesTheRenderSizeToRenderServiceWhenTheClientNamesOne`、`CreatesAVirtualScreenForAnApplicationWithThePermissionForIt`、`UsesTheIdThatTheClientChose`、`AnswersErrorWhenTheIdThatTheClientChoseIsInUse`、`AnswersNoScreenWhenRenderServiceDoesNotSupportTheHdrMode`、`AnswersNoScreenWhenRenderServiceCannotCreateTheScreen`、`AnswersNoScreenToTheDaemonOfTheDebuggingConnection`；`VirtualScreenCallerTest`：`AnswersNoScreenToASystemApplicationWithoutThePermissionToCapture`、`AnswersNoScreenToAnApplicationThatIsNotASystemApplication` | 创建后返回 `DM_OK`，编号是 DMS 给虚拟屏的编号，第一个是 1000，之后依次加一；RenderService 用自己的编号（100）认识这块屏幕。新屏幕的类型是虚拟屏，`GetPhysicalScreenIds()` 和 `GetIsRealScreen()` 都不把它算作真实屏幕。它的 display 的大小是客户端请求的大小。DMS 把名称、大小和 Surface 传给 RenderService，客户端指定了渲染大小时传渲染大小。DMS 向 display manager 的客户端报告新屏幕，并告诉它们有东西在截取屏幕。客户端可以指定编号，编号已被占用时返回 `DM_ERROR_INVALID_PARAM`。RenderService 不支持请求的 HDR 模式时返回 `DM_ERROR_HDR_NOT_SUPPORT`，不能创建屏幕时返回错误：这三种情况下都没有新屏幕。调用方需要是系统应用并持有 `ohos.permission.CAPTURE_SCREEN`：系统应用没有这个权限时返回 `DM_ERROR_INVALID_PERMISSION`，非系统应用没有这个权限时返回 `DM_ERROR_NOT_SYSTEM_APP`，hdcd 与没有权限的系统应用相同。持有这个权限的非系统应用可以创建 | `CreateVirtualScreen()` |
| `DestroyVirtualScreen()` | `VirtualScreenTest`：`RemovesTheVirtualScreen`、`ReportsTheRemovalOfTheVirtualScreen`、`GoesOnTellingThatSomethingCapturesTheScreenWhileAVirtualScreenRemains`、`AnswersErrorWhenAClientRemovesAScreenThatIsNotAVirtualScreen`、`AnswersErrorToACallerThatIsNotASystemApplication`、`LetsAnApplicationWithThePermissionRemoveAVirtualScreen`、`AnswersErrorToAnApplicationWithoutThePermissionWhenItRemovesAVirtualScreen` | 销毁后返回 `DM_OK`，这块屏幕和它的 display 不再存在。DMS 向 display manager 的客户端报告屏幕和 display 消失、不再有东西截取屏幕，向 SceneBoard 客户端报告 RenderService 的哪块虚拟屏离开了。还有其它虚拟屏时，DMS 仍然报告有东西在截取屏幕。销毁内置屏幕或者不存在的屏幕时返回 `DM_ERROR_INVALID_PARAM`。第二个参数为 false 时，调用方必须是系统应用或者 hdcd，否则返回 `DM_ERROR_NOT_SYSTEM_APP`，内置屏幕保持不变；为 true 时，调用方必须持有 `ohos.permission.ACCESS_VIRTUAL_SCREEN`，持有这个权限的非系统应用可以销毁，没有这个权限时返回 `DM_ERROR_INVALID_PERMISSION` | `DestroyVirtualScreen()`、`CheckDestroyVirtualScreenPermission()` |
| `SetVirtualScreenSurface()`、`AddVirtualScreenSurface()`、`RemoveVirtualScreenSurface()` | `VirtualScreenTest`：`PassesTheSurfaceOfAVirtualScreenToRenderService`、`PassesAnAddedSurfaceAndWhereItIsShownToRenderService`、`PassesARemovedSurfaceToRenderService`、`AnswersErrorForNoSurface`、`AnswersErrorForASurfaceOfAScreenThatDoesNotExist`、`AnswersErrorWhenRenderServiceRejectsTheSurface` | 三个接口都返回 `DM_OK`，DMS 把屏幕在 RenderService 中的编号和 Surface 传给 RenderService；`AddVirtualScreenSurface()` 还传 Surface 显示的区域。Surface 为空或者屏幕不存在时返回 `DM_ERROR_INVALID_PARAM`，不向 RenderService 发出调用。RenderService 拒绝时返回 `DM_ERROR_RENDER_SERVICE_FAILED` | `SetVirtualScreenSurface()`、`AddVirtualScreenSurface()`、`RemoveVirtualScreenSurface()` |
| `ResizeVirtualScreen()` | `VirtualScreenTest`：`AnswersTheNewSizeAfterTheClientResizedTheScreen`、`PassesTheRenderSizeToRenderServiceWhenTheClientResizesTheScreen`、`AnswersErrorForTheSizeThatTheScreenHas`、`AnswersErrorWhenAClientResizesAScreenThatIsNotAVirtualScreen`、`AnswersErrorWhenRenderServiceCannotResizeTheScreen` | 修改后返回 `DM_OK`，DMS 把新的大小传给 RenderService，客户端指定了渲染大小时传渲染大小；display 的大小是新值。请求的大小与屏幕现有的大小相同时返回 `DM_ERROR_NULLPTR`。修改内置屏幕或者不存在的屏幕时返回 `DM_ERROR_NULLPTR`。RenderService 不能修改时返回 `DM_ERROR_RENDER_SERVICE_FAILED`，display 的大小不变 | `ResizeVirtualScreen()` |
| `GetVirtualScreenFlag()`、`SetVirtualScreenFlag()` | `VirtualScreenTest`：`AnswersTheDefaultFlagOfANewVirtualScreen`、`AnswersTheFlagThatTheClientNamedWhenItCreatedTheScreen`、`AnswersTheFlagThatAClientSet`、`AnswersErrorForAFlagThatDoesNotExist`、`AnswersTheDefaultFlagForAScreenThatDoesNotExist`、`AnswersErrorToACallerThatIsNotASystemApplicationForTheFlag` | 新建的虚拟屏的标志是默认值，创建时可以指定投屏的标志。设置后返回 `DM_OK`，之后查询到的是新值。标志不存在时返回 `DM_ERROR_INVALID_PARAM`，标志不变。屏幕不存在时查询回答默认值，设置返回 `DM_ERROR_INVALID_PARAM`。设置接口对非系统应用返回 `DM_ERROR_NOT_SYSTEM_APP`，标志不变；查询接口不检查调用方 | `GetVirtualScreenFlag()`、`SetVirtualScreenFlag()` |
| `RemoveVirtualScreenFromGroup()` | `MirroredVirtualScreenGroupTest`：`TakesAVirtualScreenOutOfTheScreenGroup`、`LeavesTheBuiltInScreenInTheScreenGroup`、`DoesNotChangeTheScreenGroupForACallerThatIsNotASystemApplication` | 内置屏幕显示在虚拟屏上时，两者组成一个屏幕组。调用后虚拟屏离开屏幕组，`GetScreenGroupInfoById()` 回答的组只有内置屏幕，虚拟屏不再有组，DMS 向 display manager 的客户端报告变化。要求把内置屏幕移出屏幕组时，屏幕组不变，也不报告。非系统应用调用时屏幕组不变 | `RemoveVirtualScreenFromGroup()` |

设置，位于 `test/virtual_screen_setting_test.cpp`。没有特别说明时，接口对不存在的屏幕返回 `DM_ERROR_INVALID_PARAM`，对非系统应用返回 `DM_ERROR_NOT_SYSTEM_APP`，不向 RenderService 发出调用：

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `AddVirtualScreenBlockList()`、`RemoveVirtualScreenBlockList()` | `VirtualScreenSettingTest`：`PassesTheBlockedWindowsToTheWindowManagerService`、`PassesTheReleaseOfTheBlockedWindowsToTheWindowManagerService`、`AnswersErrorToACallerThatIsNotASystemApplicationForTheBlockedWindows` | 返回 `DM_OK`，DMS 把虚拟屏不能显示的窗口的持久编号和调用方的用户号传给窗口管理服务；`RemoveVirtualScreenBlockList()` 传的是可以再次显示的窗口。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP`，不告诉窗口管理服务 | `AddVirtualScreenBlockList()`、`RemoveVirtualScreenBlockList()` |
| `SetVirtualScreenBlackList()` | `VirtualScreenSettingTest`：`ReportsTheSurfacesThatAVirtualScreenMustNotShowToTheSceneBoard`、`AsksTheSceneBoardForTheSurfacesOfTheWindowsThatAVirtualScreenMustNotShow`、`PassesTheKindsOfWindowsThatAVirtualScreenMustNotShowToRenderService`、`ReportsNothingAboutBlockedWindowsToTheSceneBoardForACallerThatIsNotASystemApplication` | DMS 把虚拟屏不能显示的 Surface 报告给 SceneBoard 客户端，编号是 RenderService 认识这块屏幕的编号。客户端指定的是窗口时，DMS 向 SceneBoard 客户端询问窗口的 Surface，每个窗口询问一次，再一起报告。窗口的种类传给 RenderService。非系统应用调用时不向 SceneBoard 报告 | `SetVirtualScreenBlackList()` |
| `SetVirtualScreenSecurityExemption()` | `VirtualScreenSettingTest`：`PassesTheWindowsThatASecureVirtualScreenMayShowToRenderService`、`ExemptsAllWindowsWithoutAskingForSurfacesWhenTheClientNamesNoWindow`、`AnswersErrorWhenRenderServiceRejectsTheExemptedWindows`；`VirtualScreenSecurityExemptionCallerTest`：`AnswersErrorToACallerWithoutThePermissionToCaptureTheScreen` | 返回 `DM_OK`，DMS 向窗口管理服务询问安全虚拟屏可以显示的窗口的 Surface，把结果传给 RenderService。客户端没有指定窗口时，DMS 不询问，把“全部窗口”传给 RenderService。RenderService 拒绝时返回 `DM_ERROR_UNKNOWN`。调用方没有截屏权限时返回 `DM_ERROR_INVALID_CALLING`。对不存在的屏幕也返回 `DM_OK`，见第 12 节第 15 项 | `SetVirtualScreenSecurityExemption()` |
| `SetVirtualMirrorScreenCanvasRotation()`、`SetVirtualMirrorScreenScaleMode()` | `VirtualScreenSettingTest`：`PassesTheRotationOfTheCanvasToRenderService`、`AnswersErrorWhenRenderServiceRejectsTheRotationOfTheCanvas`、`AnswersErrorForTheRotationOfTheCanvasOfAScreenThatDoesNotExist`、`AnswersErrorToACallerThatIsNotASystemApplicationForTheRotationOfTheCanvas`、`PassesTheWayAVirtualScreenScalesWhatItShowsToRenderService`、`AnswersErrorWhenRenderServiceRejectsTheWayAVirtualScreenScales`、`AnswersErrorForTheScalingOfAScreenThatDoesNotExist` | 返回 `DM_OK`，DMS 把参数传给 RenderService。RenderService 拒绝时返回 `DM_ERROR_RENDER_SERVICE_FAILED` | `SetVirtualMirrorScreenCanvasRotation()`、`SetVirtualMirrorScreenScaleMode()` |
| `SetVirtualScreenRefreshRate()`、`SetVirtualScreenMaxRefreshRate()` | `VirtualScreenSettingTest`：`PassesTheRefreshIntervalToRenderService`、`AnswersErrorForARefreshIntervalOfZero`、`AnswersErrorForTheRefreshIntervalOfTheBuiltInScreen`、`AnswersErrorWhenRenderServiceRejectsTheRefreshInterval`、`AnswersErrorToACallerThatIsNotASystemApplicationForTheRefreshInterval`、`AnswersTheRefreshRateThatRenderServiceApplied`、`AnswersErrorForTheHighestRefreshRateOfTheBuiltInScreen`、`AnswersErrorWhenRenderServiceRejectsTheHighestRefreshRate`、`AnswersErrorToACallerThatIsNotASystemApplicationForTheHighestRefreshRate` | 返回 `DM_OK`，DMS 把刷新间隔或者最高刷新率传给 RenderService，并向 display manager 的客户端报告 display 的新刷新率。`SetVirtualScreenMaxRefreshRate()` 的输出参数是 RenderService 实际采用的刷新率。刷新间隔为 0、用在内置屏幕上、RenderService 拒绝时返回 `DM_ERROR_INVALID_PARAM` | `SetVirtualScreenRefreshRate()`、`SetVirtualScreenMaxRefreshRate()` |
| `SetVirtualScreenStatus()` | `VirtualScreenSettingTest`：`PassesTheStatusOfAVirtualScreenToRenderService`、`LetsTheDaemonOfTheDebuggingConnectionSetTheStatusOfAVirtualScreen`、`AnswersFalseWhenRenderServiceRejectsTheStatusOfAVirtualScreen`、`AnswersFalseForTheStatusOfAScreenThatDoesNotExist`、`AnswersFalseToACallerThatIsNotASystemApplicationForTheStatus` | 返回 RenderService 的回答，DMS 把状态传给 RenderService。RenderService 拒绝、屏幕不存在、调用方是非系统应用时返回 false。hdcd 调用返回 RenderService 的回答 | `SetVirtualScreenStatus()` |
| `SetVirtualScreenAutoRotation()` | `VirtualScreenSettingTest`：`PassesTheAutoRotationOfAVirtualScreenToRenderService`、`AnswersErrorForTheAutoRotationOfAScreenThatDoesNotExist`、`AnswersErrorWhenRenderServiceRejectsTheAutoRotation`、`AnswersErrorToACallerThatIsNotASystemApplicationForTheAutoRotation` | 返回 `DM_OK`，DMS 把参数传给 RenderService。RenderService 拒绝时返回 `DM_ERROR_INVALID_PARAM`。非系统应用调用时返回 `DM_ERROR_INVALID_PERMISSION`，相邻的接口返回的是 `DM_ERROR_NOT_SYSTEM_APP`，见第 12 节第 13 项 | `SetVirtualScreenAutoRotation()` |
| `SetVirtualScreenCursorMode()` | `VirtualScreenSettingTest`：`PassesTheCursorModeOfAVirtualScreenToRenderService`、`AnswersErrorForTheCursorModeOfTheBuiltInScreen`、`AnswersErrorWhenRenderServiceRejectsTheCursorMode` | 返回 `DM_OK`，DMS 把参数传给 RenderService。用在内置屏幕上时返回 `DM_ERROR_NULLPTR`。RenderService 拒绝时返回 `DM_ERROR_INVALID_PARAM`。不检查调用方 | `SetVirtualScreenCursorMode()` |
| `AddVirtualScreenWhiteList()`、`RemoveVirtualScreenWhiteList()` | `MirroredVirtualScreenSettingTest`：`PassesTheWhiteListOfAMirroredScreenToRenderService`、`PassesTheEndOfTheWhiteListOfAMirroredScreenToRenderService`、`AnswersErrorForAnEmptyWhiteList`、`AnswersErrorWhenRenderServiceRejectsTheWhiteList`、`AnswersErrorToACallerThatIsNotASystemApplicationForTheWhiteList`；`VirtualScreenSettingTest`：`AnswersErrorForTheWhiteListOfAScreenThatIsNotMirrored` | 返回 `DM_OK`，DMS 把镜像的虚拟屏可以显示的窗口传给 RenderService，`RemoveVirtualScreenWhiteList()` 传的是白名单的结束。屏幕不显示另一块屏幕、白名单为空、RenderService 拒绝时返回 `DM_ERROR_INVALID_PARAM` | `AddVirtualScreenWhiteList()`、`RemoveVirtualScreenWhiteList()` |
display 的静音标志和 Surface node，位于 `test/virtual_screen_display_test.cpp`：

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `SetVirtualDisplayMuteFlag()` | `VirtualDisplayMuteTest`：`TurnsTheSoundOfAVirtualScreenOff`、`TakesTheFlagFromTheShellTool`、`TakesNoFlagFromAClientThatIsNotASystemApplication`、`TellsNothingForAVirtualScreenThatNoDisplayShows`、`TellsNothingForAScreenThatDoesNotExist` | 这个接口没有返回值。对有 display 的虚拟屏（放进屏幕组中的镜像虚拟屏），DMS 把静音标志传给 RenderService（`SetVirtualScreenMuteStatus`），用屏幕在 RenderService 中的编号称呼它。hdcd 与系统应用相同。非系统应用调用时没有作用。虚拟屏没有放进屏幕组时没有 display node，DMS 不告诉 RenderService；屏幕不存在时相同 | `SetVirtualDisplayMuteFlag()`、`RSDisplayNode::SetVirtualScreenMuteStatus()` |
| `AddSurfaceNodeToDisplay()`、`RemoveSurfaceNodeFromDisplay()` | `DisplaySurfaceNodeTest`：`AnswersOkForASurfaceNode`、`AnswersOkWhenNoSurfaceNodeIsGiven` | 两个接口都返回 `DM_OK`，DMS 不做任何事情：`ScreenSessionManager` 没有实现它们，回答来自接口中的默认实现（`screen_session_manager_interface.h`）。传入空的 Surface node 也是 `DM_OK`。用例固定这个结果 | 接口的默认实现 |

镜像与扩展（接口清单第 4.10 节），<!-- GEN:tests:of:mirror-expand -->共 77 个，位于 `test/screen_mirror_test.cpp`（27 个）、`test/multi_screen_mode_test.cpp`（28 个）和 `test/window_mirror_test.cpp`（22 个）<!-- /GEN -->。这一组原有 16 条声明，都已经有用例。合并上游 master 后接口新增了 3 条声明，目前还没有用例：`GetSecondaryDisplayAvailable()` 回答第二块屏幕是否可用，标志位的初值是 true；`StartSecondaryDisplay()` 和 `StopSecondaryDisplay()` 目前只返回 `DM_OK`。代码中，登记 `SECONDARY_DISPLAY_AVAILABLE_LISTENER` 类型的 agent 时，DMS 排入一个向它发送 `NotifySecondaryDisplayAvailable` 的任务，这条通知也还没有用例。

屏幕的镜像和布局，位于 `test/screen_mirror_test.cpp`。设备是有两块屏幕的手机，第二块屏幕是用户外接的：

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `MakeMirror()` | `ScreenMirrorTest`：`AnswersTheIdOfTheScreenGroupOfTheMainScreenForAMirror`、`ReportsTheMirrorToTheSceneBoard`、`ReportsTheMirrorToTheDisplayManagerClients`、`PassesTheWholeBuiltInScreenToRenderServiceForAMirror`、`PassesTheAreaOfTheBuiltInScreenThatAMirrorShowsToRenderService`、`AnswersErrorWhenAMirrorIsNotAllowed`、`AnswersErrorWhenAMirrorHasNoMainScreenOrNoScreenThatShowsIt`、`AnswersErrorToACallerThatIsNotASystemApplicationForAMirror`、`LetsTheDaemonOfTheDebuggingConnectionMakeAMirror` | 让第二块屏幕显示内置屏幕时返回 `DM_OK`，输出参数是屏幕组的编号 1，DMS 中没有这个编号的屏幕组，见第 12 节第 9 项。DMS 向 SceneBoard 客户端报告第二块屏幕的会话断开（结束 SceneBoard 原来显示的内容），并向 display manager 的客户端报告第二块屏幕改为显示另一块屏幕。客户端没有指定区域时，DMS 把内置屏幕的整个区域传给 RenderService；指定区域时传区域的大小。系统参数 `persist.edm.disallow_mirror` 为 true 时返回 `DM_ERROR_INVALID_PERMISSION`，不报告。主屏幕不存在、显示它的屏幕不存在或者列表为空时返回 `DM_ERROR_NULLPTR`，不报告。非系统应用返回 `DM_ERROR_NOT_SYSTEM_APP`；hdcd 返回 `DM_OK` | `MakeMirror()`、`DoMakeMirror()`、`MultiScreenManager::MirrorSwitch()` |
| `MakeMirrorForRecord()` | `ScreenMirrorTest`：`AnswersErrorForAMirrorForRecordingOnAPhone`、`AnswersErrorToACallerThatIsNotASystemApplicationForAMirrorForRecording`；`MultiScreenModeOnPhoneTest`：`AnswersErrorForAMirrorForRecordingOfSeveralScreensOnAPhone` | 用于录制的镜像以SuperFold 折叠屏的屏幕为前提。手机上返回 `DM_ERROR_INVALID_PARAM`，不报告。非系统应用返回 `DM_ERROR_NOT_SYSTEM_APP` | `MakeMirrorForRecord()` |
| `StopMirror()` | `ScreenMirrorTest`：`AnswersSuccessWhenNoScreenShowsAnotherScreen`、`AnswersErrorToACallerThatIsNotASystemApplicationForTheEndOfAMirror`；`MirrorOfVirtualScreenTest`：`EndsTheMirrorOfAVirtualScreen` | 结束一个不存在的屏幕的镜像，或者结束时没有屏幕显示另一块屏幕，返回 `DM_OK`，不报告。内置屏幕显示在虚拟屏上时，结束后虚拟屏离开屏幕组，DMS 向 display manager 的客户端报告变化。非系统应用返回 `DM_ERROR_NOT_SYSTEM_APP` | `StopMirror()` |
| `DisableMirror()` | `MirrorOfVirtualScreenTest`：`EndsEveryMirrorOfAVirtualScreen`、`ChangesNothingWhenAMirrorIsAllowedAgain`、`AnswersErrorToACallerThatIsNotASystemApplicationForTurningMirrorsOff` | 返回 `DM_OK`。内置屏幕显示在虚拟屏上时，关闭全部镜像使虚拟屏离开屏幕组，DMS 向 display manager 的客户端报告变化。再次允许镜像不改变现状。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP`，镜像保持不变 | `DisableMirror()` |
| `MakeExpand()` | `ScreenMirrorTest`：`LaysTheSecondScreenOutBesideTheBuiltInScreen`、`AnswersTheScreensOfAGroupToTheScreensInIt`、`PutsTheBuiltInScreenInTheGroupWhenAClientNamesTheSecondScreenOnly`、`AnswersErrorForALayoutWithoutAScreenOrWithoutAPlaceForAScreen`、`AnswersErrorForALayoutOfTheBuiltInScreenOnly`、`AnswersErrorToACallerThatIsNotASystemApplicationForALayout`、`LetsTheDaemonOfTheDebuggingConnectionLayScreensOut` | 把两块屏幕并排布局时返回 `DM_OK`，DMS 用两块屏幕组成屏幕组，输出参数是组的编号，`GetScreenGroupInfoById()` 用组内任意一块屏幕的编号都能查到这个组，DMS 把第二块屏幕的位置传给 RenderService，并向 display manager 的客户端报告这个组。只给出第二块屏幕的位置时，DMS 仍然把内置屏幕放进组里。屏幕数与位置数不一致、没有屏幕、只布局内置屏幕时返回 `DM_ERROR_INVALID_PARAM` 或者 `DM_ERROR_NULLPTR`，不组成屏幕组。非系统应用返回 `DM_ERROR_NOT_SYSTEM_APP`；hdcd 返回 `DM_OK` | `MakeExpand()` |
| `StopExpand()` | `ScreenMirrorTest`：`EndsTheLayoutOfTheSecondScreenBesideTheBuiltInScreen`、`AnswersSuccessWhenNoScreenIsLaidOut`、`AnswersErrorToACallerThatIsNotASystemApplicationForTheEndOfALayout` | 结束第二块屏幕的布局后返回 `DM_OK`，`GetScreenInfoById()` 回答这块屏幕时不再带屏幕组，DMS 向 display manager 的客户端报告变化。结束一个不存在的屏幕的布局，或者没有屏幕被布局时，返回 `DM_OK`，不报告。非系统应用返回 `DM_ERROR_NOT_SYSTEM_APP` | `StopExpand()` |

多个屏幕的用法，位于 `test/multi_screen_mode_test.cpp`。`MultiScreenModeOnPhoneTest` 的设备是带第二块屏幕的手机；`MultiScreenModeTest` 的设备是 PC，第二块屏幕从接入时起显示自己的内容：

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `SetMultiScreenMode()` | `MultiScreenModeOnPhoneTest`：`AnswersErrorForTheModeOfTwoScreensOnAPhone`、`AnswersErrorToACallerThatIsNotASystemApplicationForTheModeOfTwoScreens`、`LetsTheDaemonOfTheDebuggingConnectionSetTheModeOfTwoScreens`；`MultiScreenModeTest`：`AnswersTheSecondScreenAsAScreenThatShowsSomethingOfItsOwn`、`ShowsTheSecondScreenAsAMirrorOfTheMainScreen`、`ReportsThatTheSecondScreenShowsAnotherScreenNow`、`AnswersErrorForTheModeOfAScreenThatDoesNotExist`、`LetsTheDaemonOfTheDebuggingConnectionSetTheModeOfTwoScreensOnAPC`、`AnswersSuccessWhenTheMainScreenIsUsedOnItsOwn`、`AnswersSuccessWhenAClientNamesTwoScreensAgain`、`AnswersSuccessWhenTheSecondScreenShowsItsOwnContentAgain`、`AnswersSuccessWithoutANewReportForAMirrorOfAScreenThatShowsTheMainScreen`、`ReportsNoScreenThatShowsAnotherScreenWhenACreatedScreenIsFinished` | 手机不在“显示自己的内容”和“显示主屏幕”之间切换，返回 `DM_ERROR_INVALID_MODE_ID`。PC 上第二块屏幕从接入时起就显示自己的内容（`GetScreenCombination()` 回答 `SCREEN_EXTEND`）。让它显示主屏幕时返回 `DM_OK`：DMS 报告第二块屏幕的会话断开，告诉 SceneBoard 客户端两块屏幕是镜像关系，向 display manager 的客户端报告第二块屏幕改为显示另一块屏幕，`GetScreenCombination()` 从此回答 `SCREEN_MIRROR`。让它重新显示自己的内容时返回 `DM_OK`，DMS 要求 SceneBoard 客户端重新创建主屏幕的会话，并报告变化。只使用主屏幕时返回 `DM_OK`。屏幕不存在时返回 `DM_ERROR_INVALID_MODE_ID`。非系统应用返回 `DM_ERROR_NOT_SYSTEM_APP`；hdcd 可以设置。第二块屏幕已经显示主屏幕时再请求一次镜像，DMS 返回 `DM_OK`，不再报告第二块屏幕改为显示另一块屏幕 | `SetMultiScreenMode()`、`CheckMultiScreen()`、`SetMultiScreenModeInner()`、`HasSameScreenCastInfo()` |
| `SetMultiScreenRelativePosition()` | `MultiScreenModeOnPhoneTest`：`LaysTheSecondScreenOutWhereItTouchesTheBuiltInScreen`、`LaysTheSecondScreenOutBelowTheBuiltInScreen`、`AnswersErrorForPlacesWhereTheScreensDoNotTouch`、`AnswersErrorForThePlaceOfAScreenThatDoesNotExist`、`AnswersErrorToACallerThatIsNotASystemApplicationForThePlaceOfAScreen` | 说明第二块屏幕在内置屏幕的右侧或者下方时返回 `DM_OK`，DMS 把两块屏幕的位置传给 RenderService。两块屏幕不相接或者只在一个角相接时返回 `DM_ERROR_INVALID_PARAM`，屏幕不存在时返回 `DM_ERROR_NULLPTR`，这几种情况都不向 RenderService 传位置。非系统应用返回 `DM_ERROR_NOT_SYSTEM_APP` | `SetMultiScreenRelativePosition()` |
| `QueryMultiScreenCapture()` | `MultiScreenModeOnPhoneTest`：`AnswersThatAPhoneDoesNotCaptureSeveralScreensAtOnce`、`AnswersErrorForCapturingAScreenThatDoesNotExist`、`AnswersErrorToACallerThatIsNotASystemApplicationForCapturingSeveralScreens`；`MultiScreenModeTest`：`AnswersThatAPCDoesNotCaptureSeveralScreensAtOnce` | 手机和 PC 都不同时截取多块屏幕，返回 `DM_ERROR_DEVICE_NOT_SUPPORT`，不改动调用方传入的内容。屏幕不存在时返回 `DM_ERROR_INVALID_PARAM`。非系统应用返回 `DM_ERROR_NOT_SYSTEM_APP` | `QueryMultiScreenCapture()` |
| `SetDefaultMultiScreenModeWhenSwitchUser()`、`NotifyExtendScreenCreateFinish()`、`NotifyExtendScreenDestroyFinish()` | `MultiScreenModeOnPhoneTest`：`ChangesNothingWhenTheDefaultModeIsSetOnAPhone`、`ReportsNothingToTheDisplayManagerClientsWhenACreatedScreenIsFinishedOnAPhone`；`MultiScreenModeTest`：`ShowsTheSecondScreenAsAMirrorAfterAUserSwitch`、`ReportsTheScreensThatAreInUseWhenACreatedScreenIsFinished`、`ReportsNothingAboutAScreenOfAPCToACallerThatIsNotASystemApplication` | 手机上设置用户切换后的默认模式没有作用，说设备的屏幕已经创建也不报告。PC 上，用户切换后的默认模式使第二块屏幕成为主屏幕的镜像。说设备的屏幕已经创建时，DMS 把使用中的、不显示其它屏幕内容的屏幕报告给 display manager 的客户端，报告的内容包括屏幕发生了变化和 display 的大小发生了变化；第二块屏幕正显示主屏幕时，只报告主屏幕。这三个接口只检查调用方是否为系统应用或者 hdcd，非系统应用调用时不报告 | `SetDefaultMultiScreenModeWhenSwitchUser()`、`NotifyExtendScreenCreateFinish()`、`NotifyExtendScreenDestroyFinish()` |

窗口的镜像，位于 `test/window_mirror_test.cpp`。SceneBoard 客户端的 mock 回答每个窗口的 Surface，用例据此检查 DMS 传给 RenderService 的录制配置：

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `MakeWindowMirror()` | `WindowMirrorTest`：`AnswersSuccessForAMirrorOfTwoWindows`、`AsksTheSceneBoardForTheSurfacesOfEachWindow`、`PassesTheSurfacesAndTheIdsOfTheWindowsToRenderService`、`PassesTheSurfacesOfTheInnerWindowsToRenderServiceApart`、`RegistersAListenerForTheWindowsWithTheSceneBoard`、`AnswersErrorForAMirrorWithoutAWindowOrWithoutAScreen`、`AnswersErrorForAMirrorOnAScreenThatDoesNotExist`、`AnswersErrorForAWindowTheSceneBoardKnowsNoSurfaceOf`、`MirrorsTheWindowsTheSceneBoardKnowsSurfacesOf`、`AnswersErrorForAWindowIdLargerThanAnIdOfTheWindowManager`、`AnswersErrorForMoreWindowsThanAMirrorMayHave`、`AnswersErrorForTwoWindowsWhoseMainScreenDoesNotExist`、`AnswersErrorToACallerThatIsNotASystemApplication`、`LetsTheDaemonOfTheDebuggingConnectionMakeAMirror` | 让虚拟屏显示几个窗口时返回 `DM_OK`。DMS 向 SceneBoard 客户端询问每个窗口的 Surface，每个窗口询问一次，并向 RenderService 传一份录制配置：主窗口的 Surface、它们的窗口编号，以及不属于主窗口的 Surface（子窗口的 Surface 单独列出）。DMS 请 SceneBoard 客户端在这些窗口的 Surface 变化时通知它。窗口号为空、屏幕号为空、屏幕不存在、窗口号超出窗口管理器使用的范围、窗口多于一个镜像可包含的数量时返回 `DM_ERROR_INVALID_PARAM` 或者 `DM_ERROR_NULLPTR`。SceneBoard 客户端不知道某个窗口的 Surface 时，DMS 只镜像知道 Surface 的窗口，一个都不知道时返回错误，也不登记监听者。非系统应用返回 `DM_ERROR_NOT_SYSTEM_APP`；hdcd 返回 `DM_OK` | `MakeWindowMirror()`、`CheckWindowMirrorParams()`、`ConvertWindowIdsToSurfaceNodeIds()` |
| `UpdateWindowMirror()` | `WindowMirrorTest`：`PassesTheNewWindowsOfAMirrorToRenderService`、`ListensForTheNewWindowsOfAMirror`、`AnswersErrorForAnUpdateWithoutAWindowOrWithoutAScreen` | 改变虚拟屏显示的窗口后返回 `DM_OK`，DMS 向 RenderService 传新的录制配置，并请 SceneBoard 客户端通知新窗口的 Surface 的变化。没有窗口或者没有屏幕时返回 `DM_ERROR_INVALID_PARAM`，屏幕不存在时返回 `DM_ERROR_NULLPTR` | `UpdateWindowMirror()` |
| `StopWindowMirror()` | `WindowMirrorTest`：`TakesTheRecordOffTheScreenWhenAMirrorEnds`、`StopsListeningForTheWindowsWhenTheLastMirrorEnds`、`KeepsListeningForTheWindowsOfTheMirrorsThatRemain`、`AnswersErrorForTheEndOfAMirrorThatNamesNoScreen`、`AnswersSuccessForTheEndOfAMirrorOfAScreenThatShowsNoWindows`、`AnswersErrorToACallerThatIsNotASystemApplication` | 结束镜像后返回 `DM_OK`，DMS 向 RenderService 传一份没有窗口的录制配置。最后一个镜像结束时，DMS 请 SceneBoard 客户端停止通知；还有其它镜像时，只通知剩余镜像的窗口。屏幕号为空时返回 `DM_ERROR_INVALID_PARAM`。结束一个不显示窗口的屏幕或者不存在的屏幕的镜像时返回 `DM_OK`，不与 SceneBoard 客户端联系。非系统应用返回 `DM_ERROR_NOT_SYSTEM_APP` | `StopWindowMirror()` |

折叠（接口清单第 4.8 节），<!-- GEN:tests:of:fold -->共 53 个，位于 `test/fold_screen_test.cpp`<!-- /GEN -->。这一组的 19 条声明都已经有用例。<!-- GEN:tests:processes:fold -->其中 21 个用例在手机的进程中运行，32 个在折叠屏设备的进程中运行<!-- /GEN -->，见第 7.5 节。折叠屏设备是只有一个 display 的折叠屏；DMS 在这台设备上不使用 `FoldScreenController`，而使用 `FoldScreenBaseController` 和进程级的策略 `FoldScreenBasePolicy`。

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `IsFoldable()`、`GetSuperFoldStatus()`、`GetTentModeStatus()` | `FoldStatusOnPhoneTest`：`AnswersThatTheDeviceDoesNotFold`；`FoldStatusOnFoldDeviceTest`：`AnswersThatTheDeviceFolds` | 手机上 `IsFoldable()` 返回 false。折叠屏设备上返回 true；开机后SuperFold 状态和帐篷模式的状态都是 `UNKNOWN` | `IsFoldable()`、`GetSuperFoldStatus()`、`GetTentModeStatus()` |
| `GetFoldStatus()`、`GetFoldDisplayMode()` | `FoldStatusOnFoldDeviceTest`：`ReportsTheFoldStatusWhenTheDeviceMoves`、`ReportsTheAngleWhenTheDeviceMovesWithinAFoldStatus`；`FoldDisplayModeOnFoldDeviceTest`：`TheDisplayModeFollowsTheFoldStatus` | 折叠屏设备上，DMS 由霍尔传感器和角度传感器的数据得出折叠状态：角度不超过 70 度是 `FOLDED`，71 到 130 度是 `HALF_FOLD`，从 140 度起是 `EXPAND`。开机时折叠状态和显示模式都是 `UNKNOWN`。设备展开时显示模式是 `FULL`，折叠时是 `MAIN`。折叠状态变化时，DMS 向 SceneBoard 客户端报告 `OnFoldStatusChangedReportUE`、`OnFoldPropertyChange` 和 `OnUpdateFoldDisplayMode`，向 agent 报告 `NotifyFoldStatusChanged`、`NotifyFoldAngleChanged` 和 `NotifyDisplayModeChanged`。折叠状态不变、只有角度变化时，只报告 `NotifyFoldAngleChanged` | `SensorFoldStateMgr`、`FoldScreenBasePolicy::SetFoldStatus()`、`GetFoldStatus()`、`GetFoldDisplayMode()` |
| `SetFoldDisplayMode()` | `FoldStatusOnPhoneTest`：`IgnoresSetFoldDisplayMode`；`FoldDisplayModeOnFoldDeviceTest`：`SetFoldDisplayModeChangesTheDisplayMode`、`SetFoldDisplayModeIsRefusedWhileTheScreenSwitches`、`TheDisplayModeAskedForDuringASwitchIsSetWhenTheSwitchEnds`、`SetFoldDisplayModeToTheRunningModeDoesNotSwitchTheScreen`、`SetFoldDisplayModeAnswersAModeThatTheDeviceHasNoDisplayFor`、`NotifyFoldToExpandCompletionEndsTheSwitchOfTheScreen` | 手机上没有作用。这个接口没有返回值。折叠屏设备上，`MAIN` 和 `FULL` 使 DMS 切换屏幕：调用返回时 `GetFoldDisplayMode()` 已经是新值，DMS 告诉 SceneBoard 客户端显示哪一块屏幕，并报告一次 `OnFoldPropertyChange`。切换进行期间再设置时不切换屏幕，`GetFoldDisplayMode()` 仍然是正在切换到的模式，DMS 记住新要求的模式，切换结束时执行；设置成正在切换到的模式不切换屏幕，也不阻塞下一次设置。设备报告切换结束后，这次切换结束。`SUB`、`COORDINATION` 和 `GLOBAL_FULL` 也被接受：`GetFoldDisplayMode()` 回答这个模式，DMS 报告给两个监听者，没有属性变化，见第 12 节第 8 项 | `SetFoldDisplayMode()`、`SetFoldDisplayModeInner()`、`FoldScreenBasePolicy::CheckDisplayModeChange()`、`ClaimModeChangeRunning()`、`ChangeScreenDisplayModeInner()`、`DispatchDisplayMode()` |
| `SetFoldDisplayModeFromJs()` | `FoldStatusOnPhoneTest`：`SetFoldDisplayModeFromJsAnswersInvalidModeId`、`RequestsAnswerNotSystemAppToACallerThatIsNotASystemApplication`；`FoldDisplayModeOnFoldDeviceTest`：`SetFoldDisplayModeFromJsChangesTheDisplayMode`、`SetFoldDisplayModeFromJsWithTheReasonBackSelfieTellsTheSceneBoard`、`SetFoldDisplayModeFromJsAcceptsAnUnknownMode`、`SetFoldDisplayModeFromJsAcceptsHdcd`、`RequestsAnswerNotSystemAppToACallerThatIsNotASystemApplication` | 手机上返回 `DM_ERROR_INVALID_MODE_ID`。折叠屏设备上，`MAIN` 和 `FULL` 的结果与 `SetFoldDisplayMode()` 相同；模式为 `UNKNOWN` 时也返回 `DM_OK`，显示模式成为 `UNKNOWN`。原因是后置自拍（`backSelfie`）时返回 `DM_OK`，并向 SceneBoard 客户端报告 `OnCameraBackSelfieChanged(0, true)`。hdcd 调用返回 `DM_OK`；非系统应用返回 `DM_ERROR_NOT_SYSTEM_APP` | `SetFoldDisplayModeFromJs()`、`UpdateCameraBackSelfie()` |
| `SetFoldStatusLocked()`、`SetFoldStatusLockedFromJs()`、`SetFoldStatusExpandAndLocked()`、`SetLandscapeLockStatus()` | `FoldStatusOnPhoneTest`：`IgnoresTheLocksOfTheFoldStatus`、`SetFoldStatusLockedFromJsAnswersOk`、`RequestsAnswerNotSystemAppToACallerThatIsNotASystemApplication`；`FoldStatusLockOnFoldDeviceTest`：`SetFoldStatusLockedKeepsTheDisplayModeWhenTheDeviceFolds`、`SetFoldStatusLockedFromJsLocksTheFoldStatus`、`TheDisplayModeFollowsTheFoldStatusAgainAfterTheUnlock`、`SetFoldStatusLockedIgnoresACallerThatIsNotASystemApplication`、`SetFoldStatusLockedAcceptsHdcd`、`TheDisplayModeWaitsForTheNextChangeOfTheFoldStatusAfterTheUnlock` | 手机上四个接口都没有作用，`SetFoldStatusLockedFromJs()` 返回 `DM_OK`。折叠屏设备上，锁定折叠状态后，设备折叠时显示模式保持不变，折叠状态照常变化并被报告。解锁后显示模式再次跟随折叠状态，但不随设备当前的姿态改变，而是等折叠状态下一次变化时才改变，见第 12 节第 7 项。`SetFoldStatusLockedFromJs()` 返回 `DM_OK`，对非系统应用返回 `DM_ERROR_NOT_SYSTEM_APP`。`SetFoldStatusLocked()` 没有返回值，对非系统应用不起作用，对 hdcd 起作用。`SetFoldStatusExpandAndLocked()` 和 `SetLandscapeLockStatus()` 只在手机上验证了没有作用 | `SetFoldStatusLocked()`、`SetFoldStatusLockedFromJs()`、`FoldScreenBasePolicy::LockDisplayStatus()` |
| `ForceSetFoldStatusAndLock()`、`RestorePhysicalFoldStatus()` | `FoldStatusOnPhoneTest`：`ForceSetFoldStatusAndLockAnswersNullptr`、`RestorePhysicalFoldStatusAnswersNullptr`、`RequestsAnswerNotSystemAppToACallerThatIsNotASystemApplication`；`FoldStatusForceOnFoldDeviceTest`：`ForceSetFoldStatusAndLockAnswersOkAndSetsTheFoldStatus`、`TheForcedFoldStatusStaysWhileTheDeviceMoves`、`RestorePhysicalFoldStatusAnswersTheFoldStatusOfTheDevice`、`RestorePhysicalFoldStatusAnswersOkWhenNoStatusIsForced`、`TheForcedFoldStatusIsForgottenWhenTheDeviceIsRestored`、`ForceSetFoldStatusAndLockIsRefusedWhileTheScreenSwitches`、`ForceSetFoldStatusAndLockRefusesAStatusThatIsNoFoldStatus`、`ForceSetFoldStatusAndLockAcceptsHalfFolded` | 手机上返回 `DM_ERROR_NULLPTR`。折叠屏设备上，`ForceSetFoldStatusAndLock(FOLDED)` 返回 `DM_OK`：折叠状态成为 `FOLDED`，显示模式成为 `MAIN`，DMS 报告 `NotifyFoldStatusChanged(FOLDED)`；设备移动时，强制的状态保持不变。`RestorePhysicalFoldStatus()` 返回 `DM_OK`，DMS 报告设备实际的折叠状态，之后状态重新跟随传感器；没有强制的状态时返回 `DM_OK`，不报告。屏幕切换进行期间两者都返回 `DM_ERROR_DISPLAY_MODE_SWITCH_PENDING`。`UNKNOWN` 不是可以强制的状态，返回 `DM_ERROR_DEVICE_NOT_SUPPORT`；`HALF_FOLD` 可以强制，显示模式是 `FULL`。非系统应用返回 `DM_ERROR_NOT_SYSTEM_APP` | `ForceSetFoldStatusAndLock()`、`RestorePhysicalFoldStatus()`、`FoldScreenBaseController::ForceSetFoldStatusAndLock()` |
| `NotifyFoldToExpandCompletion()` | `FoldStatusOnPhoneTest`：`NotifyFoldToExpandCompletionTellsTheSceneBoardWhichScreenIsShown`、`NotifyFoldToExpandCompletionIgnoresACallerThatIsNotASystemApplication`、`NotifyFoldToExpandCompletionAcceptsHdcd`；`FoldDisplayModeOnFoldDeviceTest`：`NotifyFoldToExpandCompletionEndsTheSwitchOfTheScreen` | 参数为 true 时，DMS 告诉 SceneBoard 客户端显示展开时的屏幕（`SetDisplayNodeScreenId(0, 0)`）；为 false 时显示折叠时的屏幕（`SetDisplayNodeScreenId(0, 5)`）。非系统应用调用时没有作用；hdcd 调用有效。折叠屏设备上，参数为 true 的调用结束一次屏幕的切换 | `NotifyFoldToExpandCompletion()` |
| `UpdateSuperFoldAvailableArea()`、`UpdateSuperFoldExpandAvailableArea()`、`GetExpandAvailableArea()` | `FoldStatusOnPhoneTest`：`UpdateSuperFoldAvailableAreaTellsTheClientsTheArea`、`UpdateSuperFoldAvailableAreaIgnoresAnUnknownScreen`、`UpdateSuperFoldAvailableAreaIgnoresACallerThatIsNotASystemApplication`、`UpdateSuperFoldAvailableAreaAcceptsHdcd`、`UpdateSuperFoldExpandAvailableAreaSetsTheAreaThatGetExpandAvailableAreaAnswers`、`UpdateSuperFoldExpandAvailableAreaIgnoresACallerThatIsNotASystemApplication` | `UpdateSuperFoldAvailableArea()` 使 DMS 向 display manager 的客户端报告 `NotifyAvailableAreaChanged(区域, 屏幕号)`；区域与上次相同时不报告。屏幕不存在或者调用方是非系统应用时没有作用；hdcd 调用有效。`UpdateSuperFoldExpandAvailableArea()` 没有报告，对非系统应用没有作用，设置的区域用 `GetExpandAvailableArea()` 读回 | `UpdateSuperFoldAvailableArea()`、`UpdateSuperFoldExpandAvailableArea()`、`GetExpandAvailableArea()` |
| `GetCurrentFoldCreaseRegion()`、`GetLiveCreaseRegion()` | `FoldStatusOnPhoneTest`：`AnswersNoCreaseRegion`；`FoldStatusOnFoldDeviceTest`：`AnswersTheCreaseRegionOfTheDevice`；`FoldDisplayModeOnFoldDeviceTest`：`AnswersTheLiveCreaseRegionWhileTheDeviceIsOpen` | 手机上没有折痕区域。折叠屏设备上，`GetCurrentFoldCreaseRegion()` 回答产品代码为单 display 折叠屏内置的区域，位置和大小是 `(0, 1194, 1828, 196)`。`GetLiveCreaseRegion()` 在显示模式为 `FULL` 时回答启动参数 `const.display.foldscreen.crease_region` 中的区域 `(0, 1064, 2496, 171)`，为 `MAIN` 时没有区域 | `FoldCreaseRegionController::GetCurrentFoldCreaseRegion()`、`GetLiveCreaseRegion()` |
| `MakeUniqueScreen()` | `FoldStatusOnPhoneTest`：`MakeUniqueScreenAnswersNullptrForAScreenThatIsNotAMirror`、`MakeUniqueScreenAnswersInvalidParamWhenNoScreenIsNamed`、`MakeUniqueScreenAnswersNotSystemAppToACallerThatIsNotASystemApplication`；`FoldStatusOnFoldDeviceTest`：`MakeUniqueScreenAnswersNullptrForAScreenThatIsNotAMirror` | 屏幕不在镜像中时返回 `DM_ERROR_NULLPTR`。没有指定屏幕时返回 `DM_ERROR_INVALID_PARAM`。非系统应用返回 `DM_ERROR_NOT_SYSTEM_APP` | `MakeUniqueScreen()` |

写折叠屏这一组时确认的行为：

1. **传感器的回调在屏幕 5 接入时登记。** 折叠屏设备有屏幕 0（展开时的屏幕）和屏幕 5（折叠时的屏幕）。DMS 在接入的屏幕是屏幕 5 时才登记霍尔传感器和角度传感器的回调。收到霍尔传感器的数据之前，角度数据被丢弃；霍尔传感器的数值与上一次相同时，DMS 不重新判断折叠状态。
2. **切换屏幕不是同步完成的。** `SetFoldDisplayMode()` 返回时切换正在进行，见第 6.3 节。切换结束前，DMS 一直回答正在切换到的模式；切换期间要求的模式在切换结束时执行。
3. **DMS 不检查显示模式是否适用于设备。** 在只有一个 display 的折叠屏上，`SUB`、`COORDINATION` 和 `GLOBAL_FULL` 也被接受并报告，见第 12 节第 8 项。

这一组中还没有用例的分支：

- `SetFoldDisplayModeFromJs()` 的原因 `exitBackSelfie` 和 `exitCoordinationMode`。
- 帐篷模式（`DM_ERROR_NOT_SUPPORT_COOR_WHEN_TENTMODE`）。
- 双 display 的折叠屏、外屏折叠的折叠屏和SuperFold 折叠屏这三种设备。测试程序的设备表目前只有单 display 的折叠屏。

显示信息的其余查询（接口清单第 4.1 节），<!-- GEN:tests:of:display-info-query -->共 30 个，位于 `test/display_query_test.cpp`<!-- /GEN -->。这一组的 18 条声明都已经有用例：`GetDefaultDisplayInfo()`、`GetDisplayInfoById()` 的两个声明、`GetDisplayInfoByScreen()` 和 `GetAllDisplayIds()` 的用例见前面的“显示的信息”，`GetExpandAvailableArea()` 的用例见“折叠”，其余的如下。

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `GetVisibleAreaDisplayInfoById()` | `VisibleAreaDisplayInfoTest`：`AnswersTheDisplay`、`AnswersNothingForADisplayThatDoesNotExist`、`AnswersTheDisplayWithTheHookOfTheClient` | 查询 display 0 时返回它的信息。display 不存在时返回空。调用方为这个 display 设置了显示 hook 时，返回的信息是 hook 中的值 | `GetVisibleAreaDisplayInfoById()`、`HookDisplayInfoByUid()` |
| `GetPrimaryDisplayInfo()`、`GetPrimaryDisplayId()` | `PrimaryDisplayInfoTest`：`AnswersTheBuiltInDisplay`、`StaysTheBuiltInDisplayWhenAVirtualScreenExists`、`AnswersTheDisplayWithTheHookOfTheClient`；`PrimaryDisplayIdTest`：`AnswersTheBuiltInDisplay`、`StaysTheBuiltInDisplayWhenAVirtualScreenExists`、`AnswersNoDisplayToAClientThatIsNotASystemApplication` | 手机上的主 display 是内置屏幕的 display 0，存在虚拟屏时仍然是它。`GetPrimaryDisplayInfo()` 对设置了显示 hook 的调用方返回 hook 中的值。`GetPrimaryDisplayId()` 对非系统应用返回 `SCREEN_ID_INVALID` | `GetPrimaryDisplayInfo()`、`GetPrimaryDisplayId()` |
| `GetAllDisplayPhysicalResolution()` | `PhysicalResolutionTest`：`AnswersThePhysicalSizeOfTheBuiltInScreen` | 返回一项，是内置屏幕的物理尺寸，不属于任何折叠显示模式 | `GetAllDisplayPhysicalResolution()` |
| `GetDisplayCapability()` | `DisplayCapabilityTest`：`AnswersTheCapabilityOfAPhone` | 返回 `DM_OK`，文本是 JSON 格式的一个列表，其中一项说明手机的屏幕可以有的旋转和方向，折叠屏的类型为无 | `GetDisplayCapability()` |
| `GetScreenAreaOfDisplayArea()` | `ScreenAreaOfDisplayAreaTest`：`AnswersTheSameAreaForAScreenThatShowsTheDisplayAsItIs`、`MapsTheAreaByItsPlaceInTheDisplay`、`AnswersAnErrorForAnAreaOutsideOfTheDisplay`、`AnswersAnErrorForADisplayThatDoesNotExist`、`AnswersNotSystemAppToAClientThatIsNotASystemApplication` | 返回 `DM_OK`，输出的屏幕号是 display 所在的屏幕，输出的区域是 display 上的这块区域在屏幕上占的部分。屏幕原样显示 display 时，两部分相同；display 被旋转之后，区域按它在 display 中的位置映射，即保持它与 display 各边的相对位置。区域不在 display 之内时返回 `DM_ERROR_INVALID_PARAM`。display 不存在时返回 `DM_ERROR_NULLPTR`。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP` | `GetScreenAreaOfDisplayArea()` |
| `GetAvailableArea()` | `AvailableAreaQueryTest`：`AnswersTheWholeDisplayWhileTheSceneBoardReportedNoArea`、`AnswersTheAreaThatTheSceneBoardReported`、`AnswersAnErrorForADisplayThatDoesNotExist` | SceneBoard 还没有报告可用区域时返回 `DM_OK`，区域是整个 display；报告之后是报告的区域。display 不存在时返回 `DM_ERROR_NULLPTR` | `GetAvailableArea()` |
| `GetCutoutInfo()`，两个声明 | `CutoutInfoTest`：`AnswersACutoutInformationWithNoCutout`、`AnswersNothingForADisplayThatDoesNotExist`、`AnswersACutoutInformationForASizeAndARotation`、`AnswersNothingForASizeAndARotationOfADisplayThatDoesNotExist` | 查询 display 0 时返回一个不含刘海的信息。display 不存在时返回空。带宽、高和旋转角度的声明与此相同 | `GetCutoutInfo()`、`GetScreenCutoutInfo()` |
| `GetRoundedCorner()` | `RoundedCornerTest`：`LeavesTheRadiusAsItIsForAScreenWithoutRoundedCorners`、`AnswersAnErrorForADisplayThatDoesNotExist` | 返回 `DM_OK`，不改调用方传入的圆角半径，因为产品的配置没有设置圆角。display 不存在时返回 `DM_ERROR_DEVICE_NOT_SUPPORT` | `GetRoundedCorner()`、`GetDeviceRadiusFormConfig()` |
| `GetDensityInCurResolution()` | `DensityInResolutionTest`：`AnswersTheDensityThatTheDisplayInformationNames`、`AnswersAnErrorForAScreenThatDoesNotExist` | 返回 `DM_OK`，密度与 display 信息中的密度相同。屏幕不存在时返回 `DM_ERROR_NULLPTR` | `GetDensityInCurResolution()` |
| `GetBrightnessInfo()` | `BrightnessInfoTest`：`AnswersWhatRenderServiceSaysAboutTheScreen`、`AnswersAnErrorWhenRenderServiceFails`、`AnswersAnErrorForADisplayThatDoesNotExist` | 返回 `DM_OK`，亮度信息是 RenderService 对 `GetBrightnessInfo` 的回答。RenderService 不能回答时返回 `DM_ERROR_ILLEGAL_PARAM`。display 不存在时返回 `DM_ERROR_ILLEGAL_PARAM`，不询问 RenderService。这个接口不检查调用方，见第 12 节第 31 项 | `GetBrightnessInfo()` |

截图与录制（接口清单第 4.3 节），<!-- GEN:tests:of:snapshot -->共 34 个，位于 `test/snapshot_test.cpp`<!-- /GEN -->。这一组的 8 条声明都已经有用例。截图由 RenderService 完成，DMS 向它发出 `TakeSurfaceCapture`；用例用 `RsStub::SetResult("TakeSurfaceCapture", 0)` 使拍摄失败。需要截屏权限的用例继承 `VirtualScreenTestBase`，调用方持有 `ohos.permission.CAPTURE_SCREEN`。

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `GetDisplaySnapshot()` | `DisplaySnapshotTest`：`AnswersAPictureOfTheDisplay`、`AnswersAPictureTakenWithDma`、`AnswersNoPictureWhenRenderServiceDoesNotTakeIt`、`AnswersNoPictureForADisplayThatDoesNotExist`、`TellsTheSceneBoardAndTheListenersAboutThePicture`；`SnapshotWithoutPermissionTest`：`AnswersNoPermissionToASystemApplicationThatMayNotCaptureTheScreen`、`AnswersNotSystemAppToAnApplicationThatIsNotASystemApplication`、`TakesAPictureForAnApplicationThatTheUserAllowedToTakePictures` | 返回 RenderService 拍摄的图片。DMS 请求时不要求 HDR，`isUseDma` 原样传给 RenderService。拍摄之后，DMS 告诉 SceneBoard 客户端截取了哪个屏幕（`OnScreenshot`），向 display manager 的客户端报告 `NotifyCaptureStatusChanged(true)`。RenderService 拍不到时返回空。display 不存在时返回空，不请求 RenderService。没有截屏权限的系统应用得到空图片和 `DM_ERROR_NO_PERMISSION`；非系统应用得到 `DM_ERROR_NOT_SYSTEM_APP`；被用户在系统中允许截屏的非系统应用可以拍摄 | `GetDisplaySnapshot()`、`CheckCallingPermission()`、`ScreenSession::GetScreenSnapshot()` |
| `GetDisplayHDRSnapshot()` | `DisplayHdrSnapshotTest`：`AnswersTwoPicturesOfTheDisplay`、`AnswersNoPicturesWhenRenderServiceDoesNotTakeThem`；`SnapshotWithoutPermissionTest`：`AnswersNoPermissionToASystemApplicationThatMayNotCaptureTheScreenForHdr` | 返回两张图片：亮度保持原样的一张和亮部的一张。RenderService 拍不到时返回两个空指针。系统应用既没有截屏权限也没有录屏权限时，得到 `DM_ERROR_NO_PERMISSION` 和两个空指针 | `GetDisplayHDRSnapshot()`、`ScreenSession::GetScreenHDRSnapshot()` |
| `GetDisplaySnapshotWithOption()` | `DisplaySnapshotWithOptionTest`：`TakesThePictureWithDmaAndTheScaleAndThePartOfTheScreenThatTheClientNamed`、`LeavesOutTheSurfacesThatTheClientNamed`、`TellsTheSceneBoardAndTheListenersAboutThePictureByDefault`、`TellsNobodyAboutThePictureWhenTheClientDoesNotWantIt`；`SnapshotWithoutPermissionTest`：`AnswersNoPermissionToASystemAbilityWithoutThePermissionToCaptureTheScreen`、`AnswersNotSystemAppToAnApplicationThatIsNotASystemApplicationForAnOption` | 调用方在选项（`CaptureOption`）中指定 display、要截取的区域、缩放、不留入画面的 Surface 和是否通知。DMS 把区域映射到屏幕上，带着这些内容请求 RenderService。选项没有说不通知时，DMS 像 `GetDisplaySnapshot()` 一样通知 SceneBoard 客户端和监听者；要求不通知时不通知。系统服务也需要截屏权限，没有时得到 `DM_ERROR_NO_PERMISSION`；非系统应用得到 `DM_ERROR_NOT_SYSTEM_APP` | `GetDisplaySnapshotWithOption()`、`CalcRects()`、`checkCaptureParam()` |
| `GetDisplayHDRSnapshotWithOption()` | `DisplayHdrSnapshotWithOptionTest`：`AnswersTwoPicturesOfTheDisplay`、`TellsTheSceneBoardNothingWhenTheClientDoesNotWantIt`；`SnapshotWithoutPermissionTest`：`AnswersNoPermissionToASystemApplicationThatMayNotCaptureTheScreenForHdrOption` | 与 `GetDisplayHDRSnapshot()` 相同，另外按选项决定是否通知 SceneBoard 客户端。没有权限时得到 `DM_ERROR_NO_PERMISSION` | `GetDisplayHDRSnapshotWithOption()` |
| `GetScreenCapture()` | `ScreenCaptureTest`：`AnswersAPictureAndTellsTheSceneBoardWhoTookIt`、`LeavesOutTheSurfacesOfTheWindowsThatTheClientNamed`、`AnswersAnErrorWhenTheSceneBoardKnowsNoSurfaceForAWindow`、`AnswersNoPermissionToAClientThatTheUserDidNotAllowToTakePictures`、`AnswersInvalidParamWhenTheClientNamesNoDisplay`、`AnswersAnErrorWhenNoDisplayShowsWhatTheClientNamed` | 这个请求面向被用户允许截屏的应用。返回图片和 `DM_OK`，并告诉 SceneBoard 客户端是哪个应用截取了屏幕，以及是哪项权限允许的（`ScreenCaptureNotify`）。调用方指定不留入画面的窗口时，DMS 向 SceneBoard 客户端询问这些窗口的 Surface，传给 RenderService；SceneBoard 客户端不知道其中某个窗口的 Surface 时，返回 `DM_ERROR_INVALID_PARAM`，不截取。调用方没有截屏权限时返回 `DM_ERROR_NO_PERMISSION`。没有指定 display 时返回 `DM_ERROR_INVALID_PARAM`。指定的 display 不存在时返回 `DM_ERROR_SYSTEM_INNORMAL` | `GetScreenCapture()`、`checkCaptureParam()`、`ConvertWindowIdsToSurfaceNodeList()` |
| `GetSnapshotByPicker()` | `SnapshotByPickerTest`：`AnswersDeviceNotSupportWhileThePickerIsNotThere`、`AnswersNotSystemAppToAClientThatIsNotASystemApplication` | 用户在系统的一个扩展中选取要截取的区域。主机上没有这个扩展，DMS 无法向它询问区域，返回空图片和 `DM_ERROR_DEVICE_NOT_SUPPORT`。非系统应用得到 `DM_ERROR_NOT_SYSTEM_APP` | `GetSnapshotByPicker()`、`GetSnapshotArea()` |
| `IsCaptured()` | `CapturedStateTest`：`AnswersNoAtTheStart`、`AnswersYesWhileAVirtualScreenExists`、`AnswersNoAfterAPictureWasTaken` | 屏幕正被显示到别处时返回 true：存在虚拟屏时返回 true，虚拟屏销毁后返回 false。拍过一张截图之后仍然返回 false | `IsCaptured()`、`IsExtendMode()` |
| `IsCapturedByBundleNameList()` | `CapturedByApplicationTest`：`AnswersNoForAnEmptyList`、`AnswersYesForAnApplicationThatAVirtualScreenBelongsTo`、`AnswersNoWhenNoScreenBelongsToAnApplicationOfTheList` | 列表中的应用拥有虚拟屏时返回 true。列表为空、没有虚拟屏，或者列表中没有虚拟屏所属的应用时返回 false | `IsCapturedByBundleNameList()` |

这一组中还没有用例的分支：

- 截图扩展存在时 `GetSnapshotByPicker()` 的做法，主机上没有这个扩展，见第 11 节。
- `checkCaptureParam()` 中的两个分支：系统参数 `persist.edm.disallow_screenshot` 为 true 时返回 `DM_ERROR_NO_PERMISSION`，设备不支持截屏时返回 `DM_ERROR_DEVICE_NOT_SUPPORT`。
- 失败时错误码的值。`GetDisplaySnapshot()`、`GetDisplaySnapshotWithOption()` 和两个 HDR 接口在 display 不存在或者 RenderService 拍摄失败时不设置 `*errorCode`，调用方得到的仍是它传入的值。用例对这些情况只断言图片为空，见第 12 节第 37 项。

显示钩子（接口清单第 4.4 节），<!-- GEN:tests:of:hook -->共 14 个，位于 `test/display_hook_test.cpp`<!-- /GEN -->。这一组的 4 条声明都已经有用例。调用方是窗口管理服务，它替一个应用设置显示 hook，使这个应用查询到的 display 与实际的不同。显示 hook 对几个 display 查询接口的作用见前面的“显示的信息”，下面是用例对这几个接口本身的验证。

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `UpdateDisplayHookInfo()`、`GetDisplayHookInfo()`、`IsDisplayHookedByUid()` | `DisplayHookQueryTest`：`AnswersNoHookForAClientThatHasNone`、`AnswersTheHookOfAClient`、`AnswersNoHookForAnotherDisplay`、`AnswersNoHookAfterTheClientEndsIt`、`AnswersNoHookToAClientThatIsNotASystemApplication`、`AnswersNoHookForAnotherClient` | 被询问的应用没有设置显示 hook 时，`IsDisplayHookedByUid(uid)` 返回 false，`GetDisplayHookInfo()` 不改动调用方传入的信息。窗口管理服务为它设置了 display 0 的 hook 之后，返回 true，查询到的信息是 hook 的值；查询其它 display 的 hook 时不改动传入的信息。取消 hook 之后又返回 false。非系统应用调用时总是得到“没有 hook”，即使被询问的应用有 hook。查询的是指定的那个应用：被询问的应用没有 hook、另一个应用有时，返回 false | `UpdateDisplayHookInfo()`、`GetDisplayHookInfo()`、`IsDisplayHookedByUid()` |
| `UpdateAdaptiveResolutionHook()` | `AdaptiveResolutionTest`：`AnswersASmallerDisplayToTheHookedClient`、`AnswersTheActualDisplayAgainAfterTheHookEnds`、`KeepsTheActualDisplayForARatioThatIsNotValid`、`AnswersTheDensityOfTheHookWhenTheMetricsDoNotFollowTheRatio`、`ReportsTheChangedDisplayToTheDisplayManagerClients`、`ReportsNothingWhenTheHookSaysNotToTellTheClients`、`IgnoresAClientThatIsNotASystemApplication`、`AnswersTheActualDisplayToAClientWithoutTheHook` | SceneBoard 为一个应用设置自适应分辨率的 hook（比例为 0.8）之后，这个应用查询 display 时，宽、高和密度按比例缩小；其它应用得到的 display 不变。比例必须在 0 到 1 之间：为 1 或者为负数时，DMS 保持实际的 display。hook 指定密度不随比例变化时，密度取 hook 中的值。hook 要求通知客户端时，DMS 向 display manager 的客户端报告一次 display 的大小变化；要求不通知时不报告。非系统应用调用时不起作用。取消 hook 之后，这个应用又得到实际的 display | `UpdateAdaptiveResolutionHook()`、`IsAdaptiveScaleRatioValid()`、`NotifyDisplayChangedByUid()` |

显示 hook 对各个 display 查询接口的作用见前面的“显示的信息”；用例没有逐一覆盖 hook 中的每个字段，也没有覆盖一个客户端为几块屏幕分别设置 hook 的情况。

电源、状态与亮度（接口清单第 4.7 节），<!-- GEN:tests:of:power -->共 67 个，位于 `test/power_test.cpp`<!-- /GEN -->。这一组的 28 条声明都已经有用例。调用方是电源管理服务、息屏显示的服务和 JS 接口；电源管理服务和息屏显示的服务都是系统服务，用例用 `CallerScope(CallerKind::NATIVE_PROCESS)` 表示。这一组的请求大多没有返回值，或者只返回成功与否。DMS 的做法是向两个监听者报告电源事件，并请 RenderService 改变屏幕的电源状态。用例因此主要断言两件事：DMS 发给 RenderService 的电源状态（`SetScreenPowerStatus`，从 `RsStub` 的调用记录中读），以及两个监听者收到的报告。

手机上，亮屏和灭屏的请求经过屏幕状态机。用例开始时状态机处于 DMS 启动后的状态 `SCREEN_ON`，见第 8.2 节。它决定了下面几组用例的结果，例如亮屏状态下 `WakeUpBegin()` 仍然报告亮屏的开始，`SuspendBegin()` 之后可以用 `TryToCancelScreenOff()` 取消，`SetDisplayState()` 第一次之后再设置总是返回 false。不经过状态机的接口是 `SetScreenPowerById()`、`SetSpecifiedScreenPower()`、`SetScreenPowerForAll()` 和 `SetScreenPowerForSpecifiedId()`，它们直接把电源状态交给 RenderService。

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `WakeUpBegin()`、`WakeUpEnd()`，不带 display 号的声明 | `WakeUpTest`：`ReportsTheStartOfTheWakeUp`、`ReportsTheEndOfTheWakeUp`、`ReportsNothingWhileACollaboratingDeviceShowsTheScreen`、`AnswersNoToARequestToWakeUpForADream`、`EndsTheDreamWhenTheSceneBoardSaysThatThePictureIsReady`、`EndsTheDreamWhenTheTimeLimitOfTheWaitPasses`、`AnswersNoWhenTheSceneBoardSaysThatADreamStartsWhileTheDeviceLeavesIt`、`TakesTheRequestFromTheShellTool` | 电源管理服务报告亮屏开始（原因 `POWER_KEY`）时返回 true，DMS 向 display manager 的客户端报告 `NotifyDisplayPowerEvent(WAKE_UP, BEGIN)`，向 SceneBoard 客户端报告 `OnPowerStatusChanged(WAKE_UP, BEGIN, POWER_KEY)`。报告亮屏结束时返回 true，并报告 `WAKE_UP` 的结束。原因是屏幕由协同的设备显示（`COLLABORATION`）时，两个请求都返回 true，不报告。原因是进入屏保（`START_DREAM`）时返回 false，不报告。原因是离开屏保（`END_DREAM`）时，DMS 报告 `DISPLAY_END_DREAM` 的开始，然后等待 SceneBoard 客户端通过 `NotifyDisplayEvent(SCREEN_LOCK_END_DREAM)` 报告锁屏的画面已经准备好：等待期间收到这个报告时返回 true；等到时限时也返回 true；收到的是 `SCREEN_LOCK_START_DREAM` 时返回 false。hdcd 调用与电源管理服务相同 | `WakeUpBegin()`、`DoWakeUpBegin()`、`WakeUpEnd()`、`SessionDisplayPowerController` |
| `SuspendBegin()`、`SuspendEnd()` | `SuspendTest`：`ReportsTheStartOfTheSleep`、`ReportsTheEndOfTheSleep`、`ReportsNothingWhileACollaboratingDeviceShowsTheScreen`、`AnswersNoToARequestToSleepToLeaveADream`、`StartsTheDreamWhenTheSceneBoardSaysThatThePictureIsReady`、`StartsTheDreamWhenTheTimeLimitOfTheWaitPasses`、`AnswersNoWhenTheSceneBoardSaysThatADreamEndsWhileTheDeviceShowsIt` | 与亮屏的两个接口相对。报告灭屏开始时返回 true，并报告 `SLEEP` 的开始；报告灭屏结束时返回 true，并报告 `SLEEP` 的结束。原因为 `COLLABORATION` 时返回 true，不报告。原因是离开屏保（`END_DREAM`）时返回 false。原因是进入屏保（`START_DREAM`）时，DMS 报告 `DISPLAY_START_DREAM` 的开始，然后等待 `NotifyDisplayEvent(SCREEN_LOCK_START_DREAM)`，等待的三种结果与亮屏时相同 | `SuspendBegin()`、`DoSuspendBegin()`、`SuspendEnd()`、`SessionDisplayPowerController` |
| `WakeUpBegin()`、`WakeUpEnd()`、`SuspendBegin()`、`SuspendEnd()`，带 display 号的声明 | `PowerOfADisplayTest`：`ReportsTheWakeUpOfADisplay`、`ReportsTheEndOfTheWakeUpOfADisplay`、`ReportsTheSleepOfADisplay`、`ReportsTheEndOfTheSleepOfADisplay`、`AnswersNoForADisplayThatDoesNotExist` | 四个接口都返回 true，DMS 向 display manager 的客户端报告 `NotifySpecifiedDisplayPowerEvent(display, …)`，向 SceneBoard 客户端报告这个 display 的电源事件。display 不存在时四个接口都返回 false，不报告 | `screen_session_manager_display_power.cpp` 中的四个同名函数 |
| `TryToCancelScreenOff()` | `CancelScreenOffTest`：`AnswersNoWhileTheScreenIsNotBeingTurnedOff`、`CancelsTheSleepThatBegan`、`AnswersNoToACancellationThatFollowsACollaboratingScreenOff` | 屏幕没有正在熄灭时返回 false，不报告。`SuspendBegin(POWER_KEY)` 之后调用时返回 true，DMS 向 display manager 的客户端报告 `NotifyDisplayPowerEvent(DISPLAY_OFF_CANCELED, BEGIN)`。灭屏的原因是 `COLLABORATION` 时返回 false，不报告 | `TryToCancelScreenOff()` |
| `SetScreenPowerById()` | `ScreenPowerByIdTest`：`TurnsTheScreenOffAndOn`、`ReportsNothingAboutThePowerOfAScreen`、`AnswersNoForAStateThatIsNeitherOnNorOff` | 设置内置屏幕的电源状态后返回 true，DMS 把状态传给 RenderService，之后 `GetScreenPower()` 回答设置的值。DMS 不向两个监听者报告。状态既不是亮也不是灭时返回 false，不告诉 RenderService | `SetScreenPowerById()`、`SetScreenPowerByIdDefault()` |
| `SetSpecifiedScreenPower()` | `SpecifiedScreenPowerTest`：`TurnsTheScreenOffAndReportsIt`、`TurnsTheScreenOnAndReportsIt`、`SetsTheScreenWithoutReportingItWhileACollaboratingDeviceShowsTheScreen`、`AnswersNoForAStateThatIsNeitherOnNorOff` | 返回 true，DMS 把状态传给 RenderService，并向 display manager 的客户端报告 `NotifyDisplayPowerEvent(DISPLAY_OFF 或 DISPLAY_ON, END)`，向 SceneBoard 客户端报告 `OnPowerStatusChanged`。原因为 `COLLABORATION` 时只设置，不报告。状态为 `POWER_DOZE` 时返回 false，不告诉 RenderService | `SetSpecifiedScreenPower()`、`CallRsSetScreenPowerStatusSync()` |
| `SetScreenPowerForAll()` | `ScreenPowerForAllTest`：`TurnsEveryScreenOffAndReportsIt`、`TurnsEveryScreenOnAndReportsIt`、`PutsEveryScreenIntoDozeAndReportsIt`、`AnswersNoForAStateThatIsNoPowerState` | 熄灭时返回 true：DMS 告诉 RenderService 屏幕熄灭（`SetScreenPowerStatus`），并请它在熄灭前再渲染一帧（`MarkPowerOffNeedProcessOneFrame`），向两个监听者报告 `DISPLAY_OFF` 的结束。点亮时不请求再渲染一帧，报告 `DISPLAY_ON` 的结束。`POWER_DOZE` 时报告 `DISPLAY_DOZE` 的结束。之后 `GetScreenPower()` 回答设置的值。值为 `INVALID_STATE` 时返回 false，不告诉 RenderService，不报告 | `SetScreenPowerForAll()`、`DoSetScreenPowerForAll()` |
| `SetScreenPowerForSpecifiedId()` | `ScreenPowerOfADisplayTest`：`TurnsTheScreenOfTheDisplayOffAndReportsIt`、`ReportsTheScreenAsOffAlsoWhenNoWorkerThreadPassedTheStateToRenderServiceInTime`、`AnswersNoForADisplayThatDoesNotExistButReportsItsScreenAsOff`、`AnswersNoForAStateThatIsNeitherOnNorOff` | 设置内置屏幕的 display 的电源状态时返回 true，DMS 把设置交给一个工作线程，由它告诉 RenderService，并向两个监听者报告这个 display 的电源事件。工作线程没有在时限内完成时，DMS 仍然报告，而 RenderService 还没有收到状态，之后 `GetScreenPower()` 回答的仍是原来的值，见第 12 节第 30 项。display 不存在时返回 false，不告诉 RenderService，但向 display manager 的客户端报告它的屏幕熄灭，见第 12 节第 29 项。状态既不是亮也不是灭时返回 false | `SetScreenPowerForSpecifiedId()`、`CallRsSetScreenPowerStatusForConcurrent()`、`FfrtQueueHelper::SubmitTaskAndWait()` |
| `GetScreenPower()`，两个声明 | `ScreenPowerQueryTest`：`AnswersWhatRenderServiceSaysAboutTheScreen` | DMS 向 RenderService 询问屏幕的电源状态（`GetScreenPowerStatus`），把结果作为 `ScreenPowerState` 回答。不带屏幕号的声明询问默认屏幕，即内置屏幕。用例只对亮和灭两种状态断言，见第 12 节第 28 项 | `GetScreenPower()` |
| `SetDisplayState()`，两个声明；`GetDisplayState()` | `DisplayStateTest`：`IsUnknownAtTheStart`、`TurnsOnAndReportsIt`、`TurnsOffAndReportsIt`、`AnswersNoToTheNextRequestWhateverStateItNames`、`AnswersTheStateOfADisplayThatWasNamed`、`AnswersNoToARequestForAStateThatIsNoStateOfADisplay` | 用例开始时 `GetDisplayState()` 回答 `UNKNOWN`。电源管理服务报告 display 亮起（`ON`）时返回 true，DMS 向 display manager 的客户端报告 `NotifyDisplayPowerEvent(DISPLAY_ON, BEGIN)` 和 `NotifyDisplayStateChanged(DISPLAY_ID_INVALID, ON)`，向 SceneBoard 客户端报告 `OnPowerStatusChanged`，之后 `GetDisplayState()` 回答 `ON`；报告 `OFF` 时与此相对。状态设置过一次之后，再设置时总是返回 false，无论设置的是哪个状态，DMS 不报告，状态不变。带 display 号的声明报告 `NotifyDisplayStateChangedById(display, state)`，display 不存在时返回 false。不带 display 号的声明只接受 `ON`、`OFF`、`DOZE` 和 `DOZE_SUSPEND`，其它值返回 false | `SetDisplayState()`、`DoSetDisplayState()`、`ScreenStateMachine` |
| `NotifyDisplayEvent()` | `DisplayEventTest`：`ReportsThatTheDesktopIsReadyWhenTheUserUnlocked`、`ReportsNothingForTheOtherEventsOfTheLockScreen` | SceneBoard 客户端报告用户解锁（`UNLOCK`）时，DMS 向 SceneBoard 客户端报告 `OnDisplayStateChanged(…, BEFORE_UNLOCK)`，向 display manager 的客户端报告 `NotifyDisplayPowerEvent(DESKTOP_READY, BEGIN)`，向 SceneBoard 客户端报告桌面已经就绪。锁屏的其它七个事件在静止的手机上不产生变化：DMS 不报告，不告诉 RenderService，电源状态的回答不变 | `NotifyDisplayEvent()`、`SessionDisplayPowerController` |
| `SetScreenBrightness()`、`GetScreenBrightness()` | `BrightnessTest`：`SetsTheBrightnessOfAScreen`、`AnswersZeroForAScreenWhoseBrightnessWasNotSet` | 设置内置屏幕的亮度（120）后返回 true，DMS 把亮度传给 RenderService（`SetScreenBacklight`），之后 `GetScreenBrightness()` 回答 120。屏幕没有设置过亮度时回答 0。`GetScreenBrightness()` 不检查调用方，见第 12 节第 31 项 | `SetScreenBrightness()`、`GetScreenBrightness()` |
| `SetScreenOffDelayTime()`、`SetScreenOnDelayTime()` | `ScreenDelayTest`：`TakesAShortDelayForTurningTheScreenOff`、`RaisesADelayForTurningTheScreenOffThatIsLongerThanAShortOne`、`LimitsTheDelayForTurningTheScreenOff`、`TakesTheDelayForTurningTheScreenOn`、`LimitsTheDelayForTurningTheScreenOn` | 返回 DMS 采用的延时。熄屏的延时不超过 300 毫秒时照原值返回，301 到 1499 毫秒之间时提高到 1500 毫秒，超过 3500 毫秒时限制为 3500 毫秒，见第 12 节第 32 项。点亮的延时不超过 300 毫秒时照原值返回，超过时限制为 300 毫秒 | `SetScreenOffDelayTime()`、`SetScreenOnDelayTime()` |
| `SynchronizePowerStatus()` | `SynchronizePowerTest`：`AnswersNoOnAPhone` | 只在折叠屏设备上有作用，它由 DMS 控制两块屏幕的电源。手机上返回 false，不告诉 RenderService | `SynchronizePowerStatus()` |
| `SyncScreenPowerState()`、`SetPowerStateForAod()`、`NotifyAodOpCompletion()` | `PowerReportWithoutEffectOnAPhoneTest`：`ChangesNothingWhenTheServiceOfTheAlwaysOnDisplaySetsTheState`、`ChangesNothingWhenTheServiceOfTheAlwaysOnDisplayReportsAnOperation`、`ChangesNothingWhenTheServiceOfTheAlwaysOnDisplaySynchronizesTheState` | 这三个请求用在亮屏或者灭屏的过程中。在静止的手机上，它们不产生从外部能看到的变化：DMS 不报告，不告诉 RenderService，电源状态和 display 状态的回答不变。用例比较请求前后的这些状态 | `SyncScreenPowerState()`、`SetPowerStateForAod()`、`NotifyAodOpCompletion()` |
| `DisablePowerOffRenderControl()` | `PowerOffRenderControlTest`：`TellsRenderServiceToKeepRenderingWhileTheScreenIsOff`、`TellsRenderServiceNothingForAScreenThatDoesNotExist` | DMS 请 RenderService 在屏幕熄灭时不停止渲染（`DisablePowerOffRenderControl`）。屏幕不存在时不告诉 RenderService | `DisablePowerOffRenderControl()` |
| 整组的调用方检查 | `PowerPermissionTest`：`RefusesTheWakeUp`、`RefusesTheSleep`、`RefusesToSetThePowerOfAScreen`、`RefusesToAnswerThePowerOfAScreen`、`RefusesToSetTheStateOfTheDisplay`、`RefusesToSetTheBrightnessAndTheDelays`、`ChangesNothingForTheEventsAndTheReportsOfAClientThatIsNotASystemApplication` | 非系统应用调用时：亮屏、灭屏、取消灭屏、设置屏幕的电源状态、同步电源状态、设置 display 状态的请求返回 false；查询屏幕的电源状态返回 `INVALID_STATE`；设置亮度返回 false，设置延时返回 0。DMS 不告诉 RenderService，也不报告。锁屏的事件和息屏显示服务的三个请求不产生变化 | 这一组各接口开头的 `IsSystemCalling()` 和 `IsStartByHdcd()` |

这一组中还没有用例的分支：

- `SetScreenPowerById()` 在 PC 上的做法（`SetScreenPowerByIdForPC()`），见第 7.5 节。
- `ScreenPowerMgr` 中的电源管理（`POWERMGR_DISPLAY_MANAGER_ENABLE`）在亮屏、灭屏过程中的作用：它需要电源管理服务的回调，用例目前只使用 `PowerStub` 的状态查询。
- 灭屏和亮屏过程中的屏幕帧阻塞（`BlockScreenWaitPictureFrameByCV()`、`WakeUpPictureFrameBlock()`）和息屏显示的状态机：用例没有模拟灭屏过程中各服务的报告。
- 原因 `PRE_BRIGHT_*`（亮屏前认证）和 `TIMEOUT`（超时灭屏）。

隐私与窗口状态（接口清单第 4.11 节），<!-- GEN:tests:of:privacy -->共 31 个，位于 `test/privacy_window_test.cpp`<!-- /GEN -->。这一组的 9 条声明都已经有用例。窗口是否保护自己的内容、窗口的 Surface，这些只有 SceneBoard 知道，DMS 只是记录 SceneBoard 的报告并转告监听者。没有特别说明时，接口对非系统应用返回 `DM_ERROR_NOT_SYSTEM_APP`，并且不起作用；hdcd 与系统应用相同。

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `SetScreenPrivacyState()`、`HasPrivateWindow()` | `PrivateWindowStateTest`：`AnswersNoProtectedWindowAtTheStart`、`AnswersTheStateThatTheSceneBoardReported`、`ReportsTheStateToTheListeners`、`TakesNoStateFromAClientThatIsNotASystemApplication`、`AnswersNotSystemAppToAClientThatIsNotASystemApplication`、`AnswersAnErrorForADisplayThatDoesNotExist` | 用例开始时 `HasPrivateWindow()` 返回 `DM_OK`，结果为 false。SceneBoard 报告默认的 display 有保护内容的窗口之后，结果为 true；报告没有之后又为 false。DMS 把状态的变化报告给登记了这类事件的监听者（`NotifyPrivateWindowStateChanged`）。非系统应用报告时不报告、状态不变；查询时返回 `DM_ERROR_NOT_SYSTEM_APP`。display 不存在时返回 `DM_ERROR_INVALID_PARAM` | `SetScreenPrivacyState()`、`HasPrivateWindow()` |
| `SetPrivacyStateByDisplayId()` | `PrivateStateOfDisplaysTest`：`TakesTheStateOfEachDisplay`、`ReportsNothingWhenNoDisplayChanged`、`ReportsNothingForAnEmptyReport`、`ReportsNothingForADisplayThatDoesNotExist`、`TakesNoStateFromAClientThatIsNotASystemApplication` | SceneBoard 报告每个 display 的状态之后，`HasPrivateWindow()` 回答报告的状态，状态变化时 DMS 报告监听者。状态没有变化、报告为空、报告中的 display 不存在时，DMS 不报告。DMS 会从调用方传入的表中删去不存在的 display，见第 12 节第 33 项 | `SetPrivacyStateByDisplayId()` |
| `SetScreenPrivacyWindowList()` | `ProtectedWindowListTest`：`ReportsTheWindowsOfADisplay`、`ReportsNothingForADisplayThatDoesNotExist`、`TakesNoWindowsFromAClientThatIsNotASystemApplication` | SceneBoard 报告一个 display 上保护内容的窗口之后，DMS 把这个列表报告给登记了这类事件的监听者（`NotifyPrivateStateWindowListChanged`）。display 不存在时不报告 | `SetScreenPrivacyWindowList()` |
| `HasImmersiveWindow()` | `ImmersiveWindowTest`：`AnswersWhatTheSceneBoardSays`、`AnswersNotSystemAppToAClientThatIsNotASystemApplication` | DMS 向 SceneBoard 客户端询问一个屏幕上是否有覆盖整个屏幕的窗口（`OnImmersiveStateChanged`），按它的回答返回 `DM_OK` 和结果。非系统应用查询时返回 `DM_ERROR_NOT_SYSTEM_APP`，不询问 SceneBoard | `HasImmersiveWindow()` |
| `GetBundleName()` | `ScreenOwnerTest`：`AnswersTheApplicationThatTheScreenBelongsTo`、`AnswersNotSystemAppToAClientThatIsNotASystemApplication`、`AnswersAnErrorForADisplayThatDoesNotExist` | 虚拟屏属于请求创建它的应用。屏幕管理服务创建虚拟屏时在选项中给出包名，DMS 对这个虚拟屏的 display 回答这个包名。非系统应用查询时返回 `DM_ERROR_NOT_SYSTEM_APP`。display 不存在时返回 `DM_ERROR_ILLEGAL_PARAM` | `GetBundleName()`、`ScreenSession::GetBundleName()` |
| `SetScreenPrivacyWindowTagSwitch()` | `PrivacyWindowTagTest`：`TellsTheWindowManagerTheTagsOfTheScreen`、`AnswersAnErrorForAScreenThatDoesNotExist`、`AnswersNotSystemAppToAClientThatIsNotASystemApplication` | 返回 `DM_OK`，DMS 把屏幕、标志的列表和开关传给窗口管理服务（`SetScreenPrivacyWindowTagSwitch`），窗口管理服务据此隐藏带有这些标志的窗口。DMS 用屏幕在 RenderService 中的编号称呼它。屏幕不存在时返回 `DM_ERROR_NULLPTR`，不告诉窗口管理服务 | `SetScreenPrivacyWindowTagSwitch()`、`MockSessionManagerService::SetScreenPrivacyWindowTagSwitch()` |
| `SetScreenSkipProtectedWindow()` | `SkipProtectedWindowTest`：`TellsRenderServiceAndTheWindowManagerAboutAVirtualScreen`、`TellsNothingAboutTheBuiltInScreen`、`IgnoresAScreenThatDoesNotExist`、`AnswersNotSystemAppToAClientThatIsNotASystemApplication` | 返回 `DM_OK`。对虚拟屏，DMS 告诉 RenderService 这块屏幕是否跳过保护内容的窗口（`SetCastScreenEnableSkipWindow`），并把同样内容的标志告诉窗口管理服务。对内置屏幕和不存在的屏幕，DMS 不告诉它们，仍然返回 `DM_OK`，见第 12 节第 34 项 | `SetScreenSkipProtectedWindow()` |
| `SetScreenPrivacyMaskImage()` | `PrivacyMaskTest`：`GivesTheMaskToRenderService`、`RemovesTheMaskWhenNoImageIsGiven`、`AnswersAnErrorWhenRenderServiceFails`、`AnswersAnErrorForAScreenThatDoesNotExist`、`AnswersNotSystemAppToAClientThatIsNotASystemApplication` | 返回 `DM_OK`，DMS 把隐私遮罩的图片传给 RenderService（`SetScreenSecurityMask`）；不传图片时请 RenderService 去掉遮罩。RenderService 不接受时返回 `DM_ERROR_RENDER_SERVICE_FAILED`。屏幕不存在时返回 `DM_ERROR_NULLPTR`，不告诉 RenderService | `SetScreenPrivacyMaskImage()` |

这一组中还没有用例的分支：

- 多用户同时使用设备时，`HasPrivateWindow()` 和 `SetPrivacyStateByDisplayId()` 只处理当前用户的 display（`IsConcurrentUser()`）。
- `SetScreenSkipProtectedWindow()` 的参数是一个屏幕列表，用例每次只传一个屏幕。

冻结（接口清单第 4.12 节），<!-- GEN:tests:of:freeze -->共 10 个，位于 `test/freeze_test.cpp`<!-- /GEN -->。这一组的 3 条声明都已经有用例。这里冻结的是进程：系统在应用启动时冻结它的进程，冻结期间 DMS 不向这个进程的 agent 报告 display 的变化，解冻后补报一次。

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `ProxyForFreeze()` | `FreezeTest`：`HoldsBackTheReportsToAFrozenProcess`、`ReportsTheDisplayAgainToAnUnfrozenProcess`、`ReportsToTheProcessAgainAfterItIsUnfrozen`、`ReportsNothingToAnUnfrozenProcessThatMissedNoReport`、`ReportsToTheOtherProcessesWhileOneIsFrozen`、`ForgetsTheHeldBackReportsWhenAllFreezeStatusIsReset`、`RefusesToFreezeAProcessForAClientThatIsNotASystemApplication`、`FreezesAProcessForTheShellTool` | 冻结进程后返回 `DM_OK`。此后 display 变化时，DMS 不向这个进程的 agent 报告（`OnDisplayChange`），其它进程的 agent 照常收到报告。解冻后返回 `DM_OK`，DMS 向这个进程的 agent 报告一次 display 解冻（`OnDisplayChange(…, DISPLAY_UNFREEZED)`）；冻结期间扣下的报告不再补发。解冻前 DMS 没有扣下任何报告时，解冻后也不报告。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP`，不冻结；hdcd 可以冻结 | `ProxyForFreeze()`、`NotifyUnfreezed()` |
| `ResetAllFreezeStatus()` | `FreezeTest`：`ForgetsTheHeldBackReportsWhenAllFreezeStatusIsReset`、`RefusesToResetTheFrozenProcessesForAClientThatIsNotASystemApplication` | 返回 `DM_OK`，之后 DMS 向每个 agent 报告 display 的变化。扣下的报告被丢弃，DMS 不报告解冻。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP`，冻结状态不变 | `ResetAllFreezeStatus()` |
| `SetFreeze()` | `FreezeTest`：`AnswersFalseForAFreezeOfDisplays` | `ScreenSessionManager` 没有实现按 display 冻结，接口返回 false，不产生变化。用例固定这个结果 | 接口的默认实现 |

冻结和解冻屏幕本身是另一回事：`SetResolution()` 等接口调用 `ScreenSession::FreezeScreen()`，见“屏幕的信息和屏幕参数”和第 11 节。

SceneBoard 向 DMS 上报状态（接口清单第 4.13 节），<!-- GEN:tests:of:sceneboard-report -->共 45 个，位于 `test/scene_board_report_test.cpp`<!-- /GEN -->。这一组的 16 条声明都已经有用例。调用方是 SceneBoard，即默认的调用方。测试基类在每个用例开始时为它调用 `SetClient()`；用例也在另一个用户的 SceneBoard 登记时调用它，见下面的 `NotifySwitchUserAnimationFinish()`。

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `UpdateScreenDirectionInfo()` | `ScreenDirectionTest`：`TurnsTheDisplayWithTheScreen`、`TurnsTheDisplayBackWithTheScreen`、`IgnoresTheDirectionAtTheEndOfTheRotation`、`TakesNoDirectionFromAClientThatIsNotASystemApplication`、`TakesNoDirectionForAScreenThatDoesNotExist` | SceneBoard 报告它把屏幕旋转了 90 度之后，`GetDisplayInfoById()` 回答的 display 是旋转之后的。再报告转回来之后，display 与原来相同。报告旋转结束时不改变 display。非系统应用报告时不改变；屏幕不存在时不改变 | `UpdateScreenDirectionInfo()`、`ScreenSession::SetPhysicalRotation()` |
| `UpdateScreenRotationProperty()` | `ScreenRotationPropertyTest`：`TakesTheBoundsOfTheScreenAfterTheRotation`、`ReportsTheRotationWhenOnlyThePropertyChanges`、`ReportsNothingWhenTheSceneBoardAsksForNoReport`、`TellsRenderServiceWhenTheRotationBegins`、`TellsRenderServiceWhenTheRotationEnds`、`TakesNoBoundsFromAClientThatIsNotASystemApplication`、`TakesNoBoundsForAScreenThatDoesNotExist` | SceneBoard 报告屏幕旋转之后的边界之后，DMS 采用这个边界，display 的边界随之变化，DMS 向 display manager 的客户端报告旋转（`OnDisplayChange`、`OnScreenChange`）。报告可以要求 DMS 采用边界和旋转角度而暂不报告，也可以要求不报告。SceneBoard 报告旋转开始时，DMS 请 RenderService 在旋转期间保持屏幕的画面不变（`EnableCacheForRotation`），并且像对待其它报告一样采用随之送来的边界；报告结束时请 RenderService 恢复（`DisableCacheForRotation`），不采用边界。非系统应用报告时不改变，也不告诉 RenderService；屏幕不存在时相同 | `UpdateScreenRotationProperty()`、`HandleResolutionOrRotationChange()` |
| `UpdateAvailableArea()` | `AvailableAreaTest`：`TakesTheAreaForTheDisplay`、`ReportsTheAreaToTheListeners`、`ReportsNothingForTheAreaThatTheDisplayAlreadyHas`、`TakesNoAreaFromAClientThatIsNotASystemApplication`、`TakesNoAreaFromTheSceneBoardOfAnotherUser`、`TakesNoAreaForAScreenThatDoesNotExist` | SceneBoard 报告 display 上留给窗口的区域之后，`GetAvailableArea()` 回答这个区域，DMS 向登记了这类事件的监听者报告（`NotifyAvailableAreaChanged`）。区域与之前相同时不报告。另一个用户的 SceneBoard、非系统应用、不存在的屏幕：DMS 不改变 | `UpdateAvailableArea()`、`ScreenSession::UpdateAvailableArea()`、`NotifyAvailableAreaChanged()` |
| `NotifyDisplayChangeInfoChanged()` | `DisplayChangeInfoTest`：`ReportsTheInformationToTheListeners` | DMS 把 SceneBoard 报告的信息原样转给登记了这类事件的监听者（`NotifyDisplayChangeInfoChanged`） | `ScreenSessionManagerAdapter::NotifyDisplayChangeInfoChanged()` |
| `SyncScreenPropertyChangedToServer()` | `ScreenPropertySyncTest`：`TakesTheBoundsOfTheProperty`、`AnswersNotSystemAppForAClientThatIsNotASystemApplication`、`AnswersAnErrorForAScreenThatDoesNotExist` | 返回 `DM_OK`，DMS 采用 SceneBoard 送来的屏幕属性中的边界，display 的边界随之变化。非系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP`，display 不变。屏幕不存在时返回 `DM_ERROR_NULLPTR` | `SyncScreenPropertyChangedToServer()`、`ScreenSession::UpdateScbScreenPropertyToServer()` |
| `NotifySwitchUserAnimationFinish()` | `SwitchUserAnimationTest`：`TellsTheSceneBoardThatTheAnimationEnded`、`TellsTheSceneBoardAtBootWhenTheAnimationEnded`、`TellsTheSceneBoardWhenTheSceneBoardDidNotReportTheEnd`、`TellsTheSceneBoardTheEndOnlyOnce` | 用户的 SceneBoard 登记之后，DMS 等待它报告切换用户的动画结束。收到报告时，DMS 把结束转告 SceneBoard（`OnAnimationFinish`）。开机的第一次登记也这样处理：SceneBoard 有 18 秒的时间报告，`AdvanceTime(18000)` 之后没有报告时，DMS 自己把结束转告 SceneBoard。DMS 只等待一次，第二次报告不产生变化 | `NotifySwitchUserAnimationFinish()`、`DownwardDisplayNodeAfterSwitchUser()` |
| `SetClient()` | `SetClientTest`：`TakesTheReportsOfANewClientOfTheUser`、`TellsTheWindowManagerAgainThatTheScreenIsConnected`、`IgnoresNoClient`、`IgnoresAClientThatIsNotASystemApplication` | SceneBoard 把接收 DMS 报告的对象交给 DMS。当前用户的 SceneBoard 再次调用时，DMS 从此向新的对象报告，原来的对象不再收到报告；DMS 并告诉窗口管理服务这个用户的屏幕已经连接（`NotifyWMSConnected`，内容与启动时相同，窗口管理服务按冷启动处理）。没有对象时 DMS 保持原来的对象。非系统应用调用时 DMS 保持原来的对象，也不告诉窗口管理服务 | `SetClient()`、`SetClientProxy()`、`NotifyWMSScreenConnected()` |
| `NotifyIsFullScreenInForceSplitMode()` | `FullScreenInForceSplitTest`：`StoresTheStateInTheHookOfTheClient`、`TakesNoStateFromAClientThatIsNotASystemApplication`、`TakesNoStateForAClientThatHasNoHook`、`ReportsTheChangeToTheClientWithTheHook`、`ReportsNoChangeToTheListenersOfOtherClients` | SceneBoard 报告一个应用在分屏模式下是否全屏之后，DMS 把这个状态存进这个应用的显示 hook，`GetDisplayHookInfo()` 读到的信息中有它，DMS 并向这个应用的监听者报告一次 display 的大小变化。应用没有显示 hook 时 DMS 不保存。非系统应用报告时不改变。其它应用的监听者收不到报告 | `NotifyIsFullScreenInForceSplitMode()`、`NotifyDisplayChangedByUid()` |
| `SetSystemKeyboardStatus()` | `KeyboardStatusTest`：`AnswersDeviceNotSupportToASystemAbility`、`AnswersNotSystemAppToAClientThatIsNotASystemAbility` | 只在为键盘设计的设备上有作用。手机上系统服务调用时返回 `DM_ERROR_DEVICE_NOT_SUPPORT`。这个接口要求调用方是系统服务，系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP` | `SetSystemKeyboardStatus()` |
| `SetScreenSwitchState()` | `ScreenSwitchStateTest`：`AnswersDeviceNotSupportOnAPhone`、`AnswersInvalidPermissionToAClientThatIsNotAllowed` | 只在有多个 display 的折叠屏设备上有作用。手机上返回 `DM_ERROR_DEVICE_NOT_SUPPORT`。非系统应用调用时返回 `DM_ERROR_INVALID_PERMISSION` | `SetScreenSwitchState()` |
| `NotifyScreenConnectCompletion()`、`NotifyBootAnimationFinished()`、`RecordEventFromScb()`、`SetCameraStatus()`、`SetHoverBlockList()`、`NotifyScreenMaskAppear()` | `ReportWithoutEffectOnAPhoneTest`：`ChangesNothingWhenAScreenFinishedConnecting`、`ChangesNothingWhenTheBootAnimationEnded`、`ChangesNothingWhenTheSceneBoardRecordsAnEvent`、`ChangesNothingWhenTheCameraStatusChanged`、`ChangesNothingWhenTheHoverBlockListChanges`、`ChangesNothingWhenTheMaskOfAScreenAppeared` | 这几个报告只在其它形态的设备上有作用，或者只写进 DMS 内部的记录：`NotifyScreenConnectCompletion()` 和 `NotifyScreenMaskAppear()` 用在 PC 上切换屏幕的模式时，`SetHoverBlockList()` 用在折叠屏设备上，`RecordEventFromScb()` 把事件写进 dump 输出的事件列表。在手机上，它们不产生从外部能看到的变化：display 信息、DMS 发给 RenderService 的调用、两个监听者收到的报告在报告前后相同 | `NotifyScreenConnectCompletion()`、`NotifyBootAnimationFinished()`、`RecordEventFromScb()`、`SetCameraStatus()`、`SetHoverBlockList()`、`NotifyScreenMaskAppear()` |

这一组中还没有用例的分支：

- PC 上的三个报告：`NotifyScreenConnectCompletion()` 等待 SceneBoard 说另一台设备的屏幕连接完成，`NotifyScreenMaskAppear()` 唤醒等待屏幕遮罩的模式切换，`SetClient()` 在 PC 上进入或退出 PC 模式。
- 折叠屏设备上的 `SetHoverBlockList()`、`NotifyBootAnimationFinished()`（开机动画结束后折叠屏的电源初始化）和 `SetScreenSwitchState()`。
- `UpdateScreenRotationProperty()` 的各个 `ScreenPropertyChangeTypes` 组合，用例只覆盖了报告、不报告和只改属性这三种。

登记监听者与切换用户（接口清单第 4.15 节），<!-- GEN:tests:of:listeners -->共 23 个，位于 `test/listener_registration_test.cpp`<!-- /GEN -->。这一组的 6 条声明都已经有用例。display manager 的客户端通过 agent 接收 DMS 的报告，接口清单第 5 节列出了这些报告。用例向 DMS 登记一个 `IDisplayManagerAgent` 的 mock，然后改变 display 的密度（`SetVirtualPixelRatio()`）或者接入第二块屏幕，检查登记的监听者收到了什么。

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `RegisterDisplayManagerAgent()`、`UnregisterDisplayManagerAgent()` | `AgentRegistrationTest`：`ReportsTheDisplayToADisplayEventListener`、`ReportsTheScreensToAScreenEventListener`、`ReportsNothingToADisplayEventListenerAfterItIsUnregistered`、`ReportsTheDisplayToTheOtherListenersAfterOneIsUnregistered`、`RefusesAScreenEventListenerOfAClientThatIsNotASystemApplication`、`AcceptsADisplayEventListenerOfAClientThatIsNotASystemApplication`、`AnswersAnErrorForAListenerWithoutObject`、`AnswersAnErrorForAKindOfReportThatDoesNotExist`、`AnswersOkWhenAListenerIsUnregisteredThatWasNotRegistered` | 登记后返回 `DM_OK`。为 display 的变化（`DISPLAY_EVENTS`）登记的监听者在此后 display 变化时收到一次 `OnDisplayChange`；为屏幕的变化（`SCREEN_EVENTS`）登记的监听者在新屏幕接入时收到 `OnScreenChange`。注销后不再收到报告。一个客户端注销不影响其它客户端的监听者。display 的变化是给所有应用的：非系统应用可以为它登记，并且收到报告。屏幕的变化和隐私窗口只给系统应用和 hdcd：非系统应用为它们登记或者注销时返回 `DM_ERROR_NOT_SYSTEM_APP`。没有登记对象时返回 `DM_ERROR_NULLPTR`。登记类型的值不是 `DisplayManagerAgentType` 中的一个时返回 `DM_ERROR_INVALID_PARAM`。注销一个没有登记过的监听者时返回 `DM_OK`，见第 12 节第 41 项 | `RegisterDisplayManagerAgent()`、`UnregisterDisplayManagerAgent()`、`ScreenSessionManagerAdapter` |
| `RegisterDisplayAttributeAgent()`、`UnRegisterDisplayAttribute()` | `AttributeListenerTest`：`ReportsOnlyTheAttributesThatChangedToAListener`、`NamesEveryAttributeInTheFirstReportOfADisplay`、`ReportsNothingToAListenerForAChangeThatItDidNotAskFor`、`ReportsNothingToAListenerAfterItsAttributesAreUnregistered`、`AnswersAnErrorWhenNoAttributeIsNamed`、`KeepsTheAttributesThatWereNotUnregistered`、`EndsTheRegistrationOfAttributesThroughTheOtherMethod`、`ReportsNoAttributeToAListenerRegisteredWithTheOtherMethod` | 客户端登记它关心的 display 属性（例如 `densityPixels`）。其中一个属性变化时，监听者收到一次 `OnDisplayAttributeChange`，带的是 display 和所有发生了变化的属性，不限于它登记的属性。DMS 把 display 与上一次报告时的值比较来找出变化的属性，所以一个 display 的第一次报告列出全部属性，包括没有变化的，例如 display 的编号。登记的属性没有变化时不报告。用 `UnRegisterDisplayAttribute()` 结束其中一部分属性之后，其余的属性仍然报告；用 `UnregisterDisplayManagerAgent()` 以类型 `DISPLAY_ATTRIBUTE_CHANGED_LISTENER` 也可以结束全部登记。属性列表为空时返回 `DM_ERROR_INVALID_PARAM`，没有登记对象时返回 `DM_ERROR_NULLPTR`。用 `RegisterDisplayManagerAgent()` 以这个类型登记的监听者得不到属性报告，见第 12 节第 3 项 | `RegisterDisplayAttributeAgent()`、`UnRegisterDisplayAttribute()` |
| `RegisterClientDeathListener()` | `ClientDeathListenerTest`：`AnswersFalseWhenTheClientGivesNoObject`、`RegistersTheObjectOfAClient`、`AnswersTrueForASystemAbility` | 客户端把一个对象交给 DMS，DMS 登记它的死亡通知，并记下调用方进程与这个对象的对应关系，进程结束时清除。没有对象时返回 false。系统应用登记一个对象时返回 true。系统服务调用时返回 true，不登记 | `RegisterClientDeathListener()`、`AgentDeathRecipient`、`SysCapUtil::UpdateBundleInfo()` |
| `SwitchUser()` | `SwitchUserTest`：`TellsTheWindowManagerThatTheScreensAreConnectedForTheNewUser`、`DoesNothingWhenTheCurrentUserTellsItThatTheUserChanged`、`IgnoresAClientThatIsNotASystemApplication` | 调用方的用户号与 DMS 记下的当前用户不同时（新用户的系统应用调用），DMS 记下新的用户，并告诉窗口管理服务这个用户的屏幕已经连接（`NotifyWMSConnected`，带新的用户号和默认屏幕，说明窗口管理服务已经在运行）。当前用户的调用不产生变化。非系统应用调用时不产生变化。这个接口在多用户同时使用设备的分支上的做法还没有用例 | `SwitchUser()`、`NotifyWMSScreenConnected()` |

这一组中还没有用例的分支：

- 多用户同时使用设备时（`IsConcurrentUser()`），`SwitchUser()` 激活新用户的 display，`HasPrivateWindow()` 和 `SetPrivacyStateByDisplayId()` 只处理当前用户的 display。
- 登记的 agent 所属的进程结束时 DMS 的做法（`OnRemoteDied()`）。用例只模拟了死亡通知登记对象的结束。
- 用 `PRIVATE_WINDOWS` 类型登记的监听者收到的报告；隐私窗口的状态目前是通过测试基类登记的 agent 检查的。

信息导出（接口清单第 4.16 节），<!-- GEN:tests:of:dump -->共 7 个，位于 `test/dump_test.cpp`<!-- /GEN -->。这一组的 2 条声明都已经有用例。这两个接口由系统服务的 `Dump()` 调用，用例用 `CallerScope(CallerKind::NATIVE_PROCESS)` 表示系统服务。用例只检查调用方得到的文本，不检查 DMS 同时写进日志的内容。

| 接口 | 用例 | 验证内容 | 代码依据 |
| --- | --- | --- | --- |
| `DumpAllScreensInfo()` | `DumpAllScreensTest`：`NamesEveryScreenForASystemAbility`、`NamesEveryScreenForTheShellTool`、`NamesNoScreenForASystemApplication` | 系统服务调用时，DMS 在调用方传入的文本之后追加一张表，每块屏幕一行，写出屏幕的类型（内置屏幕是 `REAL`）等，最后是屏幕的数量（`total screen num: 1`）。hdcd 得到相同的文本。系统应用得到空的文本 | `DumpAllScreensInfo()` |
| `DumpSpecialScreenInfo()` | `DumpSpecialScreenTest`：`NamesTheValuesOfTheScreenForASystemAbility`、`NamesTheValuesOfTheScreenForTheShellTool`、`AnswersThatAScreenDoesNotExist`、`NamesNoValueOfTheScreenForASystemApplication` | 系统服务查询一块屏幕时，得到这块屏幕的信息，其中有它在 DMS 中的编号（`DmsId: 0`）、类型和旋转角度等。hdcd 相同。屏幕不存在时，文本是 `This screen id is invalid.`。系统应用得到空的文本 | `DumpSpecialScreenInfo()` |

用例只检查文本中是否有这几项，没有逐项检查表中的全部内容。

验证这几组用例能发现回归：在产品代码中临时植入 15 处错误，每处单独植入、单独编译，每一组都选了主要的调用链。15 处都被发现，失败的用例数如下。

| 植入的错误 | 位置 | 失败的用例数 |
| --- | --- | --- |
| 设置色域时向 RenderService 传错误的序号 | `ScreenSession::SetScreenColorGamut()` | 1 |
| 去掉设置色域的调用方检查 | `SetScreenColorGamut()` | 1 |
| 设置旋转锁时不保存状态 | `ScreenSession::SetScreenRotationLocked()` | 1 |
| 查询屏幕属性时返回空属性 | `GetScreenProperty()` | 4 |
| 创建虚拟屏时向 RenderService 传错误的高度 | `CreateVirtualScreen()` | 2 |
| 设置虚拟屏状态时忽略 RenderService 的回答 | `SetVirtualScreenStatus()` | 1 |
| 做镜像时丢弃客户端指定的区域 | `DoMakeMirror()` | 1 |
| 把镜像做成扩展 | `SetMultiScreenModeInner()` | 5 |
| 记下错误的投屏组合 | `SetMultiScreenMode()` | 1 |
| 录制配置带上子窗口的 Surface | `MakeWindowMirror()` | 3 |
| 同上，更新镜像时 | `UpdateWindowMirror()` | 1 |
| 传感器状态机把展开判断为半折叠 | `SensorFoldStateMgr` | 6 |
| 忽略折叠状态的锁 | `FoldScreenBasePolicy::CheckDisplayModeChange()` | 18 |
| 切换到 `MAIN` 时切到展开的屏幕 | `FoldScreenBasePolicy::DispatchDisplayMode()` | 4 |
| 展开完成的报告中把两块屏幕互换 | `NotifyFoldToExpandCompletion()` | 2 |

“记下错误的投屏组合”这一处在第一次植入时没有被发现：当时的用例只验证了设置两个屏幕的模式，没有验证之后再做镜像时 DMS 不重复报告。为此补了用例 `MultiScreenModeTest.AnswersSuccessWithoutANewReportForAMirrorOfAScreenThatShowsTheMainScreen`，再次植入后被它发现。

另有 3 处改动没有被发现，它们都不在用例覆盖的路径上：

- `SetVirtualScreenStatus()` 中去掉对 hdcd 的单独判断。hdcd 的令牌本来就能通过 `IsSystemCalling()`，这个改动不改变行为。
- 传感器状态机中另一种判断策略里的同一个位置。测试使用的折叠屏类型不走这种策略。
- `SetMultiScreenMode()` 在主屏幕与第二块屏幕是同一块、或者设备处于只显示外接屏幕的模式时记下的投屏组合。这两个分支的用例不检查投屏组合。

验证后产品代码都已恢复原样，用 `git diff` 确认。

补齐其余各组之后，又为这些组植入了 15 处错误，分三次编译。每一次编译中的各处错误在不同的函数里，互不掩盖：

| 植入的错误 | 位置 | 失败的用例数 |
| --- | --- | --- |
| display 上的一块区域不映射到屏幕上，原样作为屏幕上的区域返回 | `GetScreenAreaOfDisplayArea()` | 1 |
| 截图之后不向监听者报告 | `GetScreenSnapshot()` | 1 |
| 自适应分辨率的 hook 接受大于 1 的比例 | `IsAdaptiveScaleRatioValid()` | 1 |
| 显示 hook 把 display 缩小到原来的一半 | `ScaleToPixel()` | 3 |
| 重新打开 HDR 时不做一秒钟的过渡 | `ScreenSession::SetForceCloseHdr()` | 2 |
| 熄屏的延时不再提高 | `SetScreenOffDelayTime()` | 1 |
| 静音标志取反后传给 RenderService | `SetVirtualDisplayMuteFlag()` | 2 |
| 隐私状态取反后保存 | `SetScreenPrivacyState()` | 2 |
| 冻结进程时不记下这个进程 | `ProxyForFreeze()` | 4 |
| 不采用 SceneBoard 报告的可用区域 | `UpdateAvailableArea()` | 3 |
| `SetClient()` 不检查调用方 | `SetClient()` | 1 |
| 属性列表为空时也登记监听者 | `RegisterDisplayAttributeAgent()` | 1 |
| `DumpAllScreensInfo()` 只允许 hdcd 读取 | `DumpAllScreensInfo()` | 2 |
| DMS 保留第一个客户端，不换成 SceneBoard 后来交付的 | `SetClient()` | 1 |
| `DumpAllScreensInfo()` 不再单独允许 hdcd | `DumpAllScreensInfo()` | 0 |

15 处中 14 处被发现，失败的用例都在这个接口所属的一组中，其它组的用例通过。最后一处没有被发现，因为它不改变行为：hdcd 的令牌是 native 令牌，本来就能通过 `IsSACalling()`，`IsStartByHdcd()` 这一项是多余的，见第 12 节的观察。

这次验证中得到三条经验：

- **一个用例连续发出几个请求时，每个请求之后都要检查结果。** `KeepsTheActualDisplayForARatioThatIsNotValid` 原来在一个循环里依次设置几个无效的比例，循环结束后检查一次。DMS 拒绝一个比例时会结束这个应用的 hook，因此最后一个请求总是使 display 恢复原样，中间的请求是否被错误地接受看不出来。“接受大于 1 的比例”这一处起初因此没有被发现；把检查移到循环里之后被发现。
- **植入的错误应当只改变一个行为。** 第一次植入时去掉了 `SetClient()` 中的 `SetClientProxy()`。测试基类正是通过 `SetClient()` 把监听者交给 DMS 的，结果近 80 个等待 SceneBoard 报告的用例失败，其它错误的结果被掩盖。改成“DMS 保留第一个客户端”之后，只有对应的 1 个用例失败。
- **恢复产品代码之后要确认构建重新编译了它。** 恢复时两个产品源文件保留着原来的修改时间，构建认为它们的目标文件是最新的，没有重新编译，下一次运行仍然带着植入的错误。恢复之后让构建重新编译这两个文件，并用一次完整的运行确认全部用例通过；最后用 `git diff` 确认产品代码没有改动。

最后的状态：产品代码已恢复原样；<!-- GEN:tests:total -->695<!-- /GEN --> 个用例在同一个手机的进程中运行（<!-- GEN:tests:devices -->33<!-- /GEN --> 个折叠屏用例各在一个进程中）全部通过，用 `--isolate` 让每个用例独占一个进程运行也全部通过。

**覆盖较薄的声明。** 统计每个声明被多少个用例直接调用（用例体中出现 `Dms().方法名(`；经过辅助函数调用的没有算进去，例如 `GetScreenProperty()`），有用例的 194 个方法名都可以被分到 1 到 26 个用例。其中 17 个只被 1 个用例直接调用：`GetAllDisplayPhysicalResolution()`、`GetDisplayCapability()`、`GetKeyboardState()`、`GetScreenProperty()`、`GetSuperRotation()`、`NotifyBootAnimationFinished()`、`NotifyDisplayChangeInfoChanged()`、`NotifyExtendScreenDestroyFinish()`、`NotifyScreenConnectCompletion()`、`NotifyScreenMaskAppear()`、`RecordEventFromScb()`、`SetCameraStatus()`、`SetDisplayScale()`、`SetFoldStatusExpandAndLocked()`、`SetFreeze()`、`SetHoverBlockList()` 和 `SetLandscapeLockStatus()`。这些用例多数只验证了一个结果，例如请求在手机上没有作用。重构涉及这些接口之前，要先补充用例，见第 10 节。

## 10. 后续步骤

1. 补全各组中还覆盖不到的分支。接口清单第 4 节的 <!-- GEN:interface:declarations -->207<!-- /GEN --> 条声明中 <!-- GEN:interface:tested -->204<!-- /GEN --> 条已经有用例，<!-- GEN:interface:untested-clause -->3 条声明还没有用例：`GetSecondaryDisplayAvailable()`、`StartSecondaryDisplay()` 和 `StopSecondaryDisplay()`，见第 9.2 节的“镜像与扩展”<!-- /GEN -->；各组末尾列出了还没有用例的分支，见第 9.2 节。下面是建议的顺序：
   1. **只有 1 个用例的声明。** 见第 9.2 节末尾的列表。它们多数只验证了请求在手机上没有作用，重构涉及这些接口之前要先补充用例。
   2. **各组末尾列出的分支。** 例如截图失败时的错误码、亮屏和灭屏过程中的帧阻塞、显示 hook 中的各个字段、多用户同时使用设备时的做法。
   3. **折叠的其余部分。** 原因 `exitBackSelfie` 和 `exitCoordinationMode`，帐篷模式，以及其它形态的折叠屏设备：双 display 的折叠屏、外屏折叠的折叠屏和SuperFold 折叠屏。每种设备都要在设备表中登记，并确认替身提供的数据够用，见第 7.5 节。
   4. **其它形态的设备上的做法。** PC 上的电源和多屏模式，例如 `SetScreenPowerByIdForPC()`、`NotifyScreenConnectCompletion()` 和 `NotifyScreenMaskAppear()`；折叠屏设备上的 `SetHoverBlockList()`、`NotifyBootAnimationFinished()` 和 `SetScreenSwitchState()`。每种设备都要在设备表中登记，并确认替身提供的数据够用，见第 7.5 节。
   5. **DMS 发出、用例还没有检查内容的报告。** 接口清单第 7、8 节“用例”一栏为空的那些，例如 `OnDisplayCreate`、`NotifyScreenMagneticStateChanged`、`NotifyBrightnessInfoChanged` 和 `OnSensorRotationChanged`。
2. 完善 RenderService 的替身：让节点上设置的属性可以查询，并提供事务处理器，见第 11 节。
3. 让基类支持第二个登记的监听者。有些行为与监听者是谁有关。例如从代码看，`UpdateDisplayHookInfo()` 之后发出的 display 变化通知会跳过设置 hook 的那个调用方的 agent（`ScreenSessionManagerAdapter::OnDisplayChange()` 中带 uid 的重载）。`CallerScope` 只改变调用方的身份；基类仍然只以一个调用方的身份登记 agent 和 SceneBoard 客户端，用例无法验证其它客户端是否收到了通知。
4. 接入 SceneBoard 侧的客户端。
5. 接入分离架构的 `dmserver`。
6. 按需增加真实线程模式。

## 11. 已知限制

- **线程。** 假队列模式下所有任务都在测试线程中执行，不能发现数据竞争和死锁问题。
- **时间。** DMS 直接读取时钟的定时器不能加速，涉及的用例会真实等待。产品代码带时限地等待条件变量的地方由补丁副本接管，等待立即结束，用例可以安排等待期间做的事，或者让一次等待按超时结束，见第 6.2 节。主机上因此验证不了等待实际持续的时长。折叠屏的开机电源任务中有一处 50 毫秒的 `sleep_for`，在主机上真实等待。
- **RenderService 的节点。** 替身创建 display node，但节点上设置属性的方法大部分是空实现，只有节点的 `SetFrame()` 和 display node 的 `SetWindowRecordConfig()`、`SetVirtualScreenMuteStatus()`、`SetHDRBrightnessFactor()` 记录了内容。产品代码对节点做的其它设置（位置、大小、旋转、缩放等）在主机上不产生效果，用例也不能通过节点来断言这些设置。DMS 直接发给 RenderService 接口的调用大多记录在 `RsStub` 中，见第 5.2 节。替身不提供事务处理器，隐式事务不会提交给 RenderService，日志中出现 `The rsTransHandler is null`。
- **屏幕的冻结。** 屏幕会话在主机上拿得到 RenderService 的 UI 上下文，`ScreenSession::FreezeScreen()` 会到达替身，但替身的 `RSRenderInterface::FreezeScreen()` 是空实现，冻结和解冻没有可观察的结果。`SetResolution()` 等接口中的冻结和解冻在主机上不能断言，开机完成后解冻的定时任务也没有可观察的结果。冻结进程（`ProxyForFreeze()`）与此无关，它有用例。
- **产品配置。** XML 配置没有被解析。`SceneConfigStub` 默认只有仓库公共配置（`resources/config/other/display_manager_config.xml`）的内容，产品特有的配置需要用例自己设置。启动日志中的 `ConfigureCastParams: not find cast bundleName in config xml` 是这个原因。
- **进程级的状态。** 静态变量和进程级的单例在用例之间不重置，见第 7.4 节。
- **设备的形态。** 测试程序的设备表目前只有手机和只有一个 display 的折叠屏两种设备，见第 7.5 节。其它形态的设备（其它类型的折叠屏、平板、PC 以外的形态）需要在设备表中登记，并确认替身对传感器、启动参数和产品配置提供的数据够用。设备的形态在一个进程中不能改变。
- **传感器的数据。** 折叠屏的用例直接报告霍尔传感器和角度传感器的数值，没有模拟传感器数据随时间变化的过程，也验证不了 DMS 对传感器数据频率的处理。
- **标准库。** 默认的编译器是产品使用的 LLVM 编译器，但标准库是主机的 libstdc++，与产品使用的 LLVM 标准库在个别行为上可能有差异。
- **替身的范围。** 替身只实现了 DMS 用到的行为，与真实的系统服务存在差异。替身返回的值需要用例设置，没有设置的返回默认值，这与真实服务的行为可能不同。
- **编译宏。** 主机侧只编译一种配置。产品的构建配置变化时，需要同步 `CMakeLists.txt` 中的编译宏。产品源文件由构建自动收集，主机侧编译 DMS 目录下的全部源文件，不随产品构建的条件增减，见第 4 节。

## 12. 待确认事项

实现过程中发现下面这些产品的疑似问题。它们都没有修改产品代码，需要产品的维护者确认。第 1 到 27 项大多没有把当前行为写成用例的断言；第 28 项以后的用例固定了其中几项的当前行为，以免重构时无意中改变它，各项的说明写明了是哪一些。

1. **`DestroyInstance()` 的判断条件写反了**，见第 7.2 节。修复它属于产品代码的改动，需要单独确认。
2. **`ClientAgentContainer::UnregisterAgent()` 没有清理 `agentPidMap_` 和 `agentSystemMap_`。** 位于 `utils/include/client_agent_container.h`。`RegisterAgent()` 把 agent 记入这两个表，通用的注销函数只把 agent 从类型的集合中移除，两个表中的强引用一直保留。容器属于进程级的单例，因此注销或者去世的客户端的 agent 对象在进程存活期间不会被释放。属性监听使用的 `UnRegisterAllAttributeAgent()` 会清理这两个表，两个注销函数不一致。
3. **`RegisterDisplayManagerAgent()` 与 `UnregisterDisplayManagerAgent()` 对 `DISPLAY_ATTRIBUTE_CHANGED_LISTENER` 的处理不对称。** 位于 `screen_session_manager.cpp`。注册时把它当作普通的 agent 类型处理，注销时只到属性监听的容器中查找。通过通用接口注册的这个类型无法注销。产品中的客户端注册这个类型时使用的是另一个接口 `RegisterDisplayAttributeAgent()`，所以现有客户端不受影响。
4. **同一块屏幕重复报告接入时，DMS 再次通知 SceneBoard。** `OnScreenChange()` 对同一个屏幕号的第二次 `CONNECTED` 报告保留原来的会话，但会再调用一次 `OnScreenConnectionChanged()` 和 `NotifyScreenModeChange()`，并且 `connectScreenNumber_` 再加一。目前没有确认设备上是否存在这样的调用路径：硬件 Composer 重启后的报告走的是 `OnScreenChange()` 中提前返回的分支，不会到这里。用例 `KeepsScreenSessionOnRepeatedConnect` 只断言会话和 display 的数量，没有断言通知的次数。
5. **`GetExtendScreenConnectStatus()` 没有权限校验。** 这一组的其它查询接口对非系统应用返回错误（如 `GetAllScreenInfos()`）或者默认值（如 `GetDeviceScreenConfig()`）。这个接口不检查调用方，直接返回状态。状态只在SuperFold 折叠屏设备上更新，其它设备上始终是 `UNKNOWN`。目前没有确认不加校验是有意的还是遗漏。
6. **`SetFoldDisplayModeFromJs()` 结束后置自拍时没有清除后置自拍的状态。** 位于 `screen_session_manager.cpp` 的 `SetFoldDisplayModeFromJs()`。原因是 `backSelfie` 时，DMS 调用 `UpdateCameraBackSelfie(true)`，向 SceneBoard 客户端报告 `OnCameraBackSelfieChanged(0, true)`。原因是 `exitBackSelfie` 时，DMS 只调用 `SetBackSelf(false)` 和 `ExitCoordinationAndRecoverDisplayMode()`，不调用 `UpdateCameraBackSelfie(false)`，SceneBoard 客户端收不到 `OnCameraBackSelfieChanged(0, false)`，`isCameraBackSelfie_` 保持为 true。产品代码中只有 `single_display_pocket_fold_policy.cpp` 的一处向 `UpdateCameraBackSelfie()` 传入 false。这个结果是在只有一个 display 的折叠屏设备上观察到的，没有确认其它形态的设备上是否相同。
7. **解锁折叠状态后，显示模式不随设备当前的姿态改变。** `FoldScreenBasePolicy::LockDisplayStatus()` 只保存锁的标志。在只有一个 display 的折叠屏设备上，锁定期间把设备折叠，显示模式保持不变；解锁后设备仍然是折叠的，显示模式也保持不变，直到折叠状态下一次变化。用例 `TheDisplayModeWaitsForTheNextChangeOfTheFoldStatusAfterTheUnlock` 按这个行为断言。没有确认这是有意的还是遗漏。
8. **DMS 不检查显示模式是否适用于设备。** 在只有一个 display 的折叠屏设备上，`SetFoldDisplayMode()` 和 `SetFoldDisplayModeFromJs()` 对 `SUB`、`COORDINATION` 和 `GLOBAL_FULL` 照常设置显示模式并报告给两个监听者，而只有 `MAIN` 和 `FULL` 使 DMS 改变屏幕的属性。用例按当前的行为断言。
9. **物理屏幕做镜像后，用返回的屏幕组编号查不到屏幕组。** `MakeMirror()` 返回 `DM_OK`，输出的屏幕组编号是 1，与之后 `MakeExpand()` 返回的编号相同。此后 `GetScreenGroupInfoById()` 用这个编号查询返回空；`MakeExpand()` 之后可以查到。镜像的关系本身有记录：`GetScreenCombination()` 对显示其它屏幕内容的那块屏幕回答 `SCREEN_MIRROR`。位于 `DoMakeMirror()`。
10. **管理员禁止镜像时，只有 `MakeMirror()` 拒绝。** 系统参数 `persist.edm.disallow_mirror` 为 true 时，`DoMakeMirror()` 返回 `DM_ERROR_INVALID_PERMISSION`。`MakeExpand()` 不检查这个参数，照常返回 `DM_OK`。没有确认这个参数是否也应当限制其它让一块屏幕显示另一块屏幕的方式，例如 PC 上的 `SetMultiScreenMode()`。
11. **`MakeMirror()` 对无效的参数返回 `DM_ERROR_NULLPTR`。** 主屏幕不存在、显示它的屏幕不存在、列表为空、让一块屏幕显示它自己时，`DoMakeMirror()` 都返回 `DM_ERROR_NULLPTR`。参数无效时，其它接口大多返回 `DM_ERROR_INVALID_PARAM`。
12. **窗口镜像登记监听者失败时，`MakeWindowMirror()` 仍然返回 `DM_OK`。** `RegisterWindowMirrorListenerLocked()` 的结果只写进日志。此后窗口的 Surface 变化时，DMS 不会更新录制配置，调用方得到的回答却是成功。这个结果是在主机上让 SceneBoard 客户端拒绝登记时观察到的，没有确认设备上是否会出现登记失败。
13. **`SetVirtualScreenAutoRotation()` 对非系统应用返回的错误码与相邻的接口不同。** 它返回 `DM_ERROR_INVALID_PERMISSION`（201），同一个文件中相邻的虚拟屏设置接口（例如 `SetVirtualMirrorScreenCanvasRotation()`、`SetVirtualScreenRefreshRate()`）返回 `DM_ERROR_NOT_SYSTEM_APP`（202）。用例按当前的行为断言。
14. **`SetVirtualScreenCursorMode()` 没有调用方检查。** 非系统应用调用时返回 `DM_OK`，DMS 把光标模式传给 RenderService。相邻的虚拟屏设置接口都要求调用方是系统应用。与第 5 项一样，没有确认不加校验是有意的还是遗漏。
15. **`SetVirtualScreenSecurityExemption()` 不检查屏幕是否存在。** 对不存在的屏幕，DMS 不返回错误，直接调用 RenderService，并按 RenderService 的回答返回结果。替身的 RenderService 总是成功，所以主机上返回 `DM_OK`。相邻的接口对不存在的屏幕返回 `DM_ERROR_INVALID_PARAM`。
16. **`SetScreenColorTransform()` 不做任何事情。** DMS 检查调用方和屏幕之后调用 `ScreenSession::SetScreenColorTransform()`，后者只写一条日志，返回 `DM_OK`，不调用 RenderService。没有确认这个接口是否还在使用。
17. **等待屏幕遮罩的条件变量没有判断条件。** PC 上 `MultiScreenModeChange()` 等待 `screenMaskCV_`，最长 `CV_WAIT_SCREEN_MASK_MS`（500 毫秒）。`NotifyScreenMaskAppear()` 只调用 `notify_all()`，不记录遮罩已经出现。SceneBoard 客户端在 DMS 开始等待之前报告遮罩时，这次通知不起作用，DMS 会等满 500 毫秒。影响小，只延长一次模式切换的时间。主机上的这一处等待由补丁副本改为立即返回，见第 5.3 节。

另外有下面几处观察。它们不列为疑似问题，只作记录：

- `SetVirtualScreenStatus()` 和 `SetVirtualScreenBlackList()` 的调用方检查中带有 `IsStartByHdcd()` 一项。hdcd 的令牌本来就能通过 `IsSystemCalling()`，这一项不改变行为。
- 色域、像素格式、HDR 格式和色彩空间的查询接口不检查调用方，设置接口要求调用方是系统应用。`GetExpandAvailableArea()` 也不检查调用方。
- `MakeMirrorForRecord()` 和 `QueryMultiScreenCapture()` 只在SuperFold 折叠屏设备上有作用，手机和 PC 上返回错误。
- PC 上 `NotifyExtendScreenDestroyFinish()` 只唤醒等待中的模式切换（`switchUserCV_`），没有报告。
- `SetForceCloseHdr()` 只在状态变化时告诉 display。重新打开 HDR 时，DMS 先向 RenderService 询问屏幕是否正在显示 HDR 内容。
- `SetScreenPrivacyWindowTagSwitch()` 和 `SetScreenPrivacyMaskImage()` 只检查 `Permission::IsSystemCalling()`；相邻的隐私接口检查的是 `SessionPermission::IsSystemCalling()` 和 `IsStartByHdcd()`。
- `SetVirtualDisplayMuteFlag()` 接受 hdcd。虚拟屏没有放进屏幕组时它没有 display node，DMS 不告诉 RenderService；屏幕不存在时相同。
- `AddSurfaceNodeToDisplay()` 和 `RemoveSurfaceNodeFromDisplay()` 在 `ScreenSessionManager` 中没有实现，回答来自接口的默认实现，总是 `DM_OK`。`SetFreeze()` 同样没有实现，返回 false。
- `GetRoundedCorner()` 不改动调用方传入的圆角半径；屏幕不存在时返回 `DM_ERROR_DEVICE_NOT_SUPPORT`。
- `GetDisplayCapability()` 在手机上返回一段 JSON 文本。`GetScreenAreaOfDisplayArea()` 按一块区域在 display 中的位置把它映射到屏幕上。
- `GetPrimaryDisplayId()` 对非系统应用返回 `SCREEN_ID_INVALID`。
- `ProxyForFreeze()` 和 `ResetAllFreezeStatus()` 对非系统应用返回 `DM_ERROR_NOT_SYSTEM_APP`，对 hdcd 返回 `DM_OK`。
- `DumpAllScreensInfo()` 和 `DumpSpecialScreenInfo()` 回答系统服务和 hdcd，系统应用得到空的文本。其中的 `IsStartByHdcd()` 不改变行为：hdcd 的令牌是 native 令牌，本来就能通过 `IsSACalling()`。

需要评审确认的决定：

18. 默认使用源码树自带的编译器，还是主机的 g++，见第 4 节。
19. 第 5.3 节中代替和打补丁的产品文件的范围是否合适。
20. 用例的先后顺序是否需要调整。接口清单的 16 组都已经有用例。第 9.2 节先说明最初写的几组，再按接口清单的顺序说明后来补的各组。是否改成全部按接口清单的顺序排列，需要确认。
21. 用例从哪一层进入 DMS。已确认：用例通过接口 `IScreenSessionManager` 调用 DMS，不使用具体类，也不经过 proxy 和 stub 的参数读写，因此第 1 节的范围不变。原因和名称变化时的修改位置见第 13.4 节。
22. 重构时拆出的新类由入口对象持有，不做成独立单例。已确认，原因和例外情况的处理见第 13.5 节。
23. 接口清单“用例”一栏的统计规则。目前用例的文本中出现 `Dms().方法名(` 就记为“有”，包括只是为了读取状态而调用的接口（例如 `GetDisplayInfoById()`）和为了准备环境而调用的接口（例如 `MakeExpand()`）。是否改成只统计以被测接口的身份调用的声明，见第 13.3 节。
24. RenderService 替身可以设为失败的调用范围。已解决：`RsStub::SetResult()` 对 `RSInterfaces` 的任何方法都有效，用到时在用例中直接设置，见第 5.2 节。
25. 产品代码带时限的等待在主机上立即结束，见第 6.2 节规则 9。用例可以用 `LetTheNextWaitReachItsTimeLimit()` 让一次等待按超时结束，或者用 `WhileWaitingForAConditionVariable()` 安排等待期间执行的代码，所以等待超时之后的分支大多可以验证；不能验证的是等待实际持续的时长和真实的线程竞争。是否接受这个做法，需要确认。
26. 其它设备的用例是否每个用例独占一个进程。目前每种设备的每个用例各启动一个进程，原因见第 7.5 节；另一种做法是同一种设备的用例共用一个进程，由测试基类清理进程级的状态。
27. 第 5 项（`GetExtendScreenConnectStatus()` 没有权限校验）：用例是断言当前的行为，还是只在本文档中记录。目前的用例不断言非系统应用得到的结果。
28. **`GetScreenPower()` 把 RenderService 的电源状态直接当作 `ScreenPowerState` 返回。** 位于 `screen_session_manager.cpp` 的两个 `GetScreenPower()`。RenderService 的 `ScreenPowerStatus` 与 `ScreenPowerState` 只有亮、待机、挂起和熄灭四个值的数值相同。RenderService 的 `POWER_STATUS_DOZE`（7）会被回答为 `POWER_DOZE_SUSPEND`，`POWER_STATUS_DOZE_SUSPEND`（8）会被回答为一个不属于 `ScreenPowerState` 的值。用例只对亮和灭两种状态断言；没有确认设备上 RenderService 是否会报告其它状态。
29. **`SetScreenPowerForSpecifiedId()` 对不存在的 display 也报告屏幕熄灭。** display 不存在时接口返回 false，不告诉 RenderService，但仍然向 display manager 的客户端报告这个 display 的屏幕熄灭。用例 `AnswersNoForADisplayThatDoesNotExistButReportsItsScreenAsOff` 固定了这个结果。
30. **`SetScreenPowerForSpecifiedId()` 在工作线程完成之前就报告。** 这个接口把“告诉 RenderService”交给一个工作线程，最多等待 10 秒。工作线程没有在时限内完成时，DMS 照常向两个监听者报告，而 RenderService 还没有收到状态。用例 `ReportsTheScreenAsOffAlsoWhenNoWorkerThreadPassedTheStateToRenderServiceInTime` 固定了主机上的这个结果，见第 14.10 节。
31. **三个接口没有权限校验。** `GetScreenBrightness()`、`GetBrightnessInfo()` 和 `NotifyAodOpCompletion()` 不检查调用方：前两个直接询问 RenderService，第三个经过的 `IsDisplayAccessAllowed()` 只检查是否多个用户同时使用设备。相邻的接口都要求调用方是系统应用或者 hdcd。与第 5 项一样，没有确认不加校验是有意的还是遗漏。用例不断言非系统应用得到的结果。
32. **延时接口调整调用方给出的值。** `SetScreenOffDelayTime()` 把 301 到 1499 毫秒之间的延时提高到 1500 毫秒，把大于 3500 毫秒的延时限制为 3500 毫秒；`SetScreenOnDelayTime()` 把大于 300 毫秒的延时限制为 300 毫秒。接口返回 DMS 采用的值。用例按当前的行为断言。
33. **`SetPrivacyStateByDisplayId()` 改动调用方传入的表。** DMS 在表中遇到不存在的 display 时，把它从调用方传入的表中删去。用例不断言表的内容。
34. **`SetScreenSkipProtectedWindow()` 只对虚拟屏起作用，对其它屏幕也返回 `DM_OK`。** 屏幕是内置屏幕或者不存在时，DMS 不告诉 RenderService，也不告诉窗口管理服务，但返回 `DM_OK`。用例固定了这个结果。
35. **虚拟屏的包名取决于创建它的调用方。** 只有屏幕管理服务（`NATIVE_SCREEN_MANAGER`）创建虚拟屏时，DMS 才从选项中读取包名；其它调用方创建虚拟屏时，DMS 把包名换成调用方自己的包名。另外，`GetBundleName()` 对不存在的 display 返回 `DM_ERROR_ILLEGAL_PARAM`。
36. **`CreateVirtualScreen()` 成功时不设置 `*errorCode`。** 失败的分支都写入错误码，成功的分支不写，调用方得到的仍是它传入的值。
37. **几个接口在失败时不设置错误码。** `GetDisplaySnapshot()`、`GetDisplaySnapshotWithOption()` 和两个 HDR 截图接口在 display 不存在或者 RenderService 拍摄失败时返回空图片，但不写 `*errorCode`。`GetScreenCapture()` 在入口处要求 `*errorCode` 已经是 `DM_OK`，见 `checkCaptureParam()`。`HasImmersiveWindow()` 在没有登记 SceneBoard 客户端时返回 `DM_ERROR_NULLPTR`。用例对这些情况只断言返回的结果。
38. **两处与截图有关的行为。** `NotifyCaptureStatusChanged()` 不带参数的重载在报告之前把 `isScreenShot_` 置为 false，所以一次截图之后 `IsCaptured()` 立即恢复为 false，只有在存在虚拟屏等持续投屏的情况时才为 true。`GetSnapshotByPicker()` 在截图扩展不能连接时返回空图片和 `DM_ERROR_DEVICE_NOT_SUPPORT`。用例固定了这两个结果。
39. **`UpdateScreenRotationProperty()` 在旋转开始的报告中也采用边界。** 旋转开始的报告带着屏幕转动之前的边界，DMS 像对待其它报告一样采用它。用例 `TellsRenderServiceWhenTheRotationBegins` 固定了这个结果。没有确认这是有意的还是遗漏。
40. **两个接口的回答值得留意。** `SetSystemKeyboardStatus()` 要求调用方是系统服务：系统应用调用时返回 `DM_ERROR_NOT_SYSTEM_APP`；系统服务调用时，它只在SuperFold 折叠屏设备上有作用，在手机上返回 `DM_ERROR_DEVICE_NOT_SUPPORT`。`SetScreenSwitchState()` 对非系统应用返回 `DM_ERROR_INVALID_PERMISSION`，而 `SetSystemKeyboardStatus()` 在同一情况下返回 `DM_ERROR_NOT_SYSTEM_APP`；它在手机上也返回 `DM_ERROR_DEVICE_NOT_SUPPORT`。接口清单记录这两个接口的调用方是 Lite 客户端。用例按当前的行为断言。
41. **`UnregisterDisplayManagerAgent()` 对没有登记过的监听者返回 `DM_OK`。** 返回值不能说明是否有一个登记结束了；已经登记的其它监听者不受影响。用例 `AnswersOkWhenAListenerIsUnregisteredThatWasNotRegistered` 固定了这个结果。

## 13. 外部接口清单

本节回答“JS 和其它 SA 进入 DMS 的调用是否都经过 `screen_session_manager_stub.cpp` 和 `screen_session_manager_lite_stub.cpp`”，作为选取用例入口的依据。统计基于当前代码（合并上游 master `b064a15cfe` 之后），只检查了本仓库的产品代码。接口方法一级的完整清单见 `dms_external_interfaces.md`，那里的表格由 `window_scene/test/dms_host_test/tools/gen_external_interfaces.py` 生成。

结论：JS 和其它 SA 主动发起的请求都经过这两个文件。系统对 DMS 的生命周期调用、其它组件发给 DMS 的回调、DMS 发给客户端的通知不经过它们。

### 13.1 请求

合一架构下，跨进程的请求从下面两个 `OnRemoteRequest()` 进入 DMS。两者都先校验 interface token，再按请求码分发。

| 入口 | 请求数 | 调用方 |
| --- | --- | --- |
| `ScreenSessionManagerStub::OnRemoteRequestInner()`，请求码为 `DisplayManagerMessage` | <!-- GEN:requests:handled -->201<!-- /GEN --> | SceneBoard 使用的 JS 接口（`window_scene/interfaces/kits/napi/` 下的 `screen_session_manager` 和 `transaction_manager`）；窗口管理服务（`window_scene/session_manager/`、`window_scene/session/host/`、`wm/src/root_scene.cpp` 等）；`DisplayManager` 客户端（`dm/src/display_manager_adapter.cpp`）；Lite 客户端（`dm_lite/` 的 `DisplayManagerLiteProxy`） |
| `ScreenSessionManagerLiteStub::OnRemoteRequest()`，请求码为 `ScreenManagerLiteMessage` | 9 | `SessionManagerLite`（`window_scene/session_manager/`），远端对象由 `MockSessionManagerService::GetScreenSessionManagerLite()` 提供 |

SceneBoard 使用的 JS 接口、窗口管理服务和 `DisplayManager` 客户端通过 `ScreenSessionManagerProxy` 发出请求，前两类经由 `ScreenSessionManagerClient`。Lite 客户端通过 `DisplayManagerLiteProxy` 发出请求，使用同一套请求码。lite stub 是转发接口，见 `README.md` 第 9 节。

`DisplayManagerMessage` 共有 <!-- GEN:requests:all -->211<!-- /GEN --> 个值，其中：

- <!-- GEN:requests:handled -->201<!-- /GEN --> 个由合一架构的 stub 处理。
- 4 个是编号区间的起点（如 `TRANS_ID_SCREEN_BASE`），与所在区间的第一个请求码取值相同，不是单独的请求。
- 6 个在合一架构的 stub 中没有对应的分支，请求会进入 `default` 分支并交给 `IPCObjectStub::OnRemoteRequest()`：`TRANS_ID_ADD_SURFACE_NODE`、`TRANS_ID_ADD_VIRTUAL_SCREEN_SURFACE`、`TRANS_ID_REMOVE_SURFACE_NODE`、`TRANS_ID_REMOVE_VIRTUAL_SCREEN_SURFACE`、`TRANS_ID_SET_FREEZE_EVENT`、`TRANS_ID_SET_VIRTUAL_SCREEN_AS_DEFAULT`。本仓库的 proxy 中只有 `AddVirtualScreenSurface()` 和 `RemoveVirtualScreenSurface()` 会发送其中的 2 个请求，其余 4 个请求没有找到发送方，详见 `dms_external_interfaces.md` 第 5.1 节。

stub 对每个请求码的处理方式相同：从 `MessageParcel` 中读出参数，调用 `IScreenSessionManager` 中声明的同名虚函数，把结果写入回复。接口的逻辑都在 `ScreenSessionManager` 对这些虚函数的实现中，stub 只负责参数的读写。

### 13.2 不经过 stub 的入口和出口

| 类别 | 内容 | 用例中的处理方式 |
| --- | --- | --- |
| 系统能力的生命周期 | `OnStart()`、`Dump()`。`ScreenSessionManager` 没有重写 `OnStop()` | 测试基类通过 samgr 的替身启动 DMS，即调用 `OnStart()`；两个 dump 接口有用例，见第 9.2 节“信息导出”，但没有用例经过 samgr 的 `Dump()` 入口 |
| 其它组件发给 DMS 的回调 | RenderService 的屏幕变化回调；旋转传感器和帐篷态传感器的数据；系统参数的变化（`WatchParameter`）；samgr 的系统能力状态通知；公共事件；agent 和 SceneBoard 客户端的死亡通知 | 用例通过替身或直接调用 DMS 登记的回调来触发 |
| DMS 内部的直接调用 | DMS 目录内的代码通过 `ScreenSessionManager::GetInstance()` 直接调用，例如折叠策略、屏幕状态机和 dump | 属于内部实现，不作为用例的入口 |
| DMS 发给客户端的通知 | 通过 `IScreenSessionManagerClient` 和 `DisplayManagerAgent` 发出的通知 | 用例用它们断言结果 |

`ScreenSessionManager::GetInstance()` 在本仓库 DMS 目录之外的产品代码中没有调用者。SceneBoard 等其它仓库不在本仓库中，没有检查。

### 13.3 现有用例经过的接口

第 9.2 节的用例和测试基类经过了 `IScreenSessionManager` 的哪些声明，见 `dms_external_interfaces.md` 第 4 节的“用例”一栏。该栏由脚本生成：用例直接调用的声明标为“有”，只有测试基类在准备环境时调用的声明标为“仅测试基类”，其余为空。

“有”表示用例调用过这个声明。用例为了读取状态而调用的声明（例如 `GetDisplayInfoById()`）和为了准备环境而调用的声明（例如 `MakeExpand()`）也在其中，所以“有”不表示这个声明已经有以它为被测对象的用例。哪些声明属于这种情况，见第 9.2 节；是否调整统计规则，见第 12 节第 23 项。

### 13.4 用例的入口

用例通过接口 `IScreenSessionManager` 访问 DMS：基类的 `Dms()` 返回这个接口的引用，用例调用接口上的方法。这样选择的原因：

- 接口是 stub 调用的一组方法，也是 proxy 和所有调用方依赖的一组方法。重构不改变对外接口，因此用例不受 DMS 内部代码结构调整的影响。
- 从 stub 的入口到接口方法的实现之间只有参数的读写（第 13.1 节）。这一层不随重构变化，用例不经过它，也就不需要为主机侧实现 `MessageParcel`。
- 通过接口类型调用时，编译器会拒绝使用只在具体类上才有的进程内访问方法，用例因此不会依赖即将变动的内部代码。

用例断言的是从外部能看到的结果，不断言内部的类、函数和调用顺序，写法见第 8.1 节。从外部看不到的行为因此不受用例保护，这是有意的：重构可以自由地改变这些行为。

名称或位置变化时需要修改的地方：

| 变化 | 需要修改的地方 | 用例是否要改 |
| --- | --- | --- |
| 接口类改名 | `framework/dms_host_test_base.h` 中的 include 和 `Dms()` 的声明，`framework/dms_host_test_base.cpp` 中 `Dms()` 的定义，共 3 处 | 不用改，用例中不出现接口类的名字 |
| 接口方法改名 | 调用了这个方法的用例 | 要改，把调用处的方法名换掉，编译器会指出每一处 |
| 具体类改名、拆分或不再是单例 | `framework/dms_host_test_base.cpp` 中创建实例和替换单例的部分 | 不用改 |
| 源文件在 DMS 目录内新增、改名或移动 | 不用修改，构建自动收集，见第 4 节 | 不用改 |
| 源文件移到 DMS 目录以外 | 把新的目录加进 `DMS_PRODUCT_SOURCE_DIRS`，或把文件加进 `DMS_PRODUCT_EXTRA_SOURCES` | 不用改 |
| 头文件目录新增或移动 | `CMakeLists.txt` 中 `dms_host_test_build` 的头文件目录列表 | 不用改 |
| 被代替的产品文件移动 | `CMakeLists.txt` 中的 `DMS_HOST_REPLACED_PRODUCT_SOURCES` | 不用改 |
| 打补丁的产品文件移动 | `CMakeLists.txt` 中的 `DMS_HOST_PATCHED_SOURCES` 和 `tools/gen_replaced.py` 中的路径 | 不用改 |
| DMS 目录本身改名 | 以上各项中写有这个目录的路径的地方 | 不用改 |
| 对外的行为变化 | 记录了旧行为的断言 | 要改，这是用例应当发现的变化 |

框架中与 DMS 的具体类和文件位置有关的部分只有三处：测试基类（`framework/dms_host_test_base.*`）、构建配置（`CMakeLists.txt`）和生成补丁副本的脚本（`tools/gen_replaced.py`）。另外，`stubs/replaced/` 中代替 DMS 内部单元的文件与这些单元一一对应，单元变化时它们也要跟着变。替身的其余部分、假队列、两个监听者的 mock 和用例都不依赖 DMS 的内部结构。

### 13.5 对重构的建议：新类由入口对象持有

用例之间互相隔离，依赖一件事：每个用例都新建一个入口对象（现在是 `ScreenSessionManager`），用例结束后销毁它，见第 7.4 节。因此建议重构时把拆出来的新类做成入口对象的成员，不做成独立的单例。

| 新类的做法 | 对用例的影响 |
| --- | --- |
| 由入口对象持有：在 `OnStart()` 中创建，作为入口对象的成员，随入口对象销毁 | 每个用例拿到的都是新对象，测试框架不需要为它增加代码 |
| 进程级的单例：有自己的 `GetInstance()`，实例不随入口对象销毁 | 单例在同一进程的用例之间保留，会把上一个用例的登记记录和缓存的指针带到下一个用例。测试基类要为每个这样的单例补充清理代码，前提是它有办法重置 |

现有的 `ScreenSessionManagerAdapter` 就是进程级的单例：它保存客户端登记的 agent，在 DMS 销毁后仍然存在。测试基类因此在停止 DMS 之前逐个类型注销 agent；由于第 12 节第 2、3 项的问题，这些 agent 对象最终仍被它持有。

另一个后果更直接：单例如果用 `sptr` 持有入口对象，上一个用例的入口对象就无法销毁。测试基类在销毁前检查引用计数，遇到这种情况时每个用例都会失败，见第 7.4 节。

这样做的代价是，进程内其它代码要使用新类时需要通过入口对象获取，不能直接调用新类的 `GetInstance()`。

这是对重构的建议，不是测试框架的要求。某个新类必须做成单例时，测试框架可以适应：在测试基类中为它补充清理代码，用例本身不用修改。

## 14. 逐步讲解

本节按学习的顺序把框架讲一遍，供第一次接触框架的读者阅读，内容来自对框架的讨论。其中几步的末尾有一道检查题，答案附在后面。各步的细节在第 3 节到第 8 节，本节在相应的位置给出章节号。

### 14.1 总体思路：要解决的三个问题

把 DMS 的源码原样放到主机上编译和运行，会卡在三个问题上。框架的三个部分分别解决它们：

| 问题 | 解决办法 | 位置 |
| --- | --- | --- |
| DMS 一启动就要找其它服务，例如 samgr、RenderService、电源管理和传感器，主机上都没有 | 替身：与真实服务同名的假实现 | `stubs/` |
| DMS 靠线程、队列和定时器工作，测试中等不起，运行的结果也不确定 | 假队列和假时钟 | `stubs/fake_queue/` |
| 需要有人启动 DMS，造出“一块屏幕接入”这样的事件，并检查结果 | 测试基类和用例 | `framework/`、`test/` |

DMS 自己的源码是测试的对象，基本原样编译。三者之间的关系如下：

```
用例（test/）
    调用 DMS 的接口，检查结果
        ▼
DMS 的产品代码（基本原样编译）
    调用外部服务
        ▼
替身（stubs/）：冒充 RenderService、samgr、电源管理等
```

没有按原样编译的产品文件共 16 个：6 个由主机实现代替，10 个使用补丁副本，见第 14.7 节和第 5.3 节。

**检查题：** 用例调用 `SetScreenActiveMode()` 时，DMS 内部有一步是“把新的屏幕模式告诉 RenderService”。这一步执行的是谁的代码？

**答：** 执行的是替身的代码，即 `stubs/graphic_2d/` 中对 RenderService 接口的实现。替身记下 DMS 的这次调用并返回结果，用例通过这条记录确认 DMS 确实把新的模式告诉了 RenderService。

### 14.2 编译：可执行文件由哪些部分组成

在框架目录下执行 `./run.sh`，它依次做三件事：

1. 配置。确定编译器（默认使用 OpenHarmony 源码树自带的编译器，源码树中没有时使用主机的 g++），找到源码树中的 googletest 和 securec，运行 `tools/gen_replaced.py` 生成补丁副本、`tools/gen_listener_mocks.py` 生成监听者 mock 的方法。
2. 编译并链接，生成可执行文件 `~/.cache/dms_host_test/dms_host_test`。
3. 运行这个可执行文件。

带 `--report` 选项时再多做一件事：运行 `tools/gen_external_interfaces.py`，填写文档中的生成内容，报告需要处理的事项，见第 15 节。

可执行文件由六部分链接而成，DMS 和用例在同一个文件、同一个进程中：

| 部分 | 内容 | 来源 |
| --- | --- | --- |
| 测试框架 | gtest 和 gmock | 源码树的 `third_party/googletest` |
| securec | `memcpy_s` 等安全函数 | 源码树的 `third_party/bounds_checking_function` |
| DMS 产品代码 | DMS 目录下的源文件，加上 DMS 用到的、位于这个目录以外的 26 个文件 | 仓库中的产品代码 |
| 替身 | `stubs/` 下的全部源文件 | 框架目录 |
| 框架 | 测试基类等 | `framework/` |
| 用例和程序入口 | `test/` 下的用例、框架自检用例和程序入口 `framework/test_main.cpp` | `test/`、`framework/` |

编译时定义了产品在手机上使用的那组编译宏，例如 `FOLD_ABILITY_ENABLE` 和 `WM_MULTI_SCREEN_ENABLE`，见第 5.5 节。因此在主机上编译出的 DMS 与手机上的 DMS 有相同的功能。

产品源文件共 83 个，分为三类：

| 类别 | 数量 | 说明 |
| --- | --- | --- |
| 原样编译 | 76 | |
| 编译补丁副本 | 2 | `setting_provider.cpp` 和 `screen_session_manager_stub.cpp`。另有 3 个头文件使用补丁副本，不计在这里 |
| 由主机实现代替 | 5 | 见第 14.7 节 |

DMS 目录下另有 4 个文件不参与编译，它们不计在这 83 个之中：`screen_session_manager_proxy.cpp`、`screen_session_manager_lite.cpp`、`screen_session_manager_lite_proxy.cpp` 和 `screen_session_manager_lite_stub.cpp`。

产品目录下新增的源文件和 `test/` 下新增的 `*_test.cpp` 都由构建自动收集，不用修改构建文件，见第 4 节。

**检查题：** 为什么 `screen_session_manager_proxy.cpp` 可以不编译，而 `screen_session_manager_stub.cpp` 必须编译？

**答：** `ScreenSessionManagerStub` 是产品类 `ScreenSessionManager` 的基类，不编译它，产品类就无法编译。`ScreenSessionManagerProxy` 是其它进程中的客户端向 DMS 发消息时使用的类，而用例在 DMS 所在的进程内直接调用接口，用不到它。

### 14.3 假队列：异步任务怎样执行

在设备上，DMS 的大部分工作不是当场做完的：它用 `PostTask` 把工作投递到队列，由其它线程稍后执行；定时器让工作在一段时间之后执行。主机上的测试不能这样运行：线程的执行时刻不确定，等待也太慢。框架用假队列代替它们，见第 6 节：

- 投递只是登记。产品代码照常调用 `PostTask`，任务进入等待列表，并记下到期时刻。全程不创建线程。
- 由用例决定何时执行。用例调用 `RunPendingTasks()`，已到期的任务依次执行。
- 时间由用例拨动。用例调用 `AdvanceTime(ms)` 推进假时钟，带延迟的任务因此到期。

假队列模拟的是任务之间的先后顺序，不是并行。全程只有测试线程这一个线程，一个任务执行完，下一个才开始，一个任务执行到一半不会被别的任务打断。因此这套用例发现不了数据竞争和死锁，见第 11 节。

#### 以 `SetScreenActiveMode` 为例

用例 `ScreenActiveModeTest.SetsActiveModeOfBuiltInScreen` 位于 `test/screen_info_test.cpp`：

```cpp
ExpectAnsweredModeId(MODE_OF_60_HZ);     // 调用之前，当前模式是 60 Hz

EXPECT_EQ(Dms().SetScreenActiveMode(BUILT_IN_SCREEN_ID, MODE_OF_90_HZ), DMError::DM_OK);
RunPendingTasks();                      // 执行队列中已到期的任务

EXPECT_TRUE(AskedRenderServiceToSetMode(BUILT_IN_SCREEN_ID));
ExpectAnsweredModeId(MODE_OF_90_HZ);
```

调用 `SetScreenActiveMode()` 时，产品代码依次做下面几件事，其中只有最后两件进入假队列：

| 顺序 | 产品代码做的事 | 是否进入假队列 |
| --- | --- | --- |
| 1 | 检查调用方是不是系统应用 | 否，直接询问替身 |
| 2 | 调用 `rsInterface_.SetScreenActiveMode()`，让 RenderService 切换模式 | 否，替身记下这次调用 |
| 3 | 调用 `rsInterface_.GetScreenActiveMode()`，读回当前的模式 | 否 |
| 4 | 更新屏幕会话中的当前模式，并直接通知 SceneBoard 的客户端，即调用 `OnPropertyChanged()` | 否，当场完成 |
| 5 | `NotifyScreenChanged()`：向 display manager 的客户端报告屏幕有变化 | 是，登记一个任务 |
| 6 | `NotifyScreenModeChange()`：向 display manager 的客户端发送全部屏幕的信息 | 是，登记一个任务 |

调用返回后，队列中等待的任务如下：

```
waitAnimationFinishToDownwardDisplayNode100    到期时刻 18000 毫秒
NotifyScreenChanged:SID:0                      到期时刻 0
NotifyScreenModeChange                         到期时刻 0
```

到期时刻按假时钟计算。第一个任务在用例开始之前就已经在队列中，要到第 18 秒才到期；用例没有推进时钟，它一直等待，用例结束时被丢弃。`RunPendingTasks()` 执行另外两个任务之后，它们调用的 `OnScreenChange()` 和 `NotifyScreenModeChange()` 才到达 display manager 的客户端。

#### 什么时候调用 `RunPendingTasks()`

假队列中的任务只在有人调用 `RunPendingTasks()` 时执行，而且只执行当时已经到期的任务。以默认的测试基类为例，一个用例从头到尾，`RunPendingTasks()` 在下面的时刻被调用：

| 时刻 | 谁调用 | 目的 |
| --- | --- | --- |
| 用例开始之前 | 测试基类的 `SetUp()`，有内置屏幕的用例共 3 次：`StartDms()` 中 2 次，接入内置屏幕时 1 次 | 把 DMS 启动和内置屏幕接入时投递的任务执行完，用例开始时没有积压的任务 |
| 用例执行中 | 用例自己，或者 `ConnectScreen()`、`DisconnectScreen()` 这类辅助函数 | 执行这次操作触发的异步任务 |
| 用例结束之后 | 没有调用 | 留在队列中的任务在 `StopDms()` 中被丢弃，不会留到下一个用例 |

任务的执行时刻取决于它是怎样投递的：

| 投递方式 | 执行时刻 |
| --- | --- |
| 不带延迟，在用例调用 DMS 接口的过程中投递，这是最常见的情况 | 下一次 `RunPendingTasks()` |
| 不带延迟，在同一个队列的某个任务执行的过程中投递 | 立即执行，嵌套在当前任务中，见第 6.2 节第 4 条 |
| 带延迟 | 用例调用 `AdvanceTime()` 使它到期之后，下一次 `RunPendingTasks()` |

因此，用例关心的结果如果是由异步任务产生的，用例必须调用 `RunPendingTasks()`。

#### 实验：删去 `RunPendingTasks()`

把 `ScreenActiveModeTest` 的两个用例中的 `RunPendingTasks()` 删去后运行，结果如下，验证之后文件已经恢复：

| 用例 | 结果 | 原因 |
| --- | --- | --- |
| `SetsActiveModeOfBuiltInScreen` | 通过 | 它检查的是 RenderService 替身的调用记录和当前模式，两者都不依赖队列中的任务 |
| `ReportsChangedActiveModeToListeners` | 失败 | 它要求 `OnScreenChange()` 和 `NotifyScreenModeChange()` 各被调用一次，这两个调用要等队列中的任务执行后才会发生 |

失败时 gmock 报告两条 `Expected: to be called once` 和 `Actual: never called - unsatisfied and active`。`OnPropertyChanged()` 没有被报告，因为它是同步发出的，不经过队列。

这个实验说明两点。一个用例只检查它写到的东西：前一个用例通过，不代表 DMS 发出了报告，所以还需要后一个用例。用例在检查 DMS 发给监听者的报告之前，必须先调用 `RunPendingTasks()`。

### 14.4 替身：外部服务怎样被换掉

产品代码不需要修改。`CMakeLists.txt` 传给编译器的头文件搜索目录按下面的顺序排列：

1. `stubs/` 下的各个目录。
2. 补丁副本所在的目录。
3. 仓库自己的头文件目录。

编译器按这个顺序取第一个名字匹配的文件，所以产品代码中的 `#include` 找到的是替身。例如 `#include <event_handler.h>` 找到的是 `stubs/eventhandler/event_handler.h`，其中的 `EventHandler::PostTask` 把任务交给假队列；`#include <transaction/rs_interfaces.h>` 找到的是 `stubs/graphic_2d/transaction/rs_interfaces.h`，其中的 `RSInterfaces` 是 RenderService 的替身。替身中的类名、方法名和参数与真实的一致，产品代码不用修改就能编译通过。链接时也没有链接 OpenHarmony 的系统库。

替身用在两个方向上：

- DMS 调用外部服务。例如 `rsInterface_.SetScreenActiveMode(0, 1)` 调用的是替身的方法。替身记录这次调用并返回结果，默认是成功。用例可以查询记录，也可以让某个调用返回失败，用来测试 DMS 处理失败的分支。
- 外部服务通知 DMS。DMS 启动时向外部服务登记回调，例如 RenderService 发现屏幕后要调用的回调。主机上这些回调保存在替身中。`ConnectScreen(1)` 让 RenderService 的替身调用 DMS 登记的回调，参数是“屏幕 1 接入”，然后调用 `RunPendingTasks()` 执行 DMS 为此投递的任务。

用例对各类替身的使用方式见第 5.2 节和第 8.2 节，常用的几项如下：

| 替身冒充的对象 | 用例怎样使用 |
| --- | --- |
| RenderService | DMS 启动之前用 `DescribeScreen()` 写入屏幕的分辨率和刷新率；用例中用 `ConnectScreen()` 报告屏幕接入；之后查询 DMS 对 RenderService 的调用记录，或者用 `RsStub::SetResult()` 让一次调用失败 |
| 其它系统服务，例如 samgr、电源管理 | 测试基类用 samgr 的替身启动 DMS；电源、传感器等服务的状态在 `ConfigureDms()` 中设置 |
| 系统参数和产品配置 | 在 `ConfigureDms()` 中设置 |
| 调用方的身份和权限 | 默认是系统应用；需要换身份时在用例中定义 `CallerScope` |
| 线程、队列和定时器 | 假队列：`RunPendingTasks()` 和 `AdvanceTime()` |

`ConfigureDms()` 是测试类可以改写的函数，测试基类在 DMS 创建之前调用它。需要改变环境时，把设置写在这个函数中，见第 8.2 节。

**检查题：** `ConnectScreen(1)` 只是用例中的一个普通函数调用。为什么执行它之后，DMS 会认为 RenderService 发现了一块新屏幕？

**答：** DMS 启动时把“屏幕有变化时调用”的回调登记在 RenderService 的替身中。`ConnectScreen(1)` 让替身用“屏幕 1 接入”为参数调用这个回调。对 DMS 来说，这与设备上 RenderService 报告屏幕接入是同一个入口。DMS 随后为这块屏幕创建会话和 display，并投递报告任务；`ConnectScreen()` 最后调用 `RunPendingTasks()`，这些任务在它返回之前执行完。

### 14.5 启动：测试基类怎样启动一个新建的 DMS

设备上 DMS 的启动过程如下：

1. 加载库时开始启动。进程加载 DMS 所在的库时，产品代码中的全局变量 `REGISTER_RESULT` 开始启动 DMS。
2. 创建实例。产品代码调用 `ScreenSessionManager::GetInstance()`，它发现还没有实例，执行 `new ScreenSessionManager()`。
3. 初始化。系统服务管理器 samgr 接收 DMS 后调用它的 `OnStart()`，DMS 在这里完成初始化。
4. 对外提供服务。`OnStart()` 调用 `Publish()`，把 DMS 登记到 samgr。
5. 登记监听者。SceneBoard 和 display manager 的客户端找到 DMS 后，向它登记监听者。

测试基类的 `StartDms()` 按同样的顺序做这五件事，每一步都通过替身完成：

| 设备上发生的事 | `StartDms()` 中的做法 |
| --- | --- |
| samgr 中已经有包管理服务和窗口管理服务 | 先向 samgr 的替身登记这两个服务 |
| `GetInstance()` 执行 `new ScreenSessionManager()` | 执行 `new ScreenSessionManagerForTest()` |
| samgr 调用 `OnStart()` | 调用替身的 `MakeAndRegisterAbility()`，再调用 `SamgrStub::StartAbilities()`，由它调用 `OnStart()` |
| 客户端向 DMS 登记监听者 | 调用 `SetClient()` 和 `RegisterDisplayManagerAgent()`，登记的是两个 mock |

有三处需要特殊处理，原因见第 7.4 节：

- 产品类的构造函数是 protected 的。测试基类通过派生类 `ScreenSessionManagerForTest` 创建实例，派生类不改变任何行为。
- 产品代码中有几处通过 `GetInstance()` 取 DMS 的实例，它返回静态指针 `singleton_` 指向的对象。测试基类创建实例后把 `singleton_` 指向新实例，停止 DMS 时把它置为空。
- `OnStart()` 给实例增加了一个引用，设备上没有代码释放它。测试基类在 `StopDms()` 中释放这个引用，并检查引用计数是否回到 1。

每个用例的流程见第 7.4 节：`ResetStubs()`、`ConfigureDms()`、`StartDms()`、接入内置屏幕、用例体、校验期望、`StopDms()`。用例通过 `Dms()` 拿到的是 `StartDms()` 创建的对象，它的类型是接口 `IScreenSessionManager` 的引用。用例调用接口上的方法是直接的函数调用，不经过 IPC，也不经过 proxy 和 stub 对参数的读写。

**检查题：** 两个用例在同一个进程中先后运行。前一个用例调用了 `ConnectScreen(1)`，接入了一块扩展屏。后一个用例开始时，DMS 中有几块屏幕？

**答：** 一块，即内置屏幕 0。后一个用例得到的是一个新的 DMS 实例，`ResetStubs()` 已经把 RenderService 的替身恢复为初始状态，前一个用例描述和接入的屏幕 1 不再存在；测试基类在 `StartDms()` 之后重新接入内置屏幕。例外是产品代码中的静态变量和进程级的单例，它们在用例之间保留，见第 7.4 节。

### 14.6 断言：`EXPECT_CALL` 为什么写在调用之前

用例 `ReportsChangedActiveModeToListeners` 检查 DMS 向监听者报告了什么：

```cpp
HWTEST_F(ScreenActiveModeTest, ReportsChangedActiveModeToListeners, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnPropertyChanged(BUILT_IN_SCREEN_ID, _, ScreenPropertyChangeReason::CHANGE_MODE))
        .Times(1);
    EXPECT_CALL(DisplayAgent(), OnScreenChange(_, ScreenChangeEvent::CHANGE_MODE)).Times(1);
    EXPECT_CALL(DisplayAgent(), NotifyScreenModeChange(_)).Times(1);

    EXPECT_EQ(Dms().SetScreenActiveMode(BUILT_IN_SCREEN_ID, MODE_OF_90_HZ), DMError::DM_OK);
    RunPendingTasks();
}
```

用例中没有检查的语句，三条 `EXPECT_CALL` 却写在调用接口之前。原因是 `EXPECT_CALL` 本身不做检查，它向 mock 对象登记一条规则：某个方法带着某些参数会被调用几次。上面的三条规则都要求调用 1 次。其中 `_` 表示任意参数，例如第一条规则要求第一个参数是内置屏幕的编号、第三个参数是 `CHANGE_MODE`，第二个参数可以是任何值。

| 时刻 | 发生的事 | 规则的计数 |
| --- | --- | --- |
| 执行三条 `EXPECT_CALL` | 登记规则，还没有任何调用 | 0 |
| 调用 `Dms().SetScreenActiveMode()` | DMS 调用 `OnPropertyChanged()`，符合第一条规则 | 1 |
| 调用 `RunPendingTasks()` | 队列中的任务调用 `OnScreenChange()` 和 `NotifyScreenModeChange()`，各符合一条规则 | 都是 1 |
| 用例体结束 | 没有检查的语句 | 都是 1 |
| 测试基类执行 `TearDown()` | 逐条核对要求调用的次数和实际调用的次数 | 一致，用例通过 |

使用时要注意三点：

- 检查是自动的。用例体执行完之后，`TearDown()` 校验两个监听者上的全部期望，见第 7.4 节。
- 次数必须相等。`Times(1)` 表示恰好调用 1 次。DMS 没有报告会使用例失败，报告了 2 次也会使用例失败。
- 规则必须先登记。mock 只统计登记之后到达的调用。如果先调用、后登记，那次调用不会被计入，结果是要求调用 1 次、实际调用 0 次，用例失败。

### 14.7 没有按原样编译的产品文件

产品文件有三种处理方式。后两种方式使用的是替代实现或者构建时生成的副本，产品目录中的原文件都不修改。

**(1) 由主机实现代替：`stubs/replaced/` 中的 5 个文件。** DMS 的目录下有 5 个源文件，它们自己没有多少逻辑，作用是调用设备上的外部库：

| 产品文件 | 在设备上调用的外部库 | 作用 |
| --- | --- | --- |
| `screen_sensor_plugin.cpp` | `libmotion_agent.z.so` | 订阅和取消订阅运动传感器的回调 |
| `screen_aod_plugin.cpp` | `libaod_native.z.so` | 查询和停止息屏显示 |
| `screen_edid_parse.cpp` | `libedid_parse.z.so` | 解析显示器提供的 EDID 数据 |
| `screen_scene_config.cpp` | libxml2 | 读取产品的 XML 配置文件 |
| `product_ext_wrapper.cpp` | `libdm_extension.z.so` | 创建产品定制的扩展对象 |

这些库在主机上不存在，这 5 个文件无法原样编译和运行。构建时不编译产品的这 5 个文件，改用 `stubs/replaced/` 中同名的 5 个文件。替代文件使用产品原来的头文件，函数名和参数与产品一致，DMS 的其它代码察觉不到区别，只是这些函数不再去找真实的库。

以 `screen_sensor_plugin.cpp` 为例。产品的 `LoadMotionSensor()` 用 `dlopen` 加载 `libmotion_agent.z.so`，`SubscribeCallback()` 把回调转交给这个库。主机的 `LoadMotionSensor()` 只记下“已加载”的状态，`SubscribeCallback()` 把回调保存在替身 `MotionPluginStub` 中。用例需要模拟一次传感器事件时，通过这个替身触发回调。

代价是这 5 个文件中调用真实库的那部分代码没有被测试到，第 5.3 节第 (1) 类逐个列出了没有被测试到的部分。

**(2) 由替身代替的产品头文件：1 个。** 原因和影响见第 5.3 节第 (2) 类。

**(3) 使用补丁副本的文件：`tools/gen_replaced.py` 生成的 10 个副本。** 脚把这 10 个产品文件各复制一份到构建目录的 `generated/` 下，在副本中修改一两处。副本的路径与原文件相同。

| 产品文件 | 副本中修改的内容 | 原因 |
| --- | --- | --- |
| `ws_common.h` | `BROKER_NOT_START = -1` 改写为 `0xFFFFFFFF` | g++ 不接受在无符号类型的枚举中写负数，改写后数值不变 |
| `wm_common.h` | `ALL = ~0` 改写为 `0xFF`，`INVALID_VALUE = -1` 改写为 `0xFFFFFFFF` | 同上 |
| `screen_session_manager_stub.cpp` | 调换初始化列表中两行的顺序 | g++ 要求初始化的顺序与字段声明的顺序一致 |
| `setting_provider.cpp` | 两处启动真实线程的代码，改为向假队列投递任务 | 真实线程相对于用例的运行时刻不确定 |
| `dms_global_mutex.h` | 带超时的等待改为立即返回。用例可以安排等待期间做的事，或者让这次等待按超时结束 | 否则用例要真实等待，最长 10 秒，见第 14.10 节 |
| `utils/include` 下的 5 个头文件（`future.h` 等） | 包含同目录的头文件时，`#include` 的引号改为尖括号 | 使上一行的修改对包含这些头文件的代码生效，原因见第 5.3 节 |

前三个文件的修改只是换一种写法，数值和行为不变；`setting_provider.cpp` 和 `dms_global_mutex.h` 的修改改变了代码在主机上的执行时序；最后 5 个头文件的修改只改变 `#include` 的写法。

脚本的运行方式：

- 运行时刻：CMake 的配置阶段，即 `run.sh` 的第一步。`run.sh` 每次运行都执行配置，脚本因此每次都运行。不经 `run.sh`、直接用 `cmake --build` 或 `make` 构建时，这 10 个文件和脚本本身有变化才会重新配置，脚本随之重新运行。
- 替换原文件的方式：两个 `.cpp` 由 `CMakeLists.txt` 指定编译副本。头文件的副本所在的目录在头文件搜索路径中排在仓库目录之前，产品代码包含到的就是副本。
- 产品代码变化时：每一处要修改的原文必须在文件中恰好出现指定的次数，否则脚本报错，配置失败。重构改动了其中一处时，需要更新或者删除对应的规则，见第 5.3 节。
- 避免多余的编译：副本的内容没有变化时，脚本不重写文件，包含它的文件不会被重新编译。

由主机实现代替的文件与使用补丁副本的文件有下面两点区别：

| 做法 | 文件数 | 产品的代码是否保留 | 替代的内容怎样产生 |
| --- | --- | --- | --- |
| 由主机实现代替（`stubs/replaced/`） | 5 | 不保留，整个文件重写 | 手写 |
| 使用补丁副本（`tools/gen_replaced.py`） | 10 | 保留，只修改一两处 | 构建时由脚本生成 |

### 14.8 怎样为一个接口写一组用例

以 `SetScreenActiveMode(screenId, modeId)` 为例。它在 `test/screen_info_test.cpp` 中有一组 6 个用例，下面按编写的顺序说明。

**第 1 步：新建文件，写出测试类。**

```cpp
#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "caller_identity.h"
#include "dms_host_test_base.h"
#include "graphic_2d/rs_stub.h"

namespace OHOS::Rosen {
using namespace testing;
using namespace testing::ext;
using DmsHostTest::CallerKind;
using DmsHostTest::CallerScope;
using DmsHostTest::DmsHostTestBase;

namespace {
constexpr ScreenId BUILT_IN_SCREEN_ID = 0;
constexpr uint32_t MODE_OF_90_HZ = 1;
constexpr uint32_t MODE_OF_60_HZ = 3;
} // namespace

class ScreenActiveModeTest : public DmsHostTestBase {
protected:
    // 几个用例都要做的检查写成一个成员函数：DMS 回答的内置屏幕的当前模式。
    void ExpectAnsweredModeId(uint32_t expected) const
    {
        sptr<ScreenInfo> info = Dms().GetScreenInfoById(BUILT_IN_SCREEN_ID);
        ASSERT_NE(info, nullptr);
        EXPECT_EQ(info->GetModeId(), expected);
    }

    // DMS 是否请求 RenderService 设置某块屏幕的模式。
    static bool AskedRenderServiceToSetMode(ScreenId screenId)
    {
        return DmsHostTest::RsStub::Instance().HasCall("SetScreenActiveMode", screenId);
    }
};

// 用例写在这里，见第 3 步。
} // namespace OHOS::Rosen
```

文件放在 `test/` 下，名字以 `_test.cpp` 结尾，构建时自动收集。写法的约定见第 8.1 节：测试类继承 `DmsHostTestBase`；调用 DMS 只用 `Dms()`；用例中不包含产品的头文件，也不使用具体的类。

**第 2 步：确定用例开始时的环境。** 默认的环境是一台已经开机的手机，只有内置屏幕 0，见第 8.2 节。默认环境够用时，测试类中不需要额外的设置，上面的 `ScreenActiveModeTest` 就是这样。需要另一块屏幕、PC、虚拟屏或者折叠屏设备时，改写 `ConfigureDms()` 等函数，或者继承相应的测试基类。例如 `ScreenInfoOfTwoScreensTest` 在 `ConfigureDms()` 中向 RenderService 的替身描述第二块屏幕：

```cpp
void ConfigureDms() override
{
    DmsHostTestBase::ConfigureDms();
    DescribeScreen(SECOND_SCREEN_ID, DmsHostTest::ScreenDescription{ 1920, 1080, { 60 }, 60 });
}
```

`ConfigureDms()` 在 DMS 创建之前执行。描述只说明这块屏幕是什么样的；用例中调用 `ConnectScreen(SECOND_SCREEN_ID)` 之后，这块屏幕才接入。

**第 3 步：按接口的各个分支写用例。** 一个设置屏幕参数的接口通常有下面几种情况，`ScreenActiveModeTest` 为每种情况写了一个用例：

| 情况 | 用例 | 检查的内容 | 用到的手段 |
| --- | --- | --- | --- |
| 正常路径 | `SetsActiveModeOfBuiltInScreen` | 返回值；DMS 请求 RenderService 做了什么；之后 DMS 回答什么 | 替身的调用记录 |
| 对监听者的报告 | `ReportsChangedActiveModeToListeners` | DMS 向两个监听者报告了什么，各几次 | `EXPECT_CALL` |
| 参数指向不存在的屏幕 | `AnswersErrorForUnknownScreen` | 返回的错误码；DMS 没有请求 RenderService；屏幕的模式没有变 | |
| 参数本身无效 | `AnswersErrorForInvalidScreenId` | 同上 | |
| 调用方不是系统应用 | `AnswersErrorToNonSystemCaller` | 返回的错误码；DMS 没有请求 RenderService；屏幕的模式没有变 | `CallerScope` |
| RenderService 失败 | `KeepsActiveModeWhenRenderServiceFails` | 返回的错误码；屏幕的模式没有变 | `RsStub::SetResult()` |

其它类型的接口按同样的思路列出分支。查询接口的分支通常是正常查询、参数错误和调用方的权限；有延迟或者超时的接口还要考虑时间推进之后的行为。

下面是使用 `CallerScope` 和 `RsStub::SetResult()` 的两个用例：

```cpp
HWTEST_F(ScreenActiveModeTest, AnswersErrorToNonSystemCaller, TestSize.Level1)
{
    {
        const CallerScope caller(CallerKind::NON_SYSTEM_APP);

        EXPECT_EQ(Dms().SetScreenActiveMode(BUILT_IN_SCREEN_ID, MODE_OF_90_HZ), DMError::DM_ERROR_NOT_SYSTEM_APP);
    }

    EXPECT_EQ(DmsHostTest::RsStub::Instance().CountCalls("SetScreenActiveMode"), 0u);
    ExpectAnsweredModeId(MODE_OF_60_HZ);
}

HWTEST_F(ScreenActiveModeTest, KeepsActiveModeWhenRenderServiceFails, TestSize.Level1)
{
    DmsHostTest::RsStub::Instance().SetResult("SetScreenActiveMode",
        static_cast<int32_t>(StatusCode::SCREEN_NOT_FOUND));

    EXPECT_EQ(Dms().SetScreenActiveMode(BUILT_IN_SCREEN_ID, MODE_OF_90_HZ), DMError::DM_ERROR_RENDER_SERVICE_FAILED);
    RunPendingTasks();

    ExpectAnsweredModeId(MODE_OF_60_HZ);
}
```

- `CallerScope` 用一对花括号限定范围。它存在期间，调用方是非系统应用；离开花括号之后，调用方恢复为默认的系统应用。
- 调用 `RsStub::SetResult()` 之后，RenderService 的替身对这个方法的每次调用都返回指定的结果。下一个用例开始之前，`ResetStubs()` 把它恢复。

**第 4 步：运行这一组用例，确认预期值。** 只运行这一组用例：

```bash
./run.sh -f 'ScreenActiveModeTest.*'
```

写断言之前需要知道 DMS 在这个接口上做了什么。除了阅读产品代码，还可以让测试程序打印 DMS 向两个监听者发出的全部调用：

```bash
DMS_GV=info ./run.sh --no-build -f '<用例的全名>'
```

预期值以接口的声明和产品代码的本意为准，上面的输出用来核对。实际的行为与预期不一致时，先记录为疑似问题，见第 12 节；不要直接把当前的行为写成断言。

**第 5 步：更新接口清单和设计文档。** 运行 `./run.sh --report`，它更新接口清单：用例调用到的接口，在“用例”一栏中标为“有”，文档中的用例数也随之变化。新增了测试文件时，把文件名写进 `tools/gen_external_interfaces.py` 中 `TEST_SECTIONS` 的对应小节，报告会提醒还没有写进去的文件。然后在第 9.2 节说明这一组用例。

**检查题：** 一个用例要检查两点：传入一块不存在的屏幕时，DMS 既不请求 RenderService，也不改变现有屏幕的状态。这两项检查分别用什么手段？

**答：** 用例 `AnswersErrorForUnknownScreen` 做的就是这两项检查。第一项检查 RenderService 替身的调用记录：`RsStub::Instance().CountCalls("SetScreenActiveMode")` 的结果是 0。第二项在调用之后用查询接口读取屏幕的状态：`ExpectAnsweredModeId(MODE_OF_60_HZ)` 内部调用 `GetScreenInfoById()`，读到的当前模式与调用之前相同。

### 14.9 运行：从 `run.sh` 到用例

运行分为三层：

| 层 | 做什么 |
| --- | --- |
| `run.sh` | 配置并编译，然后启动测试程序 `~/.cache/dms_host_test/dms_host_test`，把过滤条件传给它 |
| 测试程序，入口是 `framework/test_main.cpp` | 检查命令行的选项；让折叠屏设备的用例各在一个进程中运行；在当前进程中运行其余的用例 |
| gtest | 逐个执行用例：创建测试对象，执行 `SetUp()`、用例体和 `TearDown()`，打印每个用例的结果 |

`run.sh` 不调用 `test_main.cpp`，脚本也不能调用 C++ 文件。两者通过可执行文件 `dms_host_test` 连接起来，分三步：

1. **编译时，`test_main.cpp` 的 `main()` 成为程序的入口。** `CMakeLists.txt` 中的 `add_executable(dms_host_test ...)` 把 `framework/test_main.cpp`、`framework/` 下的自检用例和 `test/` 下的用例文件列为可执行文件 `dms_host_test` 的源文件，所以 `test_main.cpp` 中的 `main()` 是这个程序的入口函数。googletest 在这里只编译 `gtest-all.cc` 和 `gmock-all.cc` 两个文件，没有编译自带 `main()` 的 `gtest_main.cc`，因此程序中只有一个 `main()`。
2. **`run.sh` 生成并启动这个程序。** `run.sh` 先执行 `cmake -S <框架目录> -B ~/.cache/dms_host_test` 和 `cmake --build`，生成 `~/.cache/dms_host_test/dms_host_test`。然后它执行这个文件，并把 `-f` 后面的过滤条件作为选项 `--gtest_filter` 传给程序：

   ```bash
   "$executable" --gtest_filter="$filter" "$@"
   ```

   加上 `--isolate` 时，`run.sh` 先带 `--gtest_list_tests` 启动一次程序得到用例的名单，再为每个用例启动一次程序，见本节后面的说明。
3. **操作系统把执行交给 `main()`。** 脚本执行这个文件时，操作系统创建一个新的进程，把可执行文件装入内存。C++ 运行库先初始化全局变量和静态变量，产品代码在此时读取设备的启动参数，然后运行库调用 `main()`。从这一行起，执行的就是 `test_main.cpp` 中的代码，之后由 `main()` 调用 gtest 的 `RUN_ALL_TESTS()`。

下面的命令可以确认程序中的 `main()` 来自 `test_main.cpp`。第一条命令列出程序中名为 `main` 的函数，只有一行；第二条命令把函数的地址换成源文件和行号：

```bash
nm -C ~/.cache/dms_host_test/dms_host_test | grep -w 'T main'
addr2line -e ~/.cache/dms_host_test/dms_host_test -f -C 0xfabd0
```

第二条命令的输出是函数名 `main` 和 `framework/test_main.cpp` 的路径。地址 `0xfabd0` 是一次编译的结果，重新编译后会变化，以第一条命令的输出为准。

常用的命令：

| 命令 | 作用 | 什么时候使用 |
| --- | --- | --- |
| `./run.sh` | 配置、编译并运行全部用例 | 改动之后确认全部用例通过 |
| `./run.sh -f '<pattern>'` | 配置、编译，只运行名字匹配的用例 | 编写和调试一组用例 |
| `./run.sh --no-build -f '<pattern>'` | 不编译，只运行名字匹配的用例 | 代码没有改动，要反复运行同一组用例 |
| `./run.sh --isolate` | 每个用例在一个独立的进程中运行 | 一个用例单独运行时通过，与其它用例一起运行时失败 |

过滤条件的写法与 gtest 的 `--gtest_filter` 相同：`ScreenActiveModeTest.*` 选择一个测试类的全部用例，`ScreenActiveModeTest.AnswersErrorForUnknownScreen` 选择一个用例，`A.*:B.*` 选择两组。

只运行一个测试类时的输出如下，中间的用例省略：

```
Note: Google Test filter = ScreenActiveModeTest.*
[==========] Running 6 tests from 1 test suite.
[----------] Global test environment set-up.
[----------] 6 tests from ScreenActiveModeTest
[ RUN      ] ScreenActiveModeTest.SetsActiveModeOfBuiltInScreen
[       OK ] ScreenActiveModeTest.SetsActiveModeOfBuiltInScreen (0 ms)
...
[----------] 6 tests from ScreenActiveModeTest (2 ms total)

[----------] Global test environment tear-down
[==========] 6 tests from 1 test suite ran. (2 ms total)
[  PASSED  ] 6 tests.
```

每个用例有 `[ RUN ]` 和 `[ OK ]` 两行。失败的用例以 `[  FAILED  ]` 开头，失败的原因打印在它的 `[ RUN ]` 行之后。最后一行 `[  PASSED  ]` 给出通过的用例数。

**折叠屏设备的用例各在一个进程中运行。** 产品代码在一个进程中只读取一次设备的启动参数，折叠屏的策略又是进程级的单例，见第 7.5 节，因此一个进程是一种设备。测试程序启动后先列出被选中的用例，再按测试类的名字把它们分成两组：

- 测试类的名字中含有 `OnFoldDevice` 的用例属于折叠屏设备。测试程序为每一个用例启动一个子进程，并在子进程的环境变量 `DMS_HOST_TEST_PARAMETERS` 中带上折叠屏设备的启动参数。
- 其余的用例在当前进程中运行。

下面的命令选中了一个折叠屏设备的用例和一个手机的用例：

```bash
./run.sh --no-build -f 'ScreenActiveModeTest.SetsActiveModeOfBuiltInScreen:BootParametersOnFoldDeviceTest.AnswersTheBootParametersOfTheDevice'
```

输出中，折叠屏设备的用例是一组，排在前面；手机的用例在后面：

```
[----------] 1 test of the device "fold" runs in a process of the device.
[ RUN      ] BootParametersOnFoldDeviceTest.AnswersTheBootParametersOfTheDevice
[       OK ] BootParametersOnFoldDeviceTest.AnswersTheBootParametersOfTheDevice (0 ms)
[  PASSED  ] 1 test of the device "fold".
Note: Google Test filter = ...:-*OnFoldDevice*.*
[==========] Running 1 test from 1 test suite.
[ RUN      ] ScreenActiveModeTest.SetsActiveModeOfBuiltInScreen
[       OK ] ScreenActiveModeTest.SetsActiveModeOfBuiltInScreen (0 ms)
...
[  PASSED  ] 1 test.
```

**折叠屏的用例怎样写。** 用例的写法与其它用例只有一处不同：测试类的名字中含有 `OnFoldDevice`。用例继承 `FoldDeviceTestBase` 或者 `OpenFoldDeviceTestBase`，例如 `test/fold_screen_test.cpp` 中的这个用例，省略了其余的断言：

```cpp
class FoldStatusOnFoldDeviceTest : public FoldDeviceTestBase {};

HWTEST_F(FoldStatusOnFoldDeviceTest, AnswersThatTheDeviceFolds, TestSize.Level1)
{
    EXPECT_TRUE(Dms().IsFoldable());
    EXPECT_EQ(Dms().GetFoldStatus(), FoldStatus::UNKNOWN);
}
```

**用例怎样跑进另一个进程。** 用例本身不启动进程，从用例的代码中也看不出它运行在哪个进程中。启动进程的是测试程序 `framework/test_main.cpp` 的 `main()`：运行任何用例之前，它为每个折叠屏设备的用例把同一个可执行文件重新启动一次。启动时带上两样东西：一是只选中这一个用例的 `--gtest_filter=测试类.用例`，二是环境变量 `DMS_HOST_TEST_PARAMETERS`，它的值是折叠屏设备的启动参数。

因此同一个可执行文件有两种角色。`main()` 调用 `DeviceOfThisProcess()`（`framework/device.cpp`）读取环境变量，据此判断自己是哪一种：

| | 调度进程 | 设备进程 |
| --- | --- | --- |
| 由谁启动 | 用户，用 `run.sh` 或者直接运行 | 调度进程，用 `fork()` 和 `execv("/proc/self/exe")` |
| `DMS_HOST_TEST_PARAMETERS` | 没有设置 | 以折叠屏设备的启动参数开头 |
| `--gtest_filter` | 用户给的过滤条件 | 一个用例的全名 |
| `main()` 做的事 | 列出用例，分组，为每个折叠屏用例启动一个设备进程，然后自己运行手机的用例 | 直接调用 `RUN_ALL_TESTS()`，只运行一个用例，进程随即结束 |

调度进程按下面的顺序执行，每一步对应 `test_main.cpp` 中的一个函数：

1. **判断角色。** `DeviceOfThisProcess()` 读取环境变量。环境变量没有设置时它返回空，`main()` 执行调度的分支。
2. **列出用例。** `ListSelectedTests()` 启动一个带 `--gtest_list_tests` 的子进程，从它的输出得到被选中的用例的全名。
3. **分组。** `PartitionOf()` 对每个用例调用 `DeviceOfTest()`：测试套的名字中含有 `OnFoldDevice` 的用例归入折叠屏设备，其余的留在调度进程中。设备的名字、名字中的这一段文字和启动参数登记在 `framework/device.cpp` 的设备表中，目前只有 `FOLD` 一项。
4. **逐个启动设备进程。** `RunOnDevice()` 对组中的每个用例调用一次 `RunProcess()`，所以一个用例对应一个进程。
5. **运行其余的用例。** 调度进程把过滤条件改成排除 `*OnFoldDevice*.*`，然后自己运行手机的用例。

`RunProcess()` 是启动进程的函数，它做四件事：调用 `fork()`；在子进程中用 `setenv()` 写入设备的启动参数，再用 `execv("/proc/self/exe", ...)` 重新启动自己，命令行是原来的选项加上新的过滤条件；在父进程中通过管道读取子进程的输出，逐行转印到自己的输出中；用 `waitpid()` 等待子进程结束并取回它的退出码，退出码不为 0 时这个用例计为失败。

设备进程从头执行 `main()`。它启动时环境变量已经设置，`DeviceOfThisProcess()` 返回折叠屏设备，`main()` 不再分发，直接调用 `RUN_ALL_TESTS()`。过滤条件只有一个用例的全名，所以这个进程只运行这一个用例。

对上面这个用例，设备进程的启动等价于下面的命令，可以手工执行：

   ```bash
   DMS_HOST_TEST_PARAMETERS='const.window.foldscreen.type=1,1,3,0;const.display.foldscreen.crease_region=0,1064,2496,171' \
       ~/.cache/dms_host_test/dms_host_test --gtest_filter='FoldStatusOnFoldDeviceTest.AnswersThatTheDeviceFolds'
   ```

设备进程启动后，系统参数的替身从这个环境变量读出设备的启动参数（`stubs/init/parameters.cpp` 中的 `BootParameters()`），产品代码据此把设备当作折叠屏设备。

下面的内容是运行测试程序时用 `ps` 反复采样得到的，命令如下。测试程序在后台运行，前台连续执行 400 次 `ps`，每次记下当时存在的 `dms_host_test` 进程：

```bash
~/.cache/dms_host_test/dms_host_test --gtest_filter='*OnFoldDevice*.*' > /dev/null 2>&1 &
for i in $(seq 1 400); do ps -eo pid,ppid,args | grep '[d]ms_host_test'; done > /tmp/opencode/ps.txt
wait
sort -u /tmp/opencode/ps.txt
```

采到哪些设备进程取决于时机，每次运行的结果不同。一次运行的结果如下，去掉了重复的行。第一行是调度进程，它的父进程是 shell。其余各行是它启动的设备进程，它们的父进程都是调度进程，命令行各带一个用例的全名：

```
PID     父PID   命令行
543425  5342    dms_host_test --gtest_filter=*OnFoldDevice*.*
543449  543425  dms_host_test --gtest_filter=FoldDisplayModeOnFoldDeviceTest.SetFoldDisplayModeChangesTheDisplayMode
543468  543425  dms_host_test --gtest_filter=FoldDisplayModeOnFoldDeviceTest.SetFoldDisplayModeFromJsAcceptsAnUnknownMode
543487  543425  dms_host_test --gtest_filter=FoldStatusLockOnFoldDeviceTest.SetFoldStatusLockedFromJsLocksTheFoldStatus
```

与这个问题相关的还有三点。

**用例为什么不能在运行时把设备改成折叠屏。** 产品代码在进程启动期间读取启动参数，并把结果保存在静态变量中。例如 `screen_session_manager.cpp` 中的 `static bool g_foldScreenFlag = system::GetParameter("const.window.foldscreen.type", "") != "";`，它在 `main()` 之前被执行，之后一直保留读到的值。静态变量在一个进程中只创建一次，用例调用任何接口都改不了它。要得到启动时就是折叠屏设备的状态，只能启动一个新的进程。

**为什么用环境变量传递启动参数。** 启动参数必须在产品代码读取它之前就准备好，而读取发生在 `main()` 之前，见上一段。环境变量由 `execv()` 原样传给新进程，进程启动的第一刻就可以读取。命令行选项不适用：测试程序只接受以 `--gtest_` 开头的选项，其它选项使程序以退出码 2 结束。

**与 `--isolate` 的区别。** `--isolate` 由 `run.sh` 实现：它先列出被选中的用例，再为每个用例启动一个测试程序进程，用来判断一次失败是否与上一个用例保留下来的状态有关。折叠屏用例的进程由测试程序自己启动，与 `run.sh` 无关，所以不加 `--isolate` 时，折叠屏用例也是每个用例一个进程。

测试类的名字写错时，用例会在手机的进程中运行。折叠屏的测试基类在 `SetUp()` 中先调用 `RequireDevice(FOLD)`，确认当前进程是折叠屏设备的进程；不是时用例失败，并说明原因。两个内容相同、只有测试类的名字不同的用例，运行结果如下：

```
[----------] 1 test of the device "fold" runs in a process of the device.
[ RUN      ] ZzFoldProbeOnFoldDeviceTest.NeedsTheFoldDevice
[       OK ] ZzFoldProbeOnFoldDeviceTest.NeedsTheFoldDevice (0 ms)
[  PASSED  ] 1 test of the device "fold".
[ RUN      ] ZzFoldProbeTest.NeedsTheFoldDevice
framework/device.cpp:81: Failure
This test does not run in a process that started as the device "fold". The name of its test suite
must contain "OnFoldDevice": with such a name, the test program starts the process of the device for the test.
[  FAILED  ] ZzFoldProbeTest.NeedsTheFoldDevice
```

**为什么每个折叠屏用例独占一个进程。** 原因有两个。

1. 一个进程只能是一种设备。产品代码在进程启动时读取一次启动参数，之后一直使用读到的结果。例如 `screen_session_manager.cpp` 中的全局变量 `g_foldScreenFlag`，它读取 `const.window.foldscreen.type`，产品代码在 21 处使用它。手机的用例要求进程启动时不是折叠屏设备，折叠屏的用例要求进程启动时是折叠屏设备，同一个进程不能同时满足两者。
2. 折叠屏功能有一部分状态属于整个进程，不属于某一个 DMS 实例。例如折叠屏策略是进程级的单例 `FoldScreenBasePolicy`，开机时折叠屏的电源初始化在一个进程中只执行一次（`SetFoldScreenPowerInit()` 中的 `std::call_once`）。这些状态在进程中的第一个 DMS 实例启动时初始化，测试基类为下一个用例新建 DMS 实例时，它们不会重新初始化。测试框架不修改产品代码，无法重置它们；要得到干净的状态，只能启动新的进程。

属于进程的状态在代码中都由 `static` 保存，产品代码中有三种写法：

| 写法 | 产品代码中的例子 | 说明 |
| --- | --- | --- |
| 文件中的全局变量 | `screen_session_manager.cpp` 中的 `g_foldScreenFlag`、`g_isPcDevice` | 进程启动时创建，进程结束时销毁 |
| 函数中的静态变量 | `FoldScreenBasePolicy::GetInstance()` 中的 `instance_` | 第一次执行到这一行时创建，之后一直是同一个变量 |
| 单例 | `FoldScreenBasePolicy` | 类本身不保存状态。它的唯一对象由上一行中的静态变量保存；对象中的成员变量保存状态，例如 `currentFoldStatus_`、`currentDisplayMode_` 和 `lockDisplayStatus_` |

所以折叠屏策略和静态变量不是两类东西：策略是一个单例，单例的对象由静态变量保存。与此相对，`ScreenSessionManager` 的成员变量属于 DMS 的实例，随实例创建和销毁，测试基类新建实例时它们都是新的。在代码中识别属于进程的状态，看两处：文件中或函数中的 `static`，以及 `GetInstance()`。

下面的三项说明了这两点。实验用环境变量 `DMS_HOST_TEST_PARAMETERS` 直接启动测试程序，让用例运行在指定的进程中，没有修改任何文件。表中的用例数是实验当时的数量：

| 运行方式 | 结果 |
| --- | --- |
| 手机的 662 个用例（含 17 个框架自检用例）在折叠屏设备的一个进程中运行 | 11 个用例失败，其中 7 个在 `FoldStatusOnPhoneTest` 中，另外 4 个在 `DisplayCapabilityTest`、`DisplayStateTest`、`ReportWithoutEffectOnAPhoneTest` 和 `SynchronizePowerTest` 中。例如 `AnswersThatTheDeviceDoesNotFold` 要求 `IsFoldable()` 为 false，在这个进程中它返回 true |
| 折叠屏设备的 33 个用例共用一个进程 | 13 个用例失败，分布在 `FoldDisplayModeOnFoldDeviceTest`（7 个）、`FoldStatusLockOnFoldDeviceTest`（4 个）和 `FoldStatusForceOnFoldDeviceTest`（2 个）中。例如 `SetFoldDisplayModeChangesTheDisplayMode` 单独运行时通过，在同一个进程中排在任何一个折叠屏用例之后运行时失败 |
| 折叠屏设备的 33 个用例各用一个进程 | 33 个用例全部通过 |

没有逐项确认是哪一处进程级的状态导致第二项中的失败。手机的用例只在手机的进程中运行，折叠屏的状态在这样的进程中不变；新建 DMS 实例并重置替身对它们已经足够，所以它们共用一个进程。启动一个进程不到 10 毫秒，33 个折叠屏用例合计约 0.1 秒。

**`--isolate`。** 不加这个选项时，手机的全部用例在同一个进程中先后运行。每个用例得到的是一个新的 DMS 实例，但产品代码中的静态变量和进程级的单例在用例之间保留，见第 7.4 节。加上 `--isolate` 后，`run.sh` 先列出被选中的用例，再为每个用例启动一个测试程序进程，用例之间不再有保留的状态。它用来判断一次失败是否与保留下来的状态有关：一个用例单独运行时通过、与其它用例一起运行时失败，在 `--isolate` 下会通过。代价是时间：416 个用例合计约 2 秒，不加这个选项时约 0.35 秒。运行结束时输出 `416 tests ran in isolation, 0 failed.`，失败的用例逐个列在后面。

**不运行任何用例的两种情况。** 过滤条件没有选中任何用例时，例如模式拼写有误，测试程序输出 `dms_host_test: no test is selected.`，以退出码 2 结束。命令行中有 gtest 不认识的选项时，测试程序输出错误信息，同样以退出码 2 结束。这两种情况都不运行用例，也不打印通过的信息，原因见第 4 节。

**检查题：** 不加 `--isolate` 运行全部用例时，下面的两个用例分别运行在哪种进程中？

1. `ScreenActiveModeTest.SetsActiveModeOfBuiltInScreen`
2. `BootParametersOnFoldDeviceTest.AnswersTheBootParametersOfTheDevice`

**答：** 第一个用例与其它手机的用例在同一个进程中运行。第二个用例的测试类名字中含有 `OnFoldDevice`，它独占一个子进程，这个进程带有折叠屏设备的启动参数。

### 14.10 产品代码等待另一个线程时，用例怎样安排

设备上，DMS 有时把一件事交给另一个线程，然后等它完成。主机上没有工作线程：交出去的任务进了假队列，要等用例调用 `RunPendingTasks()` 才执行；而产品代码的等待是真实的，要等满时限。两件事合在一起，用例会卡住。这一步说明框架怎样处理它。

**等待由补丁副本接管。** 产品代码带时限地等待条件变量，都经过 `DmUtils::safe_wait_for`。主机上编译的是它的补丁副本，其中的等待立即结束，回答与“另一个线程及时发了通知”相同。这是第 14.7 节第 (3) 类里 `dms_global_mutex.h` 的修改。第 5.3 节的表里 `utils/include` 下的 5 个头文件也是为此服务的：它们包含同目录的头文件时用的是引号，编译器因此找到的是产品原来的 `dms_global_mutex.h`，修改对它们不起作用，`FfrtQueueHelper::SubmitTaskAndWait()` 里的等待仍然要等满 10 秒。

**用例说出等待期间发生的事。** 立即返回解决了一半问题：产品代码不再卡住。另一半问题是，另一个线程本来要在等待期间做的事没有做。用例因此有两个入口，都只对紧接着的一次等待有效：

| 入口 | 作用 | 用在什么地方 |
| --- | --- | --- |
| `WhileWaitingForAConditionVariable(action)` | 产品代码在下一次等待期间执行 `action`，此时等待所用的锁已经释放，与真实的等待相同。等待在 `action` 之后结束 | 另一个线程在等待期间完成了工作，或者另一个客户端在等待期间向 DMS 报告了消息 |
| `LetTheNextWaitReachItsTimeLimit()` | 下一次等待立即结束，回答与超时相同 | 结果取决于时限是否已到的代码，例如等到时限之后放弃等待 |

两个入口都声明在 `stubs/fake_queue/fake_task_queue.h` 中，用例结束时清除。

**例子一：等待工作线程。** `SetScreenPowerForSpecifiedId(displayId, state, reason)` 把“告诉 RenderService 新的电源状态”交给一个工作线程，然后最多等待 10 秒，最后向两个监听者报告。

```cpp
// test/power_test.cpp，ScreenPowerOfADisplayTest
LetAWorkerThreadRunWhileDmsWaits();

EXPECT_TRUE(Dms().SetScreenPowerForSpecifiedId(BUILT_IN_SCREEN_ID, ScreenPowerState::POWER_OFF, POWER_KEY));

EXPECT_THAT(PowerStatusesGivenToRenderService(), ElementsAre(ScreenPowerStatus::POWER_STATUS_OFF));
```

`LetAWorkerThreadRunWhileDmsWaits()` 是这个用例文件里的一个辅助函数，内容只有一行：`WhileWaitingForAConditionVariable([] { FakeTaskScheduler::Instance().RunPendingTasks(); })`，意思是“DMS 等待的时候，把队列里的任务执行掉”。于是调用返回时，RenderService 已经收到了状态。

同一个测试类里的另一个用例 `ReportsTheScreenAsOffAlsoWhenNoWorkerThreadPassedTheStateToRenderServiceInTime` 不作任何安排。等待立即结束时任务还没有执行，DMS 照常报告，而 `GetScreenPower()` 回答的仍是原来的状态。这个结果与设备上工作线程超过 10 秒没有完成时相同，记在第 12 节第 30 项。

**例子二：等待 SceneBoard 的报告。** `WakeUpBegin(END_DREAM)` 表示设备要离开屏保（dream）。DMS 先向两个监听者报告，然后等待 SceneBoard 通过 `NotifyDisplayEvent(SCREEN_LOCK_END_DREAM)` 报告它的画面已经准备好，最多等一段时间。

```cpp
// test/power_test.cpp，WakeUpTest
WhileWaitingForAConditionVariable([this] {
    Dms().NotifyDisplayEvent(DisplayEvent::SCREEN_LOCK_END_DREAM);
});

EXPECT_TRUE(Dms().WakeUpBegin(END_DREAM));
```

这里 `action` 的内容是“SceneBoard 在 DMS 等待期间发来报告”。它在等待期间再次调用 DMS，所以必须在这段时间内调用，这时 DMS 没有拿着等待所用的锁。另一个用例 `EndsTheDreamWhenTheTimeLimitOfTheWaitPasses` 用的是 `LetTheNextWaitReachItsTimeLimit()`：SceneBoard 什么也没有说，等待按超时结束，DMS 的回答与设备上等到时限之后相同。

**框架怎样做到的。** `WaitForConditionVariable()` 先看看有没有用例安排的动作；有就释放调用方的锁、执行动作、再锁上。然后看这次等待是否被安排为超时，据此返回 `no_timeout` 或者 `timeout`。带判断条件的那个重载按真实等待的规则，由这个结果和判断条件一起得出回答。三个自检用例验证了这些规则，见第 9.1 节。

**检查题：** 用例调用 `SetScreenPowerForSpecifiedId()` 之前不作任何安排，调用返回之后 `GetScreenPower()` 回答什么？为什么？

**答：** 回答原来的状态。DMS 的等待立即结束了，所以它接着向两个监听者报告；但“告诉 RenderService”的任务还在假队列里，没有执行。要让 RenderService 收到状态，用例必须在调用之前说好“等待期间执行队列里的任务”，或者在调用之后自己调用 `RunPendingTasks()`。

**主机上验证不了的部分。** 等待实际持续的时长，以及两个线程同时访问 DMS 的数据时的竞争。真实的线程需要第 6.4 节的真实线程模式。

## 15. 框架怎样跟随上游

框架直接编译产品代码，并在文档中记录产品代码的事实：接口有哪些声明，哪些声明已经有用例，用例有多少个。拉取或合并上游之后，这些事实可能变化。本节说明框架怎样使这样的变化不靠人去逐一发现，以及哪些事仍然需要人来判断。

### 15.1 约定：拉取或合并上游之后先运行 `./run.sh --report`

`./run.sh` 只编译和运行用例，末尾没有其它输出，也不改动文档。在合并后的代码上先运行 `./run.sh --report`，再开始其它工作。它依次给出三个结果：

| 结果 | 回答的问题 |
| --- | --- |
| 编译 | 产品代码是否用到了框架还没有提供的东西：外部接口的替身、编译宏、DMS 目录以外的源文件 |
| 用例 | 用例记录下来的行为是否仍然成立 |
| 一致性报告 | 产品代码新增了什么，框架还没有覆盖 |

这一步靠约定执行，不安装 git hook：hook 不随仓库提交，每台主机都要各自安装，容易遗漏。

### 15.2 事实只写在一处

合并上游之后框架需要修改，原因大多相同：一个事实写了两遍，一份在产品代码里，一份在框架里，上游改了前一份，后一份就过时了。框架的做法是让产品代码中的事实只有一个来源，框架中的副本由脚本从这个来源生成：

| 事实 | 来源 | 框架中的做法 |
| --- | --- | --- |
| securec 的函数 | 源码树中的 `third_party/bounds_checking_function` | 直接编译这个库，见第 4 节 |
| 两个监听者接口的方法 | `dm/include/zidl/idisplay_manager_agent.h`、`screen_session_manager_client_interface.h` | `tools/gen_listener_mocks.py` 在配置时生成 mock 的方法，见第 8.1 节 |
| 接口的声明、请求码、调用方 | 产品的接口头文件、stub 和客户端库 | `tools/gen_external_interfaces.py` 填写接口清单的表格 |
| 接口数、用例数 | 产品代码和 `test/` 下的用例 | 同一个脚本填写三份文档中 `<!-- GEN -->` 标记之间的内容 |
| DMS 目录下的源文件 | `window_scene/screen_session_manager/` | 构建在配置时自动收集 |

有两项不是产品代码的事实，而是框架自己的决定，由脚本检查它们是否完整：声明属于接口清单中的哪一组（脚本中的 `GROUPS`、`CLIENT_GROUPS`），以及每个测试文件由设计文档的哪一个小节说明（`TEST_SECTIONS`）。接口新增一条声明而没有归组时，脚本不再停止，而是把声明列进接口清单第 4.17 节，并在报告中提示；设计文档没有说明的测试文件也在报告中列出。

**改动的原因。** 2026-12-16 合并上游 master 时，securec 的替身、两个监听者 mock 和文档中的数字都是手写的，三处都需要修改：替身缺少产品代码新调用的 `memset_s`，mock 缺少接口新增的方法，文档中数十个数字要逐个核对。之后做了上表中的改动。

### 15.3 一致性报告

`./run.sh --report` 在用例之后运行 `python3 tools/gen_external_interfaces.py --report`。报告只列出需要处理的事项，每一项说明下一步做什么：

| 报告中的事项 | 含义 | 处理 |
| --- | --- | --- |
| 没有用例的声明 | 接口有这个声明，但 `test/` 下没有用例调用它。只有测试基类调用的声明单独计数 | 为它写用例，见第 14.8 节 |
| 还没有归组的声明 | 接口新增的声明没有写进脚本的 `GROUPS` | 把方法名写进合适的组；需要新的组时，在接口清单第 4 节加上标题和它的生成表格，并在 `TEST_SECTIONS` 中说明它的用例放在哪里 |
| 通知、回调没有用例 | `IDisplayManagerAgent` 或 `IScreenSessionManagerClient` 的方法没有被用例断言 | 写用例时对这个方法设期望 |
| 通知没有找到接收它的 agent 类型 | 通知不经过适配层，由 `ScreenSessionManager` 直接发送，脚本中没有它的对应关系 | 把方法和 agent 类型写进脚本的 `DIRECT_NOTIFICATIONS` |
| 设计文档还没有说明的测试文件 | 新增的 `*_test.cpp` 没有写进 `TEST_SECTIONS` | 把文件名写进对应的小节，并在第 9.2 节说明这一组用例 |
| 主机侧没有定义的编译宏 | 产品的构建脚本新增了一个条件编译的宏 | 见第 5.5 节 |
| 产品代码新增的等待、线程和休眠 | 产品代码在基线之外新增了 `wait()`、`std::thread`、`sleep()` 这类调用。主机上没有线程唤醒等待，休眠也不会缩短，到达这里的用例会变慢或者不结束 | 确认用例是否会执行到这里。会执行到时，按第 5.3 节的办法处理：打补丁的副本，或者由主机实现代替；处理后把这个位置写进脚本的 `KNOWN_BLOCKING_CALLS` |

报告同时填写文档中的生成内容。运行之后 `git status` 显示三份文档有改动时，文档中的数字已经与代码一致，把文档与代码一起提交。

### 15.4 仍然需要人来判断的情况

下面几类变化不能自动处理。`./run.sh` 会让它们显现出来，怎样修改需要人来判断：

| 变化 | 现象 | 处理 |
| --- | --- | --- |
| 产品代码开始使用一个新的外部接口 | 编译错误：某个头文件、函数或者类没有声明 | 在 `stubs/` 中对应的目录里补上替身 |
| DMS 开始使用目录以外的一个新文件 | 链接错误：某个符号没有定义 | 把文件加进 `CMakeLists.txt` 的 `DMS_PRODUCT_EXTRA_SOURCES` |
| 产品文件的写法变了，补丁的规则对不上 | 配置失败，`gen_replaced.py` 指出没有找到的文本 | 按产品代码新的写法修改规则 |
| 被替换或者被排除的文件被移动、改名或者删除 | 配置失败，`CMakeLists.txt` 指出这个文件不在产品源文件中 | 更新 `CMakeLists.txt` 中对应的列表 |
| 产品的行为变了 | 用例失败 | 判断这是上游有意的改动还是回归。有意的改动按新的行为更新用例；回归记录为疑似问题，见第 12 节 |

用例失败正是这张安全网起作用的时候：它说明用例记录下来的行为发生了变化，需要人来确认这个变化是否合理。
### 15.5 改动后的验证

验证要使用空的构建目录。已有的构建目录保留了上一次配置的结果，发现不了配置阶段的错误：有一次 `CMakeLists.txt` 的改动在已有的构建目录里通过了，在新建的构建目录里却找不到编译器，直到换到新环境才暴露。

- 默认构建（源码树自带的编译器）：<!-- GEN:tests:total -->695<!-- /GEN --> 个用例通过；`--isolate` 下每个用例独占一个进程，全部通过。
- g++ 13.3 加 AddressSanitizer：<!-- GEN:tests:total -->695<!-- /GEN --> 个用例通过，没有 sanitizer 的报告。
- g++ 13.3 不带 sanitizer，以及源码树中没有预置的编译器时自动改用主机的 `c++` 和 `cc`：各 <!-- GEN:tests:total -->695<!-- /GEN --> 个用例通过。这两种构建和默认构建都是在空的构建目录里从零构建的。
- 模拟一次上游更新：在工作区临时给 `IScreenSessionManager` 加一条声明和它的实现（实现中有一处休眠），给 `IDisplayManagerAgent` 加一个通知方法和它在 proxy 中的声明与实现，在 `test/` 下加一个测试文件，然后运行 `./run.sh --report`。框架没有做任何改动：编译通过，生成的 mock 自动带上了新的通知方法，696 个用例通过。报告列出了新的声明（没有用例，也没有归组）、没有用例的通知、设计文档没有说明的测试文件和新增的休眠，三份文档中的数字由脚本更新。之后恢复产品代码并再次运行，三份文档与模拟之前逐字节相同。
