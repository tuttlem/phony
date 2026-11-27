#include <phony/phony.hpp>
#include <phony/asset_format/container.hpp>

#include <chrono>
#include <atomic>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace {

void expect(bool condition, const char* message) {
   if (!condition) {
      std::cerr << "test failure: " << message << '\n';
      std::exit(EXIT_FAILURE);
   }
}

template <typename Function> void expect_throws(Function&& function, const char* message) {
   try {
      function();
   } catch (const std::exception&) {
      return;
   }
   expect(false, message);
}

class counting_state final : public phony::game_state {
 public:
   bool init() override {
      ++init_count;
      return true;
   }

   bool teardown() override {
      ++teardown_count;
      return true;
   }

   bool update(unsigned int) override {
      ++update_count;
      return true;
   }

   bool render() override {
      ++render_count;
      return true;
   }

   int init_count = 0;
   int teardown_count = 0;
   int update_count = 0;
   int render_count = 0;
};

class cancellable_state final : public phony::game_state_async {
 public:
   bool update_internal(std::stop_token stop_token) override {
      while (!stop_token.stop_requested()) {
         std::this_thread::sleep_for(std::chrono::milliseconds(1));
      }
      stopped = true;
      return true;
   }

   std::atomic_bool stopped = false;
};

void test_timer() {
   phony::timer timer;
   std::this_thread::sleep_for(std::chrono::milliseconds(2));
   expect(timer.elapsed() > 0U, "timer reports elapsed time");
   expect(timer.elapsed() < 1000U, "timer resets after sampling");
}

void test_state_manager_renders_once() {
   phony::state_manager manager;
   auto state = std::make_shared<counting_state>();
   manager.set_state(state);
   manager.update(16U, 640, 480);
   manager.render();

   expect(state->init_count == 1, "state is initialised once");
   expect(state->update_count == 1, "state is updated once");
   expect(state->render_count == 1, "state is rendered once per frame");
}

void test_tweener_boundaries() {
   expect_throws([] { phony::lin_tweener<float> invalid(0.0F, 1.0F, false, 0U); },
                 "zero-duration tweens are rejected");

   phony::lin_tweener<float> tween(0.0F, 1.0F, false, 1U);
   std::this_thread::sleep_for(std::chrono::milliseconds(2));
   expect(tween.value() == 1.0F, "completed tween reaches its end value");
   expect(tween.finished(), "completed tween reports finished");
}

void test_async_state_cancellation() {
   phony::state_manager manager;
   auto state = std::make_shared<cancellable_state>();
   manager.set_state(state);
   manager.set_state(nullptr);
   expect(state->stopped.load(), "async state receives cancellation before teardown returns");
}

void test_lua_validation() {
   const auto path = std::filesystem::temp_directory_path() / "phony-unit-config.lua";
   {
      std::ofstream output(path);
      output << "window = { width = 640, title = 'Phony' }\n";
   }

   const auto config = phony::lua_config::from_file(path.string());
   expect(config->get_int("window.width") == 640, "valid Lua integer is read");
   expect_throws([&] { static_cast<void>(config->get_string("window.width")); },
                 "Lua type mismatches are rejected");
   expect_throws([&] { static_cast<void>(config->get_int("window.height")); },
                 "missing Lua values are rejected");
   expect_throws([&] { static_cast<void>(config->get_int("window..width")); },
                 "invalid Lua paths are rejected");

   std::filesystem::remove(path);
}

void test_tga_validation() {
   const auto path = std::filesystem::temp_directory_path() / "phony-invalid.tga";
   std::ofstream(path, std::ios::binary).put('\0');
   expect_throws([&] { static_cast<void>(phony::tga::from_file(path.string())); },
                 "truncated TGA files are rejected");

   {
      std::ofstream output(path, std::ios::binary);
      const std::array<unsigned char, 12> header = {0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0};
      const std::array<unsigned char, 6> image_header = {1, 0, 1, 0, 24, 0};
      const unsigned char oversized_packet = 0xFF;
      output.write(reinterpret_cast<const char*>(header.data()),
                   static_cast<std::streamsize>(header.size()));
      output.write(reinterpret_cast<const char*>(image_header.data()),
                   static_cast<std::streamsize>(image_header.size()));
      output.write(reinterpret_cast<const char*>(&oversized_packet), sizeof(oversized_packet));
   }
   expect_throws([&] { static_cast<void>(phony::tga::from_file(path.string())); },
                 "oversized TGA RLE packets are rejected");

   std::filesystem::remove(path);
}

void test_asset_container_validation() {
   const auto path = std::filesystem::temp_directory_path() / "phony-unit.asset";
   phony::asset_format::writer payload;
   payload.write_u16(0x1234U);
   payload.write_string("phony");
   phony::asset_format::write_container(
       path, phony::asset_format::make_magic('T', 'E', 'S', 'T'), 1, payload.bytes());

   const auto container = phony::asset_format::read_container(path);
   phony::asset_format::require_type(container, phony::asset_format::make_magic('T', 'E', 'S', 'T'), 1);
   phony::asset_format::reader decoded(container.payload);
   expect(decoded.read_u16() == 0x1234U && decoded.read_string() == "phony",
          "asset container preserves explicit little-endian payload fields");
   decoded.require_finished();

   {
      std::fstream output(path, std::ios::binary | std::ios::in | std::ios::out);
      output.seekp(24);
      output.put('\x7F');
   }
   expect_throws([&] { static_cast<void>(phony::asset_format::read_container(path)); },
                 "asset container rejects a checksum mismatch");
   std::filesystem::remove(path);
}

void test_ptex_round_trip() {
   const auto path = std::filesystem::temp_directory_path() / "phony-unit.ptex";
   phony::ptex source;
   source.width = 2;
   source.height = 1;
   source.colour_space = phony::ptex_colour_space::linear;
   source.filter = phony::ptex_filter::nearest;
   source.wrap = phony::ptex_wrap::clamp_to_edge;
   source.pixels = {std::byte{0x10}, std::byte{0x20}, std::byte{0x30}, std::byte{0x40},
                    std::byte{0x50}, std::byte{0x60}, std::byte{0x70}, std::byte{0x80}};
   source.save(path);

   const auto loaded = phony::ptex::load(path);
   expect(loaded.width == source.width && loaded.height == source.height && loaded.pixels == source.pixels,
          "PTEX round trip preserves dimensions and RGBA pixels");
   expect(loaded.colour_space == source.colour_space && loaded.filter == source.filter && loaded.wrap == source.wrap,
          "PTEX round trip preserves texture metadata");
   std::filesystem::remove(path);
}

void test_asset_manifest() {
   const auto directory = std::filesystem::temp_directory_path() / "phony-unit-manifest";
   std::filesystem::create_directories(directory);
   {
      std::ofstream output(directory / "brick.ptex", std::ios::binary);
      output.write("PTEX", 4);
   }
   phony::asset_manifest source;
   source.entries = {{"brick.ptex", phony::asset_type::texture}};
   const auto manifest_path = directory / "data.pmanifest";
   source.save(manifest_path);
   const auto loaded = phony::asset_manifest::load(manifest_path);
   expect(loaded.entries == source.entries, "asset manifest round trip preserves declared assets");

   phony::asset_store store(directory);
   store.set_manifest(loaded);
   expect(store.has_manifest() && store.read("brick.ptex").size() == 4,
          "asset store reads assets declared by its manifest");
   expect_throws([&] { static_cast<void>(store.read("missing.ptex")); },
                 "asset store rejects assets missing from its manifest");
   expect_throws([&] { static_cast<void>(store.resolve("../outside.ptex")); },
                 "asset store keeps rejecting root traversal with a manifest");
   std::filesystem::remove_all(directory);
}

void test_asset_archive_mount() {
   const auto directory = std::filesystem::temp_directory_path() / "phony-unit-archive";
   std::filesystem::create_directories(directory);
   phony::asset_archive source;
   source.entries = {{{"brick.ptex", phony::asset_type::texture}, {std::byte{0xAB}, std::byte{0xCD}}}};
   const auto archive_path = directory / "data.parchive";
   source.save(archive_path);
   const auto loaded = phony::asset_archive::load(archive_path);
   expect(loaded.entries == source.entries, "asset archive round trip preserves cooked payloads");

   phony::asset_store store(directory);
   store.mount_archive(loaded);
   expect(store.read("brick.ptex") == source.entries.front().bytes,
          "asset store reads cooked assets from a mounted archive");
   std::filesystem::remove_all(directory);
}

void test_asset_watcher() {
   const auto directory = std::filesystem::temp_directory_path() / "phony-unit-watcher";
   std::filesystem::create_directories(directory);
   const auto path = directory / "brick.ptex";
   std::ofstream(path).put('x');
   phony::asset_watcher watcher(directory);
   watcher.watch("brick.ptex");
   expect(watcher.poll().empty(), "asset watcher establishes a baseline without a false reload");
   std::filesystem::remove(path);
   expect(watcher.poll() == std::vector<std::string>({"brick.ptex"}),
          "asset watcher reports a removed cooked asset");
   std::ofstream(path).put('y');
   expect(watcher.poll() == std::vector<std::string>({"brick.ptex"}),
          "asset watcher reports a recreated cooked asset");
   std::filesystem::remove_all(directory);
}

void test_asset_registry() {
   const auto directory = std::filesystem::temp_directory_path() / "phony-unit-registry";
   std::filesystem::create_directories(directory);
   std::ofstream(directory / "brick.ptex", std::ios::binary).write("PTEX", 4);
   phony::asset_store store(directory);
   phony::asset_registry registry(store, 4);
   expect(registry.state(registry.placeholder(phony::asset_type::texture)) == phony::asset_load_state::ready,
          "typed asset registry supplies a ready texture placeholder");
   const auto handle = registry.request(phony::asset_type::texture, "brick.ptex");
   registry.load(handle);
   expect(registry.state(handle) == phony::asset_load_state::ready && registry.bytes(handle).size() == 4,
          "typed asset registry loads cooked bytes and accounts for CPU memory");
   registry.unload(handle);
   expect(registry.state(handle) == phony::asset_load_state::unloaded && registry.memory().cpu_bytes == 0,
          "typed asset registry releases its CPU allocation");
   std::filesystem::remove_all(directory);
}

void test_psnd_round_trip() {
   const auto path = std::filesystem::temp_directory_path() / "phony-unit.psnd";
   phony::psnd source;
   source.wav = {std::byte{'R'}, std::byte{'I'}, std::byte{'F'}, std::byte{'F'},
                 std::byte{0}, std::byte{0}, std::byte{0}, std::byte{0},
                 std::byte{'W'}, std::byte{'A'}, std::byte{'V'}, std::byte{'E'}};
   source.save(path);
   expect(phony::psnd::load(path).wav == source.wav, "PSND round trip preserves validated WAV payloads");
   std::filesystem::remove(path);
}

void test_camera_forward_axis() {
   phony::camera camera;
   camera.advance(1.0F);
   expect(camera.pos().z == -1.0F, "positive camera advance follows the view direction");
}

void test_shader_source_includes() {
   const auto directory = std::filesystem::temp_directory_path() / "phony-shader-source-test";
   std::filesystem::create_directories(directory);
   {
      std::ofstream common(directory / "common.glsl");
      common << "vec3 tint(vec3 value) { return value; }\n";
   }
   {
      std::ofstream shader(directory / "main.vert");
      shader << "#version 330 core\n#include \"common.glsl\"\nvoid main() {}\n";
   }
   const auto source = phony::shader_source::load(directory / "main.vert", {"USE_TINT"});
   expect(source.find("#define USE_TINT") != std::string::npos, "shader source injects defines after version");
   expect(source.find("vec3 tint") != std::string::npos, "shader source resolves local includes");
   std::filesystem::remove_all(directory);
}

void test_scene_3d_math() {
   phony::transform parent;
   parent.set_position({2.0F, 0.0F, 0.0F});
   phony::transform child;
   child.set_position({1.0F, 0.0F, 0.0F});
   child.set_parent(&parent);
   expect(glm::distance(glm::vec3(child.world_matrix()[3]), glm::vec3(3.0F, 0.0F, 0.0F)) < 0.001F,
          "transform hierarchy composes world matrices");
   expect_throws([&] { parent.set_parent(&child); }, "transform hierarchy rejects cycles");

   phony::camera_3d camera;
   camera.set_perspective(glm::radians(60.0F), 1.0F, 0.1F, 100.0F);
   camera.look_at({0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, -1.0F});
   const auto ray = camera.screen_ray({50.0F, 50.0F}, {100.0F, 100.0F});
   expect(ray.direction.z < -0.99F, "camera screen ray follows the camera forward axis");
   expect(camera.visible({{-1.0F, -1.0F, -5.0F}, {1.0F, 1.0F, -3.0F}}), "camera identifies visible bounds");

   const auto terrain = phony::make_terrain_mesh(2, 1, 1.0F, [](glm::vec2 point) { return point.x + point.y; });
   expect(terrain.vertices.size() == 6 && terrain.indices.size() == 12, "terrain builder creates indexed grid topology");
   expect(terrain.bounds.minimum == glm::vec3(-1.0F, -1.5F, -0.5F) && terrain.bounds.maximum == glm::vec3(1.0F, 1.5F, 0.5F),
          "terrain builder calculates height-field bounds");
   expect(terrain.vertices[0].normal.y > 0.0F, "terrain builder generates upward-facing normals");
}

void test_virtual_canvas() {
   phony::virtual_canvas canvas(320, 180);
   const auto area = canvas.fit(1280, 720);
   expect(area.x == 0 && area.y == 0 && area.width == 1280 && area.height == 720, "virtual canvas fills matching aspect ratio");
   const auto letterbox = canvas.fit(1280, 800);
   expect(letterbox.y == 40 && letterbox.height == 720, "virtual canvas letterboxes mismatched aspect ratio");
   const auto point = canvas.to_logical({640.0F, 400.0F}, 1280, 800);
   expect(glm::distance(point, glm::vec2(160.0F, 90.0F)) < 0.01F, "virtual canvas maps pointer coordinates");
}

void test_nine_slice() {
   phony::sprite_region region;
   region.source_size = {100.0F, 100.0F};
   phony::nine_slice panel(region, 10.0F, 20.0F, 30.0F, 40.0F);
   const auto slices = panel.layout({5.0F, 6.0F}, {200.0F, 150.0F});
   expect(slices[0].size == glm::vec2(10.0F, 20.0F), "nine slice preserves corner dimensions");
   expect(slices[4].size == glm::vec2(160.0F, 90.0F), "nine slice stretches center dimensions");
}

void test_sprite_atlas() {
   const auto path = std::filesystem::temp_directory_path() / "phony-sprite-atlas.json";
   {
      std::ofstream output(path);
      output << R"({"frames":{"hero":{"frame":{"x":16,"y":8,"w":20,"h":12},"rotated":true,"trimmed":true,"spriteSourceSize":{"x":2,"y":3},"sourceSize":{"w":24,"h":18}}}})";
   }
   const auto atlas = phony::sprite_atlas::from_json(path, {64, 32});
   expect(atlas.contains("hero"), "sprite atlas indexes frame names");
   const auto& hero = atlas.region("hero");
   expect(hero.uv == glm::vec4(0.25F, 0.25F, 0.5625F, 0.625F), "sprite atlas normalizes frame UVs");
   expect(hero.frame_size == glm::vec2(20.0F, 12.0F) && hero.source_size == glm::vec2(24.0F, 18.0F),
          "sprite atlas preserves trimmed source dimensions");
   expect(hero.trim_offset == glm::vec2(2.0F, 3.0F) && hero.rotated, "sprite atlas preserves trim and rotation metadata");
   expect_throws([&] { static_cast<void>(atlas.region("missing")); }, "sprite atlas rejects unknown regions");
   std::filesystem::remove(path);
}

void test_tiled_sprite_region() {
   phony::sprite_region region;
   region.uv = {0.25F, 0.5F, 0.75F, 1.0F};
   region.frame_size = {16.0F, 10.0F};
   const auto tiles = region.tile({2.0F, 3.0F}, {35.0F, 21.0F});
   expect(tiles.size() == 9, "tiled sprite fills its destination with complete and edge tiles");
   expect(tiles.back().position == glm::vec2(34.0F, 23.0F) && tiles.back().size == glm::vec2(3.0F, 1.0F),
          "tiled sprite crops the final tile geometry");
   expect(tiles.back().uv == glm::vec4(0.25F, 0.5F, 0.34375F, 0.55F), "tiled sprite crops final tile UVs");
   region.rotated = true;
   expect_throws([&] { static_cast<void>(region.tile({}, {16.0F, 10.0F})); }, "tiled sprite rejects unsupported rotated UVs");
}

void test_retained_ui() {
   auto root = std::make_unique<phony::ui_widget>();
   auto first = std::make_unique<phony::ui_button>("First");
   auto* first_pointer = first.get();
   auto second = std::make_unique<phony::ui_button>("Second");
   auto* second_pointer = second.get();
   root->add(std::move(first));
   root->add(std::move(second));
   phony::ui_context ui(std::move(root));
   expect(ui.focused() == first_pointer && first_pointer->focused(), "retained UI focuses the first focusable widget");
   ui.navigate(phony::ui_direction::next);
   expect(ui.focused() == second_pointer && second_pointer->focused(), "retained UI advances controller focus");
   ui.navigate(phony::ui_direction::previous);
   expect(ui.focused() == first_pointer, "retained UI wraps previous focus");
   ui.set_text_scale(1.5F);
   expect(ui.text_scale() == 1.5F, "retained UI stores scalable text settings");
   expect_throws([&] { ui.set_text_scale(0.0F); }, "retained UI rejects non-positive text scales");
   ui.set_high_contrast(true);
   expect(ui.theme().background == glm::vec4(0.0F, 0.0F, 0.0F, 1.0F), "retained UI applies high contrast theme");
}

void test_pmesh_round_trip() {
   const auto path = std::filesystem::temp_directory_path() / "phony-unit.pmesh";
   phony::pmesh source;
   source.vertices = {{{0.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}, {0.0F, 0.0F}},
                      {{1.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}, {1.0F, 0.0F}},
                      {{0.0F, 0.0F, 1.0F}, {0.0F, 1.0F, 0.0F}, {0.0F, 1.0F}}};
   source.indices = {0, 1, 2};
   source.bounds = {{0.0F, 0.0F, 0.0F}, {1.0F, 0.0F, 1.0F}};
   source.materials = {"stone"}; source.nodes = {{"root", -1, glm::mat4(1.0F)}};
   source.skeletons = {"rig"}; source.animations = {"idle"};
   source.save(path);
   const auto loaded = phony::pmesh::load(path);
   expect(loaded.vertices.size() == 3 && loaded.indices == source.indices && loaded.bounds.maximum == source.bounds.maximum,
          "PMESH round trip preserves indexed geometry and bounds");
   expect(loaded.materials == source.materials && loaded.nodes[0].name == "root" && loaded.skeletons == source.skeletons &&
          loaded.animations == source.animations, "PMESH round trip preserves content references");
   std::filesystem::remove(path);
}

void test_gltf_import() {
   const auto directory = std::filesystem::temp_directory_path() / "phony-gltf-test";
   std::filesystem::create_directories(directory);
   const std::array<float, 9> positions = {0, 0, 0, 1, 0, 0, 0, 0, 1};
   const std::array<std::uint16_t, 3> indices = {0, 1, 2};
   {
      std::ofstream binary(directory / "mesh.bin", std::ios::binary);
      binary.write(reinterpret_cast<const char*>(positions.data()), static_cast<std::streamsize>(sizeof(positions)));
      binary.write(reinterpret_cast<const char*>(indices.data()), static_cast<std::streamsize>(sizeof(indices)));
   }
   {
      std::ofstream json(directory / "mesh.gltf");
      json << R"({"asset":{"version":"2.0"},"buffers":[{"uri":"mesh.bin","byteLength":42}],"bufferViews":[{"buffer":0,"byteOffset":0,"byteLength":36},{"buffer":0,"byteOffset":36,"byteLength":6}],"accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3"},{"bufferView":1,"componentType":5123,"count":3,"type":"SCALAR"}],"meshes":[{"primitives":[{"attributes":{"POSITION":0},"indices":1}]}],"nodes":[{"name":"root","mesh":0}],"scenes":[{"nodes":[0]}],"scene":0})";
   }
   const auto cooked = phony::pmesh::from_gltf(directory / "mesh.gltf");
   expect(cooked.vertices.size() == 3 && cooked.indices == std::vector<std::uint32_t>({0, 1, 2}), "GLTF importer cooks indexed positions");
   expect(cooked.bounds.maximum == glm::vec3(1.0F, 0.0F, 1.0F) && cooked.nodes[0].name == "root", "GLTF importer preserves bounds and nodes");
   std::filesystem::remove_all(directory);
}

class layer final : public phony::layer {
 public:
   explicit layer(int& calls, bool blocks = true) : calls(calls), blocks(blocks) {}
   void fixed_update(std::chrono::duration<double>) override { ++calls; }
   bool blocks_update_below() const override { return blocks; }
   int& calls;
   bool blocks;
};

void test_phase_one_primitives() {
   phony::game_config config;
   expect(config.fixed_step > phony::frame_clock::duration::zero(),
          "default game configuration supplies a positive fixed time step");

   phony::frame_clock default_clock;
   expect(default_clock.fixed_step() > phony::frame_clock::duration::zero(),
          "default frame clock supplies a positive fixed time step");

   phony::frame_clock clock(std::chrono::milliseconds(10), std::chrono::milliseconds(100), 2);
   const auto tick = clock.advance(std::chrono::milliseconds(35));
   expect(tick.fixed_steps == 2, "frame clock limits catch-up work");
   expect(tick.alpha >= 0.0 && tick.alpha <= 1.0, "frame clock produces interpolation alpha");
   clock.set_paused(true);
   expect(clock.advance(std::chrono::milliseconds(20)).fixed_steps == 0, "paused frame clock does not simulate");
   clock.set_paused(false);

   int bottom_calls = 0;
   int top_calls = 0;
   phony::state_stack stack;
   stack.push(std::make_shared<layer>(bottom_calls));
   stack.push(std::make_shared<layer>(top_calls));
   stack.apply_pending();
   stack.fixed_update(std::chrono::milliseconds(10));
   expect(bottom_calls == 0 && top_calls == 1, "overlay blocks update propagation");
   stack.pop();
   stack.apply_pending();
   stack.fixed_update(std::chrono::milliseconds(10));
   expect(bottom_calls == 1, "deferred pop exposes previous layer");
   stack.replace(std::make_shared<layer>(top_calls));
   stack.apply_pending();
   stack.fixed_update(std::chrono::milliseconds(10));
   expect(top_calls == 2, "deferred replace safely swaps a state");
   stack.clear();
   stack.apply_pending();
   expect(stack.size() == 0, "deferred clear detaches all overlays");
   stack.quit();
   stack.apply_pending();
   expect(!stack.running(), "deferred quit ends the application loop");

   phony::random_stream first(42), second(42);
   expect(first.next_u64() == second.next_u64(), "seeded random streams reproduce values");

   phony::input input;
   SDL_Event event{};
   event.type = SDL_KEYDOWN;
   event.key.keysym.scancode = SDL_SCANCODE_A;
   input.begin_frame();
   input.start_recording();
   input.handle_event(event);
   expect(input.pressed(SDL_SCANCODE_A) && input.held(SDL_SCANCODE_A), "input tracks pressed and held keys");
   input.bind_axis("move_x", SDL_CONTROLLER_AXIS_LEFTX);
   SDL_Event axis_event{};
   axis_event.type = SDL_CONTROLLERAXISMOTION;
   axis_event.caxis.axis = SDL_CONTROLLER_AXIS_LEFTX;
   axis_event.caxis.value = 32767;
   input.handle_event(axis_event);
   expect(input.axis("move_x") > 0.9F, "input maps named controller axes");
   const auto recording = input.stop_recording();
   expect(recording.size() == 2, "input records events with their frame number");
   input.start_playback(recording);
   const auto replay = input.playback_events();
   expect(replay.size() == 2 && replay.front().type == SDL_KEYDOWN, "input playback emits recorded events");

   phony::diagnostics diagnostics;
   diagnostics.begin_frame();
   diagnostics.set_timing(16.7, 60.0);
   diagnostics.set_state_count(2);
   diagnostics.add_draw_call(12);
   diagnostics.add_batch_flush();
   phony::debug_overlay overlay;
   const auto formatted = overlay.format(diagnostics.frame());
   expect(formatted.find("60.0 fps") != std::string::npos, "debug overlay includes timing");
   expect(formatted.find("triangles 12") != std::string::npos, "debug overlay includes render counters");
   int overlay_lines = 0;
   overlay.render(diagnostics.frame(), 0.0F, 0.0F, 16.0F,
                  [&overlay_lines](float, float, std::string_view) { ++overlay_lines; });
   expect(overlay_lines == 4, "debug overlay renders each diagnostic line");

   phony::asset_store assets("assets");
   expect(assets.resolve("ui/menu.ptex") == std::filesystem::path("assets/ui/menu.ptex"),
          "asset store resolves relative paths beneath its root");
   expect_throws([&] { static_cast<void>(assets.resolve("../outside")); },
                 "asset store rejects paths outside its root");

   const auto binary_path = std::filesystem::temp_directory_path() / "phony-unit-binary.dat";
   {
      std::ofstream output(binary_path, std::ios::binary);
      output.write("abc", 3);
   }
   expect(phony::read_binary_file(binary_path).size() == 3, "RAII file boundary reads binary content");
   std::filesystem::remove(binary_path);
}

} // namespace

int main() {
   test_timer();
   test_state_manager_renders_once();
   test_tweener_boundaries();
   test_async_state_cancellation();
   test_lua_validation();
   test_tga_validation();
   test_asset_container_validation();
   test_ptex_round_trip();
   test_asset_manifest();
   test_psnd_round_trip();
   test_asset_archive_mount();
   test_asset_watcher();
   test_asset_registry();
   test_psnd_round_trip();
   test_camera_forward_axis();
   test_shader_source_includes();
   test_scene_3d_math();
   test_virtual_canvas();
   test_nine_slice();
   test_sprite_atlas();
   test_tiled_sprite_region();
   test_retained_ui();
   test_pmesh_round_trip();
   test_gltf_import();
   test_phase_one_primitives();
   return EXIT_SUCCESS;
}
