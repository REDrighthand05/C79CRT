# Build, package, hotfix and rollback

## Release build

```powershell
cmake -S . -B build-release -G "MinGW Makefiles" `
  -DCMAKE_BUILD_TYPE=Release `
  -DC79CRT_WARNINGS_AS_ERRORS=ON
cmake --build build-release --parallel
ctest --test-dir build-release --output-on-failure
```

Do not reuse a build directory after changing compiler distribution, architecture, generator or runtime ABI.

## Install tree and ZIP

```powershell
cmake --install build-release --prefix .\dist\C79CRT-1.0.0
cmake --build build-release --target package
```

The install tree contains:

```text
bin/       standalone app, DLL, c79d host, examples and render tools
include/   public C headers
plugin/    versioned manifest
docs/      architecture, protocol, ABI, evidence and operations
README.md
```

## Required release gates

1. Configure with strict warnings and build from an empty Release directory.
2. Run all nine CTest contracts, including six clean-frame golden images.
3. Inspect PE imports; only Windows system DLLs are allowed.
4. Generate a deterministic BMP and compare it to `docs/evidence/c79crt-preview.bmp`.
5. Launch the packaged standalone app and send a packaged pipe event.
6. Restart the display while packaged `c79d` stays alive; require two snapshots.
7. Mount the packaged DLL through the example host and verify the ABI.
8. Record SHA-256 hashes for the ZIP and plugin DLL.
9. Commit and push the exact source, create an annotated version tag, then attach the immutable ZIP to the GitHub release.

## Hotfix

Every hotfix is a new version; deployed binaries are never overwritten without a recoverable predecessor.

```text
branch from the affected tag
-> implement one bounded fix
-> run all release gates
-> increment patch version
-> publish a new ZIP and tag
-> replace through the documented plugin lifecycle
```

## Rollback

Keep the previous ZIP and extracted directory. Stop new submissions, close and destroy the active instance, unload it, then load the previous version and resume. The named-pipe protocol remains versioned; a client that cannot complete `HELLO`/`ACK` must stop rather than guess compatibility.

No rollback step deletes user data because v1.0 stores no persistent user data.

## Known boundaries

- Windows 10/11 x86-64 only for the published package;
- ASCII bitmap font only;
- compile-time visual profiles in v1;
- one window and one pipe client per instance;
- audio disabled unless explicitly requested;
- CPU compositor, no GPU shader backend.
