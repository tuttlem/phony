# Visual snapshot policy

Visual snapshots are tolerant comparisons, not bit-exact GPU conformance tests.
`image_snapshot_close` supports a per-pixel colour tolerance and an allowed failed
pixel fraction. Baselines must state driver, renderer, resolution, and tolerance.

Use software/offscreen OpenGL when practical for startup smoke tests. Hardware GPU
snapshots are advisory across vendors unless a pinned driver/container is used.
