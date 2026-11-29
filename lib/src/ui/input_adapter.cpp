#include <phony/ui/ui.hpp>

namespace phony::ui {

input_adapter::input_adapter(input_bindings bindings) : bindings_(bindings) {}
void input_adapter::set_bindings(input_bindings bindings) noexcept {
   bindings_ = bindings;
}
const input_bindings& input_adapter::bindings() const noexcept {
   return bindings_;
}

std::optional<key> input_adapter::translate_key(SDL_Scancode physical_key) const noexcept {
   if (physical_key == bindings_.up)
      return key::up;
   if (physical_key == bindings_.down)
      return key::down;
   if (physical_key == bindings_.left)
      return key::left;
   if (physical_key == bindings_.right)
      return key::right;
   if (physical_key == bindings_.accept || physical_key == bindings_.alternate_accept)
      return key::accept;
   if (physical_key == bindings_.cancel)
      return key::cancel;
   if (physical_key == bindings_.backspace)
      return key::backspace;
   if (physical_key == bindings_.del)
      return key::del;
   if (physical_key == bindings_.home)
      return key::home;
   if (physical_key == bindings_.end)
      return key::end;
   return std::nullopt;
}

std::optional<key> input_adapter::translate_button(SDL_GameControllerButton button) const noexcept {
   if (button == bindings_.controller_up)
      return key::up;
   if (button == bindings_.controller_down)
      return key::down;
   if (button == bindings_.controller_left)
      return key::left;
   if (button == bindings_.controller_right)
      return key::right;
   if (button == bindings_.controller_accept)
      return key::accept;
   if (button == bindings_.controller_cancel)
      return key::cancel;
   return std::nullopt;
}

std::optional<event> input_adapter::translate(const SDL_Event& platform_event) const {
   switch (platform_event.type) {
   case SDL_KEYDOWN: {
      const auto mapped = translate_key(platform_event.key.keysym.scancode);
      return mapped ? std::optional{event::key_down(*mapped)} : std::nullopt;
   }
   case SDL_CONTROLLERBUTTONDOWN: {
      const auto mapped =
          translate_button(static_cast<SDL_GameControllerButton>(platform_event.cbutton.button));
      return mapped ? std::optional{event::key_down(*mapped)} : std::nullopt;
   }
   case SDL_TEXTINPUT:
      return event::text_input(platform_event.text.text);
   case SDL_MOUSEMOTION:
      return event::pointer_move(platform_event.motion.x, platform_event.motion.y);
   case SDL_MOUSEBUTTONDOWN:
      return event::pointer_press(platform_event.button.x,
                                  platform_event.button.y,
                                  platform_event.button.button);
   case SDL_MOUSEBUTTONUP:
      return event::pointer_release(platform_event.button.x,
                                    platform_event.button.y,
                                    platform_event.button.button);
   case SDL_MOUSEWHEEL:
      return event::scroll(platform_event.wheel.x, platform_event.wheel.y);
   case SDL_WINDOWEVENT:
      return platform_event.window.event == SDL_WINDOWEVENT_FOCUS_LOST
                 ? std::optional{event::focus_lost()}
                 : std::nullopt;
   default:
      return std::nullopt;
   }
}

} // namespace phony::ui
