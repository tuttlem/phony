#pragma once

#include <chrono>
#include <filesystem>
#include <cstdint>
#include <string>

namespace phony {

struct audio_config { int frequency{48000}; int channels{2}; int chunk_size{1024}; };
struct game_config {
   std::string title{"Phony"};
   int logical_width{1280};
   int logical_height{720};
   bool fullscreen{};
   bool resizable{true};
   bool high_dpi{true};
   int gl_major{2};
   int gl_minor{1};
   bool vsync{true};
   unsigned int max_fps{}; // zero means unlimited
   std::filesystem::path asset_root{"."};
   audio_config audio{};
   std::chrono::duration<double> fixed_step{std::chrono::seconds(1) / 60};
   std::size_t maximum_catch_up_steps{8};
   std::uint64_t random_seed{};
};

} // namespace phony
