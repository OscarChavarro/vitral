cmake_minimum_required(VERSION 3.10)
project(Sketchpad CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")

# The libraries of the shared tree cpp/build: never a copy of them
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/vitralSharedLibraries.cmake")
vitral_use_shared_libraries(base)

# The kernel of the application, src/environment: drawings, constraints, solver,
# commands and display files, without any window. It is compiled once, for all
# the variants and the tests, and optimized as vitral_base is
file(GLOB_RECURSE SKETCHPAD_ENVIRONMENT_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_LIST_DIR}/src/environment/*.cpp")
add_library(sketchpad_environment STATIC ${SKETCHPAD_ENVIRONMENT_SOURCES})
target_include_directories(sketchpad_environment PUBLIC
    "${CMAKE_CURRENT_LIST_DIR}/src"
    "${CMAKE_CURRENT_LIST_DIR}/../../../base/src/main")
target_compile_options(sketchpad_environment PRIVATE -O3)
target_link_libraries(sketchpad_environment PUBLIC vitral_base)

# One executable for each variant, all with the sources of src/common:
#
#   SketchpadHeadless  without output: scripts, tests, agents
#   SketchpadTek4014   Tektronix 4014 terminal, or the Tek window of xterm
#   SketchpadVulkan14  window with the simulated CRT; only with Vulkan 1.4
#
# A new output adds its folder in src/ and its executable here.
file(GLOB SKETCHPAD_COMMON_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/src/common/*.cpp")
function(sketchpad_add_variant target folder)
    file(GLOB sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/src/${folder}/*.cpp")
    add_executable(${target} ${sources} ${SKETCHPAD_COMMON_SOURCES})
    target_link_libraries(${target} PRIVATE sketchpad_environment)
endfunction()

sketchpad_add_variant(SketchpadHeadless headless)
if(UNIX)
    sketchpad_add_variant(SketchpadTek4014 tek4014)
endif()

find_package(glfw3 QUIET)
find_package(Vulkan QUIET)
set(SKETCHPAD_HAS_VULKAN FALSE)
if(TARGET vitral_vulkan14)
    set(SKETCHPAD_HAS_VULKAN TRUE)
elseif(Vulkan_FOUND AND glfw3_FOUND AND NOT (Vulkan_VERSION AND Vulkan_VERSION VERSION_LESS 1.4))
    set(SKETCHPAD_HAS_VULKAN TRUE)
endif()
if(SKETCHPAD_HAS_VULKAN)
    vitral_use_shared_libraries(glfw vulkan14)
    sketchpad_add_variant(SketchpadVulkan14 vulkan14)
    target_include_directories(SketchpadVulkan14 PRIVATE
        "${CMAKE_CURRENT_LIST_DIR}/../../../glfw/src/main"
        "${CMAKE_CURRENT_LIST_DIR}/../../../vulkan14/src/main")
    target_link_libraries(SketchpadVulkan14 PRIVATE vitral_vulkan14 vitral_glfw Vulkan::Vulkan glfw)
else()
    message(STATUS "Sketchpad: no Vulkan 1.4 SDK or no GLFW, the vulkan14 variant is skipped")
endif()

# The checks of the kernel: all the tests of src/test but those of an output
if(VITRAL_BUILD_TESTS AND TARGET GTest::gtest_main)
    include(GoogleTest)
    file(GLOB SKETCHPAD_ENVIRONMENT_TESTS CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/src/test/*Test.cpp")
    list(FILTER SKETCHPAD_ENVIRONMENT_TESTS EXCLUDE REGEX "/SketchpadTek4014Test\\.cpp$")
    add_executable(sketchpad_environment_tests ${SKETCHPAD_ENVIRONMENT_TESTS})
    target_compile_definitions(sketchpad_environment_tests PRIVATE
        VITRAL_TEST_DATA_DIR="${CMAKE_CURRENT_LIST_DIR}/../../../../etc")
    target_link_libraries(sketchpad_environment_tests PRIVATE sketchpad_environment GTest::gtest_main)
    set_target_properties(sketchpad_environment_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
    gtest_discover_tests(sketchpad_environment_tests DISCOVERY_TIMEOUT 60)
endif()

# The checks of the outputs that need no device
if(UNIX AND VITRAL_BUILD_TESTS AND TARGET GTest::gtest_main)
    add_executable(sketchpad_output_tests
        "${CMAKE_CURRENT_LIST_DIR}/src/test/SketchpadTek4014Test.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/src/tek4014/Tek4014Session.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/src/tek4014/Tek4014Page.cpp")
    target_compile_definitions(sketchpad_output_tests PRIVATE
        VITRAL_TEST_DATA_DIR="${CMAKE_CURRENT_LIST_DIR}/../../../../etc")
    target_link_libraries(sketchpad_output_tests PRIVATE sketchpad_environment GTest::gtest_main)
    set_target_properties(sketchpad_output_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
    gtest_discover_tests(sketchpad_output_tests)
endif()
