# C79CRT learning laboratories

这些实验不是第二套 C79CRT。每个 `learning/lab_*.c` 都直接链接正式模块，刻意只暴露一条很窄的数据路径。目标是让读者能逐层预测、运行、观察和调试正式系统，而不是先读完整应用的数千行代码。

第一次进入本仓库时，先读 [START_HERE.md](START_HERE.md)，再回到本文件查每一课的完整边界与实验说明。

统一构建：

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release `
  -DBUILD_TESTING=ON -DC79CRT_BUILD_LEARNING=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

每个实验都遵循同一顺序：目标 → 最小代码 → 预测问题 → 调试方法 → 自动测试 → 与正式实现对照。

## 0. 第一课学习播放宿主

程序：`c79crt-learning-host.exe`；源码：`learning/learning_host.c`。

这个程序不是第二个终端、不是 IDE，也不是命令执行器。它是一个固定、只读的桥：从编译期课程清单中选择 Screen、Opcode、Runtime、Font、Render、CRT、DLL 或 Pipe 课，读取对应的源码片段，启动对应的固定学习程序，再把真实输出通过 Terminal Device Protocol v3 发到已经打开的 `c79-crt.exe`。

启动 CRT 后，从项目根目录运行：

```powershell
.\build\bin\c79-crt.exe
.\build\bin\c79crt-learning-host.exe
```

默认是 `screen`。播放第二课时使用：

```powershell
.\build\bin\c79crt-learning-host.exe --lesson opcode
```

第三课 Runtime：

```powershell
.\build\bin\c79crt-learning-host.exe --lesson runtime
```

第四课 Font：

```powershell
.\build\bin\c79crt-learning-host.exe --lesson font
```

第五课 Render：

```powershell
.\build\bin\c79crt-learning-host.exe --lesson render
```

第六课 CRT：

```powershell
.\build\bin\c79crt-learning-host.exe --lesson crt
```

第七课 DLL：

```powershell
.\build\bin\c79crt-learning-host.exe --lesson dll
```

第八课 Pipe：

```powershell
.\build\bin\c79crt-learning-host.exe --lesson pipe
```

它只会展示带来源标签的内容：`GUIDE`、`CODE`、`LAB`、`TEST` 和 `NEXT`。`--lesson` 只接受 `screen`、`opcode`、`runtime`、`font`、`render`、`crt`、`dll` 或 `pipe`；每一课的 `CODE` 路径、`LAB` 程序和 `TEST` 程序均编译期固定。它没有参数可传入任意命令，也不读取 CRT 输入来启动进程。

不打开 CRT 时，可用本地验证模式检查同一份真实材料：

```powershell
.\build\bin\c79crt-learning-host.exe --verify-local
```

Opcode 的本地验证为：

```powershell
.\build\bin\c79crt-learning-host.exe --verify-local --lesson opcode
```

Runtime 的本地验证为：

```powershell
.\build\bin\c79crt-learning-host.exe --verify-local --lesson runtime
```

Render 与 CRT 的本地验证为：

```powershell
.\build\bin\c79crt-learning-host.exe --verify-local --lesson render
.\build\bin\c79crt-learning-host.exe --verify-local --lesson crt
```

DLL 与 Pipe 的本地验证为：

```powershell
.\build\bin\c79crt-learning-host.exe --verify-local --lesson dll
.\build\bin\c79crt-learning-host.exe --verify-local --lesson pipe
```

该模式不连接 Pipe，仍会读取源码、运行固定实验和测试，并把将要发送的带标签行打印到标准输出。CTest 中的 `c79crt.learning_screen_host` 运行这一模式；其工作目录固定为项目根目录，因而能发现源码路径、实验二进制或测试结果的失效。

边界：学习播放宿主不能写源码、不能运行任意 Shell、不能伪造测试成功、不能读取或设计 C79 Core；以后新增课程时，只能增加新的编译期固定课程项和测试，不能放宽为任意路径或任意命令。

## 1. Cell 与 Screen

程序：`c79crt-lab-screen.exe`；源码：`learning/lab_screen.c`。

目标：理解一个二维字符屏幕为何使用一块连续 Cell 数组，以及字符、语义前景色、背景色、属性、dirty 和更新时间分别属于哪一层。

最小代码只做四件事：创建 12×4 Screen、设置成功色、写两行文字、逐 Cell 读取并输出。运行前先预测第二行起点、光标位置和空白格字符。

常见问题：把 `(x,y)` 错映射成 `x*width+y`；最后一列换行时写出边界；滚动后最后一行没有清空；把 CRT 余辉塞进 Cell。调试时在 `c79crt_screen_write_at` 和 `c79crt_screen_scroll_up` 处观察坐标与 index，运行 `c79crt_screen_test.exe` 检查边界、dirty 和 scroll。

正式对照：`include/c79crt/screen.h`、`src/core/screen.c`。Screen 不知道 Win32、Pipe、场景和扫描线。

## 2. Opcode 的所有权

程序：`c79crt-lab-opcode.exe`；源码：`learning/lab_opcode.c`。

目标：理解“调用结束后文本仍必须有效”。实验从栈上字符串创建 Opcode，推入队列后修改原字符串并清空提交对象，最后弹出的仍是 `OWNED COPY`。

预测问题：若队列只保存 `const char *`，原缓冲区改变或离开作用域后消息会被篡改或悬空。调试时比较源地址、队列计数与弹出对象中的内联 `text[]`。自动测试 `c79crt.opcode_queue` 还覆盖 FIFO、队满、版本和长度拒绝。

正式对照：`include/c79crt/opcode.h`、`src/core/opcode_queue.c`。当前 v1 Opcode 是有界、可复制的值对象，为以后传输编码提供稳定基础。

## 3. 非阻塞 Runtime

程序：`c79crt-lab-runtime.exe`；源码：`learning/lab_runtime.c`。

目标：看见 `TYPE "ABC" → WAIT 50ms → WRITE "D"` 如何由重复的 `update(delta_ms, now_ms)` 推进，而不是 `Sleep(50)` 冻结窗口。

运行前预测每个 10ms tick 后第四个 Cell 何时由空格变成 `D`。若字符过早出现，检查 Runtime 是否错误消费了 WAIT；若窗口未来被阻塞，检查业务代码是否把等待写成了线程睡眠。

自动测试 `c79crt.runtime` 验证 9ms 不出字、10ms 出第一个字、较大 delta 可连续推进、等待结束后才执行下一 Opcode。

正式对照：`include/c79crt/runtime.h`、`src/core/runtime.c`。Runtime 修改 Screen 并产生 cue/critical 等语义事件，但绝不渲染像素。

## 4. 8×16 字体位运算

程序：`c79crt-lab-font.exe A`；源码：`learning/lab_font.c`。

目标：把一个字形理解成 16 个字节，每个字节的八个位对应一行中的八个像素。程序用 `#` 和 `.` 打印 Exidy 字形。

尝试 `A`、`M`、`0`、`[`、`]`、`>` 和 `:`，先预测哪些笔画必须保持连通。若字形左右镜像，通常是位掩码方向错；若上下被压缩，检查 8×8 到 8×16 的行映射；若某个 ASCII 全空，运行 `c79crt.font_and_audio`。

正式对照：`include/c79crt/font.h`、`src/font/exidy_font.c`、`src/font/bitmap_font.c`。新增字体只增加数据和描述，不接触 Screen 或 Scene。

## 5. 软件渲染

程序：`c79crt-lab-render.exe output.bmp`；源码：`learning/lab_render.c`。

目标：把 Cell、语义调色板和 8×16 glyph 转成一张完全干净的 640×400 RGB 帧。该帧没有扫描线、噪声、余辉或暗角，便于判断错误究竟来自字体还是 CRT 后处理。

预测输出尺寸和第一行文字颜色。若字体正确但 BMP 黑屏，检查 profile palette、glyph mask 和 surface stride；若 BMP 正确而窗口错误，问题在 Compositor 或 Platform。

自动测试 `c79crt.render` 和确定性 Golden 覆盖颜色、光标、滚动及关键场景。

正式对照：`src/render/software_renderer.c`。Renderer 只读 Screen，不判断 `[ OK ]` 的真假。

## 6. CRT 余辉与扫描线

程序：`c79crt-lab-crt.exe output.bmp`；源码：`learning/lab_crt.c`。

目标：第一帧画红字，随后清空 Screen 并继续合成八帧，最终 BMP 仍留下衰减的磷光历史。这展示了“Screen 当前为空”和“显示器仍有余辉”可以同时成立。

若余辉永不消失，检查衰减表；若每帧随机图案不同导致 Golden 不稳定，检查随机种子；若空闲 CPU 过高，运行 `c79crt-benchmark.exe demonstration` 分离 render 与 compose 时间。

正式对照：`src/render/crt_compositor.c`。合成器内部拥有 history、attenuation、noise 和 desync；Host 不能直接设置某个像素或扫描线强度。

## 7. DLL ABI 生命周期

程序：`c79crt-lab-dll.exe PATH-TO-c79crt-plugin.dll`；源码：`learning/lab_dll.c`。

目标：加载 DLL、查找唯一入口、分别取得 ABI v1/v2 表、验证函数指针，最后在没有任何实例 handle 时卸载。

关键预测：为什么 v2 的完整 v1 表必须是结构体前缀？为什么热替换前必须停止提交、排空事件、destroy 所有 handle，再 FreeLibrary？若结构大小或版本不符，宿主必须拒绝加载，而不能猜测布局。

自动测试 `c79crt.plugin_abi` 同时检查 v1、v2 和未知版本拒绝。正式对照：`include/c79crt/plugin.h`、`src/plugin/plugin_entry.c`。

## 8. Pipe v3 编解码与重连

程序：`c79crt-lab-pipe.exe`；源码：`learning/lab_pipe.c`。

目标：把一个 `TEXT` 值编码成有长度、版本、request ID 的二进制帧，再解码并验证它仍是 display-only TEXT，绝不会因为内容像命令就变成 COMMAND。

预测 wire 长度为 36 字节 header 加文本长度。若解码器信任未验证长度，会产生越界；若 TEXT 可变成 COMMAND，会越过最重要的安全边界。自动测试 `c79crt.pipe_v3_protocol` 与 `c79crt.pipe_v3_transport` 还覆盖握手、能力、当前用户 ACL、双向 command 和断线状态。

正式对照：`include/c79crt/pipe_v3.h`、`src/core/pipe_v3_protocol.c`、`src/ipc/win32_pipe_v3_client.c`、`src/ipc/win32_pipe_v3_server.c`。

## 学习顺序与停止条件

推荐顺序就是上面的 1→8。每一层都应能回答三件事再继续：它拥有什么内存；它接受什么输入并产生什么输出；它明确不知道什么。任何实验若需要直接访问下一层的私有结构，说明边界正在被破坏，先修设计再增加功能。
