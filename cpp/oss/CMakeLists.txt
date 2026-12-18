cmake_minimum_required(VERSION 3.10)
project(vitral_oss CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

# OSS backend of the sound of the base library (vsdk/toolkit/media/sound): the
# SoundDevice of the systems with /dev/dsp. It depends on no library. The
# minimalistic kernel (../x86_64_smp_kernel) compiles its source by itself.

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")

add_library(vitral_oss SHARED
    src/main/vsdk/toolkit/media/sound/oss/OssSoundDevice.cpp
)

target_include_directories(vitral_oss PUBLIC src/main)
target_include_directories(vitral_oss PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../base/src/main)
target_link_libraries(vitral_oss PRIVATE vitral_base)
target_link_options(vitral_oss PRIVATE "-Wl,--no-undefined")

# The sound library of the platform, for the programs that name none
if(NOT TARGET vitral_audio)
    add_library(vitral_audio ALIAS vitral_oss)
endif()

if(VITRAL_BUILD_TESTS AND TARGET GTest::gtest_main)
    add_executable(vitral_oss_tests src/test/OssSoundDeviceTest.cpp)
    target_link_libraries(vitral_oss_tests PRIVATE vitral_oss vitral_base GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(vitral_oss_tests)
endif()
