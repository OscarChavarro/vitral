# 2.4 is still the minimum (legacy toolchains); CMake 3.12 and later also
# take the policies up to 3.5 (older versions ignore the "...3.5" part)
cmake_minimum_required(VERSION 2.4...3.5)
# C is enabled because FindOpenGL/FindX11 run C checks in CMake 2.4
project(vitral_opengl1_turboc C CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

# Legacy C++98 port: must build with old toolchains (e.g. CMake 2.4 and
# g++ 4.1 on Ubuntu 7.04), so only CMake 2.4 commands are used here.
# Requires base/build/libvitral_base (build base first, see scripts/compile.sh)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++98 -Wall")

set(LIBRARY_OUTPUT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/build")
set(VITRAL_BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../base")

# The legacy libGL, as FindOpenGL chooses when its policy CMP0072 is not set
set(OpenGL_GL_PREFERENCE LEGACY)
find_package(OpenGL)
if(NOT OPENGL_FOUND)
    message(FATAL_ERROR "OpenGL library not found")
endif(NOT OPENGL_FOUND)

# OpenGL 1.2 fixed function pipeline: no shaders and no loader, the functions
# used are exported by the system OpenGL library (see OpenGL1Api.h)
set(VITRAL_OPENGL1_SOURCES
    src/main/vsdk/toolkit/render/opengl1/OpenGL1Loader.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1MatrixState.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1Renderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1ColoredPrimitiveRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1GeometryRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/curve/OpenGL1NurbsCurveRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1MeshBuilder.cpp
    src/main/vsdk/toolkit/render/opengl1/volume/OpenGL1PlanarHalfSpaceRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/volume/OpenGL1PrismRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/volume/OpenGL1VolumeRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1MeshRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/surface/OpenGL1Md2MeshRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1RendererConfigurationStateSelector.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1BackgroundRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1FrameBufferReader.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1MinMaxRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1SelectionCornersRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1ViewportWindow.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1ViewportSetRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1LineRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1CameraRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1MatrixRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1ImageRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1ColorDepthImageRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomBspLeafRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomBspLineSegmentElevationRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomBspNodeRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomColorMapRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomLineBlockGridRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomLineSideElevationRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomMapLineRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomMapThingRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomMapThingViewerRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomMapVertexRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomSectorFlatsRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomSectorReachPairRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomPictureRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomTextureCompositionRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomTextureLumpRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1MediaPlayerBarRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1RGBColorPaletteRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1VgaTextScreenDumpRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1RGBImageUncompressedRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1RGBAImageUncompressedRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1RGBAImageCompressedRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1LightRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1ArrowRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/gizmo/OpenGL1RayGizmoRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/gizmo/OpenGL1CameraControlGizmoRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo2DDrawListRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo3DDrawListRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1Polygon2DRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1GluTessellator.cpp
    src/main/vsdk/toolkit/fixtures/OpenGL1SimpleCorridorSample.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1SphereRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1ChainedRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/OpenGL1CubeMapBackgroundRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/doom/OpenGL1DoomCeilingRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/doom/OpenGL1DoomFlatRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/doom/OpenGL1DoomFloorRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/doom/OpenGL1DoomImageRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/doom/OpenGL1DoomRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/doom/OpenGL1DoomSurfaceListRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/doom/OpenGL1DoomSurfaceRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/doom/OpenGL1DoomWallOutlineRenderer.cpp
    src/main/vsdk/toolkit/render/opengl1/doom/OpenGL1DoomWallRenderer.cpp
)

include_directories(src/main ${VITRAL_BASE_DIR}/src ${VITRAL_BASE_DIR}/src/main
    ${OPENGL_INCLUDE_DIR})
link_directories(${VITRAL_BASE_DIR}/build)

if(APPLE)
    add_definitions(-DGL_SILENCE_DEPRECATION)
endif(APPLE)

add_library(vitral_opengl1 SHARED ${VITRAL_OPENGL1_SOURCES})

target_link_libraries(vitral_opengl1 vitral_base
    ${OPENGL_glu_LIBRARY} ${OPENGL_gl_LIBRARY})
