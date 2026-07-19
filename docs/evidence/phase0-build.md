# Phase 0 build evidence

- Date: 2026-07-19
- Platform: Microsoft Windows 10 Pro, version 10.0.19045, 64-bit
- CMake: 3.29.2
- C compiler: `D:/x86_64-8.1.0-release-win32-sjlj-rt_v6-rev0/mingw64/bin/gcc.exe`
- Compiler identity: MinGW-w64 GCC 8.1.0, target `x86_64-w64-mingw32`, Win32 thread model, SJLJ exception/unwinding model
- Executable imports observed: `KERNEL32.dll`, `msvcrt.dll`
- Generator: MinGW Makefiles
- Configuration used for final evidence: Release
- Warning policy: `-Wall -Wextra -Wpedantic -Werror`

## Commands

```powershell
cmake -S . -B build-verify -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DC79CRT_WARNINGS_AS_ERRORS=ON
cmake --build build-verify --parallel
ctest --test-dir build-verify --output-on-failure
.\build-verify\bin\c79-crt.exe
```

## Results

- Clean CMake configure: passed; compiler ABI and C features detected.
- Build: passed; `c79-crt.exe` and `c79crt_c11_contract_test.exe` linked.
- Compiler warnings: none under warnings-as-errors.
- CTest: 1/1 tests passed.
- Scaffold executable: printed the Phase 0 boundary notice and returned exit code 0.

Observed executable output:

```text
C79 CRT Terminal Frontend
Phase 0 scaffold: build and test contract verified.
Screen, Runtime, Win32, and CRT rendering are intentionally not implemented yet.
```

## Toolchain note

The first Debug configure in `build/` had one transient compiler-ABI probe failure, after which CMake's compiler check, the complete build, and CTest all passed. A fresh independent Release configure in `build-verify/` detected the ABI normally and reproduced the successful build/test result. Both generated directories are ignored by Git.

Only this GCC toolchain is verified. The same `PATH` also contains Strawberry Perl's GCC 13.2.0 (`x86_64-ucrt-posix-seh`), which is a different CRT/thread/exception configuration. Object files from the two toolchains must not be linked together. Cross-toolchain DLL/plugin interoperability is allowed only after C79CRT defines and tests a stable C ABI that never transfers CRT-owned objects or frees memory on the opposite side; until then, all components use one toolchain. Each toolchain gets its own fresh build directory. No local absolute compiler path is hard-coded in repository CMake files.

## Scope proof

No Screen Model, opcode queue, Runtime, Win32 window, bitmap font, software renderer, CRT compositor, shell, or C79 adapter was implemented in this milestone.
