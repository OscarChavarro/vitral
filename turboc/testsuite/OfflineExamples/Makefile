# Makefile of the offline examples for legacy toolchains without CMake
# (e.g. GNU make 3.75 and gcc 2.7.2 on Debian 1.1). It mirrors the
# CMakeLists.txt files of the examples: keep both in sync.
#
# Links against the static base library (../../base/build/libvitral_base.a,
# built by `make` in ../../base), with the options of ../../legacy.mk. Each
# executable is written to the build/ folder of its example, so it can be
# run from there with run.sh.

VITRAL_DIR = ../..
include $(VITRAL_DIR)/legacy.mk

LIBS = $(BASE_LINK) $(SYSTEM_LIBS)

CXXFLAGS = $(OPTIMIZATION) $(WARNINGS) $(LEGACY_CXXFLAGS) $(EXTRA_CXXFLAGS) \
    $(BASE_INCLUDES) $(DEFINES)

PROGRAMS = \
    AlgebraicExpressionExample/build/AlgebraicExpressionExample \
    ImageOfflineExample/build/ImageOfflineExample \
    PolygonTriangulation/build/triangulatePolygon2D \
    Rasterizer2DExample/build/Rasterizer2DExample \
    RaytracingOfflineExample/build/RaytracingOfflineExample \
    WireframeOfflineExample/build/WireframeOfflineExample

POLYGON_TRIANGULATION_OBJECTS = \
    buildmk/PolygonTriangulation/src/triangulatePolygon2D.o \
    buildmk/PolygonTriangulation/src/ErrorReporter.o \
    buildmk/PolygonTriangulation/src/io/ImageExporter.o \
    buildmk/PolygonTriangulation/src/io/PolygonReader.o \
    buildmk/PolygonTriangulation/src/io/TriangulationPrinter.o \
    buildmk/PolygonTriangulation/src/model/PolygonModel.o \
    buildmk/PolygonTriangulation/src/model/PolygonTriangulationQuality.o \
    buildmk/PolygonTriangulation/src/model/RenderTransform.o \
    buildmk/PolygonTriangulation/src/options/CommandLineOptions.o \
    buildmk/PolygonTriangulation/src/options/PolygonTriangulationOptions.o \
    buildmk/PolygonTriangulation/src/options/TriangulatorFactory.o \
    buildmk/PolygonTriangulation/src/render/ConstraintRasterizer.o \
    buildmk/PolygonTriangulation/src/render/PolygonRasterizer.o \
    buildmk/PolygonTriangulation/src/render/TriangleRasterizer.o \
    buildmk/PolygonTriangulation/src/render/TriangulationImageRenderer.o

IMAGE_OBJECTS = \
    buildmk/ImageOfflineExample/src/ImageOfflineExample.o \
    buildmk/ImageOfflineExample/src/ImageOfflineOptions.o

RASTERIZER_OBJECTS = \
    buildmk/Rasterizer2DExample/src/Rasterizer2DExample.o \
    buildmk/Rasterizer2DExample/src/Rasterizer2DOptions.o

WIREFRAME_OBJECTS = \
    buildmk/WireframeOfflineExample/src/WireframeOfflineExample.o \
    buildmk/WireframeOfflineExample/src/WireframeOfflineOptions.o

RAYTRACING_OBJECTS = \
    buildmk/RaytracingOfflineExample/src/RaytracerSimple.o \
    buildmk/RaytracingOfflineExample/src/RaytracingOfflineOptions.o \
    buildmk/RaytracingOfflineExample/src/ImageExporter.o

all: $(PROGRAMS)

AlgebraicExpressionExample/build/AlgebraicExpressionExample: \
    buildmk/AlgebraicExpressionExample/src/AlgebraicExpressionExample.o \
    $(BASE_LIBRARY)
	@mkdir -p $(dir $@)
	$(CXX) $(LEGACY_LDFLAGS) -o $@ $< $(LIBS) $(EXTRA_LIBS)

ImageOfflineExample/build/ImageOfflineExample: \
    $(IMAGE_OBJECTS) $(BASE_LIBRARY)
	@mkdir -p $(dir $@)
	$(CXX) $(LEGACY_LDFLAGS) -o $@ $(IMAGE_OBJECTS) $(LIBS) $(EXTRA_LIBS)

PolygonTriangulation/build/triangulatePolygon2D: \
    $(POLYGON_TRIANGULATION_OBJECTS) $(BASE_LIBRARY)
	@mkdir -p $(dir $@)
	$(CXX) $(LEGACY_LDFLAGS) -o $@ $(POLYGON_TRIANGULATION_OBJECTS) $(LIBS) $(EXTRA_LIBS)

Rasterizer2DExample/build/Rasterizer2DExample: \
    $(RASTERIZER_OBJECTS) $(BASE_LIBRARY)
	@mkdir -p $(dir $@)
	$(CXX) $(LEGACY_LDFLAGS) -o $@ $(RASTERIZER_OBJECTS) $(LIBS) $(EXTRA_LIBS)

RaytracingOfflineExample/build/RaytracingOfflineExample: \
    $(RAYTRACING_OBJECTS) $(BASE_LIBRARY)
	@mkdir -p $(dir $@)
	$(CXX) $(LEGACY_LDFLAGS) -o $@ $(RAYTRACING_OBJECTS) $(LIBS) $(EXTRA_LIBS)

WireframeOfflineExample/build/WireframeOfflineExample: \
    $(WIREFRAME_OBJECTS) $(BASE_LIBRARY)
	@mkdir -p $(dir $@)
	$(CXX) $(LEGACY_LDFLAGS) -o $@ $(WIREFRAME_OBJECTS) $(LIBS) $(EXTRA_LIBS)

buildmk/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -I$(firstword $(subst /, ,$*))/src -c $< -o $@

clean:
	rm -rf buildmk $(PROGRAMS)

.PHONY: all clean
