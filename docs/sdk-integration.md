# Generic C device SDK and ABI v2

## 设计目标

接入方只看 opaque `C79CRTDevice *`、版本化配置和语义提交函数。它不取得 Screen、Runtime、Renderer、Win32 handle 或音频内部指针。C79CRT 分配的对象由 C79CRT 销毁；调用者拥有传入字符串，函数返回后终端已完成有界拷贝。

## 最小 C 接入

```c
C79CRTDeviceConfig config = {0};
C79CRTDevice *device = NULL;
config.struct_size = sizeof(config);
config.api_version = C79CRT_DEVICE_API_VERSION;
config.profile_id = "operator";
config.target_fps = 60;
config.audio_volume = 70;
config.flags = C79CRT_DEVICE_FLAG_FORWARD_INPUT;
config.boot_scene_id = C79CRT_BOOT_SCENE_C79;

if (c79crt_device_create(&config, &device) != C79CRT_STATUS_OK) {
    return 1;
}
while (c79crt_device_is_running(device)) {
    C79CRTInputEvent event = {0};
    int has_event = 0;
    c79crt_device_tick(device);
    c79crt_device_poll_input_event(device, &event, &has_event);
    if (has_event && event.type == C79CRT_INPUT_EVENT_COMMAND_SUBMITTED) {
        /* Interpret it in the host. C79CRT does not execute host commands. */
    }
}
c79crt_device_destroy(device);
```

结构化函数：`submit_text`、`submit_status`、`submit_progress`、`submit_alert`、`request_prompt`、`poll_input_event`、`reset_snapshot`、`query_capabilities`。Prompt 是显式语义；STATUS/PROGRESS/ALERT 不会暗中追加 Prompt。

## 使用安装包编译 Pipe 客户端

安装后的 `c79crt.dll` 同时导出 Device API、Pipe v2 client 与 Pipe v3 client；`include/c79crt/` 中的头文件不会指向未随包提供的私有实现。以 MinGW 为例：

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror `
  -I .\include .\examples\v3_demo_host.c `
  -L .\lib -lc79crt -o .\v3-demo-host.exe
```

运行时把 `v3-demo-host.exe` 放在 `bin/c79crt.dll` 同目录，或将 `bin/` 加入进程 DLL 搜索路径。普通 `c79crt_pipe_v3_client_destroy()` 只断开连接；只有宿主显式发送 v3 `CLOSE` 才请求终端退出。Pipe v2 的旧关闭语义为了兼容 v1 保持不变，新接入优先使用 v3。

## DLL ABI

ABI v1 保留原始函数表和行为。ABI v2 以完整 v1 表为二进制前缀，并追加 create_v2、结构化输出、输入事件、快照和能力查询。宿主必须先请求具体 ABI，再检查 `struct_size`；不得把 v1 指针强行当作 v2。

热替换顺序固定：停止新提交 → 处理或丢弃待决输入 → destroy 每个实例 → 确认没有回调 → FreeLibrary → 验证并加载新 DLL。运行中的 handle 绝不能跨 DLL 卸载存活。

## 错误与线程边界

当前 API 返回 `C79CRTStatus`，错误参数、版本不匹配、队列满和平台失败均可区分。第一版 API 不承诺任意线程并发调用；宿主应在拥有窗口 tick 的同一线程提交与轮询。需要跨线程时，由宿主用自己的队列汇总到终端线程。

## C79 边界

SDK 没有 module、task、resource、permission、database 或 C79 command 类型。未来 C79 Core 只能把自己的事实翻译成通用 TEXT/STATUS/PROGRESS/ALERT/PROMPT；反向输入也只是字符串和 request ID，业务解释永远留在宿主。
