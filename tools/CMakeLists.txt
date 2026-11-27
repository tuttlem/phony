add_executable(phony-tools src/main.cpp)
target_link_libraries(phony-tools PRIVATE phony::phony)
