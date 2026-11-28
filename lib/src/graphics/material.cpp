#include <phony/fwk/material.hpp>

#include <stdexcept>
#include <utility>

namespace phony {
void material::set(std::string name, glm::mat4 value) { matrices_[std::move(name)] = std::move(value); }
void material::set(std::string name, glm::vec4 value) { vectors_[std::move(name)] = std::move(value); }
void material::set(std::string name, glm::vec3 value) { vectors3_[std::move(name)] = std::move(value); }
void material::set(std::string name, float value) { floats_[std::move(name)] = value; }
void material::set_texture(std::string name, GLuint texture, int unit, const sampler* texture_sampler) {
   if (unit < 0) throw std::invalid_argument("material texture unit must be non-negative");
   textures_[std::move(name)] = {texture, unit, texture_sampler};
}
void material::set_block(std::string name, const uniform_buffer& buffer, unsigned int binding) {
   blocks_[std::move(name)] = {&buffer, binding};
}
void material::bind(renderer& renderer) const {
   program_.use();
   for (const auto& [name, value] : matrices_) program_.set_mat4(name, value);
   for (const auto& [name, value] : vectors_) program_.set_vec4(name, value);
   for (const auto& [name, value] : vectors3_) program_.set_vec3(name, value);
   for (const auto& [name, value] : floats_) program_.set_float(name, value);
   for (const auto& [name, value] : textures_) {
      renderer.bind_texture_2d(static_cast<unsigned int>(value.unit), value.texture);
      if (value.texture_sampler != nullptr) value.texture_sampler->bind(static_cast<unsigned int>(value.unit));
      program_.set_int(name, value.unit);
   }
   for (const auto& [name, value] : blocks_) {
      program_.bind_uniform_block(name, value.binding);
      value.buffer->bind(value.binding);
   }
}
} // namespace phony
