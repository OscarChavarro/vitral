cmake_minimum_required(VERSION 3.16)
project(SoundPlayerExample CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")

set(BUILD_SOUND_EXAMPLE TRUE)

if(NOT TARGET vitral_base)
  get_filename_component(VITRAL_BASE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../base" ABSOLUTE)
  if(EXISTS "${VITRAL_BASE_DIR}/CMakeLists.txt")
    add_subdirectory("${VITRAL_BASE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/vitral_base")
  else()
    message(WARNING "vitral_base not found at ${VITRAL_BASE_DIR}. SoundPlayerExample will be skipped.")
    set(BUILD_SOUND_EXAMPLE FALSE)
  endif()
endif()

# vitral_audio is the sound library of the platform: ALSA or Core Audio
if(BUILD_SOUND_EXAMPLE AND NOT TARGET vitral_audio)
  if(APPLE)
    set(VITRAL_AUDIO_MODULE coreaudio)
  else()
    set(VITRAL_AUDIO_MODULE alsa)
    find_package(ALSA QUIET)
  endif()
  if(APPLE OR ALSA_FOUND)
    get_filename_component(VITRAL_AUDIO_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../${VITRAL_AUDIO_MODULE}" ABSOLUTE)
    add_subdirectory("${VITRAL_AUDIO_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/vitral_${VITRAL_AUDIO_MODULE}")
  else()
    set(BUILD_SOUND_EXAMPLE FALSE)
  endif()
endif()

if(BUILD_SOUND_EXAMPLE)
  add_executable(SoundPlayerExample
  src/SoundPlayerExample.cpp
  src/SoundPlayerOptions.cpp
)

  target_include_directories(SoundPlayerExample PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/src"
    "${CMAKE_CURRENT_LIST_DIR}/../../../base/src"
    "${CMAKE_CURRENT_LIST_DIR}/../../../base/src/main"
  )

  target_link_libraries(SoundPlayerExample PRIVATE vitral_audio vitral_base)

  if(APPLE)
    target_compile_definitions(SoundPlayerExample PRIVATE GL_SILENCE_DEPRECATION)
    set(VITRAL_CODESIGN_IDENTITY "$ENV{VITRAL_CODESIGN_IDENTITY}")
    if(VITRAL_CODESIGN_IDENTITY STREQUAL "")
      set(VITRAL_CODESIGN_IDENTITY "-")
    endif()
    add_custom_command(
      TARGET SoundPlayerExample
      POST_BUILD
      COMMAND /usr/bin/codesign --force --sign "${VITRAL_CODESIGN_IDENTITY}" --timestamp=none $<TARGET_FILE:SoundPlayerExample>
      VERBATIM
      COMMENT "Code-signing SoundPlayerExample (${VITRAL_CODESIGN_IDENTITY})")
  endif()
else()
  message(STATUS "SoundPlayerExample skipped due to missing dependencies")
endif()
