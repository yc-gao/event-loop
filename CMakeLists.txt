cmake_minimum_required(VERSION 3.0.0)

project(event-loop)

add_compile_options(-g)

set(CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake;${CMAKE_MODULE_PATH}")
include(deps)

include_directories(include)

add_subdirectory(src)

option(BUILD_EXAMPLE "Building examples" ON)
if(BUILD_EXAMPLE)
    message(STATUS "Enable exmaples")
    add_subdirectory(examples)
endif()

