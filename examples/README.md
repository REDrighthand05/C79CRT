# C79CRT 接入示例

这些示例只证明“任意宿主怎样连接一台通用 CRT 语义终端”，不包含 C79
Core、任务系统、模块系统或任何真实网络/文件操作。

- `v3_demo_host.c`：正式 C 客户端，展示快照、状态、进度、告警、Prompt
  和命令回传。
- `csharp/`：仅依赖 .NET 8 `NamedPipeClientStream` 的 v3 客户端。
- `python/c79crt_v3.py`：仅依赖 Python 标准库的 v3 客户端。
- `plugin_host.c`：保留的 DLL ABI v1 宿主。
- `pipe_send.c`：保留的 Pipe v2 单次文本发送器。

先启动 `c79-crt.exe`，再运行任一 v3 示例。C79CRT 接收的是结构化语义，
字体、颜色、扫描线、余辉和声音表现仍由终端自身决定。
