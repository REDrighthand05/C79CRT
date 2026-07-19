# Phase 1 Screen Model evidence

- Date: 2026-07-19
- Platform: Windows 10 Pro 64-bit
- CMake: 3.29.2
- C compiler: MinGW-w64 GCC 8.1.0 (x86_64-w64-mingw32, Win32, SJLJ)
- Generator: MinGW Makefiles
- Build directory: build-phase1-check
- Warning policy: -Wall -Wextra -Wpedantic -Werror

## Commands

cmake -S . -B build-phase1-check -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -DC79CRT_WARNINGS_AS_ERRORS=ON
cmake --build build-phase1-check --parallel
ctest --test-dir build-phase1-check --output-on-failure
.\build-phase1-check\bin\c79-crt.exe

## Results

- Configure: passed.
- Build: passed; core static library, executable, and two test executables linked.
- Compiler warnings: none under warnings-as-errors.
- CTest: 2/2 tests passed.
- Screen Model test: creation, coordinate bounds, write/read, clear, and zero-width rejection passed.
- Demonstration executable: exit code 0 and SCREEN MODEL [ OK ].

Observed output:

C79 CRT SCREEN MODEL
--------------------
C79 CRT SCREEN MODEL
80 x 25 grid = 2,000 Cell values
SCREEN MODEL [ OK ]
