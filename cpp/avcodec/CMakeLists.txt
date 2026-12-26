cmake_minimum_required(VERSION 3.10)
project(vitral_avcodec CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

# Decoder of the pictures of a video of the base library
# (vsdk/toolkit/media/video) over libavcodec, of FFmpeg. It is a library of its
# own, so that only the programs with video link it.

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")

find_package(PkgConfig REQUIRED)
pkg_check_modules(AVCODEC REQUIRED libavcodec libavutil)

add_library(vitral_avcodec SHARED
    src/main/vsdk/toolkit/media/video/avcodec/AvcodecVideoDecoder.cpp
)

target_include_directories(vitral_avcodec PUBLIC src/main ${AVCODEC_INCLUDE_DIRS})
target_include_directories(vitral_avcodec PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../base/src/main)
target_link_directories(vitral_avcodec PUBLIC ${AVCODEC_LIBRARY_DIRS})
target_link_libraries(vitral_avcodec PUBLIC ${AVCODEC_LIBRARIES})
target_link_libraries(vitral_avcodec PRIVATE vitral_base)
if(NOT APPLE)
    target_link_options(vitral_avcodec PRIVATE "-Wl,--no-undefined")
endif()

if(VITRAL_BUILD_TESTS AND TARGET GTest::gtest_main)
    add_executable(vitral_avcodec_tests src/test/AvcodecVideoDecoderTest.cpp)
    target_link_libraries(vitral_avcodec_tests PRIVATE vitral_avcodec vitral_base GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(vitral_avcodec_tests)
endif()
