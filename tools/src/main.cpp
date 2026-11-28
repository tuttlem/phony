#include <phony/phony.hpp>
#include <phony/asset_format/container.hpp>

#include "tga_import.hpp"
#include "atlas_bake.hpp"
#include "font_bake.hpp"
#include "provenance.hpp"

#include <algorithm>
#include <exception>
#include <filesystem>
#include <iostream>
#include <fstream>

namespace {

std::string_view asset_kind(const std::filesystem::path& path) {
   const auto extension = path.extension();
   if (extension == ".ptex") return "PTEX";
   if (extension == ".pmesh") return "PMESH";
   if (extension == ".psnd") return "PSND";
   if (extension == ".pskel") return "PSKEL";
   if (extension == ".panim") return "PANIM";
   if (extension == ".pmanifest") return "manifest";
   if (extension == ".parchive") return "archive";
   throw std::invalid_argument("unsupported cooked asset extension: " + extension.string());
}

void validate_asset(const std::filesystem::path& path) {
   const auto kind = asset_kind(path);
   if (kind == "PTEX") {
      static_cast<void>(phony::ptex::load(path));
   } else if (kind == "PMESH") {
      static_cast<void>(phony::pmesh::load(path));
   } else if (kind == "PSND") {
      static_cast<void>(phony::psnd::load(path));
   } else if (kind == "PSKEL") {
      static_cast<void>(phony::pskel::load(phony::read_binary_file(path)));
   } else if (kind == "PANIM") {
      static_cast<void>(phony::panim::load(phony::read_binary_file(path)));
   } else if (kind == "manifest") {
      static_cast<void>(phony::asset_manifest::load(path));
   } else {
      static_cast<void>(phony::asset_archive::load(path));
   }
}

void inspect_asset(const std::filesystem::path& path) {
   const auto encoded = phony::asset_format::read_container(path);
   const auto kind = asset_kind(path);
   validate_asset(path);
   std::cout << path.generic_string() << ": " << kind << " v" << encoded.version
             << ", " << encoded.payload.size() << " payload bytes";
   if (kind == "PTEX") {
      const auto texture = phony::ptex::load(path);
      std::cout << ", " << texture.width << 'x' << texture.height << " RGBA8";
   } else if (kind == "PMESH") {
      const auto mesh = phony::pmesh::load(path);
      std::cout << ", " << mesh.vertices.size() << " vertices, " << mesh.indices.size() << " indices";
   } else if (kind == "PSND") {
      std::cout << ", " << phony::psnd::load(path).wav.size() << " WAV bytes";
   } else if (kind == "PSKEL") {
      std::cout << ", " << phony::pskel::load(phony::read_binary_file(path)).joints.size() << " joints";
   } else if (kind == "PANIM") {
      std::cout << ", " << phony::panim::load(phony::read_binary_file(path)).clips.size() << " clips";
   } else if (kind == "manifest") {
      std::cout << ", " << phony::asset_manifest::load(path).entries.size() << " entries";
   } else {
      std::cout << ", " << phony::asset_archive::load(path).entries.size() << " entries";
   }
   std::cout << '\n';
}

void view_asset(const std::filesystem::path& path) {
   inspect_asset(path);
   if (asset_kind(path) != "PTEX") return;
   const auto texture = phony::ptex::load(path);
   constexpr std::uint32_t columns = 32;
   constexpr std::uint32_t rows = 16;
   std::cout << "terminal preview (sRGB values):\n";
   for (std::uint32_t row = 0; row < rows; ++row) {
      const auto y = std::min(texture.height - 1U, row * texture.height / rows);
      for (std::uint32_t column = 0; column < columns; ++column) {
         const auto x = std::min(texture.width - 1U, column * texture.width / columns);
         const auto offset = (static_cast<std::size_t>(y) * texture.width + x) * 4U;
         const auto red = std::to_integer<unsigned int>(texture.pixels[offset]);
         const auto green = std::to_integer<unsigned int>(texture.pixels[offset + 1U]);
         const auto blue = std::to_integer<unsigned int>(texture.pixels[offset + 2U]);
         std::cout << "\x1b[48;2;" << red << ';' << green << ';' << blue << "m  ";
      }
      std::cout << "\x1b[0m\n";
   }
}

void validate_tiled(const std::filesystem::path& path) {
   std::ifstream input(path);
   if (!input) throw std::runtime_error("unable to open Tiled JSON: " + path.string());
   const std::string source((std::istreambuf_iterator<char>(input)), {});
   if (source.size() > 64U * 1024U * 1024U) throw std::runtime_error("Tiled JSON exceeds 64 MiB limit");
   const auto extension = path.extension();
   if (extension == ".tmj") {
      if (source.find("\"orientation\":\"orthogonal\"") == std::string::npos || source.find("\"layers\"") == std::string::npos)
         throw std::runtime_error("TMJ must be an orthogonal finite map with layers");
   } else if (extension == ".tsj") {
      if (source.find("\"tilewidth\"") == std::string::npos || source.find("\"tileheight\"") == std::string::npos)
         throw std::runtime_error("TSJ is missing tile dimensions");
   } else throw std::invalid_argument("Tiled input must use .tmj or .tsj");
}

void write_procedural_tga(const std::filesystem::path& path, const phony::image& image) {
   std::ofstream output(path, std::ios::binary); if (!output) throw std::runtime_error("unable to write preview: " + path.string());
   const std::array<unsigned char, 18> header{{0,0,2,0,0,0,0,0,0,0,0,0,static_cast<unsigned char>(image.width()&255U),static_cast<unsigned char>(image.width()>>8U),static_cast<unsigned char>(image.height()&255U),static_cast<unsigned char>(image.height()>>8U),32,0x20}};
   output.write(reinterpret_cast<const char*>(header.data()), static_cast<std::streamsize>(header.size()));
   for(std::uint32_t y=0;y<image.height();++y)for(std::uint32_t x=0;x<image.width();++x){const auto p=image.pixel(x,y);const auto byte=[](float v){return static_cast<unsigned char>(std::clamp(v,0.0F,1.0F)*255.0F+0.5F);};const std::array<unsigned char,4> bgra{{byte(p.b),byte(p.g),byte(p.r),byte(p.a)}};output.write(reinterpret_cast<const char*>(bgra.data()),4);}
}

template <typename Convert> void cook_if_changed(std::string_view operation, const std::filesystem::path& output,
                                                 std::vector<std::filesystem::path> dependencies, Convert&& convert) {
   const auto provenance = phony::tools::make_provenance(operation, "", dependencies);
   if (phony::tools::is_up_to_date(output, provenance)) {
      std::cout << "up-to-date " << output.generic_string() << '\n';
      return;
   }
   convert();
   phony::tools::write_provenance(output, provenance);
}

} // namespace

int main(int argc, char** argv) {
   if (argc < 2) {
      std::cerr << "usage:\n"
                   "  phony-tools cook <input.gltf|input.glb> <output.pmesh>\n"
                   "  phony-tools cook-tga <input.tga> <output.ptex>\n"
                   "  phony-tools atlas <output.ptex> <output.json> <input.tga> [input.tga ...]\n"
                   "  phony-tools font-atlas <font.ttf> <point-size> <output.ptex> <output.json>\n"
                   "  phony-tools cook-wav <input.wav> <output.psnd>\n"
                   "  phony-tools manifest <output.pmanifest> <asset> [asset ...]\n"
                   "  phony-tools package <output.parchive> <asset> [asset ...]\n"
                   "  phony-tools validate <asset> [asset ...]\n"
                   "  phony-tools inspect <asset> [asset ...]\n"
                   "  phony-tools view <asset> [asset ...]\n"
                   "  phony-tools procedural-preview <seed> <output.tga>\n"
                   "  phony-tools procedural-terrain <seed> <output.obj>\n"
                   "  phony-tools tiled-validate <map.tmj|tileset.tsj> [file ...]\n";
      return 2;
   }
   try {
      const auto command = std::string_view(argv[1]);
      if (command == "cook") {
         if (argc != 4) throw std::invalid_argument("cook requires an input and output path");
         const std::filesystem::path source = argv[2], output = argv[3];
         cook_if_changed("gltf-to-pmesh", output, phony::tools::gltf_dependencies(source), [&] {
            auto mesh = phony::pmesh::from_gltf(source);
            mesh.save(output);
            std::cout << "cooked " << mesh.vertices.size() << " vertices and " << mesh.indices.size() << " indices\n";
         });
      } else if (command == "cook-tga") {
         if (argc != 4) throw std::invalid_argument("cook-tga requires an input and output path");
         const std::filesystem::path source = argv[2], output = argv[3];
         cook_if_changed("tga-to-ptex", output, {source}, [&] {
            auto texture = phony::tools::import_tga(source);
            texture.save(output);
            std::cout << "cooked " << texture.width << 'x' << texture.height << " RGBA texture\n";
         });
      } else if (command == "atlas") {
         if (argc < 5) throw std::invalid_argument("atlas requires PTEX output, JSON output, and at least one TGA input");
         std::vector<std::filesystem::path> inputs;
         for (int index = 4; index < argc; ++index) inputs.emplace_back(argv[index]);
         phony::tools::bake_atlas(argv[2], argv[3], inputs);
         std::cout << "baked atlas with " << inputs.size() << " sprites\n";
      } else if (command == "font-atlas") {
         if (argc != 6) throw std::invalid_argument("font-atlas requires font, point size, PTEX output, and JSON output");
         const auto size = std::stoi(argv[3]);
         phony::tools::bake_ascii_font(argv[2], size, argv[4], argv[5]);
         std::cout << "baked ASCII font atlas\n";
      } else if (command == "demo-assets") {
         if (argc != 4) throw std::invalid_argument("demo-assets requires PMESH and PSND output paths");
         phony::pmesh mesh;
         mesh.vertices = {{{-1.0F, -1.0F, 0.0F}, {0.0F, 0.0F, 1.0F}, {0.0F, 0.0F}},
                          {{1.0F, -1.0F, 0.0F}, {0.0F, 0.0F, 1.0F}, {1.0F, 0.0F}},
                          {{0.0F, 1.0F, 0.0F}, {0.0F, 0.0F, 1.0F}, {0.5F, 1.0F}}};
         mesh.indices = {0, 1, 2}; mesh.bounds = {{-1.0F, -1.0F, 0.0F}, {1.0F, 1.0F, 0.0F}};
         mesh.save(argv[2]);
         phony::psnd sound;
         // A one-sample, unsigned-8-bit PCM WAV. It is silent and complete,
         // so SDL_mixer exercises the same decoder path as a shipped PSND.
         sound.wav = {std::byte{'R'}, std::byte{'I'}, std::byte{'F'}, std::byte{'F'}, std::byte{38}, std::byte{0}, std::byte{0}, std::byte{0},
                      std::byte{'W'}, std::byte{'A'}, std::byte{'V'}, std::byte{'E'}, std::byte{'f'}, std::byte{'m'}, std::byte{'t'}, std::byte{' '},
                      std::byte{16}, std::byte{0}, std::byte{0}, std::byte{0}, std::byte{1}, std::byte{0}, std::byte{1}, std::byte{0},
                      std::byte{0x40}, std::byte{0x1F}, std::byte{0}, std::byte{0}, std::byte{0x40}, std::byte{0x1F}, std::byte{0}, std::byte{0},
                      std::byte{1}, std::byte{0}, std::byte{8}, std::byte{0}, std::byte{'d'}, std::byte{'a'}, std::byte{'t'}, std::byte{'a'},
                      std::byte{1}, std::byte{0}, std::byte{0}, std::byte{0}, std::byte{0x80}, std::byte{0}};
         sound.save(argv[3]);
         std::cout << "wrote demo PMESH and PSND assets\n";
      } else if (command == "cook-wav") {
         if (argc != 4) throw std::invalid_argument("cook-wav requires an input and output path");
         const std::filesystem::path source = argv[2], output = argv[3];
         cook_if_changed("wav-to-psnd", output, {source}, [&] {
            auto sound = phony::psnd::from_wav(source);
            sound.save(output);
            std::cout << "cooked " << sound.wav.size() << " bytes of WAV audio\n";
         });
      } else if (command == "manifest") {
         if (argc < 4) throw std::invalid_argument("manifest requires an output path and at least one asset");
         phony::asset_manifest manifest;
         for (int index = 3; index < argc; ++index) {
            const auto path = std::filesystem::path(argv[index]).generic_string();
            const auto extension = std::filesystem::path(path).extension();
            const auto type = extension == ".ptex" ? phony::asset_type::texture :
                              extension == ".pmesh" ? phony::asset_type::mesh :
                              extension == ".psnd" ? phony::asset_type::sound :
                              extension == ".pskel" ? phony::asset_type::skeleton :
                              extension == ".panim" ? phony::asset_type::animation :
                              throw std::invalid_argument("manifest assets must use a cooked native extension");
            manifest.entries.push_back({path, type});
         }
         std::sort(manifest.entries.begin(), manifest.entries.end(),
                   [](const auto& left, const auto& right) { return left.path < right.path; });
         manifest.save(argv[2]);
         std::cout << "wrote manifest with " << manifest.entries.size() << " assets\n";
      } else if (command == "package") {
         if (argc < 4) throw std::invalid_argument("package requires an output path and at least one asset");
         phony::asset_archive archive;
         for (int index = 3; index < argc; ++index) {
            const auto path = std::filesystem::path(argv[index]).generic_string();
            const auto extension = std::filesystem::path(path).extension();
            const auto type = extension == ".ptex" ? phony::asset_type::texture :
                              extension == ".pmesh" ? phony::asset_type::mesh :
                              extension == ".psnd" ? phony::asset_type::sound :
                              extension == ".pskel" ? phony::asset_type::skeleton :
                              extension == ".panim" ? phony::asset_type::animation :
                              throw std::invalid_argument("package assets must use a cooked native extension");
            archive.entries.push_back({{path, type}, phony::read_binary_file(path)});
         }
         std::sort(archive.entries.begin(), archive.entries.end(),
                   [](const auto& left, const auto& right) { return left.asset.path < right.asset.path; });
         archive.save(argv[2]);
         std::cout << "wrote archive with " << archive.entries.size() << " assets\n";
      } else if (command == "validate") {
         if (argc < 3) throw std::invalid_argument("validate requires at least one asset");
         for (int index = 2; index < argc; ++index) {
            validate_asset(argv[index]);
            std::cout << argv[index] << ": valid\n";
         }
      } else if (command == "inspect") {
         if (argc < 3) throw std::invalid_argument("inspect requires at least one asset");
         for (int index = 2; index < argc; ++index) inspect_asset(argv[index]);
      } else if (command == "view") {
         if (argc < 3) throw std::invalid_argument("view requires at least one asset");
         for (int index = 2; index < argc; ++index) view_asset(argv[index]);
      } else if (command == "tiled-validate") {
         if (argc < 3) throw std::invalid_argument("tiled-validate requires at least one TMJ or TSJ file");
         for (int index = 2; index < argc; ++index) { validate_tiled(argv[index]); std::cout << argv[index] << ": valid Tiled JSON\n"; }
      } else if (command == "procedural-preview") {
         if (argc != 4) throw std::invalid_argument("procedural-preview requires seed and TGA output path");
         const auto seed = static_cast<std::uint32_t>(std::stoul(argv[2])); phony::seeded_noise noise(seed); phony::image map(256,256,phony::image_format::r8);
         for(std::uint32_t y=0;y<map.height();++y)for(std::uint32_t x=0;x<map.width();++x){const auto value=.5F+.5F*phony::domain_warp(noise,static_cast<float>(x)/48.0F,static_cast<float>(y)/48.0F);map.set_pixel(x,y,{value,value,value,1});}
         write_procedural_tga(argv[3],phony::colour_ramp(map,{0.02F,0.08F,0.2F,1},{0.9F,0.85F,0.35F,1})); std::cout << "wrote deterministic 256x256 procedural preview\n";
      } else if (command == "procedural-terrain") {
         if (argc != 4) throw std::invalid_argument("procedural-terrain requires seed and OBJ output path");
         phony::seeded_noise noise(static_cast<std::uint32_t>(std::stoul(argv[2])));
         const auto terrain = phony::make_terrain_mesh(64,64,1.0F,[&noise](glm::vec2 p){return 6.0F*noise.fbm(p.x/28.0F,p.y/28.0F,5);});
         std::ofstream output(argv[3]); if(!output)throw std::runtime_error("unable to write terrain: "+std::string(argv[3]));
         for(const auto& v:terrain.vertices)output<<"v "<<v.position.x<<' '<<v.position.y<<' '<<v.position.z<<"\n";
         for(std::size_t i=0;i<terrain.indices.size();i+=3)output<<"f "<<terrain.indices[i]+1<<' '<<terrain.indices[i+1]+1<<' '<<terrain.indices[i+2]+1<<"\n";
         std::cout<<"wrote deterministic terrain with "<<terrain.vertices.size()<<" vertices\n";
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
