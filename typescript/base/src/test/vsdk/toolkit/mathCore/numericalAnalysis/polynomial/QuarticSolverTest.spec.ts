import { describe, expect, it } from "vitest";
import { QuarticSolver } from "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/QuarticSolver.js";

function solve(coefficients: number[]): number[] {
    const roots = [0, 0, 0, 0];
    const count = QuarticSolver.solve(coefficients, roots, 0, 1e-10);
    return roots.slice(0, count).sort((a, b) => a - b);
}

describe("QuarticSolverTest", () => {
    it("finds the root zero of x (x - 1)(x - 2)(x - 3)", () => {
        // Action
        const roots = solve([1, -6, 11, -6, 0]);

        // Assert
        expect(roots).toHaveLength(4);
        roots.forEach((root, i) => expect(root).toBeCloseTo(i, 7));
    });

    // A large coefficient is as difficult with a sign as with the other
    it("finds the small positive root of x^4 - 1e12 x + 1", () => {
        // Action
        const roots = solve([1, 0, 0, -1e12, 1]);

        // Assert
        expect(roots).toHaveLength(2);
        expect(roots[0]).toBeGreaterThanOrEqual(0);
        expect(roots[0]).toBeCloseTo(0, 9);
        expect(roots[1]).toBeCloseTo(1e4, 4);
    });

    it.each([
        ["(x - 1)^2 (x - 2)^2", [1, -6, 13, -12, 4], [1, 2]],
        ["(x - 1)^3 (x - 2)", [1, -5, 9, -7, 2], [1, 2]],
        ["(x + 3)^2 (x - 5)^2", [1, -4, -26, 60, 225], [-3, 5]],
    ])("finds the repeated roots of %s", (_, coefficients, expected) => {
        // Action
        const roots = solve(coefficients);

        // Assert
        for (const value of expected) expect(roots.some((root) => Math.abs(root - value) < 1e-4)).toBe(true);
    });
});
