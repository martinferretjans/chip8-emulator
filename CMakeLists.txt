cmake_minimum_required(VERSION 3.29)
project(chip8_emulator)

set(CMAKE_CXX_STANDARD 20)

find_package(SDL2)
include_directories(${SDL2_INCLUDE_DIRS})

add_executable(chip8_emulator main.cpp
        Chip8.h
        Chip8.cpp
        Platform.h)
target_link_libraries(${PROJECT_NAME} ${SDL2_LIBRARIES})
