# Architecture baseline

Status: Phase 0, no production core implementation exists yet.

## System definition

C79 CRT Terminal Frontend accepts semantic display intent and eventually turns it into a character screen, a clean pixel frame, a CRT-composited frame, and a Windows presentation surface. It is a display component, not the C79 kernel and not a browser application.

```mermaid
flowchart LR
    H[Host / C79 adapter] --> A[Semantic Display API]
    A --> Q[Opcode queue]
    Q --> R[Display Runtime]
    R --> S[Screen Model]
    S --> C[Clean software renderer]
    F[Bitmap font] --> C
    C --> X[CRT compositor]
    X --> P[Win32 platform / DIB]
    P --> W[Windows window]
    P --> I[Input line editor]
    I --> H
```

## Dependency rule

Dependencies point downward only. In particular:

- Screen Model types cannot contain `HWND`, `HDC`, or any other Win32 type.
- The renderer reads terminal state but never creates business or system state.
- The Win32 layer reports input/events but never interprets shell commands.
- Hosts submit semantic operations and never receive a mutable internal Cell pointer.
- CRT profile parameters are owned inside the frontend; hosts select profiles rather than manipulating effects frame by frame.

## Planned ownership

| Owner | Resource | May lend a view to |
|---|---|---|
| Win32 platform | window, DIB, window/input state | presenter and event dispatch |
| Screen Model | Cell storage and cursor state | clean renderer, read-only |
| Opcode queue | queued nodes and copied short-text payloads | Runtime |
| Runtime | current operation and timing state | semantic API queries |
| Clean renderer | clean 32-bit pixel frame | CRT compositor |
| CRT compositor | phosphor history and final frame | Win32 presenter |
| Input editor | current input-line buffer | Host through submitted event |
| Host | submitted source data only | semantic API during the call |

No ownership transfer is implicit. Every future initializer must have a matching destroy function, and partial initialization must unwind in reverse order.

## Lifecycle target

```text
create platform resources
-> create model/runtime/render resources
-> enqueue semantic operations
-> update -> render -> present
-> stop accepting new work
-> destroy in reverse order
```

The first implementation remains single-threaded. Long-running C79 work belongs outside the UI loop.

## Phase boundary

Phase 0 proves only that the repository, C11 compiler contract, strict warnings, executable target, and test target work. `src/main.c` is disposable scaffold code. It is not an architectural shortcut and must not accumulate terminal behavior.
