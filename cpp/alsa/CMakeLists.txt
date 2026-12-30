cmake_minimum_required(VERSION 3.10)
project(vitral_alsa CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

# ALSA backend of the sound of the base library (vsdk/toolkit/media/sound): the
# SoundDevice of Linux. It depends only on libasound, so that a program without
# sound links no audio library, and one with sound no GUI nor OpenGL.

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")

find_package(ALSA REQUIRED)

add_library(vitral_alsa SHARED
    src/main/vsdk/toolkit/media/sound/alsa/AlsaSoundCaptureDevice.cpp
    src/main/vsdk/toolkit/media/sound/alsa/AlsaSoundDevice.cpp
    src/main/vsdk/toolkit/media/sound/alsa/AlsaSoundSystem.cpp
    src/main/vsdk/toolkit/media/sound/alsa/AlsaStatus.cpp
)

target_include_directories(vitral_alsa PUBLIC src/main ${ALSA_INCLUDE_DIRS})
target_include_directories(vitral_alsa PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../base/src/main)
target_link_libraries(vitral_alsa PUBLIC ${ALSA_LIBRARIES})
target_link_libraries(vitral_alsa PRIVATE vitral_base)
target_link_options(vitral_alsa PRIVATE "-Wl,--no-undefined")

# The sound library of the platform, for the programs that name none
if(NOT TARGET vitral_audio)
    add_library(vitral_audio ALIAS vitral_alsa)
endif()

if(VITRAL_BUILD_TESTS AND TARGET GTest::gtest_main)
    add_executable(vitral_alsa_tests src/test/AlsaSoundCaptureDeviceTest.cpp src/test/AlsaSoundDeviceTest.cpp)
    target_link_libraries(vitral_alsa_tests PRIVATE vitral_alsa vitral_base GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(vitral_alsa_tests)
endif()
