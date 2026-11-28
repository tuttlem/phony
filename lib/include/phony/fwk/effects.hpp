#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

#include <phony/fwk/math.hpp>

namespace phony {

// Data-only controls shared by fullscreen effect passes. Rendering backends map
// these fields to uniforms; keeping them here makes the effects testable.
struct presentation_effects {
   float exposure{1.0F}; float bloom_threshold{1.0F}; float bloom_strength{};
   float vignette{}; float grain{}; float scanline{}; float pixel_size{1.0F};
   float radial_blur{}; color tint{1.0F};
};
[[nodiscard]] inline color apply_presentation(color source, vec2 uv, const presentation_effects& effects, float time = 0.0F) noexcept {
   const auto mapped = vec3(1.0F) - glm::exp(-glm::vec3(source) * std::max(effects.exposure, 0.0F));
   const float edge = glm::length(uv - vec2(.5F)) * 1.41421356F;
   const float vignette = 1.0F - std::clamp(edge * effects.vignette, 0.0F, 1.0F);
   const float scan = 1.0F - effects.scanline * (0.5F + 0.5F * std::sin((uv.y + time) * 1000.0F));
   return color(mapped * glm::vec3(effects.tint) * vignette * scan, source.a);
}
struct transparent_draw { float depth{}; std::size_t index{}; };
inline void sort_transparent_back_to_front(std::vector<transparent_draw>& draws) { std::stable_sort(draws.begin(), draws.end(), [](const auto& a, const auto& b) { return a.depth > b.depth; }); }
[[nodiscard]] inline bool image_snapshot_close(std::span<const color> actual, std::span<const color> expected, float tolerance, float allowed_fraction = 0.0F) noexcept { if (actual.size()!=expected.size() || tolerance<0 || allowed_fraction<0 || allowed_fraction>1) return false; std::size_t failures{}; for(std::size_t i=0;i<actual.size();++i) if(glm::distance(actual[i],expected[i])>tolerance) ++failures; return static_cast<float>(failures)<=allowed_fraction*static_cast<float>(actual.size()); }
} // namespace phony
