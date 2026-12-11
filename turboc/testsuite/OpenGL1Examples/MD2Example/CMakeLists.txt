# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

# Part of testsuite/OpenGL1Examples/CMakeLists.txt (CMake 2.4 syntax)
set(EXECUTABLE_OUTPUT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/build")
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)

add_executable(Md2MeshExample
    src/Md2MeshExample.cpp
    src/gui/KeyboardInteractionTechniques.cpp
    src/io/NdjsonFilePersistenceEventSink.cpp
    src/model/DebuggerModel.cpp
    src/options/Md2ExampleOptions.cpp
    src/options/TextPairOption.cpp
    src/render/OpenGL1DebuggerHudRenderer.cpp
    src/render/OpenGL1DebuggerRenderer.cpp
    src/render/OpenGL1Md2ViewerSelectionRenderer.cpp
    src/viewer/Md2AssetViewer.cpp
)

target_link_libraries(Md2MeshExample ${VITRAL_OPENGL1_EXAMPLES_LIBRARIES})
