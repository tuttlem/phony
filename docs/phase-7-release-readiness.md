# Phase 7 release readiness

The project uses three verification lanes: headless unit/property tests, focused
examples, and the interactive lab. The lab is a diagnostic browser with a permanent
scene banner and metrics overlay; it supplements rather than replaces automated tests.

CI covers Linux, macOS, and Windows, caches expensive work, preserves test artefacts,
and runs sanitizers on Linux. Native containers retain a fuzz corpus and libFuzzer
target. The offscreen lab startup command used locally is documented by CI/release
workflows; visual comparisons are tolerant and hardware-dependent as described in
`docs/testing/visual-snapshots.md`.

Public code is organized by responsibility: `lib` runtime, `asset-format` strict
native containers, `tools` conversion/validation, `examples` API references, `lab`
interactive diagnostics, `tests` automation, and `docs/{architecture,testing,release}`
long-lived decisions. See the release packaging recipe and third-party notices before
producing an artefact.
