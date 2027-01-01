cmake_minimum_required(VERSION 3.10)
# C, for the glad loader
project(vitral_opengl4 C CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")

find_package(OpenGL REQUIRED)

add_library(vitral_opengl4 SHARED
    src/glad/src/gl.c
    src/main/vsdk/toolkit/render/opengl4/OpenGL4Loader.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4Renderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4ColoredPrimitiveRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4GeometryRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/curve/OpenGL4NurbsCurveRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/curve/OpenGL4ParametricCurveRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/surface/OpenGL4FunctionalExplicitSurfaceRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/surface/OpenGL4InfinitePlaneRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/surface/OpenGL4Md2MeshRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/surface/OpenGL4ParametricBiCubicPatchRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/surface/OpenGL4QuadMeshRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/surface/OpenGL4SubdividedBezierPatchRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/surface/OpenGL4TriangleMeshGroupRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/surface/OpenGL4TriangleMeshRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/surface/OpenGL4TriangleStripMeshRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/volume/OpenGL4BoxRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/volume/OpenGL4ConeRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/volume/OpenGL4HeightFieldSolidRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/volume/OpenGL4ImplicitSolidRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/volume/OpenGL4PlanarHalfSpaceRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/volume/OpenGL4QuadricSurfaceRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/volume/OpenGL4TorusRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/volume/OpenGL4TubeRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/volume/OpenGL4PrismRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/volume/OpenGL4VolumeRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/volume/OpenGL4VoxelVolumeRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4SimpleMaterialRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4ShaderProgramUtil.cpp
    src/main/vsdk/toolkit/render/opengl4/volume/polyhedralBoundedSolid/OpenGL4PolyhedralBoundedSolidRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/volume/polyhedralBoundedSolid/OpenGL4PolyhedralBoundedSolidDebugRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4LabelCanvas.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4MeshBuilder.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4MeshRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4RendererConfigurationShaderSelector.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4BackgroundRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4FrameBufferReader.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4MinMaxRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4SelectionCornersRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4ViewportWindow.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4ViewportSetRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4LineRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4ShaderUniforms.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4IlluminationUniforms.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4CameraRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4MatrixRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4ImageRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4ImageUploader.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4Texture.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4SolidTextureRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4ColorDepthImageRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4RGBColorPaletteRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4DoomColorMapRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4DoomLineSideElevationRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4DoomBspLeafRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4DoomBspLineSegmentElevationRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4DoomSectorReachPairRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4DoomLineBlockGridRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4DoomBspNodeRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4DoomSectorFlatsRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4DoomPictureRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4DoomTextureCompositionRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4DoomTextureLumpRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4MediaPlayerBarRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4DoomMapLineRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4DoomMapThingRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4DoomMapThingViewerRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4DoomMapVertexRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4VgaTextScreenDumpRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4RGBImageUncompressedRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4RGBAImageUncompressedRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4RGBAImageCompressedRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4LightRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/volume/OpenGL4ArrowRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/gizmo/OpenGL4CameraControlGizmoRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/gizmo/OpenGL4Gizmo2DDrawListRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/gizmo/OpenGL4Gizmo3DDrawListRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/gizmo/OpenGL4RayGizmoRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/surface/polygon/OpenGL4Polygon2DRenderer.cpp
    src/main/vsdk/toolkit/fixtures/OpenGL4SimpleCorridorSample.cpp
    src/main/vsdk/toolkit/render/opengl4/volume/OpenGL4SphereRenderer.cpp
    # The worlds of the Doom engine
    src/main/vsdk/toolkit/render/opengl4/OpenGL4ChainedRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/OpenGL4CubeMapBackgroundRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/doom/OpenGL4DoomCeilingRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/doom/OpenGL4DoomFlatRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/doom/OpenGL4DoomFloorRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/doom/OpenGL4DoomImageRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/doom/OpenGL4DoomRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/doom/OpenGL4DoomSurfaceRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/doom/OpenGL4DoomSurfaceListRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/doom/OpenGL4DoomWallOutlineRenderer.cpp
    src/main/vsdk/toolkit/render/opengl4/doom/OpenGL4DoomWallRenderer.cpp
)

target_include_directories(vitral_opengl4 PUBLIC src/main)
target_include_directories(vitral_opengl4 PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../base/src/main)
# The OpenGL functions are loaded by glad (see src/glad/README.md), once the
# application has a context (see OpenGL4Loader)
target_include_directories(vitral_opengl4 SYSTEM PUBLIC src/glad/include)
set_target_properties(vitral_opengl4 PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(vitral_opengl4 PUBLIC OpenGL::GL OpenGL::GLU)
target_link_libraries(vitral_opengl4 PRIVATE vitral_base)

if(APPLE)
    target_compile_definitions(vitral_opengl4 PRIVATE GL_SILENCE_DEPRECATION)
endif()

if(VITRAL_BUILD_TESTS AND TARGET GTest::gtest_main)
    add_executable(vitral_opengl4_tests src/test/OpenGL4MeshBuilderTest.cpp
        src/test/OpenGL4TriangleMeshRendererTest.cpp src/test/OpenGL4PrimitiveMeshTest.cpp)
    target_link_libraries(vitral_opengl4_tests PRIVATE vitral_opengl4 vitral_base GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(vitral_opengl4_tests)
    find_package(glfw3 QUIET)
    if(TARGET glfw)
        add_executable(vitral_opengl4_context_tests src/test/OpenGL4ContextTest.cpp)
        target_link_libraries(vitral_opengl4_context_tests PRIVATE vitral_opengl4 vitral_base glfw GTest::gtest_main)
        set(_context_dir "${CMAKE_CURRENT_BINARY_DIR}/context-test")
        file(COPY "${CMAKE_CURRENT_LIST_DIR}/../../etc/glslShaders"
            DESTINATION "${_context_dir}/etc")
        file(COPY src/test/shaders/ DESTINATION "${_context_dir}/etc/glslShaders")
        gtest_discover_tests(vitral_opengl4_context_tests
            WORKING_DIRECTORY "${_context_dir}" PROPERTIES LABELS graphics)
    endif()
endif()
