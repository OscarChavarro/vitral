#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/planarPolygonClipper/PlanarPolygonClipper.h"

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
    if ( PlanarPolygonClipper::hasArea(*polygon) ) {
        polygon->nextLoop();
    }
    PlanarPolygonClipper::setPolygon(rectangle(x0, y0, x1, y1), polygon);
}

} // namespace

TEST(PlanarPolygonClipperTest, signedAreaIsPositiveCounterclockwiseAndNegativeClockwise) {
    // Arrange
    java::ArrayList<Vector2Dd> polygon = rectangle(1, 1, 4, 3);
    java::ArrayList<Vector2Dd> reversed;
    for ( int i = 3; i >= 0; i-- ) {
        reversed.add(polygon.get(i));
    }

    // Act / Assert: twice the area 3 x 2
    EXPECT_DOUBLE_EQ(12.0, PlanarPolygonClipper::doubleSignedArea(polygon));
    EXPECT_DOUBLE_EQ(-12.0, PlanarPolygonClipper::doubleSignedArea(reversed));
}

TEST(PlanarPolygonClipperTest, makeCounterClockwiseReversesOnlyClockwisePolygons) {
    // Arrange
    java::ArrayList<Vector2Dd> polygon = rectangle(0, 0, 2, 1);
    java::ArrayList<Vector2Dd> clockwise;
    clockwise.add(Vector2Dd(0, 0));
    clockwise.add(Vector2Dd(0, 1));
    clockwise.add(Vector2Dd(2, 0));

    // Act
    PlanarPolygonClipper::makeCounterClockwise(&polygon);
    PlanarPolygonClipper::makeCounterClockwise(&clockwise);

    // Assert
    EXPECT_DOUBLE_EQ(2.0, polygon.get(1).x());
    EXPECT_DOUBLE_EQ(2.0, PlanarPolygonClipper::doubleSignedArea(clockwise));
    EXPECT_DOUBLE_EQ(2.0, clockwise.get(0).x());
}

TEST(PlanarPolygonClipperTest, clipSegmentToConvexKeepsThePartInside) {
    // Arrange: a horizontal segment that crosses the unit square
    const java::ArrayList<Vector2Dd> square = rectangle(0, 0, 1, 1);
    Vector2Dd a(-1, 0.25);
    Vector2Dd b(3, 0.25);

    // Act
    const bool kept = PlanarPolygonClipper::clipSegmentToConvex(square, &a, &b, 0.0);

    // Assert
    EXPECT_TRUE(kept);
    EXPECT_NEAR(0.0, a.x(), TOLERANCE);
    EXPECT_NEAR(1.0, b.x(), TOLERANCE);
    EXPECT_NEAR(0.25, a.y(), TOLERANCE);
    EXPECT_NEAR(0.25, b.y(), TOLERANCE);
}

TEST(PlanarPolygonClipperTest, clipSegmentToConvexRejectsSegmentsOutside) {
    // Arrange: one parallel to an edge, and one that passes by a corner
    java::ArrayList<Vector2Dd> square = rectangle(0, 0, 1, 1);
    Vector2Dd a(-1, 1.5);
    Vector2Dd b(3, 1.5);
    Vector2Dd c(1.5, 0);
    Vector2Dd d(0.9, 2);

    // Act / Assert
    EXPECT_FALSE(PlanarPolygonClipper::clipSegmentToConvex(square, &a, &b, 0.0));
    EXPECT_FALSE(PlanarPolygonClipper::clipSegmentToConvex(square, &c, &d, 0.0));
}

TEST(PlanarPolygonClipperTest, clipSegmentToConvexIgnoresRepeatedVerticesAndWidensByTheTolerance) {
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
    const bool kept = PlanarPolygonClipper::clipSegmentToConvex(square, &a, &b, 0.125);

    // Assert
    EXPECT_TRUE(kept);
    EXPECT_NEAR(-0.125, a.y(), TOLERANCE);
    EXPECT_NEAR(1.125, b.y(), TOLERANCE);
}

TEST(PlanarPolygonClipperTest, clipToConvexGivesTheIntersection) {
    // Arrange: overlap [0.5, 1] x [0.5, 1]
    java::ArrayList<Vector2Dd> clipped;

    // Act
    PlanarPolygonClipper::clipToConvex(rectangle(0.5, 0.5, 2, 2), rectangle(0, 0, 1, 1), &clipped);

    // Assert
    EXPECT_NEAR(0.5, PlanarPolygonClipper::doubleSignedArea(clipped), TOLERANCE);
    for ( int i = 0; i < clipped.size(); i++ ) {
        EXPECT_TRUE(clipped.get(i).x() >= 0.5 - TOLERANCE && clipped.get(i).x() <= 1.0 + TOLERANCE);
        EXPECT_TRUE(clipped.get(i).y() >= 0.5 - TOLERANCE && clipped.get(i).y() <= 1.0 + TOLERANCE);
    }
}

TEST(PlanarPolygonClipperTest, clipToConvexOfTheTwoSidesOfALineAddsUpToTheWhole) {
    // Arrange: the two halves of [0, 4] x [0, 4] beside the line x = 1.3
    java::ArrayList<Vector2Dd> triangle;
    triangle.add(Vector2Dd(0.2, 0.1));
    triangle.add(Vector2Dd(3.7, 0.9));
    triangle.add(Vector2Dd(1.1, 3.2));
    java::ArrayList<Vector2Dd> left;
    java::ArrayList<Vector2Dd> right;

    // Act
    PlanarPolygonClipper::clipToConvex(triangle, rectangle(0, 0, 1.3, 4), &left);
    PlanarPolygonClipper::clipToConvex(triangle, rectangle(1.3, 0, 4, 4), &right);

    // Assert
    EXPECT_GT(PlanarPolygonClipper::doubleSignedArea(left), 0.0);
    EXPECT_GT(PlanarPolygonClipper::doubleSignedArea(right), 0.0);
    EXPECT_NEAR(
        PlanarPolygonClipper::doubleSignedArea(triangle),
        PlanarPolygonClipper::doubleSignedArea(left) + PlanarPolygonClipper::doubleSignedArea(right), TOLERANCE);
}

TEST(PlanarPolygonClipperTest, clipToConvexOfDisjointPolygonsIsEmpty) {
    // Arrange
    java::ArrayList<Vector2Dd> clipped;
    clipped.add(Vector2Dd(7, 7));

    // Act
    PlanarPolygonClipper::clipToConvex(rectangle(3, 3, 4, 4), rectangle(0, 0, 1, 1), &clipped);

    // Assert
    EXPECT_EQ(0, clipped.size());
}

TEST(PlanarPolygonClipperTest, liesOnConvexBoundaryNeedsBothEndsOnOneEdge) {
    // Arrange
    java::ArrayList<Vector2Dd> square = rectangle(0, 0, 1, 1);

    // Act / Assert
    EXPECT_TRUE(PlanarPolygonClipper::liesOnConvexBoundary(square, Vector2Dd(1, 0.2), Vector2Dd(1, 0.7), TOLERANCE));
    EXPECT_FALSE(PlanarPolygonClipper::liesOnConvexBoundary(square, Vector2Dd(1, 0.2), Vector2Dd(0.5, 1), TOLERANCE));
}

TEST(PlanarPolygonClipperTest, classifyPointWithAHole) {
    // Arrange: a square of side 4 with a square hole of side 2, and a loop without area
    Polygon2D polygon;
    addRectangle(&polygon, 0, 0, 4, 4);
    addRectangle(&polygon, 1, 1, 3, 3);
    polygon.nextLoop();
    polygon.addVertex(9, 9);

    // Act / Assert
    EXPECT_EQ(1, PlanarPolygonClipper::classifyPoint(polygon, Vector2Dd(0.5, 2), TOLERANCE));
    EXPECT_EQ(-1, PlanarPolygonClipper::classifyPoint(polygon, Vector2Dd(2, 2), TOLERANCE));
    EXPECT_EQ(-1, PlanarPolygonClipper::classifyPoint(polygon, Vector2Dd(5, 2), TOLERANCE));
    EXPECT_EQ(0, PlanarPolygonClipper::classifyPoint(polygon, Vector2Dd(3, 2), TOLERANCE));
    EXPECT_EQ(0, PlanarPolygonClipper::classifyPoint(polygon, Vector2Dd(0.05, 2), 0.1));
}

TEST(PlanarPolygonClipperTest, clipSegmentToClosedPolygonSkipsTheHole) {
    // Arrange: the line y = 2 crosses the ring in [0, 1] and [3, 4]
    Polygon2D polygon;
    addRectangle(&polygon, 0, 0, 4, 4);
    addRectangle(&polygon, 1, 1, 3, 3);
    java::ArrayList<Vector2Dd> pieces;

    // Act
    PlanarPolygonClipper::clipSegmentToClosedPolygon(polygon, Vector2Dd(5, 2), Vector2Dd(-1, 2), TOLERANCE, &pieces);

    // Assert: from the start of the segment to its end
    ASSERT_EQ(4, pieces.size());
    EXPECT_NEAR(4.0, pieces.get(0).x(), TOLERANCE);
    EXPECT_NEAR(3.0, pieces.get(1).x(), TOLERANCE);
    EXPECT_NEAR(1.0, pieces.get(2).x(), TOLERANCE);
    EXPECT_NEAR(0.0, pieces.get(3).x(), TOLERANCE);
}

TEST(PlanarPolygonClipperTest, clipSegmentToClosedPolygonJoinsThePartsOfASegmentInside) {
    // Arrange: two rectangles that share the edge x = 1, and a loop without area
    Polygon2D polygon;
    addRectangle(&polygon, 0, 0, 1, 1);
    addRectangle(&polygon, 1, 0, 2, 1);
    polygon.nextLoop();
    polygon.addVertex(0, 0);
    java::ArrayList<Vector2Dd> pieces;
    java::ArrayList<Vector2Dd> none;

    // Act
    PlanarPolygonClipper::clipSegmentToClosedPolygon(polygon, Vector2Dd(0.25, 0.5), Vector2Dd(1.75, 0.5), TOLERANCE, &pieces);
    PlanarPolygonClipper::clipSegmentToClosedPolygon(polygon, Vector2Dd(0.5, 0.5), Vector2Dd(0.5, 0.5), TOLERANCE, &none);

    // Assert
    ASSERT_EQ(2, pieces.size());
    EXPECT_NEAR(0.25, pieces.get(0).x(), TOLERANCE);
    EXPECT_NEAR(1.75, pieces.get(1).x(), TOLERANCE);
    EXPECT_EQ(0, none.size());
}

TEST(PlanarPolygonClipperTest, copyPolygonDropsTheLoopsWithoutArea) {
    // Arrange
    Polygon2D source;
    source.addVertex(9, 9);
    source.nextLoop();
    PlanarPolygonClipper::setPolygon(rectangle(0, 0, 4, 4), &source);
    source.nextLoop();
    PlanarPolygonClipper::setPolygon(rectangle(1, 1, 3, 3), &source);
    Polygon2D target;

    // Act
    PlanarPolygonClipper::copyPolygon(source, &target);

    // Assert
    EXPECT_EQ(2, target.getLoops().size());
    EXPECT_EQ(1, PlanarPolygonClipper::classifyPoint(target, Vector2Dd(0.5, 2), TOLERANCE));
    EXPECT_EQ(-1, PlanarPolygonClipper::classifyPoint(target, Vector2Dd(2, 2), TOLERANCE));
}

TEST(PlanarPolygonClipperTest, hasAreaNeedsALoopOfThreeVertices) {
    // Arrange
    Polygon2D polygon;
    polygon.addVertex(0, 0);
    polygon.addVertex(1, 0);

    // Act / Assert
    EXPECT_FALSE(PlanarPolygonClipper::hasArea(polygon));
    polygon.addVertex(0, 1);
    EXPECT_TRUE(PlanarPolygonClipper::hasArea(polygon));
}

TEST(PlanarPolygonClipperTest, sanitizePolygonMergesVerticesAndDropsSlivers) {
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
    PlanarPolygonClipper::setPolygon(rectangle(10, 0, 14, 1.0e-6), &source);
    source.nextLoop();
    PlanarPolygonClipper::setPolygon(rectangle(20, 0, 21, 1), &source);
    source.nextLoop();
    PlanarPolygonClipper::setPolygon(rectangle(30, 0, 30, 0), &source);
    Polygon2D target;

    // Act
    PlanarPolygonClipper::sanitizePolygon(source, 1.0e-7, 1.0e-5, &target);

    // Assert
    ASSERT_EQ(2, target.getLoops().size());
    EXPECT_EQ(4, target.getLoops().get(0)->getVertices().size());
    EXPECT_EQ(4, target.getLoops().get(1)->getVertices().size());
    EXPECT_EQ(1, PlanarPolygonClipper::classifyPoint(target, Vector2Dd(2, 2), TOLERANCE));
    EXPECT_EQ(1, PlanarPolygonClipper::classifyPoint(target, Vector2Dd(20.5, 0.5), TOLERANCE));
}

TEST(PlanarPolygonClipperTest, convexHullOfAGridIsItsOutline) {
    // Arrange: the 25 points of a grid, the inner and collinear ones included
    java::ArrayList<Vector2Dd> points;
    for ( int i = 0; i < 25; i++ ) {
        const int k = (i * 7) % 25;
        points.add(Vector2Dd(k % 5, k / 5));
    }
    java::ArrayList<Vector2Dd> hull;

    // Act
    PlanarPolygonClipper::convexHull(points, &hull);

    // Assert: the four corners, counterclockwise
    EXPECT_EQ(4, hull.size());
    EXPECT_DOUBLE_EQ(32.0, PlanarPolygonClipper::doubleSignedArea(hull));
}

TEST(PlanarPolygonClipperTest, convexHullOfTwoPointsIsBothInOrder) {
    // Arrange
    java::ArrayList<Vector2Dd> points;
    points.add(Vector2Dd(3, 1));
    points.add(Vector2Dd(3, 0));
    java::ArrayList<Vector2Dd> hull;

    // Act
    PlanarPolygonClipper::convexHull(points, &hull);

    // Assert
    ASSERT_EQ(2, hull.size());
    EXPECT_DOUBLE_EQ(0.0, hull.get(0).y());
    EXPECT_DOUBLE_EQ(1.0, hull.get(1).y());
}

TEST(PlanarPolygonClipperTest, clipToRightSideKeepsThePartAtTheRightOfTheDirection) {
    // Arrange: a square of side 2, and the line x = 0.5 upwards
    java::ArrayList<Vector2Dd> square;
    square.add(Vector2Dd(0, 0));
    square.add(Vector2Dd(2, 0));
    square.add(Vector2Dd(2, 2));
    square.add(Vector2Dd(0, 2));

    // Act
    const java::ArrayList<Vector2Dd> right =
        PlanarPolygonClipper::clipToRightSide(square, Vector2Dd(0.5, 7), Vector2Dd(0, 3), 0.001);
    const java::ArrayList<Vector2Dd> touched =
        PlanarPolygonClipper::clipToRightSide(square, Vector2Dd(0.0005, 0), Vector2Dd(0, 1), 0.001);
    const java::ArrayList<Vector2Dd> nothing =
        PlanarPolygonClipper::clipToRightSide(square, Vector2Dd(2, 0), Vector2Dd(0, 1), 0.001);
    const java::ArrayList<Vector2Dd> withoutLine =
        PlanarPolygonClipper::clipToRightSide(square, Vector2Dd(1, 1), Vector2Dd(0, 0), 0.001);

    // Assert
    EXPECT_DOUBLE_EQ(6.0, PlanarPolygonClipper::doubleSignedArea(right));
    EXPECT_DOUBLE_EQ(8.0, PlanarPolygonClipper::doubleSignedArea(touched));
    EXPECT_EQ(0, nothing.size());
    EXPECT_EQ(4, withoutLine.size());
}

TEST(PlanarPolygonClipperTest, clipToHalfPlaneCutsAContour) {
    // Arrange: a triangle, and the half-planes x >= 1, x >= -1 and x >= 3
    java::ArrayList<Vertex2D> triangle;
    triangle.add(Vertex2D(0, 0));
    triangle.add(Vertex2D(2, 0));
    triangle.add(Vertex2D(2, 2));

    // Act
    const java::ArrayList<Vector2Dd> part = PlanarPolygonClipper::clipToHalfPlane(triangle, 1, 0, -1);

    // Assert
    EXPECT_EQ(4, part.size());
    EXPECT_DOUBLE_EQ(3.0, PlanarPolygonClipper::doubleSignedArea(part));
    EXPECT_EQ(3, PlanarPolygonClipper::clipToHalfPlane(triangle, 1, 0, 1).size());
    EXPECT_EQ(0, PlanarPolygonClipper::clipToHalfPlane(triangle, 1, 0, -3).size());
}
