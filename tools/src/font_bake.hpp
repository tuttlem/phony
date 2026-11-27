#pragma once
#include <filesystem>
namespace phony::tools {
void bake_ascii_font(const std::filesystem::path& font_path, int point_size,
                     const std::filesystem::path& texture_output, const std::filesystem::path& metadata_output);
}
