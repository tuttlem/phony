#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace phony {

enum class asset_type : std::uint8_t { texture = 1, mesh = 2, sound = 3, skeleton = 4, animation = 5 };

struct asset_manifest_entry {
   std::string path;
   asset_type type{};
   friend bool operator==(const asset_manifest_entry&, const asset_manifest_entry&) = default;
};

[[nodiscard]] std::string canonical_asset_path(std::string_view path);
[[nodiscard]] bool is_valid_asset_type(asset_type value) noexcept;

class asset_manifest {
 public:
   std::vector<asset_manifest_entry> entries;

   void save(const std::filesystem::path& path) const;
   [[nodiscard]] static asset_manifest load(const std::filesystem::path& path);
   [[nodiscard]] const asset_manifest_entry* find(std::string_view path) const noexcept;
   void validate() const;
};

struct asset_archive_entry {
   asset_manifest_entry asset;
   std::vector<std::byte> bytes;
   friend bool operator==(const asset_archive_entry&, const asset_archive_entry&) = default;
};

class asset_archive {
 public:
   std::vector<asset_archive_entry> entries;

   void save(const std::filesystem::path& path) const;
   [[nodiscard]] static asset_archive load(const std::filesystem::path& path);
   [[nodiscard]] const asset_archive_entry* find(std::string_view path) const noexcept;
   void validate() const;
};

// Deliberately polling-based: it works on the supported platforms without
// hiding OS-specific watcher semantics behind the runtime API.
class asset_watcher {
 public:
   explicit asset_watcher(std::filesystem::path root = ".");
   void watch(std::string_view relative_path);
   void unwatch(std::string_view relative_path);
   [[nodiscard]] std::vector<std::string> poll();
 private:
   struct watched_file {
      std::string path;
      std::optional<std::filesystem::file_time_type> modified;
   };
   std::filesystem::path root_;
   std::vector<watched_file> files_;
};

// Runtime-facing asset boundary. A manifest is optional during development;
// packaged builds can install one to reject undeclared or escaping asset paths.
class asset_store {
 public:
   explicit asset_store(std::filesystem::path root = ".");
   [[nodiscard]] const std::filesystem::path& root() const noexcept;
   [[nodiscard]] std::filesystem::path resolve(std::string_view relative_path) const;
   [[nodiscard]] std::vector<std::byte> read(std::string_view relative_path) const;
   void mount_directory(std::filesystem::path root);
   void mount_archive(asset_archive archive);
   void clear_mounts() noexcept;
   void set_manifest(asset_manifest manifest);
   void clear_manifest() noexcept;
   [[nodiscard]] bool has_manifest() const noexcept;
 private:
   std::filesystem::path root_;
   std::vector<std::filesystem::path> directory_mounts_;
   std::vector<asset_archive> archive_mounts_;
   std::optional<asset_manifest> manifest_;
};

} // namespace phony
