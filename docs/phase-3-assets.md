# Phase 3 asset pipeline design

Phase 3 starts by separating the boring, safety-critical binary container rules
from runtime rendering and authoring tools. `phony_asset_format` is a small
neutral target that both sides link. It has no SDL, OpenGL, GLM, or importer
dependency.

Every native cooked asset begins with this fixed 24-byte, little-endian header:

| Offset | Field | Meaning |
| --- | --- | --- |
| 0 | 4 bytes | Container type magic |
| 4 | `u16` | Format version |
| 6 | `u16` | Header size; currently 24 |
| 8 | `u64` | Exact payload byte count |
| 16 | `u32` | CRC-32 of the payload |
| 20 | `u32` | Reserved; must be zero |

Readers reject truncated headers, unknown header layouts, payload-size
mismatches, non-zero reserved fields, checksum failures, unexpected type, and
unsupported versions before parsing a payload. Payload readers use explicit
little-endian fixed-width values rather than serialising C++ objects or their
in-memory padding.

`PMESH` is the first migrated native format. Its container type is `PMES`,
version 1. Its payload stores vertex attributes, indices, bounds, material
names, nodes, skeleton references, and animation references in explicitly
ordered fields. Counted collections are capped and validated against the bytes
remaining before allocation. This replaces the previous ABI-dependent stream
of raw structs.

`PSKEL` (`PSKL`, version 1) stores a bounded ordered list of named joints and
their parent indices. `PANIM` (`PANM`, version 1) stores bounded named clips
with non-negative durations. Both readers use the shared container framing and
reject malformed counts, parent links, negative durations, trailing bytes, and
unsupported versions before exposing data to animation code.

The next vertical slice is `PTEX`: tool-side TGA decoding/conversion followed
by a runtime loader which accepts cooked texture containers only. The format
layer will remain deliberately small; asset registry, VFS, manifest, and
hot-reload policies build above it rather than becoming hidden properties of
the binary reader.

`PTEX` version 2 preserves its normalised RGBA8 base image plus a complete,
explicit mip chain. Each level is size-validated from the preceding dimensions
and a chain cannot continue below 1×1. Runtime code still accepts version 1
containers and generates mipmaps only for those legacy assets when requested.
The TGA cooker emits version 2 with deterministic box-filtered levels.

`phony-tools atlas` composes one or more cooked TGA inputs into a padded,
mipmapped PTEX and TexturePacker-style JSON. The emitted frame metadata is
accepted by `sprite_atlas::from_json`, so atlas authoring stays tool-side while
the runtime consumes native texture data and small interchange metadata.

`PMAN` is the native manifest container. Version 1 is a sorted list of
canonical relative paths and declared cooked asset types (`PTEX`, `PMESH`, or
`PSND`). `phony-tools manifest output.pmanifest asset...` writes it. When an
`asset_store` installs a manifest, reads of undeclared paths fail before disk
access; normal path traversal protection continues to apply. Development
stores can omit a manifest while the packaging and VFS layers are assembled.

`PSND` is the first cooked-audio container. Version 1 packages a validated
RIFF/WAVE payload for SDL_mixer. `phony-tools cook-wav input.wav output.psnd`
creates it, and `sound::from_psnd` is the cooked runtime-loading entry point.
This keeps the representation choice reversible while load-time, memory, and
looping behaviour are measured; source WAV paths are not needed by packaged
audio consumers.

`PAK0` is the initial uncompressed archive container. It stores the same
canonical path/type declaration as a manifest alongside each cooked payload;
the archive checksum protects the package as a whole. `phony-tools package
output.parchive asset...` creates it. `asset_store` can mount archives and
development directories, searching the newest mount first, while still
applying manifest and traversal checks to every lookup. Compression is
intentionally deferred until measurements justify it.

For development, `asset_watcher` polls watched canonical paths and reports
creation, deletion, and modification changes without platform-specific event
semantics leaking into asset APIs. Reload clients can therefore invalidate only
the changed cooked asset rather than scanning an entire source tree.

`asset_registry` turns a canonical path and declared type into a stable typed
handle. Its explicit states (`unloaded`, `loading`, `ready`, `failed`) retain
the failure message for diagnostics; it owns decoded CPU bytes under a
configurable budget and exposes per-type empty placeholders. Watcher changes
can be passed to `reload_changed` to reload only affected handles. GPU upload
remains a render-thread step above this CPU-side registry.
