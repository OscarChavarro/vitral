// Translation of java/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/Vector2DfTest.java
import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { Vector2Df } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Df.js";

const f = Math.fround;

const EPS = f(1.0e-6);

describe("Vector2DfTest", () => {
    const addCases = (): [Vector2Df, Vector2Df, Vector2Df][] => [
        [new Vector2Df(1.5, -2.0), new Vector2Df(-0.5, 3.0), new Vector2Df(1.0, 1.0)],
        [new Vector2Df(0.0, 0.0), new Vector2Df(0.0, 0.0), new Vector2Df(0.0, 0.0)],
        [new Vector2Df(f(1.0e-6), f(-1.0e-6)), new Vector2Df(f(-1.0e-6), f(1.0e-6)), new Vector2Df(0.0, 0.0)],
    ];

    it.each(addCases())("given_twoVectors_when_adding_then_componentsMatch %#", (a, b, expected) => {
        // 1. Arrange
        const c = a.add(b);

        // Action
        const isClose = c.epsilonEquals(expected, EPS);

        // Assert
        expect(isClose).toBe(true);
    });

    const scaleCases = (): [Vector2Df, number, Vector2Df][] => [
        [new Vector2Df(2.0, -3.0), 2.5, new Vector2Df(5.0, -7.5)],
        [new Vector2Df(0.0, 0.0), 9.0, new Vector2Df(0.0, 0.0)],
        [new Vector2Df(4.0, -8.0), 0.0, new Vector2Df(0.0, 0.0)],
    ];

    it.each(scaleCases())("given_vector_when_scaling_then_componentsAndLengthScale %#", (v, scalar, expected) => {
        // Action
        const scaled = v.multiply(scalar);
        const isClose = scaled.epsilonEquals(expected, f(1.0e-5));
        const firstValue = f(Math.abs(scalar) * v.length());
        const secondValue = f(1.0e-5);

        // Assert
        expect(isClose).toBe(true);
        expect(Math.abs(scaled.length() - firstValue)).toBeLessThanOrEqual(secondValue);
    });

    it("given_vector_when_usingWithMethods_then_originalRemainsImmutable", () => {
        // 1. Arrange
        const v = new Vector2Df(3.0, 4.0);

        // Action
        const withX = v.withX(10.0);
        const withY = v.withY(-1.0);
        const isWithXClose = withX.epsilonEquals(new Vector2Df(10.0, 4.0), EPS);
        const isWithYClose = withY.epsilonEquals(new Vector2Df(3.0, -1.0), EPS);
        const isThirdClose = v.epsilonEquals(new Vector2Df(3.0, 4.0), EPS);

        // Assert
        expect(isWithXClose).toBe(true);
        expect(isWithYClose).toBe(true);
        expect(isThirdClose).toBe(true);
    });

    it("given_closeVectors_when_epsilonEquals_then_itDependsOnTolerance", () => {
        // 1. Arrange
        const a = new Vector2Df(1.0, 2.0);
        const b = new Vector2Df(f(1.0 + f(1.0e-4)), f(2.0 - f(1.0e-4)));

        // Action
        const isFirstClose = a.epsilonEquals(b, f(1.0e-3));
        const isSecondClose = a.epsilonEquals(b, f(1.0e-6));

        // Assert
        expect(isFirstClose).toBe(true);
        expect(isSecondClose).toBe(false);

        // Action / Assert
        expect(() => a.epsilonEquals(b, -1.0)).toThrow(IllegalArgumentException);
    });

    // Port of the Vector2DfTest case of `cpp/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/Vector2DfTest.cpp`;
    // the test method is named `<cpp suite>_<cpp test>`.

    it("SubtractAndLengthSquared", () => {
        // Action
        const d = new Vector2Df(4.0, -1.0).subtract(new Vector2Df(1.0, 3.0));
        const lengthSquared = d.lengthSquared();

        // Assert
        expect(d.x()).toBe(3.0);
        expect(d.y()).toBe(-4.0);
        expect(lengthSquared).toBe(25.0);
    });
});
