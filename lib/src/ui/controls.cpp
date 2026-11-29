#include <phony/ui/ui.hpp>

#include <algorithm>
#include <stdexcept>

namespace phony::ui {
namespace {
[[nodiscard]] bool utf8_continuation(unsigned char byte) {
   return (byte & 0xC0U) == 0x80U;
}
[[nodiscard]] std::size_t previous_codepoint(std::string_view text, std::size_t cursor) {
   if (cursor == 0U)
      return 0U;
   --cursor;
   while (cursor > 0U && utf8_continuation(static_cast<unsigned char>(text[cursor])))
      --cursor;
   return cursor;
}
[[nodiscard]] std::size_t next_codepoint(std::string_view text, std::size_t cursor) {
   if (cursor >= text.size())
      return text.size();
   ++cursor;
   while (cursor < text.size() && utf8_continuation(static_cast<unsigned char>(text[cursor])))
      ++cursor;
   return cursor;
}
} // namespace

control::control(std::string id, bool focusable) : id_(std::move(id)), focusable_(focusable) {
   if (id_.empty())
      throw std::invalid_argument("UI control id must not be empty");
}
std::string_view control::id() const noexcept {
   return id_;
}
bool control::enabled() const noexcept {
   return enabled_;
}
bool control::focusable() const noexcept {
   return focusable_;
}
void control::set_enabled(bool enabled) noexcept {
   enabled_ = enabled;
}
bool control::handle(const event&) {
   return false;
}

label::label(std::string text) : control("label:" + text, false), text_(std::move(text)) {}
std::string_view label::text() const noexcept {
   return text_;
}

button::button(std::string id, std::string text, callback on_click)
    : control(std::move(id)), text_(std::move(text)), on_click_(std::move(on_click)) {}
std::string_view button::text() const noexcept {
   return text_;
}
bool button::handle(const event& input) {
   if (input.type != event::kind::key_down || input.pressed != key::accept)
      return false;
   if (on_click_)
      on_click_();
   return true;
}

toggle::toggle(std::string id, std::string text, bool value, callback on_change)
    : control(std::move(id)), text_(std::move(text)), value_(value),
      on_change_(std::move(on_change)) {}
std::string_view toggle::text() const noexcept {
   return text_;
}
bool toggle::value() const noexcept {
   return value_;
}
void toggle::set_value(bool value) {
   if (value_ != value) {
      value_ = value;
      if (on_change_)
         on_change_(value_);
   }
}
bool toggle::handle(const event& input) {
   if (input.type != event::kind::key_down ||
       (input.pressed != key::accept && input.pressed != key::left && input.pressed != key::right))
      return false;
   set_value(!value_);
   return true;
}

slider::slider(
    std::string id, std::string text, int minimum, int maximum, int value, callback on_change)
    : control(std::move(id)), text_(std::move(text)), minimum_(minimum), maximum_(maximum),
      value_(value), on_change_(std::move(on_change)) {
   if (minimum_ > maximum_)
      throw std::invalid_argument("UI slider minimum exceeds maximum");
   value_ = std::clamp(value_, minimum_, maximum_);
}
std::string_view slider::text() const noexcept {
   return text_;
}
int slider::value() const noexcept {
   return value_;
}
void slider::set_value(int value) {
   const int clamped = std::clamp(value, minimum_, maximum_);
   if (value_ != clamped) {
      value_ = clamped;
      if (on_change_)
         on_change_(value_);
   }
}
bool slider::handle(const event& input) {
   if (input.type != event::kind::key_down)
      return false;
   if (input.pressed == key::left) {
      set_value(value_ - 1);
      return true;
   }
   if (input.pressed == key::right) {
      set_value(value_ + 1);
      return true;
   }
   return false;
}

text_field::text_field(std::string id,
                       std::string value,
                       std::size_t maximum_bytes,
                       callback on_change)
    : control(std::move(id)), value_(std::move(value)), maximum_bytes_(maximum_bytes),
      cursor_(value_.size()), on_change_(std::move(on_change)) {
   if (maximum_bytes_ == 0U)
      throw std::invalid_argument("UI text field capacity must be positive");
   if (value_.size() > maximum_bytes_)
      throw std::invalid_argument("Initial text field value exceeds capacity");
}
std::string_view text_field::value() const noexcept {
   return value_;
}
std::size_t text_field::cursor() const noexcept {
   return cursor_;
}
void text_field::set_value(std::string value) {
   if (value.size() > maximum_bytes_)
      throw std::invalid_argument("Text field value exceeds capacity");
   value_ = std::move(value);
   cursor_ = value_.size();
   changed();
}
void text_field::changed() {
   if (on_change_)
      on_change_(value_);
}
bool text_field::handle(const event& input) {
   if (input.type == event::kind::text) {
      if (input.text.empty() || value_.size() + input.text.size() > maximum_bytes_)
         return !input.text.empty();
      value_.insert(cursor_, input.text);
      cursor_ += input.text.size();
      changed();
      return true;
   }
   if (input.type != event::kind::key_down)
      return false;
   switch (input.pressed) {
   case key::left:
      cursor_ = previous_codepoint(value_, cursor_);
      return true;
   case key::right:
      cursor_ = next_codepoint(value_, cursor_);
      return true;
   case key::home:
      cursor_ = 0U;
      return true;
   case key::end:
      cursor_ = value_.size();
      return true;
   case key::backspace: {
      const auto start = previous_codepoint(value_, cursor_);
      if (start == cursor_)
         return true;
      value_.erase(start, cursor_ - start);
      cursor_ = start;
      changed();
      return true;
   }
   case key::del: {
      const auto finish = next_codepoint(value_, cursor_);
      if (finish == cursor_)
         return true;
      value_.erase(cursor_, finish - cursor_);
      changed();
      return true;
   }
   default:
      return false;
   }
}

screen::screen(std::string id) : id_(std::move(id)) {
   if (id_.empty())
      throw std::invalid_argument("UI screen id must not be empty");
}
std::string_view screen::id() const noexcept {
   return id_;
}
const std::vector<std::unique_ptr<control>>& screen::controls() const noexcept {
   return controls_;
}
control* screen::focused() const noexcept {
   if (focused_ != no_focus && controls_[focused_]->enabled() && controls_[focused_]->focusable())
      return controls_[focused_].get();
   for (const auto& item : controls_)
      if (item->enabled() && item->focusable())
         return item.get();
   return nullptr;
}
void screen::normalize_focus() {
   if (focused_ != no_focus && controls_[focused_]->enabled() && controls_[focused_]->focusable())
      return;
   focused_ = no_focus;
   for (std::size_t index = 0; index < controls_.size(); ++index) {
      if (controls_[index]->enabled() && controls_[index]->focusable()) {
         focused_ = index;
         return;
      }
   }
}
void screen::move(int direction) {
   normalize_focus();
   if (controls_.empty())
      return;
   for (std::size_t attempts = 0; attempts < controls_.size(); ++attempts) {
      const auto count = static_cast<int>(controls_.size());
      const auto current =
          focused_ == no_focus ? (direction > 0 ? -1 : 0) : static_cast<int>(focused_);
      const auto next = (current + direction + count) % count;
      focused_ = static_cast<std::size_t>(next);
      if (controls_[focused_]->enabled() && controls_[focused_]->focusable())
         return;
   }
   focused_ = no_focus;
}
void screen::next() {
   move(1);
}
void screen::previous() {
   move(-1);
}
bool screen::handle(const event& input) {
   normalize_focus();
   if (input.type == event::kind::key_down && input.pressed == key::down) {
      next();
      return true;
   }
   if (input.type == event::kind::key_down && input.pressed == key::up) {
      previous();
      return true;
   }
   auto* item = focused();
   return item != nullptr && item->enabled() && item->handle(input);
}

void screen_stack::push(std::shared_ptr<screen> value) {
   if (!value)
      throw std::invalid_argument("UI screen must not be null");
   screens_.push_back(std::move(value));
}
bool screen_stack::pop() {
   if (screens_.empty())
      return false;
   screens_.pop_back();
   return true;
}
std::shared_ptr<screen> screen_stack::top() const noexcept {
   return screens_.empty() ? nullptr : screens_.back();
}
std::size_t screen_stack::size() const noexcept {
   return screens_.size();
}
bool screen_stack::handle(const event& input) {
   if (input.type == event::kind::key_down && input.pressed == key::cancel && screens_.size() > 1U)
      return pop();
   return !screens_.empty() && screens_.back()->handle(input);
}

confirm_dialog::confirm_dialog(std::string id, std::string message, callback finished)
    : screen(std::move(id)), message_(std::move(message)) {
   auto complete = std::make_shared<bool>(false);
   add<button>("accept", "Accept", [finished, complete] {
      if (!*complete) {
         *complete = true;
         if (finished)
            finished(true);
      }
   });
   add<button>("cancel", "Cancel", [finished, complete] {
      if (!*complete) {
         *complete = true;
         if (finished)
            finished(false);
      }
   });
}
std::string_view confirm_dialog::message() const noexcept {
   return message_;
}

} // namespace phony::ui
