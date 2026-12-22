cmake_minimum_required(VERSION 3.10)
project(CameraExample CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")

set(BUILD_CAMERA_EXAMPLE TRUE)

find_package(glfw3 QUIET)
if(NOT glfw3_FOUND)
  message(WARNING "glfw3 not found. CameraExample will be skipped.")
  set(BUILD_CAMERA_EXAMPLE FALSE)
endif()

# The OpenGL of libglvnd, as the shared tree cpp/build uses
if(UNIX AND NOT APPLE AND NOT DEFINED OpenGL_GL_PREFERENCE)
    set(OpenGL_GL_PREFERENCE GLVND)
endif()
find_package(OpenGL QUIET)
if(NOT OpenGL_FOUND)
  message(WARNING "OpenGL not found. CameraExample will be skipped.")
  set(BUILD_CAMERA_EXAMPLE FALSE)
endif()

# Define base directory for vitral libraries
# CameraExample is at: cpp/testsuite/OpenGL4Examples/CameraExample
# We need to go up 3 levels to reach cpp/
set(VITRAL_BASE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../base")
set(VITRAL_GLFW_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../glfw")
set(VITRAL_OPENGL4_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../opengl4")

# The libraries of the shared tree cpp/build: never a copy of them
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/vitralSharedLibraries.cmake")
if(BUILD_CAMERA_EXAMPLE)
    vitral_use_shared_libraries(base)
endif()

if(BUILD_CAMERA_EXAMPLE)
    vitral_use_shared_libraries(glfw)
endif()

if(BUILD_CAMERA_EXAMPLE)
    vitral_use_shared_libraries(opengl4)
endif()

if(BUILD_CAMERA_EXAMPLE)
  add_executable(CameraExample src/CameraExample.cpp)

  target_include_directories(CameraExample PRIVATE
      "${VITRAL_BASE_DIR}/src/main"
      "${VITRAL_GLFW_DIR}/src/main"
      "${VITRAL_OPENGL4_DIR}/src/main"
      "${CMAKE_CURRENT_LIST_DIR}/../../../opengl4/src/glad/include"
  )

  target_link_libraries(CameraExample PRIVATE
      glfw
      OpenGL::GL
      vitral_base
      vitral_glfw
      vitral_opengl4
  )

  if(APPLE)
      target_compile_definitions(CameraExample PRIVATE GL_SILENCE_DEPRECATION)
  endif()
else()
  message(STATUS "CameraExample skipped due to missing dependencies")
endif()
