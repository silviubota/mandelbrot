cmake_minimum_required(VERSION 3.10)
project(Mandelbrot)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find SDL2 using pkg-config
find_package(PkgConfig REQUIRED)
pkg_search_module(SDL2 REQUIRED sdl2)

find_package(OpenGL REQUIRED)

add_executable(mandelbrot main.cpp)
target_include_directories(mandelbrot PRIVATE ${SDL2_INCLUDE_DIRS} ${OPENGL_INCLUDE_DIRS})
target_link_libraries(mandelbrot PRIVATE ${SDL2_LIBRARIES} OpenGL::GL)
target_compile_options(mandelbrot PRIVATE ${SDL2_CFLAGS_OTHER})
target_link_directories(mandelbrot PRIVATE ${SDL2_LIBRARY_DIRS})
