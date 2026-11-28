# Phony roadmap

## Direction

Phony already has a coherent, focused bootstrap design: clone a compact C++
project, define a game state, and have a working SDL/OpenGL application quickly.
The aim is to preserve that clarity while evolving it into a robust, portable,
well-tested library with a modern rendering and asset foundation.

The intended application shape is:

```text
configuration -> Game -> typed assets -> fixed-step simulation -> renderer -> diagnostics
```

This is a prioritised implementation backlog, not a requirement to build a
large engine. Each phase has an exit condition. Land foundations before feature
breadth; validate every public subsystem with an example and tests.

## Current baseline

- C++14/CMake, SDL2, SDL_mixer, SDL_ttf, Lua, OpenGL/GLU, and vendored GLM.
- Global SDL/OpenGL 2.1 compatibility runtime, game-state manager, and a
  rotating-cube demonstration in `src/gmain.cpp`.
- Immediate-mode/fixed-function rendering, custom TGA loading, and per-call
  texture allocation for text.
- Useful starting modules: state transitions, texture/sound managers, config,
  camera, primitives, tweens, Perlin noise, and terrain.
- README dependency documentation is stale: CMake uses SDL2/mixer/ttf/Lua, not
  SDL_image or SDL_net.

## Principles

1. **Modern core; controlled migration.** Make OpenGL 3.3 core/shader rendering
   the default. Retain a separately built legacy sample only while migration
   needs it; do not expose fixed-function calls in new APIs.
2. **Excellent 2D plus lightweight 3D.** Sprites, text, input, audio, and
   effects should be first-class. 3D shares assets, math, diagnostics, and the
   rendering foundation rather than becoming a second engine.
3. **RAII and explicit ownership.** No hidden ownership of windows, GL objects,
   audio, files, threads, or state transitions. Avoid singleton-only public APIs.
4. **Explicit errors and data contracts.** Typed results/errors, validated
   configuration, canonical paths, descriptive logs, and no null dereference on
   missing content.
5. **Deterministic gameplay.** Fixed timesteps, seeded random streams, input
   recording, and testable pure algorithms.
6. **One credible build story.** CMake targets, package-managed dependencies,
   examples, tests, and CI on Linux, Windows, and macOS.
7. **Small, composable modules.** Prefer maintained dependencies for codecs and
   complex formats; wrap them behind Phony types.
8. **Cook assets before shipping.** The Phony runtime reads only versioned native
   cooked assets. A sibling `phony-tools` project imports conventional authoring
   formats (TGA/PNG, GLB/glTF, WAV/OGG, and similar) and emits validated runtime
   data. This keeps importer complexity, untrusted-file parsing, and content
   optimisation out of a shipped game.

## Priority legend

- **P0 — safety/unblock:** correctness, leaks, crashes, build health.
- **P1 — core:** required for a credible reusable library.
- **P2 — capability:** broad game-development value.
- **P3 — specialist:** pursue after a game proves the need.

## Phase 0 — Stabilise the current baseline (P0)

### Build, hygiene, and delivery

- [x] Establish the repository layout before adding subsystems:

  ```text
  lib/       reusable Phony library (`include/phony`, implementation, format code)
  tools/     asset conversion, validation, packing, and inspection executables
  lab/       interactive diagnostic testbed/showcase
  examples/  minimal focused public-API examples
  tests/     headless unit, property, fuzz, and regression tests
  docs/      guides, architecture decisions, and format specifications
  cmake/     reusable CMake modules/toolchain support
  ```

  The top-level CMake project owns options and adds these targets. `lib` must
  never depend on `tools`, `lab`, `examples`, or `tests`; those targets depend
  on `lib`. Keep shared native-format constants/readers/writers in a small
  neutral target (`phony-asset-format`) used by both `lib` and `tools`, so the
  cooker and runtime cannot drift.
- [x] Raise the project baseline to **C++20** and set it explicitly with
  `CMAKE_CXX_STANDARD_REQUIRED` and extensions disabled. Define a supported
  compiler floor (recent GCC, Clang, and MSVC) and test it in CI. Treat C++23
  features as opt-in until that floor is deliberately raised.
- [x] Use the upgrade to replace only clear C++14-era incidental complexity:
  `std::filesystem` for paths, `std::string_view` for read-only text APIs,
  `std::span` for contiguous views, `std::optional` for absent values,
  `std::variant` for closed result/event sets, and `std::jthread`/stop tokens
  for cancellable worker work. Preserve RAII and smart pointers where they are
  already the correct ownership model; this is evolution, not a rewrite for
  fashionable syntax.
- [x] Choose an error-result type deliberately. Use `std::expected` only when
  the supported C++23 baseline permits it; otherwise adopt a small, documented
  backport/dependency or use exceptions at appropriate library boundaries.
- [x] Split the project into a `phony` library target and `phony-lab` executable.
- [x] Replace the manually enumerated CMake source/header list with focused
  target source lists. Do not compile or list vendored headers individually.
- [x] Upgrade CMake and make includes, definitions, warnings, and dependencies
  target-scoped. Add `CMakePresets.json` for debug, release, sanitizers, CI.
- [x] Adopt a dependency policy (documented system packages locally and vcpkg
  manifest support for CI), and replace the historical vendored GLM copy with a
  pinned maintained GLM.
- [x] Add `.clang-format`, `.clang-tidy`, `.editorconfig`, a complete
  `.gitignore`, licence, contributing guide, and changelog/release policy.
- [x] Turn on strict warnings for Phony and make new warnings CI failures.
- [x] Add CI builds/tests on Linux, Windows, and macOS.
- [ ] Cache CI dependencies and retain useful failure artefacts.
- [x] Correct the README: real dependencies, supported platforms, modern build
  command, and a five-minute sample validated by the build/test targets.

### Correctness and lifetime repairs

- [x] Fix double rendering: `state_manager::update()` renders a successful state
  and `phony_run()` renders it again. Update and render must be separate.
- [x] Replace the hard-coded 30 FPS loop with configurable timing. Measure the
  whole frame using a monotonic high-resolution clock, clamp huge deltas, and
  make VSync/frame limiting a configuration choice.
- [x] Guard zero height/width and high-DPI logical-vs-drawable dimensions during
  resize; `resize_3d` must not divide by zero when minimised.
- [x] Destroy GL-backed resources while the GL context remains current; destroy
  the context explicitly before SDL shutdown; make partial initialisation safe.
- [x] Initialise all fields. `light` currently leaves attenuation values
  uninitialised; runtime globals and timing values must also be deterministic.
- [x] Make init/teardown idempotent; check SDL/mixer/TTF return codes; handle a
  null font or failed surface safely.
- [x] Replace `map::operator[]` lookups in texture/sound/music playback. Missing
  keys currently insert null values then dereference them.
- [x] Repair TGA upload: preserve 32-bit alpha, set unpack alignment, choose
  internal formats correctly, and use safe `new[]` ownership in RLE decoding.
- [x] Bounds-check all TGA reads/RLE packet sizes, prevent dimension overflow,
  and either support or explicitly reject origins and colour-map variants.
- [x] Validate Lua dotted paths and types. Missing tables, empty paths, and null
  strings need useful errors rather than undefined behaviour.
- [x] Fix tweener initialisation and edge cases: `_finished`, zero duration,
  exact finish, clamp/repeat/ping-pong behaviour.
- [x] Audit camera signs and rotations (`advance`, `roll_to`) and re-orthogonalise
  after chained rotations. Document units and coordinate convention.
- [x] Replace landscape raw allocation with `std::vector`, validate dimensions,
  make modulo access safe for negatives, and separate data generation/rendering.
- [x] Make asynchronous states cancellation- and exception-aware. A raw `this`
  captured by an unmanaged async task may outlive the state.

**Exit:** demo builds warning-clean, runs under ASan/UBSan, renders once per
presented frame, and handles corrupt/missing config or assets without crashing.

## Phase 1 — Application/platform/game loop (P1)

### Application and lifecycle

- [x] Introduce `phony::game`/application, owning SDL subsystems, window,
  renderer, audio, input, assets, clock, and scene/state stack.
- [x] Define `game_config`: title, logical size, fullscreen/resizable/high-DPI
  policy, renderer/version, VSync/FPS policy, asset root, and audio settings.
- [x] Implement RAII wrappers for SDL window/context, GL resources, fonts,
  sound/music, and files. Set a single policy for results versus exceptions.
- [x] Add a `main` error boundary with contextual fatal errors and guaranteed
  shutdown. Keep service locators internal; inject dependencies in tests.

### Time, states, events, input

- [x] Implement `frame_clock`: elapsed time, fixed-step accumulator, interpolation
  alpha, smoothed FPS, maximum catch-up steps, pause/minimise policy.
- [x] Define `fixed_update(dt)`, variable `update(dt)`, and one `render(alpha)`
  call per displayed frame. Use strong chrono durations at API boundaries.
- [x] Replace one state pointer with a deferred-command stack: push/pop/replace/
  clear/quit. Specify update, render, and input propagation through overlays.
- [x] Prefer `const SDL_Event&` dispatch to copied event objects; add a small
  `Scene`/`Layer` interface without requiring ECS.
- [x] Track pressed/released/held keyboard/mouse/controller state, text input,
  wheel, focus, DPI-correct pointer position, cursor capture, and controller
  deadzones/rumble where supported.
- [x] Add named remappable actions/axes and input recording/playback.
- [x] Establish deterministic seeded RNG streams and record seed/frame number in
  logs/replays.

### Diagnostics

- [x] Add category/level logging with file sink, SDL/GL/Lua/audio integration,
  and useful source-location assertions.
- [x] Provide a debug overlay showing timings, draw calls, triangles, batch
  flushes, texture memory, asset failures, input, and state stack.

**Exit:** a small game configures the runtime without globals, safely transitions
menu/loading/game overlays, and has reproducible simulation steps.

## Phase 2 — Modern graphics foundation (P1)

### Renderer and GPU resources

- [x] Create a shader-based OpenGL 3.3 core renderer. Configure explicit SDL GL
  profile/version, depth/stencil/MSAA/sRGB, swap interval, and debug context.
- [x] Use a maintained loader such as glad; expose capability checks and
  `KHR_debug` diagnostics when available.
- [x] Add RAII `texture_2d`, cubemap, buffer, vertex array, framebuffer, shader,
  program, sampler, and render-target types.
- [x] Centralise/cache GL state (blend, depth, cull, scissor, viewport, program,
  bindings); provide debug validation and no implicit state contracts.
- [x] Support mipmaps, filtering/wrapping, texture formats, render targets,
  depth/stencil, MSAA resolve, and capability-based fallbacks.

### Shaders, materials, colour

- [x] Add shader loading/includes/defines/variants, detailed compile/link errors,
  uniform caching, and development hot reload.
- [x] Define `Material` as program + typed parameter block + textures/samplers;
  use UBOs for frame/camera/material data when appropriate.
- [x] Ship stock shaders: unlit, sprite, SDF text, lit mesh, particles, blit,
  and post-process primitives.
- [x] Establish linear working colour, sRGB assets/framebuffer, premultiplied
  alpha blending, and an explicit HDR/tonemap policy.

### 2D renderer and text

- [x] Build `SpriteBatch`: dynamic buffers, stable sort keys, texture/material
  batching, UV regions, flips, pivot, tint, z-order, scissor, and camera.
- [x] Add JSON atlas metadata, trimmed/rotated sprites, nine-slice panels, tiled
  sprites, primitive/debug drawing, virtual resolution, and letterboxing.
- [x] Replace per-print text textures with font faces, cached glyph atlases,
  kerning, UTF-8 validation, fallback fonts, reusable text meshes, wrapping,
  alignment, and clipping. Start SDL_ttf; assess FreeType/HarfBuzz for shaping.
- [x] Build retained UI only after text/layout: widgets, theme, focus/controller
  navigation, scalable text, and high-contrast support.

### 3D renderer

- [x] Port cube/terrain to indexed `Mesh` builders with bounds and vertex
  attributes; add matrix cameras, transform hierarchy, culling, and screen rays.
- [x] Implement forward lighting (directional/point/spot) and material contract.
- [x] Define and load a cooked `PMESH` runtime format for indexed meshes,
  vertex streams, bounds, material references, nodes, skeletons, and animation
  references. `phony-tools` should import Blender-friendly GLB/glTF first; OBJ
  is a tools-only optional legacy input. Later: animation, instancing, cubemaps,
  shadow maps, and PBR.

**Exit:** new demo uses no fixed-function calls and shows batched sprites,
cached UTF-8 text, a render target/post-process, and a lit indexed 3D mesh.

## Phase 3 — Assets, configuration, and cooked-content pipeline (P1/P2)

### 3.1 Asset-pipeline architecture

- [x] Create a sibling `phony-tools` project for import, conversion, validation,
  atlas/font baking, manifest generation, packaging, and asset inspection. It
  must have its own executable targets and CI, while sharing an intentionally
  small format-specification package/test-fixture set with the runtime.
- [x] Define native, versioned, endian-specified runtime containers—initially
  `PTEX` (textures), `PMESH` (meshes), `PSKEL`/`PANIM` (skeletons/animation),
  `PSND` (audio), and a manifest/archive format. Names are provisional; the
  binary layout, magic, version, bounds checks, and forward-compatibility policy
  matter more than their extension.
- [x] Do not write custom compression codecs. Native formats package
  preprocessed data and use established compression only where measurement
  warrants it. Keep source-authoring files out of release packages by default.
- [x] Make format readers intentionally boring: validate every header, count,
  offset, size, checksum, and version; use fixed-width types; reject malformed
  data before allocation; fuzz them and retain malformed corpus fixtures.
- [x] Make builds reproducible: tools record source dependencies, converter
  version, input hash, and conversion options. Incremental rebuilds should occur
  only when these inputs change.

- [x] Build typed asset handles/registry with canonical paths, loading states,
  contextual failures, placeholders, CPU/GPU memory stats, budgets, and safe
  worker decode/render-thread GPU upload.
- [x] Add development file watching/hot reload and release manifests/preflight
  validation. Introduce VFS mounts for development directories and packaged
  archives; prevent root traversal.
- [x] Make the runtime texture API load only `PTEX`; start `phony-tools` with
  TGA as its required image input, preserving alpha, pitch, origin, colour space,
  mipmaps, and sampler metadata. Add PNG/JPEG/BMP/HDR inputs to the **tools**
  only when needed; `stb_image`/`stb_image_write` are suitable candidates there.
- [x] Keep SDL_mixer behind an audio interface, but make it consume only cooked
  `PSND` payloads at runtime. Start tool ingestion with WAV and add OGG/FLAC/MP3
  when needed; choose the cooked representation after measuring load time,
  memory, loop accuracy, and platform decoder constraints.
- [x] Use JSON for interchange and TOML for human settings; reserve Lua for
  actual scripting. Add schemas, defaults, validation, migrations, and source
  locations. Never execute untrusted configuration.
- [x] Separate shipped defaults, user preferences, CLI overrides, and saves;
  use platform data paths, atomic writes, backups, version migration, and
  corrupt-save recovery.
- [x] Build `phony-tools` commands for image conversion, atlas/font baking,
  GLB/glTF-to-PMESH conversion, audio conversion, manifest/archive creation,
  validation, screenshots, and an asset viewer. Support Tiled TMJ/TSJ as a
  tools-only input if tilemaps are a target.

**Exit:** a packaged demo loads validated native textures, meshes, and audio
from a manifest/VFS; `phony-tools` converts a TGA and a Blender-exported GLB;
the runtime hot-reloads a cooked development texture/shader.

## Phase 4 — High-value helper libraries (P2)

### Math, geometry, and animation

- [x] Standardise aliases/constants (`Vec2`, `Rect`, `Color`) and radians versus
  degrees; add Transform2D/3D and parent-child local/world conversion.
- [x] Add AABB/circle/ray/segment/plane/triangle/sphere tests, closest points,
  sweep queries, epsilon policy, interpolation/easing, springs, and colour
  conversion.
- [x] Rebuild tweening around caller-supplied time: sequences, parallels,
  callbacks, cancellation, repeat/ping-pong, and named easing curves.
- [x] Add sprite clips/frame events/cross-fades, camera follow/dead-zone/smoothing/
  shake/parallax/zoom, and render-target screen transitions.

### Collision, navigation, particles, audio

- [x] Start collision with layers/masks, contacts, grid broad phase, overlap and
  swept AABB. Add spatial hash/quadtree before BVH/octree.
- [x] Add grid A*, configurable costs/heuristics, flow fields, and smoothing.
  Use Box2D/Jolt/Bullet wrappers rather than writing a physics engine.
- [x] Add data-driven, seeded CPU particles: pooling, curves, bursts/rates,
  local/world space, texture sheets, sorting, and instancing. Add GPU simulation
  only after profiling.
- [x] Finish audio system: buses/groups, fades, panning, loops, channel ownership,
  voice caps, positional audio, playlists/crossfades, device handling, mixer UI.

### Composition and scripting

- [x] Add typed event queues with ordering/unsubscribe safety and instrumentation.
- [x] Evaluate scripting only after examples justify it. Lua needs sandboxing,
  stable bindings, stack traces, and versioned APIs.
- [x] Add ECS/entity composition only if repeated game examples prove value; it
  must not displace pleasant state/scene APIs for small games.

## Phase 5 — Procedural and algorithm toolkit (P2)

Keep this module pure, seeded, deterministic, renderer-independent, previewable,
and documented for range/tileability/performance.

- [x] Implement seeded value/Perlin/Simplex-or-OpenSimplex-style/cellular noise,
  1D/2D/3D, fBm, turbulence, ridged/billow, domain warp, tileable variants,
  and explicit octave/lacunarity/gain normalisation.
- [x] Add CPU `Image` and `HeightField` buffers with pixel formats, remap/clamp/
  smoothstep, blend/min/max, terraces, curves, masks, contrast, and histograms.
- [x] Add generators: gradients, checker/grid/stripes, Voronoi, marble, wood,
  clouds, brick, palettes, dithering, and blue-noise-like samples.
- [x] Add image operations: crop/resize/flip, convolution/blur, Sobel normal,
  colour ramp, alpha composition, channel packing, mipmaps, distance fields/SDF.
- [x] Refactor terrain into data, mesh generation, material, and renderer;
  generate normals/UVs/chunks/bounds/LOD seams and height collision queries.
- [x] Add offline-first hydraulic/thermal erosion, cellular caves, BSP/random-walk
  dungeons, Poisson-disc placement, biome/tile generation, and marching squares.
- [x] Add flood fill/regions, roguelike FOV, Bresenham/supercover lines, grid
  conversion, and low-discrepancy sampling. Use proven dependencies for fragile
  polygon/Delaunay/Voronoi needs.

**Exit:** a procedural preview tool deterministically generates, previews, and
saves texture maps and chunked terrain; tests prove seed repeatability, bounds,
and tileability.

## Phase 6 — Effects and presentation (P2)

- [x] Compose effects from reusable render-target/pass primitives with explicit
  inputs/outputs/viewports/clears, not a monolithic effects manager.
- [x] Add 2D tint/flash/outline, palette swap, pixelation, dissolve, scrolling
  UVs, distortion, fog, parallax, SDF glow/shadow/reveal, and tile transitions.
- [x] Add constrained 2D normal-mapped point lights, occluders/shadows, light
  maps, and additive/multiply composition with performance telemetry.
- [x] Add gamma-correct bloom, tone mapping when HDR exists, vignette, grade LUT,
  grain, scanline/CRT, radial blur, and screenshot capture.
- [x] Add 3D culling/transparent sorting/shadow maps/sky/fog. Defer SSAO, SSR,
  deferred rendering, volumetrics, compute, and advanced PBR to demonstrated
  performance or visual needs.
- [x] Add visual regression scenes and tolerant image snapshot comparisons.

## Phase 7 — Tests, documentation, and release (P1/P2)

- [x] Create `phony-lab`: a maintained interactive test application separate
  from game examples. Give it a menu of diagnostic scenes (renderer, assets,
  input, audio, text/UI, states, particles, procedural output, 3D, effects) and
  an always-available metrics/log overlay. Every new integrated capability must
  gain a small lab scene before it is considered complete.
- [x] Keep three complementary verification lanes: fast headless unit/property
  tests for pure logic, focused minimal examples as public API documentation,
  and `phony-lab` for interactive integration/regression checks. The lab is a
  testbed and showcase, not the only test suite.
- [x] Adopt Catch2 or doctest for utilities, config, images, noise, tweening,
  geometry, parsers, and state-command ordering.
- [x] Fuzz malformed assets/config/save formats and retain corpus inputs. Test
  no-audio, bad GL capability, context shutdown, lost focus, zero-size window,
  cancelled assets, and repeat init/teardown.
- [x] Use offscreen/software GL where practical for renderer smoke tests; make
  GPU requirements and tolerances clear for visual snapshots.
- [x] Replace the monolithic demo with focused examples: window, input, states,
  sprites/atlas, text/UI, audio, tilemap, particles, proc preview, glTF, effects.
- [x] Document ownership, thread/error behaviour, coordinate systems, units, and
  minimal snippets for every public subsystem. Record architecture decisions.
- [x] Add scoped profiling/tracing (optionally Tracy), hot-path allocation
  awareness, and benchmarks for batching, font layout, noise, terrain, collision,
  and decoding.
- [x] Add Windows/macOS/Linux packaging recipes, asset/licence checks, SBOM/
  notices, semantic versioning, deprecation policy, and release artefacts.

## Defer until a game proves the need (P3)

- Custom physics/networking/audio/image codecs/GUI/editor/general scripting
  language; use focused maintained libraries first.
- Vulkan/Metal/Direct3D backends. Keep a renderer boundary now, not a premature
  multi-backend implementation.
- Runtime erosion, GPU particles, deferred rendering, elaborate post-processing,
  and a custom asset format.

## Suggested first six slices

1. **Build guardrails:** library/demo split, concise CMake, dependencies,
   warnings, formatting, presets, tests, CI.
2. **Baseline repair:** complete Phase 0 correctness work with regression tests.
3. **Application core:** RAII runtime, GameConfig, frame clock, state stack;
   port the cube sample without changing its appearance, then establish it as
   the first `phony-lab` diagnostic scene.
4. **Modern 2D:** GL 3.3/glad, GPU RAII, `PTEX`, sprite batch, and virtual
   resolution—alongside the first `phony-tools` TGA converter.
5. **Text/input/assets:** glyph atlas, action mapping, typed assets, cooked
   manifest/hot reload, debug overlay, and `phony-tools` atlas/font commands.
6. **Content capability:** GLB-to-`PMESH`, atlas/tilemap tooling, particles/
   camera effects, procedural image/terrain preview, selected post-processing.

## Backlog admission rule

Before building a P2/P3 feature, create a short issue covering the game
experience, public API sketch, licence/dependency choice, ownership/threading,
test plan, example, performance budget, and existing foundation it reuses. If
that cannot be stated, retain the idea here instead of adding an isolated helper.
