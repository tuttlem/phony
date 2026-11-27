cmake_minimum_required(VERSION 3.25)

project(phony VERSION 0.1.0 LANGUAGES C CXX)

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
        lib/src/fwk/estate.cpp
        lib/src/fwk/game.cpp
        lib/src/fwk/game_app.cpp
        lib/src/fwk/frame_clock.cpp
        lib/src/fwk/state_stack.cpp
        lib/src/fwk/input.cpp
        lib/src/fwk/log.cpp
        lib/src/fwk/resources.cpp
        lib/src/fwk/screenshot.cpp
        lib/src/fwk/settings.cpp
        lib/src/fwk/diagnostics.cpp
        lib/src/fwk/assets.cpp
        lib/src/fwk/asset_manifest.cpp
        lib/src/fwk/asset_registry.cpp
        lib/src/fwk/gpu_asset_cache.cpp
        lib/src/fwk/gl_api.cpp
        lib/src/fwk/renderer.cpp
        lib/src/fwk/gpu_resources.cpp
        lib/src/fwk/sprite_batch.cpp
        lib/src/fwk/font_atlas.cpp
        lib/src/fwk/shader_source.cpp
        lib/src/fwk/material.cpp
        lib/src/fwk/shader_asset.cpp
        lib/src/fwk/virtual_canvas.cpp
        lib/src/fwk/sprite_region.cpp
        lib/src/fwk/scene_3d.cpp
        lib/src/fwk/ui.cpp
        lib/src/fwk/pmesh.cpp
        lib/src/fwk/ptex.cpp
        lib/src/fwk/psnd.cpp
        lib/src/fwk/pskel.cpp
        lib/src/fwk/panim.cpp
        lib/src/fwk/gstatea.cpp
        lib/src/fwk/scene.cpp
        lib/src/fwk/smgr.cpp
        lib/src/fwk/tmgr.cpp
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
