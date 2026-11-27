# Release policy

Before 1.0, Phony may change public APIs as the runtime and cooked-asset
pipeline are established. Breaking changes must be called out in the changelog
and migration notes.

After 1.0, releases follow semantic versioning. Public APIs are deprecated for
at least one minor release before removal where practical. Release artefacts
must include dependency notices and validated packaged assets.

## Cooked content

Release packages contain only declared native cooked assets and manifests or
archives; authoring sources (TGA, WAV, glTF/GLB, font sources, and project
metadata) are excluded by default. Native containers never implement a custom
compression codec. Any compression proposal must use an established library,
record measured package-size/load-time/memory trade-offs for target platforms,
and retain a validated uncompressed fallback until those measurements justify
shipping it.
