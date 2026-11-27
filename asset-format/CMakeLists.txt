add_library(phony_asset_format
    src/container.cpp
)
add_library(phony::asset_format ALIAS phony_asset_format)

target_include_directories(phony_asset_format
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
target_compile_features(phony_asset_format PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(phony_asset_format PRIVATE /W4 /permissive-)
    if(PHONY_WARNINGS_AS_ERRORS)
        target_compile_options(phony_asset_format PRIVATE /WX)
    endif()
else()
    target_compile_options(phony_asset_format PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    if(PHONY_WARNINGS_AS_ERRORS)
        target_compile_options(phony_asset_format PRIVATE -Werror)
    endif()
endif()
