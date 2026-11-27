#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <vector>

namespace phony {

enum class ptex_colour_space : std::uint8_t { linear = 0, srgb = 1 };
enum class ptex_filter : std::uint8_t { nearest = 0, linear = 1, linear_mipmap_linear = 2 };
enum class ptex_wrap : std::uint8_t { clamp_to_edge = 0, repeat = 1 };

// PTEX is the cooked runtime texture payload. Pixels are tightly packed RGBA8
// and always originate from an authoring-format converter, never a runtime decoder.
struct ptex {
   std::uint32_t width{};
   std::uint32_t height{};
   ptex_colour_space colour_space{ptex_colour_space::srgb};
   ptex_filter filter{ptex_filter::linear};
   ptex_wrap wrap{ptex_wrap::repeat};
   std::vector<std::byte> pixels;
   // Additional levels, largest to smallest. `pixels` is always mip level 0.
   std::vector<std::vector<std::byte>> mipmaps;

   void generate_mipmaps();
   void save(const std::filesystem::path& path) const;
   [[nodiscard]] static ptex load(const std::filesystem::path& path);
   [[nodiscard]] static ptex load(std::span<const std::byte> bytes);
};

} // namespace phony
