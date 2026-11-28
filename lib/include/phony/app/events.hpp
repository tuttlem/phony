#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

namespace phony {

template <typename Event> class event_queue {
 public:
   using handler = std::function<void(const Event&)>;
   struct subscription { std::uint64_t id{}; };
   [[nodiscard]] subscription subscribe(handler callback) {
      const auto id = next_id_++;
      subscribers_.push_back({id, std::move(callback), true});
      return {id};
   }
   void unsubscribe(subscription value) noexcept {
      for (auto& entry : subscribers_) if (entry.id == value.id) entry.active = false;
      if (!dispatching_) compact();
   }
   void push(Event value) { queued_.push_back(std::move(value)); }
   void dispatch() {
      dispatching_ = true;
      for (const auto& event : queued_) for (auto& entry : subscribers_) if (entry.active) { entry.callback(event); ++delivered_; }
      queued_.clear(); dispatching_ = false; compact();
   }
   [[nodiscard]] std::size_t pending() const noexcept { return queued_.size(); }
   [[nodiscard]] std::size_t delivered() const noexcept { return delivered_; }
   [[nodiscard]] std::size_t subscribers() const noexcept { return static_cast<std::size_t>(std::count_if(subscribers_.begin(), subscribers_.end(), [](const auto& entry) { return entry.active; })); }
 private:
   struct subscriber { std::uint64_t id; handler callback; bool active; };
   void compact() { subscribers_.erase(std::remove_if(subscribers_.begin(), subscribers_.end(), [](const auto& entry) { return !entry.active; }), subscribers_.end()); }
   std::vector<Event> queued_;
   std::vector<subscriber> subscribers_;
   std::uint64_t next_id_{1};
   std::size_t delivered_{};
   bool dispatching_{};
};

} // namespace phony
