#include <phony/phony.hpp>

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

void test_camera_forward_axis() {
   phony::camera camera;
   camera.advance(1.0F);
   expect(camera.pos().z == -1.0F, "positive camera advance follows the view direction");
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
   test_camera_forward_axis();
   test_phase_one_primitives();
   return EXIT_SUCCESS;
}
