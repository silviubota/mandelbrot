cmake_minimum_required(VERSION 3.18)
project(Mandelbrot)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

set(SDL_SHARED OFF CACHE BOOL "Build a shared version of the library" FORCE)
set(SDL_STATIC ON CACHE BOOL "Build a static version of the library" FORCE)
set(SDL_TESTS OFF CACHE BOOL "Build the test directory" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "Build the examples directory" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "Build the SDL3_test library" FORCE)

FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG main
)
FetchContent_MakeAvailable(SDL3)

FetchContent_Declare(
    glew
    URL https://github.com/nigels-com/glew/releases/download/glew-2.2.0/glew-2.2.0.zip
)
FetchContent_MakeAvailable(glew)

find_package(OpenGL REQUIRED)

add_executable(mandelbrot main.cpp ${glew_SOURCE_DIR}/src/glew.c)
target_include_directories(mandelbrot PRIVATE ${glew_SOURCE_DIR}/include)
target_compile_definitions(mandelbrot PRIVATE GLEW_STATIC)
target_link_libraries(mandelbrot PRIVATE SDL3::SDL3-static OpenGL::GL)
