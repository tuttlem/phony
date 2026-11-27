#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include <phony/fwk/renderer.hpp>

namespace phony {

class shader_asset {
 public:
   shader_asset(gl_api& gl, std::filesystem::path vertex_path, std::filesystem::path fragment_path,
                std::vector<std::string> defines = {});
   [[nodiscard]] bool reload_if_changed();
   [[nodiscard]] shader_program& program() noexcept;
   [[nodiscard]] const shader_program& program() const noexcept;
 private:
   void reload();
   gl_api& gl_;
   std::filesystem::path vertex_path_;
   std::filesystem::path fragment_path_;
   std::vector<std::string> defines_;
   std::filesystem::file_time_type vertex_time_{};
   std::filesystem::file_time_type fragment_time_{};
   std::filesystem::file_time_type attempted_vertex_time_{};
   std::filesystem::file_time_type attempted_fragment_time_{};
   std::unique_ptr<shader_program> program_;
};

} // namespace phony
