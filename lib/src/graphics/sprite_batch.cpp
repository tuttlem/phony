#include <phony/fwk/sprite_batch.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace phony {
sprite_batch::sprite_batch(gl_api& gl) : gl_(gl) {
   gl_.gen_vertex_arrays(1, &vao_);
   gl_.gen_buffers(1, &vertex_buffer_);
   gl_.gen_buffers(1, &index_buffer_);
   gl_.bind_vertex_array(vao_);
   gl_.bind_buffer(GL_ARRAY_BUFFER, vertex_buffer_);
   gl_.bind_buffer(GL_ELEMENT_ARRAY_BUFFER, index_buffer_);
   gl_.enable_vertex_attrib_array(0);
   gl_.vertex_attrib_pointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(vertex), reinterpret_cast<void*>(offsetof(vertex, position)));
   gl_.enable_vertex_attrib_array(1);
   gl_.vertex_attrib_pointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(vertex), reinterpret_cast<void*>(offsetof(vertex, uv)));
   gl_.enable_vertex_attrib_array(2);
   gl_.vertex_attrib_pointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(vertex), reinterpret_cast<void*>(offsetof(vertex, colour)));
   gl_.bind_vertex_array(0);
}
sprite_batch::~sprite_batch() {
   if (index_buffer_ != 0) gl_.delete_buffers(1, &index_buffer_);
   if (vertex_buffer_ != 0) gl_.delete_buffers(1, &vertex_buffer_);
   if (vao_ != 0) gl_.delete_vertex_arrays(1, &vao_);
}
void sprite_batch::begin(const glm::mat4& projection) { projection_ = projection; sprites_.clear(); }
void sprite_batch::set_clip(int x, int y, int width, int height) {
   if (width < 0 || height < 0) throw std::invalid_argument("sprite clip dimensions must not be negative");
   clipped_ = true;
   clip_x_ = x;
   clip_y_ = y;
   clip_width_ = width;
   clip_height_ = height;
}
void sprite_batch::clear_clip() { clipped_ = false; }
void sprite_batch::submit(sprite value) {
   if (value.texture == 0 || value.size.x <= 0.0F || value.size.y <= 0.0F) throw std::invalid_argument("sprite requires texture and positive size");
   sprites_.push_back(value);
}
sprite_batch_result sprite_batch::flush(renderer& renderer, shader_program& program, const material_binder& bind_material) {
   sprite_batch_result result{};
   if (sprites_.empty()) return result;
   if (sprites_.size() > static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max() / 4U)) {
      throw std::overflow_error("too many sprites in batch");
   }
   std::stable_sort(sprites_.begin(), sprites_.end(), [](const sprite& left, const sprite& right) {
      if (left.sort_key != right.sort_key) return left.sort_key < right.sort_key;
      if (left.material_key != right.material_key) return left.material_key < right.material_key;
      return left.texture < right.texture;
   });
   std::vector<vertex> vertices;
   std::vector<std::uint32_t> indices;
   vertices.reserve(sprites_.size() * 4U);
   indices.reserve(sprites_.size() * 6U);
   for (const auto& value : sprites_) {
      const auto base = static_cast<std::uint32_t>(vertices.size());
      const float left = value.position.x - value.pivot.x * value.size.x;
      const float top = value.position.y - value.pivot.y * value.size.y;
      const float right = left + value.size.x;
      const float bottom = top + value.size.y;
      const float u0 = value.flip_x ? value.uv.z : value.uv.x;
      const float u1 = value.flip_x ? value.uv.x : value.uv.z;
      const float v0 = value.flip_y ? value.uv.w : value.uv.y;
      const float v1 = value.flip_y ? value.uv.y : value.uv.w;
      const std::array<glm::vec2, 4> texcoords = value.rotate_90_cw
          ? std::array<glm::vec2, 4>{{{u0, v1}, {u0, v0}, {u1, v0}, {u1, v1}}}
          : std::array<glm::vec2, 4>{{{u0, v0}, {u1, v0}, {u1, v1}, {u0, v1}}};
      std::array<glm::vec2, 4> positions{{{left, top}, {right, top}, {right, bottom}, {left, bottom}}};
      if (value.rotation_radians != 0.0F) {
         const glm::vec2 centre = value.position;
         const float cosine = std::cos(value.rotation_radians);
         const float sine = std::sin(value.rotation_radians);
         for (auto& position : positions) {
            const glm::vec2 relative = position - centre;
            position = centre + glm::vec2{relative.x * cosine - relative.y * sine,
                                          relative.x * sine + relative.y * cosine};
         }
      }
      vertices.insert(vertices.end(), {{ {positions[0].x, positions[0].y, value.z}, texcoords[0], value.colour },
                                       {{positions[1].x, positions[1].y, value.z}, texcoords[1], value.colour },
                                       {{positions[2].x, positions[2].y, value.z}, texcoords[2], value.colour },
                                       {{positions[3].x, positions[3].y, value.z}, texcoords[3], value.colour }});
      indices.insert(indices.end(), {base, base + 1U, base + 2U, base + 2U, base + 3U, base});
   }
   gl_.bind_vertex_array(vao_);
   gl_.bind_buffer(GL_ARRAY_BUFFER, vertex_buffer_);
   gl_.buffer_data(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(vertex)), vertices.data(), GL_DYNAMIC_DRAW);
   gl_.bind_buffer(GL_ELEMENT_ARRAY_BUFFER, index_buffer_);
   gl_.buffer_data(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size() * sizeof(std::uint32_t)), indices.data(), GL_DYNAMIC_DRAW);
   program.set_mat4("u_projection", projection_);
   program.set_int("u_texture", 0);
   // Sprite textures (including SDL_ttf glyph atlases) use straight alpha.
   // Premultiplied blending leaks the atlas's white RGB through zero-alpha
   // glyph padding, which presents as opaque rectangular text backgrounds.
   renderer.set_blend(true, false);
   if (clipped_) renderer.set_scissor(true, clip_x_, clip_y_, clip_width_, clip_height_);
   std::size_t first_sprite = 0;
   while (first_sprite < sprites_.size()) {
      if (bind_material && (first_sprite == 0 || sprites_[first_sprite].material_key != sprites_[first_sprite - 1U].material_key)) {
         bind_material(sprites_[first_sprite].material_key);
         ++result.material_binds;
      }
      const GLuint texture = sprites_[first_sprite].texture;
      std::size_t last_sprite = first_sprite + 1U;
      while (last_sprite < sprites_.size() && sprites_[last_sprite].texture == texture &&
             sprites_[last_sprite].sort_key == sprites_[first_sprite].sort_key &&
             sprites_[last_sprite].material_key == sprites_[first_sprite].material_key) ++last_sprite;
      renderer.bind_texture_2d(0, texture);
      const auto index_offset = first_sprite * 6U * sizeof(std::uint32_t);
      const auto index_count = static_cast<GLsizei>((last_sprite - first_sprite) * 6U);
      glDrawElements(GL_TRIANGLES, index_count, GL_UNSIGNED_INT, reinterpret_cast<void*>(index_offset));
      ++result.draw_calls;
      ++result.flushes;
      result.triangles += (last_sprite - first_sprite) * 2U;
      first_sprite = last_sprite;
   }
   gl_.bind_vertex_array(0);
   if (clipped_) renderer.set_scissor(false);
   return result;
}
} // namespace phony
