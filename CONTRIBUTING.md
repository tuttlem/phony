# Contributing to Phony

Use C++20 and keep the public library warning-clean with the configured warning
set. Format changed C++ files with `clang-format`, and run the debug and ASan
presets before submitting a change.

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
cmake --preset asan
cmake --build --preset asan
ctest --preset asan
```

Put reusable runtime code in `lib`, conversion and packaging programs in
`tools`, interactive integration checks in `lab`, and deterministic automated
checks in `tests`. A library change needs a focused test or lab scene unless it
is purely mechanical.

Run `cmake --build --preset debug --target format` before review when
`clang-format` is installed. The style keeps one argument per line for calls
that are deliberately expanded; add blank lines between distinct logical steps,
not between tightly coupled statements.
