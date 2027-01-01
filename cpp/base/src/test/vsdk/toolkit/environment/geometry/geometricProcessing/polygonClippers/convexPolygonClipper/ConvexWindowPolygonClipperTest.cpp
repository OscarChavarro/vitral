#include <cmath>
#include <gtest/gtest.h>
#include "java/util/Random.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/convexPolygonClipper/ConvexWindowPolygonClipper.h"

// The window [-1, 1] x [-1, 1], in homogeneous coordinates
static const HomogeneousHalfSpace WINDOW[4] = {
    HomogeneousHalfSpace(-1, 0, 0, -1), HomogeneousHalfSpace(1, 0, 0, -1),
    HomogeneousHalfSpace(0, -1, 0, -1), HomogeneousHalfSpace(0, 1, 0, -1)};
static const unsigned long MASK =
    ScreenPolygon::attributeBit(PolygonVertex::SX) | ScreenPolygon::attributeBit(PolygonVertex::SY) |
    ScreenPolygon::attributeBit(PolygonVertex::SW) | ScreenPolygon::attributeBit(PolygonVertex::U);

// Regular polygon; the attribute u is a linear function, and v is not in the mask
static ScreenPolygon buildPolygon(int n, double cx, double cy, double radius, double phase) {
    PolygonVertex v[ScreenPolygon::MAXIMUM_SIDES_PER_POLYGON];
    for ( int i = 0; i < n; i++ ) {
        const double angle = phase + 2*M_PI*i/n;
        const double x = cx + radius*std::cos(angle);
        const double y = cy + radius*std::sin(angle);
        v[i] = PolygonVertex(x, y, 0, 1, 0, 0, 0, 3*x - 2*y + 1, 7, 0, 0, 0);
    }
    return ScreenPolygon(n, MASK, v);
}

static double areaOf(const ScreenPolygon &p) {
    double area = 0;
    for ( int i = 0; i < p.getNumberOfVertices(); i++ ) {
        const PolygonVertex &a = p.getVertex(i);
        const PolygonVertex &b = p.getVertex((i + 1) % p.getNumberOfVertices());
        area += (a.getSx()*b.getSy() - b.getSx()*a.getSy())/2;
    }
    return area;
}

TEST(ConvexWindowPolygonClipperTest, given_randomPolygons_when_clippedByAPlaneAndItsOpposite_then_thePartsCompleteThem) {
    for ( int n = 3; n <= 6; n++ ) {
        java::Random random(n);
        for ( int k = 0; k < 300; k++ ) {
            // 1. Arrange
            const double cx = random.nextDouble() - 0.5;
            const double cy = random.nextDouble() - 0.5;
            const ScreenPolygon polygon = buildPolygon(n, cx, cy, 1, random.nextDouble());
            const double a = random.nextDouble() - 0.5;
            const double b = random.nextDouble() - 0.5;
            const double d = 0.6*random.nextDouble() - 0.3;

            // Action
            const ScreenPolygon in = ConvexWindowPolygonClipper::clipToHalfSpace(
                polygon, HomogeneousHalfSpace(a, b, 0, d));
            const ScreenPolygon out = ConvexWindowPolygonClipper::clipToHalfSpace(
                polygon, HomogeneousHalfSpace(-a, -b, 0, -d));

            // Assert
            ASSERT_NEAR(areaOf(polygon), areaOf(in) + areaOf(out), 1e-9);
            ASSERT_EQ(MASK, in.getMask());
            for ( int i = 0; i < in.getNumberOfVertices(); i++ ) {
                const PolygonVertex &v = in.getVertex(i);
                ASSERT_LT(a*v.getSx() + b*v.getSy() + d, 1e-12);
                ASSERT_NEAR(3*v.getSx() - 2*v.getSy() + 1, v.getU(), 1e-9);
                ASSERT_TRUE(v.getV() == 0 || v.getV() == 7);
            }
        }
    }
}

TEST(ConvexWindowPolygonClipperTest, given_aPolygonAroundTheWindow_when_clipped_then_theWindowIsLeft) {
    // 1. Arrange
    const ScreenPolygon polygon = buildPolygon(6, 0, 0, 5, 0.1);

    // Action
    const ScreenPolygon clipped = ConvexWindowPolygonClipper::clipToHalfSpaces(polygon, WINDOW, 4);

    // Assert
    EXPECT_EQ(4, clipped.getNumberOfVertices());
    EXPECT_NEAR(4, areaOf(clipped), 1e-9);
}

TEST(ConvexWindowPolygonClipperTest, given_aPolygonInsideOrOutside_when_clipped_then_itIsTheSameOrEmpty) {
    // 1. Arrange
    const ScreenPolygon inside = buildPolygon(5, 0.1, 0.1, 0.5, 0);
    const ScreenPolygon outside = buildPolygon(5, 3, 3, 0.5, 0);

    // Action
    const ScreenPolygon same = ConvexWindowPolygonClipper::clipToHalfSpaces(inside, WINDOW, 4);
    const ScreenPolygon empty = ConvexWindowPolygonClipper::clipToHalfSpaces(outside, WINDOW, 4);

    // Assert
    ASSERT_EQ(5, same.getNumberOfVertices());
    for ( int i = 0; i < 5; i++ ) {
        for ( int k = 0; k < PolygonVertex::NUMBER_OF_ATTRIBUTES; k++ ) {
            EXPECT_EQ(inside.getVertex(i).getCoord(k), same.getVertex(i).getCoord(k));
        }
    }
    EXPECT_EQ(0, empty.getNumberOfVertices());
    EXPECT_EQ(MASK, empty.getMask());
}

// A segment from the front to the back of the observer, where sw is negative
TEST(ConvexWindowPolygonClipperTest, given_aVertexBehindTheObserver_when_clippedByTheNearPlane_then_itIsCutInHomogeneousSpace) {
    // 1. Arrange
    const unsigned long mask = MASK | ScreenPolygon::attributeBit(PolygonVertex::SZ);
    const PolygonVertex vertices[3] = {
        PolygonVertex(0, 0, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0),
        PolygonVertex(1, 0, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0),
        PolygonVertex(0, 2, -1, -1, 0, 0, 0, 4, 0, 0, 0, 0)};
    const ScreenPolygon triangle(3, mask, vertices);

    // Action
    const ScreenPolygon clipped = ConvexWindowPolygonClipper::clipToHalfSpace(
        triangle, HomogeneousHalfSpace(0, 0, 0, -1));

    // Assert
    ASSERT_EQ(4, clipped.getNumberOfVertices());
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_GE(clipped.getVertex(i).getSw(), 0);
        EXPECT_EQ(clipped.getVertex(i).getSw(), clipped.getVertex(i).getSz());
    }
    EXPECT_NEAR(3, clipped.getVertex(0).getU(), 1e-12);
    EXPECT_NEAR(1.5, clipped.getVertex(0).getSy(), 1e-12);
}

TEST(ConvexWindowPolygonClipperTest, given_theMaximumOfVertices_when_aPlaneAddsOne_then_itIsAFatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    const ScreenPolygon full = buildPolygon(ScreenPolygon::MAXIMUM_SIDES_PER_POLYGON, 0, 0, 1, 0.1);

    // Action / Assert
    EXPECT_THROW(ConvexWindowPolygonClipper::clipToHalfSpace(full, HomogeneousHalfSpace(1, 0, 0, -0.99)),
        VSDKFatalException);
}

TEST(ConvexWindowPolygonClipperTest, given_aWrongNumberOfVertices_when_thePolygonIsBuilt_then_itIsAFatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    const int tooMany = ScreenPolygon::MAXIMUM_SIDES_PER_POLYGON + 1;
    const PolygonVertex vertices[ScreenPolygon::MAXIMUM_SIDES_PER_POLYGON + 1];

    // Action / Assert
    EXPECT_THROW(ScreenPolygon(tooMany, 0, vertices), VSDKFatalException);
    EXPECT_THROW(ScreenPolygon(-1, 0, vertices), VSDKFatalException);
}

TEST(ConvexWindowPolygonClipperTest, given_attributesInOrder_when_read_then_eachOneHasItsIndex) {
    // 1. Arrange
    const int n = PolygonVertex::NUMBER_OF_ATTRIBUTES;
    double values[PolygonVertex::NUMBER_OF_ATTRIBUTES];
    for ( int i = 0; i < n; i++ ) {
        values[i] = i + 1;
    }

    // Action
    const PolygonVertex v = PolygonVertex::fromAttributes(values);

    // Assert
    const double read[PolygonVertex::NUMBER_OF_ATTRIBUTES] = {
        v.getSx(), v.getSy(), v.getSz(), v.getSw(), v.getX(), v.getY(), v.getZ(),
        v.getU(), v.getV(), v.getR(), v.getG(), v.getB()};
    for ( int i = 0; i < n; i++ ) {
        EXPECT_EQ(values[i], read[i]);
        EXPECT_EQ(values[i], v.getCoord(i));
    }
    EXPECT_EQ(0, v.getCoord(-1));
    EXPECT_EQ(0, v.getCoord(n));
}

TEST(ConvexWindowPolygonClipperTest, given_emptyValues_when_built_then_everythingIsZero) {
    // Action
    const ScreenPolygon polygon;
    const ScreenPolygon clipped = ConvexWindowPolygonClipper::clipToHalfSpace(polygon, HomogeneousHalfSpace());

    // Assert
    EXPECT_EQ(0, polygon.getNumberOfVertices());
    EXPECT_EQ(0u, polygon.getMask());
    EXPECT_EQ(0, polygon.getVertex(0).getSw());
    EXPECT_EQ(0, clipped.getNumberOfVertices());
}
