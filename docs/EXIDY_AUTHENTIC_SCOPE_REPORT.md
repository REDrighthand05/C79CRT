# Exidy Authentic Fork — Scope Report

## Decision

This branch starts from the immutable `v1.0.0` tag and is intentionally narrow.

It will improve the **authenticity of diagnostic pacing** without redesigning the
terminal device, changing the published protocol, or beginning C79 Core work.

The branch is named `experiment/exidy-authentic` and is checked out separately
at `D:\5.6codespace\work\c79crt-exidy-authentic`.

## What v1.0 already provides

The existing terminal has the correct foundation for this work:

```
adapter / shell
  -> display API
  -> copied opcode queue
  -> non-blocking runtime
  -> 80 x 25 screen model
  -> software renderer
  -> CRT compositor
  -> Win32 window
```

In particular, `C79CRT_OP_WAIT`, typed text, status operations, and the
non-blocking runtime already exist. A realistic pause must use those operations;
the UI must never call `Sleep()` while a check is in progress.

## Finding: the actual extension point is incomplete

`src/adapter/c79_adapter.c` currently owns the full boot sequence inside
`c79crt_adapter_enqueue_boot()`. It contains direct calls such as:

- write or type a fixed string at a fixed coordinate;
- enqueue a fixed wait;
- immediately enqueue a status result;
- type fixed diagnostic detail lines.

The CRT engine is modular, but the **boot scene is not yet its own module**.
It is therefore possible to change timing in one file today, but every new
diagnostic would require editing that central function. This is the precise
boundary this fork will improve.

## The only three implementation goals

### 1. Add a Boot Scene module

Add a scene-oriented module, provisionally named `boot_scene`, that describes a
diagnostic step as data rather than as an expanding sequence of calls in the
adapter.

Each step will define:

- a stable identifier;
- label and optional detail text;
- logical screen position;
- semantic result (`OK`, `WARN`, `FAIL`, `CRITICAL`);
- title typing interval;
- pre-check, result, and post-result delays;
- an optional audio cue identifier.

The scene runner will translate this data into the *existing* Display API and
opcode queue. It will not render pixels and it will not modify the runtime.

### 2. Make self-check pacing step-based

For a check such as memory, the visible sequence must be:

```
MEMORY CHECK / label appears
        -> deliberate wait while the check is evaluated
        -> optional factual detail appears
        -> brief result pause
        -> [ OK ] or [ FAIL ] appears in the status column
        -> post-result pause before the next subsystem
```

The important rule is causal ordering: a result is enqueued only after its
associated check result is available. The visual delay is not a uniform typing
effect attached to every character.

For v1.1 the checks will remain local terminal facts (screen allocation,
runtime creation, renderer/compositor state, host-link availability, shell
availability). They will not falsely claim to test CPU, physical RAM, disks, or
network hardware.

### 3. Add audio-cue semantics, not copied game audio

The scene can emit an identifier such as `CONTACT`, `CHECKING`, `CONFIRM`, or
`FAULT`. The renderer/application may ignore it when audio is disabled.

This fork will not download, extract, or embed game/video-site audio. A later
audio implementation must use original synthesis, recordings owned by the
user, or clearly licensed assets. Audio timing will come from the same scene
timeline as text and status output.

## File-level change plan

| File | Planned change | Why |
|---|---|---|
| `include/c79crt/boot_scene.h` | New public/internal scene types and runner contract. | Isolates pacing data from the display engine. |
| `src/scenes/boot_scene.c` | New generic runner that submits existing display operations. | Keeps waits and statuses non-blocking. |
| `src/scenes/exidy_boot_scene.c` | New Exidy-style scene data and truthful diagnostic mapping. | Future visual variants add a scene, not adapter branches. |
| `src/adapter/c79_adapter.c` | Reduce to collecting `C79CRTBootReport` and invoking the scene runner. | Removes fixed timing/content from the adapter. |
| `include/c79crt/adapter.h` | Minimal report/scene-facing type update only if needed. | Keeps the existing host adapter boundary explicit. |
| `CMakeLists.txt` | Add new compilation units and tests. | Makes the scene a normal, testable module. |
| `tests/test_boot_scene.c` | New deterministic tests for operation order and result-dependent states. | Prevents a return to smooth, pre-baked output. |
| `tests/golden_scenes.c` | Update only if the visible boot reference intentionally changes. | Verifies the new cadence visually. |
| `docs/visual-profile.md` | Document cadence rules and audio-cue ownership. | Stops future profiles from using arbitrary timing. |

## Explicitly out of scope

The following files/subsystems are frozen unless a discovered defect makes a
minimal compatibility fix unavoidable:

- `src/core/screen.c` — character framebuffer;
- `src/core/opcode_queue.c` — copied queue ownership and bounds;
- `src/core/runtime.c` — non-blocking timing engine;
- `src/render/software_renderer.c` and `src/render/crt_compositor.c`;
- Win32 presentation layer;
- DLL ABI v1 in `include/c79crt/plugin.h`;
- Named Pipe protocol v2 in `include/c79crt/pipe.h`;
- `c79d` host demo and any C79 Core/module/task system;
- actual bidirectional command transport;
- a newly designed 8x16 font;
- arbitrary font/CRT/shader rewrites;
- public release, merge, or changes to `main`.

## Why this is modular enough for the requested work

The v1.0 architecture already contains a stable semantic boundary:

```
Boot scene -> Display API -> Opcode queue -> Runtime -> Screen -> Renderer
```

The scene needs only the first boundary. It can compose `type`, `wait`,
`status_at`, and `bell` without accessing screen cells, renderer buffers, or
Win32 handles. Therefore this fork should require changes to one adapter,
two new scene files, one build list, and focused tests — not a global rewrite.

## Known limitations after this fork

This work makes the **presentation of a local check** more truthful. It does
not turn C79CRT into C79 Core.

It will still lack:

- host-to-terminal command return messages such as `COMMAND_SUBMITTED`;
- device capability negotiation;
- per-user named-pipe ACL and caller identity validation;
- a generic plugin registry for arbitrary C79 modules;
- real resource/task/log providers.

Those belong to a later protocol/core track and must not be smuggled into this
visual-authenticity branch.

## Acceptance criteria

1. `memory`/boot diagnostics visibly exhibit title, work pause, detail, result,
   and post-result pause.
2. All waits are scheduled through the existing runtime; no blocking sleep is
   introduced.
3. Changing or adding a diagnostic is primarily a scene-data change.
4. A failed report produces the corresponding failure state, not a canned OK.
5. Existing unit tests plus new scene tests pass.
6. The existing renderer, pipe protocol, plugin ABI, and screen-model tests
   remain unchanged unless a test reference intentionally covers boot timing.

## Next action after approval

Implement only the Boot Scene extraction and one memory-check sequence first.
Build and test it before adding more checks or any audio backend.
