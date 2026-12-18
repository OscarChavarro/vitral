cmake_minimum_required(VERSION 3.10)
project(DoomExample CXX)

# A window that shows the maps of a WAD file of the Doom engine with the OpenGL 4 renderers, where the player walks
# on them without a game (DoomSceneWalker): no weapons, the doors do not open, and only the one sided walls stop the
# player. VITRAL has no WAD files: copy yours to etc/wad.

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")

find_package(glfw3 REQUIRED)
find_package(OpenGL REQUIRED)

set(VITRAL_BASE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../base")
set(VITRAL_GLFW_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../glfw")
set(VITRAL_OPENGL4_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../opengl4")

if(NOT TARGET vitral_base)
    set(VITRAL_BUILD_TESTS OFF CACHE BOOL "Build Vitral tests" FORCE)
    add_subdirectory("${VITRAL_BASE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/vitral_base")
endif()
if(NOT TARGET vitral_glfw)
    add_subdirectory("${VITRAL_GLFW_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/vitral_glfw")
endif()
if(NOT TARGET vitral_opengl4)
    add_subdirectory("${VITRAL_OPENGL4_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/vitral_opengl4")
endif()

# vitral_audio is the sound library of the platform (ALSA, Core Audio or OSS).
# Without one the sounds of the WAD are played in silence.
if(NOT TARGET vitral_audio)
    if(APPLE)
        add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../../coreaudio" "${CMAKE_CURRENT_BINARY_DIR}/vitral_coreaudio")
    else()
        find_package(ALSA QUIET)
        if(ALSA_FOUND)
            add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../../alsa" "${CMAKE_CURRENT_BINARY_DIR}/vitral_alsa")
        endif()
    endif()
endif()

add_executable(DoomExample
    src/DoomExample.cpp
    src/options/DoomExampleOptions.cpp
    src/viewer/DoomMapLeafViewer.cpp
    src/viewer/DoomMapLineSegmentViewer.cpp
    src/viewer/DoomMapBlockGridViewer.cpp
    src/viewer/DoomMapLineViewer.cpp
    src/viewer/DoomMapScene.cpp
    src/viewer/DoomMapNodeViewer.cpp
    src/viewer/DoomMapSectorReachViewer.cpp
    src/viewer/DoomMapSectorViewer.cpp
    src/viewer/DoomMapThingViewer.cpp
    src/viewer/DoomMapVertexViewer.cpp
    src/viewer/DoomMapViewer.cpp
    src/viewer/DoomSoundBar.cpp
)

target_include_directories(DoomExample PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/src"
    "${VITRAL_BASE_DIR}/src/main"
    "${VITRAL_GLFW_DIR}/src/main"
    "${VITRAL_OPENGL4_DIR}/src/main"
    "${VITRAL_OPENGL4_DIR}/src/glad/include"
)

target_link_libraries(DoomExample PRIVATE
    glfw
    OpenGL::GL
    vitral_base
    vitral_glfw
    vitral_opengl4
)

if(TARGET vitral_audio)
    target_link_libraries(DoomExample PRIVATE vitral_audio)
    target_compile_definitions(DoomExample PRIVATE VITRAL_DOOM_EXAMPLE_HAS_AUDIO)
endif()

if(APPLE)
    target_compile_definitions(DoomExample PRIVATE GL_SILENCE_DEPRECATION)
endif()
