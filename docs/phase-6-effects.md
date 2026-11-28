# Phase 6 effects and presentation

Effects are composed as explicit `render_pass` records: named inputs, output,
viewport, clear requirement, and callable work. `presentation_effects` remains a
small CPU-side settings value, while the renderer maps settings to fullscreen pass
uniforms. This prevents a global effects manager from owning scene state.

The lab demonstrates the workflow: scene content is rendered to a target, then a
presentation pass tone-maps it and applies vignette, grain, scanlines, barrel
curvature, and subtle RGB separation. The
procedural texture cube gives the effects a bright, moving subject. F12 writes a TGA
screenshot named `phony-phase6.tga` in the launch directory.

The current OpenGL 3.3 baseline includes constrained forward directional, point, and
spot lights, culling, transparent-draw sorting helpers, render targets, screenshots,
and tolerant visual snapshots. Advanced deferred/compute/PBR effects remain deferred
by policy, as do SSAO, SSR, and volumetrics: they need a measured visual/performance
case rather than a placeholder implementation.

Run the lab with `cmake --build --preset debug --target phony-lab` followed by
`./out/build/debug/lab/phony-lab`.
