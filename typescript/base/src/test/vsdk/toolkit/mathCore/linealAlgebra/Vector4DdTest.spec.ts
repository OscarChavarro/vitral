// Translation of java/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/Vector4DdTest.java
import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { Vector4Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector4Dd.js";

const EPS = 1.0e-9;

describe("Vector4DdTest", () => {
    const divideByWCases = (): [Vector4Dd, Vector4Dd][] => [
        [new Vector4Dd(4.0, 6.0, 8.0, 2.0), new Vector4Dd(2.0, 3.0, 4.0, 1.0)],
        [new Vector4Dd(1.0, 2.0, 3.0, 0.0), new Vector4Dd(1.0, 2.0, 3.0, 0.0)],
        [new Vector4Dd(1.0, 2.0, 3.0, 1.0e-12), new Vector4Dd(1.0, 2.0, 3.0, 1.0e-12)],
    ];

    it.each(divideByWCases())(
        "given_homogeneousVector_when_dividingByW_then_handlesEdgeCases %#",
        (input, expected) => {
            // Action
            const result = input.dividedByW();
            const isClose = result.epsilonEquals(expected, 1.0e-12);

            // Assert
            expect(isClose).toBe(true);
        },
    );

    it("given_vectors_when_addAndScale_then_componentsMatch", () => {
        // 1. Arrange
        const a = new Vector4Dd(1.0, 2.0, 3.0, 1.0);
        const b = new Vector4Dd(-1.0, 4.0, 0.5, 2.0);

        const sum = a.add(b);

        // Action
        const scaled = sum.multiply(2.0);
        const isClose = scaled.epsilonEquals(new Vector4Dd(0.0, 12.0, 7.0, 6.0), EPS);

        // Assert
        expect(isClose).toBe(true);
    });

    it("given_closeVectors_when_epsilonEquals_then_itDependsOnTolerance", () => {
        // 1. Arrange
        const a = new Vector4Dd(1.0, 2.0, 3.0, 1.0);
        const b = new Vector4Dd(1.0, 2.0 + 1.0e-7, 3.0, 1.0);

        // Action
        const isFirstClose = a.epsilonEquals(b, 1.0e-6);
        const isSecondClose = a.epsilonEquals(b, 1.0e-9);

        // Assert
        expect(isFirstClose).toBe(true);
        expect(isSecondClose).toBe(false);

        // Action / Assert
        expect(() => a.epsilonEquals(b, -1.0)).toThrow(IllegalArgumentException);
    });
});
