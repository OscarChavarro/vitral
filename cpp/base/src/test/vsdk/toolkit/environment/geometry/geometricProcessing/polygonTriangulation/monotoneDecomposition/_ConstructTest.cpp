#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Construct.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_InsertionBatchSchedule.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_RandomSegmentOrder.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_SegmentTableBuilder.h"

// Properties of the steps of the algorithm of [SEID1991].3

TEST(_ConstructTest, given_anyNumberOfSegments_when_ordered_then_eachOneIsChosenOnce) {
    // 1. Arrange
    static const int SIZES[5] = {1, 2, 3, 100, 50000};

    for ( int k = 0; k < 5; k++ ) {
        const int n = SIZES[k];
        java::ArrayList<bool> chosen;
        for ( int i = 0; i <= n; i++ ) {
            chosen.add(false);
        }
        _RandomSegmentOrder::generateRandomOrdering(n);

        // Action / Assert
        for ( int i = 0; i < n; i++ ) {
            const int segment = _RandomSegmentOrder::chooseSegment();
            ASSERT_GE(segment, 1);
            ASSERT_LE(segment, n);
            ASSERT_FALSE(chosen.get(segment));
            chosen.set(segment, true);
        }
    }
}

TEST(_ConstructTest, given_aNumberOfSegments_when_scheduled_then_thePhasesAreTheIteratedLogarithm) {
    // 1. Arrange
    static const int CASES[8][2] = {{1, 0}, {2, 1}, {3, 1}, {4, 2}, {15, 2}, {16, 3}, {65535, 3}, {65536, 4}};

    for ( int i = 0; i < 8; i++ ) {
        const int n = CASES[i][0];

        // Action
        const int phases = _InsertionBatchSchedule::mathLogStarN(n);

        // Assert
        EXPECT_EQ(CASES[i][1], phases);
        EXPECT_EQ(1, _InsertionBatchSchedule::mathN(n, 0));
        for ( int h = 1; h <= phases; h++ ) {
            EXPECT_GE(_InsertionBatchSchedule::mathN(n, h), _InsertionBatchSchedule::mathN(n, h - 1));
            EXPECT_LE(_InsertionBatchSchedule::mathN(n, h), n);
        }
    }
}

TEST(_ConstructTest, given_pointsWithTheSameY_when_compared_then_theLeftOneIsLower) {
    // 1. Arrange
    Vector2Dd left(1, 5);
    Vector2Dd right(2, 5);
    Vector2Dd higher(0, 5 + 1e-15);

    // Action / Assert
    EXPECT_TRUE(_Construct::greaterThan(&right, &left));
    EXPECT_TRUE(_Construct::lessThan(&left, &right));
    EXPECT_TRUE(_Construct::greaterThan(&higher, &right));
    EXPECT_FALSE(_Construct::greaterThan(&left, &left));
    EXPECT_TRUE(_Construct::greaterThanEqualTo(&left, &left));
    EXPECT_FALSE(_Construct::equalTo(&left, &right));
}

// Each vertex and each segment adds one trapezoid to the first one, in any order
TEST(_ConstructTest, given_aContour_when_decomposed_then_thereAreTwoTrapezoidsPerVertexAndOneMore) {
    // 1. Arrange
    static const int SIZES[5] = {3, 4, 10, 100, 1000};

    for ( int k = 0; k < 5; k++ ) {
        int n = SIZES[k];
        double *vertices = new double[2*n];
        for ( int i = 0; i < n; i++ ) {
            const double radius = 5 + (i*37 % 101)/20.0;
            vertices[2*i] = radius*std::cos(i*2*M_PI/n);
            vertices[2*i+1] = radius*std::sin(i*2*M_PI/n);
        }
        _SegmentTableBuilder::prepareSegments(vertices, n, &n, 1);
        _RandomSegmentOrder::generateRandomOrdering(n);

        // Action
        _Construct::constructTrapezoids(n);

        // Assert
        int count = 0;
        for ( int i = 0; i < _Construct::getTrapezoids().size(); i++ ) {
            const _TriangulationTrapezoid *t = _Construct::getTrapezoids().get(i);
            if ( t != nullptr && t->getStatus() == ST_VALID ) {
                count++;
            }
        }
        EXPECT_EQ(2*n + 1, count);
        delete[] vertices;
    }
}
