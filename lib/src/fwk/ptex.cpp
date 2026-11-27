#include <phony/fwk/ptex.hpp>

#include <phony/asset_format/container.hpp>

#include <limits>
#include <stdexcept>

namespace phony {
namespace {

constexpr auto ptex_magic = asset_format::make_magic('P', 'T', 'E', 'X');
constexpr std::uint16_t ptex_version = 1;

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

} // namespace

void ptex::save(const std::filesystem::path& path) const {
   const auto byte_count = expected_pixel_count(width, height);
   if (pixels.size() != byte_count) throw std::invalid_argument("PTEX pixel data does not match dimensions");
   if (!valid(colour_space) || !valid(filter) || !valid(wrap)) throw std::invalid_argument("PTEX metadata is invalid");

   asset_format::writer output;
   output.write_u32(width);
   output.write_u32(height);
   output.write_u8(static_cast<std::uint8_t>(colour_space));
   output.write_u8(static_cast<std::uint8_t>(filter));
   output.write_u8(static_cast<std::uint8_t>(wrap));
   output.write_u8(0);
   output.write_u64(pixels.size());
   output.write_bytes(pixels);
   asset_format::write_container(path, ptex_magic, ptex_version, output.bytes());
}

ptex ptex::load(const std::filesystem::path& path) {
   const auto encoded = asset_format::read_container(path);
   asset_format::require_type(encoded, ptex_magic, ptex_version);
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
   const auto byte_count = input.read_u64();
   const auto expected = expected_pixel_count(result.width, result.height);
   if (byte_count != expected || byte_count > input.remaining()) throw std::runtime_error("invalid PTEX pixel data size");
   result.pixels = input.read_bytes(static_cast<std::size_t>(byte_count));
   input.require_finished();
   return result;
}

} // namespace phony
