cmake_minimum_required(VERSION 3.10)
project(vitral_mpg123 CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

# Decoders of MP3 of the base library (vsdk/toolkit/media/sound) over
# libmpg123. It is a library of its own, so that only the programs that decode
# MP3 link it.

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")

find_package(PkgConfig REQUIRED)
pkg_check_modules(MPG123 REQUIRED libmpg123)

add_library(vitral_mpg123 SHARED
    src/main/vsdk/toolkit/media/sound/mpg123/Mpg123AudioDecoder.cpp
    src/main/vsdk/toolkit/media/sound/mpg123/Mpg123StreamDecoder.cpp
)

target_include_directories(vitral_mpg123 PUBLIC src/main ${MPG123_INCLUDE_DIRS})
target_include_directories(vitral_mpg123 PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../base/src/main)
target_link_directories(vitral_mpg123 PUBLIC ${MPG123_LIBRARY_DIRS})
target_link_libraries(vitral_mpg123 PUBLIC ${MPG123_LIBRARIES})
target_link_libraries(vitral_mpg123 PRIVATE vitral_base)
if(NOT APPLE)
    target_link_options(vitral_mpg123 PRIVATE "-Wl,--no-undefined")
endif()

if(VITRAL_BUILD_TESTS AND TARGET GTest::gtest_main)
    add_executable(vitral_mpg123_tests src/test/Mpg123DecoderTest.cpp)
    target_link_libraries(vitral_mpg123_tests PRIVATE vitral_mpg123 vitral_base GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(vitral_mpg123_tests)
endif()
