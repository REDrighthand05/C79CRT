# Phase 1 workbook: Cell and Screen

Read this workbook alongside `include/c79crt/screen.h` and `src/core/screen.c`. Short answers are enough. The goal is to make the memory model yours while the code stays small enough to inspect.

## 1. What does one Cell remember?

For each candidate field, decide whether it belongs in the Screen Model or can be derived elsewhere:

- character code;
- foreground semantic color/index;
- background semantic color/index;
- attribute flags such as bright/blink/inverse;
- dirty flag;
- last-write time or phosphor age.

Question: should phosphor age live in Cell, or should the CRT compositor own all visual history? Explain which choice better preserves the model/renderer boundary.

## 2. How is a coordinate mapped to memory?

Assume `width` columns, `height` rows, zero-based `x` and `y`, and one flat allocation of Cells.

Write the formula for the index and list the checks that must happen before using it. Then test your formula mentally for `(0, 0)`, `(width - 1, 0)`, and `(0, 1)`.

## 3. What happens when the cursor is invalid?

Choose and justify one rule:

- reject the operation and keep the old cursor;
- clamp the cursor into range;
- wrap it;
- enter an error state.

The public API must make the outcome visible through a status code.

## 4. What exactly does newline mean?

Decide separately:

- whether newline sets the column to zero;
- when an ordinary character at the final column wraps;
- what happens after writing at the lower-right Cell;
- whether scrolling moves every row or changes an index/ring offset.

For the first version, prefer the rule you can test and explain most clearly.

## 5. How are colors represented?

The Screen Model should not store arbitrary CRT effect parameters. Decide whether a Cell stores a compact palette index or a semantic enum. Explain how the Exidy profile later maps that value to RGB without adding Win32 to the model.

## 6. Who owns Cell storage?

Describe:

- who allocates the Cell array;
- who frees it;
- whether callers may keep a pointer into it;
- how partial initialization is cleaned up;
- whether Screen is fixed-size or initialized with width/height.

## Milestone trace

Explain this path without mentioning pixels or Win32:

```text
Host intent: report memory-board success
-> Semantic Display API
-> one or more queued operations
-> Runtime consumes operations over time
-> Screen writes "BEGIN MEMORY BOARD [ OK ]" into Cells
```

When you can explain each arrow, the Phase 1 header can be designed.
