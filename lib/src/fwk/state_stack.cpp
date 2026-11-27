#include <phony/fwk/state_stack.hpp>

#include <stdexcept>

namespace phony {

state_stack::~state_stack() {
   while (!layers_.empty()) { layers_.back()->on_detach(); layers_.pop_back(); }
}

void state_stack::push(std::shared_ptr<layer> layer) {
   if (!layer) throw std::invalid_argument("Cannot push a null layer");
   pending_.push_back({command_type::push, std::move(layer)});
}
void state_stack::pop() { pending_.push_back({command_type::pop, {}}); }
void state_stack::replace(std::shared_ptr<layer> layer) {
   if (!layer) throw std::invalid_argument("Cannot replace with a null layer");
   pending_.push_back({command_type::replace, std::move(layer)});
}
void state_stack::clear() { pending_.push_back({command_type::clear, {}}); }
void state_stack::quit() { pending_.push_back({command_type::quit, {}}); }

void state_stack::apply_pending() {
   for (auto& pending_command : pending_) {
      switch (pending_command.type) {
      case command_type::push:
         layers_.push_back(std::move(pending_command.state)); layers_.back()->on_attach(); break;
      case command_type::pop:
         if (!layers_.empty()) { layers_.back()->on_detach(); layers_.pop_back(); } break;
      case command_type::replace:
         if (!layers_.empty()) { layers_.back()->on_detach(); layers_.pop_back(); }
         layers_.push_back(std::move(pending_command.state)); layers_.back()->on_attach(); break;
      case command_type::clear:
         while (!layers_.empty()) { layers_.back()->on_detach(); layers_.pop_back(); } break;
      case command_type::quit: running_ = false; break;
      }
   }
   pending_.clear();
}

bool state_stack::dispatch(const SDL_Event& event) {
   for (auto it = layers_.rbegin(); it != layers_.rend(); ++it) {
      if ((*it)->handle_event(event)) return true;
      if ((*it)->blocks_input_below()) break;
   }
   return false;
}

template <typename Fn, typename Blocking>
static void propagate(std::vector<std::shared_ptr<layer>>& layers, Fn fn, Blocking blocks) {
   auto first = layers.end();
   for (auto it = layers.rbegin(); it != layers.rend(); ++it) {
      first = std::prev(it.base());
      if (blocks(**it)) break;
   }
   for (auto it = first; it != layers.end(); ++it) fn(**it);
}

void state_stack::fixed_update(std::chrono::duration<double> dt) {
   propagate(layers_, [dt](layer& value) { value.fixed_update(dt); },
             [](const layer& value) { return value.blocks_update_below(); });
}
void state_stack::update(std::chrono::duration<double> dt) {
   propagate(layers_, [dt](layer& value) { value.update(dt); },
             [](const layer& value) { return value.blocks_update_below(); });
}
void state_stack::render(double alpha) {
   propagate(layers_, [alpha](layer& value) { value.render(alpha); },
             [](const layer& value) { return value.blocks_render_below(); });
}
bool state_stack::running() const noexcept { return running_; }
std::size_t state_stack::size() const noexcept { return layers_.size(); }

} // namespace phony
