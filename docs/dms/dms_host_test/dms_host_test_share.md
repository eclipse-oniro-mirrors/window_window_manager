# DMS 主机侧测试框架：分享要点

本文回答四个问题：为什么要做这个框架、实现中解决了哪些问题、怎么用、怎么加用例。设计细节、实验数据和逐步讲解见 `dms_host_test.md`，接口清单见 `dms_external_interfaces.md`。

- 代码：`window_scene/test/dms_host_test/`
- 现状：<!-- GEN:tests:total -->695<!-- /GEN --> 个用例全部通过，运行不到 1 秒

## 1. 为什么要设计这个测试框架

**DMS 重构，先要有一张安全网。** 做法分两步：重构之前，用用例把 DMS 对外的行为记录下来；重构之后用例仍然通过，说明对外的行为没有变，可以放心提交。为此需要一套满足下面要求的用例：

| 要求 | 含义 |
| --- | --- |
| 不依赖设备 | 在 Linux 主机上直接编译和运行，不需要开发板、QEMU 和整仓编译 |
| 快速执行 | 整套用例不到 1 秒，用例中没有 sleep |
| 方便新增 | 在 `test/` 下加一个 `*_test.cpp` 即可，不用改构建文件 |
| 聚焦 DMS 内部实现 | 直接编译 DMS 的真实源码，外部接口用替身代替 |
| 结构清晰 | 按“替身、框架、用例”分层，代码全部在 `window_scene/test/dms_host_test/` 下 |
| 沉淀讨论 | 设计、结论和发现的问题记录在 `docs/dms/` 下 |

现有的测试方式不能直接当作这张安全网：

- 现有的单元测试是 `ohos_unittest`，要经过整仓编译，在设备，反馈慢。
- `dms_unittest` 中的测试框架让所有用例共用一个 DMS 实例。DMS 是进程级的单例，前一个用例创建的屏幕会话和登记的监听者会留给后一个用例。
- 没有记录哪些接口被测过，重构前无法判断哪些行为有保护。

这个框架不替代现有的 `ohos_unittest`，也不接入 GN 构建和 CI。

## 2. 实现中主要解决的问题

| 问题 | 做法 |
| --- | --- |
| DMS 依赖几十个系统库和系统服务，主机上都没有 | 按来源的库分目录编写替身（`stubs/`）。替身的头文件与产品头文件的路径相同，在 include 路径中排在最前面，DMS 源码包含到的就是替身。DMS 的源码直接引用仓库中的文件，不复制 |
| 少数产品文件在主机上无法原样编译或运行 | 6 个文件由主机实现代替，10 个文件编译打了补丁的副本。产品文件本身不修改，清单见 `dms_host_test.md` 第 5.3 节 |
| DMS 大量使用异步任务和定时器 | 假队列加假时钟，没有线程。投递的任务由用例调用 `RunPendingTasks()` 执行；`AdvanceTime(ms)` 推进时间，延迟任务随之到期 |
| 产品代码会等待其它线程完成工作 | 带时限的等待在主机上立即结束。用例用 `WhileWaitingForAConditionVariable(action)` 安排等待期间做的事，用 `LetTheNextWaitReachItsTimeLimit()` 让等待按超时结束 |
| 用例之间互相影响 | 每个用例新建一个 DMS 实例，用例结束后销毁。DMS 的构造函数是 protected 的，框架用派生类创建实例并替换单例指针，产品代码不用改。需要时用 `--isolate` 让每个用例独占一个进程 |
| 设备形态在一个进程中不能改变 | 产品代码在进程启动时读取一次启动参数，所以一个进程是一种设备。手机用例共用一个进程；折叠屏等设备的每个用例，由测试程序启动一个带启动参数的进程 |
| 重构之后用例要还能用 | 用例只通过接口 `IScreenSessionManager` 调用 DMS，只断言从外部能看到的结果，不断言内部的类、私有成员和函数的调用顺序 |
| 日常开发定位使用 | 修改实现函数，添加定位日志，构造入参，可快速观测接口行为，便于调试定位 |
| 上游更新之后，框架要跟着改 | 产品代码的事实只写在一处：securec 和 googletest 直接取自源码树，监听者 mock 的方法由脚本从产品接口生成，文档中的数字由脚本从代码统计。拉取或合并上游之后先运行 `./run.sh --report`，它编译、运行用例，并列出需要处理的事项，见 `dms_host_test.md` 第 15 节 |


框架自身也做了三项验证：

- **自检用例。** 假队列、替身和测试基类的行为由 <!-- GEN:tests:self -->17<!-- /GEN --> 个自检用例检查。
- **接口清单和文档中的数字由脚本生成。** `tools/gen_external_interfaces.py` 从产品代码和测试代码中提取接口和用例的对应关系，统计用例数，填写三份文档中标记为生成内容的部分。`./run.sh --report` 在用例之后运行它，并列出需要处理的事项：还没有用例的声明、通知和回调，主机侧没有定义的编译宏，产品代码新增的等待、线程和休眠。
- **植入错误。** 在产品代码中临时植入 15 处错误，14 处被用例发现，没有被发现的 1 处不改变行为。植入后产品代码已恢复。

## 3. 如何使用，能测什么

### 3.1 准备

- 一份 OpenHarmony 源码树。框架直接引用其中的产品源码、googletest、securec 和 json，不需要编译整个系统，也不需要下载预置工具。
- 新主机上先执行下面的命令，安装编译工具并取出这三个仓库。第二条在源码根目录执行，完整同步过的源码树可以跳过；其它系统安装同名的工具：

  ```bash
  sudo apt install -y build-essential cmake python3        # CMake、make、python3、gcc、g++，Ubuntu 和 Debian
  repo sync third_party/googletest third_party/bounds_checking_function third_party/json
  ```

- 编译器优先用源码树中预置的 LLVM 编译器，没有时自动改用主机的 gcc 和 g++，两者的用例结果相同。
- 下面的命令都在 `window_scene/test/dms_host_test/` 目录下执行。

### 3.2 编译和运行

```bash
./run.sh                                    # 配置、编译并运行全部用例
./run.sh --report                           # 另外检查框架与产品代码、文档是否一致，更新文档中的数字
./run.sh -f 'ScreenActiveModeTest.*'        # 只运行名字匹配的用例
./run.sh --no-build -f 'ScreenSessionTest.ReportsConnectToSceneBoard'   # 不编译，只运行一个用例
./run.sh --isolate                          # 每个用例独占一个进程
./run.sh -j 8                               # 用 8 个编译器同时编译
```

- **耗时。** 第一次构建约 50 秒（`-j 8`）。之后只编译有改动的文件：没有改动时约 0.3 秒，只改一个用例文件时约 4 秒。运行 <!-- GEN:tests:total -->695<!-- /GEN --> 个用例不到 1 秒。
- **过滤条件的写法**与 gtest 的 `--gtest_filter` 相同：`测试类.*` 选中一组，`测试类.用例名` 选中一个，`A.*:B.*` 选中多组。
- **输出。** 每个用例有 `[ RUN ]` 和 `[ OK ]` 两行；失败的用例以 `[  FAILED  ]` 开头，原因打印在它的 `[ RUN ]` 行之后。过滤条件没有选中任何用例时，程序以退出码 2 结束，不会显示通过。
- **`--isolate` 的用途。** 一个用例单独运行时通过、与其它用例一起运行时失败，用它确认是否与上一个用例留下的状态有关。
- **一致性报告。** `./run.sh --report` 在用例之后列出需要处理的事项，每项都写明下一步做什么：还没有用例的声明、通知和回调；没有归组的声明；设计文档还没有说明的测试文件；主机侧没有定义的编译宏；产品代码新增的等待、线程和休眠。它同时更新文档中的数字，`git status` 中文档有改动时，把它们与代码一起提交。平时的 `./run.sh` 只编译和运行用例；拉取或合并上游之后先运行 `./run.sh --report`。
- **换编译器或打开 sanitizer**，需要自己配置一次构建目录，之后的 `./run.sh` 沿用这些设置：

  ```bash
  cmake -S . -B ~/.cache/dms_host_test -D DMS_HOST_TEST_CXX=g++ -D DMS_HOST_TEST_SANITIZE=address
  ./run.sh
  ```

  默认的编译器不带主机侧的 sanitizer 运行库，打开 sanitizer 要换用 g++。

### 3.3 调试

| 想看什么 | 命令 |
| --- | --- |
| 产品代码的日志 | `DMS_LL=INFO ./run.sh --no-build -f '<用例>'` |
| DMS 向 SceneBoard 客户端和 display manager 客户端上报的全部调用 | `DMS_GV=info ./run.sh --no-build -f '<用例>'` |

### 3.4 能测什么

**能测的：**

- **范围。** 合一架构的 DMS 服务端（`ScreenSessionManager`）。接口清单第 4 节的 <!-- GEN:interface:groups-sentence -->16 组都有了用例<!-- /GEN -->，<!-- GEN:interface:declarations -->207<!-- /GEN --> 条声明中 <!-- GEN:interface:tested -->204<!-- /GEN --> 条已经有用例（<!-- GEN:interface:untested -->3<!-- /GEN --> 条还没有：<!-- GEN:interface:untested-names -->`GetSecondaryDisplayAvailable()`、`StartSecondaryDisplay()` 和 `StopSecondaryDisplay()`<!-- /GEN -->），包括显示信息、屏幕参数、截图、色彩、旋转、电源与亮度、折叠、虚拟屏、镜像与扩展、隐私、SceneBoard 上报、监听者登记和信息导出。
- **可以检查的结果。** 接口的返回值；DMS 发给 SceneBoard 客户端和 display manager 客户端的报告，包括内容和次数；DMS 发给 RenderService 等服务的调用；之后调用接口得到的回答。
- **可以控制的条件。** 调用方的身份和权限；RenderService 的某个调用失败；屏幕的数量和参数；设备形态（手机、PC、一种折叠屏）；时间。

**测不了的：**

- 真实线程之间的并发、死锁，以及等待实际持续的时长。
- RenderService 节点上的属性设置（位置、大小、旋转等）和屏幕的冻结，它们在替身中没有可观察的结果。
- 产品 XML 配置的解析；替身只实现 DMS 用到的行为，与真实的系统服务存在差异。
- IPC 中参数的读写（proxy 和 stub），分离架构的 `dmserver`，SceneBoard 一侧的客户端。

完整列表见 `dms_host_test.md` 第 11 节。

## 4. 如何新增用例

以 `SetScreenActiveMode(screenId, modeId)` 为例，完整的用例在 `test/screen_info_test.cpp` 的 `ScreenActiveModeTest` 中。

**第 1 步：在 `test/` 下新建一个 `*_test.cpp`。** 构建时自动收集，不用改构建文件。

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
constexpr uint32_t MODE_OF_60_HZ = 3;
constexpr uint32_t MODE_OF_90_HZ = 1;
} // namespace

// 测试类继承 DmsHostTestBase。用例开始时 DMS 已经启动，内置屏幕 0 已经接入。
class ScreenActiveModeExampleTest : public DmsHostTestBase {
protected:
    // 几个用例共用的检查：DMS 回答的内置屏幕当前的刷新模式。
    void ExpectAnsweredModeId(uint32_t expected) const
    {
        sptr<ScreenInfo> info = Dms().GetScreenInfoById(BUILT_IN_SCREEN_ID);
        ASSERT_NE(info, nullptr);
        EXPECT_EQ(info->GetModeId(), expected);
    }
};

// 正常路径：返回值，DMS 请求 RenderService 做了什么，之后 DMS 回答什么。
HWTEST_F(ScreenActiveModeExampleTest, SetsActiveModeOfBuiltInScreen, TestSize.Level1)
{
    ExpectAnsweredModeId(MODE_OF_60_HZ);

    EXPECT_EQ(Dms().SetScreenActiveMode(BUILT_IN_SCREEN_ID, MODE_OF_90_HZ), DMError::DM_OK);
    RunPendingTasks();

    EXPECT_TRUE(DmsHostTest::RsStub::Instance().HasCall("SetScreenActiveMode", BUILT_IN_SCREEN_ID));
    ExpectAnsweredModeId(MODE_OF_90_HZ);
}

// 对监听者的报告：期望写在调用之前。
HWTEST_F(ScreenActiveModeExampleTest, ReportsChangedActiveModeToListeners, TestSize.Level1)
{
    EXPECT_CALL(SceneBoardClient(), OnPropertyChanged(BUILT_IN_SCREEN_ID, _, ScreenPropertyChangeReason::CHANGE_MODE))
        .Times(1);
    EXPECT_CALL(DisplayAgent(), OnScreenChange(_, ScreenChangeEvent::CHANGE_MODE)).Times(1);

    EXPECT_EQ(Dms().SetScreenActiveMode(BUILT_IN_SCREEN_ID, MODE_OF_90_HZ), DMError::DM_OK);
    RunPendingTasks();
}

// 调用方不是系统应用：花括号限定 CallerScope 的范围。
HWTEST_F(ScreenActiveModeExampleTest, AnswersErrorToNonSystemCaller, TestSize.Level1)
{
    {
        const CallerScope caller(CallerKind::NON_SYSTEM_APP);

        EXPECT_EQ(Dms().SetScreenActiveMode(BUILT_IN_SCREEN_ID, MODE_OF_90_HZ), DMError::DM_ERROR_NOT_SYSTEM_APP);
    }

    EXPECT_EQ(DmsHostTest::RsStub::Instance().CountCalls("SetScreenActiveMode"), 0u);
    ExpectAnsweredModeId(MODE_OF_60_HZ);
}

// RenderService 失败：SetResult() 之后，替身对这个方法的每次调用都返回指定的结果。
HWTEST_F(ScreenActiveModeExampleTest, KeepsActiveModeWhenRenderServiceFails, TestSize.Level1)
{
    DmsHostTest::RsStub::Instance().SetResult("SetScreenActiveMode",
        static_cast<int32_t>(StatusCode::SCREEN_NOT_FOUND));

    EXPECT_EQ(Dms().SetScreenActiveMode(BUILT_IN_SCREEN_ID, MODE_OF_90_HZ), DMError::DM_ERROR_RENDER_SERVICE_FAILED);
    RunPendingTasks();

    ExpectAnsweredModeId(MODE_OF_60_HZ);
}
} // namespace OHOS::Rosen
```

**第 2 步：确定用例开始时的环境。** 默认是一台已经开机的手机，见下表。默认环境够用时，测试类中不需要额外的设置。

| 项目 | 默认状态 |
| --- | --- |
| DMS | 已经启动 |
| 屏幕 | 内置屏幕 0 已接入，分辨率 1316x2832，当前 60 Hz |
| 监听者 | `SceneBoardClient()` 和 `DisplayAgent()` 返回的两个 mock 已经登记到 DMS |
| 调用方 | 当前用户下的一个系统应用，没有权限 |
| 设备形态 | 手机：不是 PC，不是折叠屏 |

| 需要的环境 | 做法 |
| --- | --- |
| 没有内置屏幕 | 改写 `HasBuiltInScreen()` 返回 false，用例中调用 `ConnectScreen()` 接入屏幕 |
| 另一块屏幕 | 在 `ConfigureDms()` 中调用 `DescribeScreen()` |
| PC | 在 `ConfigureDms()` 中设置 `SceneConfigStub` 的 `externalScreenDefaultMode` 为 `none` |
| 虚拟屏 | 继承 `VirtualScreenTestBase` |
| 折叠屏设备 | 继承 `FoldDeviceTestBase`，测试类的名字必须含有 `OnFoldDevice` |
| 另一个调用方 | 在用例体内定义 `CallerScope` |

**第 3 步：按接口的各个分支写用例。** 一个设置屏幕参数的接口通常有下面几种情况：

| 情况 | 检查的内容 | 用到的手段 |
| --- | --- | --- |
| 正常路径 | 返回值；DMS 请求 RenderService 做了什么；之后 DMS 回答什么 | 替身的调用记录 |
| 对监听者的报告 | DMS 向两个监听者报告了什么，各几次 | `EXPECT_CALL` |
| 参数指向不存在的屏幕，或者参数无效 | 返回的错误码；DMS 没有请求 RenderService；屏幕的状态没有变 | |
| 调用方不是系统应用 | 同上 | `CallerScope` |
| RenderService 失败 | 返回的错误码；屏幕的状态没有变 | `RsStub::SetResult()` |

有延迟或超时的接口，还要检查 `AdvanceTime(ms)` 之后的行为。一个请求从外部看不到结果时，比较请求前后的状态，断言前后相同。

**写用例时要遵守的约定：**

- 调用 DMS 只用 `Dms()`，它返回接口 `IScreenSessionManager` 的引用。用例中不包含产品的头文件，不使用具体的类，也不调用只在具体类上才有的方法。
- 断言只写从外部能看到的结果：接口的返回值、发给两个监听者的报告、DMS 发给其它服务的调用、之后调用接口得到的回答。不断言 DMS 内部由哪个类或函数处理、私有成员的值和内部函数的调用顺序，因为重构会改变这些内容。
- 触发事件后调用 `RunPendingTasks()` 执行 DMS 投递的任务；不用 sleep。
- 实际行为与预期不一致时，不要直接把当前行为写进断言。先记录为疑似问题，确认后再决定是修改产品代码还是调整用例。已经发现的疑似问题见 `dms_host_test.md` 第 12 节。

**第 4 步：运行这一组用例。**

```bash
./run.sh -f 'ScreenActiveModeExampleTest.*'
```

**第 5 步：更新接口清单和设计文档。**

运行 `./run.sh --report`，它更新接口清单的“用例”一栏和文档中的数字。新增了测试文件时，把文件名写进 `tools/gen_external_interfaces.py` 中 `TEST_SECTIONS` 的对应小节，报告会提醒遗漏的文件。然后在 `dms_host_test.md` 第 9.2 节说明这一组用例。
