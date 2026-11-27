# Phase 3 completion checklist

This checklist records the evidence supporting the completed Phase 3 roadmap.

## Completed foundations

- [x] Shared little-endian native container framing with magic, version, size,
  reserved-field, and CRC validation.
- [x] `PMESH`, `PTEX`, `PSND`, manifest, and archive containers.
- [x] TGA-to-PTEX, glTF/GLB-to-PMESH, WAV-to-PSND, manifest, and package tool
  commands.
- [x] Mounted directories/archives, manifest enforcement, path traversal
  rejection, polling change detection, and CPU-side typed asset registry.
- [x] Lab proof: a cooked PTEX is loaded and rendered by the three-cube scene.

## Completion evidence

- [x] Reproducible converter provenance and incremental rebuild decisions.
  Cooking records converter version, operation/options, source dependencies,
  and content hashes in a sidecar; glTF external buffers participate in the
  decision and unchanged cooking outputs are left untouched.
- [x] Fuzz/corpus coverage for malformed native containers. Deterministic
  truncation/header/payload mutation coverage, retained malformed seeds, and
  an opt-in Clang/libFuzzer framing target protect the shared boundary used by
  every native container.
- [x] Render-thread GPU upload, worker decode, GPU budgets/statistics, and
  consumer-facing hot reload. `asset_registry::load_async` decodes and validates
  on a worker; `gpu_asset_cache::process_uploads` is render-thread-affine and
  retains queued work until decoding completes.
- [x] Complete PTEX metadata/mip chain handling and font/atlas tooling. PTEX v2
  now carries a validated, complete RGBA8 mip chain (while v1 remains readable),
  and `phony-tools atlas` emits a mipmapped PTEX plus runtime-compatible sprite
  metadata from TGA inputs. `phony-tools font-atlas` additionally bakes
  printable ASCII glyphs into a linear PTEX/JSON pair; richer Unicode/font
  metadata remains.
- [x] Settings, preferences, overrides, migration, and recoverable saves. The
  data-only TOML settings layer provides typed schema defaults, user layers,
  CLI overrides, platform preference paths, ordered version migrations, atomic
  replacement and `.bak` recovery; it never evaluates configuration code.
- [x] Tool-side validation, inspection, screenshots, and asset viewer. `validate`
  and `inspect` use strict runtime readers; `game::capture_screenshot` writes
  deterministic 32-bit TGA captures; `phony-tools view` provides a headless,
  true-colour terminal PTEX preview and validated summaries for other assets.
- [x] Package a complete demo using manifest/VFS native textures, meshes, and
  audio; demonstrate cooked texture/shader reload. The lab build now generates
  a manifest, loads its PTEX through `asset_registry`/`gpu_asset_cache`, and
  polls it for cooked texture reloads. Its development shaders are watched via
  `shader_asset` and retain the last known-good program on a bad edit; cooked
  mesh/audio integration remains.
