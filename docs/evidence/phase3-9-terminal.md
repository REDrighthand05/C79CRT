# Phase 3-9 terminal evidence

Date: 2026-07-19

## Implemented path

```text
Win32 window + DIB
-> project-original 8x16 bitmap font
-> deterministic clean renderer
-> CPU CRT compositor
-> input editor and diagnostic shell
-> truthful boot adapter
-> versioned named pipe and reconnecting c79d host
-> stable DLL plugin ABI v1
```

The current deterministic renderer output is `c79crt-preview.bmp` in this directory. It is generated from the same Display, Runtime, renderer and compositor used by the executable; it is not a pasted reference image.

## Verification

- strict MinGW-w64 C11 build with warnings as errors: passed;
- CTest: 9/9 passed, including input/profile and six golden frames;
- standalone Win32 process launch and window discovery: passed;
- DLL `LoadLibrary`/ABI/create/tick smoke: passed;
- named-pipe `HELLO`/`ACK`/`TEXT`/`CLOSE` smoke: passed;
- display close/restart with two `c79d` snapshot sessions: passed;
- deterministic BMP render inspection: passed;
- PE import audit: only `KERNEL32`, `USER32`, `GDI32`, and Windows `msvcrt`.

The Windows UI capture helper could locate the live window but its screenshot API failed with `SetIsBorderRequired` / `0x80004002` on this machine. Visual evidence therefore uses the renderer's lossless BMP output. The live GUI launch itself was separately verified.
