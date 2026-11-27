#include <phony/phony.hpp>

#include <memory>

namespace {

class lab_layer final : public phony::layer {
 public:
   explicit lab_layer(phony::game& application) : application_(application), light_(GL_LIGHT1) {}

   void on_attach() override {
      glShadeModel(GL_SMOOTH);
      glClearColor(0.0F, 0.0F, 0.0F, 0.5F);
      glClearDepth(1.0F);
      glEnable(GL_DEPTH_TEST);
      glDepthFunc(GL_LEQUAL);
      glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
      glEnable(GL_TEXTURE_2D);
      glEnable(GL_BLEND);
      glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

      light_.ambient(phony::rgba(0.5F, 0.5F, 0.5F, 1.0F));
      light_.diffuse(phony::rgba(1.0F, 1.0F, 1.0F, 1.0F));
      light_.position(glm::vec4(0.0F, 0.0F, 2.0F, 1.0F));
      glEnable(GL_LIGHTING);
      light_.enable();

      first_texture_ = phony::gl_texture(phony::tga::from_file(
          application_.assets().resolve("test.tga").string())->make_texture());
      second_texture_ = phony::gl_texture(phony::tga::from_file(
          application_.assets().resolve("brick3.tga").string())->make_texture());
      resize();
   }

   bool handle_event(const SDL_Event& event) override {
      if (event.type == SDL_KEYDOWN && event.key.keysym.scancode == SDL_SCANCODE_ESCAPE) {
         application_.request_quit();
         return true;
      }
      if (event.type == SDL_WINDOWEVENT &&
          (event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED || event.window.event == SDL_WINDOWEVENT_RESIZED)) {
         resize();
         return true;
      }
      return false;
   }

   void update(std::chrono::duration<double> elapsed) override {
      angle_ += static_cast<float>(elapsed.count() * 360.0);
   }

   void render(double) override {
      glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
      light_.set();
      glMatrixMode(GL_MODELVIEW);
      draw_cube(first_texture_.get(), -6.0F, 0.0F);
      draw_cube(second_texture_.get(), -5.0F, -2.0F);
      draw_cube(first_texture_.get(), -4.0F, 2.0F);
      draw_cube(second_texture_.get(), -3.0F, 0.0F, 2.0F);
   }

 private:
   void resize() const {
      int width = 0;
      int height = 0;
      SDL_GL_GetDrawableSize(application_.window(), &width, &height);
      phony::scene::resize_3d(width, height);
   }

   void draw_cube(GLuint texture, float z, float x, float y = 0.0F) const {
      glBindTexture(GL_TEXTURE_2D, texture);
      glLoadIdentity();
      glTranslatef(x, y, z);
      glRotatef(angle_, 1.0F, 1.0F, 1.0F);
      glBegin(GL_QUADS);
      phony::primitive::cube(1.0F);
      glEnd();
   }

   phony::game& application_;
   phony::gl_texture first_texture_;
   phony::gl_texture second_texture_;
   phony::light light_;
   float angle_{};
};

} // namespace

int main() {
   phony::game_config config;
   config.title = "Phony Lab";
   config.logical_width = 800;
   config.logical_height = 600;
   config.resizable = true;
   config.asset_root = "data";
   return phony::run_application(config, [](phony::game& application) {
      application.states().push(std::make_shared<lab_layer>(application));
   });
}
