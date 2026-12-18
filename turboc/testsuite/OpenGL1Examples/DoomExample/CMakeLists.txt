# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

# A window that shows the maps of a WAD file of the Doom engine with the
# OpenGL 1 renderers, where the player walks on them without a game
# (DoomSceneWalker): no weapons, the doors do not open, and only the one sided
# walls stop the player. VITRAL has no WAD files: copy yours to etc/wad.

# Part of testsuite/OpenGL1Examples/CMakeLists.txt (CMake 2.4 syntax)
set(EXECUTABLE_OUTPUT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/build")
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)

add_executable(DoomExample
    src/DoomExample.cpp
    src/options/DoomExampleOptions.cpp
    src/viewer/DoomMapScene.cpp
    src/viewer/DoomMapBlockGridViewer.cpp
    src/viewer/DoomMapLineViewer.cpp
    src/viewer/DoomMapLeafViewer.cpp
    src/viewer/DoomMapLineSegmentViewer.cpp
    src/viewer/DoomMapNodeViewer.cpp
    src/viewer/DoomMapSectorReachViewer.cpp
    src/viewer/DoomMapSectorViewer.cpp
    src/viewer/DoomMapThingViewer.cpp
    src/viewer/DoomMapVertexViewer.cpp
    src/viewer/DoomMapViewer.cpp
    src/viewer/DoomSoundBar.cpp
)

target_link_libraries(DoomExample ${VITRAL_OPENGL1_EXAMPLES_LIBRARIES})
