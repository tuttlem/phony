cmake_minimum_required(VERSION 3.25)

project(phony VERSION 0.1.0 LANGUAGES C CXX)

find_program(PHONY_CLANG_FORMAT clang-format)
if(PHONY_CLANG_FORMAT)
    file(GLOB_RECURSE PHONY_FORMAT_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/lib/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/lib/*.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/tools/*.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/lab/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/examples/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp")
    add_custom_target(format
        COMMAND ${PHONY_CLANG_FORMAT} -i ${PHONY_FORMAT_SOURCES}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Formatting Phony C++ sources")
endif()

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 13)
    message(FATAL_ERROR "Phony requires GCC 13 or newer")
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 16)
    message(FATAL_ERROR "Phony requires Clang 16 or newer")
elseif(MSVC AND MSVC_VERSION LESS 1936)
    message(FATAL_ERROR "Phony requires MSVC 19.36 or newer")
endif()

option(PHONY_BUILD_LAB "Build the interactive Phony diagnostic lab" ON)
option(PHONY_BUILD_EXAMPLES "Build focused Phony examples" ON)
option(PHONY_BUILD_TESTS "Build Phony tests" ON)
option(PHONY_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(PHONY_BUILD_FUZZERS "Build libFuzzer targets (Clang only)" OFF)
option(PHONY_WARNINGS_AS_ERRORS "Treat Phony warnings as errors" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

find_package(SDL2 CONFIG REQUIRED)
find_package(SDL2_mixer CONFIG REQUIRED)
find_package(SDL2_ttf CONFIG REQUIRED)
find_package(Lua REQUIRED)
find_package(OpenGL REQUIRED)
find_package(glm CONFIG REQUIRED)

add_library(phony_glu INTERFACE)
if(APPLE)
    target_link_libraries(phony_glu INTERFACE OpenGL::GL)
elseif(WIN32)
    # GLU headers are supplied by the Windows SDK's compiler environment, not
    # a separately discoverable package include directory.
    target_link_libraries(phony_glu INTERFACE glu32)
else()
    find_path(PHONY_GLU_INCLUDE_DIR NAMES GL/glu.h REQUIRED)
    find_library(PHONY_GLU_LIBRARY NAMES GLU glu32 REQUIRED)
    target_include_directories(phony_glu SYSTEM INTERFACE "${PHONY_GLU_INCLUDE_DIR}")
    target_link_libraries(phony_glu INTERFACE "${PHONY_GLU_LIBRARY}")
endif()

add_library(phony_lua INTERFACE)
target_include_directories(phony_lua SYSTEM INTERFACE "${LUA_INCLUDE_DIR}")
target_link_libraries(phony_lua INTERFACE "${LUA_LIBRARIES}")

add_subdirectory(asset-format)

add_library(phony)
add_library(phony::phony ALIAS phony)

# cgltf is a maintained, vendored third-party GLB/glTF parser. Keep its
# implementation isolated from Phony's own strict-warning policy.
add_library(phony_cgltf STATIC third_party/cgltf/cgltf.cpp)
target_include_directories(phony_cgltf SYSTEM PUBLIC third_party/cgltf)
add_library(phony_glad STATIC third_party/glad/src/gl.c)
target_include_directories(phony_glad SYSTEM PUBLIC third_party/glad/include)

target_sources(phony
    PRIVATE
        lib/src/legacy/estate.cpp
        lib/src/legacy/game.cpp
        lib/src/app/game_app.cpp
        lib/src/app/frame_clock.cpp
        lib/src/app/state_stack.cpp
        lib/src/app/input.cpp
        lib/src/app/log.cpp
        lib/src/assets/resources.cpp
        lib/src/graphics/screenshot.cpp
        lib/src/app/settings.cpp
        lib/src/app/diagnostics.cpp
        lib/src/assets/assets.cpp
        lib/src/assets/asset_manifest.cpp
        lib/src/assets/asset_registry.cpp
        lib/src/assets/gpu_asset_cache.cpp
        lib/src/graphics/gl_api.cpp
        lib/src/graphics/renderer.cpp
        lib/src/graphics/gpu_resources.cpp
        lib/src/graphics/sprite_batch.cpp
        lib/src/ui/font_atlas.cpp
        lib/src/graphics/shader_source.cpp
        lib/src/graphics/material.cpp
        lib/src/graphics/shader_asset.cpp
        lib/src/ui/virtual_canvas.cpp
        lib/src/ui/sprite_region.cpp
        lib/src/ui/controls.cpp
        lib/src/ui/input_adapter.cpp
        lib/src/scene/scene_3d.cpp
        lib/src/ui/ui.cpp
        lib/src/assets/pmesh.cpp
        lib/src/assets/ptex.cpp
        lib/src/assets/psnd.cpp
        lib/src/assets/pskel.cpp
        lib/src/assets/panim.cpp
        lib/src/assets/pfont.cpp
        lib/src/legacy/gstatea.cpp
        lib/src/legacy/scene.cpp
        lib/src/legacy/smgr.cpp
        lib/src/legacy/tmgr.cpp
        lib/src/util/camera.cpp
        lib/src/util/light.cpp
        lib/src/util/lscape.cpp
        lib/src/util/luaconf.cpp
        lib/src/util/perlin.cpp
        lib/src/util/prim.cpp
        lib/src/util/rgba.cpp
        lib/src/util/strutil.cpp
        lib/src/util/text.cpp
)

target_include_directories(phony
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/lib/include>
        $<INSTALL_INTERFACE:include>
)

# Phony owns SDL initialisation, so Windows executables use the normal C++
# entry point rather than SDL's SDL_main shim.
target_compile_definitions(phony PUBLIC SDL_MAIN_HANDLED)

target_link_libraries(phony
    PUBLIC
        SDL2::SDL2
        SDL2_mixer::SDL2_mixer
        SDL2_ttf::SDL2_ttf
        phony_lua
        OpenGL::GL
        phony_glu
        glm::glm
        phony::asset_format
        phony_cgltf
        phony_glad
)

target_compile_features(phony PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(phony PRIVATE /W4 /permissive-)
    if(PHONY_WARNINGS_AS_ERRORS)
        target_compile_options(phony PRIVATE /WX)
    endif()
else()
    target_compile_options(phony PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    if(APPLE)
        # The current fixed-function renderer necessarily uses APIs deprecated
        # by the macOS SDK. Keep strict warnings meaningful for Phony code.
        target_compile_options(phony PRIVATE -Wno-deprecated-declarations)
    endif()
    if(PHONY_WARNINGS_AS_ERRORS)
        target_compile_options(phony PRIVATE -Werror)
    endif()
endif()

if(PHONY_ENABLE_SANITIZERS AND NOT MSVC)
    target_compile_options(phony PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(phony PUBLIC -fsanitize=address,undefined)
endif()

if(PHONY_BUILD_LAB)
    add_subdirectory(lab)
endif()

if(PHONY_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

add_subdirectory(tools)
if(PHONY_BUILD_LAB)
    add_dependencies(phony-lab phony-tools)
    add_dependencies(phony-lab-package phony-tools)
endif()

if(PHONY_BUILD_TESTS AND BUILD_TESTING)
    add_subdirectory(tests)
endif()

if(PHONY_BUILD_FUZZERS)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(FATAL_ERROR "PHONY_BUILD_FUZZERS requires Clang/libFuzzer")
    endif()
    add_subdirectory(tests/fuzz)
endif()
