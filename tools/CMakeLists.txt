add_executable(phony-tools src/main.cpp src/tga_import.cpp src/atlas_bake.cpp src/font_bake.cpp src/provenance.cpp)
target_link_libraries(phony-tools PRIVATE phony::phony)

if(BUILD_TESTING)
    set(PHONY_TOOLS_COOKED_TEX ${CMAKE_CURRENT_BINARY_DIR}/brick3-test.ptex)
    add_test(NAME phony.tools.cook_tga
        COMMAND phony-tools cook-tga ${CMAKE_SOURCE_DIR}/lab/assets/data/brick3.tga ${PHONY_TOOLS_COOKED_TEX})
    add_test(NAME phony.tools.validate_cooked_tga
        COMMAND phony-tools validate ${PHONY_TOOLS_COOKED_TEX})
    add_test(NAME phony.tools.validate_ptex
        COMMAND phony-tools validate ${CMAKE_SOURCE_DIR}/lab/assets/data/brick3.ptex)
    add_test(NAME phony.tools.validate_tmj
        COMMAND phony-tools tiled-validate ${CMAKE_SOURCE_DIR}/tests/fixtures/minimal.tmj)
    set(PHONY_PROCEDURAL_PREVIEW ${CMAKE_CURRENT_BINARY_DIR}/procedural-preview.tga)
    add_test(NAME phony.tools.procedural_preview
        COMMAND phony-tools procedural-preview 42 ${PHONY_PROCEDURAL_PREVIEW})
    set(PHONY_PROCEDURAL_TERRAIN ${CMAKE_CURRENT_BINARY_DIR}/procedural-terrain.obj)
    add_test(NAME phony.tools.procedural_terrain
        COMMAND phony-tools procedural-terrain 42 ${PHONY_PROCEDURAL_TERRAIN})
    set_tests_properties(phony.tools.cook_tga phony.tools.validate_cooked_tga phony.tools.validate_ptex PROPERTIES
        LABELS "tools;phase3")
    set_tests_properties(phony.tools.validate_cooked_tga PROPERTIES DEPENDS phony.tools.cook_tga)
    if(PHONY_ENABLE_SANITIZERS)
        set_tests_properties(phony.tools.cook_tga phony.tools.validate_cooked_tga phony.tools.validate_ptex phony.tools.validate_tmj PROPERTIES
            ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0")
    endif()
endif()
