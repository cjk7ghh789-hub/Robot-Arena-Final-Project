cmake_minimum_required(VERSION 3.16)

project(RobotArena LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(RobotArena STATIC
    src/Player.cpp
    src/Bullet.cpp
    src/Arena.cpp
    src/Geometry.cpp
)

target_include_directories(RobotArena PUBLIC include)

if(MSVC)
    target_compile_options(RobotArena PRIVATE /W4)
else()
    target_compile_options(RobotArena PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(engine_demo src/main.cpp)
target_link_libraries(engine_demo PRIVATE RobotArena)
