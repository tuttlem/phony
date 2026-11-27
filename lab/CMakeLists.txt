add_executable(phony-lab src/main.cpp)
target_link_libraries(phony-lab PRIVATE phony::phony)

set(PHONY_LAB_PACKAGE_DIR ${CMAKE_CURRENT_BINARY_DIR}/package/data)
# LeakSanitizer cannot run under the sandboxed process used by CMake custom
# commands. Unit tests retain ASan/UBSan and set the same narrow workaround.
if(PHONY_ENABLE_SANITIZERS)
    set(PHONY_LAB_TOOL_COMMAND ${CMAKE_COMMAND} -E env ASAN_OPTIONS=detect_leaks=0)
else()
    set(PHONY_LAB_TOOL_COMMAND)
endif()
add_custom_target(phony-lab-package ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory ${PHONY_LAB_PACKAGE_DIR}
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_CURRENT_SOURCE_DIR}/assets/data/brick3.ptex
            ${PHONY_LAB_PACKAGE_DIR}/brick3.ptex
    COMMAND ${PHONY_LAB_TOOL_COMMAND} ${CMAKE_COMMAND} -E chdir ${PHONY_LAB_PACKAGE_DIR}
            $<TARGET_FILE:phony-tools> demo-assets triangle.pmesh silence.psnd
    COMMAND ${PHONY_LAB_TOOL_COMMAND} ${CMAKE_COMMAND} -E chdir ${PHONY_LAB_PACKAGE_DIR}
            $<TARGET_FILE:phony-tools> manifest data.pmanifest brick3.ptex triangle.pmesh silence.psnd
    COMMAND ${PHONY_LAB_TOOL_COMMAND} $<TARGET_FILE:phony-tools> validate
            ${PHONY_LAB_PACKAGE_DIR}/data.pmanifest
            ${PHONY_LAB_PACKAGE_DIR}/brick3.ptex
            ${PHONY_LAB_PACKAGE_DIR}/triangle.pmesh
            ${PHONY_LAB_PACKAGE_DIR}/silence.psnd
    COMMENT "Creating cooked-only Phony lab package")

add_custom_command(TARGET phony-lab POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:phony-lab>/data
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/assets/data
            $<TARGET_FILE_DIR:phony-lab>/data
    COMMAND ${PHONY_LAB_TOOL_COMMAND} ${CMAKE_COMMAND} -E chdir $<TARGET_FILE_DIR:phony-lab>/data
            $<TARGET_FILE:phony-tools> demo-assets triangle.pmesh silence.psnd
    COMMAND ${PHONY_LAB_TOOL_COMMAND} ${CMAKE_COMMAND} -E chdir $<TARGET_FILE_DIR:phony-lab>/data
            $<TARGET_FILE:phony-tools> manifest data.pmanifest brick3.ptex triangle.pmesh silence.psnd
    COMMENT "Copying Phony lab assets")
