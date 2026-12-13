cmake_minimum_required(VERSION 3.28)
project(hl_maps LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_BUILD_TYPE Release)
set(CMAKE_CXX_FLAGS_RELEASE "-O3")
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(-Wall -Werror)
add_link_options(-static)

add_library(hlmap STATIC
    lib/bsp.cpp
    lib/canvas.cpp
    lib/carver.cpp
    lib/geometry.cpp
    lib/image.cpp
    lib/map_writer.cpp
    lib/mapfile.cpp
    lib/noise.cpp
    lib/records.cpp
    lib/report.cpp
    lib/skybox.cpp
    lib/trace.cpp
    lib/wad.cpp)
target_include_directories(hlmap PUBLIC lib)

add_executable(check_movement
    tools/movement/main.cpp
    tools/movement/physics.cpp
    tools/movement/checks.cpp
    tools/movement/reach.cpp
    tools/movement/routes.cpp)
target_link_libraries(check_movement PRIVATE hlmap)

add_executable(check_bsp
    tools/bsp/main.cpp
    tools/bsp/checks.cpp)
target_link_libraries(check_bsp PRIVATE hlmap)

add_executable(render_previews
    tools/previews/main.cpp
    tools/previews/render.cpp)
target_link_libraries(render_previews PRIVATE hlmap)

file(GLOB map_dirs LIST_DIRECTORIES true CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/maps/*)
foreach(dir IN LISTS map_dirs)
    file(GLOB map_sources CONFIGURE_DEPENDS ${dir}/*.cpp)
    if(map_sources)
        get_filename_component(map_name ${dir} NAME)
        add_executable(${map_name} lib/map_main.cpp ${map_sources})
        target_link_libraries(${map_name} PRIVATE hlmap)
    endif()
endforeach()
