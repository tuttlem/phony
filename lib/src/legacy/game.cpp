
#include <phony/stdinc.hpp>

namespace phony {

bool _running = false;
int _width = 0, _height = 0;
unsigned int _real_fps = 0;
unsigned int _target_ms = 0;
bool _vsync = false;
std::string _title;

state_manager _state_manager;

SDL_Window* _window = nullptr;
SDL_GLContext _gl_context = nullptr;

void setup_video(void);
void setup_audio(void);

void setup_for_2d(void) {
   scene::resize_2d(_width, _height);
}

void setup_for_3d(void) {
   scene::resize_3d(_width, _height);
}

void phony_run(std::shared_ptr<game_state> initial_state) {

   unsigned int real_fps = 0, real_elapsed = 0;

   // manages the current game time
   timer game_timer;

   phony_set_frame_rate_limit(60U);

   _state_manager.set_state(initial_state);
   _state_manager.resize(_width, _height);

   _running = true;

   while (_running && _state_manager.running()) {

      SDL_Event event;

      while (SDL_PollEvent(&event)) {

         switch (event.type) {
         case SDL_QUIT:
            _running = false;
            break;

         case SDL_WINDOWEVENT:

            switch (event.window.event) {
            case SDL_WINDOWEVENT_RESIZED:
               SDL_GL_GetDrawableSize(_window, &_width, &_height);

               _state_manager.resize(_width, _height);
               break;
            }

            break;

         case SDL_KEYDOWN:
            _state_manager.key_pressed(event);
            break;

         case SDL_KEYUP:
            _state_manager.key_released(event);
            break;

         case SDL_MOUSEMOTION:
            _state_manager.mouse_moved(event);
            break;

         case SDL_MOUSEBUTTONDOWN:
            _state_manager.mouse_pressed(event);
            break;

         case SDL_MOUSEBUTTONUP:
            _state_manager.mouse_released(event);
            break;

         default:
            _state_manager.raise_event(event);
            break;
         }
      }

      const unsigned int elapsed = std::min(game_timer.elapsed(), 250U);

      real_elapsed += elapsed;
      real_fps++;

      if (real_elapsed >= 1000) {
         _real_fps = real_fps;

         real_fps = 0;
         real_elapsed -= 1000;
      }

      // update logic for the state
      _state_manager.update(elapsed, _width, _height);

      // render this state to screen
      _state_manager.render();

      // flip the back buffer
      SDL_GL_SwapWindow(_window);

      const unsigned int frame_elapsed = game_timer.elapsed();
      if (_target_ms > frame_elapsed) {
         std::this_thread::sleep_for(std::chrono::milliseconds(_target_ms - frame_elapsed));
      }
   }
}

bool phony_init(int width, int height, const std::string& title) {
   if (width <= 0 || height <= 0) {
      throw std::invalid_argument("Window dimensions must be positive");
   }

   _width = width;
   _height = height;
   _title = title;

   if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS) != 0) {
      throw std::runtime_error(SDL_GetError());
   }

   try {
      setup_video();
      setup_audio();
      if (TTF_Init() != 0) {
         throw std::runtime_error(std::string("Unable to initialise SDL_ttf: ") + TTF_GetError());
      }
   } catch (...) {
      phony_teardown();
      throw;
   }

   return true;
}

bool phony_teardown(void) {

   _running = false;
   texture_manager::instance()->clear();
   sound_manager::instance()->clear();
   text::teardown();

   TTF_Quit();
   Mix_CloseAudio();

   if (_gl_context != nullptr) {
      SDL_GL_DeleteContext(_gl_context);
      _gl_context = nullptr;
   }

   // teardown the window
   if (_window != nullptr) {
      SDL_DestroyWindow(_window);
      _window = nullptr;
   }

   Mix_Quit();
   SDL_Quit();

   return true;
}

void phony_set_frame_rate_limit(unsigned int frames_per_second) {
   _target_ms = frames_per_second == 0U ? 0U : std::max(1U, 1000U / frames_per_second);
}

bool phony_set_vsync(bool enabled) {
   if (_gl_context == nullptr) {
      return false;
   }

   if (SDL_GL_SetSwapInterval(enabled ? 1 : 0) != 0) {
      SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Unable to change VSync: %s", SDL_GetError());
      return false;
   }

   _vsync = enabled;
   return true;
}

void setup_video(void) {

   SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
   SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);

   _window = SDL_CreateWindow(_title.c_str(), 100, 100, _width, _height,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);

   if (_window == nullptr) {
      throw std::runtime_error(SDL_GetError());
   }

   _gl_context = SDL_GL_CreateContext(_window);

   if (_gl_context == nullptr) {
      throw std::runtime_error(SDL_GetError());
   }

   phony_set_vsync(true);

   SDL_GL_GetDrawableSize(_window, &_width, &_height);
}

void setup_audio(void) {
   if (Mix_OpenAudio(22050, MIX_DEFAULT_FORMAT, 2, 4096) != 0) {
      throw std::runtime_error(std::string("Unable to open audio mixer: ") + Mix_GetError());
   }
}

} // namespace phony
