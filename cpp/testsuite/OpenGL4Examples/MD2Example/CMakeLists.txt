cmake_minimum_required(VERSION 3.10)
project(MD2Example CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")

find_package(glfw3 REQUIRED)
# The OpenGL of libglvnd, as the shared tree cpp/build uses
if(UNIX AND NOT APPLE AND NOT DEFINED OpenGL_GL_PREFERENCE)
    set(OpenGL_GL_PREFERENCE GLVND)
endif()
find_package(OpenGL REQUIRED)

set(VITRAL_BASE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../base")
set(VITRAL_GLFW_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../glfw")
set(VITRAL_OPENGL4_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../opengl4")

# The libraries of the shared tree cpp/build: never a copy of them
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/vitralSharedLibraries.cmake")
vitral_use_shared_libraries(base)
vitral_use_shared_libraries(glfw)
vitral_use_shared_libraries(opengl4)

add_executable(MD2Example
    src/Md2MeshExample.cpp
    src/animation/DebuggerAnimationController.cpp
    src/gui/KeyboardInteractionTechniques.cpp
    src/gui/MouseInteractionTechniques.cpp
    src/model/DebuggerModel.cpp
    src/options/HostPortOption.cpp
    src/options/Md2ExampleOptions.cpp
    src/options/TextPairOption.cpp
    src/render/Jogl4DebuggerHudRenderer.cpp
    src/render/Jogl4DebuggerRenderer.cpp
    src/render/Jogl4Md2ViewerSelectionRenderer.cpp
    src/viewer/Md2AssetViewer.cpp
)

target_include_directories(MD2Example PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/src"
    "${VITRAL_BASE_DIR}/src/main"
    "${VITRAL_GLFW_DIR}/src/main"
    "${VITRAL_OPENGL4_DIR}/src/main"
    "${CMAKE_CURRENT_LIST_DIR}/../../../opengl4/src/glad/include"
)

target_link_libraries(MD2Example PRIVATE
    glfw
    OpenGL::GL
    vitral_base
    vitral_glfw
    vitral_opengl4
)

if(APPLE)
    target_compile_definitions(MD2Example PRIVATE GL_SILENCE_DEPRECATION)
endif()
