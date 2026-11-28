#include <phony/fwk/game_app.hpp>
#include <phony/fwk/log.hpp>
#include <phony/fwk/screenshot.hpp>

#include <SDL_mixer.h>
#include <SDL_ttf.h>

#include <chrono>
#include <stdexcept>
#include <string>
#include <thread>

namespace phony {
namespace {
void gl_debug_callback(GLenum, GLenum, GLuint, GLenum severity, GLsizei, const GLchar* message, const void*) {
   const SDL_LogPriority priority = severity == GL_DEBUG_SEVERITY_HIGH ? SDL_LOG_PRIORITY_ERROR : SDL_LOG_PRIORITY_WARN;
   SDL_LogMessage(SDL_LOG_CATEGORY_APPLICATION, priority, "OpenGL: %s", message);
}
} // namespace

class game::runtime {
 public:
   explicit runtime(const game_config& config) {
      if (config.logical_width <= 0 || config.logical_height <= 0) {
         throw std::invalid_argument("game_config logical dimensions must be positive");
      }
      if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER) != 0) {
         throw std::runtime_error(std::string("SDL initialisation failed: ") + SDL_GetError());
      }
      sdl_ = true;
      try {
         SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, config.gl_major);
         SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, config.gl_minor);
         SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                             config.core_profile ? SDL_GL_CONTEXT_PROFILE_CORE : SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);
         SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, config.depth_bits);
         SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, config.stencil_bits);
         SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, config.msaa_samples > 0 ? 1 : 0);
         SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, config.msaa_samples);
         SDL_GL_SetAttribute(SDL_GL_FRAMEBUFFER_SRGB_CAPABLE, config.srgb_framebuffer ? 1 : 0);
         if (config.debug_context) SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);
         Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN;
         if (config.resizable) flags |= SDL_WINDOW_RESIZABLE;
         if (config.high_dpi) flags |= SDL_WINDOW_ALLOW_HIGHDPI;
         if (config.fullscreen) flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
         window_ = SDL_CreateWindow(config.title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                    config.logical_width, config.logical_height, flags);
         if (!window_) throw std::runtime_error(std::string("Window creation failed: ") + SDL_GetError());
         context_ = SDL_GL_CreateContext(window_);
         if (!context_) throw std::runtime_error(std::string("OpenGL context creation failed: ") + SDL_GetError());
         api_.load();
         const auto& capabilities = api_.capabilities();
         if (capabilities.major < 3 || (capabilities.major == 3 && capabilities.minor < 3)) {
            throw std::runtime_error("Phony renderer requires OpenGL 3.3 core or newer");
         }
         if (config.srgb_framebuffer) glEnable(GL_FRAMEBUFFER_SRGB);
         if (config.debug_context && api_.khr_debug_available()) {
            glEnable(GL_DEBUG_OUTPUT);
            glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
            api_.debug_message_callback(gl_debug_callback, nullptr);
         }
         if (SDL_GL_SetSwapInterval(config.vsync ? 1 : 0) != 0 && config.vsync) {
            SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "VSync unavailable: %s", SDL_GetError());
         }
         if (Mix_OpenAudio(config.audio.frequency, MIX_DEFAULT_FORMAT, config.audio.channels,
                           config.audio.chunk_size) != 0) {
            throw std::runtime_error(std::string("Audio initialisation failed: ") + Mix_GetError());
         }
         audio_ = true;
         if (TTF_Init() != 0) throw std::runtime_error(std::string("TTF initialisation failed: ") + TTF_GetError());
         ttf_ = true;
      } catch (...) { shutdown(); throw; }
   }
   ~runtime() { shutdown(); }
   runtime(const runtime&) = delete;
   [[nodiscard]] SDL_Window* window() const noexcept { return window_; }
   [[nodiscard]] gl_api& api() noexcept { return api_; }
 private:
   void shutdown() noexcept {
      if (ttf_) { TTF_Quit(); ttf_ = false; }
      if (audio_) { Mix_CloseAudio(); audio_ = false; }
      if (context_) { SDL_GL_DeleteContext(context_); context_ = nullptr; }
      if (window_) { SDL_DestroyWindow(window_); window_ = nullptr; }
      if (sdl_) { SDL_Quit(); sdl_ = false; }
   }
   SDL_Window* window_{};
   SDL_GLContext context_{};
   gl_api api_{};
   bool sdl_{};
   bool audio_{};
   bool ttf_{};
};

game::game(game_config config)
    : config_(std::move(config)), runtime_(std::make_unique<runtime>(config_)),
      clock_(config_.fixed_step, std::chrono::milliseconds(250), config_.maximum_catch_up_steps),
      random_(config_.random_seed), assets_(config_.asset_root) {
   logger::instance().write(log_level::info, "game", "random seed: " + std::to_string(config_.random_seed));
}
game::~game() = default;

void game::run() { while (states_.running()) run_frame(); }
void game::run_frame() {
   const auto started = frame_clock::clock::now();
   input_.begin_frame();
   for (const auto& replay_event : input_.playback_events()) {
      input_.handle_event(replay_event, runtime_->window());
      states_.dispatch(replay_event);
   }
   SDL_Event event;
   while (SDL_PollEvent(&event) != 0) {
      input_.handle_event(event, runtime_->window());
      if (event.type == SDL_QUIT) states_.quit();
      else if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_MINIMIZED) clock_.set_paused(true);
      else if (event.type == SDL_WINDOWEVENT &&
               (event.window.event == SDL_WINDOWEVENT_RESTORED || event.window.event == SDL_WINDOWEVENT_MAXIMIZED)) {
         clock_.set_paused(false);
      }
      else states_.dispatch(event);
   }
   states_.apply_pending();
   if (!states_.running()) return;
   const auto tick = clock_.tick();
   diagnostics_.begin_frame();
   diagnostics_.set_timing(tick.elapsed.count() * 1000.0, tick.fps);
   diagnostics_.set_state_count(states_.size());
   diagnostics_.set_input(input_.mouse_x(), input_.mouse_y(), input_.focused());
   if (clock_.paused()) {
      std::this_thread::sleep_for(std::chrono::milliseconds(16));
      return;
   }
   for (std::size_t step = 0; step < tick.fixed_steps; ++step) states_.fixed_update(clock_.fixed_step());
   states_.update(tick.elapsed);
   states_.render(tick.alpha);
   SDL_GL_SwapWindow(runtime_->window());
   states_.apply_pending();
   if (config_.max_fps != 0 && !config_.vsync) {
      const auto target = std::chrono::duration<double>(1.0 / static_cast<double>(config_.max_fps));
      const auto spent = std::chrono::duration_cast<std::chrono::duration<double>>(frame_clock::clock::now() - started);
      if (spent < target) std::this_thread::sleep_for(target - spent);
   }
}
void game::request_quit() { states_.quit(); }
state_stack& game::states() noexcept { return states_; }
input& game::input_state() noexcept { return input_; }
random_stream& game::random() noexcept { return random_; }
asset_store& game::assets() noexcept { return assets_; }
const asset_store& game::assets() const noexcept { return assets_; }
diagnostics& game::metrics() noexcept { return diagnostics_; }
const diagnostics& game::metrics() const noexcept { return diagnostics_; }
const game_config& game::config() const noexcept { return config_; }
SDL_Window* game::window() const noexcept { return runtime_->window(); }
gl_api& game::gl() noexcept { return runtime_->api(); }
void game::capture_screenshot(const std::filesystem::path& path) const {
   int width{}, height{};
   SDL_GL_GetDrawableSize(runtime_->window(), &width, &height);
   capture_framebuffer_tga(path, width, height);
}

int run_application(const game_config& config, const std::function<void(game&)>& initialise) noexcept {
   try {
      game application(config);
      if (!initialise) throw std::invalid_argument("run_application requires an initialise callback");
      initialise(application);
      application.run();
      return 0;
   } catch (const std::exception& error) {
      logger::instance().write(log_level::fatal, "application", error.what());
   } catch (...) {
      logger::instance().write(log_level::fatal, "application", "unknown fatal error");
   }
   return 1;
}

} // namespace phony
