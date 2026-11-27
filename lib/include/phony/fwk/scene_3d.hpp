#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <vector>

#include <glm/mat4x4.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <phony/fwk/renderer.hpp>

namespace phony {

struct ray { glm::vec3 origin{}; glm::vec3 direction{0.0F, 0.0F, -1.0F}; };
struct aabb { glm::vec3 minimum{}; glm::vec3 maximum{}; };
struct terrain_mesh_data {
   std::vector<mesh_vertex> vertices;
   std::vector<std::uint32_t> indices;
   aabb bounds{};
};

// Generates an indexed XZ grid centred on the origin. The optional sampler is
// evaluated once per vertex, and the resulting height field produces normals.
[[nodiscard]] terrain_mesh_data make_terrain_mesh(unsigned int columns, unsigned int rows, float cell_size,
                                                   const std::function<float(glm::vec2)>& height = {});

class transform {
 public:
   void set_parent(transform* parent);
   void set_position(glm::vec3 position) noexcept;
   void set_rotation(glm::quat rotation) noexcept;
   void set_scale(glm::vec3 scale) noexcept;
   [[nodiscard]] const glm::vec3& position() const noexcept;
   [[nodiscard]] glm::mat4 local_matrix() const;
   [[nodiscard]] glm::mat4 world_matrix() const;
 private:
   transform* parent_{};
   glm::vec3 position_{};
   glm::quat rotation_{1.0F, 0.0F, 0.0F, 0.0F};
   glm::vec3 scale_{1.0F};
};

class camera_3d {
 public:
   void set_perspective(float vertical_fov_radians, float aspect_ratio, float near_plane, float far_plane);
   void look_at(glm::vec3 position, glm::vec3 target, glm::vec3 up = {0.0F, 1.0F, 0.0F});
   [[nodiscard]] const glm::mat4& view() const noexcept;
   [[nodiscard]] const glm::mat4& projection() const noexcept;
   [[nodiscard]] glm::mat4 view_projection() const;
   [[nodiscard]] ray screen_ray(glm::vec2 pixel, glm::vec2 viewport) const;
   [[nodiscard]] bool visible(const aabb& bounds) const;
 private:
   glm::mat4 view_{1.0F};
   glm::mat4 projection_{1.0F};
};

} // namespace phony
