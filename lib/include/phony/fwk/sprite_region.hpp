#pragma once

#include <array>
#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

namespace phony {

struct panel_slice { glm::vec2 position{}; glm::vec2 size{}; glm::vec4 uv{}; };

struct sprite_region {
   glm::vec4 uv{0.0F, 0.0F, 1.0F, 1.0F};
   glm::vec2 frame_size{};
   glm::vec2 source_size{};
   glm::vec2 trim_offset{};
   bool rotated{};
   [[nodiscard]] std::vector<panel_slice> tile(glm::vec2 position, glm::vec2 size) const;
};

// TexturePacker-style JSON metadata for atlas regions. UVs are normalized from
// the supplied atlas dimensions; trimmed and rotated frame metadata is kept so
// callers can restore the original sprite geometry.
class sprite_atlas {
 public:
   [[nodiscard]] static sprite_atlas from_json(const std::filesystem::path& path, glm::ivec2 texture_size);
   [[nodiscard]] bool contains(std::string_view name) const noexcept;
   [[nodiscard]] const sprite_region& region(std::string_view name) const;
 private:
   std::unordered_map<std::string, sprite_region> regions_;
};

class nine_slice {
 public:
   nine_slice(sprite_region region, float left, float top, float right, float bottom);
   [[nodiscard]] std::array<panel_slice, 9> layout(glm::vec2 position, glm::vec2 size) const;
 private:
   sprite_region region_;
   float left_{};
   float top_{};
   float right_{};
   float bottom_{};
};

} // namespace phony
