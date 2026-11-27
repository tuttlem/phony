add_executable(phony-asset-container-fuzz asset_container_fuzz.cpp)
target_link_libraries(phony-asset-container-fuzz PRIVATE phony::asset_format)
target_compile_options(phony-asset-container-fuzz PRIVATE -fsanitize=fuzzer,address,undefined)
target_link_options(phony-asset-container-fuzz PRIVATE -fsanitize=fuzzer,address,undefined)
