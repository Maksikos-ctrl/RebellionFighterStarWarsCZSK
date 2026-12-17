cmake_minimum_required(VERSION 3.16)
project(RebellionFighter C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

file(GLOB SOURCES CONFIGURE_DEPENDS src/*.c)
add_executable(rebellion-fighter ${SOURCES})

if(MSVC)
    target_compile_options(rebellion-fighter PRIVATE /W3)
else()
    target_compile_options(rebellion-fighter PRIVATE -Wall -Wextra)
    target_link_libraries(rebellion-fighter PRIVATE m)
endif()

# Prefer CMake packages (vcpkg, official SDL builds), fall back to pkg-config (Linux).
find_package(SDL2 CONFIG QUIET)
find_package(SDL2_image CONFIG QUIET)
find_package(SDL2_ttf CONFIG QUIET)
find_package(SDL2_mixer CONFIG QUIET)

if(TARGET SDL2::SDL2 AND TARGET SDL2_image::SDL2_image AND TARGET SDL2_ttf::SDL2_ttf AND TARGET SDL2_mixer::SDL2_mixer)
    if(TARGET SDL2::SDL2main)
        target_link_libraries(rebellion-fighter PRIVATE SDL2::SDL2main)
    endif()
    target_link_libraries(rebellion-fighter PRIVATE SDL2::SDL2 SDL2_image::SDL2_image SDL2_ttf::SDL2_ttf SDL2_mixer::SDL2_mixer)
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL REQUIRED IMPORTED_TARGET sdl2 SDL2_image SDL2_ttf SDL2_mixer)
    target_link_libraries(rebellion-fighter PRIVATE PkgConfig::SDL)
endif()

# The game looks for "assets/" next to the executable.
add_custom_command(TARGET rebellion-fighter POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:rebellion-fighter>/assets)
