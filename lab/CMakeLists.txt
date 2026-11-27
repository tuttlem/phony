add_executable(phony-lab src/main.cpp)
target_link_libraries(phony-lab PRIVATE phony::phony)

add_custom_command(TARGET phony-lab POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/assets/data
            $<TARGET_FILE_DIR:phony-lab>/data
    COMMENT "Copying Phony lab assets")
