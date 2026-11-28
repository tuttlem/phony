#pragma once

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <optional>

#include <glm/geometric.hpp>
#include <glm/mat3x3.hpp>
#include <glm/mat4x4.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

namespace phony {

using vec2 = glm::vec2;
using vec3 = glm::vec3;
using vec4 = glm::vec4;
using color = glm::vec4;
using Vec2 = vec2;
using Vec3 = vec3;
using Vec4 = vec4;
using Color = color;
constexpr float epsilon = 1.0e-5F;
constexpr float pi = std::numbers::pi_v<float>;
[[nodiscard]] constexpr float radians(float degrees) noexcept { return degrees * pi / 180.0F; }
[[nodiscard]] constexpr float degrees(float value) noexcept { return value * 180.0F / pi; }
[[nodiscard]] inline bool nearly_equal(float left, float right, float tolerance = epsilon) noexcept {
   return std::abs(left - right) <= tolerance;
}

struct rect {
   vec2 position{};
   vec2 size{};
   [[nodiscard]] vec2 minimum() const noexcept { return position; }
   [[nodiscard]] vec2 maximum() const noexcept { return position + size; }
   [[nodiscard]] bool contains(vec2 point) const noexcept {
      const auto end = maximum();
      return point.x >= position.x && point.y >= position.y && point.x <= end.x && point.y <= end.y;
   }
};
using Rect = rect;

struct transform_2d {
   vec2 position{};
   float rotation_radians{};
   vec2 scale{1.0F, 1.0F};
   const transform_2d* parent{};
   [[nodiscard]] glm::mat3 local_matrix() const noexcept {
      const auto c = std::cos(rotation_radians), s = std::sin(rotation_radians);
      return {{c * scale.x, s * scale.x, 0.0F}, {-s * scale.y, c * scale.y, 0.0F}, {position.x, position.y, 1.0F}};
   }
   [[nodiscard]] glm::mat3 world_matrix() const noexcept { return parent == nullptr ? local_matrix() : parent->world_matrix() * local_matrix(); }
   [[nodiscard]] vec2 local_to_world(vec2 point) const noexcept { return vec2(world_matrix() * glm::vec3(point, 1.0F)); }
   [[nodiscard]] vec2 world_to_local(vec2 point) const noexcept { return vec2(glm::inverse(world_matrix()) * glm::vec3(point, 1.0F)); }
};

struct transform_3d {
   vec3 position{};
   glm::quat rotation{1.0F, 0.0F, 0.0F, 0.0F};
   vec3 scale{1.0F};
   const transform_3d* parent{};
   [[nodiscard]] glm::mat4 local_matrix() const noexcept {
      return glm::translate(glm::mat4(1.0F), position) * glm::mat4_cast(glm::normalize(rotation)) * glm::scale(glm::mat4(1.0F), scale);
   }
   [[nodiscard]] glm::mat4 world_matrix() const noexcept { return parent == nullptr ? local_matrix() : parent->world_matrix() * local_matrix(); }
   [[nodiscard]] vec3 local_to_world(vec3 point) const noexcept { return vec3(world_matrix() * glm::vec4(point, 1.0F)); }
   [[nodiscard]] vec3 world_to_local(vec3 point) const noexcept { return vec3(glm::inverse(world_matrix()) * glm::vec4(point, 1.0F)); }
};

struct aabb2 { vec2 minimum{}; vec2 maximum{}; };
struct circle { vec2 center{}; float radius{}; };
struct segment2 { vec2 start{}; vec2 end{}; };
struct ray3 { vec3 origin{}; vec3 direction{0.0F, 0.0F, -1.0F}; };
struct plane { vec3 normal{0.0F, 1.0F, 0.0F}; float distance{}; };
struct triangle { vec3 a{}; vec3 b{}; vec3 c{}; };
struct sphere { vec3 center{}; float radius{}; };
struct sweep_hit { float time{}; vec2 normal{}; };

[[nodiscard]] inline bool overlaps(const aabb2& left, const aabb2& right) noexcept {
   return left.minimum.x <= right.maximum.x && left.maximum.x >= right.minimum.x && left.minimum.y <= right.maximum.y && left.maximum.y >= right.minimum.y;
}
[[nodiscard]] inline bool overlaps(const circle& left, const circle& right) noexcept {
   const auto radius = left.radius + right.radius;
   const auto delta = left.center - right.center;
   return glm::dot(delta, delta) <= radius * radius;
}
[[nodiscard]] inline vec2 closest_point(const segment2& segment, vec2 point) noexcept {
   const auto delta = segment.end - segment.start;
   const auto length_squared = glm::dot(delta, delta);
   if (length_squared <= epsilon) return segment.start;
   return segment.start + delta * std::clamp(glm::dot(point - segment.start, delta) / length_squared, 0.0F, 1.0F);
}
[[nodiscard]] inline vec3 closest_point(const triangle& value, vec3 point) noexcept {
   // Ericson, Real-Time Collision Detection, section 5.1.5.
   const auto ab = value.b - value.a, ac = value.c - value.a, ap = point - value.a;
   const auto d1 = glm::dot(ab, ap), d2 = glm::dot(ac, ap);
   if (d1 <= 0.0F && d2 <= 0.0F) return value.a;
   const auto bp = point - value.b; const auto d3 = glm::dot(ab, bp), d4 = glm::dot(ac, bp);
   if (d3 >= 0.0F && d4 <= d3) return value.b;
   const auto vc = d1 * d4 - d3 * d2;
   if (vc <= 0.0F && d1 >= 0.0F && d3 <= 0.0F) return value.a + ab * (d1 / (d1 - d3));
   const auto cp = point - value.c; const auto d5 = glm::dot(ab, cp), d6 = glm::dot(ac, cp);
   if (d6 >= 0.0F && d5 <= d6) return value.c;
   const auto vb = d5 * d2 - d1 * d6;
   if (vb <= 0.0F && d2 >= 0.0F && d6 <= 0.0F) return value.a + ac * (d2 / (d2 - d6));
   const auto va = d3 * d6 - d5 * d4;
   if (va <= 0.0F && d4 - d3 >= 0.0F && d5 - d6 >= 0.0F) return value.b + (value.c - value.b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));
   const auto denominator = 1.0F / (va + vb + vc);
   return value.a + ab * (vb * denominator) + ac * (vc * denominator);
}
[[nodiscard]] inline bool intersects(const segment2& left, const segment2& right) noexcept {
   const auto cross = [](vec2 a, vec2 b) { return a.x * b.y - a.y * b.x; };
   const auto r = left.end - left.start, s = right.end - right.start;
   const auto denominator = cross(r, s);
   if (std::abs(denominator) <= epsilon) return false;
   const auto offset = right.start - left.start;
   const auto t = cross(offset, s) / denominator, u = cross(offset, r) / denominator;
   return t >= -epsilon && t <= 1.0F + epsilon && u >= -epsilon && u <= 1.0F + epsilon;
}
[[nodiscard]] inline float signed_distance(const plane& value, vec3 point) noexcept { return glm::dot(value.normal, point) + value.distance; }
[[nodiscard]] inline std::optional<float> intersect(const ray3& ray, const plane& value) noexcept {
   const auto divisor = glm::dot(value.normal, ray.direction);
   if (std::abs(divisor) <= epsilon) return std::nullopt;
   const auto result = -(glm::dot(value.normal, ray.origin) + value.distance) / divisor;
   return result >= 0.0F ? std::optional<float>(result) : std::nullopt;
}
[[nodiscard]] inline std::optional<float> intersect(const ray3& ray, const sphere& value) noexcept {
   const auto offset = ray.origin - value.center;
   const auto b = glm::dot(offset, ray.direction);
   const auto c = glm::dot(offset, offset) - value.radius * value.radius;
   const auto discriminant = b * b - c;
   if (discriminant < 0.0F) return std::nullopt;
   const auto near_hit = -b - std::sqrt(discriminant);
   const auto far_hit = -b + std::sqrt(discriminant);
   return near_hit >= 0.0F ? std::optional<float>(near_hit) : far_hit >= 0.0F ? std::optional<float>(far_hit) : std::nullopt;
}
[[nodiscard]] inline std::optional<float> intersect(const ray3& ray, const triangle& value) noexcept {
   const auto edge_one = value.b - value.a, edge_two = value.c - value.a;
   const auto p = glm::cross(ray.direction, edge_two);
   const auto determinant = glm::dot(edge_one, p);
   if (std::abs(determinant) <= epsilon) return std::nullopt;
   const auto inverse = 1.0F / determinant;
   const auto offset = ray.origin - value.a;
   const auto u = glm::dot(offset, p) * inverse;
   if (u < 0.0F || u > 1.0F) return std::nullopt;
   const auto q = glm::cross(offset, edge_one);
   const auto v = glm::dot(ray.direction, q) * inverse;
   if (v < 0.0F || u + v > 1.0F) return std::nullopt;
   const auto distance = glm::dot(edge_two, q) * inverse;
   return distance >= 0.0F ? std::optional<float>(distance) : std::nullopt;
}
[[nodiscard]] inline std::optional<sweep_hit> sweep_aabb(const aabb2& moving, vec2 delta, const aabb2& stationary) noexcept {
   if (overlaps(moving, stationary)) return sweep_hit{0.0F, {0.0F, 0.0F}};
   float entry = 0.0F, exit = 1.0F;
   vec2 normal{};
   for (int axis = 0; axis < 2; ++axis) {
      const auto velocity = delta[axis];
      if (std::abs(velocity) <= epsilon) {
         if (moving.maximum[axis] < stationary.minimum[axis] || moving.minimum[axis] > stationary.maximum[axis]) return std::nullopt;
         continue;
      }
      const auto first = (stationary.minimum[axis] - moving.maximum[axis]) / velocity;
      const auto second = (stationary.maximum[axis] - moving.minimum[axis]) / velocity;
      const auto axis_entry = std::min(first, second), axis_exit = std::max(first, second);
      if (axis_entry > entry) { entry = axis_entry; normal = {}; normal[axis] = first < second ? -1.0F : 1.0F; }
      exit = std::min(exit, axis_exit);
      if (entry > exit) return std::nullopt;
   }
   return entry >= 0.0F && entry <= 1.0F ? std::optional<sweep_hit>({entry, normal}) : std::nullopt;
}

enum class easing { linear, smoothstep, ease_in_quad, ease_out_quad, ease_in_out_quad };
[[nodiscard]] inline float ease(easing curve, float value) noexcept {
   value = std::clamp(value, 0.0F, 1.0F);
   switch (curve) {
   case easing::linear: return value;
   case easing::smoothstep: return value * value * (3.0F - 2.0F * value);
   case easing::ease_in_quad: return value * value;
   case easing::ease_out_quad: return value * (2.0F - value);
   case easing::ease_in_out_quad: return value < 0.5F ? 2.0F * value * value : 1.0F - std::pow(-2.0F * value + 2.0F, 2.0F) * 0.5F;
   }
   return value;
}

template <typename T> struct spring {
   T value{};
   T velocity{};
   void step(const T& target, float frequency, float damping_ratio, float dt) noexcept {
      if (frequency <= 0.0F || dt <= 0.0F) return;
      const auto omega = 2.0F * pi * frequency;
      const auto acceleration = (target - value) * (omega * omega) - velocity * (2.0F * damping_ratio * omega);
      velocity += acceleration * dt;
      value += velocity * dt;
   }
};

[[nodiscard]] inline color srgb_to_linear(color value) noexcept {
   const auto convert = [](float component) { return component <= 0.04045F ? component / 12.92F : std::pow((component + 0.055F) / 1.055F, 2.4F); };
   return {convert(value.r), convert(value.g), convert(value.b), value.a};
}
[[nodiscard]] inline color linear_to_srgb(color value) noexcept {
   const auto convert = [](float component) { return component <= 0.0031308F ? component * 12.92F : 1.055F * std::pow(component, 1.0F / 2.4F) - 0.055F; };
   return {convert(value.r), convert(value.g), convert(value.b), value.a};
}

} // namespace phony
