#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/genericPolygonClipper/_Polygon2DWA.h"

static void addVertices(Polygon2D &polygon, const double *v, int n) {
    for ( int i = 0; i < n; i++ ) {
        polygon.addVertex(v[2*i], v[2*i + 1], 0.25*i, 0.5, 1);
    }
}

static void expectContour(const double *v, int n, _Polygon2DContourWA *contour) {
    ASSERT_EQ(n, contour->getVertices().size());
    _DoubleLinkedListNode<_VertexNode2D> *node = contour->getVertices().getHead();
    for ( int i = 0; i < n; i++, node = node->getNext() ) {
        EXPECT_EQ(v[2*i], node->getData().getX()) << i;
        EXPECT_EQ(v[2*i + 1], node->getData().getY()) << i;
    }
}

TEST(_Polygon2DWATest, given_repeatedAndCollinearVertices_when_copiedClean_then_onlyTheCornersRemain) {
    // 1. Arrange
    // The rectangle starts at a corner, and then in the middle of a side
    static const double RECTANGLE[12] = {0, 0, 2, 0, 4, 0, 4, 0, 4, 3, 0, 3};
    static const double CORNERS[8] = {0, 0, 4, 0, 4, 3, 0, 3};
    static const double SHIFTED[10] = {2, 0, 4, 0, 4, 3, 0, 3, 0, 0};
    static const double SHIFTED_CORNERS[8] = {4, 0, 4, 3, 0, 3, 0, 0};
    Polygon2D polygon;
    addVertices(polygon, RECTANGLE, 6);
    polygon.nextLoop();
    addVertices(polygon, SHIFTED, 5);

    // Action
    const _Polygon2DWA clean(polygon, true);
    const _Polygon2DWA all(polygon, false);

    // Assert
    ASSERT_EQ(2, clean.getLoops().size());
    expectContour(CORNERS, 4, clean.getLoops().get(0));
    ASSERT_EQ(4, clean.getLoops().get(1)->getVertices().size());
    double area = 0;
    _DoubleLinkedListNode<_VertexNode2D> *node = clean.getLoops().get(1)->getVertices().getHead();
    for ( int i = 0; i < 4; i++, node = node->getNext() ) {
        area += 0.5*(node->getData().getX()*node->getNext()->getData().getY() - node->getData().getY()*node->getNext()->getData().getX());
        bool isCorner = false;
        for ( int k = 0; k < 4; k++ ) {
            isCorner = isCorner || (SHIFTED_CORNERS[2*k] == node->getData().getX() && SHIFTED_CORNERS[2*k + 1] == node->getData().getY());
        }
        EXPECT_TRUE(isCorner) << i;
    }
    EXPECT_NEAR(12, area, 1e-12);
    ASSERT_EQ(2, all.getLoops().size());
    expectContour(RECTANGLE, 6, all.getLoops().get(0));
    expectContour(SHIFTED, 5, all.getLoops().get(1));
    EXPECT_EQ(0.25, all.getLoops().get(0)->getVertices().getHead()->getNext()->getData().getColor().r());
}

TEST(_Polygon2DWATest, given_contoursWithoutArea_when_copiedClean_then_theyAreNotCopied) {
    // 1. Arrange
    static const double SQUARE[8] = {0, 0, 1, 0, 1, 1, 0, 1};
    static const double SEGMENT[6] = {5, 0, 6, 0, 7, 0};
    static const double REPEATED[6] = {5, 5, 5, 5, 5, 5};
    Polygon2D polygon;
    // The first contour is empty
    polygon.nextLoop();
    addVertices(polygon, SQUARE, 4);
    polygon.nextLoop();
    addVertices(polygon, SEGMENT, 3);
    polygon.nextLoop();
    addVertices(polygon, REPEATED, 3);
    polygon.nextLoop();
    addVertices(polygon, SQUARE, 1);

    // Action
    const _Polygon2DWA clean(polygon, true);
    const _Polygon2DWA all(polygon, false);

    // Assert
    ASSERT_EQ(1, clean.getLoops().size());
    expectContour(SQUARE, 4, clean.getLoops().get(0));
    ASSERT_EQ(5, all.getLoops().size());
    EXPECT_EQ(0, all.getLoops().get(0)->getVertices().size());
    expectContour(SEGMENT, 3, all.getLoops().get(2));
    expectContour(REPEATED, 3, all.getLoops().get(3));
    expectContour(SQUARE, 1, all.getLoops().get(4));
}

// The distance to merge two vertices is a fraction of the scale
TEST(_Polygon2DWATest, given_aLargeScale_when_copiedClean_then_theNearVerticesAreMerged) {
    // 1. Arrange
    static const double PENTAGON[10] = {0, 0, 4, 0, 4.05, 0.05, 4, 4, 0, 4};
    static const double MERGED[8] = {0, 0, 4, 0, 4, 4, 0, 4};
    Polygon2D polygon;
    addVertices(polygon, PENTAGON, 5);

    // Action
    const _Polygon2DWA unitScale(polygon, true);
    const _Polygon2DWA largeScale(polygon, true, 1000);

    // Assert
    expectContour(PENTAGON, 5, unitScale.getLoops().get(0));
    expectContour(MERGED, 4, largeScale.getLoops().get(0));
}
