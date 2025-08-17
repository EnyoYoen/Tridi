set(CMAKE_TOOLCHAIN_FILE "C:/Users/Moi/Downloads/vcpkg/scripts/buildsystems/vcpkg.cmake")
set(glfw3_DIR "C:/Users/Moi/Downloads/vcpkg/installed/x64-windows/share/glfw3")
set(GLEW_DIR "C:/Users/Moi/Downloads/vcpkg/installed/x64-windows/share/glew")
set(glm_DIR "C:/Users/Moi/Downloads/vcpkg/installed/x64-windows/share/glm")
set(CMAKE_BUILD_TYPE "Debug")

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
    "src/engine/Shader.hpp"
    "src/engine/Shader.cpp"
    "src/engine/Scene.hpp"
    "src/engine/Meshes/Cube.hpp"
    "src/engine/Formats/ObjParser.hpp"
    "src/engine/Formats/ObjParser.cpp"
)

add_executable(Tridi ${SOURCES})

find_package(glm CONFIG REQUIRED)
find_package(raylib CONFIG REQUIRED)

find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(GLEW CONFIG REQUIRED)

target_link_libraries(Tridi PRIVATE glm::glm)
target_link_libraries(Tridi PRIVATE raylib)

target_link_libraries(Tridi PRIVATE OpenGL::GL)
target_link_libraries(Tridi PRIVATE GLEW::GLEW)

if(WIN32)
    target_link_libraries(Tridi PRIVATE winmm)
endif()