#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/convexPolygonClipper/ReentrantPolygonClipper.h"

/**
The clipping of a convex polygon in space by a plane, with and without tolerance.
*/
namespace {

const double TOLERANCE = 1.0e-12;

java::ArrayList<Vector3Dd>
square()
{
    java::ArrayList<Vector3Dd> polygon;
    polygon.add(Vector3Dd(0, 0, 0));
    polygon.add(Vector3Dd(2, 0, 0));
    polygon.add(Vector3Dd(2, 2, 0));
    polygon.add(Vector3Dd(0, 2, 0));
    return polygon;
}

java::ArrayList<Vector3Dd>
needle()
{
    java::ArrayList<Vector3Dd> polygon;
    polygon.add(Vector3Dd(0, 0, 0));
    polygon.add(Vector3Dd(2, 0, 0));
    polygon.add(Vector3Dd(1, 0.0005, 0));
    return polygon;
}

double
areaOf(const java::ArrayList<Vector3Dd> &polygon)
{
    Vector3Dd doubleArea;
    for ( long i = 1; i + 1 < polygon.size(); i++ ) {
        doubleArea = doubleArea.add(polygon.get(i).subtract(polygon.get(0))
            .crossProduct(polygon.get(i + 1).subtract(polygon.get(0))));
    }
    return doubleArea.length()/2;
}

} // namespace

TEST(ReentrantPolygonClipperTest, aPlaneThatCrossesTheSquareCutsIt) {
    // Arrange: A square of side 2 over z = 0, and the half-space x <= 0.5
    // Act
    const java::ArrayList<Vector3Dd> part =
        ReentrantPolygonClipper::clipToHalfSpace(square(), Vector3Dd(1, 0, 0), 0.5, 1e-06);

    // Assert
    EXPECT_EQ(4, part.size());
    EXPECT_NEAR(1.0, areaOf(part), 1e-9);
}

TEST(ReentrantPolygonClipperTest, aPlaneAcrossACornerAddsACorner) {
    // Arrange: The half-space x + y <= 3 takes a triangle of legs 1
    const double component = java::Math::sqrt(0.5);

    // Act
    const java::ArrayList<Vector3Dd> part =
        ReentrantPolygonClipper::clipToHalfSpace(square(), Vector3Dd(component, component, 0), 3*component, 1e-06);

    // Assert
    EXPECT_EQ(5, part.size());
    EXPECT_NEAR(3.5, areaOf(part), 1e-9);
}

TEST(ReentrantPolygonClipperTest, aPlaneThatOnlyTouchesTheSquareDoesNotCutIt) {
    // Arrange: x <= 2 has one side of the square on its border
    // Act
    const java::ArrayList<Vector3Dd> part =
        ReentrantPolygonClipper::clipToHalfSpace(square(), Vector3Dd(1, 0, 0), 2.0, 1e-06);

    // Assert
    EXPECT_EQ(4, part.size());
    EXPECT_NEAR(4.0, areaOf(part), 1e-9);
}

TEST(ReentrantPolygonClipperTest, aSideNearerThanTheToleranceIsOnThePlane) {
    // Arrange: x <= 1.9999, with a tolerance of 0.001
    // Act
    const java::ArrayList<Vector3Dd> part =
        ReentrantPolygonClipper::clipToHalfSpace(square(), Vector3Dd(1, 0, 0), 1.9999, 0.001);

    // Assert
    EXPECT_EQ(4, part.size());
    EXPECT_NEAR(4.0, areaOf(part), 1e-9);
}

TEST(ReentrantPolygonClipperTest, aSquareOutOfTheHalfSpaceIsEmpty) {
    // Arrange: x <= -1
    // Act
    const java::ArrayList<Vector3Dd> part =
        ReentrantPolygonClipper::clipToHalfSpace(square(), Vector3Dd(1, 0, 0), -1.0, 1e-06);

    // Assert
    EXPECT_EQ(0, part.size());
    EXPECT_NEAR(0.0, areaOf(part), 1e-9);
}

TEST(ReentrantPolygonClipperTest, aSquareThatOnlyTouchesTheHalfSpaceIsEmpty) {
    // Arrange: x <= 0 leaves one side of the square, without area
    // Act
    const java::ArrayList<Vector3Dd> part =
        ReentrantPolygonClipper::clipToHalfSpace(square(), Vector3Dd(1, 0, 0), 0.0, 1e-06);

    // Assert
    EXPECT_EQ(0, part.size());
    EXPECT_NEAR(0.0, areaOf(part), 1e-9);
}

TEST(ReentrantPolygonClipperTest, aPartThinnerThanTheToleranceIsEmpty) {
    // Arrange: A long triangle whose height is less than the tolerance
    // Act
    const java::ArrayList<Vector3Dd> part =
        ReentrantPolygonClipper::clipToHalfSpace(needle(), Vector3Dd(1, 0, 0), 10.0, 0.001);

    // Assert
    EXPECT_EQ(0, part.size());
    EXPECT_NEAR(0.0, areaOf(part), 1e-9);
}

TEST(ReentrantPolygonClipperTest, clipByPlaneKeepsThePartAboveTheDistance) {
    // Arrange: a vertical square of side 2 and the plane z = 0, 0.5 above it
    java::ArrayList<Vector3Dd> polygon;
    polygon.add(Vector3Dd(0, 5, -1));
    polygon.add(Vector3Dd(2, 5, -1));
    polygon.add(Vector3Dd(2, 5, 1));
    polygon.add(Vector3Dd(0, 5, 1));
    java::ArrayList<Vector3Dd> clipped;
    clipped.add(Vector3Dd(9, 9, 9));

    // Act
    ReentrantPolygonClipper::clipByPlane(polygon, Vector3Dd(0, 0, 1), 0.0, 0.5, &clipped);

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

TEST(ReentrantPolygonClipperTest, clipByPlaneOfAPolygonBehindIsEmpty) {
    // Arrange
    java::ArrayList<Vector3Dd> polygon;
    polygon.add(Vector3Dd(0, 0, -1));
    polygon.add(Vector3Dd(1, 0, -1));
    polygon.add(Vector3Dd(0, 1, -2));
    java::ArrayList<Vector3Dd> clipped;

    // Act
    ReentrantPolygonClipper::clipByPlane(polygon, Vector3Dd(0, 0, 1), 0.0, 0.0, &clipped);

    // Assert
    EXPECT_EQ(0, clipped.size());
}
