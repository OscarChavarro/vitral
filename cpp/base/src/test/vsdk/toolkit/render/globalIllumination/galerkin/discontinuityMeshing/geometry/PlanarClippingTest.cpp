#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/PlanarClipping.h"

/**
The polygon and segment clipping of the discontinuity meshing, checked with
areas and points computed by hand on squares and triangles.
*/
namespace {

const double TOLERANCE = 1.0e-9;

/** The rectangle of two opposite corners, counterclockwise */
java::ArrayList<Vector2Dd>
rectangle(double x0, double y0, double x1, double y1) {
    java::ArrayList<Vector2Dd> result;
    result.add(Vector2Dd(x0, y0));
    result.add(Vector2Dd(x1, y0));
    result.add(Vector2Dd(x1, y1));
    result.add(Vector2Dd(x0, y1));
    return result;
}

/** Adds the rectangle as one more loop of the polygon */
void
addRectangle(Polygon2D *polygon, double x0, double y0, double x1, double y1) {
    if ( PlanarClipping::hasArea(*polygon) ) {
        polygon->nextLoop();
    }
    PlanarClipping::setPolygon(rectangle(x0, y0, x1, y1), polygon);
}

} // namespace

TEST(PlanarClippingTest, signedAreaIsPositiveCounterclockwiseAndNegativeClockwise) {
    // Arrange
    java::ArrayList<Vector2Dd> polygon = rectangle(1, 1, 4, 3);
    java::ArrayList<Vector2Dd> reversed;
    for ( int i = 3; i >= 0; i-- ) {
        reversed.add(polygon.get(i));
    }

    // Act / Assert: twice the area 3 x 2
    EXPECT_DOUBLE_EQ(12.0, PlanarClipping::doubleSignedArea(polygon));
    EXPECT_DOUBLE_EQ(-12.0, PlanarClipping::doubleSignedArea(reversed));
}

TEST(PlanarClippingTest, makeCounterClockwiseReversesOnlyClockwisePolygons) {
    // Arrange
    java::ArrayList<Vector2Dd> polygon = rectangle(0, 0, 2, 1);
    java::ArrayList<Vector2Dd> clockwise;
    clockwise.add(Vector2Dd(0, 0));
    clockwise.add(Vector2Dd(0, 1));
    clockwise.add(Vector2Dd(2, 0));

    // Act
    PlanarClipping::makeCounterClockwise(&polygon);
    PlanarClipping::makeCounterClockwise(&clockwise);

    // Assert
    EXPECT_DOUBLE_EQ(2.0, polygon.get(1).x());
    EXPECT_DOUBLE_EQ(2.0, PlanarClipping::doubleSignedArea(clockwise));
    EXPECT_DOUBLE_EQ(2.0, clockwise.get(0).x());
}

TEST(PlanarClippingTest, clipSegmentToConvexKeepsThePartInside) {
    // Arrange: a horizontal segment that crosses the unit square
    const java::ArrayList<Vector2Dd> square = rectangle(0, 0, 1, 1);
    Vector2Dd a(-1, 0.25);
    Vector2Dd b(3, 0.25);

    // Act
    const bool kept = PlanarClipping::clipSegmentToConvex(square, &a, &b, 0.0);

    // Assert
    EXPECT_TRUE(kept);
    EXPECT_NEAR(0.0, a.x(), TOLERANCE);
    EXPECT_NEAR(1.0, b.x(), TOLERANCE);
    EXPECT_NEAR(0.25, a.y(), TOLERANCE);
    EXPECT_NEAR(0.25, b.y(), TOLERANCE);
}

TEST(PlanarClippingTest, clipSegmentToConvexRejectsSegmentsOutside) {
    // Arrange: one parallel to an edge, and one that passes by a corner
    java::ArrayList<Vector2Dd> square = rectangle(0, 0, 1, 1);
    Vector2Dd a(-1, 1.5);
    Vector2Dd b(3, 1.5);
    Vector2Dd c(1.5, 0);
    Vector2Dd d(0.9, 2);

    // Act / Assert
    EXPECT_FALSE(PlanarClipping::clipSegmentToConvex(square, &a, &b, 0.0));
    EXPECT_FALSE(PlanarClipping::clipSegmentToConvex(square, &c, &d, 0.0));
}

TEST(PlanarClippingTest, clipSegmentToConvexIgnoresRepeatedVerticesAndWidensByTheTolerance) {
    // Arrange: the first vertex of the square is there twice
    java::ArrayList<Vector2Dd> square;
    square.add(Vector2Dd(0, 0));
    square.add(Vector2Dd(0, 0));
    square.add(Vector2Dd(1, 0));
    square.add(Vector2Dd(1, 1));
    square.add(Vector2Dd(0, 1));
    Vector2Dd a(0.5, -1);
    Vector2Dd b(0.5, 2);

    // Act
    const bool kept = PlanarClipping::clipSegmentToConvex(square, &a, &b, 0.125);

    // Assert
    EXPECT_TRUE(kept);
    EXPECT_NEAR(-0.125, a.y(), TOLERANCE);
    EXPECT_NEAR(1.125, b.y(), TOLERANCE);
}

TEST(PlanarClippingTest, clipToConvexGivesTheIntersection) {
    // Arrange: overlap [0.5, 1] x [0.5, 1]
    java::ArrayList<Vector2Dd> clipped;

    // Act
    PlanarClipping::clipToConvex(rectangle(0.5, 0.5, 2, 2), rectangle(0, 0, 1, 1), &clipped);

    // Assert
    EXPECT_NEAR(0.5, PlanarClipping::doubleSignedArea(clipped), TOLERANCE);
    for ( int i = 0; i < clipped.size(); i++ ) {
        EXPECT_TRUE(clipped.get(i).x() >= 0.5 - TOLERANCE && clipped.get(i).x() <= 1.0 + TOLERANCE);
        EXPECT_TRUE(clipped.get(i).y() >= 0.5 - TOLERANCE && clipped.get(i).y() <= 1.0 + TOLERANCE);
    }
}

TEST(PlanarClippingTest, clipToConvexOfTheTwoSidesOfALineAddsUpToTheWhole) {
    // Arrange: the two halves of [0, 4] x [0, 4] beside the line x = 1.3
    java::ArrayList<Vector2Dd> triangle;
    triangle.add(Vector2Dd(0.2, 0.1));
    triangle.add(Vector2Dd(3.7, 0.9));
    triangle.add(Vector2Dd(1.1, 3.2));
    java::ArrayList<Vector2Dd> left;
    java::ArrayList<Vector2Dd> right;

    // Act
    PlanarClipping::clipToConvex(triangle, rectangle(0, 0, 1.3, 4), &left);
    PlanarClipping::clipToConvex(triangle, rectangle(1.3, 0, 4, 4), &right);

    // Assert
    EXPECT_GT(PlanarClipping::doubleSignedArea(left), 0.0);
    EXPECT_GT(PlanarClipping::doubleSignedArea(right), 0.0);
    EXPECT_NEAR(
        PlanarClipping::doubleSignedArea(triangle),
        PlanarClipping::doubleSignedArea(left) + PlanarClipping::doubleSignedArea(right), TOLERANCE);
}

TEST(PlanarClippingTest, clipToConvexOfDisjointPolygonsIsEmpty) {
    // Arrange
    java::ArrayList<Vector2Dd> clipped;
    clipped.add(Vector2Dd(7, 7));

    // Act
    PlanarClipping::clipToConvex(rectangle(3, 3, 4, 4), rectangle(0, 0, 1, 1), &clipped);

    // Assert
    EXPECT_EQ(0, clipped.size());
}

TEST(PlanarClippingTest, liesOnConvexBoundaryNeedsBothEndsOnOneEdge) {
    // Arrange
    java::ArrayList<Vector2Dd> square = rectangle(0, 0, 1, 1);

    // Act / Assert
    EXPECT_TRUE(PlanarClipping::liesOnConvexBoundary(square, Vector2Dd(1, 0.2), Vector2Dd(1, 0.7), TOLERANCE));
    EXPECT_FALSE(PlanarClipping::liesOnConvexBoundary(square, Vector2Dd(1, 0.2), Vector2Dd(0.5, 1), TOLERANCE));
}

TEST(PlanarClippingTest, classifyPointWithAHole) {
    // Arrange: a square of side 4 with a square hole of side 2, and a loop without area
    Polygon2D polygon;
    addRectangle(&polygon, 0, 0, 4, 4);
    addRectangle(&polygon, 1, 1, 3, 3);
    polygon.nextLoop();
    polygon.addVertex(9, 9);

    // Act / Assert
    EXPECT_EQ(1, PlanarClipping::classifyPoint(polygon, Vector2Dd(0.5, 2), TOLERANCE));
    EXPECT_EQ(-1, PlanarClipping::classifyPoint(polygon, Vector2Dd(2, 2), TOLERANCE));
    EXPECT_EQ(-1, PlanarClipping::classifyPoint(polygon, Vector2Dd(5, 2), TOLERANCE));
    EXPECT_EQ(0, PlanarClipping::classifyPoint(polygon, Vector2Dd(3, 2), TOLERANCE));
    EXPECT_EQ(0, PlanarClipping::classifyPoint(polygon, Vector2Dd(0.05, 2), 0.1));
}

TEST(PlanarClippingTest, clipSegmentToClosedPolygonSkipsTheHole) {
    // Arrange: the line y = 2 crosses the ring in [0, 1] and [3, 4]
    Polygon2D polygon;
    addRectangle(&polygon, 0, 0, 4, 4);
    addRectangle(&polygon, 1, 1, 3, 3);
    java::ArrayList<Vector2Dd> pieces;

    // Act
    PlanarClipping::clipSegmentToClosedPolygon(polygon, Vector2Dd(5, 2), Vector2Dd(-1, 2), TOLERANCE, &pieces);

    // Assert: from the start of the segment to its end
    ASSERT_EQ(4, pieces.size());
    EXPECT_NEAR(4.0, pieces.get(0).x(), TOLERANCE);
    EXPECT_NEAR(3.0, pieces.get(1).x(), TOLERANCE);
    EXPECT_NEAR(1.0, pieces.get(2).x(), TOLERANCE);
    EXPECT_NEAR(0.0, pieces.get(3).x(), TOLERANCE);
}

TEST(PlanarClippingTest, clipSegmentToClosedPolygonJoinsThePartsOfASegmentInside) {
    // Arrange: two rectangles that share the edge x = 1, and a loop without area
    Polygon2D polygon;
    addRectangle(&polygon, 0, 0, 1, 1);
    addRectangle(&polygon, 1, 0, 2, 1);
    polygon.nextLoop();
    polygon.addVertex(0, 0);
    java::ArrayList<Vector2Dd> pieces;
    java::ArrayList<Vector2Dd> none;

    // Act
    PlanarClipping::clipSegmentToClosedPolygon(polygon, Vector2Dd(0.25, 0.5), Vector2Dd(1.75, 0.5), TOLERANCE, &pieces);
    PlanarClipping::clipSegmentToClosedPolygon(polygon, Vector2Dd(0.5, 0.5), Vector2Dd(0.5, 0.5), TOLERANCE, &none);

    // Assert
    ASSERT_EQ(2, pieces.size());
    EXPECT_NEAR(0.25, pieces.get(0).x(), TOLERANCE);
    EXPECT_NEAR(1.75, pieces.get(1).x(), TOLERANCE);
    EXPECT_EQ(0, none.size());
}

TEST(PlanarClippingTest, copyPolygonDropsTheLoopsWithoutArea) {
    // Arrange
    Polygon2D source;
    source.addVertex(9, 9);
    source.nextLoop();
    PlanarClipping::setPolygon(rectangle(0, 0, 4, 4), &source);
    source.nextLoop();
    PlanarClipping::setPolygon(rectangle(1, 1, 3, 3), &source);
    Polygon2D target;

    // Act
    PlanarClipping::copyPolygon(source, &target);

    // Assert
    EXPECT_EQ(2, target.getLoops().size());
    EXPECT_EQ(1, PlanarClipping::classifyPoint(target, Vector2Dd(0.5, 2), TOLERANCE));
    EXPECT_EQ(-1, PlanarClipping::classifyPoint(target, Vector2Dd(2, 2), TOLERANCE));
}

TEST(PlanarClippingTest, hasAreaNeedsALoopOfThreeVertices) {
    // Arrange
    Polygon2D polygon;
    polygon.addVertex(0, 0);
    polygon.addVertex(1, 0);

    // Act / Assert
    EXPECT_FALSE(PlanarClipping::hasArea(polygon));
    polygon.addVertex(0, 1);
    EXPECT_TRUE(PlanarClipping::hasArea(polygon));
}

TEST(PlanarClippingTest, sanitizePolygonMergesVerticesAndDropsSlivers) {
    // Arrange: a square with a repeated vertex, a collinear one and a last vertex
    // on the first; a sliver of width 1e-6; and a square of side 1
    Polygon2D source;
    source.addVertex(0, 0);
    source.addVertex(2, 0);
    source.addVertex(4, 0);
    source.addVertex(4, 1.0e-8);
    source.addVertex(4, 4);
    source.addVertex(0, 4);
    source.addVertex(0, 1.0e-8);
    source.nextLoop();
    PlanarClipping::setPolygon(rectangle(10, 0, 14, 1.0e-6), &source);
    source.nextLoop();
    PlanarClipping::setPolygon(rectangle(20, 0, 21, 1), &source);
    source.nextLoop();
    PlanarClipping::setPolygon(rectangle(30, 0, 30, 0), &source);
    Polygon2D target;

    // Act
    PlanarClipping::sanitizePolygon(source, 1.0e-7, 1.0e-5, &target);

    // Assert
    ASSERT_EQ(2, target.getLoops().size());
    EXPECT_EQ(4, target.getLoops().get(0)->getVertices().size());
    EXPECT_EQ(4, target.getLoops().get(1)->getVertices().size());
    EXPECT_EQ(1, PlanarClipping::classifyPoint(target, Vector2Dd(2, 2), TOLERANCE));
    EXPECT_EQ(1, PlanarClipping::classifyPoint(target, Vector2Dd(20.5, 0.5), TOLERANCE));
}

TEST(PlanarClippingTest, convexHullOfAGridIsItsOutline) {
    // Arrange: the 25 points of a grid, the inner and collinear ones included
    java::ArrayList<Vector2Dd> points;
    for ( int i = 0; i < 25; i++ ) {
        const int k = (i * 7) % 25;
        points.add(Vector2Dd(k % 5, k / 5));
    }
    java::ArrayList<Vector2Dd> hull;

    // Act
    PlanarClipping::convexHull(points, &hull);

    // Assert: the four corners, counterclockwise
    EXPECT_EQ(4, hull.size());
    EXPECT_DOUBLE_EQ(32.0, PlanarClipping::doubleSignedArea(hull));
}

TEST(PlanarClippingTest, convexHullOfTwoPointsIsBothInOrder) {
    // Arrange
    java::ArrayList<Vector2Dd> points;
    points.add(Vector2Dd(3, 1));
    points.add(Vector2Dd(3, 0));
    java::ArrayList<Vector2Dd> hull;

    // Act
    PlanarClipping::convexHull(points, &hull);

    // Assert
    ASSERT_EQ(2, hull.size());
    EXPECT_DOUBLE_EQ(0.0, hull.get(0).y());
    EXPECT_DOUBLE_EQ(1.0, hull.get(1).y());
}
