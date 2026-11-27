#pragma once

#include <chrono>

#include <SDL.h>

namespace phony {

class layer {
 public:
   virtual ~layer() = default;
   virtual void on_attach() {}
   virtual void on_detach() {}
   virtual bool handle_event(const SDL_Event&) { return false; }
   virtual void fixed_update(std::chrono::duration<double>) {}
   virtual void update(std::chrono::duration<double>) {}
   virtual void render(double) {}
   // An overlay may stop propagation to layers below it.
   [[nodiscard]] virtual bool blocks_input_below() const { return true; }
   [[nodiscard]] virtual bool blocks_update_below() const { return true; }
   [[nodiscard]] virtual bool blocks_render_below() const { return false; }
};

} // namespace phony
