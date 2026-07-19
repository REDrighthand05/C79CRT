# Display and transport protocols

Status: implemented. Opcode version 1; named-pipe protocol version 2.

## Semantic path

The host says what happened; the frontend decides how to stage it visually.

```text
semantic call
-> validate and copy bounded payload
-> enqueue serializable opcode
-> consume elapsed time in Runtime
-> mutate Screen Cells
-> render and compose pixels
```

The public semantic calls are in `include/c79crt/display.h`. They cover clear, cursor, style, immediate text, timed text, newline, wait, status, bell and input-mode transitions.

## Opcode v1

`C79CRTOpcode` uses fixed-width fields and an inline text buffer. No opcode owns a borrowed pointer. Version 1 limits each text payload to 240 bytes and the queue to 256 operations. Longer semantic writes are split by the Display layer; queue overflow and unsupported operations are explicit errors.

Runtime states are idle, executing, typing, waiting, input and error. `update(delta_ms, now_ms)` advances work without blocking the Windows message loop.

## Named pipe v2

Default endpoint:

```text
\\.\pipe\c79crt-v2
```

The byte stream uses explicit little-endian encoding with:

```text
magic = 0x43525439
protocol version = 2
message type
semantic color
typing interval
bounded payload length
payload bytes
```

Connection lifecycle:

```text
connect -> HELLO -> ACK
-> TEXT, or SNAPSHOT_BEGIN -> TEXT... -> SNAPSHOT_END
-> CLOSE
```

Invalid magic, version, length or type is rejected. The v2 Windows server is a single-client, nonblocking, message-mode endpoint polled from the app loop. It resets safely after a disconnect or malformed handshake.

`c79d.exe` keeps a handshaken connection open. A broken pipe does not terminate the host; it waits for a new server, performs a new handshake and sends a complete snapshot transaction. `SNAPSHOT_BEGIN` clears queued/display state, and `SNAPSHOT_END` restores one prompt, so replay does not accumulate stale lines.

## In-process DLL path

The plugin ABI is a separate in-process contract. It shares semantic color and text meaning with the pipe protocol, but uses function calls and an opaque instance instead of wire messages. See `docs/plugin-abi.md`.

## Truthfulness rule

Production status labels must come from real initialization or host events. The `warn` and `fail` shell commands are clearly labelled test fixtures and do not pretend to report real hardware state.
