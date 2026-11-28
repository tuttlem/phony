# Packaging recipes

Linux packages use CMake/Ninja outputs plus the cooked `lab/package/data` directory;
macOS app bundles place that directory in `Contents/Resources`; Windows archives place
it adjacent to the executable. Do not ship source TGA/WAV/glTF/font inputs.

Before a release: run debug and ASan tests, validate packaged assets with
`phony-tools validate`, include `LICENSE`, third-party notices, an SBOM, changelog,
and semantic version/migration notes. The existing release policy defines public API
deprecation after 1.0.
