#include <cmath>
#include <gtest/gtest.h>
#include "java/util/Random.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFace.h"

// The parametric mappings of PlanarFace on random faces: triangles, and convex
// quadrilaterals, with normals along any axis.

static Vector3Dd onPlane(int axis, double a, double b) {
    // Plane with a small slope with respect to the given axis
    const double c = 0.3*a - 0.2*b + 1;
    return axis == 0 ? Vector3Dd(c, a, b) : axis == 1 ? Vector3Dd(a, c, b) : Vector3Dd(a, b, c);
}

// Vertices around the origin, in order: the polygon is convex
static PlanarFace buildFace(java::Random &random, int axis, int n) {
    Vector3Dd p[4];
    for ( int i = 0; i < n; i++ ) {
        const double angle = 2*M_PI*(i + 0.5*random.nextDouble())/n;
        p[i] = onPlane(axis, 2*std::cos(angle), 2*std::sin(angle));
    }
    return PlanarFace(n, p);
}

TEST(PlanarFaceMappingTest, given_randomFaces_when_mappedAndBack_then_theParametersAreTheSame) {
    java::Random random(0);
    for ( int k = 0; k < 6*500; k++ ) {
        const int axis = k / 500 % 3;
        const int n = k < 3*500 ? 3 : 4;
        if ( k % 500 == 0 ) {
            random.setSeed(31*axis + n);
        }
        // 1. Arrange
        const PlanarFace face = buildFace(random, axis, n);
        const double u = 0.02 + 0.96*random.nextDouble();
        const double v = (0.02 + 0.96*random.nextDouble())*(n == 3 ? 1 - u : 1);
        double biLinearU;
        double biLinearV;
        double uniformU;
        double uniformV;

        // Action
        const bool inside = face.parameters(face.pointAt(u, v), &biLinearU, &biLinearV);
        const bool uniformInside = face.uniformParameters(face.uniformPointAt(u, v), &uniformU, &uniformV);

        // Assert
        ASSERT_EQ(axis, face.getDominantAxis());
        ASSERT_TRUE(inside);
        ASSERT_NEAR(u, biLinearU, 1e-6);
        ASSERT_NEAR(v, biLinearV, 1e-6);
        ASSERT_TRUE(uniformInside);
        ASSERT_NEAR(u, uniformU, 1e-5);
        ASSERT_NEAR(v, uniformV, 1e-5);
    }
}

TEST(PlanarFaceMappingTest, given_randomFaces_when_aPointIsTested_then_itAgreesWithTheEdges) {
    for ( int c = 0; c < 6; c++ ) {
        const int axis = c % 3;
        const int n = 3 + c / 3;
        java::Random random(7*axis + n);
        for ( int k = 0; k < 2000; k++ ) {
            // 1. Arrange
            const PlanarFace face = buildFace(random, axis, n);
            const double a = 5*random.nextDouble() - 2.5;
            const double b = 5*random.nextDouble() - 2.5;
            const Vector3Dd p = onPlane(axis, a, b);
            double distance = 1e300;
            for ( int i = 0; i < n; i++ ) {
                const Vector3Dd start = face.getPosition(i);
                const Vector3Dd edge = face.getPosition((i + 1) % n).subtract(start).normalized();
                distance = std::fmin(distance, edge.crossProduct(p.subtract(start)).dotProduct(face.getNormal()));
            }
            if ( std::fabs(distance) < 1e-4 ) {
                continue;
            }
            double u;
            double v;

            // Action
            const bool inside = face.parameters(p, &u, &v);

            // Assert
            ASSERT_EQ(distance > 0, inside);
        }
    }
}

// Opposite edges which are parallel, in each of the two possible ways
TEST(PlanarFaceMappingTest, given_aTrapezoid_when_mappedAndBack_then_theParametersAreTheSame) {
    static const double POINTS[4][2] = {{0, 0}, {4, 0}, {3, 2}, {1, 2}};

    for ( int rotated = 0; rotated < 2; rotated++ ) {
        // 1. Arrange
        Vector3Dd p[4];
        for ( int i = 0; i < 4; i++ ) {
            p[i] = Vector3Dd(POINTS[(i + rotated) % 4][0], POINTS[(i + rotated) % 4][1], 0);
        }
        const PlanarFace face(4, p);
        double u;
        double v;
        double otherU;
        double otherV;

        // Action
        const bool inside = face.parameters(face.pointAt(0.3, 0.6), &u, &v);
        const bool outside = face.parameters(Vector3Dd(0.1, 1.9, 0), &otherU, &otherV);
        const bool farAway = face.parameters(Vector3Dd(2, 5, 0), &otherU, &otherV);

        // Assert
        EXPECT_TRUE(inside);
        EXPECT_NEAR(0.3, u, 1e-9);
        EXPECT_NEAR(0.6, v, 1e-9);
        EXPECT_FALSE(outside);
        EXPECT_FALSE(farAway);
    }
}

TEST(PlanarFaceMappingTest, given_aTriangle_when_theParametersAreOutside_then_thePointIsReflectedToTheInside) {
    // 1. Arrange
    const Vector3Dd p[3] = {Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0)};
    const PlanarFace face(3, p);

    // Action
    const Vector3Dd point = face.pointAt(0.75, 0.5);

    // Assert
    EXPECT_EQ(0, Vector3Dd::distance(Vector3Dd(0.25, 0.5, 0), point));
}

// The order of the vertices crosses: the two halves have opposite areas
TEST(PlanarFaceMappingTest, given_aSelfCrossingQuadrilateral_when_built_then_theAreaIsNotNegative) {
    // 1. Arrange
    const Vector3Dd p[4] = {Vector3Dd(0, 0, 0), Vector3Dd(2, 2, 0), Vector3Dd(2, 0, 0), Vector3Dd(0, 1, 0)};

    // Action
    const PlanarFace face(4, p);

    // Assert
    EXPECT_TRUE(face.isValid());
    EXPECT_NEAR(1, face.getArea(), 1e-12);
    EXPECT_EQ(0, Vector3Dd::distance(Vector3Dd(0, 0, -1), face.getNormal()));
}
