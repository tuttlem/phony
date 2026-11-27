#include "tga_import.hpp"

#include <array>
#include <fstream>
#include <limits>
#include <span>
#include <stdexcept>

namespace phony::tools {
namespace {

std::uint16_t read_u16(const std::array<std::byte, 18>& header, std::size_t offset) {
   return static_cast<std::uint16_t>(std::to_integer<std::uint8_t>(header[offset])) |
          static_cast<std::uint16_t>(std::to_integer<std::uint8_t>(header[offset + 1])) << 8U;
}

void read_exact(std::ifstream& input, std::span<std::byte> bytes) {
   input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
   if (!input) throw std::runtime_error("TGA data is truncated");
}

} // namespace

ptex import_tga(const std::filesystem::path& path) {
   std::ifstream input(path, std::ios::binary);
   if (!input) throw std::runtime_error("unable to open TGA: " + path.string());

   std::array<std::byte, 18> header{};
   read_exact(input, header);
   const auto id_length = std::to_integer<std::uint8_t>(header[0]);
   const auto colour_map_type = std::to_integer<std::uint8_t>(header[1]);
   const auto image_type = std::to_integer<std::uint8_t>(header[2]);
   const auto width = read_u16(header, 12);
   const auto height = read_u16(header, 14);
   const auto bits_per_pixel = std::to_integer<std::uint8_t>(header[16]);
   const auto descriptor = std::to_integer<std::uint8_t>(header[17]);
   if (colour_map_type != 0 || (image_type != 2 && image_type != 10) || width == 0 || height == 0 ||
       (bits_per_pixel != 24 && bits_per_pixel != 32) || (descriptor & 0x10U) != 0U) {
      throw std::runtime_error("TGA must be a true-colour 24-bit or 32-bit image without right-to-left pixels");
   }
   input.ignore(id_length);
   if (!input) throw std::runtime_error("TGA image ID is truncated");

   const auto pixel_count = static_cast<std::uint64_t>(width) * height;
   if (pixel_count > std::numeric_limits<std::size_t>::max() / 4U) throw std::runtime_error("TGA is too large");
   const auto total_pixels = static_cast<std::size_t>(pixel_count);
   ptex result;
   result.width = width;
   result.height = height;
   result.colour_space = ptex_colour_space::srgb;
   result.filter = ptex_filter::linear_mipmap_linear;
   result.wrap = ptex_wrap::repeat;
   result.pixels.resize(total_pixels * 4U);

   const auto source_bytes = static_cast<std::size_t>(bits_per_pixel / 8U);
   const bool top_origin = (descriptor & 0x20U) != 0U;
   std::size_t pixel_index{};
   const auto destination_index = [width, height, top_origin](std::size_t source_index) {
      const auto row = source_index / width;
      const auto column = source_index % width;
      return (top_origin ? static_cast<std::size_t>(height - 1U) - row : row) * width + column;
   };
   const auto append_pixel = [&input, &result, &pixel_index, source_bytes, &destination_index] {
      std::array<std::byte, 4> bgr{};
      read_exact(input, std::span(bgr.data(), source_bytes));
      const auto destination = destination_index(pixel_index) * 4U;
      result.pixels[destination] = bgr[2];
      result.pixels[destination + 1] = bgr[1];
      result.pixels[destination + 2] = bgr[0];
      result.pixels[destination + 3] = source_bytes == 4U ? bgr[3] : std::byte{0xFF};
      ++pixel_index;
   };
   const auto append_repeated_pixel = [&input, &result, &pixel_index, source_bytes, &destination_index](std::size_t count) {
      std::array<std::byte, 4> bgr{};
      read_exact(input, std::span(bgr.data(), source_bytes));
      for (std::size_t index = 0; index < count; ++index) {
         const auto destination = destination_index(pixel_index++) * 4U;
         result.pixels[destination] = bgr[2];
         result.pixels[destination + 1] = bgr[1];
         result.pixels[destination + 2] = bgr[0];
         result.pixels[destination + 3] = source_bytes == 4U ? bgr[3] : std::byte{0xFF};
      }
   };

   while (pixel_index < total_pixels) {
      if (image_type == 2) {
         append_pixel();
         continue;
      }
      std::byte packet{};
      read_exact(input, std::span(&packet, 1));
      const auto count = static_cast<std::size_t>(std::to_integer<std::uint8_t>(packet) & 0x7FU) + 1U;
      if (count > total_pixels - pixel_index) throw std::runtime_error("TGA RLE packet exceeds image bounds");
      if ((std::to_integer<std::uint8_t>(packet) & 0x80U) != 0U) append_repeated_pixel(count);
      else for (std::size_t index = 0; index < count; ++index) append_pixel();
   }
   result.generate_mipmaps();
   return result;
}

} // namespace phony::tools
