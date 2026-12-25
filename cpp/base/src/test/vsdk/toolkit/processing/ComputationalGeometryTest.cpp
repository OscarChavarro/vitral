#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/processing/ComputationalGeometry.h"

// The line is infinite, so the nearest point may be out of the two given ones
TEST(ComputationalGeometryTest, LineIsInfinite) {
    // 1. Arrange
    const Vector3Dd start(1, 1, 0);
    const Vector3Dd end(5, 1, 0);

    // Action
    const double beyond = ComputationalGeometry::lineToPointDistance(
        start, end, Vector3Dd(100, 4, 4));
    const double before = ComputationalGeometry::lineToPointDistance(
        start, end, Vector3Dd(0, 1, 2));
    const double between = ComputationalGeometry::lineToPointDistance(
        start, end, Vector3Dd(3, 1, 2));
    const int inLine = ComputationalGeometry::lineContainmentTest(
        start, end, Vector3Dd(9, 1, 0), 0.01);
    const int inSegment = ComputationalGeometry::lineSegmentContainmentTest(
        start, end, Vector3Dd(9, 1, 0), 0.01);

    // Assert
    EXPECT_NEAR(beyond, 5.0, 1.0e-12);
    EXPECT_NEAR(before, 2.0, 1.0e-12);
    EXPECT_NEAR(between, 2.0, 1.0e-12);
    EXPECT_EQ(inLine, 0);
    EXPECT_EQ(inSegment, -1);
}

static const Vector3Dd START(1, 1, 0);
static const Vector3Dd END(5, 1, 0);

TEST(ComputationalGeometryTest, given_pointBesideTheSegment_when_lineToPointDistance_then_itIsPerpendicular) {
    // 1. Arrange
    static const double CASES[4][4] = {{3, 1, 0, 0.0}, {2, 4, 4, 5.0}, {1, 1, 2, 2.0}, {5, -2, 0, 3.0}};

    for ( int i = 0; i < 4; i++ ) {
        const Vector3Dd point(CASES[i][0], CASES[i][1], CASES[i][2]);

        // Action
        const double distance = ComputationalGeometry::lineToPointDistance(START, END, point);
        const double inverse = ComputationalGeometry::lineToPointDistance(END, START, point);

        // Assert
        EXPECT_NEAR(CASES[i][3], distance, 1.0e-12);
        EXPECT_NEAR(CASES[i][3], inverse, 1.0e-12);
    }
}

TEST(ComputationalGeometryTest, given_equalPoints_when_lineToPointDistance_then_thereIsNoLine) {
    // Action
    const double distance = ComputationalGeometry::lineToPointDistance(START, START, END);
    const int inLine = ComputationalGeometry::lineContainmentTest(START, START, START, 0.1);
    const int inSegment = ComputationalGeometry::lineSegmentContainmentTest(START, START, START, 0.1);

    // Assert
    EXPECT_TRUE(std::isnan(distance));
    EXPECT_EQ(-1, inLine);
    EXPECT_EQ(-1, inSegment);
}

TEST(ComputationalGeometryTest, given_pointBesideTheSegment_when_containmentTests_then_toleranceDecides) {
    // 1. Arrange
    static const double CASES[5][4] = {
        {3, 1, 0, 0}, {1, 1, 0, 0}, {5, 1, 0, 0}, {3, 1.009, 0, 0}, {3, 1, -0.011, -1}};

    for ( int i = 0; i < 5; i++ ) {
        const Vector3Dd point(CASES[i][0], CASES[i][1], CASES[i][2]);

        // Action
        const int inLine = ComputationalGeometry::lineContainmentTest(START, END, point, 0.01);
        const int inSegment = ComputationalGeometry::lineSegmentContainmentTest(START, END, point, 0.01);

        // Assert
        EXPECT_EQ((int)CASES[i][3], inLine) << i;
        EXPECT_EQ((int)CASES[i][3], inSegment) << i;
    }
}

TEST(ComputationalGeometryTest,
    given_pointOfTheLineOutOfTheSegment_when_lineSegmentContainmentTest_then_itIsOutside) {
    // 1. Arrange
    static const double X[4] = {0.9, 5.1, -3.0, 100.0};

    for ( int i = 0; i < 4; i++ ) {
        // Action
        const int containment = ComputationalGeometry::lineSegmentContainmentTest(
            START, END, Vector3Dd(X[i], 1, 0), 0.01);

        // Assert
        EXPECT_EQ(-1, containment);
    }
}
