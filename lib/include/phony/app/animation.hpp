#pragma once

#include <algorithm>
#include <functional>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include <phony/fwk/math.hpp>

namespace phony {

class animation {
 public:
   virtual ~animation() = default;
   virtual void advance(float seconds) = 0;
   [[nodiscard]] virtual bool finished() const noexcept = 0;
   virtual void cancel() noexcept = 0;
   [[nodiscard]] virtual bool cancelled() const noexcept = 0;
};

template <typename T> class tween final : public animation {
 public:
   using callback = std::function<void(const T&)>;
   tween(T start, T end, float duration_seconds, callback apply, easing curve = easing::linear,
         bool repeat = false, bool ping_pong = false)
       : start_(std::move(start)), end_(std::move(end)), duration_(duration_seconds), apply_(std::move(apply)), curve_(curve), repeat_(repeat), ping_pong_(ping_pong) {
      if (duration_ <= 0.0F || !apply_) throw std::invalid_argument("tween requires a positive duration and callback");
      apply_(start_);
   }
   void advance(float seconds) override {
      if (finished_ || cancelled_ || seconds <= 0.0F) return;
      elapsed_ += seconds;
      if (repeat_) {
         while (elapsed_ >= duration_) {
            elapsed_ -= duration_;
            if (ping_pong_) forward_ = !forward_;
         }
      } else if (elapsed_ >= duration_) {
         elapsed_ = duration_;
         finished_ = true;
      }
      const auto progress = ease(curve_, elapsed_ / duration_);
      apply_(forward_ ? start_ + (end_ - start_) * progress : end_ + (start_ - end_) * progress);
   }
   [[nodiscard]] bool finished() const noexcept override { return finished_; }
   void cancel() noexcept override { cancelled_ = true; }
   [[nodiscard]] bool cancelled() const noexcept override { return cancelled_; }
 private:
   T start_;
   T end_;
   float duration_{};
   float elapsed_{};
   callback apply_;
   easing curve_{};
   bool repeat_{};
   bool ping_pong_{};
   bool forward_{true};
   bool finished_{};
   bool cancelled_{};
};

class animation_sequence final : public animation {
 public:
   void add(std::unique_ptr<animation> value) { if (!value) throw std::invalid_argument("sequence animation must not be null"); values_.push_back(std::move(value)); }
   void advance(float seconds) override {
      if (cancelled_ || seconds <= 0.0F) return;
      while (index_ < values_.size()) {
         auto& current = *values_[index_];
         current.advance(seconds);
         if (!current.finished() && !current.cancelled()) break;
         ++index_;
      }
   }
   [[nodiscard]] bool finished() const noexcept override { return index_ == values_.size(); }
   void cancel() noexcept override { cancelled_ = true; for (auto& value : values_) value->cancel(); }
   [[nodiscard]] bool cancelled() const noexcept override { return cancelled_; }
 private:
   std::vector<std::unique_ptr<animation>> values_;
   std::size_t index_{};
   bool cancelled_{};
};

class animation_parallel final : public animation {
 public:
   void add(std::unique_ptr<animation> value) { if (!value) throw std::invalid_argument("parallel animation must not be null"); values_.push_back(std::move(value)); }
   void advance(float seconds) override { if (!cancelled_) for (auto& value : values_) value->advance(seconds); }
   [[nodiscard]] bool finished() const noexcept override {
      return std::all_of(values_.begin(), values_.end(), [](const auto& value) { return value->finished() || value->cancelled(); });
   }
   void cancel() noexcept override { cancelled_ = true; for (auto& value : values_) value->cancel(); }
   [[nodiscard]] bool cancelled() const noexcept override { return cancelled_; }
 private:
   std::vector<std::unique_ptr<animation>> values_;
   bool cancelled_{};
};

class animation_callback final : public animation {
 public:
   explicit animation_callback(std::function<void()> callback) : callback_(std::move(callback)) { if (!callback_) throw std::invalid_argument("animation callback must not be empty"); }
   void advance(float) override { if (!cancelled_ && !finished_) { callback_(); finished_ = true; } }
   [[nodiscard]] bool finished() const noexcept override { return finished_; }
   void cancel() noexcept override { cancelled_ = true; }
   [[nodiscard]] bool cancelled() const noexcept override { return cancelled_; }
 private: std::function<void()> callback_; bool finished_{}; bool cancelled_{};
};

} // namespace phony
