#include <phony/fwk/pmesh.hpp>
#include <phony/fwk/resources.hpp>
#include <phony/asset_format/container.hpp>

#include <stdexcept>
#include <limits>

#include <cgltf.h>
#include <glm/gtc/type_ptr.hpp>

namespace phony { namespace {
constexpr auto pmesh_magic = asset_format::make_magic('P', 'M', 'E', 'S');
constexpr std::uint16_t pmesh_version = 1;
constexpr std::uint32_t maximum_records = 16U * 1024U * 1024U;

void write_count(asset_format::writer& output, std::size_t count) {
   if (count > maximum_records) throw std::length_error("PMESH contains too many records");
   output.write_u32(static_cast<std::uint32_t>(count));
}

std::uint32_t read_count(asset_format::reader& input, std::size_t minimum_record_size) {
   const auto count = input.read_u32();
   if (count > maximum_records || count > input.remaining() / minimum_record_size) {
      throw std::runtime_error("invalid PMESH record count");
   }
   return count;
}

void write_vec2(asset_format::writer& output, const glm::vec2& value) { output.write_f32(value.x); output.write_f32(value.y); }
void write_vec3(asset_format::writer& output, const glm::vec3& value) { output.write_f32(value.x); output.write_f32(value.y); output.write_f32(value.z); }
glm::vec2 read_vec2(asset_format::reader& input) { return {input.read_f32(), input.read_f32()}; }
glm::vec3 read_vec3(asset_format::reader& input) { return {input.read_f32(), input.read_f32(), input.read_f32()}; }

void write_strings(asset_format::writer& output, const std::vector<std::string>& values) {
   write_count(output, values.size());
   for (const auto& value : values) output.write_string(value);
}

std::vector<std::string> read_strings(asset_format::reader& input) {
   const auto count = read_count(input, sizeof(std::uint32_t));
   std::vector<std::string> values;
   values.reserve(count);
   for (std::uint32_t index = 0; index < count; ++index) values.push_back(input.read_string());
   return values;
}
} 
void pmesh::save(const std::filesystem::path& path) const {
   asset_format::writer output;
   write_count(output, vertices.size());
   for (const auto& vertex : vertices) {
      write_vec3(output, vertex.position);
      write_vec3(output, vertex.normal);
      write_vec2(output, vertex.uv);
   }
   write_count(output, indices.size());
   for (const auto index : indices) output.write_u32(index);
   write_vec3(output, bounds.minimum);
   write_vec3(output, bounds.maximum);
   write_strings(output, materials);
   write_count(output, nodes.size());
   for (const auto& node : nodes) {
      output.write_string(node.name);
      output.write_i32(node.parent);
      for (unsigned int column = 0; column < 4; ++column) {
         for (unsigned int row = 0; row < 4; ++row) output.write_f32(node.transform[column][row]);
      }
   }
   write_strings(output, skeletons);
   write_strings(output, animations);
   asset_format::write_container(path, pmesh_magic, pmesh_version, output.bytes());
}

pmesh pmesh::load(const std::filesystem::path& path) {
   return load(read_binary_file(path));
}
pmesh pmesh::load(std::span<const std::byte> bytes) {
   const auto encoded = asset_format::read_container(bytes);
   asset_format::require_type(encoded, pmesh_magic, pmesh_version);
   asset_format::reader input(encoded.payload);
   pmesh result;
   const auto vertex_count = read_count(input, 8U * sizeof(float));
   result.vertices.reserve(vertex_count);
   for (std::uint32_t index = 0; index < vertex_count; ++index) {
      result.vertices.push_back({read_vec3(input), read_vec3(input), read_vec2(input)});
   }
   const auto index_count = read_count(input, sizeof(std::uint32_t));
   result.indices.reserve(index_count);
   for (std::uint32_t index = 0; index < index_count; ++index) result.indices.push_back(input.read_u32());
   result.bounds = {read_vec3(input), read_vec3(input)};
   result.materials = read_strings(input);
   const auto node_count = read_count(input, sizeof(std::uint32_t) + sizeof(std::int32_t) + 16U * sizeof(float));
   result.nodes.reserve(node_count);
   for (std::uint32_t index = 0; index < node_count; ++index) {
      pmesh_node node;
      node.name = input.read_string();
      node.parent = input.read_i32();
      for (unsigned int column = 0; column < 4; ++column) {
         for (unsigned int row = 0; row < 4; ++row) node.transform[column][row] = input.read_f32();
      }
      if (node.parent < -1 || node.parent >= static_cast<int>(node_count)) throw std::runtime_error("invalid PMESH node parent");
      result.nodes.push_back(std::move(node));
   }
   result.skeletons = read_strings(input);
   result.animations = read_strings(input);
   input.require_finished();
   return result;
}
pmesh pmesh::from_gltf(const std::filesystem::path& path){cgltf_options options{};cgltf_data* data=nullptr;if(cgltf_parse_file(&options,path.string().c_str(),&data)!=cgltf_result_success)throw std::runtime_error("unable to parse glTF");const auto cleanup=std::unique_ptr<cgltf_data,void(*)(cgltf_data*)>(data,cgltf_free);if(cgltf_load_buffers(&options,data,path.string().c_str())!=cgltf_result_success||cgltf_validate(data)!=cgltf_result_success)throw std::runtime_error("invalid glTF buffers");if(data->meshes_count==0||data->meshes[0].primitives_count==0)throw std::runtime_error("glTF has no mesh primitive");const auto& primitive=data->meshes[0].primitives[0];if(primitive.type!=cgltf_primitive_type_triangles)throw std::runtime_error("only triangle glTF primitives are supported");const cgltf_accessor *positions=nullptr,*normals=nullptr,*uvs=nullptr;for(cgltf_size i=0;i<primitive.attributes_count;++i){const auto& a=primitive.attributes[i];if(a.type==cgltf_attribute_type_position)positions=a.data;else if(a.type==cgltf_attribute_type_normal)normals=a.data;else if(a.type==cgltf_attribute_type_texcoord)uvs=a.data;}if(!positions)throw std::runtime_error("glTF primitive has no positions");pmesh result;result.vertices.resize(positions->count);result.bounds.minimum=glm::vec3(std::numeric_limits<float>::max());result.bounds.maximum=glm::vec3(-std::numeric_limits<float>::max());for(cgltf_size i=0;i<positions->count;++i){float p[3]{},n[3]{0,1,0},uv[2]{};cgltf_accessor_read_float(positions,i,p,3);if(normals)cgltf_accessor_read_float(normals,i,n,3);if(uvs)cgltf_accessor_read_float(uvs,i,uv,2);result.vertices[i]={{p[0],p[1],p[2]},glm::normalize(glm::vec3(n[0],n[1],n[2])),{uv[0],uv[1]}};result.bounds.minimum=glm::min(result.bounds.minimum,glm::vec3(p[0],p[1],p[2]));result.bounds.maximum=glm::max(result.bounds.maximum,glm::vec3(p[0],p[1],p[2]));}const auto count=primitive.indices?primitive.indices->count:positions->count;result.indices.resize(count);for(cgltf_size i=0;i<count;++i)result.indices[i]=primitive.indices?static_cast<std::uint32_t>(cgltf_accessor_read_index(primitive.indices,i)):static_cast<std::uint32_t>(i);for(cgltf_size i=0;i<data->materials_count;++i)result.materials.emplace_back(data->materials[i].name?data->materials[i].name:"");for(cgltf_size i=0;i<data->nodes_count;++i){float matrix[16]{};cgltf_node_transform_local(&data->nodes[i],matrix);const auto* parent=data->nodes[i].parent;result.nodes.push_back({data->nodes[i].name?data->nodes[i].name:"",parent?static_cast<int>(parent-data->nodes):-1,glm::make_mat4(matrix)});}for(cgltf_size i=0;i<data->skins_count;++i)result.skeletons.emplace_back(data->skins[i].name?data->skins[i].name:"");for(cgltf_size i=0;i<data->animations_count;++i)result.animations.emplace_back(data->animations[i].name?data->animations[i].name:"");return result;}
} // namespace phony
