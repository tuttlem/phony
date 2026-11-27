#include <phony/asset_format/container.hpp>

#include <bit>
#include <fstream>
#include <limits>
#include <stdexcept>

namespace phony::asset_format {
namespace {

constexpr std::uint16_t container_header_size = 24;

[[noreturn]] void malformed(const char* detail) { throw std::runtime_error(std::string("invalid asset container: ") + detail); }

std::uint32_t checksum(std::span<const std::byte> bytes) noexcept {
   std::uint32_t value = 0xFFFFFFFFU;
   for (const auto byte : bytes) {
      value ^= std::to_integer<std::uint8_t>(byte);
      for (int bit = 0; bit < 8; ++bit) value = (value >> 1U) ^ ((value & 1U) == 0U ? 0U : 0xEDB88320U);
   }
   return ~value;
}

void write_file(const std::filesystem::path& path, std::span<const std::byte> bytes) {
   std::ofstream file(path, std::ios::binary | std::ios::trunc);
   if (!file) throw std::runtime_error("unable to write asset container: " + path.string());
   file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
   if (!file) throw std::runtime_error("unable to write asset container: " + path.string());
}

std::vector<std::byte> read_file(const std::filesystem::path& path) {
   std::ifstream file(path, std::ios::binary | std::ios::ate);
   if (!file) throw std::runtime_error("unable to open asset container: " + path.string());
   const auto size = file.tellg();
   if (size < 0) throw std::runtime_error("unable to read asset container size: " + path.string());
   const auto byte_count = static_cast<std::uintmax_t>(size);
   if (byte_count > std::numeric_limits<std::size_t>::max()) malformed("file is too large");
   std::vector<std::byte> bytes(static_cast<std::size_t>(byte_count));
   file.seekg(0);
   if (!bytes.empty() && !file.read(reinterpret_cast<char*>(bytes.data()), size)) {
      throw std::runtime_error("unable to read asset container: " + path.string());
   }
   return bytes;
}

} // namespace

void writer::write_u8(std::uint8_t value) { bytes_.push_back(static_cast<std::byte>(value)); }
void writer::write_u16(std::uint16_t value) {
   write_u8(static_cast<std::uint8_t>(value));
   write_u8(static_cast<std::uint8_t>(value >> 8U));
}
void writer::write_u32(std::uint32_t value) {
   for (unsigned int shift = 0; shift < 32; shift += 8) write_u8(static_cast<std::uint8_t>(value >> shift));
}
void writer::write_i32(std::int32_t value) { write_u32(std::bit_cast<std::uint32_t>(value)); }
void writer::write_u64(std::uint64_t value) {
   for (unsigned int shift = 0; shift < 64; shift += 8) write_u8(static_cast<std::uint8_t>(value >> shift));
}
void writer::write_f32(float value) { write_u32(std::bit_cast<std::uint32_t>(value)); }
void writer::write_bytes(std::span<const std::byte> bytes) { bytes_.insert(bytes_.end(), bytes.begin(), bytes.end()); }
void writer::write_string(const std::string& value) {
   if (value.size() > std::numeric_limits<std::uint32_t>::max()) throw std::length_error("asset string is too large");
   write_u32(static_cast<std::uint32_t>(value.size()));
   write_bytes(std::as_bytes(std::span(value.data(), value.size())));
}
const std::vector<std::byte>& writer::bytes() const noexcept { return bytes_; }

reader::reader(std::span<const std::byte> bytes) : bytes_(bytes) {}
std::span<const std::byte> reader::take(std::size_t count) {
   if (count > remaining()) malformed("truncated payload");
   const auto result = bytes_.subspan(offset_, count);
   offset_ += count;
   return result;
}
std::uint8_t reader::read_u8() { return std::to_integer<std::uint8_t>(take(1).front()); }
std::uint16_t reader::read_u16() {
   const auto bytes = take(2);
   const auto low = static_cast<std::uint16_t>(std::to_integer<std::uint8_t>(bytes[0]));
   const auto high = static_cast<std::uint16_t>(std::to_integer<std::uint8_t>(bytes[1]));
   return static_cast<std::uint16_t>(low | static_cast<std::uint16_t>(high << 8U));
}
std::uint32_t reader::read_u32() {
   const auto bytes = take(4);
   std::uint32_t value{};
   for (unsigned int index = 0; index < 4; ++index) value |= static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(bytes[index])) << (index * 8U);
   return value;
}
std::int32_t reader::read_i32() { return std::bit_cast<std::int32_t>(read_u32()); }
std::uint64_t reader::read_u64() {
   const auto bytes = take(8);
   std::uint64_t value{};
   for (unsigned int index = 0; index < 8; ++index) value |= static_cast<std::uint64_t>(std::to_integer<std::uint8_t>(bytes[index])) << (index * 8U);
   return value;
}
float reader::read_f32() { return std::bit_cast<float>(read_u32()); }
std::vector<std::byte> reader::read_bytes(std::size_t count) {
   const auto bytes = take(count);
   return {bytes.begin(), bytes.end()};
}
std::string reader::read_string() {
   const auto count = read_u32();
   if (count > remaining()) malformed("string exceeds payload");
   const auto bytes = take(count);
   return {reinterpret_cast<const char*>(bytes.data()), bytes.size()};
}
std::size_t reader::remaining() const noexcept { return bytes_.size() - offset_; }
void reader::require_finished() const { if (remaining() != 0) malformed("unexpected trailing payload"); }

void write_container(const std::filesystem::path& path, magic type, std::uint16_t version,
                     std::span<const std::byte> payload) {
   writer encoded;
   encoded.write_bytes(type);
   encoded.write_u16(version);
   encoded.write_u16(container_header_size);
   encoded.write_u64(payload.size());
   encoded.write_u32(checksum(payload));
   encoded.write_u32(0);
   encoded.write_bytes(payload);
   write_file(path, encoded.bytes());
}

container read_container(const std::filesystem::path& path) {
   const auto bytes = read_file(path);
   return read_container(bytes);
}

container read_container(std::span<const std::byte> bytes) {
   if (bytes.size() < container_header_size) malformed("header is truncated");
   reader decoded(bytes);
   container result;
   const auto type = decoded.read_bytes(result.type.size());
   std::copy(type.begin(), type.end(), result.type.begin());
   result.version = decoded.read_u16();
   const auto header_size = decoded.read_u16();
   const auto payload_size = decoded.read_u64();
   const auto expected_checksum = decoded.read_u32();
   const auto reserved = decoded.read_u32();
   if (header_size != container_header_size || reserved != 0) malformed("unsupported header");
   if (payload_size != decoded.remaining()) malformed("payload size mismatch");
   result.payload = decoded.read_bytes(decoded.remaining());
   if (checksum(result.payload) != expected_checksum) malformed("checksum mismatch");
   return result;
}

void require_type(const container& value, magic expected_type, std::uint16_t supported_version) {
   if (value.type != expected_type) malformed("unexpected type");
   if (value.version != supported_version) malformed("unsupported version");
}

} // namespace phony::asset_format
