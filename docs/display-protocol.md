# Display protocol concept

Status: conceptual contract for later design; no opcode ABI is implemented in Phase 0.

## Purpose

The external host states *what happened* or *what should be displayed*. The frontend decides how that intent becomes timed character operations and CRT presentation.

```text
semantic intent
-> validated API call
-> copied/owned opcode payload
-> time-driven Runtime execution
-> Screen Model mutation
```

## Candidate semantic intents

- clear and position cursor;
- write normal, success, warning, error, or critical text;
- write text at a controlled character cadence;
- wait without blocking the message loop;
- enter or leave input mode;
- report a real boot, module, task, or resource event.

## Future serializable envelope

A later Named Pipe protocol will need a stable envelope containing:

```text
protocol version
opcode type
flags
payload length
payload bytes
```

The permanent representation cannot contain process-local pointers. Unknown opcodes are errors, queue overflow is reported, and no operation may block the queue forever.

## Text ownership decision for v1

The planned first queue will copy bounded short-text payloads into storage owned by the queue. This avoids dangling pointers and makes later serialization possible. The exact maximum length is deliberately left for the Phase 2 design step.

## Truthfulness rule

Production labels such as `[ OK ]`, `[ FAIL ]`, `ONLINE`, and `RECOVERED` must be derived from real host events. A test shell may synthesize them only when it clearly identifies itself as a test environment.
