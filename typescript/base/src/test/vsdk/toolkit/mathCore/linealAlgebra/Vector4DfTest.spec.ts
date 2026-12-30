// Translation of java/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/Vector4DfTest.java
import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { Vector4Df } from "vsdk/toolkit/mathCore/linealAlgebra/Vector4Df.js";

const f = Math.fround;

const EPS = f(1.0e-5);

describe("Vector4DfTest", () => {
    const divideByWCases = (): [Vector4Df, Vector4Df][] => [
        [new Vector4Df(4.0, 6.0, 8.0, 2.0), new Vector4Df(2.0, 3.0, 4.0, 1.0)],
        [new Vector4Df(1.0, 2.0, 3.0, 0.0), new Vector4Df(1.0, 2.0, 3.0, 0.0)],
        [new Vector4Df(1.0, 2.0, 3.0, f(1.0e-8)), new Vector4Df(1.0, 2.0, 3.0, f(1.0e-8))],
    ];

    it.each(divideByWCases())(
        "given_homogeneousVector_when_dividingByW_then_handlesEdgeCases %#",
        (input, expected) => {
            // Action
            const result = input.dividedByW();
            const isClose = result.epsilonEquals(expected, f(1.0e-5));

            // Assert
            expect(isClose).toBe(true);
        },
    );

    it("given_vectors_when_addAndScale_then_componentsMatch", () => {
        // 1. Arrange
        const a = new Vector4Df(1.0, 2.0, 3.0, 1.0);
        const b = new Vector4Df(-1.0, 4.0, 0.5, 2.0);

        const sum = a.add(b);

        // Action
        const scaled = sum.multiply(2.0);
        const isClose = scaled.epsilonEquals(new Vector4Df(0.0, 12.0, 7.0, 6.0), EPS);

        // Assert
        expect(isClose).toBe(true);
    });

    it("given_closeVectors_when_epsilonEquals_then_itDependsOnTolerance", () => {
        // 1. Arrange
        const a = new Vector4Df(1.0, 2.0, 3.0, 1.0);
        const b = new Vector4Df(1.0, f(2.0 + f(1.0e-4)), 3.0, 1.0);

        // Action
        const isFirstClose = a.epsilonEquals(b, f(1.0e-3));
        const isSecondClose = a.epsilonEquals(b, f(1.0e-6));

        // Assert
        expect(isFirstClose).toBe(true);
        expect(isSecondClose).toBe(false);

        // Action / Assert
        expect(() => a.epsilonEquals(b, -1.0)).toThrow(IllegalArgumentException);
    });
});
