# 从这里开始：在 CRT 里看懂 C79CRT

这不是一份“先把整个仓库读完”的说明。

如果你现在看见许多 `.c`、`.h`、DLL、Pipe、Renderer 文件而发懵，这是正常的。这个仓库已经比初学 C 时应承担的复杂度大得多；你现在的任务不是理解全部，而是每次只理解一层。

当前顺序固定为：

```text
Screen -> Opcode -> Runtime -> Font -> Render -> CRT -> DLL -> Pipe
```

先不要读 DLL、Pipe v3、Windows 平台层或任何 C79 Core 设想。它们不属于第一轮学习。

## 你需要打开两个窗口

第一个 PowerShell：启动 CRT。

```powershell
cd D:\5.6codespace\work\c79crt-exidy-authentic
.\build-authentic\bin\c79-crt.exe --profile clean --scene c79 --no-pipe-v2
```

第二个 PowerShell：把第一课送进 CRT。

```powershell
cd D:\5.6codespace\work\c79crt-exidy-authentic
.\build-authentic\bin\c79crt-learning-host.exe --lesson screen
```

CRT 中出现的每一行都有来源标签：

| 标签 | 它表示什么 |
|---|---|
| `[ GUIDE ]` | 这一课要理解的一个概念 |
| `[ CODE ]` | 从当前仓库读取的真实源码片段 |
| `[ LAB ]` | 固定实验程序的真实输出 |
| `[ TEST ]` | 当前构建中真实测试程序的输出 |
| `[ NEXT ]` | 只需要回答的下一个小问题 |
| `[ ERROR ]` | 源码、实验、测试或连接发生的真实失败 |

学习宿主不会执行你输入的任意命令，不会改写源码，也不会假装测试通过。它只会播放编译时固定好的课程材料。

## 第一课：Screen

只问四件事：

1. `Screen` 里面存的是什么？
2. `(x, y)` 为什么会变成 `y * width + x`？
3. 谁创建 Cell 数组，谁释放它？
4. 坐标越界时函数怎样拒绝？

看完后，打开：

```text
include/c79crt/screen.h
src/core/screen.c
learning/lab_screen.c
```

不要强迫自己立刻读懂每一行；只对照 CRT 已显示的片段，回答上面的四个问题即可。

## 后续课程

```powershell
.\build-authentic\bin\c79crt-learning-host.exe --lesson opcode
.\build-authentic\bin\c79crt-learning-host.exe --lesson runtime
.\build-authentic\bin\c79crt-learning-host.exe --lesson font
.\build-authentic\bin\c79crt-learning-host.exe --lesson render
.\build-authentic\bin\c79crt-learning-host.exe --lesson crt
.\build-authentic\bin\c79crt-learning-host.exe --lesson dll
.\build-authentic\bin\c79crt-learning-host.exe --lesson pipe
```

每次只播放一课。前一课不能用自己的话解释时，不进入下一课。

## 没有打开 CRT 时的验证

以下命令把相同的真实材料打印到 PowerShell，不连接 Pipe：

```powershell
.\build-authentic\bin\c79crt-learning-host.exe --verify-local --lesson screen
```

## 现在不做什么

- 不设计 C79 Core；
- 不改插件 ABI；
- 不接入 Codex 自动控制；
- 不读完整 Pipe 协议；
- 不尝试“一晚上看懂整个仓库”。

第七、八课才会进入 DLL 生命周期和 Pipe v3。到那时它们不再是陌生名词，而是建立在你已经看见的 Screen、Opcode、Runtime 和渲染链之上。
