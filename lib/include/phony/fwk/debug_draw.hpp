#pragma once

#include <algorithm>
#include <stdexcept>
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

#include <phony/fwk/sprite_batch.hpp>

namespace phony::debug_draw {

inline void filled_rect(sprite_batch& batch, GLuint texture, glm::vec2 position, glm::vec2 size, glm::vec4 colour,
                        float z = 0.0F, std::uint32_t sort_key = 0) {
   batch.submit({texture, position, size, {}, {0.0F, 0.0F, 1.0F, 1.0F}, colour, z, false, false, sort_key});
}

inline void rect(sprite_batch& batch, GLuint texture, glm::vec2 position, glm::vec2 size, float thickness,
                 glm::vec4 colour, float z = 0.0F, std::uint32_t sort_key = 0) {
   if (thickness <= 0.0F || size.x <= 0.0F || size.y <= 0.0F) throw std::invalid_argument("debug rectangle dimensions must be positive");
   const auto horizontal = glm::vec2(size.x, std::min(thickness, size.y));
   const auto vertical = glm::vec2(std::min(thickness, size.x), size.y);
   filled_rect(batch, texture, position, horizontal, colour, z, sort_key);
   filled_rect(batch, texture, {position.x, position.y + size.y - horizontal.y}, horizontal, colour, z, sort_key);
   filled_rect(batch, texture, position, vertical, colour, z, sort_key);
   filled_rect(batch, texture, {position.x + size.x - vertical.x, position.y}, vertical, colour, z, sort_key);
}

} // namespace phony::debug_draw
