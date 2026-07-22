# C79CRT Exidy Authentic

> 一台独立、可嵌入、可由外部宿主驱动的 C11 语义终端；它把真实系统事件转换成带有 1970 年代末至 1980 年代初计算机气质的字符显存、点阵字形、顿挫式自检、磷光余辉、扫描线、噪声与短暂失步。

![C79CRT boot frame](docs/evidence/c79crt-preview.bmp)

当前文档对应分支：`experiment/exidy-authentic`

基线版本：`v1.0.0`，提交 `8a311b5`

当前增强线的核心提交：

- `af58ae1`：启动场景旁路化与真实顿挫式自检；
- `5176b2b`：Exidy 字体选择与同步提示音；
- `e81aed9`：强化 Exidy 字体笔画；
- 本 README：为人类与后续 AI 保存完整的动机、事实、边界、使用方法和演化路线。

2026-07-20 工作树实施状态（相对以上已提交档案的新一轮完善）：

- 独立 Exidy 8×16 可打印 ASCII 字库已经完整，不再调用默认 5×7 放大字库；
- C79 与 Reference 两套启动场景均由非阻塞 Opcode 时间线驱动；Reference 还包含端口、连接、下载、异常和恢复的纯演示交互状态机；
- `CONTACT / CHECKING / CONFIRM / WARNING / FAULT / CRT_SYNC` 六类音频语义已经贯通 Scene、Runtime 和 Win32 音频控制器；六个项目原创 CC0 WAV 已打包并记录 SHA-256；
- 新增通用 opaque C Device API、DLL ABI v2；ABI v1 保留；
- 新增双向 Terminal Device Protocol v3、当前用户 ACL、能力握手、输入回传和重连；Pipe v2 保留；
- 新增 C、C#、Python v3 接入示例，以及协议监视、字体查看、场景快照、音效检查和性能基准工具；
- 新增八个直接使用正式模块的教学实验；
- 28 项 CTest 当前通过；严格警告构建通过；
- Demonstration 在本机平均 4.814ms/帧，Operator 3.986ms，Clean 1.159ms；完整数据见 `docs/performance.md`。
- 2026-07-20 的源码、协议、视觉、SDK、性能与便携包全量结果见 `docs/evidence/audit-2026-07-20.md`。

这些改动仍位于隔离分支，不代表已发布稳定版。提交、推送、PR、合并与 Release 必须在单独验收后进行。

本文件刻意写得很长。它不是普通项目首页，而是项目的“总档案”和“接续协议”。任何人或 AI 在没有原始聊天记录的情况下，应该能够只读这一份 README，就理解：这个东西为什么诞生、现在真实实现了什么、哪些只是演示、核心边界在哪里、怎么构建运行、怎么验证、哪些地方不满意、下一步应该如何继续而不把现有工程改乱。

---

## 0. 三十秒理解这个项目

C79CRT 不是 C79 内核，不是网页皮肤，不是一个只会播放预录启动文字的动画，也不是 HDMI/DisplayPort 视频采集器。它是一台**软件意义上的语义显示设备**。

普通显示器接收像素。C79CRT 更接近一台带固件的字符终端：宿主告诉它“发生了一条普通信息”“某项检查成功”“某项检查失败”“请逐字输出这段文字”“请等待一段时间”“现在进入命令输入模式”，终端内部再决定这些语义如何变成字符、颜色、停顿、声音、余辉和故障画面。

它当前可作为：

- 独立 Win32 CRT 窗口和本地测试 Shell；
- 可挂载的 DLL 终端组件；
- Named Pipe 驱动的进程外显示终端；
- `c79d.exe` 长期宿主的可拔插显示设备；
- C79 未来的低层控制界面；
- 任何 C/C++/Rust/C#/Python 等宿主经适配器接入的复古语义终端；
- 学习字符显存、位图字体、事件队列、非阻塞时间轴、软件渲染、ABI 和 IPC 的参考工程。

它刻意不具备：

- 真正的 C79 Core、模块注册、任务调度、资源治理、权限策略和日志数据库；
- 对真实 Exidy Sorcerer 硬件、Z80 CPU 或 ROM 的模拟；
- HDMI/DP 输入、视频采集、FPGA 或物理显示器硬件；
- 未经明确需求验证的公网服务、插件市场或 C79 专属业务对象。

这些不是“以后顺手补上”的缺陷，而是产品边界。C79CRT 对未来 C79 只暴露通用 C API 或 Terminal Device Protocol v3；C79 如何管理模块和任务，不能反向污染 CRT 内核。

最重要的一句是：

> C79CRT 的长期目标不是“让普通日志看起来像老电脑”，而是让一台稳定、通用、可重连的语义终端，把真实内部状态以老式计算机的节奏和视觉语言呈现出来。

---

## 1. 为什么会有 C79CRT

### 1.1 最初的视觉冲动

项目最初来自对 SCP-079 式终端、Exidy 时代微型计算机、BIOS 自检、CRT 扫描线、低分辨率点阵字符和设施控制台的强烈兴趣。参考画面具有几个非常鲜明的特征：

- 黑色或极深灰的屏幕，大面积留黑；
- 文字集中在左上和中左区域，不追求现代 UI 的卡片填满；
- 低分辨率、较粗、略微失焦的点阵字；
- 普通信息为冷白或灰白，成功为绿色，异常为红色；
- 文本会按行、按字符推进；
- 显示器存在扫描线、磷光余辉、拖影、暗角、噪点和水平同步不稳；
- 一次检查不是瞬间完成，而是“标题出现—等待—详情出现—结果回显—再等待”；
- 画面给人的感觉不是浏览网页，而是在等待一台有质量、有延迟、有电路和内部状态的设备响应。

如果只复刻表面，最简单的方法是在网页里放一层绿色 CSS、加一段打字机动画，再把 `[ OK ]` 写死。那可以做出截图，却做不出设备。C79CRT 选择了更难但更有价值的道路：先建立真正的字符屏幕、显示操作码、时间驱动 Runtime、软件渲染器和终端边界，再让视觉风格建立在真实数据流之上。

### 1.2 真实比“像真的”更重要

项目形成了一条长期不变量：

> 生产场景里显示的状态必须尽可能对应真实事实；演示场景可以复刻参考叙事，但必须明确标记为 Reference，不能伪装成真实硬件检查。

例如 C79 场景中的：

```text
BEGIN MEMORY BOARD, SCREEN MODEL
80 x 25 CELLS ALLOCATED.
SCREEN STORAGE BOUNDS VERIFIED.                 [ OK ]
```

这里的 `MEMORY` 指终端自身字符屏幕模型成功分配并验证边界，而不是假装扫描了用户物理内存。Runtime、Renderer、Compositor、Shell 和 Host Link 也遵守同样原则。

Reference 场景则允许显示：

```text
EXITY BIOS
VERSION 1.0
COPYRIGHT (C) 1978 BY EXITY TECHNOLOGY.
THE TOP OF RAM IS 7FFF HEX.
STACK BEGINS FROM 7F90 HEX.
```

它是一段显式选择的视觉演示，用于研究排版、节奏和颜色，不代表程序真的检测了这些虚构硬件事实。

### 1.3 为什么它要独立于 C79

C79 是未来的个人工具内核：后台核心、命令入口、任务系统、模块系统、日志和资源策略最终都可能出现在那里。C79CRT 则是显示设备。把二者分开有几个好处：

- 关闭 CRT 窗口不等于杀死后台宿主；
- 宿主销毁 Pipe 客户端只会断开连接，不会暗中关闭 CRT；只有显式的 v3 `CLOSE` 请求才代表设备关机；
- C79 Core 可以更换界面而不改核心；
- C79CRT 可以接其他宿主，不被 C79 私有状态绑死；
- 显示器崩溃可以重新启动并恢复快照；
- CRT 的视觉实验不会污染任务、模块、权限和资源逻辑；
- 未来现代 Web Dashboard、纯 CLI、远程管理器可以与 CRT 并存。

在硬件比喻中：

| 现实设备概念 | C79CRT 中的对应物 |
|---|---|
| 显示面板 | Screen + Software Renderer + CRT Compositor |
| 显示器固件 | Runtime + Profile + Boot Scene |
| HDMI/DP 输出语义 | Display API / Opcode / Pipe Message |
| USB 键盘回传 | Pipe v3 `COMMAND_SUBMITTED / INPUT_CANCELLED` |
| EDID | C API / Pipe v3 `CAPABILITIES` |
| 热插拔 | 连接、断线、重连、状态快照 |
| 扩展坞 | C API、DLL ABI v1/v2、Pipe v2/v3、C/C#/Python 示例 |

这里要避免一个误解：C79CRT 不接收任意 HDMI 像素流，也不从画面中 OCR 出语义。它接收的是结构化显示意图，然后自己生成像素。正确的数据方向是：

```text
C79 / 其他程序
    -> 语义显示调用或消息
    -> C79CRT
    -> 字符显存和 CRT 图像
    -> Windows 显卡
    -> 普通 HDMI/DP 显示器
```

---

## 2. 项目历史：从方案到 v1.0，再到 Authentic 分支

### 2.1 方案阶段

第一版详细方案冻结了这些基本选择：

- Windows 10/11 为首要平台；
- 正式代码使用 C11；
- Win32 只负责窗口、键盘、计时和像素呈现；
- 渲染由 CPU 软件帧缓冲完成，不依赖浏览器和 GPU Shader；
- 逻辑字符屏幕为 80 列 × 25 行；
- 字符格为 8×16；
- 逻辑分辨率为 640×400；
- 默认窗口客户区为 1280×800，保持 2 倍整数缩放；
- 首期字符集为可打印 ASCII；
- 输入为窗口内命令行；
- 外部控制先支持 C 函数调用和 Named Pipe；
- CRT 特效由终端自身拥有，宿主只发送语义，不直接调扫描线和噪声参数。

这些决定的目的不是模拟一台历史机器的全部硬件，而是建立一套稳定的字符终端模型，使视觉、协议和宿主可以分别演化。

### 2.2 v1.0.0 完成了什么

`v1.0.0` 已形成完整的纵向链路：

```text
Host / Test Shell / Named Pipe / DLL ABI
                    |
                    v
            Semantic Display API
                    |
                    v
             copied opcode queue
                    |
                    v
             time-driven Runtime
                    |
                    v
              80 x 25 Screen
                    |
                    v
          clean software renderer
                    |
                    v
              CRT compositor
                    |
                    v
             Win32 DIB window
```

它不是只有一个窗口。v1.0.0 还包含：

- 独立 EXE；
- DLL ABI v1；
- 动态加载示例宿主；
- Named Pipe v2；
- 单次发送工具；
- 可持续运行并重连的 `c79d.exe` 示例宿主；
- 快照与 Golden BMP 工具；
- C11、Screen、Queue、Runtime、Render、Plugin、Pipe、Input/Profile 和 Golden 测试。

这套基础被保留为稳定基线，Authentic 分支没有重写 Screen、Queue、Runtime、Compositor、Pipe 或 DLL ABI。

### 2.3 为什么要建立 `experiment/exidy-authentic`

v1.0 的架构正确，但启动序列仍集中在 `adapter.c`：固定位置写字、固定等待、固定状态、固定详情都在同一个函数里。它能运行，却不适合持续增加多套场景，也容易让后来的开发者为了调节节奏不断修改中央函数。

此外，早期输出虽然逐字符显示，但检查结果与标题之间缺乏真正的因果停顿。它更像均匀打字，而不是设备完成了一步检查之后才给出结果。

Authentic 分支因此只做三条增强线：

1. 把 Boot Scene 从 Adapter 抽出；
2. 提供默认 C79 真实场景与显式 Reference 场景；
3. 增加可切换字体和一条有授权记录的音频播放路径。

这个分支不是重构全世界。它是一次验证：现有内核是否真的具有足够模块化的扩展点，能通过新增少量 `.h/.c` 和最小路由改动，得到明显不同的启动体验。

### 2.4 当前分支实际改动范围

相对 `v1.0.0`，Authentic 分支新增或重点修改：

- `include/c79crt/boot_scene.h`：场景 ID 与 Boot Report；
- `src/scenes/boot_scene.c`：场景分发；
- `src/scenes/boot_scene_internal.h`：内部场景入口；
- `src/scenes/exidy_boot_scene.c`：C79 与 Reference 两套场景；
- `src/adapter/c79_adapter.c`：保留旧入口，改为转发场景执行器；
- `include/c79crt/font.h`：字体 ID 与字体分发；
- `src/font/exidy_font.c`：Exidy 风格处理；
- `src/profiles/exidy_profile.c`：Profile 选择字体；
- `src/render/software_renderer.c`：按 Profile 请求字形；
- `src/platform/win32_platform.c`：可选 WAV 播放并回退到系统提示音；
- `src/main.c`：加入 `--reference`；
- `src/shell/test_shell.c`：加入 `c79` 与 `reference`；
- `tests/test_boot_scene.c`：验证启动步骤和失败颜色；
- `tests/test_font_audio.c`：验证字体差异和 WAV 基本格式；
- `assets/audio/confirm_beep.wav` 与授权档案；
- Golden BMP：因字体视觉变化而重新生成。

在该分支落地时，共增加约 810 行、删除约 196 行，涉及 29 个文件；删除主要来自把旧 Adapter 内的大段启动编排迁移至 Scene，而不是删除底层能力。

---

## 3. 当前真实能力清单

### 3.1 核心终端

当前实现具备：

- 80×25 固定字符屏幕；
- 每个 Cell 保存字符、前景语义色、背景语义色、属性、脏标记和写入时间；
- 光标移动、换行、滚屏和边界检查；
- 240 字节以内联文本为单位的可复制 Opcode；
- 较长文本由 Display 层分片提交；
- 256 个操作的有界队列；
- 无外部借用字符串指针的消息所有权；
- `IDLE / EXECUTING / TYPING / WAITING / INPUT / ERROR` 运行状态；
- 通过 `update(delta_ms, now_ms)` 推进，不为场景检查调用阻塞式 `Sleep()`；
- 事件形式的 `BELL` 与严重错误显示事件；
- 输入行编辑、退格、回车、Escape 清除、F5 重启、F11 全屏。

### 3.2 语义操作

Opcode v1 当前包含：

```text
CLEAR_SCREEN
SET_CURSOR
SET_STYLE
PUT_CHAR
WRITE_TEXT
NEWLINE
WAIT
STATUS_OK
STATUS_WARN
STATUS_FAIL
BELL
ENTER_INPUT_MODE
LEAVE_INPUT_MODE
FLUSH
```

外部语义色当前包含：

```text
BACKGROUND
DEFAULT_TEXT
DIM_TEXT
SUCCESS
WARNING
ERROR
CRITICAL
INPUT
CURSOR
```

这意味着宿主不必决定 RGB。宿主说“这是 SUCCESS”，Exidy Profile 决定具体绿色、亮度和余辉；Clean Profile 可以使用更适合诊断的表现。外部程序不应该获得任意控制扫描线、辉光半径、噪声振幅和水平偏移的权限。

### 3.3 渲染和 CRT 合成

当前软件渲染路径为：

1. 创建 640×400 的 32 位像素表面；
2. 遍历 80×25 Cell；
3. 按 Profile 的 `font_id` 获取 8×16 字形；
4. 使用语义调色板把字形位映射为前景/背景像素；
5. 应用反相与高亮属性；
6. 绘制两像素高下划线光标；
7. 将干净帧交给 CRT Compositor；
8. 合成磷光历史、邻域辉光、扫描线、噪声、暗角和短暂水平失步；
9. Win32 使用 `StretchDIBits` 等比呈现并保留黑边。

CRT 效果是 CPU 计算，不是 CSS，不依赖浏览器，也没有预录视频。Golden 测试可以从同一渲染路径生成 BMP。

### 3.4 两套启动场景

默认 `C79` 场景显示真实的本地终端状态：

- Screen Model 是否成功创建；
- Runtime 是否可用；
- Renderer 是否可用；
- Compositor 是否可用；
- 本地 Shell 是否可用；
- 外部 Host 是否在启动时声明为已连接。

每个诊断步骤采用：

```text
标题逐字出现
-> pre-check wait
-> 详情逐行出现
-> result wait
-> 状态栏显示 [ OK ] / [ WARN ] / [ FAIL ]
-> 发出 BELL 事件
-> after wait
```

这就是本分支所说的“顿挫感”。它不是把所有文字整体调慢，而是把等待放在有意义的因果边界上。

`Reference` 场景复刻参考画面中可见的排版和文本节奏，包括 `system startup`、`EXITY BIOS`、内存地址、CPU/System Boards、外部存储、挂载 `/boot` 和 `init.s`。它的用途是视觉研究和展示，不是可信诊断。

### 3.5 字体

目前有两个字体 ID：

- `C79CRT_FONT_DEFAULT`；
- `C79CRT_FONT_EXIDY`。

当前 Exidy 字体是独立的项目内 8×16 可打印 ASCII 字库。它不再调用默认 5×7 放大字库；`!` 到 `~` 的每个字符都有非空字形测试，默认字体仍作为 Clean/诊断对照保留。字形由项目内位图数据生成，不打包来源不明字体文件。高频字符 `A-Z`、`0-9`、`[] / . : > @` 已针对参考布局调节，但“高保真”仍需持续进行逐字符人工视觉比较，自动测试只能保证完整性和尺寸，不能代替审美验收。

### 3.6 音频

当前音频路径具备：

- `--audio` 总开关、`--volume 0..100` 应用内音量；
- `CONTACT / CHECKING / CONFIRM / WARNING / FAULT / CRT_SYNC` 六类语义 Cue；
- Scene 只发 Cue，Runtime 只传递事件，Win32 音频控制器才读取和播放资源；
- 16-bit PCM mono/stereo WAV 加载与应用内采样缩放，不修改 Windows 系统音量；
- 新 Cue 可替换正在播放的短 Cue；静音和文件缺失都安全跳过；
- 六个项目原创 CC0 WAV、`ATTRIBUTION.md` 和 `SHA256SUMS.txt`；
- CMake 将完整音频目录复制并安装到包内。

外部候选素材可以继续研究，但只有在许可证明确允许再分发、保存来源页面并记录作者/日期/哈希后才能加入。参考视频和游戏原声不直接截取打包。

### 3.7 DLL 与 Named Pipe

DLL ABI v1 继续提供：

- ABI 版本；
- `struct_size`；
- opaque handle；
- 函数表；
- `create -> tick -> destroy` 生命周期；
- 宿主和插件明确的所有权边界。

DLL ABI v2 以完整 v1 表为二进制前缀，新增 `create_v2`、STATUS、PROGRESS、ALERT、PROMPT、输入事件、快照重置和能力查询。未知 ABI 会被拒绝；v1 宿主仍可请求并使用 v1 表。

Named Pipe v2 当前默认端点：

```text
\\.\pipe\c79crt-v2
```

它有 magic、协议版本、消息类型、语义颜色、打字间隔、长度和有界 payload，并要求 `HELLO -> ACK`。支持文本、快照开始、快照结束和关闭消息。`c79d` 可以在 CRT 关闭后继续运行，等待新的 CRT，再握手并发送新快照。

Pipe v3 在独立端点 `\\.\pipe\c79crt-v3` 上与 v2 并行。它支持 READY/HEARTBEAT/CAPABILITIES、结构化 TEXT/STATUS/PROGRESS/ALERT、PROMPT、COMMAND_SUBMITTED、INPUT_CANCELLED、REQUEST/RESULT/ERROR、快照和重连。服务端拒绝远程客户端并使用 Owner/SYSTEM ACL。TEXT 与 COMMAND 是不同消息类型，不可信显示文本永远不会自动执行。完整协议见 `docs/terminal-device-protocol-v3.md`。

---

## 4. 快速开始

### 4.1 环境要求

推荐环境：

- Windows 10 或 Windows 11；
- CMake 3.20 或更新版本；
- 支持 C11 的编译器；
- 当前工程已验证 MinGW-w64 GCC；
- Visual Studio 生成器也可以用于常规构建，但任何编译器切换都应使用新的构建目录；
- 运行时不需要第三方 DLL，窗口和音频使用 Windows 系统 API。

先确认工具：

```powershell
cmake --version
gcc --version
```

如果使用 Visual Studio 生成器，`gcc` 不必存在；如果使用 MinGW Makefiles，则必须确保 `mingw32-make` 和 GCC 在 `PATH` 中。

### 4.2 推荐的隔离构建

在仓库根目录执行：

```powershell
cmake -S . -B build-authentic -DC79CRT_WARNINGS_AS_ERRORS=ON
cmake --build build-authentic --config Release
ctest --test-dir build-authentic -C Release --output-on-failure
```

如果明确使用 MinGW 单配置生成器：

```powershell
cmake -S . -B build-mingw -G "MinGW Makefiles" `
  -DCMAKE_BUILD_TYPE=Release `
  -DC79CRT_WARNINGS_AS_ERRORS=ON
cmake --build build-mingw --parallel
ctest --test-dir build-mingw --output-on-failure
```

不要在同一个构建目录中途切换生成器、编译器或 32/64 位架构。出现 CMake 缓存冲突时，保留源码工作区，选择一个新的构建目录即可。

### 4.3 启动默认 C79 场景

```powershell
.\build-authentic\bin\c79-crt.exe
```

默认行为：

- 使用 Exidy 视觉 Profile；
- 使用 C79 真实自检场景；
- 音频关闭；
- Named Pipe 服务开启；
- 外部宿主状态显示为 Detached，因此 Host Link 为 Warning；
- 启动完成后进入本地命令行输入。

### 4.4 启动 Reference 场景

```powershell
.\build-authentic\bin\c79-crt.exe --reference
```

带提示音：

```powershell
.\build-authentic\bin\c79-crt.exe --reference --audio
```

如果当前 PowerShell 不在仓库根目录，可用绝对路径：

```powershell
& "D:\5.6codespace\work\c79crt-exidy-authentic\build-authentic\bin\c79-crt.exe" --reference --audio
```

`--reference` 只改变启动场景，不代表启用真实 Exidy 模拟器。

### 4.5 其他启动选项

```text
--clean      使用低效果诊断 Profile
--reference  启用参考演示启动场景
--host       启动报告中把外部宿主标记为已连接
--audio      允许播放提示音
--no-pipe    不创建默认 Named Pipe 服务端
```

这些选项当前通过 WinMain 命令行字符串检测。它们适合第一版工具，但以后若参数增多，应替换为严格的参数解析器，避免子串误匹配。

### 4.6 窗口内命令

启动完成后输入：

```text
help
```

当前 Test Shell 支持：

```text
HELP
CLEAR
STATUS
WARN
FAIL
MEMORY
REBOOT
PROFILE
C79
REFERENCE
EXIT
```

用途：

- `clear`：清屏并恢复输入；
- `status`：显示 Runtime、队列和输入模式等本地状态；
- `warn`：演示可恢复警告，明确标记为测试夹具；
- `fail`：演示 Critical 错误、红色文字和水平失步；
- `memory`：显示 Screen 几何、Cell 数量和模型占用；
- `reboot`：重播当前启动场景；
- `profile`：在 `exidy` 与 `clean` 视觉 Profile 之间切换；
- `c79`：切换并重启到 C79 真实场景；
- `reference`：切换并重启到 Reference 演示场景；
- `exit`：关闭 CRT 窗口。

快捷键：

- `F5`：重启当前显示场景；
- `F11`：切换全屏；
- `Esc`：清除当前输入；
- `Backspace`：删除字符；
- `Enter`：提交本地 Shell 命令。

### 4.7 从外部发送一行文本

先启动 `c79-crt.exe`，再在另一个 PowerShell 中运行：

```powershell
.\build-authentic\bin\c79crt-pipe-send.exe "EXTERNAL TASK COMPLETE [ OK ]"
```

该工具当前作为协议示例，发送的语义颜色在示例代码中固定为 SUCCESS，逐字间隔也固定。未来应该给它增加 `--color`、`--interval`、`--severity` 等参数，但不需要为了这件事修改 Screen、Runtime 或 Renderer。

### 4.8 启动重连宿主

窗口一：

```powershell
.\build-authentic\bin\c79-crt.exe --audio
```

窗口二：

```powershell
.\build-authentic\bin\c79d.exe
```

观察：

1. `c79d` 与 CRT 握手；
2. 宿主发送一份状态快照；
3. 关闭 CRT 窗口；
4. `c79d` 继续运行；
5. 重新启动 CRT；
6. `c79d` 重连并重新发送完整快照。

可选参数：

```text
--once          只发送一次快照后结束
--run-for-ms N  运行指定毫秒数，方便自动化验证
```

`c79d` 当前是连接、快照和重连示例，不是完整 C79 核心。

### 4.9 加载 DLL

```powershell
.\build-authentic\bin\c79crt-plugin-host.exe `
  .\build-authentic\bin\c79crt-plugin.dll
```

宿主应当：

1. `LoadLibrary`；
2. 获取 `c79crt_plugin_get_api`；
3. 请求 ABI v1；
4. 检查版本和 `struct_size`；
5. 创建 opaque instance；
6. 在拥有窗口的同一线程调用 `tick`；
7. 停止提交并销毁实例；
8. 最后 `FreeLibrary`。

不要在实例存活、回调进行中或任务仍引用 DLL 代码时强行卸载。

### 4.10 生成确定性图像

```powershell
.\build-authentic\bin\c79crt-snapshot.exe --output preview.bmp
.\build-authentic\bin\c79crt-snapshot.exe --reference `
  --profile demonstration --output reference.bmp
.\build-authentic\bin\c79crt-snapshot.exe --raw `
  --profile demonstration --output clean-frame.bmp
```

默认 BMP 来自真实 Screen、Renderer 和 Compositor 路径，不是仓库中预先保存的宣传图。`--raw` 跳过 CRT Compositor，只保存 Font Renderer 的干净字符帧，用来判断问题发生在 Screen/字体渲染，还是扫描线、余辉、噪声等后处理层。

### 4.11 安装和打包

```powershell
cmake --install build-authentic --prefix .\dist\C79CRT-authentic
cmake --build build-authentic --config Release --target package
```

打包前必须重新运行测试。Authentic 分支当前是实验线，没有创建正式 Release，也不应覆盖 `v1.0.0`。

---

## 5. 架构详解

### 5.1 总体依赖方向

```text
Application / Host / Shell / Pipe / DLL
                 |
                 v
         Adapter / Boot Scene
                 |
                 v
          Semantic Display API
                 |
                 v
           Copied Opcode Queue
                 |
                 v
          Time-driven Runtime
                 |
                 v
           Terminal Screen Model
                 |
                 v
         Software Font Renderer
                 |
                 v
            CRT Compositor
                 |
                 v
          Win32 DIB Presentation
```

依赖只能向下。Screen 不得包含 Win32 类型；Renderer 不解释 Shell 命令；Scene 不直接写像素；Host 不持有 Cell 指针；CRT Compositor 不决定任务是否成功；Platform 不解析 C79 业务状态。

### 5.2 Screen Model：虚拟字符显存

Screen 是权威显示状态。它知道：

- 宽度和高度；
- Cell 数组；
- 光标位置；
- 当前前景色、背景色和属性；
- 换行与滚屏规则；
- 每个 Cell 的脏标记和最后写入时间。

它不知道：

- 窗口尺寸；
- Named Pipe；
- C79 模块；
- 扫描线；
- 声音文件；
- Reference 文案。

这种分离使同一 Screen 将来可以被 Win32、SDL、Web Canvas、远程终端或测试快照读取，而无需改变字符模型。

### 5.3 Display API：语义入口

调用者应使用 Display API 表达：清屏、移动光标、设置样式、立即写字、定时打字、换行、等待、状态、铃声和输入模式。

Display 的关键责任是验证输入并复制数据。它把长文本拆成有界 Opcode，不让 Runtime 借用调用者临时字符串。调用返回成功只表示操作已成功进入队列，不表示像素已经立即出现。

### 5.4 Opcode Queue：可序列化意图

Opcode 是运行时的最小显示操作。固定字段和内联 payload 有三个重要价值：

- 队列拥有数据，避免悬空指针；
- 操作可被确定性测试；
- 将来可以映射到 IPC，而不重写 Screen 和 Runtime。

队列有界是故意的。无限队列会让一个失控宿主耗尽内存，并让视觉延迟无限累积。任何扩容都必须同时定义背压、丢弃和快照策略。

### 5.5 Runtime：非阻塞时间轴

Runtime 每帧获得 `delta_ms` 和 `now_ms`，根据当前 Opcode 推进：

- 普通操作可以立即完成；
- `WRITE_TEXT` 按 `interval_ms` 输出字符；
- `WAIT` 消耗时间但不冻结窗口；
- `STATUS_*` 写入标准化文本和颜色；
- `BELL` 产生应用事件；
- 输入 Opcode 改变 Runtime 模式；
- Critical Fail 产生视觉故障事件。

主循环末尾存在 1ms 的调度让步，用于避免空转占满 CPU；它不是自检步骤中的阻塞等待。Scene 的 280ms、420ms 等停顿全部通过 Runtime 时间轴实现，窗口仍可处理消息和重绘。

### 5.6 Boot Scene：顿挫与叙事

Boot Scene 是 Authentic 分支新增的关键扩展点。公共入口：

```c
C79CRTStatus c79crt_boot_scene_enqueue(
    C79CRTDisplay *display,
    const C79CRTBootReport *report,
    C79CRTBootSceneId scene_id
);
```

`C79CRTBootReport` 当前含：

```text
memory_ok
runtime_ok
renderer_ok
compositor_ok
shell_ok
host_connected
```

Scene 把这些事实映射成诊断步骤，再调用既有 Display API。它不访问 Runtime 内部字段，不写 Screen Cell，不碰 Renderer，不调用 Win32 音频。

当前内部 `C79CRTDiagnosticStep` 包含：

- label；
- 两行可选 detail；
- row；
- severity；
- pre-check pause；
- result pause；
- after pause。

未来可以把它进一步公共化或数据化，但在 ABI 未稳定前不应草率暴露整个内部结构。

### 5.7 Profile：受控视觉配置

Profile 决定：

- 80×25 与 640×400 几何；
- 默认窗口大小；
- 语义色调色板；
- 字体 ID；
- 打字、标题、行和章节等待；
- 辉光、扫描线、噪声、暗角和衰减参数；
- 启动原点、正文列和状态列。

Profile 是可控配置，不是宿主自由操作的 Shader 参数面板。宿主可以请求 `exidy` 或 `clean`，但不应该逐帧修改噪声和辉光来实现业务逻辑。

当前 v1 几何被冻结为 80×25、8×16、640×400。要支持 64×24、80×30 或可变字形尺寸，应该作为明确的 Profile/ABI 版本演化，而不是偷偷改变结构体含义。

### 5.8 Font：字符到位图

字体函数接收 ASCII 字符并返回 16 行字节，每一位对应一个像素。Software Renderer 只依赖统一字体接口，不知道字体数据如何产生。

当前 Exidy 字体模块证明了：

```text
Profile -> font_id -> font dispatcher -> glyph rows
```

这条路径已经打通。未来真正手绘字库时，只需新增数据和替换 `c79crt_exidy_font_glyph` 的实现，不应改 Screen、Runtime、Pipe 或 Shell。

### 5.9 Renderer 与 Compositor

Renderer 负责“正确的干净图像”，Compositor 负责“显示介质的性格”。二者必须分开：

- 字符位置错了，查 Screen/Font/Renderer；
- 颜色语义错了，查 Profile/Cell；
- 拖影过重，查 Compositor；
- 状态过早出现，查 Scene/Runtime；
- 音效时机不对，查 Scene Opcode 与 App Event；
- 不要用调扫描线来掩盖字形问题。

### 5.10 Win32 Platform

Win32 层负责：

- 注册窗口类；
- 创建窗口；
- 收集 `WM_CHAR`、F5、F11、关闭等事件；
- 高精度计时；
- 使用 DIB 呈现像素；
- 全屏切换；
- 播放可选 WAV 或回退提示音。

它不负责：

- Boot 文案；
- Opcode 排序；
- 命令语义；
- 判断检查成功；
- 生成字体；
- 直接改变 CRT 合成参数。

### 5.11 所有权与线程

当前程序单线程驱动：

```text
pump messages
-> poll input and pipe
-> update runtime
-> consume runtime events
-> render clean frame
-> compose CRT frame
-> present
```

窗口线程调用 Tick。每个 Create 有对应 Destroy，部分初始化失败按逆序清理。DLL 宿主必须先销毁所有实例再卸载 DLL。不要把内部可变指针交给插件，也不要让后台线程并发修改 Screen。

---

## 6. 顿挫式自检的设计原则

### 6.1 顿挫不是随机卡顿

Authentic 的目标不是给每行文字加随机 Sleep，也不是把整体速度降到很慢。好的顿挫应该解释系统正在做什么：

```text
MEMORY CHECK 标题完成
-> 等待 Screen 分配/边界事实已知
-> 显示容量和范围详情
-> 留出读数时间
-> 结果栏回显绿色 OK 或红色 FAIL
-> 确认音
-> 下一块设备开始
```

停顿应有不同种类：

- 字符间隔：模拟终端输出速率；
- 行间隔：让新信息被感知；
- 预检查停顿：表示设备工作或等待响应；
- 结果停顿：详情完成后再确认；
- 章节停顿：让控制权跨越子系统；
- 故障停顿：异常出现时保留阅读和视觉冲击。

### 6.2 状态必须依赖 Report

生产 Scene 不允许写死 `[ OK ]`。至少要遵守：

```text
memory_ok == false
-> MEMORY 状态必须为 CRITICAL/FAIL

runtime_ok && renderer_ok && compositor_ok
-> Runtime/Boards 状态为 OK
否则
-> CRITICAL/FAIL

host_connected == false
-> Host Link 为 WARN，说明 Standalone Monitor Mode
```

测试已经覆盖 Memory 的成功和失败颜色。未来每新增一项 Report 字段，都要增加 OK/WARN/FAIL 路径测试。

### 6.3 Reference 必须继续明确是 Reference

Reference 场景可以复刻参考叙事、错误文本和年代混合感，但必须满足：

- 只能通过 `--reference` 或 `reference` 命令显式启用；
- README、界面或模式名不暗示是真实硬件检测；
- 不把视频水印、平台标识、截图图像嵌入仓库；
- 不把无授权字体或游戏音频直接打包；
- 如果加入故障演示，标注为演示脚本而非生产状态。

### 6.4 未来场景扩展方式

新增场景时推荐：

1. 新增一个 scene `.c`；
2. 实现只接收 Display 和结构化事实的 enqueue 函数；
3. 在 `boot_scene.c` 增加 Scene ID 路由；
4. 在 App/CLI 增加显式选择；
5. 增加确定性操作顺序测试；
6. 必要时新增 Golden；
7. 不改 Screen/Runtime/Compositor，除非发现独立、可复现的底层缺陷。

如果每加一个场景都需要修改十几个核心文件，说明扩展点设计退化了，应先停下来修边界。

---

## 7. 字体还原路线

### 7.1 当前状态

当前字形已经比 v1.0 更粗、更闭合，能在余辉和扫描线下形成较重的旧终端质感。但它仍是算法处理的第一版，不等于逐字高保真重绘。

已完成：

- 字体 ID；
- Profile 字体选择；
- Renderer 字体分发；
- 默认字体回归；
- Exidy 与 Default 字形差异测试；
- Golden 更新。

未完成：

- 独立存储的完整 95 个可打印 ASCII 8×16 位图；
- 逐字符人工校准；
- 字距、基线、x-height 与大小写统一；
- 特殊符号高保真处理；
- 不同缩放和显示器 DPI 下的人工验收；
- 与参考图并排的差异档案。

### 7.2 推荐的手绘顺序

不要一次画完全部字符再测试。推荐分组：

1. `M E W O R Y B A D C P U S T I L N G H F X V K`：启动画面高频大写；
2. `0-9 A-F`：地址和十六进制；
3. `[ ] / . : , > @ ' - _ ( )`：状态和命令语法；
4. 其余大写；
5. 小写；
6. 其他可打印 ASCII。

每组都应：

- 更新位图数据；
- 生成 clean profile 图像检查像素；
- 生成 exidy profile 图像检查余辉后的实际效果；
- 对比 1×、2×、全屏；
- 更新字体测试；
- 最后才更新 Golden。

### 7.3 不能做的捷径

- 不从截图自动抠出带压缩伪影的字形当作字库；
- 不直接复制来源不明的游戏字体文件；
- 不用 TrueType 系统字体替代位图并宣称完成还原；
- 不用更强模糊掩盖笔画错误；
- 不为某一张截图硬编码整行像素。

高保真目标是“手工观察并重绘风格”，不是复制受版权保护资源。

---

## 8. 音频路线与授权边界

### 8.1 当前资源

当前仓库包含：

```text
assets/audio/confirm_beep.wav
```

来源、作者、CC0 许可证、下载日期和 SHA-256 均记录在：

```text
assets/audio/ATTRIBUTION.md
```

该资源用于 CONFIRM 的早期回退提示。它不等于完整 SCP-079 音效包。

### 8.2 为什么音频必须与场景时间轴同步

声音不是背景装饰。它应该解释状态：

- `CONTACT`：机械触点或继电器吸合；
- `CHECKING`：设备扫描、磁盘或电路工作；
- `CONFIRM`：检查成功；
- `WARNING`：载波或状态不稳定；
- `FAULT`：严重故障；
- `CRT_SYNC`：画面同步恢复或失步。

正确关系是：

```text
Scene 决定语义时间点
-> Runtime 按时间触发 Cue 事件
-> App Audio Controller 选择素材和音量
-> Platform 播放
```

Scene 不应写 Windows 文件路径，Renderer 不应播放声音，Host 不应直接调用 `PlaySound` 来绕过终端时间线。

### 8.3 未来实现清单

建议新增：

```c
typedef enum {
    C79CRT_AUDIO_CONTACT,
    C79CRT_AUDIO_CHECKING,
    C79CRT_AUDIO_CONFIRM,
    C79CRT_AUDIO_WARNING,
    C79CRT_AUDIO_FAULT,
    C79CRT_AUDIO_CRT_SYNC
} C79CRTAudioCue;
```

但在编码前要先决定：

- Cue 是否扩展 Opcode v1，还是作为 Runtime side-event；
- DLL ABI v1 是否只忽略新 Cue，还是需要 ABI v2；
- Pipe v2 是否需要新消息，还是音频完全由 CRT 本地决定；
- 多音效重叠、优先级、截断和去抖规则；
- 静音、主音量和 Profile 音量的所有权；
- 资源缺失时的降级行为。

### 8.4 素材政策

允许使用：

- CC0；
- 公有领域；
- 明确允许再分发和修改且与仓库许可证兼容的素材；
- 用户自己录制并明确授权进入仓库的素材；
- 项目原创合成或录音。

每个文件必须记录：

- 文件名和用途；
- 原始页面，不只写直链；
- 作者；
- 许可证全名；
- 下载日期；
- 是否修改以及修改内容；
- SHA-256；
- 如许可证要求，附许可证文本或署名方式。

不要直接从游戏、影视、Bilibili/YouTube 等视频中截取原声并提交仓库。即使“网上能找到”，能播放也不等于能再分发。可以在本地研究音色，但正式仓库必须可审计。

---

## 9. Named Pipe：现在、问题与未来

### 9.1 v2 已实现的价值

Pipe v2 已证明：

- C79CRT 可以作为独立进程；
- 宿主与显示器可以分别重启；
- 连接前有版本握手；
- 消息长度有界；
- 快照可以清屏并重建状态；
- 显示进程断开不会迫使 `c79d` 退出。

这相当于证明“拔掉显示器，主机还活着；重新插上，显示器能恢复主机快照”。

### 9.2 当前缺口

业务上仍主要单向：

```text
Host -> CRT: TEXT / SNAPSHOT
```

本地键盘输入没有通过 Pipe 发送给宿主。缺少：

```text
COMMAND_SUBMITTED
INPUT_CANCELLED
WINDOW_CLOSED
DEVICE_READY
HEARTBEAT
CAPABILITIES
HOST_COMMAND_RESULT
```

同时还缺少：

- 当前用户 SID 限制；
- 明确 Pipe ACL；
- 客户端身份验证；
- 连接会话 ID；
- 请求/响应关联 ID；
- 背压与大快照策略；
- 宿主命令和纯显示文本的安全隔离。

### 9.3 协议演化原则

不要直接修改 v2 消息含义。推荐：

1. 保留 Pipe v2 兼容测试；
2. 先写 v3 协议设计文档；
3. 定义设备描述符和能力位；
4. 定义输入事件方向；
5. 为每条消息规定所有权、最大长度、错误响应和重放规则；
6. 明确可信显示消息绝不自动成为可执行宿主命令；
7. 增加编码/解码纯函数测试；
8. 增加双进程集成测试；
9. 最后才让 UI 命令真正控制宿主。

建议的能力描述示例：

```text
device_id: com.redrighthand05.c79crt
device_class: semantic-terminal
protocol_version: 3
geometry: 80x25
glyph: 8x16
colors: semantic-9
input_modes: command-line
features: snapshot,reconnect,bell,critical-desync
profiles: exidy,clean
scenes: c79,reference
```

### 9.4 安全不变量

- 不可信 Pipe 文本只用于显示，不能隐式执行；
- 命令消息必须是独立类型；
- 宿主验证命令，CRT 不获得任意文件/进程权限；
- Pipe ACL 至少限制到当前交互用户；
- 远程 Transport 默认不开放；
- 日志不得泄露令牌、密钥和隐私路径；
- 协议版本不匹配应拒绝，不做猜测兼容。

---

## 10. DLL 插件边界

### 10.1 当前 ABI v1 的定位

DLL 是在进程内挂载 C79CRT 的方式。它适合早期 C79 集成和低延迟嵌入，但不提供进程隔离。宿主崩溃会影响 CRT，CRT 内存错误也可能影响宿主。

当前 ABI 设计中正确的部分：

- 版本和结构体大小检查；
- opaque handle；
- 宿主不直接持有内部 Screen/Renderer 指针；
- 生命周期清楚；
- 热替换必须先销毁实例；
- 入口使用函数表而非散乱导出。

### 10.2 ABI v1/v2 兼容边界

v1 的提交面保持文本化，不修改原结构体布局。v2 已实现为完整 v1 函数表前缀加追加函数，覆盖结构化状态、进度、告警、Prompt、输入事件、快照和能力查询。v1 宿主请求 v1 时仍得到兼容表；v2 宿主必须请求版本 2 并检查 `struct_size`。任何 v3 ABI 需要新增请求版本，不能在已发布结构中间插字段。

当前通用 C Device API 还提供静态库/动态库直接链接入口，详见 `docs/sdk-integration.md`。API 和 ABI 都没有 C79 Task/Module/Resource 类型。

### 10.3 DLL 与 Pipe 如何选择

| 场景 | 推荐 |
|---|---|
| 单程序实验、最低接入成本 | DLL |
| 需要显示器可独立关闭/重启 | Named Pipe |
| 需要崩溃隔离 | Named Pipe |
| 需要不同语言宿主 | Pipe 或语言 SDK |
| 高频本地帧级交互 | DLL，但必须严格线程和 ABI |
| 远程机器 | 未来 TCP/WebSocket，不能直接暴露当前 Pipe |

长期主形态更推荐独立进程，DLL 保留为受控嵌入选项。

---

## 11. 测试与验收

### 11.1 当前 28 项测试

当前构建注册 28 项：原 C11、Screen、Opcode、Runtime、Boot Scene、Render、Plugin、Pipe v2、Input/Profile 和 Golden 基线继续保留；新增 Reference Session、Pipe v3 codec/transport、六音效与完整 ASCII、通用 C Device API、安装 SDK 链接面、Python/C# codec 与真实进程端到端连接，以及八个正式模块教学实验。

运行：

```powershell
ctest --test-dir build-authentic -C Release --output-on-failure
```

### 11.2 Authentic 分支的新增验证

Boot Scene 测试验证：

- 场景不会瞬间把全部字符写完；
- 时间推进后 Memory 标题出现；
- 继续推进后状态栏出现；
- `memory_ok=true` 映射 SUCCESS；
- `memory_ok=false` 映射 CRITICAL；
- 场景通过既有 Runtime 推进。

Font/Audio 测试验证：

- Default 和 Exidy 的 `M` 字形不同；
- 所有可打印 Exidy ASCII 均有非空 8×16 字形；
- 六个语义音频资源存在；
- 每个文件具有 RIFF/WAVE 基本头。

Protocol/API 测试验证：

- ABI v1/v2 表与未知版本拒绝；
- Pipe v2 保持兼容；
- Pipe v3 长度、方向、握手、能力、当前用户 ACL 和双向命令；
- TEXT 绝不升级成 COMMAND；
- C API create/query/submit/prompt/poll/destroy 与错误参数；
- C#、Python 编解码与 C 实现使用相同 wire contract。

Golden 测试验证稳定画面，但 Golden 更新不是天然正确。任何 Golden 变化都必须先人工查看原因，再更新基准。不能因为测试失败就无条件覆盖 Golden。

### 11.3 人工验收清单

自动测试后还应人工检查：

- `--reference` 是否进入正确场景；
- `c79`/`reference` 是否能在运行时切换；
- Memory 标题、停顿、详情、结果和后置停顿是否有明显层次；
- Host Detached 是否为 Warn 而不是假 OK；
- `fail` 是否出现红色 Critical 和短暂失步；
- `profile` 是否切换字体和 CRT 强度；
- `--audio` 有声音，未开启时静音；
- 音频缺失时是否安全回退；
- F11 全屏是否保持比例；
- 关闭 CRT 后 `c79d` 是否存活并能重连；
- 空闲 CPU 占用、帧时间和窗口最小化表现是否可接受。

当前 28 项自动测试已通过；真正的字体高保真、节奏、音效听感和多显示器行为仍需要持续人工比较，不能仅凭测试宣称完成。

### 11.4 每次修改的最小验证门槛

```text
修改前：确认当前分支和工作区
-> 只改目标边界
-> build with warnings as errors
-> run all tests
-> inspect relevant Golden or live window
-> git diff --check
-> commit one coherent change
-> push experiment branch
```

协议、ABI、Golden、音频资产和发布文件属于高风险变化，需要额外审查。

---

## 12. 目录地图

```text
C79CRT/
|-- include/c79crt/          公共 C 接口
|   |-- screen.h             字符显存接口
|   |-- opcode.h             显示操作码
|   |-- runtime.h            非阻塞执行器
|   |-- display.h            语义显示 API
|   |-- profile.h            几何、颜色、效果、字体选择
|   |-- font.h               字体分发
|   |-- boot_scene.h         启动场景和真实报告
|   |-- pipe.h               Pipe v2 协议
|   |-- plugin.h             DLL ABI v1
|   `-- app.h                应用配置
|-- src/
|   |-- core/                Screen、Queue、Runtime、Display、Input、Protocol
|   |-- scenes/              C79/Reference 启动编排
|   |-- font/                默认字形和 Exidy 处理
|   |-- profiles/            Exidy/Clean Profile
|   |-- render/              软件渲染、CRT 合成、BMP
|   |-- platform/            Win32 窗口、输入、计时、呈现、音频
|   |-- app/                 主循环和子系统组装
|   |-- adapter/             C79 状态到显示语义
|   |-- shell/               本地测试 Shell
|   |-- ipc/                 Named Pipe 服务端/客户端
|   |-- plugin/              DLL 入口
|   `-- host/                c79d 示例宿主
|-- examples/                Plugin Host 与 Pipe Send 示例
|-- assets/audio/            有授权记录的音频资源
|-- tests/                   单元、协议、Golden 和资源测试
|-- tools/                   Snapshot 与 Golden 工具
|-- docs/                    架构、协议、ABI、部署、证据和历史方案
|-- plugin/                  插件清单
`-- CMakeLists.txt           构建、安装、测试和打包
```

### 12.1 修改什么功能应该去哪里

| 想做的事 | 首选位置 | 通常不应修改 |
|---|---|---|
| 调启动文案和停顿 | `src/scenes/` | Screen、Compositor |
| 增加真实启动事实 | `C79CRTBootReport` + Adapter | Renderer |
| 调颜色和效果 | Profile | Host、Pipe |
| 重绘字形 | `src/font/` | Runtime、Scene |
| 增加语义显示操作 | Display/Opcode/Runtime，需版本审查 | 直接写 Cell 的宿主代码 |
| 增加本地命令 | `src/shell/` | Pipe 协议 |
| 增加宿主回传 | 新协议版本与 IPC | 把 Shell 直接塞进 Host |
| 改窗口行为 | Platform/App | Screen |
| 加音效资源 | `assets/audio` + Attribution | Scene 中硬编码路径 |
| 加新 Transport | 新 adapter/transport | 复制一套 Screen/Runtime |

---

## 13. 模块化程度：已经做到什么，还缺什么

### 13.1 已经做到

这次 Authentic 分支证明了几件事：

- 可以保留旧 `c79crt_adapter_enqueue_boot()` 入口；
- 可以新增 Boot Scene 模块并把旧入口改为转发；
- 可以新增 `font_id` 和字体实现而不改 Screen/Runtime；
- 可以通过 Profile 选择字体；
- 可以让 Scene 只提交既有 Opcode，不重写时间引擎；
- 可以让音频通过 Runtime Event 到 Platform，而不是 Scene 直接播放；
- 可以新增测试而保持原有核心测试通过；
- Pipe 和 DLL ABI 没因视觉增强而被改写。

这说明“稳定内核 + 可替换边缘”的方向成立。

### 13.2 还没做到

它还不是万能插件平台：

- Scene 注册目前是 `switch`，不是动态注册表；
- 字体 ID 是编译期枚举，不是外部插件；
- Profile 是内置静态配置，不支持热加载文件；
- 音频只有一个 Bell 路径；
- Pipe 消息类型固定；
- DLL ABI 的语义面较窄；
- 没有 Capability Manifest；
- 没有资源包版本和签名；
- 没有 Scene 数据 DSL；
- 没有跨平台 Platform 接口实现。

因此更准确的描述是：

> C79CRT v1 已经完成内部模块化和几个清晰扩展点，但尚未把所有扩展点产品化为第三方动态插件系统。

### 13.3 何时应该插件化

只有出现至少两个真实实现并证明接口稳定后，再把边界升级为插件协议。例如：

- 有 Exidy 与另一套完全不同的 Scene，才考虑 Scene Registry；
- 有两套完整字体包，才考虑 Font Resource ABI；
- 有 Win32 与 SDL 两个平台，才固化 Platform VTable；
- 有 Pipe 与 TCP 两种 Transport，才抽象 Transport Contract；
- 有六类真实声音和混音需求，才定义 Audio Controller ABI。

不要为了“看起来插件化”提前暴露内部结构。稳定核心不等于所有东西都要动态加载。

---

## 14. 明确边界与禁止事项

### 14.1 本分支不负责

- C79 Core；
- 通用模块注册；
- 任务创建、排队、取消和恢复；
- CPU/GPU/内存/网络资源调度；
- 权限批准和能力策略；
- 真正硬件 BIOS；
- Exidy Sorcerer 模拟器；
- 全双向设备协议；
- 公网远程控制；
- 网页管理后台；
- HDMI/DP 采集硬件；
- 发布稳定版或覆盖 `v1.0.0`。

### 14.2 不允许的架构捷径

- Host 直接改 Cell；
- Scene 直接写像素；
- Renderer 直接判断业务成功失败；
- 用 `Sleep(500)` 实现场景停顿；
- 把长文本借用指针塞进 Queue；
- 在 ABI v1 中悄悄改变结构体布局；
- 在 Pipe v2 中重新解释旧消息类型；
- 把输入文本自动执行为系统命令；
- 为调一套场景复制整个 Runtime；
- 为加字体重写 Screen；
- 为加音效让 Scene 依赖 Win32；
- 为通过 Golden 测试无审查覆盖基准图。

### 14.3 内容与版权边界

- 参考图用于观察布局、色彩、字重、节奏和介质效果；
- 仓库不嵌入平台水印或参考截图；
- Reference 文案是演示研究内容，不冒充真实硬件；
- 字体采用项目内实现和手工调整，不直接打包来源不明字体；
- 音频必须有明确再分发权限和归属记录；
- 项目名称与视觉灵感不代表官方 SCP、Exidy 或游戏项目关联。

---

## 15. 已知问题和技术债

### 15.1 Reference 是固定演示状态机

端口、Ping、连接、下载、异常和恢复段落已经实现，但它刻意只识别一条固定演示路径，不提供任意脚本执行器，也不进行真实网络、文件或固件操作。未来若数据化更多演示，必须保持允许的语义动作白名单，不能把 Reference 变成命令执行器。

### 15.2 字体完整不等于视觉已经最终定稿

可打印 ASCII 已独立存在并有完整性测试，但逐字符审美仍需检查：`M/W/N`、`0/8/B`、`R/K`、`[ ]`、`.`、`:`、`>`、`@` 和小写字母。调整只能修改 Font 数据与 Golden，不应波及 Screen 或 Runtime。

### 15.3 音频控制器仍是单声道短 Cue 模型

六类音色和音量已实现，但新 Cue 会截断上一条，尚无混音、优先级队列、淡出或设备切换恢复。短机械提示适合当前模型；若未来要长环境声，应新增独立 ambience 通道，而不是把 Scene 与 Win32 混在一起。

### 15.4 性能结论仅代表当前开发机

60/75Hz deadline、最小化降载与离线 benchmark 已实现。本机三种 Profile 均低于 75Hz 帧预算，独立程序仍默认 60Hz；不同 CPU、高 DPI、多显示器和音频设备仍需复测。详见 `docs/performance.md`。

### 15.5 Pipe v3 ACL 不是跨用户身份系统

v3 已拒绝远程客户端并设置 Owner/SYSTEM ACL，TEXT/COMMAND 也严格分离。但它仍是本机当前用户协议，不提供跨用户认证、加密或公网安全。不要直接把 Named Pipe 设计搬到 TCP 公网。

### 15.7 C79BootReport 粒度有限

当前只是若干布尔值。更成熟的报告需要：

- 稳定 Step ID；
- 状态码；
- 人类可读详情；
- 原始错误；
- 是否可重试；
- 时间戳/耗时；
- 真实提供者；
- 敏感信息脱敏规则。

但不要直接把 C79 Core 的完整错误对象塞进 CRT ABI。应有翻译层。

---

## 16. 未来路线图

### 已实现：Authentic 视觉、Reference、Audio、ABI v2 与 Pipe v3

本轮已经完成独立 Exidy ASCII、两套场景、Reference 交互、六类 Cue、Operator/Demonstration/Clean Profile、通用 C API、ABI v2、Pipe v3、三语言示例、调试工具、教学实验和性能基线。后续工作不能以“路线图还写着”为理由重复实现或全局重写。

### 下一阶段：视觉与可用性 QA

- 逐字符比较字体，尤其标点、数字和小写；
- 在 100%/125%/150%/200% DPI、窗口/全屏和多显示器下验收；
- 听测六类 Cue 的相对音量、截断和缺失降级；
- 增加场景预览批处理与 Golden 人工审查清单；
- 在至少两台 Windows 机器复测 60Hz/75Hz、最小化 CPU 和长时间内存；
- 保持核心 API、ABI v1 和 Pipe v2 回归。

### 下一阶段：SDK 稳定与打包

- 给 C API 与 Pipe v3 生成稳定版本说明和兼容矩阵；
- 对安装后的头文件、静态库、DLL 和三个示例做 clean-directory smoke test；
- 给 v3 加更多 malformed-frame、backpressure 和 reconnect soak 测试；
- 验证 MSVC 与 MinGW 双工具链；
- 生成便携 ZIP，检查没有源码构建垃圾和未归属资源；
- 只有验收完成后才决定是否形成预览 Release。

### 条件式未来：新 Platform 或 Transport

只有出现真实宿主需求时才增加 SDL/Linux、Headless、TCP/WebSocket 或小主机 Kiosk。它们必须作为新 Platform/Transport 接口实现，不能替换 Screen、Runtime 和 Scene。公网协议需要重新做认证、加密和威胁模型，不能复用本地 Pipe 的安全假设。

### 永久移出本仓库：C79 Core 与 Exidy Emulator

C79 Core、任务、模块、资源、权限、数据库和后台服务属于另一个项目。Z80、ROM、内存映射和历史 Exidy 模拟器也属于独立项目。它们将来只能通过通用 C API 或 Terminal Device Protocol v3 接入；本仓库不为尚未存在的 Core 预设计复杂业务结构。

---

## 17. 给下一位人类或 AI 的接续协议

### 17.1 开始工作前

先执行：

```powershell
git status --short --branch
git log --oneline --decorate -6
cmake --build build-authentic --config Release
ctest --test-dir build-authentic -C Release --output-on-failure
```

确认：

- 分支是 `experiment/exidy-authentic`；
- 工作区没有不属于你的修改；
- `v1.0.0` 仍是共同祖先；
- 现有 28 项测试通过；
- 不在 `main` 直接实验。

### 17.2 先判断任务属于哪一层

问自己：

1. 这是内容/节奏问题，还是底层能力问题？
2. 是否能只改 Scene/Profile/Font/Audio？
3. 是否真的需要新 Opcode？
4. 是否会改变 ABI 或 Pipe 版本？
5. 是否会让演示内容冒充真实状态？
6. 是否会把平台依赖带进 Core？
7. 是否有可自动化验证？

如果只是“Memory 检查后再停 300ms”，改 Scene 数据，不动 Runtime。

如果只是“绿色更暗”，改 Profile，不动 Host。

如果只是“字母 M 形状不对”，改 Font，不动 Screen。

如果是“终端命令送回宿主”，那是 Protocol v3，不要伪装成 Scene 小改。

### 17.3 每个提交只讲一件事

推荐提交粒度：

```text
feat: add reference network demo scene
feat: hand-draw uppercase Exidy glyphs
feat: add semantic audio cue routing
test: cover boot warning and failure timing
docs: define terminal protocol v3 boundary
```

不要把字体、Pipe ACL、Shell 命令和 C79 模块注册塞进同一个提交。

### 17.4 对“已经实现”的陈述负责

README 中以下句子是事实：

- 两套启动场景已实现；
- 场景停顿使用现有 Runtime；
- Exidy 字体选择已实现；
- 独立 Exidy 可打印 ASCII 8×16 字库已实现；
- 六个项目原创 CC0 WAV 与六类 Cue 已接入；
- Pipe v2 继续兼容，Pipe v3 已实现双向语义与输入回传；
- 通用 C API 和 DLL ABI v2 已实现，ABI v1 保留；
- `c79d` 不是 C79 Core；
- 28 项测试通过是最近一次本地验证结论，但任何新提交后必须重跑。

后续实现改变这些事实时，请同步更新 README，不要让文档继续描述旧状态。

### 17.5 失败时的处理

- 构建失败：先看首个编译错误，不要全局重写；
- Golden 失败：生成 actual 图，人工看差异，不要直接覆盖；
- Scene 时间错：检查 Opcode 顺序和 delta 推进；
- 字体错：用 Clean Profile 隔离后处理；
- 音频错：检查资源复制、可执行目录和开关；
- Pipe 断线：区分握手、编码、服务端状态和宿主重连；
- 遇到三次相同失败：重新检查根因和边界，不要继续叠补丁。

### 17.6 完成工作的定义

一项工作只有在以下条件满足时才算完成：

- 目标行为已实现；
- 边界没有被偷偷扩大；
- 编译警告视为错误；
- 全部相关测试通过；
- 有人工视觉/听觉检查（如适用）；
- 文档与真实状态一致；
- Git diff 干净可解释；
- 提交只包含本次范围；
- 推送到隔离分支；
- 未经明确授权不合并、不发布。

---

## 18. 常见问题

### Q：这是真实 Exidy BIOS 吗？

不是。Reference 是基于参考画面风格和可见文本的项目内演示；C79 场景显示本终端真实状态。项目不模拟原始 Exidy Sorcerer ROM。

### Q：为什么画面里写 `EXITY` 而不是 `EXIDY`？

Reference 场景保留参考画面可见拼写，用于视觉复刻。项目和分支名称使用 Exidy Authentic。未来如果要做历史准确模式，应另建场景，不能把参考虚构内容与历史模拟混为一谈。

### Q：为什么不开机就播放所有文字？

Runtime 通过 Opcode 队列和时间推进执行。标题、详情、状态和等待是不同操作，窗口保持响应。

### Q：为什么默认 Host Link 是 WARN？

因为独立启动时没有外部宿主连接。显示 Standalone Monitor Mode 比固定输出假 `[ OK ]` 更诚实。可用 `--host` 仅在已知宿主场景中改变启动报告。

### Q：为什么 `reference` 里仍然都是 OK？

它是固定演示脚本，不是生产自检。真实错误映射由 C79 场景测试。未来 Reference 故障段落应作为明确的剧情步骤，不与真实 BootReport 混用。

### Q：字体是不是已经完全还原？

完整可打印 ASCII 已拥有独立 8×16 项目字形，不再复用默认字体。但“完全还原”是人工视觉判断，仍需逐字对照参考画面的字重、开口、标点和间距；完整性测试不能证明审美已经最终完成。

### Q：音效是不是游戏原声？

不是。当前 WAV 是有 CC0 记录的独立提示音。仓库不包含从参考视频或游戏截取的原声。

### Q：能不能让 Python 发消息？

可以。`examples/python/c79crt_v3.py` 只依赖 Python 标准库；`examples/csharp` 使用 .NET 8；`examples/v3_demo_host.c` 是 C 参考实现。三者都遵循同一 v3 wire contract，并有 codec 自动测试。

### Q：能不能作为真实显示器接 HDMI？

程序通过显卡把最终像素输出到普通显示器，但它不接收 HDMI 输入。若要做物理盒子，推荐在小主机上运行 C79CRT，通过网络/串口/USB 接收语义消息，再由小主机 HDMI 输出。

### Q：C79CRT 关闭后任务会不会停？

如果任务属于外部宿主，例如未来 C79 Core，则不应停止。当前 `c79d` 已演示宿主存活和显示重连。若任务写在 CRT 本地 Shell 中，则它属于 CRT 进程，关闭会消失。

### Q：为什么不直接把所有东西做成插件？

插件接口一旦公开就形成兼容负担。当前先保证内部模块边界清楚，在出现多个真实实现后再稳定动态插件协议。

### Q：为什么使用纯 C 和软件渲染？

它使字符、位图、内存、时间和像素过程可见，运行时依赖少，也符合 C79 的学习方向。未来 GPU 后端可以新增，但不应替换权威 Screen 和 Runtime。

### Q：这个项目“酷”的核心是什么？

不是扫描线本身，而是：当屏幕显示一项检查时，背后真的有结构化事实；当结果出现时，时间线上真的经历了等待；当显示器关闭时，宿主还能活着；当它重连时，状态能被重新构建。风格来自真实内部过程的可视化。

---

## 19. 构建目标一览

当前 CMake 目标包括：

```text
c79crt_core             Screen/Queue/Runtime/Display/Scene/Profile/Font 等
c79crt_render           软件渲染与 CRT 合成
c79crt_app              Win32 应用组装
c79crt_ipc_client       Pipe 客户端库
c79-crt.exe             独立终端
c79crt-plugin.dll       DLL 插件
c79crt-plugin-host.exe  DLL 动态加载示例
c79crt-pipe-send.exe    单次 Pipe 发送示例
c79d.exe                可重连宿主示例
c79crt-snapshot.exe     确定性快照工具
c79crt-golden.exe       Golden 生成/验证工具
```

构建会把 `confirm_beep.wav` 复制到：

```text
<bin>/assets/audio/contact.wav
<bin>/assets/audio/checking.wav
<bin>/assets/audio/confirm_beep.wav
<bin>/assets/audio/warning.wav
<bin>/assets/audio/fault.wav
<bin>/assets/audio/crt_sync.wav
```

因此手工复制单独 EXE 时，如果希望完整音频，也要保留相同相对目录。任何文件缺失都只跳过对应 Cue，不应导致终端启动失败或修改系统音量。

---

## 20. 发布、回滚与分支策略

### 20.1 当前分支规则

- `v1.0.0` 是稳定参考基线；
- `experiment/exidy-authentic` 是隔离实验线；
- 不直接修改 `main`；
- 不自动合并；
- 不在未验证时创建正式 Release；
- 每一阶段构建测试通过后提交；
- 任何协议/ABI 破坏性变化必须新版本。

### 20.2 发布前清单

如果未来把该分支发布为预览版：

```text
[ ] README 当前状态准确
[ ] 许可证与音频归属完整
[ ] Werror 构建通过
[ ] 28 项及新增测试通过
[ ] Clean/Exidy 人工视觉检查
[ ] C79/Reference 场景检查
[ ] 音频开关和缺失降级检查
[ ] Plugin Host 检查
[ ] Pipe Send 检查
[ ] c79d 断开重连检查
[ ] 安装目录检查
[ ] ZIP 内容检查
[ ] 版本号和变更日志
[ ] 回滚到 v1.0.0 的说明
```

### 20.3 回滚原则

任何失败都应能够回到：

```text
git checkout v1.0.0
```

或继续使用 v1.0.0 Release。Authentic 分支不覆盖旧 Tag，不修改旧制品。协议 v3、ABI v2 等未来版本也应与 v2/v1 并存一段迁移期。

---

## 21. 设计哲学

### 21.1 外部发送意义，终端决定表现

宿主说 SUCCESS，不说 RGB；宿主说 WAIT，不直接冻结线程；宿主说 CRITICAL，不直接偏移像素；宿主说输入模式，不直接控制 Win32 光标。

### 21.2 先有逻辑边界，再有物理边界

Screen、Runtime、Scene、Renderer 先在一个进程里保持职责独立；之后才拆 DLL、Pipe、远程和设备。没有逻辑边界的多进程只会把混乱变成序列化后的混乱。

### 21.3 视觉必须能被关闭和诊断

Clean Profile 的存在很重要。任何字形、布局、颜色错误都应能在较少后处理的画面中检查。日常工具也应允许降低动画和声音。

### 21.4 真实状态优先于电影台词

生产 C79 场景应该随着真实模块、任务和资源系统逐步替换当前本地布尔值。Reference 场景负责电影感，二者不要互相污染。

### 21.5 可展示性也是产品目标

C79CRT 不只是工具，它也是作品。好的展示不是用假动画掩盖空内核，而是让别人看见：命令怎样进入、任务怎样变化、模块怎样加载、错误怎样被捕获、显示器怎样断开和恢复。

### 21.6 学习与成品可以共存

v1.0 是可运行参考实现。学习者可以从 Cell、Screen、Opcode、Runtime 逐层重建并与参考实现对照；Authentic 分支则继续探索视觉和协议。不要因为已有成品就跳过理解，也不要因为要学习就拒绝保留可工作的工程基线。

---

## 22. 最终愿景

最终的 C79CRT 可以像一块功能完备的便携语义显示屏：

- 自带字符显示内核；
- 自带点阵字库与 CRT 介质模拟；
- 自带输入编辑；
- 自带设备能力说明；
- 可通过多种 Transport 接入；
- 能把输入安全回传宿主；
- 能热插拔和重连；
- 能恢复权威快照；
- 能选择实用 Operator Mode 或完整 Demonstration Mode；
- 能服务 C79，也能服务任何遵守协议的程序；
- 能运行在普通 Windows PC、小主机或全屏 Kiosk；
- 视觉效果是设备固件的一部分，而不是由每个宿主随意拼装。

届时理想的数据链路是：

```text
Host capabilities and state
        |
        v
versioned semantic terminal protocol
        |
        v
C79CRT device session
        |
        +--> authoritative Screen snapshot
        +--> timed semantic output
        +--> audio cue timeline
        +--> command input events
        +--> reconnect and recovery
        |
        v
Font + Renderer + CRT Compositor
        |
        v
Win32 / SDL / kiosk presentation
        |
        v
ordinary physical display
```

未来某个独立 C79 项目若选择接入，理想关系是：

```text
C79 Core owns truth, tasks, modules, logs and policy.
C79CRT owns presentation, input experience and display-device lifecycle.
Adapters translate between them.
Neither side reaches through the boundary to mutate the other's internals.
```

这只是外部集成边界，不是本仓库的 C79 Core 实施计划。C79CRT 的后续任务不得以此为理由加入 task、module、resource、policy 或数据库。

---

## 23. 相关文档

- [详细设计与执行方案](docs/implementation-plan-v0.1.md)
- [架构](docs/architecture.md)
- [显示与传输协议](docs/display-protocol.md)
- [DLL ABI](docs/plugin-abi.md)
- [视觉 Profile](docs/visual-profile.md)
- [部署与回滚](docs/deployment.md)
- [Authentic 分支边界报告](docs/EXIDY_AUTHENTIC_SCOPE_REPORT.md)
- [通用 C SDK 与 ABI v2](docs/sdk-integration.md)
- [Terminal Device Protocol v3](docs/terminal-device-protocol-v3.md)
- [教学实验](docs/learning/laboratories.md)
- [性能与帧率](docs/performance.md)
- [2026-07-20 全量审计](docs/evidence/audit-2026-07-20.md)
- [音频归属](assets/audio/ATTRIBUTION.md)
- [Phase 0 构建证据](docs/evidence/phase0-build.md)
- [Phase 1 Screen Model 证据](docs/evidence/phase1-screen-model.md)
- [Phase 2 Core Runtime 证据](docs/evidence/phase2-core-runtime.md)
- [Phase 3–9 Terminal 证据](docs/evidence/phase3-9-terminal.md)
- [Phase 9 重连证据](docs/evidence/phase9-reconnect.md)

---

## 24. 项目状态摘要（供机器读取）

```yaml
project: C79CRT
branch: experiment/exidy-authentic
baseline_tag: v1.0.0
language: C11
primary_platform: Windows 10/11
window_backend: Win32
render_backend: CPU software framebuffer
terminal_geometry:
  columns: 80
  rows: 25
  glyph_width: 8
  glyph_height: 16
  logical_width: 640
  logical_height: 400
profiles:
  - exidy
  - clean
fonts:
  - default
  - exidy-first-pass
boot_scenes:
  default: c79
  available:
    - c79
    - reference
audio:
  default_enabled: false
  implemented_cues:
    - bell-confirm-fallback
  planned_cues:
    - contact
    - checking
    - confirm
    - warning
    - fault
    - crt_sync
transports:
  - in_process_dll_abi_v1
  - named_pipe_v2
named_pipe_business_direction: mostly_host_to_crt
host_demo: c79d
c79_core_implemented: false
full_exidy_emulator_implemented: false
full_hand_drawn_8x16_font_implemented: false
tests_registered: 11
release_status: experimental_branch_not_released
main_modified_by_this_branch: false
```

如果后续提交使这段摘要失真，请同步更新。对机器来说，过期的确定语句比没有文档更危险。

---

## 25. 一句话交接

> 保留 Screen、Opcode Queue、Runtime、Renderer、Compositor、Pipe v2 和 DLL ABI v1 作为已验证基线；视觉节奏优先扩展 Scene，字形优先扩展 Font，颜色与介质优先扩展 Profile，声音通过 Runtime Event 和 App Audio Controller；真实 C79 状态由 Adapter 翻译，双向输入和能力协商另开 Protocol v3；所有演示必须标记 Reference，所有生产状态必须来自事实，所有资源必须可审计，所有改动必须构建、测试、人工验证后再推送隔离分支。

---

## 附录 A：核心术语表

为了避免后续讨论中同一个词被赋予不同含义，以下术语应按本项目语境理解。

**Host（宿主）**：拥有真实业务状态、向终端提交显示意图的程序。当前可以是 Test Shell、DLL 示例宿主、Pipe Send 或 `c79d`；未来主要是 C79 Core。宿主不是 Renderer，也不应该直接持有 Screen 内部指针。

**Terminal Device（终端设备）**：C79CRT 整体。它拥有显示状态、时间轴、输入体验、渲染和窗口生命周期，但不拥有宿主的业务真相。

**Semantic Event（语义事件）**：对“发生了什么”的结构化表达，例如成功、警告、错误、进度或输入请求。语义事件不等于 RGB 像素，也不等于任意可执行命令。

**Display API**：把宿主意图转换为有界 Opcode 的入口。成功返回表示已接收或排队，不保证画面已经立即完成。

**Opcode**：Runtime 可以确定性执行的显示操作。它拥有自己的有界 payload，不能借用调用者的临时内存。

**Runtime**：按时间推进 Opcode 的状态机。它负责何时出现下一个字符、何时结束等待、何时进入输入，不负责 Windows 消息、字体形状或业务诊断。

**Screen**：80×25 Cell 的权威字符显存。Screen 描述“现在终端相信屏幕上是什么”，而日志描述“过去发生过什么”。

**Cell**：一个字符格，包含字符、语义色、属性和渲染辅助状态。Cell 不是像素；8×16 字形把它投影为像素。

**Profile**：受控的视觉配置集合，包括调色板、字体 ID、时间参数、几何和 CRT 参数。Profile 不承载业务逻辑。

**Boot Scene**：启动阶段的叙事与时间编排。Scene 消费结构化报告，产生 Display 操作，不直接操作 Runtime 私有状态、像素、音频设备或 Pipe。

**C79 Scene**：默认生产方向，显示终端本地真实状态。随着 C79 Core 成熟，它应逐步接受来自真实提供者的状态。

**Reference Scene**：明确的参考演示模式，允许复刻可见文案、布局和节奏，但不冒充硬件事实。

**Renderer**：把 Screen 与 Font 转换为干净像素表面。字符位置、前景背景和光标应先在这里正确。

**CRT Compositor**：把干净像素转换为带介质特性的最终帧，负责余辉、扫描线、暗角、噪声和失步，不负责纠正错误字符。

**Platform**：Win32 窗口、输入、计时、呈现和本地音频的薄层。替换 Platform 不应改变 Scene 和 Screen。

**Transport**：让外部宿主与终端交换消息的通道。Named Pipe 是当前 Transport；它不应决定消息的业务语义。

**Snapshot**：宿主在连接或重连时发送的权威显示重建集合。它不是把旧像素截图重新贴回去，而是用当前真实状态重建 Screen。

**ABI**：进程内二进制接口契约，包含调用约定、结构体大小、版本、所有权和生命周期。修改 ABI 比修改普通内部函数风险更高。

**Golden Frame**：已人工确认的确定性渲染基准。Golden 是回归证据，不是设计真理；视觉需求改变时可以更新，但必须先检查差异。

**Cue**：声音或显示介质事件的语义提示。Cue 表达“确认/故障/同步”等意义，具体文件和播放策略属于音频控制器。

**Authentic（还原增强）**：本分支追求的“因果节奏、字形、颜色和介质感更加可信”。它不等于历史考据模拟，也不等于复制游戏资源。

---

## 附录 B：故障定位矩阵

当画面“不对”时，先按症状定位，不要直接全局搜索替换。

| 症状 | 首查 | 次查 | 不应首先做 |
|---|---|---|---|
| 字符内容错误 | Scene/Host/Adapter | Display payload | 调 Compositor |
| `[ OK ]` 出现过早 | Scene 的 wait 顺序 | Runtime delta 测试 | 增加阻塞 Sleep |
| 失败仍显示绿色 | BootReport 映射 | Severity/Runtime | 硬编码红色像素 |
| 字形太细或太粗 | Font 位图 | Profile/辉光 | 改 Screen Cell |
| 字符位置错位 | Scene 坐标/Profile 列 | Renderer 几何 | 调噪声掩盖 |
| 画面拖影过重 | Compositor 衰减 | 帧率/delta | 改字体数据 |
| 全屏变形 | Platform 等比缩放 | Profile 几何 | 修改 Screen 行列 |
| 声音没播放 | `--audio`、资源复制路径 | Win32 回退 | 让 Scene 直接 PlaySound |
| 声音时机错误 | Scene 中 Bell 位置 | Runtime Event | 剪辑 WAV 前置静音蒙混 |
| Pipe 文本不出现 | 握手/消息编码 | App poll/Display queue | 模拟键盘输入 |
| CRT 重启后无状态 | `c79d` 重连/快照 | Pipe server reset | 保存旧像素图 |
| 本地命令不响应 | Runtime Input 模式 | Input editor/Shell | 修改 Pipe 协议 |
| CPU 空闲占用高 | 主循环帧率测量 | Compositor 成本 | 未测量先大重构 |
| Golden 失败 | 查看 actual BMP | 确认需求变化 | 自动覆盖基准 |
| DLL 卸载崩溃 | 实例生命周期 | 线程/回调引用 | 强行 FreeLibrary |

如果一个问题在同一路径连续修补三次仍出现，应暂停写代码，重新画出输入、状态、时间和所有权流向。C79CRT 的价值恰恰在于边界清晰；越过边界的“快速修复”通常会把一个局部问题变成长期系统债务。
