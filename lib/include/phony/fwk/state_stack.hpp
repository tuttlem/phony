#pragma once

#include <memory>
#include <vector>

#include <phony/fwk/layer.hpp>

namespace phony {

class state_stack {
 public:
   ~state_stack();
   enum class command_type { push, pop, replace, clear, quit };
   struct command { command_type type; std::shared_ptr<layer> state{}; };

   void push(std::shared_ptr<layer> layer);
   void pop();
   void replace(std::shared_ptr<layer> layer);
   void clear();
   void quit();
   void apply_pending();
   bool dispatch(const SDL_Event& event);
   void fixed_update(std::chrono::duration<double> dt);
   void update(std::chrono::duration<double> dt);
   void render(double alpha);
   [[nodiscard]] bool running() const noexcept;
   [[nodiscard]] std::size_t size() const noexcept;

 private:
   std::vector<std::shared_ptr<layer>> layers_;
   std::vector<command> pending_;
   bool running_{true};
};

} // namespace phony
