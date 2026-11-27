#pragma once

#include <filesystem>
#include <vector>

namespace phony::tools {

void bake_atlas(const std::filesystem::path& texture_output, const std::filesystem::path& metadata_output,
                const std::vector<std::filesystem::path>& inputs);

} // namespace phony::tools
