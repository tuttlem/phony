#include <phony/fwk/gpu_resources.hpp>
#include <phony/fwk/ptex.hpp>

#include <limits>
#include <stdexcept>

namespace phony {
namespace {
GLint internal_format(texture_format format) {
   switch (format) {
   case texture_format::rgba8: return GL_RGBA8;
   case texture_format::srgb8_alpha8: return GL_SRGB8_ALPHA8;
   case texture_format::depth24: return GL_DEPTH_COMPONENT24;
   }
   return GL_RGBA8;
}
GLenum external_format(texture_format format) { return format == texture_format::depth24 ? GL_DEPTH_COMPONENT : GL_RGBA; }
GLint filter_value(texture_filter filter) {
   switch (filter) {
   case texture_filter::nearest: return GL_NEAREST;
   case texture_filter::linear: return GL_LINEAR;
   case texture_filter::linear_mipmap_linear: return GL_LINEAR_MIPMAP_LINEAR;
   }
   return GL_LINEAR;
}
GLint wrap_value(texture_wrap wrap) { return wrap == texture_wrap::repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE; }
} // namespace

gpu_buffer::gpu_buffer(gl_api& gl, GLenum target, std::span<const std::byte> data, GLenum usage) : gl_(&gl), target_(target) {
   gl_->gen_buffers(1, &name_);
   bind();
   gl_->buffer_data(target_, static_cast<GLsizeiptr>(data.size_bytes()), data.data(), usage);
}
gpu_buffer::~gpu_buffer() { if (name_ != 0) gl_->delete_buffers(1, &name_); }
gpu_buffer::gpu_buffer(gpu_buffer&& other) noexcept : gl_(other.gl_), target_(other.target_), name_(other.name_) { other.name_ = 0; }
gpu_buffer& gpu_buffer::operator=(gpu_buffer&& other) noexcept {
   if (this != &other) { if (name_ != 0) gl_->delete_buffers(1, &name_); gl_ = other.gl_; target_ = other.target_; name_ = other.name_; other.name_ = 0; }
   return *this;
}
void gpu_buffer::bind() const { gl_->bind_buffer(target_, name_); }
GLuint gpu_buffer::name() const noexcept { return name_; }

uniform_buffer::uniform_buffer(gl_api& gl, std::size_t size, GLenum usage) : gl_(&gl), size_(size) {
   if (size == 0) throw std::invalid_argument("uniform buffer size must be positive");
   gl_->gen_buffers(1, &name_);
   gl_->bind_buffer(GL_UNIFORM_BUFFER, name_);
   gl_->buffer_data(GL_UNIFORM_BUFFER, static_cast<GLsizeiptr>(size_), nullptr, usage);
}
uniform_buffer::~uniform_buffer() { reset(); }
uniform_buffer::uniform_buffer(uniform_buffer&& other) noexcept : gl_(other.gl_), name_(other.name_), size_(other.size_) {
   other.name_ = 0; other.size_ = 0;
}
uniform_buffer& uniform_buffer::operator=(uniform_buffer&& other) noexcept {
   if (this != &other) { reset(); gl_ = other.gl_; name_ = other.name_; size_ = other.size_; other.name_ = 0; other.size_ = 0; }
   return *this;
}
void uniform_buffer::reset() noexcept { if (name_ != 0) gl_->delete_buffers(1, &name_); name_ = 0; size_ = 0; }
void uniform_buffer::update(std::span<const std::byte> data, std::size_t offset) {
   if (offset > size_ || data.size_bytes() > size_ - offset) throw std::out_of_range("uniform buffer update exceeds allocation");
   gl_->bind_buffer(GL_UNIFORM_BUFFER, name_);
   gl_->buffer_sub_data(GL_UNIFORM_BUFFER, static_cast<GLintptr>(offset), static_cast<GLsizeiptr>(data.size_bytes()), data.data());
}
void uniform_buffer::bind(unsigned int binding) const { gl_->bind_buffer_base(GL_UNIFORM_BUFFER, binding, name_); }
std::size_t uniform_buffer::size() const noexcept { return size_; }

vertex_array::vertex_array(gl_api& gl) : gl_(&gl) { gl_->gen_vertex_arrays(1, &name_); }
vertex_array::~vertex_array() { if (name_ != 0) gl_->delete_vertex_arrays(1, &name_); }
vertex_array::vertex_array(vertex_array&& other) noexcept : gl_(other.gl_), name_(other.name_) { other.name_ = 0; }
vertex_array& vertex_array::operator=(vertex_array&& other) noexcept {
   if (this != &other) { if (name_ != 0) gl_->delete_vertex_arrays(1, &name_); gl_ = other.gl_; name_ = other.name_; other.name_ = 0; }
   return *this;
}
void vertex_array::bind() const { gl_->bind_vertex_array(name_); }
GLuint vertex_array::name() const noexcept { return name_; }

texture_2d::texture_2d(gl_api& gl, int width, int height, texture_format format, std::span<const std::byte> pixels)
    : gl_(&gl), width_(width), height_(height) {
   if (width <= 0 || height <= 0) throw std::invalid_argument("texture_2d dimensions must be positive");
   glGenTextures(1, &name_);
   glBindTexture(GL_TEXTURE_2D, name_);
   glTexImage2D(GL_TEXTURE_2D, 0, internal_format(format), width, height, 0, external_format(format), GL_UNSIGNED_BYTE,
                pixels.empty() ? nullptr : pixels.data());
   set_filter(texture_filter::linear);
   set_wrap(texture_wrap::clamp_to_edge);
}
texture_2d::~texture_2d() { reset(); }
texture_2d::texture_2d(texture_2d&& other) noexcept
    : gl_(other.gl_), name_(other.name_), width_(other.width_), height_(other.height_) { other.name_ = 0; }
texture_2d& texture_2d::operator=(texture_2d&& other) noexcept {
   if (this != &other) { reset(); gl_ = other.gl_; name_ = other.name_; width_ = other.width_; height_ = other.height_; other.name_ = 0; }
   return *this;
}
texture_2d texture_2d::from_ptex(gl_api& gl, const std::filesystem::path& path) {
   const auto source = ptex::load(path);
   if (source.width > static_cast<std::uint32_t>(std::numeric_limits<int>::max()) ||
       source.height > static_cast<std::uint32_t>(std::numeric_limits<int>::max())) {
      throw std::runtime_error("PTEX dimensions exceed OpenGL limits");
   }
   texture_2d texture(gl, static_cast<int>(source.width), static_cast<int>(source.height),
                      source.colour_space == ptex_colour_space::srgb ? texture_format::srgb8_alpha8 : texture_format::rgba8,
                      source.pixels);
   auto upload_mips = [&texture, &source] {
      texture.bind(0);
      auto width = source.width;
      auto height = source.height;
      for (std::size_t level = 0; level < source.mipmaps.size(); ++level) {
         width = std::max(1U, width / 2U); height = std::max(1U, height / 2U);
         glTexImage2D(GL_TEXTURE_2D, static_cast<GLint>(level + 1U), source.colour_space == ptex_colour_space::srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8, static_cast<GLsizei>(width), static_cast<GLsizei>(height), 0,
                      GL_RGBA, GL_UNSIGNED_BYTE, source.mipmaps[level].data());
      }
   };
   upload_mips();
   switch (source.filter) {
   case ptex_filter::nearest: texture.set_filter(texture_filter::nearest); break;
   case ptex_filter::linear: texture.set_filter(texture_filter::linear); break;
   case ptex_filter::linear_mipmap_linear:
      if (source.mipmaps.empty()) texture.generate_mipmaps();
      texture.set_filter(texture_filter::linear_mipmap_linear);
      break;
   }
   texture.set_wrap(source.wrap == ptex_wrap::repeat ? texture_wrap::repeat : texture_wrap::clamp_to_edge);
   return texture;
}
texture_2d texture_2d::from_ptex(gl_api& gl, std::span<const std::byte> bytes) {
   const auto source = ptex::load(bytes);
   if (source.width > static_cast<std::uint32_t>(std::numeric_limits<int>::max()) ||
       source.height > static_cast<std::uint32_t>(std::numeric_limits<int>::max())) {
      throw std::runtime_error("PTEX dimensions exceed OpenGL limits");
   }
   texture_2d texture(gl, static_cast<int>(source.width), static_cast<int>(source.height),
                      source.colour_space == ptex_colour_space::srgb ? texture_format::srgb8_alpha8 : texture_format::rgba8,
                      source.pixels);
   auto upload_mips = [&texture, &source] {
      texture.bind(0);
      auto width = source.width;
      auto height = source.height;
      for (std::size_t level = 0; level < source.mipmaps.size(); ++level) {
         width = std::max(1U, width / 2U); height = std::max(1U, height / 2U);
         glTexImage2D(GL_TEXTURE_2D, static_cast<GLint>(level + 1U), source.colour_space == ptex_colour_space::srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8, static_cast<GLsizei>(width), static_cast<GLsizei>(height), 0,
                      GL_RGBA, GL_UNSIGNED_BYTE, source.mipmaps[level].data());
      }
   };
   upload_mips();
   switch (source.filter) {
   case ptex_filter::nearest: texture.set_filter(texture_filter::nearest); break;
   case ptex_filter::linear: texture.set_filter(texture_filter::linear); break;
   case ptex_filter::linear_mipmap_linear:
      if (source.mipmaps.empty()) texture.generate_mipmaps();
      texture.set_filter(texture_filter::linear_mipmap_linear);
      break;
   }
   texture.set_wrap(source.wrap == ptex_wrap::repeat ? texture_wrap::repeat : texture_wrap::clamp_to_edge);
   return texture;
}
void texture_2d::reset() noexcept { if (name_ != 0) glDeleteTextures(1, &name_); name_ = 0; }
void texture_2d::set_filter(texture_filter filter) {
   glBindTexture(GL_TEXTURE_2D, name_);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter_value(filter));
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter == texture_filter::nearest ? GL_NEAREST : GL_LINEAR);
}
void texture_2d::set_wrap(texture_wrap wrap) {
   glBindTexture(GL_TEXTURE_2D, name_);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap_value(wrap));
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap_value(wrap));
}
void texture_2d::generate_mipmaps() {
   glBindTexture(GL_TEXTURE_2D, name_);
   gl_->generate_mipmap(GL_TEXTURE_2D);
}
void texture_2d::bind(unsigned int unit) const { gl_->active_texture(GL_TEXTURE0 + unit); glBindTexture(GL_TEXTURE_2D, name_); }
GLuint texture_2d::name() const noexcept { return name_; }
int texture_2d::width() const noexcept { return width_; }
int texture_2d::height() const noexcept { return height_; }

cube_map::cube_map(gl_api& gl, int width, int height, texture_format format) : gl_(&gl) {
   if (width <= 0 || height <= 0) throw std::invalid_argument("cube_map dimensions must be positive");
   glGenTextures(1, &name_);
   glBindTexture(GL_TEXTURE_CUBE_MAP, name_);
   for (unsigned int face = 0; face < 6; ++face) {
      glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, internal_format(format), width, height, 0,
                   external_format(format), GL_UNSIGNED_BYTE, nullptr);
   }
   glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
   glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
   glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
   glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
   glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
}
cube_map::~cube_map() { if (name_ != 0) glDeleteTextures(1, &name_); }
cube_map::cube_map(cube_map&& other) noexcept : gl_(other.gl_), name_(other.name_) { other.name_ = 0; }
cube_map& cube_map::operator=(cube_map&& other) noexcept {
   if (this != &other) { if (name_ != 0) glDeleteTextures(1, &name_); gl_ = other.gl_; name_ = other.name_; other.name_ = 0; }
   return *this;
}
void cube_map::bind(unsigned int unit) const { gl_->active_texture(GL_TEXTURE0 + unit); glBindTexture(GL_TEXTURE_CUBE_MAP, name_); }
GLuint cube_map::name() const noexcept { return name_; }

sampler::sampler(gl_api& gl) : gl_(&gl) { gl_->gen_samplers(1, &name_); }
sampler::~sampler() { reset(); }
sampler::sampler(sampler&& other) noexcept : gl_(other.gl_), name_(other.name_) { other.name_ = 0; }
sampler& sampler::operator=(sampler&& other) noexcept { if (this != &other) { reset(); gl_ = other.gl_; name_ = other.name_; other.name_ = 0; } return *this; }
void sampler::reset() noexcept { if (name_ != 0) gl_->delete_samplers(1, &name_); name_ = 0; }
void sampler::set_filter(texture_filter filter) {
   gl_->sampler_parameter_i(name_, GL_TEXTURE_MIN_FILTER, filter_value(filter));
   gl_->sampler_parameter_i(name_, GL_TEXTURE_MAG_FILTER, filter == texture_filter::nearest ? GL_NEAREST : GL_LINEAR);
}
void sampler::set_wrap(texture_wrap wrap) {
   gl_->sampler_parameter_i(name_, GL_TEXTURE_WRAP_S, wrap_value(wrap));
   gl_->sampler_parameter_i(name_, GL_TEXTURE_WRAP_T, wrap_value(wrap));
}
void sampler::bind(unsigned int unit) const { gl_->bind_sampler(unit, name_); }

framebuffer::framebuffer(gl_api& gl) : gl_(&gl) { gl_->gen_framebuffers(1, &name_); }
framebuffer::~framebuffer() { reset(); }
framebuffer::framebuffer(framebuffer&& other) noexcept : gl_(other.gl_), name_(other.name_) { other.name_ = 0; }
framebuffer& framebuffer::operator=(framebuffer&& other) noexcept { if (this != &other) { reset(); gl_ = other.gl_; name_ = other.name_; other.name_ = 0; } return *this; }
void framebuffer::reset() noexcept { if (name_ != 0) gl_->delete_framebuffers(1, &name_); name_ = 0; }
void framebuffer::attach_colour(const texture_2d& texture) { bind(); gl_->framebuffer_texture_2d(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture.name(), 0); }
void framebuffer::attach_depth(const texture_2d& texture) { bind(); gl_->framebuffer_texture_2d(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, texture.name(), 0); }
void framebuffer::attach_renderbuffer(GLenum attachment, GLuint renderbuffer) {
   bind();
   gl_->framebuffer_renderbuffer(GL_FRAMEBUFFER, attachment, GL_RENDERBUFFER, renderbuffer);
}
void framebuffer::bind() const { gl_->bind_framebuffer(GL_FRAMEBUFFER, name_); }
void framebuffer::validate() const {
   bind();
   if (gl_->check_framebuffer_status(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) throw std::runtime_error("framebuffer is incomplete");
}
GLuint framebuffer::name() const noexcept { return name_; }

renderbuffer::renderbuffer(gl_api& gl, int width, int height, GLenum format, int samples) : gl_(&gl) {
   if (width <= 0 || height <= 0 || samples <= 0) throw std::invalid_argument("renderbuffer dimensions and samples must be positive");
   gl_->gen_renderbuffers(1, &name_);
   gl_->bind_renderbuffer(GL_RENDERBUFFER, name_);
   if (samples == 1) gl_->renderbuffer_storage(GL_RENDERBUFFER, format, width, height);
   else gl_->renderbuffer_storage_multisample(GL_RENDERBUFFER, samples, format, width, height);
}
renderbuffer::~renderbuffer() { reset(); }
renderbuffer::renderbuffer(renderbuffer&& other) noexcept : gl_(other.gl_), name_(other.name_) { other.name_ = 0; }
renderbuffer& renderbuffer::operator=(renderbuffer&& other) noexcept {
   if (this != &other) { reset(); gl_ = other.gl_; name_ = other.name_; other.name_ = 0; }
   return *this;
}
void renderbuffer::reset() noexcept { if (name_ != 0) gl_->delete_renderbuffers(1, &name_); name_ = 0; }
GLuint renderbuffer::name() const noexcept { return name_; }

render_target::render_target(gl_api& gl, int width, int height, int samples) : gl_(gl), framebuffer_(gl) {
   if (samples <= 0) throw std::invalid_argument("render target samples must be positive");
   samples_ = std::min(samples, gl.capabilities().max_samples);
   resize(width, height);
}
void render_target::resize(int width, int height) {
   if (width <= 0 || height <= 0) throw std::invalid_argument("render_target dimensions must be positive");
   width_ = width;
   height_ = height;
   colour_ = std::make_unique<texture_2d>(gl_, width, height, texture_format::rgba8);
   framebuffer_.attach_colour(*colour_);
   if (samples_ == 1) {
      multisample_framebuffer_.reset(); multisample_colour_.reset(); multisample_depth_.reset();
      depth_ = std::make_unique<texture_2d>(gl_, width, height, texture_format::depth24);
      framebuffer_.attach_depth(*depth_);
      framebuffer_.validate();
   } else {
      depth_.reset();
      multisample_framebuffer_ = std::make_unique<framebuffer>(gl_);
      multisample_colour_ = std::make_unique<renderbuffer>(gl_, width, height, GL_RGBA8, samples_);
      multisample_depth_ = std::make_unique<renderbuffer>(gl_, width, height, GL_DEPTH24_STENCIL8, samples_);
      multisample_framebuffer_->attach_renderbuffer(GL_COLOR_ATTACHMENT0, multisample_colour_->name());
      multisample_framebuffer_->attach_renderbuffer(GL_DEPTH_STENCIL_ATTACHMENT, multisample_depth_->name());
      multisample_framebuffer_->validate();
      framebuffer_.validate();
   }
}
void render_target::bind() const { (multisample_framebuffer_ ? *multisample_framebuffer_ : framebuffer_).bind(); }
void render_target::resolve() const {
   if (!multisample_framebuffer_) return;
   gl_.bind_framebuffer(GL_READ_FRAMEBUFFER, multisample_framebuffer_->name());
   gl_.bind_framebuffer(GL_DRAW_FRAMEBUFFER, framebuffer_.name());
   gl_.blit_framebuffer(0, 0, width_, height_, 0, 0, width_, height_, GL_COLOR_BUFFER_BIT, GL_NEAREST);
}
void render_target::blit_to_default() const {
   resolve();
   gl_.bind_framebuffer(GL_READ_FRAMEBUFFER, framebuffer_.name());
   gl_.bind_framebuffer(GL_DRAW_FRAMEBUFFER, 0);
   gl_.blit_framebuffer(0, 0, width_, height_, 0, 0, width_, height_, GL_COLOR_BUFFER_BIT, GL_NEAREST);
}
const texture_2d& render_target::colour() const { resolve(); return *colour_; }
int render_target::width() const noexcept { return width_; }
int render_target::height() const noexcept { return height_; }
int render_target::samples() const noexcept { return samples_; }
} // namespace phony
