#include "provenance.hpp"

#include <cgltf.h>

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <memory>
#include <sstream>
#include <stdexcept>

namespace phony::tools {
namespace {

constexpr std::string_view converter_version = "phony-tools 0.1.0";

std::filesystem::path normal_path(const std::filesystem::path& path) {
   std::error_code error;
   const auto absolute = std::filesystem::absolute(path, error);
   if (error) throw std::runtime_error("unable to resolve source dependency: " + path.string());
   return absolute.lexically_normal();
}

std::uint64_t hash_file(const std::filesystem::path& path) {
   std::ifstream input(path, std::ios::binary);
   if (!input) throw std::runtime_error("unable to open source dependency: " + path.string());
   std::uint64_t hash = 14695981039346656037ULL;
   char byte{};
   while (input.get(byte)) {
      hash ^= static_cast<unsigned char>(byte);
      hash *= 1099511628211ULL;
   }
   if (!input.eof()) throw std::runtime_error("unable to read source dependency: " + path.string());
   return hash;
}

std::filesystem::path sidecar_path(const std::filesystem::path& output) {
   return std::filesystem::path(output.string() + ".phony-provenance");
}

} // namespace

std::vector<std::filesystem::path> gltf_dependencies(const std::filesystem::path& source) {
   cgltf_options options{};
   cgltf_data* raw = nullptr;
   if (cgltf_parse_file(&options, source.string().c_str(), &raw) != cgltf_result_success) {
      throw std::runtime_error("unable to parse glTF dependencies: " + source.string());
   }
   const auto cleanup = std::unique_ptr<cgltf_data, decltype(&cgltf_free)>(raw, cgltf_free);
   std::vector<std::filesystem::path> result{normal_path(source)};
   for (cgltf_size index = 0; index < raw->buffers_count; ++index) {
      const auto* uri = raw->buffers[index].uri;
      if (uri != nullptr && *uri != '\0') result.push_back(normal_path(source.parent_path() / uri));
   }
   std::sort(result.begin(), result.end());
   result.erase(std::unique(result.begin(), result.end()), result.end());
   return result;
}

std::string make_provenance(std::string_view converter, std::string_view options,
                            const std::vector<std::filesystem::path>& dependencies) {
   if (dependencies.empty()) throw std::invalid_argument("cooked assets require at least one source dependency");
   std::vector<std::filesystem::path> sorted;
   sorted.reserve(dependencies.size());
   for (const auto& dependency : dependencies) sorted.push_back(normal_path(dependency));
   std::sort(sorted.begin(), sorted.end());
   sorted.erase(std::unique(sorted.begin(), sorted.end()), sorted.end());

   std::ostringstream result;
   result << "phony-provenance=1\nconverter=" << converter_version << '\n'
          << "operation=" << converter << '\n'
          << "options=" << options << '\n';
   for (const auto& dependency : sorted) {
      result << "dependency=" << dependency.generic_string() << " hash=" << std::hex << std::setw(16)
             << std::setfill('0') << hash_file(dependency) << std::dec << std::setfill(' ') << '\n';
   }
   return result.str();
}

bool is_up_to_date(const std::filesystem::path& output, std::string_view provenance) {
   std::error_code error;
   if (!std::filesystem::is_regular_file(output, error) || error) return false;
   std::ifstream input(sidecar_path(output), std::ios::binary);
   if (!input) return false;
   const std::string existing((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
   return existing == provenance;
}

void write_provenance(const std::filesystem::path& output, std::string_view provenance) {
   std::ofstream file(sidecar_path(output), std::ios::binary | std::ios::trunc);
   if (!file) throw std::runtime_error("unable to write cooked asset provenance: " + output.string());
   file.write(provenance.data(), static_cast<std::streamsize>(provenance.size()));
   if (!file) throw std::runtime_error("unable to write cooked asset provenance: " + output.string());
}

} // namespace phony::tools
