# Quality lanes and repository layout

Phony keeps three independent verification lanes:

1. `tests/unit` contains deterministic, headless API and property checks.
2. `examples` contains short public-API references.
3. `lab` is the interactive integration browser and regression showcase.

Reusable runtime code lives under `lib/`: implementation is separated into
`app`, `assets`, `graphics`, `scene`, `ui`, and `legacy`; modern public headers use
the corresponding `phony/` group. `phony/fwk` is a deliberately thin compatibility
forwarding layer, while legacy compatibility helpers remain in `util`. Native
asset-container code is isolated in `asset-format`. Tools, tests, examples, and lab
must never become library dependencies.

The lab's persistent overlay reports frame timing, draw/batch counts, texture memory,
asset failures, state count, and input focus. Its scene banner records the integrated
diagnostic areas so additions remain discoverable.

Public APIs document ownership through RAII/move-only resource types; CPU assets can
be prepared on workers and GPU objects stay render-thread owned. Coordinates use
right-handed 3D (negative Z forward), pixels for screen/UI input, and radians for
angles unless an API explicitly says otherwise. Durations are seconds for modern APIs.
