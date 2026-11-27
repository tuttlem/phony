#include <phony/phony.hpp>

#include <exception>
#include <iostream>

int main(int argc, char** argv) {
   if (argc != 4 || std::string_view(argv[1]) != "cook") {
      std::cerr << "usage: phony-tools cook <input.gltf|input.glb> <output.pmesh>\n";
      return 2;
   }
   try {
      auto mesh = phony::pmesh::from_gltf(argv[2]);
      mesh.save(argv[3]);
      std::cout << "cooked " << mesh.vertices.size() << " vertices and " << mesh.indices.size() << " indices\n";
      return 0;
   } catch (const std::exception& error) {
      std::cerr << "phony-tools: " << error.what() << '\n';
      return 1;
   }
}
