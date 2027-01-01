#include <gtest/gtest.h>
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/CentralProjection.h"

/**
The central projection onto a plane of the discontinuity location.
*/
namespace {

const double TOLERANCE = 1.0e-12;

} // namespace

TEST(CentralProjectionTest, projectionOfAPointHalfwayDoublesItsOffset) {
    // Arrange: a center at height 2 and a point at height 1, plane z = 0
    // Act
    const Vector3Dd shadow = CentralProjection::project(
        Vector3Dd(1, 1, 2), Vector3Dd(1.5, 0.75, 1), Vector3Dd(0, 0, 1), 0.0);

    // Assert: similar triangles
    EXPECT_NEAR(2.0, shadow.x(), TOLERANCE);
    EXPECT_NEAR(0.5, shadow.y(), TOLERANCE);
    EXPECT_NEAR(0.0, shadow.z(), TOLERANCE);
}

TEST(CentralProjectionTest, projectionOfAPointOnThePlaneIsThePoint) {
    // Act
    const Vector3Dd shadow = CentralProjection::project(
        Vector3Dd(0, 0, 3), Vector3Dd(4, 5, 1), Vector3Dd(0, 0, 1), -1.0);

    // Assert
    EXPECT_NEAR(4.0, shadow.x(), TOLERANCE);
    EXPECT_NEAR(5.0, shadow.y(), TOLERANCE);
    EXPECT_NEAR(1.0, shadow.z(), TOLERANCE);
}
