#pragma once

#include <memory>
#include <functional>

#include <phony/fwk/frame_clock.hpp>
#include <phony/fwk/gl_api.hpp>
#include <phony/fwk/assets.hpp>
#include <phony/fwk/diagnostics.hpp>
#include <phony/fwk/game_config.hpp>
#include <phony/fwk/input.hpp>
#include <phony/fwk/random.hpp>
#include <phony/fwk/state_stack.hpp>

struct SDL_Window;
typedef void* SDL_GLContext;

namespace phony {

class game {
 public:
   explicit game(game_config config = {});
   ~game();
   game(const game&) = delete;
   game& operator=(const game&) = delete;
   game(game&&) = delete;
   game& operator=(game&&) = delete;
   void run();
   void run_frame();
   void request_quit();
   [[nodiscard]] state_stack& states() noexcept;
   [[nodiscard]] input& input_state() noexcept;
   [[nodiscard]] random_stream& random() noexcept;
   [[nodiscard]] asset_store& assets() noexcept;
   [[nodiscard]] const asset_store& assets() const noexcept;
   [[nodiscard]] diagnostics& metrics() noexcept;
   [[nodiscard]] const diagnostics& metrics() const noexcept;
   [[nodiscard]] const game_config& config() const noexcept;
   [[nodiscard]] SDL_Window* window() const noexcept;
   [[nodiscard]] gl_api& gl() noexcept;
   void capture_screenshot(const std::filesystem::path& path) const;
 private:
   class runtime;
   game_config config_;
   std::unique_ptr<runtime> runtime_;
   frame_clock clock_;
   input input_;
   state_stack states_;
   random_stream random_;
   asset_store assets_;
   diagnostics diagnostics_;
};

// Intended as the body of an executable's main: errors are logged with context,
// and game destruction releases SDL/GL/audio resources before returning failure.
[[nodiscard]] int run_application(const game_config& config,
                                  const std::function<void(game&)>& initialise) noexcept;

} // namespace phony
