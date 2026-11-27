
#ifndef PHONY_GAME_HPP

#define PHONY_GAME_HPP

#include <memory>
#include <string>

#include <SDL.h>

#include <phony/fwk/gstate.hpp>

namespace phony {

extern bool _running;
extern int _width, _height;
extern unsigned int _real_fps;
extern SDL_Window* _window;
extern SDL_GLContext _gl_context;

bool phony_init(int width, int height, const std::string& title);
void phony_run(std::shared_ptr<game_state> initial_state);
bool phony_teardown(void);
void phony_set_frame_rate_limit(unsigned int frames_per_second);
bool phony_set_vsync(bool enabled);

void setup_for_2d(void);
void setup_for_3d(void);

inline int window_width(void) {
   return _width;
}
inline int window_height(void) {
   return _height;
}
inline bool game_running(void) {
   return _running;
}
inline unsigned int fps(void) {
   return _real_fps;
}

inline SDL_Window* game_window(void) {
   return _window;
}
inline SDL_GLContext gl_context(void) {
   return _gl_context;
}
} // namespace phony

#endif // PHONY_GAME_HPP
