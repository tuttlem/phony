add_executable(phony-phase1-example phase1.cpp)
target_link_libraries(phony-phase1-example PRIVATE phony::phony)

add_executable(phony-layers-example layers.cpp)
target_link_libraries(phony-layers-example PRIVATE phony::phony)
