# C79 CRT Terminal Frontend

`C79CRT` is a Windows-native C11 terminal component that turns semantic host events into an Exidy-era BIOS/CRT presentation. It is both a standalone terminal and a mountable DLL plugin; the same Screen, opcode Runtime, software renderer and CRT compositor are used by both forms.

![C79 CRT boot frame](docs/evidence/c79crt-preview.bmp)

The visual target is the weight and composition of a late-1970s/early-1980s computer display: a dark field, heavy bitmap text, cool-white phosphor, green status markers, restrained blur, scanlines, noise, vignette and brief signal desynchronization. All glyphs, wording and effects in this repository are project-original; no game fonts, footage or watermarks are embedded.

## What is implemented

- strict C11, Win32 and CPU software rendering; no third-party runtime;
- 80x25 Cells, 8x16 bitmap glyphs and a 640x400 logical framebuffer;
- semantic Display API -> copied opcode queue -> time-driven Runtime -> Screen;
- deterministic CRT compositor with history, glow, scanlines, noise and vignette;
- Win32 DIB presentation at a 1280x800 default client size with letterboxing;
- command-line editor and clearly labelled diagnostic shell fixtures;
- stable ABI v1 DLL entry point and an independent dynamic-loader example;
- versioned named-pipe protocol for out-of-process host events;
- long-running `c79d.exe` host with reconnect and state-snapshot recovery;
- deterministic snapshot/golden-frame utilities and nine automated tests.

## Build and test

Use a fresh build directory whenever the compiler, architecture or generator changes.

```powershell
cmake -S . -B build-release -G "MinGW Makefiles" `
  -DCMAKE_BUILD_TYPE=Release `
  -DC79CRT_WARNINGS_AS_ERRORS=ON
cmake --build build-release --parallel
ctest --test-dir build-release --output-on-failure
```

The project is verified with MinGW-w64 GCC under `-Wall -Wextra -Wpedantic -Werror`. The produced Windows binaries import only system DLLs.

## Run it

```powershell
.\build-release\bin\c79-crt.exe
```

Options:

- `--clean` selects the low-effect diagnostic profile;
- `--host` reports a connected host in the boot sequence;
- `--audio` explicitly enables the optional Windows bell;
- `--no-pipe` disables the default `\\.\pipe\c79crt-v2` server.

At the prompt, use `help`. `F5` reboots the display and `F11` toggles fullscreen. Audio is disabled by default.

## Mount the DLL plugin

The public contract is [`include/c79crt/plugin.h`](include/c79crt/plugin.h). A host loads `c79crt-plugin.dll`, resolves `c79crt_plugin_get_api`, requests ABI version 1, creates an opaque instance, calls `tick` from one thread, and destroys it before unloading the DLL.

```powershell
.\build-release\bin\c79crt-plugin-host.exe `
  .\build-release\bin\c79crt-plugin.dll
```

The example source is [`examples/plugin_host.c`](examples/plugin_host.c). The ABI and hot-replacement boundary are documented in [`docs/plugin-abi.md`](docs/plugin-abi.md).

## Send an out-of-process event

Start `c79-crt.exe`, then run:

```powershell
.\build-release\bin\c79crt-pipe-send.exe "EXTERNAL TASK COMPLETE [ OK ]"
```

The wire format contains no process-local pointers and requires a versioned `HELLO`/`ACK` handshake. See [`docs/display-protocol.md`](docs/display-protocol.md).

## Run the reconnecting host

Start the terminal, then start the real Phase 9 host:

```powershell
.\build-release\bin\c79d.exe
```

`c79d` sends a bounded semantic state snapshot and keeps the connection open. If the CRT window closes, `c79d` remains alive; when a new CRT process starts, it reconnects and reconstructs the display from a fresh snapshot. `Ctrl+C` stops it. `--once` performs one snapshot, and `--run-for-ms N` gives automation a bounded lifetime.

## Create a deterministic frame

```powershell
.\build-release\bin\c79crt-snapshot.exe preview.bmp
```

This produces a real renderer/compositor output rather than a prerecorded screenshot.

## Install and package

```powershell
cmake --install build-release --prefix .\dist\C79CRT-1.0.0
cmake --build build-release --target package
```

The ZIP contains standalone tools, the mountable DLL, public headers, manifest and operating documentation. Release and rollback rules are in [`docs/deployment.md`](docs/deployment.md).

## Architecture map

```text
Host / Named Pipe / DLL ABI
           |
      Semantic API
           |
  copied opcode queue
           |
    timed Runtime
           |
        Screen
           |
 bitmap renderer -> CRT compositor -> Win32 DIB/window
```

The canonical engineering baseline remains [`docs/implementation-plan-v0.1.md`](docs/implementation-plan-v0.1.md). The current v1.0 implementation completes its Phase 0 through Phase 9 path and adds a stable in-process plugin boundary. Phase 10 items in the original plan remain optional extensions.
