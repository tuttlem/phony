
#ifndef PHONY_PERLIN_HPP

#define PHONY_PERLIN_HPP

#include <cstdint>

namespace phony {
/* perlin noise implementation */
class perlin {
 private:
   static float noise(const int x, const int y);
   static float smooth_noise(const float x, const float y);
   static float lerp(float a, float b, float x);
   static float terp(float a, float b, float x);
   static float interpolate_noise(const float x, const float y);

 public:
   static float perlin_2d(const float x, const float y, const int octaves = 6,
                          const float persistence = 0.95f);
};

inline float perlin::noise(const int x, const int y) {
   std::uint32_t n = static_cast<std::uint32_t>(x) + static_cast<std::uint32_t>(y) * 57U;
   n = (n << 13U) ^ n;
   const auto value = (n * (n * n * 15731U + 789221U) + 1376312589U) & 0x7FFFFFFFU;
   return 1.0F - static_cast<float>(value) / 1073741824.0F;
}

inline float perlin::smooth_noise(const float x, const float y) {
   const auto ix = static_cast<int>(x);
   const auto iy = static_cast<int>(y);

   float corners = (noise(ix - 1, iy - 1) + noise(ix + 1, iy - 1) + noise(ix - 1, iy + 1) +
                    noise(ix + 1, iy + 1)) /
                   16;

   float sides =
       (noise(ix - 1, iy) + noise(ix + 1, iy) + noise(ix, iy - 1) + noise(ix, iy + 1)) / 8;

   float centre = noise(ix, iy);

   return corners + sides + centre;
}

inline float perlin::lerp(float a, float b, float x) {
   return a * (1 - x) + b * x;
}

inline float perlin::interpolate_noise(const float x, const float y) {
   const auto ix = static_cast<int>(x);
   const float fx = x - static_cast<float>(ix);

   const auto iy = static_cast<int>(y);
   const float fy = y - static_cast<float>(iy);

   const float v1 = smooth_noise(static_cast<float>(ix), static_cast<float>(iy));
   const float v2 = smooth_noise(static_cast<float>(ix + 1), static_cast<float>(iy));
   const float v3 = smooth_noise(static_cast<float>(ix), static_cast<float>(iy + 1));
   const float v4 = smooth_noise(static_cast<float>(ix + 1), static_cast<float>(iy + 1));

   float i1 = terp(v1, v2, fx), i2 = terp(v3, v4, fx);

   return terp(i1, i2, fy);
}

} // namespace phony

#endif // PHONY_PERLIN_HPP
