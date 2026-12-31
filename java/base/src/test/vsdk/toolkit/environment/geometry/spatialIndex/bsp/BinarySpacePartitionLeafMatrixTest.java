package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.Random;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectThrow;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafMatrixTest.cpp`;
each test method has the name of its cpp test.
*/
class BinarySpacePartitionLeafMatrixTest
{
    @Test
    void given_randomRelations_when_theyAreAsked_then_onlyTheyAreInTheMatrix()
    {
        // 1. Arrange
        final int n = 71;  // The last word of a row is not complete
        final boolean[][] expected = new boolean[n][n];
        final BinarySpacePartitionLeafMatrix matrix = new BinarySpacePartitionLeafMatrix(n);
        final Random random = new Random(5);

        // 2. Action
        for ( int i = 0; i < 1500; i++ ) {
            final int row = random.nextInt(n);
            final int column = random.nextInt(n);
            expected[row][column] = true;
            matrix.add(row, column);
        }

        // 3. Assert
        for ( int i = 0; i < n; i++ ) {
            for ( int j = 0; j < n; j++ ) {
                expectEq(expected[i][j], matrix.contains(i, j));
            }
        }
        final BinarySpacePartitionLeafSet both = new BinarySpacePartitionLeafSet(matrix.getRow(3));
        both.addAll(matrix.getRow(4));
        for ( int j = 0; j < n; j++ ) {
            expectEq(expected[3][j] || expected[4][j], both.contains(j));
            expectEq(expected[3][j], matrix.contains(3, j));  // The copy of the row is not the row
        }
    }

    @Test
    void given_aRelationInOneDirection_when_theOtherIsAsked_then_itIsNotThere()
    {
        final BinarySpacePartitionLeafMatrix matrix = new BinarySpacePartitionLeafMatrix(3);
        matrix.add(0, 2);
        expectEq(3, matrix.getLeafCount());
        expectTrue(matrix.contains(0, 2));
        expectFalse(matrix.contains(2, 0));
        expectFalse(matrix.contains(0, 0));  // A leaf is not related to itself unless the program says so
    }

    @Test
    void given_leavesThatDoNotExist_when_theyAreUsed_then_itIsRejected()
    {
        final BinarySpacePartitionLeafMatrix matrix = new BinarySpacePartitionLeafMatrix(3);
        expectThrow(IndexOutOfBoundsException.class, () -> matrix.add(3, 0));
        expectThrow(IndexOutOfBoundsException.class, () -> matrix.add(0, 3));
        expectThrow(IndexOutOfBoundsException.class, () -> matrix.getRow(-1));
        expectFalse(matrix.contains(0, 3));
    }

    /*
    The leaves are in a corridor, and sound goes only from one to the next: the rows of
    `k` steps come from those of `k - 1`, as a program does to bound its reach.
    */
    @Test
    void given_linksOfACorridor_when_theReachGrows_then_theRowsHaveThatManySteps()
    {
        // 1. Arrange
        final int n = 40;
        final BinarySpacePartitionLeafMatrix links = new BinarySpacePartitionLeafMatrix(n);
        for ( int i = 0; i < n; i++ ) {
            links.add(i, i);
            if ( i + 1 < n ) {
                links.add(i, i + 1);
            }
        }
        final BinarySpacePartitionLeafSet reached = new BinarySpacePartitionLeafSet(n);
        reached.add(5);

        for ( int steps = 1; steps <= 30; steps++ ) {
            // 2. Action
            final BinarySpacePartitionLeafSet before = new BinarySpacePartitionLeafSet(reached);
            for ( int i = 0; i < n; i++ ) {
                if ( before.contains(i) ) {
                    reached.addAll(links.getRow(i));
                }
            }

            // 3. Assert
            for ( int i = 0; i < n; i++ ) {
                expectEq(i >= 5 && i <= 5 + steps, reached.contains(i));
            }
        }
    }
}
