cmake_minimum_required(VERSION 3.16)
project(Match3 C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_C_STANDARD 99)
set(FETCHCONTENT_QUIET OFF)

include(FetchContent)

# Fetch raylib from GitHub
FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.0
)

FetchContent_MakeAvailable(raylib)

file(GLOB SOURCES "src/*.c")

add_executable(Match3 ${SOURCES})
target_link_libraries(Match3 PRIVATE raylib)
target_include_directories(Match3 PRIVATE ${raylib_INCLUDE_DIRS})
target_include_directories(Match3 PRIVATE src)

