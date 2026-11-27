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

} // namespace

void psnd::validate() const {
   if (wav.size() < wav_header_size || !matches(wav, 0, "RIFF") || !matches(wav, 8, "WAVE")) {
      throw std::invalid_argument("PSND payload is not a RIFF/WAVE file");
   }
}

void psnd::save(const std::filesystem::path& path) const {
   validate();
   asset_format::writer output;
   output.write_u64(wav.size());
   output.write_bytes(wav);
   asset_format::write_container(path, psnd_magic, psnd_version, output.bytes());
}

psnd psnd::load(const std::filesystem::path& path) {
   const auto encoded = asset_format::read_container(path);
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

psnd psnd::from_wav(const std::filesystem::path& path) {
   psnd result;
   result.wav = read_file(path);
   result.validate();
   return result;
}

} // namespace phony
