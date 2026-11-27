# Phony tools

This directory will contain offline asset importers, validators, packers, and
inspectors. Tools consume authoring formats and emit versioned cooked assets;
the runtime library must not depend on this directory.

Current commands:

```sh
phony-tools cook model.glb model.pmesh
phony-tools cook-tga sprite.tga sprite.ptex
phony-tools atlas sprites.ptex sprites.json hero.tga enemy.tga
phony-tools font-atlas ui.ttf 24 ui.ptex ui.json
phony-tools cook-wav click.wav click.psnd
phony-tools manifest data.pmanifest brick3.ptex model.pmesh
phony-tools package data.parchive brick3.ptex model.pmesh
phony-tools validate brick3.ptex model.pmesh data.pmanifest data.parchive
phony-tools inspect brick3.ptex model.pmesh
phony-tools view brick3.ptex
phony-tools tiled-validate level.tmj tiles.tsj
```

`cook-tga` accepts top- or bottom-left-origin, true-colour 24-bit and 32-bit
TGA files (including RLE) and normalizes them to PTEX's bottom-left pixel
layout. It produces a checked, native RGBA8 `PTEX` container. TGA is
an authoring input only; runtime code reads cooked formats.

`atlas` packs TGA sprites into a mipmapped PTEX plus TexturePacker-style JSON.
The JSON is directly accepted by `sprite_atlas::from_json`; input basenames are
the sprite names and must be unique.

`font-atlas` rasterizes the printable ASCII range into a linear PTEX and JSON
frames named `U+0020` through `U+007E`. This is a deterministic offline
fallback for sprite-based UI text; dynamic UTF-8 layout continues to use
`font_atlas` at runtime.

`validate` loads each native asset through its runtime reader, rejecting bad
container headers, checksums, versions, payload layouts, and type-specific
metadata before packaging or release. `inspect` performs the same validation
and prints concise container and content metadata suitable for CI logs.

`view` performs the same strict inspection, then renders PTEX assets as a
true-colour ANSI terminal preview. It works in headless CI or over SSH; meshes
and sounds receive their validated metadata summary.

`tiled-validate` is tools-only support for finite orthogonal TMJ maps and TSJ
tilesets. It applies a 64 MiB source limit and verifies the required map-layer
or tile-dimension fields; Tiled files are not runtime assets.

Each cooking command writes a sibling `<output>.phony-provenance` file. It
records the converter version, operation, options, absolute source dependency
paths, and stable content hashes. A later equivalent command leaves the cooked
output untouched only if that complete provenance record still matches; for
glTF this includes every external buffer used by the model.
# Phony tools

`phony-tools cook input.gltf output.pmesh` imports GLB/glTF mesh data and writes
the cooked PMESH runtime format.
