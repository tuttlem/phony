#pragma once

#include <cstddef>
#include <filesystem>
#include <span>

namespace phony {

// Writes a 32-bit, bottom-left-origin TGA. Keeping this small encoder in the
// runtime avoids authoring-image dependencies in shipped builds.
void write_tga_screenshot(const std::filesystem::path& path, int width, int height, std::span<const std::byte> rgba);
void capture_framebuffer_tga(const std::filesystem::path& path, int width, int height);

} // namespace phony
