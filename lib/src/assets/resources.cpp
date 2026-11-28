#include <phony/fwk/resources.hpp>
#include <phony/fwk/psnd.hpp>

#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>

namespace phony {
namespace {
template <typename T, typename Free> void move_assign(T*& target, T*& source, Free free_resource) noexcept {
   if (target != nullptr) free_resource(target);
   target = source;
   source = nullptr;
}
} // namespace

gl_texture::~gl_texture() { reset(); }
gl_texture::gl_texture(gl_texture&& other) noexcept : name_(other.release()) {}
gl_texture& gl_texture::operator=(gl_texture&& other) noexcept { if (this != &other) reset(other.release()); return *this; }
GLuint gl_texture::release() noexcept { const auto result = name_; name_ = 0; return result; }
void gl_texture::reset(GLuint name) noexcept { if (name_ != 0) glDeleteTextures(1, &name_); name_ = name; }

font::font(const std::filesystem::path& path, int point_size) {
   font_ = TTF_OpenFont(path.string().c_str(), point_size);
   if (font_ == nullptr) throw std::runtime_error("Unable to open font " + path.string() + ": " + TTF_GetError());
}
font::~font() { if (font_ != nullptr) TTF_CloseFont(font_); }
font::font(font&& other) noexcept : font_(other.font_) { other.font_ = nullptr; }
font& font::operator=(font&& other) noexcept { if (this != &other) move_assign(font_, other.font_, TTF_CloseFont); return *this; }

sound::sound(const std::filesystem::path& path) : sound(from_psnd(path)) {}
sound sound::from_psnd(const std::filesystem::path& path) {
   const auto source = psnd::load(path);
   if (source.wav.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
      throw std::runtime_error("PSND payload is too large for SDL_mixer");
   }
   auto* stream = SDL_RWFromConstMem(source.wav.data(), static_cast<int>(source.wav.size()));
   if (stream == nullptr) throw std::runtime_error(std::string("Unable to read PSND: ") + SDL_GetError());
   auto* value = Mix_LoadWAV_RW(stream, 1);
   if (value == nullptr) throw std::runtime_error(std::string("Unable to load PSND: ") + Mix_GetError());
   return sound(value);
}
sound sound::from_psnd(std::span<const std::byte> bytes) {
   const auto source = psnd::load(bytes);
   if (source.wav.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
      throw std::runtime_error("PSND payload is too large for SDL_mixer");
   }
   auto* stream = SDL_RWFromConstMem(source.wav.data(), static_cast<int>(source.wav.size()));
   if (stream == nullptr) throw std::runtime_error(std::string("Unable to read PSND: ") + SDL_GetError());
   auto* value = Mix_LoadWAV_RW(stream, 1);
   if (value == nullptr) throw std::runtime_error(std::string("Unable to load PSND: ") + Mix_GetError());
   return sound(value);
}
sound::~sound() { if (sound_ != nullptr) Mix_FreeChunk(sound_); }
sound::sound(sound&& other) noexcept : sound_(other.sound_) { other.sound_ = nullptr; }
sound& sound::operator=(sound&& other) noexcept { if (this != &other) move_assign(sound_, other.sound_, Mix_FreeChunk); return *this; }

music::music(const std::filesystem::path& path) : music(from_psnd(path)) {}
music music::from_psnd(const std::filesystem::path& path) {
   return from_psnd(read_binary_file(path));
}
music music::from_psnd(std::span<const std::byte> bytes) {
   const auto source = psnd::load(bytes);
   if (source.wav.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
      throw std::runtime_error("PSND payload is too large for SDL_mixer");
   }
   auto* stream = SDL_RWFromConstMem(source.wav.data(), static_cast<int>(source.wav.size()));
   if (stream == nullptr) throw std::runtime_error(std::string("Unable to read PSND: ") + SDL_GetError());
   auto* value = Mix_LoadMUS_RW(stream, 1);
   if (value == nullptr) throw std::runtime_error(std::string("Unable to load PSND music: ") + Mix_GetError());
   return music(value);
}
music::~music() { if (music_ != nullptr) Mix_FreeMusic(music_); }
music::music(music&& other) noexcept : music_(other.music_) { other.music_ = nullptr; }
music& music::operator=(music&& other) noexcept { if (this != &other) move_assign(music_, other.music_, Mix_FreeMusic); return *this; }

std::vector<std::byte> read_binary_file(const std::filesystem::path& path) {
   std::ifstream file(path, std::ios::binary | std::ios::ate);
   if (!file) throw std::runtime_error("Unable to open file: " + path.string());
   const auto size = file.tellg();
   if (size < 0) throw std::runtime_error("Unable to determine file size: " + path.string());
   std::vector<std::byte> bytes(static_cast<std::size_t>(size));
   file.seekg(0);
   if (!bytes.empty() && !file.read(reinterpret_cast<char*>(bytes.data()), size)) {
      throw std::runtime_error("Unable to read file: " + path.string());
   }
   return bytes;
}
} // namespace phony
