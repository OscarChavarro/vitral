#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "java/util/TreeSet.txx"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/GeometryCalligraphicExporter.h"
#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/environment/geometry/surface/ParametricBiCubicPatch.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleStripMesh.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic3DBuffer.h"

static const double TOLERANCE = 1e-9;

// Corners 0 to 3 of a unit square, and the vertex 4 at its right
static const double POSITIONS[15] = {
    0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 2, 0, 0};

static void buildTriangles(TriangleMesh &mesh, const int *indexes, int numTriangles) {
    mesh.initVertexPositionsArray(5);
    for ( int i = 0; i < 15; i++ ) {
        mesh.getVertexPositions().set(i, POSITIONS[i]);
    }
    mesh.initTriangleArrays(numTriangles);
    for ( int i = 0; i < 3*numTriangles; i++ ) {
        mesh.getTriangleIndexes().set(i, indexes[i]);
    }
}

static void flatControlNet(Vector3Dd (&net)[4][4]) {
    for ( int i = 0; i < 4; i++ ) {
        for ( int j = 0; j < 4; j++ ) {
            net[i][j] = Vector3Dd(i / 3.0, j / 3.0, 5);
        }
    }
}

// Edges of a grid of columns x rows cells, each one once
static int gridEdges(int columns, int rows) {
    return columns*(rows + 1) + rows*(columns + 1);
}

static java::String describe(const Vector3Dd &p) {
    return java::String::format("%ld,%ld,%ld", std::lround(p.x()), std::lround(p.y()), std::lround(p.z()));
}

// The lines as unordered pairs of points in order, i.e. "0,0,0 1,0,0;"
static java::String describe(const Calligraphic3DBuffer &lines) {
    java::TreeSet<java::String> set;
    for ( int i = 0; i < lines.getNumLines(); i++ ) {
        Vector3Dd p0;
        Vector3Dd p1;
        lines.get3DLine(i, p0, p1);
        const java::String a = describe(p0);
        const java::String b = describe(p1);
        set.add(a.compareTo(b) < 0 ? a + " " + b : b + " " + a);
    }
    java::String result;
    const java::ArrayList<java::String> sorted(set);
    for ( int i = 0; i < sorted.size(); i++ ) {
        result += sorted.get(i) + ";";
    }
    return result;
}

static void expectSquare(const Calligraphic3DBuffer &lines, double x, double y, double z) {
    double farthest = 0;
    for ( int i = 0; i < lines.getNumLines(); i++ ) {
        Vector3Dd p[2];
        lines.get3DLine(i, p[0], p[1]);
        for ( int j = 0; j < 2; j++ ) {
            EXPECT_NEAR(z, p[j].z(), TOLERANCE);
            farthest = std::fmax(farthest, std::fmax(std::fabs(p[j].x() - x), std::fabs(p[j].y() - y)));
        }
    }
    EXPECT_NEAR(GeometryCalligraphicExporter::INFINITE_PLANE_SIZE / 2, farthest, TOLERANCE);
}

TEST(GeometryCalligraphicExporterTest, given_twoTrianglesWithACommonEdge_when_exported_then_theEdgeIsNotRepeated) {
    // 1. Arrange
    static const int INDEXES[6] = {0, 1, 2, 0, 2, 3};
    TriangleMesh mesh;
    buildTriangles(mesh, INDEXES, 2);

    // Action
    Calligraphic3DBuffer *fromEdges = GeometryCalligraphicExporter::exportEdges(mesh);
    Calligraphic3DBuffer *fromGeometry = GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(&mesh);

    // Assert
    static const char *const EXPECTED =
        "0,0,0 0,1,0;0,0,0 1,0,0;0,0,0 1,1,0;0,1,0 1,1,0;1,0,0 1,1,0;";
    EXPECT_EQ(5, fromEdges->getNumLines());
    EXPECT_STREQ(EXPECTED, describe(*fromEdges).c_str());
    EXPECT_EQ(5, fromGeometry->getNumLines());
    EXPECT_STREQ(EXPECTED, describe(*fromGeometry).c_str());
    delete fromEdges;
    delete fromGeometry;
}

TEST(GeometryCalligraphicExporterTest, given_invalidOrRepeatedIndexes_when_exported_then_onlyTheValidEdgesAreKept) {
    // 1. Arrange
    static const int INDEXES[9] = {1, 1, 4, 0, -1, 1, 2, 3, 5};
    TriangleMesh mesh;
    buildTriangles(mesh, INDEXES, 3);

    // Action
    Calligraphic3DBuffer *lines = GeometryCalligraphicExporter::exportEdges(mesh);

    // Assert
    EXPECT_STREQ("0,0,0 1,0,0;0,1,0 1,1,0;1,0,0 2,0,0;", describe(*lines).c_str());
    EXPECT_EQ(3, lines->getNumLines());
    delete lines;
}

TEST(GeometryCalligraphicExporterTest, given_meshesWithoutData_when_exported_then_thereAreNoLines) {
    // 1. Arrange
    TriangleMesh empty;
    TriangleMesh withoutTriangles;
    withoutTriangles.initVertexPositionsArray(3);

    // Action
    Calligraphic3DBuffer *fromEmpty = GeometryCalligraphicExporter::exportEdges(empty);
    Calligraphic3DBuffer *fromPositions = GeometryCalligraphicExporter::exportEdges(withoutTriangles);

    // Assert
    EXPECT_EQ(0, fromEmpty->getNumLines());
    EXPECT_EQ(0, fromPositions->getNumLines());
    delete fromEmpty;
    delete fromPositions;
}

TEST(GeometryCalligraphicExporterTest, given_aQuadMesh_when_exported_then_thereAreNoDiagonals) {
    // 1. Arrange
    QuadMesh mesh;
    mesh.initVertexPositionsArray(4);
    for ( int i = 0; i < 12; i++ ) {
        mesh.getVertexPositions().set(i, POSITIONS[i]);
    }
    mesh.initQuadArrays(1);
    mesh.setQuadAt(0, 0, 1, 2, 3);

    // Action
    Calligraphic3DBuffer *lines = GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(&mesh);

    // Assert
    EXPECT_STREQ("0,0,0 0,1,0;0,0,0 1,0,0;0,1,0 1,1,0;1,0,0 1,1,0;", describe(*lines).c_str());
    EXPECT_EQ(4, lines->getNumLines());
    delete lines;
}

TEST(GeometryCalligraphicExporterTest, given_surfacesSampledOnAGrid_when_exported_then_theLinesAreTheOnesOfTheGrid) {
    // 1. Arrange
    Vector3Dd net[4][4];
    flatControlNet(net);
    ParametricBiCubicPatch bicubic;
    bicubic.buildBezierPatch(net);
    const int bicubicSteps = bicubic.getApproximationSteps();
    SubdividedBezierPatch subdivided(BezierPatchSubdivision::UniformGrid, 2, 2, 0.0, net);
    const int bezierSteps = GeometryCalligraphicExporter::BEZIER_PATCH_STEPS;
    FunctionalExplicitSurface functional("x*y");
    functional.setTesselationHint(3, 5);

    // Action
    Calligraphic3DBuffer *fromBicubic = GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(&bicubic);
    Calligraphic3DBuffer *fromSubdivided = GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(&subdivided);
    Calligraphic3DBuffer *fromFunctional = GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(&functional);

    // Assert
    EXPECT_EQ(gridEdges(bicubicSteps, bicubicSteps), fromBicubic->getNumLines());
    EXPECT_EQ(gridEdges(bezierSteps, bezierSteps), fromSubdivided->getNumLines());
    EXPECT_EQ(gridEdges(3, 5), fromFunctional->getNumLines());
    for ( int i = 0; i < fromSubdivided->getNumLines(); i++ ) {
        Vector3Dd p0;
        Vector3Dd p1;
        fromSubdivided->get3DLine(i, p0, p1);
        const Vector3Dd side = p1.subtract(p0);
        // Isoparametric lines of a flat patch: no diagonals
        EXPECT_NEAR(5, p0.z(), TOLERANCE);
        EXPECT_LT(std::fmin(std::fabs(side.x()), std::fabs(side.y())), TOLERANCE);
        EXPECT_GT(side.length(), 0);
    }
    delete fromBicubic;
    delete fromSubdivided;
    delete fromFunctional;
}

TEST(GeometryCalligraphicExporterTest, given_anInfinitePlane_when_exported_then_aSquareNearThePointIsShown) {
    // 1. Arrange
    InfinitePlane plane(Vector3Dd(0, 0, 1), Vector3Dd(0, 0, 3));
    InfinitePlane degenerated(0, 0, 0, 1);
    const int tiles = GeometryCalligraphicExporter::INFINITE_PLANE_TILES;

    // Action
    Calligraphic3DBuffer *atOrigin = GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(&plane);
    Calligraphic3DBuffer *atPoint =
        GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(plane, Vector3Dd(100, 40, 70));
    Calligraphic3DBuffer *none = GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(&degenerated);

    // Assert
    EXPECT_EQ(gridEdges(tiles, tiles), atOrigin->getNumLines());
    expectSquare(*atOrigin, 0, 0, 3);
    EXPECT_EQ(gridEdges(tiles, tiles), atPoint->getNumLines());
    expectSquare(*atPoint, 100, 40, 3);
    EXPECT_EQ(nullptr, none);
    delete atOrigin;
    delete atPoint;
}

TEST(GeometryCalligraphicExporterTest, given_aStripMesh_when_exported_then_hasTheEdgesOfItsTriangles) {
    // 1. Arrange
    java::ArrayList<Vertex> vertexes;
    vertexes.add(Vertex(0, 0, 0));
    vertexes.add(Vertex(1, 0, 0));
    vertexes.add(Vertex(0, 1, 0));
    vertexes.add(Vertex(1, 1, 0));
    java::ArrayList<java::ArrayList<int> > indexes;
    java::ArrayList<int> strip;
    for ( int i = 0; i < 4; i++ ) {
        strip.add(i);
    }
    indexes.add(strip);
    TriangleStripMesh strips;
    TriangleStripMesh empty;
    strips.setVertexes(vertexes);
    strips.setStrips(indexes);

    // Action
    Calligraphic3DBuffer *lines = GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(&strips);
    Calligraphic3DBuffer *none = GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(&empty);

    // Assert
    EXPECT_STREQ("0,0,0 0,1,0;0,0,0 1,0,0;0,1,0 1,0,0;0,1,0 1,1,0;1,0,0 1,1,0;", describe(*lines).c_str());
    EXPECT_EQ(nullptr, none);
    delete lines;
}

TEST(GeometryCalligraphicExporterTest, given_aGroupOfMeshes_when_exported_then_theLinesOfAllOfThemAreJoined) {
    // 1. Arrange
    static const int FIRST[3] = {0, 1, 2};
    static const int SECOND[3] = {1, 4, 2};
    TriangleMesh first;
    TriangleMesh second;
    buildTriangles(first, FIRST, 1);
    buildTriangles(second, SECOND, 1);
    TriangleMeshGroup group;
    group.addMesh(first);
    group.addMesh(second);

    // Action
    Calligraphic3DBuffer *lines = GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(&group);

    // Assert
    // Each mesh keeps its own copy of the edge (1, 0, 0) - (1, 1, 0)
    EXPECT_EQ(6, lines->getNumLines());
    EXPECT_STREQ("0,0,0 1,0,0;0,0,0 1,1,0;1,0,0 1,1,0;1,0,0 2,0,0;1,1,0 2,0,0;", describe(*lines).c_str());
    delete lines;
}

TEST(GeometryCalligraphicExporterTest, given_aCurve_when_exported_then_itGivesItsOwnLines) {
    // 1. Arrange
    ParametricCurve curve;
    java::ArrayList<Vector3Dd> start;
    java::ArrayList<Vector3Dd> end;
    start.add(Vector3Dd(0, 0, 0));
    end.add(Vector3Dd(3, 4, 0));
    curve.addPoint(start, ParametricCurve::CORNER);
    curve.addPoint(end, ParametricCurve::CORNER);

    // Action
    Calligraphic3DBuffer *lines = GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(&curve);

    // Assert
    EXPECT_STREQ("0,0,0 3,4,0;", describe(*lines).c_str());
    delete lines;
}

TEST(GeometryCalligraphicExporterTest, given_aMd2Model_when_aFrameIsExported_then_hasTheEdgesOfThatFrame) {
    // 1. Arrange
    static const float FRAME[9] = {0, 0, 1, 2, 0, 1, 0, 3, 1};
    java::ArrayList<float> zeros;
    java::ArrayList<float> frame;
    java::ArrayList<int> vertexIndexes;
    java::ArrayList<int> textureIndexes;
    for ( int i = 0; i < 9; i++ ) {
        zeros.add(0);
        frame.add(FRAME[i]);
    }
    for ( int i = 0; i < 3; i++ ) {
        vertexIndexes.add(i);
        textureIndexes.add(0);
    }
    Md2Mesh model;
    model.getFrameVertices().add(zeros);
    model.getFrameVertices().add(frame);
    model.setNumTriangles(1);
    model.getTriangles().add(vertexIndexes);
    model.getTriangles().add(textureIndexes);

    // Action
    Calligraphic3DBuffer *lines = GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(model, 1);
    Calligraphic3DBuffer *none = GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(model, 2);

    // Assert
    EXPECT_STREQ("0,0,1 0,3,1;0,0,1 2,0,1;0,3,1 2,0,1;", describe(*lines).c_str());
    EXPECT_EQ(nullptr, none);
    delete lines;
}

TEST(GeometryCalligraphicExporterTest, given_geometriesWithoutLines_when_exported_then_returnsNull) {
    // 1. Arrange
    Sphere sphere(1);

    // Action
    Calligraphic3DBuffer *fromNull = GeometryCalligraphicExporter::exportToCalligraphic3DBuffer((Geometry *)nullptr);
    Calligraphic3DBuffer *fromVolume = GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(&sphere);

    // Assert
    EXPECT_EQ(nullptr, fromNull);
    EXPECT_EQ(nullptr, fromVolume);
}
