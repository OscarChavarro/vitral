#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/genericPolygonClipper/PolygonTopologicalMerger.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"

// Union of the contours of a polygon which share edges. The contours of the
// operand are counterclockwise, and in the result the interior stays at the
// left: its signed area is the area of the union.

static const double EPSILON = 1e-9;

// The new polygons have an empty contour, that the first one uses
static void startContour(Polygon2D &polygon) {
    if ( !polygon.getLoops().get(polygon.getLoops().size() - 1)->getVertices().isEmpty() ) {
        polygon.nextLoop();
    }
}

static void addRectangle(Polygon2D &polygon, double x0, double y0, double x1, double y1) {
    startContour(polygon);
    polygon.addVertex(x0, y0);
    polygon.addVertex(x1, y0);
    polygon.addVertex(x1, y1);
    polygon.addVertex(x0, y1);
}

static double areaOf(const Polygon2D &polygon) {
    double area = 0;
    for ( int i = 0; i < polygon.getLoops().size(); i++ ) {
        const java::ArrayList<Vertex2D> &v = polygon.getLoops().get(i)->getVertices();
        for ( int j = 0; j < v.size(); j++ ) {
            const Vertex2D &a = v.get(j);
            const Vertex2D &b = v.get((j + 1) % v.size());
            area += (a.getX()*b.getY() - b.getX()*a.getY())/2;
        }
    }
    return area;
}

static double lengthOf(const Polygon2D &polygon) {
    double length = 0;
    for ( int i = 0; i < polygon.getLoops().size(); i++ ) {
        const java::ArrayList<Vertex2D> &v = polygon.getLoops().get(i)->getVertices();
        for ( int j = 0; j < v.size(); j++ ) {
            const Vertex2D &a = v.get(j);
            const Vertex2D &b = v.get((j + 1) % v.size());
            length += std::sqrt((a.getX() - b.getX())*(a.getX() - b.getX()) + (a.getY() - b.getY())*(a.getY() - b.getY()));
        }
    }
    return length;
}

TEST(PolygonTopologicalMergerTest, given_twoSquaresWithACommonEdge_when_merged_then_theEdgeIsRemoved) {
    // 1. Arrange
    Polygon2D polygon;
    addRectangle(polygon, 0, 0, 1, 1);
    addRectangle(polygon, 1, 0, 2, 1);

    // Action
    PolygonTopologicalMerger().mergeInPlace(&polygon);

    // Assert
    ASSERT_EQ(1, polygon.getLoops().size());
    EXPECT_NEAR(2, areaOf(polygon), EPSILON);
    EXPECT_NEAR(6, lengthOf(polygon), EPSILON);
}

// The common line has a vertex of the upper squares in the middle of the lower edge
TEST(PolygonTopologicalMergerTest, given_edgesOfDifferentLength_when_merged_then_theyAreDividedAndRemoved) {
    // 1. Arrange
    Polygon2D polygon;
    addRectangle(polygon, 0, 0, 2, 1);
    addRectangle(polygon, 0, 1, 1, 2);
    addRectangle(polygon, 1, 1, 2, 2);

    // Action
    PolygonTopologicalMerger().mergeInPlace(&polygon);

    // Assert
    ASSERT_EQ(1, polygon.getLoops().size());
    EXPECT_NEAR(4, areaOf(polygon), EPSILON);
    EXPECT_NEAR(8, lengthOf(polygon), EPSILON);
}

static double minimumX(const Polygon2D &polygon, long int loop) {
    double minimum = 1e30;
    for ( long int i = 0; i < polygon.getLoops().get(loop)->getVertices().size(); i++ ) {
        minimum = java::Math::min(minimum, polygon.getLoops().get(loop)->getVertices().get(i).getX());
    }
    return minimum;
}

TEST(PolygonTopologicalMergerTest, given_repeatedContours_when_merged_then_onlyOneIsKept) {
    // 1. Arrange
    // Near the origin the contours are found by an index, and far from it one by one
    static const double OFFSETS[3] = {0, -3, 3.0e6};

    for ( int k = 0; k < 3; k++ ) {
        SCOPED_TRACE(k);
        const double x = OFFSETS[k];
        Polygon2D polygon;
        addRectangle(polygon, x, 0, x + 1, 1);
        polygon.nextLoop();
        polygon.addVertex(x + 1, 1);
        polygon.addVertex(x, 1);
        polygon.addVertex(x, 0);
        polygon.addVertex(x + 1, 0);
        addRectangle(polygon, x + 5, 0, x + 6, 1);
        addRectangle(polygon, x, 0, x + 1, 1);

        // Action
        PolygonTopologicalMerger().mergeInPlace(&polygon);

        // Assert
        ASSERT_EQ(2, polygon.getLoops().size());
        EXPECT_NEAR(8, lengthOf(polygon), 1e-6);
        // The order of the contours is not given
        const double first = minimumX(polygon, 0);
        const double second = minimumX(polygon, 1);
        EXPECT_NEAR(x, java::Math::min(first, second), 1e-6);
        EXPECT_NEAR(x + 5, java::Math::max(first, second), 1e-6);
    }
}

// The contours far from the origin are also compared with the ones near it
TEST(PolygonTopologicalMergerTest, given_contoursNearAndFarFromTheOrigin_when_merged_then_allAreCompared) {
    // 1. Arrange
    static const double OFFSETS[5] = {3.0e6, 0, 3.0e6, 0, 7};
    Polygon2D polygon;
    for ( int i = 0; i < 5; i++ ) {
        addRectangle(polygon, OFFSETS[i], 0, OFFSETS[i] + 1, 1);
    }

    // Action
    PolygonTopologicalMerger().mergeInPlace(&polygon);

    // Assert
    EXPECT_EQ(3, polygon.getLoops().size());
    EXPECT_NEAR(12, lengthOf(polygon), 1e-6);
}

TEST(PolygonTopologicalMergerTest, given_oppositeContours_when_merged_then_nothingIsLeft) {
    // 1. Arrange
    Polygon2D polygon;
    addRectangle(polygon, 0, 0, 1, 1);
    polygon.nextLoop();
    polygon.addVertex(0, 1);
    polygon.addVertex(1, 1);
    polygon.addVertex(1, 0);
    polygon.addVertex(0, 0);

    // Action
    PolygonTopologicalMerger().mergeInPlace(&polygon);

    // Assert
    ASSERT_EQ(1, polygon.getLoops().size());
    EXPECT_TRUE(polygon.getLoops().get(0)->getVertices().isEmpty());
}

TEST(PolygonTopologicalMergerTest, given_degeneratedContours_when_merged_then_theyAreCleanedOrRemoved) {
    // 1. Arrange
    Polygon2D polygon;
    // A square with repeated vertices, vertices in the middle of its edges, and closed
    static const double SQUARE[9][2] = {
        {0, 0}, {1, 0}, {2, 0}, {2, 0}, {2, 2}, {1, 2}, {0, 2}, {0, 1}, {0, 0}};
    for ( int i = 0; i < 9; i++ ) {
        polygon.addVertex(SQUARE[i][0], SQUARE[i][1], 0.25, 0.5, 0.75);
    }
    // Two points, a line, and an empty contour
    polygon.nextLoop();
    polygon.addVertex(5, 5);
    polygon.addVertex(6, 6);
    polygon.nextLoop();
    polygon.addVertex(5, 5);
    polygon.addVertex(6, 6);
    polygon.addVertex(8, 8);
    polygon.nextLoop();

    // Action
    PolygonTopologicalMerger().mergeInPlace(&polygon);

    // Assert
    ASSERT_EQ(1, polygon.getLoops().size());
    const java::ArrayList<Vertex2D> &vertices = polygon.getLoops().get(0)->getVertices();
    ASSERT_EQ(4, vertices.size());
    EXPECT_NEAR(4, areaOf(polygon), EPSILON);
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_EQ(0.25, vertices.get(i).getColor().r());
        EXPECT_EQ(0.5, vertices.get(i).getColor().g());
        EXPECT_EQ(0.75, vertices.get(i).getColor().b());
    }
}

TEST(PolygonTopologicalMergerTest, given_noContours_when_merged_then_thereIsAnEmptyOne) {
    // 1. Arrange
    Polygon2D polygon;

    // Action
    PolygonTopologicalMerger().mergeInPlace(&polygon);
    PolygonTopologicalMerger().mergeInPlace(nullptr);

    // Assert
    ASSERT_EQ(1, polygon.getLoops().size());
    EXPECT_TRUE(polygon.getLoops().get(0)->getVertices().isEmpty());
}

TEST(PolygonTopologicalMergerTest, given_aGapSmallerThanTheTolerance_when_merged_then_itIsClosed) {
    // 1. Arrange
    Polygon2D polygon;
    Polygon2D separated;
    addRectangle(polygon, 0, 0, 1, 1);
    addRectangle(polygon, 1.004, 0, 2, 1);
    addRectangle(separated, 0, 0, 1, 1);
    addRectangle(separated, 1.004, 0, 2, 1);

    // Action
    PolygonTopologicalMerger().mergeInPlace(&polygon, 0.01);
    PolygonTopologicalMerger().mergeInPlace(&separated);

    // Assert
    EXPECT_EQ(1, polygon.getLoops().size());
    EXPECT_NEAR(2, areaOf(polygon), 0.01);
    EXPECT_EQ(2, separated.getLoops().size());
    EXPECT_NEAR(1.996, areaOf(separated), EPSILON);
}

// Some cells of a grid, each one divided in two triangles, in any order: the
// boundary has the sides between a cell of the set and one which is not in it
TEST(PolygonTopologicalMergerTest, given_randomCellsOfAGrid_when_merged_then_onlyTheirBoundaryIsLeft) {
    for ( int example = 0; example < 50; example++ ) {
        SCOPED_TRACE(example);
        // 1. Arrange
        java::Random random(example);
        const int n = 6;
        bool cells[8][8] = {};
        int numberOfCells = 0;
        java::ArrayList<int> triangles;
        for ( int i = 1; i <= n; i++ ) {
            for ( int j = 1; j <= n; j++ ) {
                cells[i][j] = example == 0 || random.nextInt(3) > 0;
                if ( cells[i][j] ) {
                    numberOfCells++;
                    triangles.add(random.nextInt((int)triangles.size() + 1), 2*(8*i + j));
                    triangles.add(random.nextInt((int)triangles.size() + 1), 2*(8*i + j) + 1);
                }
            }
        }
        int sides = 0;
        for ( int i = 0; i <= n; i++ ) {
            for ( int j = 0; j <= n; j++ ) {
                sides += (cells[i][j] != cells[i+1][j] ? 1 : 0) + (cells[i][j] != cells[i][j+1] ? 1 : 0);
            }
        }
        Polygon2D polygon;
        for ( int k = 0; k < triangles.size(); k++ ) {
            const int i = triangles.get(k)/16;
            const int j = triangles.get(k)/2 % 8;
            const int upper = triangles.get(k) % 2;
            startContour(polygon);
            polygon.addVertex(i, j);
            polygon.addVertex(i + 1, j + upper);
            polygon.addVertex(i + 1 - upper, j + 1);
        }

        // Action
        PolygonTopologicalMerger().mergeInPlace(&polygon);

        // Assert
        EXPECT_NEAR(numberOfCells, areaOf(polygon), EPSILON);
        EXPECT_NEAR(sides, lengthOf(polygon), EPSILON);
    }
}
