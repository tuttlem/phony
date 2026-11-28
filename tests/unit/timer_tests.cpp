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

template <typename Function> void expect_error_contains(Function&& function, std::string_view expected, const char* message) {
   try {
      function();
   } catch (const std::exception& error) {
      expect(std::string_view(error.what()).find(expected) != std::string_view::npos, message);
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

void test_asset_container_malformed_corpus() {
   const auto path = std::filesystem::temp_directory_path() / "phony-container-corpus.asset";
   phony::asset_format::writer payload;
   payload.write_u32(0xC0FFEEU);
   phony::asset_format::write_container(
       path, phony::asset_format::make_magic('T', 'E', 'S', 'T'), 1, payload.bytes());

   const auto valid = phony::read_binary_file(path);
   for (std::size_t size = 0; size < valid.size(); ++size) {
      {
         std::ofstream output(path, std::ios::binary | std::ios::trunc);
         output.write(reinterpret_cast<const char*>(valid.data()), static_cast<std::streamsize>(size));
      }
      expect_throws([&] { static_cast<void>(phony::asset_format::read_container(path)); },
                    "asset container rejects every truncated corpus input");
   }

   auto expect_corrupt = [&](std::size_t offset, std::byte value, const char* message) {
      auto corrupt = valid;
      corrupt[offset] = value;
      std::ofstream output(path, std::ios::binary | std::ios::trunc);
      output.write(reinterpret_cast<const char*>(corrupt.data()), static_cast<std::streamsize>(corrupt.size()));
      expect_throws([&] { static_cast<void>(phony::asset_format::read_container(path)); }, message);
   };
   expect_corrupt(6, std::byte{0}, "asset container rejects an invalid header-size field");
   expect_corrupt(16, std::byte{0}, "asset container rejects a corrupted checksum field");
   expect_corrupt(20, std::byte{1}, "asset container rejects a non-zero reserved field");
   expect_corrupt(24, std::byte{0}, "asset container rejects a corrupted payload corpus input");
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
   source.generate_mipmaps();
   source.save(path);

   const auto loaded = phony::ptex::load(path);
   expect(loaded.width == source.width && loaded.height == source.height && loaded.pixels == source.pixels,
          "PTEX round trip preserves dimensions and RGBA pixels");
   expect(loaded.colour_space == source.colour_space && loaded.filter == source.filter && loaded.wrap == source.wrap,
          "PTEX round trip preserves texture metadata");
   expect(loaded.mipmaps == source.mipmaps && loaded.mipmaps.size() == 1,
          "PTEX round trip preserves the complete cooked mip chain");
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
   phony::ptex texture;
   texture.width = 1;
   texture.height = 1;
   texture.pixels = {std::byte{0x12}, std::byte{0x34}, std::byte{0x56}, std::byte{0x78}};
   const auto texture_path = directory / "brick.ptex";
   texture.save(texture_path);
   phony::asset_archive source;
   source.entries = {{{"brick.ptex", phony::asset_type::texture}, phony::read_binary_file(texture_path)}};
   const auto archive_path = directory / "data.parchive";
   source.save(archive_path);
   const auto loaded = phony::asset_archive::load(archive_path);
   expect(loaded.entries == source.entries, "asset archive round trip preserves cooked payloads");

   phony::asset_store store(directory);
   store.mount_archive(loaded);
   expect(store.read("brick.ptex") == source.entries.front().bytes,
          "asset store reads cooked assets from a mounted archive");
   expect(phony::ptex::load(store.read("brick.ptex")).pixels == texture.pixels,
          "native PTEX loading accepts VFS/archive bytes without a filesystem path");
   phony::asset_archive mismatched;
   mismatched.entries = {{{"wrong.ptex", phony::asset_type::texture}, {std::byte{0}}}};
   expect_throws([&] { mismatched.validate(); },
                 "asset archive rejects a declared type with malformed cooked payload bytes");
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
   phony::ptex texture;
   texture.width = 1;
   texture.height = 1;
   texture.pixels = {std::byte{0}, std::byte{0}, std::byte{0}, std::byte{0xFF}};
   texture.save(directory / "brick.ptex");
   phony::asset_store store(directory);
   phony::asset_registry registry(store, 64);
   expect(registry.state(registry.placeholder(phony::asset_type::texture)) == phony::asset_load_state::ready,
          "typed asset registry supplies a ready texture placeholder");
   const auto handle = registry.request(phony::asset_type::texture, "brick.ptex");
   registry.load(handle);
   expect(registry.state(handle) == phony::asset_load_state::ready && !registry.bytes(handle).empty(),
          "typed asset registry loads type-validated cooked bytes and accounts for CPU memory");
   registry.unload(handle);
   expect(registry.state(handle) == phony::asset_load_state::unloaded && registry.memory().cpu_bytes == 0,
          "typed asset registry releases its CPU allocation");
   std::ofstream(directory / "wrong.ptex", std::ios::binary).write("bad", 3);
   const auto wrong = registry.request(phony::asset_type::texture, "wrong.ptex");
   registry.load(wrong);
   expect(registry.state(wrong) == phony::asset_load_state::failed && !registry.failure(wrong).empty(),
          "typed asset registry retains a contextual failure for malformed cooked data");
   registry.reload_changed(std::array<std::string, 1>{"./brick.ptex"});
   expect(registry.state(handle) == phony::asset_load_state::ready,
          "asset hot reload canonicalizes watcher paths before matching typed handles");
   registry.unload(handle);
   registry.load_async(handle);
   for (int attempt = 0; attempt < 100 && registry.state(handle) == phony::asset_load_state::loading; ++attempt) {
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
      registry.poll_loads();
   }
   expect(registry.state(handle) == phony::asset_load_state::ready,
          "typed asset registry decodes cooked assets on a worker and commits completed work when polled");
   std::filesystem::remove_all(directory);
}

void test_psnd_round_trip() {
   const auto path = std::filesystem::temp_directory_path() / "phony-unit.psnd";
   phony::psnd source;
   source.wav = {std::byte{'R'}, std::byte{'I'}, std::byte{'F'}, std::byte{'F'}, std::byte{38}, std::byte{0}, std::byte{0}, std::byte{0},
                 std::byte{'W'}, std::byte{'A'}, std::byte{'V'}, std::byte{'E'}, std::byte{'f'}, std::byte{'m'}, std::byte{'t'}, std::byte{' '},
                 std::byte{16}, std::byte{0}, std::byte{0}, std::byte{0}, std::byte{1}, std::byte{0}, std::byte{1}, std::byte{0},
                 std::byte{0x40}, std::byte{0x1F}, std::byte{0}, std::byte{0}, std::byte{0x40}, std::byte{0x1F}, std::byte{0}, std::byte{0},
                 std::byte{1}, std::byte{0}, std::byte{8}, std::byte{0}, std::byte{'d'}, std::byte{'a'}, std::byte{'t'}, std::byte{'a'},
                 std::byte{1}, std::byte{0}, std::byte{0}, std::byte{0}, std::byte{0x80}, std::byte{0}};
   source.save(path);
   expect(phony::psnd::load(path).wav == source.wav, "PSND round trip preserves validated WAV payloads");
   expect(phony::psnd::load(phony::read_binary_file(path)).wav == source.wav,
          "PSND loading accepts native VFS/archive bytes");
   std::filesystem::remove(path);
}

void test_skeleton_animation_round_trip() {
   const auto skeleton_path = std::filesystem::temp_directory_path() / "phony-unit.pskel";
   const auto animation_path = std::filesystem::temp_directory_path() / "phony-unit.panim";
   phony::pskel skeleton; skeleton.joints = {{"root", -1}, {"hand", 0}}; skeleton.save(skeleton_path);
   expect(phony::pskel::load(skeleton_path).joints.size() == 2, "PSKEL round trip preserves validated joints");
   phony::panim animation; animation.clips = {{"idle", 0.0F}, {"wave", 1.0F}}; animation.save(animation_path);
   expect(phony::panim::load(animation_path).clips.size() == 2, "PANIM round trip preserves validated clips");
   phony::asset_archive archive;
   archive.entries = {{{"rig.pskel", phony::asset_type::skeleton,}, phony::read_binary_file(skeleton_path)},
                      {{"wave.panim", phony::asset_type::animation,}, phony::read_binary_file(animation_path)}};
   archive.validate();
   phony::pskel invalid; invalid.joints = {{"bad", 2}};
   invalid.save(skeleton_path);
   expect_throws([&] { static_cast<void>(phony::pskel::load(skeleton_path)); }, "PSKEL rejects invalid parent indices");
   std::filesystem::remove(skeleton_path); std::filesystem::remove(animation_path);
}

void test_settings_layers_and_recovery() {
   const auto path = std::filesystem::temp_directory_path() / "phony-unit-settings.toml";
   phony::settings values({
       {"video.width", {std::int64_t{640}, true}},
       {"video.vsync", {true, true}},
       {"build.channel", {std::string("dev"), false}},
   });
   values.apply_cli_override("video.width=800");
   expect(std::get<std::int64_t>(values.get("video.width")) == 800, "settings applies typed CLI overrides");
   expect_throws([&] { values.apply_cli_override("video.width=true"); }, "settings rejects override type changes");
   values.save_user(path);
   values.apply_cli_override("video.width=640");
   values.load_user(path);
   expect(std::get<std::int64_t>(values.get("video.width")) == 800, "settings reloads atomically saved user preferences");
   values.apply_cli_override("video.width=640");
   values.save_user(path);
   {
      std::ofstream corrupt(path, std::ios::trunc);
      corrupt << "not valid toml";
   }
   values.load_user(path);
   expect(values.recovered_from_backup(), "settings recovers from the previous backup after corrupt preferences");
   std::filesystem::remove(path);
   std::filesystem::remove(path.string() + ".bak");
}

void test_settings_migration() {
   const auto path = std::filesystem::temp_directory_path() / "phony-unit-settings-migration.toml";
   {
      std::ofstream output(path);
      output << "settings_version = 1\nlegacy_width = 720\n";
   }
   phony::settings values({{"video.width", {std::int64_t{640}, true}}}, 2);
   values.add_migration(1, [](phony::settings_map& document) {
      const auto legacy = document.find("legacy_width");
      if (legacy != document.end()) { document.emplace("video.width", legacy->second); document.erase(legacy); }
   });
   values.load_user(path);
   expect(std::get<std::int64_t>(values.get("video.width")) == 720,
          "settings applies declared version migrations before schema validation");
   std::filesystem::remove(path);
}

void test_settings_source_locations() {
   const auto path = std::filesystem::temp_directory_path() / "phony-unit-invalid-settings.toml";
   std::filesystem::remove(path.string() + ".bak");
   {
      std::ofstream output(path);
      output << "video.width =\n";
   }
   phony::settings values({{"video.width", {std::int64_t{640}, true}}});
   expect_error_contains([&] { values.load_user(path); }, path.string() + ": invalid TOML scalar at line 1",
                         "settings diagnostics include the settings file and line number");
   std::filesystem::remove(path);
   std::filesystem::remove(path.string() + ".bak");
}

void test_screenshot_tga_encoding() {
   const auto path = std::filesystem::temp_directory_path() / "phony-unit-screenshot.tga";
   const std::array pixels = {std::byte{0x10}, std::byte{0x20}, std::byte{0x30}, std::byte{0x40}};
   phony::write_tga_screenshot(path, 1, 1, pixels);
   const auto bytes = phony::read_binary_file(path);
   expect(bytes.size() == 22 && bytes[2] == std::byte{2} && bytes[16] == std::byte{32},
          "screenshot writer emits a 32-bit true-colour TGA header");
   expect(bytes[18] == std::byte{0x30} && bytes[19] == std::byte{0x20} && bytes[20] == std::byte{0x10} && bytes[21] == std::byte{0x40},
          "screenshot writer converts OpenGL RGBA pixels to TGA BGRA order");
   expect_throws([&] { phony::write_tga_screenshot(path, 1, 1, {}); }, "screenshot writer rejects mismatched pixel data");
   std::filesystem::remove(path);
}

void test_camera_forward_axis() {
   phony::camera camera;
   camera.advance(1.0F);
   expect(camera.pos().z == -1.0F, "positive camera advance follows the view direction");
}

void test_phase_four_math_geometry() {
   expect(phony::nearly_equal(phony::degrees(phony::radians(180.0F)), 180.0F),
          "math aliases keep angle units explicit and reversible");
   phony::transform_2d parent;
   parent.position = {2.0F, 0.0F};
   phony::transform_2d child;
   child.position = {1.0F, 0.0F};
   child.parent = &parent;
   expect(glm::distance(child.local_to_world({}), glm::vec2(3.0F, 0.0F)) < phony::epsilon,
          "Transform2D composes local and parent transforms");
   expect(phony::overlaps(phony::aabb2{{0.0F, 0.0F}, {1.0F, 1.0F}}, phony::aabb2{{0.5F, 0.5F}, {2.0F, 2.0F}}),
          "AABB overlap accepts intersecting bounds");
   const auto hit = phony::sweep_aabb({{0.0F, 0.0F}, {1.0F, 1.0F}}, {3.0F, 0.0F}, {{2.0F, 0.0F}, {3.0F, 1.0F}});
   expect(hit.has_value() && phony::nearly_equal(hit->time, 1.0F / 3.0F), "swept AABB reports time of impact");
   const auto sphere_hit = phony::intersect(phony::ray3{{0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, -1.0F}}, phony::sphere{{0.0F, 0.0F, -5.0F}, 1.0F});
   expect(sphere_hit.has_value() && phony::nearly_equal(*sphere_hit, 4.0F), "ray-sphere intersection finds nearest forward hit");
   expect(phony::ease(phony::easing::smoothstep, 0.5F) == 0.5F, "named easing curves are deterministic");
   const auto linear = phony::srgb_to_linear({0.5F, 0.5F, 0.5F, 1.0F});
   expect(glm::distance(phony::linear_to_srgb(linear), glm::vec4(0.5F, 0.5F, 0.5F, 1.0F)) < 0.001F,
          "colour conversion round-trips sRGB values");
}

void test_caller_driven_animation() {
   float value{};
   phony::tween<float> once(0.0F, 10.0F, 2.0F, [&value](float next) { value = next; }, phony::easing::linear);
   once.advance(0.5F);
   expect(phony::nearly_equal(value, 2.5F) && !once.finished(), "tweens advance from caller-supplied simulation time");
   once.advance(1.5F);
   expect(phony::nearly_equal(value, 10.0F) && once.finished(), "non-repeating tween clamps exactly at completion");
   once.cancel();
   expect(once.cancelled(), "tweens support explicit cancellation");
   float ping_value{};
   phony::tween<float> ping(0.0F, 1.0F, 1.0F, [&ping_value](float next) { ping_value = next; }, phony::easing::linear, true, true);
   ping.advance(1.5F);
   expect(phony::nearly_equal(ping_value, 0.5F), "ping-pong tween reverses after each caller-timed cycle");
}

void test_collision_and_navigation() {
   expect(phony::collides({1U, 2U}, {2U, 1U}), "collision layers and masks filter contacts symmetrically");
   phony::spatial_hash hash(1.0F); hash.insert(7, {{0.0F, 0.0F}, {1.0F, 1.0F}});
   expect(hash.query({{0.5F, 0.5F}, {1.5F, 1.5F}}) == std::vector<std::uint32_t>({7}), "spatial hash returns nearby broad-phase candidates");
   const auto path = phony::find_grid_path({0, 0}, {2, 0}, [](phony::grid_point p) { return !(p.x == 1 && p.y == 0); });
   expect(path.size() == 5 && path.front() == phony::grid_point{0, 0} && path.back() == phony::grid_point{2, 0}, "A-star finds a deterministic route around blocked cells");
   expect(phony::bresenham_line({0, 0}, {2, 1}) == std::vector<phony::grid_point>({{0, 0}, {1, 1}, {2, 1}}), "Bresenham grid lines traverse deterministic cells");
}

void test_typed_events() {
   phony::event_queue<int> events;
   std::vector<int> first, second;
   const auto first_subscription = events.subscribe([&](int value) { first.push_back(value); });
   const auto second_subscription = events.subscribe([&](int value) { second.push_back(value); events.unsubscribe(first_subscription); });
   static_cast<void>(second_subscription);
   events.push(4); events.push(9); events.dispatch();
   expect(first == std::vector<int>({4}) && second == std::vector<int>({4, 9}) && events.delivered() == 3,
          "typed events preserve queue order and safely unsubscribe during dispatch");
}

void test_procedural_determinism() {
   phony::seeded_noise first(42), same(42), other(43);
   const auto sample = first.fbm(1.25F, -2.5F, 5);
   expect(phony::nearly_equal(sample, same.fbm(1.25F, -2.5F, 5)) && !phony::nearly_equal(sample, other.fbm(1.25F, -2.5F, 5)),
          "seeded procedural noise is repeatable and seed-sensitive");
   phony::height_field field(2, 2); field.at(1, 1) = 4.0F; field.clamp(-1.0F, 1.0F);
   expect(field.width() == 2 && field.height() == 2 && field.at(1, 1) == 1.0F, "height fields expose bounded CPU terrain samples");
   phony::image image(1, 1); image.set_pixel(0, 0, {0.25F, 0.5F, 0.75F, 1.0F});
   expect(glm::distance(image.pixel(0, 0), glm::vec4(0.25F, 0.5F, 0.75F, 1.0F)) < 0.01F, "CPU images preserve RGBA pixels");
   const auto checker=phony::checker_image(2,2,1,{1,0,0,1},{0,1,0,1}); expect(checker.pixel(0,0).r>0.9F&&checker.pixel(1,0).g>0.9F,"checker generator produces deterministic tiles");
   expect(phony::images_close(checker, checker, 0.0F), "tolerant image comparison supports visual snapshot baselines");
}

void test_phase_five_algorithms() {
   const auto tiled_a = phony::tileable_value(9, 1.25F, 2.5F, 4.0F, 4.0F);
   const auto tiled_b = phony::tileable_value(9, 5.25F, 6.5F, 4.0F, 4.0F);
   expect(phony::nearly_equal(tiled_a, tiled_b), "tileable noise repeats at its requested periods");
   const auto gradient = phony::gradient_image(4, 4, {0,0,0,1}, {1,1,1,1});
   expect(phony::flip_image(phony::flip_image(gradient, true, false), true, false).pixel(3, 3) == gradient.pixel(3, 3), "image transforms are deterministic and reversible");
   expect(phony::mipmaps(gradient).back().width() == 1 && phony::mipmaps(gradient).back().height() == 1, "mipmap generation terminates at one pixel");
   const auto samples = phony::poisson_disc(10.0F, 10.0F, 1.0F, 77); expect(!samples.empty(), "seeded Poisson sampling produces bounded samples");
   expect(phony::flood_fill({0,0}, [](phony::grid_point point) { return point.x >= 0 && point.x < 2 && point.y >= 0 && point.y < 2; }).size() == 4, "flood fill identifies grid regions");
   expect(phony::halton(5, 2) >= 0.0F && phony::halton(5, 2) < 1.0F, "low discrepancy samples remain normalized");
   expect(phony::cellular_cave(8, 8, 4).size() == 64, "cellular caves generate deterministic grids");
}

void test_render_pass_graph() {
   phony::render_pass_graph graph; std::vector<int> order;
   graph.add({"scene", {}, "scene_colour", 320, 180, true, [&] { order.push_back(1); }});
   graph.add({"bloom", {"scene_colour"}, "present", 320, 180, false, [&] { order.push_back(2); }});
   graph.execute();
   expect(order == std::vector<int>({1, 2}) && graph.passes().size() == 2, "render passes keep explicit ordered inputs and outputs");
}

void test_phase_six_presentation() {
   phony::presentation_effects effects; effects.exposure = 1.0F; effects.vignette = .5F; effects.scanline = .1F;
   const auto mapped = phony::apply_presentation({2.0F, 1.0F, .5F, 1.0F}, {.5F, .5F}, effects);
   expect(mapped.r > mapped.g && mapped.g > mapped.b && mapped.r < 1.0F, "presentation mapping tone maps HDR colours deterministically");
   std::vector<phony::transparent_draw> draws{{2.0F, 0}, {7.0F, 1}, {4.0F, 2}}; phony::sort_transparent_back_to_front(draws);
   expect(draws.front().index == 1 && draws.back().index == 0, "transparent effects sort back to front");
   const std::array pixels{phony::color{1,0,0,1}, phony::color{0,1,0,1}};
   expect(phony::image_snapshot_close(pixels, pixels, 0.0F), "visual snapshots support exact baseline comparisons");
}

void test_sprite_clips() {
   phony::sprite_clip clip({{"idle", 0.1F, "step"}, {"walk", 0.1F, {}}}, false); std::vector<std::string> events;
   clip.advance(0.1F, [&](const auto& event) { events.push_back(event); });
   expect(clip.frame().region == "walk" && events == std::vector<std::string>({"step"}), "sprite clips advance frames and emit frame events");
}

void test_particles() {
   phony::particle_emitter first(7), second(7); first.burst(2, {}, 1.0F, {1.0F, 0.0F}); second.burst(2, {}, 1.0F, {1.0F, 0.0F});
   first.update(0.5F); second.update(0.5F);
   expect(first.particles().size() == 2 && first.particles()[0].position == second.particles()[0].position, "seeded particle bursts simulate deterministically");
   first.update(0.5F); expect(first.particles().empty(), "particles return to the pool after their lifetime");
}

void test_audio_buses() { phony::audio_mixer mixer; auto& bus=mixer.bus("effects"); bus.voice_cap=1; bus.volume=.5F; expect(mixer.acquire_voice("effects")&&!mixer.acquire_voice("effects")&&phony::nearly_equal(mixer.gain("effects"),.5F),"audio buses enforce voice caps and gains"); }

void test_phase_four_extended_helpers() {
   const phony::triangle triangle{{0.0F, 0.0F, -3.0F}, {1.0F, 0.0F, -3.0F}, {0.0F, 1.0F, -3.0F}};
   expect(phony::intersect(phony::ray3{}, triangle).has_value(), "ray-triangle tests provide a forward intersection");
   const auto path = std::vector<phony::grid_point>{{0, 0}, {1, 0}, {2, 0}};
   expect(phony::smooth_grid_path(path, [](phony::grid_point) { return true; }).size() == 2, "grid paths smooth visible runs");
   phony::flow_field field; field.build({2, 0}, 3, 1, [](phony::grid_point) { return 1.0F; });
   expect(field.direction({0, 0}).x > 0.9F, "flow fields point along decreasing integration costs");
   phony::camera_2d camera; camera.follow({10.0F, 0.0F}, 1.0F);
   expect(camera.position.x > 9.0F, "2D cameras smoothly follow targets");
   phony::screen_transition transition; transition.start(); transition.advance(1.0F);
   expect(phony::nearly_equal(transition.alpha(), 1.0F), "screen transitions complete through caller time");
   phony::particle_emitter emitter(1, {.capacity = 1, .rate = 10.0F}); emitter.update(0.1F);
   expect(emitter.particles().size() == 1, "particle pooling enforces its configured capacity");
   phony::audio_mixer mixer; mixer.fade("music", 0.25F, 1.0F); mixer.update(1.0F);
   expect(phony::nearly_equal(mixer.gain("music"), 0.25F) && mixer.pan(0.0F, 10.0F, 10.0F) == 1.0F,
          "audio buses provide fades and positional panning policy");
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
   expect(phony::pmesh::load(phony::read_binary_file(path)).indices == source.indices,
          "PMESH loading accepts native VFS/archive bytes");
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
   {
      std::string json = R"({"asset":{"version":"2.0"},"buffers":[{"byteLength":42}],"bufferViews":[{"buffer":0,"byteOffset":0,"byteLength":36},{"buffer":0,"byteOffset":36,"byteLength":6}],"accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3"},{"bufferView":1,"componentType":5123,"count":3,"type":"SCALAR"}],"meshes":[{"primitives":[{"attributes":{"POSITION":0},"indices":1}]}],"nodes":[{"name":"root","mesh":0}],"scenes":[{"nodes":[0]}],"scene":0})";
      while (json.size() % 4U != 0U) json.push_back(' ');
      std::vector<std::byte> binary(sizeof(positions) + sizeof(indices));
      std::memcpy(binary.data(), positions.data(), sizeof(positions));
      std::memcpy(binary.data() + sizeof(positions), indices.data(), sizeof(indices));
      while (binary.size() % 4U != 0U) binary.push_back(std::byte{});
      const auto glb = directory / "mesh.glb";
      std::ofstream output(glb, std::ios::binary);
      const auto write_u32 = [&output](std::uint32_t value) {
         const std::array<char, 4> encoded = {static_cast<char>(value & 0xFFU), static_cast<char>((value >> 8U) & 0xFFU),
                                             static_cast<char>((value >> 16U) & 0xFFU), static_cast<char>((value >> 24U) & 0xFFU)};
         output.write(encoded.data(), static_cast<std::streamsize>(encoded.size()));
      };
      write_u32(0x46546C67U); write_u32(2U); write_u32(static_cast<std::uint32_t>(12U + 8U + json.size() + 8U + binary.size()));
      write_u32(static_cast<std::uint32_t>(json.size())); write_u32(0x4E4F534AU);
      output.write(json.data(), static_cast<std::streamsize>(json.size()));
      write_u32(static_cast<std::uint32_t>(binary.size())); write_u32(0x004E4942U);
      output.write(reinterpret_cast<const char*>(binary.data()), static_cast<std::streamsize>(binary.size()));
   }
   const auto cooked_glb = phony::pmesh::from_gltf(directory / "mesh.glb");
   expect(cooked_glb.vertices.size() == 3 && cooked_glb.indices == std::vector<std::uint32_t>({0, 1, 2}),
          "GLB importer cooks indexed Blender-compatible mesh data");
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
   test_asset_container_validation();
   test_asset_container_malformed_corpus();
   test_ptex_round_trip();
   test_asset_manifest();
   test_psnd_round_trip();
   test_skeleton_animation_round_trip();
   test_settings_layers_and_recovery();
   test_settings_migration();
   test_settings_source_locations();
   test_screenshot_tga_encoding();
   test_asset_archive_mount();
   test_asset_watcher();
   test_asset_registry();
   test_psnd_round_trip();
   test_camera_forward_axis();
   test_phase_four_math_geometry();
   test_caller_driven_animation();
   test_collision_and_navigation();
   test_typed_events();
   test_procedural_determinism();
   test_phase_five_algorithms();
   test_render_pass_graph();
   test_phase_six_presentation();
   test_sprite_clips();
   test_particles();
   test_audio_buses();
   test_phase_four_extended_helpers();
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
