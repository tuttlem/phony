#include <phony/fwk/psnd.hpp>

#include <phony/asset_format/container.hpp>

#include <fstream>
#include <limits>
#include <span>
#include <stdexcept>

namespace phony {
namespace {

constexpr auto psnd_magic = asset_format::make_magic('P', 'S', 'N', 'D');
constexpr std::uint16_t psnd_version = 1;
constexpr std::size_t wav_header_size = 12;

std::uint32_t read_u32_le(std::span<const std::byte> bytes, std::size_t offset) {
   return static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(bytes[offset])) |
          static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(bytes[offset + 1U])) << 8U |
          static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(bytes[offset + 2U])) << 16U |
          static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(bytes[offset + 3U])) << 24U;
}

std::vector<std::byte> read_file(const std::filesystem::path& path) {
   std::ifstream input(path, std::ios::binary | std::ios::ate);
   if (!input) throw std::runtime_error("unable to open WAV: " + path.string());
   const auto size = input.tellg();
   if (size < 0 || static_cast<std::uintmax_t>(size) > std::numeric_limits<std::size_t>::max()) {
      throw std::runtime_error("unable to read WAV size: " + path.string());
   }
   std::vector<std::byte> bytes(static_cast<std::size_t>(size));
   input.seekg(0);
   if (!bytes.empty() && !input.read(reinterpret_cast<char*>(bytes.data()), size)) {
      throw std::runtime_error("unable to read WAV: " + path.string());
   }
   return bytes;
}

bool matches(std::span<const std::byte> bytes, std::size_t offset, const char* text) {
   return bytes.size() >= offset + 4 && bytes[offset] == static_cast<std::byte>(text[0]) &&
          bytes[offset + 1] == static_cast<std::byte>(text[1]) && bytes[offset + 2] == static_cast<std::byte>(text[2]) &&
          bytes[offset + 3] == static_cast<std::byte>(text[3]);
}

psnd decode(asset_format::container encoded) {
   asset_format::require_type(encoded, psnd_magic, psnd_version);
   asset_format::reader input(encoded.payload);
   const auto size = input.read_u64();
   if (size > input.remaining()) throw std::runtime_error("invalid PSND payload size");
   psnd result;
   result.wav = input.read_bytes(static_cast<std::size_t>(size));
   input.require_finished();
   result.validate();
   return result;
}

} // namespace

void psnd::validate() const {
   if (wav.size() < wav_header_size || !matches(wav, 0, "RIFF") || !matches(wav, 8, "WAVE")) {
      throw std::invalid_argument("PSND payload is not a RIFF/WAVE file");
   }
   const auto declared_size = static_cast<std::uint64_t>(read_u32_le(wav, 4)) + 8U;
   if (declared_size != wav.size()) throw std::invalid_argument("PSND RIFF size does not match its payload");
   bool has_format = false;
   bool has_data = false;
   std::size_t offset = wav_header_size;
   while (offset < wav.size()) {
      if (wav.size() - offset < 8U) throw std::invalid_argument("PSND has a truncated WAV chunk header");
      const auto chunk_size = read_u32_le(wav, offset + 4U);
      const auto data_offset = offset + 8U;
      if (chunk_size > wav.size() - data_offset) throw std::invalid_argument("PSND has a truncated WAV chunk");
      if (matches(wav, offset, "fmt ")) {
         if (chunk_size < 16U) throw std::invalid_argument("PSND WAV fmt chunk is too small");
         has_format = true;
      } else if (matches(wav, offset, "data")) {
         has_data = true;
      }
      const auto padded_size = static_cast<std::size_t>(chunk_size) + (chunk_size & 1U);
      if (padded_size > wav.size() - data_offset) throw std::invalid_argument("PSND has an invalid WAV chunk alignment");
      offset = data_offset + padded_size;
   }
   if (!has_format || !has_data) throw std::invalid_argument("PSND WAV payload requires fmt and data chunks");
}

void psnd::save(const std::filesystem::path& path) const {
   validate();
   asset_format::writer output;
   output.write_u64(wav.size());
   output.write_bytes(wav);
   asset_format::write_container(path, psnd_magic, psnd_version, output.bytes());
}

psnd psnd::load(const std::filesystem::path& path) {
   return decode(asset_format::read_container(path));
}
psnd psnd::load(std::span<const std::byte> bytes) { return decode(asset_format::read_container(bytes)); }

psnd psnd::from_wav(const std::filesystem::path& path) {
   psnd result;
   result.wav = read_file(path);
   result.validate();
   return result;
}

} // namespace phony
