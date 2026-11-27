# Phase 2 renderer design

The default `game_config` requests an OpenGL 3.3 core context. Context creation
sets the requested profile/version, depth/stencil, optional MSAA, sRGB-capable
framebuffer, swap interval, and optional debug flag before the SDL window is
created. Vendored GLAD 2.0.8 loads the OpenGL 3.3 core API through
`SDL_GL_GetProcAddress` once the context is current; `gl_api` keeps the
renderer-facing capability/diagnostic boundary while renderer code has no
platform-specific loader calls.

The working colour space is linear. Offscreen `render_target` attachments use
linear RGBA; when the requested window framebuffer is sRGB-capable, the runtime
enables `GL_FRAMEBUFFER_SRGB` so presentation encoding happens exactly once at
the default framebuffer. The stock blit pass is therefore a linear copy; HDR
tonemapping remains an explicit later post-process policy.

Colour TGA uploads now request `GL_SRGB8`/`GL_SRGB8_ALPHA8` by default, so
sampling decodes into the linear working space. `make_texture(false)` is the
explicit path for linear data textures such as normals and masks. Sprite tint
and blending use premultiplied alpha; the stock tonemap program is an explicit
opt-in pass rather than an implicit presentation conversion.

`render_target` accepts an optional sample count. Multisampled targets render
to colour and depth-stencil renderbuffers, then resolve colour into their normal
texture attachment before sampling or blitting; the lab requests four samples.
The request is clamped to the active context's reported `GL_MAX_SAMPLES`, so
the same application has a defined fallback on lower-capability GPUs.

`shader_program` owns a linked program and reports complete compile/link logs.
`indexed_mesh` owns its vertex array and buffers, validates triangle index input,
and makes position/normal/UV layout explicit. `renderer` provides the initial
state boundary: viewport, clear, program binding, and indexed submission.

`shader_source` expands validated local includes and inserts declared shader
defines immediately after `#version`; it rejects recursive includes and invalid
define names. `material` binds typed matrices, vectors, and texture units to a
`shader_program`; uniform locations are cached per linked program. Shared
`uniform_buffer` data can be updated with bounded writes and associated with a
named `std140` program block through `material::set_block`; the lab uses this
for its frame camera matrix. Materials can also associate a sampler with each
texture binding; the lab uses a repeat/linear-mipmap sampler for its colour art.

`stock_shaders` provides GLSL 330 sources for lit and unlit textured meshes,
sprites/particles, SDF text, linear blit, and explicit exposure tonemapping.
The stock blit and sprite programs are used directly by the lab.

Text shaping assessment: SDL_ttf is retained for Phase 2 because the cached
atlas path needs glyph rasterization, kerning, fallback selection, and simple
LTR layout—not script shaping. It is not a substitute for HarfBuzz: before the
engine promises Arabic, Indic, ligature-heavy, or bidirectional layout, a
FreeType/HarfBuzz shaping stage must produce positioned glyph runs for the
atlas. This is an explicit Phase 3+ integration boundary, not a silent text
fallback.

The retained `ui_context` owns a widget tree and performs controller-style
focus traversal. It provides labels/buttons, themes, a high-contrast palette,
and validated text scaling; rendering may consume its state through the sprite
and text systems rather than embedding immediate-mode controls in game code.

The 2D path uses `sprite_batch` for dynamic, premultiplied-alpha quads. Its
stable sort tiers preserve caller-controlled draw order while grouping compatible
material and texture submissions. Each sprite supplies a `material_key`; an
optional binder is called once for each material group during `flush`. `font_atlas` rasterizes validated UTF-8 through SDL_ttf,
caches kerning-aware glyphs in a single atlas, and lays out wrapping text with
left, centre, or right alignment. `layout_utf8` returns a reusable `text_mesh`,
so static labels do not need to be laid out every frame; `append_utf8` remains a
convenient one-shot helper. Sprite submissions support UV regions, pivots, flips, Z values, tint,
and an optional clip rectangle. `font_atlas` can select ordered fallback faces
for glyphs absent from its primary font.

`virtual_canvas` calculates letterboxed drawable viewports and maps pointer
coordinates back to logical space. `sprite_region` and `nine_slice` keep atlas
regions and scalable-panel geometry renderer-neutral.

`sprite_atlas::from_json` reads the object-form `frames` metadata emitted by
TexturePacker-compatible tools. It validates frame bounds against the supplied
texture size and retains normalized UVs, frame size, trim offset, source size,
and rotation metadata. Atlas lookup is by frame name and fails explicitly for a
missing region.

The lab is the first core-profile integration target. It draws a lit,
texture-sampled indexed cube mesh using GLSL 330 and matrix transforms. Legacy
fixed-function helpers remain compatibility APIs only; new render code must use
the Phase 2 types.

`make_terrain_mesh` generates a centred, indexed XZ height-field using the same
`mesh_vertex` layout as the cube. It samples each vertex once, calculates
normals, UVs, and an `aabb`, then supplies vectors suitable for `indexed_mesh`.
The lit stock fragment program supports material-driven directional, point, and
spot lights with range attenuation and spot-cone falloff; the lab configures all
three through its material.

`pmesh` is the versioned cooked runtime format for indexed streams, bounds,
materials, nodes, skeleton references, and animation references. The maintained
`cgltf` parser powers `phony-tools cook input.gltf output.pmesh`, with GLB/glTF
as the first-class authoring input.
