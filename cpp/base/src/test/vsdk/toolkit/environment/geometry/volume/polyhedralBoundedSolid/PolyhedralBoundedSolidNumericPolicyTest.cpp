#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"

/*
Validates the scale-aware tolerance policy used by B-Rep predicates.

Traceability: [MANT1988] Ch. 13.1-13.2, where face equations,
containment, and intersection predicates depend on robust numerical
comparisons even though the book presents them in exact arithmetic.
C++ counterpart of Java's `PolyhedralBoundedSolidNumericPolicyTest`.
*/
typedef PolyhedralBoundedSolidNumericPolicy Policy;

TEST(PolyhedralBoundedSolidNumericPolicyTest, given_notFiniteScale_when_fromScale_then_usesMinimumScaleContext)
{
    // Action
    Policy::ToleranceContext context = Policy::fromScale(std::nan(""));

    // Assert
    EXPECT_EQ(1.0, context.modelScale());
    EXPECT_NEAR(Policy::BREP_EPSILON, context.epsilon(), 1.0e-18);
    EXPECT_NEAR(Policy::BREP_BIG_EPSILON, context.bigEpsilon(), 1.0e-18);
}

TEST(PolyhedralBoundedSolidNumericPolicyTest, given_largeScale_when_fromScale_then_scalesEpsilonsWithModelSize)
{
    // 1. Arrange
    double scale = 10.0;

    // Action
    Policy::ToleranceContext context = Policy::fromScale(scale);

    // Assert
    EXPECT_EQ(scale, context.modelScale());
    EXPECT_NEAR(Policy::BREP_EPSILON * scale, context.epsilon(), 1.0e-18);
    EXPECT_NEAR(Policy::BREP_BIG_EPSILON * scale, context.bigEpsilon(), 1.0e-18);
}

TEST(PolyhedralBoundedSolidNumericPolicyTest, given_twoPoints_when_forPoints_then_usesBoundingDiagonalAsScale)
{
    // 1. Arrange
    java::ArrayList<Vector3Dd> points;
    points.add(Vector3Dd(0.0, 0.0, 0.0));
    points.add(Vector3Dd(3.0, 4.0, 0.0));

    // Action
    Policy::ToleranceContext context = Policy::forPoints(points);

    // Assert
    EXPECT_NEAR(5.0, context.modelScale(), 1.0e-12);
}

TEST(PolyhedralBoundedSolidNumericPolicyTest, given_boxSolid_when_forSolid_then_usesSolidScaleAboveMinimum)
{
    // 1. Arrange
    SolidPtr solid(PolyhedralBoundedSolidTestFixtures::createBoxSolid(
        2.0, 4.0, 4.0, 0.0, 0.0, 0.0));

    // Action
    Policy::ToleranceContext context = Policy::forSolid(solid.get());

    // Assert
    EXPECT_NEAR(6.0, context.modelScale(), 1.0e-12);
    EXPECT_GT(context.unitIntervalTolerance(), 0.0);
}
