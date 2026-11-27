
#ifndef PHONY_GSTATE_HPP

#define PHONY_GSTATE_HPP

#include <memory>

#include <SDL.h>

namespace phony {

/* Defines a single game state */
class game_state {
 public:
   game_state(void);
   virtual ~game_state(void);

   virtual bool init(void);
   virtual bool teardown(void);

   virtual bool update(unsigned int elapsed);
   virtual bool render(void);

   virtual void handle_event(const SDL_Event& event);

   virtual void key_pressed(const SDL_Event& key);
   virtual void key_released(const SDL_Event& key);
   virtual void mouse_moved(const SDL_Event& mouse);
   virtual void mouse_pressed(const SDL_Event& button);
   virtual void mouse_released(const SDL_Event& button);
   virtual void resize(int width, int height);

   virtual std::shared_ptr<game_state> next(void);
};

inline game_state::game_state(void) {}

inline game_state::~game_state(void) {}

inline bool game_state::init(void) {
   return true;
}

inline bool game_state::teardown(void) {
   return true;
}

inline bool game_state::update(unsigned int) {
   return true;
}

inline bool game_state::render(void) {
   return true;
}

inline std::shared_ptr<game_state> game_state::next(void) {
   return nullptr;
}

inline void game_state::handle_event(const SDL_Event&) {}

inline void game_state::key_pressed(const SDL_Event&) {}

inline void game_state::key_released(const SDL_Event&) {}

inline void game_state::mouse_moved(const SDL_Event&) {}

inline void game_state::mouse_pressed(const SDL_Event&) {}

inline void game_state::mouse_released(const SDL_Event&) {}

inline void game_state::resize(int, int) {}
} // namespace phony

#endif // PHONY_GSTATE_HPP
