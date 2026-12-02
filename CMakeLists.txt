cmake_minimum_required(VERSION 3.16)
project(wave_game C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK4 REQUIRED gtk4)

add_executable(wave_game
    wave_game.c
    wave_core.c
)

target_include_directories(wave_game PRIVATE ${GTK4_INCLUDE_DIRS})
target_link_directories(wave_game PRIVATE ${GTK4_LIBRARY_DIRS})
target_link_libraries(wave_game PRIVATE ${GTK4_LIBRARIES} m)

if(MSVC)
    target_compile_options(wave_game PRIVATE /W3)
else()
    target_compile_options(wave_game PRIVATE -Wall -Wextra)
endif()