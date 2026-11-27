#include <phony/fwk/shader_source.hpp>

#include <fstream>
#include <set>
#include <sstream>
#include <stdexcept>

namespace phony {
namespace {
std::string load_file(const std::filesystem::path& path, std::set<std::filesystem::path>& visiting) {
   const auto canonical = std::filesystem::absolute(path).lexically_normal();
   if (!visiting.insert(canonical).second) throw std::runtime_error("cyclic shader include: " + canonical.string());
   std::ifstream file(canonical);
   if (!file) throw std::runtime_error("unable to read shader: " + canonical.string());
   std::ostringstream output;
   std::string line;
   while (std::getline(file, line)) {
      constexpr std::string_view include_prefix = "#include \"";
      if (line.starts_with(include_prefix) && line.size() > include_prefix.size() + 1U && line.back() == '"') {
         const auto include = line.substr(include_prefix.size(), line.size() - include_prefix.size() - 1U);
         output << load_file(canonical.parent_path() / include, visiting);
      } else {
         output << line << '\n';
      }
   }
   visiting.erase(canonical);
   return output.str();
}
} // namespace

std::string shader_source::load(const std::filesystem::path& path, const std::vector<std::string>& defines) {
   std::set<std::filesystem::path> visiting;
   std::string source = load_file(path, visiting);
   const auto version_end = source.find('\n');
   if (version_end == std::string::npos || !source.starts_with("#version")) {
      throw std::runtime_error("shader must start with #version: " + path.string());
   }
   std::string prefix;
   for (const auto& define : defines) {
      if (define.empty() || define.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_") != std::string::npos) {
         throw std::invalid_argument("invalid shader define: " + define);
      }
      prefix += "#define " + define + '\n';
   }
   source.insert(version_end + 1U, prefix);
   return source;
}
} // namespace phony
