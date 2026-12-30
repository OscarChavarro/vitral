// Translation of java/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/Vector3DfTest.java
import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { VSDK } from "vsdk/toolkit/common/VSDK.js";
import { Vector3Df } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.js";

const f = Math.fround;

describe("Vector3DfTest", () => {
    const crossCases = (): [Vector3Df, Vector3Df, Vector3Df][] => [
        [new Vector3Df(1.0, 0.0, 0.0), new Vector3Df(0.0, 1.0, 0.0), new Vector3Df(0.0, 0.0, 1.0)],
        [new Vector3Df(0.0, 0.0, 0.0), new Vector3Df(1.0, 2.0, 3.0), new Vector3Df(0.0, 0.0, 0.0)],
        [new Vector3Df(f(1.0e-5), 0.0, 0.0), new Vector3Df(0.0, f(1.0e-5), 0.0), new Vector3Df(0.0, 0.0, f(1.0e-10))],
    ];

    it.each(crossCases())("given_vectors_when_crossProduct_then_resultIsExpected %#", (a, b, expected) => {
        // Action
        const cross = a.crossProduct(b);
        const isClose = cross.epsilonEquals(expected, f(1.0e-5));
        const firstDotProduct = cross.dotProduct(a);
        const firstValue = f(1.0e-5);
        const secondDotProduct = cross.dotProduct(b);
        const secondValue = f(1.0e-5);

        // Assert
        expect(isClose).toBe(true);
        expect(Math.abs(firstDotProduct - 0.0)).toBeLessThanOrEqual(firstValue);
        expect(Math.abs(secondDotProduct - 0.0)).toBeLessThanOrEqual(secondValue);
    });

    const normalizeCases = (): [Vector3Df, Vector3Df, number][] => [
        [new Vector3Df(3.0, 4.0, 12.0), new Vector3Df(3.0, 4.0, 12.0).multiply(f(1.0 / 13.0)), f(1.0e-5)],
        [new Vector3Df(0.0, 0.0, 0.0), new Vector3Df(0.0, 0.0, 0.0), 0.0],
        [new Vector3Df(f(f(VSDK.EPSILON) / 2.0), 0.0, 0.0), new Vector3Df(f(f(VSDK.EPSILON) / 2.0), 0.0, 0.0), 0.0],
    ];

    it.each(normalizeCases())(
        "given_vector_when_normalized_then_handlesZerosAndSmallValues %#",
        (input, expected, tolerance) => {
            // Action
            const normalized = input.normalized();
            const isClose = normalized.epsilonEquals(expected, tolerance);

            // Assert
            expect(isClose).toBe(true);
        },
    );

    it("given_closeVectors_when_epsilonEquals_then_itDependsOnTolerance", () => {
        // 1. Arrange
        const a = new Vector3Df(1.0, 2.0, 3.0);
        const b = new Vector3Df(f(1.0 + f(1.0e-4)), 2.0, f(3.0 - f(1.0e-4)));

        // Action
        const isFirstClose = a.epsilonEquals(b, f(1.0e-3));
        const isSecondClose = a.epsilonEquals(b, f(1.0e-6));

        // Assert
        expect(isFirstClose).toBe(true);
        expect(isSecondClose).toBe(false);

        // Action / Assert
        expect(() => a.epsilonEquals(b, -1.0)).toThrow(IllegalArgumentException);
    });

    // Ports of the Vector3DfTest cases of `cpp/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/Vector3DfTest.cpp`;
    // each test method is named `<cpp suite>_<cpp test>`.

    it("LengthsAndDistances", () => {
        // 1. Arrange
        const a = new Vector3Df(1.0, -2.0, 2.0);

        // Action
        const lengthSquared = a.lengthSquared();
        const manhattanLength = a.manhattanLength();
        const b = new Vector3Df(4.0, 2.0, 2.0);
        const firstDistance = a.distance(b);
        const distanceSquared = a.distanceSquared(b);
        const secondDistance = a.distance(b);
        const difference = b.subtract(a);

        // Assert
        expect(lengthSquared).toBe(9.0);
        expect(manhattanLength).toBe(5.0);
        expect(firstDistance).toBe(5.0);
        expect(distanceSquared).toBe(25.0);
        expect(secondDistance).toBe(difference.length());
    });
    it("MultiplyByInverseKeepsSmallDivisors", () => {
        // 1. Arrange
        const v = new Vector3Df(2.0, 4.0, -6.0);
        // The factor is computed once: x * (1 / s), not x / s
        const s = 3.0;

        // Action
        const scaled = v.multiplyByInverse(2.0, 1e-6);
        const firstScaled = v.multiplyByInverse(1e-7, 1e-6);
        const secondScaled = v.multiplyByInverse(-1e-7, 1e-6);
        const thirdScaled = new Vector3Df(1.0, 0.0, 0.0).multiplyByInverse(s, 1e-6);
        const value = f(f(1.0 / s) * 1.0);

        // Assert
        expect(scaled.x()).toBe(1.0);
        expect(scaled.y()).toBe(2.0);
        expect(scaled.z()).toBe(-3.0);
        expect(firstScaled.equals(v)).toBe(true);
        expect(secondScaled.equals(v)).toBe(true);
        expect(thirdScaled.x()).toBe(value);
    });
    it("NormalizedWithEpsilon", () => {
        // Action
        const n = new Vector3Df(3.0, 4.0, 12.0).normalized(1e-6);
        const factor = f(1.0 / 13.0);
        const firstValue = f(factor * 3.0);
        const secondValue = f(factor * 4.0);
        const thirdValue = f(factor * 12.0);
        const tiny = new Vector3Df(1e-8, 0.0, 0.0);
        const normalized = tiny.normalized(1e-6);

        // Assert
        expect(n.x()).toBe(firstValue);
        expect(n.y()).toBe(secondValue);
        expect(n.z()).toBe(thirdValue);
        expect(normalized.equals(tiny)).toBe(true);
    });
    it("DominantAxis", () => {
        // Action
        const firstDominantAxis = new Vector3Df(-5.0, 1.0, 2.0).dominantAxis();
        const secondDominantAxis = new Vector3Df(1.0, -5.0, 2.0).dominantAxis();
        const thirdDominantAxis = new Vector3Df(1.0, 2.0, -5.0).dominantAxis();
        const fourthDominantAxis = new Vector3Df(3.0, -3.0, 3.0).dominantAxis();
        const fifthDominantAxis = new Vector3Df(1.0, 3.0, -3.0).dominantAxis();

        // Assert
        expect(firstDominantAxis).toBe(0);
        expect(secondDominantAxis).toBe(1);
        expect(thirdDominantAxis).toBe(2);
        expect(fourthDominantAxis).toBe(0);
        expect(fifthDominantAxis).toBe(1);
    });
    it("AssignmentReplacesValue", () => {
        // 1. Arrange
        let v = new Vector3Df(1.0, 2.0, 3.0);

        // Action
        v = v.withY(5.0);

        // Assert
        expect(v.equals(new Vector3Df(1.0, 5.0, 3.0))).toBe(true);
    });
    it("indexedComponentsMatchNamedAccessors", () => {
        // 1. Arrange
        const vector = new Vector3Df(1.5, -2, 3.25);

        // Action
        const firstComponent = vector.component(0);
        const secondComponent = vector.component(1);
        const thirdComponent = vector.component(2);

        // Assert
        expect(firstComponent).toBe(vector.x());
        expect(secondComponent).toBe(vector.y());
        expect(thirdComponent).toBe(vector.z());
    });
});
