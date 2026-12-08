#===========================================================================
#= Shared by the own codec packages (zlib, libpng, libjpeg): compiler      =
#= settings and their GoogleTest host tests.                              =
#===========================================================================

# IEEE 754 floating point everywhere: no fast-math and no fused multiply-add
# contraction (the JPEG writer's DCT is in floating point)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

# The tests are built when the package is configured by itself or from
# pkgs/, not when a client (i.e. cpp/base) takes the library only
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR OR VITRAL_PKGS_ROOT)
  set(_vitral_codec_tests_default ON)
else()
  set(_vitral_codec_tests_default OFF)
endif()
option(VITRAL_CODEC_TESTS "Build the host tests of the own codec packages" ${_vitral_codec_tests_default})
if(VITRAL_CODEC_TESTS)
  # Here, not in a function, so that ctest finds the tests from the build root
  enable_testing()
endif()

# The repository root, for the test data under etc/
get_filename_component(VITRAL_CODEC_REPOSITORY_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)

# A static library, linkable into shared ones, compiled as the kernel
# compiles it (C++11, warnings on)
function(vitral_codec_library target)
  add_library(${target} STATIC ${ARGN})
  set_target_properties(${target} PROPERTIES POSITION_INDEPENDENT_CODE ON CXX_STANDARD 11
                        CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
  target_include_directories(${target} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/main)
  if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(${target} PRIVATE -Wall -Wextra)
  endif()
endfunction()

# A GoogleTest executable registered with ctest. A GoogleTest installed with
# its CMake package is used when present; otherwise it is downloaded, as the
# other Vitral projects do (-DFETCHCONTENT_SOURCE_DIR_GOOGLETEST builds
# offline)
function(vitral_codec_test target)
  if(NOT TARGET GTest::gtest_main)
    find_package(GTest CONFIG QUIET)
  endif()
  if(NOT TARGET GTest::gtest_main)
    include(FetchContent)
    set(_gtest_url "https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip")
    if(CMAKE_VERSION VERSION_GREATER_EQUAL "3.24")
      FetchContent_Declare(googletest URL "${_gtest_url}" DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    else()
      FetchContent_Declare(googletest URL "${_gtest_url}")
    endif()
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
  endif()
  add_executable(${target} ${ARGN})
  set_target_properties(${target} PROPERTIES CXX_STANDARD 14 CXX_STANDARD_REQUIRED ON)
  target_link_libraries(${target} PRIVATE GTest::gtest_main)
  target_compile_definitions(${target} PRIVATE VITRAL_REPOSITORY_ROOT="${VITRAL_CODEC_REPOSITORY_ROOT}")
  include(GoogleTest)
  gtest_discover_tests(${target} DISCOVERY_TIMEOUT 60)
endfunction()
