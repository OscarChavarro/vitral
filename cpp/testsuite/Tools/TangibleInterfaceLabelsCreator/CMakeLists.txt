cmake_minimum_required(VERSION 3.16)
project(tangibleInterfaceLabelsCreator LANGUAGES C CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(CAIRO_ENABLED "Enable Cairo PDF generation" ON)

set(BUILD_LABELS_CREATOR TRUE)

if(NOT CAIRO_ENABLED)
  message(WARNING "CAIRO_ENABLED is OFF. TangibleInterfaceLabelsCreator will be skipped.")
  set(BUILD_LABELS_CREATOR FALSE)
endif()

if(BUILD_LABELS_CREATOR)
  find_package(PkgConfig QUIET)
  if(NOT PkgConfig_FOUND)
    message(WARNING
      "pkg-config not found. TangibleInterfaceLabelsCreator will be skipped.\n"
      "  To enable, install with:\n"
      "  macOS (Homebrew): brew install pkg-config cairo\n"
      "  Linux (apt): sudo apt-get update && sudo apt-get install -y pkg-config libcairo2-dev")
    set(BUILD_LABELS_CREATOR FALSE)
  endif()
endif()

if(BUILD_LABELS_CREATOR)
  pkg_check_modules(CAIRO QUIET IMPORTED_TARGET cairo)
  if(NOT CAIRO_FOUND)
    message(WARNING
      "Cairo not found. TangibleInterfaceLabelsCreator will be skipped.\n"
      "  To enable, install with:\n"
      "  macOS (Homebrew): brew install cairo\n"
      "  Linux (apt): sudo apt-get update && sudo apt-get install -y libcairo2-dev")
    set(BUILD_LABELS_CREATOR FALSE)
  endif()
endif()

# The libraries of the shared tree cpp/build: never a copy of them
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/vitralSharedLibraries.cmake")
vitral_use_shared_libraries(base)

if(BUILD_LABELS_CREATOR)
  add_executable(tangibleInterfaceLabelsCreator
  src/main.cpp
  src/TangibleInterfaceLabelsCreator.cpp
  src/model/Label.cpp
  src/model/LabelsModel.cpp
  src/options/TangibleInterfaceLabelsCreatorOptions.cpp
  src/processing/IconGenerator.cpp
  src/processing/StyledCalligraphic2DBuffer.cpp
  src/render/CairoPdfCalligraphic2DBufferRenderer.cpp
  src/render/CairoPdfLabelRenderer.cpp
  src/render/CairoPdfPageRenderer.cpp
)

target_include_directories(tangibleInterfaceLabelsCreator PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(tangibleInterfaceLabelsCreator PRIVATE
  vitral_base
  PkgConfig::CAIRO
)

set_target_properties(tangibleInterfaceLabelsCreator PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build"
)
else()
  message(STATUS "TangibleInterfaceLabelsCreator skipped due to missing dependencies")
endif()
