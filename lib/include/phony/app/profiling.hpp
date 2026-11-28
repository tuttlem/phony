#pragma once

#include <chrono>
#include <functional>
#include <string_view>

namespace phony {

// Lightweight opt-in scoped tracing; applications can forward samples to Tracy
// or another profiler without making that dependency part of the runtime.
class scoped_profile {
 public:
   using sink = std::function<void(std::string_view, std::chrono::nanoseconds)>;
   scoped_profile(std::string_view name, sink report) : name_(name), report_(std::move(report)), started_(clock::now()) {}
   ~scoped_profile() { if (report_) report_(name_, std::chrono::duration_cast<std::chrono::nanoseconds>(clock::now() - started_)); }
   scoped_profile(const scoped_profile&) = delete;
   scoped_profile& operator=(const scoped_profile&) = delete;
 private:
   using clock = std::chrono::steady_clock;
   std::string_view name_; sink report_; clock::time_point started_;
};
} // namespace phony
