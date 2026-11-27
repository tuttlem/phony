#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <string_view>

namespace phony {

struct frame_diagnostics {
   double frame_ms{};
   double fps{};
   std::size_t draw_calls{};
   std::size_t triangles{};
   std::size_t batch_flushes{};
   std::size_t texture_bytes{};
   std::size_t asset_failures{};
   std::size_t state_count{};
   int pointer_x{};
   int pointer_y{};
   bool input_focused{};
};

class diagnostics {
 public:
   void begin_frame();
   void set_timing(double frame_ms, double fps) noexcept;
   void set_state_count(std::size_t count) noexcept;
   void set_input(int pointer_x, int pointer_y, bool focused) noexcept;
   void add_draw_call(std::size_t triangles = 0) noexcept;
   void add_batch_flush() noexcept;
   void set_texture_bytes(std::size_t bytes) noexcept;
   void add_asset_failure() noexcept;
   [[nodiscard]] const frame_diagnostics& frame() const noexcept;
 private:
   frame_diagnostics frame_{};
};

class debug_overlay {
 public:
   [[nodiscard]] std::string format(const frame_diagnostics& diagnostics) const;
   // The renderer owns font/layout policy; this supplies one ready-to-draw line at a time.
   void render(const frame_diagnostics& diagnostics, float x, float y, float line_height,
               const std::function<void(float, float, std::string_view)>& draw_text) const;
};

} // namespace phony
