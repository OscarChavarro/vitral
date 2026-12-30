#include <gtest/gtest.h>
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"

/*
Exercises boundary-contact handling for quantitative invisibility queries.

Traceability: APPEL hidden-line quantitative invisibility, used here
against [MANT1988] Ch. 6/10 polyhedral B-Rep topology so edge and vertex
contacts are not double-counted as volume piercings.
C++ counterpart of Java's `PolyhedralBoundedSolidQuantitativeInvisibilityTest`.
*/
static int invisibilityBehindBox(double sx, double sy, double sz,
    const Vector3Dd& eye, const Vector3Dd& point)
{
    SolidPtr solid(PolyhedralBoundedSolidTestFixtures::createBoxSolid(
        sx, sy, sz, 0.0, 0.0, 0.0));
    return solid->computeQuantitativeInvisibility(eye, point);
}

TEST(PolyhedralBoundedSolidQuantitativeInvisibilityTest, given_rayEnteringBoxThroughEdge_when_measuringQuantitativeInvisibility_then_countsSinglePiercing)
{
    // Action
    int qi = invisibilityBehindBox(2.0, 2.0, 2.0,
        Vector3Dd(-3.0, -2.0, 0.0), Vector3Dd(-0.5, -0.75, 0.0));

    // Assert
    EXPECT_EQ(1, qi);
}

TEST(PolyhedralBoundedSolidQuantitativeInvisibilityTest, given_rayEnteringBoxThroughVertex_when_measuringQuantitativeInvisibility_then_countsSinglePiercing)
{
    // Action
    int qi = invisibilityBehindBox(2.0, 2.0, 2.0,
        Vector3Dd(-3.0, -2.0, -2.0), Vector3Dd(-0.5, -0.75, -0.75));

    // Assert
    EXPECT_EQ(1, qi);
}

TEST(PolyhedralBoundedSolidQuantitativeInvisibilityTest, given_raySlidingAlongBoundaryWithoutEnteringVolume_when_measuringQuantitativeInvisibility_then_itDoesNotCountTangentialContact)
{
    // Action
    int qi = invisibilityBehindBox(2.0, 2.0, 2.0,
        Vector3Dd(-3.0, -2.0, -1.0), Vector3Dd(3.0, 1.0, -1.0));

    // Assert
    EXPECT_EQ(0, qi);
}

TEST(PolyhedralBoundedSolidQuantitativeInvisibilityTest, given_pointBehindAThinPlate_when_measuringQuantitativeInvisibility_then_countsThePlate)
{
    // Action
    // The line of sight enters the plate 0.002 before the point on its
    // far face, closer than a thousandth of the distance to the eye
    int qi = invisibilityBehindBox(1.0, 1.0, 0.002,
        Vector3Dd(0.2, 0.1, 3.0), Vector3Dd(0.0, 0.0, -0.001));

    // Assert
    EXPECT_EQ(1, qi);
}

TEST(PolyhedralBoundedSolidQuantitativeInvisibilityTest, given_lineOfSightReachingThePointAlmostAlongItsFace_when_measuringQuantitativeInvisibility_then_countsTheEntry)
{
    // 1. Arrange
    // A slab 10 long: the line of sight enters its side 1.5e-4 above the
    // bottom and reaches the point on the bottom 1 further, so it runs
    // inside, closer to the bottom than the tolerance of the slab, but
    // not along it
    double bottom = -0.005;

    // Action
    int qi = invisibilityBehindBox(10.0, 1.0, 0.01,
        Vector3Dd(-6.0, 0.0, bottom + 3.0e-4), Vector3Dd(-4.0, 0.0, bottom));

    // Assert
    EXPECT_EQ(1, qi);
}
