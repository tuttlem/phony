#include <phony/phony.hpp>

#include <SDL.h>

class game_layer final : public phony::layer {
 public:
   explicit game_layer(phony::state_stack& states) : states_(states) {}
   bool handle_event(const SDL_Event& event) override {
      if (event.type == SDL_KEYDOWN && event.key.keysym.scancode == SDL_SCANCODE_ESCAPE) {
         states_.quit();
         return true;
      }
      return false;
   }
   void render(double) override {
      glClearColor(0.04F, 0.16F, 0.10F, 1.0F);
      glClear(GL_COLOR_BUFFER_BIT);
   }
 private:
   phony::state_stack& states_;
};

class loading_layer final : public phony::layer {
 public:
   explicit loading_layer(phony::state_stack& states) : states_(states) {}
   void fixed_update(std::chrono::duration<double>) override {
      if (++steps_ == 30) states_.replace(std::make_shared<game_layer>(states_));
   }
   void render(double) override {
      glClearColor(0.15F, 0.10F, 0.03F, 1.0F);
      glClear(GL_COLOR_BUFFER_BIT);
   }
 private:
   phony::state_stack& states_;
   int steps_{};
};

class title_layer final : public phony::layer {
 public:
   explicit title_layer(phony::state_stack& states) : states_(states) {}
   bool handle_event(const SDL_Event& event) override {
      if (event.type == SDL_KEYDOWN && event.key.keysym.scancode == SDL_SCANCODE_RETURN) {
         states_.replace(std::make_shared<loading_layer>(states_));
         return true;
      }
      return false;
   }
   void render(double) override {
      glClearColor(0.04F, 0.06F, 0.10F, 1.0F);
      glClear(GL_COLOR_BUFFER_BIT);
   }
 private:
   phony::state_stack& states_;
};

int main() {
   phony::game_config config;
   config.title = "Phony Phase 1";
   config.logical_width = 1280;
   config.logical_height = 720;
   config.asset_root = "assets";
   return phony::run_application(config, [](phony::game& application) {
      application.states().push(std::make_shared<title_layer>(application.states()));
   });
}
