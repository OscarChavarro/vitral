#===========================================================================
#= SpharmonicKit27: spherical harmonic transform library, a C++11 port of  =
#= SpharmonicKit 2.7 (Dartmouth College), used over JNI from the Vitral    =
#= Java toolkit (vsdk.toolkit.processing.SpharmonicKitWrapper).            =
#=                                                                        =
#=   src/main/vsdk/toolkit/numericalAnalysis/sphericalHarmonics  library  =
#=   src/main/vsdk/toolkit/processing                            JNI      =
#=   src/test/vsdk/toolkit/...                                   tests    =
#=                                                                        =
#= The shared library and the test program are left in ./build. Run the   =
#= tests with: ctest --test-dir build/cmake -j                            =
#=                                                                        =
#= See ./doc/LICENSE: commercial use of this package is prohibited.       =
#===========================================================================

cmake_minimum_required(VERSION 3.16)
project(SpharmonicKit27 LANGUAGES CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")

# Only the JNI headers (jni.h, jni_md.h) are needed: the library is loaded
# from Java with System.loadLibrary, so it does not link against libjvm nor
# libjawt. find_package(JNI REQUIRED) would also demand those libraries
# (always, before CMake 3.24), failing on JRE-headless/JDK-headless systems.
find_package(JNI)
if(NOT JAVA_INCLUDE_PATH OR NOT JAVA_INCLUDE_PATH2)
  message(FATAL_ERROR "jni.h not found: install a JDK (e.g. openjdk-17-jdk-headless) or set JAVA_HOME")
endif()
set(JNI_INCLUDE_DIRS "${JAVA_INCLUDE_PATH}" "${JAVA_INCLUDE_PATH2}")

set(SPHARMONICKIT_MAIN_DIR "${CMAKE_CURRENT_LIST_DIR}/src/main")
set(SPHARMONICKIT_TEST_DIR "${CMAKE_CURRENT_LIST_DIR}/src/test")
set(_sh src/main/vsdk/toolkit/numericalAnalysis/sphericalHarmonics)

#- Spherical harmonics library (no JNI dependency) --------------------------

set(SPHARMONICKIT_SOURCES
    ${_sh}/AssociatedLegendreFunctions.cpp
    ${_sh}/ChebyshevSupermoduli.cpp
    ${_sh}/ChebyshevSupermoduliTables.cpp
    ${_sh}/EmbeddedLegendreCosineTables.cpp
    ${_sh}/EmbeddedLegendreCosineTablesData.cpp
    ${_sh}/FastCosineTransform.cpp
    ${_sh}/FastFourierTransform.cpp
    ${_sh}/GridFourierTransform.cpp
    ${_sh}/LegendreCosineTables.cpp
    ${_sh}/OurPermutation.cpp
    ${_sh}/OurPermutationTables.cpp
    ${_sh}/QuadratureWeights.cpp
    ${_sh}/QuadratureWeightsTables.cpp
    ${_sh}/RootsOfUnity.cpp
    ${_sh}/RootsOfUnityTables.cpp
    ${_sh}/SemiNaiveLegendreTransform.cpp
    ${_sh}/SphericalHarmonicCoefficientLayout.cpp
    ${_sh}/SphericalHarmonicTransform.cpp)

set(SPHARMONICKIT_JNI_SOURCES
    src/main/vsdk/toolkit/processing/SpharmonicKitWrapper.cpp)

add_library(spharmonickit_objects OBJECT ${SPHARMONICKIT_SOURCES})
target_include_directories(spharmonickit_objects PUBLIC ${SPHARMONICKIT_MAIN_DIR})

#- Shared library, as loaded by vsdk.toolkit.processing.SpharmonicKitWrapper

add_library(spharmonickit SHARED
    ${SPHARMONICKIT_JNI_SOURCES}
    $<TARGET_OBJECTS:spharmonickit_objects>)

target_include_directories(spharmonickit
    PUBLIC ${SPHARMONICKIT_MAIN_DIR}
    PRIVATE ${JNI_INCLUDE_DIRS})

if(UNIX)
  target_link_libraries(spharmonickit PRIVATE m)
endif()

set_target_properties(spharmonickit PROPERTIES OUTPUT_NAME spharmonickit)

#- Unit tests (GoogleTest) ---------------------------------------------------

option(SPHARMONICKIT_BUILD_TESTS "Build the SpharmonicKit27 unit tests" ON)
if(SPHARMONICKIT_BUILD_TESTS)
  enable_testing()

  # A GoogleTest installed with its CMake package is used when present;
  # otherwise it is downloaded (as the cpp port does). To build offline,
  # point -DFETCHCONTENT_SOURCE_DIR_GOOGLETEST to an extracted copy.
  find_package(GTest CONFIG QUIET)
  if(NOT TARGET GTest::gtest_main)
    include(FetchContent)
    set(_gtest_url "https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip")
    if(CMAKE_VERSION VERSION_GREATER_EQUAL "3.24")
      FetchContent_Declare(googletest URL "${_gtest_url}"
                           DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    else()
      FetchContent_Declare(googletest URL "${_gtest_url}")
    endif()
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
  endif()

  find_package(Threads REQUIRED)

  set(_shtest src/test/vsdk/toolkit/numericalAnalysis/sphericalHarmonics)
  add_executable(spharmonickit_tests
      ${_shtest}/AssociatedLegendreFunctionsTest.cpp
      ${_shtest}/ChebyshevSupermoduliTest.cpp
      ${_shtest}/EmbeddedLegendreCosineTablesTest.cpp
      ${_shtest}/FastCosineTransformTest.cpp
      ${_shtest}/FastFourierTransformTest.cpp
      ${_shtest}/GridFourierTransformTest.cpp
      ${_shtest}/LegendreCosineTablesTest.cpp
      ${_shtest}/OurPermutationTest.cpp
      ${_shtest}/QuadratureWeightsTest.cpp
      ${_shtest}/RootsOfUnityTest.cpp
      ${_shtest}/SemiNaiveLegendreTransformTest.cpp
      ${_shtest}/SphericalHarmonicCoefficientLayoutTest.cpp
      ${_shtest}/SphericalHarmonicTestFunctions.cpp
      ${_shtest}/SphericalHarmonicTransformTest.cpp
      src/test/vsdk/toolkit/processing/SpharmonicKitWrapperTest.cpp
      ${SPHARMONICKIT_JNI_SOURCES}
      $<TARGET_OBJECTS:spharmonickit_objects>)

  target_include_directories(spharmonickit_tests PRIVATE
      ${SPHARMONICKIT_MAIN_DIR} ${SPHARMONICKIT_TEST_DIR} ${JNI_INCLUDE_DIRS})
  target_link_libraries(spharmonickit_tests PRIVATE
      GTest::gtest_main Threads::Threads)
  if(UNIX)
    target_link_libraries(spharmonickit_tests PRIVATE m)
  endif()

  include(GoogleTest)
  gtest_discover_tests(spharmonickit_tests DISCOVERY_TIMEOUT 60)
endif()

#- Installation ------------------------------------------------------------

include(GNUInstallDirs)
install(TARGETS spharmonickit LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
