#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleStripMesh.h"

// Vertexes (0, 0), (0, 1), (1, 0), (1, 1), (2, 0)... of a strip on the plane z = -1
static java::ArrayList<Vertex> buildVertexes(int n) {
    java::ArrayList<Vertex> vertexes;
    for ( int i = 0; i < n; i++ ) {
        vertexes.add(Vertex(Vector3Dd(i / 2, i % 2, -1)));
    }
    return vertexes;
}

static java::ArrayList<int> buildStrip(const int *indexes, int n) {
    java::ArrayList<int> strip;
    for ( int i = 0; i < n; i++ ) {
        strip.add(indexes[i]);
    }
    return strip;
}

static void expectIndexes(const int *expected, int n, const java::ArrayList<int> &actual) {
    ASSERT_EQ(n, actual.size());
    for ( int i = 0; i < n; i++ ) {
        EXPECT_EQ(expected[i], actual.get(i)) << i;
    }
}

TEST(TriangleStripMeshTest, given_aStrip_when_exported_then_allTheTrianglesHaveTheOrientationOfTheFirst) {
    // 1. Arrange
    static const int FIRST[4] = {0, 2, 1, 3};
    static const int SHORT[2] = {2, 4};
    static const int LAST[4] = {2, 4, 3, 5};
    static const int EXPECTED[12] = {0, 2, 1, 1, 2, 3, 2, 4, 3, 3, 4, 5};
    java::ArrayList<java::ArrayList<int> > strips;
    strips.add(buildStrip(FIRST, 4));
    strips.add(java::ArrayList<int>());
    strips.add(buildStrip(SHORT, 2));
    strips.add(buildStrip(LAST, 4));
    TriangleStripMesh mesh;
    mesh.setVertexes(buildVertexes(6));
    mesh.setStrips(strips);

    // Action
    TriangleMesh *exported = mesh.exportToTriangleMesh();
    exported->calculateNormals();

    // Assert
    expectIndexes(EXPECTED, 12, exported->getTriangleIndexes());
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_EQ(1.0, exported->getTriangleNormals().get(3*i+2));
    }
    delete exported;
}

TEST(TriangleStripMeshTest, given_aStripWithRepeatedVertexes_when_exported_then_theJoinsAreSkipped) {
    // 1. Arrange
    static const int STRIP[8] = {0, 2, 1, 1, 3, 3, 2, 4};
    static const int EXPECTED[6] = {0, 2, 1, 2, 3, 4};
    java::ArrayList<java::ArrayList<int> > strips;
    strips.add(buildStrip(STRIP, 8));
    TriangleStripMesh mesh;
    mesh.setVertexes(buildVertexes(6));
    mesh.setStrips(strips);

    // Action
    TriangleMesh *exported = mesh.exportToTriangleMesh();

    // Assert
    expectIndexes(EXPECTED, 6, exported->getTriangleIndexes());
    delete exported;
}

TEST(TriangleStripMeshTest, given_noVertexesOrStrips_when_exported_then_thereIsNoMesh) {
    // 1. Arrange
    TriangleStripMesh empty;
    TriangleStripMesh withoutStrips;
    withoutStrips.setVertexes(buildVertexes(3));

    // Action
    TriangleMesh *exportedEmpty = empty.exportToTriangleMesh();
    TriangleMesh *exportedWithoutStrips = withoutStrips.exportToTriangleMesh();

    // Assert
    EXPECT_EQ(nullptr, exportedEmpty);
    EXPECT_EQ(nullptr, exportedWithoutStrips);
}

TEST(TriangleStripMeshTest, given_vertexes_when_askingTheBox_then_itContainsThem) {
    // 1. Arrange
    static const int STRIP[3] = {0, 1, 2};
    static const double EXPECTED[6] = {0, 0, -1, 2, 1, -1};
    java::ArrayList<java::ArrayList<int> > strips;
    strips.add(buildStrip(STRIP, 3));
    TriangleStripMesh mesh;
    mesh.setVertexes(buildVertexes(6));
    mesh.setStrips(strips);

    // Action
    double *minMax = mesh.getMinMax();

    // Assert
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_EQ(EXPECTED[i], minMax[i]);
    }
    EXPECT_EQ(6, mesh.getVertexes().size());
    EXPECT_EQ(0, Vector3Dd::distance(Vector3Dd(1, 1, -1), mesh.getVertexAt(3).getPosition()));
    ASSERT_EQ(1, mesh.getStrips().size());
    EXPECT_EQ(3, mesh.getStrips().get(0).size());
    delete[] minMax;
}

// Only in C++: in Java the ray queries of the strips are not implemented
TEST(TriangleStripMeshTest, given_twoStrips_when_aRayIsTraced_then_theNearestOneIsHit) {
    // 1. Arrange
    static const int FAR[4] = {0, 2, 1, 3};
    static const int NEAR[4] = {4, 6, 5, 7};
    static const int SHORT[2] = {0, 1};
    static const int WRONG[3] = {0, 1, 8};
    java::ArrayList<Vertex> vertexes = buildVertexes(4);
    for ( int i = 0; i < 4; i++ ) {
        vertexes.add(Vertex(vertexes.get(i).getPosition().add(Vector3Dd(0, 0, 2))));
    }
    java::ArrayList<java::ArrayList<int> > strips;
    strips.add(buildStrip(FAR, 4));
    strips.add(buildStrip(SHORT, 2));
    strips.add(buildStrip(WRONG, 3));
    strips.add(buildStrip(NEAR, 4));
    TriangleStripMesh mesh;
    mesh.setVertexes(vertexes);
    mesh.setStrips(strips);
    const double points[2][2] = {{0.25, 0.25}, {0.75, 0.75}}; // One in each triangle
    const Vector3Dd down(0, 0, -1);

    for ( int i = 0; i < 2; i++ ) {
        const Vector3Dd target(points[i][0], points[i][1], 1);
        const Ray ray(target.add(Vector3Dd(0, 0, 4)), down);
        RayHit hit;
        RayHit onlyDistance(RayHit::DETAIL_NONE, false);
        RayHit extra;

        // Action
        const bool found = mesh.doIntersectionFirstHit(ray, &hit);
        const bool foundDistance = mesh.doIntersectionFirstHit(ray, &onlyDistance);
        Ray *hitRay = mesh.doIntersectionFirstHit(ray);
        mesh.doExtraInformation(ray, 4, &extra);
        mesh.doExtraInformation(ray, 4, nullptr);

        // Assert
        ASSERT_TRUE(found);
        ASSERT_TRUE(foundDistance);
        ASSERT_NE(nullptr, hitRay);
        EXPECT_NEAR(4, hit.getHitDistance(), 1e-12);
        EXPECT_NEAR(4, onlyDistance.getHitDistance(), 1e-12);
        EXPECT_NEAR(4, hitRay->getT(), 1e-12);
        EXPECT_NEAR(0, Vector3Dd::distance(target, hit.getPoint()), 1e-12);
        EXPECT_NEAR(0, Vector3Dd::distance(target, extra.getPoint()), 1e-12);
        EXPECT_NEAR(1, hit.getNormal().z()*hit.getNormal().z(), 1e-12);
        delete hitRay;
    }

    const Ray misses[4] = {
        Ray(Vector3Dd(1.5, 0.25, 5), down), Ray(Vector3Dd(0.25, -0.25, 5), down),
        Ray(Vector3Dd(0.25, 0.25, -5), down), Ray(Vector3Dd(0.25, 0.25, 5), Vector3Dd(1, 0, 0))};
    for ( int i = 0; i < 4; i++ ) {
        RayHit hit;
        EXPECT_FALSE(mesh.doIntersectionFirstHit(misses[i], &hit)) << i;
        EXPECT_EQ(nullptr, mesh.doIntersectionFirstHit(misses[i])) << i;
    }
}

TEST(TriangleStripMeshTest, given_twoStrips_when_theExtraInformationIsAsked_then_itIsThatOfTheTriangleAtTheDistance) {
    // 1. Arrange
    static const int UP[4] = {0, 1, 2, 3};
    static const int DOWN[4] = {4, 6, 5, 7};
    java::ArrayList<Vertex> vertexes = buildVertexes(4);
    for ( int i = 0; i < 4; i++ ) {
        vertexes.add(Vertex(vertexes.get(i).getPosition().add(Vector3Dd(0, 0, 2))));
    }
    java::ArrayList<java::ArrayList<int> > strips;
    strips.add(buildStrip(UP, 4));
    strips.add(buildStrip(DOWN, 4));
    TriangleStripMesh mesh;
    mesh.setVertexes(vertexes);
    mesh.setStrips(strips);
    TriangleMesh *exported = mesh.exportToTriangleMesh();
    exported->calculateNormals();
    const double points[2][2] = {{0.25, 0.25}, {0.75, 0.75}}; // One in each triangle

    for ( int i = 0; i < 2; i++ ) {
        const Ray ray(Vector3Dd(points[i][0], points[i][1], 5), Vector3Dd(0, 0, -1));
        RayHit first;
        RayHit near;
        RayHit far;

        // Action
        mesh.doIntersectionFirstHit(ray, &first);
        const double nearT = first.getHitDistance();
        mesh.doExtraInformation(ray, nearT + 1e-9, &near);
        mesh.doExtraInformation(ray, nearT + 2 + 1e-9, &far);

        // Assert
        const double farSide = exported->getTriangleNormals().get(3*0 + 2);
        const double nearSide = exported->getTriangleNormals().get(3*2 + 2);
        EXPECT_NEAR(1, farSide*farSide, 1e-12);
        EXPECT_NEAR(-farSide, nearSide, 1e-12);
        EXPECT_NEAR(nearSide, first.getNormal().z(), 1e-12);
        EXPECT_NEAR(nearSide, near.getNormal().z(), 1e-12);
        EXPECT_NEAR(farSide, far.getNormal().z(), 1e-12);
    }
    delete exported;
}
