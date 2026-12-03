#include <gtest/gtest.h>

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulator.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"

static void addSquare(Polygon2D& polygon, double minimum, double maximum, bool isClockwise)
{
    polygon.addVertex(minimum, minimum);
    if (isClockwise) {
        polygon.addVertex(minimum, maximum);
        polygon.addVertex(maximum, maximum);
        polygon.addVertex(maximum, minimum);
    }
    else {
        polygon.addVertex(maximum, minimum);
        polygon.addVertex(maximum, maximum);
        polygon.addVertex(minimum, maximum);
    }
}

static void checkSquareWithHole(bool isOuterClockwise, bool isHoleClockwise)
{
    Polygon2D polygon;
    addSquare(polygon, 0.0, 4.0, isOuterClockwise);
    polygon.nextLoop();
    addSquare(polygon, 1.0, 3.0, isHoleClockwise);

    const MonotoneDecompositionTriangulator monotone;
    const PolygonTriangulator& triangulator = monotone;
    const PolygonTriangulation triangulation = triangulator.triangulate(polygon);

    EXPECT_EQ(8, triangulation.getInputVertexCount());
    EXPECT_EQ(8, triangulation.getVertexCount());
    EXPECT_EQ(8, triangulation.getTriangleCount());
    EXPECT_TRUE(triangulation.getVertex(4) == Vector2Dd(1.0, 1.0));
    double area = 0.0;
    for (long int i = 0; i < triangulation.getTriangleCount(); ++i) {
        EXPECT_GT(triangulation.computeSignedArea(i), 0.0);
        area += triangulation.computeSignedArea(i);
    }
    EXPECT_NEAR(12.0, area, 1e-12);
}

TEST(PolygonTriangulatorTest, MonotoneDecompositionCoversSquareWithHole)
{
    checkSquareWithHole(false, true);
    checkSquareWithHole(false, false);
    checkSquareWithHole(true, true);
    checkSquareWithHole(true, false);
}

TEST(PolygonTriangulatorTest, MonotoneDecompositionOfEmptyPolygonHasNoTriangles)
{
    const Polygon2D polygon;
    const PolygonTriangulation triangulation = MonotoneDecompositionTriangulator().triangulate(polygon);
    EXPECT_EQ(0, triangulation.getVertexCount());
    EXPECT_EQ(0, triangulation.getTriangleCount());
}

TEST(PolygonTriangulatorTest, AddedVerticesFollowTheOnesOfThePolygon)
{
    Polygon2D polygon;
    addSquare(polygon, 0.0, 2.0, false);
    PolygonTriangulation triangulation(polygon);
    EXPECT_EQ(0, triangulation.getTriangleCount());
    EXPECT_EQ(4, triangulation.addVertex(Vector2Dd(1.0, 1.0)));
    triangulation.addTriangle(0, 1, 4);
    EXPECT_EQ(4, triangulation.getInputVertexCount());
    EXPECT_EQ(5, triangulation.getVertexCount());
    EXPECT_EQ(4, triangulation.getTriangleVertexIndex(0, 2));
    EXPECT_DOUBLE_EQ(1.0, triangulation.computeSignedArea(0));
}
