#include <phony/fwk/diagnostics.hpp>

#include <iomanip>
#include <sstream>

namespace phony {
void diagnostics::begin_frame() { frame_.draw_calls = 0; frame_.triangles = 0; frame_.batch_flushes = 0; }
void diagnostics::set_timing(double frame_ms, double fps) noexcept { frame_.frame_ms = frame_ms; frame_.fps = fps; }
void diagnostics::set_state_count(std::size_t count) noexcept { frame_.state_count = count; }
void diagnostics::set_input(int pointer_x, int pointer_y, bool focused) noexcept {
   frame_.pointer_x = pointer_x;
   frame_.pointer_y = pointer_y;
   frame_.input_focused = focused;
}
void diagnostics::add_draw_call(std::size_t triangles) noexcept { ++frame_.draw_calls; frame_.triangles += triangles; }
void diagnostics::add_batch_flush() noexcept { ++frame_.batch_flushes; }
void diagnostics::set_texture_bytes(std::size_t bytes) noexcept { frame_.texture_bytes = bytes; }
void diagnostics::add_asset_failure() noexcept { ++frame_.asset_failures; }
const frame_diagnostics& diagnostics::frame() const noexcept { return frame_; }
std::string debug_overlay::format(const frame_diagnostics& value) const {
   std::ostringstream text;
   text << std::fixed << std::setprecision(1) << "frame " << value.frame_ms << " ms | " << value.fps
        << " fps\ndraws " << value.draw_calls << " | triangles " << value.triangles << " | batches " << value.batch_flushes
        << "\ntextures " << value.texture_bytes << " B | asset failures " << value.asset_failures
        << " | states " << value.state_count << "\ninput " << value.pointer_x << "," << value.pointer_y
        << (value.input_focused ? " focused" : " unfocused");
   return text.str();
}
void debug_overlay::render(const frame_diagnostics& value, float x, float y, float line_height,
                           const std::function<void(float, float, std::string_view)>& draw_text) const {
   if (!draw_text) return;
   std::istringstream lines(format(value));
   std::string line;
   while (std::getline(lines, line)) {
      draw_text(x, y, line);
      y += line_height;
   }
}
} // namespace phony
