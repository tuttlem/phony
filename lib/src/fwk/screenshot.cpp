#include <phony/fwk/screenshot.hpp>

#include <glad/gl.h>

#include <array>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <vector>

namespace phony {
namespace {
std::size_t byte_count(int width, int height) {
   if (width <= 0 || height <= 0) throw std::invalid_argument("screenshot dimensions must be positive");
   const auto pixels = static_cast<std::uint64_t>(width) * static_cast<std::uint64_t>(height);
   if (pixels > std::numeric_limits<std::size_t>::max() / 4U) throw std::length_error("screenshot is too large");
   return static_cast<std::size_t>(pixels * 4U);
}
}

void write_tga_screenshot(const std::filesystem::path& path, int width, int height, std::span<const std::byte> rgba) {
   const auto size = byte_count(width, height);
   if (rgba.size() != size) throw std::invalid_argument("screenshot RGBA data does not match dimensions");
   if (width > std::numeric_limits<std::uint16_t>::max() || height > std::numeric_limits<std::uint16_t>::max()) {
      throw std::invalid_argument("screenshot dimensions exceed TGA limits");
   }
   std::ofstream output(path, std::ios::binary | std::ios::trunc);
   if (!output) throw std::runtime_error("unable to write screenshot: " + path.string());
   std::array<std::byte, 18> header{};
   header[2] = std::byte{2}; // uncompressed true colour
   header[12] = static_cast<std::byte>(width & 0xFF);
   header[13] = static_cast<std::byte>((width >> 8) & 0xFF);
   header[14] = static_cast<std::byte>(height & 0xFF);
   header[15] = static_cast<std::byte>((height >> 8) & 0xFF);
   header[16] = std::byte{32};
   header[17] = std::byte{8}; // alpha bits, bottom-left origin to match OpenGL
   output.write(reinterpret_cast<const char*>(header.data()), static_cast<std::streamsize>(header.size()));
   for (std::size_t offset = 0; offset < rgba.size(); offset += 4U) {
      const std::array bgra = {rgba[offset + 2U], rgba[offset + 1U], rgba[offset], rgba[offset + 3U]};
      output.write(reinterpret_cast<const char*>(bgra.data()), static_cast<std::streamsize>(bgra.size()));
   }
   if (!output) throw std::runtime_error("unable to finish screenshot: " + path.string());
}

void capture_framebuffer_tga(const std::filesystem::path& path, int width, int height) {
   std::vector<std::byte> pixels(byte_count(width, height));
   GLint prior_alignment{};
   glGetIntegerv(GL_PACK_ALIGNMENT, &prior_alignment);
   glPixelStorei(GL_PACK_ALIGNMENT, 1);
   glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
   glPixelStorei(GL_PACK_ALIGNMENT, prior_alignment);
   write_tga_screenshot(path, width, height, pixels);
}
} // namespace phony
