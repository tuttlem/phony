#include <phony/fwk/ptex.hpp>

#include <phony/asset_format/container.hpp>

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace phony {
namespace {

constexpr auto ptex_magic = asset_format::make_magic('P', 'T', 'E', 'X');
constexpr std::uint16_t ptex_version = 2;

std::size_t expected_pixel_count(std::uint32_t width, std::uint32_t height) {
   if (width == 0 || height == 0) throw std::invalid_argument("PTEX dimensions must be positive");
   const auto pixels = static_cast<std::uint64_t>(width) * height;
   constexpr std::uint64_t channels = 4;
   if (pixels > std::numeric_limits<std::size_t>::max() / channels) {
      throw std::length_error("PTEX dimensions are too large");
   }
   return static_cast<std::size_t>(pixels * channels);
}

bool valid(ptex_colour_space value) { return value == ptex_colour_space::linear || value == ptex_colour_space::srgb; }
bool valid(ptex_filter value) {
   return value == ptex_filter::nearest || value == ptex_filter::linear || value == ptex_filter::linear_mipmap_linear;
}
bool valid(ptex_wrap value) { return value == ptex_wrap::clamp_to_edge || value == ptex_wrap::repeat; }

void validate_metadata(const ptex& value) {
   if (value.pixels.size() != expected_pixel_count(value.width, value.height)) {
      throw std::invalid_argument("PTEX pixel data does not match dimensions");
   }
   if (!valid(value.colour_space) || !valid(value.filter) || !valid(value.wrap)) {
      throw std::invalid_argument("PTEX metadata is invalid");
   }
   auto width = value.width;
   auto height = value.height;
   for (const auto& mip : value.mipmaps) {
      width = std::max(1U, width / 2U);
      height = std::max(1U, height / 2U);
      if (mip.size() != expected_pixel_count(width, height)) throw std::invalid_argument("PTEX mip data has an invalid size");
   }
   if (!value.mipmaps.empty() && (width != 1U || height != 1U)) throw std::invalid_argument("PTEX mip chain must end at 1x1");
}

ptex decode(asset_format::container encoded) {
   if (encoded.type != ptex_magic || (encoded.version != 1 && encoded.version != ptex_version)) {
      throw std::runtime_error("unsupported PTEX container version or type");
   }
   asset_format::reader input(encoded.payload);
   ptex result;
   result.width = input.read_u32();
   result.height = input.read_u32();
   result.colour_space = static_cast<ptex_colour_space>(input.read_u8());
   result.filter = static_cast<ptex_filter>(input.read_u8());
   result.wrap = static_cast<ptex_wrap>(input.read_u8());
   if (input.read_u8() != 0 || !valid(result.colour_space) || !valid(result.filter) || !valid(result.wrap)) {
      throw std::runtime_error("invalid PTEX metadata");
   }
   const auto levels = encoded.version == 1 ? 1U : input.read_u32();
   if (levels == 0 || levels > 32) throw std::runtime_error("invalid PTEX mip level count");
   auto width = result.width;
   auto height = result.height;
   for (std::uint32_t level = 0; level < levels; ++level) {
      const auto byte_count = input.read_u64();
      const auto expected = expected_pixel_count(width, height);
      if (byte_count != expected || byte_count > input.remaining()) throw std::runtime_error("invalid PTEX pixel data size");
      auto pixels = input.read_bytes(static_cast<std::size_t>(byte_count));
      if (level == 0) result.pixels = std::move(pixels);
      else result.mipmaps.push_back(std::move(pixels));
      if (width == 1 && height == 1 && level + 1U < levels) throw std::runtime_error("PTEX mip chain exceeds 1x1");
      width = std::max(1U, width / 2U);
      height = std::max(1U, height / 2U);
   }
   input.require_finished();
   validate_metadata(result);
   return result;
}

} // namespace

void ptex::save(const std::filesystem::path& path) const {
   validate_metadata(*this);

   asset_format::writer output;
   output.write_u32(width);
   output.write_u32(height);
   output.write_u8(static_cast<std::uint8_t>(colour_space));
   output.write_u8(static_cast<std::uint8_t>(filter));
   output.write_u8(static_cast<std::uint8_t>(wrap));
   output.write_u8(0);
   output.write_u32(static_cast<std::uint32_t>(mipmaps.size() + 1U));
   output.write_u64(pixels.size());
   output.write_bytes(pixels);
   for (const auto& mip : mipmaps) {
      output.write_u64(mip.size());
      output.write_bytes(mip);
   }
   asset_format::write_container(path, ptex_magic, ptex_version, output.bytes());
}

void ptex::generate_mipmaps() {
   if (pixels.size() != expected_pixel_count(width, height)) throw std::invalid_argument("PTEX pixel data does not match dimensions");
   mipmaps.clear();
   auto source = pixels;
   auto source_width = width;
   auto source_height = height;
   while (source_width != 1U || source_height != 1U) {
      const auto next_width = std::max(1U, source_width / 2U);
      const auto next_height = std::max(1U, source_height / 2U);
      std::vector<std::byte> next(expected_pixel_count(next_width, next_height));
      for (std::uint32_t y = 0; y < next_height; ++y) for (std::uint32_t x = 0; x < next_width; ++x) {
         for (std::uint32_t channel = 0; channel < 4; ++channel) {
            unsigned int total{};
            unsigned int samples{};
            for (std::uint32_t dy = 0; dy < 2; ++dy) for (std::uint32_t dx = 0; dx < 2; ++dx) {
               const auto sx = std::min(source_width - 1U, x * 2U + dx);
               const auto sy = std::min(source_height - 1U, y * 2U + dy);
               total += std::to_integer<unsigned int>(source[(static_cast<std::size_t>(sy) * source_width + sx) * 4U + channel]);
               ++samples;
            }
            next[(static_cast<std::size_t>(y) * next_width + x) * 4U + channel] = static_cast<std::byte>(total / samples);
         }
      }
      mipmaps.push_back(next);
      source = std::move(next);
      source_width = next_width;
      source_height = next_height;
   }
}

ptex ptex::load(const std::filesystem::path& path) {
   return decode(asset_format::read_container(path));
}

ptex ptex::load(std::span<const std::byte> bytes) {
   return decode(asset_format::read_container(bytes));
}

} // namespace phony
