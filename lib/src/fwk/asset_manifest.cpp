#include <phony/fwk/assets.hpp>
#include <phony/fwk/pmesh.hpp>
#include <phony/fwk/psnd.hpp>
#include <phony/fwk/pskel.hpp>
#include <phony/fwk/panim.hpp>
#include <phony/fwk/ptex.hpp>

#include <phony/asset_format/container.hpp>

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace phony {
namespace {

constexpr auto manifest_magic = asset_format::make_magic('P', 'M', 'A', 'N');
constexpr auto archive_magic = asset_format::make_magic('P', 'A', 'K', '0');
constexpr std::uint16_t manifest_version = 1;
constexpr std::uint16_t archive_version = 1;
constexpr std::uint32_t maximum_manifest_entries = 1U << 20U;

} // namespace

std::string canonical_asset_path(std::string_view path) {
   const auto value = std::filesystem::path(path).lexically_normal();
   if (value.empty() || value.is_absolute()) throw std::invalid_argument("asset path must be a non-empty relative path");
   for (const auto& component : value) {
      if (component == "..") throw std::invalid_argument("asset path must not escape the asset root");
   }
   const auto result = value.generic_string();
   if (result == ".") throw std::invalid_argument("asset path must name a file");
   return result;
}

bool is_valid_asset_type(asset_type value) noexcept {
   return value == asset_type::texture || value == asset_type::mesh || value == asset_type::sound ||
          value == asset_type::skeleton || value == asset_type::animation;
}

void asset_manifest::validate() const {
   if (entries.size() > maximum_manifest_entries) throw std::length_error("asset manifest has too many entries");
   std::string previous;
   for (const auto& entry : entries) {
      if (!is_valid_asset_type(entry.type)) throw std::invalid_argument("asset manifest has an unknown asset type");
      const auto path = canonical_asset_path(entry.path);
      if (path != entry.path) throw std::invalid_argument("asset manifest paths must be canonical");
      if (!previous.empty() && previous >= entry.path) throw std::invalid_argument("asset manifest paths must be unique and sorted");
      previous = entry.path;
   }
}

void asset_archive::validate() const {
   if (entries.size() > maximum_manifest_entries) throw std::length_error("asset archive has too many entries");
   std::string previous;
   for (const auto& entry : entries) {
      if (!is_valid_asset_type(entry.asset.type)) throw std::invalid_argument("asset archive has an unknown asset type");
      const auto path = canonical_asset_path(entry.asset.path);
      if (path != entry.asset.path) throw std::invalid_argument("asset archive paths must be canonical");
      if (!previous.empty() && previous >= entry.asset.path) throw std::invalid_argument("asset archive paths must be unique and sorted");
      switch (entry.asset.type) {
      case asset_type::texture: static_cast<void>(ptex::load(entry.bytes)); break;
      case asset_type::mesh: static_cast<void>(pmesh::load(entry.bytes)); break;
      case asset_type::sound: static_cast<void>(psnd::load(entry.bytes)); break;
      case asset_type::skeleton: static_cast<void>(pskel::load(entry.bytes)); break;
      case asset_type::animation: static_cast<void>(panim::load(entry.bytes)); break;
      }
      previous = entry.asset.path;
   }
}

void asset_archive::save(const std::filesystem::path& path) const {
   validate();
   asset_format::writer output;
   output.write_u32(static_cast<std::uint32_t>(entries.size()));
   for (const auto& entry : entries) {
      output.write_string(entry.asset.path);
      output.write_u8(static_cast<std::uint8_t>(entry.asset.type));
      output.write_u64(entry.bytes.size());
      output.write_bytes(entry.bytes);
   }
   asset_format::write_container(path, archive_magic, archive_version, output.bytes());
}

asset_archive asset_archive::load(const std::filesystem::path& path) {
   const auto encoded = asset_format::read_container(path);
   asset_format::require_type(encoded, archive_magic, archive_version);
   asset_format::reader input(encoded.payload);
   const auto count = input.read_u32();
   if (count > maximum_manifest_entries || count > input.remaining() / (sizeof(std::uint32_t) + sizeof(std::uint8_t) + sizeof(std::uint64_t))) {
      throw std::runtime_error("invalid asset archive entry count");
   }
   asset_archive result;
   result.entries.reserve(count);
   for (std::uint32_t index = 0; index < count; ++index) {
      asset_archive_entry entry;
      entry.asset.path = input.read_string();
      entry.asset.type = static_cast<asset_type>(input.read_u8());
      const auto size = input.read_u64();
      if (size > input.remaining()) throw std::runtime_error("invalid asset archive entry size");
      entry.bytes = input.read_bytes(static_cast<std::size_t>(size));
      result.entries.push_back(std::move(entry));
   }
   input.require_finished();
   result.validate();
   return result;
}

const asset_archive_entry* asset_archive::find(std::string_view path) const noexcept {
   const auto found = std::lower_bound(entries.begin(), entries.end(), path,
                                       [](const asset_archive_entry& entry, std::string_view value) { return entry.asset.path < value; });
   return found != entries.end() && found->asset.path == path ? &*found : nullptr;
}

void asset_manifest::save(const std::filesystem::path& path) const {
   validate();
   asset_format::writer output;
   output.write_u32(static_cast<std::uint32_t>(entries.size()));
   for (const auto& entry : entries) {
      output.write_string(entry.path);
      output.write_u8(static_cast<std::uint8_t>(entry.type));
   }
   asset_format::write_container(path, manifest_magic, manifest_version, output.bytes());
}

asset_manifest asset_manifest::load(const std::filesystem::path& path) {
   const auto encoded = asset_format::read_container(path);
   asset_format::require_type(encoded, manifest_magic, manifest_version);
   asset_format::reader input(encoded.payload);
   const auto count = input.read_u32();
   if (count > maximum_manifest_entries || count > input.remaining() / (sizeof(std::uint32_t) + sizeof(std::uint8_t))) {
      throw std::runtime_error("invalid asset manifest entry count");
   }
   asset_manifest result;
   result.entries.reserve(count);
   for (std::uint32_t index = 0; index < count; ++index) {
      auto entry_path = input.read_string();
      const auto type = static_cast<asset_type>(input.read_u8());
      result.entries.push_back({std::move(entry_path), type});
   }
   input.require_finished();
   result.validate();
   return result;
}

const asset_manifest_entry* asset_manifest::find(std::string_view path) const noexcept {
   const auto found = std::lower_bound(entries.begin(), entries.end(), path,
                                       [](const asset_manifest_entry& entry, std::string_view value) { return entry.path < value; });
   return found != entries.end() && found->path == path ? &*found : nullptr;
}

} // namespace phony
