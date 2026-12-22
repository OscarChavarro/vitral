# NOTE: Compile from cpp/ directory using ./scripts/compile.sh or:
#   cd cpp && mkdir -p build && cd build && cmake .. && make
# Do NOT compile from within this build directory.

cmake_minimum_required(VERSION 3.16)
project(ImageExample)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

set(CMAKE_CXX_STANDARD 11)

# The OpenGL of libglvnd, as the shared tree cpp/build uses
if(UNIX AND NOT APPLE AND NOT DEFINED OpenGL_GL_PREFERENCE)
    set(OpenGL_GL_PREFERENCE GLVND)
endif()
find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/../../../base/src
    ${CMAKE_SOURCE_DIR}/../../../base/src/main
    ${CMAKE_SOURCE_DIR}/../../../opengl4/src/main
    ${CMAKE_SOURCE_DIR}/../../../glfw/src/main
    "${CMAKE_CURRENT_LIST_DIR}/../../../opengl4/src/glad/include"
)

# Find pre-compiled libraries from the module builds
set(VITRAL_BASE_LIB_DIR "${CMAKE_SOURCE_DIR}/../../../base/build")
set(VITRAL_OPENGL4_LIB_DIR "${CMAKE_SOURCE_DIR}/../../../opengl4/build")
set(VITRAL_GLFW_LIB_DIR "${CMAKE_SOURCE_DIR}/../../../glfw/build")

add_executable(ImageExample
    src/ImageExample.cpp
)

# Check if pre-compiled libraries exist
if(EXISTS "${VITRAL_BASE_LIB_DIR}/libvitral_base.dylib")
    # Link against pre-compiled .dylib libraries (macOS)
    target_link_libraries(ImageExample
        ${VITRAL_BASE_LIB_DIR}/libvitral_base.dylib
        ${VITRAL_OPENGL4_LIB_DIR}/libvitral_opengl4.dylib
        ${VITRAL_GLFW_LIB_DIR}/libvitral_glfw.dylib
        OpenGL::GL
        glfw
    )
elseif(EXISTS "${VITRAL_BASE_LIB_DIR}/libvitral_base.a")
    # Link against pre-compiled .a libraries (Linux/Unix)
    target_link_libraries(ImageExample
        ${VITRAL_BASE_LIB_DIR}/libvitral_base.a
        ${VITRAL_OPENGL4_LIB_DIR}/libvitral_opengl4.a
        ${VITRAL_GLFW_LIB_DIR}/libvitral_glfw.a
        OpenGL::GL
        glfw
    )
else()
    # Link against targets (when compiled as part of main project)
    target_link_libraries(ImageExample
        vitral_base
        vitral_opengl4
        vitral_glfw
        OpenGL::GL
        glfw
    )
endif()

set_target_properties(ImageExample PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build"
)

# =======================================================
# IMPORTANT: Must be executed from cpp/ directory
# =======================================================
# The program must be run from the cpp/ directory:
#   cd /Users/jedilink/VITRAL/vitral/cpp
#   ./testsuite/OpenGL4Examples/ImageExample/build/ImageExample
#
# Relative paths in the code point to:
#   - etc/images/render.ppm
#   - etc/textures/earth.ppm
#   - etc/glslShaders/
# These paths are only correct when running from cpp/
# =======================================================
