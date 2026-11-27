#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include <SDL.h>

namespace phony {

struct recorded_input_event {
   std::uint64_t frame{};
   SDL_Event event{};
};

class input {
 public:
   void begin_frame();
   void handle_event(const SDL_Event& event, SDL_Window* window = nullptr);
   [[nodiscard]] bool held(SDL_Scancode key) const;
   [[nodiscard]] bool pressed(SDL_Scancode key) const;
   [[nodiscard]] bool released(SDL_Scancode key) const;
   [[nodiscard]] bool mouse_held(Uint8 button) const;
   [[nodiscard]] bool mouse_pressed(Uint8 button) const;
   [[nodiscard]] bool mouse_released(Uint8 button) const;
   [[nodiscard]] bool controller_held(SDL_GameControllerButton button) const;
   [[nodiscard]] bool controller_pressed(SDL_GameControllerButton button) const;
   [[nodiscard]] bool controller_released(SDL_GameControllerButton button) const;
   [[nodiscard]] int mouse_x() const noexcept;
   [[nodiscard]] int mouse_y() const noexcept;
   [[nodiscard]] int wheel_x() const noexcept;
   [[nodiscard]] int wheel_y() const noexcept;
   [[nodiscard]] float controller_axis(SDL_GameControllerAxis axis) const noexcept;
   bool rumble(Uint32 controller_instance, Uint16 low_frequency, Uint16 high_frequency,
               Uint32 duration_ms) const;
   [[nodiscard]] const std::string& text() const noexcept;
   [[nodiscard]] bool focused() const noexcept;
   void bind_action(std::string name, SDL_Scancode key);
   void bind_axis(std::string name, SDL_GameControllerAxis axis, float scale = 1.0F);
   [[nodiscard]] bool action_held(const std::string& name) const;
   [[nodiscard]] bool action_pressed(const std::string& name) const;
   [[nodiscard]] float axis(const std::string& name) const;
   void set_cursor_captured(bool captured);
   void start_recording();
   [[nodiscard]] std::vector<recorded_input_event> stop_recording();
   void start_playback(std::vector<recorded_input_event> recording);
   void stop_playback();
   [[nodiscard]] std::vector<SDL_Event> playback_events();

 private:
   static constexpr std::size_t key_count = SDL_NUM_SCANCODES;
   std::array<bool, key_count> held_{};
   std::array<bool, key_count> pressed_{};
   std::array<bool, key_count> released_{};
   std::array<bool, 8> mouse_held_{};
   std::array<bool, 8> mouse_pressed_{};
   std::array<bool, 8> mouse_released_{};
   std::array<bool, SDL_CONTROLLER_BUTTON_MAX> controller_held_{};
   std::array<bool, SDL_CONTROLLER_BUTTON_MAX> controller_pressed_{};
   std::array<bool, SDL_CONTROLLER_BUTTON_MAX> controller_released_{};
   std::unordered_map<std::string, SDL_Scancode> actions_;
   struct axis_binding { SDL_GameControllerAxis axis; float scale; };
   std::unordered_map<std::string, axis_binding> axes_;
   std::string text_;
   int mouse_x_{}, mouse_y_{}, wheel_x_{}, wheel_y_{};
   std::array<float, SDL_CONTROLLER_AXIS_MAX> controller_axes_{};
   bool focused_{true};
   std::uint64_t frame_{};
   bool recording_{};
   std::vector<recorded_input_event> recording_events_;
   std::vector<recorded_input_event> playback_;
   std::size_t playback_position_{};
};

} // namespace phony
