#pragma once

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

#include <phony/fwk/scene_3d.hpp>

namespace phony {

struct pmesh_node { std::string name; int parent{-1}; glm::mat4 transform{1.0F}; };
struct pmesh {
   std::vector<mesh_vertex> vertices;
   std::vector<std::uint32_t> indices;
   aabb bounds{};
   std::vector<std::string> materials;
   std::vector<pmesh_node> nodes;
   std::vector<std::string> skeletons;
   std::vector<std::string> animations;
   void save(const std::filesystem::path& path) const;
   [[nodiscard]] static pmesh load(const std::filesystem::path& path);
   [[nodiscard]] static pmesh load(std::span<const std::byte> bytes);
   [[nodiscard]] static pmesh from_gltf(const std::filesystem::path& path);
};

} // namespace phony
