#include <gtest/gtest.h>
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/util/Random.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafMatrix.h"

TEST(BinarySpacePartitionLeafMatrixTest, given_randomRelations_when_theyAreAsked_then_onlyTheyAreInTheMatrix) {
    // 1. Arrange
    const int n = 71;  // The last word of a row is not complete
    bool expected[n][n] = {};
    BinarySpacePartitionLeafMatrix matrix(n);
    java::Random random(5);

    // 2. Action
    for ( int i = 0; i < 1500; i++ ) {
        const int row = random.nextInt(n);
        const int column = random.nextInt(n);
        expected[row][column] = true;
        matrix.add(row, column);
    }

    // 3. Assert
    for ( int i = 0; i < n; i++ ) {
        for ( int j = 0; j < n; j++ ) {
            ASSERT_EQ(expected[i][j], matrix.contains(i, j));
        }
    }
    BinarySpacePartitionLeafSet both(matrix.getRow(3));
    both.addAll(matrix.getRow(4));
    for ( int j = 0; j < n; j++ ) {
        ASSERT_EQ(expected[3][j] || expected[4][j], both.contains(j));
    }
}

TEST(BinarySpacePartitionLeafMatrixTest, given_aRelationInOneDirection_when_theOtherIsAsked_then_itIsNotThere) {
    BinarySpacePartitionLeafMatrix matrix(3);
    matrix.add(0, 2);
    EXPECT_EQ(3, matrix.getLeafCount());
    EXPECT_TRUE(matrix.contains(0, 2));
    EXPECT_FALSE(matrix.contains(2, 0));
    EXPECT_FALSE(matrix.contains(0, 0));  // A leaf is not related to itself unless the program says so
}

TEST(BinarySpacePartitionLeafMatrixTest, given_leavesThatDoNotExist_when_theyAreUsed_then_itIsRejected) {
    BinarySpacePartitionLeafMatrix matrix(3);
    EXPECT_THROW(matrix.add(3, 0), java::IndexOutOfBoundsException);
    EXPECT_THROW(matrix.add(0, 3), java::IndexOutOfBoundsException);
    EXPECT_THROW(matrix.getRow(-1), java::IndexOutOfBoundsException);
    EXPECT_FALSE(matrix.contains(0, 3));
}

/*
The leaves are in a corridor, and sound goes only from one to the next: the rows of
`k` steps come from those of `k - 1`, as a program does to bound its reach.
*/
TEST(BinarySpacePartitionLeafMatrixTest, given_linksOfACorridor_when_theReachGrows_then_theRowsHaveThatManySteps) {
    // 1. Arrange
    const int n = 40;
    BinarySpacePartitionLeafMatrix links(n);
    for ( int i = 0; i < n; i++ ) {
        links.add(i, i);
        if ( i + 1 < n ) {
            links.add(i, i + 1);
        }
    }
    BinarySpacePartitionLeafSet reached(n);
    reached.add(5);

    for ( int steps = 1; steps <= 30; steps++ ) {
        // 2. Action
        const BinarySpacePartitionLeafSet before(reached);
        for ( int i = 0; i < n; i++ ) {
            if ( before.contains(i) ) {
                reached.addAll(links.getRow(i));
            }
        }

        // 3. Assert
        for ( int i = 0; i < n; i++ ) {
            ASSERT_EQ(i >= 5 && i <= 5 + steps, reached.contains(i));
        }
    }
}
