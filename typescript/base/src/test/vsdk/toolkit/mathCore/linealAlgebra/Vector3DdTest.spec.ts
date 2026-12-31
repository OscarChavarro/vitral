// Translation of java/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/Vector3DdTest.java
import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { VSDK } from "vsdk/toolkit/common/VSDK.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("Vector3DdTest", () => {
    const crossCases = (): [Vector3Dd, Vector3Dd, Vector3Dd][] => [
        [new Vector3Dd(1.0, 0.0, 0.0), new Vector3Dd(0.0, 1.0, 0.0), new Vector3Dd(0.0, 0.0, 1.0)],
        [new Vector3Dd(0.0, 0.0, 0.0), new Vector3Dd(1.0, 2.0, 3.0), new Vector3Dd(0.0, 0.0, 0.0)],
        [new Vector3Dd(1.0e-12, 0.0, 0.0), new Vector3Dd(0.0, 1.0e-12, 0.0), new Vector3Dd(0.0, 0.0, 1.0e-24)],
    ];

    it.each(crossCases())("given_vectors_when_crossProduct_then_resultIsExpected %#", (a, b, expected) => {
        // Action
        const cross = a.crossProduct(b);
        const isClose = cross.epsilonEquals(expected, 1.0e-9);
        const firstDotProduct = cross.dotProduct(a);
        const secondDotProduct = cross.dotProduct(b);

        // Assert
        expect(isClose).toBe(true);
        expect(Math.abs(firstDotProduct - 0.0)).toBeLessThanOrEqual(1.0e-9);
        expect(Math.abs(secondDotProduct - 0.0)).toBeLessThanOrEqual(1.0e-9);
    });

    const normalizeCases = (): [Vector3Dd, Vector3Dd, number][] => [
        [new Vector3Dd(3.0, 4.0, 12.0), new Vector3Dd(3.0, 4.0, 12.0).multiply(1.0 / 13.0), 1.0e-12],
        [new Vector3Dd(0.0, 0.0, 0.0), new Vector3Dd(0.0, 0.0, 0.0), 0.0],
        [new Vector3Dd(VSDK.EPSILON / 2.0, 0.0, 0.0), new Vector3Dd(VSDK.EPSILON / 2.0, 0.0, 0.0), 0.0],
        [new Vector3Dd(0.0, 2.0 * VSDK.EPSILON, 0.0), new Vector3Dd(0.0, 1.0, 0.0), 1.0e-12],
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

    it("given_sphericalAngles_when_roundTripping_then_coordinatesMatch", () => {
        // 1. Arrange
        const original = new Vector3Dd(2.0, 2.0, 1.0);

        const r = original.length();

        // Action
        const theta = original.obtainSphericalThetaAngle();
        const phi = original.obtainSphericalPhiAngle();
        const rebuilt = Vector3Dd.fromSpherical(r, theta, phi);
        const isClose = rebuilt.epsilonEquals(original, 1.0e-6);

        // Assert
        expect(isClose).toBe(true);
    });

    it("given_closeVectors_when_epsilonEquals_then_itDependsOnTolerance", () => {
        // 1. Arrange
        const a = new Vector3Dd(1.0, 2.0, 3.0);
        const b = new Vector3Dd(1.0 + 1.0e-7, 2.0, 3.0 - 1.0e-7);

        // Action
        const isFirstClose = a.epsilonEquals(b, 1.0e-6);
        const isSecondClose = a.epsilonEquals(b, 1.0e-9);

        // Assert
        expect(isFirstClose).toBe(true);
        expect(isSecondClose).toBe(false);

        // Action / Assert
        expect(() => a.epsilonEquals(b, -1.0)).toThrow(IllegalArgumentException);
    });

    it("given_vector_when_lengthsAndDistances_then_resultsAreExact", () => {
        // 1. Arrange
        const a = new Vector3Dd(1.0, -2.0, 2.0);

        // Action
        const lengthSquared = a.lengthSquared();
        const manhattanLength = a.manhattanLength();
        const b = new Vector3Dd(4.0, 2.0, 2.0);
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
    it("given_smallDivisor_when_multiplyByInverse_then_vectorIsKept", () => {
        // 1. Arrange
        const v = new Vector3Dd(2.0, 4.0, -6.0);
        // The factor is computed once: x * (1 / s), not x / s
        const s = 3.0;

        // Action
        const scaled = v.multiplyByInverse(2.0, 1e-6);
        const firstScaled = v.multiplyByInverse(1e-7, 1e-6);
        const secondScaled = v.multiplyByInverse(-1e-7, 1e-6);
        const thirdScaled = new Vector3Dd(1.0, 0.0, 0.0).multiplyByInverse(s, 1e-6);

        // Assert
        expect(scaled.x()).toBe(1.0);
        expect(scaled.y()).toBe(2.0);
        expect(scaled.z()).toBe(-3.0);
        expect(firstScaled.equals(v)).toBe(true);
        expect(secondScaled.equals(v)).toBe(true);
        expect(thirdScaled.x()).toBe((1.0 / s) * 1.0);
    });
    it("given_epsilon_when_normalized_then_tinyVectorIsKept", () => {
        // 1. Arrange
        const n = new Vector3Dd(3.0, 4.0, 12.0).normalized(1e-6);
        const factor = 1.0 / 13.0;
        const tiny = new Vector3Dd(1e-8, 0.0, 0.0);

        // Action
        const normalized = tiny.normalized(1e-6);

        // Assert
        expect(n.x()).toBe(factor * 3.0);
        expect(n.y()).toBe(factor * 4.0);
        expect(n.z()).toBe(factor * 12.0);
        expect(normalized.equals(tiny)).toBe(true);
    });
    it("given_vectors_when_dominantAxis_then_tiesGoToFirstAxis", () => {
        // Action
        const firstDominantAxis = new Vector3Dd(-5.0, 1.0, 2.0).dominantAxis();
        const secondDominantAxis = new Vector3Dd(1.0, -5.0, 2.0).dominantAxis();
        const thirdDominantAxis = new Vector3Dd(1.0, 2.0, -5.0).dominantAxis();
        const fourthDominantAxis = new Vector3Dd(3.0, -3.0, 3.0).dominantAxis();
        const fifthDominantAxis = new Vector3Dd(1.0, 3.0, -3.0).dominantAxis();

        // Assert
        expect(firstDominantAxis).toBe(0);
        expect(secondDominantAxis).toBe(1);
        expect(thirdDominantAxis).toBe(2);
        expect(fourthDominantAxis).toBe(0);
        expect(fifthDominantAxis).toBe(1);
    });
    it("given_vector_when_component_then_matchesNamedAccessors", () => {
        // 1. Arrange
        const value = new Vector3Dd(1.5, -2.0, 3.25);

        // Action
        const firstComponent = value.component(0);
        const secondComponent = value.component(1);
        const thirdComponent = value.component(2);

        // Assert
        expect(firstComponent).toBe(value.x());
        expect(secondComponent).toBe(value.y());
        expect(thirdComponent).toBe(value.z());
    });

    it("given_axis_when_replacingAComponent_then_theOthersStay", () => {
        // 1. Arrange
        const value = new Vector3Dd(1.0, 2.0, 3.0);

        // Action & Assert
        expect(value.withComponent(0, 9.0).equals(new Vector3Dd(9.0, 2.0, 3.0))).toBe(true);
        expect(value.withComponent(1, 9.0).equals(new Vector3Dd(1.0, 9.0, 3.0))).toBe(true);
        expect(value.withComponent(2, 9.0).equals(new Vector3Dd(1.0, 2.0, 9.0))).toBe(true);
    });

    // Only the direction counts, however near the vector is to the z axis
    it.each([
        [1e-7, 0, 0, 0],
        [-1e-7, 0, 5, Math.PI],
        [0, 1e-9, 0, Math.PI / 2],
        [0, -1e-9, 0, (3 * Math.PI) / 2],
        [1e-8, 1e-8, 1, Math.PI / 4],
        [0, 0, 3, 0],
    ])("has an exact azimuth near the axis: (%d, %d, %d)", (x, y, z, expected) => {
        // Action
        const theta = new Vector3Dd(x, y, z).obtainSphericalThetaAngle();

        // Assert
        expect(theta).toBeCloseTo(expected, 12);
    });
});
