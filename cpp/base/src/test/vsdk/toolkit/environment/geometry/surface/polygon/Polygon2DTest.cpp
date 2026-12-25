#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/dataStructures/BinaryTreeNode.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"

// Contours of a polygon: classification of the holes, edition and queries.

// Adds one square contour for each pair of center and half side
static void buildSquares(Polygon2D &polygon, const double *centersAndHalfSides, int n) {
    for ( int i = 0; i < 2*n; i += 2 ) {
        const double x = centersAndHalfSides[i];
        const double h = centersAndHalfSides[i+1];
        if ( i > 0 ) {
            polygon.nextLoop();
        }
        polygon.addVertex(x - h, -h);
        polygon.addVertex(x + h, -h);
        polygon.addVertex(x + h, h);
        polygon.addVertex(x - h, h);
    }
}

static void collect(BinaryTreeNode<_Polygon2DContour*> *node, java::ArrayList<_Polygon2DContour*> &contours) {
    if ( node == nullptr ) {
        return;
    }
    contours.add(node->getData());
    collect(node->getChild(), contours);
    collect(node->getSibling(), contours);
}

TEST(Polygon2DTest, given_nestedContours_when_classified_then_theHolesHaveTheirExterior) {
    // Positions of the outer contour, its hole, the island in it, and the hole of the island
    static const int ORDERS[4][4] = {{0, 1, 2, 3}, {3, 2, 1, 0}, {2, 0, 3, 1}, {1, 3, 0, 2}};

    for ( int k = 0; k < 4; k++ ) {
        SCOPED_TRACE(k);
        // 1. Arrange
        const int outer = ORDERS[k][0];
        const int hole = ORDERS[k][1];
        const int island = ORDERS[k][2];
        const int holeOfIsland = ORDERS[k][3];
        double squares[10] = {0, 0, 0, 0, 0, 0, 0, 0, 20, 1};
        squares[2*outer+1] = 4;
        squares[2*hole+1] = 3;
        squares[2*island+1] = 2;
        squares[2*holeOfIsland+1] = 1;
        Polygon2D polygon;
        buildSquares(polygon, squares, 5);

        // Action
        polygon.classifyContourHoles();

        // Assert
        const java::ArrayList<_Polygon2DContour*> &loops = polygon.getLoops();
        java::ArrayList<_Polygon2DContour*> inTree;
        collect(polygon.getHeadNode()->getChild(), inTree);
        EXPECT_EQ(nullptr, loops.get(outer)->getExteriorContour());
        EXPECT_EQ(loops.get(outer), loops.get(hole)->getExteriorContour());
        EXPECT_EQ(nullptr, loops.get(island)->getExteriorContour());
        EXPECT_EQ(loops.get(island), loops.get(holeOfIsland)->getExteriorContour());
        EXPECT_EQ(nullptr, loops.get(4)->getExteriorContour());
        EXPECT_EQ(nullptr, polygon.getHeadNode()->getData());
        EXPECT_EQ(5, inTree.size());
        for ( int i = 0; i < 5; i++ ) {
            EXPECT_TRUE(inTree.contains(loops.get(i)));
        }
    }
}

TEST(Polygon2DTest, given_aContourWithAHole_when_erased_then_theHoleIsErasedToo) {
    // 1. Arrange
    static const double SQUARES[6] = {0, 1, 20, 2, 20, 3};
    Polygon2D polygon;
    buildSquares(polygon, SQUARES, 3);
    polygon.classifyContourHoles();
    _Polygon2DContour *first = polygon.getLoops().get(0);

    // Action
    polygon.eraseLastLoop();
    polygon.eraseLastLoop();
    polygon.addVertex(7, 7);

    // Assert
    ASSERT_EQ(1, polygon.getLoops().size());
    EXPECT_EQ(first, polygon.getLoops().get(0));
    EXPECT_EQ(5, first->getVertices().size());
}

TEST(Polygon2DTest, given_aHoleOfAnIsland_when_theContourAroundIsErased_then_itIsNotAHole) {
    // 1. Arrange
    // Island, its hole, exterior, and the hole which contains the island
    static const double SQUARES[8] = {0, 2, 0, 1, 0, 4, 0, 3};
    Polygon2D polygon;
    buildSquares(polygon, SQUARES, 4);
    polygon.classifyContourHoles();

    // Action
    polygon.eraseLastLoop();

    // Assert
    const java::ArrayList<_Polygon2DContour*> &loops = polygon.getLoops();
    ASSERT_EQ(3, loops.size());
    EXPECT_EQ(loops.get(2), loops.get(0)->getExteriorContour());
    EXPECT_EQ(nullptr, loops.get(1)->getExteriorContour());
    EXPECT_EQ(nullptr, loops.get(2)->getExteriorContour());
}

TEST(Polygon2DTest, given_aPoint_when_comparedWithAContour_then_itIsInsideOutsideOrOnIt) {
    static const double CASES[13][3] = {
        {0, 0, 1}, {0.9, -0.9, 1}, {-3, 0, -1}, {3, 0, -1}, {0, 3, -1}, {3, 1, -1}, {-3, 1, -1},
        {1, 0, 0}, {-1, 0.5, 0}, {0, 1, 0}, {0.5, -1, 0}, {1, 1, 0}, {-1, -1, 0}};
    static const double SQUARE[2] = {0, 1};

    for ( int i = 0; i < 13; i++ ) {
        SCOPED_TRACE(i);
        // 1. Arrange
        Polygon2D polygon;
        buildSquares(polygon, SQUARE, 1);
        const java::ArrayList<Vertex2D> &contour = polygon.getLoops().get(0)->getVertices();
        java::ArrayList<Vertex2D> line;
        line.add(contour.get(0));
        line.add(contour.get(1));
        const Vertex2D point(CASES[i][0], CASES[i][1]);

        // Action
        const int side = Polygon2D::isPointInsideContour(point, contour);
        const int sideOfALine = Polygon2D::isPointInsideContour(point, line);

        // Assert
        EXPECT_EQ((int)CASES[i][2], side);
        EXPECT_EQ(-1, sideOfALine);
    }
}

TEST(Polygon2DTest, given_contours_when_inverted_then_theirVerticesAreInTheOppositeOrder) {
    // 1. Arrange
    Polygon2D polygon;
    polygon.addVertex(1, 2, 0.1, 0.2, 0.3);
    polygon.addVertex(3, 4);
    polygon.pushVertex(5, 6);

    // Action
    polygon.invert();

    // Assert
    const java::ArrayList<Vertex2D> &vertices = polygon.getLoops().get(0)->getVertices();
    ASSERT_EQ(3, vertices.size());
    EXPECT_EQ(3.0, vertices.get(0).getX());
    EXPECT_EQ(1.0, vertices.get(1).getX());
    EXPECT_EQ(5.0, vertices.get(2).getX());
    EXPECT_EQ(0.2, vertices.get(1).getColor().g());
    EXPECT_STREQ("<1.00, 2.00>", vertices.get(1).toString().c_str());
}

TEST(Polygon2DTest, given_contours_when_askingTheBox_then_itContainsThem) {
    // 1. Arrange
    static const double SQUARES[4] = {-5, 1, -10, 2};
    static const double EXPECTED[6] = {-12, -2, 0, -4, 2, 0};
    static const double EXPECTED_CONTOUR[6] = {-12, -2, 0, -8, 2, 0};
    Polygon2D polygon;
    buildSquares(polygon, SQUARES, 2);
    _Polygon2DContour *first = polygon.getLoops().get(0);
    _Polygon2DContour *second = polygon.getLoops().get(1);

    // Action
    double *minMax = polygon.getMinMax();
    double *contourMinMax = second->getMinMax();
    double *emptyMinMax = _Polygon2DContour().getMinMax();

    // Assert
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_EQ(EXPECTED[i], minMax[i]);
        EXPECT_EQ(EXPECTED_CONTOUR[i], contourMinMax[i]);
    }
    EXPECT_GT(emptyMinMax[0], emptyMinMax[3]);
    EXPECT_EQ(16, second->calcMinMaxArea(false));
    EXPECT_LT(first->compareTo(second), 0);
    EXPECT_GT(second->compareTo(first), 0);
    EXPECT_EQ(0, first->compareTo(first));
    delete[] minMax;
    delete[] contourMinMax;
    delete[] emptyMinMax;
}

// Only in C++: in Java the ray queries of a polygon are not implemented
TEST(Polygon2DTest, given_aPolygonWithAHole_when_aRayIsTraced_then_onlyTheHoleIsNotHit) {
    // 1. Arrange
    static const double SQUARES[4] = {0, 1, 0, 3};
    Polygon2D polygon;
    buildSquares(polygon, SQUARES, 2);
    polygon.classifyContourHoles();
    const Vector3Dd down(0, 0, -1);
    const Ray throughTheHole(Vector3Dd(0, 0, 5), down);
    const Ray throughTheRing(Vector3Dd(2, 0.5, 5), down);
    const Ray outside(Vector3Dd(4, 0, 5), down);
    const Ray parallel(Vector3Dd(2, 0.5, 5), Vector3Dd(1, 0, 0));
    const Ray away(Vector3Dd(2, 0.5, 5), Vector3Dd(0, 0, 1));
    RayHit hit;
    RayHit onlyDistance(RayHit::DETAIL_NONE, false);
    RayHit extra;

    // Action
    const bool found = polygon.doIntersectionFirstHit(throughTheRing, &hit);
    const bool foundDistance = polygon.doIntersectionFirstHit(throughTheRing, &onlyDistance);
    Ray *ray = polygon.doIntersectionFirstHit(throughTheRing);
    Ray *noRay = polygon.doIntersectionFirstHit(outside);
    polygon.doExtraInformation(throughTheRing, 5, &extra);
    polygon.doExtraInformation(throughTheRing, 5, nullptr);

    // Assert
    ASSERT_TRUE(found);
    ASSERT_TRUE(foundDistance);
    ASSERT_NE(nullptr, ray);
    EXPECT_EQ(5, hit.getHitDistance());
    EXPECT_EQ(5, onlyDistance.getHitDistance());
    EXPECT_EQ(5, ray->getT());
    EXPECT_EQ(0, Vector3Dd::distance(Vector3Dd(2, 0.5, 0), hit.getPoint()));
    EXPECT_EQ(0, Vector3Dd::distance(Vector3Dd(2, 0.5, 0), extra.getPoint()));
    EXPECT_EQ(0, Vector3Dd::distance(Vector3Dd(0, 0, 1), hit.getNormal()));
    EXPECT_EQ(nullptr, noRay);
    EXPECT_FALSE(polygon.doIntersectionFirstHit(outside, &hit));
    EXPECT_FALSE(polygon.doIntersectionFirstHit(parallel, &hit));
    EXPECT_FALSE(polygon.doIntersectionFirstHit(away, &hit));
    delete ray;
}
