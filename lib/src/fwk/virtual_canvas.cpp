#include <phony/fwk/virtual_canvas.hpp>

#include <algorithm>
#include <stdexcept>

namespace phony {
virtual_canvas::virtual_canvas(int logical_width, int logical_height) : width_(logical_width), height_(logical_height) {
   if (width_ <= 0 || height_ <= 0) throw std::invalid_argument("virtual canvas dimensions must be positive");
}
viewport virtual_canvas::fit(int drawable_width, int drawable_height) const {
   if (drawable_width <= 0 || drawable_height <= 0) return {};
   const float scale = std::min(static_cast<float>(drawable_width) / static_cast<float>(width_),
                                static_cast<float>(drawable_height) / static_cast<float>(height_));
   const int width = static_cast<int>(static_cast<float>(width_) * scale);
   const int height = static_cast<int>(static_cast<float>(height_) * scale);
   return {(drawable_width - width) / 2, (drawable_height - height) / 2, width, height};
}
glm::vec2 virtual_canvas::to_logical(glm::vec2 drawable_point, int drawable_width, int drawable_height) const {
   const auto result = fit(drawable_width, drawable_height);
   if (result.width <= 0 || result.height <= 0) throw std::invalid_argument("drawable dimensions must be positive");
   return {(drawable_point.x - static_cast<float>(result.x)) * static_cast<float>(width_) / static_cast<float>(result.width),
           (drawable_point.y - static_cast<float>(result.y)) * static_cast<float>(height_) / static_cast<float>(result.height)};
}
int virtual_canvas::width() const noexcept { return width_; }
int virtual_canvas::height() const noexcept { return height_; }
} // namespace phony
