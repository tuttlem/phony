
#include <phony/stdinc.hpp>
#include <phony/fwk/ptex.hpp>

#include <limits>

namespace phony {

texture::~texture(void) {
   if (this->_reference != 0) {
      glDeleteTextures(1, &this->_reference);
      this->_reference = 0;
   }
}

bool texture_manager::load_ptex(const std::string& key, const std::string& filename) {
   if (_textures.find(key) != _textures.end()) {
      return false;
   }

   const auto source = ptex::load(filename);
   if (source.width > static_cast<std::uint32_t>(std::numeric_limits<GLsizei>::max()) ||
       source.height > static_cast<std::uint32_t>(std::numeric_limits<GLsizei>::max())) {
      throw std::runtime_error("PTEX dimensions exceed OpenGL limits");
   }

   GLuint reference{};
   glGenTextures(1, &reference);
   glBindTexture(GL_TEXTURE_2D, reference);
   glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
   const auto internal_format = source.colour_space == ptex_colour_space::srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8;
   glTexImage2D(GL_TEXTURE_2D, 0, internal_format, static_cast<GLsizei>(source.width),
                static_cast<GLsizei>(source.height), 0, GL_RGBA, GL_UNSIGNED_BYTE, source.pixels.data());
   auto width = source.width;
   auto height = source.height;
   for (std::size_t level = 0; level < source.mipmaps.size(); ++level) {
      width = std::max(1U, width / 2U);
      height = std::max(1U, height / 2U);
      glTexImage2D(GL_TEXTURE_2D, static_cast<GLint>(level + 1U), internal_format,
                   static_cast<GLsizei>(width), static_cast<GLsizei>(height), 0, GL_RGBA,
                   GL_UNSIGNED_BYTE, source.mipmaps[level].data());
   }
   // A v1 PTEX has no cooked mip chain. This compatibility manager must not
   // create an incomplete texture on an old GL entry-point set; the modern
   // texture_2d path generates it where needed.
   const auto min_filter = source.filter == ptex_filter::nearest ? GL_NEAREST :
                           (source.filter == ptex_filter::linear || source.mipmaps.empty()) ? GL_LINEAR : GL_LINEAR_MIPMAP_LINEAR;
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, min_filter);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER,
                   source.filter == ptex_filter::nearest ? GL_NEAREST : GL_LINEAR);
   const auto wrap = source.wrap == ptex_wrap::repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
   _textures.emplace(key, std::make_unique<texture>(reference));

   return true;
}

/** Removes and destroys all textures from the store */
void texture_manager::clear(void) {
   // empty the map
   _textures.clear();
}

void texture_manager::use(const std::string& key) {
   const auto texture = _textures.find(key);
   if (texture == _textures.end()) {
      throw std::out_of_range("Unknown texture: " + key);
   }
   glBindTexture(GL_TEXTURE_2D, texture->second->reference());
}
} // namespace phony
