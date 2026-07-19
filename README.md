# C79 CRT Terminal Frontend

`C79CRT` is a Windows-native semantic CRT terminal frontend written in C11. It is intended to become a reusable low-level display component for C79 and other C programs.

The repository is currently at **Phase 1**. It contains a verified build/test scaffold plus a small terminal Screen Model. It still does **not** contain an opcode Runtime, Win32 window, bitmap renderer, or CRT effects. That boundary is intentional: the model is being built before presentation details.

## Frozen first-version direction

- Design target: Windows 10/11, C11, and no non-system third-party runtime dependency.
- Win32 window and DIB/GDI presentation in a later phase.
- CPU software rendering at 640x400 logical pixels.
- Configurable character grid, initially 80x25 with 8x16 ASCII glyphs.
- Semantic display API -> opcode queue -> Runtime -> Screen Model.
- Single-threaded Update -> Render -> Present loop for the first version.
- Project-original bitmap glyphs for the first version; no extracted game/font assets.

## Build the Phase 1 screen model

From PowerShell with CMake, MinGW-w64 GCC, and `mingw32-make` available on `PATH`:

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -DC79CRT_WARNINGS_AS_ERRORS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
.\build\bin\c79-crt.exe
```

The executable creates an 80x25 screen, writes a label into Cells, reads it back through the public API, and reports the result. It is not yet a simulated terminal and does not fake C79 state.

## Repository map

```text
C79CRT/
├── docs/                 Architecture baseline and learning material
├── include/c79crt/       Public C11 module contracts
├── src/core/screen.c     Cell storage and Screen Model operations
├── src/main.c            Phase 1 console demonstration
├── tests/                Toolchain, language, and Screen Model checks
├── CMakeLists.txt        Strict C11 build and CTest registration
└── README.md
```

The larger directory tree in the implementation plan is a destination, not a request to create empty modules prematurely.

## Next learning milestone

Extend `docs/learning/phase1-screen-workbook.md` while reading the implementation. The owner should be able to explain how the semantic intent `BEGIN MEMORY BOARD [ OK ]` becomes cells in the Screen Model without involving Win32 or pixels.

## Architecture authority

The canonical baseline is the repository-maintained copy of the supplied v0.1 plan at [`docs/implementation-plan-v0.1.md`](docs/implementation-plan-v0.1.md); Markdown line-break markers and LF formatting are normalized for Git. Any change to a frozen boundary must first be recorded under `docs/adr/`.

The documented command uses whichever MinGW GCC is first on `PATH`. A CMake build directory is bound to that compiler and ABI: use a new build directory when switching GCC distributions, architectures, generators, or runtimes. Phase 0 has been verified only with the exact toolchain recorded in `docs/evidence/phase0-build.md`; Clang and MSVC are not yet verified.
