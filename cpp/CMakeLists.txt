cmake_minimum_required(VERSION 3.16)

# One configuration at a time in a build folder: every program built over
# Vitral shares cpp/build, and two configurations at the same time break each
# other (compiler not set, libraries not found). The others wait for this
# process to end.
file(LOCK "${CMAKE_BINARY_DIR}/vitralConfigure.lock" GUARD PROCESS
     RESULT_VARIABLE _VITRAL_LOCKED TIMEOUT 900)
if(_VITRAL_LOCKED)
  message(FATAL_ERROR
    "Another configuration of ${CMAKE_BINARY_DIR} has not finished: ${_VITRAL_LOCKED}")
endif()

project(vitral_cpp LANGUAGES CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

if(POLICY CMP0072)
  cmake_policy(SET CMP0072 NEW)
endif()

if(UNIX AND NOT APPLE)
  set(OpenGL_GL_PREFERENCE GLVND)
endif()

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  add_compile_options(
    "$<$<CONFIG:Release>:-O3>"
    "$<$<CONFIG:RelWithDebInfo>:-O3>"
    "$<$<CONFIG:MinSizeRel>:-O2>")
endif()

if(APPLE)
  # Sanitize stale CLT SDK paths that may leak from environment/toolchain cache.
  set(_STALE_FRAMEWORK_DIR "/Library/Developer/CommandLineTools/SDKs/MacOSX14.sdk/System/Library/Frameworks")
  foreach(_var
      CMAKE_EXE_LINKER_FLAGS
      CMAKE_SHARED_LINKER_FLAGS
      CMAKE_MODULE_LINKER_FLAGS
      CMAKE_EXE_LINKER_FLAGS_DEBUG
      CMAKE_EXE_LINKER_FLAGS_RELEASE
      CMAKE_SHARED_LINKER_FLAGS_DEBUG
      CMAKE_SHARED_LINKER_FLAGS_RELEASE
      CMAKE_MODULE_LINKER_FLAGS_DEBUG
      CMAKE_MODULE_LINKER_FLAGS_RELEASE)
    if(DEFINED ${_var})
      string(REPLACE "-F${_STALE_FRAMEWORK_DIR}" "" ${_var} "${${_var}}")
      string(REPLACE "${_STALE_FRAMEWORK_DIR}" "" ${_var} "${${_var}}")
    endif()
  endforeach()

  # Prefer the active SDK path from xcrun when available.
  execute_process(
    COMMAND xcrun --sdk macosx --show-sdk-path
    OUTPUT_VARIABLE _ACTIVE_MACOS_SDK
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET)
  if(_ACTIVE_MACOS_SDK AND EXISTS "${_ACTIVE_MACOS_SDK}")
    set(CMAKE_OSX_SYSROOT "${_ACTIVE_MACOS_SDK}" CACHE PATH "macOS SDK root" FORCE)
  endif()
endif()

include(CTest)
enable_testing()

find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
  # The Xt layer uses neither Athena nor Motif, and they never use each other
  add_test(NAME xt_layers
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/../scripts/checkXtLayers.py
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/..)
endif()

# Widget set of the Xt GUIs, chosen when building: an executable links
# either Motif or Athena, never both (they must not share a process)
set(VITRAL_XT_WIDGET_SET "xm" CACHE STRING
    "Widget set of the Xt GUIs: xm (Motif) or xaw (Athena)")
set_property(CACHE VITRAL_XT_WIDGET_SET PROPERTY STRINGS xm xaw)
if(NOT VITRAL_XT_WIDGET_SET STREQUAL "xm" AND
   NOT VITRAL_XT_WIDGET_SET STREQUAL "xaw")
  message(FATAL_ERROR
    "VITRAL_XT_WIDGET_SET must be xm (Motif) or xaw (Athena), not "
    "'${VITRAL_XT_WIDGET_SET}'")
endif()

# Make java/lang helpers visible from every subproject target.
include_directories(${CMAKE_SOURCE_DIR}/base/src/main)

# Root controller for all C++ subprojects under cpp/
add_subdirectory(base)
add_subdirectory(glut)
add_subdirectory(glfw)
add_subdirectory(opengl1)
add_subdirectory(opengl4)
# Vulkan 1.4 layer, for Linux, Windows and macOS (over MoltenVK): needs the
# Vulkan SDK with headers 1.4 and the shader compiler glslc.
if(NOT CMAKE_VERSION VERSION_LESS 3.24)
  find_package(Vulkan QUIET COMPONENTS glslc)
else()
  find_package(Vulkan QUIET)
endif()
if(NOT (CMAKE_SYSTEM_NAME STREQUAL "Linux" OR WIN32 OR APPLE))
  message(STATUS "vitral_vulkan14 disabled: only Linux, Windows and macOS have it")
elseif(NOT Vulkan_FOUND OR NOT Vulkan_GLSLC_EXECUTABLE)
  message(STATUS "vitral_vulkan14 disabled: install the Vulkan SDK 1.4 (libvulkan-dev and glslc, or the LunarG SDK) to build it")
elseif(Vulkan_VERSION AND Vulkan_VERSION VERSION_LESS 1.4)
  message(STATUS "vitral_vulkan14 disabled: it needs the Vulkan headers 1.4 or newer, found ${Vulkan_VERSION}")
else()
  add_subdirectory(vulkan14)
endif()
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
  # Ubuntu 22.04 ships GTK 4.6.  Newer calls must be conditionally compiled
  # by the GTK presentation layer.
  pkg_check_modules(GTK4 QUIET gtk4>=4.6)
endif()
if(GTK4_FOUND)
  add_subdirectory(gtk4)
else()
  message(STATUS "vitral_gtk4 disabled: install GTK 4.6 development files (brew install gtk4 pkg-config) to build it")
endif()
# Native window, keyboard and message box of macOS. It goes before xlib, so
# that it is the target vitral_window of the platform.
if(APPLE)
  add_subdirectory(cocoa)
endif()
# Xlib layer (input events, keyboard, native window and the backend of the
# framebuffer GUI): needs libX11 (XQuartz on macOS), and XRandR, XInput 2 and
# XCB for the window. The Xt layer is built over it.
find_package(X11 QUIET)
if(X11_FOUND)
  add_subdirectory(xlib)
else()
  message(STATUS "vitral_xlib disabled: install the Xlib development files to build it")
endif()
# Xt is the GUI of the X Window System: not available on macOS (XQuartz
# lacks the OpenGL 4 GLX the applications using it need) nor Windows. Only
# the chosen widget set over it is built.
if(UNIX AND NOT APPLE)
  add_subdirectory(xt)
  add_subdirectory(${VITRAL_XT_WIDGET_SET})
endif()
# Sound backends of the base library (vsdk/toolkit/media/sound), one per
# platform: the target vitral_audio is the one of this platform.
if(APPLE)
  add_subdirectory(coreaudio)
elseif(UNIX)
  find_package(ALSA QUIET)
  if(ALSA_FOUND)
    add_subdirectory(alsa)
  else()
    message(STATUS "vitral_alsa disabled: install the ALSA development files (libasound2-dev) to build it")
  endif()
  # OSS is the sound of the BSDs and of the minimalistic kernel; on Linux it is only built, after ALSA.
  include(CheckIncludeFileCXX)
  check_include_file_cxx(sys/soundcard.h VITRAL_HAVE_SOUNDCARD_H)
  if(VITRAL_HAVE_SOUNDCARD_H)
    add_subdirectory(oss)
  endif()
endif()
# Decoders of compressed sounds and videos, one library for each one
if(PkgConfig_FOUND)
  pkg_check_modules(MPG123 QUIET libmpg123)
  pkg_check_modules(VORBIS QUIET vorbis ogg)
  pkg_check_modules(AVCODEC QUIET libavcodec libavutil)
endif()
if(MPG123_FOUND)
  add_subdirectory(mpg123)
else()
  message(STATUS "vitral_mpg123 disabled: install the development files of libmpg123 (libmpg123-dev) to build it")
endif()
if(VORBIS_FOUND)
  add_subdirectory(vorbis)
else()
  message(STATUS "vitral_vorbis disabled: install the development files of libvorbis (libvorbis-dev) to build it")
endif()
if(AVCODEC_FOUND)
  add_subdirectory(avcodec)
else()
  message(STATUS "vitral_avcodec disabled: install the development files of FFmpeg (libavcodec-dev) to build it")
endif()
# The programs built in other trees (the variants of the Scene Editor, the
# tools that need OpenCV, a program configured from its own folder, and the
# projects built on Vitral) import the libraries of this tree, so every
# program uses the one file of each library, in the build folder of its
# module (cmake/vitralSharedLibraries.cmake). The Xt libraries are left out:
# the variants of the Scene Editor build theirs.
set(VITRAL_EXPORTS_DIR "${CMAKE_BINARY_DIR}/vitralExports")
foreach(_module base glfw glut opengl1 opengl4 vulkan14 xlib cocoa alsa oss coreaudio mpg123 vorbis avcodec)
  if(TARGET vitral_${_module})
    export(TARGETS vitral_${_module} FILE "${VITRAL_EXPORTS_DIR}/vitral_${_module}.cmake")
  endif()
endforeach()
# vitral_audio and vitral_window: the sound and the window libraries of the
# platform, aliases of one of the libraries above
foreach(_alias audio window)
  if(TARGET vitral_${_alias})
    get_target_property(_VITRAL_ALIASED vitral_${_alias} ALIASED_TARGET)
    file(WRITE "${VITRAL_EXPORTS_DIR}/vitral_${_alias}.cmake"
      "include(\"\${CMAKE_CURRENT_LIST_DIR}/${_VITRAL_ALIASED}.cmake\")\n"
      "set_target_properties(${_VITRAL_ALIASED} PROPERTIES IMPORTED_GLOBAL TRUE)\n"
      "if(NOT TARGET vitral_${_alias})\n"
      "    add_library(vitral_${_alias} ALIAS ${_VITRAL_ALIASED})\n"
      "endif()\n")
  endif()
endforeach()

add_subdirectory(testsuite)

# Build the libraries and unit tests without compiling the interactive demos.
if(VITRAL_BUILD_TESTS)
  add_custom_target(vitral_unit_tests)
  foreach(_module base glut glfw opengl1 opengl4 vulkan14 gtk4 xt xm xaw xlib cocoa alsa oss coreaudio mpg123 vorbis avcodec)
    if(TARGET vitral_${_module})
      add_dependencies(vitral_unit_tests vitral_${_module})
      # Instrumented and ordinary builds must not overwrite each other's
      # shared libraries in the source tree.
      if(VITRAL_COVERAGE)
        set_target_properties(vitral_${_module} PROPERTIES
          LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
          RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
      endif()
    endif()
    if(TARGET vitral_${_module}_tests)
      add_dependencies(vitral_unit_tests vitral_${_module}_tests)
    endif()
    if(TARGET vitral_${_module}_display_tests)
      add_dependencies(vitral_unit_tests vitral_${_module}_display_tests)
    endif()
  endforeach()
  if(TARGET sketchpad_environment_tests)
    add_dependencies(vitral_unit_tests sketchpad_environment_tests)
  endif()
  if(TARGET sketchpad_output_tests)
    add_dependencies(vitral_unit_tests sketchpad_output_tests)
  endif()
  if(TARGET vitral_opengl4_context_tests)
    add_dependencies(vitral_unit_tests vitral_opengl4_context_tests)
  endif()
  if(TARGET vitral_opengl1_context_tests)
    add_dependencies(vitral_unit_tests vitral_opengl1_context_tests)
  endif()
  if(VITRAL_SLOW_TESTS AND TARGET vitral_base_slow_tests)
    add_dependencies(vitral_unit_tests vitral_base_slow_tests)
  endif()
endif()
