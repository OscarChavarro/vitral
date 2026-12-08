#===========================================================================
#= Vitral's own zlib: the inflate side of zlib (RFC 1950, 1951 and 1952)   =
#= with the subset of zlib's API that Vitral calls. Its functions are      =
#= linked under vitral_ names, so a program can hold it and the system's   =
#= zlib at once.                                                          =
#===========================================================================

cmake_minimum_required(VERSION 3.16)
project(vitral_zlib LANGUAGES CXX)
include(${CMAKE_CURRENT_LIST_DIR}/../cmake/VitralCodecPackage.cmake)

vitral_codec_library(vitral_zlib src/main/ZlibInflater.cpp)

if(VITRAL_CODEC_TESTS)
  vitral_codec_test(vitral_zlib_tests src/test/ZlibInflaterTest.cpp)
  target_link_libraries(vitral_zlib_tests PRIVATE vitral_zlib)
endif()
