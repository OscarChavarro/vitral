cmake_minimum_required(VERSION 3.10)
project(vitral_coreaudio CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

# Core Audio backend of the sound of the base library
# (vsdk/toolkit/media/sound): the SoundDevice of macOS. It depends only on the
# frameworks AudioToolbox and CoreAudio, which every macOS has.

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")

add_library(vitral_coreaudio SHARED
    src/main/vsdk/toolkit/media/sound/coreaudio/CoreAudioSoundDevice.cpp
)

target_include_directories(vitral_coreaudio PUBLIC src/main)
target_include_directories(vitral_coreaudio PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../base/src/main)
target_link_libraries(vitral_coreaudio PUBLIC "-framework AudioToolbox" "-framework CoreAudio")
target_link_libraries(vitral_coreaudio PRIVATE vitral_base)

# The sound library of the platform, for the programs that name none
if(NOT TARGET vitral_audio)
    add_library(vitral_audio ALIAS vitral_coreaudio)
endif()

if(VITRAL_BUILD_TESTS AND TARGET GTest::gtest_main)
    add_executable(vitral_coreaudio_tests src/test/CoreAudioSoundDeviceTest.cpp)
    target_link_libraries(vitral_coreaudio_tests PRIVATE vitral_coreaudio vitral_base GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(vitral_coreaudio_tests)
endif()
