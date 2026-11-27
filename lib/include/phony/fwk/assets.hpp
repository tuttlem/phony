#pragma once

#include <filesystem>
#include <string_view>
#include <vector>

namespace phony {

// Runtime-facing asset boundary. Cooked-format loaders can build on this in Phase 3.
class asset_store {
 public:
   explicit asset_store(std::filesystem::path root = ".");
   [[nodiscard]] const std::filesystem::path& root() const noexcept;
   [[nodiscard]] std::filesystem::path resolve(std::string_view relative_path) const;
   [[nodiscard]] std::vector<std::byte> read(std::string_view relative_path) const;
 private:
   std::filesystem::path root_;
};

} // namespace phony
