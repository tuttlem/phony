#include <phony/fwk/frame_clock.hpp>

#include <algorithm>
#include <stdexcept>

namespace phony {

frame_clock::frame_clock(duration fixed_step, duration maximum_elapsed, std::size_t maximum_catch_up_steps)
    : fixed_step_(fixed_step), maximum_elapsed_(maximum_elapsed),
      maximum_catch_up_steps_(maximum_catch_up_steps), last_(clock::now()) {
   if (fixed_step_ <= duration::zero() || maximum_elapsed_ <= duration::zero() ||
       maximum_catch_up_steps_ == 0) {
      throw std::invalid_argument("frame_clock requires positive timing settings");
   }
}

void frame_clock::reset() {
   accumulator_ = {};
   fps_elapsed_ = {};
   frame_count_ = 0;
   smoothed_fps_ = 0.0;
   last_ = clock::now();
}

void frame_clock::set_paused(bool paused) {
   paused_ = paused;
   last_ = clock::now();
}

bool frame_clock::paused() const noexcept { return paused_; }

frame_clock::Tick frame_clock::tick() {
   const auto now = clock::now();
   const auto elapsed = std::chrono::duration_cast<duration>(now - last_);
   last_ = now;
   return advance(elapsed);
}

frame_clock::Tick frame_clock::advance(duration elapsed) {
   Tick result{};
   if (paused_) return result;
   result.elapsed = std::clamp(elapsed, duration::zero(), maximum_elapsed_);
   accumulator_ += result.elapsed;
   while (accumulator_ >= fixed_step_ && result.fixed_steps < maximum_catch_up_steps_) {
      accumulator_ -= fixed_step_;
      ++result.fixed_steps;
   }
   // Do not retain an unbounded simulation debt after a hitch.
   if (result.fixed_steps == maximum_catch_up_steps_ && accumulator_ >= fixed_step_) {
      accumulator_ = std::chrono::duration_cast<duration>(
          std::chrono::duration_cast<clock::duration>(fixed_step_));
   }
   result.alpha = std::clamp(accumulator_.count() / fixed_step_.count(), 0.0, 1.0);
   fps_elapsed_ += result.elapsed;
   ++frame_count_;
   if (fps_elapsed_ >= std::chrono::seconds(1)) {
      const auto instantaneous = static_cast<double>(frame_count_) / fps_elapsed_.count();
      smoothed_fps_ = smoothed_fps_ == 0.0 ? instantaneous : (smoothed_fps_ * 0.9 + instantaneous * 0.1);
      fps_elapsed_ = {};
      frame_count_ = 0;
   }
   result.fps = smoothed_fps_;
   return result;
}

frame_clock::duration frame_clock::fixed_step() const noexcept { return fixed_step_; }

} // namespace phony
