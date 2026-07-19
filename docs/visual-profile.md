# Exidy-inspired visual profile v0.1

This profile captures the visual grammar of a late-1970s/1980s CRT terminal without copying game assets or presenting a prerecorded animation as a real terminal.

## Frozen defaults

| Property | Phase 0 decision |
|---|---|
| Character grid | 80 columns x 25 rows; configurable in the model later |
| Glyph cell | 8 x 16 pixels |
| Logical frame | 640 x 400 pixels |
| Default window | 1280 x 800 for exact 2x integer scaling |
| Character set | printable ASCII plus a small controlled set of control characters |
| Font | project-original monochrome bitmap glyphs for v1 |
| Cursor | underline by default |
| Normal text | cool grey-white, exact palette below |
| Success | low-saturation green, exact palette below |
| Warning | restrained amber, exact palette below |
| Error | deep-to-bright red according to severity, exact palette below |
| Audio | excluded from the first version |
| Profile source | compile-time data first; safe-point reload later |

## Clean-frame semantic palette

These values belong to the clean renderer. The CRT compositor may attenuate or spread their energy, but it may not silently change their semantic identity.

| Semantic color | RGB hex | Use |
|---|---:|---|
| `BACKGROUND` | `#060808` | clean-frame near-black background |
| `DEFAULT_TEXT` | `#C8D2CE` | ordinary terminal output |
| `DIM_TEXT` | `#6D7774` | metadata and secondary diagnostics |
| `SUCCESS` | `#4FAE62` | successful real/test-fixture status |
| `WARNING` | `#C19B4A` | recoverable warning |
| `ERROR` | `#B94B4B` | failed operation |
| `CRITICAL` | `#F05A5A` | severe failure plus one short desync event |
| `INPUT` | `#D7E1DD` | user-entered command text |
| `CURSOR` | `#9BC7AE` | underline cursor |

## Composition

The Screen Model remains a complete 80x25 grid with no built-in margins. The Exidy boot template places its title at zero-based Cell coordinate `(10, 2)`. Section headings start at column 10; status-line labels start at column 12. Each status line is emitted as two positioned segments: the label at column 12, then an explicit cursor move to column 48 followed by an eight-Cell status field. `[ OK ]` is left-aligned and padded with two trailing spaces; `[ FAIL ]` fills all eight Cells. Columns 56-79 remain deliberate black field. Blank Screen rows, rather than fractional pixel line spacing, separate major sections.

These coordinates are profile/template layout only. They do not alter Screen dimensions, indexing, wrapping, or scrolling.

## Reference-frame analysis and original decisions

| Observation from the supplied references | C79CRT decision |
|---|---|
| Dense, low-resolution monospaced glyphs | Original 8x16 one-bit glyph set; no TTF rendering |
| Text mass sits high and left | Boot origin `(10, 2)` with body indentation at column 12 |
| Large quiet black field on the right | Eight-Cell status field at columns 48-55; black field starts at 56 |
| Green success and red failure tokens align vertically | Fixed eight-Cell, left-aligned, space-padded status field |
| Output arrives progressively rather than as a static page | Monotonic-time character and section cadence |
| Scanlines, phosphor memory, noise, and faults feel restrained | Separate compositor; faults are event-triggered and short |
| The terminal suggests real machine activity | Production status text must originate from real Host events |

The project does not store the supplied screenshots, extract their fonts, copy game text, or redistribute any referenced asset.

## Original 8x16 glyph storage scheme

Phase 4 will create a project-original glyph table with these frozen rules:

- Coverage: printable ASCII codes 32-126 inclusive (95 glyphs).
- Fallback: ASCII question mark (`?`, code 63).
- Storage: 16 bytes per glyph, one byte for each top-to-bottom scanline.
- Bit order: bit 7 is the leftmost pixel and bit 0 is the rightmost pixel.
- Pixel rule: bit 1 selects the Cell foreground color; bit 0 selects the Cell background color. Every output pixel is written deterministically on every clean-frame render.
- Spacing: scanlines 0 and 15 are blank in every normal glyph; active drawing uses rows 1-14.
- Space (code 32): all 16 bytes are zero.
- Source: glyph bytes will be drawn for this project and reviewed in source form; no font bytes are added during Phase 0.

The renderer first produces a clean, deterministic frame. CRT effects are a separate compositing pass in this order:

```text
clean glyph frame
-> phosphor response/history
-> restrained horizontal spread
-> scanline attenuation
-> deterministic low-level noise
-> event-triggered horizontal desynchronization
-> precomputed vignette
```

Desynchronization is reserved for boot transitions, critical errors, and explicit tests. Continuous shaking or intense flashing is outside the profile.

## Timing draft

These are starting values for later profile tuning, not Runtime code:

| Event | Draft cadence |
|---|---:|
| Normal boot text | 24 ms per character |
| Header text | 16 ms per character |
| Pause after a line | 90 ms |
| Pause between boot sections | 300 ms |
| Status result reveal | 120 ms after label |
| Critical desync | 80-160 ms, one short event |

All timing will be driven by monotonic elapsed time, never by a long blocking `Sleep()`.

## Boot semantics draft

The eventual boot profile may request this sequence, but each result value must come from a test fixture or a real C79 event. Spacing inside the code block is illustrative only: the profile positions status-line labels at column 12 and status fields at column 48 with explicit cursor operations, so source-text spaces are never coordinate authority.

```text
C79 TERMINAL BIOS
VERSION 0.1

System self-check
BEGIN MEMORY BOARD                [ OK ]
BEGIN DISPLAY RUNTIME             [ OK ]
BEGIN HOST LINK                   [ OK ]

Ready to receive.
```

This text is an original project draft, not extracted game copy.

### Failure and recovery test fixture

The test shell may enqueue the following explicitly labelled fixture so the red/error path is testable before a real C79 Host exists:

```text
TEST FIXTURE: HOST LINK RECOVERY
BEGIN HOST LINK                   [ FAIL ]
Carrier unavailable; retry scheduled.
RETRY HOST LINK                   [ OK ]
Recovered. Ready to receive.
```

Both eight-Cell status fields start at column 48. The test shell emits only semantic status operations: failure uses `ERROR`, retry text uses `WARNING`, and recovery uses `SUCCESS`. The Exidy profile reacts internally to the boot failure semantic by triggering one 120 ms horizontal-desynchronization accent; neither the Host nor the fixture controls effect parameters or duration. This fixture never claims to be live C79 state.
