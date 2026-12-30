#include <gtest/gtest.h>
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"

/*
Exercises face-planarity predicates used by the B-Rep validation layer.

Traceability: [MANT1988] Ch. 13.1, face equations and plane
consistency for polyhedral faces.
C++ counterpart of Java's `PolyhedralBoundedSolidGeometricValidatorTest`.
*/
namespace {

typedef PolyhedralBoundedSolidGeometricValidator Validator;
typedef PolyhedralBoundedSolidNumericPolicy Policy;

struct CoplanaritySample {
    double points[4][3];
    bool expected;
};

const CoplanaritySample SAMPLES[] = {
    { { {0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1, 0} }, true },
    { { {0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1} }, false },
    { { {0, 0, 0}, {2, 0, 0}, {2, 2, 1.0e-12}, {0, 2, 0} }, true }
};

}

TEST(PolyhedralBoundedSolidGeometricValidatorTest, given_pointsSet_when_validateFacePointsAreCoplanar_then_matchesExpected)
{
    for ( const CoplanaritySample& sample : SAMPLES ) {
        // 1. Arrange
        java::ArrayList<Vector3Dd> points;
        for ( const double (&p)[3] : sample.points ) {
            points.add(Vector3Dd(p[0], p[1], p[2]));
        }

        // Action
        bool result = Validator::validateFacePointsAreCoplanar(points,
            Policy::forPoints(points));

        // Assert
        EXPECT_EQ(sample.expected, result) << "sample " << &sample - SAMPLES;
    }
}

TEST(PolyhedralBoundedSolidGeometricValidatorTest, given_fixtureFace_when_validateFaceIsPlanar_then_returnsTrue)
{
    // 1. Arrange
    SolidPtr solid(PolyhedralBoundedSolidTestFixtures::createBoxSolid(
        1.0, 1.0, 1.0, 0.0, 0.0, 0.0));
    ASSERT_EQ(6, solid->getPolygonsList().size());

    for ( int i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);

        // Action
        bool result = Validator::validateFaceIsPlanar(face, Policy::forFace(face));

        // Assert
        EXPECT_TRUE(result) << "face " << i;
    }
}
