#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleStripMesh.h"

// Vertexes (0, 0), (0, 1), (1, 0), (1, 1), (2, 0)... of a strip on the plane z = -1
static ArrayList<Vertex> buildVertexes(int n) {
    ArrayList<Vertex> vertexes;
    for ( int i = 0; i < n; i++ ) {
        vertexes.add(Vertex(Vector3Dd(i / 2, i % 2, -1)));
    }
    return vertexes;
}

static ArrayList<int> buildStrip(const int *indexes, int n) {
    ArrayList<int> strip;
    for ( int i = 0; i < n; i++ ) {
        strip.add(indexes[i]);
    }
    return strip;
}

TEST(TriangleStripMeshTest, given_twoStrips_when_aRayIsTraced_then_theNearestOneIsHit) {
    // 1. Arrange
    static const int DISTANT[4] = {0, 2, 1, 3};
    static const int CLOSE[4] = {4, 6, 5, 7};
    static const int SHORT[2] = {0, 1};
    static const int WRONG[3] = {0, 1, 8};
    ArrayList<Vertex> vertexes = buildVertexes(4);
    for ( int i = 0; i < 4; i++ ) {
        vertexes.add(Vertex(vertexes.get(i).getPosition().add(Vector3Dd(0, 0, 2))));
    }
    ArrayList<ArrayList<int> > strips;
    strips.add(buildStrip(DISTANT, 4));
    strips.add(buildStrip(SHORT, 2));
    strips.add(buildStrip(WRONG, 3));
    strips.add(buildStrip(CLOSE, 4));
    TriangleStripMesh mesh;
    mesh.setVertexes(vertexes);
    mesh.setStrips(strips);
    const double points[2][2] = {{0.25, 0.25}, {0.75, 0.75}}; // One in each triangle
    const Vector3Dd down(0, 0, -1);

    for ( int i = 0; i < 2; i++ ) {
        const Vector3Dd target(points[i][0], points[i][1], 1);
        const Ray ray(target.add(Vector3Dd(0, 0, 4)), down);
        RayHit hit;
        RayHit onlyDistance(RayHit::DETAIL_NONE, FALSE);
        RayHit extra;

        // Action
        const BOOLEAN found = mesh.doIntersectionFirstHit(ray, &hit);
        const BOOLEAN foundDistance = mesh.doIntersectionFirstHit(ray, &onlyDistance);
        Ray *hitRay = mesh.doIntersectionFirstHit(ray);
        mesh.doExtraInformation(ray, 4, &extra);
        mesh.doExtraInformation(ray, 4, NULL);

        // Assert
        ASSERT_TRUE(found);
        ASSERT_TRUE(foundDistance);
        ASSERT_NE(NULL, hitRay);
        EXPECT_NEAR(4, hit.getHitDistance(), 1e-12);
        EXPECT_NEAR(4, onlyDistance.getHitDistance(), 1e-12);
        EXPECT_NEAR(4, hitRay->getT(), 1e-12);
        EXPECT_NEAR(0, target.subtract(hit.getPoint()).length(), 1e-12);
        EXPECT_NEAR(0, target.subtract(extra.getPoint()).length(), 1e-12);
        EXPECT_NEAR(1, hit.getNormal().z()*hit.getNormal().z(), 1e-12);
        delete hitRay;
    }

    const Ray misses[4] = {
        Ray(Vector3Dd(1.5, 0.25, 5), down), Ray(Vector3Dd(0.25, -0.25, 5), down),
        Ray(Vector3Dd(0.25, 0.25, -5), down), Ray(Vector3Dd(0.25, 0.25, 5), Vector3Dd(1, 0, 0))};
    for ( int i = 0; i < 4; i++ ) {
        RayHit hit;
        EXPECT_FALSE(mesh.doIntersectionFirstHit(misses[i], &hit)) << i;
        EXPECT_EQ(NULL, mesh.doIntersectionFirstHit(misses[i])) << i;
    }
}

TEST(TriangleStripMeshTest, given_twoStrips_when_theExtraInformationIsAsked_then_itIsThatOfTheTriangleAtTheDistance) {
    // 1. Arrange
    static const int UP[4] = {0, 1, 2, 3};
    static const int DOWN[4] = {4, 6, 5, 7};
    ArrayList<Vertex> vertexes = buildVertexes(4);
    for ( int i = 0; i < 4; i++ ) {
        vertexes.add(Vertex(vertexes.get(i).getPosition().add(Vector3Dd(0, 0, 2))));
    }
    ArrayList<ArrayList<int> > strips;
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
        RayHit nearHit;
        RayHit farHit;

        // Action
        mesh.doIntersectionFirstHit(ray, &first);
        const double nearT = first.getHitDistance();
        mesh.doExtraInformation(ray, nearT + 1e-9, &nearHit);
        mesh.doExtraInformation(ray, nearT + 2 + 1e-9, &farHit);

        // Assert
        const double farSide = exported->getTriangleNormals().get(3*0 + 2);
        const double nearSide = exported->getTriangleNormals().get(3*2 + 2);
        EXPECT_NEAR(1, farSide*farSide, 1e-12);
        EXPECT_NEAR(-farSide, nearSide, 1e-12);
        EXPECT_NEAR(nearSide, first.getNormal().z(), 1e-12);
        EXPECT_NEAR(nearSide, nearHit.getNormal().z(), 1e-12);
        EXPECT_NEAR(farSide, farHit.getNormal().z(), 1e-12);
    }
    delete exported;
}

VITRAL_TEST_MAIN()
