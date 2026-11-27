#pragma once

#include <chrono>
#include <cstddef>

namespace phony {

class frame_clock {
 public:
   using duration = std::chrono::duration<double>;
   using clock = std::chrono::steady_clock;

   struct Tick {
      duration elapsed{};
      std::size_t fixed_steps{};
      double alpha{};
      double fps{};
   };

   explicit frame_clock(duration fixed_step = std::chrono::seconds(1) / 60,
                       duration maximum_elapsed = std::chrono::milliseconds(250),
                       std::size_t maximum_catch_up_steps = 8);

   void reset();
   void set_paused(bool paused);
   [[nodiscard]] bool paused() const noexcept;
   [[nodiscard]] Tick tick();
   // Deterministic/testing entry point. It has the same accumulator semantics as tick().
   [[nodiscard]] Tick advance(duration elapsed);
   [[nodiscard]] duration fixed_step() const noexcept;

 private:
   duration fixed_step_;
   duration maximum_elapsed_;
   duration accumulator_{};
   duration fps_elapsed_{};
   std::size_t frame_count_{};
   std::size_t maximum_catch_up_steps_;
   double smoothed_fps_{};
   bool paused_{};
   clock::time_point last_{};
};

} // namespace phony
