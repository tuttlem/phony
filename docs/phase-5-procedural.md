# Phase 5 procedural toolkit

`phony/fwk/procedural.hpp` is a pure CPU module: no SDL, OpenGL, filesystem, or
global random state is used. Every generator accepts either a `seeded_noise` value
or an explicit seed, and callers choose all dimensions and sampling scales.

Noise is normalized to approximately `[-1, 1]`; fBm divides by summed octave
amplitude. Tileable sampling repeats at the supplied periods. Image functions use
normalized RGBA values and clamp conversion to their storage format. The helpers are
intended for offline generation and previews, not a hidden runtime renderer.

The terrain grid generator remains data-first (`terrain_mesh_data`), with vertex
normals, UVs, bounds, and a caller supplied height function. It can therefore use a
height field, a cooked image, or a procedural sampler without coupling terrain to a
material or renderer.

## Preview

Build and generate a preview with:

```sh
cmake --build --preset debug --target phony-tools
./out/build/debug/tools/phony-tools procedural-preview 42 /tmp/phony-preview.tga
./out/build/debug/tools/phony-tools procedural-terrain 42 /tmp/phony-terrain.obj
```

The commands are deterministic: same seed yields identical TGA and OBJ output. Tests
cover seed repeatability, tile periods, buffer bounds, image transforms, deterministic
sampling, preview generation, and terrain export.

Complex polygon triangulation/Delaunay/Voronoi work remains intentionally external:
games should use a proven dependency for those numerically fragile operations rather
than extend these grid-oriented helpers.
