import { describe, expect, it } from "vitest";
import { CubicSolver } from "vsdk/toolkit/numericalAnalysis/polynomial/CubicSolver.js";

describe("CubicSolverTest", () => {
    it.each([0, 1, -2.5, 0.1])("finds the triple root %d", (root) => {
        // 1. Arrange
        const coefficients = [1, -3 * root, 3 * root * root, -root * root * root];
        const roots = [0, 0, 0];

        // Action
        const count = CubicSolver.solve(coefficients, roots);

        // Assert
        // A perturbation e of the coefficients moves a triple root by the cube root of e
        expect(count).toBeGreaterThan(0);
        for (let i = 0; i < count; i++) expect(Math.abs(roots[i]! - root)).toBeLessThan(1e-4);
    });

    it.each([
        [-2, 3],
        [3, -2],
        [0, 1],
        [0.1, 0.7],
        [-7, 0.3],
    ])("finds the root %d and the double root %d", (single, twice) => {
        // 1. Arrange
        const coefficients = [1, -(single + 2 * twice), twice * twice + 2 * single * twice, -single * twice * twice];
        const roots = [0, 0, 0];

        // Action
        const count = CubicSolver.solve(coefficients, roots);

        // Assert
        const found = roots.slice(0, count);
        expect(found.some((root) => Math.abs(root - single) < 1e-6)).toBe(true);
        expect(found.some((root) => Math.abs(root - twice) < 1e-6)).toBe(true);
    });
});
