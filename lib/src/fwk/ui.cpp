#include <phony/fwk/ui.hpp>

#include <stdexcept>

namespace phony {
void ui_widget::add(std::unique_ptr<ui_widget> child) { if (!child) throw std::invalid_argument("UI child must not be null"); children_.push_back(std::move(child)); }
void ui_widget::set_focusable(bool value) noexcept { focusable_ = value; }
bool ui_widget::focusable() const noexcept { return focusable_; }
bool ui_widget::focused() const noexcept { return focused_; }
const std::vector<std::unique_ptr<ui_widget>>& ui_widget::children() const noexcept { return children_; }
ui_context::ui_context(std::unique_ptr<ui_widget> root) : root_(std::move(root)) { if (!root_) throw std::invalid_argument("UI root must not be null"); collect(*root_); if (!focusable_.empty()) focusable_[0]->focused_ = true; }
void ui_context::collect(ui_widget& widget) { if (widget.focusable_) focusable_.push_back(&widget); for (const auto& child : widget.children_) collect(*child); }
void ui_context::navigate(ui_direction direction) { if (focusable_.empty()) return; focusable_[focus_index_]->focused_ = false; if (direction == ui_direction::next) focus_index_ = (focus_index_ + 1U) % focusable_.size(); else focus_index_ = (focus_index_ + focusable_.size() - 1U) % focusable_.size(); focusable_[focus_index_]->focused_ = true; }
void ui_context::set_theme(ui_theme theme) noexcept { theme_ = theme; }
void ui_context::set_high_contrast(bool enabled) noexcept { if (enabled) theme_ = ui_theme{glm::vec4{1.0F}, {0.0F, 0.0F, 0.0F, 1.0F}, {1.0F, 1.0F, 0.0F, 1.0F}}; }
void ui_context::set_text_scale(float value) { if (value <= 0.0F) throw std::invalid_argument("UI text scale must be positive"); text_scale_ = value; }
const ui_theme& ui_context::theme() const noexcept { return theme_; }
float ui_context::text_scale() const noexcept { return text_scale_; }
ui_widget* ui_context::focused() const noexcept { return focusable_.empty() ? nullptr : focusable_[focus_index_]; }
} // namespace phony
