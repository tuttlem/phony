add_executable(phony-tools src/main.cpp src/tga_import.cpp)
target_link_libraries(phony-tools PRIVATE phony::phony)
