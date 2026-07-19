<div align="center">
  <h1>C79CRT</h1>
  <p><strong>A native C11 CRT terminal that behaves like a machine—not a text box.</strong></p>
  <p>
    Standalone Win32 application · Mountable DLL plugin · Reconnecting out-of-process host
  </p>
  <p>
    <a href="https://github.com/REDrighthand05/C79CRT/releases/tag/v1.0.0"><img alt="Release v1.0.0" src="https://img.shields.io/github/v/release/REDrighthand05/C79CRT?style=for-the-badge&sort=semver"></a>
    <img alt="C11" src="https://img.shields.io/badge/language-C11-00599C?style=for-the-badge&logo=c&logoColor=white">
    <img alt="Windows 10 and 11" src="https://img.shields.io/badge/platform-Windows%2010%20%7C%2011-0078D4?style=for-the-badge&logo=windows&logoColor=white">
    <img alt="Plugin ABI v1" src="https://img.shields.io/badge/plugin%20ABI-v1-4FAE62?style=for-the-badge">
    <img alt="Pipe protocol v2" src="https://img.shields.io/badge/pipe%20protocol-v2-6D7774?style=for-the-badge">
  </p>
  <p>
    <strong>English</strong> · <a href="docs/README.zh-CN.md">简体中文</a>
  </p>
</div>

![C79CRT boot screen](docs/evidence/c79crt-preview.png)

## Overview

C79CRT is a Windows-native terminal frontend written in strict C11. It accepts **semantic events**—boot results, module status, task progress, warnings, failures and host messages—and stages them through a bounded opcode runtime before drawing an independently designed late-1970s/early-1980s CRT presentation.

It is not a browser skin, a prerecorded video or a bitmap pasted into a window. Every visible character is produced by the same live pipeline used by the standalone executable, the DLL plugin and the reconnecting `c79d` host:

```text
semantic event -> copied opcode -> timed Runtime -> Screen Cells
               -> bitmap renderer -> CRT compositor -> Win32 DIB
```

The result is deliberately tactile: heavy 8x16 glyphs, cool-white phosphor, low-saturation green status markers, restrained bloom, scanlines, noise, persistence, vignette and short signal desynchronization—while keeping the text readable and the system deterministic.

> [!IMPORTANT]
> C79CRT is independently implemented. It does not embed extracted game fonts, footage, dialogue, watermarks or other protected assets. The project studies the visual language and physical behavior of period CRT terminals without redistributing source material.

## Why C79CRT?

Most terminal effects begin and end with a font and a scanline overlay. C79CRT treats the display as a real subsystem with ownership, timing, failure boundaries and host protocols.

| Principle | What it means in practice |
|---|---|
| Semantic input | Hosts report *what happened*; they never manipulate scanlines or pixels directly. |
| Stable core | Screen, opcode, Runtime, rendering and CRT state have explicit ownership and lifecycle rules. |
| Mountable by design | The same implementation runs standalone, behind a C ABI DLL, or across a named pipe. |
| Recoverable display | `c79d` survives display shutdown and sends a fresh state snapshot when a new window connects. |
| Deterministic output | Fixed seeds and six clean-frame golden images make rendering changes reviewable. |
| Honest status | Production `[ OK ]`, `[ WARN ]` and `[ FAIL ]` labels come from real initialization or host events; synthetic failures are marked as test fixtures. |

## Highlights

- Strict C11 with `-Wall -Wextra -Wpedantic -Werror` on the verified toolchain.
- Native Win32 window, message pump and 32-bit DIB presentation.
- 80x25 Cell model, project-original 8x16 bitmap glyphs and a 640x400 logical framebuffer.
- Time-driven typing and waits without blocking animation sleeps.
- CPU CRT compositor with phosphor persistence, glow, scanlines, deterministic noise, vignette and controlled desync.
- Interactive ASCII line editor with Backspace, Enter, Escape, `F5` reboot and `F11` fullscreen.
- Stable **Plugin ABI v1** with opaque handles and explicit create/tick/close/destroy lifecycle.
- Versioned **Named Pipe Protocol v2** with validation, handshake, bounded text and snapshot transactions.
- Long-running `c79d.exe` host with automatic reconnect and display-state reconstruction.
- Two visual profiles: `exidy` for the complete CRT treatment and `clean` for low-effect diagnostics.
- No SDL, Electron, browser runtime, font library, image library, JSON runtime or other third-party runtime dependency.

## Deliverables

The [v1.0.0 release](https://github.com/REDrighthand05/C79CRT/releases/tag/v1.0.0) contains:

| Artifact | Purpose |
|---|---|
| `c79-crt.exe` | Standalone interactive CRT terminal and named-pipe server. |
| `c79crt-plugin.dll` | Mountable in-process terminal using Plugin ABI v1. |
| `c79crt-plugin-host.exe` | Minimal dynamic-loading reference host. |
| `c79d.exe` | Persistent out-of-process host with reconnect and snapshot replay. |
| `c79crt-pipe-send.exe` | Small one-shot semantic message client. |
| `c79crt-snapshot.exe` | Deterministic full CRT-frame generator. |
| `c79crt-golden.exe` | Generator for the six clean-frame golden scenes. |
| `include/c79crt/` | Public C headers for embedding and integration. |
| `plugin/c79crt.plugin.json` | Versioned plugin identity, capabilities and lifecycle manifest. |

## Quick start

### Download the verified Windows build

1. Download [`C79CRT-1.0.0-win64.zip`](https://github.com/REDrighthand05/C79CRT/releases/download/v1.0.0/C79CRT-1.0.0-win64.zip).
2. Extract the archive.
3. Run the standalone terminal:

```powershell
cd .\C79CRT-1.0.0-win64\bin
.\c79-crt.exe
```

The release archive SHA-256 is:

```text
82A8142ECA67FEC9D7FBDA21743D87ADAC421182A36CDED7D72A0C728238E7A4
```

The complete checksum file is attached to the [release](https://github.com/REDrighthand05/C79CRT/releases/download/v1.0.0/SHA256SUMS-1.0.0.txt).

### Build from source

Requirements:

- Windows 10 or Windows 11, x86-64;
- CMake 3.20 or newer;
- MinGW-w64 GCC and `mingw32-make` on `PATH`.

The release was verified with MinGW-w64 GCC 8.1.0. Other Windows C11 toolchains may work but are not yet part of the release gate.

```powershell
cmake -S . -B build-release -G "MinGW Makefiles" `
  -DCMAKE_BUILD_TYPE=Release `
  -DC79CRT_WARNINGS_AS_ERRORS=ON

cmake --build build-release --parallel
ctest --test-dir build-release --output-on-failure
```

Run the result:

```powershell
.\build-release\bin\c79-crt.exe
```

Install and create the versioned ZIP:

```powershell
cmake --install build-release --prefix .\dist\C79CRT-1.0.0
cmake --build build-release --target package
```

> [!TIP]
> A CMake build directory is bound to its compiler, generator, architecture and runtime ABI. Create a fresh build directory when any of those changes.

## Standalone controls

### Startup options

| Option | Effect |
|---|---|
| `--clean` | Select the low-effect diagnostic profile. |
| `--host` | Report a connected external host during boot. |
| `--audio` | Explicitly enable the optional Windows bell. Audio is off by default. |
| `--no-pipe` | Disable the default `\\.\pipe\c79crt-v2` server. |

### Keyboard and shell

| Input | Action |
|---|---|
| `F5` | Replay the boot sequence. |
| `F11` | Toggle fullscreen. |
| `Esc` | Clear the current input line. |
| `help` | Show the in-terminal command reference. |
| `clear` | Clear the Screen model. |
| `status` | Show Runtime, queue and input state. |
| `memory` | Show Cell geometry and model memory size. |
| `profile` | Toggle between `exidy` and `clean`. |
| `warn` / `fail` | Run clearly labelled visual test fixtures. |
| `reboot` / `exit` | Restart or close the terminal. |

The shell is an internal command registry. It never forwards user input to `system()` or a general-purpose OS shell.

## Integration modes

### 1. In-process DLL plugin

The public contract lives in [`include/c79crt/plugin.h`](include/c79crt/plugin.h). A host:

1. loads `c79crt-plugin.dll`;
2. resolves `c79crt_plugin_get_api`;
3. requests ABI version 1 and validates `struct_size`;
4. creates an opaque instance;
5. calls `tick` from the window-owning thread;
6. submits copied semantic text when needed;
7. destroys every instance before unloading the DLL.

Run the reference host:

```powershell
.\build-release\bin\c79crt-plugin-host.exe `
  .\build-release\bin\c79crt-plugin.dll
```

The complete host implementation is [`examples/plugin_host.c`](examples/plugin_host.c). ABI ownership and safe replacement rules are documented in [`docs/plugin-abi.md`](docs/plugin-abi.md).

### 2. One-shot named-pipe event

Start `c79-crt.exe`, then send a bounded semantic event:

```powershell
.\build-release\bin\c79crt-pipe-send.exe `
  "EXTERNAL TASK COMPLETE [ OK ]"
```

Protocol v2 uses explicit little-endian serialization and never places process-local pointers on the wire:

```text
connect -> HELLO -> ACK -> TEXT -> CLOSE
```

### 3. Reconnecting `c79d` host

Run the display and host as separate processes:

```powershell
# Terminal 1
.\build-release\bin\c79-crt.exe --host

# Terminal 2
.\build-release\bin\c79d.exe
```

`c79d` sends a complete state transaction and keeps the connection open:

```text
HELLO -> ACK
      -> SNAPSHOT_BEGIN
      -> TEXT ...
      -> SNAPSHOT_END
      -> monitor connection
      -> reconnect and replay after display restart
```

`Ctrl+C` stops the host. `--once` performs a single snapshot; `--run-for-ms N` provides a bounded lifetime for automation.

## Architecture

```mermaid
flowchart LR
    Host[DLL host] --> API[Semantic Display API]
    Daemon[c79d / pipe client] --> Pipe[Named Pipe v2]
    Pipe --> API
    Shell[Diagnostic shell] --> API
    API --> Queue[Copied opcode queue]
    Queue --> Runtime[Time-driven Runtime]
    Runtime --> Screen[80x25 Screen Cells]
    Font[Original 8x16 font] --> Renderer[Software renderer]
    Screen --> Renderer
    Renderer --> CRT[CRT compositor]
    CRT --> DIB[Win32 DIB presenter]
    DIB --> Window[Native window]
```

The first version is intentionally single-threaded inside each terminal instance:

```text
pump messages -> ingest input/IPC -> update Runtime
-> render clean frame -> compose CRT frame -> present
```

This keeps ownership and ordering observable. Timed text and waits advance from elapsed time; they do not freeze the Windows message loop.

## Repository map

```text
C79CRT/
├── include/c79crt/   Public C contracts
├── src/core/         Screen, opcode queue, Runtime and protocols
├── src/render/       Clean software renderer and CRT compositor
├── src/platform/     Win32 window, input events and DIB presentation
├── src/ipc/          Named-pipe server and public client implementation
├── src/plugin/       Stable DLL entry point
├── src/host/         Reconnecting c79d host
├── src/adapter/      Truthful host-event and boot mapping
├── tests/golden/     Six deterministic clean-frame references
├── examples/         DLL host and pipe-client examples
├── docs/             Architecture, ABI, protocol and release evidence
└── CMakeLists.txt    Strict C11 build, tests, install and CPack rules
```

## Verification

The `v1.0.0` package passed the complete release gate:

| Gate | Result |
|---|---|
| Clean MinGW-w64 Release build with warnings as errors | Passed |
| CTest contracts | **9/9 passed** |
| Deterministic clean-frame golden images | **6/6 matched** |
| Packaged CRT frame vs. committed visual evidence | SHA-256 matched |
| Packaged standalone window and pipe event | Passed, exit code 0 |
| `c79d` display close/restart/reconnect | Passed, 2 snapshot sessions |
| Packaged DLL window mount and clean unload | Passed, exit code 0 |
| PE import audit | Windows system DLLs only |
| GitHub release download vs. local package | SHA-256 matched |

The detailed evidence is kept in [`docs/evidence/`](docs/evidence/), including the [Phase 9 reconnect transcript](docs/evidence/phase9-reconnect.md). Release, hotfix and rollback procedures are in [`docs/deployment.md`](docs/deployment.md).

## Documentation

- [Architecture and ownership](docs/architecture.md)
- [Display and Named Pipe protocols](docs/display-protocol.md)
- [Plugin ABI v1 and hot replacement](docs/plugin-abi.md)
- [Visual profile specification](docs/visual-profile.md)
- [Build, package, hotfix and rollback](docs/deployment.md)
- [Canonical implementation plan](docs/implementation-plan-v0.1.md)
- [Simplified Chinese README / 简体中文](docs/README.zh-CN.md)

## Current boundaries

- Published binaries target Windows 10/11 x86-64.
- The bundled bitmap font covers the project's ASCII terminal set.
- Visual profiles are compile-time definitions in ABI v1.
- Each terminal instance accepts one named-pipe client at a time.
- The compositor is CPU-based; there is no GPU backend yet.
- Audio is intentionally optional and disabled unless requested.

## Roadmap

Phase 0 through Phase 9 of the implementation plan are complete. Candidate extensions—not promises—include:

- additional period-inspired visual profiles;
- versioned support for alternative grid geometries;
- an optional OpenGL compositor that preserves the software backend;
- command history and richer input editing;
- a read-only remote terminal transport;
- a real emulator or larger C79 host module using the same semantic API.

## Contributing

Issues, experiments and focused pull requests are welcome. Please keep changes inside the established boundaries:

1. preserve strict C11 and explicit ownership;
2. keep Screen/Runtime independent of Win32 presentation details;
3. send semantic intent rather than pixel-level commands;
4. add or update tests for every contract change;
5. preserve deterministic rendering where possible;
6. document ABI, protocol and rollback impact before changing a public boundary.

## License status

No open-source license has been declared yet. Until one is added, normal copyright restrictions apply. You may inspect and discuss the source, but redistribution or reuse is not automatically granted.

## Acknowledgements

C79CRT is created and maintained by [REDrighthand05](https://github.com/REDrighthand05). Its visual direction is inspired by the physical character of late-1970s and early-1980s computer terminals, BIOS displays, analog video and fictional facility-control interfaces—implemented here with original code, glyphs, wording and effects.

<div align="center">
  <strong>Build the machine. Keep the boundaries. Let the screen tell the story.</strong>
</div>
