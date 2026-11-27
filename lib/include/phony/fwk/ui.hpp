#pragma once

#include <memory>
#include <string>
#include <vector>

#include <glm/vec4.hpp>

namespace phony {

struct ui_theme { glm::vec4 foreground{1.0F}; glm::vec4 background{0.08F, 0.1F, 0.14F, 1.0F}; glm::vec4 accent{0.2F, 0.65F, 1.0F, 1.0F}; };
enum class ui_direction { next, previous };

class ui_widget {
 public:
   virtual ~ui_widget() = default;
   void add(std::unique_ptr<ui_widget> child);
   void set_focusable(bool value) noexcept;
   [[nodiscard]] bool focusable() const noexcept;
   [[nodiscard]] bool focused() const noexcept;
   [[nodiscard]] const std::vector<std::unique_ptr<ui_widget>>& children() const noexcept;
 private:
   friend class ui_context;
   bool focusable_{};
   bool focused_{};
   std::vector<std::unique_ptr<ui_widget>> children_;
};

class ui_label final : public ui_widget { public: explicit ui_label(std::string text) : text_(std::move(text)) {} [[nodiscard]] const std::string& text() const noexcept { return text_; } private: std::string text_; };
class ui_button final : public ui_widget { public: explicit ui_button(std::string text) : text_(std::move(text)) { set_focusable(true); } [[nodiscard]] const std::string& text() const noexcept { return text_; } private: std::string text_; };

class ui_context {
 public:
   explicit ui_context(std::unique_ptr<ui_widget> root);
   void navigate(ui_direction direction);
   void set_theme(ui_theme theme) noexcept;
   void set_high_contrast(bool enabled) noexcept;
   void set_text_scale(float value);
   [[nodiscard]] const ui_theme& theme() const noexcept;
   [[nodiscard]] float text_scale() const noexcept;
   [[nodiscard]] ui_widget* focused() const noexcept;
 private:
   void collect(ui_widget& widget);
   std::unique_ptr<ui_widget> root_;
   std::vector<ui_widget*> focusable_;
   std::size_t focus_index_{};
   ui_theme theme_{};
   float text_scale_{1.0F};
};

} // namespace phony
