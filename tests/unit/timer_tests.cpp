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

} // namespace

int main() {
   test_timer();
   test_state_manager_renders_once();
   test_tweener_boundaries();
   test_async_state_cancellation();
   test_lua_validation();
   test_tga_validation();
   test_camera_forward_axis();
   return EXIT_SUCCESS;
}
