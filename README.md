# Phony

Phony is a portable C++20 game-library foundation built on SDL2 and OpenGL.
It currently retains its original compatibility-profile renderer while the
roadmap evolves it into a modern, tested 2D and lightweight-3D toolkit.

## Repository layout

- `lib/` — reusable runtime library and public headers. Runtime sources are
  grouped into `app/`, `assets/`, `graphics/`, `scene/`, `ui/`, and `legacy/`.
  New public headers use matching `phony/{app,assets,audio,core,graphics,scene,procedural}`
  groups; `phony/fwk/*` remains as compatibility forwarding headers.
- `lab/` — interactive diagnostic showcase; its rotating-cube scene exercises
  the current `game`/`layer` runtime path.
- `tools/` — future asset converters, validators, packers, and inspectors.
- `tests/` — deterministic automated tests.
- `examples/` — focused public-API examples.
- `ROADMAP.md` — the ordered development programme.

## Requirements

- CMake 3.25 or newer
- A C++20 compiler: GCC 13+, Clang 16+, or MSVC 19.36+ (current releases
  preferred)
- SDL2, SDL2_mixer, SDL2_ttf, Lua, OpenGL/GLU, and GLM development packages
- Ninja is recommended by the supplied presets

On Arch Linux:

```sh
sudo pacman -S --needed cmake ninja gcc sdl2 sdl2_mixer sdl2_ttf lua glm glu
```

## Build and test

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

The executable is `out/build/debug/lab/phony-lab`. Its assets are copied beside
the executable, so run it from that directory or configure your IDE's working
directory accordingly.

Run the AddressSanitizer/UndefinedBehaviorSanitizer configuration with:

```sh
cmake --preset asan
cmake --build --preset asan
ctest --preset asan
```

## Current application model

Games configure `phony::game`, then compose `phony::layer` instances through a
`phony::state_stack`. The lab is the interactive reference; `examples/` keeps
the individual concepts compact and focused.

```cpp
phony::game_config config;
config.title = "My game";
config.asset_root = "data";

return phony::run_application(config, [](phony::game& application) {
    application.states().push(std::make_shared<my_layer>(application));
});
```

The `game_state`/`phony_init` compatibility API remains available for existing
applications but is no longer used by the lab or new examples. Lua is currently
used only by that legacy configuration path. The future cooked asset pipeline
will place source-format import in `tools`, while the runtime loads versioned
Phony-native data.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). In particular, keep `lib` independent
of `lab`, `tests`, `examples`, and `tools`; those targets consume the library.
