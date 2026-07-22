# Terminal Device Protocol v3

Pipe v3 是通用双向语义终端协议，和保留兼容的 Pipe v2 并行存在。默认端点为 `\\.\pipe\c79crt-v3`，拒绝远程客户端，并用当前用户/Owner 与 SYSTEM 的明确 ACL 建立本地边界。

## 帧与方向

每帧有固定 36 字节 little-endian header：magic、版本、消息类型、payload 长度、request ID、flags、颜色、severity、两个数值和文本长度。文本最长 512 字节；解码器在读取 payload 前验证所有长度与枚举。

Host→Terminal：HELLO、HEARTBEAT、TEXT、STATUS、PROGRESS、ALERT、SNAPSHOT_BEGIN/END、PROMPT、REQUEST、RECONNECT、CLOSE。

Terminal→Host：READY、HEARTBEAT、CAPABILITIES、COMMAND_SUBMITTED、INPUT_CANCELLED、RESULT、ERROR、CLOSE。

## 关键安全规则

TEXT 永远是显示数据，即使内容是 `DELETE FILE` 或 `RUN ...` 也不得转换成 COMMAND。COMMAND_SUBMITTED 只能来自终端输入事件，并由宿主决定是否执行。REQUEST/RESULT 使用 request ID 关联，但通用终端本身不实现宿主业务请求；不支持的 REQUEST 返回 ERROR。

## 握手、快照与重连

客户端连接后发送 HELLO。服务端校验 v3 后回 READY 与 CAPABILITIES。宿主恢复画面时发送 SNAPSHOT_BEGIN、若干语义消息、SNAPSHOT_END，再显式发送 PROMPT。断线不会关闭宿主；新连接建立后宿主重新发送完整快照。终端不承诺保存宿主权威状态。

连接生命周期与设备控制是两件事：关闭 Pipe handle、销毁客户端对象或宿主异常退出只表示“连接线被拔掉”，不会关闭 C79CRT 窗口。只有宿主显式发送 `CLOSE`，终端确认并回送 `CLOSE` 后，才会结束显示进程。普通 SDK 清理函数绝不隐式发送 `CLOSE`。

## 示例

- C：`c79crt-v3-demo-host.exe`
- C#：`examples/csharp`
- Python：`examples/python/c79crt_v3.py`
- 只读监视器：`c79crt-protocol-monitor.exe`

三种示例只演示状态、进度、告警、Prompt 和命令回传，不模拟 C79 Core，也不执行 Reference 场景里的网络、端口或文件叙事。
