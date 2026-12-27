cmake_minimum_required(VERSION 3.16)
project(vitral_vulkan14 CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

# Vulkan 1.4 support layer of Vitral: see README.md. cpp/CMakeLists.txt only
# adds this module where the Vulkan SDK (1.4, with glslc) is found.

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")

find_package(Vulkan REQUIRED COMPONENTS glslc)

file(GLOB_RECURSE VITRAL_VULKAN14_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_LIST_DIR}/src/main/vsdk/toolkit/render/vulkan14/*.cpp"
)

add_library(vitral_vulkan14 SHARED ${VITRAL_VULKAN14_SOURCES})
target_include_directories(vitral_vulkan14 PUBLIC src/main)
target_include_directories(vitral_vulkan14 PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../base/src/main)
set_target_properties(vitral_vulkan14 PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(vitral_vulkan14 PUBLIC Vulkan::Vulkan)
target_link_libraries(vitral_vulkan14 PRIVATE vitral_base)

# The shaders of etc/vulkanShaders, for every program: vulkan14/build/etc/spir-v
include("${CMAKE_CURRENT_LIST_DIR}/../cmake/vulkanShaders.cmake")
vitral_compile_vulkan_shaders(vitral_vulkan14_shaders
    SRC "${CMAKE_CURRENT_LIST_DIR}/../../etc/vulkanShaders"
    DST "${CMAKE_CURRENT_LIST_DIR}/build/etc/spir-v")
add_dependencies(vitral_vulkan14 vitral_vulkan14_shaders)

if(VITRAL_BUILD_TESTS AND TARGET GTest::gtest_main)
    file(GLOB_RECURSE VITRAL_VULKAN14_TESTS CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_LIST_DIR}/src/test/*.cpp")
    add_executable(vitral_vulkan14_tests ${VITRAL_VULKAN14_TESTS})
    # The support headers of the tests of base serve for the ones of the device
    target_include_directories(vitral_vulkan14_tests PRIVATE src/test ../base/src/test)
    target_link_libraries(vitral_vulkan14_tests PRIVATE
        vitral_vulkan14 vitral_base GTest::gtest_main)
    include(GoogleTest)
    # The tests of the device skip themselves where there is no Vulkan device.
    # From the folder of the module, as the programs, for the compiled shaders
    # and the scenes of etc
    gtest_discover_tests(vitral_vulkan14_tests
        WORKING_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}"
        PROPERTIES LABELS graphics)
endif()
