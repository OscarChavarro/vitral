cmake_minimum_required(VERSION 3.16)
project(RaytracingOfflineExample CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")

set(BUILD_RAYTRACING_EXAMPLE TRUE)

# The libraries of the shared tree cpp/build: never a copy of them
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/vitralSharedLibraries.cmake")
vitral_use_shared_libraries(base)

if(BUILD_RAYTRACING_EXAMPLE)
  add_executable(RaytracingOfflineExample
    src/RaytracerSimple.cpp
    src/RaytracingOfflineOptions.cpp
    src/ImageExporter.cpp
  )

  target_include_directories(RaytracingOfflineExample PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/src"
    "${CMAKE_CURRENT_LIST_DIR}/../../../base/src"
    "${CMAKE_CURRENT_LIST_DIR}/../../../base/src/main"
  )

  target_link_libraries(RaytracingOfflineExample PRIVATE vitral_base)

  if(APPLE)
    target_compile_definitions(RaytracingOfflineExample PRIVATE GL_SILENCE_DEPRECATION)

    # Sign the executable on macOS so profiling/instrumentation tools can run it.
    # Use an explicit identity if provided; otherwise use ad-hoc signing.
    set(VITRAL_CODESIGN_IDENTITY "$ENV{VITRAL_CODESIGN_IDENTITY}")
    if(VITRAL_CODESIGN_IDENTITY STREQUAL "")
      set(VITRAL_CODESIGN_IDENTITY "-")
    endif()

    add_custom_command(
      TARGET RaytracingOfflineExample
      POST_BUILD
      COMMAND /usr/bin/codesign --force --sign "${VITRAL_CODESIGN_IDENTITY}" --timestamp=none $<TARGET_FILE:RaytracingOfflineExample>
      VERBATIM
      COMMENT "Code-signing RaytracingOfflineExample (${VITRAL_CODESIGN_IDENTITY})")
  endif()
else()
  message(STATUS "RaytracingOfflineExample skipped due to missing dependencies")
endif()
