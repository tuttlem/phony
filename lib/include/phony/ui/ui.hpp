#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <SDL.h>

// This is deliberately renderer-independent.  Phony's renderer receives a
// stable layout/focus model instead of every game re-implementing input rules.
namespace phony::ui {

// Semantic UI actions. These are deliberately independent from physical keys,
// controller buttons, or a platform input API.
enum class key { up, down, left, right, accept, cancel, backspace, del, home, end };

struct event {
   enum class kind {
      key_down,
      text,
      pointer_move,
      pointer_press,
      pointer_release,
      scroll,
      focus_lost
   } type{};
   key pressed{key::accept};
   std::string text{}; // UTF-8 text reported by the platform.
   int x{};
   int y{};
   int wheel_x{};
   int wheel_y{};
   std::uint8_t button{};

   [[nodiscard]] static event key_down(key value) {
      return {kind::key_down, value, {}, 0, 0, 0, 0, 0};
   }
   [[nodiscard]] static event text_input(std::string value) {
      return {kind::text, key::accept, std::move(value), 0, 0, 0, 0, 0};
   }
   [[nodiscard]] static event pointer_move(int x, int y) {
      return {kind::pointer_move, key::accept, {}, x, y, 0, 0, 0};
   }
   [[nodiscard]] static event pointer_press(int x, int y, std::uint8_t button) {
      return {kind::pointer_press, key::accept, {}, x, y, 0, 0, button};
   }
   [[nodiscard]] static event pointer_release(int x, int y, std::uint8_t button) {
      return {kind::pointer_release, key::accept, {}, x, y, 0, 0, button};
   }
   [[nodiscard]] static event scroll(int x, int y) {
      return {kind::scroll, key::accept, {}, 0, 0, x, y, 0};
   }
   [[nodiscard]] static event focus_lost() {
      return {kind::focus_lost, key::accept, {}, 0, 0, 0, 0, 0};
   }
};

// Default physical bindings for common menu controls. Games may provide a
// different binding set per player, locale, or accessibility profile.
struct input_bindings {
   SDL_Scancode up{SDL_SCANCODE_UP};
   SDL_Scancode down{SDL_SCANCODE_DOWN};
   SDL_Scancode left{SDL_SCANCODE_LEFT};
   SDL_Scancode right{SDL_SCANCODE_RIGHT};
   SDL_Scancode accept{SDL_SCANCODE_RETURN};
   SDL_Scancode alternate_accept{SDL_SCANCODE_SPACE};
   SDL_Scancode cancel{SDL_SCANCODE_ESCAPE};
   SDL_Scancode backspace{SDL_SCANCODE_BACKSPACE};
   SDL_Scancode del{SDL_SCANCODE_DELETE};
   SDL_Scancode home{SDL_SCANCODE_HOME};
   SDL_Scancode end{SDL_SCANCODE_END};
   SDL_GameControllerButton controller_up{SDL_CONTROLLER_BUTTON_DPAD_UP};
   SDL_GameControllerButton controller_down{SDL_CONTROLLER_BUTTON_DPAD_DOWN};
   SDL_GameControllerButton controller_left{SDL_CONTROLLER_BUTTON_DPAD_LEFT};
   SDL_GameControllerButton controller_right{SDL_CONTROLLER_BUTTON_DPAD_RIGHT};
   SDL_GameControllerButton controller_accept{SDL_CONTROLLER_BUTTON_A};
   SDL_GameControllerButton controller_cancel{SDL_CONTROLLER_BUTTON_B};
};

// Translates platform events at the application boundary. Controls receive
// only semantic events and therefore remain portable and deterministic.
class input_adapter {
 public:
   explicit input_adapter(input_bindings bindings = {});
   void set_bindings(input_bindings bindings) noexcept;
   [[nodiscard]] const input_bindings& bindings() const noexcept;
   [[nodiscard]] std::optional<event> translate(const SDL_Event& platform_event) const;

 private:
   [[nodiscard]] std::optional<key> translate_key(SDL_Scancode physical_key) const noexcept;
   [[nodiscard]] std::optional<key>
   translate_button(SDL_GameControllerButton button) const noexcept;
   input_bindings bindings_;
};

class control {
 public:
   explicit control(std::string id, bool focusable = true);
   virtual ~control() = default;
   control(const control&) = delete;
   control& operator=(const control&) = delete;

   [[nodiscard]] std::string_view id() const noexcept;
   [[nodiscard]] bool enabled() const noexcept;
   [[nodiscard]] bool focusable() const noexcept;
   void set_enabled(bool enabled) noexcept;
   virtual bool handle(const event& input);

 private:
   std::string id_;
   bool enabled_{true};
   bool focusable_{};
};

class label final : public control {
 public:
   explicit label(std::string text);
   [[nodiscard]] std::string_view text() const noexcept;

 private:
   std::string text_;
};

class button final : public control {
 public:
   using callback = std::function<void()>;
   button(std::string id, std::string text, callback on_click = {});
   [[nodiscard]] std::string_view text() const noexcept;
   bool handle(const event& input) override;

 private:
   std::string text_;
   callback on_click_;
};

class toggle final : public control {
 public:
   using callback = std::function<void(bool)>;
   toggle(std::string id, std::string text, bool value = false, callback on_change = {});
   [[nodiscard]] std::string_view text() const noexcept;
   [[nodiscard]] bool value() const noexcept;
   void set_value(bool value);
   bool handle(const event& input) override;

 private:
   std::string text_;
   bool value_{};
   callback on_change_;
};

class slider final : public control {
 public:
   using callback = std::function<void(int)>;
   slider(std::string id,
          std::string text,
          int minimum,
          int maximum,
          int value,
          callback on_change = {});
   [[nodiscard]] std::string_view text() const noexcept;
   [[nodiscard]] int value() const noexcept;
   void set_value(int value);
   bool handle(const event& input) override;

 private:
   std::string text_;
   int minimum_{};
   int maximum_{};
   int value_{};
   callback on_change_;
};

class text_field final : public control {
 public:
   using callback = std::function<void(std::string_view)>;
   text_field(std::string id,
              std::string value = {},
              std::size_t maximum_bytes = 256,
              callback on_change = {});
   [[nodiscard]] std::string_view value() const noexcept;
   [[nodiscard]] std::size_t cursor() const noexcept;
   void set_value(std::string value);
   bool handle(const event& input) override;

 private:
   void changed();
   std::string value_;
   std::size_t maximum_bytes_{};
   std::size_t cursor_{};
   callback on_change_;
};

class screen {
 public:
   explicit screen(std::string id);
   [[nodiscard]] std::string_view id() const noexcept;
   template <typename T, typename... Args> T& add(Args&&... args) {
      auto item = std::make_unique<T>(std::forward<Args>(args)...);
      auto& reference = *item;
      controls_.push_back(std::move(item));
      if (focused_ == no_focus && reference.enabled() && reference.focusable())
         focused_ = controls_.size() - 1U;
      return reference;
   }
   [[nodiscard]] const std::vector<std::unique_ptr<control>>& controls() const noexcept;
   [[nodiscard]] control* focused() const noexcept;
   void next();
   void previous();
   bool handle(const event& input);

 private:
   static constexpr std::size_t no_focus = static_cast<std::size_t>(-1);
   void normalize_focus();
   void move(int direction);
   std::string id_;
   std::vector<std::unique_ptr<control>> controls_;
   std::size_t focused_{no_focus};
};

class screen_stack {
 public:
   void push(std::shared_ptr<screen> value);
   [[nodiscard]] bool pop();
   [[nodiscard]] std::shared_ptr<screen> top() const noexcept;
   [[nodiscard]] std::size_t size() const noexcept;
   bool handle(const event& input);

 private:
   std::vector<std::shared_ptr<screen>> screens_;
};

class confirm_dialog final : public screen {
 public:
   using callback = std::function<void(bool)>;
   confirm_dialog(std::string id, std::string message, callback finished = {});
   [[nodiscard]] std::string_view message() const noexcept;

 private:
   std::string message_;
};

} // namespace phony::ui
