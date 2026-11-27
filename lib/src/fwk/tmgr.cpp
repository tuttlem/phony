
#include <phony/stdinc.hpp>

namespace phony {

texture::~texture(void) {
   if (this->_reference != 0) {
      glDeleteTextures(1, &this->_reference);
      this->_reference = 0;
   }
}

/** Loads a texture from tga file into the manager */
bool texture_manager::load_tga(const std::string& key, const std::string& filename) {
   if (_textures.find(key) != _textures.end()) {
      return false;
   }

   _textures.emplace(key, std::make_unique<texture>(tga::from_file(filename)->make_texture()));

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
