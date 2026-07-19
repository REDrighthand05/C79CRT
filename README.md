# C79 CRT Terminal Frontend

`C79CRT` is a Windows-native semantic CRT terminal frontend written in C11. It is intended to become a reusable low-level display component for C79 and other C programs.

The repository is currently at **Phase 0**. It contains a verified build/test scaffold and frozen design documents. It does **not** yet contain a terminal Screen Model, opcode Runtime, Win32 window, bitmap renderer, or CRT effects. That boundary is intentional: the first core data structures will be written by the project owner as a learning exercise.

## Frozen first-version direction

- Design target: Windows 10/11, C11, and no non-system third-party runtime dependency.
- Win32 window and DIB/GDI presentation in a later phase.
- CPU software rendering at 640x400 logical pixels.
- Configurable character grid, initially 80x25 with 8x16 ASCII glyphs.
- Semantic display API -> opcode queue -> Runtime -> Screen Model.
- Single-threaded Update -> Render -> Present loop for the first version.
- Project-original bitmap glyphs for the first version; no extracted game/font assets.

## Build the Phase 0 scaffold

From PowerShell with CMake, MinGW-w64 GCC, and `mingw32-make` available on `PATH`:

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -DC79CRT_WARNINGS_AS_ERRORS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
.\build\bin\c79-crt.exe
```

The executable only identifies the scaffold. It is not a simulated terminal and does not fake C79 state.

## Repository map

```text
C79CRT/
├── docs/                 Architecture baseline and learning material
├── src/main.c            Phase 0 console scaffold only
├── tests/                Toolchain and language-contract checks
├── CMakeLists.txt        Strict C11 build and CTest registration
└── README.md
```

The larger directory tree in the implementation plan is a destination, not a request to create empty modules prematurely.

## Next learning milestone

Before Phase 1 code exists, complete `docs/learning/phase1-screen-workbook.md`. The owner should be able to explain how the semantic intent `BEGIN MEMORY BOARD [ OK ]` becomes cells in the Screen Model without involving Win32 or pixels.

## Architecture authority

The canonical baseline is the repository-maintained copy of the supplied v0.1 plan at [`docs/implementation-plan-v0.1.md`](docs/implementation-plan-v0.1.md); Markdown line-break markers and LF formatting are normalized for Git. Any change to a frozen boundary must first be recorded under `docs/adr/`.

The documented command uses whichever MinGW GCC is first on `PATH`. A CMake build directory is bound to that compiler and ABI: use a new build directory when switching GCC distributions, architectures, generators, or runtimes. Phase 0 has been verified only with the exact toolchain recorded in `docs/evidence/phase0-build.md`; Clang and MSVC are not yet verified.
