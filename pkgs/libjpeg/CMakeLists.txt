#===========================================================================
#= Vitral's own libjpeg: reads baseline JPEG images (ITU-T T.81 sequential =
#= DCT with Huffman codes, gray or YCbCr, any subsampling, restart         =
#= markers) giving the samples libjpeg gives, and writes baseline 4:4:4    =
#= ones, with the subset of libjpeg's API that Vitral calls. Its functions =
#= are linked under vitral_ names, so a program can hold it and the        =
#= system's libjpeg at once.                                               =
#===========================================================================

cmake_minimum_required(VERSION 3.16)
project(vitral_jpeg LANGUAGES CXX)
include(${CMAKE_CURRENT_LIST_DIR}/../cmake/VitralCodecPackage.cmake)

vitral_codec_library(vitral_jpeg src/main/JpegDecoder.cpp src/main/JpegEncoder.cpp)

if(VITRAL_CODEC_TESTS)
  vitral_codec_test(vitral_jpeg_tests src/test/JpegCodecTest.cpp)
  target_link_libraries(vitral_jpeg_tests PRIVATE vitral_jpeg)
endif()
