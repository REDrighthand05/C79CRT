# Frame pacing and performance

C79CRT 保持连续合成，因为磷光历史、扫描线噪声和失步在 Screen 不变时也会变化。应用主循环采用误差累积的 60/75Hz deadline：60Hz 自动交替 16/17ms，75Hz 自动交替 13/14ms；发生超过 250ms 的停顿时丢弃 backlog，不重放大量旧帧。最小化时停止 render/present，保留消息与 Runtime 更新，并以 50ms 低频轮询。

离线基准命令：

```powershell
c79crt-benchmark.exe demonstration
c79crt-benchmark.exe operator
c79crt-benchmark.exe clean
```

2026-07-20 最终审计构建在当前开发机 Release/GCC 的 600 帧结果：

| Profile | 总平均 | 总 p99 | Render 平均 | Compose 平均 | 建议 |
|---|---:|---:|---:|---:|---|
| Demonstration | 4.814ms | 8.859ms | 0.432ms | 4.381ms | 60/75Hz |
| Operator | 3.986ms | 6.497ms | 0.425ms | 3.561ms | 60/75Hz |
| Clean | 1.159ms | 2.725ms | 0.366ms | 0.793ms | 60/75Hz |

测量环境：Intel Core i7-10875H、Windows 10 19045 x64、GCC/MinGW-w64 8.1.0、CMake 3.29.2、Ninja 1.12.0。三组命令分别单独运行；数字包含完整软件字符渲染与 CRT 合成，但不包含窗口 Present、垂直同步等待或音频设备延迟。

结果不是跨机器保证。打包前必须在目标机器复测。合成器优化只改变内部实现：预计算 decay/spread/scanline-vignette、Clean fast path、水平一像素 phosphor halo；没有改变 Display API、Opcode、Screen 或 Platform 接口。

以后若继续优化，顺序固定为：先测量 render/compose → 确认热点 → 保持固定 seed 和 Golden → 做单一改动 → 全测 → 比较图像。不得为了跑分关闭 Demonstration 的核心视觉特征。
