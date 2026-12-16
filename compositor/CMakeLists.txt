cmake_minimum_required(VERSION 3.16)
project(w12_compositor CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(w12compositor
    src/spring_animator.cpp
    src/snap_layouts.cpp
    src/window_group.cpp
)

target_include_directories(w12compositor PUBLIC src)
