#===========================================================================
#= Vitral's own libpng: reads PNG images (every color type, 8 and 16 bit, =
#= no interlacing) and writes 8 bit RGB ones, with the subset of libpng's  =
#= API that Vitral calls. Its functions are linked under vitral_ names, so =
#= a program can hold it and the system's libpng at once. It inflates     =
#= with Vitral's own zlib (../zlib).                                       =
#===========================================================================

cmake_minimum_required(VERSION 3.16)
project(vitral_png LANGUAGES CXX)
include(${CMAKE_CURRENT_LIST_DIR}/../cmake/VitralCodecPackage.cmake)

if(NOT TARGET vitral_zlib)
  add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/../zlib ${CMAKE_CURRENT_BINARY_DIR}/zlib)
endif()

vitral_codec_library(vitral_png src/main/PngDecoder.cpp src/main/PngEncoder.cpp)
target_link_libraries(vitral_png PRIVATE vitral_zlib)

if(VITRAL_CODEC_TESTS)
  vitral_codec_test(vitral_png_tests src/test/PngCodecTest.cpp)
  target_link_libraries(vitral_png_tests PRIVATE vitral_png)
endif()
