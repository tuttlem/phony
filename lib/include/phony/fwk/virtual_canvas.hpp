#pragma once

#include <glm/vec2.hpp>

namespace phony {

struct viewport { int x{}; int y{}; int width{}; int height{}; };

class virtual_canvas {
 public:
   virtual_canvas(int logical_width, int logical_height);
   [[nodiscard]] viewport fit(int drawable_width, int drawable_height) const;
   [[nodiscard]] glm::vec2 to_logical(glm::vec2 drawable_point, int drawable_width, int drawable_height) const;
   [[nodiscard]] int width() const noexcept;
   [[nodiscard]] int height() const noexcept;
 private:
   int width_{};
   int height_{};
};

} // namespace phony
