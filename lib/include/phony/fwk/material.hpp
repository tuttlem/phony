#pragma once

#include <string>
#include <unordered_map>

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include <phony/fwk/renderer.hpp>
#include <phony/fwk/gpu_resources.hpp>

namespace phony {

class material {
 public:
   explicit material(shader_program& program) : program_(program) {}
   void set(std::string name, glm::mat4 value);
   void set(std::string name, glm::vec4 value);
   void set(std::string name, glm::vec3 value);
   void set(std::string name, float value);
   void set_texture(std::string name, GLuint texture, int unit, const sampler* texture_sampler = nullptr);
   void set_block(std::string name, const uniform_buffer& buffer, unsigned int binding);
   void bind(renderer& renderer) const;
 private:
   struct texture_binding { GLuint texture{}; int unit{}; const sampler* texture_sampler{}; };
   struct block_binding { const uniform_buffer* buffer{}; unsigned int binding{}; };
   shader_program& program_;
   std::unordered_map<std::string, glm::mat4> matrices_;
   std::unordered_map<std::string, glm::vec4> vectors_;
   std::unordered_map<std::string, glm::vec3> vectors3_;
   std::unordered_map<std::string, float> floats_;
   std::unordered_map<std::string, texture_binding> textures_;
   std::unordered_map<std::string, block_binding> blocks_;
};

} // namespace phony
