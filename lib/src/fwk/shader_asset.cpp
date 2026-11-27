#include <phony/fwk/shader_asset.hpp>

#include <stdexcept>
#include <utility>

namespace phony {
shader_asset::shader_asset(gl_api& gl, std::filesystem::path vertex_path, std::filesystem::path fragment_path,
                           std::vector<std::string> defines)
    : gl_(gl), vertex_path_(std::move(vertex_path)), fragment_path_(std::move(fragment_path)), defines_(std::move(defines)) {
   reload();
}
void shader_asset::reload() {
   auto replacement = std::make_unique<shader_program>(shader_program::from_files(gl_, vertex_path_, fragment_path_, defines_));
   vertex_time_ = std::filesystem::last_write_time(vertex_path_);
   fragment_time_ = std::filesystem::last_write_time(fragment_path_);
   program_ = std::move(replacement);
}
bool shader_asset::reload_if_changed() {
   const auto vertex_time = std::filesystem::last_write_time(vertex_path_);
   const auto fragment_time = std::filesystem::last_write_time(fragment_path_);
   if (vertex_time == vertex_time_ && fragment_time == fragment_time_) return false;
   reload();
   return true;
}
shader_program& shader_asset::program() noexcept { return *program_; }
const shader_program& shader_asset::program() const noexcept { return *program_; }
} // namespace phony
