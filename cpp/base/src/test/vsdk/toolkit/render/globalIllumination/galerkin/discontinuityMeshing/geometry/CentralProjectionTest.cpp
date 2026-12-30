#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/CentralProjection.h"

/**
The clipping of a polygon by a half space and the central projection onto a
plane of the discontinuity location.
*/
namespace {

const double TOLERANCE = 1.0e-12;

} // namespace

TEST(CentralProjectionTest, clipByPlaneKeepsThePartAboveTheDistance) {
    // Arrange: a vertical square of side 2 and the plane z = 0, 0.5 above it
    java::ArrayList<Vector3Dd> polygon;
    polygon.add(Vector3Dd(0, 5, -1));
    polygon.add(Vector3Dd(2, 5, -1));
    polygon.add(Vector3Dd(2, 5, 1));
    polygon.add(Vector3Dd(0, 5, 1));
    java::ArrayList<Vector3Dd> clipped;
    clipped.add(Vector3Dd(9, 9, 9));

    // Act
    CentralProjection::clipByPlane(polygon, Vector3Dd(0, 0, 1), 0.0, 0.5, &clipped);

    // Assert: a rectangle of 2 x 0.5
    ASSERT_EQ(4, clipped.size());
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_GE(clipped.get(i).z(), 0.5 - TOLERANCE);
        EXPECT_NEAR(5.0, clipped.get(i).y(), TOLERANCE);
    }
    const Vector3Dd side1 = clipped.get(1).subtract(clipped.get(0));
    const Vector3Dd side2 = clipped.get(2).subtract(clipped.get(1));
    EXPECT_NEAR(1.0, side1.crossProduct(side2).length(), TOLERANCE);
}

TEST(CentralProjectionTest, clipByPlaneOfAPolygonBehindIsEmpty) {
    // Arrange
    java::ArrayList<Vector3Dd> polygon;
    polygon.add(Vector3Dd(0, 0, -1));
    polygon.add(Vector3Dd(1, 0, -1));
    polygon.add(Vector3Dd(0, 1, -2));
    java::ArrayList<Vector3Dd> clipped;

    // Act
    CentralProjection::clipByPlane(polygon, Vector3Dd(0, 0, 1), 0.0, 0.0, &clipped);

    // Assert
    EXPECT_EQ(0, clipped.size());
}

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
