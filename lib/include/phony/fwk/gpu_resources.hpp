#pragma once

#include <cstddef>
#include <filesystem>
#include <memory>
#include <span>

#include <phony/fwk/gl_api.hpp>

namespace phony {

enum class texture_format { rgba8, srgb8_alpha8, depth24 };
enum class texture_filter { nearest, linear, linear_mipmap_linear };
enum class texture_wrap { clamp_to_edge, repeat };

class gpu_buffer {
 public:
   gpu_buffer(gl_api& gl, GLenum target, std::span<const std::byte> data, GLenum usage = GL_STATIC_DRAW);
   ~gpu_buffer();
   gpu_buffer(const gpu_buffer&) = delete;
   gpu_buffer& operator=(const gpu_buffer&) = delete;
   gpu_buffer(gpu_buffer&& other) noexcept;
   gpu_buffer& operator=(gpu_buffer&& other) noexcept;
   void bind() const;
   [[nodiscard]] GLuint name() const noexcept;
 private:
   gl_api* gl_{};
   GLenum target_{};
   GLuint name_{};
};

class uniform_buffer {
 public:
   uniform_buffer(gl_api& gl, std::size_t size, GLenum usage = GL_DYNAMIC_DRAW);
   ~uniform_buffer();
   uniform_buffer(const uniform_buffer&) = delete;
   uniform_buffer& operator=(const uniform_buffer&) = delete;
   uniform_buffer(uniform_buffer&& other) noexcept;
   uniform_buffer& operator=(uniform_buffer&& other) noexcept;
   void update(std::span<const std::byte> data, std::size_t offset = 0);
   void bind(unsigned int binding) const;
   [[nodiscard]] std::size_t size() const noexcept;
 private:
   void reset() noexcept;
   gl_api* gl_{};
   GLuint name_{};
   std::size_t size_{};
};

class vertex_array {
 public:
   explicit vertex_array(gl_api& gl);
   ~vertex_array();
   vertex_array(const vertex_array&) = delete;
   vertex_array& operator=(const vertex_array&) = delete;
   vertex_array(vertex_array&& other) noexcept;
   vertex_array& operator=(vertex_array&& other) noexcept;
   void bind() const;
   [[nodiscard]] GLuint name() const noexcept;
 private:
   gl_api* gl_{};
   GLuint name_{};
};

class texture_2d {
 public:
   texture_2d(gl_api& gl, int width, int height, texture_format format, std::span<const std::byte> pixels = {});
   ~texture_2d();
   texture_2d(const texture_2d&) = delete;
   texture_2d& operator=(const texture_2d&) = delete;
   texture_2d(texture_2d&& other) noexcept;
   texture_2d& operator=(texture_2d&& other) noexcept;
   [[nodiscard]] static texture_2d from_ptex(gl_api& gl, const std::filesystem::path& path);
   [[nodiscard]] static texture_2d from_ptex(gl_api& gl, std::span<const std::byte> bytes);
   void set_filter(texture_filter filter);
   void set_wrap(texture_wrap wrap);
   void generate_mipmaps();
   void bind(unsigned int unit) const;
   [[nodiscard]] GLuint name() const noexcept;
   [[nodiscard]] int width() const noexcept;
   [[nodiscard]] int height() const noexcept;
 private:
   void reset() noexcept;
   gl_api* gl_{};
   GLuint name_{};
   int width_{};
   int height_{};
};

class sampler {
 public:
   explicit sampler(gl_api& gl);
   ~sampler();
   sampler(const sampler&) = delete;
   sampler& operator=(const sampler&) = delete;
   sampler(sampler&& other) noexcept;
   sampler& operator=(sampler&& other) noexcept;
   void set_filter(texture_filter filter);
   void set_wrap(texture_wrap wrap);
   void bind(unsigned int unit) const;
 private:
   void reset() noexcept;
   gl_api* gl_{};
   GLuint name_{};
};

class cube_map {
 public:
   cube_map(gl_api& gl, int width, int height, texture_format format = texture_format::rgba8);
   ~cube_map();
   cube_map(const cube_map&) = delete;
   cube_map& operator=(const cube_map&) = delete;
   cube_map(cube_map&& other) noexcept;
   cube_map& operator=(cube_map&& other) noexcept;
   void bind(unsigned int unit) const;
   [[nodiscard]] GLuint name() const noexcept;
 private:
   gl_api* gl_{};
   GLuint name_{};
};

class framebuffer {
 public:
   explicit framebuffer(gl_api& gl);
   ~framebuffer();
   framebuffer(const framebuffer&) = delete;
   framebuffer& operator=(const framebuffer&) = delete;
   framebuffer(framebuffer&& other) noexcept;
   framebuffer& operator=(framebuffer&& other) noexcept;
   void attach_colour(const texture_2d& texture);
   void attach_depth(const texture_2d& texture);
   void attach_renderbuffer(GLenum attachment, GLuint renderbuffer);
   void bind() const;
   void validate() const;
   [[nodiscard]] GLuint name() const noexcept;
 private:
   void reset() noexcept;
   gl_api* gl_{};
   GLuint name_{};
};

class renderbuffer {
 public:
   renderbuffer(gl_api& gl, int width, int height, GLenum format, int samples = 1);
   ~renderbuffer();
   renderbuffer(const renderbuffer&) = delete;
   renderbuffer& operator=(const renderbuffer&) = delete;
   renderbuffer(renderbuffer&& other) noexcept;
   renderbuffer& operator=(renderbuffer&& other) noexcept;
   [[nodiscard]] GLuint name() const noexcept;
 private:
   void reset() noexcept;
   gl_api* gl_{};
   GLuint name_{};
};

class render_target {
 public:
   render_target(gl_api& gl, int width, int height, int samples = 1);
   void resize(int width, int height);
   void bind() const;
   void resolve() const;
   void blit_to_default() const;
   [[nodiscard]] const texture_2d& colour() const;
   [[nodiscard]] int width() const noexcept;
   [[nodiscard]] int height() const noexcept;
   [[nodiscard]] int samples() const noexcept;
 private:
   gl_api& gl_;
   framebuffer framebuffer_;
   std::unique_ptr<texture_2d> colour_;
   std::unique_ptr<texture_2d> depth_;
   std::unique_ptr<framebuffer> multisample_framebuffer_;
   std::unique_ptr<renderbuffer> multisample_colour_;
   std::unique_ptr<renderbuffer> multisample_depth_;
   int width_{};
   int height_{};
   int samples_{1};
};

} // namespace phony
