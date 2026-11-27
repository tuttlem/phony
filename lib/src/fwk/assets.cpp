#include <phony/fwk/assets.hpp>

#include <phony/fwk/resources.hpp>

#include <stdexcept>

namespace phony {
asset_store::asset_store(std::filesystem::path root) : root_(std::move(root)) {
   if (root_.empty()) throw std::invalid_argument("asset root must not be empty");
   root_ = root_.lexically_normal();
}
const std::filesystem::path& asset_store::root() const noexcept { return root_; }
std::filesystem::path asset_store::resolve(std::string_view relative_path) const {
   const auto relative = std::filesystem::path(relative_path).lexically_normal();
   if (relative.empty() || relative.is_absolute()) throw std::invalid_argument("asset path must be a non-empty relative path");
   for (const auto& component : relative) {
      if (component == "..") throw std::invalid_argument("asset path must not escape the asset root");
   }
   return root_ / relative;
}
std::vector<std::byte> asset_store::read(std::string_view relative_path) const {
   return read_binary_file(resolve(relative_path));
}
} // namespace phony
