#pragma once

#include <cstdint>
#include <functional>
#include <vector>

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

#include <phony/fwk/renderer.hpp>

namespace phony {

struct sprite {
   GLuint texture{};
   glm::vec2 position{};
   glm::vec2 size{1.0F, 1.0F};
   glm::vec2 pivot{};
   glm::vec4 uv{0.0F, 0.0F, 1.0F, 1.0F};
   glm::vec4 colour{1.0F}; // premultiplied alpha
   float z{};
   bool flip_x{};
   bool flip_y{};
   std::uint32_t sort_key{};
   std::uint32_t material_key{};
   bool rotate_90_cw{};
   // Clockwise in screen coordinates (where positive Y points downward).
   // Rotation occurs about position (use pivot {0.5F, 0.5F} for a centred sprite).
   float rotation_radians{};
};

struct sprite_batch_result {
   std::size_t draw_calls{};
   std::size_t triangles{};
   std::size_t flushes{};
   std::size_t material_binds{};
};

class sprite_batch {
 public:
   using material_binder = std::function<void(std::uint32_t)>;
   explicit sprite_batch(gl_api& gl);
   ~sprite_batch();
   sprite_batch(const sprite_batch&) = delete;
   sprite_batch& operator=(const sprite_batch&) = delete;
   void begin(const glm::mat4& projection);
   void set_clip(int x, int y, int width, int height);
   void clear_clip();
   void submit(sprite value);
   [[nodiscard]] sprite_batch_result flush(renderer& renderer, shader_program& program, const material_binder& bind_material = {});
 private:
   struct vertex { glm::vec3 position; glm::vec2 uv; glm::vec4 colour; };
   gl_api& gl_;
   GLuint vao_{};
   GLuint vertex_buffer_{};
   GLuint index_buffer_{};
   glm::mat4 projection_{1.0F};
   bool clipped_{};
   int clip_x_{};
   int clip_y_{};
   int clip_width_{};
   int clip_height_{};
   std::vector<sprite> sprites_;
};

} // namespace phony
