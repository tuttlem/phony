# Phony tools

This directory will contain offline asset importers, validators, packers, and
inspectors. Tools consume authoring formats and emit versioned cooked assets;
the runtime library must not depend on this directory.
# Phony tools

`phony-tools cook input.gltf output.pmesh` imports GLB/glTF mesh data and writes
the cooked PMESH runtime format.
