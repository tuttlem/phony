#pragma once

#include <algorithm>
#include <cmath>

#include <phony/fwk/math.hpp>

namespace phony {

class camera_2d {
 public:
   vec2 position{};
   vec2 viewport{1.0F};
   vec2 dead_zone{};
   vec2 parallax{1.0F};
   float zoom{1.0F};
   float smoothing{12.0F};
   void follow(vec2 target, float dt) noexcept {
      vec2 desired = target;
      const vec2 offset = target - position;
      if (std::abs(offset.x) <= dead_zone.x * 0.5F) desired.x = position.x;
      if (std::abs(offset.y) <= dead_zone.y * 0.5F) desired.y = position.y;
      const float blend = smoothing <= 0.0F ? 1.0F : 1.0F - std::exp(-smoothing * std::max(dt, 0.0F));
      position += (desired - position) * blend;
   }
   void shake(float magnitude, float seconds, std::uint32_t seed = 1) noexcept { shake_magnitude_ = std::max(magnitude, 0.0F); shake_remaining_ = std::max(seconds, 0.0F); state_ = seed ? seed : 1; }
   [[nodiscard]] vec2 offset(float dt) noexcept { if (shake_remaining_ <= 0.0F) return {}; shake_remaining_ = std::max(0.0F, shake_remaining_ - std::max(dt, 0.0F)); return {(random() - 0.5F) * 2.0F * shake_magnitude_, (random() - 0.5F) * 2.0F * shake_magnitude_}; }
   [[nodiscard]] vec2 view_position(float dt = 0.0F) noexcept { return position * parallax + offset(dt); }
 private:
   [[nodiscard]] float random() noexcept { state_ = state_ * 1664525U + 1013904223U; return static_cast<float>(state_ >> 8U) / 16777216.0F; }
   float shake_magnitude_{}; float shake_remaining_{}; std::uint32_t state_{1};
};

struct screen_transition { float duration{0.25F}; float elapsed{}; bool active{}; [[nodiscard]] float alpha() const noexcept { return duration <= 0.0F ? 1.0F : ease(easing::smoothstep, elapsed / duration); } void start() noexcept { elapsed = 0.0F; active = true; } void advance(float dt) noexcept { if (!active) return; elapsed = std::min(duration, elapsed + std::max(dt, 0.0F)); active = elapsed < duration; } };

} // namespace phony
