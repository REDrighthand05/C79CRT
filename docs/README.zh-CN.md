<div align="center">
  <h1>C79CRT</h1>
  <p><strong>一套真正像机器一样运行，而不是只像文本框一样显示的原生 C11 CRT 终端。</strong></p>
  <p>独立 Win32 程序 · 可挂载 DLL 插件 · 可断线重连的外部宿主</p>
  <p><a href="../README.md">English</a> · <strong>简体中文</strong></p>
</div>

![C79CRT 启动画面](evidence/c79crt-preview.png)

## 项目是什么

C79CRT 是一套使用严格 C11 编写的 Windows 原生终端前端。宿主只需要告诉它“发生了什么”——例如核心初始化、模块加载、任务进度、警告、失败或外部消息——C79CRT 会通过有界操作码队列和时间状态机，把这些语义事件组织成一台具有老式 BIOS/CRT 质感的可交互终端。

它不是浏览器皮肤、预录视频，也不是贴在窗口上的截图。独立 EXE、DLL 插件和可重连的 `c79d` 宿主共同使用同一条真实渲染链：

```text
语义事件 -> 复制后的操作码 -> 时间驱动 Runtime -> Screen 字符格
         -> 位图字体渲染 -> CRT 合成 -> Win32 DIB 窗口
```

冷白荧光、低饱和绿色状态字、粗重 8x16 字形、扫描线、余辉、噪点、暗角和短暂信号失步都由程序实时生成，同时保持文字可读、结果可重复、模块边界清楚。

> [!IMPORTANT]
> C79CRT 是独立实现。仓库没有嵌入从游戏中提取的字体、对白、视频、水印或其他受保护素材。项目学习的是老式 CRT 设备的视觉语言和物理反馈，而不是重新分发原作品资产。

## 为什么值得做成一个完整系统

很多所谓 CRT 页面只是“字体 + 扫描线滤镜”。C79CRT 把显示设备当作一个真正的系统组件：它有数据所有权、时间推进、故障边界、插件 ABI、进程间协议和恢复流程。

| 原则 | 实际含义 |
|---|---|
| 语义输入 | 宿主只报告发生了什么，不能直接操控像素、噪点或扫描线。 |
| 稳定核心 | Screen、操作码、Runtime、Renderer 与 CRT 状态都有明确生命周期。 |
| 天生可挂载 | 同一实现可作为独立程序、C ABI DLL 或命名管道显示进程运行。 |
| 显示可恢复 | CRT 窗口关闭后 `c79d` 仍然存活；新窗口启动后会收到完整状态快照。 |
| 输出可验证 | 固定随机种子和 6 张 Golden Images 让视觉变化可以自动审查。 |
| 状态诚实 | 正式 `[ OK ]`、`[ WARN ]`、`[ FAIL ]` 来自真实初始化或宿主事件；模拟故障会明确标为测试夹具。 |

## 核心特性

- 严格 C11；已在 `-Wall -Wextra -Wpedantic -Werror` 下通过。
- 原生 Win32 窗口、消息循环与 32 位 DIB 呈现。
- 80x25 字符格、原创 8x16 位图字形、640x400 逻辑帧缓冲。
- 逐字输出和等待完全基于真实经过时间，不使用阻塞动画 Sleep。
- CPU CRT 合成器：余辉、拖影、辉光、扫描线、确定性噪点、暗角和克制的水平失步。
- ASCII 输入编辑器：Backspace、Enter、Esc、`F5` 重启、`F11` 全屏。
- 稳定 **Plugin ABI v1**：不透明句柄和明确的创建/更新/关闭/销毁生命周期。
- **Named Pipe Protocol v2**：版本握手、长度检查、内联文本与快照事务。
- `c79d.exe`：显示进程关闭后自动等待重连，并向新窗口重放状态快照。
- `exidy` 与 `clean` 两种视觉 profile。
- 运行时不依赖 SDL、Electron、浏览器、字体库、图像库或 JSON 库。

## v1.0.0 发行内容

| 文件 | 用途 |
|---|---|
| `c79-crt.exe` | 独立交互终端和命名管道服务端。 |
| `c79crt-plugin.dll` | 使用 Plugin ABI v1 挂载的进程内终端。 |
| `c79crt-plugin-host.exe` | 最小 DLL 动态加载参考宿主。 |
| `c79d.exe` | 带重连和状态恢复能力的长驻宿主。 |
| `c79crt-pipe-send.exe` | 单次语义消息客户端。 |
| `c79crt-snapshot.exe` | 完整 CRT 确定性截图生成器。 |
| `c79crt-golden.exe` | 6 个无 CRT 特效 Golden 场景生成器。 |
| `include/c79crt/` | 可供其他语言 FFI 或 C/C++ 宿主使用的公开头文件。 |
| `plugin/c79crt.plugin.json` | 插件身份、能力、ABI 和生命周期清单。 |

## 立即运行

1. 下载 [`C79CRT-1.0.0-win64.zip`](https://github.com/REDrighthand05/C79CRT/releases/download/v1.0.0/C79CRT-1.0.0-win64.zip)。
2. 解压。
3. 在 PowerShell 中运行：

```powershell
cd .\C79CRT-1.0.0-win64\bin
.\c79-crt.exe
```

发行 ZIP 的 SHA-256：

```text
82A8142ECA67FEC9D7FBDA21743D87ADAC421182A36CDED7D72A0C728238E7A4
```

[完整校验文件](https://github.com/REDrighthand05/C79CRT/releases/download/v1.0.0/SHA256SUMS-1.0.0.txt)与 ZIP 一同发布。

## 从源码构建

已验证环境：

- Windows 10/11 x86-64；
- CMake 3.20 或更高；
- MinGW-w64 GCC 与 `mingw32-make`；
- v1.0.0 主验证工具链为 MinGW-w64 GCC 8.1.0。

```powershell
cmake -S . -B build-release -G "MinGW Makefiles" `
  -DCMAKE_BUILD_TYPE=Release `
  -DC79CRT_WARNINGS_AS_ERRORS=ON

cmake --build build-release --parallel
ctest --test-dir build-release --output-on-failure
```

运行：

```powershell
.\build-release\bin\c79-crt.exe
```

安装并生成版本化 ZIP：

```powershell
cmake --install build-release --prefix .\dist\C79CRT-1.0.0
cmake --build build-release --target package
```

更换编译器、生成器、架构或运行库 ABI 时，请使用新的构建目录。

## 独立终端操作

启动参数：

| 参数 | 作用 |
|---|---|
| `--clean` | 使用低特效诊断 profile。 |
| `--host` | 启动自检时报告外部宿主已连接。 |
| `--audio` | 显式启用 Windows 提示音；默认关闭。 |
| `--no-pipe` | 禁用默认的 `\\.\pipe\c79crt-v2` 服务端。 |

交互命令：

| 输入 | 作用 |
|---|---|
| `F5` / `F11` | 重播启动流程 / 切换全屏。 |
| `Esc` | 清除当前输入行。 |
| `help` | 显示终端内命令帮助。 |
| `clear` | 清空 Screen 字符模型。 |
| `status` | 查看 Runtime、队列和输入状态。 |
| `memory` | 查看字符格几何与模型内存占用。 |
| `profile` | 在 `exidy` 与 `clean` 之间切换。 |
| `warn` / `fail` | 运行有明确标识的视觉测试故障。 |
| `reboot` / `exit` | 重启或退出终端。 |

测试 Shell 只执行内部注册命令，不会把输入交给 `system()` 或系统命令行。

## 三种接入方式

### 1. DLL 插件

公开接口位于 [`include/c79crt/plugin.h`](../include/c79crt/plugin.h)。宿主需要：

```text
LoadLibrary
-> GetProcAddress(c79crt_plugin_get_api)
-> 请求并验证 ABI v1
-> 创建不透明实例
-> 在窗口所属线程反复 tick
-> 提交语义消息
-> destroy
-> FreeLibrary
```

运行参考宿主：

```powershell
.\build-release\bin\c79crt-plugin-host.exe `
  .\build-release\bin\c79crt-plugin.dll
```

源码示例见 [`examples/plugin_host.c`](../examples/plugin_host.c)，所有权与安全热替换流程见 [`plugin-abi.md`](plugin-abi.md)。

### 2. 单次命名管道事件

先启动 `c79-crt.exe`，再执行：

```powershell
.\build-release\bin\c79crt-pipe-send.exe `
  "EXTERNAL TASK COMPLETE [ OK ]"
```

```text
connect -> HELLO -> ACK -> TEXT -> CLOSE
```

协议使用显式小端序，不在字节流中传递任何进程内指针。

### 3. 可重连 `c79d` 宿主

```powershell
# 终端 1
.\build-release\bin\c79-crt.exe --host

# 终端 2
.\build-release\bin\c79d.exe
```

```text
HELLO -> ACK
      -> SNAPSHOT_BEGIN
      -> TEXT ...
      -> SNAPSHOT_END
      -> 监控连接
      -> 显示进程重启后重连并重新发送快照
```

`Ctrl+C` 停止宿主；`--once` 只发送一次；`--run-for-ms N` 可供自动化测试限制运行时间。

## 架构

```mermaid
flowchart LR
    Host[DLL 宿主] --> API[语义 Display API]
    Daemon[c79d / 管道客户端] --> Pipe[Named Pipe v2]
    Pipe --> API
    Shell[诊断 Shell] --> API
    API --> Queue[复制负载的操作码队列]
    Queue --> Runtime[时间驱动 Runtime]
    Runtime --> Screen[80x25 Screen Cells]
    Font[原创 8x16 字体] --> Renderer[软件渲染器]
    Screen --> Renderer
    Renderer --> CRT[CRT 合成器]
    CRT --> DIB[Win32 DIB 呈现]
    DIB --> Window[原生窗口]
```

终端实例内部第一版保持单线程：

```text
处理消息 -> 接收输入/IPC -> 更新 Runtime
-> 渲染干净帧 -> 合成 CRT 帧 -> 呈现
```

这种设计让所有权、调用顺序和错误传播更容易理解，也避免动画逻辑冻结窗口消息循环。

## 验证结果

`v1.0.0` 已完成以下发行验收：

| 验收项 | 结果 |
|---|---|
| 全新 Release 目录严格编译 | 通过 |
| CTest | **9/9 通过** |
| 无特效 Golden Images | **6/6 一致** |
| 发行包 CRT 帧与仓库视觉证据 | SHA-256 一致 |
| 独立窗口与外部管道消息 | 通过，退出码 0 |
| `c79d` 关闭/重启/重连 | 通过，共 2 个快照会话 |
| DLL 挂载与干净卸载 | 通过，退出码 0 |
| PE 依赖检查 | 只依赖 Windows 系统 DLL |
| GitHub 下载包与本地测试包 | SHA-256 一致 |

证据位于 [`docs/evidence/`](evidence/)，其中包括 [Phase 9 重连记录](evidence/phase9-reconnect.md)。

## 进一步文档

- [架构与所有权](architecture.md)
- [Display 与 Named Pipe 协议](display-protocol.md)
- [Plugin ABI v1 与安全热替换](plugin-abi.md)
- [视觉 profile 规格](visual-profile.md)
- [构建、打包、Hotfix 与回滚](deployment.md)
- [完整实施计划](implementation-plan-v0.1.md)

## 当前边界

- 正式发行包只验证 Windows 10/11 x86-64。
- 内置位图字体覆盖当前 ASCII 终端字符集。
- ABI v1 的视觉 profile 为编译期定义。
- 每个实例同时接受一个命名管道客户端。
- 当前使用 CPU 合成，没有 GPU 后端。
- 音频默认关闭，必须显式启用。

## 后续候选方向

原实施计划 Phase 0–9 已完成。以下只是 Phase 10 候选方向，并非未兑现承诺：

- 更多原创时代风格 profile；
- 通过新版本 profile/ABI 支持其他字符格尺寸；
- 保留软件后端的前提下增加可选 OpenGL 合成器；
- 命令历史和更完整的输入编辑；
- 只读远程终端；
- 使用同一语义 API 的真实模拟器或更大规模 C79 宿主。

## 参与开发

欢迎提交问题、实验和边界清晰的 Pull Request：

1. 保持严格 C11 和显式所有权；
2. 不让 Screen/Runtime 依赖 Win32 呈现细节；
3. 传递语义意图，不向宿主暴露像素级特效控制；
4. 公共契约变更必须补充测试；
5. 尽可能保持确定性渲染；
6. 修改 ABI、协议或部署边界前，先写清兼容性和回滚方式。

## 许可证状态

项目目前尚未声明开源许可证。在正式添加许可证以前，默认版权规则仍然适用；可以阅读和讨论源码，但不自动授予重新分发或复用权利。

## 致谢

C79CRT 由 [REDrighthand05](https://github.com/REDrighthand05) 创建和维护。视觉方向来自二十世纪七十年代末至八十年代初计算机终端、BIOS 显示、模拟视频和虚构设施控制界面的物理质感；所有代码、字形、文案与效果均在本项目中独立实现。

<div align="center">
  <strong>构建机器，守住边界，让屏幕自己讲故事。</strong>
</div>
