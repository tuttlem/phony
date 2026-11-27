#include <phony/phony.hpp>

#include <chrono>
#include <iostream>
#include <memory>

namespace {

class play_layer final : public phony::layer {
 public:
   void fixed_update(std::chrono::duration<double> dt) override { simulated_seconds_ += dt.count(); }
   [[nodiscard]] double simulated_seconds() const noexcept { return simulated_seconds_; }
 private:
   double simulated_seconds_{};
};

class pause_overlay final : public phony::layer {
 public:
   [[nodiscard]] bool blocks_update_below() const override { return true; }
   [[nodiscard]] bool blocks_render_below() const override { return false; }
};

} // namespace

int main() {
   phony::state_stack states;
   auto play = std::make_shared<play_layer>();
   states.push(play);
   states.apply_pending();
   states.fixed_update(std::chrono::milliseconds(16));

   // Overlay commands take effect at a frame boundary. It pauses simulation
   // below it while still allowing the game layer to render beneath the UI.
   states.push(std::make_shared<pause_overlay>());
   states.apply_pending();
   states.fixed_update(std::chrono::milliseconds(16));

   std::cout << "simulated seconds: " << play->simulated_seconds() << '\n';
   return 0;
}
