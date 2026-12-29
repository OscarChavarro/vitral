cmake_minimum_required(VERSION 3.10)
project(vitral_vorbis CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

# Decoders of Ogg Vorbis of the base library (vsdk/toolkit/media/sound) over
# libvorbis and libogg. It is a library of its own, so that only the programs
# that decode Ogg Vorbis link it.

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")

find_package(PkgConfig REQUIRED)
pkg_check_modules(VORBIS REQUIRED vorbis ogg)

add_library(vitral_vorbis SHARED
    src/main/vsdk/toolkit/media/sound/vorbis/VorbisAudioDecoder.cpp
    src/main/vsdk/toolkit/media/sound/vorbis/VorbisStreamDecoder.cpp
)

target_include_directories(vitral_vorbis PUBLIC src/main ${VORBIS_INCLUDE_DIRS})
target_include_directories(vitral_vorbis PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../base/src/main)
target_link_directories(vitral_vorbis PUBLIC ${VORBIS_LIBRARY_DIRS})
target_link_libraries(vitral_vorbis PUBLIC ${VORBIS_LIBRARIES})
target_link_libraries(vitral_vorbis PRIVATE vitral_base)
if(NOT APPLE)
    target_link_options(vitral_vorbis PRIVATE "-Wl,--no-undefined")
endif()

# The tests make their sounds with the encoder, which comes with libvorbis
pkg_check_modules(VORBISENC QUIET vorbisenc)
if(VITRAL_BUILD_TESTS AND TARGET GTest::gtest_main AND VORBISENC_FOUND)
    add_executable(vitral_vorbis_tests src/test/VorbisDecoderTest.cpp)
    target_link_libraries(vitral_vorbis_tests PRIVATE vitral_vorbis vitral_base ${VORBISENC_LIBRARIES} GTest::gtest_main)
    target_link_directories(vitral_vorbis_tests PRIVATE ${VORBISENC_LIBRARY_DIRS})
    include(GoogleTest)
    gtest_discover_tests(vitral_vorbis_tests)
endif()
