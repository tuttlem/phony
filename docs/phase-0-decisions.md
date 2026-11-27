# Phase 0 decisions

## Language and compilers

Phony's baseline is C++20. The supported compiler floor is GCC 13, Clang 16,
or MSVC 19.36. C++23 library features are not a project requirement; use a
small project abstraction or the existing exception policy when C++20 has no
portable standard equivalent.

## Error policy

The current API uses exceptions for failed initialisation, invalid configuration,
missing resources, malformed files, and invalid programmer input. `bool` return
values retained for compatibility must have documented meaning and must not hide
an error that callers cannot diagnose. New public APIs should prefer a value or
an exception until an expected-style result type is selected deliberately.

## Dependencies

The build uses package-provided SDL2, SDL2_mixer, SDL2_ttf, Lua, OpenGL/GLU, and
GLM. The historical vendored GLM copy was removed. Dependencies are target
scoped in CMake; consumer targets link `phony::phony` only. The vcpkg manifest
pins its builtin baseline so CI dependency resolution is reproducible.

The current renderer uses fixed-function OpenGL, which the macOS SDK marks as
deprecated. The macOS target suppresses only that SDK diagnostic; project
warnings remain errors in CI. Replacing the renderer is planned work, not a
reason to make the existing platform build unusable.

## Repository boundaries

`lib` has no dependency on `lab`, `tests`, `examples`, or `tools`. The lab is
the interactive integration testbed; tests are deterministic automated checks.
Tools will own import of source artwork and emit versioned cooked runtime assets.
