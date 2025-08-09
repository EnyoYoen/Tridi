cmake_minimum_required(VERSION 3.21.1)

project(
    Tridi
    VERSION 0.0.1
    DESCRIPTION "A hobby software 3D engine"
    LANGUAGES CXX
)

set(SOURCES
    "src/main.cpp"
    "src/engine/AABB.hpp"
    "src/engine/AABB.cpp"
    "src/engine/BVH.hpp"
    "src/engine/BVH.cpp"
    "src/engine/Camera.hpp"
    "src/engine/Camera.cpp"
    "src/engine/Device.hpp"
    "src/engine/Device.cpp"
    "src/engine/Mesh.hpp"
    "src/engine/Mesh.cpp"
    "src/engine/Scene.hpp"
    "src/engine/Meshes/Cube.hpp"
    "src/engine/Formats/ObjParser.hpp"
    "src/engine/Formats/ObjParser.cpp"
)

add_executable(Tridi ${SOURCES})

find_package(glm CONFIG REQUIRED)
find_package(raylib CONFIG REQUIRED)

target_link_libraries(Tridi PRIVATE glm::glm)
target_link_libraries(Tridi PRIVATE raylib)

if(WIN32)
    target_link_libraries(Tridi PRIVATE winmm)
endif()