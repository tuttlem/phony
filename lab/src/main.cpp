#include <phony/phony.hpp>

#include <array>
#include <memory>
#include <vector>

#include <glm/gtc/matrix_transform.hpp>

namespace {

[[maybe_unused]] constexpr std::string_view vertex_shader = R"(
#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
uniform mat4 u_model;
layout(std140) uniform frame_data { mat4 u_view_projection; };
out vec3 v_normal;
out vec2 v_uv;
out vec3 v_world;
void main() {
  v_normal = mat3(transpose(inverse(u_model))) * normal;
  v_uv = uv;
  vec4 world = u_model * vec4(position, 1.0);
  v_world = world.xyz;
  gl_Position = u_view_projection * world;
}
)";

[[maybe_unused]] constexpr std::string_view fragment_shader = R"(
#version 330 core
in vec3 v_normal;
in vec2 v_uv;
uniform sampler2D u_texture;
out vec4 colour;
void main() {
  vec3 light_direction = normalize(vec3(0.3, 0.6, 1.0));
  float diffuse = max(dot(normalize(v_normal), light_direction), 0.18);
  colour = vec4(texture(u_texture, v_uv).rgb * diffuse, 1.0);
}
)";

constexpr std::string_view post_vertex_shader = R"(
#version 330 core
layout(location = 0) in vec3 position;
layout(location = 2) in vec2 uv;
out vec2 v_uv;
void main() { v_uv = uv; gl_Position = vec4(position, 1.0); }
)";

constexpr std::string_view post_fragment_shader = R"(
#version 330 core
in vec2 v_uv;
uniform sampler2D u_scene;
out vec4 colour;
void main() {
  colour = texture(u_scene, v_uv);
}
)";

constexpr std::string_view sprite_vertex_shader = R"(
#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec4 colour;
uniform mat4 u_projection;
out vec2 v_uv;
out vec4 v_colour;
void main() { v_uv = uv; v_colour = colour; gl_Position = u_projection * vec4(position, 1.0); }
)";

constexpr std::string_view sprite_fragment_shader = R"(
#version 330 core
in vec2 v_uv;
in vec4 v_colour;
uniform sampler2D u_texture;
out vec4 colour;
void main() { colour = texture(u_texture, v_uv) * v_colour; }
)";

constexpr std::array<phony::mesh_vertex, 24> cube_vertices = {{
    {{-1, -1,  1}, { 0,  0,  1}, {0, 0}}, {{ 1, -1,  1}, { 0,  0,  1}, {1, 0}},
    {{ 1,  1,  1}, { 0,  0,  1}, {1, 1}}, {{-1,  1,  1}, { 0,  0,  1}, {0, 1}},
    {{ 1, -1, -1}, { 0,  0, -1}, {0, 0}}, {{-1, -1, -1}, { 0,  0, -1}, {1, 0}},
    {{-1,  1, -1}, { 0,  0, -1}, {1, 1}}, {{ 1,  1, -1}, { 0,  0, -1}, {0, 1}},
    {{-1, -1, -1}, {-1,  0,  0}, {0, 0}}, {{-1, -1,  1}, {-1,  0,  0}, {1, 0}},
    {{-1,  1,  1}, {-1,  0,  0}, {1, 1}}, {{-1,  1, -1}, {-1,  0,  0}, {0, 1}},
    {{ 1, -1,  1}, { 1,  0,  0}, {0, 0}}, {{ 1, -1, -1}, { 1,  0,  0}, {1, 0}},
    {{ 1,  1, -1}, { 1,  0,  0}, {1, 1}}, {{ 1,  1,  1}, { 1,  0,  0}, {0, 1}},
    {{-1,  1,  1}, { 0,  1,  0}, {0, 0}}, {{ 1,  1,  1}, { 0,  1,  0}, {1, 0}},
    {{ 1,  1, -1}, { 0,  1,  0}, {1, 1}}, {{-1,  1, -1}, { 0,  1,  0}, {0, 1}},
    {{-1, -1, -1}, { 0, -1,  0}, {0, 0}}, {{ 1, -1, -1}, { 0, -1,  0}, {1, 0}},
    {{ 1, -1,  1}, { 0, -1,  0}, {1, 1}}, {{-1, -1,  1}, { 0, -1,  0}, {0, 1}},
}};
constexpr std::array<std::uint32_t, 36> cube_indices = {{
    0, 1, 2, 2, 3, 0, 4, 5, 6, 6, 7, 4, 8, 9, 10, 10, 11, 8,
    12, 13, 14, 14, 15, 12, 16, 17, 18, 18, 19, 16, 20, 21, 22, 22, 23, 20,
}};
constexpr std::array<phony::mesh_vertex, 4> screen_vertices = {{
    {{-1, -1, 0}, {0, 0, 1}, {0, 0}}, {{ 1, -1, 0}, {0, 0, 1}, {1, 0}},
    {{ 1,  1, 0}, {0, 0, 1}, {1, 1}}, {{-1,  1, 0}, {0, 0, 1}, {0, 1}},
}};
constexpr std::array<std::uint32_t, 6> screen_indices = {{0, 1, 2, 2, 3, 0}};

class lab_layer final : public phony::layer {
 public:
   explicit lab_layer(phony::game& application) : application_(application) {}

   void on_attach() override {
      application_.assets().set_manifest(phony::asset_manifest::load(application_.assets().resolve("data.pmanifest")));
      assets_ = std::make_unique<phony::asset_registry>(application_.assets());
      texture_handle_ = assets_->request(phony::asset_type::texture, "brick3.ptex");
      mesh_handle_ = assets_->request(phony::asset_type::mesh, "triangle.pmesh");
      sound_handle_ = assets_->request(phony::asset_type::sound, "silence.psnd");
      assets_->load(mesh_handle_);
      assets_->load(sound_handle_);
      const auto cooked_mesh = phony::pmesh::load(assets_->bytes(mesh_handle_));
      cooked_mesh_ = std::make_unique<phony::indexed_mesh>(application_.gl(), cooked_mesh.vertices, cooked_mesh.indices);
      cooked_sound_ = std::make_unique<phony::sound>(phony::sound::from_psnd(assets_->bytes(sound_handle_)));
      texture_cache_ = std::make_unique<phony::gpu_asset_cache>(*assets_);
      texture_cache_->queue_upload(texture_handle_);
      watcher_ = std::make_unique<phony::asset_watcher>(application_.assets().root());
      watcher_->watch("brick3.ptex");
      renderer_ = std::make_unique<phony::renderer>(application_.gl());
      shader_ = std::make_unique<phony::shader_asset>(application_.gl(), application_.assets().resolve("lit.vert"), application_.assets().resolve("lit.frag"));
      frame_data_ = std::make_unique<phony::uniform_buffer>(application_.gl(), sizeof(glm::mat4));
      configure_material();
      mesh_ = std::make_unique<phony::indexed_mesh>(application_.gl(), cube_vertices, cube_indices);
      post_program_ = std::make_unique<phony::shader_program>(application_.gl(), phony::stock_shaders::blit_vertex, phony::stock_shaders::presentation_fragment);
      screen_mesh_ = std::make_unique<phony::indexed_mesh>(application_.gl(), screen_vertices, screen_indices);
      sprite_program_ = std::make_unique<phony::shader_program>(application_.gl(), phony::stock_shaders::sprite_vertex, phony::stock_shaders::sprite_fragment);
      sprites_ = std::make_unique<phony::sprite_batch>(application_.gl());
      font_ = std::make_unique<phony::font_atlas>(application_.gl(), application_.assets().resolve("DejaVuSans.ttf"), 24);
      title_ = font_->layout_utf8("Phony Lab | renderer • assets • input • audio • UI • states • particles • procedural • 3D • effects", {24.0F, 148.0F}, {1.0F, 1.0F, 1.0F, 1.0F}, 900.0F);
      texture_sampler_ = std::make_unique<phony::sampler>(application_.gl());
      texture_sampler_->set_filter(phony::texture_filter::linear);
      texture_sampler_->set_wrap(phony::texture_wrap::repeat);
      // Phase 5 demonstration: build a deterministic CPU noise map and upload
      // it as an ordinary runtime texture. No source image is involved.
      phony::seeded_noise noise(42);
      const auto generated = phony::colour_ramp(phony::noise_image(128, 128, noise, 24.0F),
                                                {0.02F, 0.08F, 0.24F, 1.0F},
                                                {0.95F, 0.78F, 0.20F, 1.0F});
      std::vector<std::byte> pixels;
      pixels.reserve(static_cast<std::size_t>(generated.width()) * generated.height() * 4U);
      for (std::uint32_t y = 0; y < generated.height(); ++y) for (std::uint32_t x = 0; x < generated.width(); ++x) {
         const auto value = generated.pixel(x, y);
         const auto pack = [](float component) { return static_cast<std::byte>(static_cast<unsigned char>(std::clamp(component, 0.0F, 1.0F) * 255.0F + 0.5F)); };
         pixels.insert(pixels.end(), {pack(value.r), pack(value.g), pack(value.b), pack(value.a)});
      }
      procedural_texture_ = std::make_unique<phony::texture_2d>(application_.gl(), static_cast<int>(generated.width()), static_cast<int>(generated.height()), phony::texture_format::rgba8, pixels);
      procedural_texture_->set_filter(phony::texture_filter::linear_mipmap_linear);
      procedural_texture_->set_wrap(phony::texture_wrap::repeat);
      procedural_texture_->generate_mipmaps();
      renderer_->set_depth_test(true);
      renderer_->set_cull(true);
      resize();
   }

   bool handle_event(const SDL_Event& event) override {
      if (event.type == SDL_KEYDOWN && event.key.keysym.scancode == SDL_SCANCODE_ESCAPE) {
         application_.request_quit();
         return true;
      }
      if (event.type == SDL_KEYDOWN && event.key.keysym.scancode == SDL_SCANCODE_F12) {
         application_.capture_screenshot("phony-phase6.tga");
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
      angle_ += static_cast<float>(elapsed.count());
      const auto changed = watcher_->poll();
      if (!changed.empty()) texture_cache_->reload_changed(changed);
      if (shader_->reload_if_changed()) configure_material();
   }

   void render(double) override {
      texture_cache_->process_uploads(application_.gl());
      const auto* texture = texture_cache_->texture(texture_handle_);
      if (texture == nullptr) return; // retain the previous frame while the worker decodes the initial/hot-reloaded asset
      renderer_->invalidate_bindings();
      target_->bind();
      renderer_->set_viewport(target_->width(), target_->height());
      renderer_->clear({0.03F, 0.05F, 0.09F, 1.0F});
      const auto view_projection = camera_.view_projection();
      frame_data_->update(std::as_bytes(std::span{&view_projection, std::size_t{1}}));
      material_->set_texture("u_texture", procedural_texture_->name(), 0, texture_sampler_.get());
      material_->bind(*renderer_);
      draw_cube({0.0F, 0.0F, -5.0F}, angle_);
      material_->set_texture("u_texture", texture->name(), 0, texture_sampler_.get());
      material_->bind(*renderer_);
      draw_cube({-2.2F, 1.0F, -8.0F}, -angle_ * 0.7F);
      draw_cube({2.4F, -1.0F, -7.0F}, angle_ * 1.3F);
      draw_cooked_mesh({0.0F, -2.0F, -4.0F}, angle_ * 0.5F);
      renderer_->validate("scene pass");
      const auto& scene_colour = target_->colour();
      application_.gl().bind_framebuffer(GL_FRAMEBUFFER, 0);
      renderer_->set_viewport(target_->width(), target_->height());
      renderer_->set_depth_test(false);
      scene_colour.bind(0);
      post_program_->set_int("u_scene", 0);
      post_program_->set_float("u_time", angle_);
      post_program_->set_float("u_exposure", 1.15F);
      post_program_->set_float("u_vignette", 0.5F);
      post_program_->set_float("u_grain", 0.025F);
      post_program_->set_float("u_scanline", 0.10F);
      post_program_->set_float("u_pixel_size", 1.0F);
      post_program_->set_float("u_crt_curvature", 0.075F);
      post_program_->set_float("u_crt_chromatic", 1.25F);
      renderer_->draw(*post_program_, *screen_mesh_);
      application_.metrics().add_draw_call(screen_mesh_->triangle_count());
      renderer_->validate("post-process pass");
      renderer_->set_depth_test(true);

      renderer_->set_depth_test(false);
      sprites_->begin(glm::ortho(0.0F, static_cast<float>(target_->width()), static_cast<float>(target_->height()), 0.0F));
      sprites_->submit({texture->name(), {24.0F, 24.0F}, {96.0F, 96.0F}, {}, {0.0F, 0.0F, 1.0F, 1.0F}, {1.0F, 1.0F, 1.0F, 1.0F}, 0.0F, false, false, 0});
      sprites_->submit({texture->name(), {132.0F, 24.0F}, {96.0F, 96.0F}, {}, {0.0F, 0.0F, 1.0F, 1.0F}, {0.56F, 0.56F, 0.8F, 0.8F}, 0.0F, false, false, 0});
      title_.submit(*sprites_);
      metrics_text_ = font_->layout_utf8(overlay_.format(application_.metrics().frame()), {24.0F, 188.0F}, {0.65F, 0.92F, 0.82F, 1.0F}, 600.0F);
      metrics_text_.submit(*sprites_);
      const auto sprite_result = sprites_->flush(*renderer_, *sprite_program_);
      for (std::size_t draw = 0; draw < sprite_result.draw_calls; ++draw) application_.metrics().add_draw_call(sprite_result.triangles / sprite_result.draw_calls);
      for (std::size_t flush = 0; flush < sprite_result.flushes; ++flush) application_.metrics().add_batch_flush();
      renderer_->validate("sprite/text pass");
      renderer_->set_depth_test(true);
   }

 private:
   void resize() {
      int width = 0;
      int height = 0;
      SDL_GL_GetDrawableSize(application_.window(), &width, &height);
      if (width <= 0 || height <= 0) return;
      if (target_) target_->resize(width, height);
      else target_ = std::make_unique<phony::render_target>(application_.gl(), width, height, 4);
      if (height > 0) {
         camera_.set_perspective(glm::radians(45.0F), static_cast<float>(width) / static_cast<float>(height), 0.1F, 100.0F);
         camera_.look_at({0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, -1.0F});
      }
   }

   void draw_cube(const glm::vec3& position, float rotation) {
      glm::mat4 model(1.0F);
      model = glm::translate(model, position);
      model = glm::rotate(model, rotation, glm::normalize(glm::vec3(1.0F, 1.0F, 1.0F)));
      shader_->program().set_mat4("u_model", model);
      renderer_->draw(shader_->program(), *mesh_);
      application_.metrics().add_draw_call(mesh_->triangle_count());
   }

   void draw_cooked_mesh(const glm::vec3& position, float rotation) {
      glm::mat4 model(1.0F);
      model = glm::translate(model, position);
      model = glm::rotate(model, rotation, glm::vec3(0.0F, 1.0F, 0.0F));
      shader_->program().set_mat4("u_model", model);
      renderer_->draw(shader_->program(), *cooked_mesh_);
      application_.metrics().add_draw_call(cooked_mesh_->triangle_count());
   }

   phony::game& application_;
   std::unique_ptr<phony::asset_registry> assets_;
   std::unique_ptr<phony::gpu_asset_cache> texture_cache_;
   std::unique_ptr<phony::asset_watcher> watcher_;
   phony::asset_handle texture_handle_;
   phony::asset_handle mesh_handle_;
   phony::asset_handle sound_handle_;
   std::unique_ptr<phony::renderer> renderer_;
   std::unique_ptr<phony::shader_asset> shader_;
   std::unique_ptr<phony::uniform_buffer> frame_data_;
   std::unique_ptr<phony::material> material_;
   std::unique_ptr<phony::indexed_mesh> mesh_;
   std::unique_ptr<phony::indexed_mesh> cooked_mesh_;
   std::unique_ptr<phony::sound> cooked_sound_;
   std::unique_ptr<phony::shader_program> post_program_;
   std::unique_ptr<phony::indexed_mesh> screen_mesh_;
   std::unique_ptr<phony::shader_program> sprite_program_;
   std::unique_ptr<phony::sprite_batch> sprites_;
   std::unique_ptr<phony::font_atlas> font_;
   phony::text_mesh title_;
   phony::text_mesh metrics_text_;
   phony::debug_overlay overlay_;
   std::unique_ptr<phony::render_target> target_;
   std::unique_ptr<phony::sampler> texture_sampler_;
   std::unique_ptr<phony::texture_2d> procedural_texture_;
   phony::camera_3d camera_;
   float angle_{};

   void configure_material() {
      material_ = std::make_unique<phony::material>(shader_->program());
      material_->set_block("frame_data", *frame_data_, 0);
      material_->set("u_directional_direction", glm::vec3(0.3F, 0.6F, 1.0F));
      material_->set("u_directional_colour", glm::vec3(0.55F));
      material_->set("u_point_position", glm::vec3(0.0F, 2.0F, -3.0F));
      material_->set("u_point_colour", glm::vec3(0.4F, 0.25F, 0.1F));
      material_->set("u_point_range", 8.0F);
      material_->set("u_spot_position", glm::vec3(-2.0F, 3.0F, -2.0F));
      material_->set("u_spot_direction", glm::normalize(glm::vec3(0.3F, -0.7F, -1.0F)));
      material_->set("u_spot_colour", glm::vec3(0.1F, 0.25F, 0.45F));
      material_->set("u_spot_inner_cos", 0.92F);
      material_->set("u_spot_outer_cos", 0.75F);
      material_->set("u_spot_range", 10.0F);
   }
};

} // namespace

int main(int argc, char** argv) {
   phony::game_config config;
   config.title = "Phony Lab - Core Renderer";
   config.logical_width = 960;
   config.logical_height = 640;
   config.resizable = true;
   // Resolve assets beside the executable, so launching the lab from the
   // repository root (or a desktop shortcut) is independent of cwd.
   if (argc > 0 && argv[0] != nullptr) {
      config.asset_root = std::filesystem::absolute(argv[0]).parent_path() / "data";
   } else {
      config.asset_root = "data";
   }
   config.debug_context = true;
   return phony::run_application(config, [](phony::game& application) {
      application.states().push(std::make_shared<lab_layer>(application));
   });
}
