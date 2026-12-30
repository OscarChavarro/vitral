import { describe, expect, it } from "vitest";
import { QuadraticSolver } from "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/QuadraticSolver.js";

describe("QuadraticSolverTest", () => {
    // The discriminant is tiny, or the two terms of the numerator almost cancel
    it.each([
        [1e-11, 0, -1e-11, -1, 1],
        [-1e-11, 0, 4e-11, -2, 2],
        [1e-12, 1, -2, -1.000000000002e12, 2],
        [1, -1e9, 1, 1e-9, 1e9],
    ])("finds both roots of %d x^2 + %d x + %d", (a, b, c, smaller, larger) => {
        // 1. Arrange
        const roots = [0, 0];

        // Action
        const count = QuadraticSolver.solve([a, b, c], roots);

        // Assert
        expect(count).toBe(2);
        roots.sort((first, second) => first - second);
        expect(roots[0]! / smaller).toBeCloseTo(1, 9);
        expect(roots[1]! / larger).toBeCloseTo(1, 9);
    });
});
