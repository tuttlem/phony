#include <phony/fwk/assets.hpp>

#include <phony/fwk/resources.hpp>

#include <algorithm>
#include <stdexcept>

namespace phony {
asset_store::asset_store(std::filesystem::path root) : root_(std::move(root)) {
   if (root_.empty()) throw std::invalid_argument("asset root must not be empty");
   root_ = root_.lexically_normal();
}
const std::filesystem::path& asset_store::root() const noexcept { return root_; }
std::filesystem::path asset_store::resolve(std::string_view relative_path) const {
   return root_ / canonical_asset_path(relative_path);
}
std::vector<std::byte> asset_store::read(std::string_view relative_path) const {
   const auto relative = canonical_asset_path(relative_path);
   if (manifest_ && manifest_->find(relative) == nullptr) throw std::runtime_error("asset is not declared in the active manifest: " + relative);
   for (auto archive = archive_mounts_.rbegin(); archive != archive_mounts_.rend(); ++archive) {
      if (const auto* entry = archive->find(relative)) return entry->bytes;
   }
   for (auto directory = directory_mounts_.rbegin(); directory != directory_mounts_.rend(); ++directory) {
      const auto path = *directory / relative;
      std::error_code error;
      if (std::filesystem::is_regular_file(path, error)) return read_binary_file(path);
   }
   return read_binary_file(resolve(relative));
}
void asset_store::mount_directory(std::filesystem::path root) {
   if (root.empty()) throw std::invalid_argument("asset mount root must not be empty");
   directory_mounts_.push_back(root.lexically_normal());
}
void asset_store::mount_archive(asset_archive archive) { archive.validate(); archive_mounts_.push_back(std::move(archive)); }
void asset_store::clear_mounts() noexcept { directory_mounts_.clear(); archive_mounts_.clear(); }
void asset_store::set_manifest(asset_manifest manifest) { manifest.validate(); manifest_ = std::move(manifest); }
void asset_store::clear_manifest() noexcept { manifest_.reset(); }
bool asset_store::has_manifest() const noexcept { return manifest_.has_value(); }

asset_watcher::asset_watcher(std::filesystem::path root) : root_(std::move(root)) {
   if (root_.empty()) throw std::invalid_argument("asset watcher root must not be empty");
   root_ = root_.lexically_normal();
}
void asset_watcher::watch(std::string_view relative_path) {
   const auto path = canonical_asset_path(relative_path);
   const auto found = std::find_if(files_.begin(), files_.end(), [&path](const auto& value) { return value.path == path; });
   if (found != files_.end()) return;
   std::error_code error;
   const auto modified = std::filesystem::last_write_time(root_ / path, error);
   files_.push_back({path, error ? std::nullopt : std::optional{modified}});
}
void asset_watcher::unwatch(std::string_view relative_path) {
   const auto path = canonical_asset_path(relative_path);
   std::erase_if(files_, [&path](const auto& value) { return value.path == path; });
}
std::vector<std::string> asset_watcher::poll() {
   std::vector<std::string> changed;
   for (auto& file : files_) {
      std::error_code error;
      const auto modified = std::filesystem::last_write_time(root_ / file.path, error);
      const std::optional current = error ? std::nullopt : std::optional{modified};
      if (current != file.modified) {
         file.modified = current;
         changed.push_back(file.path);
      }
   }
   return changed;
}
} // namespace phony
