# ADR 0001: Freeze the Phase 0 boundary

- Status: Accepted
- Date: 2026-07-19

## Context

The implementation plan explicitly separates project scaffolding from the educational implementation of the Screen Model and Runtime. Creating every future module now would hide the most important C learning work and produce interfaces without evidence.

## Decision

Phase 0 contains only:

- an independent Git history and milestone branch;
- a C11 CMake project with strict warnings;
- a disposable console executable proving the build path;
- a CTest target proving the C11/environment contract;
- architecture, protocol, visual, and learning documentation.

The first product window will target 1280x800 so a 640x400 logical frame can scale exactly by two. The first validation compiler is MinGW-w64 GCC. No third-party runtime library is introduced.

The project owner will design and type the Phase 1 Cell and Screen structures. Codex may explain, review, and provide unrelated small examples, but will not silently fill in the production implementation.

## Consequences

- Phase 0 produces no CRT UI and makes that limitation visible.
- `src/main.c` must stay trivial and be replaced when the first real vertical slice needs an application entry point.
- Future changes to platform, ownership, protocol, or teaching boundaries require a new ADR.
- Rollback is possible at the Phase 0 Git commit/tag without touching future core work.
