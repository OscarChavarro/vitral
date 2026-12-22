cmake_minimum_required(VERSION 3.16)
project(AudioNoteSynth CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")

set(BUILD_NOTE_SYNTH TRUE)

# The libraries of the shared tree cpp/build: never a copy of them
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/vitralSharedLibraries.cmake")
vitral_use_shared_libraries(base)

# vitral_audio is the sound library of the platform: ALSA or Core Audio
if(BUILD_NOTE_SYNTH AND NOT TARGET vitral_audio)
  if(EXISTS "${VITRAL_SHARED_BUILD_DIR}/vitralExports/vitral_audio.cmake")
    vitral_use_shared_libraries(audio)
  else()
    set(BUILD_NOTE_SYNTH FALSE)
  endif()
endif()

if(BUILD_NOTE_SYNTH)
  add_executable(AudioNoteSynth
  src/AudioNoteSynth.cpp
  src/AudioNoteSynthOptions.cpp
  src/NoteSynthesizer.cpp
)

  target_include_directories(AudioNoteSynth PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/src"
    "${CMAKE_CURRENT_LIST_DIR}/../../../base/src"
    "${CMAKE_CURRENT_LIST_DIR}/../../../base/src/main"
  )

  target_link_libraries(AudioNoteSynth PRIVATE vitral_audio vitral_base)

  if(APPLE)
    target_compile_definitions(AudioNoteSynth PRIVATE GL_SILENCE_DEPRECATION)
    set(VITRAL_CODESIGN_IDENTITY "$ENV{VITRAL_CODESIGN_IDENTITY}")
    if(VITRAL_CODESIGN_IDENTITY STREQUAL "")
      set(VITRAL_CODESIGN_IDENTITY "-")
    endif()
    add_custom_command(
      TARGET AudioNoteSynth
      POST_BUILD
      COMMAND /usr/bin/codesign --force --sign "${VITRAL_CODESIGN_IDENTITY}" --timestamp=none $<TARGET_FILE:AudioNoteSynth>
      VERBATIM
      COMMENT "Code-signing AudioNoteSynth (${VITRAL_CODESIGN_IDENTITY})")
  endif()
else()
  message(STATUS "AudioNoteSynth skipped due to missing dependencies")
endif()
