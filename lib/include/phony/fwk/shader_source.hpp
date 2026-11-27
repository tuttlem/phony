#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace phony {

class shader_source {
 public:
   [[nodiscard]] static std::string load(const std::filesystem::path& path,
                                         const std::vector<std::string>& defines = {});
};

} // namespace phony
