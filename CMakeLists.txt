cmake_minimum_required(VERSION 3.28)
project(hl_maps LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_BUILD_TYPE Release)
set(CMAKE_CXX_FLAGS_RELEASE "-O3")

add_compile_options(-Wall -Werror)
add_link_options(-static)

add_executable(check src/check.cpp)
add_executable(sky src/sky.cpp)
