#include <phony/fwk/input.hpp>

#include <stdexcept>

namespace phony {

void input::begin_frame() {
   ++frame_; pressed_.fill(false); released_.fill(false); mouse_pressed_.fill(false); mouse_released_.fill(false);
   controller_pressed_.fill(false); controller_released_.fill(false); text_.clear(); wheel_x_ = 0; wheel_y_ = 0;
}
void input::handle_event(const SDL_Event& event, SDL_Window* window) {
   if (recording_) recording_events_.push_back({frame_, event});
   switch (event.type) {
   case SDL_KEYDOWN:
      if (event.key.keysym.scancode < key_count) { const auto key = event.key.keysym.scancode; pressed_[key] = !event.key.repeat && !held_[key]; held_[key] = true; } break;
   case SDL_KEYUP:
      if (event.key.keysym.scancode < key_count) { const auto key = event.key.keysym.scancode; released_[key] = held_[key]; held_[key] = false; } break;
   case SDL_TEXTINPUT: text_ += event.text.text; break;
   case SDL_MOUSEMOTION:
      mouse_x_ = event.motion.x; mouse_y_ = event.motion.y;
      // SDL motion uses window coordinates. Convert to drawable pixels for GL consumers.
      if (window != nullptr) {
         int logical_width = 0, logical_height = 0, drawable_width = 0, drawable_height = 0;
         SDL_GetWindowSize(window, &logical_width, &logical_height);
         SDL_GL_GetDrawableSize(window, &drawable_width, &drawable_height);
         if (logical_width > 0 && logical_height > 0) {
            mouse_x_ = event.motion.x * drawable_width / logical_width;
            mouse_y_ = event.motion.y * drawable_height / logical_height;
         }
      }
      break;
   case SDL_MOUSEBUTTONDOWN:
      if (event.button.button < mouse_held_.size()) { mouse_pressed_[event.button.button] = !mouse_held_[event.button.button]; mouse_held_[event.button.button] = true; }
      break;
   case SDL_MOUSEBUTTONUP:
      if (event.button.button < mouse_held_.size()) { mouse_released_[event.button.button] = mouse_held_[event.button.button]; mouse_held_[event.button.button] = false; }
      break;
   case SDL_MOUSEWHEEL: wheel_x_ += event.wheel.x; wheel_y_ += event.wheel.y; break;
   case SDL_WINDOWEVENT:
      if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) { focused_ = false; held_.fill(false); mouse_held_.fill(false); }
      if (event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) focused_ = true;
      break;
   case SDL_CONTROLLERBUTTONDOWN:
      if (event.cbutton.button < controller_held_.size()) { controller_pressed_[event.cbutton.button] = !controller_held_[event.cbutton.button]; controller_held_[event.cbutton.button] = true; }
      break;
   case SDL_CONTROLLERBUTTONUP:
      if (event.cbutton.button < controller_held_.size()) { controller_released_[event.cbutton.button] = controller_held_[event.cbutton.button]; controller_held_[event.cbutton.button] = false; }
      break;
   case SDL_CONTROLLERAXISMOTION:
      if (event.caxis.axis < controller_axes_.size()) {
         constexpr float deadzone = 0.15F;
         const float value = static_cast<float>(event.caxis.value) / 32767.0F;
         controller_axes_[event.caxis.axis] = std::abs(value) < deadzone ? 0.0F : value;
      }
      break;
   default: break;
   }
   (void)window;
}
bool input::held(SDL_Scancode key) const { return key >= 0 && key < key_count && held_[key]; }
bool input::pressed(SDL_Scancode key) const { return key >= 0 && key < key_count && pressed_[key]; }
bool input::released(SDL_Scancode key) const { return key >= 0 && key < key_count && released_[key]; }
bool input::mouse_held(Uint8 button) const { return button < mouse_held_.size() && mouse_held_[button]; }
bool input::mouse_pressed(Uint8 button) const { return button < mouse_pressed_.size() && mouse_pressed_[button]; }
bool input::mouse_released(Uint8 button) const { return button < mouse_released_.size() && mouse_released_[button]; }
bool input::controller_held(SDL_GameControllerButton button) const { return button >= 0 && button < SDL_CONTROLLER_BUTTON_MAX && controller_held_[button]; }
bool input::controller_pressed(SDL_GameControllerButton button) const { return button >= 0 && button < SDL_CONTROLLER_BUTTON_MAX && controller_pressed_[button]; }
bool input::controller_released(SDL_GameControllerButton button) const { return button >= 0 && button < SDL_CONTROLLER_BUTTON_MAX && controller_released_[button]; }
int input::mouse_x() const noexcept { return mouse_x_; } int input::mouse_y() const noexcept { return mouse_y_; }
int input::wheel_x() const noexcept { return wheel_x_; } int input::wheel_y() const noexcept { return wheel_y_; }
float input::controller_axis(SDL_GameControllerAxis axis) const noexcept {
   return axis >= 0 && axis < static_cast<SDL_GameControllerAxis>(controller_axes_.size()) ? controller_axes_[axis] : 0.0F;
}
bool input::rumble(Uint32 controller_instance, Uint16 low_frequency, Uint16 high_frequency, Uint32 duration_ms) const {
   SDL_GameController* controller = SDL_GameControllerFromInstanceID(static_cast<SDL_JoystickID>(controller_instance));
   return controller != nullptr && SDL_GameControllerRumble(controller, low_frequency, high_frequency, duration_ms) == 0;
}
const std::string& input::text() const noexcept { return text_; } bool input::focused() const noexcept { return focused_; }
void input::bind_action(std::string name, SDL_Scancode key) { if (name.empty()) throw std::invalid_argument("Action name is empty"); actions_[std::move(name)] = key; }
void input::bind_axis(std::string name, SDL_GameControllerAxis axis, float scale) {
   if (name.empty() || axis < 0 || axis >= SDL_CONTROLLER_AXIS_MAX) throw std::invalid_argument("Invalid axis binding");
   axes_[std::move(name)] = {axis, scale};
}
bool input::action_held(const std::string& name) const { const auto it = actions_.find(name); return it != actions_.end() && held(it->second); }
bool input::action_pressed(const std::string& name) const { const auto it = actions_.find(name); return it != actions_.end() && pressed(it->second); }
float input::axis(const std::string& name) const {
   const auto it = axes_.find(name);
   return it == axes_.end() ? 0.0F : controller_axis(it->second.axis) * it->second.scale;
}
void input::set_cursor_captured(bool captured) { SDL_SetRelativeMouseMode(captured ? SDL_TRUE : SDL_FALSE); }
void input::start_recording() { recording_events_.clear(); recording_ = true; }
std::vector<recorded_input_event> input::stop_recording() { recording_ = false; return std::move(recording_events_); }
void input::start_playback(std::vector<recorded_input_event> recording) {
   playback_ = std::move(recording); playback_position_ = 0;
}
void input::stop_playback() { playback_.clear(); playback_position_ = 0; }
std::vector<SDL_Event> input::playback_events() {
   std::vector<SDL_Event> events;
   while (playback_position_ < playback_.size() && playback_[playback_position_].frame <= frame_) {
      if (playback_[playback_position_].frame == frame_) events.push_back(playback_[playback_position_].event);
      ++playback_position_;
   }
   return events;
}

} // namespace phony
