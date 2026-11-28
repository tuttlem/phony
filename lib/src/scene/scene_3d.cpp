#include <phony/fwk/scene_3d.hpp>

#include <algorithm>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <stdexcept>
#include <limits>

namespace phony {
terrain_mesh_data make_terrain_mesh(unsigned int columns, unsigned int rows, float cell_size,
                                    const std::function<float(glm::vec2)>& height) {
   if (columns == 0 || rows == 0 || cell_size <= 0.0F) throw std::invalid_argument("terrain dimensions and cell size must be positive");
   const auto vertex_columns = static_cast<std::size_t>(columns) + 1U;
   const auto vertex_rows = static_cast<std::size_t>(rows) + 1U;
   if (vertex_columns > std::numeric_limits<std::uint32_t>::max() / vertex_rows) throw std::overflow_error("terrain has too many vertices");
   terrain_mesh_data result;
   const auto vertex_count = vertex_columns * vertex_rows;
   result.vertices.resize(vertex_count);
   std::vector<float> heights(vertex_count);
   const auto position = [columns, rows, cell_size](unsigned int column, unsigned int row) {
      return glm::vec2{(static_cast<float>(column) - static_cast<float>(columns) * 0.5F) * cell_size,
                       (static_cast<float>(row) - static_cast<float>(rows) * 0.5F) * cell_size};
   };
   for (unsigned int row = 0; row <= rows; ++row) for (unsigned int column = 0; column <= columns; ++column) {
      const auto index = static_cast<std::size_t>(row) * vertex_columns + column;
      heights[index] = height ? height(position(column, row)) : 0.0F;
   }
   result.bounds.minimum = {std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::max()};
   result.bounds.maximum = {-std::numeric_limits<float>::max(), -std::numeric_limits<float>::max(), -std::numeric_limits<float>::max()};
   const auto height_at = [&heights, vertex_columns, columns, rows](int column, int row) {
      const auto clamped_column = static_cast<unsigned int>(std::clamp(column, 0, static_cast<int>(columns)));
      const auto clamped_row = static_cast<unsigned int>(std::clamp(row, 0, static_cast<int>(rows)));
      return heights[static_cast<std::size_t>(clamped_row) * vertex_columns + clamped_column];
   };
   for (unsigned int row = 0; row <= rows; ++row) for (unsigned int column = 0; column <= columns; ++column) {
      const auto xz = position(column, row);
      const auto index = static_cast<std::size_t>(row) * vertex_columns + column;
      const glm::vec3 point{xz.x, heights[index], xz.y};
      const auto left = height_at(static_cast<int>(column) - 1, static_cast<int>(row));
      const auto right = height_at(static_cast<int>(column) + 1, static_cast<int>(row));
      const auto down = height_at(static_cast<int>(column), static_cast<int>(row) - 1);
      const auto up = height_at(static_cast<int>(column), static_cast<int>(row) + 1);
      result.vertices[index] = {point, glm::normalize(glm::vec3{left - right, 2.0F * cell_size, down - up}),
                                {static_cast<float>(column) / static_cast<float>(columns), static_cast<float>(row) / static_cast<float>(rows)}};
      result.bounds.minimum = glm::min(result.bounds.minimum, point);
      result.bounds.maximum = glm::max(result.bounds.maximum, point);
   }
   result.indices.reserve(static_cast<std::size_t>(columns) * rows * 6U);
   for (unsigned int row = 0; row < rows; ++row) for (unsigned int column = 0; column < columns; ++column) {
      const auto top_left = static_cast<std::uint32_t>(static_cast<std::size_t>(row) * vertex_columns + column);
      const auto bottom_left = top_left + static_cast<std::uint32_t>(vertex_columns);
      result.indices.insert(result.indices.end(), {top_left, bottom_left, top_left + 1U, top_left + 1U, bottom_left, bottom_left + 1U});
   }
   return result;
}

void transform::set_parent(transform* parent) {
   if (parent == this) throw std::invalid_argument("transform cannot parent itself");
   for (auto* ancestor = parent; ancestor != nullptr; ancestor = ancestor->parent_) {
      if (ancestor == this) throw std::invalid_argument("transform parenting would create a cycle");
   }
   parent_ = parent;
}
void transform::set_position(glm::vec3 position) noexcept { position_ = position; }
void transform::set_rotation(glm::quat rotation) noexcept { rotation_ = glm::normalize(rotation); }
void transform::set_scale(glm::vec3 scale) noexcept { scale_ = scale; }
const glm::vec3& transform::position() const noexcept { return position_; }
glm::mat4 transform::local_matrix() const { return glm::translate(glm::mat4(1.0F), position_) * glm::mat4_cast(rotation_) * glm::scale(glm::mat4(1.0F), scale_); }
glm::mat4 transform::world_matrix() const { return parent_ == nullptr ? local_matrix() : parent_->world_matrix() * local_matrix(); }

void camera_3d::set_perspective(float vertical_fov_radians, float aspect_ratio, float near_plane, float far_plane) {
   if (vertical_fov_radians <= 0.0F || aspect_ratio <= 0.0F || near_plane <= 0.0F || far_plane <= near_plane) {
      throw std::invalid_argument("invalid perspective camera parameters");
   }
   projection_ = glm::perspective(vertical_fov_radians, aspect_ratio, near_plane, far_plane);
}
void camera_3d::look_at(glm::vec3 position, glm::vec3 target, glm::vec3 up) { view_ = glm::lookAt(position, target, up); }
const glm::mat4& camera_3d::view() const noexcept { return view_; }
const glm::mat4& camera_3d::projection() const noexcept { return projection_; }
glm::mat4 camera_3d::view_projection() const { return projection_ * view_; }
ray camera_3d::screen_ray(glm::vec2 pixel, glm::vec2 viewport) const {
   if (viewport.x <= 0.0F || viewport.y <= 0.0F) throw std::invalid_argument("screen ray requires positive viewport");
   const glm::vec2 normalized = {(pixel.x / viewport.x) * 2.0F - 1.0F, 1.0F - (pixel.y / viewport.y) * 2.0F};
   const glm::mat4 inverse = glm::inverse(view_projection());
   glm::vec4 near_point = inverse * glm::vec4(normalized, -1.0F, 1.0F);
   glm::vec4 far_point = inverse * glm::vec4(normalized, 1.0F, 1.0F);
   near_point /= near_point.w;
   far_point /= far_point.w;
   return {glm::vec3(near_point), glm::normalize(glm::vec3(far_point - near_point))};
}
bool camera_3d::visible(const aabb& bounds) const {
   const auto matrix = view_projection();
   std::array<glm::vec3, 8> corners = {{{bounds.minimum.x, bounds.minimum.y, bounds.minimum.z}, {bounds.maximum.x, bounds.minimum.y, bounds.minimum.z},
      {bounds.minimum.x, bounds.maximum.y, bounds.minimum.z}, {bounds.maximum.x, bounds.maximum.y, bounds.minimum.z},
      {bounds.minimum.x, bounds.minimum.y, bounds.maximum.z}, {bounds.maximum.x, bounds.minimum.y, bounds.maximum.z},
      {bounds.minimum.x, bounds.maximum.y, bounds.maximum.z}, {bounds.maximum.x, bounds.maximum.y, bounds.maximum.z}}};
   std::array<int, 6> outside{};
   for (const auto& corner : corners) {
      const glm::vec4 point = matrix * glm::vec4(corner, 1.0F);
      outside[0] += point.x < -point.w; outside[1] += point.x > point.w;
      outside[2] += point.y < -point.w; outside[3] += point.y > point.w;
      outside[4] += point.z < -point.w; outside[5] += point.z > point.w;
   }
   for (const auto count : outside) if (count == static_cast<int>(corners.size())) return false;
   return true;
}
} // namespace phony
