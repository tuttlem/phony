#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace phony::tools {

// A sidecar records exactly the source files and conversion settings that
// produced a cooked asset. It is deliberately separate from the runtime asset
// so provenance never changes a release payload.
[[nodiscard]] std::vector<std::filesystem::path> gltf_dependencies(const std::filesystem::path& source);
[[nodiscard]] std::string make_provenance(std::string_view converter, std::string_view options,
                                          const std::vector<std::filesystem::path>& dependencies);
[[nodiscard]] bool is_up_to_date(const std::filesystem::path& output, std::string_view provenance);
void write_provenance(const std::filesystem::path& output, std::string_view provenance);

} // namespace phony::tools
