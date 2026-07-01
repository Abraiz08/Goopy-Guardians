cmake_minimum_required(VERSION 3.3.1)

project(GoopyGuardians)

add_definitions(-DNOMINMAX)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(FT_ENABLE_ERROR_STRINGS ON CACHE BOOL "DO NOT TURN THIS OFF" FORCE)

add_subdirectory(ext)
add_subdirectory(src)

configure_file("${CMAKE_CURRENT_SOURCE_DIR}/ext/project_path.hpp.in" "${CMAKE_CURRENT_SOURCE_DIR}/inc/project_path.hpp")

