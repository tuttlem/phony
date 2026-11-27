#pragma once

#include <filesystem>
#include <span>
#include <vector>

#include <SDL_mixer.h>
#include <SDL_ttf.h>

#include <glad/gl.h>

namespace phony {

// Small move-only ownership types for resources acquired from SDL/OpenGL.
// They do not create a graphics/audio context; construct them only while game lives.
class gl_texture {
 public:
   gl_texture() = default;
   explicit gl_texture(GLuint name) noexcept : name_(name) {}
   ~gl_texture();
   gl_texture(const gl_texture&) = delete;
   gl_texture& operator=(const gl_texture&) = delete;
   gl_texture(gl_texture&& other) noexcept;
   gl_texture& operator=(gl_texture&& other) noexcept;
   [[nodiscard]] GLuint get() const noexcept { return name_; }
   [[nodiscard]] GLuint release() noexcept;
   void reset(GLuint name = 0) noexcept;
 private:
   GLuint name_{};
};

class font {
 public:
   font(const std::filesystem::path& path, int point_size);
   ~font();
   font(const font&) = delete;
   font& operator=(const font&) = delete;
   font(font&& other) noexcept;
   font& operator=(font&& other) noexcept;
   [[nodiscard]] TTF_Font* get() const noexcept { return font_; }
 private:
   TTF_Font* font_{};
};

class sound {
 public:
   // Filesystem construction accepts cooked PSND only.
   explicit sound(const std::filesystem::path& path);
   [[nodiscard]] static sound from_psnd(const std::filesystem::path& path);
   [[nodiscard]] static sound from_psnd(std::span<const std::byte> bytes);
   ~sound();
   sound(const sound&) = delete;
   sound& operator=(const sound&) = delete;
   sound(sound&& other) noexcept;
   sound& operator=(sound&& other) noexcept;
   [[nodiscard]] Mix_Chunk* get() const noexcept { return sound_; }
 private:
   explicit sound(Mix_Chunk* value) noexcept : sound_(value) {}
   Mix_Chunk* sound_{};
};

class music {
 public:
   // Filesystem construction accepts cooked PSND only.
   explicit music(const std::filesystem::path& path);
   [[nodiscard]] static music from_psnd(const std::filesystem::path& path);
   [[nodiscard]] static music from_psnd(std::span<const std::byte> bytes);
   ~music();
   music(const music&) = delete;
   music& operator=(const music&) = delete;
   music(music&& other) noexcept;
   music& operator=(music&& other) noexcept;
   [[nodiscard]] Mix_Music* get() const noexcept { return music_; }
 private:
   explicit music(Mix_Music* value) noexcept : music_(value) {}
   Mix_Music* music_{};
};

[[nodiscard]] std::vector<std::byte> read_binary_file(const std::filesystem::path& path);

} // namespace phony
