import { describe, expect, it } from "vitest";
import { PolynomialSolver } from "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/PolynomialSolver.js";

function solve(coefficients: number[]): number[] {
    const roots = new Array<number>(PolynomialSolver.MAX_ORDER).fill(0);
    const solver = new PolynomialSolver(coefficients.length - 1, coefficients);
    return roots.slice(0, solver.solve(roots, 0, 1e-10));
}

describe("PolynomialSolverTest", () => {
    // The only visible root used to be reported as the middle of the search interval
    it("does not report the middle of the interval as the only visible root", () => {
        // Action
        const roots = solve([1, -9, -9, -9]);

        // Assert
        expect(roots).toHaveLength(1);
        const x = roots[0]!;
        expect(x).toBeGreaterThan(9);
        expect(x).toBeLessThan(11);
        expect(Math.abs(((x - 9) * x - 9) * x - 9)).toBeLessThan(1e-6);
    });

    // A cubic polynomial of negative constant term and positive leading one has
    // an odd number of positive roots, all of them under the bound of Cauchy
    it("finds roots that annul the cubics of small integer coefficients", () => {
        for (let a = -5; a <= 5; a++) {
            for (let b = -5; b <= 5; b++) {
                for (let c = 1; c <= 5; c++) {
                    // Action
                    const roots = solve([1, a, b, -c]);

                    // Assert
                    expect(roots.length).toBeGreaterThan(0);
                    for (const x of roots) {
                        expect(x).toBeGreaterThanOrEqual(0);
                        expect(x).toBeLessThanOrEqual(6);
                        expect(Math.abs(((x + a) * x + b) * x - c)).toBeLessThan(1e-5);
                    }
                }
            }
        }
    });

    // When the degree falls two or more steps between two terms of the Sturm
    // sequence, the sign of the remainder has to be kept
    it.each([
        [1e12, -1e12, 1],
        [1e3, -1e3, 0.9990039781390381],
        [-1, -1, 1.2207440846057596],
    ])("finds the positive root of x^4 + %d x + %d", (linear, constant, expected) => {
        // Action
        const roots = solve([1, 0, 0, linear, constant]);

        // Assert
        expect(roots).toHaveLength(1);
        expect(roots[0]).toBeCloseTo(expected, 7);
    });
});
