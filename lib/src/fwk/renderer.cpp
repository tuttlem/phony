#include <phony/fwk/renderer.hpp>
#include <phony/fwk/shader_source.hpp>

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace phony {
namespace {
GLuint compile(gl_api& gl, GLenum type, std::string_view source) {
   const GLuint shader = gl.create_shader(type);
   const auto* source_text = source.data();
   const GLint length = static_cast<GLint>(source.size());
   gl.shader_source(shader, 1, &source_text, &length);
   gl.compile_shader(shader);
   GLint compiled = GL_FALSE;
   gl.get_shader_iv(shader, GL_COMPILE_STATUS, &compiled);
   if (compiled == GL_TRUE) return shader;
   GLint size = 0;
   gl.get_shader_iv(shader, GL_INFO_LOG_LENGTH, &size);
   std::vector<char> message(static_cast<std::size_t>(size > 1 ? size : 1));
   gl.get_shader_info_log(shader, size, nullptr, message.data());
   gl.delete_shader(shader);
   throw std::runtime_error("Shader compilation failed: " + std::string(message.data()));
}
} // namespace

shader_program::shader_program(gl_api& gl, std::string_view vertex_source, std::string_view fragment_source) : gl_(gl) {
   const GLuint vertex = compile(gl_, GL_VERTEX_SHADER, vertex_source);
   const GLuint fragment = compile(gl_, GL_FRAGMENT_SHADER, fragment_source);
   try {
      name_ = gl_.create_program();
      gl_.attach_shader(name_, vertex);
      gl_.attach_shader(name_, fragment);
      gl_.link_program(name_);
      GLint linked = GL_FALSE;
      gl_.get_program_iv(name_, GL_LINK_STATUS, &linked);
      if (linked != GL_TRUE) {
         GLint size = 0;
         gl_.get_program_iv(name_, GL_INFO_LOG_LENGTH, &size);
         std::vector<char> message(static_cast<std::size_t>(size > 1 ? size : 1));
         gl_.get_program_info_log(name_, size, nullptr, message.data());
         throw std::runtime_error("Shader link failed: " + std::string(message.data()));
      }
   } catch (...) {
      if (name_ != 0) gl_.delete_program(name_);
      gl_.delete_shader(vertex);
      gl_.delete_shader(fragment);
      throw;
   }
   gl_.delete_shader(vertex);
   gl_.delete_shader(fragment);
}
shader_program::~shader_program() { if (name_ != 0) gl_.delete_program(name_); }
shader_program shader_program::from_files(gl_api& gl, const std::filesystem::path& vertex_path,
                                          const std::filesystem::path& fragment_path,
                                          const std::vector<std::string>& defines) {
   return {gl, shader_source::load(vertex_path, defines), shader_source::load(fragment_path, defines)};
}
shader_program::shader_program(shader_program&& other) noexcept : gl_(other.gl_), name_(other.name_), uniforms_(std::move(other.uniforms_)) {
   other.name_ = 0;
}
shader_program& shader_program::operator=(shader_program&& other) noexcept {
   if (this != &other) {
      if (name_ != 0) gl_.delete_program(name_);
      // Programs cannot migrate between GL contexts; assigning across contexts is programmer error.
      if (&gl_ != &other.gl_) std::terminate();
      name_ = other.name_;
      uniforms_ = std::move(other.uniforms_);
      other.name_ = 0;
   }
   return *this;
}
void shader_program::use() const { gl_.use_program(name_); }
GLint shader_program::uniform(std::string_view name) const {
   const std::string null_terminated(name);
   if (const auto found = uniforms_.find(null_terminated); found != uniforms_.end()) return found->second;
   const GLint location = gl_.get_uniform_location(name_, null_terminated.c_str());
   uniforms_.emplace(null_terminated, location);
   return location;
}
void shader_program::set_mat4(std::string_view name, const glm::mat4& value) const {
   use();
   const GLint location = uniform(name);
   if (location >= 0) gl_.uniform_matrix_4fv(location, 1, GL_FALSE, &value[0][0]);
}
void shader_program::set_vec4(std::string_view name, const glm::vec4& value) const {
   use();
   const GLint location = uniform(name);
   if (location >= 0) gl_.uniform_4f(location, value.x, value.y, value.z, value.w);
}
void shader_program::set_vec3(std::string_view name, const glm::vec3& value) const {
   use(); const GLint location = uniform(name);
   if (location >= 0) gl_.uniform_3f(location, value.x, value.y, value.z);
}
void shader_program::set_float(std::string_view name, float value) const {
   use(); const GLint location = uniform(name);
   if (location >= 0) gl_.uniform_1f(location, value);
}
void shader_program::set_int(std::string_view name, int value) const {
   use();
   const GLint location = uniform(name);
   if (location >= 0) gl_.uniform_1i(location, value);
}
void shader_program::bind_uniform_block(std::string_view name, unsigned int binding) const {
   const std::string owned(name);
   const auto index = gl_.get_uniform_block_index(name_, owned.c_str());
   if (index == GL_INVALID_INDEX) throw std::invalid_argument("shader uniform block not found: " + owned);
   gl_.uniform_block_binding(name_, index, binding);
}
GLuint shader_program::name() const noexcept { return name_; }

indexed_mesh::indexed_mesh(gl_api& gl, std::span<const mesh_vertex> vertices, std::span<const std::uint32_t> indices) : gl_(gl) {
   if (vertices.empty() || indices.empty() || indices.size() % 3 != 0 ||
       indices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max())) {
      throw std::invalid_argument("indexed_mesh requires non-empty triangle indices");
   }
   gl_.gen_vertex_arrays(1, &vao_);
   gl_.gen_buffers(1, &vertex_buffer_);
   gl_.gen_buffers(1, &index_buffer_);
   gl_.bind_vertex_array(vao_);
   gl_.bind_buffer(GL_ARRAY_BUFFER, vertex_buffer_);
   gl_.buffer_data(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size_bytes()), vertices.data(), GL_STATIC_DRAW);
   gl_.bind_buffer(GL_ELEMENT_ARRAY_BUFFER, index_buffer_);
   gl_.buffer_data(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size_bytes()), indices.data(), GL_STATIC_DRAW);
   gl_.enable_vertex_attrib_array(0);
   gl_.vertex_attrib_pointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(mesh_vertex), reinterpret_cast<void*>(offsetof(mesh_vertex, position)));
   gl_.enable_vertex_attrib_array(1);
   gl_.vertex_attrib_pointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(mesh_vertex), reinterpret_cast<void*>(offsetof(mesh_vertex, normal)));
   gl_.enable_vertex_attrib_array(2);
   gl_.vertex_attrib_pointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(mesh_vertex), reinterpret_cast<void*>(offsetof(mesh_vertex, uv)));
   gl_.bind_vertex_array(0);
   index_count_ = static_cast<GLsizei>(indices.size());
}
indexed_mesh::~indexed_mesh() {
   if (index_buffer_ != 0) gl_.delete_buffers(1, &index_buffer_);
   if (vertex_buffer_ != 0) gl_.delete_buffers(1, &vertex_buffer_);
   if (vao_ != 0) gl_.delete_vertex_arrays(1, &vao_);
}
void indexed_mesh::draw() const {
   gl_.bind_vertex_array(vao_);
   glDrawElements(GL_TRIANGLES, index_count_, GL_UNSIGNED_INT, nullptr);
}
std::size_t indexed_mesh::triangle_count() const noexcept { return static_cast<std::size_t>(index_count_) / 3U; }

renderer::renderer(gl_api& gl) : gl_(gl) {}
void renderer::set_viewport(int width, int height) {
   if (width <= 0 || height <= 0) return;
   if (viewport_width_ == width && viewport_height_ == height) return;
   glViewport(0, 0, width, height);
   viewport_width_ = width;
   viewport_height_ = height;
}
void renderer::set_blend(bool enabled, bool premultiplied_alpha) {
   if (blend_enabled_ != enabled) {
      if (enabled) glEnable(GL_BLEND); else glDisable(GL_BLEND);
      blend_enabled_ = enabled;
   }
   if (enabled) glBlendFunc(premultiplied_alpha ? GL_ONE : GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}
void renderer::set_depth_test(bool enabled) {
   if (depth_enabled_ == enabled) return;
   if (enabled) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
   depth_enabled_ = enabled;
}
void renderer::set_cull(bool enabled) {
   if (cull_enabled_ == enabled) return;
   if (enabled) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
   cull_enabled_ = enabled;
}
void renderer::set_scissor(bool enabled, int x, int y, int width, int height) {
   if (scissor_enabled_ != enabled) {
      if (enabled) glEnable(GL_SCISSOR_TEST); else glDisable(GL_SCISSOR_TEST);
      scissor_enabled_ = enabled;
   }
   if (enabled) glScissor(x, y, width, height);
}
void renderer::bind_texture_2d(unsigned int unit, GLuint texture) {
   if (unit >= textures_.size()) throw std::out_of_range("texture unit exceeds renderer cache");
   if (textures_[unit] == texture) return;
   gl_.active_texture(GL_TEXTURE0 + unit);
   glBindTexture(GL_TEXTURE_2D, texture);
   textures_[unit] = texture;
}
void renderer::invalidate_bindings() noexcept {
   current_program_ = 0;
   current_vao_ = 0;
   textures_.fill(0);
}
void renderer::validate(std::string_view boundary) const {
   const GLenum error = glGetError();
   if (error != GL_NO_ERROR) throw std::runtime_error("OpenGL error " + std::to_string(error) + " at " + std::string(boundary));
}
void renderer::clear(const glm::vec4& colour, bool clear_depth) {
   glClearColor(colour.r, colour.g, colour.b, colour.a);
   glClear(GL_COLOR_BUFFER_BIT | (clear_depth ? GL_DEPTH_BUFFER_BIT : 0));
}
void renderer::draw(const shader_program& program, const indexed_mesh& mesh) {
   if (current_program_ != program.name()) { program.use(); current_program_ = program.name(); }
   mesh.draw();
   current_vao_ = 0;
}
} // namespace phony
