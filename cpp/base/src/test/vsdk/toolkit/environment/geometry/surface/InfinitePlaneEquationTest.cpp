#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"

// Operations based on the equation ax + by + cz + d = 0, also when the normal
// (a, b, c) is not unitary.
static const double EPSILON = 1.0e-9;

static void expectNear(const Vector3Dd &actual, const Vector3Dd &expected) {
    EXPECT_NEAR(0.0, actual.subtract(expected).length(), EPSILON);
}

TEST(InfinitePlaneEquationTest, ProjectsAndMirrorsPointsForAnyScale) {
    const double scales[] = {1.0, 4.0, 0.1};
    for ( int i = 0; i < 3; i++ ) {
        // 1. Arrange
        // The plane 2x + y + 2z = 9, at distance 3 from the origin
        const double s = scales[i];
        InfinitePlane plane(2*s, s, 2*s, -9*s);
        const Vector3Dd p(5, 1, 6);

        // Action
        const Vector3Dd projected = plane.projectPoint(p);
        const Vector3Dd mirrored = plane.mirrorPoint(p);
        const Vector3Dd origin = plane.projectPoint(Vector3Dd(0, 0, 0));

        // Assert
        EXPECT_NEAR(0.0, plane.pointDistance(projected), EPSILON);
        expectNear(mirrored, projected.add(projected).subtract(p));
        expectNear(p.subtract(projected).crossProduct(Vector3Dd(2, 1, 2)), Vector3Dd(0, 0, 0));
        expectNear(origin, Vector3Dd(2, 1, 2));
    }
}

TEST(InfinitePlaneEquationTest, ContainsThePointItIsSetFrom) {
    // 1. Arrange
    InfinitePlane plane(1, 0, 0, 0);
    const Vector3Dd p(3, 4, 5);

    // Action
    plane.setFromPointNormal(p, Vector3Dd(0, 0, 10));

    // Assert
    EXPECT_NEAR(0.0, plane.pointDistance(p), EPSILON);
    expectNear(plane.getNormal(), Vector3Dd(0, 0, 1));
    EXPECT_NEAR(-5.0, plane.getD(), EPSILON);
}

TEST(InfinitePlaneEquationTest, given_threePoints_when_created_then_thePlaneContainsThem) {
    // 1. Arrange
    const Vector3Dd p[3] = {Vector3Dd(1, 0, 2), Vector3Dd(4, 0, 2), Vector3Dd(1, 5, 2)};

    // Action
    const InfinitePlane plane(p[0], p[1], p[2]);

    // Assert
    expectNear(plane.getNormal(), Vector3Dd(0, 0, 1));
    for ( int i = 0; i < 3; i++ ) {
        EXPECT_NEAR(0, plane.pointDistance(p[i]), EPSILON);
    }
}

TEST(InfinitePlaneEquationTest, given_twoPlanes_when_compared_then_theyOverlapIfTheyAreTheSameHalfSpace) {
    // 1. Arrange
    const InfinitePlane plane(0, 0, 2, -4);

    // Action
    const bool scaled = plane.overlapsWith(InfinitePlane(0, 0, 1, -2), EPSILON);
    const bool moved = plane.overlapsWith(InfinitePlane(0, 0, 2, -5), EPSILON);
    const bool opposite = plane.overlapsWith(InfinitePlane(0, 0, -2, 4), EPSILON);
    const bool rotated = plane.overlapsWith(InfinitePlane(0, 2, 0, -4), EPSILON);

    // Assert
    EXPECT_TRUE(scaled);
    EXPECT_FALSE(moved);
    EXPECT_FALSE(opposite);
    EXPECT_FALSE(rotated);
}

TEST(InfinitePlaneEquationTest, given_aPoint_when_testingContainment_then_onlyTheHalfSpaceHasAnInterior) {
    // 1. Arrange
    InfinitePlane plane(0, 0, 1, 0);
    // Above, on and below the plane
    const Vector3Dd p[3] = {Vector3Dd(0, 0, 1), Vector3Dd(5, 5, 0.01), Vector3Dd(0, 0, -1)};
    const int expectedHalfSpace[3] = {Geometry::OUTSIDE, Geometry::LIMIT, Geometry::INSIDE};
    const int expectedSurface[3] = {Geometry::OUTSIDE, Geometry::LIMIT, Geometry::OUTSIDE};

    for ( int i = 0; i < 3; i++ ) {
        // Action
        const int halfSpace = plane.doContainmentTestHalfSpace(p[i], 0.1);
        const int surface = plane.doContainmentTest(p[i], 0.1);

        // Assert
        EXPECT_EQ(expectedHalfSpace[i], halfSpace);
        EXPECT_EQ(expectedSurface[i], surface);
    }
}

TEST(InfinitePlaneEquationTest, given_aLine_when_intersectedWithNegative_then_thePointsBehindAreAlsoFound) {
    // 1. Arrange
    InfinitePlane plane(0, 0, 1, -2);
    const Ray away(Vector3Dd(1, 1, 5), Vector3Dd(0, 0, 1));
    const Ray parallel(Vector3Dd(1, 1, 5), Vector3Dd(1, 0, 0));
    const Ray towards(Vector3Dd(1, 1, 5), Vector3Dd(0, 0, -1));
    RayHit hit;

    // Action
    Ray *behind = plane.doIntersectionWithNegative(away);
    Ray *parallelLine = plane.doIntersectionWithNegative(parallel);
    Ray *parallelRay = plane.doIntersectionFirstHit(parallel);
    const bool inFront = plane.doIntersectionFirstHit(away, &hit);
    const bool withoutHit = plane.doIntersectionFirstHit(towards, nullptr);

    // Assert
    ASSERT_NE(nullptr, behind);
    EXPECT_NEAR(-3, behind->getT(), EPSILON);
    EXPECT_FALSE(inFront);
    EXPECT_EQ(nullptr, parallelLine);
    EXPECT_EQ(nullptr, parallelRay);
    EXPECT_TRUE(withoutHit);
    delete behind;
}

TEST(InfinitePlaneEquationTest, given_aPlaneOfAnyScale_when_exportedToQuads_then_theyAreOnThePlaneNearThePoint) {
    static const double NORMALS[3][3] = {{0, 0, 3}, {0, 2, 0}, {-1, 2, 0.5}};

    for ( int k = 0; k < 3; k++ ) {
        SCOPED_TRACE(k);
        // 1. Arrange
        const InfinitePlane plane(NORMALS[k][0], NORMALS[k][1], NORMALS[k][2], 4);
        const Vector3Dd near(20, -30, 40);

        // Action
        QuadMesh *mesh = plane.exportToQuadMesh(near, 8, 4);
        ASSERT_NE(nullptr, mesh);
        mesh->calculateNormals();

        // Assert
        const java::ArrayList<double> &p = mesh->getVertexPositions();
        const java::ArrayList<double> &n = mesh->getVertexNormals();
        Vector3Dd center(0, 0, 0);
        ASSERT_EQ(25, mesh->getNumVertices());
        EXPECT_EQ(16, mesh->getNumQuads());
        for ( int i = 0; i < 25; i++ ) {
            const Vector3Dd vertex(p.get(3*i), p.get(3*i+1), p.get(3*i+2));
            center = center.add(vertex.multiply(1.0/25.0));
            EXPECT_NEAR(0, plane.pointDistance(vertex), EPSILON);
            expectNear(Vector3Dd(n.get(3*i), n.get(3*i+1), n.get(3*i+2)), plane.getNormal());
        }
        // At most half of the diagonal of a cell of side 2
        EXPECT_LE(center.subtract(plane.projectPoint(near)).length(), std::sqrt(2.0) + EPSILON);
        delete mesh;
    }
}

TEST(InfinitePlaneEquationTest, given_aDegeneratedPlane_when_exportedToQuads_then_thereIsNoMesh) {
    // 1. Arrange
    const InfinitePlane plane(0, 0, 0, 1);

    // Action
    QuadMesh *mesh = plane.exportToQuadMesh(Vector3Dd(0, 0, 0), 8, 4);
    QuadMesh *withoutTiles = InfinitePlane(0, 0, 1, 1).exportToQuadMesh(Vector3Dd(0, 0, 0), 8, 0);

    // Assert
    EXPECT_EQ(nullptr, mesh);
    EXPECT_EQ(nullptr, withoutTiles);
}

TEST(InfinitePlaneEquationTest, given_aPlane_when_itsCoefficientsChange_then_theyAreReadBack) {
    // 1. Arrange
    InfinitePlane plane(Vector3Dd(0, 0, 2), Vector3Dd(0, 0, 3));
    const InfinitePlane copy(plane);

    // Action
    plane.setA(1);
    plane.setB(2);
    plane.setC(3);
    plane.setD(4);

    // Assert
    expectNear(plane.getCoefficients(), Vector3Dd(1, 2, 3));
    EXPECT_EQ(4, plane.getConstantCoefficient());
    EXPECT_EQ(1, plane.getA());
    EXPECT_EQ(2, plane.getB());
    EXPECT_EQ(3, plane.getC());
    EXPECT_EQ(-3, copy.getD());
    EXPECT_TRUE(copy.toString().contains("<0.00, 0.00, 1.00>"));
    EXPECT_TRUE(copy.toString().contains("D=-3.00"));
    double *minMax = plane.getMinMax();
    for ( int i = 0; i < 6; i++ ) {
        // Without limits: at least as far as any box of a finite geometry
        EXPECT_GE(i < 3 ? -minMax[i] : minMax[i], 1e308);
    }
    delete[] minMax;
}
