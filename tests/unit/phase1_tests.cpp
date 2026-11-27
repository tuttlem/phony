#include <phony/phony.hpp>

#include <cstdlib>
#include <iostream>
#include <memory>

namespace {

void expect(bool condition, const char* message) {
   if (!condition) {
      std::cerr << "test failure: " << message << '\n';
      std::exit(EXIT_FAILURE);
   }
}

class tracking_layer final : public phony::layer {
 public:
   explicit tracking_layer(bool blocks_input = true) : blocks_input_(blocks_input) {}
   void on_attach() override { ++attached; }
   void on_detach() override { ++detached; }
   bool handle_event(const SDL_Event&) override { ++events; return false; }
   [[nodiscard]] bool blocks_input_below() const override { return blocks_input_; }
   int attached{};
   int detached{};
   int events{};
 private:
   bool blocks_input_;
};

} // namespace

int main() {
   phony::state_stack states;
   auto game = std::make_shared<tracking_layer>();
   auto hud = std::make_shared<tracking_layer>(false);
   auto menu = std::make_shared<tracking_layer>();

   states.push(game);
   states.push(hud);
   states.apply_pending();
   expect(game->attached == 1 && hud->attached == 1, "layers attach at a deferred command boundary");

   SDL_Event event{};
   event.type = SDL_USEREVENT;
   states.dispatch(event);
   expect(hud->events == 1 && game->events == 1, "non-blocking overlay propagates input to the game layer");

   states.push(menu);
   states.apply_pending();
   states.dispatch(event);
   expect(menu->events == 1 && hud->events == 1, "blocking overlay stops input propagation");

   states.replace(game);
   states.apply_pending();
   expect(menu->detached == 1 && states.size() == 3, "replace detaches only the active overlay");
   return EXIT_SUCCESS;
}
