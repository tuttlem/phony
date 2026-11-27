#include <phony/phony.hpp>

#include "tga_import.hpp"

#include <algorithm>
#include <exception>
#include <filesystem>
#include <iostream>

int main(int argc, char** argv) {
   if (argc < 4) {
      std::cerr << "usage:\n"
                   "  phony-tools cook <input.gltf|input.glb> <output.pmesh>\n"
                   "  phony-tools cook-tga <input.tga> <output.ptex>\n"
                   "  phony-tools cook-wav <input.wav> <output.psnd>\n"
                   "  phony-tools manifest <output.pmanifest> <asset> [asset ...]\n"
                   "  phony-tools package <output.parchive> <asset> [asset ...]\n";
      return 2;
   }
   try {
      const auto command = std::string_view(argv[1]);
      if (command == "cook") {
         auto mesh = phony::pmesh::from_gltf(argv[2]);
         mesh.save(argv[3]);
         std::cout << "cooked " << mesh.vertices.size() << " vertices and " << mesh.indices.size() << " indices\n";
      } else if (command == "cook-tga") {
         auto texture = phony::tools::import_tga(argv[2]);
         texture.save(argv[3]);
         std::cout << "cooked " << texture.width << 'x' << texture.height << " RGBA texture\n";
      } else if (command == "cook-wav") {
         auto sound = phony::psnd::from_wav(argv[2]);
         sound.save(argv[3]);
         std::cout << "cooked " << sound.wav.size() << " bytes of WAV audio\n";
      } else if (command == "manifest") {
         phony::asset_manifest manifest;
         for (int index = 3; index < argc; ++index) {
            const auto path = std::filesystem::path(argv[index]).generic_string();
            const auto extension = std::filesystem::path(path).extension();
            const auto type = extension == ".ptex" ? phony::asset_type::texture :
                              extension == ".pmesh" ? phony::asset_type::mesh :
                              extension == ".psnd" ? phony::asset_type::sound :
                              throw std::invalid_argument("manifest assets must use .ptex, .pmesh, or .psnd");
            manifest.entries.push_back({path, type});
         }
         std::sort(manifest.entries.begin(), manifest.entries.end(),
                   [](const auto& left, const auto& right) { return left.path < right.path; });
         manifest.save(argv[2]);
         std::cout << "wrote manifest with " << manifest.entries.size() << " assets\n";
      } else if (command == "package") {
         phony::asset_archive archive;
         for (int index = 3; index < argc; ++index) {
            const auto path = std::filesystem::path(argv[index]).generic_string();
            const auto extension = std::filesystem::path(path).extension();
            const auto type = extension == ".ptex" ? phony::asset_type::texture :
                              extension == ".pmesh" ? phony::asset_type::mesh :
                              extension == ".psnd" ? phony::asset_type::sound :
                              throw std::invalid_argument("package assets must use .ptex, .pmesh, or .psnd");
            archive.entries.push_back({{path, type}, phony::read_binary_file(path)});
         }
         std::sort(archive.entries.begin(), archive.entries.end(),
                   [](const auto& left, const auto& right) { return left.asset.path < right.asset.path; });
         archive.save(argv[2]);
         std::cout << "wrote archive with " << archive.entries.size() << " assets\n";
      } else {
         std::cerr << "unknown command: " << command << '\n';
         return 2;
      }
      return 0;
   } catch (const std::exception& error) {
      std::cerr << "phony-tools: " << error.what() << '\n';
      return 1;
   }
}
