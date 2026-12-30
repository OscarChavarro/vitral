// Translation of java/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/VectorNDdTest.java
import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { Vector4Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector4Dd.js";
import { VectorNDd } from "vsdk/toolkit/mathCore/linealAlgebra/VectorNDd.js";
import { MatrixDimensionMismatchException } from "vsdk/toolkit/mathCore/linealAlgebra/exceptions/MatrixDimensionMismatchException.js";
import { MatrixIndexOutOfBoundsException } from "vsdk/toolkit/mathCore/linealAlgebra/exceptions/MatrixIndexOutOfBoundsException.js";

describe("VectorNDdTest", () => {
    it("given_sizeOrValues_when_constructing_then_componentsAreZeroOrACopy", () => {
        // 1. Arrange
        const values = [1.0, -2.0, 3.0, 4.0, 5.0];

        // Action
        const zero = new VectorNDd(5);
        const vector = new VectorNDd(5, values);
        values[1] = 100.0;

        // Assert
        expect(zero.getNumComponents()).toBe(5);
        expect(zero.length()).toBe(0.0);
        expect(vector.getNumComponents()).toBe(5);
        expect(vector.getVal(0)).toBe(1.0);
        expect(vector.getVal(1)).toBe(-2.0);
        expect(vector.getVal(4)).toBe(5.0);
    });

    it("given_vector_when_withVal_then_theOriginalDoesNotChange", () => {
        // 1. Arrange
        const vector = new VectorNDd(3);

        // Action
        const changed = vector.withVal(2, 7.0);

        // Assert
        expect(changed.getVal(2)).toBe(7.0);
        expect(vector.getVal(2)).toBe(0.0);
    });

    it("given_vectors_when_operating_then_componentsMatch", () => {
        // 1. Arrange
        const valuesA = [1.0, 2.0, 3.0, 4.0, 5.0];
        const valuesB = [2.0, 0.0, -1.0, 0.5, 1.0];
        const sum = [3.0, 2.0, 2.0, 4.5, 6.0];
        const difference = [-1.0, 2.0, 4.0, 3.5, 4.0];
        const scaled = [2.0, 4.0, 6.0, 8.0, 10.0];
        const a = new VectorNDd(5, valuesA);
        const b = new VectorNDd(5, valuesB);

        // Action / Assert
        expect(a.add(b).equals(new VectorNDd(5, sum))).toBe(true);
        expect(a.subtract(b).equals(new VectorNDd(5, difference))).toBe(true);
        expect(a.multiply(2.0).equals(new VectorNDd(5, scaled))).toBe(true);
        expect(a.dotProduct(b)).toBe(6.0);
        expect(a.lengthSquared()).toBe(55.0);
    });

    it("given_vectors_when_normalized_then_lengthIsOneExceptForTheZeroVector", () => {
        // 1. Arrange
        const values = [1.0, 1.0, 1.0, 1.0];
        const expected = [0.5, 0.5, 0.5, 0.5];
        const vector = new VectorNDd(4, values);
        const zero = new VectorNDd(4);

        // Action
        const unitVector = vector.normalized();

        // Assert
        expect(vector.length()).toBe(2.0);
        expect(unitVector.epsilonEquals(new VectorNDd(4, expected), 1.0e-12)).toBe(true);
        expect(zero.normalized().equals(zero)).toBe(true);
    });

    it("given_invalidOperations_when_executing_then_throwsTypedExceptions", () => {
        // 1. Arrange
        const a = new VectorNDd(3);
        const b = new VectorNDd(4);

        // Action / Assert
        expect(() => new VectorNDd(0)).toThrow(MatrixDimensionMismatchException);
        expect(() => new VectorNDd(-1)).toThrow(MatrixDimensionMismatchException);
        expect(() => a.getVal(-1)).toThrow(MatrixIndexOutOfBoundsException);
        expect(() => a.getVal(3)).toThrow(MatrixIndexOutOfBoundsException);
        expect(() => a.withVal(3, 1.0)).toThrow(MatrixIndexOutOfBoundsException);
        expect(() => a.add(b)).toThrow(MatrixDimensionMismatchException);
        expect(() => a.subtract(b)).toThrow(MatrixDimensionMismatchException);
        expect(() => a.dotProduct(b)).toThrow(MatrixDimensionMismatchException);
        expect(() => a.epsilonEquals(a, -1.0)).toThrow(IllegalArgumentException);
    });

    it("given_vectors_when_comparing_then_sizeAndToleranceCount", () => {
        // 1. Arrange
        const values = [1.0, 2.0];
        const a = new VectorNDd(2, values);
        const close = a.withVal(1, 2.0 + 1.0e-7);
        const copy = VectorNDd.copyOf(a);

        // Action / Assert
        expect(a.epsilonEquals(close, 1.0e-6)).toBe(true);
        expect(a.epsilonEquals(close, 1.0e-9)).toBe(false);
        expect(a.epsilonEquals(new VectorNDd(3), 10.0)).toBe(false);
        expect(a.equals(close)).toBe(false);
        expect(a.equals(new VectorNDd(3))).toBe(false);
        expect(copy.equals(a)).toBe(true);
        expect(copy.hashCode()).toBe(a.hashCode());
    });

    it("given_vector_when_convertedToString_then_componentsAreListed", () => {
        // 1. Arrange
        const vector = new VectorNDd(4, [1.0, 2.0, 3.0, 4.0]);

        // Action
        const text = vector.toString();

        // Assert
        expect(text).toBe(new Vector4Dd(1.0, 2.0, 3.0, 4.0).toString());
    });

    it("given_wrongNumberOfValues_when_constructing_then_itIsRejected", () => {
        // Action / Assert
        expect(() => new VectorNDd(3, [1.0, 2.0])).toThrow(MatrixDimensionMismatchException);
    });
});
