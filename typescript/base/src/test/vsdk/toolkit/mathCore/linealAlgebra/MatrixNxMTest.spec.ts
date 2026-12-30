// Translation of java/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/MatrixNxMTest.java
import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { MatrixNxM } from "vsdk/toolkit/mathCore/linealAlgebra/MatrixNxM.js";
import { MatrixDimensionMismatchException } from "vsdk/toolkit/mathCore/linealAlgebra/exceptions/MatrixDimensionMismatchException.js";
import { MatrixIndexOutOfBoundsException } from "vsdk/toolkit/mathCore/linealAlgebra/exceptions/MatrixIndexOutOfBoundsException.js";
import { MatrixNotSquareException } from "vsdk/toolkit/mathCore/linealAlgebra/exceptions/MatrixNotSquareException.js";
import { MatrixSingularException } from "vsdk/toolkit/mathCore/linealAlgebra/exceptions/MatrixSingularException.js";

describe("MatrixNxMTest", () => {
    it("given_squareMatrix_when_computingDeterminantAndInverse_then_resultsAreConsistent", () => {
        // Action
        const matrix = new MatrixNxM(2, 2).withVal(0, 0, 4.0).withVal(0, 1, 7.0).withVal(1, 0, 2.0).withVal(1, 1, 6.0);

        const determinant = matrix.determinant();
        const inverse = matrix.inverse();
        const identity = matrix.multiply(inverse);
        const isClose = identity.epsilonEquals(new MatrixNxM(2, 2), 1.0e-8);

        // Assert
        expect(Math.abs(determinant - 10.0)).toBeLessThanOrEqual(1.0e-9);
        expect(isClose).toBe(true);
    });

    const determinantCases = (): [MatrixNxM, number][] => {
        const m1 = new MatrixNxM(1, 1).withVal(0, 0, 3.5);
        const m2 = new MatrixNxM(2, 2).withVal(0, 0, 1.0).withVal(0, 1, 2.0).withVal(1, 0, 3.0).withVal(1, 1, 4.0);
        const m3 = new MatrixNxM(3, 3)
            .withVal(0, 0, 6.0)
            .withVal(0, 1, 1.0)
            .withVal(0, 2, 1.0)
            .withVal(1, 0, 4.0)
            .withVal(1, 1, -2.0)
            .withVal(1, 2, 5.0)
            .withVal(2, 0, 2.0)
            .withVal(2, 1, 8.0)
            .withVal(2, 2, 7.0);

        return [
            [m1, 3.5],
            [m2, -2.0],
            [m3, -306.0],
        ];
    };

    it.each(determinantCases())("given_knownMatrices_when_determinant_then_matchesExpected %#", (matrix, expected) => {
        // Action
        const determinant = matrix.determinant();

        // Assert
        expect(Math.abs(determinant - expected)).toBeLessThanOrEqual(1.0e-9);
    });

    const exceptionCases = (): [() => void, abstract new (...args: never[]) => unknown][] => {
        const twoByThree = new MatrixNxM(2, 3);
        const twoByTwo = new MatrixNxM(2, 2);
        const oneByOne = new MatrixNxM(1, 1);
        const nonSquare = new MatrixNxM(2, 3);
        const singular = new MatrixNxM(2, 2)
            .withVal(0, 0, 1.0)
            .withVal(0, 1, 2.0)
            .withVal(1, 0, 2.0)
            .withVal(1, 1, 4.0);

        return [
            [() => twoByThree.multiply(twoByTwo), MatrixDimensionMismatchException],
            [() => oneByOne.buildMinor(0, 0), MatrixDimensionMismatchException],
            [() => nonSquare.determinant(), MatrixNotSquareException],
            [() => singular.inverse(), MatrixSingularException],
            [() => twoByTwo.getVal(5, 0), MatrixIndexOutOfBoundsException],
            [() => new MatrixNxM(0, 2), MatrixDimensionMismatchException],
        ];
    };

    it.each(exceptionCases())(
        "given_invalidOperations_when_executing_then_throwsTypedExceptions %#",
        (operation, expected) => {
            // Action / Assert
            expect(operation).toThrow(expected);
        },
    );

    it("given_closeMatrices_when_epsilonEquals_then_itDependsOnTolerance", () => {
        // 1. Arrange
        const a = new MatrixNxM(2, 2);
        const b = a.withVal(1, 0, 1.0e-7);
        const c = new MatrixNxM(3, 3);

        // Action
        const isFirstClose = a.epsilonEquals(b, 1.0e-6);
        const isSecondClose = a.epsilonEquals(b, 1.0e-9);
        const isThirdClose = a.epsilonEquals(c, 1.0e-6);

        // Assert
        expect(isFirstClose).toBe(true);
        expect(isSecondClose).toBe(false);
        expect(isThirdClose).toBe(false);

        // Action / Assert
        expect(() => a.epsilonEquals(b, -1.0)).toThrow(IllegalArgumentException);
    });

    it("given_valuesRowByRow_when_constructing_then_matrixHasACopyOfThem", () => {
        // Arrange
        const values = [1.0, 2.0, 3.0, 4.0, 5.0, 6.0];

        // Action
        const matrix = new MatrixNxM(2, 3, values);
        values[5] = 0.0;

        // Assert
        expect(matrix.getNumRows()).toBe(2);
        expect(matrix.getNumColumns()).toBe(3);
        expect(matrix.getVal(0, 2)).toBe(3.0);
        expect(matrix.getVal(1, 0)).toBe(4.0);
        expect(matrix.getVal(1, 2)).toBe(6.0);
        expect(() => new MatrixNxM(2, 0, values)).toThrow(MatrixDimensionMismatchException);
        expect(() => new MatrixNxM(2, 2, values)).toThrow(MatrixDimensionMismatchException);
    });
});
