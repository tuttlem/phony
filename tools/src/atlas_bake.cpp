#include "atlas_bake.hpp"
#include "tga_import.hpp"

#include <algorithm>
#include <cstddef>
#include <fstream>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>

namespace phony::tools {
namespace {
struct packed_image { std::string name; ptex image; std::uint32_t x{}; std::uint32_t y{}; };

std::string json_string(std::string_view value) {
   if (value.find_first_of("\\\"") != std::string_view::npos) throw std::invalid_argument("atlas input name contains unsupported JSON characters");
   return std::string(value);
}
}

void bake_atlas(const std::filesystem::path& texture_output, const std::filesystem::path& metadata_output,
                const std::vector<std::filesystem::path>& inputs) {
   if (inputs.empty()) throw std::invalid_argument("atlas requires at least one TGA input");
   std::vector<packed_image> images;
   std::set<std::string, std::less<>> names;
   std::uint64_t area{};
   std::uint32_t maximum_width{};
   for (const auto& input : inputs) {
      auto image = import_tga(input);
      const auto name = json_string(input.stem().string());
      if (!names.insert(name).second) throw std::invalid_argument("atlas input basenames must be unique: " + name);
      area += static_cast<std::uint64_t>(image.width + 2U) * (image.height + 2U);
      maximum_width = std::max(maximum_width, image.width + 2U);
      images.push_back({name, std::move(image), 0, 0});
   }
   std::uint32_t width = 1;
   while (width < maximum_width || static_cast<std::uint64_t>(width) * width < area) {
      if (width > 8192U) throw std::length_error("atlas source images are too large");
      width *= 2U;
   }
   std::uint32_t x = 1, y = 1, row_height{};
   for (auto& image : images) {
      if (x + image.image.width + 1U > width) { x = 1; y += row_height + 2U; row_height = 0; }
      image.x = x; image.y = y;
      x += image.image.width + 2U;
      row_height = std::max(row_height, image.image.height);
   }
   std::uint32_t height = 1;
   const auto required_height = y + row_height + 1U;
   while (height < required_height) height *= 2U;
   ptex atlas;
   atlas.width = width;
   atlas.height = height;
   atlas.colour_space = ptex_colour_space::srgb;
   atlas.filter = ptex_filter::linear_mipmap_linear;
   atlas.wrap = ptex_wrap::clamp_to_edge;
   atlas.pixels.resize(static_cast<std::size_t>(width) * height * 4U, std::byte{0});
   for (const auto& image : images) for (std::uint32_t row = 0; row < image.image.height; ++row) {
      const auto destination = (static_cast<std::size_t>(image.y + row) * width + image.x) * 4U;
      const auto source = static_cast<std::size_t>(row) * image.image.width * 4U;
      std::copy_n(image.image.pixels.begin() + static_cast<std::ptrdiff_t>(source), image.image.width * 4U,
                  atlas.pixels.begin() + static_cast<std::ptrdiff_t>(destination));
   }
   // Extrude each edge into the one-pixel gutter so linear filtering does not
   // sample transparent neighbours at sprite boundaries.
   for (const auto& image : images) {
      for (std::uint32_t row = 0; row < image.image.height; ++row) {
         const auto first = (static_cast<std::size_t>(image.y + row) * width + image.x) * 4U;
         const auto last = first + static_cast<std::size_t>(image.image.width - 1U) * 4U;
         std::copy_n(atlas.pixels.begin() + static_cast<std::ptrdiff_t>(first), 4U, atlas.pixels.begin() + static_cast<std::ptrdiff_t>(first - 4U));
         std::copy_n(atlas.pixels.begin() + static_cast<std::ptrdiff_t>(last), 4U, atlas.pixels.begin() + static_cast<std::ptrdiff_t>(last + 4U));
      }
      for (std::uint32_t column = 0; column < image.image.width + 2U; ++column) {
         const auto source_top = (static_cast<std::size_t>(image.y) * width + image.x - 1U + column) * 4U;
         const auto source_bottom = (static_cast<std::size_t>(image.y + image.image.height - 1U) * width + image.x - 1U + column) * 4U;
         std::copy_n(atlas.pixels.begin() + static_cast<std::ptrdiff_t>(source_top), 4U, atlas.pixels.begin() + static_cast<std::ptrdiff_t>(source_top - static_cast<std::size_t>(width) * 4U));
         std::copy_n(atlas.pixels.begin() + static_cast<std::ptrdiff_t>(source_bottom), 4U, atlas.pixels.begin() + static_cast<std::ptrdiff_t>(source_bottom + static_cast<std::size_t>(width) * 4U));
      }
   }
   atlas.generate_mipmaps();
   atlas.save(texture_output);

   std::ofstream output(metadata_output, std::ios::trunc);
   if (!output) throw std::runtime_error("unable to write atlas metadata: " + metadata_output.string());
   output << "{\n  \"frames\": {\n";
   for (std::size_t index = 0; index < images.size(); ++index) {
      const auto& image = images[index];
      output << "    \"" << image.name << "\": {\"frame\":{\"x\":" << image.x << ",\"y\":" << image.y
             << ",\"w\":" << image.image.width << ",\"h\":" << image.image.height
             << "},\"rotated\":false,\"trimmed\":false,\"spriteSourceSize\":{\"x\":0,\"y\":0,\"w\":"
             << image.image.width << ",\"h\":" << image.image.height << "},\"sourceSize\":{\"w\":"
             << image.image.width << ",\"h\":" << image.image.height << "}}" << (index + 1U == images.size() ? "\n" : ",\n");
   }
   output << "  }\n}\n";
   if (!output) throw std::runtime_error("unable to finish atlas metadata: " + metadata_output.string());
}
} // namespace phony::tools
