# Plugin ABI v1

## Purpose

`c79crt-plugin.dll` lets a non-C application mount the terminal without rewriting its UI, timing, rendering or Win32 layers in C. Any language that can load a Windows DLL and call a C ABI can host it: C++, Rust, C#, Python FFI, Go, Zig and others.

## Discovery

The DLL exports one symbol:

```c
const C79CRTPluginApi *c79crt_plugin_get_api(uint32_t requested_abi_version);
```

The host requests `C79CRT_PLUGIN_ABI_VERSION`. Unsupported versions return `NULL`. Returned metadata and function pointers remain owned by the DLL.

## Lifecycle

```text
LoadLibrary
-> GetProcAddress(c79crt_plugin_get_api)
-> request and validate ABI v1
-> create opaque instance
-> tick repeatedly on the window thread
-> submit semantic events when needed
-> request_close / observe is_running
-> destroy instance
-> FreeLibrary
```

The host owns only its `C79CRTPluginHandle` value. It never frees internal pointers. `destroy` is mandatory before unload.

## Configuration and capabilities

`C79CRTPluginConfig` is size- and version-tagged. Flags select truthful host-connected reporting, explicit audio and the named-pipe server. `profile_id` accepts `exidy` or `clean`; unknown values select the default Exidy-inspired profile.

`submit_text` copies its string into bounded semantic operations before returning. The caller may release its source buffer immediately.

## Hot replacement

ABI v1 does not patch a live core or unload code while it is executing. Safe replacement is:

```text
stop new host submissions
-> drain/close instance
-> destroy
-> unload old DLL
-> verify new manifest and ABI
-> load and create new DLL
-> resume submissions
```

If the new DLL fails discovery, ABI validation or creation, the host reloads the retained previous DLL. This is reversible replacement, not unsafe in-memory code injection.

## Manifest

`plugin/c79crt.plugin.json` declares identity, version, entry path, ABI, capabilities and lifecycle. A package manager may verify it before loading the binary, but the runtime still validates the exported ABI directly.
