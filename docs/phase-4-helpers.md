# Phase 4 helper-library decisions

Phase 4 provides header-only, deterministic helpers for math/geometry, caller-driven
animation, 2D camera and transitions, collision broad phase and navigation, event
delivery, CPU particles, and backend-neutral audio mixing policy.  They are included
from `phony/phony.hpp` and are covered by the unit suite.

Collision intentionally starts with layers/masks, overlap/sweep primitives, and a
spatial-hash grid broad phase.  A quadtree, BVH, and octree are deferred until a
profile proves that the grid is insufficient.  Navigation provides grid A*, smoothing,
and integration-cost flow fields.  Physics remains an integration concern: a future
game needing rigid-body simulation must wrap a maintained engine (Box2D/Jolt/Bullet),
not grow a local physics engine.

## Scripting and ECS evaluation

The current examples use small state/scene APIs and have no repeated composition or
runtime-authoring use case that justifies an ECS or scripting runtime.  Therefore no
Lua binding or ECS is shipped in Phase 4.  This is deliberate: adding either now would
expand the stable public surface without evidence it improves a game.

If a future example establishes that need, Lua integration must provide a sandbox,
stable/versioned bindings, and useful stack traces.  An ECS must coexist with the
existing state/scene APIs rather than replace their small-game ergonomics.
