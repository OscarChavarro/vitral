# Makefile of vitral_opengl1 (the OpenGL 1.x renderers of the toolkit) for
# legacy toolchains without CMake (e.g. GNU make 3.75 and gcc 2.7.2 on
# Debian 1.1). It mirrors the VITRAL_OPENGL1_SOURCES list of CMakeLists.txt:
# keep both in sync.
#
# The library is built as a static archive in build/libvitral_opengl1.a, with
# the objects in buildmk/. The options are the ones of ../legacy.mk.

VITRAL_DIR = ..
include $(VITRAL_DIR)/legacy.mk

CXXFLAGS = $(OPTIMIZATION) $(WARNINGS) $(LEGACY_CXXFLAGS) $(EXTRA_CXXFLAGS) \
    -Isrc/main $(BASE_INCLUDES) $(GL_INCLUDES) $(X11_INCLUDES) $(DEFINES)

SOURCES = \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1Loader.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1MatrixState.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1Renderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1ColoredPrimitiveRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1GeometryRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/curve/OpenGL1NurbsCurveRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1MeshBuilder.cpp \
    src/main/vsdk/toolkit/render/opengl1/volume/OpenGL1PlanarHalfSpaceRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/volume/OpenGL1PrismRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/volume/OpenGL1VolumeRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1MeshRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/surface/OpenGL1Md2MeshRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1RendererConfigurationStateSelector.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1BackgroundRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1FrameBufferReader.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1MinMaxRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1SelectionCornersRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1ViewportWindow.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1ViewportSetRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1LineRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1CameraRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1MatrixRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1ImageRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1ColorDepthImageRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomBspLeafRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomBspLineSegmentElevationRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomBspNodeRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomColorMapRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomLineBlockGridRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomLineSideElevationRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomMapLineRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomMapThingRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomMapThingViewerRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomMapVertexRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomSectorFlatsRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomSectorReachPairRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomPictureRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomTextureCompositionRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1DoomTextureLumpRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1MediaPlayerBarRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1RGBColorPaletteRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1VgaTextScreenDumpRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1RGBImageUncompressedRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1RGBAImageUncompressedRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1RGBAImageCompressedRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1LightRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1ArrowRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/gizmo/OpenGL1RayGizmoRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/gizmo/OpenGL1CameraControlGizmoRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo2DDrawListRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo3DDrawListRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1Polygon2DRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1GluTessellator.cpp \
    src/main/vsdk/toolkit/fixtures/OpenGL1SimpleCorridorSample.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1SphereRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1ChainedRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/OpenGL1CubeMapBackgroundRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/doom/OpenGL1DoomCeilingRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/doom/OpenGL1DoomFlatRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/doom/OpenGL1DoomFloorRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/doom/OpenGL1DoomImageRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/doom/OpenGL1DoomRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/doom/OpenGL1DoomSurfaceListRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/doom/OpenGL1DoomSurfaceRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/doom/OpenGL1DoomWallOutlineRenderer.cpp \
    src/main/vsdk/toolkit/render/opengl1/doom/OpenGL1DoomWallRenderer.cpp

OBJECTS = $(patsubst %.cpp,buildmk/%.o,$(SOURCES))
LIBRARY = build/libvitral_opengl1.a

all: $(LIBRARY)

$(LIBRARY): $(OBJECTS)
	@mkdir -p build
	rm -f $@
	$(AR) rc $@ $(OBJECTS)
	$(RANLIB) $@

buildmk/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf buildmk $(LIBRARY)

.PHONY: all clean
