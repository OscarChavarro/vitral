#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/RayQueryWorkspace.h"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/ParametricBiCubicPatch.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleStripMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/environment/geometry/volume/VoxelVolume.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"

// The finite geometries whose box is not that of a simpler one: a scene puts
// their bodies in its hierarchy, and not with the infinite ones.

// Two unit quads at `x`, and a vertex that no quad uses
static void buildCorner(QuadMesh& mesh, double x)
{
    static const double POSITIONS[21] = {
        0, 0, 0,  1, 0, 0,  1, 1, 0,  0, 1, 0,  0, 0, 1,  0, 1, 1,  9, 9, 9};
    mesh.initVertexPositionsArray(7);
    for ( int i = 0; i < 21; i++ ) {
        mesh.getVertexPositions().set(i, POSITIONS[i] + (i % 3 == 0 ? x : 0));
    }
    mesh.initQuadArrays(2);
    mesh.setQuadAt(0, 0, 1, 2, 3);
    mesh.setQuadAt(1, 0, 3, 5, 4);
}

static void expectBox(const Geometry& geometry, const Vector3Dd& minimum, const Vector3Dd& maximum)
{
    GeometryBounds bounds;
    geometry.getBounds(bounds);
    ASSERT_TRUE(bounds.getKind() == GeometryBounds::Kind::Finite);
    EXPECT_NEAR(0, Vector3Dd::distance(minimum, bounds.getMinimum()), 1e-12);
    EXPECT_NEAR(0, Vector3Dd::distance(maximum, bounds.getMaximum()), 1e-12);
}

static void addBody(SimpleScene& scene, Geometry* geometry, double x)
{
    SimpleBody* body = new SimpleBody();
    body->setGeometry(geometry);
    body->setPosition(Vector3Dd(x, 0, 0));
    body->setRotation(Matrix4x4d());
    body->setRotationInverse(Matrix4x4d());
    body->setMaterial(new SimpleMaterial());
    scene.addBody(body);
}

// The hierarchy has all the bodies, and gives the hits of the tests of all of
// them; each of the first `bodiesToHit` gets some
static void expectSameHits(SimpleScene& scene, int bodiesToHit)
{
    const PreparedSimpleScene linear(scene.getSimpleBodies());
    const PreparedSimpleScene tree(scene.getSimpleBodies(), SceneIndexMethod::WALD2007_BINNED_SAH);
    RayQueryWorkspace workspace;
    RayHit candidate(RayHit::DETAIL_NONE, false);
    int hits[7] = {0, 0, 0, 0, 0, 0, 0};

    for ( int i = 0; i < 60; i++ ) {
        for ( int j = 0; j < 12; j++ ) {
            const Ray ray(Vector3Dd(5, -8, 10), Vector3Dd(-7 + 0.21 * i, 6.53 + 0.27 * j, -10));
            RayHit a(RayHit::DETAIL_NONE, false);
            RayHit b(RayHit::DETAIL_NONE, false);
            const bool foundA = linear.closestHit(ray, VSDK::EPSILON, &a, &candidate, &workspace);
            const bool foundB = tree.closestHit(ray, VSDK::EPSILON, &b, &candidate, &workspace);

            ASSERT_EQ(foundA, foundB);
            if ( foundA ) {
                hits[a.getInstanceIndex()]++;
                EXPECT_EQ(a.getInstanceIndex(), b.getInstanceIndex());
                EXPECT_EQ(a.getHitDistance(), b.getHitDistance());
            }
        }
    }
    EXPECT_EQ(0, tree.getScene().getUnboundedPrimitives().size());
    for ( int i = 0; i < bodiesToHit; i++ ) {
        EXPECT_GT(hits[i], 0);
    }
}

static void buildStrips(TriangleStripMesh& mesh, double lastX)
{
    java::ArrayList<Vertex> vertexes;
    vertexes.add(Vertex(Vector3Dd(0, 0, 0)));
    vertexes.add(Vertex(Vector3Dd(1, 0, 0)));
    vertexes.add(Vertex(Vector3Dd(0, 1, 0.5)));
    vertexes.add(Vertex(Vector3Dd(lastX, 1, 0)));
    vertexes.add(Vertex(Vector3Dd(9, 9, 9)));
    // The second strip has a wrong index, and the third one no triangle
    static const int INDEXES[9] = {0, 1, 2, 3, 0, 1, 7, 4, 0};
    static const int SIZES[3] = {4, 3, 2};
    java::ArrayList< java::ArrayList<int> > strips;
    for ( int i = 0, k = 0; i < 3; i++ ) {
        java::ArrayList<int> strip;
        for ( int j = 0; j < SIZES[i]; j++ ) {
            strip.add(INDEXES[k++]);
        }
        strips.add(strip);
    }
    mesh.setVertexes(vertexes);
    mesh.setStrips(strips);
}

static void buildDome(ParametricBiCubicPatch& patch, double height)
{
    Vector3Dd points[4][4];
    for ( int i = 0; i < 4; i++ ) {
        for ( int j = 0; j < 4; j++ ) {
            const bool inner = (i == 1 || i == 2) && (j == 1 || j == 2);
            points[i][j] = Vector3Dd(i / 3.0, j / 3.0, inner ? height : 0);
        }
    }
    patch.buildBezierPatch(points);
}

static void fillVoxels(VoxelVolume& volume)
{
    volume.init(2, 2, 2);
    for ( int i = 0; i < 8; i++ ) {
        volume.putVoxel(i % 2, i / 2 % 2, i / 4, (char)200);
    }
}

// A Bezier arch of height 3/4, and a straight segment in another piece
static void buildCurve(ParametricCurve& curve, double lastX)
{
    java::ArrayList<Vector3Dd> start;
    java::ArrayList<Vector3Dd> end;
    java::ArrayList<Vector3Dd> first;
    java::ArrayList<Vector3Dd> last;
    start.add(Vector3Dd(0, 0, 0));
    start.add(Vector3Dd(0, 0, 0));
    start.add(Vector3Dd(0, 0, 1));
    end.add(Vector3Dd(1, 0, 0));
    end.add(Vector3Dd(1, 0, 1));
    end.add(Vector3Dd(1, 0, 0));
    first.add(Vector3Dd(0, 2, 0));
    last.add(Vector3Dd(lastX, 3, 0));
    curve.addPoint(start, ParametricCurve::BEZIER);
    curve.addPoint(end, ParametricCurve::BEZIER);
    curve.addPoint(java::ArrayList<Vector3Dd>(), ParametricCurve::BREAK);
    curve.addPoint(first, ParametricCurve::CORNER);
    curve.addPoint(last, ParametricCurve::CORNER);
}

TEST(FiniteBodyBoundsTest, given_aTorus_when_askingItsBounds_then_theyEncloseItsTube) {
    expectBox(Torus(1.0, 0.25), Vector3Dd(-1.25, -1.25, -0.25), Vector3Dd(1.25, 1.25, 0.25));
}

TEST(FiniteBodyBoundsTest, given_aPolyhedralSolid_when_askingItsBounds_then_theyEncloseItsVertices) {
    // 1. Arrange
    PolyhedralBoundedSolid* solid = Box(2, 4, 6).exportToPolyhedralBoundedSolid();
    GeometryBounds emptyBounds;

    // Action
    PolyhedralBoundedSolid().getBounds(emptyBounds);

    // Assert
    expectBox(*solid, Vector3Dd(-1, -2, -3), Vector3Dd(1, 2, 3));
    EXPECT_TRUE(emptyBounds.getKind() == GeometryBounds::Kind::Empty);
    delete solid;
}

TEST(FiniteBodyBoundsTest, given_aQuadMesh_when_askingItsBounds_then_theyEncloseItsQuads) {
    // 1. Arrange
    QuadMesh mesh;
    QuadMesh wrong;
    buildCorner(mesh, 0);
    buildCorner(wrong, 0);
    wrong.setQuadAt(1, 0, 3, 5, 7);
    GeometryBounds emptyBounds;
    GeometryBounds wrongBounds;

    // Action
    QuadMesh().getBounds(emptyBounds);
    wrong.getBounds(wrongBounds);

    // Assert
    expectBox(mesh, Vector3Dd(0, 0, 0), Vector3Dd(1, 1, 1));
    EXPECT_TRUE(emptyBounds.getKind() == GeometryBounds::Kind::Empty);
    EXPECT_TRUE(wrongBounds.getKind() == GeometryBounds::Kind::Indeterminate);
}

TEST(FiniteBodyBoundsTest, given_aGroupOfMeshes_when_askingItsBounds_then_theyEncloseAllOfThem) {
    // 1. Arrange
    QuadMesh first;
    QuadMesh second;
    buildCorner(first, 0);
    buildCorner(second, 5);
    TriangleMeshGroup* group = first.exportToTriangleMeshGroup();
    TriangleMeshGroup* other = second.exportToTriangleMeshGroup();
    GeometryBounds emptyBounds;

    // Action
    group->addMesh(other->getMeshAt(0));
    TriangleMeshGroup().getBounds(emptyBounds);

    // Assert
    expectBox(*group, Vector3Dd(0, 0, 0), Vector3Dd(6, 1, 1));
    EXPECT_TRUE(emptyBounds.getKind() == GeometryBounds::Kind::Empty);
    delete group;
    delete other;
}

TEST(FiniteBodyBoundsTest, given_aSceneOfFiniteBodies_when_prepared_then_allAreInTheHierarchyWithTheSameHits) {
    // 1. Arrange
    SimpleScene scene;
    QuadMesh corner;
    buildCorner(corner, 0);
    QuadMesh* mesh = new QuadMesh();
    buildCorner(*mesh, 0);
    addBody(scene, new Torus(1.0, 0.25), 0);
    addBody(scene, Box(2, 2, 2).exportToPolyhedralBoundedSolid(), 3);
    addBody(scene, mesh, 6);
    addBody(scene, corner.exportToTriangleMeshGroup(), 9);

    // Action, Assert
    expectSameHits(scene, 4);
}

TEST(FiniteBodyBoundsTest, given_anArrow_when_askingItsBounds_then_theyEncloseItsBaseAndItsHead) {
    expectBox(Arrow(1.0, 0.5, 0.1, 0.25), Vector3Dd(-0.25, -0.25, 0), Vector3Dd(0.25, 0.25, 1.5));
}

TEST(FiniteBodyBoundsTest, given_aVoxelVolume_when_askingItsBounds_then_theyAreItsCube) {
    VoxelVolume volume;
    fillVoxels(volume);
    expectBox(volume, Vector3Dd(-1, -1, -1), Vector3Dd(1, 1, 1));
}

TEST(FiniteBodyBoundsTest, given_aBicubicPatch_when_askingItsBounds_then_theyEncloseItsControlNet) {
    // 1. Arrange
    ParametricBiCubicPatch patch;
    ParametricBiCubicPatch wrong;
    buildDome(patch, 1.2);
    buildDome(wrong, java::Double::NaN);
    GeometryBounds emptyBounds;
    GeometryBounds wrongBounds;

    // Action
    ParametricBiCubicPatch().getBounds(emptyBounds);
    wrong.getBounds(wrongBounds);

    // Assert
    expectBox(patch, Vector3Dd(0, 0, 0), Vector3Dd(1, 1, 1.2));
    EXPECT_TRUE(emptyBounds.getKind() == GeometryBounds::Kind::Empty);
    EXPECT_TRUE(wrongBounds.getKind() == GeometryBounds::Kind::Indeterminate);
}

TEST(FiniteBodyBoundsTest, given_aStripMesh_when_askingItsBounds_then_theyEncloseItsStrips) {
    // 1. Arrange
    TriangleStripMesh mesh;
    TriangleStripMesh wrong;
    buildStrips(mesh, 1);
    buildStrips(wrong, java::Double::NaN);
    GeometryBounds emptyBounds;
    GeometryBounds wrongBounds;

    // Action
    TriangleStripMesh().getBounds(emptyBounds);
    wrong.getBounds(wrongBounds);

    // Assert
    expectBox(mesh, Vector3Dd(0, 0, 0), Vector3Dd(1, 1, 0.5));
    EXPECT_TRUE(emptyBounds.getKind() == GeometryBounds::Kind::Empty);
    EXPECT_TRUE(wrongBounds.getKind() == GeometryBounds::Kind::Indeterminate);
}

TEST(FiniteBodyBoundsTest, given_anExplicitSurface_when_askingItsBounds_then_theyEncloseItsTessellation) {
    expectBox(FunctionalExplicitSurface("x*y"), Vector3Dd(-1, -1, -1), Vector3Dd(1, 1, 1));
}

TEST(FiniteBodyBoundsTest, given_aPolygon2D_when_askingItsBounds_then_theyEncloseItsContours) {
    // 1. Arrange
    Polygon2D polygon;
    GeometryBounds emptyBounds;

    // Action
    polygon.addVertex(0, 0);
    polygon.addVertex(2, 0);
    polygon.addVertex(0, 1);
    polygon.nextLoop();
    polygon.addVertex(-3, 5);
    Polygon2D().getBounds(emptyBounds);

    // Assert
    expectBox(polygon, Vector3Dd(-3, 0, 0), Vector3Dd(2, 5, 0));
    EXPECT_TRUE(emptyBounds.getKind() == GeometryBounds::Kind::Empty);
}

TEST(FiniteBodyBoundsTest, given_aCurve_when_askingItsBounds_then_theyEncloseItsPolylines) {
    // 1. Arrange
    ParametricCurve curve;
    ParametricCurve wrong;
    buildCurve(curve, -2);
    buildCurve(wrong, java::Double::NaN);
    GeometryBounds emptyBounds;
    GeometryBounds wrongBounds;

    // Action
    ParametricCurve().getBounds(emptyBounds);
    wrong.getBounds(wrongBounds);

    // Assert
    expectBox(curve, Vector3Dd(-2, 0, 0), Vector3Dd(1, 3, 0.75));
    EXPECT_TRUE(emptyBounds.getKind() == GeometryBounds::Kind::Empty);
    EXPECT_TRUE(wrongBounds.getKind() == GeometryBounds::Kind::Indeterminate);
}

TEST(FiniteBodyBoundsTest, given_aSceneOfTheOtherFiniteBodies_when_prepared_then_allAreInTheHierarchyWithTheSameHits) {
    // 1. Arrange
    SimpleScene scene;
    VoxelVolume* volume = new VoxelVolume();
    TriangleStripMesh* mesh = new TriangleStripMesh();
    ParametricBiCubicPatch* patch = new ParametricBiCubicPatch();
    Polygon2D* polygon = new Polygon2D();
    fillVoxels(*volume);
    buildStrips(*mesh, 1);
    buildDome(*patch, 1.2);
    polygon->addVertex(0, 0);
    polygon->addVertex(1, 1);
    ParametricCurve* curve = new ParametricCurve();
    buildCurve(*curve, -2);
    addBody(scene, new Arrow(1.0, 0.5, 0.2, 0.4), 0);
    addBody(scene, volume, 2.5);
    addBody(scene, mesh, 4.5);
    addBody(scene, new FunctionalExplicitSurface("x*y"), 7);
    addBody(scene, patch, 9);
    // No ray hits a `Polygon2D` or a curve
    addBody(scene, polygon, 5);
    addBody(scene, curve, 5);

    // Action, Assert
    expectSameHits(scene, 5);
}
