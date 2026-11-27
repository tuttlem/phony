# Phase 1 application model

`phony::game` is the Phase 1 runtime boundary. It owns SDL initialisation, the
window and current GL context, audio and TTF lifetime, the frame clock, input,
state stack, and a seeded random stream. Construction either creates a fully
usable runtime or throws a contextual `std::runtime_error`; destruction is
guaranteed by RAII. This follows the project-wide exception policy.

Games configure a `game_config`, push one or more `layer` objects onto the
`state_stack`, then call `run()`. Layers are not owned by globals. State changes
are commands and take effect at the frame boundary, so a layer can request a
push, pop, replace, clear, or quit without invalidating the dispatch in
progress.

Every displayed frame dispatches events, performs zero or more fixed updates,
one variable update, exactly one render, and one buffer swap. `frame_clock`
uses `steady_clock`, clamps a hitch to 250 ms, caps catch-up work, and supplies
an interpolation alpha. It also has `advance()` for deterministic tests.
Minimised windows pause simulation and rendering until SDL reports that the
window has been restored or maximised.

`input` exposes held/pressed/released key state, text, wheel, focus, drawable
pixel mouse coordinates, action bindings, controller axes with a deadzone, and
controller rumble. It can record SDL input events with frame numbers and replay
them in a `game` frame. `random_stream` records the seed required to reproduce a
simulation. `logger` routes category/level/source-location records through SDL
and can additionally write a file.

`game::metrics()` supplies per-frame timing, state-stack depth, draw, triangle,
batch, texture-memory, and asset-failure counters. `debug_overlay` formats that
snapshot for a renderer or text UI; render subsystems record draw/batch metrics
as they submit work. Its `render` method emits positioned lines through an
application-provided text-draw callback, so it does not impose a text renderer.

The compatibility `phony_init`/`phony_run` API remains temporarily for existing
applications. New code, including the lab, uses `game` and `layer`; it does not
depend on those compatibility globals.

The lab is the interactive integration showcase and uses this modern path. The
focused examples separate application setup (`phase1.cpp`) from stack and
overlay propagation (`layers.cpp`); neither should be replaced by the lab.

`game` owns an `asset_store` rooted at `game_config::asset_root`. The store
resolves only relative paths beneath that root and exposes checked binary reads;
Phase 3 cooked-asset loaders will use this boundary instead of global paths.

SDL window/context lifetime is private to `game`; `gl_texture`, `font`, `sound`,
and `music` are move-only owners for the corresponding native resources, and
`read_binary_file` is the checked file boundary. Failed construction and reads
throw descriptive exceptions, matching the documented project-wide policy.

An executable can use `run_application(config, initialise)` as its `main`
boundary. It owns the `game` scope, logs an exception with the `application`
category, and returns failure only after all runtime resources have unwound.
