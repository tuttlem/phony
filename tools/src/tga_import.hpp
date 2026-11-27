#pragma once

#include <filesystem>

#include <phony/fwk/ptex.hpp>

namespace phony::tools {

[[nodiscard]] ptex import_tga(const std::filesystem::path& path);

} // namespace phony::tools
