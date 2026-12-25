cmake_minimum_required(VERSION 3.16)
project(CrtSimulator CXX)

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
find_package(Vulkan REQUIRED COMPONENTS glslc)

# The libraries of the shared tree cpp/build: never a copy of them
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/vitralSharedLibraries.cmake")
vitral_use_shared_libraries(base glfw vulkan14)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/src/*.cpp")
add_executable(CrtSimulator ${SOURCES})

# The shaders of this program only; those of the library are in vulkan14/build
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/vulkanShaders.cmake")
vitral_compile_vulkan_shaders(CrtSimulator_shaders
    SRC "${CMAKE_CURRENT_LIST_DIR}/etc/vulkanShaders"
    DST "${CMAKE_CURRENT_LIST_DIR}/build/etc/spir-v")
add_dependencies(CrtSimulator CrtSimulator_shaders)

target_include_directories(CrtSimulator PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/src"
    "${CMAKE_CURRENT_LIST_DIR}/../../../base/src/main"
    "${CMAKE_CURRENT_LIST_DIR}/../../../glfw/src/main"
    "${CMAKE_CURRENT_LIST_DIR}/../../../vulkan14/src/main"
)

target_link_libraries(CrtSimulator PRIVATE vitral_vulkan14 vitral_glfw vitral_base Vulkan::Vulkan glfw)
