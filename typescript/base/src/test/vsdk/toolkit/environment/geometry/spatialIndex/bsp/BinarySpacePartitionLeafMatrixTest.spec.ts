// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafMatrixTest.cpp
import { describe, it } from "vitest";
import { IndexOutOfBoundsException } from "java/lang/IndexOutOfBoundsException.js";
import { Random } from "java/util/Random.js";
import { BinarySpacePartitionLeafMatrix } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafMatrix.js";
import { BinarySpacePartitionLeafSet } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafSet.js";
import { expectEq, expectFalse, expectThrow, expectTrue } from "../../../../GTestAssertions.js";

describe("BinarySpacePartitionLeafMatrixTest", () => {
    it("given_randomRelations_when_theyAreAsked_then_onlyTheyAreInTheMatrix", () => {
        // 1. Arrange
        const n = 71; // The last word of a row is not complete
        const expected = Array.from({ length: n }, () => new Array<boolean>(n).fill(false));
        const matrix = new BinarySpacePartitionLeafMatrix(n);
        const random = new Random(5);

        // 2. Action
        for (let i = 0; i < 1500; i++) {
            const row = random.nextInt(n);
            const column = random.nextInt(n);
            expected[row]![column] = true;
            matrix.add(row, column);
        }

        // 3. Assert
        for (let i = 0; i < n; i++) {
            for (let j = 0; j < n; j++) {
                expectEq(expected[i]![j], matrix.contains(i, j));
            }
        }
        const both = new BinarySpacePartitionLeafSet(matrix.getRow(3));
        both.addAll(matrix.getRow(4));
        for (let j = 0; j < n; j++) {
            expectEq(expected[3]![j]! || expected[4]![j]!, both.contains(j));
            expectEq(expected[3]![j], matrix.contains(3, j)); // The row is not its copy
        }
    });

    it("given_aRelationInOneDirection_when_theOtherIsAsked_then_itIsNotThere", () => {
        const matrix = new BinarySpacePartitionLeafMatrix(3);
        matrix.add(0, 2);
        expectEq(3, matrix.getLeafCount());
        expectTrue(matrix.contains(0, 2));
        expectFalse(matrix.contains(2, 0));
        expectFalse(matrix.contains(0, 0)); // A leaf is not related to itself unless the program says so
    });

    it("given_leavesThatDoNotExist_when_theyAreUsed_then_itIsRejected", () => {
        const matrix = new BinarySpacePartitionLeafMatrix(3);
        expectThrow(IndexOutOfBoundsException, () => matrix.add(3, 0));
        expectThrow(IndexOutOfBoundsException, () => matrix.add(0, 3));
        expectThrow(IndexOutOfBoundsException, () => matrix.getRow(-1));
        expectFalse(matrix.contains(0, 3));
    });

    /*
    The leaves are in a corridor, and sound goes only from one to the next: the rows of
    `k` steps come from those of `k - 1`, as a program does to bound its reach.
    */
    it("given_linksOfACorridor_when_theReachGrows_then_theRowsHaveThatManySteps", () => {
        // 1. Arrange
        const n = 40;
        const links = new BinarySpacePartitionLeafMatrix(n);
        for (let i = 0; i < n; i++) {
            links.add(i, i);
            if (i + 1 < n) {
                links.add(i, i + 1);
            }
        }
        const reached = new BinarySpacePartitionLeafSet(n);
        reached.add(5);

        for (let steps = 1; steps <= 30; steps++) {
            // 2. Action
            const before = new BinarySpacePartitionLeafSet(reached);
            for (let i = 0; i < n; i++) {
                if (before.contains(i)) {
                    reached.addAll(links.getRow(i));
                }
            }

            // 3. Assert
            for (let i = 0; i < n; i++) {
                expectEq(i >= 5 && i <= 5 + steps, reached.contains(i));
            }
        }
    });
});
