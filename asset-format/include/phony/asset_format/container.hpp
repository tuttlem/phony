#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace phony::asset_format {

using magic = std::array<std::byte, 4>;

[[nodiscard]] constexpr magic make_magic(char first, char second, char third, char fourth) noexcept {
   return {static_cast<std::byte>(first), static_cast<std::byte>(second),
           static_cast<std::byte>(third), static_cast<std::byte>(fourth)};
}

class writer {
 public:
   void write_u8(std::uint8_t value);
   void write_u16(std::uint16_t value);
   void write_u32(std::uint32_t value);
   void write_i32(std::int32_t value);
   void write_u64(std::uint64_t value);
   void write_f32(float value);
   void write_bytes(std::span<const std::byte> bytes);
   void write_string(const std::string& value);
   [[nodiscard]] const std::vector<std::byte>& bytes() const noexcept;

 private:
   std::vector<std::byte> bytes_;
};

class reader {
 public:
   explicit reader(std::span<const std::byte> bytes);

   [[nodiscard]] std::uint8_t read_u8();
   [[nodiscard]] std::uint16_t read_u16();
   [[nodiscard]] std::uint32_t read_u32();
   [[nodiscard]] std::int32_t read_i32();
   [[nodiscard]] std::uint64_t read_u64();
   [[nodiscard]] float read_f32();
   [[nodiscard]] std::vector<std::byte> read_bytes(std::size_t count);
   [[nodiscard]] std::string read_string();
   [[nodiscard]] std::size_t remaining() const noexcept;
   void require_finished() const;

 private:
   [[nodiscard]] std::span<const std::byte> take(std::size_t count);
   std::span<const std::byte> bytes_;
   std::size_t offset_{};
};

struct container {
   magic type{};
   std::uint16_t version{};
   std::vector<std::byte> payload;
};

void write_container(const std::filesystem::path& path, magic type, std::uint16_t version,
                     std::span<const std::byte> payload);
[[nodiscard]] container read_container(const std::filesystem::path& path);
[[nodiscard]] container read_container(std::span<const std::byte> bytes);
void require_type(const container& value, magic expected_type, std::uint16_t supported_version);

} // namespace phony::asset_format
