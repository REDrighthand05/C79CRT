# Architecture

Status: implemented baseline, v1.0.0.

## System definition

C79 CRT Terminal Frontend is a presentation component, not the C79 kernel and not a browser page. It accepts semantic display intent from an in-process DLL host, a standalone test shell, or a versioned named-pipe client. Every entry path converges on the same deterministic core.

```mermaid
flowchart LR
    H[DLL host] --> A[Semantic Display API]
    N[Named Pipe client] --> A
    T[Test shell] --> A
    A --> Q[Copied opcode queue]
    Q --> R[Timed Runtime]
    R --> S[Screen Model]
    S --> C[Clean software renderer]
    F[Original bitmap font] --> C
    C --> X[CRT compositor]
    X --> P[Win32 DIB presenter]
    P --> W[Windows window]
    P --> I[Input line editor]
    I --> T
```

## Stable core and replaceable edges

The stable core owns:

- Cell layout and cursor rules;
- bounded copied opcodes and error results;
- time-driven execution and input-mode state;
- semantic colors and profiles;
- deterministic clean-frame and CRT-frame production.

Replaceable edges are:

- the host that produces semantic events;
- the transport used to deliver those events;
- the selected compile-time visual profile;
- the presenter above the logical pixel surface.

This is the plugin rule: an extension may request documented capabilities, but it does not receive mutable internal pointers or permission to patch the core.

## Dependency and thread rule

Dependencies point downward only. Screen and Runtime contain no Win32 types. The renderer reads Screen state but creates no host state. The Win32 layer collects events and presents pixels but interprets no shell command. ABI users interact through an opaque handle.

Version 1 is intentionally single-threaded:

```text
pump messages -> ingest input/IPC -> update Runtime
-> render clean frame -> compose CRT frame -> present
```

`tick` must be called from the thread that owns the window. Timed typing and waits consume elapsed time; they never use blocking sleeps. The standalone loop uses only a 1 ms scheduler yield between complete ticks.

## Ownership

| Owner | Resource | Borrowed view |
|---|---|---|
| Win32 platform | window, DIB and event queue | app loop |
| Display | Screen, opcode queue and Runtime | renderer through const Screen |
| Opcode queue | copied fixed-size operation payloads | Runtime during pop |
| Clean renderer | clean 32-bit pixel frame | CRT compositor |
| CRT compositor | phosphor history and final frame | presenter |
| Input editor | bounded line buffer | shell on submit |
| Pipe server | connection and decoded message | app for one poll |
| Plugin instance | complete app graph | host through opaque handle |

Every create has a matching destroy. Partial initialization unwinds in reverse order. DLL hosts must destroy all handles before `FreeLibrary`.

## Display-process recovery

`c79d.exe` owns a small truthful host-state snapshot and connects through named-pipe protocol v2. A snapshot transaction begins by resetting the display, sends bounded semantic lines, ends by restoring the prompt, and then keeps the connection open. If the display process disappears, `c79d` detects the broken pipe without terminating; the next display instance receives a new snapshot and reconstructs its screen.

## Geometry boundary

ABI v1 freezes an 80x25 grid with 8x16 glyphs into a 640x400 logical frame. Both shipped profiles preserve that geometry, so a profile switch cannot invalidate the platform DIB. Supporting arbitrary font geometry is a future ABI/profile revision, not an undocumented v1 behavior.

## Truthfulness and visual boundary

Production `[ OK ]`, `[ WARN ]` and `[ FAIL ]` states are derived from real component creation or host events. Synthetic errors exist only in the named test shell. Visual design is independently implemented from reference images; protected text, fonts, video and watermarks are not copied.
