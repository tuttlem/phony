#pragma once

#include <cstdint>
#include <random>

namespace phony {

class random_stream {
 public:
   explicit random_stream(std::uint64_t seed = 0) : seed_(seed), engine_(seed) {}
   void reseed(std::uint64_t seed) { seed_ = seed; engine_.seed(seed); }
   [[nodiscard]] std::uint64_t seed() const noexcept { return seed_; }
   [[nodiscard]] std::uint64_t next_u64() { return engine_(); }
   [[nodiscard]] double unit() { return std::generate_canonical<double, 53>(engine_); }
 private:
   std::uint64_t seed_;
   std::mt19937_64 engine_;
};

} // namespace phony
