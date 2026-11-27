#pragma once

#include <cstdint>
#include <array>
#include <span>
#include <string_view>
#include <string>
#include <unordered_map>
#include <filesystem>
#include <vector>

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include <phony/fwk/gl_api.hpp>

namespace phony {

class shader_program {
 public:
   shader_program(gl_api& gl, std::string_view vertex_source, std::string_view fragment_source);
   [[nodiscard]] static shader_program from_files(gl_api& gl, const std::filesystem::path& vertex_path,
                                                   const std::filesystem::path& fragment_path,
                                                   const std::vector<std::string>& defines = {});
   ~shader_program();
   shader_program(const shader_program&) = delete;
   shader_program& operator=(const shader_program&) = delete;
   shader_program(shader_program&& other) noexcept;
   shader_program& operator=(shader_program&& other) noexcept;
   void use() const;
   void set_mat4(std::string_view name, const glm::mat4& value) const;
   void set_vec4(std::string_view name, const glm::vec4& value) const;
   void set_vec3(std::string_view name, const glm::vec3& value) const;
   void set_float(std::string_view name, float value) const;
   void set_int(std::string_view name, int value) const;
   void bind_uniform_block(std::string_view name, unsigned int binding) const;
   [[nodiscard]] GLuint name() const noexcept;
 private:
   [[nodiscard]] GLint uniform(std::string_view name) const;
   gl_api& gl_;
   GLuint name_{};
   mutable std::unordered_map<std::string, GLint> uniforms_;
};

struct mesh_vertex {
   glm::vec3 position{};
   glm::vec3 normal{};
   glm::vec2 uv{};
};

class indexed_mesh {
 public:
   indexed_mesh(gl_api& gl, std::span<const mesh_vertex> vertices, std::span<const std::uint32_t> indices);
   ~indexed_mesh();
   indexed_mesh(const indexed_mesh&) = delete;
   indexed_mesh& operator=(const indexed_mesh&) = delete;
   indexed_mesh(indexed_mesh&&) = delete;
   indexed_mesh& operator=(indexed_mesh&&) = delete;
   void draw() const;
   [[nodiscard]] std::size_t triangle_count() const noexcept;
 private:
   gl_api& gl_;
   GLuint vao_{};
   GLuint vertex_buffer_{};
   GLuint index_buffer_{};
   GLsizei index_count_{};
};

class renderer {
 public:
   explicit renderer(gl_api& gl);
   void set_viewport(int width, int height);
   void set_blend(bool enabled, bool premultiplied_alpha = true);
   void set_depth_test(bool enabled);
   void set_cull(bool enabled);
   void set_scissor(bool enabled, int x = 0, int y = 0, int width = 0, int height = 0);
   void bind_texture_2d(unsigned int unit, GLuint texture);
   // Use after raw GL or a specialised renderer changes bindings.
   void invalidate_bindings() noexcept;
   void validate(std::string_view boundary) const;
   void clear(const glm::vec4& colour, bool clear_depth = true);
   void draw(const shader_program& program, const indexed_mesh& mesh);
 private:
   gl_api& gl_;
   GLuint current_program_{};
   GLuint current_vao_{};
   std::array<GLuint, 16> textures_{};
   bool blend_enabled_{};
   bool depth_enabled_{};
   bool cull_enabled_{};
   bool scissor_enabled_{};
   int viewport_width_{};
   int viewport_height_{};
};

} // namespace phony
