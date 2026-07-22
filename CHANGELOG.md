# Changelog

## 2.0.0-authentic — unreleased experiment

- Added independently drawn printable ASCII Exidy 8×16 font and retained the
  original diagnostic font.
- Added paced, data-driven C79 and Reference scenes plus a display-only
  Reference interaction state machine.
- Added six semantic audio cues with project-original CC0 WAV assets, volume,
  mute and missing-resource degradation.
- Added Operator and Demonstration profiles.
- Added generic opaque C device API and kept DLL ABI v1 while adding ABI v2.
- Kept Pipe v2 and added duplex Terminal Device Protocol v3 with capability
  handshake, structured output, input events, snapshots, reconnect and a
  current-user local ACL.
- Added C, C# and Python examples, diagnostics and eight learning laboratories.
- Added exact 60/75Hz frame pacing, minimized-window throttling, high-DPI
  setup and measured compositor optimizations.
- Expanded tests from the v1 baseline to 28 deterministic contracts,
  including live Python and C# process-to-terminal checks.
- Exported the Pipe v2/v3 client adapters from the installed SDK library and
  added a link-surface regression test for packaged C consumers.
- Separated ordinary Pipe client destruction from the explicit terminal
  `CLOSE` command, added malformed-frame coverage and added side-effect-free
  `--help` handling across diagnostic tools.

This line is not released and does not alter the `v1.0.0` tag.

## 1.0.0

- Initial C11/Win32 semantic CRT terminal, DLL ABI v1, Pipe v2, software
  renderer, CRT compositor, local shell, Golden images and reconnect example.
