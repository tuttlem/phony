# Phony tools

This directory will contain offline asset importers, validators, packers, and
inspectors. Tools consume authoring formats and emit versioned cooked assets;
the runtime library must not depend on this directory.

Current commands:

```sh
phony-tools cook model.glb model.pmesh
phony-tools cook-tga sprite.tga sprite.ptex
phony-tools cook-wav click.wav click.psnd
phony-tools manifest data.pmanifest brick3.ptex model.pmesh
phony-tools package data.parchive brick3.ptex model.pmesh
```

`cook-tga` accepts bottom-left-origin, true-colour 24-bit and 32-bit TGA files
(including RLE) and produces a checked, native RGBA8 `PTEX` container. TGA is
an authoring input only; runtime code reads cooked formats.
# Phony tools

`phony-tools cook input.gltf output.pmesh` imports GLB/glTF mesh data and writes
the cooked PMESH runtime format.
